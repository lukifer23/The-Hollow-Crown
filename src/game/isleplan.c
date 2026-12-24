#include "game.h"

// Nine stones with nothing under them. The first gap is a hop and the longest
// is about half of what a jump will do, so nobody has to be good at it.
const Islet islets[ISLETS] = {{0, -19.6f, 4.4f}, {-2.2f, -12.4f, 2}, {2.6f, -7.2f, 2.2f}, {0, 2.6f, 6.4f}, // Rime's landing, two steps, and Nought's
                              {-12.2f, 4.2f, 3}, {.6f, 15, 3.2f},                                        // West, and north
                              {11.6f, 4.6f, 2.3f}, {13.4f, 11.4f, 2.1f}, {8.6f, 17.4f, 2.3f}};            // Three to run out of
const IsleRock isleRocks[ISLE_ROCKS] = {{-3.5f, 6, 1.75f, 3.4f},      // Nought's house. It's a tea cozy.
                                        {.6f, 16.3f, .3f, 4},        // The bent post
                                        {-13.2f, 5.3f, .62f, .9f},   // The bucket
                                        {-3.2f, -12.9f, .32f, 2.2f}, // A tall mushroom
                                        {3.6f, -6.4f, .42f, .9f},    // A boot, too big for anybody
                                        {3.9f, 5.2f, .7f, .9f},      // A wheelbarrow full of nothing
                                        {9.6f, 18.4f, .55f, 1.4f},   // A stone with a hole in it
                                        {1.5f, 6.2f, .42f, .8f},     // The stool
                                        {4.6f, .2f, .5f, 1}};        // The kettle
bool isleGround(float x, float z, float r) {
    for (int i = 0; i < ISLETS; i++)
        if (dist(x - islets[i].x, z - islets[i].z) < islets[i].r - r)
            return true;
    return false;
}
bool isleSolid(float x, float z, float r, float height) {
    if (height < .02f && !isleGround(x, z, r))
        return true;
    for (int i = 0; i < ISLE_ROCKS; i++)
        if (height < isleRocks[i].h && dist(x - isleRocks[i].x, z - isleRocks[i].z) < isleRocks[i].r + r)
            return true;
    return false;
}
// The nearest place to stand, for anybody who only just missed.
Point isleEdge(float x, float z, float *miss) {
    Point best = {0, 0};
    *miss = 99;
    for (int i = 0; i < ISLETS; i++) {
        const Islet *s = islets + i;
        float d = dist(x - s->x, z - s->z), over = d - (s->r - .6f);
        if (over < *miss) {
            float k = d > .01f ? fminf(1, (s->r - .6f) / d) : 0;
            *miss = over;
            best = (Point){s->x + (x - s->x) * k, s->z + (z - s->z) * k};
        }
    }
    return best;
}
