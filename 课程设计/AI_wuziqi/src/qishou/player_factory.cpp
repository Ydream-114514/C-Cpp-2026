#include "player_factory.h"

namespace{
unordered_map<string,PlayerFactory> &registry(){
    static unordered_map<string,PlayerFactory> r;
    return r;
}
} // namespace

void registerPlayer(const string &t,PlayerFactory f){
    registry()[t]=move(f);
}

shared_ptr<Qishou> createPlayer(const string &t,QishouConfig *x){
    auto it=registry().find(t);
    if(it==registry().end()||!x)
        return nullptr;
    return it->second(x);
}
