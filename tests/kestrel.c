#include "pilot.h"

static void waitFor(int n) {
    for (int i = 0; i < n; i++)
        cmd((Cmd){0});
}

static void toSmith(void) {
    go(-22, 12);
    go(-34, 12);
    go(-46.8f, 12);
    use(MOSS_ARCH);
    go(41, 13);
    go(35, 17);
    go(26, 14);
    go(14, 12);
    go(-9, 12);
    go(-21, 10);
    go(-30, 12);
    go(-47, 12);
    use(FALLS_BACK);
    go(0, 12);
    go(0, 2);
    go(6, .2f);
    use(SMITH);
    assert(g.p.weapon == SWORD && !improved(&g.p, SWORD));
}
static void inspect(const char *frame, bool lesson) {
    press(SELECT);
    press(RIGHT);
    assert(g.bookTab == PACK);
    waitFor(47);
    mark(frame);
    if (lesson) {
        press(X);
        for (int i = 0; i <= FORMS && g.lesson.form != KESTREL; i++)
            press(LEFT);
        assert(g.page == MOVES && g.lesson.form == KESTREL);
        press(Y);
        press(A);
        waitFor(24);
        mark("highWing");
        waitFor(31);
        mark("lowWing");
        waitFor(43);
    }
    press(SELECT);
    assert(g.page == PLAY);
}

void kestrelWalk(void) {
    forestWalk();
    toSmith();
    inspect("morning", true);
    use(SMITH);
    assert(g.page == SHOP && !g.row);
    press(A);
    assert(g.p.gold == 19 && improved(&g.p, SWORD));
    waitFor(26);
    mark("hammer");
    press(B);
    inspect("noon", false);
    go(0, 2);
    go(0, 17);
    look(0, 45, .135f);
    viewSwitch();
    waitFor(177);
    mark("firstBlade");
    cmd((Cmd){.held = Y, .hit = Y, .z = 1});
    for (int i = 0; i < 35; i++)
        cmd((Cmd){.held = Y, .z = 1});
    assert(g.gait.gliding);
    markHeld("wingGrips", (Cmd){.held = Y, .z = 1});
    cmd((Cmd){.hit = X, .held = X});
    assert(g.fight.action.form == KESTREL && g.fight.action.dive.crest);
    waitFor(9);
    mark("firstWind");
    waitFor(8);
    mark("firstCut");
    waitFor(3);
    mark("firstWake");
    waitFor(127);
    viewSwitch();
    go(0, 28);
    go(0, 35);
    look(4, 46, .161f);
    go(2.74f, 41.3f);
    waitFor(8);
    mark("dare");
    cmd((Cmd){.held = Y, .hit = Y});
    for (int i = 1; i < 21; i++)
        cmd((Cmd){.held = Y});
    markHeld("high", (Cmd){.held = Y});
    cmd((Cmd){.hit = X, .held = X});
    assert(g.attack && g.fight.action.form == KESTREL && g.fight.action.dive.crest);
    for (int n = 1; n < 44; n++) {
        cmd((Cmd){0});
        if (n == 8)
            mark("rise");
        if (n == 15)
            mark("talon");
        if (n == 18)
            mark("cleave");
        if (n == 21)
            mark("wake");
        if (n == 26)
            mark("fall");
    }
    assert(g.enemy[ROAD_HOUND].hp == 11 && g.fight.amount == 49 && g.p.hp == 100);
    for (int i = 0; i < 210 && g.enemy[ROAD_HOUND].hp > 0; i++)
        cmd((Cmd){.held = X});
    assert(g.p.flags & WOOD);
    waitFor(35);
    mark("gain");
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    mark("paid");
    assert(g.page == PLAY && improved(&g.p, SWORD) && g.p.secondFire && g.p.flags & WOOD);
}
