#include "interface.h"

// Reuse the walking line from the compass. A village inset shows only
// the part within its paper, even if the goal is across the valley.
bool mapTrail(Game *g, int (*mx)(float), int (*my)(float), bool local) {
    Point a = {g->p.x, g->p.z}, b;
    float length;
    const GuidePath *t = &g->guide;
    if ((!g->opt.guide && !guidedTravel(g)) || !guideTurn(g, &b, &length) || !t->found ||
        (g->target >= 0 && goal(g)->site == g->target))
        return false;
    float next = 6;
    for (int k = t->next; k < t->count; k++) {
        b = t->bends[k];
        int x = mx(a.x), y = my(a.z), dx = mx(b.x) - x, dy = my(b.z) - y;
        float d = dist(dx, dy);
        while (next < d) {
            int u = roundf(x + dx * next / d), v = roundf(y + dy * next / d);
            if (local ? (u >= 41 && u < 361 && v >= 80 && v < 400)
                      : g->p.area != FIELD || (u >= 32 && u < 376 && v >= 65 && v < 409)) {
                rect(u - 3, v - 3, 6, 6, INK, 200);
                rect(u - 2, v - 2, 4, 4, GOLD, 245);
            }
            next += 8;
        }
        next -= d;
        a = b;
    }
    if (local ? (mx(a.x) >= 41 && mx(a.x) < 361 && my(a.z) >= 80 && my(a.z) < 400)
              : g->p.area != FIELD ||
                    (mx(a.x) >= 32 && mx(a.x) < 376 && my(a.z) >= 65 && my(a.z) < 409))
        rect(mx(a.x) - 4, my(a.z) - 4, 8, 8, GOLD, 255);
    return true;
}
