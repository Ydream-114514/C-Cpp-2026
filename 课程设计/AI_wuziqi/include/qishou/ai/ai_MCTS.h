#pragma once
#include "ai_search.h"

using AI_MCTSConfig=AI_basicConfig;

class AI_MCTS:public AI_basic{
    int time_limit=2000;
public:
    AI_MCTS(AI_basicConfig *x):AI_basic(x){}
    int Simulation(Board&,int,int)const;
    pair<int,int> MCTS(Board&)const;
    Action computeMove(Board)const;
};