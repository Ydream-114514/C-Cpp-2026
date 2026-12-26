#include "game.h"

const char *modeName(PlayerMode m){
    switch(m){
        case PlayerMode::Human:
            return "玩家";
        case PlayerMode::AIEasy:
            return "简单AI";
        case PlayerMode::AIHard:
            return "困难AI";
        case PlayerMode::AINN:
            return "神经网络AI";
        case PlayerMode::AIMCTS:
            return "MCTS AI";
    }
    return "?";
}

shared_ptr<Qishou> Game::makePlayer(PlayerMode mode,int color){
    const char *nm=modeName(mode);
    switch(mode){
        case PlayerMode::Human:{
            PlayerConfig c(BOARD_SIZE,BOARD_SIZE,color,nm);
            return createPlayer(typeid(Player).name(),&c);
        }
        case PlayerMode::AIEasy:{
            AI_searchConfig c(BOARD_SIZE,BOARD_SIZE,color,nm,2,8,1,4,10);
            return createPlayer(typeid(AI_search).name(),&c);
        }
        case PlayerMode::AIHard:{
            AI_searchConfig c(BOARD_SIZE,BOARD_SIZE,color,nm,2,8,8,8,8);
            return createPlayer(typeid(AI_search).name(),&c);
        }
        case PlayerMode::AINN:{
            AI_NNConfig c(BOARD_SIZE,BOARD_SIZE,color,nm,"model.txt");
            return createPlayer(typeid(AI_NN).name(),&c);
        }
        case PlayerMode::AIMCTS:{
            AI_MCTSConfig c(BOARD_SIZE,BOARD_SIZE,color,nm,2,8,8,"winrate_model.txt");
            return createPlayer(typeid(AI_MCTS).name(),&c);
        }
    }
    return nullptr;
}

Game::Game(PlayerMode p0,PlayerMode p1):board_(BOARD_SIZE,BOARD_SIZE),mode_{p0,p1}{
    reset();
}

void Game::reset(){
    board_.clear();
    color_[0]=Chess_status::Black;
    color_[1]=Chess_status::White;
    turn_=0;
    winner_=-1;
    lastr_=lastc_=-1;
    moveCount_=0;
    history_.clear();
    p_[0]=makePlayer(mode_[0],color_[0]);
    p_[1]=makePlayer(mode_[1],color_[1]);
}

void Game::update(){
    if(over())
        return;
    Action a=p_[turn_]->turn(board_);
    if(a.type!=ACT_MOVE)
        return;
    // 落子合法性二次校验：越界或已有子（如异步过期结果）直接忽略
    if(!board_.in(a.row,a.col)||board_.at(a.row,a.col)!=Chess_status::Empty)
        return;
    board_.place(a.row,a.col,color_[turn_]);
    ++moveCount_;
    lastr_=a.row;
    lastc_=a.col;
    history_.push_back({a.row,a.col,turn_});
    DEBUG_LOG("%s placed at %d,%d",modeName(mode_[turn_]),a.row,a.col);
    if(board_.check_win(a.row,a.col,color_[turn_])){
        winner_=turn_;
        ++score_[turn_];
    }else if(moveCount_==BOARD_SIZE*BOARD_SIZE){
        winner_=2;
    }else{
        turn_^=1;
    }
}

void Game::restart(){
    reset();
}

void Game::resign(){
    if(!over()){
        winner_=1-turn_;
        ++score_[winner_];
    }
}

void Game::undo(){
    if(history_.empty())
        return;
    int n=min(2,(int)history_.size());
    for(int i=0;i<n;++i){
        Move m=history_.back();
        history_.pop_back();
        board_.unplace(m.r,m.c);
        turn_=m.who;
        --moveCount_;
    }
    winner_=-1;
    lastr_=history_.empty()?-1:history_.back().r;
    lastc_=history_.empty()?-1:history_.back().c;
}
