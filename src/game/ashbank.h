#pragma once
#include <stdbool.h>

// The Bread That Wouldn't Rise. Nothing on the open road attacks by
// surprise. Save the three taps, never an attack, spent ward or hot pipe.
enum {
    FOUND_ASHBANK = 1,
    MET_WINNOW = 2,
    MET_LINT = 4,
    SOOT_RING = 8,
    READ_CROWN = 16,
    OVEN_COLD = 32,
    FOUND_CUT = 64,
    MET_SENNET = 128,
    FEED_LEFT = 256,
    FEED_RIGHT = 1024,
    LOW_BRIDGE = 4096,
    FEEDS = 3 * (FEED_LEFT | FEED_RIGHT) | LOW_BRIDGE,
    WICK_LIT = 8192,
    BASKET_READY = 16384,
    COURAGE_ROAD = 32768,
    COURAGE_COVER = 65536,
    MAIL_THROUGH = COURAGE_ROAD | COURAGE_COVER,
    BREAD_RISEN = 1 << 17,
    BAKER_RING = 1 << 18,
    ONDRA_RING = 1 << 19,
    FIRST_CRUST = 1 << 20,
    CLEAN_RUN = 1 << 21,
    TRIED_ROAD = 1 << 22,
    STOOD_WATCH = 1 << 23,
    ASHBANK_BITS = (STOOD_WATCH << 1) - 1
};
enum {
    ASH_LOOK,
    ASH_WAIT,
    ASH_MIX,
    ASH_POLISH,
    ASH_LEVER,
    ASH_POST,
    ASH_LESSON,
    ASH_RUN,
    ASH_HOLD,
    ASH_LOST,
    ASH_WON,
    ASH_RETURN,
    ASH_OVEN,
    ASH_LOAF
};
enum { HOUND_WALK, HOUND_LOCK, HOUND_RUN, HOUND_BREATHE, HOUND_OPEN, HOUND_ARC };
enum { ASH_BELL = 18 * 60, DAWN_STOVE = 6 * 60, HOUND_NAILS = 3 };
typedef struct {
    float x, z, heading, stride, pace, dx, dz;
    float dogX, dogZ, face, targetX, targetZ, fromX, fromZ, trail;
    int age, state, clock, round, lives, tins, nails;
    int guard, draw, dodge, delay, swung, bolt, flash, stun, safe;
    int frost, glow, vine, cast, cool, spark, ward, helper, wind, school;
    int memo, notice;
    bool intercepted, cracked, scorch;
} Turnspit;
typedef struct {
    int site, mode, row, age, card;
    unsigned preview;
    Turnspit dog;
} Bakehouse;
