#include "pilot.h"

static void watchFlight(int n, const char *shot) {
    while (g.page == SKY_LIFT && g.wind.tick < n) {
        cmd((Cmd){0});
        Save p = safeProfile(&g);
        assert(g.page == SKY_LIFT && valid(&p) && !solid(FIELD, p.x, p.z, .32f));
    }
    assert(g.page == SKY_LIFT && validWind(&g.p));
    mark(shot);
}

static void savedLeg(const char *shot, int voyage) {
    assert(g.page == SKY_LIFT && g.wind.voyage == voyage);
    int last = voyage == SKY_RESCUE ? RESCUE_TICKS : CROSS_TICKS;
    Point launch = g.wind.origin;
    while (g.page == SKY_LIFT) {
        Save p = safeProfile(&g);
        assert(p.x == launch.x && p.z == launch.z && p.sail == g.p.sail && valid(&p));
        if (g.wind.tick == last - 80)
            mark(shot);
        cmd((Cmd){0});
    }
    assert(g.page == PLAY && !g.y && !g.wind.voyage && valid(&g.p));
}

static void takeSlack(void) {
    seek(ROPE_DRUM, NULL);
    use(ROPE_DRUM);
    assert(g.page == WIND_TALE && g.p.sail == (HEARD_KID | FOUND_REEL));
    press(A);
    assert(g.page == PLAY && goal(&g)->site == GILT_KID && g.wind.carry);
}
static void callRowan(void) {
    cmd((Cmd){.hit = UP, .held = UP});
    for (int j = 0; j < 32; ++j)
        cmd((Cmd){.held = UP});
    assert(g.p.riding == 1);
}
static void crossLoop(bool mounted) {
    assert(g.wind.carry);
    bool held = false;
    for (int i = 0; i < 990 && g.target != GILT_KID; i++) {
        float dx = sites[GILT_KID].x - g.p.x, dz = sites[GILT_KID].z - g.p.z;
        float a = atan2f(dx, dz) - g.p.yaw;
        int time = g.wind.race;
        bool brace = !mounted && time >= VEER_TICKS - 31 && time <= VEER_TICKS + 12;
        if (!mounted && !held && time == VEER_TICKS - 69)
            mark("dropWind");
        if (!mounted && !held && time == VEER_TICKS - 36)
            mark("duck");
        Cmd steer = {.x = sinf(a), .z = cosf(a), .held = mounted ? SPRINT : brace ? L : 0};
        cmd(steer);
        if (!held && g.wind.pulse) {
            held = true;
            markHeld("holdFast", steer);
        }
        assert(g.page == PLAY && g.wind.carry &&
               !solid(FIELD, g.p.x, g.p.z, mounted ? .49f : .32f));
    }
    assert(g.target == GILT_KID && (mounted ? !held : held));
    mark("looseLine");
    use(GILT_KID);
    assert(g.wind.voyage == SKY_RESCUE && (g.p.sail & CUT_LOOSE));
}
static void perchMap(void) {
    press(SELECT);
    press(A);
    assert(g.page == MAP);
    if (g.regionChart) {
        mark("twoPerches");
        press(X);
    }
    press(UP);
    assert(landmarks[mapLandmark(&g.p, g.row)].site == HIGH_CALL);
    mark("perchMap");
    press(UP);
    assert(landmarks[mapLandmark(&g.p, g.row)].site == LOW_CALL);
    press(A);
    assert(g.page == PLAY && g.pin && goal(&g)->site == -4);
    approach(-4, 3.36f, "callAgain");
    go(301, -66);
}
void rideFromHome(void) {
    assert(g.p.area == HOME);
    go(0, -1);
    go(0, -3);
    use(LEAVE);
    go(9, -16);
    go(0, -16);
    go(0, -27);
    callRowan();
}

void shepherdWalk(bool returning) {
    if (returning) {
        rideFromHome();
    } else {
        init(&g);
        pauseSteps(42);
        press(A);
        press(RIGHT);
        press(A);
        assert(g.opt.mode && !sailKnown(&g.p) && !g.p.flags);
    }
    followLane("oat_road", 1, 8);
    followLane("charcoal", 1, 1);
    followLane("ox_cart", 1, 6);
    if (returning) {
        stroll(285, -79, 0);
        use(ROPE_DRUM);
        assert(g.page == WIND_TALE && g.p.sail == FOUND_REEL);
        mark("reelFirst");
        press(Y);
    } else {
        followLane("ox_cart", 7, 9);
        stroll(332, -107.5f, 0);
        assert(nearbyPlace(&g) == FIRST_HIDE);
        press(A);
        assert(g.page == WAYSIDE && !g.p.sail && sailKnown(&g.p) && !g.p.tracked);
        mark("firstMolt");
        pauseSteps(92);
        press(Y);
        resumeTrip();
    }
    assert(g.page == PLAY && g.p.tracked == Q_WINGS && goal(&g)->site == GILT_KID);
    approach(GILT_KID, 7, "littleVoice");
    seek(GILT_KID, NULL);
    use(GILT_KID);
    assert(g.page == WIND_TALE && (g.p.sail & HEARD_KID));
    mark("kid");
    pauseSteps(108);
    press(B);
    resumeTrip();
    assert(goal(&g)->site == ROPE_DRUM);
    seek(ROPE_DRUM, "lostKite");
    if (!returning) {
        use(ROPE_DRUM);
        mark("goldDrum");
        pauseSteps(85);
        press(B);
        assert(g.page == PLAY && !g.wind.carry);
        takeSlack();
        resumeTrip();
        assert(!g.wind.carry && goal(&g)->site == ROPE_DRUM);
        takeSlack();
        pauseSteps(183);
        mark("cue");
        pauseSteps(61);
        assert(!g.wind.carry && g.wind.missed == 1 && g.p.hp == 100);
        mark("slip");
        pauseSteps(120);
    } else
        pauseSteps(193);
    takeSlack();
    crossLoop(returning);
    if (!returning) {
        watchFlight(71, "gather");
        watchFlight(120, "clamber");
        watchFlight(175, "rescue");
        watchFlight(255, "aboveKid");
        savedLeg("touchDown", SKY_RESCUE);
    } else {
        press(B);
        assert(g.p.riding);
        press(B);
    }
    resumeTrip();
    assert(!completed(&g.p, Q_WINGS) && goal(&g)->site == LOW_CALL &&
           liveSite(&g, GILT_KID).area < 0);
    seek(LOW_CALL, "thePerch");
    int xp = g.p.xp;
    use(LOW_CALL);
    mark("herdSong");
    assert(g.page == WIND_TALE && completed(&g.p, Q_WINGS) && g.p.xp == xp + 40 && g.wind.first &&
           g.p.sail == SKY_BITS);
    pauseSteps(120);
    press(B);
    resumeTrip();
    use(LOW_CALL);
    assert(!g.wind.first && g.page == WIND_TALE && g.p.xp == xp + 40);
    mark("again");
    press(A);
    if (returning) {
        press(B);
        assert(g.page == PLAY && !g.p.riding && g.p.x > 390);
        press(SELECT);
        press(SHOT);
        assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_SHADOW && loosePage(&g.p));
        mark("allTwentySix");
        press(B);
        press(X);
        assert(g.page == BOOK && g.row == Q_TOR && !g.hint &&
               strstr(loosePage(&g.p), "Laurel Stair"));
        press(SPRINT);
        assert(g.page == CONTENTS && g.index.leads && g.index.count == 7 + sidesOpen(&g.p) &&
               g.index.ids[6 + sidesOpen(&g.p)] == Q_KNOCK && g.index.ids[5 + sidesOpen(&g.p)] == Q_LISTENER &&
               g.index.ids[4 + sidesOpen(&g.p)] == Q_AMBER && g.index.ids[3 + sidesOpen(&g.p)] == Q_VESPER &&
               g.index.ids[2 + sidesOpen(&g.p)] == Q_ORBITS && g.index.ids[1 + sidesOpen(&g.p)] == Q_CART &&
               g.index.ids[sidesOpen(&g.p)] == Q_SHADOW);
        mark("oneLooseSeal");
        press(SELECT);
        assert(g.page == PLAY && g.p.tracked == Q_WINGS);
    } else {
        watchFlight(30, "nestUp");
        watchFlight(122, "liftOff");
        watchFlight(225, "honey");
        watchFlight(315, "gilded");
        watchFlight(448, "citadel");
        savedLeg("perchView", SKY_UP);
        resumeTrip();
        look(431, -34, -.157f);
        mark("highShelf");
    }
    go(390, -34);
    use(HIGH_CALL);
    assert(g.page == WIND_TALE && !g.wind.first);
    mark("highWhistle");
    press(A);
    if (!returning) {
        watchFlight(115, "goldenRampart");
        watchFlight(270, "clouds");
        for (int n = 0; n < 89; n++)
            cmd((Cmd){.turn = .742f});
        mark("rideAlong");
        for (int n = 0; n < 51; n++)
            cmd((Cmd){.turn = .762f});
        mark("skyRoad");
        press(UP);
        savedLeg("returnPerch", SKY_DOWN);
        stroll(305, -66, 0);
        perchMap();
    } else
        press(B);
    resumeTrip();
    assert(g.page == PLAY && g.p.area == FIELD && g.p.sail == SKY_BITS && g.p.xp == xp + 40 &&
           g.p.tracked == Q_WINGS && valid(&g.p));
    if (!returning)
        assert(g.p.xp == 43 && !g.p.flags && g.p.hp == 100 && !g.p.weapon);
    printf("PASS shepherd %s, two perches, both directions, one rescue reward\n",
           returning ? "drum first on Rowan" : "molt first without tools");
}

void windChecks(void) {
    Save p = {.x = 286, .z = -80, .hp = 100, .tracked = Q_WINGS};
    for (unsigned bits = 0; bits <= 32; bits++) {
        p.sail = bits;
        bool possible = bits == 1 || bits == 2 || bits == 3 || bits == 7 || bits == 15;
        assert(validWind(&p) == possible && valid(&p) == possible);
    }
    for (int i = 0; i <= CROSS_TICKS; ++i) {
        SkyPose a = wingPath(SKY_UP, i), b = wingPath(SKY_DOWN, CROSS_TICKS - i);
        assert(a.x == b.x && a.z == b.z && a.y > ground(a.x, a.z) + .9f &&
               b.y > ground(b.x, b.z) + .9f);
    }
    for (int i = 0; i <= RESCUE_TICKS; i++) {
        SkyPose a = wingPath(SKY_RESCUE, i);
        assert(a.y > ground(a.x, a.z) + .85f);
    }
    // Story catches automatically. Two failed grips offer the same help
    // without weakening the first Legend attempt or consuming an item.
    for (int mode = 0; mode <= 2; mode++) {
        Game run = {.opt.mode = mode};
        p.sail = HEARD_KID | FOUND_REEL;
        resume(&run, p);
        int tries = mode ? 3 : 1;
        for (int attempt = 0; attempt < tries; attempt++) {
            step(&run, (Cmd){.hit = A});
            assert(run.page == WIND_TALE);
            step(&run, (Cmd){.hit = A});
            assert(run.wind.carry);
            for (int k = 0; k < VEER_TICKS; k++)
                step(&run, (Cmd){0});
            assert(run.wind.carry == (attempt == tries - 1) && run.p.hp == 100 && valid(&run.p));
        }
        step(&run, (Cmd){.hit = A});
        assert(!run.wind.carry && goal(&run)->site == ROPE_DRUM);
    }
    // The real session can suspend on *any* frame, even while 30 m above
    // the valley floor. Reload at the departure perch.
    Game run = {0};
    for (int i = 0; i < 2; i++) {
        p.sail = SKY_BITS;
        p.x = sites[LOW_CALL + i].x;
        p.z = sites[LOW_CALL + i].z;
        resume(&run, p);
        step(&run, (Cmd){.hit = A});
        step(&run, (Cmd){.hit = A});
        int over = 0;
        for (int k = 0; k < CROSS_TICKS; k++) {
            Save s = safeProfile(&run);
            assert(run.page == SKY_LIFT && s.x == p.x && s.z == p.z && valid(&s));
            over += run.y > 30;
            step(&run,
                 (Cmd){.x = 1, .turn = 1, .tilt = -1, .hit = X | Y | R | SHOT | SELECT | START});
        }
        assert(over > 90 && run.page == PLAY && valid(&run.p) && !run.y && !run.attack);
    }
    puts("PASS sailback record, grip assistance, two directions and ground clearance");
}

void returnPass(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    assert(g.page == PLAY && !g.p.sail && !g.p.tracked && g.p.passRead == 255 && g.p.xp == 24 &&
           g.p.flagsOnMap[0].set && g.p.flagsOnMap[0].x == 425 && g.p.flagsOnMap[0].z == -34 &&
           dist(g.p.x - sites[KEEPER].x, g.p.z - sites[KEEPER].z) < 5 && valid(&g.p));
    assert(sailKnown(&g.p) && journalRow(&g.p, Q_WINGS) >= 0);
    Save before = g.p;
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_WINGS; i++)
        press(DOWN);
    assert(g.row == Q_WINGS);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_WINGS && goal(&g)->site == GILT_KID);
    seek(GILT_KID, NULL);
    use(GILT_KID);
    press(B);
    resumeTrip();
    assert(valid(&g.p) && g.p.sail == HEARD_KID && g.p.tracked == Q_WINGS && g.p.passRead == 255 &&
           g.p.xp == 24 && goal(&g)->site == ROPE_DRUM &&
           !memcmp(g.p.conversations, before.conversations, sizeof g.p.conversations) &&
           g.p.flagsOnMap[0].x == 425 && g.p.flagsOnMap[0].z == -34);
    puts("PASS 0.65 four residents, east pin, eight discoveries, journal, kid and reload");
}
