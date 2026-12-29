#include "conversations.h"
#include "pilot.h"
#include <string.h>

static const Save byTheLamp = {.hp = 100, .area = CRYPT, .z = -18, .knock = ENTERED_BOUGH, .hold = HOLD_BITS,
                           .march = MARCH_BITS, .marchSites = MARCH_SIGHTS, .choir = MET_WARDEN * 2 - 1,
                           .crypt = READ_WARNING | ENTERED_CRYPT, .flags = ARMED, .weapon = SWORD};

// What a careful player does. Wait for the shield to drop, guard late, hit often.
static Cmd duel(int n, bool patient) {
    const Enemy *e = g.enemy + n, *near = e;
    for (int k = CRYPT_FOES; k < ENCOUNTERS; k++)
        if (hostile(&g, k) && g.enemy[k].wind && (near == e ? !e->wind : g.enemy[k].wind < near->wind) &&
            dist(g.enemy[k].x - g.p.x, g.enemy[k].z - g.p.z) < 9)
            near = g.enemy + k;
    float x = e->x - g.p.x, z = e->z - g.p.z, d = dist(x, z);
    float a = atan2f(near->x - g.p.x, near->z - g.p.z), turn = clamp(remainderf(a - g.p.yaw, 2 * PI) * 3, -1, 1);
    Cmd c = {.turn = turn};
    Point to = {e->x, e->z};
    if (!walkableLine(CRYPT, (Point){g.p.x, g.p.z}, to, .32f))
        nextStep(CRYPT, (Point){g.p.x, g.p.z}, (Point){e->x, e->z}, .32f, &to);
    float dir = atan2f(to.x - g.p.x, to.z - g.p.z) - g.p.yaw, stop = shieldUp(&g, n) ? 2.3f : 1.7f;
    if (near->wind && near->wind < 9) {
        c.held = L;
        c.hit = near->wind == 8 ? L : 0;
        return c;
    }
    if (d < 3.1f && !shieldUp(&g, n) && !patient)
        c.held = X;
    if (d > stop)
        c.x = sinf(dir), c.z = cosf(dir);
    return c;
}
static void beat(int n, const char *warning, const char *won) {
    unsigned facts = g.p.crypt;
    if (g.enemy[n].hp <= 0) { // One wide swing can finish two of them.
        assert(!warning);
        assert(facts & (encounters[n].kind == WISP ? BEAT_WISP : BEAT_SENTINEL));
        return;
    }
    assert(hostile(&g, n));
    for (int i = 0; i < 9000 && g.enemy[n].hp > 0; i++) {
        Cmd c = duel(n, warning); // Watch it swing once before joining in.
        if (warning && g.enemy[n].wind == 20) {
            markHeld(warning, c);
            warning = NULL;
            continue;
        }
        cmd(c);
        assert(g.page == PLAY && g.p.area == CRYPT && g.p.z > CRYPT_LINE);
        assert(g.p.hp > 0);
    }
    assert(!warning && g.enemy[n].hp <= 0 && (g.p.crypt & facts) == facts);
    pauseSteps(12);
    if (won)
        mark(won);
}
static void readSite(int site, const char *word, const char *frame) {
    look(sites[site].x, sites[site].z, .1f);
    assert(nearest(&g) == site);
    press(A);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word));
    pauseSteps(40);
    if (frame)
        mark(frame);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static void along(const Point *p, int n) {
    for (int i = 0; i < n; i++)
        go(p[i].x, p[i].z);
}

void cryptWalk(void) {
    visitReader(SMITH, NULL);
    use(SMITH);
    if (g.page != PLAY)
        press(B);
    assert(g.p.weapon == SWORD);
    visitReader(SEDGE, NULL);
    static const Point steps[] = {{26, 17}, {34, 10}, {36, 0}, {30, -8}, {30.6f, -10.4f}};
    static const Point door[] = {{0, -7.8f}, {0, 3.2f}, {-11.2f, 3.2f}};
    along(steps, 5);
    use(CHOIR_STEPS);
    along(door, 3);
    look(-13.6f, 3.2f, .02f);
    mark("lowDoor");
    readSite(CRYPT_DOOR, "DANGER", "theWarning");
    assert(g.p.area == CHOIR && g.p.crypt == READ_WARNING);
    press(A);
    assert(g.p.area == CRYPT && (g.p.crypt & ENTERED_CRYPT));
    for (int n = CRYPT_FOES; n <= UNDERTOW; n++)
        assert(hostile(&g, n)); // Through the door, not only from a save.
    int xp = g.p.xp;
    pauseSteps(20);
    look(0, 0, .02f);
    mark("safeLamp");
    // Wait as long as you like. Nothing ever crosses the line.
    go(0, -14);
    for (int i = 0; i < 900; i++) {
        cmd((Cmd){0});
        assert(g.p.hp == 100);
        for (int n = CRYPT_FOES; n < ENCOUNTERS; n++)
            assert(!hostile(&g, n) || g.enemy[n].z > CRYPT_LINE);
    }
    assert(!g.enemy[CRYPT_FOES].wind);
    go(0, -11);
    beat(CRYPT_FOES, "sentinelSwing", "emptyAgain");
    go(-3.5f, -5.2f);
    go(-6.4f, -5.2f);
    beat(CRYPT_FOES + 3, NULL, NULL);
    go(-9.6f, -6.4f);
    readSite(OSIER_SHELF, "Seven pairs", "sevenPairs");
    go(-6.4f, -5.2f);
    go(-3, -5.2f);
    beat(CRYPT_FOES + 1, NULL, NULL);
    go(3, -.5f);
    go(7.2f, -.5f);
    beat(CRYPT_FOES + 4, NULL, NULL);
    beat(CRYPT_FOES + 2, NULL, NULL);
    go(12.4f, -7.4f);
    int gold = g.p.gold;
    readSite(EAST_CHEST, "cordial", "eastHoard");
    assert(g.p.gold == gold + 26);
    readSite(EAST_CHEST, "tin", NULL);
    assert(g.p.gold == gold + 26);
    resumeTrip();
    assert(g.p.area == CRYPT && (g.p.crypt & EAST_HOARD));
    // Everybody is back on their feet after a rest. That's their job.
    assert(hostile(&g, CRYPT_FOES + 2) || !hostile(&g, UNDERTOW_WISPS));
    if (hostile(&g, CRYPT_FOES + 2))
        beat(CRYPT_FOES + 2, NULL, NULL);
    if (hostile(&g, CRYPT_FOES + 4))
        beat(CRYPT_FOES + 4, NULL, NULL);
    go(9.25f, 3.6f);
    go(9.25f, 7.6f);
    mark("lastHall");
    beat(UNDERTOW, "anchorSwing", "stoodDown");
    assert(g.p.crypt & BEAT_UNDERTOW);
    go(0, 18.9f);
    readSite(CLASP_STAND, "Tide clasp", "tideClasp");
    assert((g.p.crypt & TIDE_CLASP) && guardCost(&g.p) <= 6);
    Save fitted = g.p;
    readSite(CLASP_STAND, "I am always here.", "alwaysHere");
    assert(g.p.crypt == fitted.crypt && g.p.xp == fitted.xp && g.p.gold == fitted.gold);
    fitted.crypt &= ~TIDE_CLASP;
    assert(guardCost(&g.p) == (guardCost(&fitted) + 1) / 2);
    go(-8.6f, 18.8f);
    readSite(TIDE_BOOK, "forty quiet winters", "tideBook");
    go(-9.4f, 9.2f);
    go(-13.6f, 9.1f);
    readSite(WEST_CHEST, "Not treasure", "notTreasure");
    beat(CRYPT_FOES + 5, "wispSpark", NULL);
    go(-14.2f, -17.6f);
    go(-13.4f, -18.25f);
    readSite(SIDE_BOLT, "Clunk", "sideDoor");
    go(-8, -18.25f);
    go(0, -18.25f);
    assert(g.p.x > -1); // The short way round is open now.
    press(SELECT);
    press(A);
    mark("cryptMap");
    press(A);
    if (g.page != PLAY)
        press(B);
    seek(CRYPT_OUT, NULL);
    use(CRYPT_OUT);
    assert(g.p.area == CHOIR && g.p.xp > xp + 60);
    go(-9, 3.2f);
    go(0, 3.2f);
    go(0, 10.6f);
    greetReader(RIVER_WARDEN, NULL);
    askReader("behind the little door", "littleDoor");
    askReader("Undertow has stood down", "thursdays");
    press(B);
    if (g.page == TALK)
        press(B);
    resumeTrip();
    assert(g.p.crypt == CRYPT_BITS && valid(&g.p) && completed(&g.p, Q_KEEPER));
    puts("PASS three sentinels, three wisps, Undertow, two chests, two old stories and a short way home");
}

static void records(void) {
    int good = 0;
    for (unsigned k = 0; k <= CRYPT_BITS; k++) {
        Save p = byTheLamp;
        p.area = OWLHOLD;
        p.z = -6;
        p.crypt = k;
        bool past = k & ~(unsigned)READ_WARNING, ok = !past || (k & READ_WARNING);
        ok &= !(k & ~(unsigned)(READ_WARNING | ENTERED_CRYPT)) || (k & ENTERED_CRYPT);
        ok &= !(k & BEAT_SENTINEL) || (k & SAW_SENTINEL);
        ok &= !(k & BEAT_WISP) || (k & SAW_WISP);
        ok &= !(k & BEAT_UNDERTOW) || (k & SAW_UNDERTOW);
        ok &= !(k & TIDE_CLASP) || (k & BEAT_UNDERTOW);
        assert(validCrypt(&p) == ok && valid(&p) == ok);
        if (!ok)
            continue;
        good++;
        Save disk;
        if (k % 7 == 3)
            assert(writeSave(2, &p) && load(2, &disk) == 1 && disk.crypt == k && valid(&disk));
        // The story never asks for any of it.
        Save calm = p;
        calm.crypt = 0;
        assert(choirChapter(&calm)->task.site == choirChapter(&p)->task.site &&
               samePages(finishedStories(&calm), finishedStories(&p)));
        p.area = CRYPT;
        p.z = -18;
        assert(valid(&p) == !!(k & ENTERED_CRYPT));
        p.area = OWLHOLD;
        p.z = -6;
        p.choir = THIRD_LOCK * 2 - 1;
        assert(valid(&p) == !k);
    }
    printf("PASS %d real histories of the low crypt, and the story asks for none of them\n", good);
}
static void shields(void) {
    static Game t;
    static const int blades[] = {SWORD, BOW, STAFF, MAUL};
    for (int i = 0; i < COUNT(blades); i++)
        for (int behind = 0; behind < 2; behind++) {
            resume(&t, byTheLamp);
            int n = CRYPT_FOES;
            Enemy *e = t.enemy + n;
            e->state = CHASE;
            t.p.x = e->x;
            t.p.z = e->z - 2;
            e->yaw = behind ? 0 : PI;
            assert(shieldUp(&t, n) == !behind);
            int hp = e->hp;
            strike(&t, n, blades[i], 24);
            int lost = hp - e->hp;
            assert(lost == (behind || blades[i] == MAUL ? 24 : 4));
            assert(!!e->stun == (!behind && blades[i] == MAUL));
            // It has to lower the door to swing, and is slow to raise it again.
            e->stun = 0;
            e->wind = 20;
            assert(!shieldUp(&t, n));
            e->wind = 0;
            e->wait = 20;
            assert(!shieldUp(&t, n));
        }
    puts("PASS a shield from the front, nothing from behind, and a maul that doesn't care");
}
static void company(void) {
    static Game t;
    resume(&t, byTheLamp);
    for (int n = CRYPT_FOES; n < ENCOUNTERS; n++) {
        const Encounter *d = encounters + n;
        assert(hostile(&t, n) == (n <= UNDERTOW) && d->z > CRYPT_LINE + species[d->kind].radius);
        assert(!sideDoor(&t.p, d->x, d->z, .5f));
    }
    // Upstairs, nobody is awake.
    Save up = byTheLamp;
    up.area = CHOIR;
    resume(&t, up);
    for (int n = CRYPT_FOES; n < ENCOUNTERS; n++)
        assert(!hostile(&t, n));
    // Stand on each side of the line, in every mode. One side is always safe.
    for (int mode = 0; mode < 3; mode++)
        for (int side = 0; side < 2; side++) {
            resume(&t, byTheLamp);
            t.page = PLAY;
            t.opt.mode = mode;
            t.p.z = side ? -9.6f : -13.6f;
            int hp = t.p.hp;
            for (int i = 0; i < 700 && t.p.hp == hp; i++) {
                t.tick++;
                if (t.invul)
                    --t.invul;
                combat(&t, (Cmd){0});
            }
            assert((t.p.hp < hp) == side);
        }
    // Falling down costs nothing at all.
    Save rich = byTheLamp;
    rich.gold = 77;
    rich.soup = 0;
    rich.crypt |= SAW_WISP | EAST_HOARD;
    resume(&t, rich);
    t.page = PLAY;
    t.p.z = -8;
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == CRYPT && t.p.z < CRYPT_LINE && t.p.hp == 100 &&
           t.p.gold == 77 && t.p.crypt == rich.crypt && valid(&t.p));
    // Half way, two wisps answer his bell. They leave when he does.
    resume(&t, byTheLamp);
    t.page = PLAY;
    t.p.z = 11;
    t.opt.mode = 0; // Every blow at its plain strength
    strike(&t, UNDERTOW, SWORD, 120);
    cryptPhase(&t);
    assert(!hostile(&t, UNDERTOW_WISPS));
    strike(&t, UNDERTOW, SWORD, 20);
    cryptPhase(&t);
    assert(hostile(&t, UNDERTOW_WISPS) && hostile(&t, UNDERTOW_WISPS + 1) && t.enemy[UNDERTOW].move);
    strike(&t, UNDERTOW_WISPS, STAFF, 99);
    cryptPhase(&t);
    assert(!hostile(&t, UNDERTOW_WISPS)); // Once only.
    int gold = t.p.gold, xp = t.p.xp;
    strike(&t, UNDERTOW, SWORD, 500);
    assert(!hostile(&t, UNDERTOW_WISPS + 1) && (t.p.crypt & BEAT_UNDERTOW) && t.p.gold == gold + 40 &&
           t.p.xp > xp && valid(&t.p));
    resume(&t, t.p);
    assert(!hostile(&t, UNDERTOW) && hostile(&t, CRYPT_FOES)); // He keeps his word.
    puts("PASS a safe line in three modes, a free second try, and a captain in two halves");
}
// Big fights last long enough to be seen. The bar never changes, so the
// second half still starts at the halfway mark, and nobody can be held still.
static void bigFights(void) {
    static Game t;
    static const int plain[] = {20, 12, 9};
    int big = 0;
    for (int n = 0; n < ENCOUNTERS; n++)
        big += bigFoe(n);
    assert(big == 18 + HOLLOWS && !bigFoe(BRASS_KEEPER) && !bigFoe(CRYPT_FOES) && !bigFoe(CORD_FOES));
    for (int mode = 0; mode < 3; mode++) {
        resume(&t, byTheLamp);
        t.page = PLAY;
        t.opt.mode = mode;
        t.p.z = 11;
        Enemy *e = t.enemy + UNDERTOW;
        int hp = e->hp;
        strike(&t, UNDERTOW, SWORD, 20);
        assert(e->hp == hp - plain[mode] && t.fight.amount == plain[mode]);
        strike(&t, UNDERTOW, SWORD, 1);
        assert(e->hp == hp - plain[mode] - 1);
        hp = t.enemy[CRYPT_FOES].hp;
        assert(staggered(&t, CRYPT_FOES, 25) && staggered(&t, CRYPT_FOES, 25)); // Little ones never learn
        // Once, and then not again until it has had a turn.
        e->wind = 30;
        assert(staggered(&t, UNDERTOW, 25) && e->stun == 25 && !e->wind);
        e->stun = 0;
        e->wind = 30;
        assert(!staggered(&t, UNDERTOW, 60) && !e->stun && e->wind == 30);
        int wait = 0;
        while (e->steady) {
            t.p.hp = 100;
            t.p.x = 9;
            t.p.z = -12;
            advanceEnemy(&t, UNDERTOW);
            assert(++wait < 400);
        }
        assert(wait >= STEADY && staggered(&t, UNDERTOW, 60) && e->stun == 60);
        // A tap that catches nothing can't be followed at once by another. Story forgives it.
        resume(&t, byTheLamp);
        t.page = PLAY;
        t.opt.mode = mode;
        combat(&t, (Cmd){.held = L, .hit = L});
        assert(t.shield && t.fight.parry == (mode ? 10 : 18));
        combat(&t, (Cmd){0});
        assert(!t.fight.parry && t.fight.lapse == (mode ? LAPSE : 0));
        combat(&t, (Cmd){.held = L, .hit = L});
        assert(t.shield && !t.fight.parry == !!mode); // It still blocks
        combat(&t, (Cmd){0});
        for (int i = 0; i < LAPSE; i++)
            combat(&t, (Cmd){0});
        combat(&t, (Cmd){.held = L, .hit = L});
        assert(t.fight.parry);
    }
    puts("PASS twelve big foes, three lengths of fight and a shield that wants timing");
}
// A river record can be read before asking either shore. Returning
// the bell and leaving her under the March are both legitimate.
static void tideWords(void) {
    static Game t;
    const int choices[] = {0, BELL_HOME, BELL_STAYS};
    for (int i = 0; i < COUNT(choices); i++) {
        Save p = byTheLamp;
        if (i)
            p.choir = (BELL_HOME - 1) | choices[i];
        assert(valid(&p));
        resume(&t, p);
        const char *line = cryptVisit(&t, TIDE_BOOK);
        assert(strstr(line, "nine streets") && strlen(line) < sizeof t.msg);
        assert(!!strstr(line, "Home in Osier") == (i == 1));
        assert(!!strstr(line, "She sings here") == (i == 2));
        assert(!!strstr(line, "The deep sleeps.") == !!i);
        assert(!!strstr(line, "clean page") == !i);
        assert(t.p.choir == p.choir && t.p.crypt == (p.crypt | READ_TIDES));
        t.p.crypt = CRYPT_BITS;
        assert(valid(&t.p));
        line = cryptVisit(&t, CLASP_STAND);
        assert(strstr(line, "Why I Should Be Warden") && strlen(line) < sizeof t.msg);
        assert(strstr(line, "warm click.") && t.p.crypt == CRYPT_BITS && t.p.xp == p.xp);
    }
}

void cryptChecks(void) {
    tideWords();
    bigFights();
    records();
    shields();
    company();
}
