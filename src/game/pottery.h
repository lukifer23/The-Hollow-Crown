#pragma once

// The old family uses one kiln. A piece of clay is only a draft until
// fired. From then on each exchange changes which pot is free.
enum {
    POT_TRACK = 1,
    POT_TAPPED = 2,
    GLAZE_SHIFT = 2,
    GLAZE_MASK = 12,
    SWAP_SHIFT = 4,
    SWAP_MASK = 48,
    HULL_LIT = 64,
    POT_BITS = 127,
    POT_TARGET = -22,
    CRAB_TARGET = -23
};
enum { CLAY_FOOT, CLAY_BELLY, CLAY_LID };
enum { KNOCK_TWICE, THROW_POT, SHARE_POTS, LIGHT_FEAST };
typedef struct {
    int mode, size[3], row, glaze, flash, message, step;
    bool hints;
} Pottery;
static inline int potGlaze(const Save *p) {
    return (p->borrowers & GLAZE_MASK) >> GLAZE_SHIFT;
}
static inline int tradedPots(const Save *p) {
    return (p->borrowers & SWAP_MASK) >> SWAP_SHIFT;
}
extern const int clayForm[3];
int roomFor(const Save *p, int i);
bool potKnown(const Save *p);
bool validPottery(const Save *p);
int potteryLead(const Save *p);
const Chapter *potsChapter(const Save *p);
