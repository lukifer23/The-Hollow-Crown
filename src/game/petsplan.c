#include "game.h"

// The big room and the back yard on paper. The middle of each is kept clear,
// so that anybody can get from anywhere to anywhere by way of the rug.
const PetSpot stellumPerches[STELLUM_PERCHES] = {{-2.75f, 1.42f, 2.75f, 2.7f}, {-4.55f, 1.62f, 2.5f, 3.5f}, {-1.5f, 1.72f, 5, 3.1f}, {1.05f, 1.2f, 4.3f, 3.14f}, {5.35f, 1.16f, 1.35f, -1.9f}};
const PetSpot claudeSpots[CLAUDE_SPOTS] = {{3.6f, .56f, 5.75f, 3.6f}, {0, .03f, .2f, 2.6f}, {4.75f, .56f, 1.1f, -1.9f}, {-5.75f, .05f, -1.35f, 1.9f}, {5.9f, 1.36f, -4.9f, -.8f}};
const Lump bigLumps[] = {{-3.7f, 3.7f, .62f, 0, 4},       // Stellum's tree
                         {1.05f, 4.55f, .3f, 0, 1.2f},    // His other perch
                         {2.35f, 5.1f, .5f, .4f, .8f},    // Nuts
                         {4.4f, 6.1f, 1.7f, .65f, .55f},  // The window seat
                         {5.15f, 1.25f, .62f, .58f, 1.1f}, // The best chair
                         {-7.1f, -1.35f, .7f, 1.25f, 1.9f}, // The fire
                         {6.1f, -5.1f, .55f, .55f, 1.5f}, // Something to climb
                         {7.35f, 3.6f, .42f, 1.3f, 2.4f}, // Books
                         {-6.6f, 5.5f, .8f, .7f, .8f},    // Big plants
                         {3, -5.9f, 1.05f, .5f, .9f},     // Bowls and brushes
                         {-7.35f, 1.9f, .6f, .95f, 1.3f}, // The copper range
                         {-3.2f, -6.3f, 1.75f, .5f, 2.2f}}; // The tank
const int bigLumpCount = COUNT(bigLumps);
const Lump yardLumps[] = {{6.8f, 6.4f, 1.55f, 1.35f, 2.2f}, // A house, for a dog
                          {-6.9f, 5.9f, .55f, 0, 4},       // The apple tree
                          {-8.6f, -3.6f, .9f, 2.2f, .6f},  // Sunflowers
                          {8.4f, -4.4f, .85f, .85f, .8f},  // The water barrel
                          {-3.2f, 8.4f, 1.3f, .4f, .6f}};  // A bench
const int yardLumpCount = COUNT(yardLumps);
const struct SunnyRock sunnyRock = {-5.5f, -3};

static bool bump(const Lump *k, int n, float x, float z, float r, float height) {
    for (int i = 0; i < n; i++, k++)
        if (height < k->h && (k->d ? fabsf(x - k->x) < k->w + r && fabsf(z - k->z) < k->d + r : dist(x - k->x, z - k->z) < k->w + r))
            return true;
    return false;
}
bool petsSolid(int area, float x, float z, float r, float height) {
    if (area == BIG_ROOM)
        return bump(bigLumps, bigLumpCount, x, z, r, height);
    if (area == BACK_YARD)
        return bump(yardLumps, yardLumpCount, x, z, r, height);
    return false;
}
