#pragma once
#include "game.h"

// One static byte per junction before deduplication. A bit means the
// entire edge fits Rowan outdoors, or a traveller with room to steer.
enum { PATH_SIDE = 8 };
typedef struct {
    int x, z, cols, rows, scale;
    const uint16_t *pages;
} Footmap;
static const int stepX[8] = {1, 1, 0, -1, -1, -1, 0, 1};
static const int stepZ[8] = {0, 1, 1, 1, 0, -1, -1, -1};

static inline Point spot(Footmap m, int x, int z) {
    return (Point){(float)(m.x + x) / m.scale, (float)(m.z + z) / m.scale};
}

// Follow the collision surface, including deck approaches. Look in both
// directions on steep slopes so going back is possible too.
static inline bool gradeLine(int area, Point a, Point b, float radius, bool descending) {
    float d = dist(b.x - a.x, b.z - a.z);
    int n = 1 + (int)(d * 5);
    // Scale the rise by sample length, so a long shortcut and a
    // sequence of short grid steps test the same maximum gallop slope.
    float stride = GALLOP_SPEED * DT;
    float limit = stepRise(stride) * (d / n) / stride + .0001f;
    bool raised = area == FIELD && (fmaxf(fabsf(a.x), fabsf(b.x)) > 62 || fminf(a.z, b.z) < -38 ||
                                    fmaxf(a.z, b.z) > 86);
    float y = raised ? surface(area, a.x, a.z) : 0;
    for (int i = 1; i <= n; i++) {
        float x = a.x + (b.x - a.x) * i / n, z = a.z + (b.z - a.z) * i / n;
        if (solid(area, x, z, radius))
            return false;
        if (raised) {
            float h = surface(area, x, z);
            if (h - y > limit || (!descending && y - h > limit))
                return false;
            y = h;
        }
    }
    return true;
}
static inline bool footLine(int area, Point a, Point b, float radius) {
    return gradeLine(area, a, b, radius, false);
}
