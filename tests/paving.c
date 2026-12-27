// Exercise the actual footprint projector on street centers, ends and edges.
// Every skipped street search must give precisely the height of a full one.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "rig.h"
#include "country.h"
#include <assert.h>
#include <stdio.h>

static int dry, wet;
static float dryHeight(float x, float z) {
    float y = marchFloor(x, z);
    assert(y == surface(MARCH, x, z));
    dry++;
    return y;
}
static float ordinaryHeight(int area, float x, float z) {
    if (area == MARCH && marchStreet(x, z) <= -.3f)
        wet++;
    return surface(area, x, z);
}
#define marchFloor dryHeight
#define surface ordinaryHeight
#include "../src/render/roadlife.c"
#undef surface
#undef marchFloor

void checkPrints(void) {
    int prints = 0;
    for (int i = 0; i < ntrails; ++i) {
        const Trail *t = trails + i;
        if (t->area != MARCH)
            continue;
        for (int n = 1; n < t->n; ++n) {
            Point a = t->points[n - 1], b = t->points[n];
            float turn = atan2f(b.x - a.x, b.z - a.z);
            for (int k = 0; k < 3; ++k) {
                Point p = {a.x + (b.x - a.x) * .5f * k, a.z + (b.z - a.z) * .5f * k};
                for (int side = -1; side <= 1; side += 2) {
                    for (int r = 0; r < 4; ++r) {
                        float offset = side * (r ? t->radius + (r - 2) * .35f : 0);
                        Point at = {p.x + offset * cosf(turn), p.z - offset * sinf(turn)};
                        nv = 0;
                        tread(MARCH, at, turn, .22f, WEB_FOOT, side, JUST_NOW);
                        assert(nv > 0);
                        prints++;
                    }
                }
            }
        }
    }
    int before = dry;
    nv = 0;
    tread(FIELD, (Point){0, 0}, 0, .22f, WEB_FOOT, 1, JUST_NOW);
    assert(nv && dry == before && dry && wet);
    nv = 0;
    printf("PASS %d webbed prints, %d fast heights checked and %d water vertices\n", prints, dry, wet);
}
