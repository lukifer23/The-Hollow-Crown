#pragma once

// An inn of your own, beside the road at Bellwater. Hettie Larch kept it for
// forty years. One wallet pays for all of it, nothing here is ever taken back,
// and staying away for a week costs nobody a coin.
enum {
    READ_SALE = 1, // The board outside
    MET_HETTIE = 2,
    SAW_INN = 4, // Looking round is free
    OWN_INN = 8,
    MENDED = 16, // One bit for each repair, in the order below
    HIRED_BRAM = 1 << 9,
    HIRED_FIG = 1 << 10,
    INN_OPENED = 1 << 11,
    TEA_TODAY = 1 << 12, // These two are cleared at sunrise.
    BLOOM_TODAY = 1 << 13,
    READ_CELLAR = 1 << 14, // The note comes first. The second try opens the hatch.
    ENTERED_CELLAR = 1 << 15,
    SAW_POTLING = 1 << 16,
    SAW_SKILLET = 1 << 17,
    SAW_COPPER = 1 << 18,
    BEAT_POTLING = 1 << 19,
    BEAT_SKILLET = 1 << 20,
    BEAT_COPPER = 1 << 21,
    CELLAR_HOARD = 1 << 22,
    INN_NAME = 1 << 23,  // Three bits
    INN_PAINT = 1 << 26, // Two bits
    INN_SHELF = 1 << 28, // Three bits
    INN_BITS = 0x7fffffff
};
// Append only. The selected job travels as one plus its repair number.
enum { MEND_HEARTH, MEND_KITCHEN, MEND_ROOMS, MEND_STABLE, MEND_GARDEN, REPAIRS };
enum { SIGNBOARDS = 8, HOUSE_PAINTS = 4, SHELF_THINGS = 8 };
enum {
    INN_PRICE = 120,
    OPENING = 3,      // Repairs done before the first guests come
    TILL_DAYS = 8,    // The till waits this long, and then it simply waits.
    LARDER_DAYS = 8,
    GUESTS_LIKE_FIG = 3,
    WAGE = 2,
    BED_PRICE = 2,
    INN_GUESTS = 3,   // Friends who turn up in person
    GARDEN_KEEPS = 3  // Blooms you can carry before the garden keeps the next one
};
typedef struct {
    int site, coins;
    struct {
        int item, count;
    } goods;
    const char *name, *job, *before, *after;
} Repair;
extern const Repair repairs[REPAIRS];
extern const char *const signboards[SIGNBOARDS];
extern const Color shutterPaints[HOUSE_PAINTS];
enum { INN_ACCOUNT, INN_WORK, INN_LOOKS, INN_TABS };
enum { INN_BROWSE, INN_BUY, INN_MEND, INN_HIRE };
enum { LARDER_GOODS = 3 };
extern const int larderGoods[LARDER_GOODS];

typedef struct {
    int tab, review, repair;
    bool agree, barter, fromDesk;
} Lodge;
enum { INN_DINAH = 6, INN_FRIENDS };
typedef struct {
    const char *name, *hello, *later;
} InnFriend;
extern const InnFriend innFriends[INN_FRIENDS];

enum { CELLAR_LINE = -7, LID_AWAY = 150, LID_BACK = 66, LID_TOSS = 12 };
extern const CryptWall cellarWalls[];
extern const int cellarWallCount;
