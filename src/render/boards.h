#pragma once
#include "dungeon.h"

// The old boards passed through a second slab. A camera nudge at
// ankle height could expose a different side of every join at once.
// Lay the dark seams edge to edge with the pine, on the walking plane.
static inline void floorStrip(float l, float r, float back, float front, Color c) {
    quad((V){l, 0, back}, (V){r, 0, back}, (V){r, 0, front}, (V){l, 0, front}, c);
#if defined(__APPLE__)
    if (r-l>.03f && front-back>.03f) appleMaterial(nv-6,DFFloor);
#endif
}
