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

class AI_basic : public Qishou,public enable_shared_from_this<AI_basic>,private ZobristHash{
protected:
    const Score_type Win_score     =1e8;
    const Score_type Full_Four     =1e6;
    const Score_type Full_Three    =1e5;
    const Score_type Full_Two      =1e4;
    const Score_type Not_Full_Four =3e5;
    const Score_type Not_Full_Three=4e4;
    const Score_type Not_Full_Two  =2e3;
    const Score_type Die_Four      =4e2;
    const Score_type Die_Three     =3e2;
    const Score_type Die_Two       =3e1;
private:
    mutable future<Action> future_;
    mutable bool thinking_ = false;
    int pace;
    int vcfDepth_,vctDepth_;
    mutable long long vct_nodes = 0;
    mutable chrono::steady_clock::time_point vct_deadline;
    bool completeFive(const Board&,int,int,int)const;
    Action check_Four_cand(const Board&,int,const vector<pair<int,int>>&)const;
    Action check_Four_at(const Board&,int,int,int)const;
    vector<Action> check_live_Three1_at(const Board&,int,int,int)const;
    Action vct_impl(Board&,int,int,unsigned long long)const;
public:
    AI_basic(AI_basicConfig *x):Qishou(x),ZobristHash(x->row,x->col),
        pace(x->pace),vcfDepth_(x->vcfDepth_),vctDepth_(x->vctDepth_){}
    Action turn(const Board &)const override;
    bool isThinking()const override{return thinking_;}
    bool isplayer()const override{return 0;}
protected:
    bool check_model(const Board&,int,int,int,int,const vector<int>&,int,bool)const;
    Score_type patternScore(int,int,int)const;
    Score_type calc(const Board&,int)const;
    Score_type get_score(const Board&)const;
    Action vcf(Board&,int,int)const;
    Action vct(Board&,int,int,unsigned long long)const;
    bool check_db_thr(const Board&,int,int,int)const;
    Action double_three(Board&,int)const;
    Action check_Four(const Board&,int)const;
    Action check_live_Three(Board&,int)const;
    bool check(const Board&,int,int)const;
    vector<Action> check_live_Three1(Board&,int)const;
    Action Rand_step(const Board&)const;
    Action suansha(Board&)const;
    virtual Action computeMove(Board)const;
};

