#include "charge.h"
#include <string.h>

static void page(int mode) {
    if (g.page != WORKSHOP || g.bench.mode != mode || !valid(&g.p))
        fprintf(stderr, "Expected bench %d, at %s page %d mode %d gear %x spare %x. %s\n", mode,
                places[g.p.area].name, g.page, g.bench.mode, g.p.hammer, g.p.spare, g.msg);
    assert(g.page == WORKSHOP && g.bench.mode == mode && valid(&g.p));
}
static void ask(void) {
    for (int k = 0; k < 6 && g.page != SHOP; k++) {
        assert(g.page == PLAY);
        catchUp(SMITH);
        press(A);
        if (g.page == TALK)
            press(B);
    }
    assert(g.page == SHOP && g.shop == ANVIL);
    press(Y);
    page(BENCH_CARD);
}
static void notice(void) {
    assert(hammerOpen(&g.p) && !hasLead(&g.p, Q_HAMMER) && !laterBegun(&g.p, Q_HAMMER));
    press(SELECT);
    assert(g.page == BOOK && journalRow(&g.p, Q_HAMMER) < 0);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_HAMMER; i++)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_HAMMER);
    mark("aSecondKnock");
    press(X);
    assert(g.page == PLAY);
    resumeTrip();
    assert(g.page == PLAY && g.p.tracked == Q_HAMMER && hasLead(&g.p, Q_HAMMER));
    assert(goal(&g)->site == SMITH);
}
static void stockUp(void) {
    if (g.p.glass >= 2)
        return;
    catchUp(TRADER);
    use(TRADER);
    assert(g.page == SHOP);
    if (g.shop == SELL)
        press(LEFT);
    assert(g.shop == BUY && !g.row);
    press(UP);
    assert(g.row == 3);
    int cost = g.p.gold, need = 2 - g.p.glass;
    for (int i = 0; i < need; i++)
        press(A);
    assert(g.p.glass == 2 && g.p.gold == cost - 11 * need);
    press(B);
}
static void rollFromBook(void) {
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    assert(g.page == BOOK && g.bookTab == SKILLS);
    press(A);
    assert(g.page == SUNMARKS);
    press(X);
    page(BENCH_ROLL);
    if (rollTrouble(&g))
        fprintf(stderr, "At %s, y %.3f vy %.3f, conflict %d: %s\n", places[g.p.area].name, g.y,
                g.vy, g.fight.conflict, rollTrouble(&g));
    assert(!rollTrouble(&g));
}
static void bowAtBench(void) {
    assert(!g.p.hammer && !g.p.spare && rollEarned(&g.p));
    int gold = g.p.gold, glass = g.p.glass;
    mark("twoHammers");
    // Remember tomorrow's alternative before we fit the new limbs.
    press(UP);
    press(A);
    page(BENCH_ROLL);
    press(A);
    page(BENCH_WRITE);
    press(B);
    assert(!g.p.spare);
    press(A);
    press(A);
    page(BENCH_ROLL);
    unsigned old = tieRoll(&g.p);
    assert(old == g.p.spare);
    press(B);
    press(UP);
    press(A);
    page(BENCH_ORDER);
    press(RIGHT);
    press(X);
    page(BENCH_TRY);
    for (int i = 0; i < 42; i++)
        cmd((Cmd){.held = SHOT, .hit = i ? 0 : SHOT});
    mark("aGentlerPull");
    cmd((Cmd){0});
    pauseSteps(23);
    mark("twentySteps");
    press(B);
    press(A);
    page(BENCH_PAY);
    mark("pairOfShoes");
    press(B);
    assert(g.p.gold == gold && g.p.glass == glass && !g.p.hammer);
    press(A);
    press(A);
    page(BENCH_ORDER);
    assert(bowLimb(&g.p) == WILLOW_BOW && g.p.glass == glass - 1 && g.p.gold == gold - LIMB_COST);
    press(RIGHT);
    mark("longAndSlow");
    press(A);
    press(A);
    assert(bowLimb(&g.p) == HORN_BOW);
    press(RIGHT);
    press(A);
    page(BENCH_PAY);
    mark("glassOnTheString");
    press(A);
    assert(fireflyBow(&g.p) && g.p.gold == gold - LIMB_COST && g.p.glass == glass - 2);
    press(A);
    press(A);
    assert(!fireflyBow(&g.p) && (g.p.hammer & ARROW_GLASS));
    press(A);
    press(A);
    assert(fireflyBow(&g.p) && g.p.gold == gold - LIMB_COST && g.p.glass == glass - 2);
    press(B);
    press(B);
    assert(g.page == SHOP && !laterBegun(&g.p, Q_HAMMER) && hasLead(&g.p, Q_HAMMER));
    press(B);
    assert(g.page == PLAY);
    resumeTrip();
    assert(g.p.spare == old && fireflyBow(&g.p));
    unsigned set = tieRoll(&g.p);
    assert(old != set);
    rollFromBook();
    mark("twoWaysToPack");
    press(X);
    assert(g.bench.page == 1 && g.bench.row == 0 && g.p.spare == old);
    mark("threadAndFirefly");
    press(X);
    assert(g.bench.page == 0 && g.bench.row == 0 && tieRoll(&g.p) == set);
    press(A);
    page(BENCH_SWAP);
    mark("takeTheOldOne");
    press(A);
    assert(g.p.spare == set && tieRoll(&g.p) == old && (g.p.hammer & ARROW_GLASS));
    press(SELECT);
    assert(g.page == PLAY);
    resumeTrip();
    rollFromBook();
    press(A);
    press(A);
    press(SELECT);
    assert(tieRoll(&g.p) == set && g.p.spare == old && g.p.gold == gold - LIMB_COST &&
           g.p.glass == glass - 2);
    assert(!laterBegun(&g.p, Q_HAMMER));
}
static void enterDrill(void) {
    ringFor(MAP_BELLBOUGH);
    strollTo(HOLD_DOOR);
    use(HOLD_DOOR);
    assert(g.p.area == OWLHOLD && g.page == PLAY);
    strollTo(YARD_GATE);
    press(A);
    if (g.page == YARD_PAGE) {
        assert(g.yard.mode == YARD_WELCOME);
        press(A);
    }
    assert(g.page == PLAY && g.p.area == DRILL_YARD);
    pauseSteps(25);
    strollTo(HAMMER_TREAD);
    assert(nearest(&g) == HAMMER_TREAD);
    mark("brassRail");
    press(A);
    page(FLOOR_CHOICE);
    assert(g.p.hammer & HEARD_HAMMER);
}
static void position(float x, float z) {
    for (int i = 0; i < 160 && dist(g.bench.x - x, g.bench.z - z) > .099f; i++) {
        float dx = x - g.bench.x, dz = z - g.bench.z;
        float len = dist(dx, dz);
        cmd((Cmd){.x = dx / len, .z = dz / len});
    }
    assert(dist(g.bench.x - x, g.bench.z - z) < .11f);
}
static void inspection(void) {
    press(A);
    page(FLOOR_RULES);
    mark("theSpringBelow");
    press(A);
    page(FLOOR_ROUTE);
    Workshop *b = &g.bench;
    pauseSteps(8);
    mark("letItSink");
    for (int i = 0; i < 182 && !b->brake; i++)
        cmd((Cmd){.hit = i ? 0 : A, .held = A});
    assert(b->brake == 1);
    position(treadDot(0), 1);
    mark("lightFromLeft");
    // The starting angles are one, two and three quarter turns.
    // First the two pairs, then turn all three together.
    int left = 1, middle = 3, all = 2;
    for (int i = 0; i < left; i++)
        press(A);
    position(0, 1);
    for (int i = 0; i < middle; i++)
        press(A);
    pauseSteps(18);
    mark("passItAlong");
    position(treadDot(2), 1);
    for (int i = 0; i < all; i++)
        press(A);
    assert(!b->cog);
    pauseSteps(16);
    mark("daylightThrough");
    position(treadDot(0), -2.28f);
    press(A);
    page(FLOOR_RESULT);
    assert(b->won && g.p.hammer & BRAKED_HAMMER);
    mark("roomForABoot");
}
static void catchBlows(void) {
    press(DOWN);
    press(A);
    page(FLOOR_RULES);
    mark("looseHammer");
    press(A);
    page(FLOOR_FIGHT);
    Workshop *b = &g.bench;
    position(0, TREAD_HOME);
    int n = 0;
    while (b->phase == TREAD_WARN && b->clock > 18 && ++n < 130)
        cmd((Cmd){.held = SHOT, .hit = n == 1 ? SHOT : 0});
    assert(b->phase == TREAD_WARN && b->draw == NOCKED + pullTime(HORN_BOW));
    markHeld("lightUnderThePin", (Cmd){.held = SHOT});
    assert(b->draw == NOCKED + pullTime(HORN_BOW) && !b->bolt);
    cmd((Cmd){0});
    assert(b->latch == 2);
    pauseSteps(15);
    assert(b->phase == TREAD_LOCK && b->note == WORK_FLASH);
    mark("firefly");
    press(START);
    page(FLOOR_REST);
    int left = b->clock;
    pauseSteps(18);
    assert(b->clock == left);
    press(A);
    position(.46f, -.46f);
    for (int i = 0; i < 165 && b->phase != TREAD_FALL; i++)
        cmd((Cmd){0});
    assert(b->phase == TREAD_FALL && b->step == 1);
    mark("acrossTheBoards");
    for (int i = 0; i < 30 && b->clock > 5; i++)
        cmd((Cmd){0});
    for (int i = 0; i < 6; i++)
        cmd((Cmd){.held = L, .hit = i ? 0 : L});
    assert(b->phase == TREAD_LOCK && b->note == WORK_CATCH && !b->hit);
    mark("onTheRim");
    for (int i = 0; i < 65 && b->phase == TREAD_LOCK; i++)
        cmd((Cmd){0});
    assert(b->step == 2);
    position(treadDot(b->lane), .67f);
    for (int i = 0; i < 155 && b->phase != TREAD_FALL; i++)
        cmd((Cmd){0});
    assert(b->phase == TREAD_FALL);
    press(L | A);
    assert(b->stop);
    mark("theColdArm");
    press(X);
    pauseSteps(84);
    page(FLOOR_RESULT);
    assert(b->won && !b->hit && (g.p.hammer & CLEAN_HAMMER));
    mark("threeBellsLeft");
}
void hammerWalk(bool fight) {
    int xp = g.p.xp, craft = g.p.crafting;
    printf("Hammer starts at %d XP, %d coins, %d sky glass, arms %x, flags %x.\n", xp, g.p.gold,
           g.p.glass, g.p.arms, g.p.flags);
    assert(g.p.area == FIELD && hammerOpen(&g.p) && completed(&g.p, Q_SCHOOL));
    notice();
    if (fight) {
        stockUp();
        ask();
        bowAtBench();
    } else {
        ask();
        press(A);
        page(BENCH_TALE);
        mark("theBentPins");
        press(SELECT);
        assert(g.page == PLAY);
        resumeTrip();
        assert(g.p.hammer == TALLA_SENT);
    }
    // At this point Odyssey has returned the sun AND named the sky.
    // Talla gets both reactions before the forge can open. Neither
    // comes from the spring, and neither pays twice on our return.
    if (!fight) {
        assert(newsFrom(&g.p, SMITH) && !hasNews(&g.p, SMITH) && skiesTold(&g.p) == 1);
        xp += 2 + 3;
    }
    assert(g.p.xp == xp);
    enterDrill();
    if (fight)
        catchBlows();
    else
        inspection();
    press(A);
    press(B);
    assert(g.page == PLAY);
    resumeTrip();
    assert(g.p.hammer & MEND_HAMMER && g.p.xp == xp && !completed(&g.p, Q_HAMMER));
    assert(goal(&g)->site == DRILL_OUT);
    strollTo(DRILL_OUT);
    use(DRILL_OUT);
    ringFor(MAP_VALE);
    ask();
    press(A);
    page(BENCH_REPLY);
    assert(g.bench.claimed);
    mark("aDayForDot");
    press(A);
    press(A);
    page(BENCH_REPLY);
    assert(!g.bench.claimed);
    press(SELECT);
    assert(g.p.xp == xp + 75 && g.p.crafting == craft + 6 && completed(&g.p, Q_HAMMER));
    assert(g.page == PLAY);
    resumeTrip();
    assert(valid(&g.p) && g.p.tracked == Q_HAMMER && completed(&g.p, Q_HAMMER));
    catchUp(SMITH);
    press(A);
    assert(g.page == TALK && (g.p.hammer & TALLA_READ));
    mark("tallaAfter");
    press(B);
    assert(g.page == PLAY);
    resumeTrip();
    if (fight) {
        // Give Dot the last word. Journey back with Horn fitted and
        // take a real draw outside the floor without shooting at anyone.
        ringFor(MAP_BELLBOUGH);
        for (int i = 0; i <= NOCKED + pullTime(HORN_BOW); ++i)
            cmd((Cmd){.held = L | SHOT, .hit = i ? 0 : L | SHOT});
        assert(drawing(&g) && g.fight.action.tension == STRING_POWER);
        markHeld("outByTheBell", (Cmd){.held = L | SHOT});
        press(SELECT);
        assert(g.page == BOOK && !drawing(&g));
        press(SELECT);
        assert(g.page == PLAY);
        strollTo(HOLD_DOOR);
        use(HOLD_DOOR);
        strollTo(DOT);
        press(A);
        assert(g.page == TALK && (g.p.hammer & DOT_READ));
        mark("dotsDayOff");
        press(B);
        assert(g.page == PLAY);
        resumeTrip();
        assert(!hammerAsk(&g, DOT) && !hammerAsk(&g, SMITH));
        ringFor(MAP_VALE);
        assert(g.p.xp == xp + 75 && valid(&g.p));
    }
    printf("PASS second hammer, %s, first completion, repeat and reload. %d coins, %d XP, %d "
           "glass, spare %x, hammer %x\n",
           fight ? "three clean catches" : "the inspection path", g.p.gold, g.p.xp, g.p.glass,
           g.p.spare, g.p.hammer);
}

static Save seasoned(void) {
    Save p = {.hp = 100,
              .z = -27,
              .flags = ARMED,
              .weapon = SWORD,
              .glass = 2,
              .gold = 8,
              .blades = 5,
              .archery = 5,
              .knock = ENTERED_BOUGH | MET_JOSS,
              .hold = HOLD_BITS,
              .trials = YARD_ENTERED | BRIDGE_MARK,
              .ember = EMBER_BITS & ~SEAM_TODAY,
              .deep = ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW,
              .lake = SAW_OSIER,
              .frost = FROST_KNOWN,
              .school = ENTERED_GLASS | MET_CRESS | SCHOOL_LESSONS | HAS_CUFF};
    assert(valid(&p) && rollEarned(&p));
    return p;
}

static void freeKit(void) {
    Game t = {0};
    for (int kit = 0; kit < 2; ++kit)
        for (int home = 0; home < 2; ++home)
            for (int owl = 0; owl < 2; ++owl) {
                Save p = {.hp = 100, .z = -27};
                if (kit)
                    p.flags |= ARMED, p.weapon = SWORD;
                if (home)
                    p.flags |= BOSS | HATCH | PAID | DEED, p.puzzle = 3;
                if (owl)
                    p.knock = ENTERED_BOUGH, p.hold = HOLD_BITS;
                assert(valid(&p));
                resume(&t, p);
                assert(hammerOpen(&t.p) == (owl && kit));
                assert(hasPage(pendingStories(&t.p), Q_HAMMER) == owl);
                assert(!completed(&t.p, leadFirst(&t.p, Q_HAMMER)));
                checkDirections(&t);
                if (!owl)
                    continue;
                assert(copyLead(&t, Q_HAMMER) == Q_HAMMER && hasLead(&t.p, Q_HAMMER));
                trackQuest(&t, Q_HAMMER);
                assert(valid(&t.p) && goal(&t)->site == SMITH && !laterBegun(&t.p, Q_HAMMER));
                if (!kit) {
                    assert(strstr(hintFor(&t, Q_HAMMER), "free"));
                    assert(strstr(leadAction(&t.p, Q_HAMMER), "free"));
                    interact(&t, SMITH);
                    assert(t.page == TALK && hammerOpen(&t.p) && t.p.weapon == SWORD);
                    assert(t.p.xp == 5 && !t.p.gold && valid(&t.p));
                }
                assert(goal(&t)->site == SMITH && strstr(hammerHint(&t.p, Q_HAMMER), "bench"));
            }
    puts("PASS the owl, the deed and the free kit in all eight combinations");
}

static void ordering(void) {
    Save unarmed = {.hp = 100, .z = -27};
    assert(valid(&unarmed));
    unarmed.hammer = PAID_LIMBS;
    assert(!validHammer(&unarmed) && !valid(&unarmed));
    unarmed.flags = ARMED;
    unarmed.weapon = SWORD;
    assert(valid(&unarmed));
    for (int glass = 0; glass <= 2; glass++) {
        for (int coins = LIMB_COST - 1; coins <= LIMB_COST; coins++) {
            Game t = {.p = seasoned(), .shop = ANVIL, .page = SHOP};
            t.p.glass = glass;
            t.p.gold = coins;
            visitBench(&t, BENCH_PAY);
            t.bench.choice = HORN_BOW;
            assert(!orderBow(&t, LIMBS) && !orderBow(&t, -1));
            assert(!orderBow(&t, LIMBS + 1) && !orderBow(&t, WILLOW_BOW));
            Save before = t.p;
            if (!glass || coins < LIMB_COST) {
                assert(!orderBow(&t, HORN_BOW));
                assert(!t.save && !memcmp(&before, &t.p, sizeof before));
                continue;
            }
            assert(orderBow(&t, HORN_BOW));
            assert(t.p.gold == 0 && t.p.glass == glass - 1 && t.save && bowLimb(&t.p) == HORN_BOW);
            t.save = 0;
            assert(!orderBow(&t, HORN_BOW) && !t.save);
            for (int i = 0; i < 30; i++) {
                t.bench.mode = BENCH_PAY;
                t.bench.choice = i % LIMBS;
                assert(orderBow(&t, t.bench.choice));
                assert(!t.p.gold && t.p.glass == glass - 1 && valid(&t.p));
            }
            t.bench.mode = BENCH_PAY;
            t.bench.choice = LIMBS;
            assert(orderBow(&t, LIMBS) == (glass == 2));
            assert(!t.p.glass && !t.p.gold && fireflyBow(&t.p) == (glass == 2));
            if (glass == 2) {
                for (int i = 0; i < 30; i++) {
                    t.bench.mode = BENCH_PAY;
                    assert(orderBow(&t, LIMBS));
                    assert(fireflyBow(&t.p) == (i % 2 == 1) && !t.p.gold && !t.p.glass);
                }
            }
        }
    }
    Game full = {.p = seasoned(), .shop = ANVIL, .page = SHOP};
    full.p.gold = 9999;
    full.p.glass = 99;
    assert(tradeProblem(&full.p, BUY, 3));
    visitBench(&full, BENCH_PAY);
    full.bench.choice = LIMBS;
    unsigned old = full.p.school;
    full.p.school = 0;
    assert(!orderBow(&full, LIMBS) && full.p.glass == 99 && full.p.gold == 9999);
    full.p.school = old;
    assert(orderBow(&full, LIMBS) && full.p.gold == 9999 && full.p.glass == 98);
    full.bench.mode = BENCH_PAY;
    full.bench.choice = WILLOW_BOW;
    assert(orderBow(&full, WILLOW_BOW) && full.p.glass == 97 && full.p.gold == 9999 - LIMB_COST);
    assert(valid(&full.p) && !tradeProblem(&full.p, SELL, 3));
    assert(stalls[BUY].deals[3].item == SKY_GLASS && stalls[SELL].deals[3].item == SKY_GLASS);
    assert(-stalls[BUY].deals[3].coins > stalls[SELL].deals[3].coins);
    // Vico is always an alternative to the bank. Test the actual
    // controller tabs, a full bag, the price boundary and resale.
    Game v = {.p = seasoned()};
    v.p.gold = 9999;
    v.p.glass = 99;
    openShop(&v, BUY);
    trading(&v, (Cmd){.hit = UP});
    assert(v.row == 3);
    trading(&v, (Cmd){.hit = A});
    assert(!v.save && v.p.glass == 99 && v.p.gold == 9999);
    trading(&v, (Cmd){.hit = RIGHT});
    for (int i = 0; i < 3; i++)
        trading(&v, (Cmd){.hit = DOWN});
    assert(v.shop == SELL && v.row == 3);
    trading(&v, (Cmd){.hit = A});
    assert(!v.save && v.p.glass == 99 && v.p.gold == 9999);
    v.p.gold = 9993;
    trading(&v, (Cmd){.hit = A});
    assert(v.save && v.p.gold == 9999 && v.p.glass == 98);
    v.save = 0;
    trading(&v, (Cmd){.hit = LEFT});
    trading(&v, (Cmd){.hit = UP});
    assert(v.shop == BUY && v.row == 3);
    trading(&v, (Cmd){.hit = A});
    assert(v.save && v.p.gold == 9999 - 11 && v.p.glass == 99);
    v.save = 0;
    v.p.glass = 0;
    v.p.gold = 10;
    trading(&v, (Cmd){.hit = A});
    assert(!v.save && !v.p.glass && v.p.gold == 10);
    v.p.gold = 11;
    trading(&v, (Cmd){.hit = A});
    assert(v.save && v.p.glass == 1 && !v.p.gold && valid(&v.p));
}

static void packs(void) {
    Save p = seasoned(), next, back;
    assert(rollEarned(&p));
    p.trials = YARD_ENTERED;
    p.xp = ROLL_XP - 1;
    assert(!rollEarned(&p));
    p.school |= OPEN_RUN;
    assert(rollEarned(&p));
    p.school &= ~OPEN_RUN;
    p.xp = ROLL_XP;
    assert(rollEarned(&p));
    p.trials |= FITTING_PAID | HEAVY_GRIP * FITTING;
    p.hammer = PAID_LIMBS | HORN_BOW | ARROW_GLASS | ARROW_LIGHT;
    p.weapon = MAUL;
    p.maul = 1;
    p.arms = 255 | 15 * ARM_READY;
    p.sunMark = AMBER_EYE;
    p.moonMark = SLIP_EDGE;
    p.school |= ROLL_HANDS;
    assert(valid(&p));
    p.spare = tieRoll(&p);
    assert(p.spare ==
           (4u | 15u << 3 | 2u << 7 | 1u << 10 | 2u << 13 | 2u << 15 | 1u << 17 | 31u << 18));
    assert(!fireflyBow(&p) && bowLimb(&p) == ASH_BOW && swordGrip(&p) == ORIGINAL_GRIP);
    unsigned full = p.spare;
    p.weapon = BOW;
    p.arms = 255;
    p.hammer = PAID_LIMBS | WILLOW_BOW | ARROW_GLASS;
    p.sunMark = 0;
    p.moonMark = 0;
    p.school &= ~ROLL_HANDS;
    p.trials &= ~(3u * FITTING);
    assert(valid(&p) && layOut(&p, &next) && valid(&next));
    assert(next.spare == tieRoll(&p) && full == tieRoll(&next));
    assert(!panInHand(&p) && panInHand(&next));
    swapArm(&next, MAUL);
    assert(!panInHand(&next) && ownsArm(&next, NUMBER_NINE));
    swapArm(&next, MAUL);
    assert(panInHand(&next) && full == tieRoll(&next));
    portraitChoices(p);
    assert(!fireflyBow(&next) && bowLimb(&next) == ASH_BOW && next.weapon == MAUL && next.maul);
    swapArm(&next, BOW);
    assert(fireflyBow(&next) && bowLimb(&next) == HORN_BOW);
    swapArm(&next, BOW);
    assert(layOut(&next, &back) && !memcmp(&p, &back, sizeof p));
    assert(writeSave(2, &p) && load(2, &back) == SLOT_READY && back.spare == full);
    assert(layOut(&back, &next) && writeSave(2, &next));
    assert(load(2, &back) == SLOT_READY && tieRoll(&back) == full && back.spare == tieRoll(&p));
    Save bad = p;
    for (int k = 0; k < 32; k++) {
        bad.spare = 1u << k;
        assert(validHammer(&bad) == (k <= 2));
    }
    bad = p;
    bad.maul = 0;
    assert(!validHammer(&bad) && !writeSave(2, &bad));
    bad = p;
    bad.arms = 0;
    assert(!validHammer(&bad));
    bad = p;
    bad.archery = 4;
    assert(!validHammer(&bad));
    bad = p;
    bad.hammer = PAID_LIMBS;
    assert(!validHammer(&bad));
    bad = p;
    bad.trials = YARD_ENTERED;
    assert(!validHammer(&bad));
    bad = p;
    bad.school = 0;
    assert(!validHammer(&bad));
    bad = p;
    bad.school &= ~HAS_CUFF;
    assert(!validHammer(&bad));
    const unsigned malformed[] = {0x05,         0x06,         0x07,
                                  7u << 7 | 1,  7u << 10 | 1, 1u << 10 | 1u << 7 | 2,
                                  3u << 13 | 1, 3u << 15 | 1, ~0u};
    for (int i = 0; i < COUNT(malformed); i++) {
        bad = p;
        bad.spare = malformed[i];
        assert(!validHammer(&bad) && !valid(&bad) && !writeSave(2, &bad));
    }
    Game t = {.p = p, .page = SUNMARKS};
    visitBench(&t, BENCH_SWAP);
    t.fight.conflict = 12;
    assert(!rememberKit(&t, BENCH_SWAP));
    t.fight.conflict = 0;
    t.fight.shots[0].left = .2f;
    assert(!rememberKit(&t, BENCH_SWAP));
    t.fight.shots[0].left = 0;
    t.y = .1f;
    assert(!rememberKit(&t, BENCH_SWAP));
    t.y = 0;
    t.p.riding = 1;
    assert(!rememberKit(&t, BENCH_SWAP));
    t.p.riding = 0;
    assert(!t.save && !memcmp(&p, &t.p, sizeof p));
    assert(rememberKit(&t, BENCH_SWAP) && tieRoll(&t.p) == full);
    t.bench.mode = BENCH_UNDO;
    assert(rememberKit(&t, BENCH_UNDO) && !t.p.spare && !rememberKit(&t, BENCH_UNDO));
    assert(tieRoll(&t.p) == full && valid(&t.p));
    t.bench.mode = BENCH_WRITE;
    assert(rememberKit(&t, BENCH_WRITE) && !rememberKit(&t, BENCH_WRITE));
}
static void mechanism(void) {
    // Each arrangement occurs once in a cube of turns, including the
    // original position. The nearest, furthest and all in between can reset.
    Game t = {.p = seasoned(), .page = PLAY};
    t.p.area = DRILL_YARD;
    t.p.x = sites[HAMMER_TREAD].x;
    t.p.z = sites[HAMMER_TREAD].z;
    hammerVisit(&t);
    assert(t.p.hammer == HEARD_HAMMER && t.page == WORKSHOP && valid(&t.p));
    assert(writeSave(2, &t.p));
    int rewards = 0;
    for (unsigned k = 0; k < 64; k++) {
        treadStart(&t, false);
        t.bench.brake = 1;
        t.bench.cog = k;
        t.bench.z = 1;
        int n = 0;
        for (int j = 0; j < 3; j++) {
            t.bench.x = treadDot(j);
            int l = k & 3, m = k >> 2 & 3, r = k >> 4 & 3;
            int clicks = (j == 0 ? r - m : j == 1 ? l - m : m - l - r) & 3;
            for (int i = 0; i < clicks; i++) {
                assert(t.bench.cog);
                workInput(&t, (Cmd){.hit = A, .held = A});
                n++;
            }
        }
        assert(n <= 9 && !t.bench.cog);
        t.bench.x = treadDot(0);
        t.bench.z = TREAD_HOME;
        t.save = 0;
        workInput(&t, (Cmd){.hit = A, .held = A});
        assert(t.bench.won && t.bench.mode == FLOOR_RESULT && t.p.hammer & BRAKED_HAMMER);
        rewards += t.save;
    }
    assert(rewards == 1 && !t.p.xp);
    Save after;
    assert(load(2, &after) == SLOT_READY && after.hammer == HEARD_HAMMER);
    assert(writeSave(2, &t.p) && load(2, &after) == SLOT_READY && after.hammer == t.p.hammer);
    treadStart(&t, true);
    for (int i = 0; i < 2500 && t.bench.mode == FLOOR_FIGHT; i++) {
        t.bench.x = treadDot(t.bench.lane);
        t.bench.z = -.59f;
        workInput(&t, (Cmd){0});
    }
    assert(t.bench.mode == FLOOR_RESULT && !t.bench.won && t.p.hammer == after.hammer &&
           t.p.hp == 100);
    workInput(&t, (Cmd){.hit = X});
    assert(t.bench.mode == FLOOR_FIGHT && t.bench.lives == 3);
    workInput(&t, (Cmd){.hit = START});
    workInput(&t, (Cmd){.hit = X});
    assert(t.bench.mode == FLOOR_CHOICE && t.page == WORKSHOP);
    workInput(&t, (Cmd){.hit = B});
    assert(t.page == PLAY && valid(&t.p));
}

// Cross the same room using the ordinary equipment, both paid grips,
// the stone maul, Frost and a patient archer. No player health or stores
// at stake. Each run starts at the brass rail, with a different save.
static void walkFloor(Game *t, float x, float z) {
    Workshop *b = &t->bench;
    for (int i = 0; i < 130 && dist(b->x - x, b->z - z) > .10f; i++) {
        float dx = x - b->x, dz = z - b->z, len = dist(dx, dz);
        workInput(t, (Cmd){.x = dx / len, .z = dz / len});
    }
    assert(dist(b->x - x, b->z - z) < .11f);
}

static void waitFloor(Game *t, int phase, int last) {
    Workshop *b = &t->bench;
    for (int i = 0; i < 260 && (b->phase != phase || b->clock > last); i++)
        workInput(t, (Cmd){0});
    if (!(b->mode == FLOOR_FIGHT && b->phase == phase && b->clock <= last))
        fprintf(
            stderr,
            "Waiting for %d <= %d, floor %d phase %d at %d, warning %d, note %d, position %.2f "
            "%.2f, lives %d, step %d, lane %d, side %d, time %d, gear %u/%u/%d, difficulty %d\n",
            phase, last, b->mode, b->phase, b->clock, b->turn, b->note, b->x, b->z, b->lives,
            b->step, b->lane, b->side, b->time, t->p.hammer, t->p.trials, t->p.weapon, t->opt.mode);
    assert(b->mode == FLOOR_FIGHT && b->phase == phase && b->clock <= last);
}

static void floorStyles(void) {
    static Game t;
    enum { RIM, GUARD, REED, MACE, ICE, STRING, STONE, STYLES };
    for (int mode = 0; mode < 3; mode++)
        for (int style = 0; style < STYLES; ++style) {
            Save p = {.area = DRILL_YARD,
                      .hp = 47,
                      .flags = ARMED,
                      .weapon = SWORD,
                      .knock = ENTERED_BOUGH,
                      .hold = HOLD_BITS,
                      .trials = YARD_ENTERED,
                      .hammer = HEARD_HAMMER,
                      .x = sites[HAMMER_TREAD].x,
                      .z = sites[HAMMER_TREAD].z};
            if (style == ICE || style == STONE) {
                p = seasoned();
                p.area = DRILL_YARD;
                p.x = sites[HAMMER_TREAD].x;
                p.z = sites[HAMMER_TREAD].z;
                p.hammer = HEARD_HAMMER;
                if (style == STONE)
                    p.school |= LONG_FROST;
            } else if (style == MACE) {
                p.weapon = MAUL;
                p.maul = 1;
            } else if (style == REED || style == GUARD) {
                p.trials |= BRIDGE_MARK | FITTING_PAID |
                            FITTING * (style == REED ? QUICK_GRIP : HEAVY_GRIP);
            } else if (style == STRING) {
                p.weapon = BOW;
                p.hammer |= PAID_LIMBS | WILLOW_BOW;
            }
            assert(valid(&p));
            t = (Game){.page = WORKSHOP, .p = p};
            t.opt.mode = mode;
            treadStart(&t, true);
            Workshop *b = &t.bench;
            int clock = b->clock;
            workInput(&t, (Cmd){.hit = SELECT});
            for (int i = 0; i < 90; ++i)
                workInput(&t, (Cmd){.held = A | DOWN});
            assert(b->mode == FLOOR_REST && b->clock == clock && !b->draw);
            workInput(&t, (Cmd){.hit = START});
            for (int step = 0; step < 3; step++) {
                waitFloor(&t, TREAD_WARN, 120);
                assert(b->step == step && !b->hit);
                if ((style == ICE || style == STONE) && b->frost) {
                    // The cold hand must recover in real time. Stay above
                    // the sweep or between the last two swinging boards.
                    walkFloor(&t, 0, 1.27f);
                    for (int k = 0; k < 600 && (b->frost || b->phase != TREAD_WARN || b->side ||
                                                b->clock < 55);
                         ++k) {
                        if (step == 2 && b->phase == TREAD_WARN && !b->side &&
                            b->clock == b->duration)
                            walkFloor(&t, treadDot((b->lane + 1) % 3), 1.27f);
                        workInput(&t, (Cmd){0});
                    }
                    assert(!b->frost && !b->hit && b->phase == TREAD_WARN);
                }
                assert(b->blank == (mode == 2 && step == 2));
                if (b->blank && style != REED && style != STRING) {
                    int empty = b->lane;
                    assert(!fireflyWindow(&t));
                    // Stay between the two arms until the pin comes up.
                    walkFloor(&t, treadDot((empty + 1) % 3), .85f);
                    waitFloor(&t, TREAD_FALL, 16);
                    waitFloor(&t, TREAD_WARN, 33);
                    assert(!b->blank && b->side && !b->hit && b->lane == (empty + 2) % 3);
                }
                float x = treadDot(b->lane);
                if (style == RIM || style == GUARD) {
                    walkFloor(&t, x, -.43f);
                    int window = (style == RIM ? 10 : 14) + (!mode ? 8 : 0);
                    assert(parryWindow(&t) == window);
                    waitFloor(&t, TREAD_FALL, window);
                    while (b->phase == TREAD_FALL)
                        workInput(&t, (Cmd){.held = L, .hit = b->guard ? 0 : L});
                    assert(b->phase == TREAD_LOCK && b->note == WORK_CATCH);
                } else if (style == MACE || style == ICE || style == STONE) {
                    walkFloor(&t, x, .85f);
                    if (style == MACE) {
                        waitFloor(&t, TREAD_WARN, 13);
                        workInput(&t, (Cmd){.hit = X});
                        assert(b->wheel == 26 && b->cool == 40);
                    } else {
                        waitFloor(&t, TREAD_FALL, 10);
                        workInput(&t, (Cmd){.hit = L | A, .held = L | A});
                        assert(b->stop == (style == STONE ? 111 : 76) && b->frost);
                        int held = b->clock;
                        for (int i = 0; i < 45; i++)
                            workInput(&t, (Cmd){.held = L | A});
                        assert(b->clock == held && b->stop == (style == STONE ? 66 : 31));
                        workInput(&t, (Cmd){.hit = X});
                    }
                } else {
                    // Duck the single tread and both blows on the final
                    // round. The sweep in between calls for another axis.
                    if (step == 0) {
                        waitFloor(&t, TREAD_FALL, 6);
                        workInput(&t, (Cmd){.hit = B, .held = RIGHT | B});
                        assert(b->dodge && b->rest);
                    } else if (step == 1) {
                        walkFloor(&t, x, style == REED ? 1.32f : TREAD_HOME);
                    } else {
                        walkFloor(&t, 0, style == REED ? 1.15f : TREAD_HOME);
                        waitFloor(&t, TREAD_FALL, 6);
                        workInput(&t, (Cmd){.hit = B, .held = RIGHT | B});
                        waitFloor(&t, TREAD_WARN, 60);
                        assert(b->side && b->lane == 2);
                        walkFloor(&t, 0, style == REED ? 1.15f : TREAD_HOME);
                        x = treadDot(2);
                    }
                    waitFloor(&t, TREAD_OPEN, 100);
                    walkFloor(&t, x, style == REED ? .76f : TREAD_HOME);
                    if (style == REED) {
                        workInput(&t, (Cmd){.hit = X});
                        assert(b->wheel == 14 && b->cool == 23);
                    } else {
                        for (int i = 0; i < NOCKED + 14; ++i)
                            workInput(&t, (Cmd){.held = SHOT, .hit = i ? 0 : SHOT});
                        workInput(&t, (Cmd){0});
                        assert(b->latch == 1 && b->arrow);
                    }
                }
                waitFloor(&t, TREAD_LOCK, 46);
                assert(!b->hit && b->lives == 3);
            }
            for (int i = 0; i < 46 && b->mode == FLOOR_FIGHT; i++)
                workInput(&t, (Cmd){0});
            assert(b->won && b->mode == FLOOR_RESULT && t.save && valid(&t.p));
            assert((t.p.hammer & CLEAN_HAMMER) && !(t.p.hammer & BRAKED_HAMMER));
            assert(t.p.hp == p.hp && t.p.gold == p.gold && t.p.xp == p.xp && t.p.glass == p.glass);
        }
    puts("PASS all three catches with seven preparations, three difficulty settings, no damage or "
         "consumables");
}

// The long arm in the last pair moves when it strikes. Fire at
// either edge of the travel time. A late shot must not jump lanes.
static void lastArrow(void) {
    for (int n = 0; n <= 3; ++n) {
        Game t = {.p = seasoned(), .page = WORKSHOP};
        t.p.area = DRILL_YARD;
        t.p.x = sites[HAMMER_TREAD].x;
        t.p.z = sites[HAMMER_TREAD].z;
        t.p.hammer = HEARD_HAMMER | ARROW_GLASS | ARROW_LIGHT;
        t.opt.mode = n >= 2 ? 2 : 1;
        assert(fireflyBow(&t.p) && valid(&t.p));
        treadStart(&t, true);
        Workshop *b = &t.bench;
        b->step = 2;
        b->phase = TREAD_BACK;
        b->clock = 1;
        b->turn = 0;
        workInput(&t, (Cmd){0});
        assert(b->lane == 0 && b->blank == (n >= 2));
        walkFloor(&t, treadDot(0), TREAD_HOME);
        if (n == 3) {
            // A good parry on the blank protects without scoring. It
            // must still leave time to get under the real blow.
            waitFloor(&t, TREAD_FALL, 6);
            for (int k = 0; k < 6; ++k)
                workInput(&t, (Cmd){.held = L, .hit = k ? 0 : L});
            assert(b->side && b->lane == 2 && !b->blank && !b->hit && b->block);
            workInput(&t, (Cmd){.held = RIGHT, .hit = B});
            walkFloor(&t, treadDot(2), TREAD_HOME);
            waitFloor(&t, TREAD_FALL, 5);
            for (int k = 0; k < 5; ++k)
                workInput(&t, (Cmd){.held = L, .hit = k ? 0 : L});
            assert(b->phase == TREAD_LOCK && b->note == WORK_CATCH && !b->hit);
            continue;
        }
        int left = TREAD_FLIGHT + (n != 1);
        for (int k = 0; k < 96 && (b->phase != TREAD_FALL || b->clock > left); ++k)
            workInput(&t, (Cmd){.held = SHOT, .hit = k ? 0 : SHOT});
        assert(b->clock == left && b->draw == NOCKED + pullTime(ASH_BOW));
        assert(fireflyWindow(&t) == (n == 0));
        workInput(&t, (Cmd){0});
        assert(b->arrow == TREAD_FLIGHT && b->latch == (n == 0 ? 2 : 0));
        // Get clear instead of letting a hit itself cancel the shot.
        workInput(&t, (Cmd){.held = RIGHT, .hit = B});
        for (int k = 0; k < TREAD_FLIGHT; k++)
            workInput(&t, (Cmd){0});
        assert(!b->hit && !b->latch && !b->arrow);
        if (!n)
            assert(b->phase == TREAD_LOCK && b->note == WORK_FLASH && b->bolt);
        else
            assert(b->phase == TREAD_WARN && b->side && b->lane == 2 && !b->bolt);
    }
}
static void brakeAndBlock(void) {
    Game t = {.p = seasoned(), .page = WORKSHOP};
    t.p.area = DRILL_YARD;
    t.p.x = sites[HAMMER_TREAD].x;
    t.p.z = sites[HAMMER_TREAD].z;
    t.p.hammer = HEARD_HAMMER;
    treadStart(&t, false);
    workInput(&t, (Cmd){.hit = Y});
    assert(!t.bench.brake);
    t.p.puzzle = 3;
    t.p.flags |= FORGED | WOOD | BOSS | HATCH | PAID | DEED;
    t.p.homes = 63;
    t.p.pets = (unsigned)MET_PET << SASHA_PET | 4u << (BOND + 6) | WALKIES;
    assert(valid(&t.p));
    workInput(&t, (Cmd){.hit = Y});
    assert(t.bench.brake == 2 && t.bench.note == WORK_PAW && !t.save);
    visitFrame(&t, 500, true);
    assert(t.p.here == 5 && t.p.active == 5);
    workInput(&t, (Cmd){.hit = B});
    visitFrame(&t, 500, true);
    assert(t.p.here == 5 && t.p.active == 5);
    workInput(&t, (Cmd){.hit = X});
    assert(t.bench.mode == FLOOR_CHOICE);
    treadStart(&t, false);
    assert(!t.bench.brake && !t.save);
    t.opt.mode = 1;
    treadStart(&t, true);
    waitFloor(&t, TREAD_FALL, parryWindow(&t) + 1);
    int left = t.bench.clock;
    for (int i = 0; i < left; i++)
        workInput(&t, (Cmd){.held = L, .hit = i ? 0 : L});
    assert(t.bench.phase == TREAD_OPEN && t.bench.block && t.bench.note == WORK_BLOCK);
    assert(!t.bench.hit && t.bench.lives == 3 && !t.bench.step && !t.save);
    // Don't fire another weapon while recovering from that block.
    assert(t.bench.cool > 1);
    workInput(&t, (Cmd){.hit = SHOT, .held = SHOT});
    assert(!t.bench.draw);
    for (int i = 0; i < 26 && t.bench.cool; ++i)
        workInput(&t, (Cmd){0});
    workInput(&t, (Cmd){.hit = SHOT, .held = SHOT});
    workInput(&t, (Cmd){0});
    assert(t.bench.note == WORK_WAIT && !t.bench.latch);
}

// A disconnect and window focus loss can be queued together. No hit,
// automatic shot, skipped question or time charged while the pad is away.
static void interrupted(void) {
    static Game t;
    for (int n = 0; n < 5; n++) {
        t = (Game){.p = seasoned()};
        t.page = n == 0 ? YARD_PAGE : n == 1 ? MILL_PAGE : n == 2 ? GREEN_PAGE : WORKSHOP;
        t.yard.mode = YARD_FLOOR;
        t.green.mode = STAGE_FIGHT;
        t.mill.mode = MILL_DUEL;
        t.bench = (Workshop){.mode = n == 3 ? FLOOR_ROUTE : FLOOR_FIGHT,
                             .clock = 11,
                             .draw = n == 4 ? NOCKED : 0,
                             .lives = 3};
        assert(onActionFloor(&t));
        visitFrame(&t, 300, true);
        controllerAway(&t);
        controllerAway(&t);
        assert(!onActionFloor(&t) && !t.bench.draw);
        assert(n == 0   ? t.yard.mode == YARD_PAUSE
               : n == 1 ? t.mill.mode == MILL_HOLD
               : n == 2 ? t.green.mode == STAGE_STOP
                        : t.bench.mode == FLOOR_REST);
        for (int i = 0; i < 60; i++)
            visitFrame(&t, 500, true);
        assert(t.p.here == 3 && t.p.active == 3 && t.visit.session == 3 && !t.save);
        Cmd resumeFloor = {.hit = A};
        if (n == 0)
            yardInput(&t, resumeFloor);
        else if (n == 1)
            millInput(&t, resumeFloor);
        else if (n == 2)
            curtainInput(&t, resumeFloor);
        else
            workInput(&t, resumeFloor);
        assert(onActionFloor(&t) && !t.save && t.bench.clock == 11 && !t.bench.arrow);
    }
    t.page = GREEN_PAGE;
    t.green.mode = BELOW_WATER;
    controllerAway(&t);
    assert(onActionFloor(&t) && t.green.mode == BELOW_WATER);
    t.page = WORKSHOP;
    t.bench.mode = BENCH_PAY;
    controllerAway(&t);
    assert(!onActionFloor(&t) && t.bench.mode == BENCH_PAY && !t.save);
    t.page = PLAY;
    controllerAway(&t);
    assert(t.page == PAUSE);
}

void hammerChecks(void) {
    interrupted();
    floorStyles();
    lastArrow();
    brakeAndBlock();
    freeKit();
    ordering();
    packs();
    mechanism();
    puts("PASS reversible fittings, earned preparations, all 64 maintenance circuits, retry and "
         "reload");
}
