#pragma once
#include <stdbool.h>

// Six houses in Brindlewick that used to be shut. Nothing in any of them is
// needed for a story, and there's nothing in them to be afraid of.
enum { SWEET_HOUSE, TALLA_HOUSE, TOR_HOUSE, CAT_HOUSE, LOST_HOUSE, CLOCK_HOUSE, HOUSEHOLDS };
#if defined(DF_IOS_PORT)
// The stew sits at the centre of the table. Its approach marker is
// beside the table so the traveler can still reach it on foot.
#define DF_STEW_X 3.7f
#define DF_STEW_Z (-3.4f)
#endif
enum { KITTENS = HOUSEHOLDS, LOST_THINGS = 3, CLOCKS = 3, SHADES = 3, LEVERS = 3 };
enum {
    SAW_HOUSE = 1,         // One bit for each household, in the order above
    FOUND_KITTEN = 1 << 6, // One hiding in each house
    MET_TIBB = 1 << 12,
    CATS_HOME = 1 << 13,
    HOUSE_CAT = 1 << 14, // Three bits. Whichever one followed you home, from one.
    SHADES_DONE = 1 << 17,
    CLOCKS_DONE = 1 << 18,
    TOAST_DONE = 1 << 19,
    CARRIED = 1 << 20,  // Two bits. One lost thing at a time, from one.
    RETURNED = 1 << 22, // One bit for each lost thing
    SHOP_SHARE = 1 << 25, // Two bits. What has been put into the sweet shop.
    TOAST_TODAY = 1 << 27, // Cleared at sunrise
    HOMES_BITS = (1 << 28) - 1,
    ALL_KITTENS = (FOUND_KITTEN << KITTENS) - FOUND_KITTEN,
    ALL_RETURNED = 7 << 22
};
enum { SWEETS = 4, SHOP_PARTS = 3, SHOP_DAYS = 8, SWEET_ROWS = SWEETS + 2 };
typedef struct {
    const char *name, *words, *eaten;
    int price;
} Sweet;
typedef struct {
    const char *name, *words, *done;
    int price, rate; // Coins a day once this is paid for
} ShopPart;
extern const Sweet sweets[SWEETS];
extern const ShopPart shopParts[SHOP_PARTS];
extern const char *const kittenNames[KITTENS];
// Forgotten at the door. Only the finished puzzle is written down.
typedef struct {
    int hour[CLOCKS], lever, shade, eaten, again, trade;
    int feather; // Ticks of being waved about
    bool sure;
    unsigned char settling; // A dragon folding up for the night. Forgotten at the door.
} Household;
