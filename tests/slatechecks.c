#include "charge.h"
#include "conversations.h"
#include <string.h>

// Independent construction of the record. The letter and mitten are
// optional. A sign comes before a wait or an entry, a sheltered passage
// needs all three rubbings, and supper puts the letter into your hands.
enum { AT_ARCH = AVIS_SIGN | AVIS_HERE };
static const Save cut = {.hp = 100, .area = TOLL_CUT, .z = SLATE_REFUGE, .lateCart = AT_ARCH,
                         .flags = HEARD | ARMED, .weapon = SWORD, .tracked = Q_LAST_CART,
                         .gold = 19, .xp = 123};
static void recordsOfPassage(void) {
    static bool known[65536];
    known[0] = true;
    for (int clues = 1; clues <= 7; clues++)
        for (int later = 0; later <= 32; later += 32) {
            unsigned k = later + clues;
            known[k] = true;
            if (!(clues & 4))
                continue;
            known[k | 8] = true;
            for (int wait = 0; wait <= 8; wait += 8)
                for (int stones = 0; stones < 8; ++stones)
                    for (int path = 0; path < 8; path++) {
                        unsigned word = k | wait | 16 | stones * 128;
                        known[word] = true;
                        for (int j = 0; j < 3; ++j) {
                            int guard = (path >> j) & 1;
                            if (!guard && stones != 7)
                                break;
                            word |= (1u + guard) << (10 + 2 * j);
                            known[word] = true;
                            if (j == 2)
                                known[word | 65] = true;
                        }
                    }
        }
    Save p = cut;
    p.area = FIELD;
    p.z = -7;
    p.tracked = Q_BELL;
    for (unsigned i = 0; i < COUNT(known); ++i) {
        p.lateCart = i;
        assert(validCrossing(&p) == known[i]);
        if (known[i]) {
            assert(valid(&p) && completed(&p, Q_LAST_CART) == !!(i & 64));
            assert((slateTask(&p, Q_LAST_CART) == NULL) == !!(i & 64));
            if ((i & 16) && !(i & 64) && cartsHome(i) < 3)
                assert(slateTask(&p, Q_LAST_CART)->site == SLATE_ARCH);
        }
        Save inside = cut;
        inside.lateCart = i;
        assert(validCrossing(&inside) == (known[i] && (i & 16)));
    }
    p.lateCart = 65537;
    assert(!valid(&p));
    p.lateCart = 0;
    p.tracked = Q_LAST_CART;
    assert(!valid(&p));
}

// Check all 125 positions at each crossing. A suggestion must work
// in the indicated number of steps and leave the other beams alone.
static void pinTests(void) {
    for (int n = 0; n < 3; ++n) {
        int solutions = 0;
        for (int q = 0; q < 125; ++q) {
            Haul h = {.mode = SHELTER_PINS, .turn = {q % 5, q / 5 % 5, q / 25}};
            int mask = openPins(&h, n);
            solutions += mask == 7;
            for (int i = 0; i < 3; i++) {
                Haul other = h;
                int d = easyTurn(&other, n, i);
                assert(d >= -2 && d <= 2 && !d == !!(mask & (1 << i)));
                if (d == 2 || d == -2) {
                    for (int j = -1; j <= 1; j += 2) {
                        other.turn[i] = (h.turn[i] + 5 + j) % 5;
                        assert(openPins(&other, n) == mask);
                    }
                }
                other.turn[i] = (h.turn[i] + 5 + d) % 5;
                assert(openPins(&other, n) == (mask | (1 << i)));
            }
        }
        assert(solutions == (n ? 1 : 8));
    }
}

static void avisLetters(Game *t) {
    Save p = cut;
    p.area = FIELD;
    p.z = AVIS_GATE_Z;
    p.x = AVIS_GATE_X;
    p.tracked = Q_BELL;
    p.lateCart = 0;
    assert(valid(&p));
    resume(t, p);
    assert(slateChapter(&t->p)->task.site == THREE_BOWLS);
    assert(slateVisit(t, SCARLET_MITT) && t->p.lateCart == AVIS_WOOL);
    assert(slateChapter(&t->p)->task.site == SLATE_ARCH);
    assert(slateVisit(t, SLATE_ARCH) && t->p.tracked == Q_BELL);
    assert(slateVisit(t, THREE_BOWLS) && slateChapter(&t->p)->task.site == SLATE_ARCH);
    for (int k = 0; k < 3; ++k) {
        assert(!slateVisit(t, SLATE_ARCH) && t->page == HAUL_PAGE);
        slateInput(t, DOWN);
        slateInput(t, (unsigned[]){B, SELECT, START}[k]);
        assert(t->page == PLAY && !(t->p.lateCart & AVIS_WAIT));
    }
    assert(!slateVisit(t, SLATE_ARCH));
    slateInput(t, DOWN);
    slateInput(t, A);
    assert(t->page == PLAY && t->p.area == FIELD && (t->p.lateCart & AVIS_WAIT));
    passTime(&t->p, DAY_TICKS);
    assert((t->p.lateCart & AVIS_DAWN) && !completed(&t->p, Q_LAST_CART));
    resume(t, t->p);
    assert(!slateVisit(t, SLATE_ARCH));
    slateInput(t, A);
    assert(t->p.area == TOLL_CUT && t->p.tracked == Q_BELL && valid(&t->p));
    assert(slateVisit(t, LAST_MARKER) && slateVisit(t, FIRST_MARKER));
    assert(slateChapter(&t->p)->task.site == MIDDLE_MARKER);
    assert(slateVisit(t, SLATE_RACK) && t->page == PLAY);
    passSlateCart(t, VIA_SHELTER);
    assert(!cartsHome(t->p.lateCart));
    assert(slateVisit(t, MIDDLE_MARKER));
    assert(slateChapter(&t->p)->task.site == SLATE_RACK);
    assert(!slateVisit(t, SLATE_RACK));
    slateInput(t, A);
    assert(t->page == HAUL_PAGE && t->haul.score == 1);
    slateInput(t, Y);
    assert(t->haul.score == 2);
    slateInput(t, B);
    assert(t->p.xp == cut.xp && t->p.gold == cut.gold && !cartsHome(t->p.lateCart));
    assert(!slateVisit(t, SLATE_EXIT) && t->p.area == FIELD);
    assert(questStep(t, Q_LAST_CART)->site == SLATE_ARCH && t->p.tracked == Q_BELL);
}

static void inTheLane(Game *t) {
    resume(t, cut);
    assert(valid(&t->p) && !inDanger(&t->p));
    assert(questStep(t, Q_LAST_CART)->site == FIRST_MARKER);
    int hp = t->enemy[RAM_FOE].hp;
    strike(t, RAM_FOE, BOW, 400);
    assert(hp > 0 && t->enemy[RAM_FOE].hp == hp && !canChill(t, BELL_FOE));
    t->p.z = -5.35f;
    t->p.x = t->enemy[BELL_FOE].x;
    t->p.yaw = t->face = 0;
    t->invul = 0;
    patrolTick(t);
    assert(t->patrol.engaged);
    t->patrol.grace = 0;
    advancePatrol(t, BELL_FOE);
    assert(t->patrol.ringing && t->enemy[BELL_FOE].wind > 0);
}
static void spellsAndPlates(Game *t) {
    inTheLane(t);
    int hp = t->enemy[BELL_FOE].hp;
    strike(t, BELL_FOE, SWORD, 8);
    assert(!t->patrol.ringing && t->enemy[BELL_FOE].stun && t->enemy[BELL_FOE].hp < hp);
    inTheLane(t);
    t->p.deep = KNOWS_GLOW;
    Cmd glow = {.held = L, .hit = Y};
    assert(askGlow(t, &glow) && t->fight.askGlow);
    glowSpell(t);
    patrolTick(t);
    assert(!t->patrol.ringing && t->enemy[BELL_FOE].stun && !t->enemy[BELL_FOE].wind);
    inTheLane(t);
    t->p.school = BED_LESSON | ROOT_REACH;
    castGrowing(t);
    patrolTick(t);
    assert(t->mana == 100 - ROOT_COST && !t->patrol.ringing && t->enemy[BELL_FOE].stun);
    inTheLane(t);
    t->p.frost = FROST_KNOWN;
    int left = t->enemy[BELL_FOE].wind;
    assert(askFrost(t, (Cmd){.held = L, .hit = A}));
    frostSpell(t);
    assert(t->enemy[BELL_FOE].chill && t->mana == 100 - frostCost(&t->p));
    for (int n = 0; n < 16; ++n)
        advancePatrol(t, BELL_FOE);
    assert(t->enemy[BELL_FOE].wind == left - 8);
    inTheLane(t);
    Enemy *ram = t->enemy + RAM_FOE;
    assert(slateBlow(t, RAM_FOE, SWORD, 30) == 10);
    assert(slateBlow(t, RAM_FOE, MAUL, 30) == 30);
    t->p.z = ram->z + 2;
    assert(slateBlow(t, RAM_FOE, SWORD, 30) == 30);
    t->enemy[BELL_FOE].wind = 1;
    advancePatrol(t, BELL_FOE);
    assert(!t->patrol.ringing && t->patrol.wall);
    hp = ram->hp;
    strike(t, RAM_FOE, MAUL, 500);
    assert(ram->hp == hp);
    ram->aim = PI;
    ram->drive = CHARGE_TICKS;
    for (int i = 0; i < 55 && ram->drive; ++i)
        advancePatrol(t, RAM_FOE);
    assert(t->patrol.cracked && !t->patrol.wall && !ram->drive && ram->stun);
    assert(slateBlow(t, RAM_FOE, SWORD, 30) == 45);
    while (ram->stun)
        advancePatrol(t, RAM_FOE);
    assert(!t->patrol.cracked);
}

static void guardAndReturn(Game *t) {
    for (int mode = 0; mode <= 2; ++mode)
        for (int last = RAM_FOE; last <= BELL_FOE; ++last) {
            t->opt.mode = mode;
            inTheLane(t);
            int warning = t->enemy[BELL_FOE].wind;
            controllerAway(t);
            for (int j = 0; j < 80; j++)
                step(t, (Cmd){0});
            assert(t->page == PAUSE && t->enemy[BELL_FOE].wind == warning);
            step(t, (Cmd){.hit = B});
            assert(t->page == PLAY);
            t->p.x = t->enemy[RAM_FOE].x;
            t->p.z = t->enemy[RAM_FOE].z;
            resume(t, t->p);
            assert(!t->patrol.engaged && t->p.z == SLATE_REFUGE && t->p.x == 0 && t->p.hp == 100);
            for (int j = 0; j < 2; ++j) {
                t->p.z = -7;
                patrolTick(t);
                assert(t->patrol.engaged && hostile(t, RAM_FOE) && hostile(t, BELL_FOE));
                int first = last == RAM_FOE ? BELL_FOE : RAM_FOE;
                strike(t, first, MAUL, 600);
                assert(!hostile(t, first) && hostile(t, last) && !t->patrol.wall && !t->patrol.ringing);
                assert(!t->patrol.wheels && cartsHome(t->p.lateCart) == j);
                strike(t, last, MAUL, 600);
                assert(!hostile(t, last) && t->patrol.wheels && passengerRoute(t->p.lateCart, j) == VIA_GUARD);
                assert(t->p.xp == cut.xp + 35 * (j + 1) && t->p.gold == cut.gold && valid(&t->p));
                resume(t, t->p);
                assert(!inDanger(&t->p) && !t->patrol.wheels);
            }
            t->p.z = SLATE_COVER_Z;
            patrolTick(t);
            assert(t->patrol.engaged && !hostile(t, RAM_FOE) && !hostile(t, BELL_FOE));
            t->patrol.grace = 0;
            t->shield = true;
            for (int i = 0; i < 3; ++i) {
                t->p.x = coverHere(i) + SLATE_COVER_R + .1f;
                t->patrol.stones = 1;
                patrolTick(t);
                assert(t->patrol.covered == i && !coverReady(t));
                t->p.x = coverHere(i);
                assert(coverReady(t));
                t->patrol.stones = 1;
                patrolTick(t);
                if (i < 2)
                    assert(t->patrol.covered == i + 1 && !t->patrol.wheels);
            }
            assert(t->patrol.wheels && t->p.xp == cut.xp + 105 && !completed(&t->p, Q_LAST_CART));
            assert(!inDanger(&t->p));
            t->p.z = SLATE_REFUGE;
            resume(t, t->p);
            assert(goal(t)->site == SLATE_EXIT && !t->patrol.engaged);
        }
}

void slateChecks(void) {
    init(&g);
    recordsOfPassage();
    pinTests();
    avisLetters(&g);
    spellsAndPlates(&g);
    guardAndReturn(&g);
    printf("PASS three carts, mixed routes, all passage words, all shutter positions, breaks and returns\n");
}
