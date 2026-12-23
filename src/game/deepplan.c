#include "game.h"

// Hushwater, the Pillow and the unlit rooms on paper, for the path tools.
const CryptWall deepWalls[] = {{-11.8f, -9.6f, 2.5f, 2.3f}, {11.8f, -10.4f, 2.5f, 2.3f}, {12.4f, 5.4f, 2.5f, 2.5f},
                               {-12.6f, 1.4f, 2.1f, 2.1f}};
const int deepWallCount = COUNT(deepWalls);
const CryptWall pillowWalls[] = {{-9.6f, -6.4f, 1.6f, 1.1f}, {9.4f, -8, 1.3f, 1}, {-7.4f, 5.4f, .7f, 1.4f}};
const int pillowWallCount = COUNT(pillowWalls);
const CryptWall unlitWalls[] = {{-10.8f, -6.4f, 4.2f, .7f}, {10.8f, -6.4f, 4.2f, .7f}, {-4.8f, 1.6f, .7f, .7f},
                                {4.8f, 1.6f, .7f, .7f},     {-12.6f, 7.2f, 4, .7f},    {12.6f, 7.2f, 4, .7f}};
const int unlitWallCount = COUNT(unlitWalls);
const Point wakers[WAKERS] = {{-3.6f, -10}, {9.4f, -2}, {-9.4f, 2.6f}, {0, 7.4f}, {-7, 15}, {7, 15}};
// Lamps with cosies on. Round enough to walk round.
const Point townLamps[TOWN_LAMPS] = {{-2.4f, -14.4f}, {7.4f, -9}, {-6.4f, -7.4f}, {7.6f, 1.6f}, {-7.4f, 6.2f}, {4, 13.6f}};
const Point pillowLamps[PILLOW_LAMPS] = {{-8.4f, 6.8f}, {8.4f, 6.8f}, {-7.8f, -1}};
bool deepSolid(int area, float x, float z, float r, float height) {
    const CryptWall *walls = area == UNDERDEEP ? deepWalls : area == PILLOW ? pillowWalls : unlitWalls;
    int count = area == UNDERDEEP ? deepWallCount : area == PILLOW ? pillowWallCount : unlitWallCount;
    if (height > 3.2f)
        return false;
    // The lake is for looking into.
    if (area == UNDERDEEP && height < .5f && dist(x, z - LAKE_Z) < LAKE_R + r)
        return true;
    const Point *lamps = area == UNDERDEEP ? townLamps : pillowLamps;
    for (int i = 0; area != UNLIT_ROOMS && i < (area == UNDERDEEP ? TOWN_LAMPS : PILLOW_LAMPS); i++)
        if (dist(x - lamps[i].x, z - lamps[i].z) < .16f + r)
            return true;
    if (area == UNLIT_ROOMS && height < 1.7f)
        for (int i = 0; i < WAKERS; i++)
            if (dist(x - wakers[i].x, z - wakers[i].z) < .5f + r)
                return true;
    for (int i = 0; i < count; i++) {
        const CryptWall *w = walls + i;
        if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
            return true;
    }
    return false;
}
