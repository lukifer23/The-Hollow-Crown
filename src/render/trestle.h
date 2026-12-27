#pragma once
#include "dungeon.h"
#include "joinery.h"
#include "rig.h"

// Salt-blackened oak below the tide line, white paint and sewn flags above.
enum {
    TARRED = 0x302634,
    PILE_SHADE = 0x563538,
    PILOT_BLUE = 0x144697,
    RAIL_GREEN = 0x13898e,
    PILE_BEAM = 0x995138,
    PIER_BOARD = 0xc17c55,
    PIER_HONEY = 0xf0b96a,
    RAG_RED = 0xf03931,
    PILE_CREAM = 0xffedc1,
    LATE_LIGHT = 0xffdf6d,
    TILE_RED = 0xae382c,
    FISH_BACK = 0x1f6276,
    PILE_LAMP = 0xffae28,
    DEEP_ESTUARY = 0x165879
};
void tiedStrand(V knot, float size, float t);
void paintShop(float x, float y, bool tied, float t);
void namedBoat(unsigned k, float t);
