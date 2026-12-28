// Watches everything with joints through a whole journey, two ticks at a time,
// and says so when a creature's legs, wings, head or tail are in one place and
// then somewhere else. A jump is measured against the size of whoever made it,
// and moving along doesn't count.
//
//   build/jerks --hidden --bench x.csv --trace build/hunt.txt --frames N
#include "dungeon.h"
#include "rig.h"
#include "render.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void __real_drawModel(const Rig *r, const Model *m);
bool __real_frame(Game *g);
void __real_scene(Game *g);
enum { FULL = 400, MODELS = 600, SPAN = 1024 };
typedef struct {
    const Model *model;
    V middle, *points;
    float size, facing, lean;
    bool matched;
} Seen;
typedef struct {
    const Model *model;
    long looks, jumps, leaps;
    float worst, x, z, turned, tipped, shifted;
    int when, page, area;
} Tally;
static Seen spans[2][FULL], *now = spans[0], *before = spans[1];
static V pool[2][FULL * 256];
static int nowCount, beforeCount, used, side, tick, same;
static Tally tallies[MODELS];
// Rolling back a camera cut must restore each affected model exactly
// once, even when a dozen travelers share its boots.
static Tally priorTallies[MODELS];
static int changed[MODELS], changedCount;
static bool dirty[MODELS];
static bool watching;
static long looked, matched;
static const Game *game;

static Tally *entry(const Model *m) {
    unsigned h = (uintptr_t)m / 32 % MODELS;
    unsigned first = h;
    while (tallies[h].model && tallies[h].model != m) {
        h = (h + 1) % MODELS;
        if (h == first) {
            fputs("Too many models in the movement check\n", stderr);
            abort();
        }
    }
    if (!dirty[h]) {
        priorTallies[h] = tallies[h];
        changed[changedCount++] = h;
        dirty[h] = true;
    }
    tallies[h].model = m;
    return tallies + h;
}
static float squared(V a, V b) {
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z);
}
static float far(V a, V b) {
    return sqrtf(squared(a, b));
}
void __wrap_drawModel(const Rig *r, const Model *m) {
    __real_drawModel(r, m);
    if (!watching)
        return;
    if (nowCount >= FULL || used + m->count > COUNT(pool[0]) || m->count > SPAN) {
        fputs("Movement observation capacity exceeded\n", stderr);
        abort();
    }
    Seen *s = now + nowCount++;
    *s = (Seen){.model = m, .points = pool[side] + used};
    used += m->count;
    const Joint *j = r->pose + m->points[m->count / 2].joint;
    s->facing = atan2f(j->z.x, j->z.z), s->lean = atan2f(j->y.y, dist(j->y.x, j->y.z));
    modelVertices(r, m, s->points);
    for (int i = 0; i < m->count; i++)
        s->middle = addV(s->middle, scaleV(s->points[i], 1.f / m->count));
    // The root of the maximum is the maximum of the roots. Keep
    // the original distance units and comparisons for all decisions.
    float radius2 = 0;
    for (int i = 0; i < m->count; i++) {
        float d = squared(s->points[i], s->middle);
        if (d > radius2)
            radius2 = d;
    }
    s->size = sqrtf(radius2);
    Tally *t = entry(m);
    t->looks++, looked++;
    // You're supposed to be quick, and so is anything you're holding
    if (!same || game->page != PLAY || dist(s->middle.x - game->p.x, s->middle.z - game->p.z) < 1.4f)
        return;
    Seen *best = NULL;
    float d = .28f; // Any quicker than that and it's somebody else
    for (int i = 0; i < beforeCount; i++)
        if (before[i].model == m && !before[i].matched && far(before[i].middle, s->middle) < d)
            d = far(before[i].middle, s->middle), best = before + i;
    for (int i = 0; i < beforeCount; i++) // Twins, side by side. No telling which is which
        if (before + i != best && before[i].model == m && far(before[i].middle, s->middle) < 1.6f)
            return;
    if (!best || fabsf(best->size - s->size) > .5f * s->size)
        return;
    best->matched = true, matched++;
    V shift = addV(s->middle, scaleV(best->middle, -1));
    float most2 = 0;
    for (int i = 0; i < m->count; i++) {
        float distance2 = squared(s->points[i], addV(best->points[i], shift));
        if (distance2 > most2)
            most2 = distance2;
    }
    float most = sqrtf(most2) / fmaxf(s->size, .15f);
    if (most > .4f)
        t->jumps++;
    if (most > 1)
        t->leaps++;
    if (most > t->worst)
        t->worst = most, t->when = tick, t->x = s->middle.x, t->z = s->middle.z, t->page = game->page, t->area = game->p.area, t->turned = remainderf(s->facing - best->facing, 2 * PI), t->tipped = s->lean - best->lean, t->shifted = far(shift, (V){0});
}
static void report(void) {
    printf("jerks %d ticks, %ld looks, %ld followed\n", tick, looked, matched);
    for (int i = 0; i < MODELS; i++)
        if (tallies[i].worst > .4f)
            printf("jerk %p looks %ld jumps %ld leaps %ld worst %.2f tick %d page %d area %d at %.1f %.1f turned %.2f tipped %.2f shifted %.2f\n", (void *)tallies[i].model, tallies[i].looks,
                   tallies[i].jumps, tallies[i].leaps, tallies[i].worst, tallies[i].when, tallies[i].page, tallies[i].area, tallies[i].x, tallies[i].z, tallies[i].turned, tallies[i].tipped, tallies[i].shifted);
}
void __wrap_scene(Game *g) {
    static int area = -1, page = -1, clock, dialog;
    static V from;
    same = area == g->p.area && page == g->page && (unsigned)(g->poseTime - clock - 1) < 2 && g->dialog == dialog && dist(g->p.x - from.x, g->p.z - from.z) < 2;
    area = g->p.area, page = g->page, clock = g->poseTime, dialog = g->dialog, from = (V){g->p.x, 0, g->p.z};
    before = now;
    now = spans[!side];
    beforeCount = nowCount;
    side = !side, nowCount = used = 0;
    game = g;
    static V camera;
    static float looking;
    changedCount = 0;
    watching = true;
    // Everything's measured once the camera has been put down. A cut doesn't count.
    __real_scene(g);
    watching = false;
    bool cut = far(eye, camera) > 1.5f || fabsf(remainderf(yaw - looking, 2 * PI)) > .5f;
    for (int i = 0; i < changedCount; i++) {
        unsigned h = changed[i];
        if (cut)
            tallies[h] = priorTallies[h];
        dirty[h] = false;
    }
    camera = eye, looking = yaw;
    tick++;
}
bool __wrap_frame(Game *g) {
    static bool asked;
    if (!asked)
        atexit(report);
    asked = true;
    return __real_frame(g);
}
