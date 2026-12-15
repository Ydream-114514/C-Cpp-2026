#include "qishou/ai/winrate_model.h"

namespace {

struct Sample {
    vector<float> x;
    float y;    // 1=当前落子方胜，0=当前落子方负，0.5=平局
};

float sigmoid(float x) {
    return 1.0f / (1.0f + exp(-x));
}

float bce_loss(float y, float p) {
    return -(y * log(p + 1e-7f) + (1.0f - y) * log(1.0f - p + 1e-7f));
}

// 棋盘编码：黑=1、白=-1、空=0，最后一位表示当前落子方（黑=1、白=-1）。
vector<float> encode(const Board& board, int color) {
    int row = board.size(), col = board[0].size();
    vector<float> x(row * col + 1, 0.0f);
    for (int r = 0; r < row; ++r)
        for (int c = 0; c < col; ++c) {
            if (board[r][c] == Chess_status::Black) x[r * col + c] = 1.0f;
            else if (board[r][c] == Chess_status::White) x[r * col + c] = -1.0f;
        }
    x[row * col] = (color == Chess_status::Black) ? 1.0f : -1.0f;
    return x;
}

// 读取 ceshi.cpp 写出的棋谱，把每个局面都变成样本：
// 落子前的棋盘作为输入，标签是“当前落子方最终是否获胜”。
bool load_data(const string& file, int row, int col,
               vector<Sample>& train_set, vector<Sample>& val_set) {
    ifstream fin(file);
    if (!fin) {
        cerr << "无法打开棋谱文件: " << file << endl;
        return false;
    }
    cout << "正在加载棋谱: " << file << endl;

    string line;
    int games = 0;
    while (getline(fin, line)) {
        stringstream ss(line);
        int color[2], n;
        if (!(ss >> color[0] >> color[1] >> n) || n <= 0) continue;

        vector<pair<int,int>> moves(n);
        bool ok = true;
        for (auto& mv : moves)
            if (!(ss >> mv.first >> mv.second)) ok = false;
        int winner;
        if (!(ss >> winner)) ok = false;
        if (!ok) continue;

        bool valid_colors = (color[0] == Chess_status::Black || color[0] == Chess_status::White) &&
                            (color[1] == Chess_status::Black || color[1] == Chess_status::White) &&
                            color[0] != color[1] &&
                            (winner == 0 || winner == color[0] || winner == color[1]);
        if (!valid_colors) continue;

        Board board(row, col);
        vector<Sample> samples;
        samples.reserve(n);
        for (int i = 0; i < n && ok; ++i) {
            auto [r, c] = moves[i];
            int mover = color[i % 2];
            if (!board.in(r, c) || board[r][c] != Chess_status::Empty) {
                ok = false;
                break;
            }
            float y = (winner == 0) ? 0.5f : (winner == mover ? 1.0f : 0.0f);
            samples.push_back({encode(board, mover), y});
            board[r][c] = mover;
        }
        if (!ok) continue;

        // 同一局的样本只进训练集或只进验证集，避免数据泄漏
        bool to_val = (games % 5 == 0);
        auto& target = to_val ? val_set : train_set;
        target.insert(target.end(), samples.begin(), samples.end());
        ++games;
    }

    if (games == 0) {
        cerr << "棋谱中没有可用对局: " << file << endl;
        return false;
    }
    cout << "加载完成: " << games << " 局，训练样本 " << train_set.size()
         << " 个，验证样本 " << val_set.size() << " 个" << endl;
    return true;
}

} // namespace

WinrateModel::WinrateModel(int row, int col, int hidden_size)
    : row(row), col(col),
      input_size(row * col + 1),
      hidden_size(hidden_size),
      W1(hidden_size, vector<float>(input_size)),
      b1(hidden_size, 0.0f),
      W2(hidden_size) {
    // 固定种子，方便复现实验；He 初始化适配 ReLU
    mt19937 rng(42);
    normal_distribution<float> init1(0.0f, sqrt(2.0f / input_size));
    normal_distribution<float> init2(0.0f, sqrt(2.0f / hidden_size));
    for (auto& w : W1)
        for (auto& v : w)
            v = init1(rng);
    for (auto& w : W2)
        w = init2(rng);
}

float WinrateModel::forward(const vector<float>& x, vector<float>& h) const {
    for (int j = 0; j < hidden_size; ++j) {
        float z = b1[j];
        for (int i = 0; i < input_size; ++i)
            z += W1[j][i] * x[i];
        h[j] = max(0.0f, z);
    }
    float logit = b2;
    for (int j = 0; j < hidden_size; ++j)
        logit += W2[j] * h[j];
    return sigmoid(logit);
}

float WinrateModel::predict(const Board& board, int color) const {
    if ((int)board.size() != row || (int)board[0].size() != col ||
        (color != Chess_status::Black && color != Chess_status::White)) {
        cerr << "预测输入不匹配：棋盘大小或棋子颜色错误" << endl;
        return 0.5f;
    }
    vector<float> h(hidden_size);
    return forward(encode(board, color), h);
}

bool WinrateModel::train(const string& data_file, int epochs,
                         float lr, int batch_size) {
    if (epochs <= 0 || lr <= 0.0f || batch_size <= 0) {
        cerr << "训练参数必须为正数" << endl;
        return false;
    }

    vector<Sample> train_set, val_set;
    if (!load_data(data_file, row, col, train_set, val_set)) return false;
    if (train_set.empty()) {
        cerr << "没有训练样本，训练中止" << endl;
        return false;
    }

    // 反向传播需要的梯度缓冲
    vector<vector<float>> gW1(hidden_size, vector<float>(input_size));
    vector<float> gb1(hidden_size), gW2(hidden_size), h(hidden_size);

    mt19937 rng(42);
    vector<int> order(train_set.size());
    iota(order.begin(), order.end(), 0);

    cout << "开始训练: epochs=" << epochs << ", lr=" << lr
         << ", batch_size=" << batch_size << endl;
    for (int epoch = 0; epoch < epochs; ++epoch) {
        shuffle(order.begin(), order.end(), rng);

        float total_loss = 0.0f;
        for (int start = 0; start < (int)order.size(); start += batch_size) {
            int end = min(start + batch_size, (int)order.size());

            for (auto& g : gW1) fill(g.begin(), g.end(), 0.0f);
            fill(gb1.begin(), gb1.end(), 0.0f);
            fill(gW2.begin(), gW2.end(), 0.0f);
            float gb2 = 0.0f;
            float batch_loss = 0.0f;

            for (int k = start; k < end; ++k) {
                const Sample& s = train_set[order[k]];
                float p = forward(s.x, h);
                batch_loss += bce_loss(s.y, p);

                // 输出层梯度
                float d = p - s.y;
                gb2 += d;
                for (int j = 0; j < hidden_size; ++j) {
                    gW2[j] += d * h[j];

                    // 隐藏层梯度（ReLU: h>0 时导数为 1）
                    float dz = (h[j] > 0.0f) ? d * W2[j] : 0.0f;
                    gb1[j] += dz;
                    for (int i = 0; i < input_size; ++i)
                        gW1[j][i] += dz * s.x[i];
                }
            }

            // 用当前批次的平均梯度更新参数
            int batch = end - start;
            float scale = lr / batch;
            b2 -= gb2 * scale;
            for (int j = 0; j < hidden_size; ++j) {
                W2[j] -= gW2[j] * scale;
                b1[j] -= gb1[j] * scale;
                for (int i = 0; i < input_size; ++i)
                    W1[j][i] -= gW1[j][i] * scale;
            }
            total_loss += batch_loss;
        }

        cout << "Epoch " << epoch + 1 << "/" << epochs
             << ", Loss: " << total_loss / train_set.size();

        if (!val_set.empty()) {
            float val_loss = 0.0f;
            int correct = 0, decisive = 0;
            for (const auto& s : val_set) {
                float p = forward(s.x, h);
                val_loss += bce_loss(s.y, p);
                if (s.y != 0.5f) {
                    ++decisive;
                    if ((p >= 0.5f) == (s.y > 0.5f)) ++correct;
                }
            }
            cout << ", Val Loss: " << val_loss / val_set.size()
                 << ", Val Acc: " << (decisive ? (float)correct / decisive : 0.0f);
        }
        cout << endl;
    }

    cout << "训练结束" << endl;
    return true;
}

bool WinrateModel::save_model(const string& path) const {
    ofstream fout(path);
    if (!fout) {
        cerr << "无法写入模型文件: " << path << endl;
        return false;
    }

    fout << row << " " << col << " " << hidden_size << "\n";
    fout << setprecision(9);
    for (const auto& w : W1) {
        for (int i = 0; i < input_size; ++i)
            fout << (i ? " " : "") << w[i];
        fout << "\n";
    }
    for (int j = 0; j < hidden_size; ++j)
        fout << (j ? " " : "") << b1[j];
    fout << "\n";
    for (int j = 0; j < hidden_size; ++j)
        fout << (j ? " " : "") << W2[j];
    fout << "\n" << b2 << "\n";
    return true;
}

bool WinrateModel::load_model(const string& path) {
    ifstream fin(path);
    if (!fin) {
        cerr << "无法打开模型文件: " << path << endl;
        return false;
    }

    int r, c, h;
    if (!(fin >> r >> c >> h) || r != row || c != col || h != hidden_size) {
        cerr << "模型结构与当前网络不匹配!" << endl;
        return false;
    }

    for (auto& w : W1)
        for (auto& v : w)
            fin >> v;
    for (auto& v : b1) fin >> v;
    for (auto& v : W2) fin >> v;
    fin >> b2;
    if (!fin) {
        cerr << "模型文件内容不完整: " << path << endl;
        return false;
    }
    return true;
}
