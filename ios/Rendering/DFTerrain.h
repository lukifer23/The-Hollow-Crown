#pragma once
#include "DFMetalGL.h"
#include "visibility.h"

// A single draw may join several pages. OR the light masks of their
// individual bounds, so an empty gap between the pages cannot cast.
static inline unsigned dfTerrainMaps(Bounds b) {
    return dfMetalShadowMask(b.lo.x,b.lo.y,b.lo.z,b.hi.x,b.hi.y,b.hi.z);
}

/* The Watch meshes carry a grey shade. Keep it in R and use the two
   spare bytes for the horizontal part of the unit normal. Both meshes
   see the same two-metre grid, even across a page or LOD boundary. */
typedef struct {
    unsigned char x, z;
} DFCliff;
static inline DFCliff dfCliff(int x, int z) {
    const int west = COUNTRY_SIDE * FIELD_CELL, east = EAST_END * FIELD_CELL;
    const int low = HEART_Z + PASS_ROW * FIELD_CELL, high = low + SOUTH_SIDE * FIELD_CELL;
    int l = x == west ? x : x - 2, r = x == east ? x : x + 2;
    int b = z == low ? z : z - 2, t = z == high ? z : z + 2;
    float nx = (fieldSample(l, z) - fieldSample(r, z)) / (r - l);
    float nz = (fieldSample(x, b) - fieldSample(x, t)) / (t - b);
    float scale = 127.f / sqrtf(1.f + nx * nx + nz * nz);
    return (DFCliff){(unsigned char)(128.5f + scale * nx), (unsigned char)(128.5f + scale * nz)};
}
