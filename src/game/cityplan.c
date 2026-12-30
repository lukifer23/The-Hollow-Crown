#include "game.h"

// The city, the hall and the armory on paper.
const CryptWall cityWalls[] = {{-15.4f, -10.4f, 4, 3},   {-16.6f, .4f, 3, 3.6f},  {-15.2f, 11, 4, 3},  {15.2f, -9.4f, 4, 3},
                               {16.8f, 1.2f, 2.8f, 3.4f}, {15.6f, 10.2f, 3.4f, 2.6f}, {0, -1.6f, 1.3f, 1.3f},
                               {-9.4f, 21.6f, 7, 2.2f},   {9.4f, 21.6f, 7, 2.2f}};
const int cityWallCount = COUNT(cityWalls);
const CryptWall hallWalls[] = {{-7.4f, -11, .7f, .7f}, {7.4f, -11, .7f, .7f}, {7.4f, -3, .7f, .7f},
                               {-7.4f, 5, .7f, .7f},   {7.4f, 5, .7f, .7f},   {-5.4f, -4.4f, 1.8f, .6f}};
const int hallWallCount = COUNT(hallWalls);
const CryptWall armoryWalls[] = {{-6.4f, -6.4f, .5f, 3}, {6.4f, -6.4f, .5f, 3}, {-10.6f, 2, 2.8f, .5f},
                                 {10.6f, 2, 2.8f, .5f},  {-3.6f, 1.6f, .5f, 1.8f}, {3.6f, 1.6f, .5f, 1.8f}};
const int armoryWallCount = COUNT(armoryWalls);

// It takes two turns of the big handle, three of the middle one and one of the small.
int lidStep(const LidPanel *lid, int ring) {
    static const int shut[LID_RINGS] = {6, 3, 4};
    return (shut[ring] + lid->turned[ring]) % RING_STEPS;
}
void turnRing(LidPanel *lid, int handle) {
    for (int k = handle; k <= handle + 1 && k < LID_RINGS; k++)
        lid->turned[k] = (lid->turned[k] + 1) % RING_STEPS;
}
bool lidClear(const LidPanel *lid) {
    for (int i = 0; i < LID_RINGS; i++)
        if (lidStep(lid, i))
            return false;
    return true;
}
bool citySolid(int area, float x, float z, float r, float height, bool lens) {
    const CryptWall *walls = area == KINGS_REST ? cityWalls : area == LONG_HALL ? hallWalls : armoryWalls;
    int count = area == KINGS_REST ? cityWallCount : area == LONG_HALL ? hallWallCount : area == ARMORY ? armoryWallCount : 0;
    if (height > 3.2f)
        return false;
    for (int i = 0; i < count; i++) {
        const CryptWall *w = walls + i;
        // The papers and lamp stop below eye level. Only the camera
        // can pass over the counter. Keep the pillars full height.
        if (lens && w == hallWalls + CLERK_COUNTER && height > 1.59f)
            continue;
        if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
            return true;
    }
    return false;
}
