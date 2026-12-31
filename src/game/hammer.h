#pragma once

// Permanently paid work and the current settings are independent.
// Only the selected settings and the two worn marks go in the spare roll.
enum {
    LIMB = 1,
    LIMB_MASK = 3,
    PAID_LIMBS = 4,
    ARROW_GLASS = 8,
    ARROW_LIGHT = 16,
    TALLA_SENT = 32,
    HEARD_HAMMER = 64,
    BRAKED_HAMMER = 128,
    CAUGHT_HAMMER = 256,
    CLEAN_HAMMER = 512,
    HAMMER_HOME = 1024,
    HAMMER_MASK = 2047
};
enum {
    LONG_ROLL = 1u << 23, // Longwatch is the sword in the other roll
    ROLL_MASK = (1u << 24) - 1,
    ROLL_HANDS = LONG_FROST | BRIEF_GLOW | ROOT_REACH | CUFF_INLAY,
    MEND_HAMMER = BRAKED_HAMMER | CAUGHT_HAMMER,
    TALLA_READ = 2048,
    DOT_READ = 4096,
    WORK_BITS = HAMMER_MASK | TALLA_READ | DOT_READ
};
enum { ASH_BOW, WILLOW_BOW, HORN_BOW, LIMBS };
enum { ROLL_XP = 2500, LIMB_COST = 8, SHAFT_TIME = 210, SHAFT_DELAY = 360 };
enum {
    BENCH_CARD,
    BENCH_ORDER,
    BENCH_PAY,
    BENCH_TRY,
    BENCH_TALE,
    BENCH_REPLY,
    BENCH_ROLL,
    BENCH_SWAP,
    BENCH_WRITE,
    BENCH_UNDO,
    FLOOR_CHOICE,
    FLOOR_RULES,
    FLOOR_FIGHT,
    FLOOR_ROUTE,
    FLOOR_REST,
    FLOOR_RESULT
};
enum { TREAD_WARN, TREAD_FALL, TREAD_OPEN, TREAD_BACK, TREAD_LOCK };
enum {
    WORK_DONE = 1,
    WORK_TIED,
    WORK_CHANGED,
    WORK_FORGOT,
    WORK_SHORT,
    WORK_SAME,
    WORK_EARLY,
    WORK_CLOSE,
    WORK_AIM,
    WORK_MISSED,
    WORK_LATE,
    WORK_GUARD,
    WORK_BLOCK,
    WORK_MOVE,
    WORK_CATCH,
    WORK_BREAK,
    WORK_BRAKED,
    WORK_PAW,
    WORK_ROUTE,
    WORK_WIND,
    WORK_LOW,
    WORK_STEP,
    WORK_REST,
    WORK_ICE,
    WORK_WAIT,
    WORK_FLASH,
    WORK_GOOD
};
enum { TREAD_BEATS = 3, TREAD_POSTS = 3, TREAD_FLIGHT = 11 };
#define TREAD_WIDTH 2.42f
#define TREAD_EDGE 3.38f
#define TREAD_LATCH 2.45f
#define TREAD_RAIL (-2.68f)
#define TREAD_HOME (-3.05f)
typedef struct {
    int mode, prev, row, choice, note, until, age, page;
    // The loose hammer and the maintenance walk share the same three
    // treadles. Positions, springs and practice efforts never enter a save.
    int phase, duration, clock, side, lane, lives, step, time, turn, rest;
    int recoil, dodge, block, guard, cool, draw, arrow, latch, wheel;
    int cog, spark, brake, bolt, stop, frost;
    float x, z, yaw, ax, az, dx, dz, stride;
    bool hit, won, fighting, shield, moved, claimed, blank;
} Workshop;
