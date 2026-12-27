#include "conversations.h"
#include "pilot.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// Three houses, seven wishes, a goose and a rowing boat. Everything can be got
// to, nothing can be spoiled, and the boat can always get home.
Save beenEverywhere(void);
static Save lakeside(unsigned bits) {
    Save p = beenEverywhere();
    p.lake = bits;
    p.gold = 500;
    p.riding = 0;
    p.pets &= ~(WALKIES | ON_SHOULDER);
    p.together = 0;
    p.followArea = p.followFlag = p.followPlace = p.followWork = 0;
    p.area = OSIER_TOWN, p.x = 0, p.z = -20.4f, p.yaw = 0;
    assert(valid(&p));
    return p;
}
static void readable(const char *line) {
    if (strlen(line) > 157)
        fprintf(stderr, "%d letters is too long: %s\n", (int)strlen(line), line);
    assert(line[0] && strlen(line) <= 157);
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void says(int site, const char *word) {
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s, nearest is %d at %.1f %.1f in %s\n", sites[site].name, nearest(&g), g.p.x, g.p.z, places[g.p.area].name);
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || (word && !strstr(g.msg, word)))
        fprintf(stderr, "%s, page %d: %s\n", sites[site].name, g.page, g.msg);
    assert(g.page == TALK && g.dialog == site && (!word || strstr(g.msg, word)));
    readable(g.msg);
}
static void shut(void) {
    for (int i = 0; i < 3 && g.page == TALK; i++)
        press(A);
    assert(g.page == PLAY);
}
static void rowTo(float x, float z) {
    int n = 0;
    for (; n < 2400 && dist(x - g.osier.x, z - g.osier.z) > 1; n++) {
        float off = remainderf(atan2f(x - g.osier.x, z - g.osier.z) - g.osier.yaw, 2 * PI);
        cmd((Cmd){.z = fabsf(off) < .6f ? 1 : 0, .x = clamp(off * 3, -1, 1)});
        assert(rowing(&g) && boatClear(g.osier.x, g.osier.z) && g.p.x == g.osier.x && g.p.z == g.osier.z);
    }
    if (n == 2400)
        fprintf(stderr, "Rowed for a very long time, and got to %.1f %.1f instead of %.1f %.1f\n", g.osier.x, g.osier.z, x, z);
    assert(n < 2400);
}
static void slowDown(void) {
    for (int i = 0; i < 200 && fabsf(g.osier.speed) > .004f; i++)
        cmd((Cmd){.z = g.osier.speed > 0 ? -.5f : 0});
}
static void overTo(float x, float z, int site) {
    rowTo(x, z);
    slowDown();
    for (int i = 0; i < 40 && nearest(&g) != site; i++)
        cmd((Cmd){.x = 1});
    if (nearest(&g) != site)
        fprintf(stderr, "At %.1f %.1f, wanted %s, nearest %d\n", g.osier.x, g.osier.z, sites[site].name, nearest(&g));
    assert(nearest(&g) == site);
}
// One lap of the lake, with everything on it
static void lap(bool all) {
    strollTo(ROW_BOAT);
    press(A);
    assert(rowing(&g) && !g.osier.speed);
    if (all)
        mark("yourBoat");
    static const struct {
        float x, z;
        int site;
    } way[] = {{18, -4, SWAN_FEATHER}, {20.4f, 3, -1}, {18.4f, 13, SWAN_FEATHER + 1}, {13.4f, 12.4f, SUNK_ROOF}, {8, 21.6f, -1}, {-3, 22, -1}, {-9.2f, 20.4f, SWAN_FEATHER + 2},
               {-11.4f, 14.6f, SUNK_ROOF + 1}, {-19.6f, 9.4f, -1}, {-20.2f, 2, -1}, {-19, -3.6f, SWAN_FEATHER + 3}, {-7.6f, -4, SUNK_ROOF + 2}};
    for (int i = 0; i < COUNT(way); i++) {
        int k = way[i].site;
        if (k < 0) {
            rowTo(way[i].x, way[i].z);
            continue;
        }
        if (!liveOne(k))
            continue;
        overTo(way[i].x, way[i].z, k);
        press(A);
        if (g.page == TALK)
            readable(g.msg), shut();
        assert(rowing(&g));
        if (all && k == SUNK_ROOF + 1)
            mark("overTheRoofs");
    }
    // Out you get, wherever you are, and she takes herself home
    rowTo(-2.9f, -.4f);
    slowDown();
    for (int i = 0; i < 290 && nearest(&g) != ROW_BOAT; i++)
        cmd((Cmd){.x = 1});
    if (nearest(&g) != ROW_BOAT)
        fprintf(stderr, "At %.1f %.1f, facing %.1f, the boards are at %.1f %.1f and nearest is %d\n", g.osier.x, g.osier.z, g.p.yaw, tieUp(&g).x, tieUp(&g).z, nearest(&g));
    assert(nearest(&g) == ROW_BOAT);
    press(A);
    assert(!rowing(&g) && !solid(OSIER_TOWN, g.p.x, g.p.z, .34f) && valid(&g.p));
}
bool liveOne(int site) {
    return siteStands(&g, site);
}
static void fetches(void) {
    strollTo(OSIER_GOOSE);
    for (int i = 0; i < GOOSE_TRIES; i++) {
        assert(!granted(&g.p, OLLO_WISH));
        press(A);
        assert(g.osier.thrown);
        for (int n = 0; n < GOOSE_BRINGS + 20 && g.page == PLAY; n++)
            cmd((Cmd){0});
        assert(g.page == TALK && g.dialog == OSIER_GOOSE);
        readable(g.msg);
        shut();
    }
    assert(granted(&g.p, OLLO_WISH));
}
static void shadows(bool marks) {
    static const int turns[SUN_PLATES] = {2, 1, 3};
    for (int k = 0; k < SUN_PLATES; k++) {
        strollTo(SUN_PLATE + k);
        for (int i = 0; i < turns[k]; i++) {
            assert(!granted(&g.p, NELL_WISH));
            press(A);
        }
        assert(platesLit(&g) == k + 1);
    }
    assert(granted(&g.p, NELL_WISH) && strstr(g.msg, "TWO SHADOWS"));
    readable(g.msg);
    if (marks)
        mark("twoShadows");
    shut();
}
static void lamps(void) {
    static const int order[MOTH_LAMPS] = {0, 1, 3, 4, 2};
    for (int i = 0; i < MOTH_LAMPS; i++) {
        strollTo(MOTH_LAMP + order[i]);
        press(A);
        assert(mothLit(&g, order[i]));
    }
    assert(granted(&g.p, CAL_WISH) && g.page == TALK);
    shut();
}
static void buildIt(int k, int cost) {
    strollTo(LAKE_SIGN + k);
    int had = g.p.gold;
    assert(had >= cost); // Nobody has to go away and earn it
    says(LAKE_SIGN + k, "Press A again");
    press(A); // Shut
    assert(g.page == PLAY && !raised(&g.p, k) && g.p.gold == had);
    press(A);
    assert(raised(&g.p, k) && g.p.gold == had - cost);
    shut();
}
static void inAndOut(int k) {
    strollTo(LAKE_DOOR + k);
    press(A);
    if (callOf(g.p.area) != FIRST_LAKE + k || !valid(&g.p))
        fprintf(stderr, "Door %d: area %d, page %d, valid %d, lake %x: %s\n", k, g.p.area, g.page, valid(&g.p), g.p.lake, g.msg);
    assert(callOf(g.p.area) == FIRST_LAKE + k && sawLake(&g.p, k) && valid(&g.p));
}
static void weaveOne(void) {
    if (!g.osier.long_) {
        strollTo(LAKE_AGAIN);
        says(LAKE_AGAIN, "left");
        shut();
    }
    int round = g.osier.round;
    for (int i = 0; i < LONGEST_WEAVE && g.osier.round == round; i++) {
        strollTo(WILLOW_ROD + g.osier.weave[g.osier.at]);
        press(A);
    }
    assert(g.osier.round == round + 1);
}
static void everybodyIn(bool marks) {
    static const char *const names[HOMECOMING_PAGES] = {"nellComesHome", "thereYouAre", "theOldRoll", "sheHops", "eightLanterns", "allPresent"};
    strollTo(WISH_BOARD);
    press(A);
    int had = g.p.gold;
    for (int k = 0; k < HOMECOMING_PAGES; k++) {
        assert(homecomingOn(&g) && g.osier.page == k + 1 && !strcmp(g.msg, homecomingLine(k + 1)));
        readable(g.msg);
        pauseSteps(260);
        if (marks)
            mark(names[k]);
        press(A);
    }
    assert(g.page == PLAY && g.p.lake & ALL_HOME && g.p.gold == had + 70 && nextLake(&g.p) < 0 && sideDone(&g.p, SIDE_OSIER));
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
void osierWalk(void) {
    assert(sideOpen(&g.p, SIDE_OSIER) && !g.p.lake && sideSite(&g.p, SIDE_OSIER) == OSIER_STEPS);
    toBell(MAP_VALE);
    strollTo(OSIER_STEPS);
    mark("oldLanding");
    press(A);
    assert(g.p.area == OSIER_TOWN && g.p.lake == SAW_OSIER);
    pauseSteps(30);
    mark("osierFromTheBank");
    strollTo(TEASEL);
    says(TEASEL, "Etta");
    shut();
    strollTo(WISH_BOARD);
    says(WISH_BOARD, "Cal");
    shut();
    lamps();
    fetches();
    shadows(true);
    buildIt(0, 40);
    strollTo(TIN_ROOF);
    press(A);
    assert(g.osier.listening);
    pauseSteps(TIN_WARMS + 10);
    assert(granted(&g.p, ETTA_WISH) && g.page == TALK);
    shut();
    inAndOut(0);
    weaveOne();
    pauseSteps(20);
    assert(g.p.lake & BASKET_MADE && g.page == TALK);
    readable(g.msg);
    shut();
    mark("tinHouse");
    strollTo(LAKE_OUT);
    press(A);
    buildIt(1, 60);
    inAndOut(1);
    strollTo(LAKE_AGAIN + 1);
    says(LAKE_AGAIN + 1, "yours");
    shut();
    strollTo(HULL_PAINTS);
    for (int i = 0; i < 5; i++)
        press(A);
    assert(hullColor(&g.p) == 5);
    strollTo(NAME_BOARD);
    press(A), press(A);
    assert(hullName(&g.p) == 2);
    mark("boatHouse");
    strollTo(LAKE_OUT + 1);
    press(A);
    lap(true);
    assert(granted(&g.p, RUE_WISH) && granted(&g.p, NERU_WISH));
    buildIt(2, 80);
    inAndOut(2);
    strollTo(LAKE_AGAIN + 2);
    says(LAKE_AGAIN + 2, "kitchen");
    mark("overTheKitchen");
    shut();
    strollTo(NELLS_WINDOW);
    says(NELLS_WINDOW, "WARM");
    shut();
    assert(sideSite(&g.p, SIDE_OSIER) == WISH_BOARD);
    strollTo(LAKE_OUT + 2);
    press(A);
    everybodyIn(true);
    inAndOut(2);
    strollTo(NELLS_WINDOW);
    says(NELLS_WINDOW, "Nell");
    mark("nellsWindow");
    shut();
    strollTo(LAKE_OUT + 2);
    press(A);
    pauseSteps(40);
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.lake == g.p.lake);
    puts("PASS seven small wishes, three houses, one goose and everybody home");
}
void homecomingChecks(void) {
    // Every order a wish could come true in is still a proper save, and the needle always has somewhere to go
    int ways = 0;
    for (unsigned k = 0; k < 1u << WISHES; k++)
        for (unsigned built = 0; built < 1u << LAKE_HOUSES; built++) {
            Save p = beenEverywhere();
            p.area = FIELD;
            p.lake = SAW_OSIER | k * GRANTED | built * RAISED | built * SAW_LAKE | (built & 2 ? MY_BOAT : 0);
            bool ok = (!(k & 1 << ETTA_WISH) || built & 1) && (!(k & (1 << RUE_WISH | 1 << NERU_WISH)) || built & 2) && (!(k & 1 << JORY_WISH) || (k == (1u << WISHES) - 1 && built & 4));
            assert(validOsier(&p) == ok);
            if (!ok)
                continue;
            int next = nextLake(&p);
            assert(next >= OSIER_STEPS && next <= NELLS_WINDOW && osierOpen(&p, next) && sideSite(&p, SIDE_OSIER) == next);
            ways++;
        }
    // Things that can't have happened
    static const unsigned never[] = {GRANTED, SAW_OSIER | SAW_LAKE, SAW_OSIER | 1u * ROOFED, SAW_OSIER | HULL_PAINT, SAW_OSIER | HULL_NAME, SAW_OSIER | BASKET_MADE, SAW_OSIER | MY_BOAT, SAW_OSIER | ALL_HOME, 1u << 29 | SAW_OSIER};
    for (int i = 0; i < COUNT(never); i++) {
        Save p = beenEverywhere();
        p.lake = never[i];
        assert(!validOsier(&p) && !valid(&p));
    }
    // Turned off indoors, and back again
    for (int k = 0; k < LAKE_HOUSES; k++) {
        Save p = lakeside(SAW_OSIER | 7u * RAISED | 7u * SAW_LAKE), back;
        p.area = TIN_ROOM + k, p.x = 0, p.z = -2.2f;
        assert(valid(&p) && writeSave(1, &p) && load(1, &back) == SLOT_READY && back.area == TIN_ROOM + k);
        p.lake &= ~((unsigned)SAW_LAKE << k);
        assert(!valid(&p));
    }
    // Not a penny is taken from anybody who hasn't got enough
    Save p = lakeside(SAW_OSIER);
    p.gold = 39;
    resume(&g, p);
    strollTo(LAKE_SIGN);
    says(LAKE_SIGN, "Press A again"), shut();
    press(A);
    assert(g.p.gold == 39 && !raised(&g.p, 0) && strstr(g.msg, "39"));
    readable(g.msg);
    shut();
    // Fidgeting. It starts again as often as you like.
    p = lakeside(SAW_OSIER | RAISED);
    resume(&g, p);
    strollTo(TIN_ROOF);
    press(A);
    pauseSteps(60);
    for (int i = 0; i < 8; i++)
        cmd((Cmd){.z = -1});
    assert(!g.osier.listening && !granted(&g.p, ETTA_WISH));
    // Four colors of roof, one sign
    resume(&g, p);
    strollTo(LAKE_SIGN);
    for (int i = 1; i <= LAKE_ROOFS; i++) {
        press(A);
        assert(lakeRoof(&g.p, 0) == i % LAKE_ROOFS && valid(&g.p));
    }
    // Six baskets, and the wrong rod only ever costs you a laugh
    p = lakeside(SAW_OSIER | RAISED | SAW_LAKE);
    p.area = TIN_ROOM, p.x = 0, p.z = -2.4f;
    resume(&g, p);
    for (int i = 0; i < 6; i++) {
        weaveOne();
        if (g.page == TALK)
            readable(g.msg), shut();
        int at = g.osier.at;
        strollTo(WILLOW_ROD + (g.osier.weave[at] + 1) % RODS);
        press(A);
        assert(g.osier.at == at);
    }
    // The boat: she can't get stuck, she can't go through anything, and wherever you
    // stop you can still get out if there's anything to get out onto
    unsigned all = SAW_OSIER | 7u * RAISED | 7u * SAW_LAKE | MY_BOAT;
    p = lakeside(all);
    p.x = 9, p.z = -.6f;
    resume(&g, p);
    lap(false);
    assert(granted(&g.p, RUE_WISH) && granted(&g.p, NERU_WISH));
    // A shore errand selected on the water starts at the nearest landing.
    assert(nextLake(&g.p) == MOTH_LAMP);
    strollTo(ROW_BOAT);
    press(A);
    assert(rowing(&g) && !siteStands(&g, MOTH_LAMP));
    followSide(&g, SIDE_OSIER, false);
    assert(goal(&g)->site == ROW_BOAT && siteStands(&g, ROW_BOAT));
    assert(strstr(goal(&g)->goal, "Tie up"));
    reachSpot(&g);
    assert(spotPin(&g) == MOTH_LAMP);
    followArea(&g, BRIAR);
    assert(goal(&g)->site == ROW_BOAT && areaPin(&g) == BRIAR);
    assert(questStep(&g, Q_CURTAIN)->site == ROW_BOAT);
    unsigned seed = 77;
    resume(&g, p);
    strollTo(ROW_BOAT);
    press(A);
    float furthest = 0;
    for (int i = 0; i < 12000; i++) {
        seed = seed * 1103515245u + 12345u;
        static float push, turn;
        if (i % 60 == 0)
            push = seed >> 16 & 1 ? 1 : -.5f, turn = (int)(seed >> 18) % 3 - 1;
        cmd((Cmd){.z = push, .x = turn});
        if (!rowing(&g) || !boatClear(g.osier.x, g.osier.z))
            fprintf(stderr, "After %d: rowing %d at %.2f %.2f, page %d, area %d, save %d: %s\n", i, rowing(&g), g.osier.x, g.osier.z, g.page, g.p.area, valid(&g.p), g.msg);
        assert(rowing(&g) && boatClear(g.osier.x, g.osier.z));
        furthest = fmaxf(furthest, dist(g.osier.x - MOOR_X, g.osier.z - MOOR_Z));
        Point m = tieUp(&g);
        assert(!solid(OSIER_TOWN, m.x, m.z, .34f));
        if (i % 400 == 0) { // Turned off in the middle of the lake
            Save kept = safeProfile(&g);
            assert(valid(&kept) && !solid(OSIER_TOWN, kept.x, kept.z, .34f));
        }
    }
    assert(furthest > 10);
    // Everything anybody says fits, whenever you ask
    static const unsigned when[] = {SAW_OSIER, SAW_OSIER | 7u * RAISED | 7u * SAW_LAKE | MY_BOAT, SAW_OSIER | 127u * GRANTED | 7u * RAISED | 7u * SAW_LAKE | MY_BOAT | BASKET_MADE, OSIER_BITS};
    static const int talks[] = {TEASEL, RILL_BUILDER, LITTLE_RUE, WISH_BOARD, OSIER_GOOSE, SUN_PLATE, MOTH_LAMP, TIN_ROOF, LAKE_AGAIN, LAKE_AGAIN + 1, LAKE_AGAIN + 2, HULL_PAINTS, NAME_BOARD, SEVEN_HOOKS, NELLS_WINDOW, SUNK_ROOF, SUNK_ROOF + 1, SUNK_ROOF + 2};
    int lines = 0;
    for (int i = 0; i < COUNT(when); i++)
        for (int k = 0; k < COUNT(talks); k++) {
            resume(&g, lakeside(when[i]));
            for (int n = 0; n < 9; n++) {
                const char *line = osierVisit(&g, talks[k]);
                if (line)
                    readable(line), lines++;
                g.osier.page = 0;
            }
        }
    printf("PASS %d ways round seven wishes, %d lines, and a boat that can always get home\n", ways, lines);
}
