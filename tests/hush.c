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
    // The score-first walk crossed the first plate on the way out of the
    // records room. All other entries begin with the untouched floor.
    int previous = g.p.steps;
    assert(!previous || (previous == 1 && g.p.histories == 3 && completed(&g.p, Q_SCORE)));
    go(-8.84f, -.45f);
    use(WATER_WAY);
    assert(g.p.area == RILL && g.p.steps == previous);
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
        resumeTrip();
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
        resumeTrip();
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
    if (!g.p.weapon) {
        assert(goal(&g)->site == HUSH_UP && strstr(hintFor(&g, Q_BELL), "Talla"));
        assert(strstr(questStory(&g, Q_BELL), "open"));
        press(SELECT);
        press(Y);
        mark("tallaFirst");
        press(B);
    }
    go(-dir * 4.51f, 5);
    look(0, 15, -.11f);
    mark("sing");
    go(0, 12.4f);
    use(SEAL);
    assert(g.p.area == VAULT);
}

static void clockChecks(void) {
    static const int notes[] = {MOON, STAR, SUN};
    for (int armed = 0; armed < 2; armed++)
        for (int stage = 0; stage < 3; stage++)
            for (int key = 0; key < 3; key++) {
                Save p = {.area = VAULT,
                          .hp = 100,
                          .z = -10,
                          .flags = OPEN | (armed ? ARMED : 0),
                          .puzzle = stage,
                          .weapon = armed ? SWORD : 0};
                Game trial = {0};
                resume(&trial, p);
                assert(goal(&trial)->site == (armed ? notes[stage] : EXIT));
                interact(&trial, notes[key]);
                bool lights = key == stage && (armed || stage != 2);
                assert(trial.p.puzzle == stage + lights);
                assert(hostile(&trial, BRASS_KEEPER) == (stage == 2 && lights));
                if (stage)
                    assert(cradleOpen(&trial.p)); // Older clocks without two seal tags
                assert(valid(&trial.p));
            }
    Game early = {.p = {.area = VAULT, .hp = 100, .z = 9, .puzzle = 3, .flags = BOSS | OPEN}};
    assert(goal(&early)->site == NEST && strstr(hintFor(&early, Q_BELL), "egg"));
    puts("PASS 18 clock turns, repeated notes, unarmed arrival and older unlocked hall");
}

void hushChecks(void) {
    clockChecks();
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

// Visit the tower before anyone tells us to. Open the archive first and
// try the final note unarmed. Return through the gate with both lights on.
void beforeBellWalk(void) {
    init(&g);
    press(A);
    press(A);
    go(0, -6);
    go(0, 20);
    go(0, 33);
    go(2, 40);
    go(4, 47);
    go(7, 56);
    go(8, 63);
    use(TOWER);
    throughTheWell(true);
    assert(!g.p.weapon && goal(&g)->site == EXIT);
    go(-4, -4.3f);
    use(MOON);
    use(MOON);
    assert(g.p.puzzle == 1);
    go(4, -4.3f);
    use(SUN);
    assert(g.p.puzzle == 1);
    go(0, -1.38f);
    use(STAR);
    go(4, -4.3f);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "Talla") && !hostile(&g, BRASS_KEEPER));
    mark("clockWarn");
    press(B);
    resumeTrip();
    assert(g.p.puzzle == 2 && !g.p.weapon);
    go(0, -12);
    use(EXIT);
    go(7, 56);
    go(4, 47);
    go(2, 40);
    go(0, 33);
    use(TRACK);
    go(0, 19);
    go(0, 4);
    go(6, 0);
    use(SMITH);
    assert(g.p.weapon && !(g.p.flags & HEARD));
    go(0, 4);
    go(0, 33);
    go(2, 40);
    fight(ROAD_HOUND);
    go(4, 47);
    go(7, 56);
    go(8, 63);
    use(TOWER);
    go(4.55f, -5);
    go(4.55f, 5);
    go(0, 12.4f);
    use(SEAL);
    assert(g.p.area == VAULT && goal(&g)->site == SUN);
    go(4, -4.3f);
    mark("clockReturn");
    use(SUN);
    go(2.15f, -4.34f);
    go(2, 1);
    fight(BRASS_KEEPER);
    go(0, 8.65f);
    use(NEST);
    press(A);
    press(DOWN);
    press(A);
    assert(g.p.flags & HATCH && !(g.p.flags & COMPANION));
    go(-2, 2);
    go(-2, -3);
    go(0, -12);
    use(EXIT);
    go(7, 56);
    go(4, 47);
    go(2, 40);
    go(0, 33);
    go(0, -2);
    assert(!(g.p.flags & HEARD));
    use(KEEPER);
    assert(goal(&g)->site == COTTAGE && g.p.flags & PAID);
    use(KEEPER);
    go(4, -4);
    go(4, -17);
    go(10, -17);
    use(COTTAGE);
    resumeTrip();
    assert(completed(&g.p, Q_BELL) && g.p.gold == 61 && g.p.xp == 180);
    mark("firstNight");
    puts(
        "PASS two lights before weapons, leave and return, first words with Orrin after the hatch");
}
