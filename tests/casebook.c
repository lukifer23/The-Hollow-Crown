#include "pilot.h"
#include <stdio.h>
#include <string.h>

// A pre-Whodunits traveler might already own the cottage, have told
// Quill, or earned the badge. Check *all* the invitations after the old
// list, in order, including the first one beyond two words of lead bits.
int caseNotice(void) {
    assert(g.index.leads && g.index.count > 0);
    const bool expected[] = {
        (g.p.flags & DEED) && !g.p.riverCase,
        (g.p.city & TOLD_QUILL) && !g.p.minuteCase,
        (g.p.hold & OWL_BADGE) && !g.p.trials,
        (g.p.flags & DEED) && !g.p.braid,
        g.p.lamps==LAMPS_KEPT && !g.p.thirdCup,
        curtainOpen(&g.p) && !g.p.curtain,
        schoolOpen(&g.p) && !g.p.school,
        (g.p.flags & ARMED) && (g.p.hold & OWL_BADGE) && !(g.p.hammer & (TALLA_SENT | HEARD_HAMMER)),
        ((g.p.calls & KNOT_DONE) || g.p.lamps == LAMPS_KEPT) && !g.p.thursday,
        g.p.lamps == LAMPS_KEPT && !g.p.passage,
        (g.p.passage & FIRST_VOYAGE) && !g.p.tallrain,
        (g.p.tallrain & FERRY_HOME) && !g.p.sundrift,
        (g.p.sundrift & GARDEN_FLOW) && !g.p.quay,
        (g.p.quay & BOAT_NAMED) && !g.p.farstep,
        (g.p.farstep & STEP_CHART) && !g.p.sleeve,
        (g.p.sleeve & NETTLE_SAILED) && !g.p.pearYard,
        (g.p.ember & ENTERED_EMBER) && !g.p.ashbank,
        (g.p.ashbank & BREAD_RISEN) && !g.p.bellows,
        (g.p.bellows & GREY_RETURN) && !g.p.debt,
        (g.p.debt & BILL_STRUCK) && !g.p.furnace,
        (g.p.furnace & WHEEL_BITS) && !g.p.audience,
        (g.p.audience & OATH_MADE) && !g.p.palace,
        (g.p.palace & DAWN_PLATE) && !g.p.watchfire && !g.p.whiteTrip,
        !(g.p.wheel & (MET_JEMIMA | BENT_RUSH | HEARD_SPIN | RIM_KIND)),
        (g.p.wheel & GOODS_IN) && !g.p.lid,
        !g.p.drove,
        yardOpen(&g.p) && !(g.p.convoy & DRIVER_NOTE),
        !g.p.parcels,
        !g.p.picnic,
        !g.p.lateCart,
        (g.p.lateCart & AVIS_HOME) && !g.p.roadLamps,
        (g.p.roadLamps & NIGHT_RUN) && !g.p.turn,
        (g.p.turn & PUBLIC_WAY) && !g.p.postscript,
    };
    _Static_assert(COUNT(expected) == QUEST_COUNT-Q_CASE, "Check new invitations on the old notice boards");
    int end = g.index.count;
    for (int i=COUNT(expected)-1; i>=0; --i) {
        int id=Q_CASE+i, n=0;
        for (int j=0; j<g.index.count; ++j)
            n += g.index.ids[j] == id;
        assert(n==expected[i]);
        if (expected[i]) {
            --end;
            assert(end >= 0 && g.index.ids[end] == id);
        }
    }
    return g.index.count-end;
}
static void visit(int site, const char *view) {
    assert(g.page == PLAY && g.p.area == sites[site].area);
    const Site *p = sites + site;
    strollTo(site);
    look(p->x, p->z, .10f);
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s (%d), got %d at %.2f %.2f\n", p->name, site, nearest(&g), g.p.x, g.p.z);
    assert(nearest(&g) == site);
    if (view)
        mark(view);
    press(A);
}
static void talkTo(int site, unsigned need, const char *view) {
    visit(site, NULL);
    // Personal news can get there first.
    for (int j = 0; j < 3 && !(g.p.riverCase & need); ++j) {
        assert(g.page == TALK);
        press(B);
        press(A);
    }
    assert(g.page == TALK && (g.p.riverCase & need));
    pauseSteps(38);
    mark(view);
    press(B);
    assert(g.page == PLAY && valid(&g.p));
}
static void inspect(int site, int id, const char *view) {
    visit(site, NULL);
    assert(g.page == TALK && riverHas(&g.p, id));
    pauseSteps(22);
    mark(view);
    press(B);
}
static void findNote(int id) {
    for (int i = 0; i < RIVER_NOTES && g.file.row != id; ++i)
        press(DOWN);
    assert(g.file.row == id);
}
static void linkNotes(int a, int b, int expect, const char *view) {
    assert(g.file.mode == FILE_NOTES);
    findNote(a);
    press(A);
    assert(g.file.mode == FILE_PAIR);
    findNote(b);
    if (a == PAPER_SUN)
        mark("twoAccounts");
    press(A);
    assert(g.file.mode == (expect ? FILE_PROOF : FILE_SHOW));
    assert(!expect || (g.p.riverCase & expect));
    if (view)
        mark(view);
    press(A);
}
static Cmd bridgeCommand(const FileView *f) {
    if (f->wind)
        return (Cmd){0};
    int side = f->counter ? plankReturn(f) : plankSide(f);
    int t = plankTime(f) - f->age;
    unsigned b = f->counter ? (f->counter == 26 ? X : 0) :
                 f->slow ? (t == 19 ? A : 0) : (t == 10 ? Y : 0);
    return (Cmd){.hit = b, .held = b | (side < 0 ? LEFT : side > 0 ? RIGHT : 0)};
}
static void playBridge(bool chase) {
    FileView *f = &g.file;
    assert(f->mode == FILE_LESSON && f->slow == chase);
    mark(chase ? "bridgeRules" : "swordRules");
    press(A);
    pauseSteps(6);
    press(SELECT);
    assert(f->pause);
    pauseSteps(18);
    press(START);
    for (int i = 0; i < 2000 && f->mode != FILE_RESULT; ++i) {
        if (chase) {
            if (f->point == 2 && f->age == 66 && !f->wind)
                mark("chalkStep");
        } else if (!f->wind) {
            if (f->point == 0 && f->age == 82)
                mark("highGuard");
            if (f->point == 1 && f->counter == 29)
                mark("stepBackAcross");
            if (f->point == 2 && f->age == 38)
                mark("falseTap");
            if (f->point == 2 && f->age == 109)
                mark("changeOfSide");
            if (f->point == 4 && f->second && f->age == 38)
                mark("secondStroke");
        }
        cmd(bridgeCommand(f));
    }
    assert(f->mode == FILE_RESULT && f->won && !f->strain && riverHas(&g.p, MENDED_BOOT));
    mark(chase ? "aBrassMoon" : "outOfFive");
}
static void journal(void) {
    press(SELECT);
    assert(g.page == BOOK);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_CASE; ++i)
        press(DOWN);
    assert(g.row == Q_CASE);
    mark("caseCard");
    press(Y);
    assert(g.page == CASE_PAGE && g.file.fromBook);
}
void caseWalk(bool fight) {
    if (g.p.area == HOME) {
        go(0, -3);
        use(LEAVE);
    }
    assert(riverOpen(&g.p) && g.page == PLAY && g.p.area == FIELD && !g.p.riverCase);
    resumeTrip();
    mark("backInBrindlewick");
    visit(RIVER_CASE, "blueAwning");
    assert(g.page == CASE_PAGE && g.file.mode == FILE_START);
    mark("washingInk");
    press(A);
    mark("sixPockets");
    press(X);
    assert(g.file.mode == FILE_SHOW);
    press(A);
    if (fight) {
        findNote(WET_TRACK);
        press(A);
        assert(g.page == PLAY && goal(&g)->site == WET_STEPS);
        inspect(WET_STEPS, WET_TRACK, "wetFootprints");
        unsigned first = g.p.riverCase;
        visit(WET_STEPS, NULL);
        assert(g.page == TALK && g.p.riverCase == first && !g.save);
        press(B);
        visit(HOUSE_DOOR, NULL);
        talkTo(DILLY, CASE_NOTE << DILLY_SAID, "sugarMold");
        leaveHouse(SWEET_HOUSE);
        inspect(SWEET_TRAY, SUGAR_KEY, "oneOnAStick");
    } else {
        press(B);
        inspect(DRY_KEY, PAPER_SUN, "inkStaysDry");
        talkTo(FATHOM, CASE_NOTE << MENDED_BOOT, "patchedHeel");
        trailTo(-12, 20); // Step back onto the bank before rounding the burrow.
    }
    talkTo(DACE, CASE_NOTE << DACE_SAID, "aWetPocket");
    if (fight) {
        visit(DACE, "practiceLine");
        assert(g.file.mode == FILE_PIER);
        press(A);
        playBridge(true);
        press(X);
        playBridge(false);
        press(B);
        inspect(DRY_KEY, PAPER_SUN, "inkStaysDry");
    } else {
        inspect(WET_STEPS, WET_TRACK, "wetFootprints");
        assert(!(g.p.riverCase & (CASE_STEP | CASE_SPAR)));
    }
    resumeTrip();
    journal();
    linkNotes(DACE_SAID, WET_TRACK, 0, "anotherLook");
    linkNotes(PAPER_SUN, DACE_SAID, CASE_KEY, "whatStayedDry");
    if (fight)
        linkNotes(DILLY_SAID, SUGAR_KEY, CASE_SWEET, "stickyTeeth");
    press(B);
    assert(g.page == BOOK);
    press(B);
    resumeTrip();
    assert((g.p.riverCase & CASE_KEY) && !(g.p.riverCase & CASE_ROUTE));
    if (fight) {
        visit(HOUSE_DOOR, NULL);
        talkTo(DILLY, CASE_BITE, "wholeBag");
        leaveHouse(SWEET_HOUSE);
    }
    visit(RIVER_CASE, NULL);
    linkNotes(WET_TRACK, MENDED_BOOT, CASE_ROUTE, "sameCrescent");
    press(X);
    assert(g.file.mode == FILE_MEET);
    pauseSteps(28);
    mark("chairsForThree");
    press(A);
    if (!fight)
        press(DOWN);
    press(A);
    assert(g.file.mode == FILE_SHOW && !(g.p.riverCase & CASE_TOLD));
    mark("noAccusations");
    press(A);
    press(X);
    press(A);
    press(UP);
    press(A);
    assert(g.file.mode == FILE_REASON && (g.p.riverCase & CASE_TOLD));
    press(B);
    resumeTrip();
    visit(RIVER_CASE, NULL);
    assert(g.file.mode == FILE_REASON && strstr(fileText(&g), "Tor did"));
    mark("notQuiteTheft");
    press(A);
    assert(torsDrawing(&g));
    mark("missingTooth");
    press(A);
    assert(g.file.mode == FILE_END);
    if (fight)
        press(DOWN);
    mark("roomForTor");
    int xp = g.p.xp;
    press(A);
    assert(completed(&g.p, Q_CASE) && g.p.xp == xp + 100 && !!(g.p.riverCase & CASE_CART) == fight);
    press(B);
    resumeTrip();
    visit(fight ? RIVER_CASE : DRY_KEY, "aTurnOfTheKey");
    assert(g.file.mode == FILE_EXHIBIT);
    press(X);
    pauseSteps(78);
    mark(fight ? "travellingRiver" : "twoBridges");
    pauseSteps(96);
    assert(g.file.age >= 170 && g.file.age < 180);
    mark("lookingOver");
    pauseSteps(187);
    assert(g.file.age < 30);
    press(X);
    assert(g.file.age < 5 && !g.save);
    press(B);
    visit(HOUSE_DOOR + TOR_HOUSE, NULL);
    talkTo(TOR_SITE, CASE_TOR, "bothBridges");
    leaveHouse(TOR_HOUSE);
    resumeTrip();
    visit(RIVER_CASE, NULL);
    press(A);
    assert(g.file.mode == FILE_NOTES && g.p.xp == xp + 100);
    press(B);
    assert(g.page == PLAY && valid(&g.p) && (g.p.riverCase & CASE_SEEN));
    puts("PASS The River in a Box, an interrupted explanation, the clockwork people and Tor");
}

void caseChecks(void) {
    Save p = {.flags = DEED};
    for (int i = 0; i < RIVER_NOTES; ++i)
        for (int j = 0; j < RIVER_NOTES; ++j) {
            int match = riverMatch(i, j);
            assert(match == riverMatch(j, i));
            if (match) {
                assert(i != j);
                p.riverCase = CASE_BEGUN | match | (CASE_NOTE << i) | (CASE_NOTE << j);
                assert(validCasebook(&p));
                p.riverCase ^= CASE_NOTE << i;
                assert(!validCasebook(&p));
            }
        }
    p.riverCase = CASE_MASK;
    assert(validCasebook(&p) && !riverHas(&p, -1) && !riverHas(&p, RIVER_NOTES));
    for (int i = 0; i < 32; ++i) {
        p.riverCase = CASE_BEGUN | (1u << i);
        assert(validCasebook(&p) == (i <= RIVER_NOTES));
    }
    // Test every single-bit loss from the complete case as well as
    // partial saves. Each deduction needs its own two surviving notes.
    for (int bit=0; bit<19; ++bit) {
        unsigned drop = 1u << bit;
        p.riverCase = CASE_MASK ^ drop;
        unsigned optional = CASE_CART|CASE_STEP|CASE_CLEAN|CASE_TOR|CASE_SEEN|CASE_BITE;
        assert(validCasebook(&p) == !!(optional & drop));
    }
    p.riverCase = CASE_MASK;
    p.flags = 0;
    assert(!validCasebook(&p));
    static Game a;
    a.p = (Save){.flags = DEED, .riverCase = CASE_BEGUN | (CASE_NOTE << DACE_SAID)};
    a.page = CASE_PAGE;
    for (int chase = 0; chase < 2; ++chase) {
        plankBegin(&a, chase);
        plankInput(&a, (Cmd){.hit = A});
        for (int i = 0; i < 700 && a.file.mode != FILE_RESULT; ++i)
            plankInput(&a, (Cmd){0});
        assert(!a.file.won && a.file.mode == FILE_RESULT && !riverHas(&a.p, MENDED_BOOT));
        plankInput(&a, (Cmd){.hit = A});
        plankInput(&a, (Cmd){.hit = A});
        FileView *f = &a.file;
        for (int i = 0; i < 2400 && f->mode != FILE_RESULT; ++i)
            plankInput(&a, bridgeCommand(f));
        assert(f->won && !f->strain && validCasebook(&a.p));
        a.p.riverCase = CASE_BEGUN | (CASE_NOTE << DACE_SAID);
    }
    puts("PASS six clues, bad deductions, missed blocks and both bridge lessons");
}
