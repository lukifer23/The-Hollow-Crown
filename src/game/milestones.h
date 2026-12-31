#pragma once
#include <stdbool.h>

// What stands by the long empty stretches of road. Somebody's work, or a place to
// sit out of the rain. tests/milestones.c measures how far apart they are.
enum { HAYRICK, WOODPILE, LAUNDRY, SKEPS, DRY_WALL, VIEW_BENCH, NET_RACK, TARRED_BOAT, CLAMP, SALT_PANS, LOOSE_WHEEL, REFUGE, STOP_KINDS };
typedef struct {
    int kind;
    float x, z, yaw; // Facing the road
    const char *day, *night, *after; // After the last meeting, or once you've a share in it
    int trade;                       // Whose share. -1 for the meeting
} Milestone;
extern const Milestone mileposts[];
int milestoneCount(void);
bool milestoneDone(const Save *p, int k); // The work's finished, or the place is mended
bool wetOut(const Save *p); // Raining hard enough to fetch the washing in
bool milestoneBlocks(const Save *p, int area, float x, float z, float r);
void milestoneVisit(Game *g, int site);
