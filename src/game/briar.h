#pragma once

// Briar Edge, off the road through Blackroot. The second signed danger zone.
// Nobody is ever sent here. The lamp post is safe, and so is everything south of
// the gold line. Past it everything is made of straw, thorns or spite.
enum {
    READ_RED_SIGN = 1, // The sign comes first. The second try opens the gate.
    ENTERED_BRIAR = 2,
    SAW_HEDGEBACK = 4,
    SAW_GLOAMCAP = 8,
    SAW_STRAW = 16,
    SAW_OLD_HEDGE = 32,
    BEAT_HEDGEBACK = 64,
    BEAT_GLOAMCAP = 128,
    BEAT_STRAW = 256,
    READ_POST_BOOK = 512, // Brock lights the lamp here every evening
    STUMP_HOARD = 1024,
    CART_HOARD = 2048,
    BEAT_OLD_HEDGE = 4096,
    BRAMBLE_STEP = 8192, // A close dodge snags whoever swung.
    BRIAR_BITS = (1 << 14) - 1
};
enum { BRIAR_LINE = -12 };
enum { UNDERGROUND = 64, STUCK = 110, CHARGE = 56 };
#define CHARGE_STEP .19f
extern const CryptWall briarHedges[];
extern const int briarHedgeCount;
extern const Point briarStones[]; // Old Hedge can be made to run into these.
extern const int briarStoneCount;
extern const Point briarTrunks[];
extern const int briarTrunkCount;
