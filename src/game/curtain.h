#pragma once

// The diver always has a line to the shore. Keep the traveler dry in
// both save banks, even when they find something far below the surface.
// A catch stays open whether it was sung open or worked from the wings.
enum {
    TOOK_HOOD = 1,
    REED_SPOOL = 2,
    PAID_SPOOL = 4,
    HAS_SPOOL = REED_SPOOL | PAID_SPOOL,
    PROMPT_CARD = 8,
    LIFELINE = 16,
    SAW_STAGE = 32,
    SAW_SIGN = 64,
    LAMP_UP = 128, // Three catches, in order
    LAMPS_UP = 7 * LAMP_UP,
    CUT_CHAIN = 1024, // One mark for each released under attack
    CUT_CHAINS = 7 * CUT_CHAIN,
    LAST_SEAT = 8192,
    TOOK_SEAT = 16384,
    GAVE_SHOW = 32768,
    RILL_THANKS = 65536,
    RUE_THANKS = 131072,
    REED_THANKS = 262144,
    SAW_COUNTER = 524288,
    SHUNT_SHIFT = 20, // Five quarter-turns on the current board
    SHUNT_BITS = 1023 << SHUNT_SHIFT,
    SINGER_BADGE = 1u << 30,
    THEATER_MASK = 0x7fffffff
};
enum { HOUSE_CATCHES = 3, ELBOWS = 5, SPOOL_PRICE = 7 };
enum {
    HOOD_PAGE,
    SPOOL_PAGE,
    SPOOL_CONFIRM,
    SPOOL_RECEIPT,
    THREAD_LINE,
    BELOW_WATER,
    DIVER_FOUND,
    SURFACE_LINE,
    STAGE_LANDING,
    STAGE_BILL,
    STAGE_RULES,
    STAGE_PIPES,
    STAGE_FIGHT,
    STAGE_WIN,
    STAGE_REST,
    STAGE_STOP,
    STAGE_CHAIR,
    STAGE_BOW,
    STAGE_ENCORE,
    STAGE_RILL
};
enum { DOWN_WIRE, DOWN_THEATER, DOWN_SCRIPT, DIVE_GOALS };
typedef struct {
    float x, z, depth;
    const char *name;
} DiveGoal;
extern const DiveGoal diveGoals[DIVE_GOALS];
typedef struct {
    float x, z, w, d, top;
} SunkenBlock;
extern const SunkenBlock ruins[];
extern const int ruinCount;
bool swimClear(float x, float z, float depth);
float greenCurrent(float z, float depth);
typedef struct {
    int mode, row, age, time, previous, chosen, turn, message, hold;
    float x, z, depth, side, swim, sink, face, kick;
    // Presentation only. Both freeze while considering the return to the surface.
    float pitch, pull;
} GreenWater;
bool canHook(const GreenWater *d);

enum { FIN_RISE, FIN_DRAG, FIN_BREATH, FIN_LASH, FIN_SWEEP, FIN_DASH, FIN_REST, FIN_WIN };
enum {
    WARN_NONE,
    WARN_CLOSER,
    WARN_DODGE,
    WARN_BREATH,
    WARN_COOLDOWN,
    WARN_HIT,
    WARN_CATCH,
    WARN_PILLAR,
    WARN_SPENT,
    WARN_LOW,
    WARN_STEADY
};
typedef struct {
    int state, age, length, move, turn, lives, grit, charge, recover, reel, dodge, shield, hurt,
        warning, notice, last, hits;
    float x, z, face, fx, fz, heading, fromX, fromZ, endX, endZ, dx, dz, step;
    bool braced, blocked, cut, clean, exposed, swung;
} Singer;
static inline int houseRound(unsigned k) {
    return __builtin_popcount(k & LAMPS_UP);
}
static inline int wingSetting(unsigned k, int i) {
    return (k >> (SHUNT_SHIFT + 2 * i)) & 3;
}
enum { STAGE_GRID = 4, HOUSE_TILES = 16 };
typedef struct {
    int source, outlet, hot, cursor, through, mask[HOUSE_TILES], next[HOUSE_TILES];
    bool works;
} WaterPath;
int hingeAt(int round, int i);
void stageWater(unsigned k, WaterPath *path);
int stageHint(unsigned k);
int lacingTurn(int turn);
const char *finWarning(int n);
int finLength(int round, int state);
float finReach(int id);
bool safeAtPillar(float x, float z, float tx, float tz);
