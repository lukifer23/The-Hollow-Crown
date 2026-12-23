#pragma once

// Frost, the first school. Ferrymen used it in winters without a boat. A person
// asks the water to hold still, and says please.
enum {
    FROST_KNOWN = 1, // Joss's lesson at the rain tub
    MARCH_ICE = 2,   // Seven cold stones to the court behind the boat houses
    COURT_FIND = 4,
    POND_ICE = 8, // Five more, at the lamp post by the briars
    ISLET_FIND = 16,
    FROST_CRACK = 32, // Slowed something, then hit it hard
    FROST_BITS = 63
};
// Two straight lanes. Water until somebody asks nicely, and cold ever after.
typedef struct {
    int area;
    float x, z, wide, deep; // Half extents
    bool east;              // Runs along x
    unsigned bit;
    int stones;
    float top;
} IceLane;
enum { ICE_LANES = 2 };
extern const IceLane iceLanes[ICE_LANES];
