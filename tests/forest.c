#include "pilot.h"
#include <string.h>
static void idle(int n) {
    while (n-- > 0)
        cmd((Cmd){0});
}
static void reloadGround(void) {
    Save before = g.p;
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.area == BLACKROOT && g.p.x == before.x && g.p.z == before.z &&
           g.p.windows == before.windows && g.p.lanterns == before.lanterns &&
           g.p.gold == before.gold && g.p.xp == before.xp && g.p.secondFire == before.secondFire);
}
static Cmd guideLeaf(const LeafRun *r, int length, bool *airborne, bool digital) {
    Cmd c = {0};
    int next = 0;
    while (next < ROOT_LIGHTS - 1 && (r->caught & (1 << next)))
        next++;
    float x = pipLane(r->door, next) - r->lane - r->speed * 3;
    if (digital)
        c.held = x < -.151f ? LEFT : x > .151f ? RIGHT : 0;
    else
        c.x = clamp(2 * x, -1, 1);
    if (next == HIGH_LIGHT && !*airborne && r->tick >= pipT(next) * length - 22) {
        *airborne = true;
        c.hit = Y;
        c.held |= Y;
    }
    return c;
}
void rideBranch(int door, bool idleRun, bool repeat) {
    assert(g.page == ROOT_RUN && g.leaf.door == door && g.leaf.state == (repeat ? CARVING : LOFT));
    if (!repeat)
        press(A);
    int length = rideLength(g.opt.mode);
    if (!idleRun && !repeat) {
        const char *base[] = {"loaf", "lute", "row", "book"};
        mark(base[door]);
    }
    bool airborne = false;
    const LeafRun *r = &g.leaf;
    for (int i = 0; i < length && r->state == CARVING; i++) {
        Cmd c = idleRun ? (Cmd){0} : guideLeaf(r, length, &airborne, false);
        cmd(c);
        if (door == 0 && !repeat && !idleRun && i == 46)
            mark("launch");
        if (door == 2 && !repeat && i == 83)
            mark("dew");
        if (door == 1 && i == 120) {
            mark("music");
            press(START);
            int t = r->tick;
            idle(20);
            assert(r->state == FOLDED && t == r->tick);
            press(A);
        }
        if (door == 0 && !repeat && !idleRun && i == 141)
            mark("curl");
        if (door == 3 && !repeat && i == 316)
            mark("branch");
        if (airborne && door == 0 && !repeat && r->lift > 1.05f && i % 12 == 0)
            mark("spring");
        if (door == 2 && i == 428)
            mark("dye");
    }
    assert(g.page == ROOT_RUN && r->state == LANDED_LEAF);
    if (idleRun) {
        assert(!r->lit && !g.p.windows);
        mark("dark");
    } else {
        if (r->points != 5)
            fprintf(stderr, "house %d sparks %d mask %x\n", door, r->points, r->caught);
        assert(r->lit && r->points == ROOT_LIGHTS && r->newStar != repeat);
    }
}
static void upTheHill(void) {
    go(-22, 14);
    go(-12, 12);
    look(0, 56, -.106f);
    go(0, 15);
    mark("avenue");
    go(-3, 21);
    go(-2, 27);
    go(3, 34);
    mark("oldest");
    go(5, 41);
    go(0, 48);
    go(0, 53.4f);
    look(0, 64, -.226f);
    if (g.p.tracked == Q_ROOTS && goal(&g)->site == OLD_TREE) {
        TripNote note;
        nextFootstep(&g, &note);
        assert(strstr(note.body, "press A") && !note.free);
    }
    mark("lift");
    use(OLD_TREE);
}
static void speak(void) {
    assert(nearest(&g) == WICK);
    press(A);
    assert(g.page == TALK && g.dialog == WICK && g.p.wick);
    idle(32);
    mark(g.p.secondFire ? "second" : "wick");
    idle(32);
    press(A);
}
void forestWalk(void) {
    init(&g);
    press(A);
    press(RIGHT);
    press(DOWN);
    press(RIGHT);
    press(A);
    press(SELECT);
    for (int q = 0; q < QUEST_COUNT && g.row != Q_ROOTS; q++)
        press(UP);
    assert(g.row == Q_ROOTS);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_ROOTS && goal(&g)->site == EAST_ROAD);
    go(0, 12);
    look(48, 12, .154f);
    go(46.5f, 12);
    use(EAST_ROAD);
    assert(g.p.area == BELLWATER && goal(&g)->site == FOREST_ROAD);
    go(-30, 12);
    go(-21, 10);
    go(-9, 12);
    go(14, 12);
    go(26, 14);
    go(35, 17);
    look(48, 12, .07f);
    mark("fern");
    go(41, 13);
    go(47, 12);
    use(FOREST_ROAD);
    assert(g.p.area == BLACKROOT && !g.p.weapon && g.p.tracked == Q_ROOTS &&
           goal(&g)->site == WICK);
    idle(32);
    mark("wood");
    reloadGround();
    go(-37, 12);
    look(-24, 15, .059f);
    go(-29, 16);
    mark("keeper");
    go(-25.3f, 15);
    speak();
    assert(goal(&g)->site == OLD_TREE && !g.p.xp && !g.p.windows);
    upTheHill();
    assert(g.page == ROOT_RUN);
    press(LEFT);
    assert(g.leaf.door == 3);
    mark("choose");
    press(RIGHT);
    press(A);
    idle(16);
    press(B);
    assert(g.leaf.state == FOLDED);
    press(B);
    assert(g.page == PLAY && !g.p.windows && !g.p.gold);
    use(OLD_TREE);
    rideBranch(0, true, false);
    press(A);
    for (int h = 0; h < 4; h++) {
        assert(g.leaf.door == h);
        idle(22);
        rideBranch(h, false, false);
        assert(g.p.xp == 10 * (h + 1) && g.p.gold == 4 * (h + 1));
        if (h == 0)
            mark("crumb");
        if (h == 2)
            mark("silk");
        if (h == 3)
            mark("bright");
        if (h == 1) {
            Save p;
            assert(load(g.slot, &p) == SLOT_READY && p.windows == 3 && p.lanterns == 3 && p.z > 51);
        }
        idle(35);
        if (h != 3)
            press(A);
    }
    press(X);
    rideBranch(3, false, true);
    assert(g.p.xp == 40 && g.p.gold == 16 && !g.p.secondFire);
    press(B);
    idle(18);
    assert(g.page == PLAY && nearest(&g) == BINDERY && goal(&g)->site == WICK);
    mark("binder");
    use(BINDERY);
    reloadGround();
    look(-24, 15, .086f);
    go(24, 12);
    go(12, 12);
    go(0, 15);
    mark("roots");
    go(-12, 12);
    go(-22, 14);
    go(-22.7, 15);
    speak();
    assert(g.p.secondFire && g.p.xp == 80 && g.p.gold == 34 && completed(&g.p, Q_ROOTS));
    assert(g.page == ROOT_RUN && g.leaf.state == MAP_OF_MARCH);
    idle(35);
    mark("city");
    idle(76);
    mark("tide");
    for (int i = 0; i < 62; i++)
        cmd((Cmd){.held = RIGHT});
    mark("turn");
    press(A);
    assert(g.page == PLAY);
    use(WICK);
    assert(g.page == ROOT_RUN && g.leaf.tick < 3);
    press(B);
    assert(g.p.xp == 80 && g.p.gold == 34 && g.p.windows == 15 && g.p.lanterns == 15);
    reloadGround();
    press(SELECT);
    mark("memory");
    press(A);
    press(UP);
    mark("treemap");
    press(B);
    press(B);
    assert(g.page == PLAY && !g.p.weapon && valid(&g.p));
}

void forestChecks(void) {
    for (int mode = 0; mode < 3; mode++) {
        int length = rideLength(mode);
        for (int h = 0; h < ROOT_HOUSES; h++) {
            Branch previous = branchAt(h, 0);
            assert(fabsf(previous.x) < .001f && fabsf(previous.z - 49) < .001f);
            for (int i = 1; i <= length; i++) {
                Branch b = branchAt(h, i / (float)length);
                assert(b.z < previous.z && b.y < previous.y && isfinite(b.slope));
                assert(fabsf(remainderf(b.yaw - previous.yaw, 2 * PI)) < .038f);
                assert(b.slope > 0 && b.slope < .65f);
                previous = b;
            }
            for (int pad = 0; pad < 2; pad++) {
                Game t = {.p = {.area = BLACKROOT, .x = 0, .z = 53, .hp = 100},
                          .page = PLAY,
                          .opt = {.mode = mode}};
                interact(&t, OLD_TREE);
                for (int i = 0; i < h; i++)
                    step(&t, (Cmd){.hit = RIGHT});
                step(&t, (Cmd){.hit = A});
                assert(t.page == ROOT_RUN && t.leaf.state == CARVING && t.leaf.door == h);
                bool airborne = false;
                for (int i = 0; i < length; i++) {
                    step(&t, guideLeaf(&t.leaf, length, &airborne, pad));
                    assert(fabsf(t.leaf.lane) < 2.212f && t.leaf.lift >= 0 && t.leaf.lift < 1.316f);
                    assert(t.p.x == 0 && t.p.z == 53);
                }
                assert(t.leaf.state == LANDED_LEAF && t.leaf.lit && t.leaf.newStar);
                assert(t.p.windows == 1 << h && t.p.lanterns == 1 << h && t.p.gold == 4 &&
                       !t.p.wick);
                step(&t, (Cmd){.hit = B});
                assert(t.page == PLAY && t.target == BAKER + h && valid(&t.p));
                assert(fabsf(previous.x - t.p.x) < .002f && fabsf(previous.z - t.p.z) < .002f);
            }
        }
    }
    // Rewarding the keeper is valid even if the player lights every
    // lamp before their first visit.
    Game keeper = {.p = {.area = BLACKROOT, .x = -25, .z = 15, .hp = 50, .windows = EVERY_DOOR},
                   .page = PLAY};
    assert(valid(&keeper.p) && !keeper.p.wick && !keeper.p.secondFire);
    for (int met = 0; met <= 1; ++met)
        for (int lit = 0; lit <= 1; ++lit) {
            Game visit = keeper;
            visit.p.wick = met;
            visit.p.windows = lit ? EVERY_DOOR : 0;
            if (met && !lit)
                continue; // Wick has sent us to the tree.
            for (int k = 0; k < 2; ++k) {
                int quest = k ? Q_PETALS : Q_ROOTS;
                assert(questStep(&visit, quest)->site == WICK);
                visit.p.x = sites[BAKER].x;
                assert(strstr(hintFor(&visit, quest), "wide road east"));
                visit.p.x = sites[BINDERY].x;
                assert(strstr(hintFor(&visit, quest), "road west"));
                visit.p.x = sites[WICK].x;
                assert(strstr(hintFor(&visit, quest), "press A"));
            }
        }
    interact(&keeper, WICK);
    assert(keeper.p.secondFire && keeper.p.wick && valid(&keeper.p) && keeper.p.xp == 40);
    interact(&keeper, WICK);
    assert(keeper.p.xp == 40 && keeper.p.gold == 18);
    keeper.p.windows = 12;
    assert(!valid(&keeper.p));
    keeper.p.secondFire = 0;
    keeper.p.lanterns = 3;
    assert(!valid(&keeper.p));
    puts(
        "PASS all four stoops, difficulties, digital and analog steering, early lights and replay");
}
