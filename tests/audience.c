#include "pilot.h"

static Game firstWire(int repair, int aloud) {
    Game t = {.page = PLAY,
              .p = {.hp = 100,
                    .area = FIRST_FURNACE,
                    .ember = ENTERED_EMBER,
                    .ashbank = BREAD_DELIVERED,
                    .bellows = GREY_DELIVERED,
                    .debt = HEARING_SETTLED | (aloud ? ALL_THE_NAMES : 0),
                    .furnace = DAWN_JAWS}};
    Save *p = &t.p;
    if (repair != NEW_JAWS) {
        p->furnace = TO_THE_WORKS | THREE_COLD | TWO_WARM | LOAD_STRUCK | repair * WHEEL_STEP;
        p->furnace |= repair == OLD_FLOAT
                          ? SAW_STORE | DRIFT_HOME * DRIFT_STEP
                          : SAW_BEDS | FOUND_SEAM | 2 * WEST_CUT | EAST_CUT | CHANNEL_CUT;
    }
    assert(validDebt(p) && validFurnace(p) && validAudience(p));
    assert(audienceOpen(p) && audienceTask(p, Q_AUDIENCE)->site == RELAY_STEPS);
    return t;
}
static void tapWire(Game *t, unsigned key) {
    assert(t->page == AUDIENCE_PAGE);
    audienceInput(t, (Cmd){.hit = key, .held = key});
    assert(validAudience(&t->p));
}
static void useWire(Game *t, int site, int mode) {
    assert(t->page == PLAY && t->p.area == sites[site].area);
    assert(!audienceVisit(t, site));
    if (mode < 0)
        assert(t->page == PLAY && t->p.area == -mode);
    else
        assert(t->page == AUDIENCE_PAGE && t->audience.mode == mode);
    assert(validAudience(&t->p));
}
static void markHeat(Game *t, int mask) {
    for (int i = 0; i < 4; i++) {
        if (mask & (1 << t->audience.row))
            tapWire(t, A);
        tapWire(t, RIGHT);
    }
    assert(mask == t->audience.marks);
    tapWire(t, X);
}
static void solveFrom(Game *t) {
    for (int i = 0; i < 9 && relayMove(t->p.audience) < 4; i++) {
        int need = relayHint(&t->p);
        if (need < 0) {
            assert(relayMove(t->p.audience) >= 2);
            tapWire(t, L);
        } else {
            assert(need && tryRelay(&t->p, need) == PULL_OK);
            markHeat(t, need);
        }
    }
    assert(relayMove(t->p.audience) == 4 && t->audience.mode == RELAY_HELD);
    assert(t->p.xp == 60);
}
// Recover from every reachable arrangement, including those which pass
// the first three bells but will freeze a room on the fourth.
static int traceRelay(const Game *start, int *count) {
    int turn = relayMove(start->p.audience);
    assert(validAudience(&start->p));
    Game guided = *start;
    solveFrom(&guided);
    ++*count;
    if (turn == 4)
        return 1;
    int complete = 0;
    for (int mask = 0; mask < 16; mask++) {
        Game t = *start;
        unsigned before = t.p.audience;
        int result = tryRelay(&t.p, mask);
        markHeat(&t, mask);
        if (result != PULL_OK) {
            assert(t.p.audience == before && t.p.xp == 0 && t.audience.result == result);
            tapWire(&t, B);
            useWire(&t, WATCH_TEST, RELAY_BOARD);
            assert(!t.audience.marks && !t.audience.result);
            solveFrom(&t);
        } else {
            assert(relayMove(t.p.audience) == turn + 1);
            complete += traceRelay(&t, count);
            if (turn < 3) {
                tapWire(&t, L);
                assert(t.p.audience == before && !t.p.xp);
            }
        }
    }
    return complete;
}

static void paper(Game *t) {
    useWire(t, RED_WRIT, WRIT_SHEET);
    tapWire(t, A);
    assert(t->audience.mode == RETURN_SEALED);
    tapWire(t, B);
    tapWire(t, B);
    assert(!veskaAnswer(t->p.audience));
    useWire(t, RED_WRIT, WRIT_SHEET);
    tapWire(t, A);
    tapWire(t, A);
    assert(t->audience.mode == ORDER_CLOSED && !(t->p.audience & (MET_VESKA | LIT_LOFT)));
    tapWire(t, B);
}
static void meet(Game *t, int reply) {
    useWire(t, WALK_LIFT, -HIGH_WALK);
    assert(audienceTask(&t->p, Q_AUDIENCE)->site == VESKA);
    useWire(t, VESKA, VESKA_GREETS);
    tapWire(t, B);
    assert(!veskaAnswer(t->p.audience));
    useWire(t, VESKA, VESKA_GREETS);
    tapWire(t, A);
    assert(t->audience.mode == VESKA_LIGHTS && (t->p.audience & LIT_LOFT));
    tapWire(t, A);
    assert(t->audience.mode == VESKA_LIGHTS && t->audience.age == LOFT_CATCHES);
    tapWire(t, A);
    assert(t->audience.mode == VESKA_ASKS);
    for (int i = 0; i < 152; i++)
        tapWire(t, 0);
    assert(t->audience.age == 120 && !veskaAnswer(t->p.audience));
    tapWire(t, B);
    useWire(t, WALK_RETURN, -RELAY_ROOM);
    useWire(t, RED_WRIT, WRIT_SHEET);
    tapWire(t, A);
    assert(!veskaAnswer(t->p.audience) && t->page == PLAY);
    useWire(t, WALK_LIFT, -HIGH_WALK);
    useWire(t, VESKA, VESKA_ASKS);
    tapWire(t, A);
    tapWire(t, B);
    assert(!veskaAnswer(t->p.audience) && t->audience.mode == VESKA_ASKS);
    if (reply >= ROPE_PROOF && reply <= PIPE_PROOF) {
        tapWire(t, DOWN);
        tapWire(t, A);
        assert(t->audience.mode == SHOW_PROOF);
        for (int n = 0; n < 3 && audienceProof(&t->p, t->audience.row) != reply; n++)
            tapWire(t, DOWN);
    } else if (reply == MY_TRIAL)
        tapWire(t, UP);
    else if (reply == SEE_HER_ORDER) {
        tapWire(t, DOWN);
        tapWire(t, DOWN);
    }
    tapWire(t, A);
    assert(t->audience.mode == ANSWER_READ && t->audience.pending == reply);
    tapWire(t, A);
    assert(t->audience.mode == VESKA_REPLIES);
    tapWire(t, B);
    useWire(t, WALK_RETURN, -RELAY_ROOM);
}

static void answerCase(Game t, int reply, bool keep) {
    if (reply == PIPE_PROOF) {
        t.p.debt = (t.p.debt & ~DEBT_PEAL) | DEBT_PIPE | (CASE_NOTE << MAP_LEAF) |
                   (CASE_NOTE << TEXT_LEAF);
        assert(validDebt(&t.p) && !audienceProof(&t.p, 2));
    }
    unsigned works = t.p.furnace, hearing = t.p.debt;
    useWire(&t, RELAY_STEPS, -RELAY_ROOM);
    assert(audienceVisit(&t, WATCH_TEST) && !relayMove(t.p.audience));
    assert(audienceVisit(&t, STORED_BRICK));
    if (reply == MY_TRIAL) {
        useWire(&t, WATCH_TEST, RELAY_BOARD);
        solveFrom(&t);
        tapWire(&t, B);
    }
    if (reply == SEALED_REPLY)
        paper(&t);
    else
        meet(&t, reply);
    assert(veskaAnswer(t.p.audience) == reply);
    assert(t.p.xp == (reply == MY_TRIAL ? 80 : 20));
    if (reply != MY_TRIAL) {
        assert(audienceTask(&t.p, Q_AUDIENCE)->site == WATCH_TEST);
        int old = t.p.xp;
        useWire(&t, WATCH_TEST, RELAY_BOARD);
        for (int n = 0; n < 4; n++)
            markHeat(&t, relayHint(&t.p));
        assert(t.p.xp == old + 60);
        tapWire(&t, B);
    }
    assert(audienceTask(&t.p, Q_AUDIENCE)->site == RELAY_BACK);
    useWire(&t, RELAY_BACK, -FIRST_FURNACE);
    assert(audienceTask(&t.p, Q_AUDIENCE)->site == MALKA);
    assert(!furnaceVisit(&t, MALKA) && t.audience.mode == KEY_OFFER);
    if (keep)
        tapWire(&t, DOWN);
    tapWire(&t, A);
    assert(t.audience.mode == KEY_CONFIRM);
    tapWire(&t, B);
    assert(t.audience.row == keep && !(t.p.audience & OATH_MADE));
    tapWire(&t, A);
    tapWire(&t, A);
    assert(t.audience.mode == KEY_KEPT && !!(t.p.audience & ON_THE_STREET) != keep);
    assert(t.p.xp == 135 && completed(&t.p, Q_AUDIENCE));
    tapWire(&t, B);
    winterBranches(&t.p);
    assert(!furnaceVisit(&t, MALKA) && t.audience.mode == KEY_KEPT);
    tapWire(&t, A);
    useWire(&t, RELAY_STEPS, -RELAY_ROOM);
    useWire(&t, WATCH_TEST, RELAY_HELD);
    tapWire(&t, L);
    tapWire(&t, A);
    useWire(&t, RED_WRIT, ORDER_CLOSED);
    tapWire(&t, A);
    assert(audienceVisit(&t, TWO_KEYS));
    useWire(&t, WALK_LIFT, -HIGH_WALK);
    useWire(&t, VESKA, VESKA_REPLIES);
    tapWire(&t, A);
    assert(t.p.audience & MET_VESKA);
    assert(veskaAnswer(t.p.audience) == reply && t.p.xp == 135);
    assert(t.p.debt == hearing && t.p.furnace == (works | MET_MALKA));
    assert(!audienceTask(&t.p, Q_AUDIENCE) && validAudience(&t.p));
}

void audienceChecks(void) {
    int states = 0, routes = 0;
    for (int n = NEW_JAWS; n <= OPEN_SEAM; n++) {
        Game t = firstWire(n, 0);
        useWire(&t, RELAY_STEPS, -RELAY_ROOM);
        assert(audienceVisit(&t, STORED_BRICK));
        useWire(&t, WATCH_TEST, RELAY_BOARD);
        assert(traceRelay(&t, &states) == 1);
        assert(tryRelay(&t.p, 16) == BAD_DRAFT);
        for (int heard = 0; heard < 2; heard++)
            for (int reply = SEALED_REPLY; reply <= MY_TRIAL; reply++)
                for (int keep = 0; keep < 2; keep++) {
                    answerCase(firstWire(n, heard), reply, keep);
                    routes++;
                }
    }
    Game base = firstWire(NEW_JAWS, 0);
    Save b = base.p;
    b.audience = INTO_RELAY;
    assert(validAudience(&b));
    b.area = HIGH_WALK;
    assert(!validAudience(&b));
    b.area = RELAY_ROOM;
    const unsigned bad[] = {
        0,
        SEEN_WALK,
        INTO_RELAY | LIT_LOFT,
        INTO_RELAY | MET_VESKA,
        INTO_RELAY | OATH_MADE,
        INTO_RELAY | ON_THE_STREET,
        INTO_RELAY | PULL_STEP,
        INTO_RELAY | TRIED_BRICK | 0x50u * PULL_STEP,
        INTO_RELAY | TRIED_BRICK | 0xfu * PULL_STEP,
        INTO_RELAY | SEEN_WALK | MET_VESKA | LIT_LOFT | ANSWER_STEP * PIPE_PROOF,
        INTO_RELAY | SEEN_WALK | MET_VESKA | LIT_LOFT | ANSWER_STEP * MY_TRIAL,
        INTO_RELAY | READ_WRIT | MET_VESKA | SEEN_WALK | ANSWER_STEP * SEALED_REPLY,
        INTO_RELAY | (1u << 27)};
    for (int i = 0; i < COUNT(bad); i++) {
        b.audience = bad[i];
        assert(!validAudience(&b));
    }
    assert(routes == 84);
    printf("PASS %d answers, shifts and oaths, hints from %d states, both settlements, refusal and return\n", routes,
           states);
}

static void touchWire(int site, int mode) {
    strollTo(site);
    if (nearest(&g) != site)
        fprintf(stderr, "Expected %s, got %d at %.2f %.2f\n", sites[site].name, nearest(&g), g.p.x,
                g.p.z);
    assert(nearest(&g) == site);
    press(A);
    assert(valid(&g.p));
    if (mode < 0)
        assert(g.page == PLAY && g.p.area == -mode);
    else
        assert(g.page == AUDIENCE_PAGE && g.audience.mode == mode);
}

static void chooseFire(int mask) {
    assert(g.audience.mode == RELAY_BOARD && !g.audience.marks && !g.audience.row);
    for (int i = 0; i < 4; i++) {
        if (i)
            press(RIGHT);
        if (mask & (1 << i))
            press(A);
    }
    assert(g.audience.marks == mask);
}

static void onWatch(bool old) {
    strollTo(STORED_BRICK);
    signSays(STORED_BRICK, "bell", "heldEmber");
    touchWire(WATCH_TEST, RELAY_BOARD);
    mark("firstShutter");
    press(X);
    assert(g.audience.result != PULL_OK && !relayMove(g.p.audience));
    mark("noFires");
    press(Y);
    mark("adviceAtOne");
    press(B);
    int room = old ? LINEN_COAL : LOFT_COAL;
    assert(firstEmber(&g.p) == room);
    touchWire(WATCH_TEST, RELAY_BOARD);
    chooseFire(THREE_ROOMS ^ room);
    press(X);
    assert(relayMove(g.p.audience) == 1);
    press(L);
    assert(!relayMove(g.p.audience));
    int moves[] = {THREE_ROOMS ^ room, room | BANK_COAL, THREE_ROOMS ^ room, room};
    const char *cards[] = {"bellOne", "bellTwo", "bellThree", "bellFour"};
    for (int i = 0; i < 4; i++) {
        if (i == 2) {
            press(B);
            resumeTrip();
            touchWire(WATCH_TEST, RELAY_BOARD);
        }
        chooseFire(moves[i]);
        mark(cards[i]);
        press(X);
        assert(relayMove(g.p.audience) == i + 1 && valid(&g.p));
    }
    assert(g.audience.mode == RELAY_HELD);
    mark("stayedWarm");
    press(B);
    touchWire(WATCH_TEST, RELAY_HELD);
    press(B);
}

static void aboveTheWires(void) {
    touchWire(WALK_LIFT, -HIGH_WALK);
    look(0, 4.28f, .08f);
    mark("queenOnTheWalk");
    strollTo(LOFT_LIGHT);
    signSays(LOFT_LIGHT, "frost", "circleInThePane");
    touchWire(VESKA, VESKA_GREETS);
    mark("keeperOfTheLastFire");
    press(A);
    assert(g.audience.mode == VESKA_LIGHTS);
    pauseSteps(18);
    mark("herBareHand");
    pauseSteps(10);
    mark("unlitPane");
    pauseSteps(16);
    mark("lightTheLoft");
    pauseSteps(30);
    mark("boyAtTheSill");
    press(A);
    assert(g.audience.mode == VESKA_ASKS);
    mark("whoseHouse");
    press(B);
    resumeTrip();
    touchWire(VESKA, VESKA_ASKS);
    press(DOWN);
    press(A);
    assert(g.audience.mode == SHOW_PROOF);
    mark("fromTheAbbey");
    press(DOWN);
    press(A);
    assert(g.audience.mode == ANSWER_READ && g.audience.pending == PIPE_PROOF);
    mark("showThePipe");
    press(A);
    assert(g.audience.mode == VESKA_REPLIES && veskaAnswer(g.p.audience) == PIPE_PROOF);
    mark("countAgain");
    press(B);
    strollTo(LOFT_LIGHT);
    signSays(LOFT_LIGHT, "rays", "windowSun");
    touchWire(WALK_RETURN, -RELAY_ROOM);
}

void hearVeska(bool old) {
    assert(g.page == PLAY && g.p.area == FIELD && completed(&g.p, Q_FURNACE) && !g.p.audience);
    int xp = g.p.xp, coins = g.p.gold;
    unsigned repair = g.p.furnace;
    strollTo(bellSite(MAP_VALE));
    ringFor(MAP_EMBER);
    touchWire(WHITE_ARCH, -ASHBANK);
    touchWire(KILN_GATE, -KILN_YARD);
    touchWire(IRON_STAIR, -FIRST_FURNACE);
    look(5.78f, 11.89f, .1f);
    strollTo(RELAY_STEPS);
    look(5.78f, 12.15f, .01f);
    mark("letterUp");
    touchWire(RELAY_STEPS, -RELAY_ROOM);
    look(0, 4, .07f);
    mark("watchRoom");
    if (g.p.tracked != Q_AUDIENCE) {
        press(SELECT);
        for (int i = 0; i < QUEST_COUNT && g.row != Q_AUDIENCE; i++)
            press(DOWN);
        assert(g.row == Q_AUDIENCE);
        press(X);
    }
    press(SELECT);
    mark("sealByWire");
    press(A);
    assert(g.page == MAP);
    mark("relayMap");
    press(B);
    press(B);
    touchWire(RED_WRIT, WRIT_SHEET);
    mark("orderInRed");
    press(A);
    mark("closeTheLetter");
    press(B);
    assert(g.audience.mode == WRIT_SHEET && !veskaAnswer(g.p.audience));
    if (old) {
        press(B);
        aboveTheWires();
    } else {
        press(A);
        press(A);
        assert(g.audience.mode == ORDER_CLOSED && veskaAnswer(g.p.audience) == SEALED_REPLY);
        mark("stillSealed");
        press(B);
    }
    assert(g.p.xp == xp + 20);
    onWatch(old);
    assert(g.p.xp == xp + 80);
    touchWire(RELAY_BACK, -FIRST_FURNACE);
    touchWire(MALKA, KEY_OFFER);
    mark("makerOfKeys");
    if (!old)
        press(DOWN);
    press(A);
    mark("theSecondHand");
    press(B);
    assert(g.audience.mode == KEY_OFFER && !(g.p.audience & OATH_MADE));
    press(A);
    press(A);
    assert(g.audience.mode == KEY_KEPT && completed(&g.p, Q_AUDIENCE));
    assert(!!(g.p.audience & ON_THE_STREET) == old);
    mark("keysKept");
    press(B);
    resumeTrip();
    touchWire(MALKA, KEY_KEPT);
    press(B);
    touchWire(RELAY_STEPS, -RELAY_ROOM);
    touchWire(RED_WRIT, ORDER_CLOSED);
    mark("onlyACopy");
    press(B);
    strollTo(TWO_KEYS);
    signSays(TWO_KEYS, old ? "hole" : "lines", "ironAndInk");
    touchWire(RELAY_BACK, -FIRST_FURNACE);
    touchWire(WORKS_STAIR, -KILN_YARD);
    touchWire(YARD_LANE, -ASHBANK);
    touchWire(ASH_OUT, -EMBERFALL);
    ringFor(MAP_VALE);
    resumeTrip();
    assert(g.page == PLAY && g.p.area == FIELD && g.p.tracked == Q_AUDIENCE);
    assert(g.p.furnace == repair && g.p.xp == xp + 135 && g.p.gold == coins);
    assert(!!(g.p.audience & MET_VESKA) == old);
    printf("Audience %x, %d XP, %d coins\n", g.p.audience, g.p.xp, g.p.gold);
}
