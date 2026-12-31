#pragma once

// The Captain's best cap has six gold feathers. She keeps whatever worked
// last, and starts next time with the thing you like best.
enum {
    CAP_READ = 1, HELD_FLOOR = 2, CALLED_FLOOR = 4, TICK_READ = 8,
    HABIT_STEP = 16, HABIT_BITS = 7 * HABIT_STEP, RIVAL_BITS = 127
};
enum { NO_HABIT, BY_CUT, BY_ANSWER, BY_ARROW, BY_SPARK, BY_MAUL, HABITS_KNOWN };
enum { CAP_FEATHERS = 6, RIVAL_BREATHS = 3, PAIRS_FROM = 4, SHORT_WING = 38, HELD_WING = 20, HOLD_AT = 16,
       TICK_GUARD = 30, TICK_PERFECT = 11, TICK_MOVE = 14 };
#define TICK_SIZE .46f
#define TICK_X .1f
#define TICK_Z -1.05f
