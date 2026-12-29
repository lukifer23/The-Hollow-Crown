#include "pilot.h"
#include "conversations.h"

static void midway(int mode) {
    if (g.page != THURSDAY || g.midway.mode != mode)
        fprintf(stderr, "Thursday wanted %d, page %d mode %d at %s. Stamps %04x\n", mode, g.page,
                g.midway.mode, places[g.p.area].name, g.p.thursday);
    assert(g.page == THURSDAY && g.midway.mode == mode && valid(&g.p));
}
static void fairNotice(void) {
    assert(thursdayOpen(&g.p) && !g.p.thursday && !hasLead(&g.p, Q_THURSDAY));
    press(SELECT);
    assert(g.page == BOOK && journalRow(&g.p, Q_THURSDAY) < 0);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int k = 0; k < g.index.count && g.index.ids[g.index.cursor] != Q_THURSDAY; k++)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_THURSDAY);
    mark("aTicketOnATowel");
    press(X);
    assert(g.page == PLAY);
    resumeTrip();
    assert(g.p.tracked == Q_THURSDAY && hasLead(&g.p, Q_THURSDAY));
}

static void ropeEnd(int i) {
    assert(goal(&g)->site == NET_ROPE + i);
    go(sites[NET_ROPE + i].x, 1.2f);
    look(sites[NET_ROPE + i].x, 2.2f, .1f);
    assert(nearest(&g) == NET_ROPE + i);
    press(A);
    assert(g.page == TALK);
    sayGoodbye();
}
static void freeKnot(void) {
    if (g.p.calls & KNOT_DONE) {
        assert(goal(&g)->site == TIN_SALT);
        return;
    }
    assert(goal(&g)->site == CALL_DOOR + TANGLE);
    int xp = g.p.xp, gold = g.p.gold;
    strollTo(CALL_DOOR + TANGLE);
    press(A);
    assert(g.p.area == NET_LOFT);
    ropeEnd(2);
    ropeEnd(0);
    ropeEnd(1);
    assert(g.p.xp == xp + 25 && g.p.gold == gold + 20 && (g.p.calls & KNOT_DONE));
    assert(goal(&g)->site == CALL_OUT + TANGLE);
    go(0, -2.9f);
    look(0, -4.2f, .1f);
    use(CALL_OUT + TANGLE);
    assert(g.page == PLAY && g.p.area == FIELD && goal(&g)->site == TIN_SALT);
    resumeTrip();
}
static void cord(int place, const char *view) {
    int site = TIN_SALT + place;
    assert(g.p.area == sites[site].area && midwayTown(&g.p) == place && thursdaySite(&g.p, site));
    if (!completed(&g.p, Q_THURSDAY))
        assert(goal(&g)->site == site);
    if (view) {
        followSpot(&g, site);
        approach(site, 3.235f, NULL);
        float x = sites[site].x, z = sites[site].z;
        look(x - .435f * (z - g.p.z), z + .435f * (x - g.p.x), -.253f);
        pauseSteps(126);
        mark(view);
    }
    strollTo(site);
    assert(nearest(&g) == site);
    if (view) {
        pauseSteps(16);
        mark((const char *[]){"theFirstCord", "theTeaCord", "theBootCord"}[place]);
    }
    press(A);
    if (g.midway.mode == TIN_TALK) {
        midway(TIN_TALK);
        mark("noViewAtAll");
        press(A);
    }
    midway(TIN_MENU);
}
static void sendIt(int to) {
    midway(TIN_MENU);
    press(X);
    midway(TIN_ROADS);
    if (g.midway.choice != to)
        press(RIGHT);
    assert(g.midway.choice == to);
    if (to == AT_TWILLS)
        mark("offToTheTree");
    press(A);
    midway(TIN_GONE);
    assert(midwayTown(&g.p) == to);
    pauseSteps(30);
    press(A);
    assert(g.page == PLAY);
    resumeTrip();
    assert(midwayTown(&g.p) == to);
}
static void socks(bool live) {
    press(A);
    midway(TIN_RULES);
    mark("threeWetSocks");
    press(live ? A : X);
    midway(TIN_CATCH);
    press(RIGHT);
    if (live)
        pauseSteps(38);
    else
        press(A);
    int at = g.midway.spin;
    press(START);
    midway(TIN_BREAK);
    pauseSteps(40);
    assert(g.midway.spin == at);
    press(A);
    midway(TIN_CATCH);
    mark("sockOnTheWind");
    for (int n = 0; n < SOCKS_TO_NET; n++) {
        assert(g.midway.count == n);
        int peg = (int[]){3, 0, 3}[n];
        assert(sockPeg(&g.midway) == peg);
        while (g.midway.pos != peg)
            press(g.midway.pos > peg ? LEFT : RIGHT);
        if (!live)
            for (int j = 0; j < 3 && !g.midway.hook; ++j)
                press(A);
        for (int k = 0; k < 160 && g.midway.mode == TIN_CATCH && g.midway.count == n; k++)
            pauseSteps(1);
    }
    midway(TIN_STAMP);
    assert(g.midway.first && g.midway.bright && (g.p.thursday & SOCK_STAR));
    press(A);
    midway(TIN_MENU);
    mark("stampFromSaltwake");
}
static void seat(int at) {
    for (int j = 0; j < GOOSE_SEATS && g.midway.pos != at; ++j)
        press(RIGHT);
    assert(g.midway.pos == at);
    press(A);
}
static void goose(bool far) {
    press(A);
    midway(TIN_RULES);
    press(A);
    midway(TIN_BALANCE);
    mark("putTheKettleOn");
    seat(1);
    assert(g.midway.note == TIN_OCCUPIED && !g.midway.count);
    seat(far ? 5 : 4);
    seat(0);
    seat(2);
    assert(g.midway.count == 3 && teaTip(&g.midway, false) < 0);
    pauseSteps(22);
    mark("tooMuchTea");
    press(X);
    press(X);
    seat(2);
    seat(far ? 3 : 5);
    assert(g.midway.won && !teaTip(&g.midway, false));
    pauseSteps(22);
    mark("steadyAsAGoose");
    press(A);
    midway(TIN_STAMP);
    assert(g.midway.bright == far && g.midway.first);
    press(A);
}
static void slideBoot(int key) {
    press(key);
    for (int n = 0; n < 3 * JIG_STEP && g.midway.slide; ++n)
        pauseSteps(1);
    assert(!g.midway.slide);
}
static void boots(void) {
    press(A);
    midway(TIN_RULES);
    press(A);
    midway(TIN_SLIDE);
    mark("twoBoots");
    slideBoot(RIGHT);
    slideBoot(UP);
    assert(g.midway.pos == JIG_FLAG && !g.midway.won && g.midway.note == TIN_NEED_BELLS);
    press(X);
    assert(g.midway.pos == JIG_START && !g.midway.moves);
    slideBoot(UP);
    slideBoot(RIGHT);
    assert(g.midway.pos == 11 && g.midway.struck == 4);
    mark("oneSlipperyStep");
    slideBoot(UP);
    slideBoot(LEFT);
    slideBoot(DOWN);
    assert(g.midway.struck == 7 && g.midway.pos == 14);
    mark("threeLittleBells");
    slideBoot(UP);
    slideBoot(RIGHT);
    assert(g.midway.won && g.midway.moves == JIG_PAR);
    press(A);
    midway(TIN_STAMP);
    assert(g.midway.first && g.midway.bright);
    press(A);
}
static void remember(int who, unsigned bit, const char *says, const char *view) {
    strollTo(who);
    press(A);
    assert(g.page == TALK && g.dialog == who && (g.p.thursday & bit) && strstr(g.msg, says));
    pauseSteps(30);
    mark(view);
    sayGoodbye();
    assert(g.page == PLAY && valid(&g.p));
    // The visiting line cannot swallow the regular conversation.
    press(A);
    assert(g.page == TALK && g.dialog == who && !strstr(g.msg, says));
    sayGoodbye();
}

static void marchBy(bool wave, bool first) {
    press(Y);
    midway(TIN_ORDER);
    press(RIGHT);
    int leader = g.midway.choice;
    if (first)
        mark("youGoFirst");
    press(A);
    midway(TIN_MARCH);
    pauseSteps(96);
    if (wave) {
        press(A);
        mark("waveToKnot");
    }
    pauseSteps(129);
    if (first)
        mark("theBestSeat");
    for (int i = 0; i < MARCH_LENGTH && g.midway.mode == TIN_MARCH; i++)
        pauseSteps(1);
    midway(TIN_REPLY);
    assert(g.midway.choice == leader);
    assert(g.midway.first == first && g.midway.wave == wave && midwayFirst(&g.p) == leader);
    if (first)
        mark("theAudience");
    press(B);
    press(B);
    assert(g.page == PLAY);
    resumeTrip();
    assert(completed(&g.p, Q_THURSDAY) && midwayFirst(&g.p) == leader);
}

static void musicBox(void) {
    assert(hasMusicBox(&g.p) && midwayFirst(&g.p) == AT_BAKERS && !(g.p.thursday & KNOT_WAVED));
    unsigned old = g.p.thursday;
    int xp = g.p.xp, gold = g.p.gold;
    go(2.796f, .333f);
    look(3, 2, -.22f);
    pauseSteps(51);
    mark("aboveTheTeaJars");
    press(A);
    assert(g.page == PANTRY);
    press(DOWN);
    press(RIGHT);
    assert(g.row == 1 && g.take);
    mark("theKitchenClock");
    press(Y);
    midway(TIN_ORDER);
    press(RIGHT);
    assert(g.midway.choice == AT_TWILLS);
    press(A);
    midway(TIN_MARCH);
    pauseSteps(128);
    press(START);
    midway(TIN_BREAK);
    press(B);
    assert(g.page == PANTRY && g.row == 1 && g.take && g.p.thursday == old);
    press(Y);
    assert(g.midway.choice == AT_BAKERS);
    press(RIGHT);
    mark("oneMoreTurn");
    press(A);
    pauseSteps(134);
    press(A);
    pauseSteps(29);
    mark("theCupboardMarch");
    for (int i = 0; i < MARCH_LENGTH && g.midway.mode == TIN_MARCH; i++)
        pauseSteps(1);
    midway(TIN_REPLY);
    assert(!g.midway.first && g.midway.wave && !(g.p.thursday & KNOT_WAVED));
    assert(midwayFirst(&g.p) == AT_TWILLS && g.p.thursday == old + LEADING_FLOAT);
    assert(g.p.xp == xp && g.p.gold == gold);
    mark("theLastTooth");
    press(A);
    midway(TIN_ORDER);
    assert(g.midway.choice == AT_TWILLS);
    press(B);
    assert(g.page == PANTRY && g.row == 1 && g.take);
    press(B);
    assert(g.page == PLAY && valid(&g.p));
}

void thursdayWalk(bool fromScratch) {
    assert(g.p.area == FIELD && g.page == PLAY && valid(&g.p));
    printf("Fair starts at %d XP, %d coins, calls %x.\n", g.p.xp, g.p.gold, g.p.calls);
    fairNotice();
    freeKnot();
    cord(AT_TANGLE, "fishOverTheNets");
    press(B);
    assert(g.p.thursday == KNOT_TICKET && laterBegun(&g.p, Q_THURSDAY));
    resumeTrip();
    cord(AT_TANGLE, NULL);
    socks(fromScratch);
    sendIt(fromScratch ? AT_BAKERS : AT_TWILLS);
    assert(goal(&g)->site != TIN_SALT);
    if (fromScratch) {
        cord(AT_BAKERS, "atTheInn");
        goose(true);
        sendIt(AT_TWILLS);
        remember(JUNIPER, JUNIPER_CHEER, "tablecloth", "aTablecloth");
        // An early traveler has never rung the waybell in Bellbough.
        const int gates[] = {EAST_ROAD, FOREST_ROAD, LARCH_GATE};
        for (int i = 0; i < COUNT(gates); i++) {
            assert(goal(&g)->site == gates[i]);
            seek(gates[i], NULL);
            use(gates[i]);
        }
    } else
        ringFor(MAP_BELLBOUGH);
    cord(AT_TWILLS, "slipperyUnderfoot");
    boots();
    sendIt(fromScratch ? AT_TANGLE : AT_BAKERS);
    if (fromScratch) {
        strollTo(CALL_DOOR + TWILLS_ROPES);
        press(A);
        assert(g.p.area == ROPE_ROOM && sawCall(&g.p, TWILLS_ROPES));
        remember(TWILL, TWILL_CHEER, "round upstairs", "bootsAtSix");
        go(0, -2.9f);
        look(0, -4.2f, .1f);
        use(CALL_OUT + TWILLS_ROPES);
        resumeTrip();
        assert((g.p.thursday & (JUNIPER_CHEER | TWILL_CHEER)) == (JUNIPER_CHEER | TWILL_CHEER));
    }
    ringFor(MAP_VALE);
    if (!fromScratch) {
        cord(AT_BAKERS, "atTheInn");
        goose(false);
        sendIt(AT_TANGLE);
    }
    assert((g.p.thursday & ALL_STAMPS) == ALL_STAMPS && !completed(&g.p, Q_THURSDAY));
    cord(AT_TANGLE, NULL);
    int xp = g.p.xp, gold = g.p.gold;
    press(Y);
    press(A);
    pauseSteps(58);
    press(B); // Nobody has gone past his chair yet
    press(B);
    assert(!completed(&g.p, Q_THURSDAY) && g.p.xp == xp);
    resumeTrip();
    cord(AT_TANGLE, NULL);
    marchBy(fromScratch, true);
    assert(g.p.xp == xp + 65 && g.p.gold == gold);
    if (fromScratch) {
        strollTo(CALL_DOOR + TANGLE);
        press(A);
        remember(NETTLE, NETTLE_CHEER, "showing the buttons", "tellTheButtons");
        go(0, -2.9f);
        look(0, -4.2f, .1f);
        use(CALL_OUT + TANGLE);
        strollTo(TIN_BUN);
        press(A);
        midway(TIN_CORD);
        press(X);
        midway(TIN_MENU);
        assert(midwayTown(&g.p) == AT_BAKERS);
        marchBy(false, false);
        assert(g.p.xp == xp + 65 && g.p.gold == gold);
    } else {
        assert(g.p.flags & DEED);
        ringFor(MAP_VALE);
        findCottage(NULL);
        assert(g.p.area == HOME && midwayFirst(&g.p) == AT_BAKERS);
        musicBox();
        go(0, -3);
        use(LEAVE);
        resumeTrip();
        assert(g.p.area == FIELD && midwayFirst(&g.p) == AT_TWILLS && !(g.p.thursday & KNOT_WAVED));
    }
    assert(g.p.tracked == Q_THURSDAY && valid(&g.p));
    printf("Fair ends at %d XP, %d coins, ticket %04x.\n", g.p.xp, g.p.gold, g.p.thursday);
}

// Try every seating from a clean tray, including the duplicate seats.
// Keep the independent arithmetic here so the preview can't bless itself.
static void allSettings(void) {
    static const int arm[] = {-3, -2, -1, 1, 2, 3};
    int winners = 0, stars = 0;
    Game t = {.page = THURSDAY};
    for (int a = 0; a < 6; a++)
        for (int b = 0; b < 6; b++)
            for (int c = 0; c < 6; c++) {
                t.p.thursday = KNOT_TICKET | SOCK_STAMP | AT_BAKERS * CART_TOWN;
                t.save = 0;
                t.midway = (Thursday){.town = AT_BAKERS, .mode = TIN_BALANCE};
                int slots[] = {a, b, c};
                int moment = -6;
                for (int i = 0; i < 3; i++) {
                    int s = slots[i];
                    t.midway.pos = s;
                    bool busy = s == 1 || (i > 0 && s == a) || (i > 1 && s == b);
                    if (!busy)
                        moment += (i ? 1 : 2) * arm[s];
                    assert(teaTip(&t.midway, true) == moment);
                    midwayInput(&t, (Cmd){.hit = A});
                    assert(teaTip(&t.midway, false) == moment);
                    if (busy) {
                        assert(t.midway.note == TIN_OCCUPIED && t.midway.count == i && !t.save);
                        break;
                    }
                    if (i == 2 && !moment) {
                        assert(t.midway.won);
                        midwayInput(&t, (Cmd){.hit = A});
                        assert(t.midway.mode == TIN_STAMP && (t.p.thursday & TEA_STAMP) && t.save);
                        winners++;
                        stars += !!(t.p.thursday & TEA_STAR);
                    } else if (i == 2) {
                        assert(!t.midway.won && !t.save);
                        midwayInput(&t, (Cmd){.hit = X});
                        assert(t.midway.count == 2 && t.midway.pos == c);
                    }
                }
            }
    assert(winners == 4 && stars == 2);
}

static void allSlides(void) {
    static const unsigned keys[] = {UP, RIGHT, DOWN, LEFT};
    enum { CELLS = JIG_SIDE * JIG_SIDE, PLANS = CELLS * 8 };
    int list[PLANS] = {JIG_START}, cost[PLANS] = {0}, head = 0, tail = 1;
    cost[JIG_START] = 1;
    Game t = {.page = THURSDAY};
    while (head < tail) {
        int was = list[head++];
        for (int i = 0; i < COUNT(keys); i++) {
            t.midway = (Thursday){
                .mode = TIN_SLIDE, .town = AT_TWILLS, .pos = was % CELLS, .struck = was / CELLS};
            midwayInput(&t, (Cmd){.hit = keys[i]});
            for (int k = 0; k < JIG_STEP * 3 && t.midway.slide; ++k)
                midwayInput(&t, (Cmd){0});
            assert(!t.midway.slide && !t.save);
            int now = t.midway.struck * CELLS + t.midway.pos;
            assert((unsigned)now < PLANS && jigCell(t.midway.pos) >= 0);
            if (!cost[now]) {
                cost[now] = cost[was] + 1;
                if (!t.midway.won)
                    list[tail++] = now;
            }
            if (t.midway.won)
                assert(t.midway.pos == JIG_FLAG && t.midway.struck == 7);
            else {
                midwayInput(&t, (Cmd){.hit = X});
                assert(t.midway.pos == JIG_START && !t.midway.struck && !t.midway.moves);
            }
        }
    }
    assert(cost[7 * CELLS + JIG_FLAG] - 1 == JIG_PAR);
    printf("PASS Slip Jig, %d reachable turns, %d moves to ring all three and stop at the flag\n",
           tail, JIG_PAR);
}
static void sockChecks(void) {
    Game t = {.page = THURSDAY};
    for (int reverse = 0; reverse < 2; reverse++)
        for (int n = 0; n < 3; n++)
            for (int d = 0; d < 5; d++)
                for (int dog = 0; dog < 2; dog++) {
                    t.p.thursday = KNOT_TICKET | (reverse ? SOCK_STAMP : 0);
                    t.p.pets = dog ? WALKIES : 0;
                    t.midway = (Thursday){.mode = TIN_CATCH,
                                          .count = n,
                                          .gust = reverse,
                                          .pos = d,
                                          .deliberate = true};
                    t.save = 0;
                    midwayInput(&t, (Cmd){.hit = Y});
                    assert(t.midway.paw == dog);
                    for (int i = 0; i < 240; i++)
                        midwayInput(&t, (Cmd){0});
                    assert(!t.midway.spin);
                    midwayInput(&t, (Cmd){.hit = A});
                    controllerAway(&t);
                    controllerAway(&t);
                    for (int i = 0; i < 120; i++)
                        midwayInput(&t, (Cmd){0});
                    assert(t.midway.spin == SOCK_FLIGHT / 3 && t.midway.mode == TIN_BREAK);
                    midwayInput(&t, (Cmd){.hit = START});
                    midwayInput(&t, (Cmd){.hit = A});
                    midwayInput(&t, (Cmd){.hit = A});
                    int aim = (int[]){3, 0, 3}[n];
                    if (reverse)
                        aim = 4 - aim;
                    assert(t.midway.won == (d >= aim - dog && d <= aim + dog));
                    assert(t.midway.hook == SOCK_WAIT && !t.save);
                    for (int i = 0; i < SOCK_WAIT; i++)
                        midwayInput(&t, (Cmd){0});
                    if (d < aim - dog || d > aim + dog)
                        assert(t.midway.count == n && t.midway.missed && !t.save);
                }
}
static void ribbons(void) {
    Save p = {.hp = 100, .z = -27, .calls = (1 << TANGLE) | KNOT_DONE | (1 << TWILLS_ROPES)};
    assert(valid(&p) && thursdayOpen(&p) && !laterBegun(&p, Q_THURSDAY));
    assert(!midwayStar(-1) && !midwayStamp(3) && !midwayStamp(32));
    for (unsigned k = 0; k <= THURSDAY_BITS; k++) {
        p.thursday = k;
        unsigned marks = k & ALL_STAMPS;
        bool open = (k & KNOT_TICKET) && (k & SOCK_STAMP);
        bool end = k & FRONT_SEAT;
        bool right = k == 0 || k == KNOT_TICKET ||
                     (open && (k & 96u) != 96u && (k & 3072u) != 3072u &&
                      (!(k & (TWILL_CHEER | BOOT_STAR)) || (marks & BOOT_STAMP)) &&
                      (!(k & (JUNIPER_CHEER | TEA_STAR)) || (marks & TEA_STAMP)) &&
                      (end ? marks == ALL_STAMPS : !(k & (KNOT_WAVED | NETTLE_CHEER | 3072u))));
        assert(validThursday(&p) == right);
        if (right) {
            assert(completed(&p, Q_THURSDAY) == end);
            const Task *task = thursdayTask(&p, Q_THURSDAY);
            if (end)
                assert(!task && strstr(thursdayChapter(&p)->story, midwayPlace(midwayTown(&p))));
            else
                assert(task && task->site >= 0 && sites[task->site].area == FIELD);
        }
    }
    p.thursday = 1u << 16;
    assert(!valid(&p));
    p.calls = 0;
    p.thursday = KNOT_TICKET;
    assert(!valid(&p) && !thursdayOpen(&p));
    p.thursday = 0;
    assert(valid(&p) && laterFirst(&p, Q_THURSDAY) == Q_TERN);
    Game t = {.page = THURSDAY,
              .p = {.hp = 100,
                    .z = -27,
                    .calls = (1 << TANGLE) | KNOT_DONE,
                    .thursday = KNOT_TICKET | ALL_STAMPS,
                    .xp = MAX_XP - 1}};
    for (int time = 0; time < 2; time++) {
        t.save = 0;
        t.midway = (Thursday){.mode = TIN_MENU};
        midwayInput(&t, (Cmd){.hit = Y});
        assert(t.midway.mode == TIN_ORDER);
        midwayInput(&t, (Cmd){.hit = A});
        controllerAway(&t);
        assert(t.midway.mode == TIN_BREAK);
        midwayInput(&t, (Cmd){.hit = START});
        for (int i = 0; i < MARCH_LENGTH; i++)
            midwayInput(&t, (Cmd){0});
        assert(t.midway.mode == TIN_REPLY && t.save == !time && t.p.xp == MAX_XP && valid(&t.p));
    }
    t.p.flags |= DEED;
    t.p.area = SCHOOLROOM;
    openPantry(&t);
    pantryInput(&t, (Cmd){.hit = Y});
    assert(!hasMusicBox(&t.p) && t.page == PANTRY);
    t.p.area = HOME;
    t.p.thursday &= ~FRONT_SEAT;
    pantryInput(&t, (Cmd){.hit = Y});
    assert(!hasMusicBox(&t.p) && t.page == PANTRY);
    t.p.thursday |= FRONT_SEAT;
    assert(hasMusicBox(&t.p));
    for (int leader = 0; leader < THURSDAY_STOPS; ++leader) {
        t.save = 0;
        pantryInput(&t, (Cmd){.hit = Y});
        assert(t.page == THURSDAY && t.midway.mode == TIN_ORDER);
        if (leader)
            midwayInput(&t, (Cmd){.hit = RIGHT});
        midwayInput(&t, (Cmd){.hit = A});
        midwayInput(&t, (Cmd){.hit = A});
        controllerAway(&t);
        assert(t.midway.mode == TIN_BREAK);
        midwayInput(&t, (Cmd){.hit = START});
        for (int i = 0; i < MARCH_LENGTH; i++)
            midwayInput(&t, (Cmd){0});
        assert(t.midway.mode == TIN_REPLY && !!t.save == !!leader && midwayFirst(&t.p) == leader);
        assert(t.p.xp == MAX_XP && !(t.p.thursday & KNOT_WAVED) && midwayTown(&t.p) == AT_TANGLE);
        midwayInput(&t, (Cmd){.hit = B});
        assert(t.page == PANTRY);
    }
}
void thursdayChecks(void) {
    for (int place=0; place<3; ++place) {
        Game q={.p=sharedHousehold(JUNIPER_TOO)};
        q.p.clock=(place ? 13 : 4)*60*MINUTE_TICKS;
        if (place==2)
            q.p.together|=ALONG;
        int site=place==0 ? GARDEN_MATE : place==1 ? INDOOR_MATE : WALK_MATE;
        q.p.thursday=TEA_STAMP;
        assert(!thursdayAsk(&q,JUNIPER));
        const char *thanks=thursdayAsk(&q,site);
        assert(thanks && strstr(thanks,"tablecloth") && (q.p.thursday & JUNIPER_CHEER) && q.save);
        assert(!thursdayAsk(&q,site));
    }
    allSettings();
    allSlides();
    sockChecks();
    ribbons();
    puts("PASS every place at tea, each gust and catch with Sasha and without, all ticket words, "
         "interruption and repeat");
}
