#include "pilot.h"

static void mapPage(const char *name) {
    press(SELECT);
    press(A);
    assert(g.page == MAP);
    mark(name);
    press(B);
    assert(g.page == BOOK);
    press(B);
    assert(g.page == PLAY);
}

static void water(bool restart) {
    go(-8.84f, -.45f);
    use(WATER_WAY);
    assert(g.p.area == RILL && !g.p.steps);
    mark("rill");
    look(0, 8, .704);
    go(0, -6);
    assert(g.p.steps == 1);
    go(-3, -6);
    assert(g.p.steps == 1);
    go(3, -6);
    go(3, -3);
    assert(g.p.steps == 3);
    if (restart) {
        Save saved;
        assert(load(g.slot, &saved) == SLOT_READY && saved.area == RILL && saved.steps == 3);
        init(&g);
        press(A);
        assert(g.page == PLAY && g.p.steps == 3);
    }
    go(0, -3);
    mapPage("rillmap");
    go(-3, -3);
    go(-3, 0);
    mark("song");
    go(-3, 3);
    go(0, 3);
    go(0, 6);
    assert(g.p.steps == RILL_COUNT);
    go(0, 9);
    look(0, 12, .105f);
    mark("wheel");
    go(-5.61f, 10.3f);
    use(TALLY);
    go(0, 10.83f);
    use(VALVE);
    assert(g.p.seals & RIVER_KEY);
    mark("water");
    use(VALVE);
    assert(g.p.area == HUSH);
}

static void light(bool restart) {
    go(8.84f, -.45f);
    use(LIGHT_WAY);
    assert(g.p.area == ARCHIVE);
    mark("archive");
    go(-4.37f, -6);
    use(MIRROR_A);
    go(-4.37f, -1.73f);
    look(-6, 6, .105f);
    mark("ray");
    go(-4.37f, 6);
    use(MIRROR_B);
    if (restart) {
        init(&g);
        press(A);
        assert(g.page == PLAY && g.p.area == ARCHIVE && g.p.mirrors == 3);
    }
    go(4.4f, 6);
    use(MIRROR_C);
    mapPage("mirrors");
    go(4.4f, 0);
    use(MIRROR_D);
    go(1.64f, 0);
    use(MIRROR_E);
    assert(traceLight(g.p.mirrors).lit);
    go(1.68f, 6.8);
    look(0, 12, .011f);
    mark("sunbeam");
    go(0, 10.62);
    use(LENS);
    assert(g.p.seals & LIGHT_KEY);
    use(LENS);
    assert(g.p.area == HUSH);
}

void throughTheWell(bool reverse) {
    assert(g.p.area == HUSH);
    mark("hush");
    mapPage("hushmap");
    go(0, -4.489f);
    press(A);
    assert(g.page == TALK && g.dialog == WELL);
    mark("echo");
    press(A);
    int dir = reverse ? 1 : -1;
    go(dir * 4.56f, -5);
    if (reverse)
        light(true);
    else
        water(false);
    assert(!cradleOpen(&g.p));
    go(dir * 4.51f, 5);
    go(0, 12.4f);
    use(SEAL);
    assert(g.p.area == HUSH);
    go(-dir * 4.51f, 5);
    if (reverse)
        water(true);
    else
        light(false);
    assert(cradleOpen(&g.p));
    go(-dir * 4.51f, 5);
    look(0, 15, -.11f);
    mark("sing");
    go(0, 12.4f);
    use(SEAL);
    assert(g.p.area == VAULT);
}

void hushChecks(void) {
    // Verify every possible orientation, not just the successful route.
    int solutions = 0;
    for (int mask = 0; mask < 32; mask++) {
        LightPath b = traceLight(mask);
        assert(b.count >= 3 && b.count <= COUNT(b.points));
        for (int k = 1; k < b.count; k++) {
            Point a = b.points[k - 1], c = b.points[k];
            assert((a.x == c.x) != (a.z == c.z));
            assert(fabsf(c.x) < 11 && fabsf(c.z) < 14);
        }
        if (b.lit) {
            solutions++;
            assert(b.target == LENS && b.count == 7);
        } else
            assert(b.target >= MIRROR_A && b.target <= MIRROR_E);
    }
    assert(solutions == 1);
    for (int i = 1; i < RILL_COUNT; i++) {
        Point a = stoneAt(i - 1), b = stoneAt(i);
        assert(dist(a.x - b.x, a.z - b.z) == 3);
    }
    resume(&g, (Save){.hp = 90, .x = 8, .z = 62});
    use(TOWER);
    go(0, -12.48);
    use(HUSH_UP);
    assert(g.p.area == FIELD);
    use(TOWER);
    throughTheWell(true);
    assert(g.p.seals == BOTH_KEYS && !g.p.weapon);
    go(0, -12);
    use(EXIT);
    assert(g.p.area == FIELD);
    Save saved;
    assert(load(g.slot, &saved) == SLOT_READY && saved.seals == BOTH_KEYS);
    saved.mirrors = 0;
    assert(!valid(&saved));
    saved = g.p;
    saved.steps = 0;
    assert(!valid(&saved));
    puts("PASS both locks, saved crossings, all mirror settings and unarmed retreat");
}
