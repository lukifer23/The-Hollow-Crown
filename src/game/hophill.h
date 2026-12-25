#pragma once
#include <stdbool.h>

// Hop Hill, over the stile behind your back yard. It's where the dragon post
// used to teach its little ones to fly. There's one teacher left, and now
// there's one small dragon. Nothing here can go wrong: a clock you've caught
// stays caught, and a lamp that's taken stays lit.
enum { HILL_WIDE = 18, HILL_DEEP = 22, HILL_CLOCKS = 5, HILL_FINDS = 5, HILL_LAMPS = 7, WARM_SPOTS = 3 };
enum {
    SAW_HILL = 1,
    MET_BILLOW = 2,
    CLOCK_CAUGHT = 1 << 2,  // One bit each
    FIND_FETCHED = 1 << 7,  // One each
    LAMP_LIT = 1 << 12,     // One each
    STOOD_TALL = 1 << 19,   // Been measured
    GROWN_UP = 1 << 20,     // And she'd like to be big. You can always ask her again
    BROUGHT_ONE = 1 << 21,  // Something nice, today. Cleared at sunrise
    HOP_BITS = (1 << 22) - 1
};
enum { EVERY_CLOCK = ((1 << HILL_CLOCKS) - 1) * CLOCK_CAUGHT, EVERY_FIND = ((1 << HILL_FINDS) - 1) * FIND_FETCHED, EVERY_HILL_LAMP = ((1 << HILL_LAMPS) - 1) * LAMP_LIT };
enum { WIND_EVERY = 420, WIND_BLOWS = 90, LAMP_TAKES = 130, FETCH_OUT = 58, FETCH_WAIT = 26, FETCH_TICKS = 150, HOP_FLAPS = 4, BREATH_TICKS = 34, GROW_TICKS = 150 };
typedef struct {
    float x, y, z, r;
} HillPoint;
extern const HillPoint hillClocks[HILL_CLOCKS], hillFinds[HILL_FINDS], warmSpots[WARM_SPOTS], hillLamps[HILL_LAMPS];
typedef struct {
    bool here;
    float x, y, z, yaw, bank, settled, beat; // Where Cinder is on the hill
    float vy, tilt;
    int air, flaps, flap, warm;          // In the air, counted up
    unsigned caught;                     // This time
    int fetch, left;                     // Counted from one, and then how long
    bool turnip, carrying;
    int taking[HILL_LAMPS], wind, puff, target;
    bool little;                         // What the page is showing
    int growing, again;
    int stroll;                          // Out and about, till she next goes looking
} HillTrip;
