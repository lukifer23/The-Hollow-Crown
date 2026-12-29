#include "charge.h"
#include "valvebeat.h"

// Use the needle and the prompt, including on the two journeys home.
// For optional side trips step off the route without replacing it.
static void next(int site, int result, bool guided) {
    if (guided) {
        assert(g.p.tracked == Q_WINTER);
        approach(site, 0, NULL);
    } else
        strollTo(site);
    if (nearest(&g) != site || g.target != site)
        fprintf(stderr, "Expected %s at %s, saw %d and can use %d\n", sites[site].name,
                places[g.p.area].name, g.target, nearest(&g));
    assert(nearest(&g) == site && g.target == site);
    press(A);
    assert(valid(&g.p));
    if (result < 0) {
        assert(g.page == PLAY && g.p.area == -result);
        // One press to enter. A second press with the stick at rest
        // must not undo a palace transition or begin another one.
        if ((site >= WEST_FLUE && site < BREAD_STOOL) || site == WORKS_STAIR || site == YARD_LANE) {
            int back = nearest(&g);
            if (back >= 0)
                fprintf(stderr, "From %s landed beside %s at %.1f %.1f in %s\n", sites[site].name,
                        sites[back].name, g.p.x, g.p.z, places[g.p.area].name);
            assert(back < 0);
            press(A);
            assert(g.page == PLAY && g.p.area == -result);
        }
    } else
        assert(g.page == PALACE_PAGE && g.palace.mode == result);
}

static void divideHeat(bool old) {
    look(0, 1, .037f);
    mark("insideWinter");
    press(SELECT);
    mark("throughGlass");
    press(A);
    assert(g.page == MAP);
    mark("flueMap");
    press(B);
    press(B);
    next(GLASS_RING, UNDER_GLASS, false);
    mark("theFloorAbove");
    press(Y);
    mark("aPairEach");
    press(B);
    if (!old) {
        next(PLUMB_CHAIN, -PLUMB_CELLAR, false);
        look(0, 5, .122f);
        mark("engineersVault");
        next(HANG_WEIGHT, TAKE_PLUMB, true);
        press(RIGHT);
        press(A);
        assert(g.palace.result && !(g.p.palace & PLUMMET));
        mark("plumbWrong");
        press(Y);
        press(LEFT);
        mark("plumbTrue");
        press(A);
        assert(g.p.palace & PLUMMET);
        next(BACK_CHAIN, -WINTER_COURT, true);
    }
    int hot = old ? LINEN_PIPE : LOFT_PIPE;
    next(hot, MOVE_FIRE, true);
    assert(palaceFire(&g.p, hot - LOFT_PIPE) == 4);
    mark("flueWithFour");
    press(A);
    pauseSteps(23);
    mark("oneAcross");
    resumeTrip();
    next(hot, MOVE_FIRE, true);
    press(RIGHT);
    mark("oneMore");
    press(A);
    assert((g.p.palace & FLUE_STATE) == FIRES_EVEN);
    look(0, 14.72f, .148f);
    mark("courtInBalance");
    next(COURT_RISE, -LOWER_GEAR, true);
}

static void byCrew(bool upper) {
    int site = upper ? UPPER_CREW : LOWER_CREW;
    next(site, CREW_TABLE, true);
    if (!upper) {
        mark("crewBench");
        press(X);
        pauseSteps(6);
        assert(g.palace.mode == CREW_RESULT && !palaceMethod(g.p.palace, false));
        mark("tooManyBells");
        press(B);
        next(site, CREW_TABLE, true);
    } else {
        press(Y);
        mark("plumbHint");
        press(Y);
        mark("fifthHint");
        press(LEFT);
    }
    press(DOWN);
    press(RIGHT);
    press(A);
    press(B);
    resumeTrip();
    next(site, CREW_TABLE, true);
    assert(gearShift(g.p.palace, upper, 1) == 2);
    press(DOWN);
    press(DOWN);
    press(RIGHT);
    mark(upper ? "allFive" : "allFourBells");
    press(X);
    pauseSteps(upper ? 86 : 67);
    mark(upper ? "linenRings" : "loftRings");
    pauseSteps(49);
    assert(g.palace.mode == GEAR_TURNS && palaceMethod(g.p.palace, upper) == BY_CREWS);
    mark(upper ? "singingLinen" : "voicesMeet");
    press(B);
}

static void byGuard(bool upper) {
    next(upper ? UPPER_RAIL : LOWER_RAIL, SIGNED_RAIL, false);
    mark(upper ? "armOfGlass" : "armOfBrass");
    press(Y);
    mark(upper ? "turnTheMirror" : "useYourCuff");
    press(A);
    assert(g.palace.mode == GLOVE_FIGHT);
    if (!upper) {
        press(START);
        assert(g.palace.mode == GLOVE_BREAK);
        mark("restHere");
        press(START);
    }
    unsigned last = 0;
    int seen = 0;
    for (int i = 0; i < 1700 && g.palace.mode == GLOVE_FIGHT; i++) {
        const RailFight *r = &g.palace.rail;
        unsigned key = meetGlove(&g);
        if ((key & last & X) && g.p.weapon != BOW)
            key &= ~X;
        Cmd c = {.held = key, .hit = key & ~last};
        last = key;
        if (!(seen & 1) && r->stage == AIM_GLOVE && r->tick == 42) {
            markHeld(upper ? "fifthValve" : "goldenValve", c);
            seen |= 1;
        } else if (!(seen & 2) && r->stage == DROP_GLOVE && r->tick == 3) {
            markHeld(upper ? "highGuard" : "guardTheWheel", c);
            seen |= 2;
        } else if (!(seen & 4) && g.palace.opening && r->spark == 9) {
            markHeld(upper ? "upperCatch" : "brassCatch", c);
            seen |= 4;
        } else if (upper && !(seen & 8) && g.palace.mirror && !gloveKnown(&g)) {
            markHeld("reflectedHand", c);
            seen |= 8;
        } else
            cmd(c);
    }
    assert((seen & 7) == 7 && (!upper || (seen & 8)));
    assert(g.palace.mode == GEAR_TURNS && palaceMethod(g.p.palace, upper) == BY_GLOVE);
    mark(upper ? "gloveOff" : "secondArm");
    press(B);
}

static void hearing(bool old) {
    look(0, 1, .163f);
    mark("overTheCourt");
    // Test the shortcut before promising anything.
    next(PALACE_DOWN, -WINTER_COURT, false);
    next(PALACE_LIFT, -WINTER_TABLE, true);
    next(SPEAKING_TABLE, LAST_ORDER, true);
    mark("keyUnderWool");
    press(A);
    mark("whatSheDid");
    press(A);
    mark("streetTerms");
    press(A);
    mark("watchTerms");
    press(A);
    assert(g.palace.mode == HEAR_BOTH);
    mark("eitherSide");
    if (!old)
        press(DOWN);
    press(A);
    mark("reconsider");
    press(B);
    assert(g.palace.mode == HEAR_BOTH && !(g.p.palace & FAMILY_FIRE));
    press(DOWN);
    press(A);
    mark("aFinalChoice");
    press(A);
    assert(g.palace.mode == CARRY_KEYS &&
           (g.p.palace & FAMILY_FIRE) == (old ? WATCHED_FIRE : STREET_FIRES));
    mark("afterTheKey");
    press(B);
    resumeTrip();
    next(PALACE_DOWN, -WINTER_COURT, true);
    next(FLUE_OUT, -FIRST_FURNACE, true);
    next(WORKS_STAIR, -KILN_YARD, true);
    next(YARD_LANE, -ASHBANK, true);
}

static void breakfast(bool old) {
    int xp = g.p.xp;
    look(-2.26f, -3.48f, .148f);
    mark("backToBread");
    if (old) {
        assert((g.p.hop & BROUGHT_ONE) && g.p.sunrises == 18);
        assert(roostGuest(&g.p) == KIND_SLEET && !roostTray(&g.p));
    }
    next(BREAD_STOOL, FIRST_SEAT, true);
    mark("pleaseSit");
    press(A);
    press(B);
    assert(g.palace.mode == FIRST_SEAT && !(g.p.palace & DAWN_PLATE));
    press(A);
    press(old ? DOWN : UP);
    mark("passTheHeel");
    press(A);
    assert(g.palace.mode == AFTER_BREAD && completed(&g.p, Q_WINTER));
    if (old) {
        assert(!(g.p.hop & BROUGHT_ONE) && g.p.sunrises == 19);
        assert(roostGuest(&g.p) == KIND_PARCEL && !roostTray(&g.p));
    }
    mark("ordinaryMorning");
    press(A);
    assert(g.page == PLAY && g.p.xp == xp + 180 && g.p.hp == 100 && breakfastHour(&g.p));
    resumeTrip();
    strollTo(ASH_WATCH);
    assert(strstr(liveSite(&g, ASH_WATCH).name, "evening bench"));
    signSays(ASH_WATCH, old ? "lamp" : "windows", "streetWatch");
    next(BREAD_STOOL, DAY_SERVICE, false);
    mark("mySeat");
    press(A);
    if (old) {
        assert(g.p.area == WINTER_TABLE);
        next(PALACE_DOWN, -WINTER_COURT, false);
        next(FLUE_OUT, -FIRST_FURNACE, false);
        next(WORKS_STAIR, -KILN_YARD, false);
    } else {
        assert(g.p.area == KILN_YARD && tenderHours(&g.p));
        mark("brickCart");
    }
    next(YARD_LANE, -ASHBANK, false);
    next(ASH_OUT, -EMBERFALL, false);
    assert(g.p.xp == xp + 180);
    if (old) {
        strollTo(NUB);
        assert(!(g.p.ember & MET_NUB));
        signSays(NUB, "I'm Nub", "beforeTheLamps");
        assert((g.p.ember & MET_NUB) && hasNews(&g.p, NUB) && !newsFrom(&g.p, NUB));
        press(A);
        assert(g.page == TALK && g.dialog == NUB && strstr(g.msg, "OUTSIDE") &&
               newsFrom(&g.p, NUB));
        assert(g.p.xp == xp + 182);
        mark("nubOutside");
        press(A);
        assert(g.page == PLAY && hasNews(&g.p, NUB));
        press(A);
        assert(g.page == TALK && g.dialog == NUB && !hasNews(&g.p, NUB));
        assert(g.p.xp == xp + 185);
        mark("nubSky");
        press(A);
        signSays(NUB, "third", "lampsForNub");
    }
    strollTo(HOT_SPRING);
    mark(old ? "watchAtRest" : "warmSock");
    next(HOT_SPRING, DAY_SERVICE, false);
    mark(old ? "thirdLamp" : "lastBrick");
    press(A);
    assert(g.page == PLAY && g.p.area == EMBERFALL);
    next(HOT_SPRING, DAY_SERVICE, false);
    press(X);
    assert(g.page == PLAY && g.p.area == (old ? WINTER_TABLE : KILN_YARD));
    resumeTrip();
    if (old) {
        next(PALACE_DOWN, -WINTER_COURT, false);
        next(FLUE_OUT, -FIRST_FURNACE, false);
        next(WORKS_STAIR, -KILN_YARD, false);
    } else
        assert(tenderHours(&g.p));
    next(YARD_LANE, -ASHBANK, false);
    next(ASH_OUT, -EMBERFALL, false);
    ringFor(MAP_VALE);
    resumeTrip();
    assert(g.p.xp == xp + (old ? 185 : 180));
}

void palaceWalk(bool old) {
    assert(g.page == PLAY && g.p.area == FIELD && completed(&g.p, Q_AUDIENCE) && !g.p.palace);
    Save before = g.p;
    strollTo(bellSite(MAP_VALE));
    ringFor(MAP_EMBER);
    if (old) {
        next(WHITE_ARCH, -ASHBANK, false);
        next(KILN_GATE, -KILN_YARD, false);
        next(IRON_STAIR, -FIRST_FURNACE, false);
        strollTo(MALKA);
        press(A);
        assert(g.page == AUDIENCE_PAGE && g.audience.mode == KEY_KEPT);
        mark("malkaPoints");
        press(X);
        assert(g.page == PLAY && g.p.tracked == Q_WINTER);
        next(WEST_FLUE, -WINTER_COURT, true);
    } else {
        press(SELECT);
        press(SHOT);
        press(SPRINT);
        assert(g.page == CONTENTS && g.index.leads);
        for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_WINTER; i++)
            press(DOWN);
        assert(g.index.ids[g.index.cursor] == Q_WINTER);
        mark("intoTheHouse");
        press(X);
        assert(g.page == PLAY && g.p.tracked == Q_WINTER);
        next(WHITE_ARCH, -ASHBANK, true);
        next(KILN_GATE, -KILN_YARD, true);
        next(IRON_STAIR, -FIRST_FURNACE, true);
        next(RELAY_STEPS, -RELAY_ROOM, false);
        next(BRASS_CRADLE, -WINTER_COURT, true);
    }
    divideHeat(old);
    look(0, 1, .067f);
    mark("redOrBlue");
    if (!old) {
        next(LOWER_RAIL, SIGNED_RAIL, false);
        mark("passTheRail");
        press(B);
    }
    for (int i = 0; i < 2; i++) {
        if (old)
            byGuard(i);
        else
            byCrew(i);
        next(i ? UPPER_RISE : LOWER_RISE, i ? -WINTER_TABLE : -UPPER_GEAR, true);
    }
    hearing(old);
    assert(!completed(&g.p, Q_WINTER));
    breakfast(old);
    assert(g.page == PLAY && g.p.area == FIELD && g.p.tracked == Q_WINTER);
    assert(g.p.gold == before.gold && g.p.xp == before.xp + (old ? 185 : 180));
    assert(g.p.audience == before.audience && g.p.furnace == before.furnace &&
           g.p.debt == before.debt);
    assert(completed(&g.p, Q_WINTER) && !palaceTask(&g.p, Q_WINTER));
    printf("Winter %x, %d XP, %d coins\n", g.p.palace, g.p.xp, g.p.gold);
}
