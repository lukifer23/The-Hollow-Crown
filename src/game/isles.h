#pragma once
#include <stdbool.h>

// The Starless Isles, or the first of them. There's a patch of night with no
// stars in it. They haven't gone out. They're playing hide-and-seek, and for
// three hundred years nobody has come to find them.
enum {
    ASKED_YARA = 1, // After the last meeting, whichever way that went
    GOT_RING = 2,   // Ondra, Marram and Nod, in any order
    GOT_GLASS = 4,
    GOT_WICK = 8,
    LIT_HOMEWARD = 16,
    ON_ISLE = 32,
    MET_NOUGHT = 64,
    HEARD_COUNT = 128, // The game's on
    FOUND_SNEEZER = 256,
    FOUND_HIGH = 512,
    RAN_OFF = 1024, // Two bits: islands it has run out of. Three is caught.
    STARS_UP = 4096,
    LOOKED_UP = 8192, // From home, which is the point of it
    GAMES_WON = 14,   // Seven bits. For fun.
    ISLES_BITS = (1 << 21) - 1
};
enum { LAMP_BITS = GOT_RING | GOT_GLASS | GOT_WICK, ISLETS = 9, ISLE_ROCKS = 9, CHASES = 3, GAME_SPOTS = 6, HIDING = 3, RISING_TICKS = 420, PUFF_TICKS = 50, STAR_CARDS = 2 };
#define ISLE_FALL 4.6f // Everything's about a quarter as heavy up there
#define ISLE_JUMP 5.f
#define ISLE_WIDE 18
#define ISLE_DEEP 25
typedef struct {
    float x, z, r;
} Islet;
typedef struct {
    float x, z, r, h; // Round ones only. There aren't any corners up there.
} IsleRock;
extern const Islet islets[ISLETS];
extern const IsleRock isleRocks[ISLE_ROCKS];
// This visit. None of it is saved.
typedef struct {
    Point ground, from, to; // Where you last stood, and the cloud's opinion of that
    int puff, puffFor;
    int rising;    // Four stars, on their way up
    unsigned hid;  // One bit for each spot with somebody still in it
    int spotted;   // Ticks since the last one was found
    int lastSpot;
    bool paddled;  // Sasha has been congratulated
} IsleGame;
