#include "memories.h"
#include "pilot.h"
#include "room.h"
#include "folio.h"
#include <string.h>

// Comings and goings. Everybody has room to walk, nobody jumps, nobody's in
// your way, and all twelve can be spotted by standing somewhere you can stand.
static Game t;
static bool onWater(int k) {
    return k == WASHTUB || k == CAT_CAPTAIN;
}
static bool tree(int area, float x, float z, float r) {
    for (int i = 0; i < grove(area)->count; i++) {
        Tree b = grove(area)->trees[i];
        if (dist(b.x - x, b.z - z) < r + .35f * b.size)
            return true;
    }
    return false;
}
static void roomToWalk(void) {
    for (int k = 0; k < OUTINGS; k++) {
        const Outing *o = outings + k;
        Save p = {.area = o->area};
        Whereabouts w, was;
        int out = 0;
        bool before = false;
        for (p.clock = 0; p.clock < DAY_TICKS; p.clock++) {
            bool now = outingAt(&p, k, 0, 0, &w);
            if (now) {
                int hour = (p.clock / (60 * MINUTE_TICKS) + 6) % 24;
                Point c;
                out++;
                assert(hour >= o->opens && hour < o->shuts);
                if (before)
                    assert(dist(w.at.x - was.at.x, w.at.z - was.at.z) < 2 * o->pace * DT + .002f);
                if (onWater(k))
                    assert(solid(o->area, w.at.x, w.at.z, .3f)); // Or else it's a street
                else if (o->high <= 0) {
                    float r = k == HAY_CART ? 1 : .5f;
                    if (solid(o->area, w.at.x, w.at.z, r) || tree(o->area, w.at.x, w.at.z, r) || (o->area == FIELD && groveContact(w.at.x, w.at.z, r, 0, false, &c))) {
                        fprintf(stderr, "%s bumps into something at %.1f, %.1f (%d %d)\n", spied[k].name, w.at.x, w.at.z, solid(o->area, w.at.x, w.at.z, r), tree(o->area, w.at.x, w.at.z, r));
                        assert(false);
                    }
                }
            }
            before = now, was = w;
        }
        assert(out > DAY_TICKS / 24 * 3 / 2); // Out for long enough to be found
        assert(strlen(spied[k].clue) <= 157 && strlen(spied[k].story) <= 157 && (unsigned)spied[k].near < SITES);
        assert(sites[spied[k].near].area == o->area && *sites[spied[k].near].name);
    }
}
// Stand a little way off and watch each one go by.
static void allTwelve(void) {
    Save p = beenEverywhere();
    p.spied = 0;
    assert(sideOpen(&p, SIDE_SPY) && !sideDone(&p, SIDE_SPY) && nextSpied(&p) >= 0);
    for (int k = 0; k < OUTINGS; k++) {
        const Outing *o = outings + k;
        bool saw = false;
        for (int at = 0; at < 40 && !saw; at++) {
            Save q = p;
            Whereabouts w;
            q.area = o->area;
            q.clock = ((o->opens + 18) % 24 * 60 + 20 + 3 * at) * MINUTE_TICKS;
            assert(outingAt(&q, k, 0, 0, &w) || at > 20);
            for (int a = 0; a < 16 && !saw; a++) {
                float turn = a * PI / 8, r = o->high > 0 ? 20 : 9;
                float x = w.at.x + r * sinf(turn), z = w.at.z + r * cosf(turn);
                if (o->high > 0)
                    x = 0, z = 8;
                if (solid(o->area, x, z, .4f))
                    continue;
                t = (Game){.p = q, .page = PLAY};
                resume(&t, q);
                t.p.x = x, t.p.z = z, t.p.clock = q.clock;
                t.page = PLAY;
                for (int i = 0; i < 90 && !(t.p.spied >> k & 1); i++) {
                    Whereabouts v;
                    t.notice = 0;
                    if (outingAt(&t.p, k, t.bustle[k].late, 0, &v))
                        t.p.yaw = atan2f(v.at.x - t.p.x, v.at.z - t.p.z);
                    bustle(&t, false);
                    t.p.clock++, t.tick++;
                }
                saw = t.p.spied >> k & 1;
            }
        }
        if (!saw)
            fprintf(stderr, "nobody could spot %s\n", spied[k].name);
        assert(saw);
        p.spied |= 1u << k;
        assert(sideDone(&p, SIDE_SPY) == (spiedCount(&p) >= ENOUGH_SPIED));
    }
    assert(spiedCount(&p) == OUTINGS && nextSpied(&p) < 0);
}
// Get in front of the cart, and it waits. Get out of the way, and it catches up.
static void afterYou(void) {
    Save p = beenEverywhere();
    Whereabouts w, v;
    p.area = WINDMERE, p.clock = 4 * 60 * MINUTE_TICKS;
    assert(outingAt(&p, HAY_CART, 0, 0, &w));
    t = (Game){.p = p, .page = PLAY};
    t.p.x = w.at.x + 2 * sinf(w.yaw), t.p.z = w.at.z + 2 * cosf(w.yaw);
    for (int i = 0; i < 600; i++)
        bustle(&t, false), t.p.clock++, t.tick++;
    assert(t.bustle[HAY_CART].late > 400 && outingAt(&t.p, HAY_CART, t.bustle[HAY_CART].late, 0, &v));
    assert(dist(v.at.x - t.p.x, v.at.z - t.p.z) > .5f);
    t.p.x = 40, t.p.z = -40;
    for (int i = 0; i < 1400; i++)
        bustle(&t, false), t.p.clock++, t.tick++;
    assert(!t.bustle[HAY_CART].late);
}
static void inTheBook(void) {
    t = (Game){.p = beenEverywhere()};
    t.p.spied = 1u << GOOSE_SCHOOL;
    openEverybody(&t);
    assert(t.folioView == LEAF_SECTIONS);
    step(&t, (Cmd){.hit = X, .held = X});
    step(&t, (Cmd){0});
    assert(t.folioView == LEAF_SPY);
    for (int i = 0; i < OUTINGS; i++) {
        assert(t.spying == i);
        step(&t, (Cmd){.hit = DOWN, .held = DOWN});
        step(&t, (Cmd){0});
    }
    assert(t.spying == 0);
    step(&t, (Cmd){.hit = B, .held = B});
    step(&t, (Cmd){0});
    assert(t.folioView == LEAF_SECTIONS);
    step(&t, (Cmd){.hit = X, .held = X});
    step(&t, (Cmd){0});
    step(&t, (Cmd){.hit = A, .held = A});
    assert(t.page == PLAY && spotPin(&t) == spied[HAY_CART].near);
    // Somebody new isn't told where they haven't been
    Save early = {.hp = 100, .area = FIELD};
    assert(canSpy(&early, FIELD) && !canSpy(&early, MARCH) && !canSpy(&early, BELLBOUGH));
}
// Follow the page itself. An exhausted seam, a closed shop or a tap
// on a passerby's landmark mustn't count as actually seeing the outing.
static void watchFromTheRoad(void) {
    Save p = beenEverywhere(), back;
    p.spied = 0;
    for (int k = 0; k < OUTINGS; k++) {
        const Outing *o = outings + k;
        p.area = o->area;
        p.clock = DAY_TICKS - 60 * MINUTE_TICKS;
        resume(&t, p);
        t.spying = k;
        assert(spyInput(&t, A) && spyPin(&t) == k);
        Point wait;
        assert(goal(&t)->site == SPY_TARGET && strstr(goal(&t)->goal, "From") && destination(&t, &wait));
        if (solid(o->area, wait.x, wait.z, .4f) || tree(o->area, wait.x, wait.z, .4f)) {
            fprintf(stderr, "No lookout for %s at %.1f %.1f\n", spied[k].name, wait.x, wait.z);
            assert(false);
        }
        t.p.x = wait.x, t.p.z = wait.z;
        t.target = spied[k].near;
        reachSpot(&t);
        assert(spyPin(&t) == k && !safeProfile(&t).followArea);
        bustle(&t, false);
        assert(!t.p.spied && goal(&t)->site == SPY_TARGET);
        // Advance the clock on this same pin until the subject can be seen.
        t.target = -1;
        t.notice = t.save = 0;
        t.p.clock = (o->opens - 6) * 60 * MINUTE_TICKS;
        Whereabouts w;
        int waited = 0;
        while (spyPin(&t) == k && waited++ < (o->shuts - o->opens) * 60 * MINUTE_TICKS) {
            Point see;
            assert(destination(&t, &see));
            if (dist(see.x - wait.x, see.z - wait.z) > .001f)
                t.p.yaw = atan2f(see.x - wait.x, see.z - wait.z);
            if (outingAt(&t.p, k, t.bustle[k].late, 0, &w) && caughtSight(&t.p, k, &w)) {
                Point turn;
                float d;
                assert(goal(&t)->site == SPY_TARGET && strstr(goal(&t)->goal, "looking"));
                assert(guideTurn(&t, &turn, &d) && dist(turn.x - w.at.x, turn.z - w.at.z) < .001f);
            }
            bustle(&t, false);
            t.p.clock = (t.p.clock + 1) % DAY_TICKS;
            t.tick++;
        }
        if (t.p.spied != (1u << k))
            fprintf(stderr, "Missed %s at %.1f %.1f\n", spied[k].name, wait.x, wait.z);
        assert(t.p.spied == (1u << k) && t.save && !t.pin);
        Save now = safeProfile(&t);
        assert(writeSave(0, &now) && load(0, &back) == SLOT_READY && back.spied == now.spied);
        assert(spyInput(&t, A));
        t.notice = t.save = 0;
        bustle(&t, false);
        assert(t.p.spied == (1u << k) && !t.pin && t.p.xp == p.xp && t.p.gold == p.gold);
    }
    // The notice takes the west road when all three valley sights are in,
    // then the east road when all six are in. No names from an unknown town.
    p = (Save){.hp = 100, .area = FIELD, .puzzle = 3, .flags = BOSS | HATCH | PAID | DEED,
               .spied = (1 << PARCEL_TOWER) | (1 << SHEEP_OUT) | (1 << BALLOON)};
    resume(&t, p);
    assert(sideOpen(&p, SIDE_SPY) && nextSpied(&p) < 0);
    followSide(&t, SIDE_SPY, false);
    assert(spotPin(&t) == WEST_ROAD && goal(&t)->site == WEST_ROAD);
    Save road = safeProfile(&t);
    assert(road.followNotice == SIDE_SPY + 1 && road.followArea == FIELD + 1 && valid(&road));
    resume(&t, road);
    assert(spotPin(&t) == WEST_ROAD && goal(&t)->site == WEST_ROAD);
    t.p.area = WINDMERE;
    t.p.spied |= (1 << HAY_CART) | (1 << GOOSE_SCHOOL) | (1 << HAT_CHASE);
    assert(sideOpen(&t.p, SIDE_SPY));
    followSide(&t, SIDE_SPY, false);
    assert(spotPin(&t) == EAST_ROAD && goal(&t)->site == WIND_BACK);
}
static void stillSpotted(void) {
    Save p = beenEverywhere(), q;
    p.spied = ALL_SPIED;
    assert(valid(&p) && writeSave(0, &p) && load(0, &q) == SLOT_READY && q.spied == ALL_SPIED);
}
void bustleChecks(void) {
    roomToWalk();
    allTwelve();
    afterYou();
    inTheBook();
    watchFromTheRoad();
    stillSpotted();
    puts("PASS twelve comings and goings, with room to walk, and all of them can be spotted");
}
