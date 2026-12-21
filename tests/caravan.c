#include "pilot.h"

static void speak(int id, const char *word, const char *frame) {
    assert(nearest(&g) == id);
    press(A);
    assert(g.page == TALK && strstr(g.msg, word));
    pauseSteps(42);
    if (frame)
        mark(frame);
    press(B);
    assert(g.page == PLAY && g.card == CARD_OK);
}

static void pickUp(int n) {
    const int id = FREIGHT_1 + n - 1;
    go(sites[id].x, -9.48f);
    use(id);
    assert(g.caravan.carrying == n && goodsHere(g.p.amber, n));
    assert(valid(&g.p));
}

static void putDown(int n, int side) {
    int id = SHORT_PAN + side;
    go(sites[id].x, -6.28f);
    use(id);
    assert(!g.caravan.carrying && !goodsHere(g.p.amber, n) && valid(&g.p));
}

static void moveLoad(int n, int side) {
    pickUp(n);
    putDown(n, side);
}

static void loadBridge(bool returning) {
    go(0, -6.72f);
    if (!returning) {
        look(0, 9, .018f);
        pauseSteps(124);
        mark("underTheRoad");
        speak(FAIRE_VOICE, "seven", "overWater");
        press(SELECT);
        press(A);
        mark("fairPlan");
        press(B);
        press(B);
        // A tempting first balance leaves no possible second one.
        // Go back out and prove both the load and the way home survive it.
        moveLoad(3, 0);
        moveLoad(4, 0);
        assert(correctLoad(g.p.amber, 0));
        pickUp(2);
        press(B);
        assert(!g.dodge && !g.caravan.carrying && goodsHere(g.p.amber, 2));
        go(0, -7.65f);
        go(0, -14.76f);
        use(FAIR_OUT);
        assert(g.p.area == FIELD && goal(&g)->site == TOLL_STAIR);
        resumeTrip();
        seek(TOLL_STAIR, NULL);
        use(TOLL_STAIR);
        assert(correctLoad(g.p.amber, 0) && g.p.area == UNDERFAIR);
        go(0, -8.28f);
        pickUp(3);
        assert(!correctLoad(g.p.amber, 0));
        putDown(3, 1);
        pickUp(4);
        press(B);
        assert(!panGoods(g.p.amber, 0) && goodsHere(g.p.amber, 4));
    } else {
        // No introduction at the tube. Use the other solution, east first.
        moveLoad(3, 1);
    }
    int a = returning ? 2 : 1, b = returning ? 5 : 6;
    moveLoad(a, 0);
    resumeTrip();
    assert(!g.caravan.carrying && !goodsHere(g.p.amber, 3) && !goodsHere(g.p.amber, a));
    pickUp(b);
    if (!returning) {
        look(-5, -4.5f, .24f);
        mark("carryGear");
    }
    putDown(b, 0);
    assert(correctLoad(g.p.amber, 0) && !correctLoad(g.p.amber, 1));
    moveLoad(returning ? 1 : 2, 1);
    pickUp(returning ? 6 : 5);
    if (!returning) {
        look(4, -2, .076f);
        mark("lastBundle");
    }
    putDown(returning ? 6 : 5, 1);
    assert((g.p.amber & FAIR_SPAN) && g.caravan.lowering);
    if (!returning) {
        go(1, -6.21f);
        look(0, 10, .005f);
        pauseSteps(112);
        mark("bridgeDown");
    }
    pauseSteps(SPAN_TICKS);
    resumeTrip();
    assert(!g.caravan.lowering && (g.p.amber & FAIR_SPAN));
}

static void beetle(bool returning) {
    go(0, -6.36f);
    go(0, 4.88f);
    if (!returning) {
        look(.6f, 8, .156f);
        pauseSteps(98);
        mark("theOtherSide");
        go(7, 10.82f);
        speak(TOLL_RULE, "passengers", "sixLegs");
    }
    go(1.3f, 6);
    speak(IRIS_WAIN, "dry one", returning ? NULL : "ropeMaker");
    go(-2.13f, 7.75f);
    look(-3.7f, 8, .329f);
    speak(PENNY, "five more", returning ? NULL : "lampBeetle");
    assert(g.p.amber & COAXED);
    if (!returning) {
        go(-.44f, 5.52f);
        go(-.44f, -6.4f);
        pauseSteps(22);
        assert(g.caravan.waiting && !(g.p.amber & LED_ACROSS));
        mark("pennyWaits");
        resumeTrip();
        assert(g.p.amber & COAXED);
        go(-.42f, 5.64f);
        assert(!g.caravan.waiting && g.notice && strstr(g.msg, "lamp again"));
        mark("guidingAgain");
        go(-1.72f, 7.47f);
    }
    go(-.31f, 5.71f);
    look(0, 8, .235f);
    for (int i = 0; i < 6; i++) {
        go(0, 4.41f - i * 2.36f);
        pauseSteps(49);
        if (i == 2 && !returning)
            mark("twoLamps");
    }
    go(0, -8.51f);
    pauseSteps(90);
    assert(g.p.amber & LED_ACROSS);
    resumeTrip();
    assert(g.p.amber & LED_ACROSS);
    if (returning) {
        go(0, -15);
        use(FAIR_OUT);
    } else {
        go(-11.9f, -7.1f);
        use(BOAT_OUT);
        assert(g.p.amber & HATCH_FREE);
    }
    assert(g.p.area == FIELD && (g.p.amber & IN_YARD));
}

void amberWalk(bool returning) {
    if (!returning) {
        init(&g);
        press(A);
        press(A);
        assert(g.page == PLAY && !g.p.flags && !g.p.amber);
        mark("aBadWheel");
    }
    int xp = g.p.xp, gold = g.p.gold;
    press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int n = 0; n < g.index.count && g.index.ids[g.index.cursor] != Q_AMBER; n++)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_AMBER);
    if (!returning)
        mark("amberLead");
    press(X);
    resumeTrip();
    assert(!g.p.amber && hasLead(&g.p, Q_AMBER) && g.p.tracked == Q_AMBER);
    if (returning) {
        assert(g.p.area == HOME);
        go(0, -3.45f);
        use(LEAVE);
    }
    seek(HOBB, NULL);
    speak(HOBB, "axle", returning ? NULL : "hobb");
    assert(g.p.amber == MET_HOBB && !anyPages(activeLeads(&g.p)));
    seek(AMBER_WAGON, NULL);
    speak(AMBER_WAGON, "chalk", returning ? NULL : "brokenWheel");
    seek(HOOF_CHALK, returning ? NULL : "chalkRoad");
    speak(HOOF_CHALK, "feeler", returning ? NULL : "chalkBeetle");
    seek(FERRY_BOOTS, returning ? NULL : "wetTracks");
    speak(FERRY_BOOTS, "nail", returning ? NULL : "heelPrint");
    if (!returning) {
        approach(TOLL_STAIR, 24, "weighhouse");
        go(-161, -34.36f);
        look(-162, -42, .041f);
        mark("theScales");
    }
    seek(TOLL_STAIR, NULL);
    if (!returning) {
        look(-162, -42.2f, -.08f);
        mark("tollStair");
    }
    use(TOLL_STAIR);
    if (!returning) {
        pauseSteps(149);
        mark("marketStairs");
    }
    assert(g.p.area == UNDERFAIR && valid(&g.p));
    loadBridge(returning);
    beetle(returning);
    seek(HOBB, returning ? NULL : "welcome");
    speak(HOBB, "sign", returning ? NULL : "partners");
    assert(g.p.xp == xp + 48 && g.p.gold == gold && completed(&g.p, Q_AMBER));
    resumeTrip();
    assert(nearest(&g) == HOBB);
    use(HOBB);
    assert(g.p.xp == xp + 48 && g.p.gold == gold && completed(&g.p, Q_AMBER));
    puts("PASS Amber Caravan, route, bridge, lamp beetle, homecoming, one payout and restart");
}

// No posted lead or meeting with Hobb. Discover the locked hatch,
// read two signals on the road, then enter through the side door.
void westFirst(bool takeFloat) {
    init(&g);
    press(A);
    press(A);
    assert(g.p.tracked == Q_BELL && !g.p.flags);
    hikeTo(-204, -21);
    assert(nearbyPlace(&g) != BARGE && goal(&g)->site == KEEPER);
    look(-204.5f, -19.8f, .289f);
    mark("hatch");
    speak(BARGE_STAIR, "beetle lock", "lockedHatch");
    assert(!g.p.amber && journalRow(&g.p, Q_AMBER) < 0);
    hikeTo(-96, -26);
    use(FERRY_BOOTS);
    assert(g.p.amber == BOOT_MARK && journalRow(&g.p, Q_AMBER) >= 0);
    hikeTo(-37, -49);
    use(HOOF_CHALK);
    assert(g.p.amber == (BOOT_MARK | SAW_CHALK));
    hikeTo(-204, -21);
    use(BARGE_STAIR);
    assert(g.p.area == UNDERFAIR && (g.p.amber & HATCH_FREE));
    resumeTrip();
    assert(!(g.p.amber & MET_HOBB));
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_AMBER; i++)
        press(DOWN);
    assert(g.row == Q_AMBER);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_AMBER);
    look(1, -5, .074f);
    mark("ferryman");
    loadBridge(true);
    if (takeFloat) {
        go(0, -5.82f);
        go(0, 4.92f);
        go(-7.18f, 4.74f);
        look(-10.6f, 4.28f, .29f);
        mark("knottedFloat");
        go(-9, 4.52f);
        int cash = g.p.gold, cordial = g.p.cordial;
        speak(LOCK_BOX, "socks", "floatPay");
        resumeTrip();
        assert(nearest(&g) != LOCK_BOX && findEmpty(&g.p, LOCK_BOX) && g.p.gold == cash + 5 &&
               g.p.cordial == cordial + 2);
        go(0, 4.92f);
        go(0, -5.82f);
    }
    assert(!(g.p.amber & HEARD_IRIS));
    beetle(true);
    assert(!(g.p.amber & MET_HOBB));
    int xp = g.p.xp;
    seek(HOBB, NULL);
    speak(HOBB, "I'm Hobb", "firstHome");
    assert(completed(&g.p, Q_AMBER) && g.p.xp == xp + 48 && !g.p.flags);
    resumeTrip();
    use(HOBB);
    assert(g.p.xp == xp + 48);
    puts("PASS before the wagon, two footprints, side entrance, east first and meeting at home");
}

// Targeted schedule and album fixtures. The controller route earns this
// configuration instead, using both possible pairs of loads.
unsigned amberHousehold(void) {
    unsigned w = MET_HOBB | SAW_FAIR | FAIR_SPAN | MET_IRIS | COAXED | LED_ACROSS | IN_YARD |
                 AMBER_RETURN | (33u << WEST_LOAD) | (22u << EAST_LOAD);
    assert(validAmber(&(Save){.amber = w}));
    return w;
}

// Classify every possible distribution independently from the production
// validator. A player can recall any occupied hook at the original stall.
void amberChecks(void) {
    Game sim = {0};
    int accepted = 0, solved = 0;
    Save p = {.hp = 100, .area = UNDERFAIR, .x = 0, .z = -8, .tracked = Q_AMBER};
    for (unsigned a = 0; a < 64; a++)
        for (unsigned b = 0; b < 64; b++) {
            int l = 0, r = 0, ls = 0, rs = 0;
            for (int j = 0; j < 6; j++) {
                if (a & (1u << j)) {
                    ++l;
                    ls += j + 1;
                }
                if (b & (1u << j)) {
                    ++r;
                    rs += j + 1;
                }
            }
            bool legal = !(a & b) && l <= 2 && r <= 3;
            bool span = l == 2 && r == 3 && ls == 7 && rs == 10;
            unsigned w = SAW_FAIR | (a << WEST_LOAD) | (b << EAST_LOAD);
            p.amber = w;
            assert(validAmber(&p) == (legal && !span));
            p.amber |= FAIR_SPAN;
            assert(validAmber(&p) == (legal && span));
            if (!legal)
                continue;
            ++accepted;
            if (span) {
                ++solved;
                continue;
            }
            for (int j = 0; j < 6; j++)
                if ((a | b) & (1u << j)) {
                    sim.p = p;
                    sim.p.amber = w;
                    sim.caravan = (Caravan){0};
                    int id = FREIGHT_1 + j;
                    amberAct(&sim, id);
                    assert(sim.caravan.carrying == j + 1 && goodsHere(sim.p.amber, j + 1));
                    Cmd put = {.hit = B};
                    fairStep(&sim, &put);
                    assert(!sim.caravan.carrying && !put.hit && validAmber(&sim.p));
                    unsigned mask = 1u << j;
                    assert(panGoods(sim.p.amber, 0) == (a & ~mask) &&
                           panGoods(sim.p.amber, 1) == (b & ~mask));
                }
        }
    assert(solved == 2 && accepted > 200);
    for (int i = FREIGHT_1; i <= FREIGHT_6; ++i) {
        assert(cameraBlocked(UNDERFAIR, sites[i].x, sites[i].z, .98f));
        assert(!cameraBlocked(UNDERFAIR, sites[i].x, sites[i].z, 1.45f));
        assert(solid(UNDERFAIR, sites[i].x, sites[i].z, .31f));
    }
    p.amber = SAW_FAIR;
    resume(&sim, p);
    for (int i = 0; i < 240; i++) {
        step(&sim, (Cmd){.z = 1, .hit = i % 54 == 0 ? Y : 0, .held = SPRINT});
        Save resting = safeProfile(&sim);
        assert(resting.z <= -3.55f && valid(&resting));
        assert(!solid(UNDERFAIR, resting.x, resting.z, .31f));
    }
    p.z = 7;
    assert(!valid(&p));
    p.amber = amberHousehold() & ~(IN_YARD | AMBER_RETURN);
    assert(valid(&p));
    p.area = FIELD;
    assert(!valid(&p));
    // A barge prompt used to swallow the school rubbing when approached
    // from Willowwood. Validate the entire overlap, including the unlocked door.
    p.amber = amberHousehold() | HATCH_FREE;
    resume(&sim, p);
    int bank = 0;
    for (int j = -112; j <= -79; j++)
        for (int i = -839; i <= -775; i++) {
            sim.p.x = i * .25f;
            sim.p.z = j * .25f;
            if (nearbyPlace(&sim) == BARGE) {
                ++bank;
                assert(nearest(&sim) != BARGE_STAIR);
            }
        }
    assert(bank > 200);
    printf("PASS all 4096 pan pairs, %d legal, two solutions, recalls, jumps and %d barge "
           "approaches\n",
           accepted, bank);
}
