#include "pilot.h"

static void sail(int id, const char *snap) {
    assert(nearest(&g) == id);
    use(id);
    assert(g.page == FERRY && g.boat == id);
    float x = g.p.x, z = g.p.z;
    for (int j = 0; j < 53; j++)
        cmd((Cmd){0});
    if (snap)
        mark(snap);
    Game drawn = g;
    aboard(&drawn);
    assert(!islandFloor(drawn.p.x, drawn.p.z, .32f));
    assert(g.p.x == x && g.p.z == z && valid(&g.p));
    Save prior;
    assert(load(0, &prior) > 0 && valid(&prior) && prior.area == LEDGER);
    Game restarted = {0};
    resume(&restarted, prior);
    assert(restarted.page == PLAY && !solid(LEDGER, prior.x, prior.z, .32f));
    if (id == WEST_DOCK) {
        while (g.page == FERRY)
            cmd((Cmd){0});
    } else
        press(B);
    Point pt = landing(id);
    assert(g.page == PLAY && g.p.x == pt.x && g.p.z == pt.z && valid(&g.p));
}
static void stairs(void) {
    go(0, -11.9f);
    use(TIDE_STAIR);
    assert(g.p.area == BELLWATER && valid(&g.p));
}
void restoreHours(void) {
    int xp=g.p.xp;
    assert(goal(&g)->site == TIDE_DOOR);
    assert(strstr(hintFor(&g, Q_LEDGER), "Counting House door"));
    go(-1, 58.28f);
    look(0, 61, .061f);
    mark("platform");
    use(TIDE_DOOR);
    assert(g.p.area == LEDGER);
    for (int i = 0; i < 150; i++)
        cmd((Cmd){0});
    look(0, 10, .069f);
    mark("city");
    press(SELECT);
    press(A);
    mark("airmap");
    press(B);
    press(B);
    go(0, -3.17f);
    go(-1.3f, -2.91f);
    press(A);
    assert(g.page == TALK && g.dialog == NIM);
    mark("nim");
    press(A);
    go(0, -1.14f);
    use(COUNTER);
    assert(g.p.ledger == MET_NIM);
    go(2.311f, -1.22f);
    go(3.63f, 0);
    sail(EAST_DOCK, "crossing");
    go(10.97f, 0);
    look(12.45f, 0, .02f);
    mark("glass");
    assert(goal(&g)->site == EAST_BELL && strstr(hintFor(&g, Q_LEDGER), "glass landing"));
    use(EAST_BELL);
    use(EAST_BELL);
    assert(weight(&g.p, 1) == 3);
    assert(goal(&g)->site == GLASS_DOCK && strstr(hintFor(&g, Q_LEDGER), "central square"));
    go(9, 0);
    sail(GLASS_DOCK, NULL);
    // Keep the same four presses and compare the traveler on Continue.
    resumeTrip();
    assert(g.p.area == LEDGER && weight(&g.p, 1) == 3);
    go(1.98f, -1.36f);
    go(-1.94f, -1.36f);
    go(-3.83f, 0);
    sail(WEST_DOCK, "goldboat");
    go(-10.926f, 0);
    assert(goal(&g)->site == WEST_BELL && strstr(hintFor(&g, Q_LEDGER), "iron landing"));
    use(WEST_BELL);
    look(-12.45f, 0, -.05f);
    mark("iron");
    assert(goal(&g)->site == IRON_DOCK && strstr(hintFor(&g, Q_LEDGER), "central square"));
    go(-9, 0);
    sail(IRON_DOCK, NULL);
    go(-1.44f, .31f);
    assert(goal(&g)->site == COUNTER);
    use(COUNTER);
    assert(g.p.ledger == (MET_NIM | WEIGHED));
    go(-1.504f, 1.71f);
    go(0, 3.70f);
    look(0, 12, .048f);
    mark("awake");
    sail(NORTH_DOCK, "skyboat");
    go(0, 10.86f);
    look(0, 12.6f, .129f);
    mark("crown");
    assert(nearest(&g) == DIADEM);
    press(A);
    assert(g.page == TALK);
    mark("liftCrown");
    pauseSteps(20);
    press(A);
    use(DIADEM);
    assert(completed(&g.p, Q_LEDGER) && g.p.xp == xp+55);
    wearReward(GLASSBINDER, "prism", "facet");
    assert(spellCost(&g.p) == 16);
    go(0, 9);
    sail(SKY_DOCK, NULL);
    go(1.663f, 2.1f);
    go(1.662f, -1.48f);
    go(0, -3.13f);
    stairs();
    press(START);
    press(UP);
    press(A);
    press(A);
    assert(g.p.ledger == 7 && valid(&g.p) && g.p.outfit == GLASSBINDER);
}

void countWalk(void) {
    restoreHours();
    assert(g.p.xp==125);
    assert(g.p.tracked == Q_BELL && goal(&g)->site == FALLS_BACK);
    mark("frombelow");
    Game wearer = g;
    wearer.mana = 0;
    for (int i = 0; i < 90; i++)
        step(&wearer, (Cmd){0});
    assert(fabsf(wearer.mana - 21.6f) < .01f);
    wearer.p.flags |= ARMED;
    wearer.p.weapon = STAFF;
    wearer.p.upgrades |= 2;
    assert(valid(&wearer.p) && spellCost(&wearer.p) == 11);
    step(&wearer, (Cmd){.hit = X});
    assert(wearer.attack && fabsf(wearer.mana - 10.84f) < .01f);
    Save bad = g.p;
    bad.weights = 0;
    assert(!valid(&bad));
    bad = g.p;
    bad.ledger &= ~MET_NIM;
    assert(!valid(&bad));
    bad = g.p;
    bad.ledger &= ~WEIGHED;
    assert(!valid(&bad));
    bad = g.p;
    bad.mill &= ~COUNTED;
    assert(!valid(&bad));
    bad = g.p;
    bad.ledger &= ~KEYSTONE;
    assert(!valid(&bad));
    bad.outfit = WAYFARER;
    assert(valid(&bad));
    bad.ledger = MET_NIM;
    bad.area = LEDGER;
    bad.x = 0;
    bad.z = 10.1f;
    assert(!valid(&bad));
    bad.ledger |= WEIGHED;
    assert(valid(&bad));
    puts("PASS six ferry crossings, safe reopens, reversed bell order and crown");
}
