#pragma once
#include "game.h"

static inline bool closeTo(float x, float z, float a, float b, float radius) {
    float u = x - a, v = z - b;
    return u * u + v * v < radius * radius;
}

// Read the live position, including a changed shift or an event, in the
// same order for walking, landing and tests of a stationary scene.
bool residentAtSite(const Game *g, int area, int index, Point *at);

bool otherOccupants(const Game *g, int area, float x, float z, float radius);

#if defined(__APPLE__)
float appleFixtureLift(const Save *p,float dx,float dz,float focus,
                       float slope,float reach,float snowHeight,float *amount);
#endif
