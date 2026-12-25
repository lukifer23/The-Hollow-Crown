#pragma once
#include "parlor.h"

// Osier, where the seven came from. The water isn't going anywhere, so the
// front doors have moved upstairs. Everything here comes out of one old school
// page: seven children, and what each of them wished for.
enum {
    FIRST_LAKE = EVERY_CALL,
    TIN_HOUSE = FIRST_LAKE, BOAT_HOUSE, GLASS_HOUSE,
    ANY_CALL, LAKE_HOUSES = ANY_CALL - FIRST_LAKE
};
enum { NELL_WISH, RUE_WISH, OLLO_WISH, ETTA_WISH, NERU_WISH, CAL_WISH, JORY_WISH, WISHES }; // The school roll
enum { SUN_PLATES = 3, SWAN_FEATHERS = 4, SUNK_ROOFS = 3, MOTH_LAMPS = 5, GOOSE_TRIES = 3, RODS = 3, LONGEST_WEAVE = 6, LAKE_ROOFS = 4, HULL_COLORS = 8, BOAT_NAMES = 8, HOMECOMING_PAGES = 6 };
enum {
    SAW_OSIER = 1,
    GRANTED = 1 << 1,   // One bit for each wish
    RAISED = 1 << 8,    // One for each house
    SAW_LAKE = 1 << 11, // And for each that you've been in
    ROOFED = 1 << 14,   // Two bits each
    HULL_PAINT = 1 << 20, // Three
    HULL_NAME = 1 << 23,  // Three
    BASKET_MADE = 1 << 26,
    MY_BOAT = 1 << 27,
    ALL_HOME = 1 << 28,
    OSIER_BITS = (1 << 29) - 1
};
enum { STICK_FLIES = 34, GOOSE_BRINGS = 230, TIN_WARMS = 260 };
#define MOOR_X 9.f
#define MOOR_Z -2.25f
#define OSIER_SHORE -10.4f
typedef struct {
    float x, z, w, d;
} Deck;
extern const Deck decks[];
extern const int deckCount;
extern const Point lakeHouses[LAKE_HOUSES]; // The middle of each. They're all 5.8 metres square.
typedef struct {
    bool aboard;
    float x, z, yaw, speed, lean, oar; // Your boat, wherever it's got to
    int turned[SUN_PLATES];            // Quarters, from nowhere useful
    unsigned lamps, feathers, roofs;   // So far, this visit
    int asked;                         // Which sign has just told you its price
    int listening;
    float stillX, stillZ;
    int tries, thrown; // For the goose
    int page, turning; // Everybody home
    int weave[LONGEST_WEAVE], long_, at, round, slip;
    unsigned seed;
    int again, wish;
} Lakeside;
