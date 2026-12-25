#pragma once
#include <stdbool.h>

// The old post roads. The post stopped on the first evening of the long night,
// with six letters still in their pigeonholes. Somebody has kept the kettle on.
enum { OLD_LETTERS = 6, POST_LAMPS = 9 };
enum { // p->post
    ASKED_POST = 1,
    SAW_OFFICE = 2, // Under the old tower on Hop Hill
    MET_SORTER = 4,
    SORTED_POST = 8, // Six letters, six holes, and pictures on all of them
    SAW_OLD_ROAD = 16,
    POST_LIT = 32,          // Nine bits, in order. A road's no good with a gap in it
    LETTER_GIVEN = 1 << 14, // Six bits, in any order
    MAP_JOINED = 1 << 20,   // Six keepsakes, and they all point the same way
    LAMP_ANSWERED = 1 << 21,
    POST_BITS = (1 << 22) - 1
};
enum { EVERY_POST_LAMP = ((1 << POST_LAMPS) - 1) * POST_LIT, EVERY_LETTER = ((1 << OLD_LETTERS) - 1) * LETTER_GIVEN };
_Static_assert(POST_LIT << POST_LAMPS == LETTER_GIVEN && LETTER_GIVEN << OLD_LETTERS == MAP_JOINED, "Nothing shares a bit");
enum { OFFICE_WIDE = 6, OFFICE_DEEP = 6, ROAD_WIDE = 9, ROAD_DEEP = 36, POST_COLORS = 3 };
typedef struct {
    float x, z;
} RoadPoint;
typedef struct {
    int who, wax, stamp; // Who it's for, now. A color, and a picture
    const char *to, *says, *kept;
} OldLetter;
extern const OldLetter oldLetters[OLD_LETTERS];
extern const signed char holeOrder[OLD_LETTERS]; // Nobody files things in the order they came
extern const RoadPoint postLamps[POST_LAMPS];
extern const bool crinkled[POST_LAMPS]; // Somebody's asleep on this one
// None of this is saved, except by finishing it.
typedef struct {
    int letter, hole, back; // The sorting table, and one that's popped out again
    unsigned sorted;
    unsigned shooed;        // Crinkles who've gone to sit somewhere else
    int shoo, joining, answer, again;
} PostTrip;
