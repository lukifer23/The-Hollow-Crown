#pragma once
#include <stdbool.h>

// Snaffle Gully. A small family who take things that aren't nailed down, and
// the only thing that they've ever really wanted, which is somebody to supper.
enum {
    READ_GULLY = 1, // The sign comes first. The second try goes in.
    ENTERED_GULLY = 2,
    MET_POCKET = 4, // The lookout. Four years old, and very good at it.
    SAW_SNAFFLER = 8,
    SAW_SLINGER = 16,
    SAW_GRUMBLE = 32,
    SAW_MA = 64,
    BEAT_SNAFFLER = 128,
    BEAT_SLINGER = 256,
    BEAT_GRUMBLE = 512,
    BEAT_MA = 1024,
    HAD_SUPPER = 2048, // Or this, and nobody has to fight anybody
    GULLY_HOARD = 4096,
    GAVE_BACK = 8192, // Three bits. Five things, one at a time.
    GULLY_BITS = 0xffff
};
enum { GULLY_LINE = -12, PEGS = 3, BORROWED = 5, SHEET_DOWN = 900, TUCKED_UP = 170 };
#define SHEET_REACH 3.4f
extern const Point washLines[PEGS];
extern const CryptWall gullyWalls[];
extern const int gullyWallCount;
