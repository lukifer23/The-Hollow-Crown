#pragma once
#include "visits.h"

// Eight more doors, and every one was there already. Two mills, four shops in
// the big trees at Blackroot and two houses in Saltwake. They carry on from
// the sixteen in callers.h and visits.h. The shops wait for a light in the
// window, so they open when Wick's lamps do.
enum {
    FIRST_PARLOR = ALL_CALLS,
    WIND_MILL = FIRST_PARLOR, SOCK_MILL, CRUMB_BAKERY, LUTE_SHOP, COAT_SHOP, BOOK_BINDER, THREE_BUCKETS, KNOCK_HOUSE,
    EVERY_CALL, PARLORS = EVERY_CALL - FIRST_PARLOR
};
enum { SACKS = 4, DRUMS = 6, CAKES = 5, VATS = 3, BOOK_PARTS = 3, PICKS = 3, PAILS = 3, JOKES = 8 };
enum {
    SAW_PARLOR = 1, // One bit for each, in the order above
    MOUSE_WOKEN = 1 << 8,
    SOCKS_PAIRED = 1 << 9,
    BITER_FOUND = 1 << 10,
    PEG_FOUND = 1 << 11,
    COATS_DYED = 1 << 12,
    STORY_BOUND = 1 << 13,
    CRAB_FOUND = 1 << 14,
    JOKES_TOLD = 1 << 15,
    STORY_SHELF = 1 << 16, // Five bits. Your own book, from 1 to 27.
    PARLORS_BITS = (1 << 21) - 1
};
// Sixtieths of a second. The buckets are the only thing in here that hurries, and only a bit.
enum { DRUM_SHUTS = 70, BUCKET_PEEK = 110, SCALE_TIPS = 150, DOOR_KNOCKS = 24 };
enum { BUCKET_ROUNDS = 3, NO_ROUND = 0, SHOWING, SWAPPING, CHOOSING };
