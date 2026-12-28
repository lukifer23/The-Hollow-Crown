#pragma once
#include "game.h"

static inline bool closeTo(float x, float z, float a, float b, float radius) {
    float u = x - a, v = z - b;
    return u * u + v * v < radius * radius;
}

// Read the live position, including a changed shift or an event, in the
// same order for walking, landing and tests of a stationary scene.
static inline bool residentAtSite(const Game *g, int area, int index, Point *at) {
    int site = actorSite(index);
    if (!couldBeIn(site, area))
        return false;
    Site actor = liveSite(g, site);
    if (actor.area != area)
        return false;
    *at = (Point){actor.x, actor.z};
    return true;
}

bool otherOccupants(const Game *g, int area, float x, float z, float radius);
