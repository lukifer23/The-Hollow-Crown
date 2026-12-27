#include "pilot.h"
#include "conversations.h"
#include <stdlib.h>

static void mode(int want) {
    if (g.page != QUAY_PAGE || g.quay.mode != want || !valid(&g.p))
        fprintf(stderr, "Trestle wanted %d, got %d/%d by %d, bits %x, area %d. %s\n", want, g.page,
                g.quay.mode, nearest(&g), g.p.quay, g.p.area, g.msg);
    assert(g.page == QUAY_PAGE && g.quay.mode == want && valid(&g.p));
}
static void atPier(int site) {
    assert(g.page == PLAY && g.p.area == sites[site].area);
    strollTo(site);
    assert(nearest(&g) == site);
    press(A);
}
static void persist(void) {
    unsigned k = g.p.quay;
    int xp = g.p.xp, coins = g.p.gold;
    resumeTrip();
    assert(g.p.quay == k && g.p.xp == xp && g.p.gold == coins && validQuay(&g.p));
}
static void checkNote(int row) {
    if (g.page != CASE_PAGE || g.file.kind != SLIP_FILE || g.file.mode != FILE_NOTES)
        fprintf(stderr, "Expected Trestle note %d, page %d, bits %x, near %d\n", row, g.page,
                g.p.quay, nearest(&g));
    assert(g.page == CASE_PAGE && g.file.kind == SLIP_FILE && g.file.mode == FILE_NOTES);
    assert(g.file.row == row && (g.p.quay & (CASE_NOTE << row)));
    press(B);
    assert(g.page == PLAY);
}
static void findSlip(int row) {
    atPier(slipNotes[row].site);
    if (row == BRASS_GUIDES)
        press(X);
    checkNote(row);
}
static void pin(int row) {
    for (int n = 0; n < SLIP_NOTES && g.file.row != row; ++n)
        press(DOWN);
    assert(g.file.row == row);
    press(A);
}
static void compare(int a, int b, int bit) {
    pin(a);
    assert(g.file.mode == FILE_PAIR);
    pin(b);
    if (bit)
        assert(g.file.mode == FILE_PROOF && (g.p.quay & bit));
    else
        assert(g.file.mode == FILE_SHOW && !(g.p.quay & QUAY_LINKS));
    press(A);
    assert(g.file.mode == FILE_NOTES);
}
static void bell(bool high, const char *view) {
    assert(!!(g.p.quay & FLOOD_UP) != high);
    atPier(TIDE_BELL);
    mode(QUAY_WATCH);
    press(A);
    mode(QUAY_CHANGE);
    assert(!!(g.p.quay & FLOOD_UP) == high);
    for (int n = 0; n < 130 && g.page == QUAY_PAGE; n++) {
        if (n == 54 && view)
            mark(view);
        cmd((Cmd){0});
    }
    assert(g.page == PLAY && valid(&g.p));
}
static void notes(bool late) {
    if (late) {
        // The order and the first tide are deliberately reversed. This
        // investigator needs neither Netty's statement nor the paper.
        findSlip(BLUE_CHALK);
        findSlip(BRASS_GUIDES);
        bell(true, NULL);
        findSlip(FIRST_SHAVING);
        bell(false, "lowTrestle");
        findSlip(BENT_NAIL);
    } else {
        findSlip(POST_KNOCK);
        findSlip(BENT_NAIL);
        findSlip(FIRST_SHAVING);
        bell(true, "highTrestle");
        findSlip(EAST_PAPER);
        assert(!(g.p.quay & (CASE_NOTE << BLUE_CHALK)));
    }
    assert(quayPairable(&g.p) && !quayReady(&g.p));
    persist();
    press(SELECT);
    assert(g.page == BOOK && g.bookTab == QUESTS);
    for (int n = 0; n < QUEST_COUNT && g.row != Q_TRESTLE; n++)
        press(DOWN);
    assert(g.row == Q_TRESTLE);
    mark("aDoorMissing");
    press(Y);
    assert(g.page == CASE_PAGE && g.file.kind == SLIP_FILE && g.file.fromBook);
    compare(FIRST_SHAVING, late ? BLUE_CHALK : EAST_PAPER, 0);
    compare(BENT_NAIL, FIRST_SHAVING, WEST_PRINT);
    press(X);
    assert(g.file.mode == FILE_SHOW && !(g.p.quay & HOUSE_THEORY));
    press(A);
    if (late)
        compare(BRASS_GUIDES, BLUE_CHALK, SHOE_PRINT);
    else
        compare(POST_KNOCK, EAST_PAPER, EAST_PRINT);
    assert(quayReady(&g.p) && __builtin_popcount((g.p.quay >> 1) & CASE_NOTES) == 4);
    mark("theTwoSlips");
    press(X);
    assert(g.file.mode == FILE_NAME);
    press(A);
    assert(g.file.mode == FILE_SHOW && !(g.p.quay & HOUSE_THEORY));
    press(A);
    press(X);
    press(LEFT);
    mark("whatMoved");
    press(A);
    assert(g.p.quay & HOUSE_THEORY);
    press(B);
    press(B);
    assert(g.page == BOOK);
    press(B);
    persist();
}
static void redThread(bool late) {
    int coins = g.p.gold, price = ribbonCost(&g.p);
    atPier(VENN);
    mode(QUAY_SHOP);
    press(A);
    mode(QUAY_PAY);
    mark("aBunBox");
    press(B);
    mode(QUAY_SHOP);
    assert(!(g.p.quay & RED_THREAD) && g.p.gold == coins);
    press(A);
    press(A);
    if (late)
        assert((g.p.quay & COUNTER_THREAD) && !!(g.p.quay & THREAD_PAID) == !!price &&
               g.p.gold == coins - price);
    else {
        mode(QUAY_PAY);
        assert(!coins && g.quay.text && !g.p.gold);
        press(B);
        press(B);
        atPier(BUNTING);
        mode(QUAY_LOFT);
        press(A);
        assert(!(g.p.quay & COUNTER_THREAD));
    }
    assert(g.p.quay & RED_THREAD);
    persist();
}
static void delivery(bool late) {
    int from = late ? EBB_SLIP : FLOOD_SLIP, to = late ? FLOOD_SLIP : EBB_SLIP;
    assert(loadedSlip(&g.p) == from);
    if (!late) {
        atPier(from);
        mode(QUAY_TIE);
        press(RIGHT);
        press(A);
        bell(false, "ringStayed");
        assert(ribbonSlip(&g.p) == from && loadedSlip(&g.p) == to);
        atPier(from);
        mode(QUAY_KNOT);
        mark("anEmptyRing");
        unsigned k = g.p.quay;
        press(X);
        assert(k == g.p.quay && g.page == QUAY_PAGE);
        press(A);
        assert((g.p.quay & RED_THREAD) && !(g.p.quay & TEST_MARK));
        bell(true, NULL);
    }
    atPier(from);
    mode(QUAY_TIE);
    mark("aRedThread");
    press(A);
    assert((g.p.quay & MARK_DOOR) && ribbonSlip(&g.p) == from);
    atPier(PILE_PIER);
    press(A);
    assert(g.p.area == SHIP_DECK && goal(&g)->site == TOWN_FLAG);
    persist();
    atPier(TOWN_FLAG);
    press(A);
    assert(g.p.area == TRESTLE && goal(&g)->site == TIDE_BELL);
    bell(late, "bowOnTheMove");
    persist();
    assert(ribbonSlip(&g.p) == to && goal(&g)->site == to);
    atPier(to);
    mode(QUAY_ROLL);
    mark("aDryRoll");
    press(B);
    assert(!(g.p.quay & NAMES_DRY));
    press(A);
    press(A);
    assert((g.p.quay & NAMES_DRY) && !(g.p.quay & TEST_MARK));
    assert(goal(&g)->site == SHIP_NAMES);
    persist();
}
static void threeLines(bool late) {
    atPier(SHIP_NAMES);
    mode(QUAY_LAUNCH);
    press(X);
    mode(QUAY_CAST);
    if (!late) {
        press(A);
        for (int i = 0; i < ROPE_FLIGHT; i++)
            cmd((Cmd){0});
        assert(g.quay.miss && g.quay.text);
        press(A);
        press(X);
        assert(g.quay.hold);
    }
    for (int i = 0; i < 3; i++) {
        Quaybook *s = &g.quay;
        mode(QUAY_CAST);
        assert(s->lane == i && !s->text);
        // Read the direction of the moving rowlock and lead it by a
        // throw. A still skiff only needs the crosswind correction.
        int ahead = s->hold ? 0 : ROPE_FLIGHT;
        int wind = sideWind(s, g.p.quay & FLOOD_UP);
        for (int n = 0; n < ROW_TICKS; n++) {
            int diff = rowlock(s, ahead) - wind - s->aim * PLANK_SPAN;
            if (abs(diff) <= 35)
                break;
            press(diff > 0 ? RIGHT : LEFT);
        }
        assert(abs(rowlock(s, ahead) - wind - s->aim * PLANK_SPAN) <= 35);
        if (i == 1)
            mark("onePlankLeft");
        press(A);
        for (int j = 0; j < ROPE_FLIGHT; j++) {
            if (i == 2 && j == 13)
                mark("throwAhead");
            cmd((Cmd){0});
        }
        if (i < 2) {
            assert(s->text == 1);
            press(A);
        }
    }
    mode(QUAY_LANDED);
    assert((g.p.quay & LINE_HAND) && !!(g.p.quay & LINE_STAR) == late);
    mark("allThreeLines");
    press(A);
}
static void finishBoat(bool late) {
    atPier(SHIP_NAMES);
    mode(QUAY_CHOOSE);
    if (late)
        press(RIGHT);
    press(A);
    mode(QUAY_CHECK);
    press(B);
    assert(!completed(&g.p, Q_TRESTLE) && g.quay.row == late);
    press(A);
    press(A);
    mode(QUAY_LAUNCH);
    assert((g.p.quay & BOAT_NAMED) == (late ? NAME_OARS : NAME_PROW));
    mark(late ? "aNameToEachOar" : "oneLongName");
    press(A);
    persist();
    assert(completed(&g.p, Q_TRESTLE));
    // The second witness remains available after a four-note verdict.
    if (late)
        findSlip(POST_KNOCK);
    atPier(NETTY);
    assert(g.page == TALK && (g.p.quay & NETTY_ROUND));
    mark("oneLessDoor");
    sayGoodbye();
    atPier(VENN);
    mode(QUAY_SEW);
    mark("aWindTail");
    press(A);
    assert(g.p.quay & PENNANT_ON);
    persist();
    atPier(VENN);
    press(A);
    assert(!(g.p.quay & PENNANT_ON) && (g.p.quay & PENNANT_SEWN));
    if (late) {
        atPier(VENN);
        press(A);
    }
    threeLines(late);
    int xp = g.p.xp;
    persist();
    atPier(SHIP_NAMES);
    press(X);
    press(A);
    press(B);
    assert(g.page == PLAY && g.p.xp == xp && !(g.p.quay & TEST_MARK));
    atPier(PILE_PIER);
    press(A);
    atPier(SHIP_PLUM);
    assert(g.page == TALK && (g.p.quay & PLUM_LOG));
    sayGoodbye();
    atPier(SHIP_STERN);
    press(A);
    assert(g.p.area == FIELD && g.page == PLAY);
    persist();
}
void quayWalk(bool late) {
    int xp = g.p.xp, coins = g.p.gold;
    unsigned garden = g.p.sundrift;
    assert(!g.p.quay && quayOpen(&g.p) && valid(&g.p));
    press(SELECT);
    assert(g.page == BOOK && journalRow(&g.p, Q_TRESTLE) < 0);
    press(SPRINT);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_TRESTLE; i++)
        press(UP);
    assert(g.page == CONTENTS && g.index.ids[g.index.cursor] == Q_TRESTLE);
    mark("aPaperBoat");
    press(X);
    persist();
    assert(hasLead(&g.p, Q_TRESTLE) && goal(&g)->site == SALT_TENDER);
    atPier(SALT_TENDER);
    press(A);
    assert(goal(&g)->site == TOWN_FLAG);
    atPier(TOWN_FLAG);
    mode(QUAY_OUT);
    mark("bluePennant");
    press(B);
    assert(!g.p.quay);
    press(A);
    press(A);
    assert(g.p.area == TRESTLE && g.p.tracked == Q_TRESTLE && goal(&g)->site == NETTY);
    mark("trestle");
    notes(late);
    redThread(late);
    delivery(late);
    finishBoat(late);
    assert(g.p.xp == xp + 125 && g.p.gold == coins - (late ? ribbonCost(&g.p) : 0) &&
           g.p.sundrift == garden);
    printf("PASS Trestle bits %x after garden %x. XP %d coins %d\n", g.p.quay, g.p.sundrift, g.p.xp,
           g.p.gold);
}
void quayChecks(void) {
    // All combinations of acquired evidence and links, including all
    // possible wrong pairs. Owning four unrelated notes isn't a theory.
    Save p = {.area = TRESTLE, .sundrift = SUN_GARDEN};
    int ready = 0;
    for (int notes = 0; notes <= CASE_NOTES; notes++)
        for (int mask = 0; mask < 8; mask++) {
            p.quay = CASE_BEGUN | (notes * CASE_NOTE) | (mask * CASE_ROUTE);
            unsigned have =
                ((notes & 9) == 9) | (((notes & 6) == 6) << 1) | (((notes & 48) == 48) << 2);
            assert(validQuay(&p) == !(mask & ~have));
            assert(quayPairable(&p) == (__builtin_popcount(have) >= 2));
            p.quay |= HOUSE_THEORY;
            bool ok = !(mask & ~have) && __builtin_popcount((unsigned)mask) >= 2;
            assert(validQuay(&p) == ok);
            ready += ok;
        }
    assert(ready == 13);
    for (int a = 0; a < SLIP_NOTES; a++)
        for (int b = 0; b < SLIP_NOTES; b++)
            assert(quayMatch(a, b) == quayMatch(b, a) &&
                   !!quayMatch(a, b) == (a != b && ((a < 4 && a + b == 3) || (a >= 4 && b >= 4))));
    p.quay = CASE_BEGUN | (CASE_NOTE * CASE_NOTES) | QUAY_LINKS | HOUSE_THEORY | RED_THREAD;
    for (int tide = 0; tide < 2; tide++)
        for (int from = 0; from < 2; from++)
            for (int door = 0; door < 2; door++) {
                Save a = p;
                a.quay |= (door ? MARK_DOOR : MARK_RING) | (from ? MARKED_EAST : 0) |
                          (tide ? FLOOD_UP : 0);
                assert(validQuay(&a) &&
                       ribbonSlip(&a) == ((door ? tide : from) ? FLOOD_SLIP : EBB_SLIP));
                a.quay |= NAMES_DRY;
                assert(!validQuay(&a));
            }
    for (int i = 0; i < 3; i++)
        for (int high = 0; high < 2; high++)
            for (int t = 0; t < ROW_TICKS; t++) {
                Quaybook s = {.tick = t, .lane = i};
                int x = rowlock(&s, ROPE_FLIGHT) - sideWind(&s, high);
                assert(abs(x) <= MAX_AIM * PLANK_SPAN);
                assert(rowlock(&s, 0) == rowlock(&s, ROW_TICKS));
                assert(abs(rowlock(&s, 0) - rowlock(&s, 1)) <= 5);
            }
    printf("PASS 512 sets of notes and matches, both tides, both knots and 5040 wind and motion "
           "samples\n");
}
