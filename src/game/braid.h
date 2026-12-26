#ifndef BRAID_H
#define BRAID_H

// A loop of three strands keeps its colour. The loose wool is a quest scrap.
// Nothing is spent until the player has tried the whole pattern and accepted it.
enum {
    FOX_MISSING = 1, FOX_WOOL = 2, LOOP_DYE = 4, FOX_TUCK = 16, FOX_PRINT = 32,
    FOX_FOUND = 64, FOX_HOME = 128, FOX_CHAT = 256, WALK_CLOSE = 512,
    FOX_HELP = 1024, FOX_PLAY = 8192, FOX_STAR = 32768, BRAID_MASK = 65535
};
enum { SCRAP_LOOP, BLUE_LOOP, WAX_LOOP, LOOP_KINDS, LOOP_TURNS = 5, FOX_BEAT = 30, FOX_TAPS = 3 };
enum { OWN_FEET, FIND_REED, FIND_CINDER, FIND_DOG, FIND_MATE, FIND_BIRD, FIND_KINDS };
enum { SEEK_FOX, SEEK_BLOOM, SEEK_COMB, SEEK_GLASS, SEEK_HOME, SEEK_WIRE, SEEK_PIP, SEEK_COUNT };
enum { RACK_FIRST, RACK_CHOICE, RACK_WEAVE, RACK_ASK, RACK_WORN, RACK_RETURN, RACK_SLEEP, RACK_CALL, RACK_PACK };
typedef struct {
    int ahead;
    float x, z;
    int mode, row, moves, helper, miss, answer, scout, goal, arrived;
} Braid;

static inline int loopDye(unsigned k) { return k / LOOP_DYE & 3; }
static inline int hidAgain(unsigned k) { return k / FOX_PLAY & 3; }
static inline int foundWith(unsigned k) { return k / FOX_HELP & 7; }
int braidMove(int kind, int turn);
int foxCall(int den, int turn);
int strandAt(int kind, int woven, int slot);
const char *loopColour(int kind);

#endif
