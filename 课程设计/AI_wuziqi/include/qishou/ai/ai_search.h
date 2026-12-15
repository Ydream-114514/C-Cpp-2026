#pragma once
#include "Zobristhash.h"
#include "ai_basic.h"

struct AI_searchConfig:AI_basicConfig{
    int depth;      // alpha-beta 搜索层数（ply）
    int K;         // 每层保留的候选点个数
    AI_searchConfig()=default;
    AI_searchConfig(int row,int col,int color,string name,
            int pace=2,int vcfDepth_=8,int vctDepth_=6,int depth=5,int K=10)
        :AI_basicConfig(row,col,color,name,pace,vcfDepth_,vctDepth_),
         depth(depth),K(K){}
};

enum TTFlag{TT_EXACT=0,TT_LOWER=1,TT_UPPER=2};

struct TTEntry{
    Score_type score;
    int depth;
    int flag;
    int r,c;
    TTEntry()=default;
    TTEntry(Score_type s,int d,int f,int rr,int cc):score(s),depth(d),flag(f),r(rr),c(cc){}
};

class AI_search:public AI_basic{
    int K,depth;
public:
    AI_search(AI_searchConfig *x):AI_basic(x),K(x->K),depth(x->depth),zobristhash1(x->row,x->col),zobristhash2(x->row,x->col){}
private:
    mutable ZobristHash<vector<tuple<int,int,Score_type>>> zobristhash1;
    mutable ZobristHash<TTEntry> zobristhash2;
    mutable Board ab_scratch{9,9};
    mutable chrono::steady_clock::time_point ab_deadline;
    mutable bool ab_timeout=false;
    Score_type local_score(const Board&,int,int,int)const;
    int cheap_score(const Board&,int,int,int)const;
    vector<tuple<int,int,Score_type>> collection(Board&,int)const;
    Score_type alpha_beta(Board&,unsigned long long,Score_type,Score_type,int,int,bool)const;
    Action a_b_search(Board&,vector<tuple<int,int,Score_type>>&,int)const;
    Action a_b_search(const Board&)const;
protected:
    virtual Action computeMove(Board)const;
    virtual Action compare(Board&,vector<pair<int,int>>&,int)const;
};