#include "game.h"

// Dawdle, which is mostly playground, and the Long Hallway, which is mostly
// a very big wind telling everybody to come in.
const YardThing yardThings[YARD_THINGS] = {{-3.6f, 12, 2.3f, 3.6f}, // The school, which is as wide as it needs to be
                                           {0, 12.4f, 2.3f, 3.6f},
                                           {3.6f, 12, 2.3f, 3.6f},
                                           {9.6f, 9.6f, 1.15f, 4},   // The bell tower
                                           {0, -14, 1.4f, 3},        // The teapot
                                           {-11.6f, 5.2f, 1.5f, 3},  // Grub's kitchen
                                           {11.8f, -4.4f, 1.4f, 3},  // Mr. Pockets's shed
                                           {-8.6f, -5.2f, 1, 2.6f},  // The slide
                                           {5.6f, -9.4f, .8f, 2.6f}}; // The swing
const YardThing hallDesks[HALL_DESKS] = {{-4.6f, 5, .8f, 1.3f}, {4.6f, 5, .8f, 1.3f}, {0, 8, .8f, 1.3f}, {-4.6f, 14.4f, .8f, 1.3f}, {4.6f, 14.4f, .8f, 1.3f}};
static bool amongThings(const YardThing *a, int n, float x, float z, float r, float height) {
    for (int i = 0; i < n; i++)
        if (height < a[i].h && dist(x - a[i].x, z - a[i].z) < a[i].r + r)
            return true;
    return false;
}
bool dawdleSolid(float x, float z, float r, float height) { // There's a fence, and nobody goes over it
    return dist(x, z) > DAWDLE_ROUND - r || amongThings(yardThings, YARD_THINGS, x, z, r, height);
}
bool hallSolid(float x, float z, float r, float height) {
    if (fabsf(x) > HALL_WIDE - .7f - r || fabsf(z) > HALL_DEEP - .7f - r)
        return true;
    if (height < 3 && fabsf(z - HALL_LINE) < .4f + r && fabsf(x) > 3.6f - r) // Two rows of lockers, and the gold line between them
        return true;
    return amongThings(hallDesks, HALL_DESKS, x, z, r, height);
}
Point linePlace(int i) { // Puff's at the front, by the door
    return (Point){0, 8.2f - 1.25f * i};
}
bool cloudInLine(const Game *g, int i) {
    return i < g->play.line || (g->p.playtime & IN_LINE && !(g->p.playtime & FOUND_SEVENTH));
}
Point smallCloudAt(const Game *g, int i) {
    Point home = {sites[SMALL_CLOUD + i].x, sites[SMALL_CLOUD + i].z}, to = linePlace(i);
    if (!cloudInLine(g, i))
        return home;
    float u = i == g->play.line - 1 ? 1 - g->play.trot / (float)CLOUD_TROT : 1;
    u = u * u * (3 - 2 * u);
    return (Point){home.x + (to.x - home.x) * u, home.z + (to.z - home.z) * u};
}
