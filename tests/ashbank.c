#include "pilot.h"
#include "mixer.h"
#include <string.h>

static void key(Game *t, unsigned h) {
    ashInput(t, (Cmd){.hit = h, .held = h});
}

static void startRoad(Game *t) {
    assert(validAshbank(&t->p) && t->p.area == CINDER_CUT);
    ashVisit(t, DOG_GATE);
    assert(t->page == ASH_PAGE && t->bake.mode == ASH_LESSON);
    key(t, Y);
    assert(t->bake.card == 1);
    key(t, A);
    assert(t->bake.mode == ASH_RUN && onActionFloor(t));
}

// Apply only the prompt on the nearest tap. Every legal combination
// including a dry crossover must be recoverable without a walk home.
static void gallery(Game *t) {
    int last = 0;
    for (int i = 0; i < 10 && !(t->p.ashbank & MAIL_THROUGH); i++) {
        const Task *task = ashTask(&t->p, Q_ASHBANK);
        int site = task->site;
        assert(site >= WEST_TAP && site <= STOVE_TAP);
        unsigned prior = t->p.ashbank;
        t->save = 0;
        ashVisit(t, site);
        key(t, LEFT);
        key(t, B);
        assert(t->p.ashbank == prior && !t->save && t->page == PLAY);
        ashVisit(t, site);
        assert(t->bake.mode == ASH_LEVER);
        int goal = t->p.ashbank & WICK_LIT ? 3 : 2;
        if (site == STOVE_TAP) {
            if (!!(prior & LOW_BRIDGE) != (goal == 3))
                key(t, RIGHT);
        } else {
            unsigned unit = site == WEST_TAP ? FEED_LEFT : FEED_RIGHT;
            while ((int)(t->bake.preview / unit & 3) != goal)
                key(t, RIGHT);
        }
        key(t, A);
        assert(t->save && validAshbank(&t->p));
        last = site;
    }
    assert(t->bake.mode == ASH_WON && (t->p.ashbank & MAIL_THROUGH) == COURAGE_COVER &&
           last == STOVE_TAP);
    key(t, A);
}

static void serve(Game *t, bool old) {
    assert(t->page == PLAY && t->p.area == CINDER_CUT);
    ashVisit(t, SENNET);
    int earned = t->p.xp;
    assert(t->p.ashbank & BASKET_READY);
    ashVisit(t, CUT_OUT);
    assert(t->p.area == ASHBANK);
    ashVisit(t, BREAD_OVEN);
    assert(t->page == PLAY);
    ashVisit(t, WINNOW);
    ashVisit(t, BREAD_OVEN);
    assert(t->page == PLAY);
    ashVisit(t, old ? TOWER_PLATE : SOOT_PIPE);
    ashVisit(t, BREAD_OVEN);
    assert(t->bake.mode == ASH_OVEN);
    key(t, A);
    assert(t->bake.card && !completed(&t->p, Q_ASHBANK));
    key(t, RIGHT);
    key(t, A);
    assert(t->bake.card && !completed(&t->p, Q_ASHBANK));
    key(t, B);
    ashVisit(t, BREAD_OVEN);
    key(t, LEFT);
    key(t, A);
    assert(t->bake.mode == ASH_LOAF && completed(&t->p, Q_ASHBANK));
    key(t, A);
    ashVisit(t, BREAD_OVEN);
    assert(t->page == PLAY && !ashTask(&t->p, Q_ASHBANK));
    ashVisit(t, LINT);
    t->p.hp = 27;
    ashVisit(t, WINNOW);
    assert(t->p.hp == 100 && t->p.xp == earned + 65 && validAshbank(&t->p));
    t->save = 0;
    ashVisit(t, WINNOW);
    assert(!t->save);
    unsigned before = t->p.ashbank;
    ashVisit(t, COPPER_JIG);
    key(t, A);
    key(t, B);
    assert(t->p.ashbank == before && !t->save);
    const int weapons[] = {0, SWORD, MAUL, STAFF, BOW};
    for (int n = 0; n < COUNT(weapons); ++n) {
        int i = weapons[n];
        t->p.weapon = i;
        int w = parryWindow(t), s = weaponDelay(&t->p, i);
        int bonus = i == MAUL || i == SWORD;
        for (int j = 1; j >= 0; j--) {
            t->save = 0;
            ashVisit(t, COPPER_JIG);
            key(t, A);
            key(t, A);
            assert(t->page == PLAY && t->save && validAshbank(&t->p));
            assert(parryWindow(t) == w + 6 * bonus * j &&
                   weaponDelay(&t->p, i) == s + 7 * bonus * j);
        }
    }
    assert(t->p.ashbank == before && t->p.xp == 140);
    unsigned need = FOUND_ASHBANK | FOUND_CUT | MET_SENNET | BASKET_READY | BREAD_RISEN |
                    MET_WINNOW | MET_LINT | OVEN_COLD | (old ? READ_CROWN : SOOT_RING) |
                    (before & MAIL_THROUGH);
    for (unsigned bit = 1; bit <= FIRST_CRUST; bit *= 2)
        if (bit & need) {
            t->p.ashbank = before ^ bit;
            assert(!validAshbank(&t->p));
        }
    t->p.ashbank = before | MAIL_THROUGH;
    assert(!validAshbank(&t->p));
    t->p.ashbank = before | (1u << 24);
    assert(!validAshbank(&t->p));
    t->p.ashbank = before;
}

static Game ridge(void) {
    Game t = {
        .page = PLAY,
        .p = {.area = CINDER_CUT, .ember = ENTERED_EMBER, .ashbank = FOUND_ASHBANK | FOUND_CUT}};
    assert(ashVisit(&t, DOG_GATE) && t.page == PLAY);
    ashVisit(&t, SENNET);
    assert(t.page == ASH_PAGE && t.bake.mode == ASH_POST);
    key(&t, B);
    return t;
}

static void runFor(Game *t, int state) {
    Turnspit *u = &t->bake.dog;
    for (int i = 0; i < 460 && u->state != state; i++) {
        assert(t->bake.mode == ASH_RUN);
        key(t, 0);
    }
    assert(u->state == state);
}

static void guardPost(Game *t) {
    unsigned prior = t->p.ashbank;
    Turnspit *u = &t->bake.dog;
    for (int j = 0; j < HOUND_NAILS; j++) {
        runFor(t, HOUND_RUN);
        while (u->state == HOUND_RUN) {
            float gap = dist(u->x - u->dogX, u->z - u->dogZ);
            // Arrival on the line protected by the traveler, never
            // assuming that a wind-up is itself an impact.
            float d = dist(u->targetX - u->dogX, u->targetZ - u->dogZ);
            if (gap > 1.8f && d > 3.9f) {
                t->bake.dog.x = u->targetX + (u->dogX - u->targetX) * 2.2f / d;
                t->bake.dog.z = u->targetZ + (u->dogZ - u->targetZ) * 2.2f / d;
            }
            key(t, gap <= 1.78f ? L : 0);
        }
        assert(turnBare(t) && u->intercepted);
        key(t, X);
        assert(u->nails == HOUND_NAILS - 1 - j);
        if (j < HOUND_NAILS - 1) {
            for (int i = 0; i < 40; i++)
                key(t, X);
            assert(u->nails == HOUND_NAILS - 1 - j && !turnBare(t));
            while (u->state == HOUND_OPEN)
                key(t, u->age + 5 >= turnRest(t) ? L : 0);
            assert(!u->scorch);
        }
    }
    if (prior & MAIL_THROUGH)
        assert(t->bake.mode == ASH_RETURN && t->p.ashbank == prior);
    else
        assert(t->bake.mode == ASH_WON);
    key(t, B);
}

void ashChecks(void) {
    Game t = {.page = PLAY};
    assert(!ashOpen(&t.p) && validAshbank(&t.p));
    t.p.area = ASHBANK;
    assert(!validAshbank(&t.p) && !ashVisit(&t, WINNOW));
    t.p.ember = ENTERED_EMBER;
    t.p.ashbank = FOUND_ASHBANK;
    ashVisit(&t, ASH_WATCH);
    key(&t, B);
    assert(!t.p.clock && !ashDusk(&t.p));
    ashVisit(&t, ASH_WATCH);
    key(&t, A);
    assert(!ashDusk(&t.p));
    passTime(&t.p, 90);
    assert(ashDusk(&t.p) && !ashDraw(&t.p));
    passTime(&t.p, 510);
    assert(ashDraw(&t.p) == 1);
    assert(strstr(liveSite(&t, ASH_WATCH).name, "evening bench"));
    ashVisit(&t, ASH_WATCH);
    assert(t.page == PLAY && ashDraw(&t.p) == 1);
    int evenly = 0, den = 0;
    for (int k = 0; k < 32; k++) {
        t = ridge();
        t.p.ashbank |= k * FEED_LEFT;
        unsigned bits = t.p.ashbank;
        int a = ashHeat(bits, 0), b = ashHeat(bits, 1), c = ashHeat(bits, 2);
        assert(a >= 0 && b >= 0 && c >= 0 && a + b + c == 6);
        evenly += a == 2 && b == 2 && c == 2;
        den += !a && b == 2 && c == 4;
        for (int site = WEST_TAP; site <= STOVE_TAP; site++)
            assert(ashTurn(ashTurn(bits, site, 1), site, -1) == bits);
        // A prior hot den, without light on the wicks, is no solution.
        gallery(&t);
        serve(&t, k & 1);
    }
    assert(evenly == 2 && den == 1);
    t = ridge();
    startRoad(&t);
    key(&t, A);
    assert(!t.bake.dog.frost && !t.bake.dog.cool);
    controllerAway(&t);
    assert(t.bake.mode == ASH_HOLD && !onActionFloor(&t));
    int tick = t.bake.dog.clock;
    t.poseTime = 119;
    step(&t, (Cmd){0});
    assert(!tuneHeard(&t.p, M_REDWAX));
    key(&t, 0);
    assert(tick == t.bake.dog.clock);
    key(&t, START);
    assert(onActionFloor(&t));
    t.poseTime = 119;
    step(&t, (Cmd){0});
    assert(tuneHeard(&t.p, M_REDWAX));
    for (int k = 0; k < 4000 && t.bake.mode == ASH_RUN; k++)
        key(&t, 0);
    assert(t.bake.mode == ASH_LOST && !(t.p.ashbank & MAIL_THROUGH));
    key(&t, A);
    assert(t.bake.dog.nails == HOUND_NAILS);
    key(&t, START);
    key(&t, B);
    gallery(&t);
    int paid = t.p.xp;
    assert(strstr(liveSite(&t, DOG_GATE).name, "Practice"));
    startRoad(&t);
    guardPost(&t);
    assert(t.p.xp == paid && (t.p.ashbank & MAIL_THROUGH) == COURAGE_COVER);
    serve(&t, false);
    for (int i = 0; i < 2; i++) {
        t = ridge();
        t.opt.mode = i;
        startRoad(&t);
        guardPost(&t);
        assert(t.p.ashbank & CLEAN_RUN);
        int xp = t.p.xp;
        startRoad(&t);
        guardPost(&t);
        assert(t.p.xp == xp && validAshbank(&t.p));
        serve(&t, true);
    }
    for (int hand = 0; hand < 3; hand++) {
        t = ridge();
        t.p.school = TUB_LESSON << hand;
        startRoad(&t);
        key(&t, hand == ICE_HAND ? A : hand == BRIGHT_HAND ? Y : R);
        Turnspit *u = &t.bake.dog;
        assert(u->cool && u->cast &&
               (hand == ICE_HAND      ? u->frost
                : hand == BRIGHT_HAND ? u->glow
                                      : u->vine));
        t.bake.dog.x = 4;
        if (hand == GREEN_HAND) {
            runFor(&t, HOUND_BREATHE);
            assert(!u->scorch && !u->vine);
        }
    }
    puts("PASS Ashbank, 32 heat settings, all hands, both guards, retry, retreat and reversible "
         "copper");
}

// Two walks in off the Spine. The new traveler waits for the six o'clock
// bell. The old one takes the high road before even meeting the baker.
static void reachAsh(int i) {
    assert(g.page == PLAY && g.p.area == sites[i].area);
    strollTo(i);
    if (nearest(&g) != i)
        fprintf(stderr, "At %d, found %d (%g,%g)\n", i, nearest(&g), g.p.x, g.p.z);
    assert(nearest(&g) == i);
}
static void openAsh(int i, int page) {
    reachAsh(i);
    press(A);
    assert(g.page == ASH_PAGE && g.bake.mode == page);
}
static void askAsh(int i, const char *words, const char *frame) {
    reachAsh(i);
    signSays(i, words, frame);
}
static void throughAsh(int i, int area) {
    reachAsh(i);
    use(i);
    assert(g.page == PLAY && g.p.area == area);
}
static void lightDen(void) {
    openAsh(DOG_GATE, ASH_LESSON);
    mark("brassCollar");
    press(B);
    openAsh(WEST_TAP, ASH_LEVER);
    press(Y);
    mark("galleryPipes");
    press(RIGHT);
    press(B);
    assert(!(g.p.ashbank & FEEDS));
    for (int n = 0; n < 2; n++) {
        for (int i = WEST_TAP; i <= EAST_TAP; i++) {
            openAsh(i, ASH_LEVER);
            press(RIGHT);
            if (!n)
                press(RIGHT);
            if (!n && i == EAST_TAP)
                mark("threeTwos");
            press(A);
        }
        assert(g.p.ashbank & WICK_LIT);
        if (!n) {
            mark("wicksAlight");
            throughAsh(CUT_OUT, ASHBANK);
            resumeTrip();
            throughAsh(ASH_ROAD, CINDER_CUT);
            assert((g.p.ashbank & (FEEDS | WICK_LIT)) ==
                   (2 * FEED_LEFT | 2 * FEED_RIGHT | WICK_LIT));
        }
    }
    openAsh(STOVE_TAP, ASH_LEVER);
    press(LEFT);
    mark("fourWarm");
    press(A);
    assert(!(g.p.ashbank & MAIL_THROUGH));
    resumeTrip();
    openAsh(STOVE_TAP, ASH_LEVER);
    mark("denWhistle");
    press(A);
    assert(g.bake.mode == ASH_WON && g.p.ashbank & COURAGE_COVER);
    mark("anEarComesUp");
    press(A);
}

static void guardRidge(void) {
    openAsh(DOG_GATE, ASH_LESSON);
    mark("brassCollar");
    press(Y);
    mark("catchLesson");
    press(A);
    Turnspit *u = &g.bake.dog;
    assert(g.bake.mode == ASH_RUN);
    pauseSteps(20);
    press(START);
    int clock = u->clock;
    pauseSteps(14);
    assert(g.bake.mode == ASH_HOLD && u->clock == clock);
    mark("waitOnTheRoad");
    press(B);
    resumeTrip();
    openAsh(DOG_GATE, ASH_LESSON);
    press(A);
    for (int n = 0; g.bake.mode == ASH_RUN && n < 4000; n++)
        pauseSteps(1);
    assert(g.bake.mode == ASH_LOST && !(g.p.ashbank & MAIL_THROUGH));
    mark("ridgeRetry");
    press(A);
    assert(g.bake.mode == ASH_RUN);
    for (int i = 0; i < 3; i++) {
        for (int n = 0; u->state != HOUND_LOCK && n < 130; n++)
            pauseSteps(1);
        assert(u->state == HOUND_LOCK && u->round == i);
        press(i == 0 ? A : i == 1 ? Y : R);
        assert(i == 0 ? u->frost : i == 1 ? u->glow : u->vine);
        for (int n = 0; n < 260 && (u->state == HOUND_LOCK || u->state == HOUND_RUN); n++) {
            // Follow the fork when it shifts, moving to a point between the two
            // ends. Don't hold the guard until he actually reaches us.
            float dx = u->dogX - u->targetX, dz = u->dogZ - u->targetZ;
            float d = dist(dx, dz);
            float x = u->targetX + 2.2f * dx / d - u->x;
            float z = u->targetZ + 2.2f * dz / d - u->z;
            float m = dist(x, z);
            Cmd c = {0};
            if (m > .055f) {
                c.x = x / m * clamp(m / .097f, 0, 1);
                c.z = z / m * clamp(m / .097f, 0, 1);
            }
            if (u->state == HOUND_RUN && dist(u->dogX - u->x, u->dogZ - u->z) < 1.68f) {
                c.held = L;
                if (!u->guard)
                    c.hit = L;
            }
            cmd(c);
            if (u->state == HOUND_LOCK && u->age == 58)
                mark(i == 0 ? "ridgeIce" : i == 1 ? "lateFork" : "bagHedge");
            if (u->state == HOUND_RUN && u->age == 10 && !i)
                mark("headDown");
        }
        assert(u->intercepted && turnBare(&g));
        if (!i)
            mark("ridgeGuard");
        if (g.p.weapon == BOW) {
            for (int j = 0; j < 52; j++)
                cmd((Cmd){.held = X, .hit = j ? 0 : X});
            pauseSteps(1);
        } else
            press(X);
        assert(u->nails == 2 - i);
        if (i == 2)
            break;
        if (!i)
            mark("ridgeStrike");
        while (u->state == HOUND_OPEN) {
            if (!i && u->age == turnRest(&g) - 20)
                mark("sweepWarning");
            cmd((Cmd){.held = u->age + 4 >= turnRest(&g) ? L : 0});
        }
        assert(!u->scorch);
    }
    assert(g.bake.mode == ASH_WON && (g.p.ashbank & CLEAN_RUN));
    mark("mailThrough");
    press(A);
}

static void returnBend(bool old) {
    openAsh(BREAD_OVEN, ASH_OVEN);
    press(A);
    mark("borrowedCoals");
    press(B);
    assert(!completed(&g.p, Q_ASHBANK));
    openAsh(BREAD_OVEN, ASH_OVEN);
    press(LEFT);
    mark("hotDrain");
    press(A);
    assert(g.bake.mode == ASH_LOAF && completed(&g.p, Q_ASHBANK));
    mark("breadRisen");
    press(A);
    resumeTrip();
    askAsh(BREAD_OVEN, "handprints", "larkOnTheDoor");
    askAsh(WINNOW, "", "twoLoaves");
    askAsh(LINT, "larks", "firstCrust");
    openAsh(COPPER_JIG, ASH_MIX);
    mark("ringBender");
    press(A);
    mark("holdsLonger");
    press(B);
    assert(!(g.p.ashbank & BAKER_RING));
    for (int i = 0; i < 3; i++) {
        openAsh(COPPER_JIG, ASH_MIX);
        press(A);
        press(A);
        assert(ovenRing(&g.p, SWORD) == (i != 1) && !ovenRing(&g.p, BOW));
    }
    throughAsh(ASH_OUT, EMBERFALL);
    resumeTrip();
    if (old) {
        for (int n = 0; n < 8 && !(g.p.ashbank & ONDRA_RING); n++) {
            reachAsh(ONDRA);
            press(A);
            assert(g.page == TALK);
            if (g.p.ashbank & ONDRA_RING)
                mark("ondrasTongs");
            sayGoodbye();
        }
        assert(g.p.ashbank & ONDRA_RING);
    }
    throughAsh(WHITE_ARCH, ASHBANK);
    look(-5, 1, .03f);
    mark("warmAgain");
    assert(g.p.ashbank & BAKER_RING);
    askAsh(LINT, "knock", NULL);
    throughAsh(ASH_OUT, EMBERFALL);
    ringFor(MAP_VALE);
}
void breadWalk(bool old) {
    assert(g.p.area == FIELD && g.page == PLAY && !g.p.ashbank);
    if (old) {
        strollTo(bellSite(MAP_VALE));
        ringFor(MAP_EMBER);
    } else {
        travelTo(EMBER_GATE);
        use(EMBER_GATE);
    }
    assert(ashOpen(&g.p) && g.p.area == EMBERFALL);
    int xp = g.p.xp, coins = g.p.gold;
    look(sites[WHITE_ARCH].x, sites[WHITE_ARCH].z, .06f);
    mark("ridgeBeyond");
    throughAsh(WHITE_ARCH, ASHBANK);
    // An unfinished Emberfall lead survives the discovery. A finished
    // supper gives the new story the needle without being asked.
    if (!old) {
        assert(g.p.tracked == Q_EMBER);
        press(SELECT);
        for (int i = 0; i < QUEST_COUNT && g.row != Q_ASHBANK; ++i)
            press(DOWN);
        assert(g.row == Q_ASHBANK);
        press(X);
    }
    assert(g.p.tracked == Q_ASHBANK && goal(&g)->site == WINNOW);
    pauseSteps(32);
    mark("whiteGutters");
    press(SELECT);
    assert(g.row == Q_ASHBANK);
    mark("breadStory");
    press(A);
    assert(g.page == MAP);
    mark("townPipes");
    press(B);
    press(B);
    if (!old) {
        openAsh(ASH_WATCH, ASH_WAIT);
        press(A);
        // Judge the composition the player gets, with no correction
        // from the camera stick after accepting the seat.
        pauseSteps(26);
        mark("beforeTheBell");
        assert(!ashDusk(&g.p));
        pauseSteps(203);
        mark("smokeTurns");
        pauseSteps(221);
        mark("lastChimney");
        pauseSteps(196);
        assert(ashDraw(&g.p) == 1);
        mark("palaceLit");
        askAsh(WINNOW, "towel", "aWarmBrick");
        askAsh(LINT, "fingers", "redSide");
        askAsh(BREAD_OVEN, "Three pipes", "ovenCold");
        askAsh(SOOT_PIPE, "drain", "frozenFlue");
    }
    askAsh(TOWER_PLATE, "Veska", "theKeeper");
    throughAsh(ASH_ROAD, CINDER_CUT);
    pauseSteps(30);
    mark("theCut");
    openAsh(SENNET, ASH_POST);
    mark("waxSeal");
    press(A);
    assert(g.page == PLAY);
    if (old)
        guardRidge();
    else
        lightDen();
    resumeTrip();
    askAsh(SENNET, "copper bend", "uphillPost");
    askAsh(SENNET, old ? "bag" : "whistle", NULL);
    if (!old) {
        int earned = g.p.xp;
        unsigned memory = g.p.ashbank;
        openAsh(DOG_GATE, ASH_LESSON);
        mark("threeCorks");
        press(A);
        pauseSteps(36);
        mark("waxPractice");
        press(START);
        press(B);
        assert(g.page == PLAY && g.p.ashbank == memory && g.p.xp == earned);
    }
    throughAsh(CUT_OUT, ASHBANK);
    if (old) {
        askAsh(BREAD_OVEN, "baker", "ovenCold");
        askAsh(WINNOW, "return bend", "aWarmBrick");
    }
    returnBend(old);
    printf("Ashbank %x %d XP (%+d) %d gold, weapon %d, tracked %d\n", g.p.ashbank, g.p.xp,
           g.p.xp - xp, g.p.gold, g.p.weapon, g.p.tracked);
    assert(g.p.area == FIELD && g.p.tracked == Q_ASHBANK && completed(&g.p, Q_ASHBANK));
    assert(g.p.xp == xp + 140 && g.p.gold == coins);
}
