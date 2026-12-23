#pragma once

// The Thornwild, past the clearing where Old Hedge sat down. A big wood with a
// camp at the south end, and three enchanted nuisances for a warden to settle.
// Nobody has to come. No story asks for it, and nothing in here was ever alive.
enum {
    READ_HUNTS = 1, // The hunt book at Owlhold comes before any trail.
    ENTERED_WILD = 2,
    WILD_SIGNS = 4, // Nine bits, three signs for each quarry in order
    SAW_QUARRY = 1 << 11, // Three bits each from here on
    BEAT_QUARRY = 1 << 14,
    PAID_QUARRY = 1 << 17, // Written up in the book, and the keepsake taken
    SLED_HOARD = 1 << 20,
    MET_THISTLE = 1 << 21,
    WILD_BITS = (1 << 22) - 1
};
enum { RATTLEBRIAR, LAMPWICK, LONG_TOM, QUARRIES, SIGNS = 3 };
enum { WILD_LINE = -19 };
enum { NO_RANK, LAMP_WARDEN, ROAD_WARDEN, THORN_WARDEN, WARDEN_CAPTAIN };
typedef struct {
    const char *name, *notice, *lead; // The page in the book, and the needle
    const char *sign[SIGNS];
    const char *paid;
    int xp, coins;
} Hunt;
extern const Hunt hunts[QUARRIES];
extern const CryptWall wildHedges[];
extern const int wildHedgeCount;
extern const Point wildStones[], wildTrunks[];
extern const int wildStoneCount, wildTrunkCount;
