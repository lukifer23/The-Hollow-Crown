// Development only. Give this an isolated, completed Odyssey in slot 0.
// Keep the location, hour and pinned smith identical across both travelers.
// Measure the queries themselves, without loading a renderer or saving.
#define _POSIX_C_SOURCE 200809L
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game.h"
#include <assert.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

typedef unsigned (*Work)(Game *);
static unsigned summary(Game *g) {
    TripNote page;
    tripNote(g, true, &page);
    return (unsigned char)*page.body;
}
static unsigned prompt(Game *g) {
    return (unsigned)(nearest(g) + 1);
}
static unsigned crossing(Game *g) {
    return occupied(g, FIELD, g->p.x, g->p.z, .32f);
}
static unsigned tick(Game *g) {
    updateNeighbors(g, false);
    return g->tick;
}
static unsigned warm(Game *g) {
    Point turn;
    float left;
    assert(guideTurn(g, &turn, &left) && left > 0);
    return (unsigned)(100 * left);
}
static unsigned rebuild(Game *g) {
    g->guide = (GuidePath){0};
    return warm(g);
}
static unsigned help(Game *g) {
    TripNote page;
    nextFootstep(g, &page);
    return (unsigned char)*page.body;
}
static double cpu(void) {
    struct timespec t;
    assert(!clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t));
    return t.tv_sec * 1e6 + t.tv_nsec / 1e3;
}
static int order(const void *a, const void *b) {
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}
static void measure(const Game *here, Work work, const char *name, int runs) {
    static Game temp;
    temp = *here;
    enum { N = 41 };
    double times[N];
    unsigned check = 0;
    for (int i = -1; i < N; ++i) {
        double began = cpu();
        for (int j = 0; j < runs; ++j)
            check += work(&temp);
        if (i >= 0)
            times[i] = (cpu() - began) / runs;
    }
    assert(!memcmp(&here->p, &temp.p, sizeof here->p));
    qsort(times, N, sizeof *times, order);
    printf("%d,%s,%d,%d,%.4f,%.4f,%u\n", (int)here->p.xp, name, N, runs, times[N/2], times[38], check);
}
static void visit(Save s) {
    static Game g;
    s.area = FIELD;
    s.x = s.yaw = 0;
    s.z = -27;
    s.clock = 19320;
    s.riding = 0;
    resume(&g, s);
    pinDirection(&g, nlandmarks + 1 + SMITH);
    assert(goal(&g)->site == SMITH && valid(&g.p));
    measure(&g, rebuild, "new_route", 2);
    measure(&g, warm, "needle", 128);
    measure(&g, summary, "summary", 128);
    measure(&g, help, "next_step", 128);
    measure(&g, prompt, "prompt", 128);
    measure(&g, crossing, "occupied", 512);
    measure(&g, tick, "neighbors", 256);
}
int main(int argc, char **argv) {
    assert(argc == 2 && storage(argv[1]));
    world();
    Save late;
    assert(load(0, &late) == SLOT_READY && valid(&late) && late.xp >= 10000);
    puts("xp,query,batches,runs,median_cpu_us,p95_cpu_us,check");
    visit((Save){.z = -27, .hp = 100, .tea = 2});
    visit(late);
    return 0;
}
