#include "conversations.h"
#include "pilot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// The Flying Teapot, end to end. Nobody can fall off, crash, or lose a sheep.
enum { ISLES_DONE = LOOKED_UP * 2 - 1 };
static Save looked(unsigned pot, int area, float x, float z) { // Four stars up, and home again
    Save p = {.hp = 100, .area = area, .x = x, .z = z, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
              .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
              .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1), .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
              .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
              .table = TABLE_BITS & ~RETURNED_HOURS, .sunrises = 1, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL, .isles = ISLES_DONE, .teapot = pot};
    return p;
}
static void shut(void) {
    for (int i = 0; i < 12 && g.page == TALK; i++)
        press(B);
    assert(g.page == PLAY);
}
static void hear(int site, const char *words) {
    press(A);
    if (g.page != TALK || g.dialog != site || (words && !strstr(g.msg, words)))
        fprintf(stderr, "At %d wanted '%s'. Page %d, dialog %d, '%s'\n", site, words ? words : "", g.page, g.dialog, g.msg);
    assert(g.page == TALK && g.dialog == site && (!words || strstr(g.msg, words)) && strlen(g.msg) <= 157);
}
// Toward the next ring, or a long way from all of them
static void fly(bool well, const char *picture, int when) {
    assert(potFlying(&g));
    for (int n = 0; potFlying(&g) && n < FLIGHT_LONG + 60; n++) {
        int k = 0;
        while (k < POT_RINGS - 1 && ringTick(k) < g.teapot.gone)
            k++;
        Point r = well ? steamRing(k) : (Point){k % 2 ? .95f : -.95f, .7f};
        float x = clamp((r.x - g.teapot.x) * 9, -1, 1), y = clamp((r.z - g.teapot.y) * 9, -1, 1);
        cmd((Cmd){.x = x, .z = y});
        assert(fabsf(g.teapot.x) <= 1 && fabsf(g.teapot.y) <= 1);
        if (picture && g.teapot.gone == when)
            mark(picture);
    }
    assert(!potFlying(&g) && g.page == PLAY);
}
// Round behind a sheep, and then toward the gap, like anybody would
static void herdOne(int k) {
    float side = 0; // Whichever way round it started
    int dodge = 0;
    Point was = {g.p.x, g.p.z};
    for (int n = 0; n < 3000 && !g.teapot.sheep[k].in; n++) {
        const CloudSheep *s = g.teapot.sheep + k;
        Point aim = sheepAim(s->x, s->z);
        float gx = aim.x - s->x, gz = aim.z - s->z, d = fmaxf(.01f, dist(gx, gz));
        float bx = s->x - gx / d * 1.7f, bz = s->z - gz / d * 1.7f; // The far side of it
        float dx = bx - g.p.x, dz = bz - g.p.z, near = dist(dx, dz), sx = s->x - g.p.x, sz = s->z - g.p.z, sd = fmaxf(.01f, dist(sx, sz));
        if (near > .7f && (sx * gx + sz * gz) / (sd * d) < .3f && sd < 3) { // Not straight through it
            if (!side || n % 240 == 0)
                side = sx * gz - sz * gx > 0 ? -1 : 1;
            dx = -sz / sd * side - sx / sd * (sd < 2.2f ? .7f : 0), dz = sx / sd * side - sz / sd * (sd < 2.2f ? .7f : 0);
        } else
            side = 0;
        if (n % 20 == 19) { // Walked into something. Round it, then
            if (dodge <= 0 && dist(g.p.x - was.x, g.p.z - was.z) < .15f)
                dodge = 40;
            was = (Point){g.p.x, g.p.z};
        }
        if (dodge-- > 0) {
            float swap = dx;
            dx = n % 480 < 240 ? -dz : dz, dz = n % 480 < 240 ? swap : -swap;
        }
        near = fmaxf(.01f, dist(dx, dz));
        float c = cosf(g.p.yaw), q = sinf(g.p.yaw);
        cmd((Cmd){.x = (dx * c - dz * q) / near, .z = (dx * q + dz * c) / near});
        assert(!solid(HALFWAY, g.p.x, g.p.z, .3f) && dist(s->x, s->z) < HALF_ROUND);
    }
    if (!g.teapot.sheep[k].in)
        fprintf(stderr, "Sheep %d is at %.1f %.1f, and we're at %.1f %.1f\n", k, g.teapot.sheep[k].x, g.teapot.sheep[k].z, g.p.x, g.p.z);
    assert(g.teapot.sheep[k].in);
}
static void herdAll(const char *picture) {
    for (int turn = 0; turn < CLOUD_SHEEP; turn++) { // Whichever's nearest
        int best = -1;
        for (int k = 0; k < CLOUD_SHEEP; k++)
            if (!g.teapot.sheep[k].in && (best < 0 || dist(g.teapot.sheep[k].x - g.p.x, g.teapot.sheep[k].z - g.p.z) < dist(g.teapot.sheep[best].x - g.p.x, g.teapot.sheep[best].z - g.p.z)))
                best = k;
        if (best < 0)
            break;
        herdOne(best);
        if (picture && turn == 2)
            mark(picture);
    }
    assert(sheepIn(&g) == CLOUD_SHEEP && !herding(&g));
}
static void catchTea(int k) { // A jump from right underneath
    go(sites[TEA_BALL + k].x, sites[TEA_BALL + k].z);
    press(Y);
    for (int n = 0; n < 300 && g.y > 0; n++)
        cmd((Cmd){0});
    assert(g.p.teapot & (unsigned)CAUGHT_TEA << k);
}
// Yara's lamp to the fifth star. Starts wherever the four of them were seen from.
void teapotWalk(void) {
    assert(completed(&g.p, Q_STARS) && !g.p.teapot && valid(&g.p) && !completed(&g.p, Q_TEAPOT));
    travelTo(SKATES);
    strollTo(HOMEWARD_LAMP);
    use(HOMEWARD_LAMP);
    assert(g.p.area == STARLESS);
    isleHop(1, -1.7f, -11.6f);
    isleHop(2, 2.2f, -7.8f);
    isleHop(3, .3f, -1.6f);
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "It's a TEAPOT");
    mark("notAHouse");
    shut();
    assert(g.p.tracked == Q_TEAPOT && g.p.teapot == ASKED_POT);
    go(.9f, -1);
    look(sites[TEA_BALL].x + .9f, sites[TEA_BALL].z, -.05f);
    pauseSteps(20);
    mark("floatingTea");
    isleHop(2, 2.2f, -7.8f); // Straight through it
    assert(teaCaught(&g.p) == 1);
    isleHop(3, .3f, -1.6f);
    go(-3.4f, 1);
    isleHop(4, -11.6f, 3.4f);
    go(-11.3f, 5);
    look(sites[TEA_LEAF].x, sites[TEA_LEAF].z + .3f, .3f);
    mark("bigTeaLeaf");
    hear(TEA_LEAF, "four o'clock");
    shut();
    isleHop(3, -4.5f, 1);
    go(0, 1);
    go(.9f, 7.2f);
    isleHop(5, .6f, 13.6f);
    look(.6f, 16, 0);
    hear(POT_SPARK, "giggles");
    shut();
    isleHop(8, 8.2f, 16.6f);
    catchTea(2);
    isleHop(7, 13.2f, 10.8f);
    isleHop(6, 11.4f, 4.6f);
    catchTea(1);
    assert(potReady(&g.p) && goal(&g)->site == POT_STEP);
    isleHop(3, 5.2f, 3);
    go(1.4f, 1);
    go(-3, .8f);
    go(-5, 2.8f);
    look(-4.4f, 5, .06f);
    hear(POT_STEP, "Give it a minute");
    for (int page = 2; page <= POT_PAGES; page++) {
        pauseSteps(40);
        press(A);
        assert(g.teapot.page == page && strlen(g.msg) <= 157);
        pauseSteps(70);
        if (page == 4)
            mark("offComesTheCozy");
    }
    press(A);
    assert(g.page == PLAY && g.p.teapot & KETTLE_ON && valid(&g.p));
    go(-2.4f, .4f);
    look(-3.7f, 6, -.12f);
    pauseSteps(30);
    mark("itsATeapot");
    go(-5, 2.8f);
    look(-4.4f, 5, .06f);
    use(POT_STEP);
    assert(g.p.area == TEAPOT_ROOM && g.p.teapot & ABOARD_POT);
    pauseSteps(30);
    strollTo(STAR_CHART);
    look(3.4f, 1.2f, .1f);
    pauseSteps(20);
    mark("insideTheTeapot");
    hear(STAR_CHART, "DRAW IT YOURSELF");
    shut();
    strollTo(POT_WHEEL);
    use(POT_WHEEL);
    fly(true, "ringsOfSteam", 420);
    assert(g.p.area == HALFWAY && bestRings(&g.p) >= 10);
    pauseSteps(30);
    mark("halfwayRock");
    strollTo(MIZZLE);
    hear(MIZZLE, "I've got six sheep");
    mark("mizzle");
    shut();
    strollTo(RUMBLE);
    hear(RUMBLE, NULL);
    mark("rumble");
    shut();
    herdAll("herdingClouds");
    assert(g.p.teapot & SHEEP_HOME && goal(&g)->site == FOLD_SHEEP + FIFTH_SHEEP);
    strollTo(MIZZLE);
    hear(MIZZLE, "I'm good at SIX");
    shut();
    strollTo(FOLD_GAP);
    go(0, 4);
    look(0, 9, .12f);
    pauseSteps(120);
    mark("sevenInTheFold");
    strollTo(FOLD_SHEEP + 2);
    hear(FOLD_SHEEP + 2, "three, four");
    shut();
    strollTo(FOLD_SHEEP + FIFTH_SHEEP);
    hear(FOLD_SHEEP + FIFTH_SHEEP, "FOUND me!");
    mark("fiveLegs");
    shut();
    go(0, 5);
    go(0, 1);
    strollTo(HALF_SIGN);
    hear(HALF_SIGN, NULL);
    mark("notHereEither");
    shut();
    strollTo(HALF_POT);
    use(HALF_POT);
    fly(true, "starAtTheSpoon", 200);
    assert(g.p.area == STARLESS && goal(&g)->site == NOUGHT);
    go(-3, .8f);
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "A SHEEP!");
    shut();
    assert(completed(&g.p, Q_TEAPOT) && ownsFinery(&g.p, COZY_HAT) && g.teapot.rising > 0);
    look(.7f, 6, -.2f);
    pauseSteps(44);
    mark("numberFive");
    pauseSteps(RISING_TICKS);
    assert(!g.teapot.rising);
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.teapot == g.p.teapot);
    puts("PASS a teapot, seven sheep, thirty legs and the fifth star");
}
void teapotChecks(void) {
    // Every order of finding the three things that it needs, and none of it twice
    for (int order = 0; order < 6; order++) {
        Game t = {.page = PLAY, .p = looked(0, STARLESS, 0, 0)};
        assert(valid(&t.p) && !teapotOpen(&t.p, TEA_BALL) && !teapotOpen(&t.p, POT_STEP) && teapotChapter(&t.p)->task.site == NOUGHT);
        assert(strstr(islesVisit(&t, NOUGHT), "secret") && t.p.teapot == ASKED_POT && t.p.tracked == Q_TEAPOT);
        assert(strstr(teapotVisit(&t, POT_STEP), "still needs") && !potScene(&t));
        for (int i = 0; i < 3; i++) {
            int what = (order / 2 + (order % 2 ? 3 - i : i)) % 3;
            if (what == 0)
                for (int k = 0; k < TEA_BALLS; k++) {
                    t.p.x = sites[TEA_BALL + k].x, t.p.z = sites[TEA_BALL + k].z, t.y = 2, t.page = PLAY;
                    teapotTick(&t);
                    assert(teaCaught(&t.p) == k + 1 && !teapotOpen(&t.p, TEA_BALL + k));
                    assert(islesVisit(&t, NOUGHT));
                }
            else
                assert(teapotVisit(&t, what == 1 ? TEA_LEAF : POT_SPARK) && !teapotOpen(&t.p, what == 1 ? TEA_LEAF : POT_SPARK));
            assert(valid(&t.p) && teapotChapter(&t.p)->condition);
        }
        assert(potReady(&t.p) && teapotChapter(&t.p)->task.site == POT_STEP);
    }
    // The bits come in the right order, or not at all
    const unsigned whole = FIFTH_UP * 2 - 1;
    for (unsigned k = 1; k < 8192; k <<= 1) {
        Save p = looked(whole & ~k, FIELD, 0, -27);
        assert(valid(&p) == (k == FIFTH_UP));
        p = looked(k * 2 - 1, FIELD, 0, -27);
        assert(valid(&p) || k == ASKED_POT * 0);
    }
    Save p = looked(whole | 13u << BEST_RINGS, FIELD, 0, -27);
    assert(!valid(&p));
    p.teapot = whole | 12u << BEST_RINGS;
    assert(valid(&p) && completed(&p, Q_TEAPOT));
    p.teapot |= TEAPOT_BITS + 1;
    assert(!valid(&p));
    p = looked(whole, FIELD, 0, -27);
    p.isles = 0;
    assert(!valid(&p)); // Four stars first
    p = looked(ASKED_POT, HALFWAY, 0, -9);
    assert(!valid(&p));
    p = looked(ASKED_POT, TEAPOT_ROOM, 0, -3);
    assert(!valid(&p));

    // Badly flown, or not flown at all. You get there.
    resume(&g, looked(ABOARD_POT * 2 - 1, TEAPOT_ROOM, 0, -3));
    strollTo(POT_WHEEL);
    use(POT_WHEEL);
    Save half = safeProfile(&g);
    assert(valid(&half) && half.area == HALFWAY); // Stopping half way across has already arrived
    fly(false, NULL, 0);
    assert(g.p.area == HALFWAY && g.p.hp == 100 && bestRings(&g.p) < 4 && valid(&g.p) && !solid(HALFWAY, g.p.x, g.p.z, .32f));
    strollTo(HALF_POT);
    use(HALF_POT);
    press(B);
    assert(g.page == PLAY && g.p.area == STARLESS && valid(&g.p) && !solid(STARLESS, g.p.x, g.p.z, .32f));
    // A sheep in the way is only a sheep
    g.teapot = (TeapotTrip){.gone = skySheepTick(0), .to = false};
    g.page = POT_FLIGHT;
    Point s = skySheep(0, skySheepTick(0));
    g.teapot.x = s.x, g.teapot.y = s.z;
    cmd((Cmd){0});
    assert(g.teapot.baa && g.p.hp == 100);
    press(START);
    assert(g.page == PLAY);

    // Nobody can walk, run or jump off the rock, whichever way they go
    for (int k = 0; k < 24; k++) {
        p = looked(SAW_HALFWAY * 2 - 1, HALFWAY, 0, 0);
        p.yaw = k * PI / 12;
        resume(&g, p);
        for (int n = 0; n < 700; n++) { // It takes a while to come down
            step(&g, (Cmd){.z = n < 420, .held = SPRINT, .hit = n % 60 == 30 ? Y : 0});
            assert(dist(g.p.x, g.p.z) < HALF_ROUND);
        }
        Save kept = safeProfile(&g);
        if (g.y != 0 || !valid(&kept) || solid(HALFWAY, kept.x, kept.z, .3f) || g.p.hp != 100)
            fprintf(stderr, "Way %d: up %.2f, save %d, stuck %d at %.2f %.2f, %d hearts\n", k, g.y, valid(&kept), solid(HALFWAY, kept.x, kept.z, .3f), kept.x, kept.z, g.p.hp);
        assert(g.y == 0 && valid(&kept) && !solid(HALFWAY, kept.x, kept.z, .3f) && g.p.hp == 100);
    }
    // Before you've said hello, they're only sheep
    resume(&g, looked(SAW_HALFWAY * 2 - 1, HALFWAY, 0, -9));
    pauseSteps(5);
    assert(!herding(&g) && !sheepIn(&g));
    strollTo(MIZZLE);
    press(A);
    shut();
    assert(herding(&g));
    // Somebody who wanders about and never goes near them hasn't lost anything
    pauseSteps(3600);
    for (int k = 0; k < CLOUD_SHEEP; k++)
        assert(dist(g.teapot.sheep[k].x, g.teapot.sheep[k].z) < HALF_ROUND);
    herdAll(NULL);
    assert(g.p.teapot & SHEEP_HOME && valid(&g.p));
    // Every one of them can be counted, and only one of them giggles
    for (int k = 0; k < CLOUD_SHEEP; k++) {
        strollTo(FOLD_SHEEP + k);
        hear(FOLD_SHEEP + k, k == FIFTH_SHEEP ? "FIVE" : "four");
        shut();
    }
    assert(g.p.teapot & FOUND_FIFTH);
    // And then again, for fun, with six
    strollTo(MIZZLE);
    for (int i = 0; i < 6 && !g.teapot.out; i++) {
        press(A);
        shut();
    }
    assert(g.teapot.out && herding(&g) && sheepIn(&g) == 1);
    int xp = g.p.xp;
    herdAll(NULL);
    assert(!g.teapot.out && g.p.xp == xp && valid(&g.p));
    // Everybody, twice round, says something that fits
    static const int rock[] = {MIZZLE, RUMBLE, FOLD_GAP, HALF_SIGN, HALF_WELL, HALF_HUT}, room[] = {STAR_CHART, POT_STOVE, POT_HAMMOCK};
    for (int i = 0; i < COUNT(rock) * 3; i++) {
        strollTo(rock[i % COUNT(rock)]);
        hear(rock[i % COUNT(rock)], NULL);
        shut();
    }
    resume(&g, looked(whole, TEAPOT_ROOM, 0, -3));
    for (int i = 0; i < COUNT(room) * 2; i++) {
        strollTo(room[i % COUNT(room)]);
        hear(room[i % COUNT(room)], NULL);
        shut();
    }
    strollTo(POT_OUT);
    use(POT_OUT);
    assert(g.p.area == STARLESS && ownsFinery(&g.p, COZY_HAT));
    puts("PASS a flying teapot, a rock nobody can fall off, and six sheep. Seven. Six.");
}
