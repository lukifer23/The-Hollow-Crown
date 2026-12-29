#include "charge.h"

// Continue the previous two complete journeys. A guided player reads
// both addresses. The other enters by Bellwater and keeps Orrin's task.
static void touchPost(int id, int mode) {
    assert(nearest(&g) == id);
    press(A);
    assert(g.page == HAUL_PAGE && g.haul.mode == mode);
}
static void turnTo(int tin) {
    for (int n = 0; g.haul.row != tin && n < CUTOUTS; ++n)
        press(RIGHT);
    assert(g.haul.row == tin);
}
static void sitDown(int far, int xp, bool skip) {
    press(A);
    assert(g.page == HAUL_PAGE && g.haul.mode == LIGHT_CART);
    assert(g.p.area == sites[far].area && completed(&g.p, Q_RUFUS) && g.p.xp == xp);
    if (skip)
        press(B);
    else {
        pauseSteps(77);
        mark("boxSeat");
        pauseSteps(CART_RIDE - g.haul.age);
    }
    assert(g.page == HAUL_PAGE && g.haul.mode == LIGHT_WELCOME && valid(&g.p));
    if (!skip)
        mark("byTheSleeve");
    else if (far == BELLWATER_LIGHT)
        mark("oldHouse");
    press(A);
    assert(g.page == PLAY && nearest(&g) == far);
    resumeTrip();
    assert(nearest(&g) == far && g.p.xp == xp && completed(&g.p, Q_RUFUS));
}

// Two different hand-cut shapes, a mistake, a reminder and a lift home.
// At the end of the long journey use a design earned at breakfast.
void lampsWalk(bool old) {
    int xp = g.p.xp, gold = g.p.gold;
    unsigned k = g.p.lateCart;
    assert(!g.p.roadLamps && lightOpen(&g.p) && !completed(&g.p, Q_RUFUS));
    if (old)
        assert(roostGuest(&g.p) == KIND_PARCEL && g.p.sunrises == 19 && !roostTray(&g.p));
    if (old)
        seek(KETTLE_LIGHT, NULL);
    else
        strollTo(KETTLE_LIGHT);
    look(sites[KETTLE_LIGHT].x, sites[KETTLE_LIGHT].z, .08f);
    mark("byMarn");
    touchPost(KETTLE_LIGHT, LIGHT_OFFER);
    mark("pleaseDrive");
    press(A);
    assert(g.p.tracked == Q_RUFUS && g.haul.mode == LIGHT_CUT);
    int tin = old ? (g.p.palace & STREET_FIRES ? TIN_LOAF : TIN_PAIR) : TIN_CRESCENT;
    assert(lightKnown(&g.p, tin));
    turnTo(tin);
    mark(old ? "breakfastTin" : "oneMoon");
    press(A);
    assert(g.haul.mode == LIGHT_BENCH && windowSign(g.p.roadLamps, 0) == tin);
    mark("oneToGo");
    press(X);
    assert(g.page == PLAY && goal(&g)->site == EAST_ROAD);
    resumeTrip();
    seek(EAST_ROAD, NULL);
    use(EAST_ROAD);
    assert(g.p.area == BELLWATER && goal(&g)->site == BELLWATER_LIGHT);
    approach(BELLWATER_LIGHT, 6, "hettiesTurn");
    seek(BELLWATER_LIGHT, NULL);
    touchPost(BELLWATER_LIGHT, LIGHT_CUT);
    turnTo(old ? TIN_DUCK : TIN_MITT);
    press(A);
    assert(g.haul.mode == LIGHT_BENCH && bothSigns(g.p.roadLamps));
    mark("twoAddresses");
    press(A);
    assert(g.haul.mode == LIGHT_CALL && g.haul.row != tin);
    int clock = g.p.clock;
    press(A);
    assert(g.haul.score && g.p.clock == clock && !completed(&g.p, Q_RUFUS));
    mark("wrongLamp");
    press(Y);
    mark("tellMeAgain");
    turnTo(tin);
    mark("atSundown");
    sitDown(KETTLE_LIGHT, xp + 60, false);
    mark("glowHome");
    assert(g.p.lateCart == k && g.p.gold == gold && g.p.tracked == Q_RUFUS);
    if (old)
        return;
    // Check the new sign, the driver and the invitation at the bowls.
    const Site *s = sites + KETTLE_LIGHT;
    go(s->x, s->z - 2.94f);
    look(s->x, s->z, .12f);
    pauseSteps(154);
    mark("holdingLight");
    strollTo(THREE_BOWLS);
    press(A);
    assert(g.page == TALK && g.dialog == THREE_BOWLS);
    mark("aThirdClick");
    press(B);
    resumeTrip();
    assert(g.p.xp == xp + 60 && g.p.gold == gold && g.p.lateCart == k);
}

void lateLamps(void) {
    int xp = g.p.xp, coins = g.p.gold;
    assert(!g.p.roadLamps && lightOpen(&g.p) && g.p.tracked == Q_BELL);
    strollTo(EAST_ROAD);
    use(EAST_ROAD);
    strollTo(BELLWATER_LIGHT);
    touchPost(BELLWATER_LIGHT, LIGHT_OFFER);
    press(DOWN);
    mark("canWait");
    press(A);
    resumeTrip();
    assert(g.p.roadLamps == LAMP_PASSED && g.p.tracked == Q_BELL);
    touchPost(BELLWATER_LIGHT, LIGHT_OFFER);
    mark("keptYourTin");
    press(A);
    turnTo(TIN_CUP);
    mark("workShield");
    press(A);
    press(B);
    assert(g.page == PLAY && g.p.tracked == Q_BELL);
    strollTo(FALLS_BACK);
    use(FALLS_BACK);
    strollTo(KETTLE_LIGHT);
    touchPost(KETTLE_LIGHT, LIGHT_CUT);
    turnTo(TIN_MITT);
    press(A);
    press(A);
    turnTo(TIN_CUP);
    sitDown(BELLWATER_LIGHT, xp + 60, true);
    pauseSteps(154);
    mark("lateBench");
    // The service doesn't replace Hettie's first introduction.
    assert(!(g.p.inn & MET_HETTIE));
    strollTo(HETTIE);
    use(HETTIE);
    assert(g.p.inn & MET_HETTIE);
    strollTo(BELLWATER_LIGHT);
    touchPost(BELLWATER_LIGHT, LIGHT_BENCH);
    press(Y);
    turnTo(TIN_CRESCENT);
    press(A);
    mark("changedMind");
    press(A);
    sitDown(KETTLE_LIGHT, xp + 60, true);
    assert(g.p.gold == coins && g.p.tracked == Q_BELL && g.p.xp == xp + 60);
}

// A different traveler already owns the inn and knows three guests.
// Keep the old rota until Rufus can bring Dinah across in the dark.
void dinahWalk(void) {
    int xp = g.p.xp, gold = g.p.gold;
    unsigned house = g.p.inn;
    assert(g.p.area == BELLWATER && (house & INN_OPENED) && !dinahVisiting(&g.p));
    strollTo(FALLS_BACK);
    use(FALLS_BACK);
    strollTo(NOTICEBOARD);
    use(NOTICEBOARD);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_LAST_CART);
    press(X);
    shelterWalk(true);
    lampsWalk(false);
    assert(dinahVisiting(&g.p) && innVisitor(&g.p, 2) == INN_DINAH);
    assert(strstr(lightAtTable(&g.p), "Bellwater"));
    strollTo(KETTLE_LIGHT);
    touchPost(KETTLE_LIGHT, LIGHT_BENCH);
    press(A);
    press(A);
    assert(g.haul.mode == LIGHT_CART && !g.haul.xp);
    press(B);
    mark("openHouse");
    press(A);
    assert(g.p.area == BELLWATER);
    strollTo(INN_DOOR);
    use(INN_DOOR);
    assert(g.p.area == ROADHOUSE && dinahVisiting(&g.p));
    int seen = 0;
    for (int i = 0; i < INN_GUESTS; ++i)
        if (innVisitor(&g.p, i) == INN_DINAH) {
            strollTo(FIRST_GUEST + i);
            press(A);
            assert(g.page == TALK && g.dialog == FIRST_GUEST + i);
            mark("dinahsSeat");
            press(B);
            ++seen;
        }
    resumeTrip();
    assert(seen == 1 && dinahVisiting(&g.p) && g.p.xp == xp + 230 && g.p.gold == gold &&
           g.p.inn == house && valid(&g.p));
}
