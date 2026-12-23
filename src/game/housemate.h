#pragma once
#include <stdbool.h>

// Three newcomers, three favors each, and one spare bed. Everybody in this is a
// grown-up, the traveler too. What you end up with is a housemate. Whether the
// two of you call it married or best friends is up to you, and nothing else changes.
enum { JUNIPER_TOO, HOLLIS_TOO, PERRIN_TOO, NEWCOMERS };
enum { FAVORS = 3, PIES = 3, MAP_CORNERS = 3, FLAGS_OUT = 3, PEDALS = 3, TUNE = 6, GOOSE_HOPS = 5, CROWD = 3 };
enum {
    MET_NEW = 1,       // One bit for each
    DID_FAVOR = 1 << 3, // Two bits for each. How many are done.
    PARTNER = 1 << 9,  // Two bits. Who said yes, from one.
    MARRIED = 1 << 11, // Otherwise it's best friends
    CAKE_MADE = 1 << 12,
    TOR_COMING = 1 << 13,
    FLOWERS_UP = 1 << 14,
    MOVED_IN = 1 << 15,
    GIFT_TODAY = 1 << 16, // Cleared at sunrise
    COMPANY_BITS = (1 << 17) - 1,
    ALL_READY = CAKE_MADE | TOR_COMING | FLOWERS_UP
};
enum { NOTHING_YET, WE_MARRY, WE_SHARE, NOT_TODAY, ANSWERS = 3 };
// None of this is saved. A favor is only written down when it's finished.
typedef struct {
    int hop, tune, row, scene, chat;
    unsigned corners, crowd, asked;
} Company;
