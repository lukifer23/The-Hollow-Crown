#include "charge.h"
#include "conversations.h"

static void watchFor(int ticks) {
    for (int i = 0; i < ticks; ++i)
        cmd((Cmd){0});
}

// No bell, lead, companion, weapon, map pin or starting stock.
void whistleWalk(void) {
    init(&g);
    press(A);
    press(A);
    go(0, 12);
    go(-19, 12);
    look(DROVE_GATE_X, DROVE_GATE_Z, .09f);
    mark("pastTheLamp");
    strollTo(DROVE_SIGN);
    look(DROVE_GATE_X, DROVE_GATE_Z, .13f);
    assert(nearest(&g) == DROVE_SIGN);
    mark("redTimber");
    press(A);
    assert(g.page == TALK && g.p.drove == DROVE_HEARD && g.p.tracked == Q_BELL);
    mark("lensWarning");
    press(B);
    use(DROVE_SIGN);
    assert(g.p.area == TOOTH_GAP && !inDanger(&g.p));
    watchFor(28);
    mark("theWatch");
    assert(g.p.tracked == Q_TEETH);
    seek(WIND_REED, NULL);
    look(-5.2f, -10.86f, .14f);
    mark("bentPipe");
    press(A);
    assert(g.page == TALK && (g.p.drove & DROVE_REED));
    mark("windHowls");
    press(B);
    use(WIND_REED);
    assert(g.page == HAUL_PAGE && g.haul.mode == BEND_PIPE);
    press(RIGHT);
    press(A);
    press(B);
    assert(g.page == PLAY && !completed(&g.p, Q_TEETH));
    use(WIND_REED);
    assert(g.page == HAUL_PAGE && !breathPath(&g.haul));
    mark("fourBends");
    press(DOWN);
    for (int i = 0; i < 3; ++i)
        press(A);
    press(UP);
    press(A);
    press(Y);
    watchFor(42);
    assert(breathPath(&g.haul) == 5);
    mark("airThrough");
    press(RIGHT);
    press(A);
    press(A);
    assert(g.page == PLAY && (g.p.drove & DROVE_PIN) && !g.p.xp && !hostile(&g, HOOK_FOE));
    mark("bellSounds");
    seek(HERD_GATE, NULL);
    look(0, 0, .18f);
    mark("gateHandle");
    use(HERD_GATE);
    assert(g.page == HAUL_PAGE && g.haul.mode == TAKE_FLOCK);
    press(A);
    press(B);
    assert(!g.p.xp && !completed(&g.p, Q_TEETH));
    use(HERD_GATE);
    press(DOWN);
    mark("waterForEleven");
    press(A);
    assert(g.haul.mode == CHECK_FLOCK);
    mark("springPath");
    press(A);
    assert(g.page == PLAY && g.p.xp == 70 && (g.p.drove & DROVE_LOWER));
    look(5.4f, -7.2f, .18f);
    watchFor(82);
    mark("firstLamb");
    watchFor(187);
    mark("elevenSails");
    use(HERD_GATE);
    assert(g.p.xp == 70 && g.reedWatch.sheep);
    go(0, -6);
    go(0, 1.2f);
    go(4.7f, 3.3f);
    look(9.8f, 9.45f, .21f);
    watchFor(268);
    assert(!g.reedWatch.sheep && !hostile(&g, HOOK_FOE));
    mark("atTheSpring");
    travelTo(HERD_GATE);
    use(HERD_GATE);
    assert(g.reedWatch.sheep < 0 && g.p.xp == 70);
    strollTo(DROVE_OUT);
    use(DROVE_OUT);
    assert(g.p.area == FIELD && g.p.xp == 70 && valid(&g.p));
    look(DROVE_GATE_X, DROVE_GATE_Z, .18f);
    mark("blackKnees");
    strollTo(DROVE_SIGN);
    look(DROVE_GATE_X, DROVE_GATE_Z, .13f);
    assert(nearest(&g) == DROVE_SIGN && strstr(liveSite(&g, DROVE_SIGN).name, "spring"));
    mark("twoRipples");
    printf("PASS eleven sheep, no fight, one whistle, %d XP\n", g.p.xp);
}

// The sword from the first town can interrupt the handoff from the
// other side. Let the watch regroup, then take the original fight too.
static void barleyFeint(void) {
    const Watch *w = &g.reedWatch;
    int side = w->turn ? 1 : -1;
    int hp = g.p.hp, hook = g.enemy[HOOK_FOE].hp;
    go(0, -7.6f);
    assert(screened(&g, SOWER_FOE));
    go(side * BARLEY_X, BARLEY_Z);
    assert(side * w->rustle > 0 && w->next == SOWER_FOE && w->breath);
    mark("loudBarley");
    watchFor(w->breath + 13);
    assert(g.enemy[SOWER_FOE].wind && hookBend(&g) == -side);
    go(0, -6.5f);
    assert(!screened(&g, SOWER_FOE) && hookBend(&g) == -side);
    mark("leaveTheRow");
    watchFor(g.enemy[SOWER_FOE].wind + 3);
    assert(w->next == HOOK_FOE && w->breath && w->breath <= PASS_TICKS);
    assert(g.enemy[WATTLE_FOE].x * side > 2 && g.enemy[HOOK_FOE].x * side < -2);
    mark("splitWatch");
    go(-side * 1.2f, -6.08f);
    watchFor(5);
    press(X);
    watchFor(8);
    assert(g.p.hp == hp && g.enemy[HOOK_FOE].hp < hook && g.enemy[HOOK_FOE].stun);
    assert(w->previous == HOOK_FOE && w->next == WATTLE_FOE && w->breath > PASS_TICKS);
    mark("dropTheRing");
    watchFor(10);
    go(0, -11.72f);
    assert(!inDanger(&g.p) && !w->alerted && !w->rustle && !w->calling);
    watchFor(85);
    puts("PASS the feint, open lane, lost catch and safe retreat with a village sword");
}

// One ordinary sword or the traveler from the palace. Walk into the
// warning lane, back out, and get through all three with the same rules.
void patrolWalk(bool old) {
    if (!old) {
        init(&g);
        press(A);
        press(A);
        go(0, -9);
        go(0, -2);
        use(KEEPER);
        go(6, 0);
        use(SMITH);
        assert(g.p.weapon == SWORD && g.p.flags == (HEARD | ARMED));
        go(0, 12);
        go(-19, 12);
        strollTo(DROVE_SIGN);
    } else {
        assert(g.p.tracked == Q_TEETH && g.p.area == FIELD && !g.p.drove);
        seek(DROVE_SIGN, NULL);
    }
    int xp = g.p.xp, coins = g.p.gold;
    use(DROVE_SIGN);
    assert(g.page == PLAY && g.p.drove == DROVE_HEARD);
    use(DROVE_SIGN);
    assert(g.p.area == TOOTH_GAP && !inDanger(&g.p));
    for (int j = 0; j < 6 && g.p.weapon != SWORD; ++j)
        press(LEFT);
    // Talking to Orrin before taking a side trip keeps the bell tracked.
    assert(g.p.weapon == SWORD && g.p.tracked == (old ? Q_TEETH : Q_BELL));
    strollTo(WATCH_MARK);
    assert(!inDanger(&g.p));
    assert(nearest(&g) == WATCH_MARK);
    press(A);
    assert(g.page == TALK);
    mark("watchRules");
    watchFor(20);
    press(A);
    assert(g.page == PLAY);
    go(0, -11.72f);
    look(0, 6, .15f);
    go(0, -7.63f);
    assert(inDanger(&g.p) && screened(&g, SOWER_FOE));
    int hp = g.p.hp;
    for (int t = 0; t < 180 && !g.enemy[SOWER_FOE].wind; ++t)
        cmd((Cmd){0});
    assert(g.enemy[SOWER_FOE].wind && !g.enemy[WATTLE_FOE].wind && !g.enemy[HOOK_FOE].wind);
    watchFor(21);
    mark("markedLane");
    go(-1.6f, -7);
    mark("stepClear");
    watchFor(g.enemy[SOWER_FOE].wind + 3);
    assert(g.p.hp == hp && !g.enemy[SOWER_FOE].wind && g.enemy[SOWER_FOE].wait);
    assert(g.reedWatch.next == HOOK_FOE);
    mark("brassPass");
    for (int t = 0; t < 165 && !g.enemy[HOOK_FOE].wind; t++)
        cmd((Cmd){0});
    assert(g.enemy[HOOK_FOE].wind && !g.enemy[SOWER_FOE].wind && !g.enemy[WATTLE_FOE].wind);
    watchFor(g.enemy[HOOK_FOE].wind - 24);
    mark("hookGathers");
    watchFor(20);
    cmd((Cmd){.held = L, .hit = L});
    for (int n = 0; n < 5; n++)
        cmd((Cmd){.held = L});
    assert(g.p.hp == hp && g.fight.action.counter);
    mark("hookGuard");
    go(0, -11.73f);
    assert(!inDanger(&g.p) && !g.reedWatch.alerted && !g.reedWatch.calling);
    watchFor(85);
    look(0, 1, .2f);
    mark("pastGold");
    if (!old)
        barleyFeint();
    go(0, -5.95f);
    winAgainst(WATTLE_FOE, NULL, "downHurdle");
    if (hostile(&g, HOOK_FOE))
        winAgainst(HOOK_FOE, NULL, NULL);
    if (hostile(&g, SOWER_FOE))
        winAgainst(SOWER_FOE, NULL, "emptySack");
    assert(g.p.drove == (DROVE_HEARD | DROVE_SILENT) && g.p.hp > 0 && g.p.xp == xp);
    if (old)
        seek(HERD_GATE, NULL);
    else
        travelTo(HERD_GATE);
    assert(!inDanger(&g.p));
    use(HERD_GATE);
    assert(g.page == HAUL_PAGE && g.haul.mode == TAKE_FLOCK);
    mark("aLongView");
    press(A);
    assert(g.haul.mode == CHECK_FLOCK);
    mark("ridgePath");
    press(A);
    assert(g.page == PLAY && g.p.xp == xp + 70 && g.p.gold == coins);
    look(-5, -6.1f, .14f);
    watchFor(187);
    mark("ridgeFlock");
    go(0, -6);
    go(0, 2.1f);
    go(-4.8f, 3.94f);
    look(-9, 10, .21f);
    watchFor(325);
    assert(!g.reedWatch.sheep && !hostile(&g, SOWER_FOE));
    mark("grassAtDusk");
    travelTo(DROVE_OUT);
    use(DROVE_OUT);
    assert(g.p.area == FIELD && valid(&g.p) && g.p.drove == (DROVE_HEARD | DROVE_SILENT | DROVE_OPEN));
    if (!old) {
        strollTo(DROVE_SIGN);
        look(DROVE_GATE_X, DROVE_GATE_Z, .13f);
        assert(nearest(&g) == DROVE_SIGN && strstr(liveSite(&g, DROVE_SIGN).name, "ridge"));
        mark("peakSign");
    }
    printf("PASS the iron watch, the ridge, XP %d to %d, HP %d\n", xp, g.p.xp, g.p.hp);
}
