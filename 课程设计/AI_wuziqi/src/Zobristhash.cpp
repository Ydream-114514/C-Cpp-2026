#include "Zobristhash.h"

namespace{
    vector<vector<unsigned long long>> zobrist_table[2];
    struct initZobristHash{
        initZobristHash(int row,int col){
            uniform_int_distribution<unsigned long long> dis(0,ULLONG_MAX);
            zobrist_table[0].resize(row,vector<unsigned long long>(col));
            zobrist_table[1].resize(row,vector<unsigned long long>(col));
            for(int r=0;r<row;++r)
                for(int c=0;c<col;++c){
                    zobrist_table[0][r][c]=dis(rng);
                    zobrist_table[1][r][c]=dis(rng);
                }
        }
    }_initZobristHash(BOARD_SIZE,BOARD_SIZE);
}

unsigned long long computeHash(const Board &board){
    unsigned long long hash_value=0;
    auto[row,col]=board.get_size();
    for(int r=0;r<row;++r)
        for(int c=0;c<col;++c){
            int s=board.at(r,c);
            if(s!=Chess_status::Empty){
                int color=s-1;
                hash_value^=zobrist_table[color][r][c];
            }
        }
    return hash_value;
}
unsigned long long Add(unsigned long long hash_value,int r,int c,int color){
    return hash_value^zobrist_table[color-1][r][c];
}