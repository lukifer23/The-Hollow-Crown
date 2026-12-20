#pragma once

#define MALLOW_SCALE .93f
#define MALLOW_EFFORT (5.1f / (MALLOW_SCALE * GALLOP_SPEED))

// Tag 236 follows the lasting changes, tag 237 is progress along a road
// (or the departure time of the regular post), tag 238 is living flowers.
enum {
    HART_TARGET = -19,
    SOUTH_FRACTION = 16384,
    SPRIGS = 12,
    FULL_WREATH = (1 << SPRIGS) - 1,
    MAIL_PERIOD = 12960
};
enum {
    HONEY_REST,
    SEEK_HAWK,
    HAWK_REST,
    SEEK_BEECH,
    BEECH_REST,
    WAKING_WOOD,
    VOWS_ALIGHT,
    FAMILY_RING
};
typedef struct {
    Point at;
    float yaw, pace, step;
    int checkpoint;
} Procession;

bool southernMark(int mark);
bool garlandKnown(const Save *p);
bool garlandValid(const Save *p);
bool followsLane(const Save *p);
int garlandMark(const Save *p);
const Chapter *garlandPage(const Save *p);
const char *garlandWords(const Save *p, int mark);
const char *garlandAction(const Save *p, int mark);
Point garlandGoal(const Save *p);
Point sprigAt(int i);
Point mailPoint(int leg, int progress);
float mailDistance(int leg);
int sprigCount(const Save *p);
void placeHart(const Save *p, Procession *walk);
