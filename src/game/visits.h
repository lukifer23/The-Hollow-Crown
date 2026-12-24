#pragma once
#include "callers.h"

// Nine more doors, three each in Emberfall, Hushwater and King's Rest. They
// carry on from the seven in callers.h: one row of rooms, one set of rules.
enum {
    FIRST_VISIT = 7,
    TOAST_WORKS = FIRST_VISIT, CHIMNEY_HATS, BUBBLE_HOUSE,
    EMBER_END, QUIET_KITCHEN = EMBER_END, NEWT_NURSERY, BOOK_HOUSE,
    HUSH_END, PAINT_HOUSE = HUSH_END, TOY_HOUSE, COCOA_HOUSE,
    ALL_CALLS, FAR_CALLS = ALL_CALLS - FIRST_VISIT
};
enum { WOOL_STOPS = 5, BUBBLES = 7, COTS = 3, MOON_BOOKS = 5, TOYS = 3 };
enum {
    SAW_VISIT = 1, // One bit for each, in the order above
    TOAST_GOLDEN = 1 << 9,
    WOOL_WOUND = 1 << 10,
    BUBBLES_DONE = 1 << 11,
    NEWTS_TUCKED = 1 << 12,
    BOOKS_SORTED = 1 << 13,
    PORTRAIT_DONE = 1 << 14,
    TOYS_MET = 1 << 15,
    TOAST_SHARE = 1 << 16, // Two bits each
    QUIET_SHARE = 1 << 18,
    COCOA_SHARE = 1 << 20,
    VISITS_BITS = (1 << 22) - 1
};
// Sixtieths of a second. All of these wait for the traveler, not the other way about.
enum { BREAD_WARM = 150, TOAST_GOLD = 330, TOAST_DARK = 500 };
enum { STANDING_STILL = 210 };
enum { TOY_WAITS = 150, TOY_GOES_HOME = 60 };
enum { NO_TOAST, WARM_BREAD, TOAST_READY, TOO_BROWN, CHARCOAL };
enum { MOSS_ASLEEP, MOSS_STIRS, MOSS_LOOKS };
