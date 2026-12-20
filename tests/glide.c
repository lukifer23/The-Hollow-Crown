#include "pilot.h"

static void quiet(int n) {
    while (n--)
        cmd((Cmd){0});
}

static void overRoad(bool first) {
    go(-22, 14);
    go(-20, 21);
    go(-22, 29);
    go(-24, 38);
    look(-20, 15, .26f);
    quiet(48);
    Cmd c = {.z = 1, .held = Y, .hit = Y};
    float peak = 0, z = g.p.z;
    int air = 0;
    do {
        c.x = air > 70 ? .311f : air > 40 ? -.362f : 0;
        cmd(c);
        c.hit = 0;
        if (air == 1)
            markHeld(first ? "nearUp" : "push", c);
        if (air == 21)
            markHeld(first ? "nearOpen" : "fold", c);
        if (air == 34)
            markHeld(first ? "branches" : "sail", c);
        if (air == 58)
            markHeld(first ? "nearBank" : "bank", c);
        if (air == 86)
            markHeld(first ? "nearFree" : "free", c);
        if (air == 118)
            markHeld(first ? "nearLane" : "lane", c);
        if (first && g.gait.over && air > 120) {
            Point landing = g.gait.lastGround;
            assert(g.gait.gliding && dist(g.p.x + 24, g.p.z - 15) < .82f);
            markHeld("overWick", c);
            press(START);
            press(UP);
            press(A);
            assert(g.page == TITLE);
            press(A);
            assert(g.page == PLAY && !g.y && !g.gait.over && !g.gait.gliding && valid(&g.p));
            assert(dist(g.p.x - landing.x, g.p.z - landing.z) < .001);
            mark("clear");
            return;
        }
        peak = fmaxf(peak, g.y);
        ++air;
        Save safe = safeProfile(&g);
        assert(air < 540 && valid(&safe));
    } while (g.y > 0);
    if (!first)
        mark("stoop");
    assert(!first && g.p.petals == 1);
    assert(air > 100 && peak > 1.45f && z - g.p.z > 11 && !g.gait.gliding);
    quiet(23);
}

static void liftOff(int i, const char *before, const char *after) {
    const WindFlower *flower = windFlowers + i;
    go(flower->bud.x, flower->bud.z);
    quiet(18);
    assert(onLily(&g.p) == flower);
    press(UP);
    quiet(27);
    assert(g.opt.assist);
    if (before)
        mark(before);
    Cmd c = {.z = 1, .hit = Y, .held = Y};
    for (int n = 0; n < 91; n++) {
        cmd(c);
        c.hit = 0;
        if (n == 45)
            markHeld(after, c);
    }
    assert(g.gait.gliding && (g.p.petals & flower->bit));
    quiet(85);
    assert(!g.gait.gliding && !g.y && valid(&g.p));
}

static void post(void) {
    go(-24, 38);
    go(-27.72f, 42.57f);
    look(-29,44,.21f);
    quiet(14);
    assert(nearest(&g) == FOX_PERCH);
    press(A);
    assert(g.page == FOX_REPLY);
}

void glideWalk(void) {
    forestWalk();
    overRoad(false);
    viewSwitch();
    overRoad(true);
    viewSwitch();
    go(-22, 14);
    go(-12, 12);
    go(0, 15);
    go(-3, 21);
    go(-2, 27);
    go(3, 34);
    liftOff(1, "treeLily", "pink");
    assert(g.p.petals == 3);
    go(3, 34);
    go(12, 30);
    liftOff(2, "wellLily", "blue");
    assert(g.p.petals == 7 && !g.p.skyInk);
    mark("three");
    go(24, 31);
    go(12, 30);
    go(3, 34);
    go(-12, 36);
    post();
    mark("postcard");
    quiet(85);
    press(RIGHT);
    mark("other");
    quiet(75);
    press(B);
    assert(!g.p.skyInk && g.p.xp == 80);
    press(A);
    press(A);
    assert(g.page == TALK && g.p.skyInk == 1 && g.p.xp == 105);
    assert(g.storyTimer && g.lastStory == Q_PETALS);
    mark("reply");
    quiet(100);
    press(A);
    quiet(34);
    assert(g.storyTimer && g.lastStory==Q_PETALS);
    mark("foxStitch");
    liftOff(0, NULL, "rose");
    post();
    press(RIGHT);
    press(A);
    assert(g.page == TALK && g.p.skyInk == 1 && wingInk(&g.p) == 2 && g.p.xp == 105);
    assert(strstr(g.msg, foxAnswer(1)) && strstr(g.msg, "Green wings"));
    mark("reply2");
    quiet(50);
    press(A);
    liftOff(0, NULL, "green");
    press(START);
    press(UP);
    press(A);
    press(A);
    assert(g.page == PLAY && g.p.secondFire && valid(&g.p) && !g.y && !g.gait.gliding);
    assert(g.p.petals == 7 && g.p.skyInk == 1 && wingInk(&g.p) == 2 && g.p.xp == 105);
    mark("settled");

    // The fox keeps the rose mountains. The traveler's mantle can change
    // at home or on the road, with neither a new letter nor a second payout.
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    press(Y);
    assert(g.page == KEEPSAKES && g.row == LEAF_SEAL);
    press(RIGHT);
    assert(g.row == FOX_SEAL && !strcmp(keepsakeStory(&g), foxAnswer(1)));
    mark("roseLetter");
    int clock = g.p.clock;
    press(Y);
    assert(g.p.skyInk == 1 && wingInk(&g.p) == 1 && g.p.xp == 105);
    mark("roseThread");
    press(Y);
    assert(g.p.clock == clock && !g.pin && g.p.tracked == Q_PETALS);
    assert(wingInk(&g.p) == 2 && !strcmp(keepsakeStory(&g), foxAnswer(1)));
    press(B);
    press(B);
    assert(g.page == PLAY);
    Point to;
    assert(completed(&g.p, Q_PETALS) && g.p.tracked == Q_PETALS);
    assert(goal(&g)->site == -1 && !waypoint(&g, &to));
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_PETALS);
    mark("foxComplete");
    press(X);
    assert(g.page == BOOK && g.row == Q_BELL && !completed(&g.p, g.row));
    mark("nextJourney");
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_BELL && waypoint(&g, &to));
    assert(goal(&g)->site == MOSS_ARCH);
    resumeTrip();
    assert(g.p.tracked == Q_BELL && g.p.skyInk == 1 && wingInk(&g.p) == 2 && g.p.xp == 105);
    mark("wayHome");
}

// Compare the same initial leap on flat grass. Only the held button
// should extend flight. A second press with Updraft still buys one leap.
static int hangTime(Save p, bool hold, bool assisted) {
    Game t = {0};
    resume(&t, p);
    int ticks = 0;
    do {
        bool hit = !ticks || (assisted && ticks == 28);
        travel(&t, (Cmd){.hit = hit ? Y : 0, .held = (hit || (hold && ticks != 27)) ? Y : 0});
        if (ticks == 28 && assisted)
            assert(t.gait.secondJump && !t.gait.gliding && t.vy > 5);
        assert(++ticks < 200);
    } while (t.y > 0);
    assert(!t.gait.secondJump && !t.gait.gliding && !t.vy);
    return ticks;
}
void glideChecks(void) {
    Game t = {0};
    Save p = {.z = -27, .hp = 100};
    int hop = hangTime(p, true, false);
    p.secondFire = p.wick = 1;
    p.windows = EVERY_DOOR;
    int sail = hangTime(p, true, false);
    assert(valid(&p) && hangTime(p, false, false) == hop && sail > hop + 15);
    p.sunMark = UPDRAFT;
    p.exploration = 10;
    assert(valid(&p) && hangTime(p, true, true) > sail + 40);
    p.riding = 1;
    assert(hangTime(p, true, false) == hop);
    p.riding = 0;
    unsigned fold[] = {L, B, X, SHOT, R};
    for (int j = 0; j < COUNT(fold); j++) {
        resume(&t, p);
        for (int i = 0; i < 29; i++)
            travel(&t, (Cmd){.held = Y, .hit = i ? 0 : Y});
        assert(t.gait.gliding && t.gait.spread > .92f);
        travel(&t, (Cmd){.held = Y | fold[j], .hit = fold[j]});
        assert(!t.gait.gliding && t.gait.folded && (fold[j] != B || t.vy <= -5.6f));
        travel(&t, (Cmd){.held = Y});
        assert(!t.gait.gliding);
    }
    p.area = BLACKROOT;
    p.x = -24;
    p.z = 16;
    resume(&t, p);
    t.gait.gliding = true;
    t.y = 3.1f;
    moveTraveler(&t, 0, -1);
    assert(t.gait.over && !valid(&t.p));
    Save safe = safeProfile(&t);
    assert(valid(&safe) && safe.z == 16);
    for (int i = 0; i < 60 && t.y; i++)
        travel(&t, (Cmd){0});
    assert(!t.gait.over && !t.gait.gliding && !t.y && !t.gait.speed && valid(&t.p) && t.p.z == 16);
    t.p.windows = t.p.secondFire = 0;
    assert(questStep(&t, Q_PETALS)->site == OLD_TREE);
    t.p.windows = EVERY_DOOR;
    assert(questStep(&t, Q_PETALS)->site == WICK);
    t.p.secondFire = 1;
    assert(questStep(&t, Q_PETALS)->site == PETAL_TARGET);
    t.p.riding = 1;
    assert(strstr(hintFor(&t, Q_PETALS), "press B") &&
           strstr(questStep(&t, Q_PETALS)->goal, "Dismount"));
    t.p.riding = 0;
    // Approach all targets from outside the intended course, in reverse.
    t.gait.gliding = true;
    for (int i = PETALS - 1; i >= 0; i--) {
        const WindFlower *f = windFlowers + i;
        t.p.x = f->petal.x;
        t.p.z = f->petal.z;
        t.y = petalHeight(f) - surface(BLACKROOT, t.p.x, t.p.z) - 1.246f;
        int before = t.p.exploration;
        liftPetal(&t);
        liftPetal(&t);
        assert((t.p.petals & f->bit) && t.p.exploration == before + 2);
    }
    assert(t.p.petals == SUN_FLOWER && valid(&t.p));
    // An older bank can already have the reward with this chapter selected.
    // A trip through another arch must never lead back to a completed task.
    t.p.skyInk = 1;
    t.p.tracked = Q_PETALS;
    t.y = 0;
    for (int area = 0; area < AREAS; area++) {
        if (!outside(area))
            continue;
        t.p.area = area;
        Point point;
        assert(completed(&t.p, Q_PETALS));
        assert(goal(&t)->site == -1 && !waypoint(&t, &point));
        assert(nextQuest(&t.p, Q_PETALS) == Q_BELL);
    }
    puts("PASS hold, Updraft, riding, guard, drop, clear landing and out-of-order letters");
}
