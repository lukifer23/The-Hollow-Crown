#pragma once
#include "render.h"

// Painting a 16 m parcel queries the same roads hundreds of times. Clip the
// list once. Keep two metres past the verge for the Drowned March, where a
// positive corner (+25 cm to the street) is interpolated against its nearest
// neighbour a metre away. Distant negative values only mean "under water".
typedef struct {
    Point a, b;
    float width;
} Verge;
typedef struct {
    int area, n;
    Verge roads[32];
} Parcel;

static inline void nearbyRoads(Parcel *p, int area, int x, int z) {
    p->area = area;
    p->n = 0;
    for (int i = 0; i < ntrails; i++) {
        const Trail *t = trails + i;
        if (t->area != area)
            continue;
        float r = t->radius + 2;
        for (int j = 1; j < t->n; j++) {
            Point a = t->points[j - 1], b = t->points[j];
            if ((a.x < x - r && b.x < x - r) || (a.x > x + 16 + r && b.x > x + 16 + r) ||
                (a.z < z - r && b.z < z - r) || (a.z > z + 16 + r && b.z > z + 16 + r))
                continue;
            if (p->n == COUNT(p->roads)) {
                p->n = -1; // Crowded crossroads can always use the complete survey.
                return;
            }
            p->roads[p->n++] = (Verge){a, b, t->radius};
        }
    }
}

// Same arithmetic and segment order as nearTrail and marchStreet. Even one
// misplaced blade of grass would change the random sequence for the cell.
static inline float roadDistance(const Verge *v, float x, float z) {
    float dx = x - v->a.x, dz = z - v->a.z;
    float u = v->b.x - v->a.x, w = v->b.z - v->a.z;
    float k = clamp((dx * u + dz * w) / (u * u + w * w), 0, 1);
    dx -= u * k;
    dz -= w * k;
    return dx * dx + dz * dz;
}
static inline bool onLocalRoad(const Parcel *p, float x, float z) {
    if (p->n < 0)
        return onTrail(p->area, x, z, 0);
    for (int i = 0; i < p->n; i++) {
        const Verge *v = p->roads + i;
        if (roadDistance(v, x, z) < v->width * v->width)
            return true;
    }
    return false;
}
static inline float quayEdge(const Parcel *p, float x, float z) {
    if (p->n < 0)
        return marchStreet(x, z);
    float depth = -99;
    for (int i = 0; i < p->n; i++) {
        const Verge *v = p->roads + i;
        depth = fmaxf(depth, v->width - sqrtf(roadDistance(v, x, z)));
    }
    return depth;
}
