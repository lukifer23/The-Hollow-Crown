#include "pilot.h"
#include "room.h"
#include <stdlib.h>

static void expose(int site, const char *name, bool retry) {
    assert(g.page == PLAY && nearest(&g) == site);
    int i = site - WATER_SIGHT;
    unsigned evidence = g.p.printer;
    press(A);
    assert(g.page == STAR_SCOPE && g.scope.image == i);
    if (retry) {
        press(A);
        press(A);
        assert(g.page == STAR_SCOPE && g.scope.help && g.scope.mistakes == 2);
        mark("missedMarks");
        press(B);
        assert(g.page == PLAY && evidence == g.p.printer);
        resumeTrip();
        assert(evidence == g.p.printer);
        press(A);
    }
    assert(!alignedSlide(&g.scope) && !g.scope.mistakes);
    mark(name);
    if (i == 0) {
        press(Y);
        mark("brassRings");
    }
    for (int j = 0; j < slides[i].turn; j++)
        press(X);
    for (int j = 0; j < abs(slides[i].x); j++)
        press(slides[i].x > 0 ? RIGHT : LEFT);
    for (int j = 0; j < abs(slides[i].y); j++)
        press(slides[i].y > 0 ? DOWN : UP);
    assert(alignedSlide(&g.scope));
    mark(i == 0 ? "silverFish" : i == 1 ? "twoBoots" : "aLetterForMe");
    press(A);
    assert(g.page == TALK && g.dialog == site && hasSlide(&g.p, i + 1));
    assert(!strcmp(g.msg, slides[i].caption));
    mark(i == 0 ? "cartSupper" : i == 1 ? "kettleCaption" : "threeStamps");
    press(B);
    resumeTrip();
    assert(hasSlide(&g.p, i + 1));
}

static void visitPress(bool secondTrip) {
    assert(g.p.area == HOURWELL);
    if (!secondTrip && g.p.tracked == Q_PRINTER)
        assert(goal(&g)->site == NIGHT_SHUTTER);
    go(-5.3f, -6);
    look(-12, -6, .064f);
    mark(secondTrip ? "shutterOpen" : "threeHoles");
    go(-10.68f, -6);
    use(NIGHT_SHUTTER);
    assert(g.p.area == NIGHT_ROOM && (g.p.printer & SAW_NURSERY));
    if (!secondTrip) {
        Save invalid = g.p;
        invalid.printer = 0;
        assert(!valid(&invalid));
        invalid.printer = SAW_NURSERY | TIDE_PRINT;
        assert(!valid(&invalid));
        invalid.printer |= BORROWED_GLASS | SKY_MODEL;
        assert(!valid(&invalid));
        invalid.printer |= RIDER_PRINT | (2 << FAVORITE_SHIFT);
        assert(!valid(&invalid));
        invalid.printer &= ~RIDER_PRINT;
        invalid.printer |= COAL_PRINT;
        if (g.p.flags & DEED)
            assert(valid(&invalid));
        else
            assert(!valid(&invalid));
    }
    if (!secondTrip) {
        resumeTrip();
        assert(g.p.area == NIGHT_ROOM && (g.p.printer == SAW_NURSERY));
        look(0, 6.5f, -.105f);
        pauseSteps(126);
        mark("printingHouse");
        press(SELECT);
        assert(g.page == BOOK && journalRow(&g.p, Q_PRINTER) >= 0);
        for (int k = 0; g.row != Q_PRINTER && k < QUEST_COUNT; k++)
            press(DOWN);
        assert(g.row == Q_PRINTER);
        mark("newShutter");
        press(A);
        assert(g.page == MAP);
        mark("nightPlan");
        press(A);
        if (g.p.tracked != Q_PRINTER) {
            press(SELECT);
            for (int k = 0; g.row != Q_PRINTER && k < QUEST_COUNT; k++)
                press(DOWN);
            press(X);
        }
        assert(g.page == PLAY && g.p.tracked == Q_PRINTER && goal(&g)->site == NIGHT_PRESS);
        go(-6, -5.55f);
        look(-6, -4, -.31f);
        mark("ribbonDesk");
        press(A);
        assert(g.page == TALK && (g.p.printer & READ_PLANS) && strstr(g.msg, "packed the stars"));
        mark("littleBoots");
        press(B);
        go(-3.62f, -5.74f);
        go(0, -2.7f);
        look(0, 6.5f, -.227f);
        mark("suspendedSky");
    }
    int xp = g.p.xp;
    go(0, 4.74f);
    press(A);
    assert(g.page == TALK && (g.p.printer & BORROWED_GLASS));
    mark(secondTrip ? "pocketLantern" : "borrowGlass");
    if (secondTrip) {
        assert(completed(&g.p, Q_PRINTER) && hasSlide(&g.p, 0) && g.p.xp == xp + 45);
        assert(strstr(g.msg, (g.p.keeper & SOUND_HORN) ? "snail" : "wing"));
    } else {
        assert(!knownDesign(&g.p, NIGHT_GLASS) && g.p.xp == xp && !completed(&g.p, Q_PRINTER));
        assert(!placedAt(&g.p, NIGHT_GLASS));
    }
    press(B);
    use(NIGHT_PRESS);
    assert(g.p.xp == xp + (secondTrip ? 45 : 0));
    resumeTrip();
    assert(goal(&g)->site == NIGHT_EXIT);
    go(0, -11.64f);
    use(NIGHT_EXIT);
    assert(g.p.area == HOURWELL);
}

static void visitHouses(bool east) {
    assert(g.p.area == HOURWELL && goal(&g)->site == WELL_RETURN);
    go(0, -12.88f);
    use(WELL_RETURN);
    assert(goal(&g)->site == DIAL_RETURN);
    go(4.2f, 10);
    go(4.2f, -10);
    go(0, -16.1f);
    use(DIAL_RETURN);
    assert(g.p.area == ORRERY && goal(&g)->site == SKY_WEST);
    go(east ? 5 : -5, 7.9f);
    look(0, -.45f, -.16f);
    mark("fromBalcony");
    if (east) {
        go(12.55f, -4);
        use(SKY_EAST);
        assert(goal(&g)->site == FIRE_SIGHT);
        go(-6.12f, -11.34f);
        look(-5.41f, -15.91f, .217f);
        mark("sootDrawer");
        go(-5.4f, -14.13f);
        int glass = g.p.glass, coins = g.p.gold;
        use(CHIMNEY_SHELF);
        assert(g.p.glass == glass + 1 && g.p.gold == coins + 4 && findEmpty(&g.p, CHIMNEY_SHELF));
        go(-9, -10.71f);
        go(-10, 6.89f);
        look(-10, 12.6f, -.24f);
        go(-10, 10.3f);
        mark("smokeStand");
        expose(FIRE_SIGHT, "glassKettle", true);
        assert(goal(&g)->site == RISE_HATCH);
        go(-10, 8);
        go(0, 9.1f);
        go(0, 14.62f);
        use(RISE_HATCH);
    } else {
        go(-12.84f, -4);
        use(SKY_WEST);
        assert(goal(&g)->site == WATER_SIGHT);
        go(8.15f, -4.4f);
        go(-4.5f, 5);
        go(-5.17f, 7.71f);
        look(-10, 10, -.24f);
        mark("waterStand");
        go(-9, 9.15f);
        expose(WATER_SIGHT, "lostFish", true);
        assert(goal(&g)->site == TIDE_HATCH);
        go(0, 12.91f);
        use(TIDE_HATCH);
    }
    assert(g.p.area == POST_LOFT && goal(&g)->site == POST_SIGHT);
    go(0, -4);
    go(0, 4.1f);
    look(7, 4.8f, -.123f);
    mark("mailStand");
    go(5.64f, 4.5f);
    expose(POST_SIGHT, "looseWings", false);
    assert(goal(&g)->site == LOFT_LEFT && picturesMade(&g.p) == 2);
    go(0, 4.1f);
    go(0, -4.2f);
    go(-9.22f, -6);
    use(LOFT_LEFT);
    assert(goal(&g)->site == TIDE_OUT);
    if (east) {
        go(-8.98f, 10);
        expose(WATER_SIGHT, "lostFish", false);
        assert(picturesMade(&g.p) == 3);
    }
    if (east) {
        assert(findReady(&g.p, SIEVE));
        go(-4.1f, 8.63f);
        go(5.84f, 8.03f);
        look(10.29f, 7.04f, .274f);
        mark("glassSieve");
        go(8.61f, 7.02f);
        int glass = g.p.glass;
        use(SIEVE);
        assert(g.p.glass == glass + 2 && findEmpty(&g.p, SIEVE));
    }
    go(8.5f, 1.9f);
    go(11.74f, -10);
    use(TIDE_OUT);
    assert(goal(&g)->site == SKY_DIAL);
    go(-5, 7.5f);
    go(0, 11);
    press(A);
    assert(skyPass(&g));
    press(Y);
    assert(goal(&g)->site == WELL_GATE);
    go(4.2f, -10);
    go(4.2f, 10);
    go(0, 16.1f);
    use(WELL_GATE);
    assert(g.p.area == HOURWELL && goal(&g)->site == NIGHT_SHUTTER);
}

void nightWalk(bool returning) {
    if (!returning) {
        vesperWalk();
        assert(hasPage(availableLeads(&g.p), Q_PRINTER) && journalRow(&g.p, Q_PRINTER) < 0);
        go(446.56f, -43);
    } else {
        assert(g.p.area == FIELD && g.p.tracked == Q_PRINTER);
        seek(COURT_LIFT, NULL);
    }
    use(COURT_LIFT);
    assert(g.p.area == HOURWELL && !g.p.printer);
    visitPress(false);
    visitHouses(!returning);
    visitPress(true);
    if (!returning) {
        go(-2.39f, -6);
        go(9.6f, -5.4f);
        go(9.56f, 6.24f);
        look(12.08f, 8.31f, .042f);
        mark("fareCord");
        go(10.01f, 7.99f);
        int gold = g.p.gold;
        assert(nearest(&g) == FERRY_PURSE);
        press(A);
        assert(g.page == TALK && strstr(g.msg, "wing"));
        mark("wingFare");
        press(A);
        resumeTrip();
        assert(g.p.gold == gold + 12 && g.p.recovered[FIND_PASSAGE] == 192 &&
               g.p.recovered[FIND_FILTER] == 2 && g.p.recovered[FIND_SOOT] == 65 &&
               hasBrace(&g.p) && g.p.recovered[FIND_HEM] == 144);
        go(9.5f, -3.3f);
        puts("PASS wing fare, glass sieve, soot drawer, loose shield and fallen standard across "
             "both records");
    }
    assert(g.p.area == HOURWELL && completed(&g.p, Q_PRINTER));
    go(10.6f, -6);
    use(WELL_LIFT);
    assert(g.p.area == FIELD && hasSlide(&g.p, 0) && (knownDesign(&g.p, NIGHT_GLASS) == returning));
    resumeTrip();
    if (!returning) {
        assert(g.p.xp == 292 && g.p.printer == 127 && g.p.keeper == (KEEPER_BITS & ~SOUND_HORN));
        puts("PASS night printer, west shutter, three plates, hints, retreat, revision and pocket "
             "sky");
    }
}

void skyFromHome(bool all) {
    if (!all) {
        init(&g);
        assert(g.slotState[0] == SLOT_READY);
        press(A);
        assert(g.p.area == HOME && g.p.xp == 1769 && !g.p.printer);
    }
    unsigned old = g.p.keeper;
    int xp = g.p.xp;
    assert(g.p.area == HOME && (old & SOUND_HORN));
    assert(journalRow(&g.p, Q_PRINTER) < 0);
    press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads && g.index.count == (all ? 2 : 3) + sidesOpen(&g.p) + caseNotice() &&
           g.index.ids[g.index.count - 1 - caseNotice()] == Q_KNOCK);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_PRINTER; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_PRINTER);
    mark("fenShutter");
    press(X);
    assert(g.p.tracked == Q_PRINTER && hasLead(&g.p, Q_PRINTER) && !g.p.printer);
    go(0, -3);
    use(LEAVE);
    nightWalk(true);
    assert(g.p.keeper == old && g.p.xp == xp + 45 && picturesMade(&g.p) == 2);
    if (all) {
        press(SELECT);
        press(SHOT);
        StoryPages open = joinPages(onePage(Q_KNOCK), joinPages(onePage(Q_CASE), joinPages(onePage(Q_POCKETS), onePage(Q_THIRD))));
        assert(g.p.lamps == LAMPS_KEPT && !g.p.thursday);
        addPage(&open, Q_THURSDAY);
        assert(!g.p.passage);
        addPage(&open, Q_VOYAGE);
        addPage(&open, Q_WHEEL);
        addPage(&open, Q_TEETH);
        addPage(&open, Q_ADDRESS);
        addPage(&open, Q_BUTTON);
        addPage(&open, Q_LAST_CART);
        assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_KNOCK &&
               samePages(g.index.missing, open));
        mark("allThirtyFive");
        press(B);
        press(X);
        assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "Bellbough"));
        press(B);
    }
    findCottage("glassHome");
    displaySky();
    assert(g.p.area == HOME && favoriteSlide(&g.p) == 3 && g.p.keeper == old && g.p.xp == xp + 45);
    puts("PASS two exposures, horn and desk slides, saved favorite and third still available");
}
