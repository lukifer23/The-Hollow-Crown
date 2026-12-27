#pragma once

// A floating paint shop between two fixed landings. None of the walkable
// deck moves. A traveler can leave a thread out over any number of trips.
enum { PILE_X = 21, PILE_Z = 23 };
enum SlipNote {
    POST_KNOCK,
    FIRST_SHAVING,
    BENT_NAIL,
    EAST_PAPER,
    BLUE_CHALK,
    BRASS_GUIDES,
    SLIP_NOTES
};
enum {
    EAST_PRINT = CASE_ROUTE,
    WEST_PRINT = CASE_KEY,
    SHOE_PRINT = CASE_SWEET,
    QUAY_LINKS = EAST_PRINT | WEST_PRINT | SHOE_PRINT,
    FLOOD_UP = 1u << 10,
    HOUSE_THEORY = 1u << 11,
    RED_THREAD = 1u << 12,
    COUNTER_THREAD = 1u << 13,
    MARK_DOOR = 1u << 14,
    MARK_RING = 1u << 15,
    MARKED_EAST = 1u << 16,
    TEST_MARK = MARK_DOOR | MARK_RING,
    NAMES_DRY = 1u << 17,
    NAME_PROW = 1u << 18,
    NAME_OARS = 1u << 19,
    BOAT_NAMED = NAME_PROW | NAME_OARS,
    NETTY_ROUND = 1u << 20,
    PLUM_LOG = 1u << 21,
    PENNANT_SEWN = 1u << 22,
    PENNANT_ON = 1u << 23,
    THREAD_PAID = 1u << 24,
    LINE_HAND = 1u << 25,
    LINE_STAR = 1u << 26,
    QUAY_BITS = (LINE_STAR << 1) - 1u
};
enum QuayMode {
    QUAY_OUT,
    QUAY_HOME,
    QUAY_WATCH,
    QUAY_CHANGE,
    QUAY_SHOP,
    QUAY_PAY,
    QUAY_LOFT,
    QUAY_TIE,
    QUAY_KNOT,
    QUAY_ROLL,
    QUAY_CHOOSE,
    QUAY_CHECK,
    QUAY_LAUNCH,
    QUAY_SEW,
    QUAY_CAST,
    QUAY_LANDED
};
typedef struct {
    int mode, age, row, text;
    int aim, tick, lane, flight;
    bool hold, practice, miss;
} Quaybook;

// Lateral distances in sixtieths of a plank. The ring takes half a
// second to reach the skiff, so both its speed and the wind matter.
enum { ROPE_FLIGHT = 30, PLANK_SPAN = 60, MAX_AIM = 6, ROW_TICKS = 840 };
int rowlock(const Quaybook *s, int ahead);
int sideWind(const Quaybook *s, bool high);
