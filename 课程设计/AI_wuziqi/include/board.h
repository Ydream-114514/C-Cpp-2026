#pragma once
#include "common.h"

class Board:public vector<vector<int>>{
    int r,c,steps;
public:
    Board()=delete;
    Board(int r,int c):vector<vector<int>>(r,vector<int>(c,Chess_status::Empty)),r(r),c(c),steps(0){}
    Board(pair<int,int> sz):Board(sz.first,sz.second){}
    bool in(int x,int y)const{return x>=0&&x<r&&y>=0&&y<c;}
    pair<int,int> get_size()const{return make_pair(r,c);}
    int count()const{return steps;}
    void clear(){
        steps=0;
        for(auto &it:*this)
            fill(it.begin(),it.end(),Chess_status::Empty);
    }
    bool isfull()const{return count()==r*c;}
    int at(int r,int c)const{return (*this)[r][c];}
    void place(int r,int c,int x){
        if((*this)[r][c]!=Chess_status::Empty){
            DEBUG_LOG("place (%d,%d) has already had chess.",r,c);
            throw 1;
        }
        (*this)[r][c]=x;
        steps++;
    }
    void unplace(int r,int c){
        if((*this)[r][c]==Chess_status::Empty){
            DEBUG_LOG("place (%d,%d) doesn't have chess,but try to clean.",r,c);
            throw 1;
        }
        (*this)[r][c]=Chess_status::Empty;
        steps--;
    }
    bool check_win(int r,int c,int color)const{
        static const int dirs[4][2]={{0,1},{1,0},{1,1},{1,-1}};
        for(const auto &[dr,dc]:dirs){
            int cnt=1;
            for(int s=1;s<5;++s){
                int nr=r+dr*s,nc=c+dc*s;
                if(!in(nr,nc)||(*this)[nr][nc]!=color)
                    break;
                ++cnt;
            }
            for(int s=1;s<5;++s){
                int nr=r-dr*s,nc=c-dc*s;
                if(!in(nr,nc)||(*this)[nr][nc]!=color)
                    break;
                ++cnt;
            }
            if(cnt>=5)
                return true;
        }
        return false;
    }
};
