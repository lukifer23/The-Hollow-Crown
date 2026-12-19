#include "game.h"
const House houses[] = {
    {-9, -10, 3, 3, 4, 0xb74f3c}, {10, -12, 3.6, 3, 3.5, 0x315769}, {-12, 5, 4, 3, 4.8, 0x9c4145},
    {12, 6, 3.3, 3, 3, 0xc76c36}, {-7, 16, 3, 2.8, 3.1, 0x37677a},  {17, 17, 3, 3, 4, 0x90425a},
    {-23, -2, 3, 3, 4, 0x425477}, {26, -6, 4, 3, 4.5, 0xa43e32},    {-20, -19, 3, 3, 3, 0x567273}};
const int nhouses = COUNT(houses);
Tree trees[500];
int ntree;
static unsigned seed;
static float rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) * (1.f / 16777216);
}
float road(float z) {
    return z < 0    ? 1.6f * sinf(z * .18f)
           : z < 31 ? 0
                    : 8 * clamp((z - 31) / 36, 0, 1) + 3 * sinf((z - 31) * .17f);
}
float ground(float x, float z) {
    float h = clamp((fabsf(x) - 15) * .08f, 0, 1) * (1.5f + sinf(x * .16f) + sinf(z * .24f)) +
              clamp((z - 33) * .09f, 0, 1) * (2 + .8f * sinf(x * .22f) + .6f * cosf(z * .3f));
    return h * clamp((fabsf(z - 28) - 4) / 6, 0, 1) - 1.2f * clamp((4 - fabsf(z - 28)) / 2, 0, 1) +
           clamp((dist(x, z - 25) - 53) * .49f, 0, 16);
}
static bool box(float x, float z, float a, float b, float w, float d, float r) {
    return fabsf(x - a) < w + r && fabsf(z - b) < d + r;
}
static bool buildings(float x, float z, float r) {
    for (int i = 0; i < nhouses; i++) {
        House h = houses[i];
        if (box(x, z, h.x, h.z, h.w, h.d, r))
            return true;
    }
    return dist(x - 8, z - 69) < 4 + r || box(x, z, -3, 1, 1.45, 1.45, r);
}
void world(void) {
    seed = 81;
    ntree = 0;
    for (int k = 0; k < 1800 && ntree < COUNT(trees); k++) {
        float x = rnd() * 120 - 60, z = rnd() * 124 - 38;
        if (dist(x, z - 25) > 63 || fabsf(z - 28) < 4 || fabsf(x - road(z)) < 3.3f ||
            buildings(x, z, 2) || (fabsf(x) < 15 && z > -19 && z < 20))
            continue;
        bool ok = true;
        for (int i = 0; i < SITES; i++)
            if (!sites[i].area && dist(x - sites[i].x, z - sites[i].z) < 3)
                ok = false;
        for (int i = 0; i < ntree; i++)
            if (dist(x - trees[i].x, z - trees[i].z) < 2.6f)
                ok = false;
        if (ok)
            trees[ntree++] = (Tree){x, z, .65f + rnd() * .8f, (int)(rnd() * 5)};
    }
}
bool solid(int area, float x, float z, float r) {
    if (area) {
        if (fabsf(x) > (area == VAULT ? 8 : 5) - r || fabsf(z) > (area == VAULT ? 14 : 5) - r)
            return true;
        if (area == VAULT && fabsf(fabsf(x) - 6) < .6f + r && fabsf(fabsf(z) - 5) < .6f + r)
            return true;
        return false;
    }
    if (dist(x, z - 25) > 59 - r || buildings(x, z, r) ||
        (fabsf(z - 28) < 3.5f + r && fabsf(x) > 2.05f - r))
        return true;
    for (int i = 0; i < ntree; i++) {
        Tree t = trees[i];
        if (fabsf(t.x - x) < 2 && dist(t.x - x, t.z - z) < r + (t.kind == 4 ? .8f : .24f) * t.size)
            return true;
    }
    return false;
}
bool clear(int a, float x, float z, float u, float v) {
    int n = (int)(dist(u - x, v - z) * 4) + 1;
    for (int i = 1; i < n; i++)
        if (solid(a, x + (u - x) * i / n, z + (v - z) * i / n, .03f))
            return false;
    return true;
}

// When a later edition adds scenery to an old resting place, nudge the
// traveler onto nearby land in the same area. Never trust coordinates that
// are outside the world, even if their record has a valid checksum.
bool recoverPosition(Save *p) {
    if (!isfinite(p->x) || !isfinite(p->z))
        return false;
    if (p->area == FIELD) {
        if (dist(p->x, p->z - 25) > 59)
            return false;
    } else if (p->area == VAULT) {
        if (fabsf(p->x) > 8 || fabsf(p->z) > 14)
            return false;
    } else if ((p->area != INN && p->area != HOME) || fabsf(p->x) > 5 || fabsf(p->z) > 5) {
        return false;
    }
    if (!solid(p->area, p->x, p->z, .31f))
        return true;
    for (int r = 1; r <= 32; ++r) {
        for (int j = 0; j < 24; ++j) {
            float angle = j * (2 * PI / 24);
            float x = p->x + r * .25f * sinf(angle), z = p->z + r * .25f * cosf(angle);
            if (!solid(p->area, x, z, .45f)) {
                p->x = x;
                p->z = z;
                return true;
            }
        }
    }
    return false;
}
