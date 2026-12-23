#include "game.h"

// The round room, the sunlight store and the bad winter on paper.
const Point tableHeart = {0, 1};
const Point sunTanks[FIRES] = {{-9, -4.4f}, {-9, 5}, {0, 10.4f}, {9, 5}, {9, -4.4f}};
const Point stoves[STOVES] = {{-10, -6}, {10, -6}, {-10, 7}, {10, 7}};
const CryptWall winterWalls[] = {{-5.4f, -6.4f, 1.9f, .9f}, {5.4f, -6.4f, 1.9f, .9f}, {-12.2f, .6f, 2.6f, .8f}, {12.2f, .6f, 2.6f, .8f},
                                 {-4.6f, 4.4f, .9f, .9f},   {4.6f, 4.4f, .9f, .9f}};
const int winterWallCount = COUNT(winterWalls);

// Everybody has sat down next to whoever they were talking to.
void muddle(Seating *s) {
    *s = (Seating){{GLASS_SEAT, HAMMER_SEAT, RIVER_SEAT, WING_SEAT, LAMP_SEAT}};
}
// Hand this chair on, and take the next one that isn't settled yet.
bool swapChair(Seating *s, int place) {
    int who = s->at[place];
    if (who == place)
        return true;
    for (int i = 1; i < FIRES; i++) {
        int next = (who + i) % FIRES;
        for (int k = 0; k < FIRES; k++)
            if (s->at[k] == next && k != next) {
                s->at[k] = who;
                s->at[place] = next;
                return next == place;
            }
    }
    return false;
}
bool seatedWell(const Seating *s) {
    for (int i = 0; i < FIRES; i++)
        if (s->at[i] != i)
            return false;
    return true;
}
bool tableSolid(int area, float x, float z, float r, float height) {
    if (height > 3.2f)
        return false;
    if (area == ROUND_ROOM)
        return dist(x - tableHeart.x, z - tableHeart.z) < 3 + r;
    if (area == SUN_STORE) {
        for (int i = 0; i < FIRES; i++)
            if (dist(x - sunTanks[i].x, z - sunTanks[i].z) < 1.9f + r)
                return true;
        return false;
    }
    for (int i = 0; i < STOVES; i++)
        if (dist(x - stoves[i].x, z - stoves[i].z) < .6f + r)
            return true;
    for (int i = 0; i < winterWallCount; i++) {
        const CryptWall *w = winterWalls + i;
        if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
            return true;
    }
    return false;
}
