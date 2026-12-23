#include "game.h"

// One plan for walking, guidance, the map and the picture.
const CryptWall wildHedges[] = {
    // The gold line, with one gate
    {-14.4f, -19, 11.8f, .7f}, {14.4f, -19, 11.8f, .7f},
    // The west hollow, open to the south east
    {-9, 1, .7f, 6},           {-17, 9, 8.7f, .7f},
    // The mere, open to the south west
    {9, 5, .7f, 6},            {17, 13.4f, 8.7f, .7f},   {20.6f, -6.6f, 5.6f, .7f},
    // Two long arms round the north field
    {-14.6f, 14.6f, .7f, 3},   {-20.4f, 17.6f, 6.4f, .7f}};
const int wildHedgeCount = COUNT(wildHedges);
// Things to run into. The first three stand in the west hollow.
const Point wildStones[] = {{-21, 4.8f}, {-14, 5}, {-20.6f, -4.4f}, {-5, 20.6f}, {5.4f, 18.4f}};
const int wildStoneCount = COUNT(wildStones);
const Point wildTrunks[] = {{-4.6f, -13.4f}, {5.2f, -10.6f}, {-15, -12.6f}, {15.6f, -13},  {-3.6f, 3.4f},
                            {3.8f, 9.6f},    {22.6f, 1.2f},  {-22.8f, 13},  {-8.4f, 24.4f}, {19, 21.6f},
                            {-22, -23.6f},   {21.4f, -24}};
const int wildTrunkCount = COUNT(wildTrunks);
bool wildSolid(float x, float z, float r, float height) {
    if (height < 3)
        for (int i = 0; i < COUNT(wildHedges); i++) {
            const CryptWall *w = wildHedges + i;
            if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
                return true;
        }
    for (int i = 0; i < COUNT(wildStones); i++)
        if (height < 2.6f && dist(x - wildStones[i].x, z - wildStones[i].z) < .85f + r)
            return true;
    for (int i = 0; i < COUNT(wildTrunks); i++)
        if (dist(x - wildTrunks[i].x, z - wildTrunks[i].z) < .62f + r)
            return true;
    return false;
}

const CryptWall courtHedges[] = {{-9.1f, -11, 5.9f, .7f}, {9.1f, -11, 5.9f, .7f}, {0, 15.6f, 1.7f, .7f}};
const int courtHedgeCount = COUNT(courtHedges);
const Point courtStones[] = {{-5.6f, -3.4f}, {5.6f, -3.4f}, {-5.6f, 9.4f}, {5.6f, 9.4f}};
const int courtStoneCount = COUNT(courtStones);
bool courtSolid(float x, float z, float r, float height) {
    if (height < 3)
        for (int i = 0; i < COUNT(courtHedges); i++) {
            const CryptWall *w = courtHedges + i;
            if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
                return true;
        }
    for (int i = 0; i < COUNT(courtStones); i++)
        if (dist(x - courtStones[i].x, z - courtStones[i].z) < .85f + r)
            return true;
    return false;
}
