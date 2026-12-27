#include <stdlib.h>
#include "pilot.h"
#include "conversations.h"

static void station(int mode) {
    if (g.page != SHIP_PAGE || g.helm.mode != mode)
        fprintf(stderr, "Ship, expected %d, got page %d mode %d at %s. Log %x\n", mode, g.page,
                g.helm.mode, places[g.p.area].name, g.p.passage);
    assert(g.page == SHIP_PAGE && g.helm.mode == mode && valid(&g.p));
}
static void atSea(int site) {
    assert(g.page == PLAY);
    strollTo(site);
    assert(nearest(&g) == site);
    press(A);
}
static void boardShip(bool first) {
    if (first) {
        assert(g.p.area == FIELD && voyageOpen(&g.p) && !g.p.passage);
        press(SELECT);
        assert(g.page == BOOK && journalRow(&g.p, Q_VOYAGE) < 0);
        press(SPRINT);
        assert(g.page == CONTENTS && g.index.leads);
        for (int k = 0; k < g.index.count && g.index.ids[g.index.cursor] != Q_VOYAGE; k++)
            press(UP);
        assert(g.index.ids[g.index.cursor] == Q_VOYAGE);
        mark("oneSailorWanted");
        press(X);
        resumeTrip();
        assert(g.p.tracked == Q_VOYAGE && hasLead(&g.p, Q_VOYAGE) && goal(&g)->site == SALT_TENDER);
        followSpot(&g, SALT_TENDER);
        // The cottage to the daymark is over 700 m. Keep the view
        // from the edge of the lamp road as well as the last steps.
        if (g.p.z > -300) {
            approach(SALT_TENDER, 147, NULL);
            assert(g.p.z < -540 && g.p.z > -690);
            mark("downTheLampRoad");
        }
        approach(SALT_TENDER, 4.25f, NULL);
        look(sites[SALT_TENDER].x, sites[SALT_TENDER].z, .04f);
        pauseSteps(36);
        mark("lastBoatOut");
    }
    atSea(SALT_TENDER);
    station(SEA_SIGN);
    if (first) {
        mark("aPlaceAtDinner");
        press(B);
        assert(g.page == PLAY && !g.p.passage);
        press(A);
    }
    press(A);
    assert(g.page == PLAY && g.p.area == SHIP_DECK && (g.p.passage & CASE_BEGUN));
    resumeTrip();
    if (first) {
        pauseSteps(90);
        mark("theLongTable");
        assert(goal(&g)->site == HALYARDS);
    }
}
static void ashore(void) {
    atSea(SHIP_STERN);
    station(SEA_LEAVE);
    press(A);
    assert(g.page == PLAY && g.p.area == FIELD && valid(&g.p));
    resumeTrip();
}
static void galley(void) {
    atSea(SHIP_STAIR);
    assert(g.p.area == GALLEY && g.page == PLAY);
}
static void topside(void) {
    atSea(GALLEY_STAIR);
    assert(g.p.area == SHIP_DECK && g.page == PLAY);
}
static void ropes(void) {
    atSea(HALYARDS);
    station(SEA_HALYARDS);
    press(A);
    assert(g.helm.sign == 7);
    mark("theReturnRope");
    press(X);
    assert(!g.helm.sign);
    press(RIGHT);
    press(A);
    press(A);
    press(RIGHT);
    press(A);
    station(SEA_READY);
    assert(g.p.passage & RIGGED);
    press(A);
    resumeTrip();
}
static void chowder(bool early) {
    galley();
    go(-1, 1.65f);
    look(0, 6, .075f);
    pauseSteps(90);
    mark("withAKitchen");
    atSea(BUILDERS);
    station(SEA_MANIFEST);
    for (int n = 0; n < 6; n++) {
        assert(g.helm.choice == n);
        if (n == 3)
            mark("everyTown");
        press(A);
    }
    press(B);
    atSea(MESS_POT);
    station(SEA_STEW);
    press(A);
    press(LEFT);
    press(A);
    press(X);
    assert(!(g.p.passage & FED_CREW) && g.helm.error == 3);
    mark("noClovesWithFish");
    press(RIGHT);
    press(A);
    press(RIGHT);
    if (!early)
        press(RIGHT);
    press(A);
    press(X);
    station(SEA_DISH);
    assert(g.p.hp == 100 && (g.p.passage & FED_CREW) && shipSupper(&g.p) == (early ? 1 : 2));
    mark("shipSupper");
    press(A);
    resumeTrip();
    topside();
}
static void waitBuoy(void) {
    for (int n = 0; n <= SEA_PACE && g.helm.mode == SEA_RUN && !g.helm.rest; n++)
        cmd((Cmd){0});
    assert(g.helm.rest || g.helm.mode == SEA_RESULT);
}
static void steer(int leg, bool wait, bool miss) {
    const int changes[][4] = {{1, -1, 0, 1}, {-2, 1, 2, -1}, {1, -2, 0, -2}, {-1, 2, -2, 2}};
    atSea(SHIP_WHEEL);
    station(SEA_HELM);
    assert(g.helm.leg == leg);
    if (wait)
        press(X);
    if (!leg)
        mark("firstWatch");
    press(A);
    station(SEA_RUN);
    if (miss) {
        if (wait)
            press(A);
        pauseSteps(36);
        press(START);
        station(SEA_STOP);
        int age = g.helm.step;
        pauseSteps(39);
        assert(g.helm.step == age);
        press(A);
        waitBuoy();
        assert(g.helm.misses == 1 && !g.helm.mark);
        mark("missedTheChannel");
        pauseSteps(g.helm.rest);
    }
    for (int i = 0; i < 4; i++) {
        assert(g.helm.mark == i && !g.helm.rest);
        int v = changes[leg][i];
        for (int j = 0; j < abs(v); j++)
            press(v < 0 ? LEFT : RIGHT);
        assert(helmGoal(&g.helm) == buoyCenter(leg, i));
        if (wait) {
            pauseSteps(32);
            assert(!g.helm.step);
            press(A);
        }
        if (i == 1) {
            pauseSteps(48);
            mark((const char *[]){"acrossTheTide", "roundTheSpit", "homeWater",
                                  wait ? "learningTheDark" : "nightHelm"}[leg]);
            pauseSteps(42);
        }
        waitBuoy();
        if (i != 3)
            pauseSteps(g.helm.rest);
    }
    station(SEA_RESULT);
    assert(g.helm.misses == miss);
    press(A);
    if (!leg) {
        station(SEA_REPORT);
        mark("northBySoup");
        press(A);
    } else if (leg == 2) {
        station(SEA_HOME);
        mark("aSeatAtSea");
        press(A);
    }
    assert(g.page == PLAY);
    resumeTrip();
}
static void findNote(int site, int row) {
    atSea(site);
    assert(g.page == CASE_PAGE && g.file.kind == BEARING_FILE && g.file.mode == FILE_NOTES &&
           g.file.row == row);
    assert(g.p.passage & (CASE_NOTE << row));
    if (site == FIRST_NIP)
        mark("pinInTheAir");
    press(B);
    assert(g.page == PLAY);
}
static void pin(int row) {
    for (int i = 0; i < BEARING_NOTES && g.file.row != row; i++)
        press(DOWN);
    assert(g.file.row == row);
    press(A);
}
static void connectNotes(int a, int b, int bit) {
    pin(a);
    assert(g.file.mode == FILE_PAIR);
    pin(b);
    assert(g.file.mode == FILE_PROOF && (g.p.passage & bit));
    press(A);
    assert(g.file.mode == FILE_NOTES);
}
static void fromJournal(void) {
    press(SELECT);
    assert(g.page == BOOK && g.bookTab == QUESTS);
    for (int n = 0; n < QUEST_COUNT && g.row != Q_VOYAGE; n++)
        press(DOWN);
    assert(g.row == Q_VOYAGE);
    press(Y);
    assert(g.page == CASE_PAGE && g.file.kind == BEARING_FILE && g.file.fromBook);
}
static void shipClues(bool early) {
    assert((g.p.passage & ADRIFT) && !(g.p.passage & TRUE_NORTH));
    if (early) {
        findNote(SHIP_PLUM, WAX_WHEEL);
        findNote(LEADING_LIGHTS, TWIN_BEACONS);
        atSea(SHIP_LOG);
        connectNotes(WAX_WHEEL, TWIN_BEACONS, KEPT_COURSE);
        press(X);
        assert(g.file.mode == FILE_SHOW);
        press(B);
        press(B);
        ashore();
        fromJournal();
        pin(STUCK_PIN);
        assert(g.page == PLAY && goal(&g)->site == SALT_TENDER);
        boardShip(false);
    }
    findNote(FIRST_NIP, STUCK_PIN);
    galley();
    findNote(STUCK_SPOONS, SPOON_MARKS);
    findNote(LIFT_RAIL, SHAFT_RAIL);
    findNote(GALLEY_BRIM, MEAL_LOG);
    resumeTrip();
    fromJournal();
    pin(SPOON_MARKS);
    pin(MEAL_LOG);
    assert(g.file.mode == FILE_SHOW);
    press(A);
    connectNotes(SPOON_MARKS, STUCK_PIN, IRON_DRAW);
    connectNotes(SHAFT_RAIL, MEAL_LOG, SUPPER_BELL);
    assert(bearingReady(&g.p));
    mark("aStoneAndTwoBells");
    press(X);
    assert(g.file.mode == FILE_NAME);
    press(A);
    assert(!(g.p.passage & GUESSED_WEIGHT));
    press(A);
    press(X);
    press(RIGHT);
    press(A);
    assert(g.p.passage & GUESSED_WEIGHT);
    press(B);
    press(B);
    assert(g.page == BOOK);
    press(B);
    assert(g.page == PLAY && g.p.area == GALLEY);
    resumeTrip();
    assert(goal(&g)->site == LIFT_RAIL);
}
static void lift(bool bow) {
    atSea(LIFT_RAIL);
    station(SEA_LIFT);
    press(RIGHT);
    press(A);
    assert(!g.helm.trial && needleAngle(&g.helm) == 21);
    mark("halfwayUp");
    press(RIGHT);
    assert(needleAngle(&g.helm) == 88);
    press(A);
    mark("withTheStone");
    press(A);
    assert(g.helm.trial == 2);
    press(B);
    assert(!(g.p.passage & NEEDLE_TEST));
    atSea(LIFT_RAIL);
    station(SEA_LIFT);
    press(A);
    mark("weightBelow");
    press(LEFT);
    if (!bow)
        press(Y);
    press(A);
    press(Y);
    if (bow)
        mark("aCommonBrick");
    press(A);
    station(SEA_TESTED);
    assert(g.p.passage & NEEDLE_TEST);
    press(A);
    station(SEA_CHANGE);
    mark("whereNorthLives");
    press(A);
    station(SEA_SET);
    press(B);
    press(B);
    assert(g.page == PLAY && !(g.p.passage & TRUE_NORTH));
    resumeTrip();
    atSea(LIFT_RAIL);
    station(SEA_CHANGE);
    if (bow)
        press(RIGHT);
    press(A);
    press(A);
    station(SEA_NORTH);
    assert((g.p.passage & TRUE_NORTH) && !!(g.p.passage & BOW_COMPASS) == bow);
    press(A);
    resumeTrip();
    topside();
}
void shipWalk(bool early) {
    int xp = g.p.xp, gold = g.p.gold;
    boardShip(true);
    if (early)
        ropes();
    chowder(early);
    if (!early)
        ropes();
    assert(g.p.xp == xp + 20 && g.p.gold == gold);
    steer(0, early, early);
    shipClues(early);
    lift(early);
    assert(g.p.xp == xp + 20 && g.p.gold == gold);
    steer(1, !early, false);
    assert((g.p.passage & ROUND_SPIT) && !completed(&g.p, Q_VOYAGE));
    steer(2, false, false);
    assert(g.p.xp == xp + 105 && completed(&g.p, Q_VOYAGE));
    if (early) {
        steer(3, true, false);
        assert(!(g.p.passage & WATCH_STAR));
        steer(3, false, false);
        assert(g.p.passage & WATCH_STAR);
    }
    galley();
    atSea(BUILDERS);
    press(X);
    station(SEA_TABLE);
    unsigned before = g.p.passage;
    press(A);
    press(B);
    assert(before == g.p.passage);
    atSea(BUILDERS);
    press(X);
    station(SEA_TABLE);
    pauseSteps(57);
    mark("fourPlacesSet");
    press(A);
    pauseSteps(65);
    press(A);
    assert(g.p.passage == (before | (SAILOR_STORY << shipSupper(&g.p))));
    mark("afterTheWashingUp");
    press(A);
    resumeTrip();
    topside();
    ashore();
    assert(g.p.gold == gold && g.p.xp == xp + 105 && valid(&g.p) && g.p.tracked == Q_VOYAGE);
    printf("PASS four places, %d XP, %d coins, voyage %06x\n", g.p.xp, g.p.gold, g.p.passage);
}

static void rigChecks(void) {
    // Enumerate all settings of the three ropes, then make sure the ship
    // can still depart from every reachable puzzle state without resetting.
    int boards = 0;
    for (int n = 0; n < 27; n++) {
        if ((n % 3 + n / 3 % 3 + n / 9) % 3)
            continue;
        int ways = 0;
        ++boards;
        for (int i = 0; i < 27; i++) {
            int state = n;
            for (int pull = 0, count = i; pull < 3; pull++, count /= 3)
                for (int j = count % 3; j > 0; j--) {
                    state = turnRope(state, pull);
                    assert(state >= 0 && state < 27);
                }
            if (state == 26)
                ++ways;
        }
        assert(ways == 3);
    }
    assert(boards == 9);
}
static void menuChecks(void) {
    for (int mask = 0; mask < 32; mask++) {
        Game t = {.p = {.area = GALLEY,
                        .lamps = LAMPS_KEPT,
                        .passage = CASE_BEGUN | RIGGED,
                        .hp = 13,
                        .xp = 9989},
                  .page = SHIP_PAGE,
                  .helm = {.mode = SEA_STEW, .recipe = mask}};
        passageInput(&t, (Cmd){.hit = X});
        if (mask == 9 || mask == 12 || mask == 18 || mask == 20) {
            assert(t.p.hp == 100 && t.p.xp == 10009 && t.save && validVoyage(&t.p));
            t.save = 0;
            t.helm.mode = SEA_STEW;
            passageInput(&t, (Cmd){.hit = X});
            assert(!t.save && t.p.hp == 100 && t.p.xp == 10009);
        } else
            assert(t.p.hp == 13 && t.p.xp == 9989 && !t.save && t.helm.mode == SEA_STEW);
    }
}
static void checkLinks(void) {
    Save p = {.area = SHIP_DECK, .lamps = LAMPS_KEPT};
    assert(!validVoyage(&p));
    unsigned sail = CASE_BEGUN | RIGGED | FED_CREW | ADRIFT;
    int ready = 0;
    for (unsigned notes = 0; notes <= CASE_NOTES; notes++) {
        for (unsigned links = 0; links < 8; links++) {
            p.passage = sail | (notes << 1) | (links << 7);
            bool validLinks = (!(links & 1) || (notes & 3) == 3) &&
                              (!(links & 2) || (notes & 12) == 12) &&
                              (!(links & 4) || (notes & 48) == 48);
            assert(validLinks == validVoyage(&p));
            if (!validLinks)
                continue;
            p.passage |= GUESSED_WEIGHT;
            bool enough = links == 3 || links == 5 || links >= 6;
            assert(validVoyage(&p) == enough);
            if (enough)
                ++ready;
        }
    }
    assert(ready == 13);
    unsigned all = sail | (CASE_NOTES << 1) | WATCH_LINKS | GUESSED_WEIGHT | NEEDLE_TEST |
                   TRUE_NORTH | ROUND_SPIT | FIRST_VOYAGE | WATCH_STAR;
    int required[] = {CASE_BEGUN,  RIGGED,     FED_CREW,   ADRIFT,      GUESSED_WEIGHT,
                      NEEDLE_TEST, TRUE_NORTH, ROUND_SPIT, FIRST_VOYAGE};
    for (int n = 0; n < COUNT(required); n++) {
        p.passage = all & ~required[n];
        assert(!validVoyage(&p));
    }
    p.passage = all | PIE_BOAT | GREEN_BOAT;
    assert(!validVoyage(&p));
    p.passage = all | PIE_BOAT;
    assert(validVoyage(&p));
    p.lamps = 0;
    assert(!validVoyage(&p));
}
static void callsFromBow(void) {
    for (int bow = 0; bow < 2; bow++) {
        for (int leg = 1; leg < 4; leg++) {
            Game t = {.page = SHIP_PAGE,
                      .p = {.area = SHIP_DECK, .passage = bow ? BOW_COMPASS : 0}};
            for (int i = 0; i < BUOY_COUNT; i++) {
                t.helm = (ShipWatch){.mode = i ? SEA_RUN : SEA_HELM,
                                     .mark = i,
                                     .leg = leg,
                                     .rest = !!i,
                                     .course = buoyCenter(leg, i - 1)};
                t.sound = 0;
                conningInput(&t, (Cmd){.hit = A});
                int need = buoyCenter(leg, i) - helmGoal(&t.helm);
                assert(t.sound == NIP_PORT        ? (bow && leg != 3 && need < 0)
                       : t.sound == NIP_STARBOARD ? (bow && leg != 3 && need > 0)
                                                  : (!bow || leg == 3 || !need));
                t.sound = 0;
                conningInput(&t, (Cmd){0});
                assert(!t.sound);
                conningInput(&t, (Cmd){.hit = B});
                assert(t.helm.mode == SEA_STOP);
                conningInput(&t, (Cmd){.hit = B});
                assert(t.page == PLAY);
                t.page = SHIP_PAGE;
            }
        }
    }
}
static void leaveRoom(void) {
    for (int leg = 0; leg < 4; leg++)
        for (int i = 0; i < BUOY_COUNT; ++i) {
            int before = buoyCenter(leg, i - 1), next = buoyCenter(leg, i);
            ShipWatch t = {.leg = leg,
                           .mark = i,
                           .course = before,
                           .keel = before,
                           .trim = next - before - buoyStream(leg, i)};
            float last = before;
            for (int n = 0; n <= SEA_PACE; ++n) {
                t.step = n;
                float x = keelX(&t);
                assert((next - x) * (next - before) >= 0 && (x - last) * (next - before) >= 0);
                // A little over a metre to clear the wide part of the
                // hull at each gate. The rest of the turn happens in open water.
                if (n <= SEA_PACE / 10)
                    assert(fabsf(x - before) * 2.39f < .26f);
                if (SEA_PACE - n <= SEA_PACE / 10)
                    assert(fabsf(next - x) * 2.39f < .26f);
                last = x;
                if (n < SEA_PACE) {
                    ShipWatch change = t;
                    change.keel = x;
                    change.start = n;
                    change.trim += change.trim > 0 ? -1 : 1;
                    assert(keelX(&change) == x);
                }
            }
            assert(last == next);
        }
}

void shipChecks(void) {
    leaveRoom();
    callsFromBow();
    rigChecks();
    menuChecks();
    checkLinks();
    for (int leg = 0; leg < 4; leg++)
        for (int i = 0; i < BUOY_COUNT; i++) {
            Game t = {.p = {.area = SHIP_DECK, .pets = WALKIES},
                      .page = SHIP_PAGE,
                      .helm = {.leg = leg,
                               .mark = i,
                               .course = buoyCenter(leg, i - 1),
                               .mode = SEA_RUN,
                               .slow = true}};
            int center = buoyCenter(leg, i);
            int trimNeeded = center - t.helm.course - buoyStream(leg, i);
            assert(trimNeeded >= -SEA_TRIM && trimNeeded <= SEA_TRIM);
            conningInput(&t, (Cmd){.hit = Y});
            assert(t.helm.trim == trimNeeded && helmGoal(&t.helm) == center && t.helm.waited &&
                   !t.helm.step);
            conningInput(&t, (Cmd){.hit = A});
            controllerAway(&t);
            assert(t.helm.step == 1 && t.helm.mode == SEA_STOP);
            passageInput(&t, (Cmd){.hit = A});
            for (int v = 1; v < SEA_PACE; v++)
                passageInput(&t, (Cmd){0});
            assert(!t.helm.misses && t.helm.mark == i + 1 && t.helm.course == center);
        }
    printf(
        "PASS nine rig settings, 32 pots, 512 evidence sets, four tides and all 16 dog assists\n");
}
