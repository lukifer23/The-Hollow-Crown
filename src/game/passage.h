#pragma once
// North by Soup. The casebook owns the order of the first ten bits.
// A watch can be retried. The log remembers each stretch of open water.
enum BearingNote {
    WAX_WHEEL,
    TWIN_BEACONS,
    STUCK_PIN,
    SPOON_MARKS,
    MEAL_LOG,
    SHAFT_RAIL,
    BEARING_NOTES
};
enum {
    KEPT_COURSE = 1 << 7,
    IRON_DRAW = 1 << 8,
    SUPPER_BELL = 1 << 9,
    WATCH_LINKS = KEPT_COURSE | IRON_DRAW | SUPPER_BELL,
    RIGGED = 1 << 10,
    FED_CREW = 1 << 11,
    ADRIFT = 1 << 12,
    GUESSED_WEIGHT = 1 << 13,
    NEEDLE_TEST = 1 << 14,
    TRUE_NORTH = 1 << 15,
    BOW_COMPASS = 1 << 16,
    ROUND_SPIT = 1 << 17,
    FIRST_VOYAGE = 1 << 18,
    WATCH_STAR = 1 << 19,
    PIE_BOAT = 1 << 20,
    GREEN_BOAT = 1 << 21,
    BRIM_REMEMBERS = 1 << 22,
    PLUM_REMEMBERS = 1 << 23,
    SAILOR_STORY = 1 << 24, // One place at the table for each of Brim's suppers
    ALL_STORIES_AT_SEA = 7 * SAILOR_STORY,
    PASSAGE_BITS = (1u << 27) - 1u
};
enum ShipStation {
    SEA_SIGN,
    SEA_MANIFEST,
    SEA_HALYARDS,
    SEA_STEW,
    SEA_DISH,
    SEA_READY,
    SEA_HELM,
    SEA_RUN,
    SEA_STOP,
    SEA_RESULT,
    SEA_REPORT,
    SEA_LEAVE,
    SEA_LIFT,
    SEA_CHANGE,
    SEA_TESTED,
    SEA_SET,
    SEA_NORTH,
    SEA_HOME,
    SEA_TABLE
};
enum { BUOY_COUNT = 4, SEA_PACE = 135, SEA_TRIM = 2, SEA_BREADTH = 4, SEA_TASTES = 5 };
typedef struct {
    int mode, choice, age, sign, error, until;
    float keel;
    int leg, mark, course, trim, step, start, misses, rest;
    int recipe, load, trial, brick, height;
    bool slow, first, waited;
} ShipWatch;
