#include "pilot.h"
#include <string.h>

// Try every two-pair solution, including one in which the bellkeeper
// and the secretary have never been met. The bell can be tested first.
static void pressGlass(Game *t, unsigned key) {
    Cmd in = {.hit = key, .held = key};
    assert(t->page == CASE_PAGE || t->page == ABBEY_PAGE);
    if (t->page == CASE_PAGE)
        fileInput(t, in);
    else
        abbeyInput(t, in);
    assert(validDebt(&t->p));
}

static void passDoor(Game *t, int door, int target) {
    assert(t->page == PLAY && t->p.area == sites[door].area);
    assert(!abbeyVisit(t, door));
    assert(t->p.area == target && t->page == PLAY && validDebt(&t->p));
    assert(!solid(target, t->p.x, t->p.z, .36f));
}

static void tryGlass(Game *t, int site, int mode, int n, int step) {
    unsigned kept = t->p.debt;
    assert(!abbeyVisit(t, site) && t->page == ABBEY_PAGE && t->abbey.mode == mode);
    assert(t->abbey.row == pipeSetting(kept, step));
    pressGlass(t, Y);
    assert(t->abbey.advice);
    pressGlass(t, LEFT);
    pressGlass(t, B);
    assert(t->page == PLAY && t->p.debt == kept);
    assert(!abbeyVisit(t, site));
    for (int i = 0; i < 4 && t->abbey.row != n; ++i)
        pressGlass(t, RIGHT);
    pressGlass(t, A);
    assert(t->page == PLAY && pipeSetting(t->p.debt, step) == n);
}

static void pointTo(Game *t, int leaf) {
    for (int i = 0; i < BELL_LEAVES && t->file.row != leaf; ++i)
        pressGlass(t, DOWN);
    assert(t->file.row == leaf);
}

static void putTogether(Game *t, int first, int second, int result) {
    assert(t->page == CASE_PAGE && t->file.kind == DEBT_FILE && t->file.mode == FILE_NOTES);
    unsigned k = t->p.debt;
    pointTo(t, first);
    pressGlass(t, A);
    assert(t->file.mode == FILE_PAIR);
    pointTo(t, second);
    pressGlass(t, A);
    assert(t->file.mode == (result ? FILE_PROOF : FILE_SHOW));
    assert(t->p.debt == (k | (unsigned)result));
    pressGlass(t, A);
    assert(t->file.mode == FILE_NOTES);
}

static void examine(Game *t, int site, int leaf) {
    const char *line = abbeyVisit(t, site);
    if (site == MINCE || site == SIVREN)
        assert(line && *line && t->page == PLAY);
    else {
        assert(!line && t->page == ABBEY_PAGE && t->abbey.mode == ABBEY_EVIDENCE);
        assert(t->abbey.site == site && t->abbey.row == leaf);
        pressGlass(t, A);
        assert(t->page == CASE_PAGE && t->file.row == leaf);
        pressGlass(t, B);
    }
    assert(t->page == PLAY && (t->p.debt & (CASE_NOTE << leaf)) && validDebt(&t->p));
}

static void theory(Game *t, int skip, bool reverse) {
    const int pair[][3] = {{LEVY_LEAF, SEAL_LEAF, DEBT_FIRE},
                           {MOUSE_LEAF, KEEPER_LEAF, DEBT_PEAL},
                           {TEXT_LEAF, MAP_LEAF, DEBT_PIPE}};
    assert(t->p.area == KILN_YARD && !(t->p.debt & DEBT_LINKS));
    if (skip != 0) {
        examine(t, SEALED_KILN, SEAL_LEAF);
        examine(t, ACCOUNT_BOOK, LEVY_LEAF);
    }
    if (skip != 1) {
        examine(t, MINCE, MOUSE_LEAF);
        examine(t, SIVREN, KEEPER_LEAF);
    }
    if (skip != 2) {
        passDoor(t, ABBEY_STAIR, GLASS_ABBEY);
        examine(t, BATH_TAP, TEXT_LEAF);
        assert(abbeyVisit(t, FROSTED_MAP) && !(t->p.debt & (CASE_NOTE << MAP_LEAF)));
        assert(!abbeyVisit(t, BATH_TAP));
        examine(t, FROSTED_MAP, MAP_LEAF);
        passDoor(t, ABBEY_STREET, KILN_YARD);
    }
    assert(__builtin_popcount(t->p.debt & (CASE_NOTE * CASE_NOTES)) == 4);
    assert(!abbeyVisit(t, DEBT_BENCH));
    int a = (skip + 1 + reverse) % 3, b = (skip + 2 - reverse) % 3;
    putTogether(t, pair[a][0], pair[b][1], 0);
    putTogether(t, pair[a][reverse], pair[a][!reverse], pair[a][2]);
    pressGlass(t, X);
    assert(t->file.mode == FILE_SHOW && !(t->p.debt & DEBT_THEORY));
    pressGlass(t, B);
    putTogether(t, pair[b][reverse], pair[b][!reverse], pair[b][2]);
    putTogether(t, pair[b][!reverse], pair[b][reverse], pair[b][2]);
    for (int i = 0; i < 3; i++) {
        pressGlass(t, X);
        assert(t->file.mode == FILE_NAME);
        if (i == 1)
            pressGlass(t, LEFT);
        if (i == 2)
            pressGlass(t, RIGHT);
        pressGlass(t, A);
        assert(!!(t->p.debt & DEBT_THEORY) == (i == 2));
        pressGlass(t, A);
    }
    pressGlass(t, B);
    assert(t->page == PLAY);
}

static void weigh(Game *t, bool shortWay) {
    passDoor(t, ABBEY_STAIR, GLASS_ABBEY);
    assert(abbeyVisit(t, ROSE_DOWN) && t->p.area == GLASS_ABBEY);
    if (shortWay) {
        tryGlass(t, ROSE_LOCK, ABBEY_ROSE, 2, ROSE_STEP);
        assert(abbeyVisit(t, ROSE_DOWN));
        tryGlass(t, ROSE_LOCK, ABBEY_ROSE, 3, ROSE_STEP);
        assert(t->p.debt & ROSE_UNLATCHED);
        passDoor(t, ROSE_DOWN, SOUNDING_WELL);
        assert(!(t->p.debt & UP_TO_PRISM));
    } else {
        passDoor(t, WINDOW_STAIR, CHOIR_LOFT);
        tryGlass(t, LEAD_PRISM, ABBEY_PRISM, 3, PRISM_STEP);
        passDoor(t, WET_STAIR, SOUNDING_WELL);
        assert(abbeyVisit(t, ROSE_UP) && abbeyVisit(t, WELL_BEAM));
        Game lit = *t;
        lit.p.deep |= KNOWS_GLOW;
        assert(!abbeyVisit(&lit, WELL_BEAM) && pipeSetting(lit.p.debt, PRISM_STEP) == 1);
        assert(!lit.p.xp);
        passDoor(t, CISTERN_STAIR, CHOIR_LOFT);
        tryGlass(t, LEAD_PRISM, ABBEY_PRISM, 1, PRISM_STEP);
        passDoor(t, WET_STAIR, SOUNDING_WELL);
    }
    assert(!abbeyVisit(t, WEIGHING_BELL) && t->abbey.mode == ABBEY_WRONG);
    pressGlass(t, A);
    assert(!t->p.xp);
    tryGlass(t, FORK_SLUICE, ABBEY_GATE, 2, GUTTER_STEP);
    for (int n = 0; n < 2; n++) {
        assert(!abbeyVisit(t, WEIGHING_BELL) && t->abbey.mode == ABBEY_PROOF);
        pressGlass(t, B);
        assert(t->p.xp == 45 * n);
        assert(!abbeyVisit(t, WEIGHING_BELL));
        pressGlass(t, A);
        assert(t->p.xp == 45 && t->abbey.row == 1 && (t->p.debt & WEIGHED_DROP));
        pressGlass(t, A);
        assert(t->page == PLAY && t->p.xp == 45);
    }
    if (shortWay)
        passDoor(t, ROSE_UP, GLASS_ABBEY);
    else {
        passDoor(t, CISTERN_STAIR, CHOIR_LOFT);
        passDoor(t, LOFT_RETURN, GLASS_ABBEY);
    }
    passDoor(t, ABBEY_STREET, KILN_YARD);
}

void abbeyChecks(void) {
    Game seed = {
        .page = PLAY,
        .p = {.hp = 100, .area = ASHBANK, .ember = ENTERED_EMBER, .ashbank = BREAD_DELIVERED}};
    assert(!debtOpen(&seed.p) && abbeyVisit(&seed, KILN_GATE) && !seed.p.debt);
    seed.p.bellows = GREY_DELIVERED;
    assert(debtOpen(&seed.p) && validBellows(&seed.p));
    passDoor(&seed, KILN_GATE, KILN_YARD);
    assert(debtTask(&seed.p, Q_DEBT)->site == SIVREN);
    unsigned impossible[] = {0,
                             DEBT_LINKS,
                             DEBT_THEORY,
                             BILL_STRUCK,
                             WEIGHED_DROP,
                             ALL_THE_NAMES,
                             UP_TO_PRISM,
                             ROSE_UNLATCHED,
                             3 * ROSE_STEP,
                             ENTERED_NAVE | PANE_CLEAR,
                             ENTERED_NAVE | AT_THE_WELL,
                             MOUSE_SUPPER,
                             1u << 27};
    for (int n = 0; n < COUNT(impossible); ++n) {
        Save p = seed.p;
        p.debt = impossible[n] ? CASE_BEGUN | impossible[n] : 0;
        assert(!validDebt(&p));
    }
    for (int skip = 0; skip < 3; ++skip)
        for (int variant = 0; variant < 8; ++variant) {
            Game t = seed;
            bool first = variant & 1, rose = variant & 2, names = variant & 4;
            if (first)
                weigh(&t, rose);
            theory(&t, skip, rose);
            if (!first) {
                assert(abbeyVisit(&t, DEBT_BENCH) && !t.p.xp);
                weigh(&t, rose);
            }
            assert(debtTask(&t.p, Q_DEBT)->site == DEBT_BENCH);
            unsigned prior = t.p.debt;
            assert(!abbeyVisit(&t, DEBT_BENCH) && t.abbey.mode == ABBEY_APPEAL);
            pressGlass(&t, RIGHT);
            pressGlass(&t, B);
            assert(t.p.debt == prior && t.p.xp == 45);
            assert(!abbeyVisit(&t, DEBT_BENCH));
            if (!names)
                pressGlass(&t, RIGHT);
            pressGlass(&t, A);
            assert(t.abbey.mode == ABBEY_REPLY && t.p.xp == 135 && completed(&t.p, Q_DEBT));
            assert(!!(t.p.debt & ALL_THE_NAMES) == names && !debtTask(&t.p, Q_DEBT));
            pressGlass(&t, A);
            assert(!abbeyVisit(&t, DEBT_BENCH) && t.abbey.mode == ABBEY_REPLY);
            pressGlass(&t, A);
            assert(t.p.xp == 135);
            if (skip == 1)
                examine(&t, MINCE, MOUSE_LEAF);
            assert(!abbeyVisit(&t, MINCE) && t.abbey.mode == ABBEY_MEAL);
            pressGlass(&t, B);
            assert(!(t.p.debt & TITLE_ROLL));
            assert(!abbeyVisit(&t, MINCE));
            pressGlass(&t, A);
            passDoor(&t, YARD_LANE, ASHBANK);
            assert(strstr(debtAsk(&t, WINNOW), "pie") && (t.p.debt & MOUSE_SUPPER));
            assert(debtAsk(&t, WINNOW) && validDebt(&t.p));
            assert(t.p.xp == 135 && !t.p.gold);
        }
    puts("PASS three deductions with two leaves missing, both evidence orders, both stairs, both "
         "hearings, late witnesses and pie");
}

// Follow actual controls on both journeys. On the long trip the child
// has a case before the experiment. On Odyssey the bell speaks first.
static void approachGlass(int site) {
    assert(g.page == PLAY && g.p.area == sites[site].area);
    strollTo(site);
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s, got %d at (%g,%g)\n", sites[site].name, nearest(&g), g.p.x,
                g.p.z);
    assert(nearest(&g) == site);
}
static void see(int site, int page) {
    approachGlass(site);
    press(A);
    assert(g.page == page && valid(&g.p));
}
static void stair(int site, int area) {
    see(site, PLAY);
    assert(g.p.area == area);
}
static void readAbbey(int site, int leaf, const char *picture) {
    see(site, ABBEY_PAGE);
    assert(g.abbey.mode == ABBEY_EVIDENCE && g.abbey.row == leaf);
    mark(leaf == MAP_LEAF    ? "floorPlan"
         : leaf == TEXT_LEAF ? "warmLead"
         : leaf == SEAL_LEAF ? "thumbMark"
                             : "elevenCharges");
    press(A);
    assert(g.page == CASE_PAGE && g.file.row == leaf && (g.p.debt & (CASE_NOTE << leaf)));
    mark(picture);
    press(B);
    assert(g.page == PLAY);
}
static void pinAbbey(int leaf) {
    for (int n = 0; n < BELL_LEAVES && g.file.row != leaf; n++)
        press(DOWN);
    assert(g.file.row == leaf);
    press(A);
}
static void examineRoll(bool old) {
    if (!old) {
        approachGlass(SIVREN);
        signSays(SIVREN, "rope", "knottedRope");
        approachGlass(MINCE);
        signSays(MINCE, "spoon", "anObjection");
    }
    readAbbey(ACCOUNT_BOOK, LEVY_LEAF, "pennyAFire");
    readAbbey(SEALED_KILN, SEAL_LEAF, "unbrokenWax");
    resumeTrip();
    if (old)
        see(DEBT_BENCH, CASE_PAGE);
    else {
        press(SELECT);
        assert(g.page == BOOK && g.row == Q_DEBT);
        press(Y);
    }
    assert(g.page == CASE_PAGE && g.file.kind == DEBT_FILE && g.file.fromBook == !old);
    int first = old ? MAP_LEAF : MOUSE_LEAF;
    pinAbbey(first);
    assert(g.file.mode == FILE_PAIR);
    mark("matchTwo");
    pinAbbey(SEAL_LEAF);
    assert(g.file.mode == FILE_SHOW && !(g.p.debt & DEBT_LINKS));
    mark("looseEnd");
    press(A);
    pinAbbey(first);
    pinAbbey(old ? TEXT_LEAF : KEEPER_LEAF);
    assert(g.file.mode == FILE_PROOF && (g.p.debt & (old ? DEBT_PIPE : DEBT_PEAL)));
    mark("firstLink");
    press(A);
    pinAbbey(SEAL_LEAF);
    pinAbbey(LEVY_LEAF);
    assert(g.file.mode == FILE_PROOF && (g.p.debt & DEBT_FIRE));
    press(A);
    mark("fourNotes");
    press(X);
    assert(g.file.mode == FILE_NAME);
    press(A);
    assert(g.file.mode == FILE_SHOW && !(g.p.debt & DEBT_THEORY));
    press(A);
    press(X);
    press(RIGHT);
    mark("whatCounts");
    press(A);
    assert(g.file.mode == FILE_SHOW && (g.p.debt & DEBT_THEORY));
    mark("theReturn");
    press(A);
    press(B);
    if (!old) {
        assert(g.page == BOOK);
        press(B);
    }
    assert(g.page == PLAY);
    resumeTrip();
}
static void sendDrop(bool old) {
    stair(ABBEY_STAIR, GLASS_ABBEY);
    look(0, 6, .08f);
    mark("floorInFrost");
    readAbbey(FROSTED_MAP, MAP_LEAF, "wingAndFork");
    readAbbey(BATH_TAP, TEXT_LEAF, "reverseHand");
    assert((g.p.debt & PANE_CLEAR) && strstr(liveSite(&g, BATH_TAP).name, "freeze"));
    resumeTrip();
    look(-2.38f, .67f, .20f);
    mark("mistOnGlass");
    see(BATH_TAP, PLAY);
    assert(!(g.p.debt & PANE_CLEAR) && strstr(liveSite(&g, BATH_TAP).name, "Warm"));
    look(-2.38f, .67f, .20f);
    mark("iceOnGlass");
    if (old) {
        see(ROSE_LOCK, ABBEY_PAGE);
        press(LEFT);
        mark("findTheWing");
        press(A);
        assert((g.p.debt & ROSE_UNLATCHED) && !(g.p.debt & UP_TO_PRISM));
        resumeTrip();
        stair(ROSE_DOWN, SOUNDING_WELL);
    } else {
        stair(WINDOW_STAIR, CHOIR_LOFT);
        look(-.42f, 5.52f, .08f);
        mark("redOrgan");
        see(LEAD_PRISM, ABBEY_PAGE);
        press(RIGHT);
        mark("prismWing");
        press(A);
        assert(pipeSetting(g.p.debt, PRISM_STEP) == 1);
        resumeTrip();
        stair(WET_STAIR, SOUNDING_WELL);
    }
    look(0, 6.66f, .05f);
    mark("aDryWell");
    see(WEIGHING_BELL, ABBEY_PAGE);
    assert(g.abbey.mode == ABBEY_WRONG);
    mark("dryPipe");
    press(A);
    see(FORK_SLUICE, ABBEY_PAGE);
    press(RIGHT);
    press(RIGHT);
    mark("splitTheWater");
    press(A);
    resumeTrip();
    look(0, 6.66f, .07f);
    mark("atTheFork");
    see(WEIGHING_BELL, ABBEY_PAGE);
    assert(g.abbey.mode == ABBEY_PROOF);
    mark("fallingUp");
    press(A);
    assert(g.abbey.row == 1 && (g.p.debt & WEIGHED_DROP));
    pauseSteps(23);
    mark("upThePipe");
    pauseSteps(27);
    mark("weighed");
    press(A);
    resumeTrip();
    if (old)
        stair(ROSE_UP, GLASS_ABBEY);
    else {
        stair(CISTERN_STAIR, CHOIR_LOFT);
        stair(LOFT_RETURN, GLASS_ABBEY);
    }
    stair(ABBEY_STREET, KILN_YARD);
}

void hearingWalk(bool old) {
    assert(g.page == PLAY && g.p.area == FIELD && completed(&g.p, Q_BELLOWS) && !g.p.debt);
    int xp = g.p.xp, coins = g.p.gold;
    unsigned bread = g.p.ashbank, post = g.p.bellows;
    strollTo(bellSite(MAP_VALE));
    ringFor(MAP_EMBER);
    stair(WHITE_ARCH, ASHBANK);
    look(7.03f, 0, .08f);
    mark("blueFacing");
    stair(KILN_GATE, KILN_YARD);
    if (g.p.tracked != Q_DEBT) {
        press(SELECT);
        for (int n = 0; n < QUEST_COUNT && g.row != Q_DEBT; n++)
            press(DOWN);
        assert(g.row == Q_DEBT);
        press(X);
    }
    assert(g.p.tracked == Q_DEBT && goal(&g)->site == SIVREN);
    pauseSteps(43);
    mark("kilnYard");
    press(SELECT);
    mark("aDebtOfBells");
    press(A);
    assert(g.page == MAP);
    mark("yardPlan");
    press(B);
    press(B);
    if (!old)
        examineRoll(false);
    sendDrop(old);
    if (old)
        examineRoll(true);
    assert(g.p.xp == xp + 45 && goal(&g)->site == DEBT_BENCH);
    see(DEBT_BENCH, ABBEY_PAGE);
    assert(g.abbey.mode == ABBEY_APPEAL);
    press(RIGHT);
    press(B);
    assert(!completed(&g.p, Q_DEBT));
    see(DEBT_BENCH, ABBEY_PAGE);
    if (old)
        press(RIGHT);
    mark("atTheBench");
    press(A);
    assert(g.abbey.mode == ABBEY_REPLY && completed(&g.p, Q_DEBT));
    assert(!!(g.p.debt & ALL_THE_NAMES) == !old);
    mark("calledOut");
    press(A);
    resumeTrip();
    see(DEBT_BENCH, ABBEY_PAGE);
    assert(g.abbey.mode == ABBEY_REPLY && g.p.xp == xp + 135);
    press(A);
    unsigned receipt = g.p.debt;
    see(ACCOUNT_BOOK, ABBEY_PAGE);
    assert(g.abbey.mode == ABBEY_EVIDENCE && g.abbey.row == LEVY_LEAF);
    mark("settledPage");
    press(B);
    assert(g.page == PLAY && g.p.debt == receipt);
    look(-5.1f, -5.55f, .096f);
    mark("beneathTheBell");
    if (old) {
        approachGlass(MINCE);
        signSays(MINCE, "spoon", "lateMinutes");
    } else {
        approachGlass(SIVREN);
        signSays(SIVREN, "boots", "onHisBoots");
    }
    see(MINCE, ABBEY_PAGE);
    assert(g.abbey.mode == ABBEY_MEAL);
    mark("oneOpenPie");
    press(A);
    resumeTrip();
    stair(YARD_LANE, ASHBANK);
    approachGlass(WINNOW);
    signSays(WINNOW, "pie", "twoLids");
    assert(g.p.debt & MOUSE_SUPPER);
    stair(ASH_OUT, EMBERFALL);
    ringFor(MAP_VALE);
    resumeTrip();
    assert(g.page == PLAY && g.p.area == FIELD && g.p.tracked == Q_DEBT);
    assert(g.p.xp == xp + 135 && g.p.gold == coins && g.p.bellows == post && g.p.ashbank == bread);
    printf("Hearing %x, %d XP, %d coins\n", g.p.debt, g.p.xp, g.p.gold);
}
