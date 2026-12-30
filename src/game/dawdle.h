#pragma once
#include <stdbool.h>

// The Longest Playtime. There's an island with a school for small clouds, and
// playtime started three hundred years ago. Nobody's rung the bell for the end
// of it. The bell would, only its clapper is holding its breath.
enum { SMALL_CLOUDS = 6, YARD_THINGS = 9, HALL_DESKS = 5, DARTS = 4 };
enum { // p->playtime
    ASKED_BELL = 1,
    SAW_DAWDLE = 2,
    MET_THIMBLE = 4, // She'd like them in a line, please
    IN_LINE = 8, // All six, in the right order. You get a paper crown
    FOUND_SEVENTH = 16, // DING
    HAS_NOTE = 32, // Dear Headwind. Sorry we didn't come in
    SAW_HEADWIND = 64,
    BEAT_HEADWIND = 128,
    SAID_SORRY = 256, // Or this, and nobody has to fight anybody
    BLOWN_BACK = 512,
    SEVENTH_UP = 1024, // Told Nought
    PLAYTIME_BITS = (1 << 11) - 1
};
enum { HALL_LINE = 0, OUT_OF_PUFF = 190, CLOUD_TROT = 70, SEESAW_TICKS = 40, DEEP_BREATH = 330, BIG_SHOUT = 90 };
#define DAWDLE_ROUND 16.4f
#define HALL_WIDE 9
#define HALL_DEEP 23
#define SEESAW_PUSH 7.6f
#define BELL_HEIGHT 4.7f
typedef struct {
    float x, z, r, h;
} YardThing;
extern const YardThing yardThings[YARD_THINGS], hallDesks[HALL_DESKS];
// None of this is saved, except by finishing it.
typedef struct {
    int line, trot;   // How many are standing nicely, and how long since the last one set off
    int giggle;        // A wrong one thinks it's very funny
    int who;          // And which one that is
    int seesaw;
    bool calledNext; // Miss Thimble has named the next pupil this turn
    bool sheltered;   // Behind a desk for the whole of one very big blow
    int blowing, breath; // It has to have one first, and it takes a while
    int rising;       // Number seven
    unsigned again;
} PlayTrip;
