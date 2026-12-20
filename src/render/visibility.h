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
// A solid house can hide complete field patches. Each axis-facing
// wall defines a shadow with straight sides in coordinates from the eye.
typedef struct {
    float depth, left, right, bottom, top;
    int axis;
} ScreenWall;
typedef struct {
    Halfspace side[6];
    V eye;
    int walls;
    ScreenWall wall[20];
} Frustum;

Bounds measure(const Vertex *data, int count);
Frustum landscapeLens(float yawRadians, float pitchRadians, float scale, V origin);
bool inFrustum(const Frustum *f, const Bounds *b);
