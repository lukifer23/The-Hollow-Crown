#pragma once
#include "homes.h"

// Seven more doors, in Saltwake and in the wall of the Common Tree. Nothing in
// the Tangle is needed outside Knot's traveling fair. The others are visits.
enum { TANGLE, SECOND_BOWL, RIGHT_SHELL, DRY_ROOM, UPSIDE_BAKERY, ECHO_OFFICE, TWILLS_ROPES, CALLS };
enum { SALT_CALLS = 4, NET_ROPES = 3, CRABS = 3, LIFTS = 3, ECHOES = 3, SMALL_BELLS = 4, SUPPER_NOTES = 5 };
enum {
    SAW_CALL = 1, // One bit for each, in the order above
    KNOT_DONE = 1 << 7,
    CRABS_DONE = 1 << 8,
    TIDE_DONE = 1 << 9,
    ECHOES_DONE = 1 << 10,
    TUNE_DONE = 1 << 11,
    BOWL_SHARE = 1 << 12, // Two bits each. What has been put into the business.
    BAKERY_SHARE = 1 << 14,
    CALLS_BITS = (1 << 16) - 1
};
// Forgotten at the door, like everything in a Household.
typedef struct {
    int step, jar, played, again;
    unsigned filed;
    bool ready; // The rest are for parlor.h
    unsigned seed;
    int open, pair, stage, peg[6];
    int clock, woke, book[5], toy[3]; // For the ones in visits.h that don't keep still
    float wasX, wasZ;
} Call;

// Every counter works the same way. The Sugar Mouse was the first.
enum { SWEET_TRADE, BOWL_TRADE, BAKERY_TRADE, TOAST_TRADE, QUIET_TRADE, COCOA_TRADE, TRADES_OPEN };
typedef struct {
    const char *title, *keeper, *like, *empty, *full;
    const Sweet *goods;
    const ShopPart *parts;
} Counter;
extern const Counter counters[TRADES_OPEN];
extern const int shopCall[TRADES_OPEN]; // The Sugar Mouse has no call number.
