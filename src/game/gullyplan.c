#include "game.h"

// Three washing lines in the top yard. A wet sheet is the one thing that Ma
// Snaffle has never won an argument with.
const Point washLines[PEGS] = {{-7, 16.4f}, {7, 16.4f}, {0, 13.6f}};
const CryptWall gullyWalls[] = {{-11.2f, -8.6f, 6, .8f}, {11.2f, -8.6f, 6, .8f},  // Two banks past the gold line
                                {-6.8f, 1.6f, .8f, 4.8f}, {6.8f, 1.6f, .8f, 4.8f}, // The lane, with a yard on each side
                                {-10.8f, 10.4f, 6.4f, .8f}, {10.8f, 10.4f, 6.4f, .8f}};
const int gullyWallCount = COUNT(gullyWalls);
bool gullySolid(float x, float z, float r, float height) {
    for (int i = 0; i < gullyWallCount && height < 2.6f; i++) {
        const CryptWall *w = gullyWalls + i;
        if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
            return true;
    }
    for (int i = 0; i < PEGS && height < 2.4f; i++) // Only the posts. Anybody can walk under a sheet.
        for (int k = -1; k <= 1; k += 2)
            if (dist(x - washLines[i].x - 1.9f * k, z - washLines[i].z) < .1f + r)
                return true;
    return false;
}
