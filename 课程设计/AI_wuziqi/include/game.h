#pragma once
#include "common.h"
#include "player.h"
#include "ai.h"

enum class Player_mode{
    AI_eazy,
    AI_hard,
    AI_nn,
    AI_MCTS,
    Player
};


inline PlayerConfig _player(BOARD_SIZE,BOARD_SIZE,-1,"Player");
// AI_searchConfig(row, col, color, name, pace, vcfDepth, vctDepth, depth, K)
inline AI_searchConfig _AI_eazy(BOARD_SIZE,BOARD_SIZE,-1,"AI",2,8,0,4,10);
inline AI_searchConfig _AI_hard(BOARD_SIZE,BOARD_SIZE,-1,"AI",2,8,6,5,10);
inline AI_NNConfig _AI_nn(BOARD_SIZE,BOARD_SIZE,-1,"AI","model.txt");

class GameState{
public:
    Board board;
    int turn;
    int color[2];
    int score[2]={0,0};
    int lastr,lastc;
    int moveCount;
    int gameOver;
    shared_ptr<Qishou> p[2]={nullptr,nullptr};
    Player_mode pp[2];
    stack<pair<int,int>> st;
private:
    void initGame();
    void ExitGame();
    void Handle_result(Action &result);
public:
    GameState(Player_mode p1,Player_mode p2):board(BOARD_SIZE,BOARD_SIZE){
        pp[0]=p1;
        pp[1]=p2;
        initGame();
    }
    ~GameState(){ExitGame();}
    void run();
};