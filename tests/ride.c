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
// The tracks by the bridge always have something to say, and always lead on.
static void tracksHome(void) {
    static const struct {
        int flags, sunhart;
        const char *says;
    } when[] = {{HEARD, 0, "watchtower"},        {HEARD | PRINTS, 0, "west road"},
                {HEARD | PRINTS | PAID, 0, "west road"}, {HEARD | PRINTS, MET_AMA, "lunch"},
                {HEARD | PRINTS, MET_AMA | FED_ROWAN, "Rowan came this way"},
                {OPEN | BOSS, MET_AMA, "watchtower"},
                {OPEN | BOSS | PRINTS, MET_AMA, "lunch"},
                {OPEN | BOSS | PRINTS, MET_AMA | FED_ROWAN, "keeper's chain"},
                {OPEN | BOSS | HATCH, MET_AMA | FED_ROWAN, "keeper's chain"}};
    static Game h;
    for (int i = 0; i < (int)COUNT(when); i++) {
        h = (Game){.page = PLAY, .p = {.hp = 100, .area = FIELD, .z = 33, .flags = when[i].flags, .sunhart = when[i].sunhart, .apples = 7}};
        interact(&h, TRACK);
        bool connected = (when[i].flags & BOSS) && (when[i].sunhart & FED_ROWAN);
        assert(!!strstr(h.msg, "keeper's chain") == connected && rowansChain(&h.p) == connected);
        int xp = h.p.xp;
        assert(xp == ((when[i].flags & PRINTS) ? 0 : 10));
        assert(strstr(h.msg, when[i].says) && h.p.flags & PRINTS);
        assert(!strcmp(liveSite(&h, TRACK).name, sites[TRACK].name) == !(when[i].sunhart & FED_ROWAN));
        h.page = PLAY;
        interact(&h, TRACK);
        assert(h.p.xp == xp && !!strstr(h.msg, "keeper's chain") == connected);
        if (when[i].sunhart & FED_ROWAN) {
            h.p.sunhart |= COURIER;
            h.page = PLAY;
            interact(&h, AMA);
            assert(strstr(h.msg, "Hold Up") && !!strstr(h.msg, "apple corer") == connected);
            assert(!!strstr(questStory(&h, Q_RIDE), "keeper's chain") == connected);
            if (when[i].flags & HATCH)
                assert(strstr(storyCard(&h.p, 0).question, "bellkeeper"));
            else
                assert(!!strstr(storyCard(&h.p, 0).question, "keeper's chain") == connected);
        }
    }
    static Stride at[2][STRIDES], none[STRIDES];
    int n = wayHome(FIELD, at[0]), m = wayHome(WINDMERE, at[1]);
    assert(n > 30 && n < STRIDES && m > 20 && m < STRIDES && !wayHome(SPINE, none));
    float near = 9;
    for (int w = 0; w < 2; w++)
        for (int i = 0; i < (w ? m : n); i++) {
            assert(!solid(w ? WINDMERE : FIELD, at[w][i].x, at[w][i].z, .3f));
            assert(!i || dist(at[w][i].x - at[w][i - 1].x, at[w][i].z - at[w][i - 1].z) < 2.6f);
            if (!w)
                near = fminf(near, dist(at[w][i].x - sites[TRACK].x, at[w][i].z - sites[TRACK].z));
        }
    assert(near < 1.5f && dist(at[0][n - 1].x - sites[WEST_ROAD].x, at[0][n - 1].z - sites[WEST_ROAD].z) < 6);
    assert(dist(at[1][0].x - sites[WIND_BACK].x, at[1][0].z - sites[WIND_BACK].z) < 3);
    assert(dist(at[1][m - 1].x - sites[ROWAN].x, at[1][m - 1].z - sites[ROWAN].z) < 5);
    printf("PASS %d glass strides from the watchtower to Rowan\n", n + m);
}
// Bring the courier back over the bridge before asking Orrin about
// the bell. The broken link makes sense only on the second visit.
static void twoCuts(void) {
    press(B);
    go(0, 20);
    go(0, 27);
    go(0, 33);
    look(7.4f, 60, .06f);
    int before = g.p.xp;
    assert(!(g.p.flags & (HEARD | PRINTS | BOSS)) && nearest(&g) == TRACK);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "Rowan came this way") && !strstr(g.msg, "keeper"));
    mark("chippedHoof");
    press(B);
    assert(g.p.xp == before + 10 && !rowansChain(&g.p) && strstr(questStory(&g, Q_RIDE), "How did"));
    assert(strstr(storyCard(&g.p, 0).question, "whose was the chain"));
    loadAgain();
    assert((g.p.flags & PRINTS) && !(g.p.flags & HEARD) && !rowansChain(&g.p));
    go(0, 27);
    go(0, 4);
    go(6, 0);
    use(SMITH);
    go(0, 4);
    go(0, 27);
    go(0, 33);
    go(2, 40);
    fight(ROAD_HOUND);
    bellNest();
    go(7, 56);
    go(4, 47);
    go(2, 40);
    go(0, 33);
    int earned = g.p.xp;
    assert(!(g.p.flags & HEARD) && rowansChain(&g.p) && nearest(&g) == TRACK);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "keeper's chain"));
    mark("twoCuts");
    press(B);
    loadAgain();
    assert(earned == g.p.xp && rowansChain(&g.p) && strstr(questStory(&g, Q_RIDE), "keeper's chain"));
    assert(strstr(storyCard(&g.p, 0).question, "bellkeeper"));
    int pin = g.pin, tracked = g.p.tracked;
    press(START);
    press(Y);
    press(RIGHT);
    StoryCard card = storyCard(&g.p, g.row);
    assert(g.page == RECAP && card.quest == Q_RIDE && strstr(card.question, "two cuts"));
    mark("hoovesInInk");
    press(A);
    assert(g.page == BOOK && g.bookTab == QUESTS && g.row == Q_RIDE && !g.hint);
    mark("hoovesJournal");
    press(B);
    assert(g.page == PLAY && g.pin == pin && g.p.tracked == tracked && g.p.xp == earned);
    go(0, 27);
    go(0, 12);
    for (int i = 0; i < 30; i++)
        cmd((Cmd){.hit = i ? 0 : UP, .held = UP});
    assert(g.p.riding == 1);
    printf("PASS three clues in two orders, still due at the bell, XP %d, coins %d, flags %x\n",
           g.p.xp, g.p.gold, g.p.flags);
}
void rideWalk(void) {
    tracksHome();
    init(&g);
    press(A);
    press(RIGHT);
    press(A);
    learnPostRoad();
    twoCuts();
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
