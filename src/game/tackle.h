#pragma once
#include <stdbool.h>

// Gone fishing. Six new waters, seventeen new fish, and somebody called Fathom
// who's been at it for forty years and has never caught one.
enum {
    A_TROUT, A_HUSHFIN, AN_EEL, // The three everybody knows. These are for the pot
    RAINDROP, MOON_CARP, WHEEL_PERCH, UMBRELLA_BREAM, PANCAKE, FLYING_PLAICE, FOGHORN, MITTEN_FISH, SNOW_PUFFER, TOAST_FISH, KETTLE_COD,
    LANTERN_GUPPY, NOBODY_FISH, MIRROR_MULLET, TOMORROW_TROUT, SLIPPER_EEL, GOT_AWAY, FISH_KINDS
};
enum { OLD_FISH = 3, NEW_FISH = FISH_KINDS - OLD_FISH, FISH_WORDS = 5, SPOTS = 6 };
enum { // When they bite
    ANY_TIME, IN_RAIN, IN_SNOW, IN_FOG, IN_WIND, AT_NIGHT, AT_DAWN, LAST_OF_ALL
};
enum { MET_FATHOM = 1, OWNS_FLOAT = 2, OWNS_GOLD_ROD = 4, FATHOM_BITS = 7 };
enum { FLOAT_AT = 10 }; // Kinds in the book
typedef struct {
    int water, when, low, high;
    const char *name, *landed, *hint; // What you say when it comes up, and what the book says before that
} Fish;
typedef struct {
    int site, area;
    float x, z, yaw, level; // Where your eyes are, which way they look, and how high the water is
} FishingSpot;
extern const Fish fishes[FISH_KINDS];
extern const FishingSpot fishingSpots[SPOTS];
