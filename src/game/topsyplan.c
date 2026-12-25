#include "game.h"

// Topsy, from underneath, and then the other way up. The houses are the same
// houses both times, so there's only one list of them.
const TopThing topHouses[TOP_HOUSES] = {{-8.6f, -13.4f, 2, 3.4f}, {8.8f, -11.6f, 2, 3.4f}, {-9.4f, -5.6f, 1.9f, 3.4f}, {9.6f, -3.6f, 1.9f, 3.4f}, {-9.8f, 1, 1.6f, 3}, {0, -9.8f, 1.2f, 3}};
const TopThing topThings[TOP_THINGS] = {{0, -14, 1.4f, 3},        // The teapot
                                        {-1.5f, 5.4f, .22f, 3.6f}, // Two posts and a bar, for hanging up by your knees
                                        {1.5f, 5.4f, .22f, 3.6f},
                                        {-10.7f, .2f, .22f, 3.6f}, // Upsy's
                                        {-10.7f, 3.2f, .22f, 3.6f},
                                        {7.8f, -6.4f, .7f, 2.8f},  // A front door, without any house
                                        {-5.4f, -6, .95f, 1.3f},   // Soup
                                        {8.6f, 5.6f, 1, 1.4f}};    // Pudding
const TopThing ballPillars[BALL_PILLARS] = {{-10.4f, 8.4f, .7f, 5}, {10.4f, 8.4f, .7f, 5}, {-10.4f, 17, .7f, 5}, {10.4f, 17, .7f, 5}};
static bool among(const TopThing *a, int n, float x, float z, float r, float height) {
    for (int i = 0; i < n; i++)
        if (height < a[i].h && dist(x - a[i].x, z - a[i].z) < a[i].r + r)
            return true;
    return false;
}
bool topsySolid(float x, float z, float r, float height) {
    if (height < 1.2f && dist(x - sites[COURSE + WASHING_UP].x, z - 10.4f) < .9f + r) // The tub
        return true;
    return dist(x, z) > TOPSY_ROUND - r || among(topThings, TOP_THINGS, x, z, r, height);
}
bool topsideSolid(float x, float z, float r, float height) {
    if (fabsf(x) > TOPSIDE_WIDE - .9f - r || fabsf(z) > TOPSIDE_DEEP - .9f - r)
        return true;
    if (height < 2 && fabsf(z - DANCE_LINE) < .3f + r && fabsf(x) > 3.6f - r) // A balustrade, with a gold line where the gap is
        return true;
    return among(topHouses, TOP_HOUSES, x, z, r, height) || among(ballPillars, BALL_PILLARS, x, z, r, height);
}
