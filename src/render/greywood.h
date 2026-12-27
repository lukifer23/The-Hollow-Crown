#pragma once
#include "ashcroft.h"

enum {
    SILVER_BARK = 0xd2d3cc,
    PEAT = 0x362b45,
    FOLD = 0x733440,
    PUNCH = 0xd53935,
    POST_RED = 0xad2333,
    FLAX = 0xdbc797,
    REED_GREEN = 0x297477,
    VERDIGRIS = 0x76d9bd,
    COPPER_JAW = 0xffae60,
    GREY_PATH = 0x8c7880,
    NEEDLE_BLUE = 0x494967
};
void greyRoad(void);
void woodShop(int area);
void lung(const Game *g);
void brassMartens(const Game *g);
void woodGuard(const Game *g);
