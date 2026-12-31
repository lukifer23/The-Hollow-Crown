#include "conversations.h"
#include "challenges.h"
#include "pilot.h"
#include "recap.h"
#include <stdlib.h>
#include <string.h>

// Frost, and the wood where it earns its keep.
static const Save byTheLamp = {.hp = 100, .area = BRIAR, .z = -18, .knock = ENTERED_BOUGH | MET_JOSS,
                               .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
                               .frost = FROST_KNOWN, .briar = READ_RED_SIGN | ENTERED_BRIAR,
                               .flags = ARMED, .weapon = SWORD};

static void walkTo(float x, float z) {
    Point last = {g.p.x, g.p.z};
    for (int i = 0; i < 9000; i++) {
        float d = dist(x - g.p.x, z - g.p.z);
        if (d < .2f)
            return;
        Point from = {g.p.x, g.p.z}, to = {x, z}, next = to;
        if (!walkableLine(g.p.area, from, to, .32f))
            nextStep(g.p.area, from, to, .32f, &next);
        // Left and right round something can be equally good. Once you've set off, finish the step.
        if (i && (next.x - from.x) * (last.x - from.x) + (next.z - from.z) * (last.z - from.z) < 0 && dist(last.x - from.x, last.z - from.z) > .15f &&
            walkableLine(g.p.area, from, last, .32f))
            next = last;
        last = next;
        float a = atan2f(next.x - from.x, next.z - from.z) - g.p.yaw;
        cmd((Cmd){.x = sinf(a), .z = cosf(a), .held = SPRINT});
        assert(g.page == PLAY);
    }
    fprintf(stderr, "No way to %.1f %.1f from %.1f %.1f in %d\n", x, z, g.p.x, g.p.z, g.p.area);
    for (int i = 0; i < ENCOUNTERS; i++)
        if (g.enemy[i].hp > 0 && encounters[i].area == g.p.area && dist(g.enemy[i].x - g.p.x, g.enemy[i].z - g.p.z) < 5)
            fprintf(stderr, "%s is at %.1f %.1f\n", encounters[i].name, g.enemy[i].x, g.enemy[i].z);
    abort();
}
static void journeyTo(int site) {
    for (int hop = 0; g.p.area != sites[site].area; hop++) {
        const Task *t = wardensWay(g.p.area, sites[site].area);
        assert(t && hop < 9);
        walkTo(sites[t->site].x, sites[t->site].z);
        use(t->site);
    }
    walkTo(sites[site].x, sites[site].z);
}
static void readSite(int site, const char *word, const char *frame) {
    look(sites[site].x, sites[site].z, .1f);
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %d, nearest is %d at %.1f %.1f\n", site, nearest(&g), g.p.x, g.p.z);
    assert(nearest(&g) == site);
    bool news = hasNews(&g.p, site);
    press(A);
    if (news && !hasNews(&g.p, site)) { // Theirs first, and then yours
        press(A);
        assert(g.page == PLAY);
        press(A);
    }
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
    // The tub is a target. A real cast sends its paper boat skating.
    float mana = g.mana;
    markHeld("coldBreath", (Cmd){.held = L, .hit = L});
    pauseSteps(1);
    cmd((Cmd){.held = L | A, .hit = L | A});
    pauseSteps(20);
    assert(g.page == PLAY && g.mana < mana); // It works right where it was taught.
    assert(g.magic.ice > 0);
    mark("skatingBoat");
    pauseSteps(60);
    assert(!g.magic.ice);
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
    for (int k = BRIAR_FOES; k < ENCOUNTERS; k++) {
        const Enemy *f = g.enemy + k;
        if (!hostile(&g, k) || decoy(k))
            continue;
        float fx = f->x - g.p.x, fz = f->z - g.p.z, fd = dist(fx, fz);
        int what = encounters[k].kind;
        bool runs = f->drive || (f->wind && (is(what, CHARGER) || f->move == CLOCK_RUSH));
        if (runs && fd < 14) {
            float side = fx * cosf(f->aim) - fz * sinf(f->aim) > 0 ? -1 : 1;
            to = (Point){g.p.x + side * 3 * cosf(f->aim), g.p.z - side * 3 * sinf(f->aim)};
            if (solid(g.p.area, to.x, to.z, .4f) || (hollowOf(g.p.area) >= 0 && to.z < HOLLOW_LINE + 1.5f)) // Not out over the line
                to = (Point){g.p.x - side * 3 * cosf(f->aim), g.p.z + side * 3 * sinf(f->aim)};
            chase = false;
            if (f->wind > 16) // Stand still until the very end.
                to = (Point){g.p.x, g.p.z};
            break;
        }
        if (f->pulse && f->wave && fabsf(ringAt(f, what) - fd) < 1.1f && ringAt(f, what) < fd + .2f)
            c.hit |= Y;
        else if (f->wind && !f->pulse && (what == OLD_HEDGE || what == COLOSSUS || what == BIG_DIM || what == LOOKING || what == EMPTY_ARMOR || what == BAD_WINTER_FOE) && !f->move && f->wind < 7 && fd < 5.2f) {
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
    if (deepFoe(n) && kind != SNUFFER && !inLight(&g, e->x, e->z) && d < 4.6f && g.mana >= GLOW_COST && !g.attack && !g.fight.glow && !g.y) {
        c.held = L;
        c.hit = g.shield ? Y : L;
        return c;
    }
    float wall = 0;
    if (chase && kind == COLOSSUS && !frost && !e->stun && !(e->wait > 8 && d < 6)) { // The same, with iron on.
        Point best = {99, 99};
        for (int i = 6; i < workWallCount; i++)
            if (dist(workWalls[i].x - g.p.x, workWalls[i].z - g.p.z) < dist(best.x - g.p.x, best.z - g.p.z))
                best = (Point){workWalls[i].x, workWalls[i].z};
        float sx = e->x - best.x, sz = e->z - best.z, sd = fmaxf(.1f, dist(sx, sz));
        to = (Point){best.x + 1.7f * sx / sd, best.z + 1.7f * sz / sd};
        wall = 1;
    }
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
    bool inSight = true;
#if defined(__APPLE__)
    // On arm64 a rush can put a boulder between the two fighters even
    // inside sword reach. Use the same line check as sweep() and keep
    // walking around the obstruction until the pilot can really hit.
    inSight = clear(g.p.area, g.p.x, g.p.z, e->x, e->z);
#endif
    if (chase && !wall && inSight && d < 2 + species[kind].radius * .6f) {
        c.held |= X;
        return c;
    }
    if (e->stun && d < 3.2f)
        c.held |= X;
    float gap = dist(to.x - g.p.x, to.z - g.p.z);
    if (gap < .3f || (chase && !wall && inSight && d < 1.6f))
        return c;
    Point from = {g.p.x, g.p.z}, next = to;
    if (!walkableLine(g.p.area, from, to, .32f))
        nextStep(g.p.area, from, to, .32f, &next);
    float a = atan2f(next.x - from.x, next.z - from.z) - g.p.yaw;
    c.x = sinf(a);
    c.z = cosf(a);
    return c;
}
static void beat(int n, bool frost, const char *warning, const char *won) {
    unsigned facts = g.p.briar, wild = g.p.wild;
    int least = 100;
    bool flanked = false;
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
        if (!flanked && n == OLD_HEDGE_FOE && e->wind && g.enemy[HEDGE_CAPS + 1].wind &&
            frameOpponent(&g) == n) {
            flanked = true;
            markHeld("fromTheLeft", c);
            continue;
        }
        cmd(c);
        if (!inDanger(&g.p) || g.page != PLAY)
            fprintf(stderr, "Foe %d has %d left, at %.1f %.1f. Traveler %.1f %.1f page %d site %d least %d\n", n - BRIAR_FOES,
                    g.enemy[n].hp, g.enemy[n].x, g.enemy[n].z, g.p.x, g.p.z, g.page, g.dialog, least);
        assert(g.page == PLAY && inDanger(&g.p));
        if (g.p.hp < least)
            least = g.p.hp;
    }
    fprintf(stderr, "     foe %d, health never under %d, left with %d%s\n", n - BRIAR_FOES, least, g.p.hp,
            g.p.frost & FROST_CRACK ? ", cracked" : "");
    assert(!warning && g.enemy[n].hp <= 0 && (g.p.briar & facts) == facts && (g.p.wild & wild) == wild);
    pauseSteps(12);
    if (won)
        mark(won);
}
// The same careful feet, lent to anybody else who has somewhere to be.
void trailTo(float x, float z) {
    walkTo(x, z);
}
void travelTo(int site) {
    journeyTo(site);
}
void signSays(int site, const char *word, const char *frame) {
    readSite(site, word, frame);
}
void winAgainst(int foe, const char *warning, const char *won) {
    beat(foe, false, warning, won);
}
void coolDown(int foe, const char *warning, const char *won) {
    beat(foe, true, warning, won);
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

static void hangUp(void) {
    for (int i = 0; i < 6 && g.page == TALK; i++)
        press(B);
    assert(g.page == PLAY);
}
void sayGoodbye(void) {
    hangUp();
}
// Read three signs, wake whatever left them, settle it, and go back behind the line.
static void settle(int hunt, const char *sight, const char *warning) {
    int n = QUARRY_FOES + hunt;
    assert(!hostile(&g, n));
    for (int i = 0; i < SIGNS; i++) {
        assert(goal(&g)->site != WILD_SIGN + hunt * SIGNS + i || signsRead(&g.p, hunt) == i);
        for (int again = 0; again < 4; again++) { // Anybody in the way comes first.
            journeyTo(WILD_SIGN + hunt * SIGNS + i);
            for (int k = WILD_FOES; k < QUARRY_FOES; k++)
                if (g.enemy[k].hp > 0 &&
                    (g.enemy[k].memory || dist(g.enemy[k].x - g.p.x, g.enemy[k].z - g.p.z) < 9))
                    beat(k, true, NULL, NULL);
            if (!foesNear(&g, 9) && dist(g.p.x - sites[WILD_SIGN + hunt * SIGNS + i].x,
                                         g.p.z - sites[WILD_SIGN + hunt * SIGNS + i].z) < 1)
                break;
        }
        const Site *at = sites + WILD_SIGN + hunt * SIGNS + i;
        look(at->x, at->z, .1f);
        if (nearest(&g) != WILD_SIGN + hunt * SIGNS + i)
            fprintf(stderr, "Sign %d.%d at %.1f %.1f finds %d, %d awake\n", hunt, i, g.p.x, g.p.z, nearest(&g),
                    foesNear(&g, 9));
        assert(nearest(&g) == WILD_SIGN + hunt * SIGNS + i);
        press(A);
        assert(g.page == TALK && signsRead(&g.p, hunt) == i + 1);
        pauseSteps(30);
        if (sight && i == 1)
            mark(sight);
        press(A);
        assert(g.page == PLAY && valid(&g.p) && hostile(&g, n) == (i == SIGNS - 1));
    }
    beat(n, false, warning, NULL);
    assert(g.p.wild & (BEAT_QUARRY << hunt));
    if (g.page != PLAY)
        press(B);
}
// They grumble back after a rest. Clear the way up the middle, or back down it.
static void throughBriar(bool north) {
    if (north) {
        journeyTo(BRIAR_GATE);
        use(BRIAR_GATE);
        walkTo(0, -13.4f);
        walkTo(0, -10.6f);
    }
    for (int n = BRIAR_FOES; n < OLD_HEDGE_FOE; n++)
        if (encounters[n].kind == STRAW && hostile(&g, n))
            beat(n, true, NULL, NULL);
    toField();
    if (north)
        walkTo(0, 5), walkTo(0, 8.6f);
    else
        walkTo(0, -9.4f), walkTo(0, -14);
}
static void camp(void) {
    walkTo(0, -16);
    walkTo(0, -21);
    journeyTo(CAMP_KETTLE);
    readSite(CAMP_KETTLE, "PLEASE WASH UP", NULL);
    walkTo(0, -21);
    walkTo(0, -16);
}
void thornwildWalk(void) {
    assert(!g.p.wild && wardenRank(&g.p) == LAMP_WARDEN);
    journeyTo(HUNT_BOOK);
    readSite(HUNT_BOOK, "READ THE SIGNS FIRST", "huntBook");
    assert(g.p.wild == READ_HUNTS);
    readSite(HUNT_BOOK, ".", NULL);
    int gold = g.p.gold;
    throughBriar(true);
    journeyTo(WILD_GATE);
    use(WILD_GATE);
    assert(g.p.area == THORNWILD && (g.p.wild & ENTERED_WILD));
    pauseSteps(20);
    mark("wildCamp");
    press(SELECT);
    press(A);
    mark("wildMap");
    press(A);
    shutTalk();
    journeyTo(THISTLE);
    greetReader(THISTLE, "thistle");
    askReader("by yourself", "sandwich");
    hangUp();
    assert(g.p.wild & MET_THISTLE);
    walkTo(3, -22);
    walkTo(0, -21);
    settle(RATTLEBRIAR, "spoonHedge", "rattleRun");
    camp();
    resumeTrip();
    settle(LAMPWICK, "smallParade", "twoPuffs");
    camp();
    journeyTo(OLD_SLED);
    readSite(OLD_SLED, "picnic", NULL);
    assert(g.p.gold >= gold + 35);
    camp();
    settle(LONG_TOM, "setBack", "longRake");
    camp();
    resumeTrip();
    journeyTo(WILD_OUT);
    use(WILD_OUT);
    assert(g.p.area == BRIAR && huntsPaid(&g.p) == 0);
    walkTo(0, 8.6f);
    walkTo(0, 5);
    throughBriar(false);
    journeyTo(HUNT_BOOK);
    for (int i = 0; i < QUARRIES; i++) {
        gold = g.p.gold;
        readSite(HUNT_BOOK, i == 0 ? "tie it to your boot" : i == 1 ? "old wick" : "Tom's hat", NULL);
        assert(huntsPaid(&g.p) == i + 1 && g.p.gold == gold + hunts[i].coins);
        assert(wardenRank(&g.p) == (i < 2 ? ROAD_WARDEN : THORN_WARDEN));
    }
    readSite(HUNT_BOOK, "very small crown", "threeTicks");
    resumeTrip();
    assert(g.p.wild == WILD_BITS && valid(&g.p));
    puts("PASS a hunt book, nine signs, three quarries, three keepsakes and a Thorn Warden");
}

// Putting down a crown, hearing the word and paying the Captain are
// separate steps. The traveler can put the book down between any two.
static void kingInBook(bool flowers) {
    const char *hint = hintFor(&g, g.p.tracked);
    assert(goal(&g)->site == (flowers ? COURT_OUT : THORN_THRONE));
    assert(strstr(hint, flowers ? "hunt book" : "throne"));
    if (flowers)
        assert(!strstr(hint, "throne"));
    press(START);
    press(Y);
    press(LEFT);
    StoryCard card = storyCard(&g.p, g.row);
    assert(g.page == RECAP && card.plate == THORN_PLATE && card.quest < 0);
    assert(!strcmp(card.title, flowers ? "One word" : "A listening king"));
    mark(flowers ? "kingFlowers" : "kingWaiting");
    press(A);
    assert(g.storyNotes && g.page == RECAP);
    assert(strstr(activityNotes(&g.p, card.plate).question, flowers ? "Owlhold" : "throne"));
    mark(flowers ? "afterWord" : "beforeWord");
    press(B);
    press(START);
    assert(g.page == PLAY && !g.storyNotes);
}

void thornCourtWalk(void) {
    journeyTo(HUNT_BOOK);
    throughBriar(true);
    journeyTo(WILD_GATE);
    use(WILD_GATE);
    assert(goal(&g)->site == THORN_DOOR && !g.p.court);
    walkTo(0, -21);
    for (int again = 0; again < 4 && nearest(&g) != THORN_DOOR; again++) {
        journeyTo(THORN_DOOR);
        for (int k = WILD_FOES; k < QUARRY_FOES; k++)
            if (g.enemy[k].hp > 0 && g.enemy[k].memory)
                beat(k, true, NULL, NULL);
    }
    use(THORN_DOOR);
    assert(g.p.area == THORN_COURT && g.p.court == ENTERED_COURT);
    assert(goal(&g)->site == KEEP_ORDER && sites[KEEP_ORDER].z < COURT_LINE);
    assert(strstr(hintFor(&g, g.p.tracked), "root west") && !inDanger(&g.p));
    mark("courtThreshold");
    journeyTo(KEEP_ORDER);
    readSite(KEEP_ORDER, "UNTIL I SEND WORD", "keepOrder");
    assert(goal(&g)->site == FOE_TARGET - KING_FOE && !inDanger(&g.p));
    assert(strstr(hintFor(&g, g.p.tracked), "Danger past"));
    journeyTo(COURT_LAMP);
    readSite(COURT_LAMP, "That's allowed", NULL);
    walkTo(0, -13.6f);
    look(0, 6, .1f);
    mark("thornCourt");
    walkTo(0, -8.4f);
    assert(g.p.court & SAW_KING);
    for (int i = 0; i < CORD_COUNT; i++) {
        beat(CORD_FOES + i, false, NULL, i ? NULL : "firstCord");
        assert(cordsLeft(&g) == 2 - i);
        if (i == 1)
            for (int k = COURT_GANG; k < COURT_END; k++)
                beat(k, true, NULL, NULL);
    }
    beat(KING_FOE, false, "kingRuns", "crownDown");
    assert((g.p.court & BEAT_KING) && goal(&g)->site == THORN_THRONE);
    resumeTrip();
    assert(!hostile(&g, KING_FOE) && !cordsLeft(&g));
    kingInBook(false);
    journeyTo(THORN_THRONE);
    readSite(THORN_THRONE, "Then you say it. 'Word.'", "sentWord");
    resumeTrip();
    kingInBook(true);
    assert(huntBookDue(&g.p));
    readSite(THORN_THRONE, "snoring", "roseArch");
    journeyTo(COURT_OUT);
    use(COURT_OUT);
    assert(g.p.area == THORNWILD);
    assert(goal(&g)->site == WILD_OUT && strstr(hintFor(&g, g.p.tracked), "Owlhold"));
    for (int again = 0; again < 4 && nearest(&g) != WILD_OUT; again++) {
        journeyTo(WILD_OUT);
        for (int k = WILD_FOES; k < QUARRY_FOES; k++)
            if (inDanger(&g.p) && g.enemy[k].hp > 0 && g.enemy[k].memory)
                beat(k, true, NULL, NULL);
    }
    journeyTo(THISTLE);
    greetReader(THISTLE, "netPlan");
    askReader("note by the lamp", "rightSoup");
    askReader("who won", "byMiles");
    hangUp();
    journeyTo(WILD_OUT);
    use(WILD_OUT);
    walkTo(0, 8.6f);
    walkTo(0, 5);
    throughBriar(false);
    journeyTo(HUNT_BOOK);
    readSite(HUNT_BOOK, "You just SAID it?", "captain");
    assert(wardenRank(&g.p) == WARDEN_CAPTAIN && g.p.court == COURT_BITS);
    resumeTrip();
    assert(!huntBookDue(&g.p));
    assert(strstr(activityNotes(&g.p, THORN_PLATE).question, "Captain"));
    Game back = g;
    back.p.area = THORN_COURT;
    assert(strstr(hintFor(&back, back.p.tracked), "by the lamp"));
    assert(!strstr(hintFor(&back, back.p.tracked), "hunt book"));
    puts("PASS an old order, three cords, a tired king, one word and a Warden Captain");
}
// A finished 0.79 traveler, straight out of that release, walks on from the hedge.
void wildOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    Save old = g.p;
    assert(!old.wild && !old.court && (old.briar & BEAT_OLD_HEDGE) && wardenRank(&old) == LAMP_WARDEN);
    journeyTo(WILD_GATE);
    use(WILD_GATE);
    assert(g.p.area == THORNWILD);
    pauseSteps(20);
    journeyTo(THISTLE);
    greetReader(THISTLE, NULL);
    hangUp();
    resumeTrip();
    resumeTrip();
    assert(g.p.wild == (ENTERED_WILD | MET_THISTLE) && !g.p.court && g.p.gold == old.gold && g.p.xp == old.xp &&
           samePages(finishedStories(&g.p), finishedStories(&old)) && g.p.march == old.march &&
           g.p.tracks == old.tracks && g.p.choir == old.choir && g.p.crypt == old.crypt &&
           g.p.frost == old.frost && g.p.briar == old.briar && g.p.outfit == old.outfit &&
           !memcmp(g.p.jobs, old.jobs, sizeof old.jobs));
    puts("PASS a finished 0.79 traveler meets Thistle and keeps every earlier record");
}
static const Save byTheKettle = {.hp = 100, .area = THORNWILD, .z = -23, .knock = ENTERED_BOUGH | MET_JOSS,
                                 .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
                                 .frost = FROST_KNOWN, .briar = BRIAR_BITS,
                                 .wild = READ_HUNTS | ENTERED_WILD | 511 * WILD_SIGNS,
                                 .flags = ARMED, .weapon = SWORD};
static void wildRecords(void) {
    int good = 0;
    Save p = byTheKettle, disk;
    p.area = OWLHOLD;
    p.z = -6;
    for (unsigned k = 0; k <= WILD_BITS; k++) {
        p.wild = k;
        bool ok = !(k & ~3u) || (k & ENTERED_WILD);
        for (int i = 0; i < QUARRIES; i++) {
            unsigned a = k >> (2 + 3 * i), saw = k >> (11 + i) & 1, beat = k >> (14 + i) & 1, paid = k >> (17 + i) & 1;
            ok &= !(a & 2) || (a & 1);
            ok &= !(a & 4) || (a & 2);
            ok &= !(a & 7) || (k & READ_HUNTS);
            ok &= !saw || (a & 4);
            ok &= !beat || saw;
            ok &= !paid || beat;
        }
        ok &= !(k & MET_THISTLE) || (k & ENTERED_WILD);
        assert(validWild(&p) == ok);
        if (!ok)
            continue;
        if (++good % 37)
            continue;
        assert(valid(&p) && writeSave(2, &p) && load(2, &disk) == 1 && disk.wild == k && disk.briar == BRIAR_BITS);
        Save calm = p;
        calm.wild = 0;
        for (int q = 0; q < QUEST_COUNT; q++)
            assert(completed(&calm, q) == completed(&p, q));
        assert(wardenRank(&p) >= wardenRank(&calm));
    }
    p.wild = ENTERED_WILD;
    p.briar = 0;
    assert(!valid(&p)); // Nobody gets past Old Hedge without meeting him.
    p.wild = READ_HUNTS;
    assert(valid(&p));
    p.hold = 0;
    assert(!valid(&p) && !wardenRank(&p));
    printf("PASS %d real histories of the Thornwild, and no quest asks for any\n", good);
}
static void quarries(void) {
    static Game t;
    // With something awake close by, A is for the fight and never for reading.
    Save near = byTheKettle;
    near.wild = READ_HUNTS | ENTERED_WILD;
    near.x = sites[WILD_SIGN].x;
    near.z = sites[WILD_SIGN].z + .8f;
    resume(&t, near);
    t.page = PLAY;
    assert(nearest(&t) == WILD_SIGN);
    t.enemy[WILD_FOES + 3].x = near.x + 2;
    t.enemy[WILD_FOES + 3].z = near.z + 2;
    t.enemy[WILD_FOES + 3].memory = 100;
    assert(nearest(&t) != WILD_SIGN);
    // Nothing is at home until all three of its own signs have been read.
    for (int hunt = 0; hunt < QUARRIES; hunt++) {
        Save p = byTheKettle;
        p.wild = READ_HUNTS | ENTERED_WILD | (unsigned)(3 * WILD_SIGNS) << (3 * hunt);
        resume(&t, p);
        for (int k = 0; k < QUARRIES; k++)
            assert(!hostile(&t, QUARRY_FOES + k));
        t.page = PLAY;
        followSide(&t, SIDE_HUNTS, false);
        assert(goal(&t)->site == WILD_SIGN + 3 * hunt + 2);
        wildVisit(&t, WILD_SIGN + 3 * hunt + 2);
        for (int k = 0; k < QUARRIES; k++)
            assert(hostile(&t, QUARRY_FOES + k) == (k == hunt));
        wildVisit(&t, WILD_SIGN + 3 * hunt + 2); // Reading twice changes nothing.
        assert(signsRead(&t.p, hunt) == 3 && valid(&t.p));
        int n = QUARRY_FOES + hunt;
        assert(goal(&t)->site == FOE_TARGET - n);
        t.enemy[n].hp = 0;
        wildWon(&t, n);
        reachArea(&t);
        assert(spotPin(&t) == HUNT_BOOK && goal(&t)->site == WILD_OUT);
        static const int backRoad[] = {WILD_OUT, BRIAR_OUT, LARCH_GATE, HOLD_DOOR};
        for (int step = 0; step < 4; step++) {
            assert(goal(&t)->site == backRoad[step]);
            interact(&t, backRoad[step]);
            assert(spotPin(&t) == HUNT_BOOK);
        }
        assert(t.p.area == OWLHOLD && goal(&t)->site == HUNT_BOOK);
        Save won = safeProfile(&t), back;
        assert(won.followNotice == SIDE_HUNTS + 1 && valid(&won));
        assert(writeSave(2, &won) && load(2, &back) == SLOT_READY);
        resume(&t, back);
        assert(goal(&t)->site == HUNT_BOOK);
        int gold = t.p.gold;
        wildVisit(&t, HUNT_BOOK);
        assert(huntsPaid(&t.p) == 1 && t.p.gold > gold && areaPin(&t) == THORNWILD);
        assert(goal(&t)->site == HOLD_OUT);
        gold = t.p.gold;
        wildVisit(&t, HUNT_BOOK);
        assert(t.p.gold == gold && t.p.xp == won.xp && valid(&t.p));
    }
    // Rattlebriar runs three times and then it has to think.
    resume(&t, byTheKettle);
    t.page = PLAY;
    t.p.x = -18;
    t.p.z = -4.6f;
    t.p.hp = 100;
    Enemy *e = t.enemy + QUARRY_FOES;
    int runs = 0, was = 0;
    e->memory = 160;
    e->last = (Point){t.p.x, t.p.z};
    for (int i = 0; i < 2600 && !(runs && e->wait > 20 && !e->stun && !e->drive); i++) {
        t.tick++;
        t.p.hp = 100;
        t.invul = 9;
        if (e->stun)
            break;
        advanceEnemy(&t, QUARRY_FOES);
        runs += e->drive && !was;
        was = e->drive;
    }
    assert(runs >= 1 && runs <= 3);
    // Lampwick always hiccups twice. One jump is never enough.
    resume(&t, byTheKettle);
    t.page = PLAY;
    e = t.enemy + QUARRY_FOES + LAMPWICK;
    t.p.x = e->x - 3.4f;
    t.p.z = e->z;
    e->memory = 160;
    e->last = (Point){t.p.x, t.p.z};
    int puffs = 0;
    was = 0;
    for (int i = 0; i < 260 && !e->under; i++) {
        t.tick++;
        t.invul = 9;
        advanceEnemy(&t, QUARRY_FOES + LAMPWICK);
        puffs += e->wave > was;
        was = e->wave;
    }
    assert(puffs == 2);
    // Long Tom whistles once, and his friends go home when he does.
    resume(&t, byTheKettle);
    t.page = PLAY;
    t.p.z = 14;
    e = t.enemy + QUARRY_FOES + LONG_TOM;
    wildTick(&t);
    assert(!hostile(&t, TOM_GANG));
    strike(&t, QUARRY_FOES + LONG_TOM, STAFF, 90);
    wildTick(&t);
    assert(hostile(&t, TOM_GANG) && hostile(&t, TOM_GANG + 1));
    strike(&t, TOM_GANG, STAFF, 200);
    wildTick(&t);
    assert(!hostile(&t, TOM_GANG));
    strike(&t, QUARRY_FOES + LONG_TOM, STAFF, 300);
    assert(!hostile(&t, TOM_GANG + 1) && (t.p.wild & (BEAT_QUARRY << LONG_TOM)) && valid(&t.p));
    resume(&t, t.p);
    assert(!hostile(&t, QUARRY_FOES + LONG_TOM));
    // The line works both ways here too, in every mode, and a fall costs nothing.
    for (int mode = 0; mode < 3; mode++) {
        resume(&t, byTheKettle);
        t.page = PLAY;
        t.opt.mode = mode;
        t.p.z = WILD_LINE - 1;
        for (int i = 0; i < 900; i++) {
            t.tick++;
            combat(&t, (Cmd){0});
            for (int n = WILD_FOES; n < WILD_END; n++)
                assert(!hostile(&t, n) || t.enemy[n].z > WILD_LINE);
        }
        assert(t.p.hp == 100);
        int hp = t.enemy[QUARRY_FOES].hp;
        strike(&t, QUARRY_FOES, MAUL, 50);
        assert(t.enemy[QUARRY_FOES].hp == hp && !canChill(&t, QUARRY_FOES));
    }
    t.p.gold = 77;
    t.p.z = 0;
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == THORNWILD && t.p.z < WILD_LINE && t.p.hp == 100 && t.p.gold == 77);
    // Keepsakes. Cheaper frost for the wick.
    Save p = byTheKettle;
    assert(frostCost(&p) == FROST_COST);
    p.wild = WILD_BITS;
    assert(frostCost(&p) == 9);
    puts("PASS three quarries, three habits, a line that works both ways and a free second try");
}
static void court(void) {
    static Game t;
    Save p = byTheKettle, disk;
    p.wild = WILD_BITS;
    int good = 0;
    for (unsigned k = 0; k <= COURT_BITS; k++) {
        p.court = k;
        bool ok = (!k || (k & ENTERED_COURT)) && (!(k & BEAT_KING) || (k & SAW_KING)) &&
                  (!(k & SENT_WORD) || (k & BEAT_KING)) && (!(k & PAID_KING) || (k & SENT_WORD));
        assert(validCourt(&p) == ok);
        if (!ok)
            continue;
        good++;
        assert(valid(&p) && writeSave(2, &p) && load(2, &disk) == 1 && disk.court == k && disk.wild == WILD_BITS);
        assert(wardenRank(&p) == (k & PAID_KING ? WARDEN_CAPTAIN : THORN_WARDEN));
    }
    p.court = ENTERED_COURT;
    p.wild &= ~(PAID_QUARRY << LONG_TOM);
    assert(!valid(&p) && !courtOpen(&p, THORN_DOOR));
    p.wild = WILD_BITS;
    assert(courtOpen(&p, THORN_DOOR) && !courtOpen(&p, THORN_THRONE));

    p.area = THORN_COURT;
    p.z = -4;
    resume(&t, p);
    t.page = PLAY;
    Enemy *king = t.enemy + KING_FOE;
    assert(hostile(&t, KING_FOE) && cordsLeft(&t) == CORD_COUNT && !hostile(&t, COURT_GANG));
    followSide(&t, SIDE_KING, false);
    assert(goal(&t)->site == FOE_TARGET - KING_FOE);
    courtTick(&t);
    assert(t.p.court & SAW_KING);
    // While he's tied, blows hardly count, and none of them can be the last.
    int hp = king->hp;
    strike(&t, KING_FOE, MAUL, 50);
    assert(king->hp == hp - 12); // Long Tom's trick makes it 60, and the cords leave a fifth.
    for (int i = 0; i < 90; i++)
        strike(&t, KING_FOE, MAUL, 200);
    assert(king->hp == 1 && !(t.p.court & BEAT_KING));
    king->hp = 300;
    // A cord lets go of him, and nothing on the cord ever swings back.
    for (int i = 0; i < CORD_COUNT; i++) {
        assert(goal(&t)->site == FOE_TARGET - (CORD_FOES + i));
        Enemy *cord = t.enemy + CORD_FOES + i;
        for (int k = 0; k < 300; k++) {
            t.tick++;
            advanceEnemy(&t, CORD_FOES + i);
            assert(!cord->wind && !cord->wave && !cord->drive && cord->x == encounters[CORD_FOES + i].x);
        }
        king->stun = 0;
        king->wind = 9;
        strike(&t, CORD_FOES + i, SWORD, 99);
        assert(cordsLeft(&t) == 2 - i && king->stun == TIRED && !king->wind);
        assert(hostile(&t, COURT_GANG) == (i > 0));
        hp = king->hp;
        strike(&t, KING_FOE, SWORD, 20);
        assert(king->hp <= hp - 20);
    }
    king->stun = 0;
    assert(goal(&t)->site == FOE_TARGET - KING_FOE);
    strike(&t, KING_FOE, STAFF, 400);
    assert(goal(&t)->site == THORN_THRONE);
    assert((t.p.court & BEAT_KING) && !hostile(&t, COURT_GANG) && !hostile(&t, COURT_GANG + 1) && valid(&t.p));
    resume(&t, t.p);
    assert(!hostile(&t, KING_FOE) && !cordsLeft(&t));
    // Tied, he stays near the middle. Behind the line nobody is reached, in any mode.
    for (int mode = 0; mode < 3; mode++) {
        resume(&t, p);
        t.page = PLAY;
        t.opt.mode = mode;
        t.p.z = -8;
        for (int i = 0; i < 1500; i++) {
            t.tick++;
            t.p.hp = 100;
            combat(&t, (Cmd){0});
            assert(dist(king->x, king->z - encounters[KING_FOE].z) < 6.5f);
        }
        resume(&t, p);
        t.page = PLAY;
        t.opt.mode = mode;
        t.p.z = COURT_LINE - 2;
        for (int i = 0; i < 900; i++) {
            t.tick++;
            combat(&t, (Cmd){0});
        }
        assert(t.p.hp == 100);
        hp = king->hp;
        strike(&t, KING_FOE, BOW, 60);
        assert(king->hp == hp);
    }
    // Losing costs nothing, and the cords are tied again.
    t.p.z = 0;
    t.p.gold = 77;
    t.enemy[CORD_FOES].hp = 0;
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == THORN_COURT && t.p.z < COURT_LINE && t.p.hp == 100 &&
           t.p.gold == 77 && cordsLeft(&t) == CORD_COUNT);
    // The rose crown answers a perfect guard, and only a perfect one.
    for (int crown = 0; crown < 2; crown++)
        for (int perfect = 0; perfect < 2; perfect++) {
            Save q = p;
            q.court = crown ? COURT_BITS : ENTERED_COURT;
            q.area = THORNWILD;
            q.z = 0;
            resume(&t, q);
            t.page = PLAY;
            t.p.hp = 50;
            t.energy = 100;
            t.shield = 1;
            t.fight.parry = perfect;
            t.invul = t.dodge = 0;
            hurt(&t, WILD_FOES, false);
            if (perfect ? t.p.hp != 50 + crown * ROSE_HEALTH : t.p.hp >= 50)
                fprintf(stderr, "Crown %d perfect %d leaves %d\n", crown, perfect, t.p.hp);
            assert(perfect ? t.p.hp == 50 + crown * ROSE_HEALTH : t.p.hp < 50);
        }
    printf("PASS %d real histories of the Thorn Court, three cords, a tired king and a rose crown\n", good);
}
// A full purse must not defer a promotion or wipe out a bounty.
// At the last page alone the old book could promise 100 and pay nothing.
static void lastPage(void) {
    static Game t;
    Save p = byTheKettle, back;
    p.area = OWLHOLD;
    p.z = -6;
    p.tracked = Q_BELL;
    p.huntPay = 1;
    assert(!valid(&p));
    p.huntPay = 0;
    for (int k = 0; k <= QUARRIES; ++k) {
        bool captain = k == QUARRIES;
        int amount = captain ? 100 : hunts[k].coins;
        p.wild = captain ? WILD_BITS : WILD_BITS & ~(PAID_QUARRY << k);
        p.court = captain ? COURT_BITS & ~PAID_KING : 0;
        for (int space = 0; space <= amount + 1; ++space) {
            p.gold = MAX_COINS - space;
            assert(valid(&p));
            resume(&t, p);
            interact(&t, HUNT_BOOK);
            int paid = space < amount ? space : amount;
            assert(t.page == TALK && t.save && valid(&t.p) && t.p.xp == p.xp);
            assert(wardenRank(&t.p) == (captain ? WARDEN_CAPTAIN : THORN_WARDEN));
            assert(t.p.gold == p.gold + paid && t.p.huntPay == (unsigned)(amount - paid));
            if (t.p.huntPay) {
                char due[64];
                snprintf(due, sizeof due, "Brock keeps %u coin%s in the book for you.", t.p.huntPay, t.p.huntPay == 1 ? "" : "s");
                assert(strstr(t.msg, due) && !strstr(t.msg, "100 coins,"));
            } else
                assert(strstr(t.msg, captain ? "100 coins," : hunts[k].paid));
            Save issued = safeProfile(&t);
            resume(&t, issued);
            wildVisit(&t, HUNT_BOOK);
            assert(!t.save && t.p.huntPay == issued.huntPay && t.p.gold == issued.gold);
            t.p.gold -= amount;
            wildVisit(&t, HUNT_BOOK);
            assert(t.p.gold == p.gold && !t.p.huntPay);
            wildVisit(&t, HUNT_BOOK);
            assert(t.p.gold == p.gold && t.p.xp == p.xp);
        }
    }

    // Three unsigned pages, then the crown. Leave other people's money
    // alone. Bring all three balances through the same pair of banks.
    p.wild = WILD_BITS & ~(7u * PAID_QUARRY);
    p.court = 0;
    p.gold = MAX_COINS;
    p.tackle = MET_FATHOM;
    resume(&t, p);
    t.rod.kind = OLD_FISH;
    t.rod.size = fishes[OLD_FISH].low;
    landed(&t);
    assert(clubVisit(&t, BURDOCK));
    assert(t.p.fishPay == 4 && t.p.clubPay == 5 && !t.p.huntPay);
    for (int k = 0; k < QUARRIES; ++k) {
        assert(huntBookDue(&t.p) && strstr(wildVisit(&t, HUNT_BOOK), hunts[k].paid));
        assert(huntsPaid(&t.p) == k + 1 && valid(&t.p));
        Save bad = t.p;
        ++bad.huntPay;
        assert(!valid(&bad));
    }
    assert(t.p.huntPay == 100 && courtOpen(&t.p, THORN_DOOR));
    assert(strstr(wildVisit(&t, HUNT_BOOK), "very small crown"));
    t.p.court = COURT_BITS & ~PAID_KING;
    assert(strstr(wildVisit(&t, HUNT_BOOK), "Captain"));
    assert(t.p.huntPay == 200 && t.p.court == COURT_BITS && valid(&t.p));
    p = safeProfile(&t);
    ++p.huntPay;
    assert(!valid(&p) && !writeSave(2, &p));
    --p.huntPay;
    assert(writeSave(2, &p) && load(2, &back) == SLOT_READY && back.huntPay == 200);
    resume(&t, back);
    followSpot(&t, HEALER);
    int pin = t.pin;
    openMoney(&t);
    step(&t, (Cmd){.hit = SHOT, .held = SHOT});
    assert(t.page == MONEY && t.pin == pin && strstr(t.msg, "Purse full"));
    --t.p.gold;
    step(&t, (Cmd){.hit = SHOT | R, .held = SHOT | R});
    assert(t.page == MONEY && t.pin == pin);
    step(&t, (Cmd){.hit = SHOT, .held = SHOT});
    assert(t.page == PLAY && spotPin(&t) == HUNT_BOOK && t.p.tracked == Q_BELL);
    reachSpot(&t);
    assert(spotPin(&t) == HUNT_BOOK && goal(&t)->site == HUNT_BOOK);
    assert(strstr(wildVisit(&t, HUNT_BOOK), "other 199"));
    assert(t.p.gold == MAX_COINS && t.p.huntPay == 199 && spotPin(&t) != HUNT_BOOK);
    p = safeProfile(&t);
    p.gold -= 200;
    assert(writeSave(2, &p) && load(2, &back) == SLOT_READY && back.huntPay == 199);
    resume(&t, back);
    assert(strstr(wildVisit(&t, HUNT_BOOK), "bookmark"));
    assert(!t.p.huntPay && t.p.gold == MAX_COINS - 1 && t.p.fishPay == 4 && t.p.clubPay == 5);
    assert(strstr(wildVisit(&t, HUNT_BOOK), "pressed rose") && t.p.gold == MAX_COINS - 1);
    openMoney(&t);
    pin = t.pin;
    moneyInput(&t, SHOT);
    assert(t.page == MONEY && t.pin == pin);
    puts("PASS all four hunt awards, exact and short, 200 held, one taken, two keepers and a return");
}
void thornwildChecks(void) {
    lastPage();
    wildRecords();
    quarries();
    court();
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
