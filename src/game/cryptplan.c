#include "game.h"

// One floor plan for walking, guidance, the map and the picture.
const CryptSill cryptSills[2] = {{-1.8f, 1.8f}, {-16, -11.5f}};
const CryptWall cryptWalls[] = {
    // Landing, its gate, and the short way in from the west passage
    {10.5f, -17.3f, 5.5f, 4.7f},   {-8.75f, -20.75f, 3.75f, 1.25f}, {-8.75f, -14.8f, 3.75f, 2.2f},
    {-3.4f, -13, 1.6f, .4f},       {3.4f, -13, 1.6f, .4f},
    // The long gallery, with a room on each side
    {-5.5f, -9.55f, .5f, 3.05f},   {-5.5f, 1, .5f, 5},              {5.5f, -7.3f, .5f, 5.3f},
    {5.5f, 3.5f, .5f, 2.5f},       {-12, -3.3f, .5f, 9.3f},         {-8.75f, -11.8f, 2.75f, .8f},
    {-8.75f, 3, 2.75f, 3},         {10.5f, -10.8f, 4.5f, 1.8f},     {15.5f, -3.3f, .5f, 9.3f},
    // Two doors into the hall at the end
    {-3.5f, 5, 1.5f, 1},           {3.5f, 5, 1.5f, 1},              {7, 5.5f, 1, .5f},
    {13.25f, 5.5f, 2.75f, .5f},    {13.5f, 14, 2.5f, 8},            {-11.75f, 7, .75f, 1},
    {-11.75f, 16.25f, .75f, 5.75f}, {-14.25f, 16.25f, 1.75f, 5.75f}, {0, 21.6f, 11, .4f}};
const int cryptWallCount = COUNT(cryptWalls);
const Point cryptPillars[] = {{-3.3f, -9.4f}, {3.3f, -9.4f}, {-3.3f, .6f}, {3.3f, .6f},
                              {-6.6f, 10.4f}, {6.6f, 10.4f}, {-6.6f, 16.8f}, {6.6f, 16.8f}};
const int cryptPillarCount = COUNT(cryptPillars);
// The first three are warm, and stand on the safe side.
const Point cryptLamps[] = {{-3.6f, -19.8f}, {3.6f, -19.8f}, {3.9f, -14.4f}, {-4.5f, -8},
                            {4.4f, -3.6f},   {-7, -1.2f},    {14, -2},        {-9.8f, 7.2f},
                            {9.9f, 8.2f},    {-13.3f, 4},    {3.4f, 20.6f},   {-3.4f, 20.6f}};
const int cryptLampCount = COUNT(cryptLamps);
bool cryptSolid(float x, float z, float r) {
    for (int i = 0; i < COUNT(cryptWalls); i++) {
        const CryptWall *w = cryptWalls + i;
        if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
            return true;
    }
    for (int i = 0; i < COUNT(cryptPillars); i++)
        if (dist(x - cryptPillars[i].x, z - cryptPillars[i].z) < .52f + r)
            return true;
    for (int i = 0; i < COUNT(cryptLamps); i++)
        if (dist(x - cryptLamps[i].x, z - cryptLamps[i].z) < .17f + r)
            return true;
    return false;
}
