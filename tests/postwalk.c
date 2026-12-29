#include "charge.h"
#include "roadtime.h"

static void approachTurn(int id, int mode) {
    strollTo(id);
    assert(nearest(&g) == id);
    press(A);
    assert(g.page == HAUL_PAGE && g.haul.mode == mode);
}
static void inspectEnd(int id, const char *view) {
    strollTo(id);
    pauseSteps(48);
    if (view)
        mark(view);
    use(id);
    assert(g.page == PLAY);
}

static void askKeeper(bool east, bool old) {
    assert(g.page == PLAY && g.p.area == FIELD && turnOpen(&g.p) && !g.p.turn);
    int post = east ? TURN_RIVERSIDE : TURN_WAYSIDE;
    int clue = east ? TURN_BELL : TURN_GOOSE;
    if (east) {
        strollTo(EAST_ROAD);
        use(EAST_ROAD);
        assert(g.p.area == BELLWATER);
    }
    strollTo(post);
    look(sites[post].x, sites[post].z, .02f);
    if (!old)
        pauseSteps(153);
    mark(east ? "postByWater" : "postBySupper");
    press(A);
    assert(g.page == HAUL_PAGE && g.haul.mode == TURN_ENTRY);
    if (!east) {
        mark("mapInACoat");
        press(X);
        assert(g.p.tracked == Q_TURN && goal(&g)->site == post);
        resumeTrip();
        use(post);
    }
    press(A);
    assert(g.page == PLAY && g.p.area == HARES_TURN && !inDanger(&g.p));
    pauseSteps(18);
    mark(east ? "eastApproach" : "westApproach");
    inspectEnd(clue, east ? "theClapper" : "thePointer");
    assert(!turnSurveyed(g.p.turn) && (g.p.turn & READ_ENDS) == (east ? TRIED_EAST : TRIED_WEST));
    if (!old) {
        press(SELECT);
        press(A);
        assert(g.page == MAP);
        mark(east ? "eastPlan" : "westPlan");
        press(B);
        press(B);
        assert(g.page == PLAY);
        inspectEnd(east ? TURN_HOME : TURN_FALLS, NULL);
        assert(g.p.area == HARES_TURN);
    }
    approachTurn(TURN_TABLE, TURN_HELP);
    if (east)
        press(DOWN);
    mark(east ? "coachDriver" : "postOnFoot");
    press(A);
    assert(g.page == PLAY && (g.p.turn & TURN_WITNESS) == (east ? WITH_CORIN : WITH_OLWEN));
    resumeTrip();
}
static void signRoad(bool walk, bool old) {
    int xp = g.p.xp;
    int first = walk ? TURN_GOOSE : TURN_BELL, second = walk ? TURN_BELL : TURN_GOOSE;
    inspectEnd(first, walk ? "gooseLine" : "clapperLine");
    assert((g.p.turn & PAIR_PRINT) == (walk ? GOOSE_PRINT : POST_BELL_PRINT));
    resumeTrip();
    assert(g.page == PLAY && !completed(&g.p, Q_TURN));
    inspectEnd(second, walk ? "lastBellPrint" : "lastGoosePrint");
    assert(turnSigned(g.p.turn) && (g.p.turn & READ_ENDS) == READ_ENDS);
    approachTurn(TURN_TABLE, TURN_OFFER);
    if (walk)
        press(DOWN);
    mark(walk ? "twoWaysHome" : "fastEnough");
    press(A);
    assert(g.haul.mode == TURN_SEAL);
    press(B);
    assert(g.haul.mode == TURN_OFFER && !completed(&g.p, Q_TURN));
    press(A);
    mark(walk ? "readTheTerms" : "coachTerms");
    press(A);
    assert(g.haul.mode == TURN_OPEN && g.haul.score && g.p.xp == xp + 80 && completed(&g.p, Q_TURN));
    mark(walk ? "olwensDoor" : "corinsLetter");
    press(A);
    resumeTrip();
    assert(g.p.area == HARES_TURN && (g.p.turn & PUBLIC_WAY) == (walk ? DRY_WALK : MAIL_COACH));
    go(0, -9.8f);
    look(0, 2, .09f);
    pauseSteps(75);
    mark(walk ? "coveredWay" : "newRoad");
    approachTurn(TURN_BARROW, TURN_FOOD);
    mark(walk ? "supplied" : "glassPrice");
    int gold = g.p.gold;
    if (old)
        press(B);
    else {
        assert(!gold);
        press(A);
        assert(g.page == PLAY && !g.p.gold && g.p.xp == xp + 80);
    }
    approachTurn(TURN_TABLE, TURN_OPEN);
    assert(!g.haul.score && !g.haul.xp && g.p.xp == xp + 80);
    press(B);
    if (!old) {
        press(SELECT);
        press(A);
        assert(g.page == MAP);
        mark(walk ? "westOpened" : "eastOpened");
        press(B);
        press(B);
    }
    if (!old && walk) {
        go(0, -4.6f);
        look(0, -12, .08f);
        for (int i = 0; i < MAIL_CYCLE && (!g.traffic.here || fabsf(g.traffic.x - 2.4f) > .05f); ++i)
            pauseSteps(1);
        assert(g.traffic.here && fabsf(g.traffic.x - 2.4f) < .06f);
        mark("postOnTheMove");
        pauseSteps(34);
        mark("aLetterAhead");
    }
    strollTo(walk ? TURN_FALLS : TURN_HOME);
    use(walk ? TURN_FALLS : TURN_HOME);
    assert(g.p.area == (walk ? BELLWATER : FIELD));
    if (!walk) {
        assert(nearest(&g) == TURN_WAYSIDE);
        use(TURN_WAYSIDE);
        press(DOWN);
        mark("rideWithPost");
        press(A);
        assert(g.p.area == BELLWATER && !roadNight(localMinute(&g.p)) && nearest(&g) == TURN_RIVERSIDE);
        use(TURN_RIVERSIDE);
        press(DOWN);
        mark("corinByDay");
        press(A);
        assert(g.p.area == FIELD && nearest(&g) == TURN_WAYSIDE);
        use(TURN_WAYSIDE);
        press(A);
        assert(g.p.area == HARES_TURN);
        go(-12.8f, -7.5f);
        look(2, -5.5f, .08f);
        pauseSteps(137);
        mark("windowDelivery");
        go(0, -4.6f);
        look(0, -12, .08f);
        for (int i = 0; i < MAIL_CYCLE && (!g.traffic.here || fabsf(g.traffic.x - 2.2f) > .05f); ++i)
            pauseSteps(1);
        assert(g.traffic.here && fabsf(g.traffic.x - 2.2f) < .06f);
        mark("glassOnWheels");
        pauseSteps(22);
        mark("turningSpokes");
        strollTo(TURN_HOME);
        use(TURN_HOME);
    } else {
        assert(nearest(&g) == TURN_RIVERSIDE);
        use(TURN_RIVERSIDE);
        mark("weatherproof");
        if (old) {
            press(A);
            assert(g.p.area == HARES_TURN);
            strollTo(TURN_HOME);
            use(TURN_HOME);
            assert(g.p.area == FIELD && nearest(&g) == TURN_WAYSIDE);
        } else
            press(B);
    }
    resumeTrip();
    assert(g.p.xp == xp + 80 && g.p.gold == gold && completed(&g.p, Q_TURN) && valid(&g.p));
}

// Start with neither a weapon nor directions. The view gives the
// clue. Y is limited to the next move, even after a wrong turn.
void surveyWalk(bool old) {
    int xp = g.p.xp;
    askKeeper(false, old);
    if (!old) {
        assert(!g.p.weapon);
        approachTurn(TURN_CHALLENGE, TURN_FIGHT);
        mark("leaveThemAsleep");
        press(A);
        assert(g.page == PLAY && !(g.p.turn & WOUND_HARES) && !hostile(&g, SWIFT_FOE));
    }
    assert(goal(&g)->site == TURN_GLASS);
    approachTurn(TURN_GLASS, TURN_DISKS);
    mark("theSkyToday");
    press(A);
    assert(g.haul.score == 1);
    press(Y);
    assert(g.haul.score == 2 && !g.haul.row);
    mark("turnItLeft");
    press(LEFT);
    press(DOWN);
    press(DOWN);
    press(RIGHT);
    press(Y);
    assert(g.haul.score == 4);
    mark("trueToSky");
    press(A);
    assert(g.page == PLAY && (g.p.turn & SET_GLASS) && !(g.p.turn & WOUND_HARES));
    assert(!hostile(&g, SWIFT_FOE) && !hostile(&g, SURE_FOE));
    resumeTrip();
    signRoad(true, old);
    assert(g.p.tracked == Q_TURN && g.p.xp == xp + 80);
}

// Use the same light after the first switch. It must catch a different
// hare. The ordinary sword can handle both with neither spells nor tools.
static void keepLight(void) {
    go(LANTERN_X, LANTERN_Z);
    look(-LANTERN_X, POST_HILL, .09f);
    bool held = false, across = false, changed = false, spring = false, hit = false;
    for (int i = 0; i < 4300 && !(g.p.turn & STOPPED_HARES); ++i) {
        const HareWatch *t = &g.hares;
        assert(g.page == PLAY && inDanger(&g.p) && g.p.hp > 0);
        const Enemy *e = g.enemy + t->runner;
        bool open = hareVulnerable(&g, t->runner);
        Cmd c = {.held = open ? X : L};
        float yaw = atan2f(e->x - g.p.x, e->z - g.p.z);
        c.turn = clamp(remainderf(yaw - g.p.yaw, 2 * PI) * 4, -1, 1);
        if (t->phase == HARE_CROSS && !across && t->left == 56) {
            markHeld("changingPlaces", c);
            across = true;
        }
        if (!held && t->anchor == SURE_FOE) {
            held = true;
            markHeld("heldByLight", c);
        }
        if (across && t->anchor == SWIFT_FOE)
            changed = true;
        if (e->wind && e->wind < 30 && !spring) {
            markHeld("hareSpring", c);
            spring = true;
        }
        if (open && !hit) {
            markHeld("oneChance", c);
            hit = true;
        }
        cmd(c);
    }
    assert(held && changed && across && hit && spring && (g.p.turn & STOPPED_HARES));
    mark("brassAtRest");
}

void haresWalk(void) {
    int xp = g.p.xp;
    assert(g.p.weapon == SWORD);
    askKeeper(true, false);
    assert(g.p.tracked == Q_BELL && goal(&g)->site == TURN_FALLS);
    approachTurn(TURN_CHALLENGE, TURN_FIGHT);
    press(B);
    assert(!hostile(&g, SURE_FOE) && !(g.p.turn & WOUND_HARES));
    use(TURN_CHALLENGE);
    mark("twoRunners");
    press(A);
    assert(g.page == PLAY && hostile(&g, SWIFT_FOE) && hostile(&g, SURE_FOE));
    go(1.6f, -1);
    go(1.6f, 2);
    assert(g.hares.engaged);
    go(1.6f, -1);
    assert(!g.hares.engaged && !inDanger(&g.p));
    keepLight();
    assert(!(g.p.turn & SET_GLASS) && !inDanger(&g.p) && g.p.xp == xp + 30);
    go(0, -1);
    go(0, TURN_ROAD_Z);
    signRoad(false, false);
    assert(g.p.tracked == Q_BELL && g.p.xp == xp + 110);
}
