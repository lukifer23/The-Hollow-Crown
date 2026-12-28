#pragma once
#include "rail.h"
#include "watchfire.h"

// The House of Winter. One word of permanent state. The line starts at
// the repaired wheel. Count the extra fires ABOVE one in the other two
// flues. The first room always has the remainder of six.
enum {
    INTO_COURT = 1u,
    FLUE_STEP = 1u << 1,
    FLUE_STATE = 15u * FLUE_STEP,
    FIRES_EVEN = 5u * FLUE_STEP,
    DOWN_PLUMB = 1u << 5,
    PLUMMET = 1u << 6,
    LOW_STEP = 1u << 7,
    HIGH_STEP = 1u << 9,
    SCORE_STEP = 1u << 11,
    SCORE_STATE = 127u * SCORE_STEP,
    FIRST_GEAR = 1u << 18,
    LAST_GEAR = 1u << 19,
    SEEN_TABLE = 1u << 20,
    STREET_FIRES = 1u << 21,
    WATCHED_FIRE = 1u << 22,
    FAMILY_FIRE = STREET_FIRES | WATCHED_FIRE,
    PLATE_STEP = 1u << 23,
    DAWN_PLATE = 3u * PLATE_STEP,
    PALACE_BITS = (PLATE_STEP << 2) - 1
};
enum { GEAR_STOPPED, BY_CREWS, BY_GLOVE };
static inline int palaceMethod(unsigned k, bool upper) {
    return (k / (upper ? HIGH_STEP : LOW_STEP)) & 3;
}

enum { BEAT_TIME = 20 };
// During a wind-up the last cuff can still be struck. Once the new
// gauntlet drops both plates are closed.
enum { AIM_GLOVE, DROP_GLOVE, RESET_GLOVE };
enum { HOT_GLOVE = 240 };
enum {
    UNDER_GLASS,
    MOVE_FIRE,
    TAKE_PLUMB,
    CREW_TABLE,
    CREW_RESULT,
    SIGNED_RAIL,
    GLOVE_FIGHT,
    GLOVE_BREAK,
    GLOVE_LOST,
    GEAR_TURNS,
    LAST_ORDER,
    QUEENS_ACCOUNT,
    HEAR_STREET,
    HEAR_WATCH,
    HEAR_BOTH,
    SIGN_SETTLEMENT,
    CARRY_KEYS,
    FIRST_SEAT,
    PASS_BREAD,
    AFTER_BREAD,
    DAY_SERVICE,
    WHITE_RULES,
    WHITE_RUN,
    WHITE_ERASE,
    WHITE_HELP,
    WATCH_RESULT,
    WATCH_MARKS,
    BELL_FOUNDRY,
    FRAME_BENCH
};

typedef struct {
    int mode, site, age, row, result, emberTicks;
    unsigned char advice;
    RailFight rail;
    int target, root, last, opening, shaft;
    bool mirror;
    RailLesson lesson;
} Palace;
