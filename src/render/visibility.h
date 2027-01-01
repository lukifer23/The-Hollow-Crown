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
enum { RIDGE_LINES = 13 };
typedef struct {
    const int16_t *surface;
    float distance;
} RidgeLine;
typedef struct {
    int count, tiles;
    float start;
    RidgeLine line[RIDGE_LINES];
} RidgeSector;
typedef struct {
    Halfspace side[6];
    V eye;
    int walls;
    ScreenWall wall[20];
    RidgeSector sector[4];
} Frustum;

#define WAGON_X (-10.f)
#define WAGON_Z (-19.4f)
void buildRidges(void);
void frameRidges(Frustum *f);
bool behindRidge(const Frustum *f, const Bounds *b);
Bounds measure(const Vertex *data, int count);
Bounds workingBounds(int id, V feet, float distance);
Frustum openLens(float yawRadians, float pitchRadians, float scale, V origin);
Frustum landscapeLens(float yawRadians, float pitchRadians, float scale, V origin);
// The lens the village is drawn with this frame. Houses hide what's behind them.
Frustum townLens(void);
#if defined(DF_IOS_PORT)
Frustum dfCoverLens(const Game *g);
// The current camera, including the presentation offsets in aim().
Frustum dfOpenLens(void);
#endif
bool inFrustum(const Frustum *f, const Bounds *b);
