#include "pilot.h"

static void waitTicks(int n) {
    while (n--)
        cmd((Cmd){0});
}
static void reload(void) {
    Save p = g.p;
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && p.signals == g.p.signals && p.archery == g.p.archery);
    assert(p.xp == g.p.xp && p.area == g.p.area && p.tracked == g.p.tracked);
}
static void hold(int n) {
    for (int i = 0; i < n; i++) {
        cmd((Cmd){.held = L | SHOT, .hit = i ? 0 : L | SHOT});
        assert(drawing(&g));
    }
}
void lightSignal(const char *aim, const char *launch, const char *answer) {
    const Signal *s = onDisk(&g.p);
    Point p;
    assert(s && waypoint(&g, &p) && p.x == s->vane.x);
    TripNote note;
    nextFootstep(&g, &note);
    assert(strstr(note.body, "L1") && strstr(note.body, "Release R2 when the bar fills"));
    // Even the nearest edge of the disk is beyond the bird's lift.
    assert(dist(s->vane.x - s->disk.x, s->vane.z - s->disk.z) > 10 + DISK_RADIUS);
    int xp = g.p.xp, points = g.p.archery, before = g.p.signals;
    hold(58);
    assert(g.fight.action.tension == STRING_POWER && signalAim(&g) == s);
    markHeld(aim, (Cmd){.held = L | SHOT});
    waitTicks(6);
    assert(g.fight.shots[0].charged && g.fight.shots[0].left > 0);
    mark(launch);
    waitTicks(37);
    assert(g.p.signals == (before | s->bit) && g.p.archery == points + 5 && g.p.xp == xp + 10);
    assert(g.fight.ring > 0 && g.notice);
    mark(answer);
    waitTicks(117);
}
void trailWalk(void) {
    init(&g);
    press(A);
    press(RIGHT);
    press(DOWN);
    press(RIGHT);
    press(RIGHT);
    press(A);
    go(0, -4);
    go(6, .2f);
    use(SMITH);
    assert(g.p.weapon == SWORD);
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_SIGNALS; i++)
        press(UP);
    assert(g.row == Q_SIGNALS);
    mark("sunbook");
    press(Y);
    mark("sunhint");
    press(X);
    assert(g.p.tracked == Q_SIGNALS && g.page == PLAY);
    press(RIGHT);
    assert(g.p.weapon == BOW);
    go(0, 6);
    go(0, 12);
    look(-48, 12, .24f);
    go(-24, 12);
    mark("goldroad");
    const Signal *s = signalAt(FIELD);
    look(s->vane.x, s->vane.z, .185f);
    // A charged arrow sent from beside the circle cannot claim it.
    assert(!onDisk(&g.p));
    hold(49);
    waitTicks(67);
    assert(!g.p.signals && !g.p.archery);
    go(s->disk.x, s->disk.z);
    waitTicks(28);
    mark("roadmark");
    press(UP);
    assert(signalAim(&g));
    hold(10);
    waitTicks(85);
    assert(!g.p.signals && !g.p.archery);
    lightSignal("sunstring", "flare", "rivercall");
    reload();
    // The wing still rings, but the reward was banked on the first shot.
    hold(44);
    waitTicks(57);
    assert(g.p.archery == 5 && g.p.signals == 1 && g.fight.ring);
    look(-48, 12, .17f);
    go(-47, 12);
    use(WEST_ROAD);
    go(30, 12);
    go(20, 10);
    go(8, 12);
    look(8, 26, .22f);
    go(8, 26);
    waitTicks(28);
    viewSwitch();
    assert(g.opt.firstPerson);
    look(-10, 16, .22f);
    lightSignal("windstring", "glint", "millcall");
    viewSwitch();
    go(8, 12);
    go(20, 10);
    go(30, 12);
    look(48, 12, .17f);
    go(47, 12);
    use(WIND_BACK);
    go(0, 12);
    go(47, 12);
    use(EAST_ROAD);
    go(-30, 12);
    go(-21, 10);
    go(-16, 12);
    look(-11, 25, .23f);
    go(-15, 20);
    go(-11, 25);
    go(-14, 37);
    go(-10, 49);
    waitTicks(28);
    look(10, 54, .21f);
    mark("fallsdisk");
    lightSignal("eaststring", "flash", "fallscall");
    assert(g.p.signals == KINGFISHER && g.p.archery == 15 && completed(&g.p, Q_SIGNALS));
    waitTicks(53);
    assert(g.fight.ring && g.fight.newBow && !g.notice);
    mark("kingfisher");
    waitTicks(55);
    reload();
    assert(g.p.signals == KINGFISHER && rank(&g.p, ARCHERY) == 2);
    look(9, 54, .176f);
    press(SELECT);
    mark("sundone");
    press(RIGHT);
    assert(g.bookTab == PACK);
    if (gear[g.row].id != BOW)
        press(DOWN);
    assert(gear[g.row].id == BOW);
    waitTicks(32);
    mark("featherbow");
    press(B);
    hold(58);
    markHeld("bluebow", (Cmd){.held = L | SHOT});
    cmd((Cmd){.hit = B, .held = B | SHOT});
    assert(g.dodge && !drawing(&g));
    for (int i = 0; i < 80; i++)
        cmd((Cmd){.held = SHOT});
    assert(!g.attack && !g.fight.shots[0].left);
    go(-10, 49);
    go(-14, 37);
    go(-11, 25);
    go(-15, 20);
    go(-16, 12);
    go(-21, 10);
    go(-30, 12);
    look(-48, 12, .19f);
    go(-47, 12);
    use(FALLS_BACK);
    assert(g.p.area == FIELD);
    go(0, 12);
    go(0, 21);
    go(1.2f, 21.39f);
    assert(nearest(&g) == GUARD);
    press(A);
    assert(g.page == TALK);
    mark("voices");
    waitTicks(117);
    press(B);
    assert(g.p.signals == KINGFISHER && g.p.archery == 15 && g.page == PLAY);
    puts("PASS three road replies, short and off-disk draws, retry, reloads and Kingfisher");
}
