#pragma once
#include "Zobristhash.h"
#include "ai_basic.h"

struct AI_searchConfig:AI_basicConfig{
    int depth;      // alpha-beta 搜索层数（ply）
    int K;         // 每层保留的候选点个数
    AI_searchConfig()=default;
    AI_searchConfig(int row,int col,int color,string name,
            int pace=2,int vcfDepth_=8,int vctDepth_=6,int depth=10,int K=10)
        :AI_basicConfig(row,col,color,name,pace,vcfDepth_,vctDepth_),
         depth(depth),K(K){}
};

class AI_search:public AI_basic{
    int K,depth;
public:
    AI_search(AI_searchConfig *x):AI_basic(x),K(x->K),depth(x->depth){}
private:
    Score_type local_score(const Board&,int,int,int)const;
    vector<tuple<int,int,Score_type>> collection(Board&,int,bool)const;
    Score_type alpha_beta(Board&,Score_type,Score_type,int,bool)const;
    Action a_b_search(const Board&)const;
protected:
    virtual Action computeMove(Board)const;
};