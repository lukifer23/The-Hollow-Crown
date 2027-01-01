#pragma once

// Dot's hunt book, the second one. Four trails across the open country, and at
// the end of each a hollow with one enchanted nuisance in it. They're a plow, a
// pump, a draught and a harp. None of them was ever alive, and any of them can
// be sung to sleep instead.
enum { OLD_HARROW, THE_SPOUT, THE_DRAUGHT, TANGLE_HARP, HOLLOWS };
enum { TRAIL_CLUES = 3, LAIR_PROPS = 3, PEGS_ROUND = 4 };
enum { // p->second
    READ_SECOND = 1, // Dot teaches you the song at the same time
    CLUE = 1 << 1,   // Twelve bits, three for each in order
    ENTERED_HOLLOW = 1 << 13,
    SAW_NUISANCE = 1 << 17,
    SETTLED_IT = 1 << 21,
    SANG_IT = 1 << 25, // Sung to sleep, rather than knocked flat
    SECOND_BITS = (1 << 29) - 1
};
enum { // p->thanks
    THANKED = 1, // Four bits. Written up, and the keepsake taken
    DOT_COINS = 40, // For each. See huntPay for any that don't fit
    TUCKED_AWAY = 1 << 4, // Four bits. Whatever was left in the hollow
    THANKS_BITS = (1 << 8) - 1
};
enum { HOLLOW_LINE = -9, HOLLOW_WIDE = 14, HOLLOW_DEEP = 18 };
enum { LULL_COST = 14, LULL_CONTACT = 20, FURROWS = 20, SPROUT_TICKS = 96, SPROUT_UP = 30, DOOR_SHUT = 170, GURGLE = 170, SLUMP = 230 };
#define LULL_REACH 5.2f
typedef struct {
    Point at;
    int left; // Counts down. Something comes up when there's SPROUT_UP to go
} Furrow;
typedef struct {
    Furrow furrow[FURROWS];
    int next, since;     // Which furrow is next, and how long since the last
    int door[LAIR_PROPS];     // Shut for a little longer
    int peg, quiet;      // Which one's shining, and which have been turned
    int song;            // Ticks left of the notes that you can see
} Hollow;
typedef struct {
    const char *name, *notice, *lead;
    const char *clue[TRAIL_CLUES];
    const char *paid, *asleep; // What it's like afterwards
    int land, area, page;      // Where the trail is, and where it ends
} Nuisance;
extern const Nuisance nuisances[HOLLOWS];
bool hollowBank(float x, float z, float r, float height);
extern const Point hollowProps[HOLLOWS][LAIR_PROPS], harpPegs[PEGS_ROUND];
