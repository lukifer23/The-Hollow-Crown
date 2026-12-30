#include "pilot.h"
#include "conversations.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Dot's hunt book, from the first page to the last. One of each kind of ending.
static void reads(int site, const char *word, const char *frame) {
    signSays(site, word, frame);
    if (g.page != PLAY)
        press(B);
}
static void toBell(int stop) { // Following the marker, like anybody else
    if (farStopOf(g.p.area) == stop)
        return;
    if (!beenTo(&g.p, stop)) { // The first time, you walk
        toBell(farStops[stop].from);
        travelTo(bellSite(stop));
        assert(beenTo(&g.p, stop));
        return;
    }
    strollTo(bellSite(farStopOf(g.p.area)));
    ringFor(stop);
}
static void follow4(int k, const char *clueShot, const char *gateShot) {
    static const char *const word[HOLLOWS][TRAIL_CLUES] = {{"dead straight", "Forty rows", "PLEASE STOP"}, {"Then a hop", "Six buckets", "squelching"}, {"on a mountain", "Four candles", "red scarf"}, {"leaning left", "spider", "Plonk"}};
    for (int i = 0; i < TRAIL_CLUES; i++) {
        int site = FIRST_CLUE + k * TRAIL_CLUES + i;
        assert(cluesRead(&g.p, k) == i && !hollowOpen(&g.p, HOLLOW_GATE + k));
        toBell(farStopOf(nuisances[k].land));
        assert(secondSite(&g.p) == site && sideSite(&g.p, SIDE_SECOND) == site);
        strollTo(site);
        if (!i && clueShot) {
            look(sites[site].x, sites[site].z + 1.4f, .16f);
            mark(clueShot);
        }
        reads(site, word[k][i], NULL);
        assert(spotPin(&g) == (i == TRAIL_CLUES - 1 ? HOLLOW_GATE + k : site + 1)); // Nobody has to go back to the board
    }
    assert(cluesRead(&g.p, k) == TRAIL_CLUES && secondSite(&g.p) == HOLLOW_GATE + k);
    strollTo(HOLLOW_GATE + k);
    if (gateShot) {
        look(sites[HOLLOW_GATE + k].x, sites[HOLLOW_GATE + k].z + 1.4f, .02f);
        mark(gateShot);
    }
    use(HOLLOW_GATE + k);
    assert(g.p.area == nuisances[k].area && hollowOf(g.p.area) == k && valid(&g.p));
    int health = g.p.hp;
    for (int i = 0; i < 200; i++) { // It stays on its own side of the line
        cmd((Cmd){0});
        assert(g.p.hp >= health);
    }
}
static void nudgeTo(float x, float z, float near, unsigned held) {
    float dx = x - g.p.x, dz = z - g.p.z, a = atan2f(dx, dz) - g.p.yaw;
    bool there = dist(dx, dz) < near;
    cmd((Cmd){.held = held, .x = there ? 0 : sinf(a), .z = there ? 0 : cosf(a), .turn = clamp(remainderf(a, 2 * PI) * 3, -1, 1)});
}
static void singTo(int n, const char *frame) { // Once it's worn out
    Enemy *e = g.enemy + n;
    for (int i = 0; i < 4000 && e->hp > 0; i++) {
        if (tired(&g, n) && g.mana >= lullCost(&g.p) && !g.attack && !g.dodge && !g.y && nearTired(&g) == n) {
            if (frame)
                mark(frame), frame = NULL;
            cmd((Cmd){.held = L, .hit = g.shield ? A : L});
            continue;
        }
        bool open = e->stun || e->chill;
        nudgeTo(e->x, e->z, 1.9f, open && !tired(&g, n) ? X : g.shield || e->wind ? L : 0);
    }
    assert(e->hp <= 0);
}
static void leave(int k, const char *find, const char *restWord, const char *frame) {
    assert(settledIt(&g.p, k) && !g.p.supper);
    pauseSteps(STILL_TICKS + 20);
    strollTo(HOLLOW_FIND + k);
    reads(HOLLOW_FIND + k, find, NULL);
    strollTo(HOLLOW_REST + k);
    if (frame) {
        trailTo(sites[HOLLOW_REST + k].x, sites[HOLLOW_REST + k].z - 2.6f);
        look(sites[HOLLOW_REST + k].x, sites[HOLLOW_REST + k].z + 1, .1f);
        mark(frame);
    }
    reads(HOLLOW_REST + k, restWord, NULL);
    strollTo(HOLLOW_LAMP + k);
    reads(HOLLOW_LAMP + k, "SAFE HERE", NULL);
    assert(g.p.hp == 100);
    strollTo(HOLLOW_OUT + k);
    use(HOLLOW_OUT + k);
    assert(g.p.area == nuisances[k].land && spotPin(&g) == SECOND_BOOK && valid(&g.p));
}
void dotsBookWalk(void) {
    assert(huntsPaid(&g.p) == QUARRIES && !g.p.second && sideOpen(&g.p, SIDE_SECOND) && sideSite(&g.p, SIDE_SECOND) == SECOND_BOOK && !knowsLull(&g.p));
    strollTo(SECOND_BOOK);
    look(sites[SECOND_BOOK].x, sites[SECOND_BOOK].z - .9f, .3f);
    mark("dotsBook");
    reads(SECOND_BOOK, "hmm, hmm, HMMM", "dotsSong");
    assert(knowsLull(&g.p) && g.p.weapon && spotPin(&g) == secondSite(&g.p));
    // The harp: jump the notes, and turn whichever peg is shining
    follow4(TANGLE_HARP, "leaningMushrooms", "hummingGate");
    int n = HOLLOW_FOES + TANGLE_HARP;
    trailTo(0, -7);
    bool seen = false;
    for (int go = 0; go < 6000 && g.enemy[n].hp > 0; go++) {
        Enemy *e = g.enemy + n;
        if (e->stun) {
            if (tired(&g, n) && g.mana >= lullCost(&g.p)) {
                singTo(n, "tiredHarp");
                break;
            }
            nudgeTo(e->x, e->z, 2, X);
            continue;
        }
        const Point *d = harpPegs + g.hollow.peg;
        Point at = {d->x * .86f, d->z};
        if (!seen && e->wave > 4) {
            mark("jumpTheNotes");
            seen = true;
        }
        if (nearest(&g) == HARP_PEG + g.hollow.peg && !g.y)
            press(A);
        else
            nudgeTo(at.x, at.z, .3f, 0);
    }
    assert(seen && settledIt(&g.p, TANGLE_HARP) && (g.p.second & (unsigned)SANG_IT << TANGLE_HARP));
    leave(TANGLE_HARP, "last page of a tune", "end of the tune", "harpAsleep");
    // The pump: walk it over a drain
    follow4(THE_SPOUT, NULL, NULL);
    n = HOLLOW_FOES + THE_SPOUT;
    trailTo(0, -7);
    seen = false;
    for (int go = 0; go < 6000 && g.enemy[n].hp > 0; go++) {
        Enemy *e = g.enemy + n;
        if (e->stun) {
            if (!seen)
                mark("downTheDrain"), seen = true;
            nudgeTo(e->x, e->z, 1.7f, X);
        } else {
            const Point *best = hollowProps[THE_SPOUT];
            for (int i = 1; i < LAIR_PROPS; i++)
                if (dist(hollowProps[THE_SPOUT][i].x - g.p.x, hollowProps[THE_SPOUT][i].z - g.p.z) < dist(best->x - g.p.x, best->z - g.p.z))
                    best = hollowProps[THE_SPOUT] + i;
            float x = best->x - e->x, z = best->z - e->z, d = fmaxf(.1f, dist(x, z)); // Stand on the far side of it
            nudgeTo(best->x + 2.4f * x / d, best->z + 2.4f * z / d, .4f, g.energy > 12 && e->wind ? L : 0);
        }
    }
    fprintf(stderr, "     the spout has %d left at %.1f %.1f, traveler %.1f %.1f with %d\n", g.enemy[n].hp, g.enemy[n].x, g.enemy[n].z, g.p.x, g.p.z, g.p.hp);
    assert(seen && settledIt(&g.p, THE_SPOUT) && !(g.p.second & (unsigned)SANG_IT << THE_SPOUT));
    leave(THE_SPOUT, "all wishes", "has a bucket now", "spoutAsleep");
    // The plow: stand by some hay, and then don't
    follow4(OLD_HARROW, "deadStraight", NULL);
    n = HOLLOW_FOES + OLD_HARROW;
    trailTo(0, -4);
    winAgainst(n, "harrowRush", NULL);
    leave(OLD_HARROW, "There isn't a bus", "This was the corner", "harrowAsleep");
    // The draught: shut a door on it
    follow4(THE_DRAUGHT, "aDoorOnItsOwn", "coldGate");
    n = HOLLOW_FOES + THE_DRAUGHT;
    trailTo(0, -7);
    seen = false;
    for (int go = 0; go < 8000 && g.enemy[n].hp > 0; go++) {
        Enemy *e = g.enemy + n;
        if (e->stun) {
            if (!seen)
                mark("slam"), seen = true;
            nudgeTo(e->x, e->z, 1.7f, X);
            continue;
        }
        int door = 0;
        for (int i = 1; i < LAIR_PROPS; i++)
            if (dist(hollowProps[THE_DRAUGHT][i].x - g.p.x, hollowProps[THE_DRAUGHT][i].z - g.p.z) < dist(hollowProps[THE_DRAUGHT][door].x - g.p.x, hollowProps[THE_DRAUGHT][door].z - g.p.z))
                door = i;
        const Point *d = hollowProps[THE_DRAUGHT] + door;
        if (!g.hollow.door[door] && !e->steady && dist(e->x - d->x, e->z - d->z) < 4.2f && nearest(&g) == HOLLOW_DOOR + door && !g.shield)
            press(A);
        else
            nudgeTo(d->x, d->z - 1, .35f, e->wind && g.energy > 12 ? L : 0);
    }
    fprintf(stderr, "     the draught has %d left at %.1f %.1f, traveler %.1f %.1f with %d, wait %d, steady %d, slammed %d\n", g.enemy[n].hp, g.enemy[n].x, g.enemy[n].z, g.p.x, g.p.z, g.p.hp, g.enemy[n].wait, g.enemy[n].steady, seen);
    assert(seen && settledIt(&g.p, THE_DRAUGHT));
    leave(THE_DRAUGHT, "there's a draught", "inside at last", "draughtAsleep");
    // Four ticks, and four things to keep
    assert(secondSite(&g.p) == SECOND_BOOK && !sideDone(&g.p, SIDE_SECOND));
    toBell(MAP_OWLHOLD);
    static const char *const paid[HOLLOWS] = {"one tooth", "washer", "red scarf", "spare string"};
    for (int k = 0; k < HOLLOWS; k++) {
        int gold = g.p.gold;
        strollTo(SECOND_BOOK);
        reads(SECOND_BOOK, paid[k], NULL);
        assert(thanked(&g.p, k) && g.p.gold == gold + 40 && research(&g.p, nuisances[k].page) == FIELD_NOTE);
    }
    look(sites[SECOND_BOOK].x, sites[SECOND_BOOK].z - .9f, .3f);
    mark("fourTicks");
    reads(SECOND_BOOK, "DOT'S BOOK", NULL);
    assert(sideDone(&g.p, SIDE_SECOND) && !sideOpen(&g.p, SIDE_SECOND) && valid(&g.p));
    resumeTrip();
    puts("PASS a book in crayon, twelve clues, one lullaby and four things settled");
}

static Game t;
static Save trail(int k) { // Just inside, with everything read
    return (Save){.hp = 100, .area = nuisances[k].area, .z = -13, .gold = 60, .flags = ARMED, .weapon = SWORD, .hold = HOLD_BITS, .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .briar = BRIAR_BITS, .wild = WILD_BITS,
                  .second = READ_SECOND | 0xfffu * CLUE | 15u * ENTERED_HOLLOW};
}
static void stand(Save p) {
    resume(&t, p);
    t.page = PLAY;
    assert(t.p.area == p.area);
}
static bool may(unsigned second, unsigned thanks) {
    Save p = trail(0);
    p.area = SPINE, p.x = 0, p.z = -20, p.second = second, p.thanks = thanks;
    return validSecond(&p);
}
static void passing(int ticks) {
    for (int i = 0; i < ticks; i++) {
        t.tick++;
        combat(&t, (Cmd){0});
        hollowTick(&t);
    }
}
// Dot pays for four pages. What doesn't fit waits next door with Brock's.
static void dotsCoins(void) {
    Save p = trail(0), back;
    p.area = OWLHOLD, p.x = 0, p.z = -6; // The open floor in front of both stands
    p.second = SECOND_BITS, p.court = COURT_BITS;
    p.huntPay = 201; // Every one of Brock's pages, and one coin nobody earned
    assert(!valid(&p));
    p.huntPay = 0;
    for (int space = 0; space <= DOT_COINS + 1; space++) {
        p.gold = MAX_COINS - space;
        assert(valid(&p));
        stand(p);
        int paid = space < DOT_COINS ? space : DOT_COINS;
        assert(hollowVisit(&t, SECOND_BOOK) && t.save && thanked(&t.p, 0) && valid(&t.p));
        assert(t.p.gold == p.gold + paid && t.p.huntPay == (unsigned)(DOT_COINS - paid));
        t.p.gold -= 2 * DOT_COINS;
        int gold = t.p.gold, owed = t.p.huntPay;
        wildVisit(&t, HUNT_BOOK);
        assert(t.p.gold == gold + owed && !t.p.huntPay);
        wildVisit(&t, HUNT_BOOK);
        assert(t.p.gold == gold + owed);
    }
    p.gold = MAX_COINS;
    p.huntPay = 200;
    stand(p);
    for (int k = 0; k < HOLLOWS; k++) {
        const char *said = hollowVisit(&t, SECOND_BOOK);
        // The whole line has to fit in the speech box, coins and all.
        assert(strlen(said) < sizeof t.msg && strstr(said, nuisances[k].paid) && strstr(said, "Brock has 40 for you."));
        assert(nuisancesThanked(&t.p) == k + 1 && t.p.huntPay == 200u + (k + 1) * DOT_COINS && t.p.gold == MAX_COINS);
        Save more = t.p;
        ++more.huntPay;
        assert(valid(&t.p) && !valid(&more));
    }
    assert(strstr(hollowVisit(&t, SECOND_BOOK), "DOT'S BOOK") && t.p.huntPay == 360);
    Save kept = safeProfile(&t);
    assert(writeSave(2, &kept) && load(2, &back) == SLOT_READY && back.huntPay == 360 && back.thanks == kept.thanks);
    back.gold -= 359;
    stand(back);
    assert(strstr(wildVisit(&t, HUNT_BOOK), "other 1 back") && t.p.huntPay == 1 && t.p.gold == MAX_COINS);
    --t.p.gold;
    assert(strstr(wildVisit(&t, HUNT_BOOK), "bookmark") && !t.p.huntPay && t.p.gold == MAX_COINS);
    puts("PASS Dot's four pages at every short payment, 360 held with Brock's, reloaded and collected once");
}
void hollowChecks(void) {
    dotsCoins();
    enum { ALL = 0xfff * CLUE, IN = READ_SECOND | 7 * CLUE | ENTERED_HOLLOW };
    assert(may(0, 0) && may(READ_SECOND, 0) && may(READ_SECOND | CLUE, 0) && may(READ_SECOND | 3 * CLUE, 0) && may(IN, 0) && may(IN | SAW_NUISANCE | SETTLED_IT | SANG_IT, THANKED | TUCKED_AWAY) && may(SECOND_BITS, THANKS_BITS));
    assert(!may(CLUE, 0) && !may(READ_SECOND | 2 * CLUE, 0) && !may(READ_SECOND | 5 * CLUE, 0) && !may(READ_SECOND | 3 * CLUE | ENTERED_HOLLOW, 0) && !may(IN | SETTLED_IT, 0) && !may(IN | SAW_NUISANCE | SANG_IT, 0) &&
           !may(IN, THANKED) && !may(READ_SECOND, TUCKED_AWAY) && !may(SECOND_BITS + 1u, 0) && !may(SECOND_BITS, THANKS_BITS + 1));
    Save none = trail(0);
    none.wild = 0, none.area = SPINE;
    assert(!validSecond(&none) && !secondOpen(&none)); // Brock's comes first
    Save home = trail(0); // A notice of its own never hides anybody else's
    home.area = SPINE, home.z = -20, home.wild = 0, home.second = 0, home.flags |= DEED;
    assert(!sideOpen(&home, SIDE_SECOND) && sideOpen(&home, SIDE_TUNES) && sideOpen(&home, SIDE_FRIENDS) && sideOpen(&home, SIDE_SNUG));
    // Every clue is somewhere to stand, and well away from the last. No gate is on a road.
    for (int k = 0; k < HOLLOWS; k++) {
        const Site *gate = sites + HOLLOW_GATE + k;
        assert(!solid(gate->area, gate->x, gate->z, .4f) && signedDanger(nuisances[k].area) && !onTrail(gate->area, gate->x, gate->z, .5f));
        for (int i = 0; i < TRAIL_CLUES; i++) {
            const Site *a = sites + FIRST_CLUE + k * TRAIL_CLUES + i, *b = i ? a - 1 : NULL;
            if (solid(a->area, a->x, a->z, .4f))
                fprintf(stderr, "%s is inside something\n", a->name);
            assert(a->area == nuisances[k].land && !solid(a->area, a->x, a->z, .4f) && (!b || dist(a->x - b->x, a->z - b->z) > 15));
        }
        assert(strstr(gate->name, "Danger") && strlen(nuisances[k].notice) <= 157 && strlen(nuisances[k].paid) <= 157 && strlen(nuisances[k].asleep) <= 157);
    }
    // The gold line, in all three modes. Nothing goes over it, either way.
    for (int k = 0; k < HOLLOWS; k++)
        for (int mode = 0; mode < 3; mode++)
            for (int at = -1; at <= 1; at++) {
                Save p = trail(k);
                p.x = 3 * at, p.z = HOLLOW_LINE - 1.2f;
                stand(p);
                t.opt.mode = mode;
                int n = HOLLOW_FOES + k, hp = t.enemy[n].hp;
                assert(hostile(&t, n));
                for (int i = 0; i < 1500; i++) {
                    passing(1);
                    assert(t.enemy[n].z > HOLLOW_LINE && t.p.hp == 100);
                }
                strike(&t, n, BOW, 60);
                assert(t.enemy[n].hp == hp);
            }
    // Each has one good answer to it, and an ordinary sword still gets there in the end.
    for (int k = 0; k < HOLLOWS; k++) {
        Save p = trail(k);
        p.z = -5;
        stand(p);
        int n = HOLLOW_FOES + k;
        Enemy *e = t.enemy + n;
        e->yaw = PI; // Facing whoever's come in
        int hp = e->hp;
        strike(&t, n, SWORD, 12);
        int before = hp - e->hp;
        assert(before > 0 && before < 12);
        if (k == OLD_HARROW)
            e->stun = 60;
        else if (k == THE_SPOUT) {
            e->x = hollowProps[k][0].x, e->z = hollowProps[k][0].z;
            hollowTick(&t);
        } else if (k == THE_DRAUGHT) {
            hollowVisit(&t, HOLLOW_DOOR);
            assert(!e->stun); // It wasn't close enough
            passing(DOOR_SHUT + 1);
            e->x = hollowProps[k][0].x + 2, e->z = hollowProps[k][0].z;
            hollowVisit(&t, HOLLOW_DOOR);
        } else
            for (int i = 0; i < 3; i++) {
                assert(!e->stun);
                int wrong = (t.hollow.peg + 1) % PEGS_ROUND, quiet = t.hollow.quiet;
                hollowVisit(&t, HARP_PEG + wrong);
                assert(t.hollow.quiet == quiet);
                hollowVisit(&t, HARP_PEG + t.hollow.peg);
            }
        assert(e->stun);
        hp = e->hp;
        strike(&t, n, SWORD, 12);
        assert(hp - e->hp > 2 * before);
        assert(!tired(&t, n));
        e->hp = encounters[n].hp / 3;
        if (!tired(&t, n))
            fprintf(stderr, "%s, %d left at %.1f %.1f, stands wide awake\n", encounters[n].name, e->hp, e->x, e->z);
        assert(tired(&t, n));
        // The song reaches it, costs what it says, and pays the same as a fight.
        t.p.x = e->x, t.p.z = e->z - 2.4f, t.mana = 100, t.attack = t.cool = 0;
        assert(askLull(&t, (Cmd){.held = L, .hit = A}));
        t.fight.askLull = false;
        int gold = t.p.gold;
        lullSpell(&t);
        assert(settledIt(&t.p, k) && t.p.second & (unsigned)SANG_IT << k && t.p.gold == gold + 40 && e->hp <= 0 && valid(&t.p));
        passing(STILL_TICKS + 2);
        wakeHollow(&t);
        assert(!hostile(&t, n) && hollowOpen(&t.p, HOLLOW_REST + k));
        hollowVisit(&t, HOLLOW_FIND + k);
        gold = t.p.gold;
        hollowVisit(&t, HOLLOW_FIND + k); // Only once
        assert(t.p.thanks & (unsigned)TUCKED_AWAY << k && t.p.gold == gold);
        t.p.area = OWLHOLD, t.p.hp = 100;
        for (int i = 0; i < 64 && (!i || solid(OWLHOLD, t.p.x, t.p.z, .35f)); i++) // Somewhere to stand and read
            t.p.x = sites[SECOND_BOOK].x + (1 + i * .03f) * sinf(i * .4f), t.p.z = sites[SECOND_BOOK].z + (1 + i * .03f) * cosf(i * .4f);
        hollowVisit(&t, SECOND_BOOK);
        if (!thanked(&t.p, k) || t.p.gold != gold + 40 || !valid(&t.p))
            fprintf(stderr, "%d%d%d%d%d %.1f %.1f in something %d\n", validSecond(&t.p), validVisits(&t.p), validHold(&t.p), validConversations(&t.p), validGully(&t.p), t.p.x, t.p.z, solid(OWLHOLD, t.p.x, t.p.z, .31f)),
            fprintf(stderr, "%s: thanked %d, coins %d to %d, valid %d, msg %s\n", encounters[n].name, thanked(&t.p, k), gold, t.p.gold, valid(&t.p), t.msg);
        assert(thanked(&t.p, k) && t.p.gold == gold + 40 && valid(&t.p));
        Save back, kept = t.p;
        assert(writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.second == kept.second && back.thanks == kept.thanks);
    }
    { // A full book and a fire at home, in the one save
        Save all = beenEverywhere(), back;
        all.snug |= FIRE_LIT;
        assert(valid(&all) && all.second == SECOND_BITS && all.games && writeSave(g.slot, &all) && load(g.slot, &back) == SLOT_READY && back.second == all.second && back.thanks == all.thanks && back.snug == all.snug && back.games == all.games);
    }
    // Knocking one flat works as well, and doesn't say that you sang.
    Save p = trail(THE_SPOUT);
    p.z = -5;
    stand(p);
    strike(&t, HOLLOW_FOES + THE_SPOUT, SWORD, 2000);
    assert(settledIt(&t.p, THE_SPOUT) && !(t.p.second & (unsigned)SANG_IT << THE_SPOUT) && valid(&t.p));
    // Turnips give you fair warning, and then don't.
    p = trail(OLD_HARROW);
    p.x = 9, p.z = 9;
    stand(p);
    t.enemy[HOLLOW_FOES].hp = 1, t.enemy[HOLLOW_FOES].stun = 900;
    t.hollow.furrow[0] = (Furrow){{9, 9}, SPROUT_TICKS};
    t.invul = 0;
    for (int i = 0; i < SPROUT_TICKS - SPROUT_UP - 1; i++) {
        hollowTick(&t);
        assert(t.p.hp == 100);
    }
    hollowTick(&t);
    assert(t.p.hp < 100);
    // The song works on anything small and tired, and never on somebody who's leading, or on a friend.
    int slept = 0;
    for (int n = 0; n < ENCOUNTERS; n++) {
        if (bigFoe(n) && !hollowFoe(n))
            continue;
        memset(&t, 0, sizeof t);
        t.p = trail(0), t.p.area = encounters[n].area, t.page = PLAY;
        t.enemy[n] = (Enemy){.x = encounters[n].x, .z = encounters[n].z, .hp = encounters[n].hp};
        t.p.x = encounters[n].x, t.p.z = encounters[n].z + .4f;
        assert(!tired(&t, n));
        t.enemy[n].hp = 1;
        slept += tired(&t, n);
        assert(!(tired(&t, n) && (n == CAPTAIN || n == VESPER)));
    }
    assert(slept > 40);
    // What you keep: a cheaper song, longer staggers, harder arrows and a quicker breath
    Save q = trail(0);
    q.area = SPINE, q.x = 0, q.z = -20;
    assert(lullCost(&q) == LULL_COST);
    q.second = SECOND_BITS, q.thanks = 15;
    assert(lullCost(&q) == 9 && nuisancesThanked(&q) == HOLLOWS && valid(&q));
    float breath[2];
    for (int k = 0; k < 2; k++) {
        q.thanks = k ? 15 : 0;
        stand(q);
        t.energy = 20;
        for (int i = 0; i < 60; i++)
            step(&t, (Cmd){0});
        breath[k] = t.energy - 20;
    }
    assert(breath[0] > 5 && breath[1] > 1.15f * breath[0]);
    for (int i = 0; i < SITES; i++)
        if (i >= SECOND_BOOK && i <= HOLLOW_LAST)
            assert(strlen(sites[i].name) > 3 && sites[i].area >= 0);
    printf("PASS twelve clues, four gold lines, a song that %d kinds of trouble will sleep to\n", slept);
}
