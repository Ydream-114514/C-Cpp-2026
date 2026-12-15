#pragma once
#include "common.h"
#include "qishou.h"
#include "Zobristhash.h"

struct AI_basicConfig:QishouConfig{
    int pace;       // 候选点邻域半径
    int vcfDepth_;  // VCF 连续冲四搜索深度
    int vctDepth_;  // VCT 连续冲三搜索深度
    AI_basicConfig()=default;
    AI_basicConfig(int row,int col,int color,string name,
            int pace=2,int vcfDepth_=8,int vctDepth_=6)
        :QishouConfig(row,col,color,name),
         pace(pace),vcfDepth_(vcfDepth_),vctDepth_(vctDepth_){}
};

class AI_basic : public Qishou,public enable_shared_from_this<AI_basic>{
public:
    AI_basic(AI_basicConfig *x):Qishou(x),pace(x->pace),
        vcfDepth_(x->vcfDepth_),vctDepth_(x->vctDepth_),
        zobristhash(x->row,x->col){}
    Action turn(const Board &)const override;
    bool isThinking()const override{return thinking_;}
    bool isplayer()const override{return 0;}
private:
    mutable future<Action> future_;
    mutable bool thinking_ = false;
    int pace;
    int vcfDepth_,vctDepth_;
    mutable chrono::steady_clock::time_point vct_deadline;
    mutable bool vct_active_ = false;
    // mutable int vct_nodes_ = 0;
    bool completeFive(const Board&,int,int,int)const;
    Action check_Four_cand(const Board&,int,const vector<pair<int,int>>&)const;
    Action check_Four_at(const Board&,int,int,int)const;
    vector<Action> check_live_Three1_at(const Board&,int,int,int)const;
    Action _compare(Board&,vector<pair<int,int>>&,int)const;
    Action _check_live_Three(Board&,int)const;
    mutable ZobristHash<pair<int,int>> zobristhash;
    Action vct_impl(Board&,int,int,unsigned long long)const;
    Action vcf(Board&,int,int)const;
    Action vct(Board&,int,int,unsigned long long)const;
protected:
    bool check_model(const Board&,int,int,int,int,const vector<int>&,int,bool)const;
    Score_type scan(const Board&,int,int,int,int,int)const;
    Score_type calc(const Board&,int)const;
    Score_type get_score(const Board&)const;

    bool check_db_thr(const Board&,int,int,int)const;
    bool check_if_Four_at(const Board&,int,int,int)const;
    vector<pair<int,int>> get_points(Board&,int)const;
    vector<tuple<int,int,Score_type>> select(const Board&,const vector<pair<int,int>>&,int)const;
    virtual Action compare(Board&,vector<pair<int,int>>&,int)const;
    Action double_three(Board&,int)const;
    Action check_Four(const Board&,int)const;
    Action check_live_Three(Board&,int)const;
    bool check(const Board&,int,int)const;
    vector<Action> check_live_Three1(Board&,int)const;
    Action Rand_step(const Board&)const;
    Action suansha(Board&)const;
    virtual Action computeMove(Board)const;
};

