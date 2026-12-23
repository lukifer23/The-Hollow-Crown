#include "game.h"

// One plan for walking, guidance, the map and the picture.
const CryptWall briarHedges[] = {
    // The gold line, with one gate
    {-10, -12, 7.8f, .7f},     {10, -12, 7.8f, .7f},
    // West glade
    {-7.6f, -9.45f, .6f, 1.85f}, {-7.6f, -1.5f, .6f, 2.9f}, {-7.6f, 5.4f, .6f, 1},
    // The long east lane
    {7.6f, -8, .6f, 3.4f},     {7.6f, .3f, .6f, 1.7f},      {7.6f, 5.7f, .6f, .7f},
    // Round the clearing at the end
    {-10.2f, 7, 7.8f, .7f},    {10.2f, 7, 7.8f, .7f},       {-15.6f, 15.9f, 2.6f, 8.2f},
    {15.6f, 15.9f, 2.6f, 8.2f}};
const int briarHedgeCount = COUNT(briarHedges);
const Point briarStones[] = {{-6.2f, 11.6f}, {6.2f, 11.6f}, {-6.2f, 18.8f}, {6.2f, 18.8f}};
const int briarStoneCount = COUNT(briarStones);
const Point briarTrunks[] = {{-13.6f, -4.4f}, {-11.6f, 1.4f}, {-16.2f, -9.6f}, {-14.2f, -20.6f},
                             {-16, -14.6f},   {16.6f, -13.6f}, {4.2f, -22.4f}};
const int briarTrunkCount = COUNT(briarTrunks);

const IceLane iceLanes[ICE_LANES] = {
    {MARCH, -43.4f, 8.8f, 1.05f, 5.7f, false, MARCH_ICE, 7, .7f},
    {BRIAR, 8.4f, -18, 3.3f, 1.05f, true, POND_ICE, 5, .02f}};
// Somewhere to stand, once the water has been asked.
bool iceLane(int area, float x, float z, float r) {
    for (int i = 0; i < ICE_LANES; i++) {
        const IceLane *w = iceLanes + i;
        if (area == w->area && fabsf(x - w->x) <= w->wide - (w->east ? 0 : r) &&
            fabsf(z - w->z) <= w->deep - (w->east ? r : 0))
            return true;
    }
    return false;
}
bool briarSolid(float x, float z, float r, float height) {
    if (height < 3)
        for (int i = 0; i < COUNT(briarHedges); i++) {
            const CryptWall *w = briarHedges + i;
            if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
                return true;
        }
    for (int i = 0; i < COUNT(briarStones); i++)
        if (height < 2.6f && dist(x - briarStones[i].x, z - briarStones[i].z) < .85f + r)
            return true;
    for (int i = 0; i < COUNT(briarTrunks); i++)
        if (dist(x - briarTrunks[i].x, z - briarTrunks[i].z) < .62f + r)
            return true;
    // The pond. An island in the middle, and a lane out to it.
    return height < .3f && dist((x - 11.6f) * .84f, z + 18) < 4.6f + r &&
           dist(x - 13.2f, z + 18) > 1.9f - r && !iceLane(BRIAR, x, z, r);
}
