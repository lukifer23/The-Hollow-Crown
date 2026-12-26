#pragma once
#include <stdbool.h>
#include "peak.h"

// Wings and Weather. The post dragons used to carry the weather round as well.
// Four labels have blown off four drawers, and each of them has turned up
// somewhere that you'd need wings for. You can't fall off, and you can't
// crash: it's cloud all the way down, and it bounces.
enum { WIND_LABELS = 4, WIND_FLYERS = 7, RACE_RINGS = 9, AIR_DRAWERS = 5, ON_CINDER = 6 };
enum { RACE_LABEL, BLANKET_LABEL, GOOSE_LABEL, HANKY_LABEL }; // Who had it
enum { SKY_AS_IT_COMES, SKY_FOGGY, SKY_SUNNY, SKY_SNOWY, SKY_RAINY, SKY_RAINBOW, SKY_STORMY, SKIES_TO_PICK }; // In the order of the drawers
enum { // p->winds
    WINDS_ASKED = 1,
    LABEL_GOT = 2,        // One each
    GEESE_BEATEN = 32,    // You don't have to
    LABEL_HUNG = 64,      // One for each drawer
    SKY_PICKED = 1 << 10, // The first time
    WINDS_TOLD = 1 << 11,
    SKY_TODAY = 1 << 12,  // Three bits, and gone by the morning
    LAST_FLYER = 1 << 15, // Three bits
    WIND_BITS = (1 << 18) - 1
};
enum { EVERY_LABEL = LABEL_GOT * ((1 << WIND_LABELS) - 1), EVERY_HOOK = LABEL_HUNG * ((1 << WIND_LABELS) - 1) };
enum { GO_RACE, GO_BLANKET, GO_GOOSE, GO_HANKY, GO_CUPBOARD, GO_HOME, GO_PEAK, WIND_GOALS };
enum { STEADY_FOR = 80, FLAP_TICKS = 26, LOOP_TICKS = 66, BOING_TICKS = 30, HOME_HOLD = 45, GEESE_REST = 170 };
#define ROUND_WIDE 98
#define ROUND_TOP 46
typedef struct {
    float x, y, z;
} WindSpot;
typedef struct {
    const char *name, *how;
    float fast, turn, climb;
    int bars[3]; // What it says on the board
} Flyer;
extern const WindSpot windStart, windGate, windRings[RACE_RINGS], windGoals[WIND_GOALS];
extern const Flyer flyers[WIND_FLYERS];
extern const float cloudHeaps[][4]; // Where, how high and how wide. They're soft
enum { CLOUD_HEAPS = 11 };
// None of this is saved, except by finishing it.
typedef struct {
    int pick;                                       // On the board
    float x, y, z, yaw, speed, climb, turn, bank, dive, swoop, beat, orbit;
    int flap, loop, boing, goal, home, taken;       // Taken counts up from leaving the hill
    bool steer;
    int racing, ring, clock, rest, done;            // How long since the last race, and who won it
    bool won;
    float flown;                                    // How far the geese have got
    int near, hold, rushed;                         // Counted from one
    unsigned aboard;                                // Sitting behind you
    int foggy;                                      // Told once
    int drawer, card, fell, hung;                   // In the cupboard
    int hello, again;
    PeakTrip peak; // Somewhere rougher. See peak.h
} WindTrip;
