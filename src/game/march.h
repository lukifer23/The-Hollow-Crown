#pragma once
#include <stdbool.h>

// The Drowned March. Boats lie moored in a flooded street, each at one of four
// heights. A rope over a pulley raises some and lowers others. Set them level
// with the painted marks and their decks make a stair.
enum { TIDES = 3, BOATS = 5, ROPES = 5, BOAT_HEIGHTS = 4, TIDE_STATES = 1 << (2 * BOATS) };
typedef struct {
    const char *name;
    int boats, ropes;
    signed char rope[ROPES][BOATS]; // Lift on each boat when the rope is hauled in.
    signed char start[BOATS], stair[BOATS];
} TideBoard;
extern const TideBoard tides[TIDES];
// Two bits per boat, the first boat in the low pair.
int boatHeight(int state, int boat);
int tideStart(const TideBoard *t);
bool stairSet(const TideBoard *t, int state);
// Haul a rope in (+1) or let it out (-1). A pull that would sink a boat or lift
// one off the water moves nothing, and `stuck` names the boat that refused.
int pullRope(const TideBoard *t, int state, int rope, int way, int *stuck);
// The next pull on a shortest way to the stair. Returns the number of pulls
// left, zero when it is finished and -1 for a state nobody can reach.
int tideTip(const TideBoard *t, int state, int *rope, int *way);
