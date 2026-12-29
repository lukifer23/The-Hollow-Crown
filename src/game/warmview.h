#pragma once
#include "game.h"

// Stay on the traveler's side of the plane tangent to a nearby
// obstacle. A direct circle intersection snaps when the boom grazes it.
// Fade the clearance for a traveler already inside the safety margin.
static inline float tangentArm(float x, float z, float r, float dx, float dz, float wanted) {
    float toward = x * dx + z * dz;
    if (toward <= 0)
        return wanted;
    float d = dist(x, z);
    float clearance = fminf(r, .8f * d);
    return fminf(wanted, d * (d - clearance) / toward);
}

// Where the adults watch the lamps, and how much room the lens has.
Point warmLedge(int i);
float warmArm(const Game *g, float dx, float dz, float wanted);
