#pragma once

// The Map That Rang. Always keep a dry route over both rivers. No
// visitor, follower or old save depends on temporary footing here.
enum { RAIN_WIDTH = 30, RAIN_DEPTH = 36, RAIN_STATIONS = 3, BELL_PAIRS = 3 };
enum {
    SAILED_EAST = 1,
    FERRY_SHEET = 2,
    MOTH_BANK = 4,
    FAN_BANK = 8,
    IBIS_BANK = 16,
    TALL_CHART = MOTH_BANK | FAN_BANK | IBIS_BANK,
    MOTH_WRAP = 32,
    FAN_WRAP = 64,
    IBIS_WRAP = 128,
    THREE_MUFFLES = MOTH_WRAP | FAN_WRAP | IBIS_WRAP,
    CAUGHT_ECHO = 256,
    NEW_CHANNEL = 512,
    FERRY_HOME = 1024,
    POD_FOUND = 2048,
    POD_BOUGHT = 4096,
    RESIN_SHOES = 8192,
    SHOES_ON = 16384,
    MAP_POSTED = 32768,
    RINGER_STAR = 65536,
    RETURN_CARGO = 131072,
    PINDA_POST = 262144,
    VINE_PATH = 524288,
    SAW_BEACON = 1048576,
    FROST_STONE = 2097152,
    TIDE_LESSON = 1u << 22,
    FAST_KNOT = 1u << 23,
    SLIP_KNOT = 1u << 24,
    TIDE_KNOT = FAST_KNOT | SLIP_KNOT,
    RAIN_BITS = (1u << 25) - 1
};
enum { LINE_UP = 1, LINE_RIGHT = 2, LINE_DOWN = 4, LINE_LEFT = 8, RIVER_SPAN = 5 };
enum RainPage {
    RAIN_OUT,
    RAIN_BACK,
    RAIN_ASK,
    RAIN_STORY,
    RAIN_CHART,
    RAIN_LINE,
    RAIN_LEGEND,
    RAIN_GATE,
    RAIN_ROPES,
    RAIN_LISTEN,
    RAIN_MARCH,
    RAIN_STOP,
    RAIN_KNOCKED,
    RAIN_REST,
    RAIN_HOME,
    RAIN_POST,
    RAIN_BASKET,
    RAIN_COAT,
    RAIN_PAY,
    RAIN_BENCH,
    RAIN_STAIRWAY,
    RAIN_STONE,
    RAIN_KNOTS,
    RAIN_TRY
};
enum DrumMessage {
    DRY_FEET,
    LOST_FOOT,
    TOO_EARLY,
    WAIT_FOR_BRASS,
    MISSED_BRASS,
    NIPPED,
    SHIELD_HELD,
    BELL_CAUGHT,
    LEARN_FIRST,
    TOO_SOON,
    HOLD_STRING,
    VINE_HELD,
    CUFF_CAUGHT,
    ICE_DOWN,
    LIGHT_UP,
    ROOT_UP,
    PUP_WARN,
    SKIMMED
};
enum PulseStep { DRUM_LOOK, DRUM_SWEEP, DRUM_REACH, DRUM_LIFT, DRUM_ECHO, DRUM_LAND, DRUM_RESET };
typedef struct {
    int mode, age, pick, place, read, back, view, blink;
    int row, tile[3], ear, score, message;
    bool book;
} Rainbook;

// Transient. Leaving the floor, returning to title or losing power
// puts the traveler back by the gong. Never save a swing.
typedef struct {
    float x, z, face, dx, dz;
    int step, beat, length, round, cycle, lives, hits;
    int guard, swung, delay, miss, stun, dodge, safe, draw, bolt;
    int frost, glow, roots, cast, cool, lash, parry, phase;
    int assist, advice, text, caught;
    float stride, pace, heading;
    bool guarded, rescued;
} Tambour;

typedef struct {
    float x, z, r;
} RainTree;
