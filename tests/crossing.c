#include "pilot.h"

static void sprint(float x, float z) {
    stroll(x, z, SPRINT);
}

static void pastArch(void) {
    sprint(47, 12);
    sprint(63.45f, 12);
    assert(blockX(g.p.x) == 1 && g.p.riding);
    resumeTrip();
    sprint(64.5f, 11.8f);
    assert(blockX(g.p.x) == 2);
    resumeTrip();
    sprint(82, 8);
    sprint(94, 16);
    sprint(94, 46);
    sprint(102, 56);
    sprint(120, 64);
    mark("fastCross");
    for (int i = 0; i < 175; i++) {
        cmd((Cmd){.turn = 1, .tilt = i % 45 == 2 ? .73f : 0});
        assert(g.view.y >= surface(FIELD, g.view.x, g.view.z) && valid(&g.p));
    }
    sprint(102, 56);
    sprint(94, 46);
    sprint(94, 16);
    sprint(82, 8);
    sprint(65, 11.8f);
    assert(g.p.riding && !g.y && (g.p.sunhart & COURIER));
    look(0, 12, .137f);
    Cmd c = {.held = SPRINT | Y, .hit = Y, .z = 1};
    int hops = 0;
    do {
        cmd(c);
        c.hit = 0;
        assert(++hops < 90);
        assert(valid(&g.p) && !g.gait.gliding);
        if (hops == 17) {
            assert(g.y > .38f && blockX(g.p.x) == 1);
            markHeld("hartJump", c);
        }
    } while (g.y);
    assert(hops > 25 && g.p.x < 61);
    sprint(47, 12);
    sprint(0, 12);
    assert(g.p.riding);
}
static void arrowPass(void) {
    go(47, 12);
    go(62.3f, 12);
    look(82, 8, -.136f);
    bool over = false;
    for (int n = 0; n < 77; ++n) {
        cmd(n ? (Cmd){0} : (Cmd){.hit = SHOT, .held = SHOT});
        for (int i = 0; i < PROJECTILES; i++) {
            Missile b = g.fight.shots[i];
            if (b.owner != -1 || b.left <= 0)
                continue;
            assert(b.weapon == BOW && b.freeFlight);
            assert(b.rise + 1.23f > .08f);
            if (!over && b.x > 64) {
                over = true;
                mark("arrowEast");
            }
        }
    }
    assert(over);
}
static void plunge(void) {
    assert(!g.p.riding && improved(&g.p, SWORD));
    look(-29, -143, .526f);
    Cmd c = {.z = 1, .hit = Y, .held = Y};
    int n = 0;
    do {
        cmd(c);
        c.hit = 0;
        assert(++n < 1600);
        assert(g.p.hp > 0 && !g.attack);
    } while (g.y < 24 || g.gait.over);
    assert(g.gait.gliding);
    markHeld("readyToDrop", c);
    c = (Cmd){.z = 1, .hit = X, .held = X};
    int ticks = 0;
    do {
        cmd(c);
        if (!ticks)
            assert(g.gait.diving && g.y > 18 && !g.attack);
        c.hit = 0;
        assert(++ticks < 220 && g.y > 0);
        Save safe = safeProfile(&g);
        assert(valid(&safe));
        if (ticks == 25)
            markHeld("falling", c);
    } while (!g.attack);
    assert(!g.gait.diving && g.fight.action.form == KESTREL && g.y <= 6.25f && g.y > 0);
    pauseSteps(9);
    mark("lowDive");
    pauseSteps(36);
    assert(valid(&g.p) && !g.attack && !g.y && !g.gait.over && !g.gait.gliding);
    mark("wingsClosed");
    resumeTrip();
    assert(g.p.bestLap && improved(&g.p, SWORD) && g.p.secondFire && !g.p.riding);
    printf("PASS high approach folded for %d ticks before controlled Kestrel landing\n", ticks);
}

void crossingWalk(void) {
    kestrelWalk();
    go(0, 35);
    go(0, 12);
    learnPostRoad();
    pastArch();
    press(B);
    assert(!g.p.riding);
    arrowPass();
    for (int n = 0; n < 39; n++)
        cmd((Cmd){.held = UP, .hit = n ? 0 : UP});
    assert(g.p.riding);
    climbEast(SPRINT);
    assert(g.p.riding);
    press(B);
    assert(!g.p.riding);
    pauseSteps(16);
    plunge();
    pauseSteps(34);
    mark("backFromDive");
}
