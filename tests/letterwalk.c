#include "charge.h"
#include "roadtime.h"
#include <string.h>

// The west visit follows a deliberate tip. On the second walk we
// keep the bell selected, even when the first parcel changes hands.
static void wanted(int site) {
    assert(g.page == PLAY && valid(&g.p));
    if (g.p.tracked == Q_POSTSCRIPT) {
        if (goal(&g)->site != site)
            fprintf(stderr, "At %s after %u expected %s, got %d (%s)\n", places[g.p.area].name,
                    g.p.postscript, sites[site].name, goal(&g)->site, goal(&g)->goal);
        assert(goal(&g)->site == site);
    }
}
static void crossPost(int site) {
    wanted(site);
    strollTo(site);
    use(site);
    if (site == TURN_RIVERSIDE || site == TURN_WAYSIDE) {
        assert(g.page == HAUL_PAGE && g.haul.mode == TURN_ENTRY);
        press(A);
        assert(g.p.area == HARES_TURN);
    }
    assert(g.page == PLAY);
}
static void postView(int site, int mode, const char *view) {
    strollTo(site);
    look(sites[site].x, sites[site].z, .093f);
    if (view) {
        pauseSteps(34);
        mark(view);
    }
    use(site);
    assert(g.page == HAUL_PAGE && g.haul.mode == mode);
}
// An inn owner takes the lamps straight from one box to the other.
// Change a sign with the parcel still in hand. The wrapping, box,
// opening cutout and the two cups must all agree on the new address.
static void rideWithLetter(void) {
    int xp = g.p.xp;
    unsigned sent = g.p.postscript;
    assert(g.p.area == FIELD && sent == (GOOSE_BAG | KNOCKER_DELIVERED));
    postView(KETTLE_LIGHT, LIGHT_BENCH, NULL);
    press(A);
    press(A);
    assert(g.haul.mode == LIGHT_CART && g.p.area == BELLWATER && !g.haul.xp);
    press(B);
    assert(g.haul.mode == LIGHT_WELCOME);
    press(A);
    assert(g.page == PLAY && nearest(&g) == BELLWATER_LIGHT);
    assert(goal(&g)->site == ROADHOUSE_BOX);
    press(A);
    press(Y);
    assert(g.haul.mode == LIGHT_CUT);
    for (int i = 0; i < CUTOUTS && g.haul.row != TIN_CUP; ++i)
        press(RIGHT);
    assert(g.haul.row == TIN_CUP && windowSign(g.p.roadLamps, 1) == TIN_MITT);
    press(A);
    assert(g.haul.mode == LIGHT_BENCH && windowSign(g.p.roadLamps, 1) == TIN_CUP);
    press(B);
    resumeTrip();
    assert(g.p.postscript == sent && g.p.xp == xp && g.p.tracked == Q_POSTSCRIPT);
    assert(goal(&g)->site == ROADHOUSE_BOX);
}
static void deliverMenu(bool east, bool first, bool mature) {
    int gate = east ? TURN_FALLS : TURN_HOME;
    int box = east ? ROADHOUSE_BOX : KETTLE_BOX;
    unsigned stamp = east ? CUSHION_DELIVERED : KNOCKER_DELIVERED;
    unsigned k = g.p.postscript;
    if (g.p.inn & OWN_INN && !first)
        rideWithLetter();
    else
        crossPost(gate);
    wanted(box);
    if (g.p.tracked == Q_POSTSCRIPT && !mature) {
        approach(box, 4.4f, east ? "blueApproach" : "redApproach");
        approach(box, 0, east ? "blueArrival" : "redArrival");
    }
    postView(box, GOOSE_SORT, east ? "lastWindow" : "kettleBox");
    if (first && !mature) {
        press(east ? LEFT : RIGHT);
        press(A);
        assert(g.haul.score && g.haul.mode == GOOSE_SORT && g.p.postscript == k);
        mark("wrongAddress");
        press(X);
        assert(g.haul.turn[1] == 1);
        mark(east ? "twoKnees" : "byHeart");
        press(X);
        mark("deliverHint");
        press(B);
        resumeTrip();
        assert(g.p.postscript == k);
        postView(box, GOOSE_SORT, NULL);
    }
    if (first)
        press(east ? RIGHT : LEFT);
    assert(g.haul.row == east);
    mark(east ? "rightCushion" : "rightKnocker");
    press(A);
    assert(g.haul.mode == GOOSE_REPLY && (g.p.postscript & stamp));
    assert(!!(g.p.postscript & EAST_FIRST) == (first ? east : !east));
    mark(first ? "menuInvite" : "acceptance");
    press(A);
    wanted(east ? TURN_RIVERSIDE : TURN_WAYSIDE);
    resumeTrip();
    unsigned posted = g.p.postscript;
    postView(box, GOOSE_REPLY, NULL);
    press(B);
    assert(g.p.postscript == posted);
    if (!(g.p.inn & OWN_INN) || !first)
        crossPost(east ? TURN_RIVERSIDE : TURN_WAYSIDE);
}

void lettersWalk(bool east, bool mature) {
    int xp = g.p.xp, purse = g.p.gold;
    assert(lettersOpen(&g.p) && !g.p.postscript);
    if (!mature) {
        // A player can find the actual letter box before seeing the nest.
        int site = g.p.area == FIELD ? KETTLE_BOX : ROADHOUSE_BOX;
        strollTo(site);
        assert(nearest(&g) == site);
        press(A);
        assert(g.page == TALK && !g.p.postscript && strstr(g.msg, "blue cloth"));
        pauseSteps(25);
        mark("webbedFoot");
        press(B);
        assert(g.page == PLAY && !g.p.postscript);
        if (!east) {
            press(SELECT);
            press(SHOT);
            press(SPRINT);
            assert(g.page == CONTENTS && g.index.leads && caseNotice() > 0);
            press(UP);
            assert(g.index.ids[g.index.cursor] == Q_POSTSCRIPT);
            press(X);
            assert(g.page == PLAY && g.p.tracked == Q_POSTSCRIPT);
        }
    }
    crossPost(g.p.area == BELLWATER ? TURN_RIVERSIDE : TURN_WAYSIDE);
    wanted(GOOSE_TABLE);
    go(BREAKFAST_X, -7.45f);
    look(BREAKFAST_X, BREAKFAST_Z, .05f);
    mark("lostMail");
    postView(GOOSE_TABLE, GOOSE_PICKUP, "blueCloth");
    press(B);
    assert(!g.p.postscript);
    postView(GOOSE_TABLE, GOOSE_PICKUP, NULL);
    // The coach traveler chooses west, changes their mind and delivers east first.
    mark("underOneGoose");
    press(A);
    assert(g.p.postscript == GOOSE_BAG && g.p.tracked == (east ? Q_BELL : Q_POSTSCRIPT));
    resumeTrip();
    postView(GOOSE_TABLE, GOOSE_PICKUP, NULL);
    assert(g.haul.row == 0);
    press(B);
    deliverMenu(east, true, mature);
    deliverMenu(!east, false, mature);
    wanted(GOOSE_TABLE);
    assert(g.p.xp == xp && g.p.gold == purse && (g.p.postscript & BOTH_DELIVERED) == BOTH_DELIVERED);
    postView(GOOSE_TABLE, GOOSE_MEET, "backWithBoth");
    mark("goodCups");
    press(B);
    assert(!completed(&g.p, Q_POSTSCRIPT));
    postView(GOOSE_TABLE, GOOSE_MEET, NULL);
    press(A);
    assert(g.haul.mode == GOOSE_GUESTS && !betweenBreakfasts(&g.p));
    if (!mature) {
        press(A);
        press(B);
        resumeTrip();
        assert(!completed(&g.p, Q_POSTSCRIPT));
        postView(GOOSE_TABLE, GOOSE_MEET, NULL);
        press(A);
    }
    pauseSteps(24);
    mark("roomForTwo");
    for (int i = 1; i < MENU_PAGES; ++i) {
        assert(!completed(&g.p, Q_POSTSCRIPT));
        press(A);
        pauseSteps(16);
        if (i == 2)
            mark("importantQuestions");
        if (i == 5)
            mark("toTheTop");
    }
    mark("placeKept");
    press(A);
    assert(g.page == PLAY && completed(&g.p, Q_POSTSCRIPT) && g.p.xp == xp + 90);
    resumeTrip();
    postView(GOOSE_TABLE, GOOSE_GUESTS, NULL);
    assert(g.haul.turn[2] && !g.haul.row);
    if (!mature) {
        press(X);
        assert(g.haul.turn[1] == 1);
        mark("tomorrowAgain");
        press(A);
        assert(g.haul.turn[1] == 2);
        mark("withHelp");
        press(A);
        assert(!g.haul.turn[1] && !g.haul.row && g.p.xp == xp + 90);
    }
    for (int i = 0; i < MENU_PAGES; ++i)
        press(A);
    assert(g.page == PLAY && g.p.xp == xp + 90);
    strollTo(TURN_HOME);
    use(TURN_HOME);
    assert(g.p.area == FIELD);
    if (!mature) {
        postView(KETTLE_BOX, GOOSE_KITCHEN, "postAtDawn");
        mark("twoMenus");
        if (g.energy > 99 && g.p.hp == 100) {
            press(A);
            assert(g.haul.score == 1 && !(g.p.postscript & HOT_PLATE));
            press(B);
            go(-15, -4);
            strollTo(KETTLE_BOX);
            use(KETTLE_BOX);
        }
        assert(g.energy <= 99 || g.p.hp < 100);
        press(A);
        assert(g.haul.score == 2 && (g.p.postscript & HOT_PLATE));
        mark("hotToast");
        press(B);
        resumeTrip();
        strollTo(TURN_WAYSIDE);
        use(TURN_WAYSIDE);
        press(A);
        strollTo(TURN_FALLS);
        use(TURN_FALLS);
        postView(ROADHOUSE_BOX, GOOSE_KITCHEN, NULL);
        mark("afterDawn");
        press(A);
        assert(g.page == PLAY && (g.p.postscript & HOT_PLATE));
        resumeTrip();
    }
    assert(g.p.xp == xp + 90 && g.p.tracked == (east ? Q_BELL : Q_POSTSCRIPT));
    assert(g.p.gold == purse && completed(&g.p, Q_POSTSCRIPT) && valid(&g.p));
}

void keysWalk(void) {
    assert(g.p.area == ROADHOUSE && dinahVisiting(&g.p));
    Save house = g.p;
    int gold = g.p.gold, xp = g.p.xp;
    strollTo(INN_EXIT);
    use(INN_EXIT);
    strollTo(FALLS_BACK);
    use(FALLS_BACK);
    surveyWalk(true);
    lettersWalk(false, false);
    // The guest book survives. Only the daily tea and garden renew.
    assert(g.p.sunrises > house.sunrises);
    assert(g.p.inn == (house.inn & ~(TEA_TODAY | BLOOM_TODAY)));
    assert(g.p.gold == gold && g.p.xp == xp + 170);
    assert(g.p.innTill > house.innTill && g.p.innLarder <= house.innLarder);
    assert(windowSign(g.p.roadLamps, 1) == TIN_CUP);
    puts("PASS an open inn, the night cart between letters and a change of address");
}
