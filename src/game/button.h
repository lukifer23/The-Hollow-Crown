#pragma once

// Willowwood School's western yard. The sign faces south.
#define TUB_X (-131.f)
#define TUB_Z 93.f
enum { CHIVE, SKEIN, TEACAKE, PICKLES, MICE };
enum { MICE_OVER = (1u << MICE) - 1, FIRST_SAIL = MICE_OVER + 1, PICNIC_BITS = 127 };
enum { PLIMSOLLS_MAP, AT_THE_QUAY, CAST_OFF, AT_FAR_BANK, TEA_FOR_FIVE };
enum { TIE_OFF = 28, CROSS_TUB = 112, ALL_ASHORE = 148 };

typedef struct {
    const char *name, *load;
    int weight;
    unsigned scarf;
} Passenger;
extern const Passenger passengers[MICE];

typedef struct {
    int mode, pilot, guest, bobbin, age, xp;
    unsigned practice; // Rehearsals never overwrite the real crossing.
    bool again, hint, wet, lean;
    float tilt, spindle, haul, board[MICE];
} ButtonBoat;

static inline bool picnicReady(unsigned k) {
    return (k & MICE_OVER) == MICE_OVER;
}
static inline int seatsTaken(unsigned k) {
    int count = 0;
    for (int i = 0; i < MICE; ++i)
        count += (k >> i) & 1;
    return count;
}
static inline int boatWeight(const ButtonBoat *b, int who) {
    return who == MICE ? 0 : passengers[who].weight + (who == TEACAKE && b->wet);
}
// A positive result means the right edge is low. The front mouse
// sits on the left. Three notches either way will right every load.
static inline int listToRight(const ButtonBoat *b) {
    return boatWeight(b, b->guest) - boatWeight(b, b->pilot) + b->bobbin;
}
