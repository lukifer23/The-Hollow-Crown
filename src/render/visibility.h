#pragma once
#include "render.h"

// Build once per static draw range, including trees and eaves that reach
// beyond a page. An empty range is never visible.
typedef struct {
    V lo, hi;
} Bounds;
typedef struct {
    V normal;
    float offset;
} Halfspace;
typedef struct {
    Halfspace side[6];
} Frustum;

Bounds measure(const Vertex *data, int count);
Frustum landscapeLens(float yawRadians, float pitchRadians, float scale, V origin);
bool inFrustum(const Frustum *f, const Bounds *b);
