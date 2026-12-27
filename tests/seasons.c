#include "conversations.h"
#include "pilot.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// The wheel on the green. It's always summer until somebody pushes, everything
// can be found by following the needle, and the hen is never wrong.
static Game t;
static const short lost[YEAR_FINDS] = {FIRST_LEAF, FIRST_FLAKE, FIRST_BUD};
static Save ready(unsigned year) {
    Save p = beenEverywhere();
    p.year = year;
    return p;
}
static bool may(unsigned year) {
    Save p = ready(year);
    return validYear(&p);
}
static void readable(const char *line, size_t most) {
    if (strlen(line) > most) {
        fprintf(stderr, "%d letters is too long: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static const char *use_(int site) {
    const Site *s = sites + site;
    t.p.area = s->area, t.p.x = s->x, t.p.z = s->z;
    Turning now = t.turning; // The leaf doesn't go home because you turned round
    resume(&t, t.p);
    t.turning = now;
    t.page = PLAY;
    if (!siteStands(&t, site) || solid(s->area, s->x, s->z, .33f)) {
        fprintf(stderr, "Nobody can use %s\n", s->name);
        abort();
    }
    interact(&t, site);
    assert(t.page == TALK);
    readable(t.msg, 157);
    t.page = PLAY;
    return t.msg;
}
void yearChecks(void) {
    const unsigned all = WHEEL_SEEN | 7 * YEAR_FOUND | 7 * YEAR_HUNG | YEAR_TURNS;
    assert(may(0) && may(WHEEL_SEEN) && may(all) && may(YEAR_BITS & ~(7u << YEAR_DAYS)));
    assert(!may(YEAR_FOUND) && !may(WHEEL_SEEN | YEAR_HUNG) && !may(WHEEL_SEEN | YEAR_TURNS) && !may(all | 5u << YEAR_DAYS) && !may(all | YEAR_BOOK) && !may(WHEEL_SEEN | YEAR_SAW) && !may(YEAR_BITS + 1u));
    // Until it turns, nothing about any day of any year is different.
    for (int d = 0; d < 40; d++) {
        Save p = ready(0), q = ready(WHEEL_SEEN | 7 * YEAR_FOUND | 7 * YEAR_HUNG);
        p.sunrises = q.sunrises = d;
        yearMorning(&q);
        assert(q.year == (WHEEL_SEEN | 7 * YEAR_FOUND | 7 * YEAR_HUNG) && seasonOf(&p) == SUMMER && seasonOf(&q) == SUMMER);
        for (int h = 0; h < 24; h++) {
            p.clock = q.clock = h * MINUTE_TICKS * 60;
            Weather a = weatherAt(&p), b = weatherAt(&q);
            assert(!memcmp(&a, &b, sizeof a));
        }
    }
    // The needle does the whole of it, starting from the notice.
    t = (Game){.p = ready(0)};
    assert(!yearTurns(&t.p) && sideOpen(&t.p, SIDE_YEAR) && !sideDone(&t.p, SIDE_YEAR) && yearSite(&t.p) == YEAR_WHEEL);
    for (int i = FIRST_LEAF; i <= YEAR_LAST; i++)
        assert(!siteStands(&t, i));
    int gold = t.p.gold;
    assert(strstr(use_(YEAR_WHEEL), "three pegs"));
    for (int n = 0; n < YEAR_FINDS; n++) {
        int site = yearSite(&t.p), k = site == lost[0] ? 0 : site == lost[1] ? 1 : 2;
        assert(site == lost[k] && !yearFound(&t.p, k));
        use_(site);
        if (k == FIND_LEAF)
            for (int i = 1; i < LEAF_HOPS; i++) {
                assert(!siteStands(&t, FIRST_LEAF) && siteStands(&t, FIRST_LEAF + i));
                followSide(&t, SIDE_YEAR, false);
                assert(spotPin(&t) == FIRST_LEAF + i && goal(&t)->site == FIRST_LEAF + i);
                use_(FIRST_LEAF + i);
            }
        if (k == FIND_BUD) {
            assert(strstr(t.msg, "very dry") && !yearFound(&t.p, k));
            use_(BUD_WATER);
            use_(FIRST_BUD);
        }
        if (k == FIND_FLAKE) { // It goes away if you fidget, and it waits for you
            t.p.x = sites[site].x, t.p.z = sites[site].z;
            for (int i = 0; i < FLAKE_WAIT / 2; i++)
                yearTick(&t);
            assert(t.turning.still > 20);
            t.p.x += .3f;
            yearTick(&t);
            assert(t.turning.still == 1 && !yearFound(&t.p, k));
            for (int i = 0; i < FLAKE_WAIT + 2; i++)
                step(&t, (Cmd){0});
        }
        assert(yearFound(&t.p, k) && valid(&t.p));
        for (int i = 0; i < 8 && t.page != PLAY; i++)
            t.page = PLAY;
    }
    assert(yearSite(&t.p) == YEAR_WHEEL);
    for (int n = 0; n < YEAR_FINDS; n++)
        assert(strstr(use_(YEAR_WHEEL), "hang up"));
    assert(!yearTurns(&t.p) && strstr(use_(YEAR_WHEEL), "ROUND") && seasonOf(&t.p) == AUTUMN && t.p.gold == gold + 80);
    // Izzy looks out of the window. Hello first, if you've never met.
    for (int n = 0; n < 4 && !(t.p.year & YEAR_TOLD); n++) {
        interact(&t, IZZY_BARR);
        t.page = PLAY;
    }
    assert(t.p.year & YEAR_TOLD);
    readable(t.msg, 157);
    // One page, and then the other
    int about = 0;
    for (int n = 0; n < 6; n++) {
        interact(&t, IZZY_BARR);
        about += !!strstr(t.msg, "of 8 on my page");
        t.page = PLAY;
    }
    assert(about == 3);
    // Two things to do in every season, there when it is and not when it isn't.
    for (int s = 0; s < SEASONS; s++) {
        int now = seasonOf(&t.p);
        for (int k = 0; k < YEAR_SIGHTS; k++)
            assert(siteStands(&t, YEAR_SPOT + k) == (k / 2 == now));
        for (int k = 0; k < 2; k++) {
            int site = yearSite(&t.p), had = t.p.gold;
            assert(site == YEAR_SPOT + 2 * now + k);
            char first[200];
            strcpy(first, use_(site));
            assert(t.p.gold == had + 10 && t.turning.show == 2 * now + k + 1);
            assert(strcmp(first, use_(site)) && t.p.gold == had + 10);
            for (int i = 0; i <= SIGHT_SHOW; i++)
                yearTick(&t);
            assert(!t.turning.show);
        }
        char line[160];
        yearLine(&t.p, line, sizeof line);
        readable(line, 157);
        assert(yearSite(&t.p) == (s == SEASONS - 1 ? IZZY_BARR : YEAR_WHEEL));
        if (s < SEASONS - 1)
            use_(YEAR_WHEEL);
    }
    for (int n = 0; n < 4 && !(t.p.year & YEAR_BOOK); n++) {
        interact(&t, IZZY_BARR);
        t.page = PLAY;
    }
    assert(sideDone(&t.p, SIDE_YEAR) && !sideOpen(&t.p, SIDE_YEAR) && valid(&t.p));
    Save back;
    assert(writeSave(t.slot, &t.p) && load(t.slot, &back) == SLOT_READY && back.year == t.p.year);
    // It goes round by itself, five mornings at a time, unless there's a wedge in it.
    Save p = ready(all | (unsigned)AUTUMN << YEAR_NOW);
    for (int d = 0; d < 45; d++) {
        assert(seasonOf(&p) == (AUTUMN + d / SEASON_DAYS) % SEASONS && validYear(&p) && seasonIn(&p, 3) == (AUTUMN + (d + 3) / SEASON_DAYS) % SEASONS);
        yearMorning(&p);
    }
    p.year |= YEAR_WEDGED;
    int held = seasonOf(&p);
    for (int d = 0; d < 20; d++)
        yearMorning(&p);
    assert(seasonOf(&p) == held);
    // The hen's never wrong, whatever the wheel's doing. Nor is Izzy's book.
    for (int from = 0; from < SEASONS; from++)
        for (int wedge = 0; wedge < 2; wedge++)
            for (int sky = 0; sky < SKIES - 1; sky++) { // The last one is only on the pass
                Save q = ready(all | (unsigned)from << YEAR_NOW | wedge * YEAR_WEDGED);
                q.sunrises = 3 * from + sky, q.area = FIELD, q.x = -37, q.z = -30;
                int days = daysUntil(&q, sky);
                if (days == NEVER_YET) {
                    assert(from == WINTER && wedge && (sky == SKY_SHOWER || sky == SKY_BOW || sky == SKY_RUMBLE));
                    continue;
                }
                while (days--)
                    q.sunrises++, yearMorning(&q);
                bool came = false;
                for (int c = 0; c < DAY_TICKS && !came; c += MINUTE_TICKS * 10) {
                    q.clock = c;
                    Weather w = weatherAt(&q);
                    came = sky == SKY_SHOWER ? w.rain > .15f : sky == SKY_BOW ? w.bow > .05f : sky == SKY_RUMBLE ? w.rumble > .05f : sky == SKY_FOG ? w.fog > .3f : sky == SKY_BLOW ? w.wind > .5f : w.lying > .5f;
                }
                if (!came)
                    fprintf(stderr, "%s never came, from %s, wedge %d\n", skyNames[sky], seasonNames[from], wedge);
                assert(came);
            }
    // Winter is white all day, and it never rains on it. The pass keeps its own.
    p = ready(all | (unsigned)WINTER << YEAR_NOW);
    for (int d = 0; d < 15; d++)
        for (int c = 0; c < DAY_TICKS; c += MINUTE_TICKS * 30) {
            p.sunrises = d, p.clock = c, p.area = FIELD;
            Weather w = weatherAt(&p);
            assert(w.lying == 1 && w.snow > 0 && !w.rain && !w.bow && skyOpen(&p, SNOW_HEAP));
        }
    // So has every fish. It's fatter then, and quicker, and never too big for the book.
    int each[SEASONS] = {0};
    for (int k = 0; k < FISH_KINDS; k++) {
        long size[2] = {0}, wait[2] = {0};
        each[fishSeason(k)]++;
        Game t = {0};
        init(&t);
        for (int good = 0; good < 2; good++)
            for (int i = 0, met = 0; met < 40; i++) {
                assert(i < 60000);
                t.page = PLAY, t.rod = (Rod){0};
                t.p = ready(all | YEAR_WEDGED | (unsigned)(good ? fishSeason(k) : (fishSeason(k) + 1) % SEASONS) << YEAR_NOW);
                t.p.tackle = MET_FATHOM, t.p.sunrises = i % 64, t.p.clock = i * 977 % DAY_TICKS, t.tick = i;
                for (int f = OLD_FISH; k == GOT_AWAY && f < GOT_AWAY; f++) // It waits for everybody else
                    t.p.shoal[(f - OLD_FISH) / 4] |= (unsigned)fishes[f].low << (f - OLD_FISH) % 4 * 7;
                t.p.longest = 18, t.p.marchBest[0] = 12, t.p.marchBest[1] = 40;
                castAt(&t, fishes[k].water < 0 ? RIVER : fishes[k].water);
                if (t.rod.kind != k)
                    continue;
                assert(plump(&t.p, k) == good && t.rod.size >= fishes[k].low && t.rod.size <= fishes[k].high && t.rod.delay > 20);
                size[good] += t.rod.size, wait[good] += t.rod.delay, met++;
            }
        assert(size[1] > size[0] && wait[1] < wait[0]);
        // And Fathom's noticed
        t.page = PLAY;
        t.p = ready(all | YEAR_WEDGED | (unsigned)fishSeason(k) << YEAR_NOW);
        t.p.tackle = MET_FATHOM;
        if (k >= OLD_FISH && k < GOT_AWAY) {
            t.p.shoal[(k - OLD_FISH) / 4] = (unsigned)fishes[k].high << (k - OLD_FISH) % 4 * 7;
            bool told = false;
            for (int n = 0; n < 12; n++) {
                t.p.sunrises = n / 2; // Somebody else, another day
                const char *line = tackleVisit(&t, FATHOM);
                assert(strlen(line) <= 157);
                told |= strstr(line, fishes[k].name) && strstr(line, seasonNames[fishSeason(k)]);
            }
            assert(told);
        }
    }
    for (int k = 0; k < SEASONS; k++)
        assert(each[k] >= 4);
    // Everything has a favorite, and comes up a night sooner in it.
    for (int c = 1; c <= CROPS; c++) {
        int need[2] = {0, 0};
        for (int good = 0; good < 2; good++) {
            Save q = ready(all | YEAR_WEDGED | (unsigned)(good ? cropSeason(c) : (cropSeason(c) + 1) % SEASONS) << YEAR_NOW);
            assert(inSeason(&q, c) == good);
            q.company = 0, q.patch = c;
            for (; !bedReady(&q, 0); need[good]++) {
                assert(need[good] < 9);
                if (c != SHY_CARROT)
                    q.patch |= WET;
                clubMorning(&q);
            }
            assert(bedNights(bedAt(q.patch, 0)) == crops[c].nights && validYear(&q));
        }
        assert(need[1] <= need[0] && (need[0] < 2 || need[1] < need[0]));
    }
    printf("PASS four seasons, eight things to do in them, and a hen who's never wrong\n");
}

// The wheel, all three, and right round the year.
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
static void onTo(int site) {
    toBell(farStopOf(sites[site].area));
    strollTo(site);
}
static void tryIt(int site, const char *frame) {
    onTo(site);
    press(A);
    assert(g.page == TALK);
    pauseSteps(34);
    mark(frame);
    pauseSteps(SIGHT_SHOW);
    press(B);
}
void yearWalk(void) {
    static const char *const shot[YEAR_SIGHTS] = {"dandelion", "smallFish", "whump", "conkers", "robin", "slide", "ducklings", "blossom"};
    onTo(YEAR_WHEEL);
    look(-37, -25, -.12f);
    mark("stuckWheel");
    press(A);
    assert(g.page == TALK && g.p.year == WHEEL_SEEN);
    press(B);
    onTo(FIRST_LEAF);
    look(sites[FIRST_LEAF].x, sites[FIRST_LEAF].z + 1, .05f);
    mark("lastLeaf");
    for (int i = 0; i < LEAF_HOPS; i++) {
        onTo(FIRST_LEAF + i);
        press(A);
        assert(g.page == TALK);
        pauseSteps(25);
        if (i == 1)
            mark("afterIt");
        press(B);
    }
    assert(yearFound(&g.p, FIND_LEAF));
    onTo(FIRST_BUD);
    press(A);
    pauseSteps(20);
    mark("sleepyBud");
    press(B);
    onTo(BUD_WATER);
    press(A);
    press(B);
    onTo(FIRST_BUD);
    press(A);
    assert(yearFound(&g.p, FIND_BUD));
    pauseSteps(20);
    mark("firstBud");
    press(B);
    onTo(FIRST_FLAKE);
    press(A);
    press(B);
    pauseSteps(FLAKE_WAIT / 2);
    mark("veryStill");
    pauseSteps(FLAKE_WAIT);
    assert(yearFound(&g.p, FIND_FLAKE));
    onTo(YEAR_WHEEL);
    for (int i = 0; i < YEAR_FINDS + 1; i++) {
        press(A);
        assert(g.page == TALK);
        pauseSteps(i < YEAR_FINDS ? 20 : 130);
        if (i == YEAR_FINDS - 1)
            mark("allThree");
        else if (i == YEAR_FINDS)
            mark("autumnComes");
        press(B);
        pauseSteps(6);
    }
    assert(yearTurns(&g.p) && seasonOf(&g.p) == AUTUMN);
    for (int s = 0; s < SEASONS; s++) {
        for (int k = 0; k < 2; k++) {
            int site = yearSite(&g.p);
            assert(site >= YEAR_SPOT && site <= YEAR_LAST);
            tryIt(site, shot[site - YEAR_SPOT]);
        }
        if (s == SEASONS - 1)
            break;
        onTo(YEAR_WHEEL);
        press(A);
        pauseSteps(130);
        mark(s == 0 ? "winterComes" : s == 1 ? "springComes" : "summerComes");
        press(B);
    }
    onTo(IZZY_BARR);
    for (int n = 0; n < 6 && !(g.p.year & YEAR_BOOK); n++) {
        press(A);
        if (g.p.year & YEAR_BOOK)
            break;
        for (int k = 0; k < 6 && g.page != PLAY; k++)
            press(B);
    }
    assert(g.p.year & YEAR_BOOK && valid(&g.p));
    pauseSteps(30);
    mark("wholeYear");
    for (int k = 0; k < 6 && g.page != PLAY; k++)
        press(B);
    printf("PASS right round the year\n");
}
