#include "pilot.h"

static void ticksLeft(int ticks) {
    while (ticks-- > 0)
        cmd((Cmd){0});
}
static void again(void) {
    Save p = g.p;
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.area == TRAINING && !g.parade.active);
    assert(g.p.boltTime == p.boltTime && g.p.kiteTime == p.kiteTime && p.magic == g.p.magic);
}
static void tryBolt(void) {
    press(A);
    bool close = false, far = false;
    for (int i = 0; i < 1080 && g.page == PLAY; i++) {
        const Enemy *e = g.enemy + BOLT;
        float dx = e->x - g.p.x, dz = e->z - g.p.z;
        Cmd c = {.held = R,
                 .turn = clamp(remainderf(atan2f(dx, dz) - g.p.yaw, 2 * PI) / .04f, -1, 1)};
        if (e->drive && dist(dx, dz) < 2.81f)
            c.held = L;
        cmd(c);
        if (g.attack && g.fight.action.form == KINDLE && g.attack == forms[KINDLE].duration - 13) {
            if (!far && i < 90) {
                markHeld("boltShot", c);
                far = true;
            }
            if (!close && i > 100) {
                markHeld("closeCast", c);
                close = true;
            }
        }
    }
    if (g.page != PLAYBILL || g.parade.result != PARADE_WON)
        fprintf(stderr, "Bolt trial page %d result %d ticks %d hp %d magic %d\n", g.page,
                g.parade.result, g.parade.ticks, g.enemy[BOLT].hp, g.p.magic);
    assert(g.page == PLAYBILL && g.parade.result == PARADE_WON && g.p.magic >= 15 && far && close);
}
static void paired(bool first) {
    assert(g.page == PLAYBILL && g.parade.act == KITES_ACT);
    press(A);
    assert(g.page == PLAY && g.parade.active && g.opt.firstPerson == first);
    // Let the flying toys close up on their crossing. A premature shot
    // when both are still spreading out cannot make the second jump.
    int before = g.p.magic;
    int t = 0;
    const Enemy *l = g.enemy + PEAL, *r = g.enemy + CHIME_KITE;
    while (t++ < 520 && (t < 12 || dist(l->x - r->x, l->z - r->z) > 5.65f)) {
        cmd((Cmd){.held = L});
    }
    if (t >= 520)
        fprintf(stderr, "kites stayed apart at %.2f, hp %d, active %d\n",
                dist(l->x - r->x, l->z - r->z), g.p.hp, g.parade.active);
    assert(t < 520);
    markHeld(first ? "closeView" : "waitForIt", (Cmd){.held = L});
    int ids[LINKS];
    assert(previewWeave(&g, ids) == 2);
    cmd((Cmd){.held = L | X, .hit = L | X});
    assert(g.attack && g.fight.action.form == STARWEAVE);
    ticksLeft(11);
    mark(first ? "visorCharge" : "gather");
    ticksLeft(7);
    mark(first ? "visorLash" : "star");
    assert(g.fight.action.stars.count == 1);
    ticksLeft(7);
    mark(first ? "visorLink" : "link");
    if (g.fight.action.stars.count != 2)
        fprintf(stderr, "paired clock %d links %d\n", g.parade.ticks, g.fight.action.stars.count);
    if (g.fight.action.stars.count != 2) {
        Enemy *a = g.enemy + PEAL, *b = g.enemy + CHIME_KITE;
        RayEnd at = g.fight.action.stars.end[0];
        fprintf(stderr, "x,z %.2f %.2f  %.2f %.2f  ray %.2f %.2f dist %.2f hit %llx heading %.2f\n",
                a->x, a->z, b->x, b->z, at.x, at.z, dist(a->x - b->x, a->z - b->z),
                g.fight.action.struck, g.face);
    }
    assert(g.fight.action.stars.count == 2 && g.p.magic == before + 4);
    ticksLeft(7);
    mark(first ? "visorReturn" : "shimmer");
    press(START);
    int time = g.parade.ticks;
    ticksLeft(10);
    assert(g.parade.ticks == time);
    press(B);
    int count = 1;
    for (int i = 0; i < 900 && g.page == PLAY; ++i) {
        const Enemy *e = g.enemy + (hostile(&g, PEAL) ? PEAL : CHIME_KITE);
        float dx = e->x - g.p.x, dz = e->z - g.p.z;
        Cmd c = {.turn = clamp(remainderf(atan2f(dx, dz) - g.p.yaw, 2 * PI) / .04f, -1, 1)};
        if (g.cool <= 1 && !g.attack && count == 1) {
            c.held = c.hit = L | X;
            count++;
        } else if (count >= 2 && g.mana >= spellCost(&g.p))
            c.held = R;
        cmd(c);
        if (g.attack && g.fight.action.form == STARWEAVE &&
            g.attack == forms[STARWEAVE].duration - 27)
            mark(first ? "visorSecond" : "secondCast");
    }
    if (g.page != PLAYBILL || g.parade.result != PARADE_WON)
        fprintf(stderr, "Kite trial page %d result %d ticks %d magic %d\n", g.page, g.parade.result,
                g.parade.ticks, g.p.magic);
    assert(g.page == PLAYBILL && g.parade.result == PARADE_WON);
    assert(g.p.kiteTime && g.p.gold == 33 && g.p.xp == 70);
    mark(first ? "encore" : "laced");
}
void weaveWalk(void) {
    earnFeathers(false);
    ticksLeft(50);
    press(LEFT);
    assert(g.p.weapon == STAFF && g.p.magic == 5);
    cmd((Cmd){.held = L | X, .hit = X});
    assert(!g.attack && g.notice);
    mark("practice");
    go(3.67f, -3.44f);
    go(5.42f, -6.4f);
    use(PARADE_DRUM);
    tryBolt();
    mark("firstPlay");
    press(B);
    again();
    press(SELECT);
    press(RIGHT);
    press(DOWN);
    press(DOWN);
    mark("staffbook");
    press(X);
    for (int n = 0; n < FORMS && g.lesson.form != STARWEAVE; n++)
        press(RIGHT);
    assert(g.lesson.form == STARWEAVE);
    if (!g.lesson.slow)
        press(Y);
    press(A);
    ticksLeft(33);
    mark("practiceLoop");
    ticksLeft(46);
    mark("practiceStars");
    ticksLeft(112);
    press(B);
    press(B);
    go(5.42f, -6.4f);
    use(PARADE_DRUM);
    paired(false);
    press(B);
    viewSwitch();
    use(PARADE_DRUM);
    press(LEFT);
    paired(true);
    press(B);
    again();
    assert(g.p.magic >= 35 && g.p.weapon == STAFF);
    mark("magic");
}
