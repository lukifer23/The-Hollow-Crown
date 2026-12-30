#include "conversations.h"
#include "pilot.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// Mabel's bottom drawer. Eight labels, sixteen people and places, and every
// one of them can be found by following the needle.
static Game t;
static bool may(unsigned bits) {
    Save p = beenEverywhere();
    p.threads = bits;
    return validThreads(&p);
}
static void readable(const char *line, size_t most) {
    if (strlen(line) > most) {
        fprintf(stderr, "%d letters is too long: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static bool standBy(int site) {
    Site s = liveSite(&t, site);
    for (int r = 0; r < 7; r++)
        for (int k = 0; k < 32; k++) {
            float d = .7f + .28f * r, x = s.x + d * sinf(k * PI / 16), z = s.z + d * cosf(k * PI / 16);
            if (solid(s.area, x, z, .33f) || occupied(&t, s.area, x, z, .33f))
                continue;
            t.p.x = x, t.p.z = z, t.p.yaw = t.face = atan2f(s.x - x, s.z - z);
            if (nearest(&t) == site)
                return true;
        }
    return false;
}
static void goTo(int site) {
    t.page = PLAY;
    t.p.area = sites[site].area, t.p.x = sites[site].x, t.p.z = sites[site].z;
    resume(&t, t.p);
    t.page = PLAY;
    if (!siteStands(&t, site) || !standBy(site)) {
        fprintf(stderr, "Nobody can get to %s\n", sites[site].name);
        abort();
    }
}
static void until(int site, const char *line) { // Hello first, if you've never met
    for (int n = 0; n < 8; n++) {
        interact(&t, site);
        introduce(&t, site);
        bool said = t.page == TALK && !strcmp(t.msg, line);
        t.page = PLAY;
        if (said)
            return;
    }
    fprintf(stderr, "%s never says: %s\nLast words: %s\n", sites[site].name, line, t.msg);
    abort();
}
static Save ready(void) {
    Save p = beenEverywhere();
    p.threads = 0;
    p.amber = amberHousehold();
    p.knock |= MET_TANSY;
    p.mill = MET_ORLA | WEST_FLOW | EAST_FLOW | REVERSED | COUNTED, p.westPipe = primedPipe(0), p.eastPipe = primedPipe(1);
    p.ledger = MET_NIM;
    assert(valid(&p));
    return p;
}
// Every way of standing at the hunt book, with the room still in the picture
static void roomToLook(void) {
    Game g = {0};
    init(&g);
    g.p.area = OWLHOLD;
    g.page = PLAY;
    float x = sites[HUNT_BOOK].x, back = sites[HUNT_BOOK].z - 1.65f;
    int looks = 0;
    for (int i = -4; i <= 4; i++)
        for (int j = 0; j < 5; j++)
            for (int k = 0; k < 24; k++) {
                g.p.x = x + .4f * i, g.p.z = back + 1.6f + .4f * j, g.p.yaw = k * PI / 12 - PI;
                if (solid(OWLHOLD, g.p.x, g.p.z, .35f))
                    continue;
                updateCamera(&g, true);
                assert(!(g.view.z < back && fabsf(g.view.x - x) < 1.58f && g.view.y > 1.31f && g.view.y < 2.95f));
                looks++;
            }
    assert(looks > 300);
}
// The lost number is still with Hollis after moving in. Follow the
// label through a change of shift without visiting the empty room.
static void findHollis(void) {
    Save p = ready();
    p.company = sharedHousehold(HOLLIS_TOO).company;
    p.threads = (THREAD_BITS & ~THREADS_TIED) & ~((THREAD_GOT | THREAD_HOME) << THE_HUNDREDTH);
    p.clock = 4 * 60 * MINUTE_TICKS;
    assert(valid(&p) && !isAbout(&p, HOLLIS) && gardenHours(&p));
    t = (Game){0};
    resume(&t, p);
    assert(nextThread(&t.p) == THE_HUNDREDTH);
    interact(&t, BOTTOM_DRAWER);
    int site = threadSite(&t.p);
    assert(site == GARDEN_MATE && spotPin(&t) == site && siteStands(&t, site));
    assert(!siteStands(&t, HOLLIS) && !siteStands(&t, INDOOR_MATE));
    t.page = PLAY;
    Save keep = safeProfile(&t), back;
    assert(keep.followNotice == SIDE_THREADS + 1 && keep.followArea == FIELD + 1);
    assert(valid(&keep) && writeSave(2, &keep) && load(2, &back) == SLOT_READY);
    resume(&t, back);
    assert(spotPin(&t) == GARDEN_MATE);
    // Older labels could have the right invitation and the wrong room.
    keep.followArea = HOME + 1;
    assert(valid(&keep));
    resume(&t, keep);
    assert(spotPin(&t) == GARDEN_MATE);
    for (int hour = 0; hour < 24; ++hour) {
        t.p.clock = ((hour + 18) % 24) * 60 * MINUTE_TICKS;
        bool garden = hour >= 8 && hour < 18;
        int want = garden ? GARDEN_MATE : INDOOR_MATE;
        assert(spotPin(&t) == want && siteStands(&t, want));
        assert(sideSite(&t.p, SIDE_THREADS) == want && sideArea(&t.p, SIDE_THREADS) == (garden ? FIELD : HOME));
        assert(noticeSite(&t.p, SIDE_THREADS, areaPin(&t)) == want);
        assert(!strcmp(liveSite(&t, want).name, "Hollis"));
    }
    // One conversation in either place, even if the drawer picked the
    // other. The next instruction is to take the number to Nim.
    for (int day = 0; day < 2; ++day) {
        p.clock = (day ? 4 : 13) * 60 * MINUTE_TICKS;
        int here = day ? GARDEN_MATE : INDOOR_MATE;
        t.p = p;
        goTo(here);
        followSide(&t, SIDE_THREADS, false);
        assert(spotPin(&t) == here && goal(&t)->site == here);
        until(here, lostThings[THE_HUNDREDTH].got);
        assert(threadCarried(&t.p, THE_HUNDREDTH) && spotPin(&t) == NIM);
        assert(!tellThread(&t, here) && valid(&t.p));
    }
    // The same person can be a long way from both addresses.
    p.together = ALONG;
    p.area = WINDMERE;
    p.x = sites[TWO_PLACE + 1].x;
    p.z = sites[TWO_PLACE + 1].z - 1.4f;
    assert(valid(&p));
    resume(&t, p);
    step(&t, (Cmd){0});
    followSide(&t, SIDE_THREADS, false);
    assert(sideArea(&t.p, SIDE_THREADS) == WINDMERE && areaPin(&t) == WINDMERE);
    assert(spotPin(&t) == WALK_MATE && goal(&t)->site == WALK_MATE && siteStands(&t, WALK_MATE));
    keep = safeProfile(&t);
    assert(keep.followArea == WINDMERE + 1 && keep.followNotice == SIDE_THREADS + 1);
    assert(valid(&keep) && writeSave(2, &keep) && load(2, &back) == SLOT_READY);
    resume(&t, back);
    assert(spotPin(&t) == WALK_MATE && areaPin(&t) == WINDMERE);
    t.p.riding = 1;
    reachSpot(&t);
    Point to;
    assert(!walkingWithYou(&t.p) && spotPin(&t) == WALK_MATE && strstr(goal(&t)->goal, "Dismount"));
    assert(destination(&t, &to) && to.x == t.p.x && to.z == t.p.z);
    t.p.riding = 0;
    step(&t, (Cmd){0});
    assert(walkingWithYou(&t.p) && t.together.area == WINDMERE);
    assert(standBy(WALK_MATE));
    until(WALK_MATE, lostThings[THE_HUNDREDTH].got);
    assert(spotPin(&t) == NIM && threadCarried(&t.p, THE_HUNDREDTH) && valid(&t.p));
    puts("PASS Hollis in the garden, indoors, on a walk and back from two saves");
}

void drawerChecks(void) {
    findHollis();
    roomToLook();
    assert(may(0) && may(DRAWER_OPEN) && may(DRAWER_OPEN | THREAD_GOT) && may(DRAWER_OPEN | THREAD_GOT | THREAD_HOME) && may(THREAD_BITS) && may(THREAD_BITS & ~(unsigned)THREADS_TIED));
    assert(!may(THREAD_GOT) && !may(DRAWER_OPEN | THREAD_HOME) && !may(DRAWER_OPEN | THREADS_TIED) && !may(THREAD_BITS + 1u) && !may(THREAD_BITS & ~(unsigned)(THREAD_HOME << 3)));
    for (int k = 0; k < THREADS; k++) {
        readable(lostThings[k].label, 157), readable(lostThings[k].got, 157), readable(lostThings[k].home, 157), readable(lostThings[k].name, 32);
        assert(lostThings[k].from != lostThings[k].to);
        for (int j = 0; j < k; j++)
            assert(lostThings[j].from != lostThings[k].from && lostThings[j].to != lostThings[k].to);
    }
    // Nobody says a word about it until the drawer's been opened.
    t = (Game){.p = ready(), .opt = {.mode = 1}};
    assert(valid(&t.p) && sideOpen(&t.p, SIDE_THREADS) && threadSite(&t.p) == BOTTOM_DRAWER && !siteStands(&t, DADS_HAT));
    for (int i = 0; i < SITES; i++) {
        Save before = t.p;
        assert(!tellThread(&t, i) && !memcmp(&before, &t.p, sizeof before));
    }
    goTo(BOTTOM_DRAWER);
    interact(&t, BOTTOM_DRAWER);
    assert(t.page == TALK && strstr(t.msg, "Eight things") && t.p.threads == DRAWER_OPEN);
    readable(t.msg, 157);
    for (int k = 0; k < THREADS + 1; k++) { // Every label, and round again, and each sets the needle
        interact(&t, BOTTOM_DRAWER);
        assert(!strcmp(t.msg, lostThings[k % THREADS].label) && spotPin(&t) == lostThings[k % THREADS].from);
    }
    // The needle does all eight by itself, there and back, and each is paid for once.
    int gold = t.p.gold, trips = 0;
    while (threadsHome(&t.p) < THREADS) {
        int k = nextThread(&t.p), site = threadSite(&t.p), had = t.p.gold;
        if (k < 0)
            for (int i = 0; i < THREADS; i++)
                if (!threadHome(&t.p, i))
                    fprintf(stderr, "Stuck: %s, %s to %s\n", lostThings[i].name, sites[lostThings[i].from].name, sites[lostThings[i].to].name);
        assert((unsigned)k < THREADS && trips++ < 2 * THREADS && sideSite(&t.p, SIDE_THREADS) == site);
        bool got = threadGot(&t.p, k);
        assert(site == (got ? lostThings[k].to : lostThings[k].from));
        goTo(site);
        until(site, got ? lostThings[k].home : lostThings[k].got);
        assert(threadGot(&t.p, k) && threadHome(&t.p, k) == got && t.p.gold >= had + 15 * got);
        assert(spotPin(&t) == (got ? threadSite(&t.p) : lostThings[k].to));
        char line[96];
        threadLine(&t.p, line, sizeof line);
        assert(strlen(line) < 60);
        interact(&t, site); // Once is enough
        assert(t.page != TALK || (strcmp(t.msg, lostThings[k].got) && strcmp(t.msg, lostThings[k].home)));
        Save back;
        Save keep = ready();
        keep.threads = t.p.threads;
        assert(valid(&keep) && writeSave(g.slot, &keep) && load(g.slot, &back) == SLOT_READY && back.threads == keep.threads);
        if (k == NELLS_SHOES) {
            Game shelf = {.p = back};
            shelf.p.crypt |= READ_SHELF;
            const char *description = cryptVisit(&shelf, OSIER_SHELF);
            readable(description, 157);
            assert(strstr(description, "Six pairs") && strstr(description, got ? "by her door" : "in your pack"));
            assert(!shelf.save && !tellThread(&shelf, OSIER_SHELF) && shelf.p.threads == back.threads);
        }
    }
    assert(trips == 2 * THREADS && t.p.gold >= gold + 15 * THREADS && threadSite(&t.p) == BOTTOM_DRAWER && !sideDone(&t.p, SIDE_THREADS) && !siteStands(&t, DADS_HAT));
    goTo(BOTTOM_DRAWER);
    gold = t.p.gold;
    interact(&t, BOTTOM_DRAWER);
    assert(strstr(t.msg, "blanket") && t.p.gold == gold + 80 && threadsTied(&t.p) && sideDone(&t.p, SIDE_THREADS) && !sideOpen(&t.p, SIDE_THREADS));
    readable(t.msg, 157);
    interact(&t, BOTTOM_DRAWER);
    assert(strstr(t.msg, "empty") && t.p.gold == gold + 80);
    readable(t.msg, 157);
    // What's left behind: another sock, and six pairs of shoes
    goTo(SOCK_PEGS);
    until(SOCK_PEGS, "Seven little pegs. There's a new sock on the last one, blue, and rather wobbly. Jory's been learning to knit. 'For whoever's next,' he says.");
    // In any order: whatever you've got in your bag, the label sends you on with it.
    for (int k = 0; k < THREADS; k++) {
        t.p = ready();
        t.p.threads = DRAWER_OPEN | (unsigned)THREAD_GOT << k;
        assert(nextThread(&t.p) == k && threadSite(&t.p) == lostThings[k].to);
    }
    // Somebody who's only just rung the bell isn't sent anywhere they can't get to.
    Save early = {.hp = 100, .z = -27, .tea = 2, .threads = DRAWER_OPEN};
    assert(nextThread(&early) < 0 && threadSite(&early) == BOTTOM_DRAWER);
    printf("PASS eight labels, %d trips, and the needle knew every one\n", trips);
}

// Six of the eight, in one long evening: two in the village, two in the March,
// one off a peg and one off a stump. The bells do the walking.
static void onTo(int site) {
    int stop = farStopOf(sites[site].area);
    if (farStopOf(g.p.area) != stop) {
        if (!outside(g.p.area) && g.p.area != OWLHOLD)
            travelTo(bellSite(farStopOf(g.p.area)));
        strollTo(bellSite(farStopOf(g.p.area)));
        ringFor(stop);
    }
    if (*speakerName(site))
        catchUp(site);
    else
        strollTo(site);
}
static void hearThem(int site, const char *line, const char *frame) {
    for (int n = 0; n < 6; n++) {
        press(A);
        bool said = g.page == TALK && !strcmp(g.msg, line);
        if (said && frame) {
            pauseSteps(40);
            mark(frame);
        }
        for (int k = 0; k < 8 && g.page != PLAY; k++)
            press(B);
        if (said)
            return;
    }
    fprintf(stderr, "%s never says: %s\nLast words: %s\nStanding in %s at %.1f %.1f by %s, page %d\n", sites[site].name, line, g.msg, places[g.p.area].name, g.p.x, g.p.z, g.target < 0 ? "nobody" : sites[g.target].name, g.page);
    abort();
}
void drawerWalk(void) {
    static const char *const shot[THREADS][2] = {{"blueSockTaken", "jorysSock"}, {NULL, "nellsShoes"}, {NULL, NULL}, {NULL, "hobbsPear"}, {"otherSpoon", "boomsSpoon"}, {"goodHat", "dadsHat"}, {NULL, "jarBoat"}, {NULL, "straySpoon"}};
    int gold = g.p.gold;
    onTo(BOTTOM_DRAWER);
    look(sites[BOTTOM_DRAWER].x, sites[BOTTOM_DRAWER].z + 1, .3f);
    mark("drawerShut");
    press(A);
    assert(g.page == TALK && strstr(g.msg, "Eight things") && g.p.threads == DRAWER_OPEN);
    pauseSteps(30);
    mark("drawerOpen");
    press(B);
    press(A);
    assert(g.page == TALK && !strcmp(g.msg, lostThings[0].label));
    mark("firstLabel");
    press(B);
    int trips = 0;
    for (int k; (k = nextThread(&g.p)) >= 0;) {
        bool got = threadGot(&g.p, k);
        int site = threadSite(&g.p);
        assert(trips++ < 2 * THREADS);
        onTo(site);
        hearThem(site, got ? lostThings[k].home : lostThings[k].got, shot[k][got]);
        assert(threadGot(&g.p, k) && threadHome(&g.p, k) == got && valid(&g.p));
    }
    int home = threadsHome(&g.p);
    if (home < 5)
        fprintf(stderr, "Only %d of them are home, %x\n", home, g.p.threads);
    assert(home >= 5 && g.p.gold >= gold + 15 * home);
    onTo(BOTTOM_DRAWER);
    press(A);
    pauseSteps(30);
    mark("balls");
    assert(g.page == TALK && threadsTied(&g.p) == (home == THREADS));
    press(B);
    printf("PASS %d lost things taken home\n", home);
}
