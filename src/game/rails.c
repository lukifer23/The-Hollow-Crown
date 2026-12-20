#include "game.h"

// The same inclined upper beam and upright posts as verge.c. Avoid
// sampling terrain unless the footprint overlaps a run and the top matters.
bool railBlocks(float x, float z, float r, float h) {
    if (h > 2.1f ||
        !(fabsf(x) <= HEARTH_RADIUS && z >= SOUTH_ORIGIN && z <= HEART_Z + HEARTH_RADIUS))
        return false;
    const Relief *page = reliefAt(blockX(x), blockZ(z));
    if (!page)
        return false;
    for (int k = page->rails; railRefs[k]; ++k) {
        const SplitRail *b = &rails[railRefs[k] - 1];
        float u = x - b->x, v = z - b->z;
        float t = clamp((u * b->dx + v * b->dz) / (b->dx * b->dx + b->dz * b->dz), 0, b->count);
        float dx = u - t * b->dx, dz = v - t * b->dz;
        float reach = r + .142f;
        if (dx * dx + dz * dz > reach * reach)
            continue;
        int post = (int)(t + .5f);
        float tx = u - post * b->dx, tz = v - post * b->dz;
        bool cap = tx * tx + tz * tz <= reach * reach;
        if (!cap && dx * dx + dz * dz > (r + .086f) * (r + .086f))
            continue;
        if (h < .35f)
            return true;
        float foot = ground(x, z) + h;
        if (cap && foot < ground(x - tx, z - tz) + 1.26f)
            return true;
        int index = (int)t;
        float a = b->x + index * b->dx, c = b->z + index * b->dz;
        float low = ground(a, c), high = ground(a + b->dx, c + b->dz);
        if (foot < low + (t - index) * (high - low) + .896f)
            return true;
    }
    return false;
}
