#include "charge.h"

// Leave the main story for an invitation. The same walk also starts
// at a much later supper on the long journey through every story.
static void byTheRoad(int id, const char *view, const char *text) {
    seek(id, NULL);
    const Site *s = &sites[id];
    float offset = id == THREE_BOWLS ? -.53f : id == SCARLET_MITT ? 1.6f : s->area == FIELD ? 1 : 0;
    look(s->x + offset, s->z, id == THREE_BOWLS ? .29f : .15f);
    assert(nearest(&g) == id);
    if (view)
        mark(view);
    press(A);
    assert(g.page == TALK && g.dialog == id && valid(&g.p));
    if (text)
        mark(text);
    pauseSteps(25);
    press(B);
    assert(g.page == PLAY && g.p.tracked == Q_LAST_CART);
}

static void joinCut(bool old) {
    if (!old) {
        init(&g);
        press(A);
        press(A);
        strollTo(NOTICEBOARD);
        use(NOTICEBOARD);
        press(UP);
        assert(g.index.ids[g.index.cursor] == Q_LAST_CART);
        mark("threeDinners");
        press(A);
        assert(g.page == MAP && g.p.tracked == Q_LAST_CART);
        press(B);
        assert(g.page == BOOK && g.row == Q_LAST_CART);
        mark("avisLetter");
        press(B);
    }
    assert(g.page == PLAY && g.p.area == FIELD && !g.p.lateCart);
    assert(g.p.tracked == Q_LAST_CART && goal(&g)->site == THREE_BOWLS);
    byTheRoad(THREE_BOWLS, "coldSupper", "tomorrow");
    assert(g.p.lateCart == AVIS_NOTE);
    byTheRoad(SCARLET_MITT, "byTheThumb", NULL);
    assert(g.p.lateCart == (AVIS_NOTE | AVIS_WOOL));
    byTheRoad(SLATE_ARCH, "scarletArch", "nightWarning");
    assert(g.p.lateCart == (AVIS_NOTE | AVIS_WOOL | AVIS_SIGN));
    use(SLATE_ARCH);
    assert(g.page == HAUL_PAGE && g.haul.mode == CHOOSE_SLATE);
    mark("callAcross");
    press(DOWN);
    press(B);
    assert(g.page == PLAY && !(g.p.lateCart & (AVIS_WAIT | AVIS_HERE)));
    use(SLATE_ARCH);
    press(DOWN);
    press(A);
    assert(g.page == PLAY && g.p.area == FIELD && (g.p.lateCart & AVIS_WAIT));
    resumeTrip();
    assert(g.p.lateCart & AVIS_WAIT);
    use(SLATE_ARCH);
    press(A);
    assert(g.page == PLAY && g.p.area == TOLL_CUT && !inDanger(&g.p));
    pauseSteps(24);
    mark("goldThread");
    press(SELECT);
    press(A);
    assert(g.page == MAP);
    mark("cutMap");
    press(B);
    press(B);
    assert(g.page == PLAY && g.p.area == TOLL_CUT);
}

static void lodge(int leg) {
    const int shifts[][3] = {{1, 1, 2}, {1, -1, -2}, {-1, 2, 1}};
    const char *shut[] = {"overDinah", "overRufus", "overAvis"};
    int xp = g.p.xp;
    assert(!inDanger(&g.p) && !g.patrol.engaged && !g.patrol.wheels);
    use(SLATE_RACK);
    assert(g.page == HAUL_PAGE && g.haul.mode == SHELTER_PINS && !openPins(&g.haul, leg));
    if (!leg) {
        press(A);
        assert(g.page == HAUL_PAGE && g.haul.score == 1);
        press(Y);
        mark("oneHint");
        press(RIGHT);
        press(B);
        assert(g.page == PLAY && g.p.xp == xp && !cartsHome(g.p.lateCart));
        use(SLATE_RACK);
        assert(g.page == HAUL_PAGE && !openPins(&g.haul, leg));
    }
    mark(shut[leg]);
    for (int i = 0; i < 3; i++) {
        int n = shifts[leg][i];
        for (int j = 0; j < (n < 0 ? -n : n); j++)
            press(n < 0 ? LEFT : RIGHT);
        assert(openPins(&g.haul, leg) == (2 << i) - 1);
        if (i < 2)
            press(DOWN);
    }
    if (leg == 2)
        mark("allThreePins");
    pauseSteps(19);
    press(A);
    assert(g.page == PLAY && g.patrol.wheels > 0 && g.p.xp == xp + 35);
    assert(cartsHome(g.p.lateCart) == leg + 1 && passengerRoute(g.p.lateCart, leg) == VIA_SHELTER);
}

static void supper(int xp, int coins, bool old) {
    assert(g.page == PLAY && cartsHome(g.p.lateCart) == 3 && !completed(&g.p, Q_LAST_CART));
    assert(g.p.xp == xp + 105 && g.p.gold == coins);
    assert(goal(&g)->site == SLATE_EXIT);
    if (!old) {
        press(SELECT);
        press(A);
        assert(g.page == MAP);
        mark("quietCut");
        press(B);
        press(B);
        assert(g.page == PLAY);
    }
    seek(SLATE_EXIT, NULL);
    use(SLATE_EXIT);
    assert(g.page == PLAY && g.p.area == FIELD && goal(&g)->site == THREE_BOWLS);
    byTheRoad(THREE_BOWLS, "threeChairs", "hotOne");
    assert(completed(&g.p, Q_LAST_CART) && g.p.xp == xp + 170 && g.p.gold == coins);
    unsigned done = g.p.lateCart;
    resumeTrip();
    assert(done == g.p.lateCart && completed(&g.p, Q_LAST_CART));
    use(THREE_BOWLS);
    assert(g.p.xp == xp + 170 && g.p.gold == coins && done == g.p.lateCart);
    if (!old)
        assert(!g.p.watchfire && !g.p.drove);
}

void shelterWalk(bool old) {
    joinCut(old);
    int xp = g.p.xp, coins = g.p.gold;
    byTheRoad(FIRST_MARKER, "threeNotches", NULL);
    byTheRoad(MIDDLE_MARKER, "secondNotch", NULL);
    byTheRoad(LAST_MARKER, "byTheWall", "thirdStone");
    assert((g.p.lateCart & AVIS_RUBBINGS) == AVIS_RUBBINGS);
    seek(SLATE_RACK, NULL);
    look(-5.5f, -19.38f, .06f);
    mark("woodenRack");
    lodge(0);
    // A title return during the cart animation must not pay a second time.
    pauseSteps(22);
    resumeTrip();
    assert(!g.patrol.wheels && g.p.xp == xp + 35 && cartsHome(g.p.lateCart) == 1);
    lodge(1);
    use(SLATE_RACK);
    assert(g.page == PLAY && cartsHome(g.p.lateCart) == 2 && g.p.xp == xp + 70);
    pauseSteps(g.patrol.wheels);
    lodge(2);
    go(-4.61f, -15.68f);
    look(-4, -23, -.22f);
    if (g.patrol.wheels > 159)
        pauseSteps(g.patrol.wheels - 159);
    assert(g.patrol.wheels > 90);
    mark("highLight");
    pauseSteps(g.patrol.wheels);
    assert(!g.patrol.engaged && !hostile(&g, RAM_FOE) && !hostile(&g, BELL_FOE));
    supper(xp, coins, old);
}

// Leave the bell tracked. Come upon the arch before either the letter
// or the mitten. The bell pays for a plate only if allowed to finish.
static void clearToll(int second) {
    go(0, -13);
    look(0, 0, .14f);
    go(0, -8.5f);
    for (int i = 0; i < 145 && !g.enemy[RAM_FOE].wind; i++)
        cmd((Cmd){0});
    assert(g.patrol.engaged && g.enemy[RAM_FOE].wind > 0);
    assert(g.patrol.ringing);
    if (!second) {
        mark("brassRing");
        go(0, -11.45f);
        pauseSteps(30);
        assert(!g.patrol.engaged && !g.patrol.wall && !g.enemy[BELL_FOE].wind && !g.enemy[RAM_FOE].wind);
        mark("noPursuit");
    }
    if (second) {
        assert(g.enemy[RAM_FOE].wind > SLATE_WIND);
        mark("twiceRound");
    }
    float post = second ? SLATE_POST_X : -SLATE_POST_X;
    if (!second) {
        go(-1.7f, -11.57f);
        go(-1.7f, -8.7f);
    }
    go(post, -6.42f);
    look(post, 3.1f, .08f);
    for (int i = 0; i < 240 && !g.patrol.cracked; i++) {
        cmd((Cmd){0});
    }
    assert(g.patrol.cracked && !g.patrol.wall && g.enemy[RAM_FOE].stun);
    mark(second ? "brokenHorn" : "splitPlate");
    winAgainst(BELL_FOE, NULL, NULL);
    winAgainst(RAM_FOE, NULL, NULL);
    assert(g.patrol.wheels > 0 && passengerRoute(g.p.lateCart, second) == VIA_GUARD);
    if (!second) {
        // Return at leisure. The next patrol must not materialise on us.
        int hp = g.p.hp;
        pauseSteps(g.patrol.wheels + 91);
        assert(g.patrol.regroup && !hostile(&g, BELL_FOE) && !hostile(&g, RAM_FOE) && g.p.hp == hp);
        mark("firstSafe");
    }
    trailTo(0, -14.5f);
    if (g.patrol.wheels)
        pauseSteps(g.patrol.wheels);
    assert(!g.patrol.regroup && hostile(&g, RAM_FOE) == !second);
    strollTo(SLATE_LAMP);
    use(SLATE_LAMP);
    assert(g.p.hp == 100 && !inDanger(&g.p) && !g.patrol.engaged);
}

void tollWalk(void) {
    init(&g);
    press(A);
    press(A);
    go(0, -9);
    go(0, -2);
    use(KEEPER);
    go(6, 0);
    use(SMITH);
    assert(g.p.weapon == SWORD && g.p.flags == (HEARD | ARMED));
    int xp = g.p.xp, coins = g.p.gold;
    strollTo(SLATE_ARCH);
    assert(xp == 10 && !coins);
    use(SLATE_ARCH);
    assert(g.p.lateCart == AVIS_SIGN);
    use(SLATE_ARCH);
    assert(g.page == HAUL_PAGE);
    press(A);
    assert(g.p.tracked == Q_BELL && g.p.area == TOLL_CUT && !inDanger(&g.p));
    strollTo(SLATE_TIP);
    press(A);
    assert(g.page == TALK && g.dialog == SLATE_TIP);
    mark("guardInstructions");
    press(B);
    clearToll(0);
    assert(g.p.xp == xp + 35 && g.p.gold == coins);
    resumeTrip();
    clearToll(1);
    assert(g.p.xp == xp + 70 && g.p.gold == coins);
    go(0, -13);
    look(0, 0, .17f);
    go(0, SLATE_COVER_Z);
    pauseSteps(STONE_BEAT + 42);
    assert(g.patrol.engaged && !g.patrol.covered);
    mark("lateShield");
    for (int i = 0; i < HORN_BEATS; ++i) {
        if (i)
            go(coverHere(i), SLATE_COVER_Z);
        assert(g.patrol.covered == i);
        cmd((Cmd){.hit = L, .held = L});
        for (int j = 0; j < 150 && g.patrol.covered == i && !g.patrol.wheels; ++j) {
            if (g.patrol.stones == 15)
                markHeld((const char *[]){"guardHere", "westLight", "farShield"}[i], (Cmd){.held = L});
            cmd((Cmd){.held = L});
        }
    }
    assert(g.patrol.wheels && passengerRoute(g.p.lateCart, 2) == VIA_GUARD);
    assert(g.p.xp == xp + 105 && g.p.gold == coins);
    trailTo(0, -16);
    pauseSteps(g.patrol.wheels);
    strollTo(SLATE_EXIT);
    use(SLATE_EXIT);
    assert(g.p.area == FIELD && g.p.tracked == Q_BELL);
    strollTo(THREE_BOWLS);
    use(THREE_BOWLS);
    assert(completed(&g.p, Q_LAST_CART) && g.p.tracked == Q_BELL && g.p.xp == xp + 170 && g.p.gold == coins);
    resumeTrip();
    press(A);
    assert(g.page == TALK && g.dialog == THREE_BOWLS);
    mark("lampBetween");
    press(B);
    assert(g.p.xp == xp + 170 && g.p.gold == coins && valid(&g.p));
}
