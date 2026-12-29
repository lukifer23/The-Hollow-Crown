#include "pilot.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Game t;
static void tap(unsigned b) {
    step(&t, (Cmd){.hit = b, .held = b});
    step(&t, (Cmd){0});
}
static Save angler(void) {
    Save p = {.hp = 100, .z = -5, .gold = 10, .tackle = MET_FATHOM};
    p.flags = ARMED | BOSS | HATCH | PAID | DEED;
    p.puzzle = 3;
    p.weapon = SWORD;
    p.xp = 900;
    assert(valid(&p));
    return p;
}
static void met(Save *p, int kind) {
    if (kind == A_TROUT)
        p->catches = 1, p->longest = fishes[kind].low;
    else if (kind < OLD_FISH) {
        p->march |= ROW_SET | MARKET_SET;
        p->marchCatch[kind - 1] = 1, p->marchBest[kind - 1] = fishes[kind].low;
    } else
        p->shoal[(kind - OLD_FISH) / 4] |= (unsigned)fishes[kind].low << (kind - OLD_FISH) % 4 * 7;
}
// Play the reel properly. Nothing here is handed over.
static void reelIn(Game *g) {
    for (int i = 0; i < 2400 && g->rod.mode != BITE; i++)
        step(g, (Cmd){0});
    assert(g->rod.mode == BITE);
    step(g, (Cmd){.hit = A, .held = A});
    for (int i = 0; i < 1400 && g->rod.mode == REEL; i++) {
        float e = g->rod.trout - g->rod.cursor;
        step(g, (Cmd){.held = A | (e > .049f ? RIGHT : e < -.049f ? LEFT : 0)});
    }
    assert(g->rod.mode == LANDED);
}
// An hour and a day when this one's about, in the place where it lives. If there
// isn't one within a fortnight, nobody could ever catch it.
static bool findTime(Save *p, int kind) {
    static const int areas[WATERS] = {FIELD, MARCH, MARCH, BELLWATER, FIELD, SPINE, EMBERFALL, UNDERDEEP, GLASS_COAST};
    int w = fishes[kind].water;
    p->area = areas[w < 0 ? RIVER : w];
    p->x = p->z = 0;
    if (w >= BELL_WATER)
        p->x = sites[FISH_SPOT + w - BELL_WATER].x, p->z = sites[FISH_SPOT + w - BELL_WATER].z;
    else if (w > RIVER)
        p->x = sites[w == QUAY_WATER ? QUAY_LINE : STEP_LINE].x, p->z = sites[w == QUAY_WATER ? QUAY_LINE : STEP_LINE].z;
    for (int day = 0; day < 15; day++)
        for (int h = 0; h < 48; h++) {
            p->sunrises = day;
            p->clock = h * DAY_TICKS / 48;
            if (bitesNow(p, kind))
                return true;
        }
    return false;
}
static void everybodyFishes(void) {
    int before = 0;
    for (int k = OLD_FISH; k < FISH_KINDS; k++) {
        const Fish *f = fishes + k;
        t = (Game){.p = angler(), .opt = {.mode = 1}};
        if (k == GOT_AWAY)
            for (int i = 0; i < GOT_AWAY; i++)
                met(&t.p, i);
        assert(!fishBest(&t.p, k) && findTime(&t.p, k));
        int water = f->water < 0 ? RIVER : f->water, tries = 0;
        for (; tries < 60 && !fishBest(&t.p, k); tries++) {
            t.p.catchWait = 0;
            t.tick += 97;
            castAt(&t, water);
            assert(t.page == ANGLING && t.rod.water == water && (fishes[t.rod.kind].water == water || t.rod.kind == GOT_AWAY));
            assert(t.rod.size >= fishes[t.rod.kind].low && t.rod.size <= fishes[t.rod.kind].high);
            if (t.rod.kind != k) {
                tap(B);
                continue;
            }
            int gold = t.p.gold, xp = t.p.xp, n = fishKnown(&t.p), size = t.rod.size;
            reelIn(&t);
            assert(t.rod.fresh && fishBest(&t.p, k) == size && fishKnown(&t.p) == n + 1 && t.p.xp > xp && t.p.gold == gold + (k == GOT_AWAY ? 40 : 4));
            assert(!t.p.fish && t.save);
            tap(A);
            assert(t.page == PLAY);
        }
        assert(tries < 30);
        before = tries > before ? tries : before;
        // And every one goes in the save and comes out again
        Save back, kept = angler();
        memcpy(kept.shoal, t.p.shoal, sizeof kept.shoal);
        assert(writeSave(1, &kept) && load(1, &back) > 0 && fishBest(&back, k) == fishBest(&t.p, k) && back.tackle == t.p.tackle && !memcmp(back.shoal, kept.shoal, sizeof back.shoal));
    }
    printf("PASS seventeen new fish, each caught where and when the book says, in %d casts at the most\n", before);
}
// Take all prize fish with a full purse. A second visit can improve
// the length but cannot pay for the same book entry twice.
static void allSetAside(void) {
    t = (Game){.p = angler()};
    t.p.gold = MAX_COINS;
    for (int i = 0; i < OLD_FISH; i++)
        met(&t.p, i);
    // The two old March fish also require a real crossing and market.
    t.p.knock = ENTERED_BOUGH;
    t.p.hold = HOLD_BITS;
    t.p.march = MARCH_BITS;
    t.p.marchSites = MARCH_SIGHTS;
    assert(valid(&t.p));
    for (int k = OLD_FISH; k < FISH_KINDS; k++) {
        t.rod.kind = k;
        t.rod.size = fishes[k].low;
        landed(&t);
        assert(t.rod.fresh);
        unsigned due = t.p.fishPay;
        t.rod.size = fishes[k].high;
        landed(&t);
        assert(!t.rod.fresh && due == t.p.fishPay && valid(&t.p));
    }
    assert(t.p.fishPay == 104 && fishKnown(&t.p) == FISH_KINDS);
    Save kept = t.p, back;
    assert(writeSave(2, &kept) && load(2, &back) == SLOT_READY && back.fishPay == 104);
    resume(&t, back);
    assert(tackleVisit(&t, FATHOM) && (t.p.tackle & OWNS_FLOAT));
    assert(tackleVisit(&t, FATHOM) && (t.p.tackle & OWNS_GOLD_ROD));
    assert(tackleVisit(&t, FATHOM) && t.p.fishPay == 104);
    for (int paid = 1; paid <= 104; paid++) {
        --t.p.gold;
        assert(tackleVisit(&t, FATHOM) && t.p.gold == MAX_COINS && t.p.fishPay == 104u - paid);
    }
    t.p.gold = 0;
    assert(tackleVisit(&t, FATHOM) && !t.p.gold && valid(&t.p));
    puts("PASS 17 first catches through the last fish, float and rod in reach and 104 coins claimed one at a time");
}
static void beforeFathom(void) {
    t = (Game){.p = angler(), .opt = {.mode = 1}};
    t.p.tackle = 0;
    for (int day = 0; day < 15; day++)
        for (int h = 0; h < 24; h++) {
            t.p.sunrises = day, t.p.clock = h * DAY_TICKS / 24;
            for (unsigned r = 0; r < 40; r++) // Trout's still trout, till you've asked
                assert(whoBites(&t.p, RIVER, r * 7919) == A_TROUT);
        }
    for (int i = 0; i < SPOTS; i++) {
        const char *line = tackleVisit(&t, FISH_SPOT + i);
        assert(line && strstr(line, "FATHOM") && t.page != ANGLING && strlen(line) <= 157);
    }
}
static void prizes(void) {
    t = (Game){.p = angler(), .opt = {.mode = 1}};
    t.p.tackle = 0;
    assert(sideOpen(&t.p, SIDE_FISH) && sideSite(&t.p, SIDE_FISH) == FATHOM);
    assert(strstr(tackleVisit(&t, FATHOM), "twenty kinds") && t.p.tackle == MET_FATHOM);
    char when[96];
    for (int n = 0; n < FISH_KINDS; n++) {
        int next = fishNext(&t.p);
        assert(next >= 0 && !fishBest(&t.p, next) && (next != GOT_AWAY || n == FISH_KINDS - 1));
        assert(strlen(fishes[next].hint) <= 70 && strlen(fishes[next].landed) <= 58 && strlen(fishWhen(&t.p, next, when, sizeof when)) <= 62);
        const char *line = tackleVisit(&t, FATHOM);
        assert(strlen(line) <= 157 && (next == GOT_AWAY || n == FLOAT_AT || strstr(line, fishes[next].name)));
        assert(!!(t.p.tackle & OWNS_FLOAT) == (n >= FLOAT_AT) && sideDone(&t.p, SIDE_FISH) == (n >= FLOAT_AT));
        met(&t.p, next);
        assert(validFish(&t.p));
    }
    float before = reelWidth(&t);
    assert(strstr(tackleVisit(&t, FATHOM), "golden rod") && t.p.tackle == FATHOM_BITS && reelWidth(&t) > before * 1.3f);
    assert(fishNext(&t.p) < 0 && strstr(tackleVisit(&t, FATHOM), "tank"));
    // The patient float
    t.p.clock = 9 * DAY_TICKS / 24, t.p.catchWait = 0;
    castAt(&t, RIVER);
    int quick = t.rod.delay;
    t.page = PLAY;
    t.p.tackle &= ~(unsigned)(OWNS_FLOAT | OWNS_GOLD_ROD);
    castAt(&t, RIVER);
    assert(quick < t.rod.delay && quick * 2 > t.rod.delay);
    // Impossible fish
    Save p = angler();
    p.shoal[0] = fishes[RAINDROP].high + 1;
    assert(!validFish(&p));
    p.shoal[0] = fishes[RAINDROP].high;
    assert(validFish(&p));
    p.tackle = 0;
    assert(!validFish(&p));
    p.tackle = MET_FATHOM | OWNS_FLOAT;
    assert(!validFish(&p));
    p = angler();
    p.shoal[FISH_WORDS - 1] = 1u << 7;
    assert(!validFish(&p));
    // The book, end to end
    t = (Game){.p = angler(), .opt = {.mode = 1}};
    openFishBook(&t);
    assert(t.page == FISH_BOOK && t.row == fishNext(&t.p));
    int row = t.row;
    for (int i = 0; i < FISH_KINDS; i++)
        tap(DOWN);
    assert(t.row == row);
    tap(R);
    assert(t.row == (row + FISH_KINDS / 2) % FISH_KINDS);
    while (t.row != A_TROUT)
        tap(UP);
    tap(A);
    assert(t.page == PLAY && spotPin(&t) == FISH);
    puts("PASS a book with twenty pages, a patient float and a golden rod");
}
void tackleChecks(void) {
    allSetAside();
    beforeFathom();
    everybodyFishes();
    prizes();
}
static void landOne(int kind) {
    for (int i = 0; i < 2400 && g.rod.mode != BITE; i++)
        cmd((Cmd){0});
    assert(g.rod.mode == BITE && g.rod.kind == kind);
    press(A);
    for (int i = 0; i < 1400 && g.rod.mode == REEL; i++) {
        float e = g.rod.trout - g.rod.cursor;
        cmd((Cmd){.held = A | (e > .049f ? RIGHT : e < -.049f ? LEFT : 0)});
    }
    assert(g.rod.mode == LANDED);
}
// From the cottage: a word with Fathom, a walk to Bellwater, and a look at the tank.
void goneFishingWalk(void) {
    assert(g.p.area == HOME && g.p.flags & DEED && !g.p.tackle && sideOpen(&g.p, SIDE_FISH) && sideSite(&g.p, SIDE_FISH) == FATHOM);
    go(0, -2.4f);
    use(LEAVE);
    strollTo(FATHOM);
    look(sites[FATHOM].x, sites[FATHOM].z, .1f);
    mark("fathom");
    press(A);
    assert(g.page == TALK && g.p.tackle == MET_FATHOM);
    press(A);
    strollTo(EAST_ROAD);
    use(EAST_ROAD);
    assert(g.p.area == BELLWATER);
    strollTo(FISH_SPOT);
    mark("stool");
    press(A);
    assert(g.page == ANGLING && g.rod.water == BELL_WATER);
    pauseSteps(60);
    mark("belowMill");
    landOne(g.rod.kind);
    pauseSteps(30);
    mark("wheelPerch");
    assert(g.rod.fresh && fishKnown(&g.p) >= 1);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
    strollTo(FALLS_BACK);
    use(FALLS_BACK);
    assert(g.p.area == FIELD);
    strollTo(COTTAGE);
    use(COTTAGE);
    go(0, 0);
    go(1.2f, 3);
    strollTo(BIG_DOOR);
    use(BIG_DOOR);
    strollTo(FISH_TANK);
    look(sites[FISH_TANK].x, sites[FISH_TANK].z - 1, .1f);
    mark("fishTank");
    press(A);
    assert(g.page == FISH_BOOK);
    while (!fishBest(&g.p, g.row) || g.row < OLD_FISH)
        press(DOWN);
    pauseSteps(30);
    mark("fishBook");
    press(B);
    assert(g.page == PLAY && valid(&g.p));
    puts("PASS one stool, one fish, and somewhere nice for it to live");
}
