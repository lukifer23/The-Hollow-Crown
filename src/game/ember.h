#pragma once
#include "carts.h"
#include "heat.h"

// Emberfall, the smiths' town inside the White Spine, and what they hear when
// they put a cup to the wall. The mountain is alive, it is sore, and it was
// never cross with anybody. Past the red sign the old palace machines are still
// digging, and nobody has to go in there.
enum {
    ENTERED_EMBER = 1,
    MET_ONDRA = 2,
    LIT_FORGE = 4,       // Three colors, from the big bellows
    MET_NUB = 8,
    ENTERED_MINE = 16,   // The lift runs on the forge's steam.
    SET_CARTS = 32,      // The bridge sits level.
    MET_SHALE = 64,
    HEARD_MOUNTAIN = 128,
    READ_DRILL = 256,    // Whose machine it was, and what it was told
    HAVE_TONGS = 512,
    PULLED_SPLINTER = 1024,
    TOLD_ONDRA = 2048,
    READ_WORKINGS = 1 << 12, // The sign comes first. The second try goes in.
    ENTERED_WORKINGS = 1 << 13,
    SAW_CLINKER = 1 << 14,
    SAW_HUFFER = 1 << 15,
    SAW_COLOSSUS = 1 << 16,
    BEAT_CLINKER = 1 << 17,
    BEAT_HUFFER = 1 << 18,
    BEAT_COLOSSUS = 1 << 19,
    CLINKER_HOARD = 1 << 20,
    TOOL_HOARD = 1 << 21,
    WARM_STONE = 1 << 22, // Health creeps back when nobody is cross with you.
    READ_TALLY = 1 << 23,
    SEAM_TODAY = 1 << 24, // Cleared at sunrise.
    READ_HOOKS = 1 << 25,
    EMBER_BITS = (1 << 26) - 1
};
#define SPRING_X (-11.2f)
#define SPRING_Z 1.6f
#define SPRING_R 3.1f
#define GAP_Z (-4.4f)
#define GAP_HALF 1.5f
extern const CryptWall emberWalls[], mineWalls[], workWalls[];
extern const int emberWallCount, mineWallCount, workWallCount;
enum { WORK_LINE = -14, GUST = 20, RUBBLE = 13, WARM_LIMIT = 60, WARM_TICKS = 100 };

// Three panels. Nothing is saved until one of them is finished.
typedef struct {
    int round, heat, lever, pulls, wait, blow;
    float glow; // Eased for the picture
    bool help;
} HeatPanel;
typedef struct {
    int round, state, stone, moves, wait;
    float tilt;
    bool help;
} CartPanel;
// The splinter only moves while the mountain is breathing out. Pulling at the
// wrong time costs nothing but that breath. The gentlest mode waits for you.
enum { PULLS = 5, BREATH_OUT = 110, BREATH_IN = 120, SHOW_PULL = 40 };
typedef struct {
    int notch, clock, early, done;
    bool pulled;
    float out;
} PullPanel;
bool breathingOut(const PullPanel *t);
bool validEmber(const Save *p);
bool emberOpen(const Save *p, int site);
