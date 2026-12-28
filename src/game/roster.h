#pragma once
#include "game.h"

// Cache only membership that cannot change. A bit means "check this
// actor's live state", never that a meeting is possible right now.
typedef struct {
    uint32_t neighbors; // actor index
    uint16_t visitors;  // offset from DAY_OUT, including the supper guest
    uint8_t animals;    // road kind
    bool indexed;
} Roster;
_Static_assert(RESIDENTS < 32 && OUTING < 16 && ROAD_KINDS <= 8, "extend the relevant local mask");

extern const int roadHabitat[ROAD_KINDS];
const Roster *roster(int area);
unsigned visitorsHere(const Save *p, int area);

// Call only on a nonempty set. Keep the old iteration order for tied
// prompts, collision separation and which friend looks our way first.
static inline int takeFirst(unsigned *members) {
    int i = __builtin_ctz(*members);
    *members &= *members - 1;
    return i;
}

// Ascending encounter IDs for one area, independent of defeat, hiding,
// guard state or targetability. Keep those decisions with the caller.
typedef struct {
    const uint16_t *at, *end;
} FoeList;
FoeList foesIn(int area);
