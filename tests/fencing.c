#include "pilot.h"

static Game settled(int id) {
    Game g = {.opt = {.mode = 1, .assist = 0}};
    resume(&g, (Save){.hp = 100,
                      .flags = ARMED | OPEN,
                      .puzzle = 3,
                      .weapon = id,
                      .maul = id == MAUL,
                      .area = VAULT,
                      .x = 2,
                      .z = 3.5f});
    g.invul = 0;
    g.enemy[BRASS_KEEPER] = (Enemy){.hp = 145, .x = 2, .z = 5.8f, .wait = 600};
    return g;
}
static void advance(Game *g, int n) {
    for (int j = 0; j < n; j++)
        step(g, (Cmd){0});
}
static void sunwheelCheck(void) {
    Cmd spin = {.hit = L | X, .held = L | X};
    Game u = settled(SWORD);
    u.p.blades = 14;
    step(&u, spin);
    assert(!u.attack && u.energy == 100 && u.shield);
    u.p.blades = 15;
    u.energy = 30;
    step(&u, spin);
    assert(!u.attack && u.energy < WHEEL_COST);
    u.energy = 93;
    u.fight.action.counter = 14;
    step(&u, spin);
    assert(u.attack && u.fight.action.form == RIPOSTE && u.energy >= 93);
    u = settled(SWORD);
    u.p.blades = 15;
    u.p.x = u.enemy[BRASS_KEEPER].x = 6;
    u.p.z = 3.9f;
    u.enemy[BRASS_KEEPER].z = 6.11f;
    step(&u, spin);
    advance(&u, 44);
    assert(!u.fight.action.struck && u.enemy[BRASS_KEEPER].hp == 145);
    const Technique *m = forms + SUNWHEEL;
    for (int i = 0; i < 180; i++) {
        u = settled(SWORD);
        u.p.blades = 15;
        u.face = u.p.yaw = i * PI / 90 - PI;
        step(&u, spin);
        assert(u.attack == m->duration && u.energy == 100 - WHEEL_COST);
        int hit = 0;
        for (int t = 1; t <= 99; t++) {
            Cmd c = {.held = L | X, .hit = t == 16 ? Y : 0, .turn = t > 12 ? .58f : 0};
            step(&u, c);
            if (u.fight.action.struck && !hit) {
                float diff = remainderf(u.face + wheelSpin(t) + WHEEL_EDGE, 2 * PI);
                assert(t >= m->contact && t <= m->through && fabsf(diff) < .47f);
                hit = t;
            }
            if (t <= WHEEL_LAND)
                assert(u.attack == m->duration - t && !u.shield && !u.y);
        }
        assert(hit && !u.attack && u.shield && u.p.blades == 17);
        assert(u.enemy[BRASS_KEEPER].hp == 145 - damage(&u, SWORD) - m->bonus);
        assert(u.energy > 90);
    }
    // A projectile on the opposite bearing enters safely until the
    // edge actually reaches it. Check every active and inactive tick.
    for (int t = 1; t <= m->duration; t++) {
        u = settled(SWORD);
        u.p.blades = 16;
        step(&u, spin);
        advance(&u, t - 1);
        float a = wheelSpin(t) + WHEEL_EDGE;
        for (int k = 0; k < 2; ++k) {
            int s = k ? -1 : 1;
            u.fight.shots[k] = (Missile){.owner = BRASS_KEEPER,
                                         .x = u.p.x + s * sinf(a) * 1.83f,
                                         .z = u.p.z + s * cosf(a) * 1.83f,
                                         .dx = -s * sinf(a),
                                         .dz = -s * cosf(a),
                                         .left = 11};
        }
        step(&u, (Cmd){0});
        assert((u.fight.shots[0].left <= 0) == (t >= m->contact && t <= m->through));
        assert(u.fight.shots[1].left > 0);
    }
    u = (Game){0};
    resume(
        &u,
        (Save){.area = FIELD, .hp = 100, .z = -26, .weapon = SWORD, .flags = ARMED, .blades = 15});
    // Put three different creatures at three compass points, including
    // one behind. A whole revolution must pay damage only once per foe.
    int foes[] = {ROAD_HOUND, CACHE_STONE, WOOD_MOTH};
    unsigned mask = 0;
    for (int i = 0; i < COUNT(foes); ++i) {
        float a = (2 * PI / 3) * i;
        u.enemy[foes[i]] =
            (Enemy){.x = 1.75f * sinf(a), .z = -26 + 1.75f * cosf(a), .hp = 100, .stun = 80};
        mask |= 1u << foes[i];
    }
    step(&u, spin);
    advance(&u, m->duration);
    assert(u.fight.action.struck == mask && u.p.blades == 21);
    for (int i = 0; i < COUNT(foes); ++i)
        assert(u.enemy[foes[i]].hp == 100 - 23 - m->bonus);
    puts("PASS 180 Sunwheel bearings, 44 spark timings, cover, stamina, guard and counter");
}

static void swordCheck(void) {
    Game r = settled(SWORD);
    Enemy *e = r.enemy + BRASS_KEEPER;
    // A very short press. Contact is in the middle of the crosscut.
    step(&r, (Cmd){.hit = X});
    assert(r.attack == forms[SWEEP_OUT].duration && r.fight.action.form == SWEEP_OUT);
    advance(&r, 7);
    assert(e->hp == 145);
    advance(&r, 1);
    assert(e->hp == 126 && r.p.blades == 2);
    advance(&r, 11);
    step(&r, (Cmd){.hit = X});
    assert(r.fight.action.buffer);
    advance(&r, 6);
    assert(r.attack && r.fight.action.form == SWEEP_BACK);
    advance(&r, 12);
    assert(e->hp == 104 && r.p.blades == 4);
    step(&r, (Cmd){.hit = X});
    advance(&r, 9);
    assert(r.attack == forms[SUNFALL].duration && r.fight.action.form == SUNFALL);
    advance(&r, 60);
    assert(!r.attack && e->hp == 73 && r.p.blades == 6);
    step(&r, (Cmd){.hit = X});
    assert(r.fight.action.form == SWEEP_OUT);

    // Hold through the entire set and idle through the timeout.
    r = settled(SWORD);
    for (int i = 0; i < 79; ++i)
        step(&r, (Cmd){.held = X});
    assert(r.p.blades == 6 && e->hp == 73);
    advance(&r, 35);
    step(&r, (Cmd){.hit = X});
    advance(&r, 58);
    assert(e->hp == 52 && !r.fight.action.window);

    r = settled(SWORD);
    e->x = .217f;
    e->z = 4.265f;
    step(&r, (Cmd){.hit = X});
    advance(&r, 9);
    assert(e->hp == 145);
    advance(&r, 2);
    assert(e->hp == 126);
    r = settled(SWORD);
    e->z = 1.6f;
    step(&r, (Cmd){.hit = X});
    advance(&r, 20);
    assert(e->hp == 145);
    r = settled(SWORD);
    step(&r, (Cmd){.hit = X});
    advance(&r, 7);
    step(&r, (Cmd){.hit = B, .x = -1});
    assert(r.gait.queueDodge && !r.dodge);
    advance(&r, 4);
    assert(r.dodge && !r.attack && r.energy <= 76 && r.dashX < -.99f);

    r = settled(BOW);
    e->wait = 0;
    e->wind = 1;
    e->aim = PI;
    step(&r, (Cmd){.hit = L, .held = L});
    assert(r.fight.action.counter);
    step(&r, (Cmd){.hit = X, .held = L | X});
    assert(!r.shield && r.attackId == SWORD && r.fight.action.form == RIPOSTE);
    advance(&r, 15);
    assert(e->hp == 109 && !r.fight.action.counter && r.p.weapon == BOW);
}

static void firingCheck(int id) {
    Game r = settled(id);
    r.enemy[BRASS_KEEPER].z = 11;
    step(&r, (Cmd){.hit = X});
    int wind = forms[r.fight.action.form].contact;
    advance(&r, wind - 1);
    Missile *b = r.fight.shots;
    assert(b->left == 0);
    step(&r, (Cmd){0});
    const Weapon *w = weapon(id);
    assert(b->left > 0 && fabsf(b->z - r.p.z - w->release) < .0001f && !b->launch);
    assert(fabsf(b->left + w->release - w->reach) < .0001f);
    advance(&r, 30);
    assert(b->left <= 0 && r.enemy[BRASS_KEEPER].hp == 145 - w->damage);
    for (int k = 1; k < PROJECTILES; k++)
        assert(!r.fight.shots[k].left);
    r = settled(id);
    r.enemy[BRASS_KEEPER].x = r.p.x = 6;
    r.p.z = 3.9f;
    assert(!solid(VAULT, 6, 3.9f, .32));
    step(&r, (Cmd){.hit = X});
    advance(&r, 35);
    assert(!b->left && r.enemy[BRASS_KEEPER].hp == 145);
}

static void exchanges(void) {
    for (int id = 0; id < COUNT(gear); id++) {
        int start = gear[id].id;
        for (int gap = 0; gap < 13; gap++) {
            // Change tool, then ask for a primary or quick action at every
            // point during the exchange. Contact must never wait for art.
            for (int k = 0; k < 3; k++) {
                Game r = settled(start);
                r.p.maul = 1;
                step(&r, (Cmd){.hit = RIGHT});
                int target = gear[(id + 1) % COUNT(gear)].id;
                assert(r.p.weapon == target);
                advance(&r, gap);
                if (gap >= 11)
                    assert(r.fight.hand.id == target && r.fight.hand.length == UNFOLDED);
                int button = k == 1 ? SHOT : k == 2 ? R : X;
                int use = k == 1 ? BOW : k == 2 ? STAFF : target;
                step(&r, (Cmd){.hit = button, .held = button});
                const Technique *move = forms + r.fight.action.form;
                assert(r.attackId == use && r.attack == move->duration);
                for (int t = 1; t < move->duration; t++) {
                    step(&r, (Cmd){.held = button});
                    move = forms + r.fight.action.form;
                    const Handling h = r.fight.hand;
                    assert(h.length >= 0 && h.length <= UNFOLDED);
                    if (t >= move->contact - 2 || (use == BOW && t >= 6))
                        assert(h.id == use && h.length == UNFOLDED);
                }
                int n = 0;
                while (r.cool) {
                    assert(++n <= 16);
                    step(&r, (Cmd){.held = button});
                    assert(r.fight.hand.id == use && r.fight.hand.length == UNFOLDED);
                    if (r.attack > 1)
                        break;
                }
                assert(r.attack == forms[r.fight.action.form].duration && r.p.weapon == target);
                advance(&r, forms[GREAT_TOLL].duration + 13);
                assert(r.fight.hand.id == target && r.fight.hand.length == UNFOLDED);
            }
        }
    }
    Game r = settled(SWORD);
    step(&r, (Cmd){.hit = RIGHT});
    for (int i = 0; i < 20; i++)
        step(&r, (Cmd){.hit = i % 2 ? RIGHT : LEFT});
    advance(&r, 12);
    assert(r.p.weapon == BOW && r.fight.hand.id == BOW && r.fight.hand.length == UNFOLDED);
    r = settled(SWORD);
    step(&r, (Cmd){.hit = X});
    advance(&r, forms[SWEEP_OUT].through);
    step(&r, (Cmd){.hit = L, .held = L});
    assert(r.shield && r.fight.parry && r.fight.hand.recovery > 0 && !r.attack);
    advance(&r, FOLLOW_THROUGH);
    assert(!r.fight.hand.recovery);
    puts("PASS 156 weapon exchanges, rapid reversals, held quick actions and guard recovery");
}

static void maulChecks(void) {
    for (int release = 1; release <= 35; ++release) {
        Game r = settled(MAUL);
        bool heavy = release > RAISE_MAUL;
        bool clear = release >= NOTE_OPEN && release <= NOTE_CLOSE;
        int form = heavy ? GREAT_TOLL : SWING_BELL;
        int power = damage(&r, MAUL) + forms[form].bonus + (clear ? NOTE_BONUS : 0);
        step(&r, (Cmd){.hit = X, .held = X});
        for (int age = 1; age <= forms[form].duration; age++) {
            step(&r, (Cmd){.held = age < release ? X : 0});
            if (age >= RAISE_MAUL)
                assert(r.fight.action.form == form);
            if (age < forms[form].contact)
                assert(r.enemy[BRASS_KEEPER].hp == 145);
        }
        assert(r.fight.action.clearNote == clear);
        assert(r.enemy[BRASS_KEEPER].hp == 145 - power && r.p.crafting == 2);
        assert(heavy ? r.energy < 100 && r.energy > 100 - TOLL_COST : r.energy == 100);
    }
    Game wall = settled(MAUL);
    wall.p.x = wall.enemy[BRASS_KEEPER].x = 6;
    wall.p.z = 3.9f;
    wall.enemy[BRASS_KEEPER].z = 6.11f;
    for (int t = 0; t < 66; t++)
        step(&wall, (Cmd){.held = X});
    assert(wall.enemy[BRASS_KEEPER].hp == 145 && wall.fight.action.bell.z < 4.41f);
    Game low = settled(MAUL);
    low.energy = 3;
    for (int t = 0; t < 22; t++)
        step(&low, (Cmd){.held = X});
    assert(low.fight.action.form == SWING_BELL && low.energy > 3);
    for (int t = 1; t <= NOTE_CLOSE; t++) {
        for (int escape = 0; escape < 2; escape++) {
            Game r = settled(MAUL);
            for (int j = 0; j < t; j++)
                step(&r, (Cmd){.held = X});
            int out = escape ? B : L;
            step(&r, (Cmd){.hit = out, .held = out});
            assert(!r.attack && (escape ? r.dodge : r.shield));
            advance(&r, 64);
            assert(r.enemy[BRASS_KEEPER].hp == 145 && !r.fight.action.struck);
        }
    }
    puts("PASS maul release at 35 timings, 56 cancels, low stamina and pillar cover");
}
static void stillCheck(void) {
    Game r = settled(MAUL);
    Enemy *e = r.enemy + BRASS_KEEPER;
    e->wind = e->wave = 8;
    strike(&r, BRASS_KEEPER, MAUL, 146);
    assert(!hostile(&r, BRASS_KEEPER) && !e->wind && !e->wave && e->fading == STILL_TICKS);
    assert(e->recoil.z > 0 && e->recoil.z <= .24f);
    assert(frameOpponent(&r) == BRASS_KEEPER && assistedTarget(&r, MAUL) < 0);
    Game restored = r;
    resume(&restored, r.p);
    assert(!hostile(&restored, BRASS_KEEPER) && frameOpponent(&restored) < 0 &&
           restored.p.gold == 18 && !restored.enemy[BRASS_KEEPER].fading);
    assert((r.p.flags & BOSS) && r.p.gold == 18 && r.p.xp == 60 && r.save);
    for (int i = 1; i <= STILL_TICKS; i++) {
        strike(&r, BRASS_KEEPER, MAUL, 146);
        advance(&r, 1);
        assert(!hostile(&r, BRASS_KEEPER) && e->fading == STILL_TICKS - i);
        assert(r.p.hp == 100 && r.p.gold == 18 && r.p.xp == 60);
    }
    resume(&r, r.p);
    assert(!hostile(&r, BRASS_KEEPER) && !e->fading);
    puts("PASS stilled guardian has no attack, collision or second payout");
}

static void kestrelChecks(void) {
    Cmd dive = {.held = X, .hit = X};
    const Technique *k = forms + KESTREL;
    for (int i = 0; i < 72; i++) {
        Game u = settled(SWORD);
        u.p.x = 0;
        u.p.z = 4.5f;
        u.p.yaw = u.face = i * PI / 36 - PI;
        float a = u.face;
        Enemy *target = u.enemy + BRASS_KEEPER;
        *target =
            (Enemy){.hp = 120, .x = 3.38f * sinf(a), .z = 4.5f + 3.38f * cosf(a), .wait = 400};
        u.y = .67f + 5.43f * i / 71.f;
        u.vy = i % 2 ? -4.f : 0;
        step(&u, dive);
        int bonus = !(i % 2);
        assert(u.attack == k->duration && u.fight.action.form == KESTREL &&
               u.fight.action.dive.crest == bonus && u.energy == 100 - DIVE_COST);
        int power = damage(&u, SWORD) + k->bonus + bonus * CREST_BONUS;
        for (int j = 1; j <= k->duration; j++) {
            step(
                &u,
                (Cmd){.hit = j == 7 ? Y : 0, .held = Y, .turn = 1, .x = j < DIVE_RECOVER ? -1 : 0});
            assert((j < DIVE_LAND) == (u.y > 0));
            if (j < DIVE_LAND)
                assert(target->hp == 120 && !u.fight.action.struck);
            float gap = 3.38f - species[WARDEN].radius - 1.34f;
            if (j <= DIVE_RECOVER)
                assert(fabsf(dist(u.p.x, u.p.z - 4.5f) - fminf(gap, diveReach(j))) < .002f &&
                       fabsf(remainderf(u.face - a, 2 * PI)) < .001f);
        }
        assert(target->hp == 120 - power && u.fight.action.struck == (1u << BRASS_KEEPER));
    }
    Game u = settled(SWORD);
    u.p.x = u.enemy[BRASS_KEEPER].x = 6;
    u.p.z = 3.9f;
    u.enemy[BRASS_KEEPER].z = 6.11f;
    u.y = 1.02f;
    step(&u, dive);
    advance(&u, 44);
    assert(!u.fight.action.struck && u.enemy[BRASS_KEEPER].hp == 145 && valid(&u.p));
    u = settled(SWORD);
    u.energy = 11;
    u.y = 1;
    step(&u, dive);
    assert(u.fight.action.form == SWEEP_OUT && u.energy > 10);
    for (int high = 0; high <= 1; high++) {
        u = settled(SWORD);
        u.y = high ? 3.34f : 0;
        fire(&u, BRASS_KEEPER, 0, u.p.x, u.p.z + .53f, PI, 6, 14);
        step(&u, (Cmd){0});
        assert((u.p.hp == 100) == high);
        u = settled(SWORD);
        u.p.area = FIELD;
        u.p.x = 4;
        u.p.z = 44.61f;
        u.enemy[ROAD_HOUND] = (Enemy){.hp = 60, .x = 4, .z = 46, .aim = PI, .wind = 1};
        u.y = high ? 2 : 0;
        step(&u, (Cmd){0});
        assert(u.enemy[ROAD_HOUND].attacks == 1 && (u.p.hp == 100) == high);
    }
    u = settled(SWORD);
    u.p.area = FIELD;
    u.p.x = 0;
    u.p.z = 15;
    Enemy *wolf = u.enemy + ROAD_HOUND;
    *wolf = (Enemy){.x = 1.73f, .z = 15, .hp = 60, .stun = 24, .stagger = 10, .shove = {.688f, 0}};
    for (int t = 0; t < 10; t++)
        advanceEnemy(&u, ROAD_HOUND);
    assert(fabsf(wolf->x - 2.418f) < .001f && !wolf->stagger);
    *wolf =
        (Enemy){.x = -15, .z = 46.97f, .hp = 60, .stun = 24, .stagger = 10, .shove = {0, .688f}};
    for (int t = 0; t < 10; t++)
        advanceEnemy(&u, ROAD_HOUND);
    assert(wolf->z < 47.2f && !wolf->stagger);
    puts("PASS Kestrel from 72 heights and bearings, apex bonus, cover, bites and low projectiles");
}

void fencingChecks(void) {
    kestrelChecks();
    stillCheck();
    maulChecks();
    exchanges();
    sunwheelCheck();
    swordCheck();
    Game defense = settled(SWORD);
    for (int n = 1; n <= BRACE_TICKS; n++) {
        step(&defense, (Cmd){.held = L, .hit = n == 1 ? L : 0});
        assert(defense.shield && defense.fight.parry && defense.fight.brace == n);
    }
    for (int n = BRACE_TICKS - 1; n >= 0; n--) {
        step(&defense, (Cmd){0});
        assert(!defense.shield && !defense.fight.parry && defense.fight.brace == n);
    }
    firingCheck(BOW);
    firingCheck(STAFF);
    Game r = settled(SWORD);
    int hp = r.enemy[BRASS_KEEPER].hp;
    step(&r, (Cmd){.hit = SELECT});
    step(&r, (Cmd){.hit = RIGHT});
    step(&r, (Cmd){.hit = DOWN});
    step(&r, (Cmd){.hit = X});
    assert(r.page == MOVES && r.lesson.form == DRAW_BOW);
    step(&r, (Cmd){.hit = Y});
    assert(r.lesson.slow);
    for (int i = 0; i <= FORMS; ++i) {
        advance(&r, 234);
        step(&r, (Cmd){.hit = LEFT, .held = R});
    }
    assert(r.spin != 0 && r.lesson.form == DRAW_BOW && r.mana == 100 && r.energy == 100 &&
           r.enemy[BRASS_KEEPER].hp == hp && r.p.weapon == SWORD && !r.attack && !r.p.blades);
    step(&r, (Cmd){.hit = B});
    assert(!r.spin && r.row == 1 && r.page == BOOK);
    step(&r, (Cmd){.hit = A});
    step(&r, (Cmd){.hit = B});
    assert(r.p.weapon == BOW && r.page == PLAY);
    puts("PASS directional cut windows, buffered chain, riposte, release, close cover and move "
         "guide");
}
