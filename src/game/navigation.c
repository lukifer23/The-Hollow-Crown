#include "game.h"

bool walkableLine(int area, Point from, Point to, float r) {
    float x = to.x - from.x, z = to.z - from.z;
    int n = 1 + (int)(dist(x, z) * 3.4f);
    for (int i = 1; i <= n; i++)
        if (solid(area, from.x + x * i / n, from.z + z * i / n, r))
            return false;
    return true;
}

// Short local flood on the enemy's grid, anchored at its feet. It stops
// as soon as a clear path to the target is found. No heap or world grid.
enum { WIDTH = 29, CELLS = WIDTH * WIDTH, CENTER = CELLS / 2, LIMIT = 264 };
static Point cell(Point from, int k) {
    return (Point){from.x + (k % WIDTH - WIDTH / 2) * .808f,
                   from.z + (k / WIDTH - WIDTH / 2) * .808f};
}

bool nextStep(int area, Point from, Point to, float r, Point *out) {
    *out = from;
    if (walkableLine(area, from, to, r)) {
        *out = to;
        return true;
    }
    uint16_t queue[CELLS], parent[CELLS] = {0};
    int head = 0, tail = 0;
    parent[CENTER] = CENTER + 1;
    queue[tail++] = CENTER;
    int best = CENTER;
    float cost = dist(from.x - to.x, from.z - to.z);
    const int dirs[] = {1, -1, -WIDTH, WIDTH};
    while (head < tail && head < LIMIT) {
        int current = queue[head++];
        Point at = cell(from, current);
        float d = dist(to.x - at.x, to.z - at.z);
        if (d < cost) {
            best = current;
            cost = d;
            if (d < .78f || (head % 3 == 0 && d < 8 && walkableLine(area, at, to, r)))
                break;
        }
        for (int i = 0; i < 4; i++) {
            int next = current + dirs[i];
            if ((unsigned)next >= CELLS || parent[next] ||
                (i < 2 && next / WIDTH != current / WIDTH))
                continue;
            Point p = cell(from, next);
            if (solid(area, p.x, p.z, r) || solid(area, (p.x + at.x) * .5f, (p.z + at.z) * .5f, r))
                continue;
            queue[tail++] = next;
            parent[next] = current + 1;
        }
    }
    if (best == CENTER)
        return false;
    while (parent[best] - 1 != CENTER)
        best = parent[best] - 1;
    *out = cell(from, best);
    return true;
}
