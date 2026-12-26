#pragma once
#include "common.h"
#include "board.h"

unsigned long long computeHash(const Board &board);
unsigned long long Add(unsigned long long hash_value,int r,int c,int color);

