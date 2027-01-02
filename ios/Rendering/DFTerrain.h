#pragma once
#include "DFMetalGL.h"
#include "visibility.h"

// A single draw may join several pages. OR the light masks of their
// individual bounds, so an empty gap between the pages cannot cast.
static inline unsigned dfTerrainMaps(Bounds b) {
    return dfMetalShadowMask(b.lo.x,b.lo.y,b.lo.z,b.hi.x,b.hi.y,b.hi.z);
}
