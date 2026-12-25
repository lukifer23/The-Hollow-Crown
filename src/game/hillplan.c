#include "game.h"

// What's where on Hop Hill, and what's solid.
const HillPoint hillClocks[HILL_CLOCKS] = {{0, 6.1f, 9.4f, 1.75f}, {-7.2f, 5, 3.4f, 1.75f}, {-4.4f, 4, -5.6f, 1.75f}, {6.4f, 4.7f, -6.4f, 1.75f}, {8.2f, 3.6f, 3.6f, 1.75f}};
const HillPoint warmSpots[WARM_SPOTS] = {{-7.4f, 0, -1.2f, 1.9f}, {2.4f, 0, -9.4f, 1.9f}, {9.2f, 0, -1.4f, 1.9f}};
// Where each thing is stuck. The places to stand are in sites.c
const HillPoint hillFinds[HILL_FINDS] = {{13.6f, 4.5f, -9.8f, 1}, {13.4f, 2.2f, -2, .5f}, {13.6f, .5f, 5.4f, 2.3f}, {12.6f, 6.2f, 13, .4f}, {6.9f, 3, -16.4f, .4f}};
const HillPoint hillLamps[HILL_LAMPS] = {{-9.8f, 2.3f, -10.4f, .24f}, {-12.4f, 2.3f, -7, .24f}, {-14, 2.3f, -3, .24f}, {-14.5f, 2.3f, 1.4f, .24f}, {-14, 2.3f, 5.8f, .24f}, {-12.4f, 2.3f, 9.8f, .24f}, {-9.8f, 2.3f, 13.2f, .24f}};
static const float lumps[][4] = {{0, 17.6f, 2.5f, 3.2f},    // The top step, where everybody's first go was
                                 {-6.8f, -14.6f, 1.9f, 3},  // Auntie Billow's hut
                                 {-3.6f, -13.3f, .45f, 1.5f}, // Auntie Billow
                                 {4.2f, -13.4f, .5f, 3},    // The measuring post
                                 {1.9f, -17.6f, .3f, 1.5f}, // An old board
                                 {-8.4f, 16.6f, .3f, 5}};   // The windsock
bool hillSolid(float x, float z, float r, float height) {
    if (dist(x / HILL_WIDE, z / HILL_DEEP) > 1 - r / HILL_WIDE)
        return true;
    for (int i = 0; i < COUNT(lumps); i++)
        if (height < lumps[i][3] && dist(x - lumps[i][0], z - lumps[i][1]) < lumps[i][2] + r)
            return true;
    for (int i = 0; i < HILL_LAMPS; i++)
        if (height < 2.6f && dist(x - hillLamps[i].x, z - hillLamps[i].z) < hillLamps[i].r + r)
            return true;
    for (int i = 0; i < HILL_FINDS; i++)
        if (height < (i == 2 ? .6f : 3) && dist(x - hillFinds[i].x, z - hillFinds[i].z) < hillFinds[i].r + r)
            return true;
    return false;
}
