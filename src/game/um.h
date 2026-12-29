#pragma once
#include <stdbool.h>

// Um. One of the arrows has nothing on it. There's an island out there that
// everybody's forgotten, and it's gone gray, like a drawing nobody's colored
// in. It comes back a quarter at a time. The first star of all is there.
enum { UM_CARDS = 8, UM_KINDS = 4, UM_THINGS = 9, LOST_BOXES = 5, CUP_THINGS = 9, RUGS = 3, FLUFFS = 3 };
enum { KITE_PAIR, BOAT_PAIR, TRAIN_PAIR, CAKE_PAIR };
enum { // p->um
    ASKED_UM = 1,
    SAW_UM = 2,
    MET_WHATSERNAME = 4,
    KITES_BACK = 8, // Two the same, and a quarter of the island remembers itself
    BOATS_BACK = 16,
    TRAINS_BACK = 32,
    CAKES_BACK = 64,
    SAW_CUPBOARD = 128,
    FOUND_NINTH = 256,
    SAW_BUNNY = 512,
    HAS_LABEL = 1024, // Doohickey's had it for years. It came off something
    BEAT_BUNNY = 2048,
    NAMED_BUNNY = 4096, // Or this, and nobody has to fight anybody
    BUTTONS_FOUND = 8192,
    NINTH_UP = 16384, // Told Nought
    UM_BITS = (1 << 15) - 1
};
enum { ALL_BACK = KITES_BACK | BOATS_BACK | TRAINS_BACK | CAKES_BACK };
enum { DUST_LINE = 4, BUNNY_DIZZY = 270, BUNNY_OUT = 300, BLOOM_TICKS = 90, CARD_TICKS = 170, CARD_TURN = 24, STAR_BOX = 3 };
#define UM_ROUND 16.4f
#define CUP_WIDE 13
#define CUP_DEEP 22
typedef struct {
    float x, z, r, h;
} UmThing;
extern const UmThing umThings[UM_THINGS], cupThings[CUP_THINGS], dustRugs[RUGS];
extern const int umCards[UM_CARDS]; // What's on the other side
// None of this is saved, except by finishing it.
typedef struct {
    int up[2];            // Which cards are turned over, and one more. 0 is none
    int hold, tries;      // How long two different ones stay up, and how often that's happened
    int turning[UM_CARDS]; // On its way over, or back
    int bloom[UM_KINDS];  // The color coming in
    unsigned seen, opened; // Cards you've looked at, and boxes
    unsigned paid;
    struct {
        unsigned char lost, found, mending, whistle, thursday, hat, flops;
    } line;
    int under, dizzy, out, dives, pops; // The rug, and one more
    int rising;            // Number nine
} UmTrip;
