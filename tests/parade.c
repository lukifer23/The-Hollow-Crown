#include "pilot.h"

static void safety(void) {
    // Separate disposable copies cover the other presets, the four
    // feather gate and exiting from a live act. No change to the trace.
    for (int mode = 0; mode < 3; mode++) {
        Game r = {.opt.mode = mode};
        Save p = {
            .x = 5.43f, .z = -6.51f, .flags = ARMED, .weapon = SWORD, .hp = 14, .area = TRAINING};
        resume(&r, p);
        step(&r, (Cmd){.hit = A});
        assert(r.page == PLAY && r.notice && !r.parade.active);
        p.badges = GRADUATED;
        resume(&r, p);
        step(&r, (Cmd){.hit = A});
        assert(r.page == PLAYBILL);
        step(&r, (Cmd){.hit = LEFT});
        step(&r, (Cmd){.hit = A});
        assert(r.parade.act == ROOK_ACT && r.parade.active && r.enemy[ROOK].hp);
        assert(r.parade.ribbons == (mode == 0 ? 5 : mode == 1 ? 3 : 2));
        for (int i = 0; i < 320 && r.page == PLAY; i++) {
            step(&r, (Cmd){.z = -1});
            if (r.target == WATCH_EXIT)
                break;
        }
        assert(r.target == WATCH_EXIT);
        step(&r, (Cmd){.hit = A});
        assert(r.p.area == FIELD && !r.parade.active && valid(&r.p) && r.p.hp == 14 &&
               !r.p.rookTime);
    }
}

static void again(void) {
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.area == TRAINING && !g.parade.active && hostile(&g, CAPTAIN));
    for (int n = BOLT; n <= ROOK; ++n)
        assert(!hostile(&g, n));
}
static void waitFor(int n) {
    for (int i = 0; i < n; ++i)
        cmd((Cmd){0});
}

static void finishAct(int id) {
    assert(g.page == PLAYBILL && g.parade.act == id);
    press(A);
    assert(g.parade.active && g.parade.ribbons == 3 && !hostile(&g, CAPTAIN));
    int guard = 0, seen = 0;
    for (int t = 0; t < 2100 && g.page == PLAY; t++) {
        int n = id == BOLT_ACT    ? BOLT
                : id == KITES_ACT ? (hostile(&g, PEAL) ? PEAL : CHIME_KITE)
                                  : ROOK;
        const Enemy *e = g.enemy + n;
        float dx = e->x - g.p.x, dz = e->z - g.p.z, d = dist(dx, dz);
        Cmd c = {.turn = clamp(remainderf(atan2f(dx, dz) - g.p.yaw, 2 * PI) / .04f, -1, 1)};
        if (id == BOLT_ACT) {
            if (e->drive && d < 2.63f)
                guard = 7;
            if (e->attacks || t < 44)
                c.held = t < 44 ? R : X;
        } else if (id == KITES_ACT) {
            if (e->wind > 2 || e->stun || d < 4)
                c.held = SHOT;
        } else {
            if (e->drive && d < 2.49f)
                guard = 7;
            if (e->move == CLOCK_WAVE && e->wind == 14)
                c.hit |= Y;
            if (d <= 2.96f)
                c.held = X;
            else if (!e->drive)
                c.held = g.mana >= 23 ? R : SHOT;
            if ((e->wind && e->move == CLOCK_RUSH && e->wind < 20) || (e->drive && d < 5.f))
                c.held = 0;
        }
        if (id != BOLT_ACT) {
            for (int j = 0; j < PROJECTILES; ++j) {
                Missile *m = g.fight.shots + j;
                if (m->owner < 0 || m->left <= 0)
                    continue;
                float x = g.p.x - m->x, z = g.p.z - m->z;
                if (x * m->dx + z * m->dz < 0 || fabsf(x * m->dz - z * m->dx) > .66f)
                    continue;
                if (dist(x, z) < 4.97f)
                    c.held = 0;
                if (dist(x, z) < 1.244f)
                    guard = 7;
            }
        }
        if (guard) {
            c.held = L;
            if (!g.shield)
                c.hit = L;
            guard--;
        }
        cmd(c);
        if (g.page != PLAY)
            break;
        if (e->wind == 19 && !(seen & (1 << e->move))) {
            seen |= 1 << e->move;
            markHeld(id == BOLT_ACT            ? g.p.boltTime ? "rematch" : "lane"
                     : id == KITES_ACT         ? "silk"
                     : e->move == CLOCK_VOLLEY ? "fan"
                     : e->move == CLOCK_WAVE   ? "ring"
                                               : "rush",
                     c);
        } else if (e->drive == 21 && n == BOLT)
            markHeld(g.p.boltTime ? "spring2" : "spring", c);
        else if (n == ROOK && e->wave == 16 && !(seen & 32)) {
            markHeld("leap", c);
            seen |= 32;
        } else if (n == ROOK && e->attacks == 1 && e->wait == 18)
            markHeld("burst", c);
        else if (n == BOLT && e->stun == 51)
            markHeld(g.p.boltTime ? "reply2" : "reply", c);
    }
    if (id == ROOK_ACT)
        assert((seen & 46) == 46);
    assert(g.p.rosettes & (1 << id));
    assert(g.page == PLAYBILL && g.parade.result == PARADE_WON && g.p.hp == 100 && g.parade.ticks);
    assert(bestTime(&g.p, id) > 0 && bestTime(&g.p, id) <= g.parade.ticks && valid(&g.p));
}

void looseScrewRematch(void) {
    assert(g.page == PLAYBILL && mirrorShield(&g.p));
    while (g.parade.act != ROOK_ACT)
        press(RIGHT);
    // Fail once. No credit until the last ribbon comes home.
    press(A);
    for (int i = 0; i < 1500 && g.page == PLAY; ++i)
        cmd((Cmd){0});
    assert(g.page == PLAYBILL && g.parade.result == PARADE_LOST && !jobReady(&g.p, HUNT));
    mark("looseAgain");
    finishAct(ROOK_ACT);
    assert(!g.parade.first && !g.parade.coins && !g.parade.newShield);
    mark("foundScrew");
    press(B);
}
void paradeWalk(void) {
    safety();
    earnFeathers(false);
    go(3.67f, -3.44f);
    look(7.91f, -6.745f, .143f);
    waitFor(72);
    mark("drum");
    go(5.42f, -6.4f);
    look(4.66f, -7.79f, .18f);
    mark("drumClose");
    use(PARADE_DRUM);
    assert(g.page == PLAYBILL && g.parade.act == BOLT_ACT);
    waitFor(38);
    mark("bill");
    press(A);
    waitFor(45);
    int stopped = g.parade.ticks;
    press(START);
    waitFor(36);
    assert(g.parade.ticks == stopped);
    press(B);
    again();
    go(5.28, -6.26);
    use(PARADE_DRUM);
    press(A);
    for (int i = 0; i < 800 && g.page == PLAY; ++i)
        cmd((Cmd){0});
    assert(g.page == PLAYBILL && g.parade.result == PARADE_LOST && g.p.hp == 100 && !g.p.boltTime &&
           g.p.gold == 12);
    mark("retry");
    finishAct(BOLT_ACT);
    assert(g.parade.first && g.parade.record && g.p.gold == 21 && g.p.xp == 50);
    int best = g.p.boltTime;
    finishAct(BOLT_ACT);
    assert(!g.parade.first && g.p.boltTime <= best && g.p.gold == 21 && g.p.xp == 50);
    press(RIGHT);
    waitFor(44);
    mark("kites");
    finishAct(KITES_ACT);
    assert(g.p.gold == 33 && g.p.xp == 70 && !mirrorShield(&g.p));
    press(RIGHT);
    waitFor(41);
    mark("rook");
    finishAct(ROOK_ACT);
    assert(g.p.gold == 53 && g.p.xp == 100 && mirrorShield(&g.p) && g.parade.newShield);
    mark("rewardShield");
    press(B);
    again();
    assert(mirrorShield(&g.p));
    use(PARADE_DRUM);
    while (g.parade.act != ROOK_ACT)
        press(RIGHT);
    press(A);
    bool reflected = false;
    for (int i = 0; i < 240 && !g.fight.reflected; ++i) {
        bool close = false;
        for (int j = 0; j < PROJECTILES; ++j) {
            Missile *m = g.fight.shots + j;
            if (m->owner == ROOK && m->left > 0 && dist(m->x - g.p.x, m->z - g.p.z) < 1.19f)
                close = true;
            if (m->reflected && m->left > 0 && !reflected) {
                reflected = true;
                markHeld("returnShot", (Cmd){.held = L});
            }
        }
        cmd((Cmd){.held = close || reflected ? L : 0, .hit = close && !g.shield ? L : 0});
    }
    assert(reflected && g.fight.reflected && g.enemy[ROOK].hp == encounters[ROOK].hp - 26 &&
           g.parade.ribbons == 3);
    mark("mirror");
    go(5.18f, -6.17f);
    use(PARADE_DRUM);
    assert(g.parade.result == PARADE_RETIRED);
    press(B);
    again();
    assert(g.p.gold == 53 && g.p.xp == 100 && mirrorShield(&g.p));
    printf(
        "PASS Parade, 3 records, rosettes %d, return shot, no double reward, retire and reload\n",
        g.p.rosettes);
}
