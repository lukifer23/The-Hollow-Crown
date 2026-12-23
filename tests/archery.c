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
                                   q.fight.lastForm == STARWEAVE && q.sound == THREAD_ONE + i);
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
void stringChecks(void) {
    threadChecks();
    signalChecks();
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
