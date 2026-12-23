#include "game.h"

// The cellar on paper, so the path tools can read it without the inn.
const CryptWall cellarWalls[] = {{-7.6f, -1.5f, 1.2f, 1.6f}, {7.6f, -1.5f, 1.2f, 1.6f}, {-7.6f, 6.4f, 1.2f, 1.6f},
                                 {7.6f, 6.4f, 1.2f, 1.6f},   {-4.4f, -11.9f, 1.6f, .8f}, {3.6f, .2f, .55f, .55f},
                                 {-3.6f, .2f, .55f, .55f}};
const int cellarWallCount = COUNT(cellarWalls);
bool cellarSolid(float x, float z, float r, float height) {
    if (height > 2.6f)
        return false;
    for (int i = 0; i < cellarWallCount; i++) {
        const CryptWall *w = cellarWalls + i;
        if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
            return true;
    }
    return false;
}
