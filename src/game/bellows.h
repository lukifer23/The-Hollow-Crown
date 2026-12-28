#pragma once
#include <stdbool.h>

// The Road That Breathes. A stopped traveller keeps the dispatch, the
// hinges and the weights. A gust or a leap never survives a return trip.
enum {
    GREY_ARRIVAL = 1,
    MET_PELLEN = 2,
    SOUTH_SCREEN = 4,
    NORTH_SCREEN = 8,
    DEAD_FIRE = 16,
    KETTLE_FAR = 32,
    OPENED_PACK = 64,
    MISLED_PACK = 128,
    HELD_PACK = 256,
    PASS_FREE = MISLED_PACK | HELD_PACK,
    SEEN_BELLOWS = 512,
    MET_NERIS = 1024,
    SEEN_UPPER = 2048,
    LEFT_MASS = 4096,
    RIGHT_MASS = 16384,
    MASS_BITS = (LEFT_MASS | RIGHT_MASS) * 3,
    HEART_DOWN = 65536,
    HEART_UP = 131072,
    BOTH_HEARTS = HEART_UP | HEART_DOWN,
    SAW_RETURN = 1 << 18,
    SHORT_LIFT = 1 << 19,
    BOX_OPEN = 1 << 20,
    GREY_RETURN = 1 << 21,
    LEFT_LETTER = 1 << 22,
    FAST_BELLOWS = 1 << 23,
    DRY_SATCHEL = 1 << 24,
    CLEAR_GUARD = 1 << 25,
    BELL_BITS = CLEAR_GUARD * 2 - 1
};
enum {
    GREY_INTRO,
    GREY_FIRE,
    GREY_BOARD,
    GREY_GATE,
    GREY_RUN,
    GREY_PAUSE,
    GREY_LOST,
    GREY_WIN,
    GREY_WEIGHT,
    GREY_GAUGE,
    GREY_STAMP,
    GREY_THANKS
};
enum { MARTEN_CIRCLE, MARTEN_CROUCH, MARTEN_LEAP, MARTEN_LAND };
typedef struct {
    float x, z, fromX, fromZ, toX, toZ, face;
    int action, tick, warning;
    bool turned;
} Marten;
typedef struct {
    Marten pair[2];
    float x, z, dx, dz, heading, pace, stride;
    int age, stage, lives, rest, stun, guard, lash, draw, dodge, cool, ward, spark, frost, cast;
    int glow, root, school, bow, target;
    float rootX, rootZ;
    int advice, fade, delay, helper;
    bool stained;
} GreyHold;
typedef struct {
    int mode, site, age, row;
    int wind, grace, pressure;
    // A fresh thread lasts two sweeps of ash. Neither end owns an item.
    int thread, spool;
    bool cleanRun;
    unsigned preview;
    bool advice;
    GreyHold hold;
} WoodPost;

enum { NEEDLE_SPAN = 2 * 684 };
