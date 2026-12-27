#pragma once
#include "glasswork.h"
#include "joinery.h"

enum {
    FIRE_IRON = 0x392e43,
    BURNT_EDGE = 0x763e43,
    HOT_EDGE = 0xff8742,
    HONEYED = 0xffda79,
    BOTTLE_BLUE = 0x366285,
    FROTH = 0xa6f1ef,
    DAWN_CROCUS = 0xec92ed,
    BRONZE_CAST = 0xc68450,
    GILT_WIRE = 0xf7bd77,
    PIPE_DARK = 0x3a2932
};
void hammerFloor(const Game *g);
void furnaceRing(V at, float radius, float t, Color c, int sides);
void crocusBud(V at, int id, bool open);
void furnaceStore(const Game *g);
void furnaceGarden(const Game *g);
void sunkenShell(void);
void seamShell(void);
