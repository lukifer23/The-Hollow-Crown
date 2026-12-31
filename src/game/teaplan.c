#include "game.h"

// Halfway Rock. One big round stone, with a fold in the middle of it, a hut
// that used to be an umbrella, and a signpost that everybody has written on.
const HalfRock halfRocks[HALF_ROCKS] = {{-8.6f, 2.4f, 1.9f, 3},     // Mizzle's hut
                                        {7.6f, -1.2f, .3f, 3},      // The signpost
                                        {0, -11.6f, 1.5f, 3},       // The teapot
                                        {8.8f, 7.4f, 1.15f, 1},     // A well that rains upward
                                        {-5.4f, -8.6f, .45f, 1.6f}, // A tall mushroom
                                        {10.6f, -5.8f, .8f, .9f},   // A heap of wool, or of cloud
                                        {-11.4f, -3.6f, .7f, 1}};   // Another
bool halfwaySolid(float x, float z, float r, float height) {
    if (dist(x, z) > HALF_ROUND - r) // However high you jump. It's that sort of edge.
        return true;
    float d = dist(x, z - FOLD_Z);
    if (height < .8f && fabsf(d - FOLD_ROUND) < .14f + r && !(z < FOLD_Z && fabsf(x) < FOLD_GATE - r * .5f))
        return true;
    for (int i = 0; i < HALF_ROCKS; i++)
        if (height < halfRocks[i].h && dist(x - halfRocks[i].x, z - halfRocks[i].z) < halfRocks[i].r + r)
            return true;
    return false;
}
// Where they stand to be counted, in a row round the back.
Point sheepStand(int k) {
    float a = (k - 3) * .48f;
    return (Point){2.9f * sinf(a), FOLD_Z + 2.9f * cosf(a)};
}
// The way in for a sheep that's outside. Round the fence first, if it's behind it.
Point sheepAim(float x, float z) {
    const float front = FOLD_Z - FOLD_ROUND - 1.2f;
    if (fabsf(x) < FOLD_GATE - .3f && z < FOLD_Z)
        return (Point){0, FOLD_Z};
    if (z > FOLD_Z - 1 && fabsf(x) < FOLD_ROUND + 1.1f) // Behind it, or right beside it
        return (Point){(x < 0 ? -1 : 1) * (FOLD_ROUND + 1.8f), z > FOLD_Z + 1.5f ? FOLD_Z + 1 : FOLD_Z - 3};
    if (z > front + .8f)
        return (Point){(x < 0 ? -1 : 1) * (FOLD_ROUND + .6f), front};
    return (Point){0, front};
}
bool airy(int area) { // Where everything weighs about a quarter of what it should
    return area == STARLESS || area == HALFWAY || area == DAWDLE || area == TOPSY || area == UM;
}
// Rings of steam, and the odd sheep. The same ones every time, so that they can be learned.
Point steamRing(int k) {
    return (Point){.72f * sinf(k * 1.05f + .5f), .5f * sinf(k * .83f)};
}
int ringTick(int k) {
    return RING_FIRST + k * RING_EVERY;
}
Point skySheep(int k, float tick) {
    float t = tick * DT;
    return (Point){.8f * sinf(t * .7f + k * 2.3f), .45f * cosf(t * .5f + k * 1.7f)};
}
int skySheepTick(int k) {
    return ringTick(1 + 2 * k) + RING_EVERY / 2;
}
