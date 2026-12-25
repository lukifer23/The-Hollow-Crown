#include "game.h"

// Um, and the back of a very big cupboard. What's where, and what's solid.
const int umCards[UM_CARDS] = {KITE_PAIR, BOAT_PAIR, CAKE_PAIR, TRAIN_PAIR, KITE_PAIR, CAKE_PAIR, BOAT_PAIR, TRAIN_PAIR};
const UmThing umThings[UM_THINGS] = {{0, -14, 1.4f, 3},           // The teapot
                                     {-9.6f, 8, 2.1f, 2.2f},     // The kite hill
                                     {9.6f, 8, 2.7f, .8f},       // The pond
                                     {9.4f, -6.6f, 2.9f, 1},     // The train goes round here
                                     {-9.4f, -6.6f, 2.2f, 3.4f}, // A great deal of cake
                                     {0, 13.4f, 1.3f, 3.4f},     // The cupboard
                                     {-3.4f, -9.4f, .4f, 2},     // Whatsername
                                     {12.6f, .8f, .9f, 2},       // Doohickey, and a bench
                                     {-12.6f, .8f, .9f, 2}};     // Mr. So-and-So, and another
const UmThing cupThings[CUP_THINGS] = {{-6.4f, -15.6f, .95f, 1.3f}, {6.4f, -13.4f, .95f, 1.3f}, {0, -8.6f, .95f, 1.3f}, {7.4f, -4, .95f, 1.3f}, {-7.4f, -6.6f, .95f, 1.3f}, // Boxes
                                       {-11, -11, 1, 2.6f},  // A cotton reel
                                       {10.8f, -9, 1, 1.6f}, // A thimble
                                       {-10.8f, 10, 1, 2.6f},
                                       {10.6f, 14.6f, 1.2f, 2}}; // A ball of wool
const UmThing dustRugs[RUGS] = {{-5.6f, 9.4f, 1.7f, 0}, {5.6f, 10.6f, 1.7f, 0}, {-3.4f, 16, 1.7f, 0}};
static bool among(const UmThing *a, int n, float x, float z, float r, float height) {
    for (int i = 0; i < n; i++)
        if (height < a[i].h && dist(x - a[i].x, z - a[i].z) < a[i].r + r)
            return true;
    return false;
}
bool umSolid(float x, float z, float r, float height) {
    for (int i = 0; i < UM_CARDS && height < 2; i++) { // The cards stand a bit behind where you'd stand to turn them over
        float a = (i + .5f) * PI / 4;
        if (dist(x - 6.1f * sinf(a), z - .4f - 6.1f * cosf(a)) < .5f + r)
            return true;
    }
    return dist(x, z) > UM_ROUND - r || among(umThings, UM_THINGS, x, z, r, height);
}
bool cupboardSolid(float x, float z, float r, float height) {
    if (fabsf(x) > CUP_WIDE - .9f - r || fabsf(z) > CUP_DEEP - .9f - r)
        return true;
    if (height < 1.6f && fabsf(z - DUST_LINE) < .3f + r && fabsf(x) > 3.6f - r) // Pencils, end to end, with a gold line where the gap is
        return true;
    return among(cupThings, CUP_THINGS, x, z, r, height);
}
