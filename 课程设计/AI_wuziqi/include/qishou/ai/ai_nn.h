#pragma once
#include "neuralnetwork.h"
#include "ai_basic.h"

struct AI_NNConfig:AI_basicConfig{
    string model_file;
    AI_NNConfig(int row,int col,int color,string name,string model_file):AI_basicConfig(row,col,color,name),
                    model_file(model_file){}
};

class AI_NN:public AI_basic,public neural_network{
    mutable future<Action> future_;
    mutable bool thinking_ = false;
    Action computeMove(Board)const override;
public:
    AI_NN(AI_NNConfig *x):AI_basic(x),neural_network(x->row,x->col){
        load_model(x->model_file);
    }
};