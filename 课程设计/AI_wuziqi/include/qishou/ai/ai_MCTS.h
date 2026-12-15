#pragma once
#include "ai_search.h"
#include "winrate_model.h"

struct AI_MCTSConfig:AI_basicConfig{
    string model_file;      // 胜率模型文件
    float model_weight;     // 模型估值在叶节点中的权重，其余权重给随机模拟
    AI_MCTSConfig()=default;
    AI_MCTSConfig(int row,int col,int color,string name,
            int pace=2,int vcfDepth_=8,int vctDepth_=6,
            string model_file="winrate_model.txt",float model_weight=0.5f)
        :AI_basicConfig(row,col,color,name,pace,vcfDepth_,vctDepth_),
         model_file(move(model_file)),model_weight(model_weight){}
};

class AI_MCTS:public AI_basic{
    int time_limit=2000;
    WinrateModel model;
    float model_weight=0.5f;
    bool has_model=false;

    // 叶子节点估值：模型胜率与随机模拟结果按权重融合
    double LeafValue(Board&,int)const;
public:
    AI_MCTS(AI_MCTSConfig *x);
    int Simulation(Board&,int,int=50)const;
    pair<int,int> MCTS(Board&)const;
    Action computeMove(Board)const;
};
