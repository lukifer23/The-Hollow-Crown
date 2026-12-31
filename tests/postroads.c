#include "conversations.h"
#include "dragonroads.h"
#include <stdlib.h>
#include <string.h>

// Six letters, one snail, and a road that's only there as far as the light goes.
static Game t;
static const unsigned lessons = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP;
static const unsigned sorted = ASKED_POST | SAW_OFFICE | MET_SORTER | SORTED_POST;
static void start(unsigned bits, int area) {
    Save p = beforeCrosswinds();
    p.hop = lessons, p.post = bits, p.warm = p.kinds = p.winds = p.peak = 0;
    p.area = area, p.x = 0, p.z = area == OLD_ROAD ? -31.4f : area == SORTING_ROOM ? -4.2f : -18.4f, p.yaw = 0;
    const Save want = p;
    t = (Game){.p = p, .opt = {.mode = 1}};
    resume(&t, t.p);
    t.p.area = want.area, t.p.x = want.x, t.p.z = want.z, t.page = PLAY;
    step(&t, (Cmd){0});
}
static void readable(const char *line) {
    if (strlen(line) > 157 || strchr(line, '%')) {
        fprintf(stderr, "%d letters: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void waitTicks(int n) {
    while (n--)
        step(&t, (Cmd){0});
}
static void at(int site) {
    const Site s = liveSite(&t, site);
    t.p.area = s.area, t.p.x = s.x, t.p.z = s.z, t.page = PLAY;
    assert(postSiteOpen(&t.p, site));
    interact(&t, site);
}
static void sorting(void) {
    // Six holes, six letters, and no two alike
    unsigned holes = 0, pairs = 0;
    for (int i = 0; i < OLD_LETTERS; i++) {
        holes |= 1u << holeOrder[i];
        for (int j = 0; j < i; j++)
            pairs += oldLetters[i].stamp == oldLetters[j].stamp && oldLetters[i].wax == oldLetters[j].wax;
        readable(oldLetters[i].says);
        assert(strlen(oldLetters[i].to) < 40);
    }
    assert(holes == (1u << OLD_LETTERS) - 1 && !pairs);
    start(0, HOP_HILL);
    assert(postOpen(&t.p) && postChapter(&t.p)->task.site == BILLOW && !postSiteOpen(&t.p, OFFICE_DOOR));
    interact(&t, BILLOW);
    assert(t.p.post == ASKED_POST && t.page == TALK && t.p.tracked == Q_POST && goal(&t)->site == OFFICE_DOOR);
    readable(t.msg);
    at(OFFICE_DOOR);
    assert(t.p.area == SORTING_ROOM && t.p.post & SAW_OFFICE && !postSiteOpen(&t.p, SORT_TABLE) && !postSiteOpen(&t.p, ROAD_DOOR));
    at(EXPRESS);
    readable(t.msg);
    at(SORT_TABLE);
    assert(t.page == SORT_PAGE);
    step(&t, (Cmd){.hit = B}); // Later's fine
    assert(t.page == PLAY && !(t.p.post & SORTED_POST));
    // The door stays usable in both directions before a single letter
    // has been sorted. The kettle gets one welcome, even after a reload.
    const unsigned open = ASKED_POST | SAW_OFFICE | MET_SORTER;
    const int arrived = t.p.xp;
    at(OFFICE_OUT);
    assert(t.p.area == HOP_HILL && t.p.post == open && valid(&t.p));
    Save back;
    assert(writeSave(1, &t.p) && load(1, &back) == SLOT_READY);
    resume(&t, back);
    waitTicks(2);
    step(&t, (Cmd){.hit = A});
    assert(t.page == PLAY && t.p.area == SORTING_ROOM && t.p.post == open && t.p.xp == arrived);
    waitTicks(2);
    step(&t, (Cmd){.hit = A});
    assert(t.p.area == HOP_HILL);
    waitTicks(2);
    step(&t, (Cmd){.hit = A});
    assert(t.p.area == SORTING_ROOM && t.p.post == open && t.p.xp == arrived);
    assert(goal(&t)->site == SORT_TABLE);
    at(SORT_TABLE);
    for (int i = 0; i < OLD_LETTERS; i++)
        for (int tries = 0; t.page == SORT_PAGE && t.post.letter == i; tries++) {
            assert(tries < OLD_LETTERS); // Trying every hole always gets there
            step(&t, (Cmd){.hit = A});
            if (t.page == SORT_PAGE && t.post.letter == i)
                step(&t, (Cmd){.hit = RIGHT});
        }
    assert(t.page == PLAY && t.p.post == sorted && valid(&t.p));
    puts("PASS six letters, six pigeonholes, and a wrong one only pops out again");
}
static void theRoad(void) {
    start(sorted, SORTING_ROOM);
    at(ROAD_DOOR);
    waitTicks(2); // She comes through just behind you
    assert(t.p.area == OLD_ROAD && t.p.post & SAW_OLD_ROAD);
    int shooed = 0;
    for (int i = 0; i < POST_LAMPS; i++) {
        // There's a road as far as this lamp, and nothing after it
        const Site s = sites[POST_LAMP + i];
        assert(postChapter(&t.p)->task.site == POST_LAMP + i && !solid(OLD_ROAD, s.x, s.z, .32f) && !occupied(&t, OLD_ROAD, s.x, s.z, .32f));
        assert(occupied(&t, OLD_ROAD, roadMiddle(postLamps[i].z + 3), postLamps[i].z + 3, .32f));
        for (int k = 0; k < POST_LAMPS; k++)
            assert(postSiteOpen(&t.p, POST_LAMP + k) == (k == i)); // One at a time
        for (int puffs = 0; postLit(&t.p) == i; puffs++) {
            assert(puffs < 2);
            at(POST_LAMP + i);
            waitTicks(BREATH_TICKS + 2);
            shooed += postLit(&t.p) == i;
        }
        assert(valid(&t.p));
    }
    int asleep = 0;
    for (int i = 0; i < POST_LAMPS; i++)
        asleep += crinkled[i];
    assert(shooed == asleep && postSiteOpen(&t.p, ROAD_END) && !occupied(&t, OLD_ROAD, 0, 31.6f, .32f));
    // And you can walk all of it, down the middle
    for (float z = -32; z < 32; z += .25f)
        assert(!solid(OLD_ROAD, roadMiddle(z), z, .32f));
    t.p.tracked = Q_SKY, t.pin = 0, t.p.post = sorted | SAW_OLD_ROAD | POST_LIT;
    assert(goal(&t)->site == POST_LAMP + 1); // Whatever else you were in the middle of
    puts("PASS nine lamps, and four crinkles who needed a nap somewhere else");
}
static void sixLetters(void) {
    for (int way = 0; way < 2; way++) { // Either way round
        start(sorted | SAW_OLD_ROAD | EVERY_POST_LAMP, FIELD);
        for (int n = 0; n < OLD_LETTERS; n++) {
            const int i = way ? OLD_LETTERS - 1 - n : n;
            const char *said = handLetter(&t, oldLetters[i].who);
            assert(said && !handLetter(&t, oldLetters[i].who) && valid(&t.p));
            assert((nextLetter(&t.p) < 0) == (n == OLD_LETTERS - 1));
        }
        assert(postChapter(&t.p)->task.site == ROUND_MAP);
        at(ROUND_MAP);
        readable(t.msg);
        assert(t.p.post & MAP_JOINED && postChapter(&t.p)->task.site == ROAD_END && !completed(&t.p, Q_POST));
        at(ROAD_END);
        readable(t.msg);
        assert(t.p.post == POST_BITS && completed(&t.p, Q_POST) && valid(&t.p));
    }
    // Nobody's handed anything early
    start(sorted | SAW_OLD_ROAD, FIELD);
    for (int i = 0; i < OLD_LETTERS; i++)
        assert(!handLetter(&t, oldLetters[i].who));
    // Kept, and never half kept
    Save back;
    start(POST_BITS, FIELD);
    const Save kept = safeProfile(&t);
    assert(writeSave(1, &kept) && load(1, &back) > 0 && back.post == POST_BITS);
    static const unsigned bad[] = {SAW_OFFICE, ASKED_POST | MET_SORTER, sorted | POST_LIT, sorted | SAW_OLD_ROAD | POST_LIT << 1, sorted | SAW_OLD_ROAD | LETTER_GIVEN, POST_BITS & ~MAP_JOINED, POST_BITS + 1u};
    for (int i = 0; i < COUNT(bad); i++) {
        back.post = bad[i];
        assert(!validPost(&back));
    }
    back.post = ASKED_POST, back.hop = 0;
    assert(!validPost(&back) && !postOpen(&back));
    puts("PASS six letters delivered in any order, and somebody a long way off lit theirs");
}
void oldRoadChecks(void) {
    sorting();
    theRoad();
    sixLetters();
}

// All of it, on foot
static void shut(void) {
    for (int i = 0; i < 6 && g.page != PLAY; i++) // Some people have got something to show you, after
        press(g.page == TALK ? A : B);
    assert(g.page == PLAY);
}
static void say(int site, const char *name) {
    strollTo(site);
    press(A);
    pauseSteps(50);
    if (name)
        mark(name);
    shut();
}
void oldRoadHome(void) { // Back through all the doors, if you're behind any
    while (farStopOf(g.p.area) == MAP_VALE && g.p.area != FIELD) {
        const int out = wardensWay(g.p.area, FIELD)->site;
        if (dist(sites[out].x - g.p.x, sites[out].z - g.p.z) > 12) // It's a long road
            travelTo(out);
        strollTo(out);
        press(A);
        pauseSteps(4);
    }
}
void upHopHill(void) { // Home first, and in by your own front door
    if (g.p.area != FIELD)
        ringFor(MAP_VALE);
    strollTo(COTTAGE);
    press(A);
    go(0, 0);
    go(1.2f, 3);
    strollTo(BIG_DOOR);
    press(A);
    strollTo(YARD_DOOR);
    press(A);
    strollTo(HILL_STILE);
    press(A);
    assert(g.p.area == HOP_HILL);
}
void oldRoadWalk(void) {
    assert(postOpen(&g.p) && !g.p.post);
    shut();
    upHopHill();
    say(BILLOW, "whoAreTheLampsFor");
    assert(g.p.post == ASKED_POST);
    strollTo(OFFICE_DOOR);
    press(A);
    pauseSteps(60);
    mark("thereIsAKettle");
    say(EXPRESS, "theFastOnes");
    strollTo(SORT_TABLE);
    press(A);
    pauseSteps(20);
    mark("waxAndStamp");
    for (int n = 0; n < 60 && g.page == SORT_PAGE; n++)
        press(holeOrder[g.post.hole] == g.post.letter ? A : RIGHT);
    assert(g.p.post & SORTED_POST);
    pauseSteps(40);
    strollTo(ROAD_DOOR);
    press(A);
    pauseSteps(60);
    mark("notMuchOfIt");
    for (int i = 0; i < POST_LAMPS; i++) {
        strollTo(POST_LAMP + i);
        if (i == 2)
            mark("aCrinkle");
        for (int k = 0; k < 2 && postLit(&g.p) == i; k++) {
            press(A);
            pauseSteps(BREATH_TICKS + 30);
        }
        assert(postLit(&g.p) == i + 1);
        if (i == 5)
            mark("asFarAsTheLight");
    }
    pauseSteps(40);
    assert(postLit(&g.p) == POST_LAMPS && valid(&g.p));
    static const char *const got[OLD_LETTERS] = {"aBiggerBasket", "andPears", "aVeryLongTowel", "aKnotForEveryMile", "lightOne", "byTheSmile"};
    for (int n = 0; n < OLD_LETTERS; n++) {
        const int i = nextLetter(&g.p);
        assert(i >= 0);
        if (g.p.area != sites[oldLetters[i].who].area)
            oldRoadHome();
        if (farState(&g.p, farStopOf(sites[oldLetters[i].who].area)) == PLACE_BEEN) // No bell there yet? Then it's a walk, by the needle
            ringFor(farStopOf(sites[oldLetters[i].who].area));
        for (int doors = 0; g.p.area != sites[oldLetters[i].who].area; doors++) {
            assert(doors < 12);
            const int way = wardensWay(g.p.area, sites[oldLetters[i].who].area)->site;
            travelTo(way);
            press(A);
            pauseSteps(4);
        }
        catchUp(oldLetters[i].who); // Una's hardly ever at home
        press(A);
        assert(g.p.post & (unsigned)LETTER_GIVEN << i);
        pauseSteps(50);
        mark(got[i]);
        shut();
    }
    upHopHill();
    travelTo(OFFICE_DOOR);
    press(A);
    strollTo(ROUND_MAP);
    press(A);
    pauseSteps(250);
    mark("theyAllFit");
    shut();
    travelTo(ROAD_END);
    strollTo(ROAD_END);
    press(A);
    pauseSteps(430);
    mark("somebodyLitTheirs");
    shut();
    look(0, 60, -.1f);
    assert(completed(&g.p, Q_POST));
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.post == g.p.post);
    puts("PASS a very fast snail, nine lamps, six letters and a long way off");
}
