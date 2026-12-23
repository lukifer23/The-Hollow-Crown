#include "game.h"

// Emberfall, the listening mine and the old workings on paper, so the path tools
// can read them without the people.
const CryptWall emberWalls[] = {{-11, -10, 3.2f, 2.6f},   {10.6f, -10.4f, 3.2f, 2.6f}, {13.2f, 2.6f, 2.4f, 3.2f},
                                {0, 14.4f, 3.4f, 2},      {-3.9f, 11.8f, .5f, .5f},    {3.9f, 11.8f, .5f, .5f}};
const int emberWallCount = COUNT(emberWalls);
const CryptWall mineWalls[] = {{-10.6f, -1.2f, 2.4f, 1}, {10.6f, -1.2f, 2.4f, 1}, {-6.4f, 10.6f, .6f, .6f},
                               {6.4f, 11.4f, .6f, .6f},  {-9.4f, -15, 1.6f, 1.2f}};
const int mineWallCount = COUNT(mineWalls);
const CryptWall workWalls[] = {{-10.4f, -5.6f, 4, .8f},  {10.4f, -5.6f, 4, .8f},  {-5, .8f, .8f, .8f},
                               {5, .8f, .8f, .8f},       {-12, 5.4f, 4.6f, .8f},  {12, 5.4f, 4.6f, .8f},
                               {-8, 12.6f, .95f, .95f},  {8, 12.6f, .95f, .95f},  {-3.8f, 7.4f, .8f, .8f},
                               {3.8f, 7.4f, .8f, .8f}};
const int workWallCount = COUNT(workWalls);
bool emberSolid(int area, float x, float z, float r, float height) {
    const CryptWall *walls = area == EMBERFALL ? emberWalls : area == LISTENING_MINE ? mineWalls : workWalls;
    int count = area == EMBERFALL ? emberWallCount : area == LISTENING_MINE ? mineWallCount : workWallCount;
    if (height > 3.2f)
        return false;
    // The spring is for sitting beside. Nobody falls in.
    if (area == EMBERFALL && height < .5f && dist(x - SPRING_X, z - SPRING_Z) < SPRING_R + r)
        return true;
    for (int i = 0; i < count; i++) {
        const CryptWall *w = walls + i;
        if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
            return true;
    }
    return false;
}
// The gap in the mine floor. The bridge fills the middle of it, once it is level.
bool mineGap(float z, float r) {
    return fabsf(z - GAP_Z) < GAP_HALF + r;
}
