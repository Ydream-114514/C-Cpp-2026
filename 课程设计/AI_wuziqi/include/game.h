#pragma once
#include "common.h"
#include "qishou/player.h"
#include "qishou/ai/ai.h"
#include "qishou/player_factory.h"

enum class PlayerMode{
    Human,
    AIEasy,
    AIHard,
    AINN,
    AIMCTS
};

// 模式的中文显示名（对局引擎与菜单共用）
const char* modeName(PlayerMode m);

// 一手棋：落在 (r,c)，由玩家 who（0/1）落子
struct Move{
    int r, c, who;
};

// 纯对局引擎：只管理棋盘状态与回合，不依赖任何 UI
class Game{
public:
    Game(PlayerMode p0, PlayerMode p1);

    // ---- 状态查询 ----
    const Board& board() const { return board_; }
    int turn() const { return turn_; }            // 当前轮到哪一方（0/1）
    int color(int i) const { return color_[i]; }  // 该方棋子颜色（Black/White）
    int score(int i) const { return score_[i]; }  // 该方累计胜场
    bool over() const { return winner_ != -1; }
    int winner() const { return winner_; }        // -1 进行中 / 0/1 胜者 / 2 平局
    int lastRow() const { return lastr_; }
    int lastCol() const { return lastc_; }
    bool isHuman(int i) const { return p_[i]->isplayer(); }
    const string& name(int i) const { return p_[i]->name; }
    bool currentThinking() const {                // 当前方是非人类且正在计算
        return !p_[turn_]->isplayer() && p_[turn_]->isThinking();
    }

    // ---- 动作 ----
    void update();   // 每帧轮询当前方，应用其落子
    void restart();  // 重开新一局（保留比分）
    void resign();   // 当前轮到的一方认输
    void undo();     // 悔棋：回退一整轮（≤2 手）

private:
    void reset();
    shared_ptr<Qishou> makePlayer(PlayerMode mode, int color);

    Board board_;
    shared_ptr<Qishou> p_[2];
    PlayerMode mode_[2];
    int turn_ = 0;
    int color_[2] = {Chess_status::Black, Chess_status::White};
    int score_[2] = {0, 0};
    int lastr_ = -1, lastc_ = -1;
    int moveCount_ = 0;
    int winner_ = -1;
    vector<Move> history_;
};
