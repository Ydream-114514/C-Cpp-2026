#pragma once
#include "common.h"
#include "qishou.h"
#include "Zobristhash.h"

struct AI_basicConfig:QishouConfig{
    int pace; // 候选点邻域半径
    int vcfDepth_; // VCF 连续冲四搜索深度
    int vctDepth_; // VCT 连续冲三搜索深度
    int vctTimeLimitMs; // VCT 搜索时间上限（毫秒）
    AI_basicConfig()=default;
    AI_basicConfig(int row,int col,int color,string name,int pace=2,int vcfDepth_=8,int vctDepth_=6,
        int vctTimeLimitMs=2000)
        :QishouConfig(row,col,color,name),pace(pace),vcfDepth_(vcfDepth_),vctDepth_(vctDepth_),
          vctTimeLimitMs(vctTimeLimitMs){}
};

class AI_basic:public Qishou,public enable_shared_from_this<AI_basic>{
public:
    AI_basic(AI_basicConfig *x)
        :Qishou(x),pace(x->pace),vcfDepth_(x->vcfDepth_),vctDepth_(x->vctDepth_),
          vctTimeLimitMs_(x->vctTimeLimitMs),zobristhash(x->row,x->col){}
    Action turn(const Board &)const override;
    bool isThinking()const override{return thinking_;}
    bool isplayer()const override{return 0;}
private:
    mutable future<Action> future_;
    mutable bool thinking_=false;
    int pace;
    int vcfDepth_,vctDepth_;
    int vctTimeLimitMs_; // VCT 搜索时间上限（毫秒）
    mutable chrono::steady_clock::time_point vct_deadline;
    mutable ZobristHash<pair<int,int>> zobristhash;

    bool completeFive(const Board &,int,int,int)const;
    bool check_model(const Board &,int,int,int,int,const vector<int> &,int,bool)const;
    Action check_Four(const Board &,int)const;
    Action check_Four_at(const Board &,int,int,int)const;
    Action vcf(Board &,int,int)const;
    Action vct(Board &,int,int,unsigned long long)const;
    Action vct_impl(Board &,int,int,unsigned long long)const;
protected:
    bool check(const Board &,int,int)const;
    Score_type calc(const Board &,int color)const; // 某一方的棋型位置分
    Score_type get_score(const Board &,int sideToMove)const; // 以 AI 视角估值，sideToMove 为当前走子方
    // who 下一手能形成活四（011110）的所有落点；非空即 who 有活三威胁
    vector<pair<int,int>> open_four_points(const Board &,int who)const;
    Action Rand_step(const Board &)const;
    Action suansha(Board &)const;
    virtual Action computeMove(Board)const;
};
