#include "pilot.h"

// Work back from every successful landing. This checks the forward
// search, including all four earlier endings in every combination.
static int routes(const Save *p, bool stew) {
    DishBoat b;
    setBoat(&b, p, stew);
    assert(b.par >= (stew ? 8 : 4) && b.warm < COURSE_CAP);
    int want = stew ? 15 : 9;
    int lid[4] = {p->tallrain & CAUGHT_ECHO ? 2 : 1, p->sundrift & SUN_GARDEN ? 3 : 2,
                  p->quay & NAME_OARS ? 1 : 0, p->farstep & STRAPS_CUT ? 0 : 3};
    int cost[COURSE_CAP + 1][BERTHS][16];
    for (int t = b.warm; t >= 0; --t)
        for (int place = 0; place < 8; place++)
            for (int bits = 0; bits < 16; bits++) {
                int left = !place && bits == want ? 0 : 99;
                if (t < b.warm)
                    for (int d = -1; d <= 1; d++) {
                        int at = place + d;
                        if (at < 0)
                            at = 7;
                        if (at == 8)
                            at = 0;
                        int next = bits;
                        for (int j = 0; j < 4; j++)
                            if (at == 2 * j + 1 && (t + 1) % 4 == lid[j])
                                next |= want & (1 << j);
                        int step = 1 + cost[t + 1][at][next];
                        if (step < left)
                            left = step;
                    }
                cost[t][place][bits] = left;
            }
    assert(b.par == cost[0][0][0] && b.par <= b.warm && b.par > 0);
    int tries = 0;
    // Each possible three-stroke mistake, then recover with just the hints.
    for (int path = 0; path < 27; path++) {
        DishBoat a = b;
        for (int k = path, i = 0; i < 3; i++, k /= 3)
            assert(boatStep(&a, k % 3 - 1));
        for (;;) {
            int n, d = boatWay(&a, &n);
            int wanted = cost[a.steps][a.place[a.steps]][a.cargo[a.steps]];
            ++tries;
            if (wanted == 99) {
                assert(n == -1 && !boatHome(&a));
                break;
            }
            assert(n == wanted && boatHome(&a) == !n);
            if (!n) {
                assert(!boatStep(&a, 1));
                break;
            }
            assert(boatStep(&a, d));
            assert(cost[a.steps][a.place[a.steps]][a.cargo[a.steps]] == wanted - 1);
        }
    }
    return tries;
}

static void key(Game *t, unsigned h) {
    supperInput(t, (Cmd){.hit = h, .held = h});
}
static void cook(Game *t, bool stew, bool timed) {
    supperVisit(t, SUPPER_HEAD);
    assert(t->page == SUPPER_PAGE && t->meal.mode == ABOARD_FERRY);
    DishBoat *b = &t->meal.boat;
    assert(b->want == (stew ? STEW_PORTS : BREAD_PORTS));
    if (timed)
        key(t, Y);
    else {
        key(t, RIGHT);
        assert(b->place[1] == 7);
        key(t, X);
        assert(!b->steps && !b->cargo[0]);
        key(t, LEFT);
        assert(b->place[1] == 1);
        key(t, Y);
        assert(b->hint == 5 && b->steps == 1 && !b->clock);
        key(t, Y);
        assert(!b->steps && !b->clock);
    }
    int count = b->par;
    for (int i = 0; i < count; i++) {
        int n, d = boatWay(b, &n);
        assert(n == count - i);
        if (!timed) {
            key(t, L);
            assert(b->hint == 2 - d);
        }
        key(t, d == 1 ? LEFT : d == -1 ? RIGHT : A);
        if (timed) {
            assert(b->steps == i);
            for (int k = 1; k < BOAT_TICKS; k++)
                key(t, 0);
        }
        assert(b->steps == i + 1);
    }
    assert(boatHome(b) && t->page == SUPPER_PAGE && t->meal.mode == SERVED);
    assert(validSupper(&t->p));
    key(t, A);
    assert(t->page == PLAY);
}

void pearChecks(void) {
    int checked = 0;
    Game t = {.page = PLAY};
    assert(!supperOpen(&t.p) && validSupper(&t.p));
    t.p.area = PEAR_YARD;
    assert(!validSupper(&t.p) && !supperVisit(&t, SUPPER_HEAD) && t.page == PLAY);
    for (int flags = 0; flags < 16; flags++) {
        t = (Game){.page = PLAY,
                   .p = {.area = PEAR_YARD,
                         .sleeve = NETTLE_SAILED,
                         .tallrain = flags & 1 ? CAUGHT_ECHO : 0,
                         .sundrift = flags & 2 ? SUN_GARDEN : LAMP_GARDEN,
                         .quay = flags & 4 ? NAME_OARS : NAME_PROW,
                         .farstep = flags & 8 ? STRAPS_CUT : CALLED_ACROSS,
                         .pearYard = PEAR_GATE}};
        checked += routes(&t.p, true) + routes(&t.p, false);
        assert(supperTask(&t.p, Q_SUPPER)->site == SUPPER_PINDA);
        supperVisit(&t, SUPPER_HEAD);
        assert(t.meal.mode == YARD_NOTE);
        key(&t, B);
        for (int j = 0; j < 4; j++) {
            int i = (flags & 1) ? 3 - j : j;
            for (int repeat = 0; repeat < 2; repeat++) {
                t.save = 0;
                supperVisit(&t, SUPPER_PINDA + i);
                assert(t.meal.mode == AT_THE_HEAD && t.meal.guest == i && !!t.save == !repeat);
                key(&t, B);
            }
        }
        assert(t.p.xp == 20 && supperTask(&t.p, Q_SUPPER)->site == SUPPER_HEAD);
        supperVisit(&t, SUPPER_HEAD);
        DishBoat *b = &t.meal.boat;
        int limit = b->warm;
        key(&t, R);
        assert(b->warm == limit && !b->covered);
        t.p.sleeve |= FOUR_LETTERS;
        key(&t, R);
        key(&t, R);
        assert(b->covered && b->warm == limit + 1);
        for (int i = 0; i < COURSE_CAP + 1; i++)
            key(&t, A);
        assert(b->steps == b->warm);
        key(&t, L);
        assert(b->hint == 4);
        key(&t, X);
        assert(b->steps == limit);
        key(&t, B);
        t.p.sleeve &= ~FOUR_LETTERS;
        supperVisit(&t, SUPPER_HEAD);
        key(&t, Y);
        key(&t, RIGHT);
        key(&t, START);
        assert(!b->clock && !b->steps && !b->order);
        key(&t, B);
        cook(&t, false, flags & 1);
        assert(!completed(&t.p, Q_SUPPER) && t.p.xp == 35);
        cook(&t, true, flags & 2);
        assert(!!(t.p.pearYard & UNDER_SAIL) == !!(flags & 2));
        assert(supperTask(&t.p, Q_SUPPER)->site == LATE_BENCH);
        assert((t.p.pearYard & BREAD_ASHORE) && !completed(&t.p, Q_SUPPER) && t.p.xp == 60);
        unsigned ok = t.p.pearYard;
        for (unsigned mask = 1; mask <= STEW_ASHORE; mask *= 2) {
            t.p.pearYard = ok ^ mask;
            assert(!validSupper(&t.p));
        }
        t.p.pearYard = ok | HOME_BY_SUPPER;
        assert(!validSupper(&t.p));
        t.p.pearYard = ok | 31u * BEST_STEW;
        assert(!validSupper(&t.p));
        t.p.pearYard = ok;
        supperVisit(&t, LATE_BENCH);
        key(&t, A);
        key(&t, B);
        key(&t, B);
        assert(t.page == PLAY && t.p.pearYard == ok);
        supperVisit(&t, LATE_BENCH);
        if (flags & 4)
            key(&t, RIGHT);
        key(&t, A);
        key(&t, A);
        assert(validSupper(&t.p) && completed(&t.p, Q_SUPPER) && t.p.xp == 120);
        assert(t.p.pearYard == (ok | (flags & 4 ? EXTRA_CHAIR : LATE_TRAY)));
        key(&t, B);
        supperVisit(&t, LATE_BENCH);
        assert(t.meal.mode == OLD_SEAT);
        key(&t, X);
        key(&t, B);
        cook(&t, true, true);
        assert(supperAsk(&t, GALLEY_BRIM) && !supperAsk(&t, GALLEY_BRIM));
        assert(t.p.xp == 120 && t.p.pearYard & UNDER_SAIL && validSupper(&t.p));
    }
    printf("PASS %d ferry hints, 16 gardens, both suppers and both watches\n", checked);
}

static void seeMeal(int mode) {
    if (g.page != SUPPER_PAGE || g.meal.mode != mode || !valid(&g.p))
        fprintf(stderr, "Wanted supper %d got %d/%d, area %d at %.2f %.2f, flags %x nearby %d\n",
                mode, g.page, g.meal.mode, g.p.area, g.p.x, g.p.z, g.p.pearYard, nearest(&g));
    assert(g.page == SUPPER_PAGE && g.meal.mode == mode && valid(&g.p));
}

static void callOn(int site) {
    assert(g.page == PLAY);
    strollTo(site);
    if (nearest(&g) != site)
        fprintf(stderr, "On the way to %s found %d at %.2f %.2f in %d\n", sites[site].name,
                nearest(&g), g.p.x, g.p.z, g.p.area);
    assert(nearest(&g) == site);
    press(A);
}
static void checkPot(void) {
    Save p = g.p;
    resumeTrip();
    assert(g.p.pearYard == p.pearYard && g.p.sleeve == p.sleeve && g.p.xp == p.xp &&
           g.p.gold == p.gold && g.p.tracked == p.tracked && g.p.area == p.area && valid(&g.p));
}

// Hand-plotted voyages. Each dot means stay at that berth and let a lid rise.
static void sailSupper(const char *course, bool clock) {
    DishBoat *b = &g.meal.boat;
    printf("Pear yard %d %d %d %d par %d, taking %s\n", b->ready[0], b->ready[1], b->ready[2],
           b->ready[3], b->par, course);
    if (clock)
        press(Y);
    for (int i = 0; course[i]; ++i) {
        seeMeal(ABOARD_FERRY);
        assert(b->clock == clock);
        press(course[i] == 'l' ? LEFT : course[i] == 'r' ? RIGHT : A);
        if (clock) {
            if (i == 3) {
                pauseSteps(34);
                mark("lidRising");
            }
            for (int j = 0; j < BOAT_TICKS && b->steps == i; j++)
                pauseSteps(1);
        } else
            pauseSteps(18);
        assert(b->steps == i + 1);
        if (i == 1 && b->want == BREAD_PORTS)
            mark("nextLoaf");
        if (i == 5 && b->want == STEW_PORTS)
            mark("threeCooks");
    }
    assert(b->par == b->steps);
    seeMeal(SERVED);
    mark(b->want == BREAD_PORTS ? "breadAboard" : "stillHot");
    press(A);
    assert(g.page == PLAY);
}
static void meetCook(int i) {
    static const char *const markName[] = {"pearBells", "clockStove", "ferryPost", "walkingFruit"};
    callOn(SUPPER_PINDA + i);
    seeMeal(AT_THE_HEAD);
    assert(g.meal.guest == i && g.p.pearYard & (GUEST_PINDA << i));
    pauseSteps(24);
    mark(markName[i]);
    press(A);
    seeMeal(AT_THE_HEAD);
    if (i == 2)
        mark("onTheSail");
    press(A);
    assert(g.page == PLAY);
}

void pearWalk(bool old) {
    assert(g.page == PLAY && g.p.area == FIELD && completed(&g.p, Q_SLEEVE));
    int xp = g.p.xp, coins = g.p.gold;
    assert(supperOpen(&g.p) && !g.p.pearYard && !completed(&g.p, Q_SUPPER));
    assert(supperTask(&g.p, Q_SUPPER)->site == DOOR);
    assert(!(g.p.hop & BROUGHT_ONE));
    const Save beforeWalk = g.p;
    callOn(DOOR);
    // Cinder still has time to go looking before we reach the inn on the long walk.
    assert(!!(g.p.hop & BROUGHT_ONE) == old);
    // The find depends on the time of day when she reaches the trail.
    int found = NO_ITEM;
    for (int id = SUN_TEA; id <= BELL_SOUP; id++) {
        int extra = stock(&g.p, id) - stock(&beforeWalk, id);
        if (!extra)
            continue;
        assert(extra == 1 && !found && (id == STARBLOOM || id == TROUT || id == COMB || id == SKY_GLASS));
        found = id;
    }
    assert(!!found == old);
    if (old) {
        xp += 5;
        printf("PASS Cinder fetched one %s on the way to the inn\n", item(found)->name);
    }
    assert(g.p.xp == xp);
    assert(g.p.area == INN);
    look(sites[PEAR_DOOR].x, sites[PEAR_DOOR].z, .1f);
    mark("greenLintel");
    callOn(PEAR_DOOR);
    seeMeal(YARD_NOTE);
    assert(g.p.area == PEAR_YARD && g.p.tracked == Q_SUPPER);
    mark("pearLeaf");
    press(A);
    pauseSteps(18);
    mark("yardGate");
    assert(goal(&g)->site == SUPPER_PINDA);
    press(SELECT);
    assert(g.row == Q_SUPPER);
    mark("placeCard");
    press(A);
    assert(g.page == MAP);
    mark("gardenPlan");
    press(B);
    press(B);
    assert(g.page == PLAY);
    callOn(LATE_BENCH);
    seeMeal(YARD_NOTE);
    press(B);
    if (old)
        meetCook(1);
    meetCook(old ? 3 : 0);
    callOn(SUPPER_HEAD);
    seeMeal(YARD_NOTE);
    press(A);
    meetCook(old ? 0 : 3);
    checkPot();
    assert(goal(&g)->site == SUPPER_HEAD);
    callOn(SUPPER_HEAD);
    seeMeal(ABOARD_FERRY);
    mark("littleFerry");
    press(LEFT);
    press(X);
    assert(!g.meal.boat.steps);
    press(L);
    assert(g.meal.boat.hint);
    mark("firstStroke");
    sailSupper(old ? (g.p.tallrain & CAUGHT_ECHO ? "..r.llr" : "lrrl") : "l.rrl", false);
    assert(g.p.pearYard & BREAD_ASHORE);
    callOn(PEAR_OUT);
    assert(g.p.area == INN);
    checkPot();
    callOn(PEAR_DOOR);
    assert(g.page == PLAY && g.p.area == PEAR_YARD);
    meetCook(2);
    if (!old)
        meetCook(1);
    assert(goal(&g)->site == SUPPER_HEAD);
    callOn(SUPPER_HEAD);
    seeMeal(ABOARD_FERRY);
    press(R);
    assert(g.meal.boat.covered);
    int count = g.meal.boat.warm;
    for (int k = 0; k < count; k++)
        press(A);
    press(L);
    assert(g.meal.boat.hint == 4);
    mark("coldPot");
    press(B);
    checkPot();
    callOn(SUPPER_HEAD);
    seeMeal(ABOARD_FERRY);
    sailSupper(old ? (g.p.tallrain & CAUGHT_ECHO ? ".l..ll.lllll" : "l...ll.lllll")
                   : ".rrr.rrrr.rrl",
               !old);
    checkPot();
    assert(g.p.xp == xp + 60 && goal(&g)->site == LATE_BENCH);
    callOn(LATE_BENCH);
    seeMeal(LAST_PLACE);
    mark("theLastPlace");
    press(A);
    press(B);
    press(B);
    assert(g.page == PLAY && !completed(&g.p, Q_SUPPER));
    callOn(LATE_BENCH);
    if (old)
        press(RIGHT);
    press(A);
    mark("ourWatch");
    press(A);
    seeMeal(AT_SUPPER);
    assert(g.p.pearYard & (old ? EXTRA_CHAIR : LATE_TRAY));
    pauseSteps(50);
    mark("homeBySupper");
    for (int i = 0; i < 3; i++) {
        press(A);
        seeMeal(AT_SUPPER);
        pauseSteps(42);
        mark(i == 0 ? "roundTheTable" : i == 1 ? "companyForOne" : "afterThePlates");
    }
    press(A);
    checkPot();
    callOn(LATE_BENCH);
    seeMeal(OLD_SEAT);
    mark("onAnotherNight");
    press(X);
    seeMeal(AT_SUPPER);
    press(B);
    callOn(PEAR_OUT);
    callOn(RETURN);
    assert(g.p.area == FIELD && completed(&g.p, Q_SUPPER) && g.p.tracked == Q_SUPPER);
    for (int i = 0; i < 8 && !(g.p.pearYard & FIRST_HELPING); i++) {
        callOn(INNKEEPER);
        assert(g.page == TALK);
        if (g.p.pearYard & FIRST_HELPING)
            mark("marnsNews");
        sayGoodbye();
    }
    assert(g.p.pearYard & FIRST_HELPING);
    checkPot();
    assert(g.p.xp == xp + 120 && g.p.gold == coins);
    printf("PASS pear yard %x, XP %d, gold %d\n", g.p.pearYard, g.p.xp, g.p.gold);
}
