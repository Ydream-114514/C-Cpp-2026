#pragma once
#include <bits/stdc++.h>
using namespace std;

typedef double Score_type;
const int BOARD_SIZE=15;
const int CELL_SIZE=40; // 每个格子 40 像素
const int MARGIN_UP=80;
const int MARGIN_DOWN=100;
const int MARGIN_LEFT=40;
const int MARGIN_RIGHT=40; // 棋盘边缘留白
const int WIN_W=CELL_SIZE*(BOARD_SIZE-1)+MARGIN_LEFT+MARGIN_RIGHT;
const int WIN_H=CELL_SIZE*(BOARD_SIZE-1)+MARGIN_UP+MARGIN_DOWN;
const Score_type Win_score=1e9;
extern mt19937 rng;
int randInt(int,int);
bool rand_float(double);

// 调试开关：默认关闭，编译时加 -DDEBUG=1（或 -DDEBUG）才会输出调试信息
#ifndef DEBUG
#define DEBUG 0
#endif
#if DEBUG
#define DEBUG_LOG(fmt,...) \
    do{ \
        fprintf(stderr, "[%s:%d] " fmt "\n", __func__, __LINE__ __VA_OPT__(,) __VA_ARGS__); \
    }while(0)
#else
#define DEBUG_LOG(...) do{}while(0)
#endif

enum Chess_status{Empty=0,Black=1,White=2};

enum ActionType{ACT_MOVE,ACT_RESIGN,ACT_RESTART,ACT_JUMP};

struct Action{
    ActionType type;
    int row;
    int col;
    Action()=default;
    Action(ActionType t,int r,int c):type(t),row(r),col(c){}
};
