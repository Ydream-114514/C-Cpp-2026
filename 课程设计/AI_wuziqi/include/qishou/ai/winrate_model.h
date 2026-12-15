#pragma once
#include "common.h"

// 胜率模型：输入棋盘和当前落子方，输出当前落子方的胜率（0~1）。
// 结构：输入层 (棋盘格数+1) -> ReLU 隐藏层 -> sigmoid 输出
class WinrateModel {
    int row, col;
    int input_size;              // 棋盘格数 + 1（最后一位是当前落子方）
    int hidden_size;             // 隐藏层神经元数

    vector<vector<float>> W1;    // hidden_size x input_size
    vector<float> b1;            // hidden_size
    vector<float> W2;            // hidden_size
    float b2 = 0.0f;

    // 前向传播，h 用于保存隐藏层输出（反向传播也要用）
    float forward(const vector<float>& x, vector<float>& h) const;

public:
    WinrateModel(int row, int col, int hidden_size = 32);

    // 预测当前落子方 color 的胜率
    float predict(const Board& board, int color) const;

    // 从棋谱训练，每 5 局留 1 局做验证
    bool train(const string& data_file, int epochs = 80,
               float lr = 0.01f, int batch_size = 32);

    bool save_model(const string& path) const;
    bool load_model(const string& path);
};
