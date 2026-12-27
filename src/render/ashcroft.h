#pragma once
#include "farwood.h"

// Copper shows where the heat travels. Black iron owns the high road.
// Only things which actually hold a fire use the bright yellow centre.
enum {
    CHALK_ASH = 0xeadcc1,
    SOOT_BRICK = 0x693d47,
    RUSK = 0xbe5e3b,
    DARK_FLUE = 0x332638,
    BANK_TEAL = 0x327172,
    TARNISH = 0x56847d,
    WARM_COPPER = 0xd78042,
    ASH_FIRE = 0xffd665,
    PALE_CINDER = 0xfff2c5,
    BANK_BLUE = 0x45415d,
    CUT_STONE = 0x756675,
    BLACK_GLASS = 0x292039
};
void ashWindows(const Game *g);
void ironHound(const Game *g);
void ashWalk(const Game *g);
