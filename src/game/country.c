#include "game.h"
#include <assert.h>

// The collision survey is small enough to keep for inactive saves. Large
// meshes and painted surfaces belong to the current landscape alone.
static Grove surveys[OUTDOORS];
Grove *grove(int area) {
    assert(outside(area));
    return &surveys[surveyIndex(area)];
}

const GreatTree elders[] = {
    {{0, 64}, 8.72f, OLD_TREE}, {{-34, -1}, 5.28f, BAKER},  {{-13, -14}, 5.13f, LUTE},
    {{13, -14}, 5.13f, DYER},   {{34, -1}, 5.28f, BINDERY}, {{-32, 31}, 4.14f, -1},
    {{34, 31}, 4.62f, -1},      {{-44, 42}, 3.85f, -1},     {{46, 41}, 3.99f, -1},
    {{-25, 57}, 4.11f, -1},     {{29, 55}, 3.84f, -1},      {{0, -7}, 3.66f, -1},
    {{-48, 21}, 3.7f, -1},      {{48, 20}, 3.84f, -1}};
const int nelders = COUNT(elders);
// The four entrances in the Common Tree are open all the way through.
const GreatTree redwoods[] = {{{-41, 5}, 4, -1},     {{-36, 23}, 3.84f, -1}, {{-18, 24}, 4, -1},
                              {{-25, 4}, 3.64f, -1}, {{-4, -13}, 5.58f, -1}, {{-16, -21}, 3.5f, -1},
                              {{13, -12}, 3.7f, -1}, {{22, 9}, 4.12f, -1},   {{40, 2}, 4.7f, -1},
                              {{18, 28}, 4.3f, -1},  {{43, 33}, 6.1f, -1},   {{-42, 45}, 4.3f, -1},
                              {{-12, 60}, 3.2f, -1}, {{13, 64}, 4.66f, -1},  {{1, 79}, 5.6f, -1},
                              {{-32, 64}, 4.5f, -1}, {{42, 49}, 4.1f, -1},   {{-48, 34}, 3.7f, -1}};
const int nredwoods = COUNT(redwoods);
const Trail trails[] = {
    {MARCH, 2.7f, 2, {{-54, 16}, {-30, 16}}},
    {MARCH, 6, 2, {{-31, 15}, {-30, 17}}},
    {MARCH, 1.9f, 2, {{-26, 16}, {-13, 16}}},
    {MARCH, 7.5f, 2, {{-6, 16}, {-5.6f, 20}}},
    {MARCH, 2.2f, 4, {{-6, 24}, {-9, 34}, {-16, 43}, {-16, 50}}},
    {MARCH, 2.2f, 4, {{-6, 12}, {-2, 0}, {-8, -9}, {-8, -15}}},
    {MARCH, 5, 2, {{-17, 51}, {-15, 53}}},
    {MARCH, 5, 2, {{-9, -16}, {-7, -18}}},
    {MARCH, 1.9f, 2, {{0, 20}, {19, 20}}},
    {MARCH, 7, 2, {{24, 19}, {26, 21}}},
    {MARCH, 2.2f, 4, {{26, 17}, {34, 10}, {36, 0}, {30, -8}}},
    {MARCH, 4.6f, 2, {{30, -9}, {28, -11}}},
    {MARCH, 1.9f, 2, {{25, 24}, {25, 48}}},
    {MARCH, 8, 2, {{23, 53}, {27, 55}}},
    {BELLBOUGH,
     2.42f,
     7,
     {{-52, 16}, {-38, 16}, {-30, 13}, {-20, 16}, {0, 16}, {20, 16}, {32, 25}}},
    {BELLBOUGH, 2.07f, 6, {{0, -2}, {0, 16}, {0, 32}, {0, 36}, {0, 56}, {0, 69}}},
    {BELLBOUGH,
     1.57f,
     8,
     {{-29, 13}, {-28, 18}, {-25, 23}, {-30, 31}, {-33, 41}, {-32, 52}, {-22, 61}, {-8, 69}}},
    {BELLBOUGH,
     1.5f,
     8,
     {{32, 25}, {29, 32}, {33, 40}, {34, 46}, {31, 54}, {24, 60}, {18, 68}, {5, 71}}},
    {BELLBOUGH, 1.73f, 7, {{-30, 31}, {-23, 33}, {-10, 31}, {0, 33}, {12, 34}, {24, 33}, {29, 32}}},
    {BELLBOUGH,
     1.64f,
     9,
     {{-20, 16}, {-18, 8}, {-22, 0}, {-18, -9}, {-10, -4}, {0, -2}, {12, 1}, {26, -6}, {32, 25}}},
    {BELLBOUGH, 1.5f, 5, {{-8, 69}, {-4, 66}, {0, 68}, {5, 71}, {6, 67}}},
    {BELLWATER, 1.98f, 4, {{26, 14}, {35, 17}, {41, 13}, {53, 12}}},
    {BLACKROOT,
     2.25f,
     9,
     {{-52, 12}, {-37, 12}, {-29, 16}, {-22, 14}, {-12, 12}, {0, 15}, {12, 12}, {24, 12}, {34, 6}}},
    {BLACKROOT, 2.47f, 7, {{0, 15}, {-3, 21}, {-2, 27}, {3, 34}, {5, 41}, {0, 48}, {0, 55}}},
    {BLACKROOT, 1.57f, 5, {{-34, 5}, {-33, 11}, {-20, 8}, {-13, 2}, {-13, -8}}},
    {BLACKROOT, 1.71f, 4, {{-13, 2}, {-4, 6}, {5, 6}, {13, 2}}},
    {BLACKROOT, 1.57f, 4, {{13, -8}, {13, 2}, {21, 5}, {24, 12}}},
    {BLACKROOT,
     1.47f,
     8,
     {{-22, 14}, {-20, 21}, {-22, 29}, {-24, 38}, {-29, 44}, {-20, 49}, {-8, 51}, {0, 48}}},
    {BLACKROOT, 1.34f, 7, {{24, 12}, {25, 23}, {24, 31}, {29, 39}, {22, 46}, {14, 45}, {5, 41}}},
    {BLACKROOT, 1.41f, 5, {{-24, 38}, {-12, 36}, {3, 34}, {12, 30}, {24, 31}}},
    {SPINE, 2.11f, 5, {{0, -30}, {0, -16}, {0, -9}, {0, 3}, {0, 12}}},
    {SPINE, 1.63f, 8, {{0, 3}, {12, 4}, {21, 9}, {21, 26}, {24, 38}, {18, 48}, {5, 52}, {0, 61}}},
    {SPINE, 1.36f, 5, {{10, 4}, {14, -1}, {20, -2}, {24, -1}, {25, 1}}},
    {SPINE,
     1.47f,
     8,
     {{0, 3}, {-12, 5}, {-21, 13}, {-24, 23}, {-32, 29}, {-24, 43}, {-12, 51}, {5, 52}}},
    {SPINE, 1.14f, 4, {{-21, 13}, {-36, 8}, {-40, 16}, {-32, 29}}},
    {WINDMERE, 1.24f, 4, {{0, 59}, {-2.81f, 62}, {-2.81f, 64}, {0, 68}}},
    {FIELD, 1.71f, 2, {{-51, 12}, {51, 12}}},
    {WINDMERE, 2.27f, 7, {{52, 12}, {30, 12}, {20, 10}, {4, 12}, {-12, 12}, {-19, 10}, {-26, 12}}},
    {WINDMERE, 1.56f, 7, {{-22, 11}, {-24, 18}, {-24, 28}, {-16, 38}, {-6, 42}, {0, 59}, {0, 73}}},
    {WINDMERE, 1.39f, 6, {{8, 11.5}, {8, 26}, {6, 38}, {11, 49}, {18, 56}, {30, 58}}},
    {WINDMERE, 1.12f, 5, {{-20, 33}, {-9, 36}, {6, 36}, {25, 36}, {37, 37}}},
    {WINDMERE, 1.47f, 6, {{13, 11}, {14, 0}, {10, -9}, {6, -17}, {0, -19.7f}, {-10, -19.75f}}},
    {BELLWATER, 2.12f, 6, {{-52, 12}, {-30, 12}, {-21, 10}, {-9, 12}, {14, 12}, {26, 14}}},
    {BELLWATER,
     1.63f,
     7,
     {{-16, 11}, {-15, 20}, {-11, 25}, {-14, 37}, {-10, 49}, {-10, 58}, {-6, 61}}},
    {BELLWATER, 1.4f, 6, {{16, 12}, {18, 24}, {16, 31}, {19, 41}, {15, 52}, {7, 59}}},
    {BELLWATER, 1.56f, 5, {{12, 12}, {12, -1}, {18, -5}, {20, -11}, {18, -21}}},
    {BELLWATER, 1.42f, 4, {{-21, 10}, {-19, 4}, {-20, -6}, {-27, -16}}},
    // Laid after the trunks were surveyed. Preserve the original seed stream.
    {BLACKROOT,
     1.55f,
     7,
     {{25, 19}, {29, 20}, {36, 22.5f}, {41.5f, 22.5f}, {43.5f, 26.5f}, {45, 29}, {51, 29}}},
    // The path to Owlhold, laid between the ferns that already grew there.
    {BELLBOUGH, 1.45f, 5, {{26, 20.5f}, {30.5f, 16.4f}, {36, 15.2f}, {42, 15.6f}, {48.6f, 15.5f}}},
    // A little court behind the boat houses. No street has ever gone there.
    {MARCH, 2.05f, 2, {{-44, 1.9f}, {-42.8f, 1.9f}}},
    // Out to the warm crack in the mountain, where the snow never settled.
    {SPINE, 1.34f, 4, {{21.4f, 25}, {27, 24.6f}, {33, 24}, {38, 24}}},
};
const int ntrails = COUNT(trails);
const int copperSpur = COUNT(trails) - 4;

// The copper spur is the first road painted on an already planted district.
// Add fresh surveys above it. Preserve this boundary when appending retrofits.
static bool nearTrail(int area, float x, float z, float margin, int count) {
    for (int i = 0; i < count; ++i) {
        const Trail *path = trails + i;
        if (path->area != area)
            continue;
        float w = path->radius + margin;
        for (int j = 1; j < path->n; ++j) {
            Point a = path->points[j - 1], b = path->points[j];
            float u = b.x - a.x, v = b.z - a.z;
            float t = clamp(((x - a.x) * u + (z - a.z) * v) / (u * u + v * v), 0, 1);
            float dx = x - a.x - u * t, dz = z - a.z - v * t;
            if (dx * dx + dz * dz < w * w)
                return true;
        }
    }
    return false;
}

bool onTrail(int area, float x, float z, float margin) {
    return nearTrail(area, x, z, margin, ntrails);
}

static float pond(float x, float z) {
    return dist(x + 10, (z + 10) * 1.55f);
}
float ropeFloor(float z) {
    const float u = (z - CUT_SOUTH) / (CUT_NORTH - CUT_SOUTH);
    return 4.34f - 5.6f * u * (1 - u);
}

static float boughHeight(float x, float z, float low, float rim) {
    // Each bank meets the end of the curved span on a level, even grid row.
    float width = fabsf(x);
    float floor = 1.28f + 3 * clamp((z - 28) / 8, 0, 1) + 2.45f * clamp((z - 56) / 10, 0, 1);
    float brush = clamp((dist(x, z - TREE_COURT_Z) - 13) * .12f, 0, 1);
    float wild = clamp((width - 4) * .117f, 0, 1);
    float height = floor + rim + (low - 1.45f) * brush * wild;
    height += 5.7f * clamp((-z - 8) * .06f, 0, 1) + 4.6f * clamp((width - 35) * .064f, 0, 1);
    float hollow = clamp((10 - fabsf(z - 46)) * .23f, 0, 1) * clamp((28 - width) / 5, 0, 1);
    return height - hollow * (12.1f + .46f * sinf(x));
}
// The water between two parts of the March. A set of boats fills each one.
const Gap marchGaps[TIDES] = {{-24, 16, -14, 16, 1.9f, .7f, 1.6f},
                              {2, 20, 16, 20, 1.9f, 1.6f, 3.2f},
                              {25, 28, 25, 44, 1.9f, 3.2f, 4.4f}};
// Metres from the lower end, and from the middle line.
static float along(const Gap *g, float x, float z, float *side, float *length) {
    float u = g->x1 - g->x0, v = g->z1 - g->z0;
    *length = dist(u, v);
    *side = fabsf((x - g->x0) * v - (z - g->z0) * u) / *length;
    return ((x - g->x0) * u + (z - g->z0) * v) / *length;
}
int gapAt(float x, float z, float r) {
    for (int i = 0; i < TIDES; i++) {
        float side, length, t = along(marchGaps + i, x, z, &side, &length);
        if (side < marchGaps[i].half + r && t > -r && t < length + r)
            return i;
    }
    return -1;
}
// The four parts of town stand at their own heights. A gap climbs between two.
float marchFloor(float x, float z) {
    int i = gapAt(x, z, 0);
    if (i >= 0) {
        const Gap *g = marchGaps + i;
        float side, length, t = along(g, x, z, &side, &length);
        return g->low + clamp(t / length, 0, 1) * (g->high - g->low);
    }
    if (x > 9.5f)
        return z > 37 ? 4.4f : 3.2f;
    return x < -19.5f && fabsf(z - 16) < 17 ? .7f : 1.6f;
}
// How far a point is inside the edge of a street. Negative over water.
float marchStreet(float x, float z) {
    float best = -99;
    for (int i = 0; i < ntrails; i++) {
        const Trail *t = trails + i;
        if (t->area != MARCH)
            continue;
        for (int j = 1; j < t->n; j++) {
            Point a = t->points[j - 1], b = t->points[j];
            float u = b.x - a.x, v = b.z - a.z;
            float k = clamp(((x - a.x) * u + (z - a.z) * v) / (u * u + v * v), 0, 1);
            best = fmaxf(best, t->radius - dist(x - a.x - u * k, z - a.z - v * k));
        }
    }
    return best;
}
// Upper floors above the water, clear of every street.
const House marchHouses[] = {
    {-47, 25, 3.2f, 2.8f, 5.2f, 0},  {-38.5f, 25.6f, 2.8f, 3, 6.4f, 0}, {-47.5f, 7, 3, 2.7f, 6, 0},
    {-39, 6.4f, 3.3f, 2.8f, 4.9f, 0}, {-29, 28.6f, 3, 2.6f, 5.6f, 0},  {-29.5f, 3.4f, 2.7f, 3, 6.7f, 0},
    {-19, 29, 3, 3.1f, 6.1f, 0},      {-18, 6, 2.6f, 2.8f, 5.3f, 0},    {1.2f, 32.5f, 3, 2.7f, 6.3f, 0},
    {-19.5f, 37, 2.8f, 2.6f, 5.2f, 0}, {-6.4f, 44.4f, 3.1f, 2.7f, 5.9f, 0}, {-26.5f, 47, 3, 3, 6.6f, 0},
    {-7, 57.5f, 2.7f, 3.1f, 5.4f, 0}, {-25, 58, 2.8f, 2.8f, 6, 0},      {6.5f, 5, 3, 2.8f, 6.2f, 0},
    {-12, 1.5f, 2.8f, 2.7f, 5.4f, 0}, {1.5f, -11, 3, 2.9f, 5.8f, 0},    {-18.5f, -11, 2.9f, 3, 6.5f, 0},
    {-15.5f, -25, 3, 2.4f, 5.2f, 0},  {1, -23.6f, 2.8f, 2.7f, 6.1f, 0}, {12.4f, 30.6f, 2.7f, 2.9f, 7, 0},
    {38, 24.6f, 2.8f, 3, 7.4f, 0},    {13, 9.5f, 2.9f, 2.6f, 6.9f, 0},  {42.5f, 13, 2.9f, 2.8f, 7.1f, 0},
    {43.5f, 1, 2.8f, 3.1f, 6.8f, 0},  {27, 1.6f, 2.6f, 2.8f, 7.3f, 0},  {19.5f, -8, 2.8f, 2.9f, 6.6f, 0},
    {38.5f, -15, 3, 2.7f, 6.4f, 0},   {17, 38.5f, 2.6f, 3.1f, 7.6f, 0}, {33.2f, 37.5f, 2.7f, 3, 8, 0},
    {11.5f, 55, 2.8f, 3, 7.7f, 0},    {39, 54, 2.9f, 3, 7.4f, 0},       {14.6f, 67, 2.8f, 2.6f, 7.1f, 0},
    {36, 67.4f, 3, 2.7f, 7.8f, 0},    {48, 35, 3, 3.1f, 6.4f, 0},       {-45, 41, 3.1f, 3, 5.8f, 0}};
const int nMarchHouses = COUNT(marchHouses);
static float elevation(int area, float x, float z) {
    float rim = clamp((dist(x, z - 25) - 51) * .55f, 0, 15);
    float low = 1.45f + .95f * cosf(x * .17f) * sinf(z * .128f) + .522f * cosf((x - z) * .24f);
    if (area == MARCH)
        return -2.6f + .2f * low; // The bed. Quays and boats carry the streets.
    if (area == BELLBOUGH)
        return boughHeight(x, z, low, rim);
    if (area == BLACKROOT) {
        float crest = clamp((z - 19) * .026f, 0, 1);
        float garden = clamp((z - 6) * .099f, 0, 1);
        float soil = .69f + .53f * garden * (low - 1.45f);
        float bluff = 1.44f * clamp((fabsf(x) - 14) * .071f, 0, 1) * sinf(PI * crest);
        return soil + 6.77f * crest * crest * (3 - 2 * crest) + bluff + rim;
    }
    if (area == SPINE) {
        // The ice shelf stays planar. Slow grades climb to an amphitheatre
        // of granite above it. The ridgeline flattens under the sanctuary.
        float shelf = clamp(fmaxf(fabsf(x) - 16, fabsf(z - 26) - 16) * .144f, 0, 1);
        float north = clamp((z - 40) * .05f, 0, 1);
        float pass =
            4.8f + 9.34f * north * north * (3 - 2 * north) - 4.64f * clamp((7 - z) * .039f, 0, 1);
        float hills = fmaxf(0, fabsf(x) - 26) * .29f + 2.94f * clamp((-x - 23) / 9, 0, 1);
        float rough = (low - 1.45f) * 1.57f;
        if (z > 42)
            rough *= clamp((55 - z) * .112f, 0, 1);
        float height = pass + rim + shelf * (rough + hills);
        float apron = clamp((7.8f - fmaxf(fabsf(x + 8), fabsf(z + 4))) * .36f, 0, 1);
        height += (2.16f - height) * apron;
        apron = clamp((7.8f - fmaxf(fabsf(x - 25), fabsf(z - 6))) * .36f, 0, 1);
        height += (4.68f - height) * apron;
        apron = clamp((8 - dist(x - 26, z - 42)) * .25f, 0, 1);
        return height + (5.13f - height) * apron;
    }
    if (area == WINDMERE) {
        float heights =
            low + 5.3f * clamp((z - 39) * .062f, 0, 1) + 2.3f * clamp((-x - 23) * .061f, 0, 1);
        float bank = clamp((pond(x, z) - 11) / 6, 0, 1);
        return fmaxf(-1, fminf(heights, .44f * (pond(x, z) - 11))) + rim + bank * .25f;
    }
    float slope = low + 4.96f * clamp((fabsf(x) - 20) * .08f, 0, 1);
    float cliff = clamp((z - 62) * .48f, 0, 1) * 17;
    return clamp((fabsf(x) - 6) * .108f, 0, 1) * slope + rim + cliff -
           1.82f * clamp((4.7f - fabsf(x)) * .37f, 0, 1);
}

float countryGround(int area, float x, float z) {
    if (area == FIELD)
        return ground(x, z);
    const Grove *w = grove(area);
    float u = clamp((x + 64) * .5f, 0, 63.999f), v = clamp((z + 40) * .5f, 0, 63.999f);
    int i = (int)u, j = (int)v;
    float a = u - i, b = v - j;
    float h = w->height[j][i], top = w->height[j + 1][i + 1];
    if (a > b)
        return (h * (1 - a) + w->height[j][i + 1] * (a - b) + top * b) / 256;
    return (h * (1 - b) + w->height[j + 1][i] * (b - a) + top * a) / 256;
}
bool landscapeBlocks(int area, float x, float z, float r, float height) {
    if (area == MARCH)
    {
        // Low down the rest is water. A lens may look out over it.
        if (height < 1.6f && marchStreet(x, z) < r && !iceLane(MARCH, x, z, r))
            return true;
        for (int i = 0; i < nMarchHouses; i++) {
            const House *h = marchHouses + i;
            if (height < h->h + 2.6f && fabsf(x - h->x) < h->w + r && fabsf(z - h->z) < h->d + r)
                return true;
        }
        return false;
    }
    if (area == BLACKROOT || area == BELLBOUGH) {
        bool deep = area == BELLBOUGH;
        if (deep) {
            float u = fabsf(x), v = fabsf(z - TREE_COURT_Z), ring = dist(u, v);
            if (ring < 11.62f + r && ring > 9.31f - r &&
                (height > 4.95f || (u > 2.38f - r && v > 2.38f - r)))
                return true;
            if (z > CUT_SOUTH - r && z < CUT_NORTH + r && u < 28 + r && u > 1.98f - r)
                return true;
        }
        for (int k = 0; k < (deep ? nredwoods : nelders); ++k) {
            const GreatTree *a = (deep ? redwoods : elders) + k;
            float dx = a->at.x - x, dz = a->at.z - z, w = a->radius + r;
            if (dx * dx + dz * dz < w * w)
                return true;
        }
        return false;
    }
    if (area == SPINE) {
        return (height < .72f && fabsf(x) < 13.55f + r && fabsf(z - 26) < 13.55f + r) ||
               (fabsf(x + 8) < 3.61f + r && fabsf(z + 4) < 3.53f + r) ||
               (fabsf(x - 25) < 3.67f + r && fabsf(z - 6) < 3.72f + r) ||
               (dist(x, z - 67) < 5.55f + r) ||
               (fabsf(fabsf(x) - 4.8f) < .913f + r && fabsf(z - 58) < .913f + r) ||
               (fabsf(x - 26.32f) < 3.6f + r && fabsf(z - 42.7f) < 2.96f + r);
    }
    if (area == WINDMERE)
        return dist(x + 16, z - 21) < 4.18f + r || (height < .8f && pond(x, z) < 11.7f + 1.55f * r);
    if (area == BELLWATER)
        return (height < 1.05f && fabsf(x) < 4.52f + r && fabsf(z - 12) > 1.99f - r &&
                !(x <= 1.56f - r && fabsf(z - 58.28f) < 1.26f - r)) ||
               (fabsf(x - 9) < 4.1f + r && fabsf(z - 28) < 4.41f + r) || z > 61.85f - r;
    return false;
}
static float sample(unsigned *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return (*seed >> 8) * (1.f / 16777216);
}
void seedUplands(int area) {
    Grove *w = grove(area);
    for (int i = 0; i < EDGE; ++i)
        for (int j = 0; j < EDGE; ++j)
            w->height[j][i] = (int16_t)roundf(256 * elevation(area, i * 2 - 64, j * 2 - 40));
    w->count = 0;
    if (area == MARCH)
        return; // Roofs, posts and boats stand here instead of trees.
    bool farm = area == WINDMERE;
    if (farm) {
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 5; ++j) {
                float x = 15 + 5 * i, z = 20 + j * 6 + (j > 2 ? 3 : 0);
                w->trees[w->count++] =
                    (Tree){x, z, 1.f + .071f * ((j + i * 5) % 3), TREE_APPLE_TREE};
            }
    }
    bool winter = area == SPINE;
    bool deep = area == BELLBOUGH;
    bool forest = area == BLACKROOT || deep;
    unsigned seed = deep ? 48355 : forest ? 224688 : farm ? 9231803 : winter ? 3267008 : 312947;
    int limit = deep ? 170 : forest ? 218 : farm ? 230 : winter ? 253 : 320;
    for (int n = 0; n < 2300 && w->count < limit; n++) {
        float x = sample(&seed) * 122 - 61, z = sample(&seed) * 122 - 36;
        float size = .68f + sample(&seed) * .74f;
        float k = sample(&seed);
        if (dist(x, z - 25) > 62 || landscapeBlocks(area, x, z, 1.5, 0) ||
            nearTrail(area, x, z, 2, copperSpur))
            continue;
        if (deep && (dist(x, z - TREE_COURT_Z) < 14 || (fabsf(x) < 28 && fabsf(z - 46) < 13) ||
                     (fabsf(x) < 8 && z > 61) || dist(x + 18, z + 9) < 6))
            continue;
        if (farm && ((x > 11 && x < 35 && z > 16 && z < 52) || dist(x + 5, z - 26) < 11 ||
                     dist(x + 16, z - 21) < 10 || dist(x - 1, z - 59) < 8))
            continue;
        if (winter && (dist(x, z - 63) < 10 || dist(x - 26, z - 42) < 8 ||
                       (fabsf(x) < 17.4f && fabsf(z - 26) < 17.4f)))
            continue;
        if (area == BELLWATER && (fabsf(x) < 9 || dist(x - 9, z - 28) < 10))
            continue;
        bool free = true;
        // Preserve the site exclusions that laid out the original groves.
        // Later roots and tracks were surveyed among the existing trunks.
        for (int j = deep ? BOUGH_GATE : WEST_ROAD; j <= (deep ? RAIN_GAUGE : TOLL_RULE); ++j)
            if (sites[j].area == area && dist(x - sites[j].x, z - sites[j].z) < 3.46f)
                free = false;
        for (int j = 0; j < w->count; ++j)
            if (dist(x - w->trees[j].x, z - w->trees[j].z) < 3.69f)
                free = false;
        if (!free)
            continue;
        int kind = forest   ? (k < .12f   ? TREE_BOULDER
                               : k < .42f ? TREE_FAN
                                          : TREE_FERN)
                   : winter ? (k < .21f   ? TREE_BOULDER
                               : k < .79f ? TREE_SNOW
                                          : TREE_CRYSTAL)
                   : farm   ? (k < .16f   ? TREE_BOULDER
                               : k < .59f ? TREE_BIRCH
                               : k < .82f ? TREE_AMBER_TREE
                                          : TREE_PLUM)
                            : (k < .29f   ? TREE_BOULDER
                               : k < .72f ? TREE_CEDAR
                               : k < .87f ? TREE_FIR
                                          : TREE_BIRCH);
        w->trees[w->count++] = (Tree){x, z, size, kind};
    }
    // Hettie's father felled whatever stood where the inn is now. Taking it out
    // afterwards leaves every other tree exactly where it has always been.
    if (area == BELLWATER)
        for (int i = 0; i < w->count; i++)
            if (fabsf(w->trees[i].x - 17.5f) < 5 && fabsf(w->trees[i].z - 3.5f) < 3.6f)
                w->trees[i--] = w->trees[--w->count];
    // Nothing has ever grown well on top of the warm crack.
    if (winter)
        for (int i = 0; i < w->count; i++)
            if (fabsf(w->trees[i].x - 38) < 8 && fabsf(w->trees[i].z - 24) < 4.6f)
                w->trees[i--] = w->trees[--w->count];
}

// Three straight channels under the March, with a raft in the middle of each.
const float channels[CHANNELS] = {-7.8f, 0, 7.8f};
int choirGap(float z, float r) {
    for (int i = 0; i < CHANNELS; i++)
        if (fabsf(z - channels[i]) < CHANNEL_HALF + r)
            return i;
    return -1;
}
