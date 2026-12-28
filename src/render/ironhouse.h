#pragma once
#include "fireworks.h"
#include "winterview.h"

enum {
    HOUSE_BLUE = 0x263352,
    HALL_DARK = 0x19172f,
    HALL_IRON = 0x45384f,
    EGGPLANT = 0x7b4159,
    INLAY = 0xd68658,
    COLD_PANE = 0x74acbc,
    WHITE_GLASS = 0xf0e7d7,
    WARM_PANE = 0xffc15a,
    FAIR_COAL = 0xff7441,
    VESKA_RED = 0xa62e42
};

void winterHoop(V center, float radius, float width, int count, int gaps, Color color);
void brassHand(V palm, int side, float size, float curl, Color plate, Color trim);
void winterStair(int site, bool open);
void flueGlow(const Save *p, float y);
