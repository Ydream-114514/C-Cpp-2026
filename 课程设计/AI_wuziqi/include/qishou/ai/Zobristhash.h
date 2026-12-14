#pragma once
#include "common.h"

template<typename T>
class ZobristHash{
    vector<vector<unsigned long long>> zobrist_table[2];
    mutable unordered_map<unsigned long long,T> hash_map;
    void initZobristHash(int row,int col){
        uniform_int_distribution<unsigned long long> dis(0,ULLONG_MAX);
        zobrist_table[0].resize(row,vector<unsigned long long>(col));
        zobrist_table[1].resize(row,vector<unsigned long long>(col));
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c){
                zobrist_table[0][r][c]=dis(rng);
                zobrist_table[1][r][c]=dis(rng);
            }
    }
public:
    ZobristHash(int r,int c){initZobristHash(r,c);}
    unsigned long long computeHash(const Board& board)const{
        unsigned long long hash_value=0;
        auto [row,col]=board.get_size();
        for(int r=0;r<row;++r)
            for(int c=0;c<col;++c){
                int s=board[r][c];
                if(s!=Chess_status::Empty){
                    int color=s-1;
                    hash_value^=zobrist_table[color][r][c];
                }
            }
        return hash_value;
    }
    const T* find_ptr(unsigned long long hash_value)const{
        auto it=hash_map.find(hash_value);
        return it==hash_map.end()?nullptr:&it->second;
    }
    bool Find(unsigned long long hash_value)const{
        return hash_map.find(hash_value)!=hash_map.end();
    }
    void Insert(unsigned long long hash_value,T val)const{
        hash_map[hash_value]=val;
    }
    void Erase(unsigned long long hash_value)const{
        hash_map.erase(hash_value);
    }
    T Get(unsigned long long hash_value)const{
        return hash_map.at(hash_value);
    }
    void clear()const{
        hash_map.clear();
    }
    unsigned long long Add(unsigned long long hash_value,int r,int c,int color)const{
        return hash_value^zobrist_table[color-1][r][c];
    }
};