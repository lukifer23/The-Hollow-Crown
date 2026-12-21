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
const Trail trails[] = {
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
};
const int ntrails = COUNT(trails);

bool onTrail(int area, float x, float z, float margin) {
    for (int i = 0; i < ntrails; ++i) {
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

static float pond(float x, float z) {
    return dist(x + 10, (z + 10) * 1.55f);
}
static float elevation(int area, float x, float z) {
    float rim = clamp((dist(x, z - 25) - 51) * .55f, 0, 15);
    float low = 1.45f + .95f * cosf(x * .17f) * sinf(z * .128f) + .522f * cosf((x - z) * .24f);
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
    if (area == BLACKROOT) {
        for (int k = 0; k < nelders; ++k) {
            const GreatTree *a = elders + k;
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
    bool forest = area == BLACKROOT;
    unsigned seed = forest ? 224688 : farm ? 9231803 : winter ? 3267008 : 312947;
    int limit = forest ? 218 : farm ? 230 : winter ? 253 : 320;
    for (int n = 0; n < 2300 && w->count < limit; n++) {
        float x = sample(&seed) * 122 - 61, z = sample(&seed) * 122 - 36;
        float size = .68f + sample(&seed) * .74f;
        float k = sample(&seed);
        if (dist(x, z - 25) > 62 || landscapeBlocks(area, x, z, 1.5, 0) || onTrail(area, x, z, 2))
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
        for (int j = WEST_ROAD; j <= TOLL_RULE; ++j)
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
}
