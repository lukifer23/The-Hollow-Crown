#include "pilot.h"

// How a fight feels, measured in ticks. Each number here is a promise.
static Game hall(int mode, int weaponId) {
    static Game g;
    g = (Game){.opt = {.mode = mode, .assist = 1}};
    resume(&g, (Save){.hp = 100, .flags = ARMED, .weapon = weaponId, .area = CRYPT, .z = -6});
    g.invul = 0;
    for (int n = 0; n < ENCOUNTERS; n++)
        g.enemy[n].hp = 0;
    return g;
}
static void place(Game *g, int n, float x, float z) {
    g->enemy[n] = (Enemy){.x = g->p.x + x, .z = g->p.z + z, .hp = 500, .memory = 170, .state = CHASE,
                          .last = {g->p.x, g->p.z}};
}
static void presses(void) {
    int slowest = 0;
    const int first[] = {SWEEP_OUT, DRAW_BOW, KINDLE, SWING_BELL}, id[] = {SWORD, BOW, STAFF, MAUL};
    for (int k = 0; k < 4; k++) {
        printf("     %-10s press to contact %d ticks, free again after %d\n", forms[first[k]].name,
               forms[first[k]].contact + 1, forms[first[k]].duration);
        assert(formWeapon(first[k]) == id[k] && forms[first[k]].contact <= 15);
        slowest = (int)fmaxf(slowest, forms[first[k]].contact + 1);
    }
    // A dodge pressed anywhere in a cut always comes out, and soon.
    int worst = 0;
    for (int at = 1; at <= 60; at++) {
        Game u = hall(1, SWORD);
        step(&u, (Cmd){.hit = X, .held = X});
        for (int t = 1; t < at; t++) // Hold for all three cuts.
            step(&u, (Cmd){.held = X});
        step(&u, (Cmd){.hit = B});
        int wait = 0;
        for (; !u.dodge && wait < 30; wait++)
            step(&u, (Cmd){0});
        assert(u.dodge);
        worst = (int)fmaxf(worst, wait);
    }
    assert(worst <= 17);
    printf("PASS every opening swing lands within %d ticks and a dodge waits %d at most\n", slowest,
           worst);
}
static void manners(void) {
    for (int mode = 0; mode < 3; mode++) {
        Game u = hall(mode, SWORD);
        u.p.x = 0;
        u.p.z = -3.5f;
        int who[] = {CRYPT_FOES, CRYPT_FOES + 1, CRYPT_FOES + 3, CRYPT_FOES + 4};
        for (int k = 0; k < COUNT(who); k++)
            place(&u, who[k], 2.6f * sinf(1.5708f * k), 2.6f * cosf(1.5708f * k));
        int turns[COUNT(who)] = {0}, last = -99, most = 0;
        for (int t = 0; t < 7200; t++) {
            int before[COUNT(who)];
            for (int k = 0; k < COUNT(who); k++)
                before[k] = u.enemy[who[k]].wind;
            u.p.hp = 100;
            u.p.x = 0; // Inside everybody's rounds.
            u.p.z = -3.5f;
            step(&u, (Cmd){0});
            int blades = 0, all = 0;
            for (int k = 0; k < COUNT(who); k++) {
                const Enemy *e = u.enemy + who[k];
                blades += e->wind && k < 2;
                all += !!e->wind;
                if (e->wind && !before[k]) {
                    assert(t - last >= TURN_GAP);
                    last = t;
                    turns[k]++;
                }
            }
            assert(blades <= 1 && all <= (mode ? 2 : 1));
            most = (int)fmaxf(most, all);
        }
        for (int k = 0; k < COUNT(who); k++)
            assert(turns[k] >= 3); // Polite, never idle.
        printf("PASS mode %d, two blades and two wisps for two minutes, %d warnings at once, turns %d %d %d %d\n",
               mode, most, turns[0], turns[1], turns[2], turns[3]);
    }
}
static void choosing(void) {
    Game u = hall(1, SWORD);
    int seen = 0;
    for (int k = 0; k < 4; k++) {
        place(&u, CRYPT_FOES + k, 3 * sinf(1.57f * k + .4f), 3 * cosf(1.57f * k + .4f));
        u.enemy[CRYPT_FOES + k].stun = 4000;
    }
    step(&u, (Cmd){0});
    assert(!u.fight.chosen && foesNear(&u, SIGHT_FOE) == 4);
    for (int k = 0; k < 4; k++) {
        step(&u, (Cmd){.hit = A});
        assert(u.fight.chosen == u.fight.focus + 1);
        seen |= 1 << (u.fight.focus - CRYPT_FOES);
    }
    assert(seen == 15);
    // It stays put while others flash and wind up, and the cut goes there.
    int id = u.fight.focus;
    for (int t = 0; t < 200; t++) {
        step(&u, (Cmd){0});
        assert(u.fight.focus == id);
    }
    u.enemy[id].x = u.p.x + 1.2f;
    u.enemy[id].z = u.p.z;
    assert(assistedTarget(&u, SWORD) == id);
    u.enemy[id].hp = 0;
    step(&u, (Cmd){0});
    assert(!u.fight.chosen && u.fight.focus != id);
    // Alone with one foe, A keeps its ordinary meaning.
    for (int k = 0; k < 4; k++)
        u.enemy[CRYPT_FOES + k].hp = k == 0 ? 50 : 0;
    assert(!switchFoe(&u) && !u.fight.chosen);
    puts("PASS four foes chosen in turn, a choice that holds and lets go by itself");
}
static void brokenGuard(void) {
    Game u = hall(1, SWORD);
    place(&u, CRYPT_FOES, 0, 1.6f);
    u.enemy[CRYPT_FOES].stun = 4000;
    u.energy = 14;
    step(&u, (Cmd){.hit = L, .held = L});
    for (int t = 0; t < 20; t++) // Let the bright moment of a perfect guard pass.
        step(&u, (Cmd){.held = L});
    u.energy = 14;
    assert(u.shield && !u.fight.parry);
    hurt(&u, CRYPT_FOES, false);
    assert(u.fight.broken == GUARD_BROKEN && !u.shield && strstr(u.msg, "Guard broken"));
    int t = 0;
    for (; !u.shield && t < 99; t++) {
        u.energy = 60;
        step(&u, (Cmd){.held = L});
    }
    assert(t >= GUARD_BROKEN - 1 && t <= GUARD_BROKEN + 1);
    // The way out is always open.
    u.fight.broken = GUARD_BROKEN;
    step(&u, (Cmd){.hit = B, .x = 1});
    assert(u.dodge);
    puts("PASS a broken guard says so, takes two thirds of a second and never stops a dodge");
}
static void framing(void) {
    Game u = hall(1, SWORD);
    place(&u, CRYPT_FOES, 0, 4);
    u.enemy[CRYPT_FOES].stun = 4000;
    u.fight.conflict = 4000;
    for (int t = 0; t < 200; t++)
        step(&u, (Cmd){0});
    assert(u.view.crowd == 0);
    place(&u, CRYPT_FOES + 1, 3, 3);
    place(&u, CRYPT_FOES + 2, -3, 3);
    u.enemy[CRYPT_FOES + 1].stun = u.enemy[CRYPT_FOES + 2].stun = 4000;
    float before = 0;
    for (int t = 0; t < 200; t++) {
        step(&u, (Cmd){0});
        assert(u.view.crowd >= before && u.view.crowd - before < .03f);
        before = u.view.crowd;
    }
    assert(u.view.crowd > 1);
    puts("PASS the camera eases back for a group and stays put for one");
}
// Left on all night, and then through a door
static void leftOn(void) {
    Game u = hall(1, SWORD);
    u.poseTime = POSE_HOUR - 1;
    enter(&u, u.p.area, u.p.x, u.p.z);
    assert(u.poseTime == POSE_HOUR - 1);
    u.poseTime = 5183411;
    enter(&u, u.p.area, u.p.x, u.p.z);
    assert(u.poseTime < 600 && u.poseTime == 5183411 % 600);
    for (int t = 0; t < 1200; t++)
        step(&u, (Cmd){0});
    assert(u.poseTime > 600);
    puts("PASS the clock that everything sways by starts again at a door");
}
void feelChecks(void) {
    leftOn();
    presses();
    manners();
    choosing();
    brokenGuard();
    framing();
}
