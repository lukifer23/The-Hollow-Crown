#pragma once
#include <stdbool.h>

// The Drowned March. Boats lie moored in a flooded street, each at one of four
// heights. A rope over a pulley raises some and lowers others. Set them level
// with the painted marks and their decks make a stair.
enum { TIDES = 3, MOORED = 5, ROPES = 5, BOAT_HEIGHTS = 4, TIDE_STATES = 1 << (2 * MOORED) };
typedef struct {
    const char *name;
    int boats, ropes;
    signed char rope[ROPES][MOORED]; // Lift on each boat when the rope is hauled in.
    signed char start[MOORED], stair[MOORED];
} TideBoard;
extern const TideBoard tides[TIDES];
// Two bits per boat, the first boat in the low pair.
int boatHeight(int state, int boat);
// Stable facts. Each stair opens the next part of town, in order. A night walk
// with Dot belongs to the road above and can come before any of them.
enum {
    ENTERED_MARCH = 1,
    ROW_SET = 2,
    MARKET_SET = 4,
    STREET_SET = 8,
    ANSWERED_BLUE = 16,
    MET_SEDGE = 32,
    FOUND_BELL = 64,
    READ_RUNNERS = 128,
    READ_HEART = 256,
    NAMED_BELL = 512,
    CARRIED_WORD = 1024,
    SEEN_HOOKS = 2048,
    SEEN_YOKES = 4096,
    SEEN_STEPS = 8192,
    WALKED_ROUND = 16384,
    MET_POLLARD = 32768,
    MARCH_BITS = (1 << 16) - 1,
    MARCH_SIGHTS = 127
};
// The water between two streets. Boats bridge it once their stair is set.
typedef struct {
    float x0, z0, x1, z1, half, low, high;
} Gap;
extern const Gap marchGaps[TIDES];
int gapAt(float x, float z, float r); // -1 on dry stone

int tideStart(const TideBoard *t);
bool stairSet(const TideBoard *t, int state);
// Haul a rope in (+1) or let it out (-1). A pull that would sink a boat or lift
// one off the water moves nothing, and `stuck` names the boat that refused.
int pullRope(const TideBoard *t, int state, int rope, int way, int *stuck);
// The next pull on a shortest way to the stair. Returns the number of pulls
// left, zero when it is finished and -1 for a state nobody can reach.
int tideTip(const TideBoard *t, int state, int *rope, int *way);
// Moored boats on a board. Nothing here is saved until the stair is set.
typedef struct {
    int board, state, rope, stuck, wait, pulls;
    float deck[MOORED]; // Eased heights for the picture.
    bool help;
} TidePanel;
// The blue light. One is a long blink, zero a short one, first blink lowest.
enum { BLINK_WORDS = 5, BLINK_ROUNDS = 3, BLINKS = 3, BEAT = 20 };
typedef struct {
    const char *ask, *answer;
    int asked, reply; // Bits in order, below a marker bit that gives the length.
} BlinkWord;
extern const BlinkWord blinkWords[BLINK_WORDS];
extern const int blinkRounds[BLINK_ROUNDS];
int blinkCount(int word);
bool blinkLit(int word, int tick);
int blinkTicks(int word);
typedef struct {
    int round, tick, sent, wait, errors, flash;
    bool wrong;
} SignalPanel;
// Sea height. A slow swell, and a short breath in before the water climbs.
enum { TIDE_TICKS = 2700, STRIKE_TICKS = 260 };
float marchTide(int tick);
float marchBell(int tick); // 1 as the bell is struck, falling to 0
// One round of the lamps with Dot.
enum { ROUND_STOPS = 4 };
typedef struct {
    bool active;
    int leg, wait;
    Point at;
    float speed;
} NightWalk;
// Dumpling's pups by the mornings since they were first seen.
enum { PUP_STAGES = 5 };
int pupStage(const Save *p);
float pupSize(int stage);
