#include "pilot.h"

static void outlook(float x, float z, float pitch, const char *name) {
    look(x, z, pitch);
    mark(name);
    pauseSteps(45);
}

static void readAt(int i, const char *name) {
    assert(nearest(&g) == i);
    press(A);
    assert(g.page == TALK && g.dialog == i);
    mark(name);
    pauseSteps(112);
    press(B);
}

static void mapAt(const char *name) {
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_WORKS);
    press(A);
    assert(g.page == MAP);
    mark(name);
    press(B);
    press(B);
}

static void enterAt(int markId, const char *name, int area) {
    assert(nearbyPlace(&g) == markId);
    press(A);
    assert(g.page == WAYSIDE && g.inspected == markId);
    mark(name);
    pauseSteps(96);
    press(Y);
    assert(g.page == PLAY && g.p.area == area && valid(&g.p));
}

static void moveSkiff(int button, int dock) {
    press(button);
    pauseSteps(27);
    assert(g.page == LOCK_PILOT && g.p.skiff % POOLS == dock);
    Save s;
    assert(load(0, &s) == SLOT_READY && s.skiff == g.p.skiff && s.works == g.p.works);
}

static void reload(void) {
    int w = g.p.works, n = g.p.skiff, xp = g.p.xp;
    resumeTrip();
    assert(g.p.works == w && g.p.skiff == n && xp == g.p.xp);
    checkDirections(&g);
}

static void walk(float x, float z) {
    stroll(x, z, 0);
}
static void toBridge(void) {
    walk(0, -36);
    walk(8, -42);
    walk(21, -48);
    walk(23, -48);
    walk(54, -57);
    walk(80, -68);
    walk(91, -54);
    walk(94, -44);
    walk(98, -32);
    walk(108, -18);
    walk(128, -18);
}
void toSplitWheel(void) {
    walk(141, -18);
    walk(149, -18);
    walk(167, -5);
    walk(164, 12);
    walk(154, 24);
    walk(154, 36);
    walk(154, 46);
    walk(152, 46);
}
static void toFalls(void) {
    walk(155, 54);
    walk(145, 54);
    walk(168, 72);
    walk(183, 69);
    walk(184, 64);
    walk(186, 61);
    walk(185, 64);
    walk(192, 63);
    walk(193.6f, 61);
}

void walkToWheel(void) {
    toBridge();
    toSplitWheel();
}
void walkToVeil(void) {
    toFalls();
}

void millWalk(void) {
    init(&g);
    press(A);
    press(LEFT);
    press(A);
    walkToWheel();
    assert(!roadKnown(&g.p));
    restoreFarm();
    assert(g.p.xp==94 && !completed(&g.p,Q_VANISHED));
}

void restoreFarm(void) {
    int bridge=(g.p.placesRead & (1<<DRY_SPAN))?0:3;
    int farm=(g.p.placesRead & (1<<GOLDEN_MILL))?0:3;
    int herbs=g.p.herbs;
    outlook(146, 46, .064f, "hiddenWheel");
    enterAt(SPLIT_MILL, "hiddenSteps", PUMP_HALL);
    assert(g.p.tracked == Q_WORKS && journalCount(&g.p) == 17 && g.p.works == UNDER_MILL);
    assert(roadKnown(&g.p));
    pauseSteps(150);
    outlook(0, 0, -.132f, "pumpHall");
    mapAt("pumpPlan");
    go(0, -4.57f);
    readAt(HEART_PUMP, "twoCheeks");
    go(-6, -5);
    go(-6, 7);
    go(0, 11.4f);
    readAt(ROYAL_SEAL, "bothLocks");
    go(-6, 7);
    go(-10, 0);
    use(LOCK_DOOR);
    assert(g.p.area == PAPER_LOCK);
    pauseSteps(150);
    outlook(0, 4, .21f, "basins");
    use(HELM);
    assert(g.page == LOCK_PILOT);
    int frozen = g.p.clock;
    mark("launchBoat");
    press(A);
    assert(g.pilot.motion == NO_LIFT);
    moveSkiff(UP, 0);
    assert(g.pilot.motion == NO_GATE);
    moveSkiff(RIGHT, 1);
    moveSkiff(RIGHT, 1);
    assert(g.pilot.motion == UNEVEN);
    mark("badDepth");
    press(Y);
    mark("shipHint");
    moveSkiff(A, 1);
    moveSkiff(RIGHT, 2);
    moveSkiff(UP, 5);
    assert(g.p.clock == frozen);
    press(B);
    reload();
    use(HELM);
    moveSkiff(A, 5);
    moveSkiff(UP, DEN_POOL);
    assert(g.p.works & PURL_FREE);
    mark("otterLatch");
    pauseSteps(106);
    moveSkiff(LEFT, 7);
    moveSkiff(UP, 10);
    moveSkiff(A, 10);
    moveSkiff(RIGHT, POST_POOL);
    assert(g.p.works & POST_DELIVERED);
    mark("postSent");
    pauseSteps(81);
    press(A);
    go(0, -11.7f);
    go(8, -10);
    go(8, 2);
    readAt(PURL_DEN, "otterStory");
    go(8, 10);
    go(4, 10.8f);
    readAt(POST_STAMP, "nell");
    mapAt("paperMap");
    go(8, 10.6f);
    go(8, -11.8f);
    go(0, -11.8f);
    use(LOCK_BACK);
    go(-6, -6);
    go(0, -11.4f);
    use(MILL_UP);
    assert(g.p.area == FIELD);
    reload();
    walkToVeil();
    enterAt(FOUNTAIN_HEAD, "waterPass", RAIN_STAIR);
    outlook(0, -8, .334f, "stairHead");
    go(-5.4f, 8.04f);
    readAt(EAST_WHEEL, "stuck");
    assert(!(g.p.works & RAIN_RUNNING));
    go(-5, 10.1f);
    go(5, 10.1f);
    go(5.4f, -2);
    readAt(DRIFTWOOD, "oar");
    reload();
    go(7.65f, -2);
    go(7.65f, -10);
    go(-5.5f, -10);
    outlook(0, 10, -.122f, "dryStair");
    go(-5.4f, 4);
    use(EAST_WHEEL);
    assert(floodUnlocked(&g.p));
    go(-6, -6);
    outlook(0, 10, -.095f, "rainStair");
    mapAt("rainMap");
    go(-5.4f, -10.35f);
    go(0, -11.4f);
    use(STAIR_BACK);
    go(6, 7);
    go(0, 11.42f);
    use(ROYAL_SEAL);
    assert(g.p.area == FLOODGATE);
    pauseSteps(150);
    outlook(0, 3, .081f, "branchHouse");
    go(0, -1.43f);
    readAt(CHANNEL_FORK, "needKey");
    go(-6, 4.82f);
    readAt(SCHOOL_ROLL, "rollCall");
    reload();
    mapAt("branchPlan");
    go(-2.4f, 1);
    use(CHANNEL_FORK);
    press(DOWN);
    mark("chooseSchool");
    press(A);
    press(B);
    press(B);
    assert(g.page == PLAY && !completed(&g.p, Q_WORKS));
    use(CHANNEL_FORK);
    mark("chooseBeds");
    press(A);
    mark("waterWarning");
    press(A);
    assert(g.page == PLAY && completed(&g.p, Q_WORKS) && (g.p.works & GANNET_FLOW));
    pauseSteps(29);
    mark("firstWater");
    int xp = g.p.xp;
    use(CHANNEL_FORK);
    assert(g.p.xp == xp);
    reload();
    go(-4, -4);
    go(7, -4);
    go(9.5f, 0);
    use(SPAN_UP);
    assert(g.p.works & BRIDGE_STEPS);
    reload();
    enterAt(DRY_SPAN, "openedDoor", FLOODGATE);
    go(9.35f, 0);
    use(SPAN_UP);
    assert(g.p.xp == xp + 4 + bridge);
    walk(108, -18);
    walk(98, -32);
    walk(94, -44);
    walk(91, -54);
    walk(80, -68);
    outlook(80, -58, .188f, "newCrop");
    walk(80, -63.7f);
    enterAt(GOLDEN_MILL, "firstCrop", FIELD);
    assert(g.p.herbs == herbs+2 && (g.p.works & BED_PICKED));
    reload();
    enterAt(GOLDEN_MILL, "pickedBed", FIELD);
    assert(g.p.herbs == herbs+2 && g.p.xp == xp+4+bridge+farm && !(g.p.works & OSIER_FLOW));
    press(SELECT);
    mark("worksDone");
    press(B);
    reload();
}
