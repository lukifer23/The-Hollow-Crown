#pragma once

// Three ewes at Gannet. Each animal owns a bit in each band of fold and
// an explicit position tag until it reaches the flags. A new day can only
// release them back up the slope once the shepherd knows where they are.
enum { FOLD_TARGET = -20, EWES = 3, ALL_EWES = 7, WOOL_GIFT = 64, TURNOUT = 128 };
typedef struct {
    Point at, steer;
    float yaw, phase, pace;
    int cooldown;
} Ewe;
typedef struct {
    Ewe ewes[EWES];
    int ringing, checkpoint;
    bool near;
} Flock;
typedef struct {
    const char *name;
    Point clover, stall, grazing;
    float size, speed;
    unsigned ribbon;
} Yearling;
extern const Yearling gannetEwes[EWES];
extern const Point foldGate;

static inline int inFold(const Save *p) {
    return (p->fold >> EWES) & ALL_EWES;
}
bool flockKnown(const Save *p);
bool flockValid(const Save *p);
const Chapter *flockPage(const Save *p);
Point flockGoal(const Save *p);
Point pastureAt(const Save *p, int i);
const char *barnWords(const Save *p);
