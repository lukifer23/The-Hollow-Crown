#pragma once
#include "lake.h"
#include "pans.h"

// Hushwater, the town beside the sleeper. Everybody whispers, and on purpose.
// They have hummed it to sleep in shifts for three hundred winters. Off to one
// side are the rooms the palace took the light from. Nobody has to go in there.
enum {
    ENTERED_DEEP = 1,
    MET_NOD = 2,
    MET_TUCK = 4,
    HUNG_PANS = 8,
    KNOWS_GLOW = 16, // Tuck's lesson. Cup your hands, and think of a window.
    LIT_LAKE = 32,
    READ_LETTERS = 64, // Forty-one of them, all very polite
    ENTERED_PILLOW = 128,
    MET_EIDER = 256,
    SANG_LOW = 512, // The sleeper turned over, and nobody woke up.
    TOLD_NOD = 1024,
    READ_STEPS = 2048, // Seven doorsteps
    READ_UNLIT = 1 << 12, // The sign comes first. The second try goes in.
    ENTERED_UNLIT = 1 << 13,
    SAW_DIMLING = 1 << 14,
    SAW_SNUFFER = 1 << 15,
    SAW_BIG_DIM = 1 << 16,
    BEAT_DIMLING = 1 << 17,
    BEAT_SNUFFER = 1 << 18,
    BEAT_BIG_DIM = 1 << 19,
    LANTERN_HOARD = 1 << 20,
    BLANKET_HOARD = 1 << 21,
    SPARE_LIGHT = 1 << 22, // Glow lasts half as long again.
    READ_CHALK = 1 << 23,
    NICHE_FIND = 1 << 24, // Behind the dark crystal in the listening mine
    SAW_SEA = 1 << 25,
    DEEP_BITS = (1 << 26) - 1
};
#define LAKE_Z 2.4f
#define LAKE_R 5.2f
enum { KITCHEN_NEST = 1 }; // Midnight Kitchen in deepWalls
extern const CryptWall deepWalls[], pillowWalls[], unlitWalls[];
extern const Point townLamps[], pillowLamps[];
enum { TOWN_LAMPS = 6, PILLOW_LAMPS = 3 };
extern const int deepWallCount, pillowWallCount, unlitWallCount;
// Six crystals in the unlit rooms. They wake for a while when somebody comes
// close, so the dark can always be answered without any magic at all.
enum { WAKERS = 6, AWAKE_TICKS = 330, DOZE_TICKS = 150 };
extern const Point wakers[WAKERS];
enum { UNLIT_LINE = -14, BLOTS = 15 };

// Glow. A round of light that stays with you. Shadows in it are only shadows.
enum { GLOW_COST = 16, GLOW_CONTACT = 13, GLOW_TICKS = 420, DAZZLE = 44 };
#define GLOW_REACH 5.4f
#define WAKER_REACH 4.8f

typedef struct {
    int round, state, hook, holding, from, moves, wait, clang; // holding is a pan plus one
    bool help;
} PanPanel;
typedef struct {
    int round, state, at, touches, wait;
    bool help;
} LakePanel;
// Hum while the sleeper breathes out, stop while it breathes in. A line that
// comes out short is simply hummed again, and after two of those Eider helps.
enum { LOW_LINES = 5, LONG_OUT = 150, LONG_IN = 100, HUM_NEED = 90, HUM_HELPED = 24 };
typedef struct {
    int line, clock, hum, tries, done, missed;
    bool humming;
    float out, eye; // Eased for the picture
} SongPanel;
bool sleeperOut(const SongPanel *t);
int humNeeded(const SongPanel *t);
bool validDeep(const Save *p);
bool deepOpen(const Save *p, int site);
