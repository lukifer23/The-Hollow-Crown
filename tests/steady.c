// Two things you only see in motion. Does the view ever jump while you're
// walking about, and does anybody skate? Plays a whole recorded journey and
// compares each tick with the one before.
//
//   build/steady --hidden --bench x.csv --trace build/hunt.txt --frames N
//
// A planted sole should stay where it was put while the hips go past. The
// slide is how far the steadiest planted foot moved, over how far they did.
#include "humanoid.h"
#include "dungeon.h"
#include "render.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

void __real_drawModel(const Rig *r, const Model *m);
bool __real_frame(Game *g);
void __real_scene(Game *g);
enum { WALKERS = 600, GAITS = 400, WORST = 12 };
typedef struct {
    const Model *model;
    V waist, foot[2];
    int vertex[2];
    bool planted[2], taken;
    float faced;
} Walker;
typedef struct {
    const Model *model;
    bool you;
    double walked, slid;
    long steps, floating;
    float most, x, z;
    int when, area;
} Gait;
typedef struct {
    float size, turn, moved;
    int when, area;
    V at;
    char what[64];
} Lurch;
static Walker crowd[2][WALKERS], *now = crowd[0], *before = crowd[1];
static int count, past, side, tick, area;
static Gait gaits[GAITS];
static int gaitCount;
static Lurch worst[WORST];
static long watched, lurches, inside, big[3]; // Over half a meter, one and two
static bool watching, steady;
static const Game *game;

static Gait *gait(const Model *m, bool you) {
    for (int i = 0; i < gaitCount; i++)
        if (gaits[i].model == m && gaits[i].you == you)
            return gaits + i;
    if (gaitCount == GAITS)
        abort();
    gaits[gaitCount] = (Gait){.model = m, .you = you};
    return gaits + gaitCount++;
}
static float flat(V a, V b) {
    return dist(a.x - b.x, a.z - b.z);
}
void __wrap_drawModel(const Rig *r, const Model *m) {
    __real_drawModel(r, m);
    if (!watching || count == WALKERS)
        return;
    int vertices[2] = {0};
    for (int i = 0; i < m->count; i++)
        if (m->points[i].joint == BOOT_L || m->points[i].joint == BOOT_R)
            vertices[m->points[i].joint - BOOT_L]++;
    if (!vertices[0] || !vertices[1])
        return;
    static V points[8192];
    if (m->count > COUNT(points))
        abort();
    modelVertices(r, m, points);
    Walker *w = now + count++;
    *w = (Walker){.model = m, .waist = r->pose[WAIST].pos, .vertex = {-1, -1}};
    w->faced = atan2f(r->pose[WAIST].z.x, r->pose[WAIST].z.z);
    for (int i = 0; i < m->count; i++) {
        int k = m->points[i].joint - BOOT_L;
        if (k < 0 || k > 1)
            continue;
        if (w->vertex[k] < 0 || points[i].y < w->foot[k].y)
            w->vertex[k] = i, w->foot[k] = points[i];
    }
    for (int k = 0; k < 2; k++)
        w->planted[k] = fabsf(w->foot[k].y - surface(area, w->foot[k].x, w->foot[k].z)) < .045f;
    if (!steady)
        return;
    Walker *best = NULL;
    for (int i = 0; i < past; i++)
        if (before[i].model == m && !before[i].taken && flat(before[i].waist, w->waist) < .35f && (!best || flat(before[i].waist, w->waist) < flat(best->waist, w->waist)))
            best = before + i;
    if (!best)
        return;
    best->taken = true;
    float went = flat(best->waist, w->waist);
    // Standing and turning on the spot are different questions
    if (went < .008f || fabsf(remainderf(w->faced - best->faced, 2 * PI)) > .03f)
        return;
    bool you = dist(w->waist.x - game->p.x, w->waist.z - game->p.z) < .4f;
    Gait *t = gait(m, you);
    float slid = -1;
    for (int k = 0; k < 2; k++)
        if (w->planted[k] && best->planted[k]) {
            // The same corner of the same shoe, a tick later
            float s = flat(points[best->vertex[k]], best->foot[k]);
            if (slid < 0 || s < slid)
                slid = s;
        }
    if (slid < 0) {
        t->floating++;
        return;
    }
    t->steps++, t->walked += went, t->slid += slid;
    if (slid > t->most)
        t->most = slid, t->when = tick, t->area = area, t->x = w->waist.x, t->z = w->waist.z;
}
static void report(void) {
    printf("steady %d ticks, %ld watched, %ld lurches %ld %ld %ld, %ld inside something\n", tick, watched, lurches, big[0], big[1], big[2], inside);
    for (int i = 0; i < WORST && worst[i].size > 0; i++)
        printf("lurch %.3f turn %.3f moved %.3f tick %d area %d at %.1f %.1f %s\n", worst[i].size, worst[i].turn, worst[i].moved, worst[i].when, worst[i].area, worst[i].at.x, worst[i].at.z, worst[i].what);
    for (int i = 0; i < gaitCount; i++)
        printf("gait %p %s steps %ld floating %ld walked %.2f slid %.2f most %.3f tick %d area %d at %.1f %.1f\n", (void *)gaits[i].model, gaits[i].you ? "you" : "them", gaits[i].steps, gaits[i].floating, gaits[i].walked,
               gaits[i].slid, gaits[i].most, gaits[i].when, gaits[i].area, gaits[i].x, gaits[i].z);
}
void __wrap_scene(Game *g) {
    static int room = -1, page = -1, clock, dialog, run;
    static V stood, seen, drift;
    static float looked, swung;
    game = g, area = g->p.area;
    V here = {g->p.x, surface(area, g->p.x, g->p.z) + g->y, g->p.z};
    bool same = room == area && page == g->page && page == PLAY && (unsigned)(g->poseTime - clock - 1) < 2 && dialog == g->dialog && flat(here, stood) < .6f;
    before = now, past = count, now = crowd[side = !side], count = 0, steady = same;
    room = area, page = g->page, clock = g->poseTime, dialog = g->dialog;
    watching = page == PLAY;
    __real_scene(g);
    watching = false;
    V moved = addV(here, scaleV(stood, -1)), at = {g->view.x, g->view.y, g->view.z}, went = addV(at, scaleV(seen, -1));
    // A cut to a fox, a speaker or a shelf is meant. This is about the view at your back.
    same = same && dist(eye.x - at.x, eye.z - at.z) < .01f;
    float swing = remainderf(yaw - looked, 2 * PI);
    run = same ? run + 1 : 0;
    if (run > 2) {
        // A view that sets off or stops in one tick. Going along at a steady speed isn't a lurch.
        V kick = addV(went, scaleV(drift, -1));
        float size = sqrtf(kick.x * kick.x + kick.y * kick.y + kick.z * kick.z), turn = fabsf(swing - swung);
        watched++;
        inside += cameraBlocked(area, at.x, at.z, at.y - surface(area, at.x, at.z));
        for (int i = 0; i < 3; i++)
            big[i] += size > .5f * (1 << i);
        if (size > .25f || turn > .12f) {
            lurches++;
            for (int i = 0; i < WORST; i++)
                if (size > worst[i].size) {
                    for (int j = WORST - 1; j > i; j--)
                        worst[j] = worst[j - 1];
                    worst[i] = (Lurch){.size = size, .turn = turn, .moved = flat(moved, (V){0}), .when = tick, .area = area, .at = here};
                    snprintf(worst[i].what, sizeof worst[i].what, "arm %.2f riding %d y %.2f up %.2f", g->view.arm, g->p.riding, g->y, kick.y);
                    break;
                }
        }
    }
    drift = same ? went : (V){0}, swung = same ? swing : 0;
    stood = here, seen = at, looked = yaw;
    tick++;
}
bool __wrap_frame(Game *g) {
    static bool asked;
    if (!asked)
        atexit(report);
    asked = true;
    return __real_frame(g);
}
