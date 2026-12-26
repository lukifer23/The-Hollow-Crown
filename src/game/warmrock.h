#pragma once
#include <stdbool.h>

// Warm Rock. Six post dragons couldn't see the way home, so they waited here.
// It was only meant to be for the evening.
enum { WARM_POOLS = 3, WARM_NESTS = 5, WARM_CLASSES = 3, WARM_MOVES = 4, LONGEST_CLASS = 5, POST_DRAGONS = 6, LITTLES = 3 };
enum { // p->warm
    GOT_REPLY = 1, // Joss has written back
    SAW_WARM = 2,
    MET_SCORCH = 4,
    POOLS_RIGHT = 8,
    NEST_COZY = 16,     // Five bits, in any order
    TAUGHT = 1 << 9,    // Three bits, in order
    READ_REPLY = 1 << 12,
    LAMPS_SEEN = 1 << 13,
    SOAKED = 1 << 14,
    WARM_BITS = (1 << 15) - 1
};
enum { EVERY_NEST = ((1 << WARM_NESTS) - 1) * NEST_COZY, EVERY_CLASS = ((1 << WARM_CLASSES) - 1) * TAUGHT };
_Static_assert(NEST_COZY << WARM_NESTS == TAUGHT && TAUGHT << WARM_CLASSES == READ_REPLY, "Nothing shares a bit");
enum { WARM_WIDE = 18, WARM_DEEP = 20, POOL_MOST = 2, POOL_HOTTEST = 2 * POOL_MOST };
typedef struct {
    float x, z, r;
} WarmSpot;
// Parcel, Nan Scorch, whoever's minding the eggs, and three in the bath
extern const WarmSpot warmPools[WARM_POOLS], warmNests[WARM_NESTS], warmDragons[POST_DRAGONS], warmLittles[LITTLES];
typedef struct {
    const char *listens, *likes, *cozy; // What you can hear, what it's after, and afterwards
} WarmEgg;
extern const WarmEgg warmEggs[WARM_NESTS];
extern const signed char poolLikes[WARM_POOLS]; // How warm each of them has it, up to POOL_HOTTEST
extern const signed char classMoves[WARM_CLASSES][LONGEST_CLASS]; // -1 when it's over
extern const char *const moveNames[WARM_MOVES], *const classNames[WARM_CLASSES];
// None of this is saved, except by finishing it.
typedef struct {
    int tap[WARM_POOLS];
    int egg, choice, rolled;     // Which nest, what you're holding out, and one that's rolled over
    int class_, move, copy, wait; // Which lesson, how far into it, what they're all doing, and for how long
    int again, soak, look;
} WarmTrip;
