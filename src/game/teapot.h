#pragma once
#include <stdbool.h>

// The Flying Teapot. Four stars went up, and every one of them has asked where
// the others are. They're on the other islands, which are too far to jump to.
// Nought has been living under a tea cozy for three hundred years, and has
// never liked to mention what's inside it.
enum { TEA_BALLS = 3, POT_RINGS = 12, CLOUD_SHEEP = 7, FIFTH_SHEEP = 5, POT_PAGES = 5, HALF_ROCKS = 7 };
enum {
    ASKED_POT = 1,
    CAUGHT_TEA = 2, // One bit each
    GOT_SPARK = 16,
    GOT_TEA_LEAF = 32,
    KETTLE_ON = 64, // And the cozy off
    ABOARD_POT = 128,
    SAW_HALFWAY = 256,
    MET_MIZZLE = 512,
    SHEEP_HOME = 1024,
    FOUND_FIFTH = 2048,
    FIFTH_UP = 4096, // Told Nought, which is what a finish is
    BEST_RINGS = 13, // Four bits
    TEAPOT_BITS = (1 << 17) - 1
};
enum { ALL_TEA = ((1 << TEA_BALLS) - 1) * CAUGHT_TEA, POT_KIT = ALL_TEA | GOT_SPARK | GOT_TEA_LEAF };
enum { RING_FIRST = 150, RING_EVERY = 78, FLIGHT_LONG = RING_FIRST + POT_RINGS * RING_EVERY + 90, FLIGHT_SHEEP = 5, BAA = 40 };
#define HALF_WIDE 15
#define HALF_ROUND 13.6f // It's one big stone, and nobody can walk off this one
#define FOLD_Z 6.2f
#define FOLD_ROUND 4.1f
#define FOLD_GATE 1.5f // Half of the gap, which is on the south side
typedef struct {
    float x, z, r, h;
} HalfRock;
extern const HalfRock halfRocks[HALF_ROCKS];
typedef struct {
    float x, z, vx, vz, face;
    bool in;
    int hop;
} CloudSheep;
// None of this is saved. A trip that stops half way has already arrived.
typedef struct {
    int page, turning;         // The cozy coming off
    int gone, rings, baa, to;  // On the way. The clock counts from one
    float x, y, vx, vy;        // Nought and nought is the middle of the sky
    unsigned through;
    CloudSheep sheep[CLOUD_SHEEP];
    bool grazing;              // The sheep know where they are
    bool out;                  // For fun, once they've all been home
    int rising;                // Number five
    int rumble;                // The sheepdog has an opinion
    int splash;                // The last ball of tea
    int again;
} TeapotTrip;
