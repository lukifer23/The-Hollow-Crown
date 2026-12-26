#include "game.h"
#include <math.h>

// Where everything is at Warm Rock, and what's solid.
const WarmSpot warmPools[WARM_POOLS] = {{-11.2f, -6, 2.3f}, {-13, .4f, 2.3f}, {-11.2f, 6.8f, 2.3f}};
const WarmSpot warmNests[WARM_NESTS] = {{9.6f, -8.2f, .95f}, {12.6f, -4, .95f}, {13.7f, .8f, .95f}, {12.6f, 5.6f, .95f}, {9.6f, 9.8f, .95f}};
const WarmSpot warmDragons[POST_DRAGONS] = {{4.4f, -14.2f, 1.3f}, {-3.4f, 10.8f, 1.3f}, {14.2f, 9.6f, 1.2f}, {-11.2f, -6, 1.2f}, {-13, .4f, 1.2f}, {-11.2f, 6.8f, 1.2f}};
const WarmSpot warmLittles[LITTLES] = {{-1.7f, 7.2f, .4f}, {0, 6.8f, .4f}, {1.7f, 7.2f, .4f}};
bool warmSolid(float x, float z, float r, float height) {
    if (hypotf(x / (WARM_WIDE - r), z / (WARM_DEEP - r)) > 1)
        return true;
    if (height < 1.2f && dist(x - 3.6f, z - 12) < 1.1f + r) // A flat rock to teach from
        return true;
    static const float lumps[][4] = {{2.45f, -16.4f, .35f, 1.8f}, {-5.2f, -13.6f, .75f, 1.2f}, {-7.6f, -12.4f, .12f, 2.4f}, {-12.2f, -10.2f, .12f, 2.4f}, {7.6f, -14.3f, .6f, 1.2f}, {-7.6f, 12.6f, .8f, 1}};
    for (int i = 0; i < COUNT(lumps); i++)
        if (height < lumps[i][3] && dist(x - lumps[i][0], z - lumps[i][1]) < lumps[i][2] + r)
            return true;
    for (int i = 0; i < WARM_POOLS; i++) // Not with your boots on
        if (height < .4f && dist(x - warmPools[i].x, z - warmPools[i].z) < warmPools[i].r + r)
            return true;
    for (int i = 0; i < WARM_NESTS; i++)
        if (height < .9f && dist(x - warmNests[i].x, z - warmNests[i].z) < warmNests[i].r + r)
            return true;
    return false;
}
