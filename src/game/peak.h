#pragma once
#include <stdbool.h>

// The Grumbling Peak. There's a storm on a mountain, and it's growing, and it'll
// come down on Hearthvale if nobody breaks it. Five squalls feed it. You can
// break them with your dragon's breath, or hold steady beside them till they
// blow themselves out. Neither's the better way. It's dangerous, and it ought to
// feel it, but it's your dragon who decides: when they've had enough, you both
// go down to the hill to rest, and everything you've broken stays broken.
enum { MUTTERS = 5, PATIENCE = 5, HAILSTONES = 8, PUFFS_OUT = 4, BOOM_ROUNDS = 3, COUNTS = 3, COUNT_MOST = 6 };
enum { HOWL_WIND, RAKE_TILES, HARROW_ICE, FLINT_SPARK, TATTER_TWIST, SQUALL_KINDS };
_Static_assert((int)SQUALL_KINDS == (int)MUTTERS, "Every squall needs a warning and a pattern");
enum { // p->peak
    PEAK_ASKED = 1,
    MUTTER_DONE = 2,       // One each
    MUTTER_KINDLY = 64,    // The same, if you rode it out
    SAW_PEAK = 1 << 11,
    BOOM_CALM = 1 << 12,
    BOOM_KINDLY = 1 << 13,
    PEAK_TOLD = 1 << 14,
    PEAK_BITS = (1 << 15) - 1
};
enum { EVERY_MUTTER = MUTTER_DONE * ((1 << MUTTERS) - 1) };
enum { AT_BOOM = MUTTERS, AT_PEAK_HOME, PEAK_GOALS };
enum { BOOM_REST, BOOM_GATHER, BOOM_RING }; // What the storm's doing
enum { BY_HAIL, BY_BOLT, BY_RING };
enum { REST_FOR = 230, GATHER_FOR = 110, RING_FOR = 260, MUTTER_WAIT = 160, STONE_LASTS = 250, PUFF_LASTS = 80, COUNT_FLASH = 50, COUNT_BEAT = 60, COUNT_BANG = 50, RING_GAP = 95, GONE_FOR = 110, BREATH_FOR = 26, RILED_FOR = 600, BOLT_LASTS = 34 };
#define BOLT_WIDE 4.2f
#define PEAK_WIDE 78
typedef struct {
    float x, y, z, u, v, w;
    int left;
} Flying; // A hailstone, or a breath of whatever they breathe
typedef struct {
    const char *name, *cross, *better, *puffed;
} Mutter;
// What it's like beside it, how it ends if you stay, and how it ends if you don't
extern const Mutter mutters[MUTTERS];
extern const float boomHome[3], peakHeaps[][4];
enum { PEAK_HEAPS = 9 };
// None of this is saved, except by stopping one of them.
typedef struct {
    bool here;
    int goal, pips, ouch, wait[MUTTERS], hurt[MUTTERS], hits, round, act, clock;
    Flying hail[HAILSTONES], puff[PUFFS_OUT];
    // Mark the target before firing. No tracking after the warning.
    struct {
        float x, y, z;
        int ticks;
    } aim[MUTTERS];
    unsigned char source[HAILSTONES];
    int go, beat, say, nearly, right; // Counting the thunder
    int gone[MUTTERS];                // Coming apart
    int bolt, brew, by;               // Lightning, and what hit you
    int breath, riled;                // Till the next one, and how long it'll remember the last
    float boltX, boltZ;
    int golden;                       // How long it's been over
    float light;                      // From dark to gold
} PeakTrip;
