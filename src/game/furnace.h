#pragma once

// One record for the First Furnace. All three repairs can be prepared.
// Only the east wheel can commit one. The old float is on its hook when
// its displacement from the far right corner is 19.
enum {
    TO_THE_WORKS = 1u,
    MET_MALKA = 1u << 1,
    THREE_COLD = 1u << 2,
    TWO_WARM = 1u << 3,
    LOAD_DIVERTED = 1u << 4,
    LOAD_STRUCK = 1u << 5,
    LOAD_CLEAR = LOAD_DIVERTED | LOAD_STRUCK,
    TRUE_TEMPER = 1u << 6,
    FIRST_JAW = 1u << 7,
    TWIN_JAWS = 1u << 8,
    SAW_STORE = 1u << 9,
    MET_RUSK = 1u << 10,
    DRIFT_STEP = 1u << 11,
    DRIFT_BITS = DRIFT_STEP * 31,
    SAW_BEDS = 1u << 16,
    FOUND_SEAM = 1u << 17,
    WEST_CUT = 1u << 18,
    EAST_CUT = 1u << 20,
    CHANNEL_CUT = 1u << 22,
    WHEEL_STEP = 1u << 23,
    WHEEL_BITS = WHEEL_STEP * 3,
    FURNACE_BITS = (WHEEL_STEP << 2) - 1
};
enum Repair { NO_WHEEL, NEW_JAWS, OLD_FLOAT, OPEN_SEAM };
enum FurnacePage {
    STOVE_TRY,
    STOVE_COLD,
    STOVE_DONE,
    DIVIDE_TRY,
    DIVIDE_DONE,
    RAM_SIGN,
    RAM_RUN,
    RAM_PAUSE,
    RAM_LOST,
    RAM_CLEAR,
    JIG_HEAT,
    JIG_PAUSE,
    JIG_READY,
    DRIFT_PANEL,
    DRIFT_DONE,
    PETAL_DIAL,
    SEAM_OPEN,
    WHEEL_PICK,
    WHEEL_CONFIRM,
    WHEEL_DONE,
    WORK_ROTA
};
enum { RAM_LIFT, RAM_FALL, RAM_REBOUND, RAM_EXPOSED, RAM_REST };
enum { DRIFT_HOME = 19, IRON_BANDS = 3, RAM_BOIL = 600 };
typedef struct {
    float x, z, dx, dz, heading, stride, pace, tx, tz;
    int tick, length, stage, beat, lives, broken, heat, cue, fade;
    int guard, evade, lash, delay, draw, spark, stun, bow;
    int spell, cast, recover, chill, flare, vine, ward;
    int helper, age, steam;
    bool spoiled, parried;
} Triphammer;
typedef struct {
    int site, mode, row, age, tick, value, prev;
    bool advice, answer, slow;
    Triphammer ram;
} Furnace;
