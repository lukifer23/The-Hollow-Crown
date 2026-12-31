#pragma once

// Three independent lessons. The three jams on the other hand are in
// order. Each one remembers which side of the mill the traveler used.
enum {
    ENTERED_GLASS = 1,
    MET_CRESS = 2,
    TUB_LESSON = 4,
    PAN_LESSON = 8,
    BED_LESSON = 16,
    SCHOOL_LESSONS = TUB_LESSON | PAN_LESSON | BED_LESSON,
    LONG_FROST = 32,
    BRIEF_GLOW = 64,
    ROOT_REACH = 128,
    CUFF_RUNE = 256,
    CUFF_INLAY = 3 * CUFF_RUNE,
    HAS_CUFF = 1024,
    OPEN_RUN = 2048,
    OPEN_RUNS = 7 * OPEN_RUN,
    SHELL_WIN = 16384,
    SHELL_WINS = 7 * SHELL_WIN,
    WILLOW_ROOTS = 1 << 17,
    WATER_RIGHT = 1 << 18,
    VALVE_GLASS = 1 << 19,
    SAW_FOOTING = 1 << 20,
    FOUND_PIP = 1 << 21,
    APPLE_TREE = 1 << 22,
    JOSS_AFTER = 1 << 23,
    TUCK_AFTER = 1 << 24,
    TEASEL_AFTER = 1 << 25,
    WON_WHIRL = 1 << 26,
    SCHOOL_MASK = (1 << 27) - 1
};
enum { ICE_HAND, BRIGHT_HAND, GREEN_HAND, HANDS };
enum { ROOT_COST = 18, CUFF_DELAY = 300, ROOT_TIME = 165, WARD_TIME = 150, VENT_TIME = 240 };
static inline int runsOpen(unsigned k) {
    return __builtin_popcount(k & OPEN_RUNS);
}
static inline int cuffHand(unsigned k) {
    return (int)((k & CUFF_INLAY) / CUFF_RUNE) - 1;
}
static inline bool handLearned(unsigned k, int hand) {
    return (unsigned)hand < HANDS && (k & (TUB_LESSON << hand));
}
static inline int raceHand(int round) {
    return round == 0 ? BRIGHT_HAND : round == 1 ? ICE_HAND : GREEN_HAND;
}

typedef struct {
    int cooldown, roots, shelter, vent, beacon, sap, spark, ice;
    float x, z, bx, bz;
    int shaft, shaftDelay;
    float sx, sz;
} Casts;
enum {
    MILL_WELCOME,
    MILL_LESSON,
    MILL_PUZZLE,
    MILL_LEARNED,
    MILL_CHOICE,
    MILL_BENCH,
    MILL_BIND,
    MILL_APPLIED,
    MILL_MENDED,
    MILL_ANSWER,
    MILL_RETURN,
    MILL_ROUND,
    MILL_DUEL,
    MILL_REST,
    MILL_HOLD,
    MILL_PRACTICE,
    MILL_NOTES
};
enum { WATER_ROWS = 7, GLASS_EDGE = 6, GLASS_CELLS = GLASS_EDGE * GLASS_EDGE, PAN_COUNT = 6 };
typedef struct {
    int mode, row, age, hand, message, hint, practice, step, at, move[WATER_ROWS], mirrors;
    int record[WATER_ROWS + 1];
    int earned, coins;
    bool race, done, awarded, bench;
} Millrace;
typedef struct {
    int show[GLASS_CELLS], face[GLASS_CELLS], count, last;
    bool lit;
} Beam;
int runLength(const Millrace *m);
int millCurrent(int row);
int flowAt(const Millrace *m, int row);
int stakesAt(const Millrace *m, int row);
enum { RILL_OPEN, RILL_POST, RILL_DRY, RILL_END, RILL_BANK };
int rillAim(const Millrace *m, int row, int at, int button);
int rillBlock(const Millrace *m, int row, int lane);
int poolAt(const Millrace *m, int row);
int rillFlag(const Millrace *m);
int mirrorCell(const Millrace *m, int i);
int mirrorCount(const Millrace *m);
void millBeam(const Millrace *m, Beam *b);
int mirrorHint(const Millrace *m);
int millHint(const Millrace *m);
void millStart(Millrace *m);
void millTry(Millrace *m, int h);
const char *handName(int hand);
const char *millGuide(const Millrace *m);
enum { WHORL_CIRCLE, WHORL_TELL, WHORL_CHARGE, WHORL_OPEN, WHORL_REST, WHORL_TURN };
enum {
    WHIRL_NONE,
    WHIRL_HIT,
    WHIRL_GUARD,
    WHIRL_MISS,
    WHIRL_EDGE,
    WHIRL_LATE,
    WHIRL_RUNE,
    WHIRL_WRONG,
    WHIRL_WAIT,
    WHIRL_EARLY,
    WHIRL_PARRY,
    WHIRL_STRIKE,
    WHIRL_FAR,
    WHIRL_DODGE,
    WHIRL_TIRED
};
typedef struct {
    int round, age, state, duration, clock, turn, life, energy, guard, hurt, blink, dodge, spell,
        delay, rune, hits, swing, recoil, kind, message, left, hand, spin, grip, spark;
    float x, z, sx, sz, tx, tz, ax, az, dx, dz, yaw, heading, feet;
    bool success, parried, returning, spent, repeat, room;
} Whorl;
// The chalk line marks the water he needs to make his next turn.
#define WHORL_SPACE 3.34f
bool whirlSide(const Whorl *w);
bool whorlReady(const Whorl *w);
const char *whorlMessage(const Whorl *w);
