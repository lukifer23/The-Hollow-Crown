#pragma once
#include <stdbool.h>

// The Sea That Fell Up. There's an island with a wave on its arrow, and one
// morning its sea fell upward and stayed there. It hangs over the town like a
// ceiling, and it drips. Everybody has an umbrella, and nobody minds.
enum { GUTTERS = 3, GUTTER_WAYS = 4, JELLIES = 5, SEA_ROCKS = 8, REEF_ROCKS = 9, KELP_BEDS = 3, SPLOTS = 4 };
enum { // p->wave
    ASKED_WAVE = 1,
    SAW_DRIP_END = 2,
    GOT_BROLLY = 4, // From Dabble. It's a very good one
    HEARD_DRIPS = 8, // Tiddle hums it, and then you know what you're after
    RAIN_TUNE = 16, // Three gutters, three notes, and the waterspout comes down to listen
    SAW_HIGH_TIDE = 32,
    HAS_SOUP = 64, // In a mug with a lid
    SAW_PLUG = 128,
    BEAT_PLUG = 256,
    FED_PLUG = 512, // Or this, and nobody has to fight anybody
    PLUG_HOARD = 1024,
    FOUND_SIXTH = 2048,
    SIXTH_UP = 4096, // Told Nought
    WAVE_BITS = (1 << 13) - 1
};
enum { TIDE_LINE = 2, TUNE_TICKS = 240, SNAGGED = 170, HICCUP = 210 };
#define DRIP_ROUND 16.4f // One big round island. There's a wall along the edge, for leaning on
#define REEF_WIDE 15
#define REEF_DEEP 22
#define KELP_REACH 3
typedef struct {
    float x, z, r, h;
} SeaRock;
extern const SeaRock seaRocks[SEA_ROCKS], reefRocks[REEF_ROCKS];
extern const unsigned char rainNotes[GUTTERS]; // Which way round each gutter goes
// None of this is saved, except by finishing it.
typedef struct {
    int gutter[GUTTERS];  // Whichever way they've been left
    int drip, tries;      // The tune, coming down the pipes
    int bounce;           // Off the top of a jellyfish
    int kelp[KELP_BEDS];       // Let go for a little longer
    int rising;           // Number six
    int again;
} SeaTrip;
