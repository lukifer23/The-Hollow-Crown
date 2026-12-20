#include "pilot.h"

static void whistleFor(int i) {
    Point at = g.flock.ewes[i].at;
    look(at.x, at.z, .21f);
    assert(callRange(&g) & (1 << i));
    assert(g.target < 0 && nearbyPlace(&g) < 0);
    press(A);
    assert(g.page == PLAY && (g.p.fold & (1 << i)));
    pauseSteps(41);
}
static void pen(int want) {
    stroll(68, -86.66f, 0);
    pauseSteps(92);
    if (inFold(&g.p) != want) {
        for (int i = 0; i < EWES; i++) {
            Ewe e = g.flock.ewes[i];
            fprintf(stderr, "%s at %.2f,%.2f (fold %d)\n", gannetEwes[i].name, e.at.x, e.at.z,
                    g.p.fold);
        }
        assert(inFold(&g.p) == want);
    }
}
static void meetLen(bool rider) {
    assert(goal(&g)->site == SHEPHERD);
    seek(SHEPHERD, NULL);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "blanket") && (g.p.fold & WOOL_GIFT));
    mark(rider ? "lenRides" : "roseWool");
    int xp = g.p.xp;
    press(A);
    resumeTrip();
    assert(g.p.xp == xp && completed(&g.p, Q_SHEEP));
    if (!rider) {
        assert(!(g.p.flags & FAVOR));
        press(A);
        assert(g.page == TALK && g.dialog == SHEPHERD && g.p.xp == xp);
        press(A);
        return;
    }
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TABLE &&
           g.index.totals[LIST_OPEN] == 0 && journalRow(&g.p, Q_TABLE) == -1);
    mark("allTwentyOne");
    press(B);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "Marn or Pip"));
    mark("ladleRumour");
    press(B);
    assert(g.page == PLAY);
    for (int n = 0; n < 35; n++)
        cmd((Cmd){.hit = n ? 0 : UP, .held = UP});
    assert(g.p.riding);
    mark("nearLen");
    look(g.p.x + 3, g.p.z + 1, .24f);
    mark("alongWall");
    stroll(0, 15, 0);
    stroll(0, 22, 0);
    pauseSteps(110);
    look(g.p.x + 1.48f, g.p.z + 1, .245f);
    mark("roseSaddle");
    stroll(0, 29, 0);
    look(2.1f, 34, .227f);
    mark("freshBlanket");
}
static void morningRound(void) {
    go(0, 13);
    go(0, -5);
    go(-6, -3);
    go(-7.6f, -1.2f);
    assert(g.target == INNKEEPER && !needsDawn(&g.p) && !g.p.sunrises);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "seven"));
    mark("wakeAtSix");
    press(B);
    assert(!g.p.sunrises);
    press(A);
    press(Y);
    assert(g.page == PLAY && g.p.sunrises == 1 && (g.p.fold & TURNOUT) && !g.p.gold);
    go(-6, -3);
    go(0, -5);
    const Point path[] = {{0, -36},  {8, -42},  {23, -48}, {54, -57},
                          {60, -76}, {58, -91}, {64, -96}};
    for (int i = 0; i < COUNT(path); i++)
        stroll(path[i].x, path[i].z, SPRINT);
    look(65, -85, .09f);
    assert(g.p.clock < 60 * MINUTE_TICKS);
    mark("brushedAtDawn");
    pauseSteps(72 * MINUTE_TICKS - g.p.clock);
    mark("turnout");
    // All three are moving. The clock alone must reconstruct this outing.
    resumeTrip();
    assert(g.p.fold & TURNOUT);
    look(66, -92, .14f);
    mark("turnoutReload");
    stroll(76, -97, 0);
    stroll(74, -110, 0);
    look(67, -110, .12f);
    assert(g.p.clock < 109 * MINUTE_TICKS);
    pauseSteps(109 * MINUTE_TICKS - g.p.clock);
    mark("breakfast");
    for (int i = 0; i < EWES; i++) {
        Ewe e = g.flock.ewes[i];
        Point h = gannetEwes[i].grazing;
        assert(dist(e.at.x - h.x, e.at.z - h.z) < .1f);
    }
    resumeTrip();
    assert(inFold(&g.p) == ALL_EWES && g.p.xp == 38);
}

void pastureWalk(bool mounted) {
    if (!mounted) {
        init(&g);
        press(A);
        press(A);
        assert(!flockKnown(&g.p));
    } else {
        go(0, -17);
        for (int n = 0; n < 35; n++)
            cmd((Cmd){.hit = n ? 0 : UP, .held = UP});
        assert(g.p.riding);
    }
    const Point lane[] = {{0, -36}, {8, -42}, {23, -48}, {54, -57}, {64, -62}, {60, -76}};
    for (int i = 0; i < COUNT(lane); i++) {
        stroll(lane[i].x, lane[i].z, mounted ? SPRINT : 0);
        if (i == 3) {
            look(68, -74, .036f);
            mark(mounted ? "barleyAfield" : "fieldFork");
        }
    }
    look(68, -78, -.142f);
    mark(mounted ? "barleyFork" : "barnLane");
    stroll(61.6f, -77, 0);
    assert(nearbyPlace(&g) == BARLEY);
    look(68, -78, .05f);
    mark(mounted ? "sunsetBarn" : "barleyBarn");
    press(A);
    assert(g.page == WAYSIDE && flockKnown(&g.p));
    mark(mounted ? "threeStalls" : "barnBrush");
    press(X);
    assert(g.page == PLAY && goal(&g)->site == FOLD_TARGET);
    stroll(59, -88, 0);
    if (!mounted) {
        stroll(50, -94, 0);
        look(44.2f, -96, .295f);
        mark("firstEwe");
        whistleFor(0);
        stroll(55, -91, 0);
        look(48, -97, .27f);
        mark("bran");
        assert(g.p.bran && (g.p.fold & 1));
        resumeTrip();
        assert(g.p.bran && (g.p.fold & 1));
        pen(1);
        press(SELECT);
        assert(g.row == Q_SHEEP);
        mark("oneHome");
        press(B);
        stroll(69, -99, 0);
        stroll(63, -111, 0);
        whistleFor(1);
        look(64, -117, .13f);
        mark("theClover");
        stroll(72, -111, 0);
        stroll(76, -111, 0);
        stroll(83, -110, 0);
        whistleFor(2);
        look(75, -103, .27f);
        mark("hillView");
        stroll(82, -101, 0);
        stroll(77, -98, 0);
        look(82, -107, .38f);
        mark("twoBells");
        stroll(71, -92, 0);
        mark("foldFlags");
    } else {
        stroll(74, -93, 0);
        stroll(84, -100, 0);
        whistleFor(2);
        stroll(81, -111, 0);
        stroll(75, -111, 0);
        stroll(66, -114, 0);
        whistleFor(1);
        stroll(56, -107, 0);
        stroll(48, -99, 0);
        whistleFor(0);
        stroll(56, -96, 0);
        look(49, -102, .29f);
        mark("threeOnFoot");
    }
    pen(ALL_EWES);
    look(68, -83, .08f);
    mark(mounted ? "turnIn" : "allAtGannet");
    assert(g.p.tracked == Q_SHEEP && !g.p.bran && !g.p.flax && !g.p.midge);
    meetLen(mounted);
    if (!mounted)
        morningRound();
}

// Sunrise is an elapsed-play event. No displacements at midnight, after a
// wait at the inn, or when the active set drops the field and restores it.
static void turnout(void) {
    Save p = {.area = FIELD, .hp = 100, .fold = (7 << EWES) | WOOL_GIFT, .clock = DAY_TICKS - 1};
    Point old[EWES];
    float high[EWES] = {0};
    for (int i = 0; i < EWES; i++)
        old[i] = pastureAt(&p, i);
    for (int j = 0; j < DAY_TICKS; j++) {
        passTime(&p, 1);
        assert(p.fold & TURNOUT);
        for (int k = 0; k < EWES; k++) {
            Point a = pastureAt(&p, k);
            assert(!solid(FIELD, a.x, a.z, .49f));
            assert(dist(a.x - old[k].x, a.z - old[k].z) < .023f);
            for (int i = 0; i < k; i++)
                assert(dist(a.x - old[i].x, a.z - old[i].z) > 1.56f);
            high[k] = fmaxf(high[k], -a.z);
            old[k] = a;
        }
    }
    for (int i = 0; i < EWES; i++)
        assert(high[i] > 108 && old[i].z == gannetEwes[i].stall.z);
    assert(valid(&p));
    puts("PASS three clear uphill and downhill paths, a full day and next dawn");
}

// Drive Flax downhill by walking just behind her. Test the same steering
// both from untouched grass and with a partially returned group.
static void pressureOnly(void) {
    for (int first = 0; first <= 5; first++) {
        if (first & 2)
            continue;
        Point a = gannetEwes[1].clover;
        float dx = foldGate.x - a.x, dz = foldGate.z - a.z, yaw = atan2f(dx, dz);
        Game local = {0};
        Save seed = {.hp = 100,
                     .area = FIELD,
                     .x = a.x - 3.4f * sinf(yaw),
                     .z = a.z - 3.4f * cosf(yaw),
                     .yaw = yaw,
                     .fold = first << EWES};
        assert(valid(&seed));
        resume(&local, seed);
        for (int i = 0; i < 445 && !(inFold(&local.p) & 2); i++) {
            step(&local, (Cmd){.z = 1});
            assert(valid(&local.p) && !(local.p.fold & 2));
            if (i == 170) {
                Save saved = safeProfile(&local);
                assert(saved.flax && flockKnown(&saved));
                Point here = local.flock.ewes[1].at;
                resume(&local, saved);
                Point there = local.flock.ewes[1].at;
                assert(dist(here.x - there.x, here.z - there.z) < .012f);
            }
        }
        if (!(inFold(&local.p) & 2))
            fprintf(stderr, "Shepherd %.2f %.2f  -> Flax %.2f %.2f\n", local.p.x, local.p.z,
                    local.flock.ewes[1].at.x, local.flock.ewes[1].at.z);
        assert(inFold(&local.p) == (first | 2) && !local.p.flax);
    }
    puts("PASS steer behind Flax without a call and recover her exact hill after resume");
}

void pastureChecks(void) {
    pressureOnly();
    turnout();
    for (int i = 0; i < nhouses; i++) {
        House h = houses[i];
        // Roofline and the camera can overlap even when a walker fits.
        float x = h.x + h.w + .58f;
        assert(cameraBlocked(FIELD, x, h.z, h.h + .055f));
        assert(!cameraBlocked(FIELD, x, h.z, 1.68f));
    }
    puts("PASS nine sets of overhanging eaves clear the lens and preserve headroom");

    for (int first = 0; first <= 1; first++) {
        Game s = {.page = PLAY,
                  .p = {.area = FIELD,
                        .hp = 100,
                        .fold = 7 << EWES,
                        .herbs = 1,
                        .tracked = first ? Q_LAMP : Q_SHEEP}};
        assert(valid(&s.p));
        interact(&s, SHEPHERD);
        assert(s.page == TALK && (first ? (s.p.flags & FAVOR) != 0 : (s.p.fold & WOOL_GIFT) != 0));
        interact(&s, SHEPHERD);
        assert((s.p.flags & FAVOR) && (s.p.fold & WOOL_GIFT) && !s.p.herbs);
        assert(s.p.xp == 55 && s.p.gold == 10);
        interact(&s, SHEPHERD);
        assert(s.p.xp == 55 && s.p.gold == 10 && strstr(s.msg, "Reed") && valid(&s.p));
    }
    puts("PASS Len's bloom and wool in either order, single payouts and live reminder");
}
