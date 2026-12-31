#include "pilot.h"

static Game rangeLane(int trial) {
    Game air = {.opt = {.assist = 1, .mode = 1}};
    Save s = {.area = TRAINING,
              .flags = ARMED,
              .weapon = trial % 2 ? STAFF : SWORD,
              .hp = 100,
              .z = -7.5f,
              .archery = trial};
    resume(&air, s);
    air.enemy[CAPTAIN].hp = 0;
    for (int i = 0; i < 3; i++)
        air.enemy[BOLT + i] = (Enemy){.hp = 100, .z = -3 + i * 4, .stun = 2400};
    return air;
}
static int hold(Game *r, int ticks) {
    for (int i = 0; i < ticks; ++i) {
        step(r, (Cmd){.held = L | SHOT, .hit = i ? 0 : L | SHOT});
        assert(drawing(r) && !r->shield && !r->fight.shots[0].left);
    }
    return r->fight.action.tension;
}
static void run(Game *r, int n) {
    for (int i = 0; i < n; i++)
        step(r, (Cmd){0});
}
static void signalChecks(void) {
    // Enter the areas in both directions, starting at any one. Exercise
    // manual and assisted aim with the other two weapons still equipped.
    for (int start = 0; start < SIGNALS; start++)
        for (int dir = 1; dir <= 2; dir++) {
            Game r = {.opt = {.assist = dir == 2, .guide = 1}};
            Save p = {.flags = ARMED,
                      .weapon = dir == 1 ? STAFF : SWORD,
                      .hp = 100,
                      .tracked = Q_SIGNALS};
            for (int i = 0; i < SIGNALS; i++) {
                const Signal *s = signals + (start + i * dir) % SIGNALS;
                assert(!solid(s->area, s->disk.x, s->disk.z, 1.81f));
                for (int j = 0; j < 16; j++) {
                    float a = j * PI / 8;
                    float x = s->disk.x + DISK_RADIUS * sinf(a),
                          z = s->disk.z + DISK_RADIUS * cosf(a);
                    assert(missileLine(s->area, x, z, s->vane.x, s->vane.z));
                    assert(dist(s->vane.x - x, s->vane.z - z) < 24);
                }
                p.area = s->area;
                p.x = s->disk.x;
                p.z = s->disk.z;
                p.yaw = atan2f(s->vane.x - p.x, s->vane.z - p.z) + (dir == 2 ? .21f : 0);
                resume(&r, p);
                assert(valid(&p) && onDisk(&p) == s && goal(&r)->site == SIGNAL_TARGET);
                assert(signalAim(&r) == (dir == 2 ? s : NULL));
                assert(!completed(&p, Q_SIGNALS));
                hold(&r, 46);
                run(&r, 64);
                assert(r.p.signals == (p.signals | s->bit) && r.p.archery == p.archery + 5);
                assert(r.p.weapon == p.weapon && valid(&r.p));
                assert(r.fight.newBow == (i == SIGNALS - 1));
                p = r.p;
            }
            assert(completed(&p, Q_SIGNALS) && p.signals == KINGFISHER && p.archery == 15);
            assert(!strcmp(gearName(&p, BOW), "Kingfisher"));
            p.flags = 0;
            p.weapon = 0;
            assert(!valid(&p));
        }
    puts("PASS all six road signal orders, 48 clear sightlines, assisted and manual aim");
}
// A light bow is shorter than two of the old lanes from their back edges.
// Release from around the entire sun, with and without turning assistance.
// Repeating the shot is practice. Neither skill nor XP may be farmed.
static void sunShots(void) {
    for (int i = 0; i < SIGNALS; i++) {
        const Signal *s = signals + i;
        for (int j = 0; j < 16; j++) {
            float a = j * PI / 8;
            for (int limb = 0; limb < LIMBS; limb++)
                for (int assist = 0; assist <= 1; assist++) {
                    Game r = {.opt = {.assist = assist}};
                    Save p = {.area = s->area, .flags = ARMED, .weapon = SWORD, .hp = 100,
                              .hammer = PAID_LIMBS | limb,
                              .x = s->disk.x + .99f * DISK_RADIUS * sinf(a),
                              .z = s->disk.z + .99f * DISK_RADIUS * cosf(a)};
                    p.yaw = atan2f(s->vane.x - p.x, s->vane.z - p.z) + assist * .21f;
                    resume(&r, p);
                    assert(onDisk(&r.p) == s && valid(&r.p));
                    for (int repeat = 0; repeat <= 1; repeat++) {
                        assert(hold(&r, 1 + NOCKED + pullTime(limb)) == STRING_POWER);
                        float d = dist(s->vane.x - r.p.x, s->vane.z - r.p.z);
                        assert(arrowReach(&r) + .001f >= d);
                        if (limb == WILLOW_BOW)
                            assert(fabsf(arrowReach(&r) - fmaxf(20, d)) < .001f);
                        run(&r, 68);
                        assert(r.fight.ring && r.p.signals == s->bit && valid(&r.p));
                        assert(r.p.archery == 5 && r.p.xp == 10);
                    }
                }
        }
        for (int j = 0; j < 3; j++) {
            Game r = {0};
            float a = atan2f(s->vane.x - s->disk.x, s->vane.z - s->disk.z);
            float back = DISK_RADIUS * (j == 0 ? 1.04f : .99f);
            Save p = {.area = s->area, .flags = ARMED, .weapon = SWORD, .hp = 100,
                      .hammer = PAID_LIMBS | WILLOW_BOW, .yaw = a + (j == 1 ? .15f : 0),
                      .x = s->disk.x - back * sinf(a), .z = s->disk.z - back * cosf(a)};
            resume(&r, p);
            assert((onDisk(&r.p) != NULL) == (j != 0));
            hold(&r, j == 2 ? NOCKED + pullTime(WILLOW_BOW) : 46);
            assert(arrowReach(&r) <= 20);
            run(&r, 68);
            assert(!r.fight.ring && !r.p.signals && !r.p.archery && !r.p.xp);
        }
    }
    puts("PASS all 288 sun shots twice, outside, off line and short draws");
}
// Over open country, on whatever slope there is. One wolf, one arrow, and a
// clear line from the bow to its chest. Nobody should have to guess the hill.
static void slopeShots(void) {
    static Game r;
    int tried = 0, steep = 0, high = 0;
    for (int i = 0; i < 4000; i++) {
        float a = i * 2.39996f, far = 59 + 4.7f * (i % 37), x = far * sinf(a), z = 24 + far * cosf(a);
        float turn = i * 1.7f, away = 5 + i % 9;
        Point from = {x, z}, to = {x + away * sinf(turn), z + away * cosf(turn)};
        if (!inCountry(x, z, 2) || !inCountry(to.x, to.z, 2) || dist(to.x, to.z - 24) < 60 || !clear(FIELD, x, z, to.x, to.z) ||
            !missileLine(FIELD, x, z, to.x, to.z) ||
            !sweptShot(FIELD, from, surface(FIELD, x, z) + 1.23f, to, surface(FIELD, to.x, to.z) + 1.23f))
            continue;
        for (int draw = 0; draw < 2; draw++) {
            memset(&r, 0, sizeof r);
            r.opt.assist = 1;
            resume(&r, (Save){.area = FIELD, .flags = ARMED, .weapon = BOW, .hp = 100, .x = x, .z = z, .yaw = turn});
            for (int k = 0; k < COUNT(r.enemy); k++)
                r.enemy[k].hp = 0;
            r.p.jobs[HUNT] = OAT_WOLVES;
            Enemy *e = r.enemy + ASH_WOLVES;
            *e = (Enemy){.x = to.x, .z = to.z, .hp = 46, .stun = 200};
            if (!hostile(&r, ASH_WOLVES))
                break;
            r.fight.action.form = draw ? SUNSTRING : DRAW_BOW;
            fire(&r, -1, BOW, x, z, turn, 16, 14);
            const Missile *b = r.fight.shots;
            if (!b->freeFlight)
                break;
            float rise = surface(FIELD, to.x, to.z) - surface(FIELD, x, z);
            if (fabsf(rise) > .85f * away) // A cliff. No arrow tilts that far
                break;
            float old = clamp((surface(FIELD, x + 16 * sinf(turn), z + 16 * cosf(turn)) - surface(FIELD, x, z)) / 16, -.91f, .91f);
            if (!draw && old * away - rise > .754f)
                high++;
            float over = b->rise + b->gradient * away - rise; // Above its chest when it gets there
            assert(fabsf(over) < .3f);
            tried++;
            steep += fabsf(rise) > away * .2f;
        }
    }
    assert(tried > 200 && steep > 20 && high > 0);
    printf("PASS %d shots over open country, %d of them steep. The old slope would have flown over %d\n", tried, steep, high);
}
// The same wolf at home, on the side of its hill, from all the way round.
static void hillWolf(void) {
    static Game r;
    int hit = 0;
    for (int i = 0; i < 360; i++) {
        float a = i * PI / 36, away = 5 + i % 9;
        Point to = {48, -32}, from = {to.x + away * sinf(a), to.z + away * cosf(a)};
        if (dist(from.x, from.z - 24) < 60 || !clear(FIELD, from.x, from.z, to.x, to.z) || !missileLine(FIELD, from.x, from.z, to.x, to.z) ||
            !sweptShot(FIELD, from, surface(FIELD, from.x, from.z) + 1.23f, to, surface(FIELD, to.x, to.z) + 1.23f))
            continue;
        memset(&r, 0, sizeof r);
        r.opt.assist = 1;
        resume(&r, (Save){.area = FIELD, .flags = ARMED, .weapon = BOW, .hp = 100, .x = from.x, .z = from.z, .yaw = a + PI});
        r.p.jobs[HUNT] = OAT_WOLVES;
        r.page = PLAY;
        Enemy *e = r.enemy + ASH_WOLVES;
        *e = (Enemy){.x = to.x, .z = to.z, .hp = 46, .stun = 200};
        assert(hostile(&r, ASH_WOLVES));
        step(&r, (Cmd){.held = SHOT, .hit = SHOT});
        for (int k = 0; k < 90 && e->hp == 46; k++)
            step(&r, (Cmd){0});
        assert(e->hp < 46);
        hit++;
    }
    assert(hit > 60);
    printf("PASS one wolf on a hill, hit by %d quick shots out of %d\n", hit, hit);
}
static Game magicLane(void) {
    Game q = rangeLane(15);
    q.p.magic = 15;
    return q;
}
static void threadChecks(void) {
    Cmd cast = {.held = L | X, .hit = X};
    Game q = magicLane();
    int ids[LINKS];
    q.shield = 1;
    assert(previewWeave(&q, ids) == 3 && ids[0] == BOLT && ids[1] == PEAL && ids[2] == CHIME_KITE);
    q.p.magic = 14;
    assert(previewWeave(&q, ids) == 0);
    step(&q, cast);
    assert(!q.attack && q.mana == 100 && q.notice);
    q.p.magic = 15;
    q.mana = 33;
    step(&q, cast);
    assert(!q.attack && q.mana < 34);
    q = magicLane();
    q.fight.action.counter = 10;
    step(&q, cast);
    assert(q.attack && q.attackId == SWORD && q.fight.action.form == RIPOSTE && q.mana == 100);
    for (int rankUp = 0; rankUp < 2; rankUp++)
        for (int aim = 0; aim < 2; aim++)
            for (int motion = 0; motion < 3; motion++) {
                q = magicLane();
                if (rankUp) {
                    q.p.magic = 34;
                    q.p.upgrades = 2;
                }
                q.opt.assist = aim;
                int power = damage(&q, STAFF) + forms[STARWEAVE].bonus;
                step(&q, cast);
                assert(q.attack && q.fight.action.form == STARWEAVE &&
                       q.mana == 100 - spellCost(&q.p) - WEAVE_EXTRA);
                for (int t = 1; t <= 66; t++) {
                    step(&q, (Cmd){.held = motion == 1 ? L : 0,
                                   .z = motion == 2 ? 1 : 0,
                                   .hit = t == WEAVE_CAST ? Y : 0});
                    assert(!q.y && !q.fight.shots[0].left);
                    for (int i = 0; i < LINKS; i++) {
                        int when = WEAVE_CAST + i * LINK_BEATS;
                        int amount = (power * (100 - 15 * i) + 50) / 100;
                        assert(q.enemy[BOLT + i].hp == 100 - (t >= when ? amount : 0));
                        if (t == when)
                            assert(q.fight.lastTarget == BOLT + i &&
                                   q.fight.lastForm == STARWEAVE && (int)q.sound == THREAD_ONE + i);
                    }
                }
                assert(q.fight.action.stars.count == 3 && q.p.magic == (rankUp ? 40 : 21));
            }
    q = magicLane();
    q.opt.assist = 0;
    q.p.yaw = q.face = .42f;
    step(&q, cast);
    run(&q, 43);
    assert(!q.fight.action.struck && q.fight.action.stars.count == 1 && q.p.magic == 15);
    q = magicLane();
    q.p.x = -4.4f;
    q.p.z = .54f;
    q.p.yaw = q.face = PI;
    q.enemy[BOLT].x = q.enemy[PEAL].x = -4.4f;
    q.enemy[PEAL].z = -8.12f;
    q.enemy[CHIME_KITE].hp = 0;
    step(&q, cast);
    run(&q, 38);
    assert(q.fight.action.stars.count == 1 && q.enemy[BOLT].hp < 100 && q.enemy[PEAL].hp == 100);
    q = magicLane();
    q.enemy[BOLT].hp = 1;
    step(&q, cast);
    run(&q, WEAVE_CAST);
    assert(q.enemy[BOLT].hp <= 0 && q.fight.action.stars.count == 1);
    q.enemy[PEAL].x = 7.87f;
    run(&q, 2 * LINK_BEATS);
    assert(q.enemy[PEAL].hp == 100 && q.enemy[CHIME_KITE].hp < 100);
    assert(q.fight.action.stars.count == 2 && q.fight.action.stars.end[0].z == -3);
    puts("PASS Starweave timings, rank gate, power snapshot, guard, counter, missed link, moving "
         "foe and cover");
}
// Keep the original ash bow's full timing check independent of the two
// new pulls. Scale the pose, range and release together at every tick.
static void limbsAndLight(void) {
    static const int pulls[] = {21, 14, 30}, lengths[] = {24, 20, 29};
    for (int limb = 0; limb < LIMBS; limb++) {
        int full = 1 + NOCKED + pulls[limb];
        assert(pulls[limb] == pullTime(limb));
        for (int ticks = NOCKED; ticks <= full + 3; ++ticks) {
            Game r = rangeLane(15);
            r.p.hammer = PAID_LIMBS | limb;
            assert(valid(&r.p));
            int frames = clamp(ticks - 1 - NOCKED, 0, pulls[limb]);
            int tension = frames * STRING_POWER / pulls[limb];
            assert(hold(&r, ticks) == tension);
            float length = 16 + (lengths[limb] - 16) * tension / (float)STRING_POWER;
            assert(fabsf(arrowReach(&r) - length) < .001f);
            run(&r, NOCKED + 2 > ticks ? NOCKED + 2 - ticks : 1);
            const Missile *arrow = &r.fight.shots[0];
            assert(arrow->left > 0 && !arrow->firefly);
            assert(arrow->charged == (ticks >= full) && arrow->pierce == arrow->charged);
            assert(fabsf(arrow->left + weapon(BOW)->release - length) < .001f);
            run(&r, 75);
            assert(!r.attack && !r.cool && r.p.archery == (ticks >= full ? 19 : 17));
        }
        for (int test = 0; test < 5; test++) {
            Game r = rangeLane(15);
            r.p.ember = EMBER_BITS & ~SEAM_TODAY;
            r.p.deep = ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW;
            r.p.lake = SAW_OSIER;
            r.p.school = ENTERED_GLASS | MET_CRESS | PAN_LESSON;
            r.p.hammer = PAID_LIMBS | limb | ARROW_GLASS | ARROW_LIGHT;
            assert(valid(&r.p) && fireflyBow(&r.p));
            // Bolt is too near. A later hit on Peal may not light up.
            if (test != 1)
                r.enemy[BOLT].hp = 0;
            if (test == 2)
                r.magic.shaftDelay = 160;
            if (test == 3)
                r.p.hammer &= ~ARROW_LIGHT;
            hold(&r, full - (test == 4));
            run(&r, 1);
            assert(r.fight.shots[0].firefly == (test < 2));
            run(&r, 40);
            assert(r.enemy[PEAL].hp < 100);
            assert((r.magic.shaft > 0) == (test == 0));
            if (test == 0) {
                assert(r.magic.shaftDelay - r.magic.shaft == SHAFT_DELAY - SHAFT_TIME);
                assert(r.magic.sz == 1 && r.magic.sx == 0);
                int remaining = r.magic.shaftDelay;
                step(&r, (Cmd){.hit = START});
                assert(r.page == PAUSE);
                int frozen = r.magic.shaftDelay;
                run(&r, 24);
                assert(r.magic.shaftDelay == frozen && frozen >= remaining - 1);
                step(&r, (Cmd){.hit = B});
                run(&r, frozen + 2);
                assert(!r.magic.shaftDelay && !r.magic.shaft);
            } else if (test == 2) {
                assert(r.magic.shaftDelay > 0 && r.magic.shaftDelay < 160);
            } else {
                assert(!r.magic.shaftDelay);
            }
        }
    }
    // Only an ordinary attacker winding up within sight of the flash
    // should stagger. A distant or idle bystander keeps its own clock.
    for (int test = 0; test < 8; test++) {
        Game r = {.p = {.hp = 100, .z = 40, .x = 4, .flags = ARMED, .weapon = SWORD}};
        Enemy *e = r.enemy + ROAD_HOUND, *other = r.enemy + CACHE_STONE;
        *e = (Enemy){.x = 4, .z = 46, .hp = 36, .wind = 24};
        *other = (Enemy){.x = test == 1 ? 7.01f : 5, .z = 46, .hp = 24, .drive = test == 2 ? 0 : 6};
        assert(canChill(&r, ROAD_HOUND) && canChill(&r, CACHE_STONE));
        Missile m = {.weapon = BOW, .owner = test == 3 ? 0 : -1, .charged = test != 4,
                     .reflected = test == 5, .passed = test == 6, .origin = {4, 40}, .firefly = true};
        r.parade.active = test == 7;
        nimbleShot(&r, &m, ROAD_HOUND);
        assert(!m.firefly && e->hp == 36 && other->hp == 24);
        assert((r.magic.shaft == SHAFT_TIME) == (test < 3));
        assert((e->stun == 47 && !e->wind && e->state == RECOVER) == (test < 3));
        assert((other->stun == 47 && !other->drive) == (test == 0));
        e->wind = 24;
        nimbleShot(&r, &m, ROAD_HOUND);
        assert(e->wind == 24);
    }
    puts("PASS three bow pulls, release and reach at every tick, first contact, light, pause and cooldown");
}

void stringChecks(void) {
    limbsAndLight();
    threadChecks();
    signalChecks();
    sunShots();
    slopeShots();
    hillWolf();
    for (int ticks = 1; ticks <= 89; ++ticks) {
        Game r = rangeLane(0);
        int tension = hold(&r, ticks);
        assert(tension == (int)clamp(ticks - 1 - NOCKED, 0, STRING_POWER));
        int expected = 14 + forms[SUNSTRING].bonus * tension / STRING_POWER;
        int old = r.p.weapon;
        run(&r, 90);
        assert(r.p.weapon == old && r.p.archery == 2 && r.enemy[BOLT].hp == 100 - expected);
        assert(r.enemy[PEAL].hp == 100 && !r.attack && !r.fight.shots[0].left && !r.cool);
        for (int cancel = 0; cancel < 3; ++cancel) {
            Game q = rangeLane(0);
            int input = cancel == 0 ? B : cancel == 1 ? SELECT : START;
            hold(&q, ticks);
            step(&q, (Cmd){.held = input, .hit = input});
            assert(!q.attack);
            if (input == B)
                assert(q.dodge);
            else {
                assert(q.page == (input == SELECT ? BOOK : PAUSE));
                step(&q, (Cmd){.hit = B});
            }
            run(&q, 80);
            assert(!q.p.archery && !q.fight.shots[0].left && q.page == PLAY);
        }
    }
    Game q = rangeLane(15);
    assert(hold(&q, 1200) == STRING_POWER);
    step(&q, (Cmd){0});
    assert(q.fight.shots[0].pierce && q.fight.shots[0].charged &&
           fabsf(q.fight.shots[0].left + weapon(BOW)->release - 24) < .001f);
    run(&q, 70);
    assert(q.enemy[BOLT].hp == 52 && q.enemy[PEAL].hp == 52 && q.enemy[CHIME_KITE].hp == 100);
    assert(q.p.archery == 19 && q.fight.lastTarget == PEAL && q.fight.lastForm == SUNSTRING);
    q = rangeLane(15);
    q.enemy[BOLT].x = 1.64f;
    assert(bowTarget(&q) == PEAL);
    hold(&q, 38);
    run(&q, 70);
    assert(q.enemy[BOLT].hp == 100 && q.enemy[PEAL].hp == 52 && q.enemy[CHIME_KITE].hp == 52);
    q = rangeLane(13);
    hold(&q, 53);
    run(&q, 70);
    assert(rank(&q.p, ARCHERY) == 2 && q.enemy[PEAL].hp == 100);
    // The first enemy is between the player and the hourglass post.
    // A second one beyond it cannot be reached through solid scenery.
    q = rangeLane(15);
    q.p.x = -4.4f;
    q.p.z = .54f;
    q.p.yaw = q.face = PI;
    q.enemy[BOLT].x = q.enemy[PEAL].x = -4.4f;
    q.enemy[PEAL].z = -8.12f;
    q.enemy[CHIME_KITE].hp = 0;
    assert(!missileLine(TRAINING, -4.4f, .54f, -4.4f, -8));
    hold(&q, 43);
    run(&q, 65);
    assert(q.enemy[BOLT].hp == 52 && q.enemy[PEAL].hp == 100 && q.p.archery == 17);
    q = rangeLane(0);
    q.opt.assist = 0;
    q.p.yaw = q.face = .41f;
    hold(&q, 54);
    run(&q, 55);
    assert(q.enemy[BOLT].hp == 100 && !q.p.archery);
    puts("PASS 89 bow releases, 267 cancels, 20s hold, rank at release, aim, pierce and solid "
         "cover");
}
