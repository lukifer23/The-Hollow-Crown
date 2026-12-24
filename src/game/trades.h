#pragma once
#include <stdbool.h>

// The Muddy Knees Club. Burdock teaches three trades out of a wheelbarrow:
// growing things, knocking on rocks and following feet. Nothing in it is ever
// hurt, and a bad day in the garden only means trying again tomorrow.
enum { GROWING, KNOCKING, FOLLOWING, TRADES };
enum { PLOTS = 4, CROPS = 7, BARROW_CROPS = 5, ROCKS_HERE = 6, CURIOS = 12, SPOORS = 5, CLUES = 5, MAKES = 3, FULL_MARKS = 100, MOST = 31 };
enum { SUNBEAN = 1, GOURD, MOON_CABBAGE, SHY_CARROT, MARROW, CLOUD_MELON, GRUMPY_SPROUT }; // The last two are only won, at the Muddy Show
enum { COMPOST, LONG_HAMMER, SOFT_BOOTS };
enum { ROCK_WIDE = 6, ROCK_HIGH = 4, FEET = 3 };
// Save words. `club` holds who you are, `patch` the four beds.
enum {
    IN_CLUB = 1,
    CLUB_MARKS = 1,  // Seven bits for each trade from here
    CLUB_MADE = 22,  // One bit each
    PRESIDENT = 1 << 25,
    CLUB_BITS = (1 << 26) - 1,
    BED_BITS = 7, // Crop, three. Nights grown, two. Watered. Happy.
    WET = 32,
    HAPPY = 64,
    PATCH_BITS = (1 << BED_BITS * PLOTS) - 1,
    // finds: twelve curios, five secrets, five animals and today's knocked rocks
    KNOWS_LIKE = 12,
    KNOWS_FEET = 17,
    KNOCKED = 22,
    FINDS_BITS = (1 << 28) - 1,
    // barrow: five crops, five bits each, then the trails followed today
    WALKED = 25,
    BARROW_BITS = (1 << 30) - 1,
    SPOOR_BITS = (1 << 25) - 1
};
typedef struct {
    const char *name, *some; // One on a label, and several in a sentence
    int nights, seed, price, rank;
    const char *hint, *secret, *pick;
} Crop;
typedef struct {
    const char *name, *words;
} Curio;
typedef struct {
    const char *name, *gift, *found; // Whose feet, and what gets left behind
    int kind, price, rank;
} Spoor;
extern const Crop crops[CROPS + 1];
extern const Curio curios[CURIOS];
extern const Spoor spoorBook[SPOORS];
enum { CLUB_CART, CLUB_SEEDS, CLUB_ROCK, CLUB_FORK, CLUB_BOOK };
enum { CART_SELL, CART_MAKE, CART_NOTES = CART_MAKE + MAKES, CART_ROWS };
// What's open. None of it is saved.
typedef struct {
    int mode, row, bed;
    int vein, col, line, knocks;     // A rock face, one knock at a time
    signed char heard[ROCK_WIDE * ROCK_HIGH]; // Steps to the hollow, plus one
    int trail, clue, wrong;          // From one. Whose feet, how far along, wrong turns
    int seen;                        // From one. Who's standing there looking at you
    bool found;
} Club;
static inline int bedAt(unsigned patch, int i) {
    return patch >> BED_BITS * i & 127;
}
static inline int bedCrop(int bed) {
    return bed & 7;
}
static inline int bedNights(int bed) {
    return bed >> 3 & 3;
}
