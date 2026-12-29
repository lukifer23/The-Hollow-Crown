#pragma once
#include <stdbool.h>

// Six kinds of dragon. Ivi's book had six pages that only said DRAGON. They
// won't sit for a picture, so you'll have to be the one who sits.
enum { KIND_COUNT = 6, KIND_NOTES = 3, KIND_REST = 80, KIND_ACT = 190, KIND_TURN = KIND_REST + KIND_ACT, KIND_HOMES = 3, PICTURE_TICKS = 420 };
enum { // p->kinds
    KINDS_ASKED = 1,
    KIND_NOTED = 2, // Three bits each, in any order
    KINDS_DRAWN = KIND_NOTED << (KIND_COUNT * KIND_NOTES),
    KIND_BITS = 2 * KINDS_DRAWN - 1
};
enum { EVERY_NOTE = KINDS_DRAWN - KIND_NOTED };
enum { KIND_PARCEL, KIND_NAN, KIND_BLUEBELL, KIND_RUSTY, KIND_FIZZ, KIND_SLEET }; // The same order as warmDragons
typedef struct {
    float x, z, r, yaw;
} KindSpot;
extern const KindSpot kindSpots[KIND_COUNT], kindRow[KIND_COUNT]; // Where they've gone, and where they stand to be drawn
typedef struct {
    const char *clue, *note;
} KindNote;
extern const char *const kindNames[KIND_COUNT];
extern const KindNote kindNotes[KIND_COUNT][KIND_NOTES];
// None of this is saved, except by finishing it.
typedef struct {
    int who, wrong, wrote; // Who you're sitting with, and what's just happened
    int hello, flash;
    unsigned char again[KIND_COUNT];
    bool stay;                    // Nobody's gone home yet
} KindTrip;
