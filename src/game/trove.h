#pragma once
#include <stdbool.h>

// Treasures. Twelve odd things, four more things to fight with, three sets of
// eight, and a very fine cellar that had been waiting for them.
enum { ODDITIES = 12, ARMS = 4, ARM_STEPS = 3, PROPS = ODDITIES + ARMS * ARM_STEPS, SETS = 3, SET_SIZE = 8 };
// What each hiding place wants. Three can be done with your own two feet.
enum { ASKS_ROUND, ASKS_HOPS, ASKS_STILL, ASKS_FROST, ASKS_GLOW, ASKS_RING };
// Which of the twelve does what. The order is the order of the places.
enum {
    LEFT_BOOT,    // Dodges cost less
    LAST_SUMMER,  // Tea does more good
    KNOWING_FISH, // Mana comes back quicker
    PROUD_PEBBLE, // The maul hits harder
    SPARE_EAR,    // Arrows hit harder
    ACORN_NO,     // Stamina comes back quicker
    OLD_BISCUIT,  // Mends you a little when you're badly hurt
    HALF_TICKET,  // Three at sunrise once the stamp dries
    BOTTLED_SNEEZE, // The staff hits harder
    POCKET_DARK,  // Glow lasts longer
    STAYED_WAVE,  // Frost lasts longer
    ROYAL_LIST    // A coin more from everybody beaten
};
enum { BODKIN, HOPSCOTCH, COME_BACK, NUMBER_NINE }; // In the order of the pack
enum { LOST_BELLS, ODD_SOCKS, PAINTED_STONES };
enum {
    ARM_STEP = 1,      // Two bits for each trail. Three means that you've got it.
    ARM_READY = 1 << 8, // One bit for each. Which of the pair is in your hand.
    SAW_CELLAR = 1 << 12,
    MET_VELVET = 1 << 13,
    ARMS_BITS = (1 << 18) - 1 // Four trails, the cellar, and the lamp. See longwatch.h
};
enum { FROZEN_POOL = 1 << ODDITIES, COLD_POOLS = 6, ODD_BITS = (1 << (ODDITIES + COLD_POOLS)) - 1 };
enum {
    SET_SHOWN = 1 << 24, // One bit for each finished set
    SOCKS_OFF = 1 << 27, // Rowan has opinions, and so might you
    SET_BITS = (1 << 28) - 1
};
enum { GUESTS_SHOWN = 4 };
#define DOOR_BELLS_X 11.5f // By your front door
#define DOOR_BELLS_Z -18.2f
#define POOL_WIDE 1.75f
#define POOL_ROCK .52f
typedef struct {
    const char *name, *closed, *found; // The twelve. A trail keeps its own words.
} Oddity;
extern const Oddity oddities[ODDITIES];
typedef struct {
    const char *name, *trick;
    int steps[ARM_STEPS];
    const char *found[ARM_STEPS];
} ArmTrail;
extern const ArmTrail armTrails[ARMS];
extern const char *const setNames[SETS];
// What the hiding places are up to. None of it is saved.
typedef struct {
    int watching, open; // Counted from one
    int hops, still, openFor;
    float round, last;
    bool up;
    int bell, tune, tuneAt; // The rack plays them in the order that you found them
    int remark;
} Trove;
