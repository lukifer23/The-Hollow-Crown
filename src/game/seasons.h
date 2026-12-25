#pragma once
#include <stdbool.h>

// The year that stopped. There's a wheel on the green with a season in each
// quarter, and it stuck on summer before anybody can remember. Three things are
// missing from it. Until they're back, and somebody pushes, it's always summer.
enum { SUMMER, AUTUMN, WINTER, SPRING, SEASONS };
enum { SEASON_DAYS = 5, YEAR_FINDS = 3, YEAR_SIGHTS = 8 };
enum { // p->year
    WHEEL_SEEN = 1,
    YEAR_FOUND = 1 << 1, // Three bits: the first leaf, the first snowflake and the first bud
    YEAR_HUNG = 1 << 4,  // Three more. Back on the wheel
    YEAR_TURNS = 1 << 7,
    YEAR_WEDGED = 1 << 8, // Izzy has a wedge, for anybody who'd like it to stay put
    YEAR_NOW = 9,         // Two bits: which quarter's at the top
    YEAR_DAYS = 11,       // Three bits: how many mornings it's been there
    YEAR_SAW = 1 << 14,   // Eight bits: two things to do in each season
    YEAR_BOOK = 1 << 22,  // Izzy's page is full
    YEAR_TOLD = 1 << 23,  // Izzy has had to look out of the window
    YEAR_BITS = (1 << 24) - 1
};
enum { FIND_LEAF, FIND_FLAKE, FIND_BUD, LEAF_HOPS = 3, FLAKE_WAIT = 150, SIGHT_SHOW = 150 };
typedef struct { // None of this is saved
    int hop, still, wet;
    bool said;
    float x, z;
    int show, playing; // Whatever you've just done, and how long it's still going on
    float spin;        // Of the wheel, slowing down
} Turning;
extern const char *const seasonNames[SEASONS];
