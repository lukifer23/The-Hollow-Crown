#include "pilot.h"
#include "room.h"

static void talkAt(int id, const char *word, const char *image) {
    assert(g.page == PLAY && nearest(&g) == id);
    press(A);
    assert(g.page == TALK && g.dialog == id && strstr(g.msg, word));
    pauseSteps(57);
    mark(image);
    press(A);
}
static void plan(const char *name) {
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_ORBITS);
    press(A);
    assert(g.page == MAP);
    mark(name);
    press(A);
}
static void openWheel(int id) {
    assert(nearest(&g) == id);
    press(A);
    assert(g.page == CLOCK_FACE && g.inspected == id);
}
static void slideLight(int id, int step) {
    openWheel(id);
    for (int i = 0; i < (step > 0 ? step : -step); i++)
        press(step > 0 ? RIGHT : LEFT);
    press(A);
    assert(g.page == PLAY);
}
static void descend(void) {
    go(450.41f, -34);
    use(HALL_DOOR);
    go(5.19f, 0);
    press(A);
    assert(g.page == TALK && skyPass(&g));
    mark("beneathTheSun");
    press(Y);
    assert(g.page == PLAY && g.p.area == ORRERY && g.p.tracked == Q_ORBITS);
    pauseSteps(160);
    mark("firstSky");
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_ORBITS);
    mark("orbitBook");
    press(Y);
    mark("orbitHint");
    press(B);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY);
    plan("skyPlan");
    go(-4.87f, -11.32f);
    talkAt(SKY_LOG, "sunrise", "pocketChart");
    go(-6.52f, -6.47f);
    look(0, 0, -.34f);
    mark("wingsClosed");
    go(-12.91f, -4);
    use(SKY_WEST);
    assert(g.p.area == TIDE_GLASS);
}
static void westHouse(void) {
    go(6.27f, -11.33f);
    look(-1, 3, .31f);
    mark("starCistern");
    talkAt(TIDE_TABLE, "shutter", "chartLines");
    go(0, -9.28f);
    unsigned before = g.p.skyworks;
    openWheel(TIDE_COLUMN);
    press(LEFT);
    mark("firstColumn");
    press(B);
    assert(before == g.p.skyworks && g.page == PLAY);
    slideLight(TIDE_COLUMN, -1);
    resumeTrip();
    assert(skyWheel(g.p.skyworks, SKY_COL) == 4 && goal(&g)->site == TIDE_ROW);
    go(-5, -7.11f);
    go(-6.57f, 1);
    openWheel(TIDE_ROW);
    press(UP);
    mark("crossedGlass");
    press(Y);
    mark("lightHint");
    press(A);
    assert(beamFire(g.p.skyworks) == FIRED_GLASS);
    plan("starPlan");
    go(5, -1.52f);
    pauseSteps(WELL_TICKS + 8);
    assert(g.p.skyworks & FIRED_GLASS);
    mark("firstWell");
    resumeTrip();
    go(-2.56f, 5.92f);
    press(R);
    assert(g.shade.set);
    go(-6.74f, 1);
    slideLight(TIDE_ROW, -2);
    go(0, -5.77f);
    slideLight(TIDE_COLUMN, 2);
    pauseSteps(WELL_TICKS + 6);
    assert((g.p.skyworks & BOTH_WEST) == BOTH_WEST);
    look(-2, 6, .21f);
    mark("shadedWater");
    // Follow the cat clasp's clue on a return visit.
    go(0, 12.71f);
    use(TIDE_HATCH);
    assert(g.p.area == POST_LOFT);
    go(-1.46f, -5.59f);
    look(0, 9, -.13f);
    mark("postRoom");
    go(-1.58f, 3.45f);
    go(-4, 3.48f);
    talkAt(LOFT_CRADLE, "middle", "shutSatchel");
    assert(!(g.p.skyworks & READ_CRADLE));
    go(-1.64f, 4);
    go(-1.42f, -5.96f);
    go(-9, -6);
    use(LOFT_LEFT);
    assert(g.p.area == TIDE_GLASS);
    go(-6.87f, 1);
    slideLight(TIDE_ROW, -2);
    go(0, -5.8f);
    slideLight(TIDE_COLUMN, 1);
    go(0, 1);
    pauseSteps(WELL_TICKS + 1);
    assert(g.p.skyworks & CATS_EYE);
    mark("catEye");
    go(0, 12.9f);
    use(TIDE_HATCH);
    go(-1.39f, -5.37f);
    go(-1.22f, 3.39f);
    go(-4, 3.27f);
    talkAt(LOFT_CRADLE, "mount", "herRider");
    assert(g.p.skyworks & READ_CRADLE);
    int xp = g.p.xp;
    use(LOFT_CRADLE);
    assert(g.p.xp == xp);
    go(-1.428f, 3.67f);
    go(0, 11.42f);
    use(LOFT_LADDER);
    assert(g.p.area == WATCH_MESS && (g.p.skyworks & POST_OPEN));
    resumeTrip();
    go(3.62f, 1.63f);
    press(A);
    assert(skyPass(&g));
    mark("hiddenLadder");
    press(Y);
    assert(g.p.area == POST_LOFT && goal(&g)->site == LOFT_RIGHT);
    plan("loftPlan");
    go(0, -6);
    go(9, -6);
    use(LOFT_RIGHT);
    assert(g.p.area == EMBER_RISE);
}
static void eastHouse(void) {
    pauseSteps(158);
    look(1, -10, .467f);
    mark("topOfTheRun");
    plan("windPlan");
    go(-6, -7.5f);
    press(R);
    assert(g.shade.set && strstr(g.msg, "bellows"));
    go(1.68f, -7.3f);
    look(6, -7.5f, .184f);
    mark("bellows");
    go(4.48f, -7.5f);
    use(RISE_SPARK);
    assert(g.vault.coal && (g.p.skyworks & FIRED_SMITH));
    look(4.55f, 10, -.221f);
    mark("mouthOfFire");
    plan("windward");
    go(5.83f, -.6f);
    assert(!g.vault.coal && g.vault.gust);
    mark("coalLost");
    go(4.56f, -7.54f);
    use(RISE_SPARK);
    assert(g.vault.coal);
    resumeTrip();
    assert(!g.vault.coal && !g.shade.set && (g.p.skyworks & FIRED_SMITH));
    use(RISE_SPARK);
    approach(RISE_WICK, 18, "firstBreeze");
    approach(RISE_WICK, 9, "secondBreeze");
    approach(RISE_WICK, 0, "atTheLamp");
    assert(g.vault.coal && g.target == RISE_WICK);
    go(5.94f, 10.12f);
    assert(g.vault.coal && surface(g.p.area, g.p.x, g.p.z) > 5.9f);
    use(RISE_WICK);
    assert(!g.vault.coal && (g.p.skyworks & SKY_FOUR) == SKY_FOUR);
    pauseSteps(154);
    go(1.18f, 9.74f);
    look(6, 11.8f, -.08f);
    mark("wickLit");
    go(-2, -10.88f);
    go(-11.71f, -10.91f);
    use(RISE_OUT);
    assert(g.p.area == ORRERY && goal(&g)->site == SKY_DIAL);
}
static void fiveFire(void) {
    go(4.42f, 3.41f);
    go(.46f, 10.78f);
    look(0, 0, .085f);
    mark("fiveFromAbove");
    openWheel(SKY_DIAL);
    mark("unturned");
    press(RIGHT);
    press(A);
    assert(g.vault.wrong && !(g.p.skyworks & FIRED_POST));
    mark("jammed");
    press(B);
    resumeTrip();
    openWheel(SKY_DIAL);
    assert(g.vault.hand == 1);
    press(RIGHT);
    press(DOWN);
    press(LEFT);
    press(Y);
    mark("astronomer");
    press(A);
    assert(g.page == TALK && (g.p.skyworks & SKY_FIVE) == SKY_FIVE);
    pauseSteps(100);
    mark("lastGuard");
    press(A);
    resumeTrip();
    assert((g.p.skyworks & SKY_FIVE) == SKY_FIVE && valid(&g.p));
    int xp = g.p.xp;
    use(SKY_DIAL);
    assert(g.p.xp == xp);
}
void orbitsWalk(void) {
    refusalWalk(false);
    assert(journalRow(&g.p, Q_ORBITS) >= 0 && !completed(&g.p, Q_ORBITS));
    descend();
    westHouse();
    eastHouse();
    fiveFire();
    press(START);
    press(Y);
    press(LEFT);
    assert(g.page == RECAP && storyCard(&g.p, g.row).plate == 16 &&
           storyCard(&g.p, g.row).quest == Q_ORBITS);
    mark("satchelPrint");
    press(LEFT);
    assert(storyCard(&g.p, g.row).plate == 15 && storyCard(&g.p, g.row).quest == Q_ORBITS);
    mark("skyPrint");
    press(A);
    assert(g.page == BOOK && g.row == Q_ORBITS);
    press(B);
    assert(!g.p.flags && !g.p.weapon && g.p.xp == 172);
    puts("PASS from the bell, five lights, saved shutter, shadow, lost coal, wind gaps, letter and "
         "hidden way out");
}

// The child with every old story finished can pick up where the
// 0.68.1 game stopped. No need to search the board, replay the hall
// or ride the entire Ox road. The cart and the stair both remember.
static void backFromHome(void) {
    assert(g.p.area == HOME && g.p.xp == 1543 && g.p.tracked == Q_CART &&
           g.p.carriage == CART_OPEN && g.p.chimes == CART_SONG && !g.p.skyworks &&
           samePages(finishedStories(&g.p), firstPages(Q_ORBITS)));
    press(SELECT);
    press(X);
    assert(g.page == BOOK && g.row == Q_ORBITS && questStep(&g, Q_ORBITS)->site == LEAVE);
    mark("goBackBelow");
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_ORBITS);
    resumeTrip();
    go(0, -3);
    use(LEAVE);
    press(SELECT);
    press(A);
    if (g.regionChart)
        press(X);
    int n = 0;
    do {
        press(DOWN);
        assert(++n <= nlandmarks && mapLandmark(&g.p, g.row) >= 0);
    } while (landmarks[mapLandmark(&g.p, g.row)].site != CART_LOW);
    press(A);
    seek(-4, NULL);
    use(CART_LOW);
    assert(g.page == CART_BOOK);
    press(X);
    assert(g.target == CART_HIGH && goal(&g)->site == HALL_DOOR);
    seek(HALL_DOOR, "backToWatch");
    use(HALL_DOOR);
    seek(SUN_DAIS, NULL);
    press(A);
    assert(skyPass(&g));
    press(Y);
    resumeTrip();
    assert(g.p.area == ORRERY && g.p.skyworks == SAW_ORRERY && g.p.xp == 1543 && g.p.gold == 146 &&
           valid(&g.p));
}
void beforeAstronomy(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    backFromHome();
    press(SELECT);
    press(Y);
    press(B);
    resumeTrip();
    assert(g.p.room.read == BEDTIME_BITS && placedAt(&g.p, BARLEY_BOX) == SILL_FIRST + 1 &&
           g.p.sail == SKY_BITS && g.p.watch == WATCH_RECORDS && g.p.skyworks == SAW_ORRERY);
    puts("PASS 0.68.1 musician, X to the new quest, free return, first stair and restart");
}

void alternateSky(void) {
    backFromHome();
    go(11.98f, -4);
    use(SKY_EAST);
    assert(g.p.area == EMBER_RISE);
    go(-6, 10.27f);
    use(RISE_WIND);
    assert(g.p.skyworks & STORED_WIND);
    resumeTrip();
    seek(RISE_SPARK, "quietBlast");
    use(RISE_SPARK);
    assert(g.vault.coal && !g.shade.set);
    seek(RISE_WICK, "coalByWeight");
    use(RISE_WICK);
    go(0, 14.42f);
    use(RISE_HATCH);
    assert(g.p.area == POST_LOFT);
    go(0, -6);
    go(-9, -6);
    use(LOFT_LEFT);
    assert(g.p.area == TIDE_GLASS);
    // No tide table, no shadow. River first, with only our own feet.
    go(-6.71f, 1);
    slideLight(TIDE_ROW, -1);
    go(0, -5.78f);
    slideLight(TIDE_COLUMN, 1);
    go(-2.5f, 6);
    pauseSteps(WELL_TICKS + 1);
    assert(beamFire(g.p.skyworks) == FIRED_RIVER && (g.p.skyworks & BOTH_WEST) == FIRED_RIVER);
    resumeTrip();
    seek(TIDE_COLUMN, NULL);
    slideLight(TIDE_COLUMN, -2);
    seek(TIDE_ROW, NULL);
    slideLight(TIDE_ROW, 2);
    seek(GLASS_STEP, NULL);
    go(5, -1.46f);
    pauseSteps(WELL_TICKS + 2);
    assert((g.p.skyworks & SKY_FOUR) == SKY_FOUR);
    seek(TIDE_OUT, NULL);
    use(TIDE_OUT);
    seek(SKY_LOG, NULL);
    use(SKY_LOG);
    seek(SKY_DIAL, NULL);
    openWheel(SKY_DIAL);
    press(RIGHT);
    press(RIGHT);
    press(UP);
    press(LEFT);
    press(A);
    assert(g.page == TALK && completed(&g.p, Q_ORBITS) && !(g.p.skyworks & READ_CRADLE));
    press(B);
    assert(g.p.xp == 1643 && g.p.gold == 146 && valid(&g.p));
}
