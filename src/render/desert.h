#pragma once
#include "tallrain.h"
enum {
    DATEWOOD = 0x522536,
    SUN_PLASTER = 0xffb655,
    GOLD_LEAF = 0xffcf55,
    OCHRE = 0xc26a33,
    CLOCK_BLUE = 0x193453,
    TILE = 0x158d9b,
    TOPAZ = 0x85e8db,
    MILK = 0xffebbc,
    OLD_RED = 0xcb3726,
    LAMP_SHADE = 0x343457,
    LAMP_WICK = 0xff9541,
    BRIGHT_PETAL = 0xff9644,
    NIGHT_PETAL = 0xc599fd
};
void cisternRoom(void);
void cisternLife(const Game *g);
void brassClock(float x, float z, bool east);
void movingClocks(const Game *g);
void flowerMinute(const Game *g, bool lower);
void lampStair(bool down);
void sunDial(V face, float r, int hour, Color c);
void petalRosette(V center, float r, int n, Color col);
