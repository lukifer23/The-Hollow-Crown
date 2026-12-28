#include "charge.h"
#include "conversations.h"
#include <string.h>

// A third way through Windmere. Make a wooden wheel without weapons,
// a visit to the noticeboard, a puppy or a single coin.
static void spareBoards(void) {
    init(&g);
    press(A);
    press(A);
    go(0, 12);
    go(-47, 12);
    use(WEST_ROAD);
    go(41, 12);
    strollTo(JEMIMA_CART);
    use(JEMIMA_CART);
    press(DOWN);
    press(A);
    assert(g.page == HAUL_PAGE && g.haul.mode == SAW_RIM);
    mark("borrowWood");
    press(RIGHT);
    press(DOWN);
    press(LEFT);
    press(LEFT);
    press(DOWN);
    press(LEFT);
    press(A);
    assert(g.haul.mode == FOUND_RIM && rimFrom(g.p.wheel) == CRATE_RIM);
    press(A);
    use(JEMIMA_CART);
    assert(g.haul.mode == SEND_CART);
    press(X);
    assert(g.p.tracked == Q_WHEEL && (g.p.wheel & ON_AXLE));
    seek(WIND_BACK, NULL);
    use(WIND_BACK);
    seek(BUCKET_STALL, NULL);
    use(BUCKET_STALL);
    assert(g.haul.mode == ON_WAY);
    if (cartAge(g.p.wheel) < CART_TICKS)
        press(A);
    press(A);
    assert(g.haul.mode == CART_PAY && g.p.xp == 70);
    press(A);
    assert(completed(&g.p, Q_WHEEL) && hasPage(pendingStories(&g.p), Q_LID));
}

static void askForPlan(bool old) {
    seek(PIP, NULL);
    for (int i = 0; i < 8 && !(g.p.lid & PIP_DESIGN); i++) {
        assert(nearest(&g) == PIP);
        press(A);
        assert(g.page == TALK && g.dialog == PIP);
        if (g.p.lid & PIP_DESIGN) {
            for (int j = 0; j < 16; j++)
                cmd((Cmd){0});
            mark(old ? "anotherDuck" : "pipsPlan");
        }
        press(B);
    }
    assert(g.page == PLAY && (g.p.lid & PIP_DESIGN));
}

static void collectLid(bool old) {
    if (old)
        seek(BUCKET_STALL, NULL);
    use(BUCKET_STALL);
    assert(g.page == HAUL_PAGE && g.haul.mode == AFTER_HAUL);
    if (!old)
        mark("extraLid");
    press(Y);
    assert(g.haul.mode == TAKE_COVER && (g.p.lid & EXTRA_LID));
    if (!old)
        mark("thirteen");
    press(A);
    assert(g.page == PLAY && g.p.tracked == Q_LID);
    resumeTrip();
}

void settingWalk(bool old) {
    if (!old)
        spareBoards();
    int xp = g.p.xp, gold = g.p.gold;
    unsigned bill = g.p.wheel;
    if (old) {
        assert(g.p.tracked == Q_LID && !g.p.lid && hasLead(&g.p, Q_LID));
        askForPlan(true);
        collectLid(true);
    } else {
        collectLid(false);
        askForPlan(false);
    }
    assert(g.p.lid == (PIP_DESIGN | EXTRA_LID) && goal(&g)->site == DUCK_PRESS);
    seek(DUCK_PRESS, NULL);
    if (!old) {
        look(7.43f, -1.52f, .21f);
        mark("workbench");
        assert(g.target == DUCK_PRESS);
        // Both presses are in reach. Turn to read the other sign without
        // opening it, then step closer to the duck, under Vico's awning.
        look(sites[PRESS_CASE].x, sites[PRESS_CASE].z, .21f);
        assert(g.target == PRESS_CASE && goal(&g)->site == DUCK_PRESS);
        go(6.28f, -2.66f);
        look(sites[DUCK_PRESS].x, sites[DUCK_PRESS].z, .21f);
        assert(g.target == DUCK_PRESS);
        mark("duckClose");
    }
    use(DUCK_PRESS);
    assert(g.page == HAUL_PAGE && g.haul.mode == TRY_HANDLE);
    press(A);
    assert(g.haul.score == 1);
    if (!old)
        mark("heavySide");
    press(RIGHT);
    press(RIGHT);
    press(A);
    assert(g.haul.score == 2 && !(g.p.lid & LID_LEVEL));
    if (!old) {
        mark("tooHot");
        press(B);
        assert(g.page == PLAY);
        strollTo(HEALER);
        assert(nearest(&g) == HEALER);
        press(A);
        assert(g.page == TALK && g.dialog == HEALER && (g.p.lid & IVI_FELT));
        for (int h = 0; h < 18; ++h)
            cmd((Cmd){0});
        mark("ivisRemedy");
        press(B);
        resumeTrip();
        assert(g.p.tracked == Q_LID && !g.pin);
        seek(DUCK_PRESS, NULL);
        use(DUCK_PRESS);
        press(RIGHT);
        press(RIGHT);
        mark("feltCap");
    } else {
        press(LEFT);
        press(UP);
        mark("billWest");
    }
    press(A);
    assert(g.haul.mode == LEVEL_DUCK && (g.p.lid & LID_LEVEL));
    assert(!!(g.p.lid & BILL_EAST) == !old);
    if (!old)
        mark("levelLid");
    press(A);
    assert(goal(&g)->site == ONION_BENCH);
    resumeTrip();
    seek(ONION_BENCH, NULL);
    if (!old) {
        look(-4.44f, 4.23f, .21f);
        mark("oneMoreBowl");
    }
    use(ONION_BENCH);
    assert(g.page == HAUL_PAGE && g.haul.mode == SET_PLACES);
    int now = g.p.clock;
    press(A);
    assert(g.haul.mode == KNOCK_FOR_MARN);
    press(DOWN);
    press(B);
    assert(g.haul.mode == SET_PLACES && now == g.p.clock && !completed(&g.p, Q_LID));
    press(A);
    if (!old) {
        press(DOWN);
        mark("twoTaps");
    }
    press(A);
    assert(g.haul.mode == HOT_TOGETHER && g.haul.xp == 55 && supperTime(&g.p));
    assert(completed(&g.p, Q_LID) && g.p.xp == xp + 55 && valid(&g.p));
    assert(!!(g.p.lid & TAP_TWICE) == !old);
    for (int j = 0; j < 22; ++j)
        cmd((Cmd){0});
    mark(old ? "oneKnock" : "lateBowl");
    press(A);
    mark(old ? "placeRemembered" : "otherSock");
    press(A);
    press(A);
    assert(g.page == PLAY);
    resumeTrip();
    if (!old) {
        look(-4.44f, 4.23f, .22f);
        assert(nearest(&g) == ONION_BENCH);
        go(-4.36f, 6.46f);
        look(-4.44f, 4.23f, .24f);
        assert(nearest(&g) == ONION_BENCH);
        for (int i = 0; i < 49; ++i)
            cmd((Cmd){0});
        mark("supperYard");
        Site pip = liveSite(&g, PIP);
        look(pip.x, pip.z, .29f);
        assert(nearest(&g) == PIP);
        mark("pipsCup");
        Site cook = liveSite(&g, INNKEEPER);
        look(cook.x, cook.z, .27f);
        assert(nearest(&g) == INNKEEPER);
        mark("firstHelping");
        look(-4.44f, 4.23f, .27f);
    } else {
        assert(supperShower(&g.p) && g.folk[PIP].sheltered && g.folk[INNKEEPER].sheltered);
        go(-4.38f, 6.32f);
        look(-4.44f, 4.23f, .26f);
        for (int i = 0; i < 68; ++i)
            cmd((Cmd){0});
        assert(nearest(&g) == ONION_BENCH && supperTime(&g.p));
        mark("underCanvas");
    }
    // After the meal the place belongs to Pip and Marn too. Approach
    // the slate again with their conversations still available.
    use(ONION_BENCH);
    assert(g.page == HAUL_PAGE && g.haul.mode == MORE_SOUP);
    press(A);
    press(B);
    assert(g.page == PLAY && g.p.xp == xp + 55 && g.p.gold == gold && g.p.wheel == bill);
    assert(completed(&g.p, Q_LID) && valid(&g.p));
    assert(metBefore(&g.p, PIP) && metBefore(&g.p, INNKEEPER));
    if (!old) {
        assert(metBefore(&g.p, HEALER));
        assert(g.p.tracked == Q_LID && !g.p.flags && !g.p.weapon);
        assert(g.p.wheel == (MET_JEMIMA | RIM_UNIT * CRATE_RIM | ON_AXLE | GOODS_IN | CART_UNIT * CART_TICKS));
        assert(supperTime(&g.p));
    }
    printf("PASS One More Setting, %x, %d XP, %d coins\n", g.p.lid, g.p.xp, g.p.gold);
}
