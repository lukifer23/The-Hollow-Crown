#include "render.h"

// Whether there's a whole house between here and somebody. If the lines past
// both their elbows go through the same four walls, and the line over their hat
// is still under the eaves, then nobody could see so much as a boot.
static bool through(const House *h, float x, float z, float *leaves) {
    float w = h->w - .12f, d = h->d - .12f, from = 0, to = 1, dx = x - eye.x, dz = z - eye.z;
    const float at[] = {eye.x - h->x, eye.z - h->z}, way[] = {dx, dz}, half[] = {w, d};
    for (int k = 0; k < 2; k++) {
        if (fabsf(way[k]) < 1e-5f) {
            if (fabsf(at[k]) > half[k])
                return false;
            continue;
        }
        float a = (-half[k] - at[k]) / way[k], b = (half[k] - at[k]) / way[k];
        from = fmaxf(from, fminf(a, b));
        to = fminf(to, fmaxf(a, b));
    }
    *leaves = to;
    return from > .001f && to < .999f && from < to;
}
bool behindHouse(int area, V feet, float half, float tall) {
    if (area != FIELD)
        return false;
    float dx = feet.x - eye.x, dz = feet.z - eye.z, d = dist(dx, dz);
    if (d < 4)
        return false;
    float sx = -dz / d * half, sz = dx / d * half;
    for (int i = 0; i < nhouses; i++) {
        const House *h = houses + i;
        float a, b;
        if (!through(h, feet.x + sx, feet.z + sz, &a) || !through(h, feet.x - sx, feet.z - sz, &b))
            continue;
        float far = fmaxf(a, b), eaves = ground(h->x, h->z) + h->h - .2f;
        if (eye.y < eaves && eye.y + (feet.y + tall - eye.y) * far < eaves)
            return true;
    }
    return false;
}
