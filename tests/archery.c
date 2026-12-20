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
void stringChecks(void) {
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
    assert(q.enemy[BOLT].hp == 64 && q.enemy[PEAL].hp == 64 && q.enemy[CHIME_KITE].hp == 100);
    assert(q.p.archery == 19 && q.fight.lastTarget == PEAL && q.fight.lastForm == SUNSTRING);
    q = rangeLane(15);
    q.enemy[BOLT].x = 1.64f;
    assert(bowTarget(&q) == PEAL);
    hold(&q, 38);
    run(&q, 70);
    assert(q.enemy[BOLT].hp == 100 && q.enemy[PEAL].hp == 64 && q.enemy[CHIME_KITE].hp == 64);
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
    assert(q.enemy[BOLT].hp == 64 && q.enemy[PEAL].hp == 100 && q.p.archery == 17);
    q = rangeLane(0);
    q.opt.assist = 0;
    q.p.yaw = q.face = .41f;
    hold(&q, 54);
    run(&q, 55);
    assert(q.enemy[BOLT].hp == 100 && !q.p.archery);
    puts("PASS 89 bow releases, 267 cancels, 20s hold, rank at release, aim, pierce and solid "
         "cover");
}
