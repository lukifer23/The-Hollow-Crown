#include "pilot.h"
#include "conversations.h"

static void expect(int m) {
    if (g.page != SAND_PAGE || g.sand.mode != m || !valid(&g.p))
        fprintf(stderr, "Sundrift wanted %d, got %d/%d at %d (area %d record %x). %s\n", m, g.page,
                g.sand.mode, nearest(&g), g.p.area, g.p.sundrift, g.msg);
    assert(g.page == SAND_PAGE && g.sand.mode == m && valid(&g.p));
}
static void visit(int i) {
    assert(g.page == PLAY && g.p.area == sites[i].area);
    strollTo(i);
    assert(nearest(&g) == i);
    press(A);
}
static void many(unsigned key, int n) {
    for (int i = 0; i < n; i++)
        press(key);
}
static void turn(int n) {
    many(n < 0 ? LEFT : RIGHT, n < 0 ? -n : n);
}
static void align(int station, bool fast) {
    int i = station ? DIAL_THREE : DIAL_FIVE;
    unsigned bit = station ? EAST_SHADE : WEST_SHADE;
    int xp = g.p.xp;
    assert(!(g.p.sundrift & bit));
    if (goal(&g)->site != i)
        followSpot(&g, i);
    approach(i, 7, NULL);
    look(sites[i].x, sites[i].z + 1.7f, -.14f);
    pauseSteps(62);
    mark(station ? "clockOfThree" : "clockOfFive");
    pauseSteps(69);
    visit(i);
    expect(SAND_DIAL);
    press(A);
    assert(g.sand.note == MISALIGNED);
    press(Y);
    turn(1);
    if (fast) {
        press(R);
        assert(g.sand.step > 0);
    }
    pauseSteps(22);
    mark(station ? "twoTeeth" : "theStarAtTen");
    press(X);
    turn(station ? (fast ? -2 : -4) : 3);
    press(UP);
    turn(station ? (fast ? 6 : 2) : (fast ? -4 : 5));
    assert(g.sand.hand[0] == shadeMark(station) && g.sand.hand[1] == g.sand.hand[0]);
    press(A);
    assert((g.p.sundrift & bit) && g.p.xp == xp + 15);
    mark(station ? "shadeOfThree" : "shadeOfFive");
    press(B);
    resumeTrip();
    visit(i);
    expect(SAND_DIAL);
    press(RIGHT);
    press(A);
    assert(g.page == PLAY && g.p.xp == xp + 15);
}
static void bookMark(void) {
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_SUNDRIFT);
    press(Y);
    expect(SAND_READ);
    assert(g.sand.book);
    press(B);
    assert(g.page == BOOK && g.row == Q_SUNDRIFT);
    press(B);
    assert(g.page == PLAY);
}
static void handle(int vessel, unsigned key) {
    expect(SAND_POUR);
    if (g.sand.pick != vessel)
        press(RIGHT);
    press(key);
    assert(g.sand.note != EMPTY_GLASS);
    pauseSteps(24);
}
static void lower(bool late) {
    assert(g.p.area == UNDERGLASS && goal(&g)->site == WATER_HANDLES);
    look(0, -4, .055f);
    pauseSteps(65);
    mark("underGlass");
    visit(LONG_MINUTE);
    assert(g.page == TALK && !(g.p.sundrift & SPARE_TOOTH));
    sayGoodbye();
    visit(WATER_HANDLES);
    expect(SAND_POUR);
    press(X);
    assert(g.sand.note == WRONG_LEVEL);
    press(Y);
    mark("onePourAhead");
    handle(0, UP);
    if (late) {
        press(R);
        assert(g.sand.cooled);
    }
    handle(0, A);
    press(X);
    pauseSteps(45);
    mark(late ? "onTheLip" : "twoInFive");
    unsigned k = g.p.sundrift;
    press(B);
    resumeTrip();
    assert(g.p.sundrift == k);
    if (late) {
        assert((k & (LATCH_FOUR | LATCH_ONE | SHORT_POUR)) == (LATCH_FOUR | LATCH_ONE));
        visit(LAMP_STAIR);
        expect(SAND_STAIR);
        press(A);
        assert(g.p.area == SUNDRIFT && goal(&g)->site == SHADE_WELL);
        resumeTrip();
        visit(AWNING_STAIR);
        press(A);
        assert(g.p.area == UNDERGLASS);
        visit(WATER_HANDLES);
        expect(SAND_POUR);
        assert(g.sand.glass[0] == 4 && g.sand.glass[1] == 1 && !g.sand.cooled);
        handle(0, A);
        press(X);
        assert(g.p.sundrift & LATCH_TWO);
        press(B);
    } else {
        assert((k & (LATCH_TWO | LATCH_ONE | LATCH_FOUR)) == LATCH_TWO);
        visit(WATER_HANDLES);
        assert(g.sand.glass[0] == 2 && g.sand.glass[1] == 3);
        handle(1, DOWN);
        handle(0, DOWN);
        assert(!g.sand.turns);
        handle(0, UP);
        handle(0, A);
        handle(1, DOWN);
        handle(0, A);
        handle(0, UP);
        handle(0, A);
        assert(g.sand.glass[0] == 4 && g.sand.glass[1] == 3 && g.sand.turns == 6);
        press(X);
        assert((g.p.sundrift & (SHORT_POUR | LATCH_FOUR)) == (SHORT_POUR | LATCH_FOUR));
        pauseSteps(42);
        mark("sixPulls");
        press(B);
    }
    visit(TOOTH_BENCH);
    expect(SAND_LENS);
    press(B);
    assert(!(g.p.sundrift & LENS_FOUND));
    press(A);
    press(A);
    assert(g.p.sundrift & LENS_FOUND);
    resumeTrip();
    visit(TOOTH_BENCH);
    press(A);
    assert(goal(&g)->site == LONG_MINUTE);
}
static void growGarden(bool late) {
    int xp = g.p.xp;
    approach(LONG_MINUTE, 6, NULL);
    look(0, 16, -.12f);
    pauseSteps(40);
    mark("toothAndWheel");
    pauseSteps(87);
    visit(LONG_MINUTE);
    expect(SAND_MINUTE);
    press(A);
    expect(SAND_CHOOSE);
    press(B);
    resumeTrip();
    assert((g.p.sundrift & SPARE_TOOTH) && !completed(&g.p, Q_SUNDRIFT));
    visit(LONG_MINUTE);
    expect(SAND_CHOOSE);
    if (!late)
        press(RIGHT);
    press(A);
    expect(SAND_CHECK);
    press(B);
    expect(SAND_CHOOSE);
    assert(!completed(&g.p, Q_SUNDRIFT));
    press(LEFT);
    assert(g.sand.pick == late);
    mark("theMinuteBetween");
    press(A);
    press(A);
    expect(SAND_WOKEN);
    mark("aFreeMinute");
    assert(g.p.xp == xp + 70 && completed(&g.p, Q_SUNDRIFT));
    assert((g.p.sundrift & GARDEN_FLOW) == (late ? LAMP_GARDEN : SUN_GARDEN));
    press(A);
    resumeTrip();
    visit(LONG_MINUTE);
    assert(g.page == TALK && g.p.xp == xp + 70);
    sayGoodbye();
    if (!late) {
        visit(WELL_LADDER);
        press(A);
        assert(g.p.area == SUNDRIFT);
    }
    int bed = late ? LAMP_BED : MARKET_BED;
    followSpot(&g, bed);
    approach(bed, 4.3f, NULL);
    look(sites[bed].x, sites[bed].z + 1.7f, .16f);
    pauseSteps(80);
    mark(late ? "underTheLamps" : "inTheMarket");
    visit(bed);
    expect(SAND_BED);
    press(R);
    assert(!!(g.p.sundrift & GARDEN_SHOOT) == late);
    pauseSteps(47);
    mark(late ? "aSecondFlower" : "aPairOfCups");
    pauseSteps(46);
    unsigned beforeTea = g.p.sundrift;
    press(X);
    expect(SAND_REST);
    pauseSteps(43);
    mark(late ? "offUnderGlass" : "offInTheSun");
    press(A);
    expect(SAND_CUPS);
    pauseSteps(66);
    mark("passTheSugar");
    press(B);
    expect(SAND_BED);
    press(X);
    press(B);
    expect(SAND_BED);
    assert(g.p.sundrift == beforeTea && g.p.xp == xp + 70);
    press(A);
    assert(g.p.sundrift & GARDEN_STORY);
    press(B);
    if (late) {
        visit(LAMP_STAIR);
        press(A);
    }
    visit(TAVI);
    assert(g.page == TALK && (g.p.sundrift & TAVI_SAT));
    sayGoodbye();
    visit(TAVI);
    expect(SAND_FIT);
    press(B);
    assert(!(g.p.sundrift & LENS_SET));
    press(A);
    press(A);
    assert(g.page == PLAY && (g.p.sundrift & LENS_FITTED));
    resumeTrip();
    for (int i = 0; i < (late ? 1 : 2); i++) {
        press(SELECT);
        press(Y);
        expect(SAND_READ);
        press(X);
        expect(SAND_FIT);
        if (!i)
            mark("theCatchLens");
        press(A);
        assert(g.page == BOOK && !!(g.p.sundrift & LENS_FITTED) == i);
        press(B);
    }
    assert(g.p.xp == xp + 70);
    visit(SAND_PIER);
    press(A);
    visit(SHIP_PLUM);
    assert(g.page == TALK && (g.p.sundrift & GARDEN_PLUM));
    sayGoodbye();
    visit(SHIP_STERN);
    press(A);
    assert(g.p.area == FIELD && g.page == PLAY);
    resumeTrip();
}
void gardenWalk(bool late) {
    int xp = g.p.xp, gold = g.p.gold;
    unsigned crossing = g.p.tallrain, log = g.p.passage;
    assert(!g.p.sundrift && sandOpen(&g.p) && valid(&g.p));
    press(SELECT);
    assert(g.page == BOOK && journalRow(&g.p, Q_SUNDRIFT) < 0);
    press(SPRINT);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_SUNDRIFT; i++)
        press(UP);
    assert(g.page == CONTENTS && g.index.ids[g.index.cursor] == Q_SUNDRIFT);
    mark("aLooseTooth");
    press(X);
    resumeTrip();
    assert(hasLead(&g.p, Q_SUNDRIFT) && g.p.tracked == Q_SUNDRIFT && goal(&g)->site == SALT_TENDER);
    visit(SALT_TENDER);
    press(A);
    assert(goal(&g)->site == SAND_CHART);
    visit(SAND_CHART);
    expect(SAND_SAIL);
    mark("aBrassTooth");
    press(B);
    assert(!g.p.sundrift);
    press(A);
    press(A);
    resumeTrip();
    assert(g.p.area == SUNDRIFT && goal(&g)->site == TAVI && !hasLead(&g.p, Q_SUNDRIFT));
    look(0, 2, .015f);
    pauseSteps(75);
    mark("sundrift");
    visit(TAVI);
    expect(SAND_INTRO);
    pauseSteps(72);
    mark("twoGloves");
    press(A);
    press(B);
    assert(!(g.p.sundrift & MET_TAVI));
    press(A);
    press(A);
    press(A);
    expect(SAND_READ);
    mark("taviNotes");
    press(B);
    assert(goal(&g)->site == DIAL_FIVE);
    bookMark();
    align(!late, late);
    visit(SHADE_WELL);
    assert(g.page == TALK && !(g.p.sundrift & UNDER_SAND));
    sayGoodbye();
    visit(SAND_PIER);
    press(A);
    assert(g.p.area == SHIP_DECK && goal(&g)->site == SAND_CHART);
    resumeTrip();
    visit(SAND_CHART);
    press(A);
    align(late, late);
    assert(goal(&g)->site == SHADE_WELL);
    visit(SHADE_WELL);
    expect(SAND_BELOW);
    press(A);
    resumeTrip();
    lower(late);
    growGarden(late);
    assert(g.p.tallrain == crossing && g.p.passage == log && g.p.xp == xp + 120 &&
           g.p.gold == gold);
    assert(g.p.tracked == Q_SUNDRIFT && completed(&g.p, Q_SUNDRIFT));
    printf("PASS garden %06x, clock %x, XP %d, purse %d\n", g.p.sundrift, g.p.tallrain, g.p.xp,
           g.p.gold);
}
void gardenChecks(void) {
    int locks = 0, positions = 0;
    for (int w = 0; w < 24; w++) {
        int original[] = {w / 4, w % 4};
        for (int which = 0; which < 2; which++)
            for (int act = 0; act < GLASS_MOVES; act++)
                for (int cold = 0; cold <= 1; cold++) {
                    int a[] = {original[0], original[1]};
                    int n = glassMove(a, which, act, cold);
                    assert((unsigned)a[0] <= 5 && (unsigned)a[1] <= 3 && n >= 0 && n <= 5);
                    if (act == POUR_ACROSS) {
                        assert(original[0] + original[1] == a[0] + a[1] &&
                               original[which] - a[which] == n);
                        assert(!cold || n <= 1);
                    } else
                        assert(original[1 - which] == a[1 - which]);
                }
        for (unsigned latch = LATCH_ONE; latch <= LATCH_FOUR; latch <<= 1) {
            int a[] = {original[0], original[1]}, count = 0;
            while (!(waterLatch(a) & latch)) {
                int hint = glassHint(a, latch);
                assert((unsigned)hint < 6 && count++ < 24);
                assert(glassMove(a, hint / GLASS_MOVES, hint % GLASS_MOVES, false));
            }
            assert(glassHint(a, latch) == -1);
            if (w == 0 && latch == LATCH_FOUR)
                assert(count == 6);
            locks++;
        }
    }
    const unsigned knot[] = {0, FAST_KNOT, SLIP_KNOT};
    for (int i = 0; i < 3; i++)
        for (int clock = 0; clock < 2; clock++) {
            bool seen[12][12] = {0};
            for (int a = 0; a < 12; a++)
                for (int b = 0; b < 12; b++) {
                    int hands[2] = {0};
                    for (int j = 0; j < a; j++)
                        shadeTurn(hands, clock, 0, 1, knot[i]);
                    for (int j = 0; j < b; j++)
                        shadeTurn(hands, clock, 1, 1, knot[i]);
                    assert((unsigned)hands[0] < 12 && (unsigned)hands[1] < 12 &&
                           !seen[hands[0]][hands[1]]);
                    seen[hands[0]][hands[1]] = true;
                    int attempt[] = {hands[0], hands[1]};
                    for (int n = 0; n <= 12; ++n) {
                        int pick = -1;
                        int d = shadeHint(attempt, clock, knot[i], &pick);
                        assert(d >= -5 && d <= 6 && (unsigned)pick < 2);
                        if (!d)
                            break;
                        shadeTurn(attempt, clock, pick, d < 0 ? -1 : 1, knot[i]);
                    }
                    assert(attempt[0] == shadeMark(clock) && attempt[1] == attempt[0]);
                    for (int j = 0; j < a; j++)
                        shadeTurn(hands, clock, 0, -1, knot[i]);
                    for (int j = 0; j < b; j++)
                        shadeTurn(hands, clock, 1, -1, knot[i]);
                    assert(!hands[0] && !hands[1]);
                    positions++;
                }
        }
    printf("PASS %d paired hand positions and %d waterlines and catches, all recoverable\n",
           positions, locks);
}
