#include "conversations.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// Frost, and the wood where it earns its keep.
static const Save byTheLamp = {.hp = 100, .area = BRIAR, .z = -18, .knock = ENTERED_BOUGH | MET_JOSS,
                               .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
                               .frost = FROST_KNOWN, .briar = READ_RED_SIGN | ENTERED_BRIAR,
                               .flags = ARMED, .weapon = SWORD};

static void walkTo(float x, float z) {
    for (int i = 0; i < 9000; i++) {
        float d = dist(x - g.p.x, z - g.p.z);
        if (d < .2f)
            return;
        Point from = {g.p.x, g.p.z}, to = {x, z}, next = to;
        if (!walkableLine(g.p.area, from, to, .32f))
            nextStep(g.p.area, from, to, .32f, &next);
        float a = atan2f(next.x - from.x, next.z - from.z) - g.p.yaw;
        cmd((Cmd){.x = sinf(a), .z = cosf(a), .held = SPRINT});
        assert(g.page == PLAY);
    }
    fprintf(stderr, "No way to %.1f %.1f from %.1f %.1f in %d\n", x, z, g.p.x, g.p.z, g.p.area);
    abort();
}
static void journeyTo(int site) {
    for (int hop = 0; g.p.area != sites[site].area; hop++) {
        const Task *t = wardensWay(g.p.area, sites[site].area);
        assert(t && hop < 6);
        walkTo(sites[t->site].x, sites[t->site].z);
        use(t->site);
    }
    walkTo(sites[site].x, sites[site].z);
}
static void readSite(int site, const char *word, const char *frame) {
    look(sites[site].x, sites[site].z, .1f);
    assert(nearest(&g) == site);
    press(A);
    if (!strstr(g.msg, word) || g.dialog != site)
        fprintf(stderr, "Site %d says: %s\n", site, g.msg);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word));
    pauseSteps(40);
    if (frame)
        mark(frame);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static void shutTalk(void) {
    for (int i = 0; i < 4 && g.page != PLAY; i++)
        press(B);
    assert(g.page == PLAY);
}

// Along the street and over the moored boats, from Sedge's end to the west ropes.
static void downTheRow(void) {
    static const Point way[] = {{-1.6f, 21.4f}, {-6, 18}, {-12, 16}, {-26, 16}, {-34, 16}};
    for (int i = 0; i < COUNT(way); i++)
        if (g.p.x > way[i].x + 1)
            walkTo(way[i].x, way[i].z);
    journeyTo(ICE_STONES);
}

void frostWalk(void) {
    visitReader(SMITH, NULL);
    use(SMITH);
    if (g.page != PLAY)
        press(B);
    assert(g.p.weapon == SWORD && !g.p.frost);
    visitReader(SEDGE, NULL);
    downTheRow();
    readSite(ICE_STONES, "Joss might know", NULL);
    assert(!g.p.frost && openWater(&g.p, -43.4f, 8.8f, .31f));
    visitReader(JOSS, NULL);
    greetReader(JOSS, NULL);
    askReader("without a boat", "askJoss");
    shutTalk();
    journeyTo(FROST_TUB);
    look(-11.6f, -9.4f, .12f);
    mark("rainTub");
    readSite(FROST_TUB, "You know Frost", "firstFrost");
    assert(g.p.frost == FROST_KNOWN);
    pauseSteps(20);
    mark("frozenTub");
    readSite(FROST_TUB, "L1 and tap A", NULL);
    // Nothing to hit out here. It's only pretty, and costs a little mana.
    float mana = g.mana;
    markHeld("coldBreath", (Cmd){.held = L, .hit = L});
    pauseSteps(1);
    cmd((Cmd){.held = L | A, .hit = L | A});
    pauseSteps(20);
    assert(g.page == PLAY && g.mana < mana); // It works right where it was taught.
    pauseSteps(60);
    resumeTrip();
    visitReader(SEDGE, NULL);
    greetReader(SEDGE, NULL);
    askReader("how to ask water", NULL);
    shutTalk();
    downTheRow();
    look(-43.4f, 8.8f, .1f);
    mark("sevenRings");
    readSite(ICE_STONES, "Seven white stones", NULL);
    assert(g.p.frost == (FROST_KNOWN | MARCH_ICE));
    pauseSteps(20);
    mark("sevenStones");
    walkTo(-43.4f, 8.8f);
    look(-43.4f, 0, .1f);
    mark("onTheIce");
    journeyTo(COURT_CHEST);
    int gold = g.p.gold;
    readSite(COURT_CHEST, "ferrymen taught you", "quietCourt");
    readSite(COURT_CHEST, "still quiet", NULL);
    assert(g.p.gold == gold + 22);
    resumeTrip();
    assert(g.p.area == MARCH && g.p.frost == (FROST_KNOWN | MARCH_ICE | COURT_FIND));
    journeyTo(ICE_STONES); // The way back never melts.
    puts("PASS a lesson in a tub, seven stones, a quiet court and the same way home");
}

static float ringAt(const Enemy *e, int kind) {
    return e->wave ? (26 - e->wave) * ringReach(kind) / 26 : 0;
}
// Jump rings, step out of the way of anything running, and hit what is stuck.
static Cmd duel(int n, bool frost) {
    const Enemy *e = g.enemy + n;
    int kind = encounters[n].kind;
    Cmd c = {0};
    float x = e->x - g.p.x, z = e->z - g.p.z, d = dist(x, z), face = atan2f(x, z);
    Point to = {e->x, e->z};
    bool chase = true, guard = false;
    for (int k = BRIAR_FOES; k < BRIAR_END; k++) {
        const Enemy *f = g.enemy + k;
        if (!hostile(&g, k))
            continue;
        float fx = f->x - g.p.x, fz = f->z - g.p.z, fd = dist(fx, fz);
        int what = encounters[k].kind;
        bool runs = f->drive || (f->wind && (what == HEDGEBACK || f->move == CLOCK_RUSH));
        if (runs && fd < 14) {
            float side = fx * cosf(f->aim) - fz * sinf(f->aim) > 0 ? -1 : 1;
            to = (Point){g.p.x + side * 3 * cosf(f->aim), g.p.z - side * 3 * sinf(f->aim)};
            if (solid(BRIAR, to.x, to.z, .4f))
                to = (Point){g.p.x - side * 3 * cosf(f->aim), g.p.z + side * 3 * sinf(f->aim)};
            chase = false;
            if (f->wind > 16) // Stand still until the very end.
                to = (Point){g.p.x, g.p.z};
            break;
        }
        if (f->pulse && f->wave && fabsf(ringAt(f, what) - fd) < 1.1f && ringAt(f, what) < fd + .2f)
            c.hit |= A;
        else if (f->wind && !f->pulse && what == OLD_HEDGE && f->wind < 7 && fd < 5.2f) {
            c.x = sinf(atan2f(-fx, -fz) - g.p.yaw); // Too heavy for a shield. Roll away.
            c.z = cosf(atan2f(-fx, -fz) - g.p.yaw);
            c.hit |= B;
            return c;
        } else if (f->wind && !f->pulse && f->wind < 12 && fd < 4.4f) {
            face = atan2f(fx, fz);
            guard = true;
        }
    }
    c.turn = clamp(remainderf(face - g.p.yaw, 2 * PI) * 3, -1, 1);
    if (guard && !heavyBlow(&g, n)) {
        c.held = L;
        c.hit |= g.shield ? 0 : L;
        return c;
    }
    if (frost && !e->chill && !e->stun && d < 4 && d > 1 && g.mana >= FROST_COST && !g.attack &&
        fabsf(remainderf(face - g.p.yaw, 2 * PI)) < .2f && !e->under) {
        c.held = L;
        c.hit = g.shield ? A : L;
        return c;
    }
    float wall = 0;
    if (chase && kind == OLD_HEDGE && !e->stun && !(e->wait > 8 && d < 6)) { // Keep a stone behind you.
        int best = 0;
        for (int i = 1; i < briarStoneCount; i++)
            if (dist(briarStones[i].x - g.p.x, briarStones[i].z - g.p.z) <
                dist(briarStones[best].x - g.p.x, briarStones[best].z - g.p.z))
                best = i;
        Point s = briarStones[best];
        float sx = e->x - s.x, sz = e->z - s.z, sd = fmaxf(.1f, dist(sx, sz));
        to = (Point){s.x + 1.6f * sx / sd, s.z + 1.6f * sz / sd};
        wall = 1;
    }
    if (chase && !wall && d < 2 + species[kind].radius * .6f) {
        c.held |= X;
        return c;
    }
    if (e->stun && d < 3.2f)
        c.held |= X;
    float gap = dist(to.x - g.p.x, to.z - g.p.z);
    if (gap < .3f || (chase && !wall && d < 1.6f))
        return c;
    Point from = {g.p.x, g.p.z}, next = to;
    if (!walkableLine(BRIAR, from, to, .32f))
        nextStep(BRIAR, from, to, .32f, &next);
    float a = atan2f(next.x - from.x, next.z - from.z) - g.p.yaw;
    c.x = sinf(a);
    c.z = cosf(a);
    return c;
}
static void beat(int n, bool frost, const char *warning, const char *won) {
    unsigned facts = g.p.briar;
    int least = 100;
    for (int i = 0; i < 9000 && g.enemy[n].hp > 0; i++) {
        const Enemy *e = g.enemy + n;
        Cmd c = duel(n, frost);
        if (warning) { // Watch it once before joining in.
            c.held &= ~X;
            if (dist(e->x - g.p.x, e->z - g.p.z) < 2.6f && !e->drive)
                c.x = c.z = 0;
        }
        if (warning && e->wind == 20 && !e->under) {
            markHeld(warning, c);
            warning = NULL;
            continue;
        }
        cmd(c);
        if (g.p.z < BRIAR_LINE)
            fprintf(stderr, "Beaten by the time foe %d had %d left\n", n - BRIAR_FOES, g.enemy[n].hp);
        assert(g.page == PLAY && g.p.area == BRIAR && g.p.z > BRIAR_LINE);
        if (g.p.hp < least)
            least = g.p.hp;
    }
    fprintf(stderr, "     foe %d, health never under %d, left with %d%s\n", n - BRIAR_FOES, least, g.p.hp,
            g.p.frost & FROST_CRACK ? ", cracked" : "");
    assert(!warning && g.enemy[n].hp <= 0 && (g.p.briar & facts) == facts);
    pauseSteps(12);
    if (won)
        mark(won);
}
// Every part of the wood opens onto the middle field.
static void toField(void) {
    if (g.p.z > 7)
        walkTo(0, 8.6f), walkTo(0, 5);
    if (g.p.x < -7)
        walkTo(-9, -6), walkTo(-5.4f, -6);
    if (g.p.x > 7)
        walkTo(9.4f, -3), walkTo(5.4f, -3);
}
static void tea(void) {
    toField();
    walkTo(0, -9.4f);
    walkTo(0, -14);
    journeyTo(POST_KETTLE);
    readSite(POST_KETTLE, "WORLD'S OKAYEST", NULL);
    assert(g.p.hp == 100);
}

void briarWalk(void) {
    journeyTo(BRIAR_GATE);
    look(-28.6f, 36.4f, .02f);
    mark("redSign");
    readSite(BRIAR_GATE, "DANGER", "redSignRead");
    assert(g.p.area == BLACKROOT && g.p.briar == READ_RED_SIGN);
    press(A);
    assert(g.p.area == BRIAR && g.p.briar == (READ_RED_SIGN | ENTERED_BRIAR));
    int xp = g.p.xp;
    pauseSteps(20);
    look(0, 0, .04f);
    mark("lampPost");
    // Have a sit down. Nothing comes over the gold line, however long you take.
    walkTo(0, -14);
    for (int i = 0; i < 900; i++) {
        cmd((Cmd){0});
        assert(g.p.hp == 100);
        for (int n = BRIAR_FOES; n < BRIAR_END; n++)
            assert(!hostile(&g, n) || g.enemy[n].z > BRIAR_LINE);
    }
    journeyTo(POST_BOOK);
    readSite(POST_BOOK, "TOGETHER are clever", "brocksBook");
    journeyTo(POND_STONES);
    look(11, -18, .1f);
    readSite(POND_STONES, "Five stones", NULL);
    pauseSteps(20);
    mark("frogStone");
    journeyTo(ISLET_CHEST);
    readSite(ISLET_CHEST, "late shift", "waxJar");
    journeyTo(POND_STONES);
    // Three of them, one after another, with a little help from the cold.
    walkTo(0, -13.4f);
    walkTo(0, -10.6f);
    int straw = BRIAR_FOES;
    while (encounters[straw].kind != STRAW)
        straw++;
    beat(straw, true, "rakeSwing", "onlyStraw");
    for (int n = straw + 1; n < OLD_HEDGE_FOE; n++)
        beat(n, true, NULL, NULL);
    tea();
    walkTo(0, -13.4f);
    walkTo(0, -9.4f);
    walkTo(5.4f, -3);
    beat(BRIAR_FOES, false, "thornCharge", "comesUndone");
    journeyTo(LOST_CART);
    int gold = g.p.gold;
    readSite(LOST_CART, "NOT through it", "lostCart");
    assert(g.p.gold == gold + 30);
    if (g.enemy[BRIAR_FOES + 1].hp > 0)
        beat(BRIAR_FOES + 1, true, NULL, NULL);
    tea();
    walkTo(0, -13.4f);
    walkTo(0, -9.4f);
    walkTo(-5.4f, -6);
    beat(BRIAR_FOES + 2, false, "slowPuff", "capPops");
    journeyTo(HOLLOW_STUMP);
    gold = g.p.gold;
    readSite(HOLLOW_STUMP, "Nobody minds", "hollowStump");
    assert(g.p.gold == gold + 20);
    tea();
    resumeTrip();
    assert(g.p.area == BRIAR && hostile(&g, BRIAR_FOES)); // They grumble back by morning.
    walkTo(0, -13.4f);
    walkTo(0, -10.6f);
    for (int n = straw; n < OLD_HEDGE_FOE; n++)
        if (g.enemy[n].hp > 0)
            beat(n, true, NULL, NULL);
    toField();
    walkTo(0, 5);
    walkTo(0, 8.6f);
    look(0, 18, .02f);
    mark("oldHedge");
    beat(OLD_HEDGE_FOE, false, "bigArms", "sitsDown");
    assert(g.p.briar & BEAT_OLD_HEDGE);
    journeyTo(HEDGE_BED);
    look(0, 22.6f, .1f);
    mark("inRoses");
    readSite(HEDGE_BED, "Bramble step", "brambleStep");
    assert(g.p.briar == BRIAR_BITS && g.p.xp > xp + 60);
    press(SELECT);
    press(A);
    mark("briarMap");
    press(A);
    shutTalk();
    toField();
    walkTo(0, -9.4f);
    walkTo(0, -14);
    journeyTo(BRIAR_OUT);
    use(BRIAR_OUT);
    assert(g.p.area == BLACKROOT);
    resumeTrip();
    assert(g.p.briar == BRIAR_BITS && valid(&g.p));
    // Work for the lamp post only goes up once somebody has been there.
    visitReader(BROCK, NULL);
    greetReader(BROCK, NULL);
    askReader("sat down", "brockRoses");
    shutTalk();
    puts("PASS a red sign, a safe lamp, a frog, four sorts of trouble and a hedge in roses");
}

static void records(void) {
    int good = 0;
    for (unsigned k = 0; k <= BRIAR_BITS; k++) {
        Save p = byTheLamp;
        p.area = OWLHOLD;
        p.z = -6;
        p.briar = k;
        bool ok = !k || (k & READ_RED_SIGN);
        ok &= !(k & ~(unsigned)(READ_RED_SIGN | ENTERED_BRIAR)) || (k & ENTERED_BRIAR);
        ok &= !(k & BEAT_HEDGEBACK) || (k & SAW_HEDGEBACK);
        ok &= !(k & BEAT_GLOAMCAP) || (k & SAW_GLOAMCAP);
        ok &= !(k & BEAT_STRAW) || (k & SAW_STRAW);
        ok &= !(k & BEAT_OLD_HEDGE) || (k & SAW_OLD_HEDGE);
        ok &= !(k & BRAMBLE_STEP) || (k & BEAT_OLD_HEDGE);
        assert(validBriar(&p) == ok && valid(&p) == ok);
        if (!ok)
            continue;
        good++;
        Save disk;
        if (k % 11 == 3)
            assert(writeSave(2, &p) && load(2, &disk) == 1 && disk.briar == k &&
                   disk.frost == FROST_KNOWN && valid(&disk));
        // No quest ever asks for any of it.
        Save calm = p;
        calm.briar = calm.frost = 0;
        for (int q = 0; q < QUEST_COUNT; q++)
            assert(completed(&calm, q) == completed(&p, q));
    }
    int cold = 0;
    for (unsigned k = 0; k < 128; k++)
        for (int been = 0; been < 2; been++) {
            Save p = byTheLamp, disk;
            p.area = OWLHOLD;
            p.z = -6;
            p.frost = k;
            if (!been)
                p.briar = 0;
            bool ok = k < 64 && (!k || (k & FROST_KNOWN)) && (!(k & COURT_FIND) || (k & MARCH_ICE)) &&
                      (!(k & ISLET_FIND) || (k & POND_ICE)) && (!(k & POND_ICE) || been);
            assert(valid(&p) == ok);
            if (ok) {
                cold++;
                assert(writeSave(2, &p) && load(2, &disk) == 1 && disk.frost == k);
            }
        }
    printf("PASS %d real histories of Briar Edge and %d of Frost, and no quest asks for any\n", good, cold);
}
static void charges(void) {
    static Game t;
    // Thorns in front. Leaves behind. Three stones worth remembering.
    for (int behind = 0; behind < 2; behind++) {
        resume(&t, byTheLamp);
        int n = BRIAR_FOES;
        Enemy *e = t.enemy + n;
        t.p.x = e->x;
        t.p.z = e->z - 2;
        e->yaw = behind ? 0 : PI;
        int hp = e->hp;
        strike(&t, n, SWORD, 24);
        assert(hp - e->hp == (behind ? 24 : 8));
    }
    // Step aside at any point in the run and it never touches you.
    for (int late = 0; late < 2; late++) {
        resume(&t, byTheLamp);
        t.invul = 0;
        t.page = PLAY;
        int n = BRIAR_FOES;
        Enemy *e = t.enemy + n;
        *e = (Enemy){.x = 13, .z = -2, .hp = 60, .state = CHASE, .memory = 170, .aim = PI, .yaw = PI,
                     .drive = CHARGE};
        t.p.x = late ? 13 : 15.4f;
        t.p.z = -7;
        bool stuck = false;
        for (int i = 0; i < 90 && !stuck; i++) {
            briarCharge(&t, n);
            stuck = e->stun > 0;
            if (!e->drive)
                break;
        }
        assert(late ? t.p.hp < 100 : t.p.hp == 100 && stuck && e->z > BRIAR_LINE);
        int hp = e->hp;
        if (stuck) {
            strike(&t, n, SWORD, 20);
            assert(hp - e->hp == 20); // Stuck fast, front or back.
        }
    }
    // Old Hedge shrugs everything off until he runs into a stone.
    resume(&t, byTheLamp);
    t.page = PLAY;
    Enemy *old = t.enemy + OLD_HEDGE_FOE;
    int hp = old->hp;
    t.p.z = 10;
    strike(&t, OLD_HEDGE_FOE, SWORD, 24);
    assert(hp - old->hp == 6);
    old->x = 0;
    old->z = 11.6f;
    old->aim = old->yaw = PI / 2;
    old->drive = CHARGE;
    t.p.x = 0;
    t.p.z = 16;
    while (old->drive)
        briarCharge(&t, OLD_HEDGE_FOE);
    assert(old->stun == STUCK && t.p.hp == 100);
    hp = old->hp;
    strike(&t, OLD_HEDGE_FOE, SWORD, 24);
    assert(hp - old->hp == 24);
    // Half way he shakes out two gloamcaps, once. They go when he does.
    old->hp = encounters[OLD_HEDGE_FOE].hp / 2;
    briarTick(&t);
    assert(hostile(&t, HEDGE_CAPS) && hostile(&t, HEDGE_CAPS + 1));
    t.enemy[HEDGE_CAPS].hp = 0;
    briarTick(&t);
    assert(!hostile(&t, HEDGE_CAPS));
    int gold = t.p.gold;
    old->stun = 20;
    strike(&t, OLD_HEDGE_FOE, SWORD, 900);
    assert(!hostile(&t, HEDGE_CAPS + 1) && (t.p.briar & BEAT_OLD_HEDGE) && t.p.gold == gold + 45);
    assert(valid(&t.p));
    resume(&t, t.p);
    assert(!hostile(&t, OLD_HEDGE_FOE) && hostile(&t, BRIAR_FOES)); // He stays in his flower bed.
    puts("PASS thorns in front, a sidestep that always works, and a hedge that can't resist a stone");
}
static void cold(void) {
    static Game t;
    // Water stays water until the lesson, and the way back never melts.
    for (int i = 0; i < ICE_LANES; i++) {
        const IceLane *w = iceLanes + i;
        for (int k = 0; k < 2; k++) {
            Save p = byTheLamp;
            p.area = w->area;
            p.frost = FROST_KNOWN | (k ? w->bit : 0);
            assert(openWater(&p, w->x, w->z, .31f) == !k);
        }
    }
    // Slow, then heavy. The crack puts everything on the back foot.
    for (int chilled = 0; chilled < 2; chilled++) {
        resume(&t, byTheLamp);
        int n = BRIAR_FOES;
        Enemy *e = t.enemy + n;
        t.p.x = e->x;
        t.p.z = e->z - 2;
        e->yaw = PI;
        e->chill = chilled * 200;
        int hp = e->hp;
        strike(&t, n, MAUL, 20);
        assert(chilled ? hp - e->hp == 30 && e->stun && (t.p.frost & FROST_CRACK)
                       : hp - e->hp < 20 && !(t.p.frost & FROST_CRACK));
    }
    // L1 and A. It takes mana, hurts nobody and leaves friends alone.
    for (int knows = 0; knows < 2; knows++) {
        Save p = byTheLamp;
        p.frost = knows;
        p.z = -9;
        resume(&t, p);
        t.page = PLAY;
        int n = BRIAR_FOES;
        for (int k = BRIAR_FOES; k < BRIAR_END; k++)
            t.enemy[k].hp = 0;
        t.enemy[n] = (Enemy){.x = 0, .z = -6, .hp = 60, .state = CHASE, .memory = 170, .yaw = PI};
        t.mana = 100;
        t.p.yaw = t.face = 0;
        for (int i = 0; i < 40; i++)
            step(&t, (Cmd){.held = L | (i == 8 ? A : 0), .hit = i == 0 ? L : i == 8 ? A : 0});
        assert(!!t.enemy[n].chill == knows && t.enemy[n].hp == 60);
        assert(knows ? t.mana < 95 : t.mana > 95);
    }
    puts("PASS two crossings that never melt, one cracked coat and a spell that hurts nobody");
}
static void company(void) {
    static Game t;
    resume(&t, byTheLamp);
    for (int n = BRIAR_FOES; n < BRIAR_END; n++) {
        const Encounter *d = encounters + n;
        assert(d->area == BRIAR && d->z > BRIAR_LINE + species[d->kind].radius &&
               !solid(BRIAR, d->x, d->z, species[d->kind].radius) && hostile(&t, n) == (n < HEDGE_CAPS));
    }
    Save out = byTheLamp;
    out.area = OWLHOLD;
    out.z = -6;
    resume(&t, out);
    for (int n = BRIAR_FOES; n < BRIAR_END; n++)
        assert(!hostile(&t, n));
    for (int mode = 0; mode < 3; mode++)
        for (int side = 0; side < 2; side++) {
            resume(&t, byTheLamp);
            t.page = PLAY;
            t.opt.mode = mode;
            t.p.x = side ? 0 : -3;
            t.p.z = side ? -7 : -14.2f;
            int hp = t.p.hp;
            for (int i = 0; i < 1100 && t.p.hp == hp; i++) {
                t.tick++;
                if (t.invul)
                    --t.invul;
                combat(&t, (Cmd){0});
                for (int n = BRIAR_FOES; n < BRIAR_END; n++)
                    assert(!hostile(&t, n) || t.enemy[n].z > BRIAR_LINE);
            }
            assert((t.p.hp < hp) == side);
        }
    // No sniping from the safe side either. The line works both ways.
    resume(&t, byTheLamp);
    int whole = t.enemy[BRIAR_FOES].hp;
    strike(&t, BRIAR_FOES, STAFF, 30);
    assert(t.enemy[BRIAR_FOES].hp == whole);
    assert(!canChill(&t, BRIAR_FOES));
    t.enemy[BRIAR_FOES].chill = 90;
    strike(&t, BRIAR_FOES, MAUL, 30);
    assert(t.enemy[BRIAR_FOES].hp == whole && !t.enemy[BRIAR_FOES].stun && t.enemy[BRIAR_FOES].chill == 90);
    t.enemy[BRIAR_FOES].chill = 0;
    t.p.z = BRIAR_LINE + 2;
    strike(&t, BRIAR_FOES, STAFF, 30);
    assert(canChill(&t, BRIAR_FOES));
    assert(t.enemy[BRIAR_FOES].hp < whole);
    // Falling down costs nothing at all.
    Save rich = byTheLamp;
    rich.gold = 77;
    rich.briar |= SAW_STRAW | CART_HOARD;
    resume(&t, rich);
    t.page = PLAY;
    t.p.z = -8;
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == BRIAR && t.p.z < BRIAR_LINE && t.p.hp == 100 &&
           t.p.gold == 77 && t.p.briar == rich.briar && valid(&t.p));
    puts("PASS a gold line in three modes, a free second try, and nobody awake next door");
}
void briarChecks(void) {
    records();
    charges();
    cold();
    company();
}
// A finished 0.78 traveler walks up to the tub. Nothing old may move.
void frostOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    Save old = g.p;
    assert(!old.frost && !old.briar && (old.knock & MET_JOSS) && (old.choir & MET_WARDEN));
    if (!outside(g.p.area)) {
        go(0, -3);
        use(LEAVE);
    }
    visitReader(JOSS, NULL);
    journeyTo(FROST_TUB);
    readSite(FROST_TUB, "You know Frost", NULL);
    resumeTrip();
    resumeTrip();
    assert(g.p.frost == FROST_KNOWN && !g.p.briar && g.p.gold == old.gold && g.p.xp == old.xp &&
           samePages(finishedStories(&g.p), finishedStories(&old)) && g.p.march == old.march &&
           g.p.tracks == old.tracks && g.p.choir == old.choir && g.p.crypt == old.crypt &&
           g.p.outfit == old.outfit && !memcmp(g.p.jobs, old.jobs, sizeof old.jobs));
    puts("PASS a finished 0.78 traveler learns Frost and keeps every earlier record");
}
