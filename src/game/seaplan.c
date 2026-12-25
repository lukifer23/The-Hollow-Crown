#include "game.h"

// Drip End, with the sea overhead, and High Tide, which is the bottom of that
// sea if you're the right way up for it.
const SeaRock seaRocks[SEA_ROCKS] = {{-9.4f, 3.6f, 2.3f, 3},    // Dabble's umbrella shop
                                     {9.2f, 4.2f, 2.1f, 3},     // Mrs. Spout's soup kitchen
                                     {0, 12.6f, 1.5f, 3.4f},    // The harbor office, with no harbor
                                     {0, -14, 1.4f, 3},         // The teapot
                                     {-4.4f, -2.6f, .7f, 1.1f}, // Three barrels, for the drips
                                     {0, -3.6f, .7f, 1.1f},
                                     {4.4f, -2.6f, .7f, 1.1f},
                                     {-11.6f, -5.4f, .6f, 1.4f}}; // A boat, resting
const Point dripBarrels[GUTTERS] = {{-4.4f, -2.6f}, {0, -3.6f}, {4.4f, -2.6f}};
const unsigned char rainNotes[GUTTERS] = {2, 3, 1};
// A path up the middle, a gold line across it, and somebody asleep on the plug.
const SeaRock reefRocks[REEF_ROCKS] = {{-8.4f, -12, 1.8f, 3}, {8.8f, -10.6f, 2, 3}, {-10.4f, -2.4f, 1.6f, 2.4f}, {10.6f, -1.4f, 1.4f, 2.6f},
                                       {-11, 8.4f, 1.9f, 3},  {11.2f, 9, 1.7f, 3},  {-5.4f, 18.4f, 1.5f, 2.6f},  {6, 18.6f, 1.6f, 2.6f},
                                       {12.6f, -16.6f, 1, 4}}; // The harbor light
const Point jellies[JELLIES] = {{3.2f, -17}, {5.6f, -15}, {8, -17.2f}, {10, -14.6f}, {11.2f, -16}};
const Point kelpBeds[KELP_BEDS] = {{-6, 8}, {6, 8}, {0, 14.4f}};
static bool amongRocks(const SeaRock *rock, int n, float x, float z, float r, float height) {
    for (int i = 0; i < n; i++)
        if (height < rock[i].h && dist(x - rock[i].x, z - rock[i].z) < rock[i].r + r)
            return true;
    return false;
}
bool dripSolid(float x, float z, float r, float height) { // Nobody goes over the wall, however high they jump
    return dist(x, z) > DRIP_ROUND - r || amongRocks(seaRocks, SEA_ROCKS, x, z, r, height);
}
bool reefSolid(float x, float z, float r, float height) {
    if (fabsf(x) > REEF_WIDE - .8f - r || fabsf(z) > REEF_DEEP - .8f - r)
        return true;
    if (height < 3 && fabsf(z - TIDE_LINE) < .5f + r && fabsf(x) > 4.6f - r) // A reef on each side of the gold line
        return true;
    for (int i = 0; i < JELLIES; i++)
        if (height < .5f && dist(x - jellies[i].x, z - jellies[i].z) < .7f + r)
            return true;
    return amongRocks(reefRocks, REEF_ROCKS, x, z, r, height);
}
