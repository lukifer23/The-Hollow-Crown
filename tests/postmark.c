#include "pilot.h"

// No world coordinates. Read the same needle shown during play and steer
// the two sticks. Stop at the first action prompt, including a lily's rim.
static void seek(int expected, const char *frame) {
    assert(g.page == PLAY && g.opt.guide);
    for (int n = 0; n < 4400; n += 2) {
        assert(goal(&g)->site == expected);
        if ((expected >= 0 && g.target == expected) ||
            (expected == PETAL_TARGET && onLily(&g.p) == nextLily(&g.p))) {
            if (frame)
                mark(frame);
            return;
        }
        Point t;
        float d;
        assert(guideTurn(&g, &t, &d) && g.guide.found && isfinite(d));
        for (int k = 0; k < 2; k++) {
            float x = t.x - g.p.x, z = t.z - g.p.z;
            float angle = atan2f(x, z);
            float turn = clamp(remainderf(angle - g.p.yaw, 2 * PI) * 3, -.67f, .67f);
            float dir = angle - g.p.yaw - turn * (.016f + .006f * g.opt.speed);
            cmd((Cmd){.turn = turn, .x = sinf(dir), .z = cosf(dir)});
            assert(g.page == PLAY && g.p.hp > 0);
        }
    }
    fprintf(stderr, "Lost the trail to %d at %.2f %.2f\n", expected, g.p.x, g.p.z);
    assert(0);
}
static void followMap(const char *name) {
    int id = g.p.tracked;
    press(SELECT);
    press(A);
    assert(g.page == MAP && g.p.tracked == id);
    mark(name);
    pauseSteps(47);
    press(A);
}

void postmarkWalk(void) {
    init(&g);
    press(A);
    press(A);
    press(SELECT);
    press(UP);
    assert(g.row == Q_PETALS);
    press(X);
    seek(EAST_ROAD, "firstArch");
    use(EAST_ROAD);
    followMap("eastLine");
    seek(FOREST_ROAD, "secondArch");
    use(FOREST_ROAD);
    assert(g.p.tracked == Q_PETALS);
    seek(WICK, "wickPost");
    use(WICK);
    followMap("findTree");
    seek(OLD_TREE, "atTree");
    press(A);
    for (int i = 0; i < 4; i++) {
        rideBranch(i, false, false);
        pauseSteps(46);
        press(i == 3 ? B : A);
    }
    resumeTrip();
    assert(g.p.tracked == Q_PETALS && !g.p.secondFire);
    followMap("fourFires");
    seek(WICK, "returnLights");
    use(WICK);
    assert(g.page == ROOT_RUN && g.leaf.state == MAP_OF_MARCH);
    pauseSteps(72);
    press(A);
    assert(g.p.secondFire && g.p.xp == 80 && completed(&g.p, Q_ROOTS) &&
           !completed(&g.p, Q_PETALS));
    for (int n = 0; n < PETALS; n++) {
        followMap((const char *[]){"firstBud", "secondBud", "thirdBud"}[n]);
        seek(PETAL_TARGET, NULL);
        const WindFlower *f = onLily(&g.p);
        assert(f && !(g.p.petals & f->bit));
        press(UP);
        pauseSteps(25);
        assert(fabsf(remainderf(g.face-g.p.yaw,2*PI)) < .01f);
        mark((const char *[]){"holdY", "launchTwo", "launchThree"}[n]);
        for (int k = 0; k < 108; k++) {
            Cmd c = {.z = 1, .held = Y, .hit = k ? 0 : Y};
            cmd(c);
            if (k == 54)
                markHeld((const char *[]){"oneFlower", "twoFlowers", "threeFlowers"}[n], c);
        }
        pauseSteps(96);
        if (!(g.p.petals & f->bit))
            fprintf(stderr, "Missed %s from the rim. Landed at %.2f %.2f, mask %d\n", f->name,
                    g.p.x, g.p.z, g.p.petals);
        assert((g.p.petals & f->bit) && !g.y);
        resumeTrip();
    }
    followMap("lastLetter");
    seek(FOX_PERCH, "foundBox");
    press(A);
    assert(g.page == FOX_REPLY);
    press(RIGHT);
    press(A);
    assert(g.page == TALK && g.p.skyInk == 2 && g.p.xp == 105 && g.p.gold == 34);
    mark("mailHome");
    pauseSteps(105);
    press(B);
    resumeTrip();
    assert(completed(&g.p, Q_PETALS));
    press(SELECT);
    mark("letterDone");
    press(X);
    assert(g.page == BOOK && g.row == Q_BELL);
    press(X);
    seek(MOSS_ARCH, "westGate");
    use(MOSS_ARCH);
    seek(FALLS_BACK, "backAcross");
    use(FALLS_BACK);
    seek(KEEPER, "byTheBell");
    resumeTrip();
    assert(g.p.skyInk == 2 && g.p.xp == 105 && goal(&g)->site == KEEPER && nearest(&g) == KEEPER);
}
