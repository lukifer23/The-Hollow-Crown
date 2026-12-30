#include "pilot.h"
#include "fieldcraft.h"
#include "roster.h"
#include "tells.h"
#include <stdlib.h>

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
// An arrow already in flight must respect the refuge, including at
// exact equality. A target picked with A cannot remain behind a pillar.
static void lastStep(void) {
    Game u = hall(1, SWORD);
    int n = CRYPT_FOES + 3;
    int damage[3] = {0};
    for (int side = -1; side <= 1; ++side) {
        u = hall(1, SWORD);
        u.p.z = CRYPT_LINE + side * .2f;
        place(&u, n, 0, 4);
        u.enemy[n].stun = 120;
        u.fight.shots[0] = (Missile){.owner = n, .weapon = STAFF, .damage = 17,
                                    .x = u.p.x, .z = u.p.z + .62f, .dz = -1, .left = 3};
        int hp = u.p.hp;
        assert(combat(&u, (Cmd){0}));
        damage[side + 1] = hp - u.p.hp;
    }
    u = hall(1, SWORD);
    u.p.x = -7.1f;
    u.p.z = -8.46f;
    place(&u, n, 0, -3.08f);
    u.enemy[n].stun = 100;
    assert(!clear(CRYPT, u.p.x, u.p.z, u.enemy[n].x, u.enemy[n].z));
    u.fight.chosen = n + 1;
    assert(combat(&u, (Cmd){0}));
    int hidden = u.fight.chosen;
    u = hall(1, SWORD);
    for (int k = 0; k < 4; k++)
        place(&u, CRYPT_FOES + k, 0, 1.5f + k * 1.4f);
    int seen = 0;
    u.fight.focus = CRYPT_FOES + 3;
    for (int i = 0; i < 4; ++i) {
        assert(switchFoe(&u));
        seen |= 1 << (u.fight.focus - CRYPT_FOES);
    }
    printf("Crypt shot on both sides and on the line %d %d %d, hidden lock %d, targets %x\n",
           damage[0], damage[1], damage[2], hidden, seen);
    fflush(stdout);
    assert(!damage[0] && !damage[1] && damage[2] > 0 && !hidden && seen == 15);
    puts("PASS last shot, exact refuge, cover and four foes in a row");
}
// Artificial near-contact shots exercise the boundary, including regions
// whose current opponents don't use missiles. No travel or reward setup.
static void everyRefuge(void) {
    int doors = 0, hosts = 0;
    bool kind[SPECIES] = {0};
    Game t;
    for (int area = 0; area < AREAS; ++area) {
        float edge;
        if (!lineAt(area, &edge))
            continue;
        assert(refugeAt(area) < edge && !solid(area, 0, refugeAt(area), .3f));
        int first = -1;
        for (FoeList here = foesIn(area); here.at != here.end; ++here.at) {
            int n = *here.at;
            assert(lairFoe(n));
            if (first < 0)
                first = n;
            ++hosts;
            for (int side = -1; side <= 1; ++side) {
                t = (Game){.page = PLAY, .p = {.hp = 100, .area = area, .z = edge + side * .1f}};
                if (area == HARES_TURN)
                    t.p.turn = WOUND_HARES;
                assert(inDanger(&t.p) == (side == 1) && behindLine(&t, n) == (side != 1));
                if (side == 1)
                    continue;
                place(&t, n, 0, 1.8f);
                assert(!foesNear(&t, SIGHT_FOE));
                t.shield = true;
                t.fight.parry = 10;
                hurt(&t, n, true);
                assert(t.p.hp == 100 && t.p.defense == 0 && !t.fight.action.counter);
            }
        }
        assert(first >= 0);
        for (int mode = 0; mode < 3; ++mode) {
            t = (Game){.page = PLAY, .p = {.hp = 100, .area = area, .z = edge}, .opt.mode = mode};
            t.fight.shots[0] = (Missile){.owner = first, .weapon = STAFF, .damage = 18,
                                        .z = edge + .60f, .dz = -1, .left = 3};
            t.fight.chosen = first + 1;
            assert(combat(&t, (Cmd){0}) && !t.fight.chosen && t.fight.focus == -1);
            assert(t.p.hp == 100 && !t.fight.shots[0].left && t.p.defense == 0);
        }
        ++doors;
    }
    for (int i = 0; i < ENCOUNTERS; ++i) {
        const Encounter *e = encounters + i;
        assert(signedDanger(e->area) == lairFoe(i));
        assert(e->name && *e->name && (unsigned)e->kind < SPECIES && e->hp > 0);
        kind[e->kind] = true;
    }
    for (int i = 0; i < SPECIES; ++i) {
        const Species *s = species + i;
        assert(kind[i] && s->windup > 0 && s->rest > 0 && s->radius > 0 && s->reach > 0);
    }
    printf("PASS %d refuges, %d local opponents, boundary shots in three modes, %d families\n",
           doors, hosts, SPECIES);
}
// Run the shared attack clock in isolation at the authored spawn.
// Family scripts still cover group handoffs, arena contests and shadows.
static void firstCall(void) {
    static Game t;
    int count = 0, fastest = 999, slowest = 0;
    bool seen[SPECIES] = {0};
    for (int n = 0; n < ENCOUNTERS; ++n) {
        const Encounter *place = encounters + n;
        if (n == VESPER || n == CAPTAIN || (n >= BOLT && n <= ROOK) ||
            hareFoe(n) || slateFoe(n) || watchFoe(n) || seen[place->kind])
            continue;
        seen[place->kind] = true;
        int at[3] = {0};
        for (int mode = 0; mode < 3; ++mode) {
            t = (Game){.page = PLAY, .p = {.area = place->area, .hp = 100, .puzzle = 3,
                                          .flags = ARMED, .weapon = SWORD}, .opt.mode = mode};
            Enemy *e = t.enemy + n;
            *e = (Enemy){.x = place->x, .z = place->z, .hp = place->hp, .memory = 168,
                         .state = CHASE};
            bool open = false;
            for (int i = 0; i < 16 && !open; ++i) {
                float angle = i * PI / 8;
                t.p.x = e->x + 1.45f * sinf(angle);
                t.p.z = e->z + 1.45f * cosf(angle);
                open = !solid(t.p.area, t.p.x, t.p.z, .3f) && !behindLine(&t, n) &&
                       clear(t.p.area, t.p.x, t.p.z, e->x, e->z);
            }
            if (!open)
                fprintf(stderr, "No trial position at %d %s\n", n, place->name);
            assert(open && hostile(&t, n));
            advanceEnemy(&t, n);
            if (place->kind == OLD_CORD) {
                assert(!e->wind && !e->attacks && t.p.hp == 100);
                continue;
            }
            // A 1.45 unit gap is just outside a Splot's striking range.
            for (int i = 0; i < 30 && !e->wind; ++i) {
                assert(!e->attacks && t.p.hp == 100);
                ++t.tick;
                advanceEnemy(&t, n);
            }
            if (!e->wind)
                fprintf(stderr, "Missing call from %d %s, mode %d, state %d\n", n, place->name, mode, e->state);
            assert(e->state == WARNING && e->wind && e->wind == e->windLength);
            at[mode] = e->wind;
            for (int left = e->wind; left > 0; --left) {
                assert(e->wind == left && t.p.hp == 100 && !e->attacks &&
                       !e->wave && !e->drive && !t.fight.shots[0].left);
                advanceEnemy(&t, n);
            }
            assert(e->state == RECOVER && e->attacks == 1 && !e->wind &&
                   (e->wait || e->drive || e->wave));
        }
        if (place->kind == OLD_CORD)
            continue;
        assert(at[1] == at[2] && at[0] == at[1] + 12);
        if (at[1] < fastest)
            fastest = at[1];
        if (at[1] > slowest)
            slowest = at[1];
        ++count;
    }
    printf("PASS first warning to release, %d families at %d through %d ticks, twelve more on Story\n",
           count, fastest, slowest);
}
// Pause one tick before a strike, with a shot still in flight. These
// are synthetic clocks on the ordinary play page, not enemy AI traces.
static void missingPad(void) {
    static Game t;
    bool tried[SPECIES] = {0};
    for (int n = 0; n < ENCOUNTERS; ++n) {
        int kind = encounters[n].kind;
        if (tried[kind])
            continue;
        tried[kind] = true;
        t = (Game){.page = PLAY, .p = {.area = encounters[n].area, .hp = 36, .flags = ARMED,
                                       .weapon = SWORD, .gold = 85, .xp = 202, .tea = 8}};
        t.enemy[n] = (Enemy){.hp = 10, .wind = 1, .z = 1, .memory = 44};
        t.fight.shots[0] = (Missile){.owner = n, .weapon = STAFF, .damage = 12,
                                    .z = .62f, .dz = -1, .left = 3};
        t.fight.focus = n;
        controllerAway(&t);
        for (int tick = 0; tick < 18; ++tick)
            step(&t, (Cmd){0});
        assert(t.page == PAUSE && t.row == 0);
        step(&t, (Cmd){.hit = A});
        assert(t.page == PLAY && t.enemy[n].wind == 1 && t.enemy[n].memory == 44 &&
               t.fight.shots[0].left == 3 && t.fight.shots[0].z == .62f &&
               t.p.area == encounters[n].area && t.p.hp == 36 && t.p.gold == 85 &&
               t.p.xp == 202 && t.p.tea == 8);
    }
    printf("PASS controller away and back before impact, %d kinds, projectile clock held\n", SPECIES);
}

// Exercise the real defeat branch, including the refill and repopulation,
// then stay put longer than the return grace period.
static void safeAgain(void) {
    static Game t;
    int doors = 0;
    for (int area = 0; area < AREAS; ++area) {
        float line;
        if (!lineAt(area, &line))
            continue;
        ++doors;
        for (int mode = 0; mode < 3; ++mode) {
            t = (Game){.page = PLAY, .p = {.area = area, .z = line + .2f, .flags = ARMED,
                                           .weapon = SWORD, .gold = 85, .xp = 202, .tea = 8},
                       .opt.mode = mode};
            if (area == HARES_TURN)
                t.p.turn = WOUND_HARES;
            assert(inDanger(&t.p));
            assert(!combat(&t, (Cmd){0}));
            assert(t.page == PLAY && t.p.area == area && t.p.z == refugeAt(area) &&
                   t.p.x == 0 && !inDanger(&t.p) && t.p.hp == 100 && t.mana == 100 &&
                   t.energy == 100 && t.invul && t.fight.focus == -1 && !t.fight.chosen);
            int grace = t.invul;
            for (int i = 0; i < grace + 30; ++i)
                step(&t, (Cmd){0});
            if (t.page != PLAY || t.p.area != area || t.invul || inDanger(&t.p) || t.p.hp < 100)
                fprintf(stderr, "Refuge %d, got area %d, page %d, hp %d, grace %d at %.2f %.2f\n",
                        area, t.p.area, t.page, t.p.hp, t.invul, t.p.x, t.p.z);
            assert(t.page == PLAY && t.p.area == area && !t.invul && !inDanger(&t.p) &&
                   t.p.hp == 100 && t.p.gold == 85 && t.p.xp == 202 && t.p.tea == 8 &&
                   t.p.weapon == SWORD && !t.fight.chosen && !t.fight.shots[0].left);
        }
    }
    printf("PASS defeat to safety through grace and beyond, %d refuges in three modes\n", doors);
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
    // The bar can be nearly empty when the shield falls. The shield's
    // timer does not forbid a dodge but this traveler cannot pay for one.
    Game tired = u;
    assert(tired.energy < rollStamina(&tired));
    step(&tired, (Cmd){.hit = B, .x = 1});
    assert(!tired.dodge && tired.gait.queueDodge);
    assert(strstr(u.msg, "Move clear") && !strstr(u.msg, " B "));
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
static void againstTheHedge(void) {
    Game u = {.page = PLAY, .p = {.area = BRIAR, .x = 3.6f, .z = 9.4f, .yaw = .42f},
              .pitch = .02f, .opt.assist = 1, .fight.focus = OLD_HEDGE_FOE};
    place(&u, OLD_HEDGE_FOE, .5f, 2);
    updateCamera(&u, true);
    assert(u.view.widen == 0);
    u.fight.conflict = 90;
    for (int i = 0; i < 64; ++i) {
        float last = u.view.widen;
        updateCamera(&u, false);
        assert(fabsf(u.view.widen - last) < .0241f);
    }
    assert(u.view.arm < 2 && u.view.widen > .7f);
    u.fight.conflict = 0;
    for (int i = 0; i < 80; ++i) {
        float last = u.view.widen;
        updateCamera(&u, false);
        assert(last >= u.view.widen && last - u.view.widen < .0141f);
    }
    assert(u.view.widen == 0 && u.p.yaw == .42f && u.pitch == .02f);
    u.fight.conflict = 90;
    u.opt.steady = 1;
    updateCamera(&u, true);
    assert(u.view.widen == 0);
    u.opt.steady = 0;
    updateCamera(&u, true);
    assert(u.view.widen > .7f);
    u.opt.firstPerson = 1;
    updateCamera(&u, true);
    assert(u.view.widen == 0);
    puts("PASS a wider view against the hedge without steering, steady and first person unchanged");
}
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
// Each placement, including fighters governed by group signals, first
// warning through the first contact. Do not mistake a shadow or coaching
// swing for lost health, or score a ribbon as an injury.
static void readTheRoom(void) {
    int strikes = 0, shots = 0, delayed = 0, ribbons = 0;
    for (int mode = 0; mode < 3; ++mode)
        for (int n = 0; n < ENCOUNTERS; ++n) {
            FirstBlow b;
            if (!firstBlow(n, mode, 0, &b, NULL)) {
                fprintf(stderr, "Bad opening call at %d mode %d wait %d ticks %d shots %d\n",
                        n, mode, b.wait, b.wind, b.shots);
                abort();
            }
            const int kind = encounters[n].kind;
            if (kind == OLD_CORD) {
                assert(!b.wind && !b.loss && !b.ribbons);
                continue;
            }
            if (n == CAPTAIN || decoy(n))
                assert(b.first == -1 && !b.loss && !b.guard);
            else if (n >= BOLT && n <= ROOK) {
                assert(!b.loss && !b.guard && b.ribbons == 1 && !b.held);
                ++ribbons;
            } else {
                assert(b.loss > 0 && b.loss > b.guard && b.stamina > 0);
                ++strikes;
            }
            delayed += b.first > 0;
            if (kind == WISP)
                assert(b.shots == (mode ? 2 : 1));
            if (n == ROOK)
                assert(b.shots == 3);
            if (kind == SLINGER || kind == SNUFFER || kind == MOTHLIGHT || kind == FLURRY ||
                kind == LANTERN_MOTH)
                assert(b.shots == 1);
            shots += b.shots;
        }
    printf("PASS early guards against %d blows and %d ribbon losses, %d delayed, %d projectiles\n",
           strikes, ribbons, delayed, shots);
}

void feelChecks(void) {
    lastStep();
    everyRefuge();
    firstCall();
    readTheRoom();
    missingPad();
    safeAgain();
    againstTheHedge();
    leftOn();
    presses();
    manners();
    choosing();
    brokenGuard();
    framing();
}
