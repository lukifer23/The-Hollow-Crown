#include "pilot.h"

static void rest(int ticks) {
    while (ticks--)
        cmd((Cmd){0});
}
static void loadAgain(void) {
    Save before = g.p;
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && before.riding == g.p.riding && before.bestLap == g.p.bestLap &&
           before.sunhart == g.p.sunhart && before.apples == g.p.apples);
}
static void finishRide(void);
void rideWalk(void) {
    init(&g);
    press(A);
    press(RIGHT);
    press(A);
    learnPostRoad();
    go(46, 12);
    finishRide();
}
void learnPostRoad(void) {
    int before = g.p.xp;
    press(SELECT);
    for (int n = 0; n < QUEST_COUNT && g.row != Q_RIDE; n++)
        press(DOWN);
    press(Y);
    mark("courier");
    press(X);
    assert(goal(&g)->site == WEST_ROAD);
    go(0, 12);
    go(-47, 12);
    use(WEST_ROAD);
    go(31, 12);
    go(20, 10);
    go(13, 15.6f);
    look(15, 20, .31f);
    mark("redapple");
    go(14.2f, 17.3f);
    use(APPLE_RED);
    assert(g.p.apples == 1 && goal(&g)->site == AMA);
    go(7.5, 16.7f);
    look(5.83, 17, .14f);
    press(A);
    assert(g.page == TALK && g.dialog == AMA);
    mark("ama");
    press(A);
    assert(goal(&g)->site == -10 && nextApple(&g.p) == APPLE_GREEN);
    assert(strstr(hintFor(&g, Q_RIDE), "green glint"));
    go(8, 29);
    go(16.85, 30.75);
    use(APPLE_GREEN);
    loadAgain();
    go(22.4, 27.4);
    use(APPLE_GOLD);
    assert(goal(&g)->site == ROWAN);
    go(18, 29);
    go(8, 29);
    go(1.54f, 21.6f);
    look(-3.97f, 24, .149f);
    mark("meadow");
    go(-1.4f, 24);
    use(ROWAN);
    assert(g.p.sunhart == (MET_AMA | FED_ROWAN));
    use(ROWAN);
    assert(g.p.riding == 2 && g.timed && strstr(hintFor(&g,Q_RIDE), "either side"));
    rest(30);
    mark("saddle");
    press(B);
    assert(!g.p.riding && !g.dodge);
    use(ROWAN);
    for (int lap = 0; lap < 2; lap++) {
        for (int gate = 0; gate < GATES; gate++) {
            Point target;
            assert(g.p.riding == gate + 2 && waypoint(&g, &target));
            if (!lap) {
                look(target.x, target.z, .238f);
                if (gate == 1)
                    mark("meadowrace");
                if (gate == 3)
                    mark("millrace");
                if (gate == 4) {
                    loadAgain();
                    assert(!g.timed && g.p.riding == gate + 2);
                    assert(strstr(hintFor(&g,Q_RIDE), "earn the post coat"));
                    look(target.x, target.z, .2f);
                    mark("checkpoint");
                }
                if (gate == 5) {
                    look(g.p.x, g.p.z + 12, .192f);
                    rest(144);
                    go(-4, 12);
                    mark("rider");
                }
            }
            go(target.x, target.z);
        }
        assert(g.p.riding == 1 && completed(&g.p, Q_RIDE));
        if (!lap) {
            assert(!g.p.bestLap);
            mark("license");
            wearReward(POST_RIDER, "post", "letter");
            go(-1.3f, 24);
            press(B);
            use(ROWAN);
        }
    }
    assert(g.p.bestLap > 0 && g.p.bestLap < 1200 && g.p.xp == before + 55);
    mark("newbest");
    loadAgain();
    go(8, 27);
    go(8, 12);
    press(B);
    press(UP);
    assert(!g.p.riding);
    for (int i = 0; i < 30; i++)
        cmd((Cmd){.hit = i ? 0 : UP, .held = UP});
    assert(g.p.riding == 1);
    go(20, 10);
    go(31, 12);
    go(47, 12);
    use(WIND_BACK);
    assert(g.p.area == FIELD && g.p.riding == 1);
    go(-31, 12);
    mark("homeward");
    go(0, 12);
}
static void finishRide(void) {
    use(EAST_ROAD);
    assert(g.p.area == BELLWATER && g.p.riding == 1);
    go(-21, 10);
    go(-9, 12);
    go(0, 12);
    look(0, 61, .028f);
    mark("hartbridge");
    loadAgain();
    assert(g.p.outfit == POST_RIDER);
    press(B);
    assert(!g.p.riding && !g.dodge && valid(&g.p));
    loadAgain();
    Save bad = g.p;
    bad.apples = 3;
    assert(!valid(&bad));
    bad = g.p;
    bad.riding = 2;
    assert(!valid(&bad));
    bad = g.p;
    bad.sunhart = 0;
    assert(!valid(&bad));
    printf(
        "PASS eight post gates, interruption, two finishes, best %.2fs, whistle and three roads\n",
        g.p.bestLap / 60.f);
}
