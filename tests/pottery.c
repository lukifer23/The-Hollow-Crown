#include "pilot.h"
#include "room.h"

// Two uninterrupted playthroughs with opposite starts. The naturalist has
// never met the bellkeeper. The traveler coming from tea has 24 stories.
static void walkToMugs(void) {
    assert(g.p.tracked == Q_POTS && g.page == PLAY && !g.pin);
    seek(POT_TARGET, NULL);
    assert(nearbyPlace(&g) == HALF_HULL);
    TripNote note;
    nextFootstep(&g, &note);
    assert(strstr(note.body, "Press A") && strstr(note.body, "press Y"));
    look(-49, -622, -.08f);
    pauseSteps(38);
    press(A);
    assert(g.page == WAYSIDE && g.inspected == HALF_HULL);
    press(Y);
    assert(g.page == POTTERY);
}
static void tracks(bool returning) {
    if (returning) {
        assert(g.p.tracked == Q_TERN && !potKnown(&g.p) && !seenPlace(&g.p, HALF_HULL));
        acrossTheSalt();
        press(A);
        assert(g.page == WAYSIDE && !potKnown(&g.p));
        mark("twoCracks");
        press(Y);
        assert(g.p.borrowers == POT_TRACK && g.p.tracked == Q_POTS);
        resumeTrip();
        seek(CRAB_TARGET, "sixToes");
        Point q = animalTrail(&g, KETTLE_CRAB);
        look(q.x, q.z, .148f);
        for (int k = 0; k < 76; k++)
            cmd((Cmd){.held = L, .hit = k ? 0 : L});
        cmd((Cmd){0});
    }
    assert(sketched(&g.p, KETTLE_CRAB) && !completed(&g.p, Q_POTS));
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_POTS; i++)
        press(DOWN);
    assert(g.page == BOOK && g.row == Q_POTS);
    mark("houseWithLegs");
    press(Y);
    mark("saltHint");
    press(X);
    walkToMugs();
    assert(g.clay.mode == KNOCK_TWICE && g.p.borrowers == POT_TRACK);
    pauseSteps(42);
    mark("goldSeam");
    press(A);
    pauseSteps(32);
    press(B);
    resumeTrip();
    assert(g.p.borrowers == POT_TRACK);
    walkToMugs();
    assert(!g.clay.step);
    press(A);
    pauseSteps(31);
    press(A);
    assert(g.p.borrowers == (POT_TRACK | POT_TAPPED));
    pauseSteps(26);
    mark("borrowers");
    pauseSteps(83);
    press(A);
}
static void turnWheel(bool plum) {
    assert(potteryLead(&g.p) == SHELL_KILN);
    approach(POT_TARGET, 30, "chimney");
    seek(POT_TARGET, NULL);
    look(-78, -662, -.226f);
    mark("hotClay");
    pauseSteps(83);
    press(A);
    assert(g.page == WAYSIDE && g.inspected == SHELL_KILN);
    mark("emptyShelves");
    press(Y);
    assert(g.page == POTTERY && g.clay.mode == THROW_POT);
    int learned = g.p.crafting;
    press(A);
    assert(!potGlaze(&g.p) && g.clay.message == 1);
    assert(!g.clay.hints);
    mark("wrongFoot");
    pauseSteps(34);
    press(Y);
    assert(g.clay.hints);
    press(RIGHT);
    pauseSteps(21);
    press(DOWN);
    press(RIGHT);
    mark("clay");
    press(B);
    resumeTrip();
    assert(g.p.crafting == learned && !potGlaze(&g.p));
    press(A);
    press(Y);
    assert(g.page == POTTERY && g.clay.size[CLAY_FOOT] == 2);
    pauseSteps(21);
    press(RIGHT);
    press(DOWN);
    press(RIGHT);
    pauseSteps(27);
    press(RIGHT);
    press(A);
    assert(!potGlaze(&g.p) && g.clay.row == CLAY_LID);
    press(LEFT);
    pauseSteps(23);
    press(plum ? L : R);
    mark("wetGlaze");
    pauseSteps(61);
    press(A);
    assert(g.page == POTTERY && potGlaze(&g.p) == (plum ? 3 : 2));
    pauseSteps(56);
    mark("fired");
    pauseSteps(70);
    press(A);
    resumeTrip();
    assert(g.p.crafting == learned + 8 && potGlaze(&g.p) == (plum ? 3 : 2));
    look(-78, -662, -.168f);
    mark("litKiln");
    pauseSteps(72);
}

void borrowersWalk(bool returning) {
    int xp = g.p.xp;
    tracks(returning);
    turnWheel(returning);
    walkToMugs();
    assert(g.clay.mode == SHARE_POTS);
    pauseSteps(58);
    mark("newTenant");
    press(A);
    assert(!tradedPots(&g.p) && g.clay.message == 2);
    pauseSteps(19);
    mark("tooBig");
    press(LEFT);
    press(A);
    assert(tradedPots(&g.p) == 1);
    pauseSteps(27);
    assert(g.clay.flash > 28 && g.clay.flash < 41);
    mark("newShell");
    pauseSteps(58);
    assert(!g.clay.flash);
    mark("goldenCoat");
    press(B);
    resumeTrip();
    assert(tradedPots(&g.p) == 1);
    walkToMugs();
    press(LEFT);
    press(A);
    assert(tradedPots(&g.p) == 1);
    press(RIGHT);
    press(A);
    pauseSteps(78);
    assert(tradedPots(&g.p) == 2);
    press(A);
    press(RIGHT);
    press(A);
    pauseSteps(84);
    assert(tradedPots(&g.p) == 3 && !(g.p.borrowers & HULL_LIT));
    press(A);
    assert(g.clay.mode == LIGHT_FEAST && !g.clay.step);
    pauseSteps(45);
    mark("littleCup");
    press(B);
    resumeTrip();
    walkToMugs();
    assert(g.clay.mode == LIGHT_FEAST);
    press(A);
    pauseSteps(75);
    mark("potSupper");
    pauseSteps(100);
    assert(completed(&g.p, Q_POTS));
    press(A);
    assert(g.page == PLAY);
    int total = xp + (returning ? 44 : 36);
    assert(g.p.xp == total && (g.p.borrowers & HULL_LIT) && valid(&g.p));
    resumeTrip();
    pauseSteps(124);
    look(-49, -622, -.22f);
    mark("lighter");
    press(A);
    press(Y);
    press(A);
    assert(g.page == PLAY && g.p.xp == total && completed(&g.p, Q_POTS));
    if (returning) {
        assert(knownDesign(&g.p, POT_LAMP));
        talkAboutCups();
        press(SELECT);
        press(SHOT);
        assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == 25 && loosePage(&g.p) &&
               strstr(loosePage(&g.p), "birches"));
        mark("allTwentyFive");
        press(B);
        press(X);
        assert(g.page == BOOK && g.row == Q_TOR && !g.hint);
        press(SPRINT);
        // The inn is still for sale, so Hettie's notice goes above the old ones.
        assert(g.page == CONTENTS && g.index.leads && g.index.count == 8 + sidesOpen(&g.p) + caseNotice() &&
               g.index.ids[7 + sidesOpen(&g.p)] == Q_KNOCK && g.index.ids[6 + sidesOpen(&g.p)] == Q_LISTENER &&
               g.index.ids[5 + sidesOpen(&g.p)] == Q_AMBER && g.index.ids[4 + sidesOpen(&g.p)] == Q_VESPER &&
               g.index.ids[3 + sidesOpen(&g.p)] == Q_ORBITS && g.index.ids[2 + sidesOpen(&g.p)] == Q_CART && g.index.ids[sidesOpen(&g.p)] == Q_WINGS);
        mark("threeToes");
        press(B);
        press(SELECT);
        assert(g.page == PLAY);
    }
    printf("PASS kettle homes, %s first, glaze %d, three trades and no duplicate gift\n",
           returning ? "boat" : "sketch", potGlaze(&g.p));
}

void potteryChecks(void) {
    Game t = {0};
    const unsigned kiln = 1u << (SHELL_KILN - PASS_BOWL);
    const unsigned boat = 1u << (HALF_HULL - PASS_BOWL);
    Save one = {.hp = 100, .x = -74.21f, .z = -666.54f};
    resume(&t, one);
    assert(valid(&t.p) && nearbyPlace(&t) == SHELL_KILN && !potKnown(&t.p));
    step(&t, (Cmd){.hit = A});
    assert(t.page == WAYSIDE && potKnown(&t.p) && t.p.shore == kiln);
    step(&t, (Cmd){.hit = Y});
    assert(t.p.tracked == Q_POTS && !t.p.borrowers && t.page == PLAY &&
           goal(&t)->site == CRAB_TARGET);
    assert(!t.p.hillside && valid(&t.p));
    // All 64 combinations can be corrected without reaching for more clay.
    for (int guess = 0; guess < 64; guess++) {
        one.shore = kiln | boat;
        one.borrowers = POT_TRACK | POT_TAPPED;
        one.hillside = 8;
        resume(&t, one);
        t.opt.mode = guess % 3;
        step(&t, (Cmd){.hit = A});
        step(&t, (Cmd){.hit = Y});
        assert(t.page == POTTERY && t.clay.mode == THROW_POT);
        assert(t.clay.hints == (t.opt.mode == 0));
        step(&t, (Cmd){.hit = Y});
        assert(t.clay.hints == (t.opt.mode != 0) && !t.p.crafting);
        int clock = t.p.clock;
        for (int i = 0; i < 3; i++)
            t.clay.size[i] = 1 + ((guess >> (2 * i)) & 3);
        step(&t, (Cmd){.hit = A});
        for (int i = 0; i < 12 && !potGlaze(&t.p); i++) {
            int j = t.clay.row;
            assert(t.clay.message == 1 && t.clay.size[j] != clayForm[j] && !t.p.crafting);
            step(&t, (Cmd){.hit = t.clay.size[j] < clayForm[j] ? RIGHT : LEFT});
            step(&t, (Cmd){.hit = A});
        }
        assert(t.clay.step && potGlaze(&t.p) == 1 && valid(&t.p) && t.p.crafting == 8 &&
               t.p.clock == clock);
    }
    // Exactly one house of each size, including the free one, after
    // every accepted or refused move, for all three glazes.
    int states = 0;
    for (int value = 0; value <= POT_BITS; value++) {
        one.borrowers = value;
        if (!validPottery(&one))
            continue;
        states++;
        if (!potGlaze(&one))
            continue;
        int n = tradedPots(&one), mask = 1 << (4 - n);
        for (int i = 0; i < 3; i++) {
            mask |= 1 << roomFor(&one, i);
            Game visit = {0};
            visit.p = one;
            visit.inspected = HALF_HULL;
            inspectPots(&visit);
            if (n < 3) {
                visit.clay.row = i;
                potInput(&visit, A);
                assert(valid(&visit.p));
                assert(tradedPots(&visit.p) == n + (i == nextBorrower(&one)));
            }
        }
        assert(mask == 30);
    }
    assert(states == 18);
    // The long view up the hull once cut through the high bank and
    // left half a cloak on screen. The shoulder ray must stay clear.
    resume(&t, (Save){.hp = 100, .x = -43.339f, .z = -628.86f, .yaw = atan2f(-5.661f, 6.86f)});
    t.pitch = -.22f;
    updateCamera(&t, true);
    assert(t.view.arm > 1);
    for (int i = 0; i <= 24; i++) {
        float f = i / 24.f, x = t.p.x + (t.view.x - t.p.x) * f, z = t.p.z + (t.view.z - t.p.z) * f;
        float h = ground(t.p.x, t.p.z) + 1.45f;
        assert(h + (t.view.y - h) * f >= ground(x, z) + .45f);
    }
    puts("PASS west kiln first, 64 clay throws, 18 trade states, shoulder clearance at the salt "
         "bank");
}
