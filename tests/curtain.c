#include "pilot.h"
#include <string.h>

static void visitHouse(int site, const char *view) {
    assert(g.page == PLAY && sites[site].area == g.p.area);
    strollTo(site);
    assert(nearest(&g) == site);
    if (view) {
        pauseSteps(26);
        mark(view);
    }
    press(A);
}
static void mode(int id) {
    if (g.page != GREEN_PAGE || g.green.mode != id)
        fprintf(stderr, "Expected theatre %d. Page %d, mode %d area %d: %s\n", id, g.page,
                g.green.mode, g.p.area, g.msg);
    assert(g.page == GREEN_PAGE && g.green.mode == id && valid(&g.p));
}
static void pin(void) {
    press(SELECT);
    assert(g.page == BOOK && g.bookTab == QUESTS);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_CURTAIN; ++i)
        press(DOWN);
    assert(g.row == Q_CURTAIN);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_CURTAIN);
}
static void swim(float x, float z, float deep) {
    GreenWater *s = &g.green;
    mode(BELOW_WATER);
    for (int i = 0; i < 390; i++) {
        assert(swimClear(s->x, s->z, s->depth));
        float dx = x - s->x, dz = z - s->z, h = deep - s->depth;
        if (dist(dx, dz) < .325f && fabsf(h) < .285f)
            return;
        float r = fmaxf(.61f, dist(dx, dz));
        cmd((Cmd){.x = dx / r, .z = dz / r, .held = h > .186f ? R : h < -.186f ? L : 0});
    }
    fprintf(stderr, "Swimming to %.2f %.2f %.2f stopped at %.2f %.2f %.2f\n", x, z, deep, s->x,
            s->z, s->depth);
    assert(0);
}
static void line(bool fight) {
    visitHouse(DIVER_JETTY, "aHelmetByTheLake");
    mode(HOOD_PAGE);
    mark("theGlassHood");
    if (fight) {
        press(Y);
        mark("aClearChannel");
        press(A);
        mode(BELOW_WATER);
        pauseSteps(24);
        mark("theLowerTown");
        press(B);
        mode(SURFACE_LINE);
        press(B);
        swim(-3, -1.45f, 3);
        mark("theOldShop");
        swim(-6.3f, 2.46f, 4);
        mark("wickerAndWire");
        press(A);
        mode(DIVER_FOUND);
        assert(g.p.curtain & REED_SPOOL);
        mark("singsWhenYouPluck");
        press(X);
    } else {
        press(X);
        pickFinder(OWN_FEET, SEEK_WIRE);
        assert(braidTarget(&g, SEEK_WIRE) == SPOOL_STAND);
        press(A);
        assert(spotPin(&g) == SPOOL_STAND);
        visitHouse(SPOOL_STAND, "willowWinders");
        mode(SPOOL_PAGE);
        press(X);
        mode(SPOOL_CONFIRM);
        press(B);
        press(X);
        mark("sevenForTheWire");
        press(A);
        mode(SPOOL_RECEIPT);
        assert(g.p.curtain & PAID_SPOOL);
        assert(braidTarget(&g, SEEK_WIRE) == DIVER_JETTY);
        press(A);
    }
    resumeTrip();
    pin();
    visitHouse(DIVER_JETTY, NULL);
    press(A);
    mode(THREAD_LINE);
    press(RIGHT);
    assert(!g.green.turn && g.green.message == 2);
    press(Y);
    mark("underAndThrough");
    press(LEFT);
    press(RIGHT);
    press(RIGHT);
    mark("lastLoopOfWire");
    press(LEFT);
    press(A);
    mode(HOOD_PAGE);
    assert(g.p.curtain & LIFELINE);
    press(A);
    if (fight) {
        press(Y);
        swim(3.24f, -2.1f, 4);
        swim(6.44f, -.27f, 7);
        mark("aRoofSeat");
        press(A);
        mode(DIVER_FOUND);
        assert(g.p.curtain & PROMPT_CARD);
        mark("aCornerOfPaper");
        press(A);
    }
    swim(3.13f, -.23f, 6.71f);
    swim(2.48f, 4.38f, 7.2f);
    mark("pastTheChimney");
    swim(1.49f, 6.34f, 7.5f);
    assert(canHook(&g.green));
    mark("pullOnTheLine");
    press(A);
    assert(g.green.turn);
    pauseSteps(20);
    mark("towardTheStair");
    pauseSteps(60);
    assert(!g.green.turn && nearDiveGoal(&g.green) == DOWN_THEATER);
    mark("theDryLip");
    press(A);
    mode(STAGE_LANDING);
    assert(g.p.area == DROWNED_STAGE);
    mark("ourSeats");
    press(A);
}
static Cmd answer(const Singer *s) {
    Cmd c = {0};
    float dx = s->fx - s->x, dz = s->fz - s->z, r = dist(dx, dz);
    if (s->state == FIN_DASH) {
        if (r < 2.06f && !s->cut)
            c.held = L;
    } else if (s->state == FIN_SWEEP && s->length - s->age <= 4)
        c.held = L;
    else if (s->state != FIN_LASH && s->state != FIN_WIN && r > 1.78f)
        c.x = dx / r, c.z = dz / r;
    if ((s->state == FIN_BREATH || (s->state == FIN_REST && s->exposed)) && r < 2.35f &&
        !s->recover && s->age > 9)
        c.hit = c.held = X;
    return c;
}
static void guard(int n) {
    visitHouse(FOOTLIGHTS, n ? NULL : "aLowNote");
    mode(STAGE_RULES);
    if (!n) {
        mark("redAndBlue");
        press(Y);
        mark("howToBrace");
    }
    press(DOWN);
    press(A);
    mode(STAGE_FIGHT);
    if (!n) {
        pauseSteps(25);
        press(START);
        mode(STAGE_STOP);
        int age = g.fin.age;
        pauseSteps(47);
        assert(g.fin.age == age);
        mark("holdTheNote");
        press(A);
    }
    unsigned seen = 0;
    for (int i = 0; i < 1000 && g.green.mode == STAGE_FIGHT; i++) {
        Singer *s = &g.fin;
        int state = s->state;
        const char *view = n == 0   ? (state == FIN_DRAG     ? "drawnIn"
                                       : state == FIN_BREATH ? "whileSheBreathes"
                                       : state == FIN_WIN    ? "oneLatch"
                                                             : NULL)
                           : n == 1 ? (state == FIN_LASH   ? "brassLine"
                                       : state == FIN_DASH ? "strikeTheMark"
                                       : state == FIN_REST ? "turnAside"
                                                           : NULL)
                                    : (state == FIN_SWEEP             ? "aFanOfReeds"
                                       : state == FIN_RISE && s->hits ? "bothEnds"
                                       : state == FIN_WIN             ? "theChainFalls"
                                                                      : NULL);
        if (view && !(seen & (1u << state)) &&
            s->age >= (state == FIN_BREATH ? 6
                       : state == FIN_DASH ? 1
                       : state == FIN_REST ? 6
                                           : s->length / 2)) {
            seen |= 1u << state;
            markHeld(view, answer(s));
        }
        cmd(answer(s));
    }
    mode(STAGE_WIN);
    assert(g.fin.clean && g.fin.hits == (n == 2 ? 2 : 1));
}
static void wings(int n) {
    visitHouse(PROMPT_BOX, n ? NULL : "stageLeft");
    mode(STAGE_PIPES);
    mark(n == 0 ? "thePromptBox" : n == 1 ? "pairedWheels" : "twoReversals");
    press(A);
    mode(STAGE_PIPES);
    assert(g.green.message == 1);
    press(RIGHT);
    press(X);
    unsigned k = g.p.curtain;
    press(B);
    resumeTrip();
    assert(g.p.curtain == k);
    visitHouse(PROMPT_BOX, NULL);
    press(SELECT);
    assert(!(g.p.curtain & SHUNT_BITS));
    for (int j = 0; j < 16; j++) {
        press(Y);
        if (stageHint(g.p.curtain) < 0)
            break;
        if (!j && n == 0)
            mark("followTheWater");
        press(X);
    }
    mark(n == 0 ? "flowToTheWheel" : n == 1 ? "fullHead" : "atTheSource");
    press(A);
    mode(STAGE_WIN);
}
void curtainWalk(bool fight) {
    assert(curtainOpen(&g.p) && !g.p.curtain);
    int gold = g.p.gold, xp = g.p.xp;
    assert(!(g.p.hop & BROUGHT_ONE));
    ringFor(MAP_VALE);
    if (!fight) {
        strollTo(SALT_ROOST);
        pickFinder(FIND_CINDER, SEEK_WIRE);
        mark("aLengthOfSpring");
        assert(braidTarget(&g, SEEK_WIRE) == OSIER_STEPS);
        press(A);
        assert(spotPin(&g) == OSIER_STEPS);
    } else
        assert(braidTarget(&g, SEEK_WIRE) < 0);
    visitHouse(OSIER_STEPS, NULL);
    // The sunrise at Maud's tea gave Cinder a fresh day to fetch.
    if (!fight) {
        assert(following(&g.p, BELLWING) && (g.p.hop & BROUGHT_ONE));
        xp += 5;
    }
    assert(g.p.xp == xp);
    line(fight);
    pauseSteps(34);
    mark("aRoomFullOfAir");
    visitHouse(HOUSE_SIGN, "everySeat");
    mode(STAGE_BILL);
    mark("exceptTheRiver");
    press(A);
    if (fight) {
        visitHouse(PROMPT_BOX, NULL);
        mode(STAGE_PIPES);
        press(Y);
        press(X);
        assert(g.p.curtain & SHUNT_BITS);
        mark("aBoardInTheWings");
        press(B);
        resumeTrip();
        assert(g.p.curtain & SHUNT_BITS);
        visitHouse(TICKET_RAIL, NULL);
        assert(g.page == TALK && strstr(g.msg, "BACK"));
        mark("aNoteInPencil");
        press(B);
    }
    for (int i = 0; i < 3; i++) {
        if (fight)
            guard(i);
        else
            wings(i);
        assert(houseRound(g.p.curtain) == i + 1 && !(g.p.curtain & SHUNT_BITS));
        if (i == 2)
            mark("houseLightsUp");
        press(A);
        resumeTrip();
        if (i == 0) {
            visitHouse(STAGE_OUT, "aWayUp");
            visitHouse(DIVER_JETTY, NULL);
            press(X);
            assert(g.page == PLAY && g.p.area == DROWNED_STAGE);
        }
    }
    assert((g.p.curtain & CUT_CHAINS) == (fight ? CUT_CHAINS : 0));
    assert(!!(g.p.curtain & SINGER_BADGE) == fight);
    visitHouse(FINAL_SEAT, "facingTheDoor");
    mode(STAGE_CHAIR);
    if (fight)
        press(DOWN);
    mark("keepOneEmpty");
    press(A);
    mode(STAGE_BOW);
    mark("theLastToArrive");
    press(A);
    if (fight) {
        visitHouse(TICKET_RAIL, NULL);
        assert(g.page == TALK && strstr(g.msg, "jetty") && !(g.p.curtain & GAVE_SHOW));
        press(B);
    }
    assert(g.p.tracked == Q_CURTAIN && goal(&g)->site == STAGE_OUT);
    visitHouse(STAGE_OUT, NULL);
    resumeTrip();
    // The brass hood is now the box office. Do not take the player
    // back into the theater or spend the coin they may not have.
    assert(g.p.area == OSIER_TOWN && goal(&g)->site == DIVER_JETTY);
    assert(strstr(mapGoal(&g), "ticket") && !strcmp(liveSite(&g, DIVER_JETTY).name, mapGoal(&g)));
    assert(strstr(hintFor(&g, Q_CURTAIN), "brass hood"));
    TripNote here;
    nextFootstep(&g, &here);
    assert(strstr(here.body, "jetty") && strstr(here.body, "press B"));
    Game atBoats = g;
    assert(strstr(osierVisit(&atBoats, RILL_BUILDER), "jetty"));
    assert(!memcmp(&atBoats.p, &g.p, sizeof g.p));
    int atShore = g.p.gold, beforeShow = g.p.xp;
    visitHouse(DIVER_JETTY, "theTicketOnShore");
    mode(STAGE_RILL);
    press(B);
    assert(g.page == PLAY && g.p.gold == atShore && g.p.xp == beforeShow && goal(&g)->site == DIVER_JETTY);
    press(A);
    mode(STAGE_RILL);
    mark("aFullHouse");
    press(A);
    mode(STAGE_ENCORE);
    mark("theShowStarts");
    assert(g.p.gold == atShore + 25 && g.p.xp == beforeShow + 80);
    assert(!strcmp(liveSite(&g, DIVER_JETTY).name, sites[DIVER_JETTY].name));
    press(A);
    mark("whenTheWaterCame");
    press(A);
    mark("theCurtainCall");
    press(A);
    assert(completed(&g.p, Q_CURTAIN));
    for (int i = 0; i < 3; i++) {
        static const int folk[] = {RILL_BUILDER, LITTLE_RUE, TEASEL};
        visitHouse(folk[i], NULL);
        assert(g.page == TALK && (g.p.curtain & (RILL_THANKS << i)));
        if (i == 1)
            mark("rueCountsTwice");
        press(B);
    }
    assert(g.p.gold == gold + 25 - (fight ? 0 : SPOOL_PRICE) && g.p.xp == xp + 155);
    visitHouse(DIVER_JETTY, NULL);
    mode(HOOD_PAGE);
    if (fight) {
        press(X);
        assert(g.page == PLAY && g.p.area == DROWNED_STAGE);
        visitHouse(TICKET_RAIL, NULL);
        mode(STAGE_ENCORE);
        mark("anotherShow");
        press(A);
        press(A);
        press(A);
        visitHouse(FOOTLIGHTS, NULL);
        assert(g.page == TALK);
        press(B);
        visitHouse(STAGE_OUT, NULL);
        assert(g.p.gold == gold + 25 && g.p.xp == xp + 155);
    } else
        press(B);
    visitHouse(OSIER_OUT, NULL);
    resumeTrip();
    assert(g.p.area == FIELD && g.p.tracked == Q_CURTAIN && valid(&g.p));
    puts("PASS Osier below, three catches and the very last seat");
}
static void dryBank(Game *t) {
    Save bank = safeProfile(t), copy;
    assert(valid(&bank) && writeSave(2, &bank) && load(2, &copy) == SLOT_READY);
    assert(copy.curtain == t->p.curtain && copy.area == t->p.area && copy.gold == t->p.gold &&
           copy.xp == t->p.xp && copy.hp == t->p.hp);
    static Game after;
    init(&after);
    resume(&after, copy);
    assert(after.page == PLAY && !after.green.depth && !after.fin.lives && valid(&after.p));
}

static void lostWire(Game *t) {
    // Buying wire leaves the old spool on its shelf. Visiting it twice
    // shouldn't replace the paid one or refund the coins.
    unsigned ticket = t->p.curtain;
    diveIn(t);
    for (int j = 0; j < 2; j++) {
        const DiveGoal *w = diveGoals + DOWN_WIRE;
        t->green.x = w->x;
        t->green.z = w->z;
        t->green.depth = w->depth;
        curtainInput(t, (Cmd){.hit = A});
        assert(t->green.mode == DIVER_FOUND && !t->green.message);
        assert(t->p.curtain == ticket && !t->p.gold);
        dryBank(t);
        curtainInput(t, (Cmd){.hit = B});
    }
    // A turn into a wall, the crest of the roof and the very bottom.
    for (int i = 0; i < 4096; ++i) {
        unsigned h =
            (i % 816 < 427 ? R : L) | (i % 574 < 277 ? DOWN : UP) | (i % 463 < 231 ? RIGHT : LEFT);
        curtainInput(t, (Cmd){.held = h});
        assert(swimClear(t->green.x, t->green.z, t->green.depth));
    }
    dryBank(t);
    curtainInput(t, (Cmd){.hit = B});
    GreenWater at = t->green;
    for (int i = 0; i < 130; i++)
        curtainInput(t, (Cmd){.held = DOWN | R});
    curtainInput(t, (Cmd){.hit = B});
    assert(t->green.mode == BELOW_WATER && t->green.depth == at.depth && t->green.x == at.x &&
           t->green.z == at.z && t->green.face == at.face);
    curtainInput(t, (Cmd){.hit = B});
    curtainInput(t, (Cmd){.hit = A});
    assert(t->page == PLAY && t->p.area == OSIER_TOWN && t->p.curtain == ticket);
}

static void rideTheLine(Game *t) {
    diveIn(t);
    GreenWater *d = &t->green;
    d->x = 1.49f;
    d->z = 6.34f;
    d->depth = 7.5f;
    assert(canHook(d) && !d->pitch && !d->pull);
    int travel = 0;
    do {
        float pitch = d->pitch, pull = d->pull;
        curtainInput(t, (Cmd){.hit = travel ? 0 : A});
        assert(fabsf(d->pitch - pitch) < .068f && fabsf(d->pull - pull) < .1f);
        assert(swimClear(d->x, d->z, d->depth));
        if (++travel == 6) {
            GreenWater at = *d;
            assert(at.pull > 0 && at.pull < 1 && at.pitch > 0 && at.turn);
            curtainInput(t, (Cmd){.hit = B});
            assert(d->mode == SURFACE_LINE);
            for (int i = 0; i < 45; ++i)
                curtainInput(t, (Cmd){.held = LEFT | L});
            curtainInput(t, (Cmd){.hit = B});
            assert(d->mode == BELOW_WATER && d->turn && d->pull == at.pull &&
                   d->pitch == at.pitch && d->kick == at.kick && d->z == at.z);
        }
        assert(travel < 60);
    } while (d->turn);
    assert(nearDiveGoal(d) == DOWN_THEATER && d->pull > .9f && d->pitch > .7f);
    for (int i = 0; i < 24; ++i)
        curtainInput(t, (Cmd){0});
    assert(!d->pull && d->pitch < .02f && nearDiveGoal(d) == DOWN_THEATER);
    curtainInput(t, (Cmd){.hit = B});
    curtainInput(t, (Cmd){.hit = A});
    assert(t->page == PLAY && !t->green.pitch && !t->green.pull);
}

static void behindPost(Game *t) {
    // The line ends short of the left post. Standing behind the post
    // blocks cuts on the way back as well. Only the exposed side counts.
    finBegin(t);
    Singer *s = &t->fin;
    s->state = FIN_BREATH;
    s->age = s->length - 1;
    s->x = s->fx = -3.91f;
    s->z = 4.15f;
    s->fz = .851f;
    finTick(t, (Cmd){0});
    assert(s->blocked && s->endZ < 1.94f && s->state == FIN_LASH);
    for (int i = 0; i < 96 && s->state != FIN_REST; i++)
        finTick(t, (Cmd){0});
    assert(s->state == FIN_REST && s->exposed && !s->braced && s->clean && s->lives == 3);
    finTick(t, (Cmd){.hit = X});
    for (int i = 0; i < 6; i++)
        finTick(t, (Cmd){0});
    assert(!s->hits && s->warning == WARN_CLOSER);
    curtainInput(t, (Cmd){.hit = SELECT});
    assert(t->green.mode == STAGE_STOP);
    dryBank(t);
    curtainInput(t, (Cmd){.hit = X});
    assert(t->page == PLAY && !t->fin.lives);
}

void curtainChecks(void) {
    Game t = {.p = {.hp = 100, .area = OSIER_TOWN, .lake = SAW_OSIER, .z = -20.4f}};
    Save back;
    assert(valid(&t.p));
    curtainVisit(&t, SPOOL_STAND);
    curtainInput(&t, (Cmd){.hit = X});
    curtainInput(&t, (Cmd){.hit = A});
    assert(t.green.mode == SPOOL_CONFIRM && !t.p.gold && !(t.p.curtain & HAS_SPOOL));
    t.p.gold = SPOOL_PRICE;
    curtainInput(&t, (Cmd){.hit = A});
    assert(t.green.mode == SPOOL_RECEIPT && !t.p.gold && (t.p.curtain & PAID_SPOOL));
    lostWire(&t);
    t.p.curtain |= LIFELINE | SAW_STAGE | SAW_SIGN;
    rideTheLine(&t);
    t.p.area = DROWNED_STAGE;
    t.p.z = -9.44f;
    assert(valid(&t.p));
    unsigned open = t.p.curtain;
    unsigned impossible[] = {0,
                             TOOK_HOOD,
                             open | REED_SPOOL,
                             open & ~SAW_COUNTER,
                             open | (LAMP_UP << 1),
                             open | CUT_CHAIN,
                             open | SINGER_BADGE,
                             open | LAST_SEAT,
                             open | TOOK_SEAT,
                             open | GAVE_SHOW,
                             open | LAMPS_UP | SHUNT_BITS,
                             open | RUE_THANKS,
                             open | (1u << 31)};
    for (int i = 0; i < COUNT(impossible); i++) {
        Save forged = t.p;
        forged.curtain = impossible[i];
        assert(!validCurtain(&forged) && !valid(&forged) && !writeSave(1, &forged));
    }
    behindPost(&t);
    assert(t.p.curtain == open);
    for (int n = 0; n < 3; n++) {
        unsigned start = open | ((1u << n) - 1) * LAMP_UP;
        int solutions = 0;
        for (unsigned i = 0; i <= 1023; i++) {
            t.p.curtain = start | (i << SHUNT_SHIFT);
            assert(validCurtain(&t.p));
            if (i == 0 || i == 1023 || i == 513) {
                assert(valid(&t.p) && writeSave(1, &t.p) && load(1, &back) == SLOT_READY &&
                       back.curtain == t.p.curtain);
            }
            WaterPath p;
            stageWater(t.p.curtain, &p);
            solutions += p.works;
            for (int j = 0; stageHint(t.p.curtain) >= 0; j++) {
                assert(j < 15);
                stagePipes(&t, Y);
                stagePipes(&t, X);
                assert(validCurtain(&t.p));
            }
            stageWater(t.p.curtain, &p);
            assert(p.works && (p.through & (1 << p.outlet)));
        }
        assert(solutions > 0 && solutions < 64);
        int arms[] = {0, SWORD, STAFF, BOW, MAUL};
        for (int a = 0; a < COUNT(arms); a++) {
            t.p.curtain = start;
            t.p.weapon = arms[a];
            finBegin(&t);
            bool stopped = false;
            for (int j = 0; j < 900 && t.green.mode == STAGE_FIGHT; j++) {
                int state = t.fin.state;
                finTick(&t, answer(&t.fin));
                if (state == FIN_DASH && t.fin.braced && t.fin.state == FIN_REST) {
                    assert(t.fin.exposed && !t.fin.age && !t.fin.recover);
                    float r = dist(t.fin.fx - t.fin.x, t.fin.fz - t.fin.z);
                    assert(r < 1.283f && dist(t.fin.endX - t.fin.x, t.fin.endZ - t.fin.z) > r);
                    stopped = true;
                }
            }
            if (n == 1)
                assert(stopped);
            assert(t.green.mode == STAGE_WIN && t.fin.clean && houseRound(t.p.curtain) == n + 1);
            assert(validCurtain(&t.p) && (t.p.curtain & (CUT_CHAIN << n)));
        }
        t.p.weapon = 0;
        t.p.curtain = start;
        finBegin(&t);
        for (int i = 0; i < 3000 && t.green.mode == STAGE_FIGHT; i++)
            finTick(&t, (Cmd){0});
        assert(t.green.mode == STAGE_REST && t.p.curtain == start && t.p.hp == 100);
        curtainInput(&t, (Cmd){.hit = X});
        assert(t.page == PLAY && t.p.curtain == start);
        curtainVisit(&t, PROMPT_BOX);
        assert(t.green.mode == STAGE_PIPES);
        while (stageHint(t.p.curtain) >= 0) {
            stagePipes(&t, Y);
            stagePipes(&t, X);
        }
        stagePipes(&t, A);
        assert(t.green.mode == STAGE_WIN && houseRound(t.p.curtain) == n + 1 &&
               !(t.p.curtain & CUT_CHAINS));
    }
    assert(safeAtPillar(3.91f, 1, 3.91f, 5) && !safeAtPillar(0, 1, 0, 5));
    puts("PASS 3072 shutter settings, every weapon, the free hands, recovery and switching to the "
         "wings");
}
