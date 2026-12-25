#pragma once
#include <stdbool.h>

// Here I come. Nine stars are out, and there used to be a skyful. The last star
// got to ten a long time ago, and nobody ever said the next bit. So everybody
// comes, and says it together. Then you get to join them up.
enum { SKY_GUESTS = 5, DARK_ROCKS = 6, STAR_STONES = 3, SEEKERS = 4, WHISPERS = 3, US_STARS = 9, US_WIDE = 10, US_DEEP = 6, US_NAMES = 16 };
enum { // p->skyful
    ASKED_SKY = 1,
    INVITED = 2, // Five bits: Mizzle, Bilge, Mr. Pockets, Mrs. Overhead and Doohickey
    HID_WELL = 64, // It was their turn to look
    SAW_DARK = 128,
    SAW_SHUSH = 256,
    HAS_WORD = 512, // Nought says it can stop now
    BEAT_SHUSH = 1024,
    TOLD_SHUSH = 2048, // Or this, and nobody has to fight anybody
    JAR_FOUND = 4096,
    COUNTED_TEN = 8192, // Ready or not
    DREW_US = 16384, // And p->us says where
    SKYFUL_BITS = (1 << 15) - 1
};
enum { ALL_INVITED = 31 * INVITED };
enum { DARK_LINE = 5, HIDE_TICKS = 2400, SPOT_TICKS = 14, GRACE_TICKS = 170, SHUSH_SEEN = 270, STONE_REST = 300, STONE_WARM = 90 };
#define DARK_WIDE 13
#define DARK_DEEP 21
typedef struct {
    float x, z, r, h;
} DarkRock;
extern const DarkRock darkRocks[DARK_ROCKS], starStones[STAR_STONES];
extern const float skySeats[SKY_GUESTS][2]; // On Nought's island, once they've been asked
extern const char *const usNames[US_NAMES];
// None of this is saved, except by finishing it.
typedef struct {
    int hiding, found, spot, grace, foundBy; // Ticks left to hide, and how it's going
    int count;                               // One, two, three...
    int rising;                              // All of them
    int cell, placed, name;                  // The page with the stars on
    signed char at[US_STARS];
    int seen, stone, warm, rest[STAR_STONES], pops; // The Shush, and what it's standing by
    unsigned again, paid;
} SkyTrip;
