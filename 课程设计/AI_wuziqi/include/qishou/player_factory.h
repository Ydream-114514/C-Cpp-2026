#pragma once
#include "common.h"
#include "qishou.h"

using PlayerFactory=function<shared_ptr<Qishou>(QishouConfig*)>;

void registerPlayer(const string& t,PlayerFactory f);
shared_ptr<Qishou> createPlayer(const string& t,QishouConfig *x);

template<class T,class ConfigT=QishouConfig>
struct PlayerRegistrar{
    explicit PlayerRegistrar(){
        registerPlayer(typeid(T).name(),[](QishouConfig *c) -> shared_ptr<Qishou> {
            ConfigT *cc=dynamic_cast<ConfigT*>(c);
            return std::make_shared<T>(cc); 
        });
    }
};