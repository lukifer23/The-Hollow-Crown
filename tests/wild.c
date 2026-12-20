#include "pilot.h"
#include <stdlib.h>

static void sketch(int kind, const char *name) {
    assert(goal(&g)->site == WILD_TARGET && kind == unseenKind(&g.p));
    int changed = g.p.sketches | kinds[kind].stamp;
    for (int n = 0; n < 14; n++) {
        Point target;
        assert(waypoint(&g, &target));
        float d = dist(g.p.x - target.x, g.p.z - target.z);
        if (d > 7.54f) {
            float dx = target.x - g.p.x, dz = target.z - g.p.z;
            go(g.p.x + dx * (1 - 6.14f / d), g.p.z + dz * (1 - 6.14f / d));
        }
        look(target.x, target.z, kind == SKIMMER ? .105f : .293f);
        for (int i = 0; i < 150; i++) {
            cmd((Cmd){.hit = i ? 0 : L, .held = L});
            if (g.wild.progress == 32 && g.wild.subject >= 0) {
                if (name) {
                    markHeld(name, (Cmd){.held = L});
                    name = NULL;
                }
            }
            if (g.p.sketches == changed) {
                cmd((Cmd){0});
                return;
            }
        }
    }
    fprintf(stderr, "No sketch %d at %.3f, %.3f  flags %d target %d\n", kind, g.p.x, g.p.z,
            g.p.sketches, g.wild.subject);
    abort();
}
static void entries(void) {
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    press(X);
    assert(g.page == FIELD_GUIDE && g.row == 0);
}
static void reloadBook(void) {
    int known = g.p.sketches;
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.sketches == known);
}
static void checkDens(void) {
    for (int j = 0; j < denCount; j++) {
        const Habitat *den = &habitat[j];
        if (solid(den->area, den->den.x, den->den.z, kinds[den->kind].radius)) {
            fprintf(stderr, "Bad den %d\n", j);
            abort();
        }
    }
}
static void testListening(void) {
    Game sample = {0};
    Save start = {.area = FIELD, .x = 4, .z = 39, .hp = 100, .sketches = 15};
    assert(valid(&start) && clear(FIELD, 4, 39, 4, 46));
    resume(&sample, start);
    step(&sample, (Cmd){.held = L});
    assert(sample.enemy[ROAD_HOUND].state == NOTICE);
    start.softStep = 1;
    resume(&sample, start);
    step(&sample, (Cmd){.held = L});
    assert(sample.enemy[ROAD_HOUND].state == PATROL);
    step(&sample, (Cmd){0});
    assert(sample.enemy[ROAD_HOUND].state == NOTICE);
    start.z = 43;
    start.softStep = 0;
    resume(&sample, start);
    step(&sample, (Cmd){.held = L});
    assert(sample.enemy[ROAD_HOUND].state == NOTICE);
    start.softStep = 1;
    resume(&sample, start);
    step(&sample, (Cmd){.held = L});
    assert(sample.enemy[ROAD_HOUND].state == NOTICE);
}
// Use the same approach twice. A perfect guard pauses the recovery
// clock for a full second. The hound must land once, even when stunned.
static void intercept(void) {
    Save start = {.area = FIELD, .x = 4, .z = 39, .hp = 100, .flags = ARMED, .weapon = SWORD};
    assert(valid(&start));
    for (int mode = 0; mode < 3; mode++) {
        for (int block = 0; block < 3; block++) {
            Game sample = {0};
            sample.opt.mode = mode;
            resume(&sample, start);
            Enemy *e = sample.enemy + ROAD_HOUND;
            for (int n = 0; n < 180 && !e->wind; n++)
                step(&sample, (Cmd){0});
            assert(e->wind > 18 && e->wind == e->windLength && !e->pounce);
            for (int n = 0; n < 85 && e->wind > 4; n++)
                step(&sample, (Cmd){0});
            assert(!sample.invul && e->wind == 4);
            unsigned key = block == 1 ? L : block == 2 ? B : 0;
            for (int n = 0; n < 4; n++)
                step(&sample, (Cmd){.hit = n ? 0 : key, .held = key});
            assert(!e->wind && e->attacks == 1 && e->pounce == HOUND_LANDING);
            assert((sample.p.hp == 100) == (block > 0) && (e->stun > 0) == (block == 1));
            for (int n = 0; n < 66; n++) {
                step(&sample, (Cmd){0});
                assert(e->pounce == (n < HOUND_LANDING ? HOUND_LANDING - n - 1 : 0));
            }
            assert(e->attacks == 1);
        }
    }
    puts("PASS stone hound landing through guard, dodge and stagger on three difficulties");
}

void wildWalk(void) {
    intercept();
    testListening();
    checkDens();
    init(&g);
    press(A);
    press(A);
    entries();
    mark("blank");
    press(A);
    assert(g.p.tracked == Q_WILD);
    sketch(MEADOW_HARE, "hide");
    go(0, 12);
    go(-1.11f, 17.9f);
    sketch(FOLD_LAMB, "flock");
    assert(g.p.sketches == 3 && goal(&g)->site == WEST_ROAD);
    reloadBook();
    go(-1.1f, 13);
    go(-3, 12);
    go(-47, 12);
    use(WEST_ROAD);
    go(31, 12);
    go(20, 10);
    go(8, 12);
    go(8, 27);
    go(6, 37);
    sketch(WIND_FAWN, "nosing");
    go(6, 37);
    go(8, 27);
    go(8, 12);
    go(20, 10);
    go(31, 12);
    go(47, 12);
    use(WIND_BACK);
    assert(goal(&g)->site == EAST_ROAD);
    go(47, 12);
    use(EAST_ROAD);
    go(-21, 10);
    go(-14, 12);
    sketch(SKIMMER, "kite");
    assert(g.p.sketches == 15 && !completed(&g.p, Q_WILD));
    entries();
    mark("harebook");
    press(RIGHT);
    mark("lambbook");
    press(RIGHT);
    mark("fawnbook");
    press(RIGHT);
    mark("kitebook");
    press(B);
    assert(g.page == BOOK);
    press(B);
    go(-21, 10);
    go(-47, 12);
    use(FALLS_BACK);
    go(0, 12);
    go(-5.1f, 11.5f);
    assert(goal(&g)->site == HEALER);
    press(A);
    assert(g.page == TALK && g.dialog == HEALER && g.p.softStep);
    mark("quietstep");
    press(A);
    use(HEALER);
    reloadBook();
    assert(completed(&g.p, Q_WILD) && g.p.xp == 67);
    Save bad = g.p;
    bad.sketches = 14;
    assert(!valid(&bad));
    puts("PASS all four animal entries, regional guide, field book and quiet step");
}
