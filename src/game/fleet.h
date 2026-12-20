#pragma once

// The low two bits record the pattern and the thank-you. Each pupil then owns
// a permanent two-bit slot. Empty slots are legal only before the first launch.
enum {
    NELL_PLAN = 1,
    SHARED_LIGHT = 2,
    BOATS = 7,
    SAIL_BEAT = 36,
    LAUNCH_TICKS = SAIL_BEAT * (BOATS + 3)
};
enum { SUN_SAIL = 1, SWAN, MOTH };
static inline int sailFor(int fleet, int slot) {
    return (fleet >> (2 + 2 * slot)) & 3;
}
static inline bool afloat(const Save *p) {
    return (p->fleet >> 2) != 0;
}
typedef struct {
    bool confirm;
    int launch, design, pupil;
} Launch;
typedef struct {
    const char *name, *wish;
    int favorite;
} Pupil;
extern const Pupil classRoll[BOATS];
const Chapter *fleetChapter(const Save *p);
bool fleetValid(const Save *p);
const char *paperShape(int sail);
bool waitForWax(const Save *p);
