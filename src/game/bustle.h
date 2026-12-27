#pragma once
#include <stdbool.h>

// Comings and goings. Somebody's always off somewhere with something, and it's
// got nothing to do with you. Where they are is worked out from the clock, so
// none of it is saved, only which of them you've spotted.
enum {
    HAY_CART,
    GOOSE_SCHOOL,
    HAT_CHASE,
    LATE_STROLL,
    WASHTUB,
    SLEDGE_RUN,
    LANTERN_WALK,
    SNAIL_RACE,
    PARCEL_TOWER,
    SHEEP_OUT,
    BALLOON,
    CAT_CAPTAIN,
    OUTINGS,
    ALL_SPIED = (1 << OUTINGS) - 1
};
typedef struct {
    short area;
    unsigned char opens, shuts; // By the clock on the wall
    bool back;                  // The same way home again, or else round in a ring
    float pace, high;           // Meters a second, and how far off the ground
    int count;
    const Point *way;
} Outing;
extern const Outing outings[OUTINGS];
typedef struct {
    const char *name, *clue, *story, *when;
    int near; // Somewhere on the map that's close to where they go by
} Spied;
extern const Spied spied[OUTINGS];
typedef struct {
    int late;  // They wait for you to get out of the way, and then they hurry a bit
    int stare; // How long you've been looking
} Bustle;
// Where the one who's `behind` meters after the first has got to. False when
// they're all at home.
typedef struct {
    Point at;
    float yaw, gone, whole; // How far along, and how far it is altogether
    bool returning;
} Whereabouts;
bool outingAt(const Save *p, int k, int late, float behind, Whereabouts *w);
bool caughtSight(const Save *p, int k, const Whereabouts *w);
enum { ENOUGH_SPIED = 8, SPY_PIN = -10240, SPY_TARGET = -28 };
int spiedCount(const Save *p);
int nextSpied(const Save *p); // Something you haven't spotted, out just now if there is one. -1 if there's nothing left that you could get to
bool canSpy(const Save *p, int area); // Whether you've been there, so that nothing's given away
