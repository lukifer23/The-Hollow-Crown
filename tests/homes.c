#include "conversations.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// Six doors in Brindlewick, opened on the very first morning by somebody with
// no coins at all. Then the rules, from the outside.
static void standBy(int site) {
    const Site *s = sites + site;
    if (g.p.area == FIELD)
        trailTo(s->x, s->z - .4f);
    look(s->x, s->z + (g.p.area == FIELD ? 1.6f : 0), .06f);
}
static void hear(int site, const char *word, const char *frame) {
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s, nearest is %d at %.1f %.1f\n", sites[site].name, nearest(&g), g.p.x, g.p.z);
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || !strstr(g.msg, word))
        fprintf(stderr, "%s says: %s\n", sites[site].name, g.msg);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word) && valid(&g.p));
    // Fit the three added labels inside the original wait. mark can
    // advance one step to reach an even replay frame.
    bool added = site == KITTEN + LOST_HOUSE || site == KITTEN + TALLA_HOUSE || site == KITTEN + CLOCK_HOUSE;
    int tail = added && (routeTicks() & 1);
    pauseSteps(30 - tail);
    if (frame)
        mark(frame);
    pauseSteps(tail);
    sayGoodbye();
}
static void at(float x, float z, int site, const char *word, const char *frame) {
    go(x, z);
    look(sites[site].x, sites[site].z, .1f);
    hear(site, word, frame);
}
static void enterHouse(int house, const char *frame) {
    standBy(HOUSE_DOOR + house);
    assert(nearest(&g) == HOUSE_DOOR + house);
    press(A);
    assert(g.p.area == SWEET_SHOP + house && (g.p.homes >> house & 1) && valid(&g.p));
    pauseSteps(80);
    mark(frame);
}
void leaveHouse(int house) {
    go(0, -2.9f);
    look(0, -4.2f, .1f);
    assert(nearest(&g) == HOUSE_OUT + house);
    press(A);
    assert(g.p.area == FIELD && dist(g.p.x - sites[HOUSE_DOOR + house].x, g.p.z - sites[HOUSE_DOOR + house].z) < 2);
}
void homesWalk(void) {
    init(&g);
    press(A);
    press(A);
    assert(g.p.area == FIELD && !g.p.gold && !g.p.homes);
    // The humbugs first. Nothing to spend yet.
    enterHouse(SWEET_HOUSE, "sugarMouse");
    at(-3.6f, .8f, KITTEN, "humbug jar", "humbugKitten");
    assert(kittensFound(&g.p) == 1);
    go(0, -.3f);
    look(0, 1, .1f);
    assert(nearest(&g) == DILLY);
    press(A);
    assert(g.page == SWEET_COUNTER);
    pauseSteps(10);
    mark("sweetCounter");
    press(A);
    assert(!g.p.gold && g.notice); // Not even a humbug
    press(B);
    leaveHouse(SWEET_HOUSE);
    // One thing at a time, from Lost Property to three pockets.
    enterHouse(LOST_HOUSE, "lostProperty");
    go(4.3f, -1.8f);
    go(4.3f, 2);
    at(1.5f, 2, MABEL, "I'm Mabel", "lostAndFound");
    go(4.3f, 2);
    go(4.3f, -1.8f);
    at(4.8f, -2.6f, KITTEN + LOST_HOUSE, "FOUND TUESDAY", "hatboxKitten");
    at(0, -2, LOST_THING + 1, "HALT", "tinWhistle");
    assert(carrying(&g.p) == 1);
    at(2.4f, -2, LOST_THING + 2, "One thing at a time", NULL);
    go(4.3f, -1.8f);
    go(4.3f, 2);
    at(1.5f, 2, MABEL, "road telling people to halt", "stillLooking");
    go(4.3f, 2);
    go(4.3f, -1.8f);
    assert(carrying(&g.p) == 1 && !g.p.gold);
    leaveHouse(LOST_HOUSE);
    catchUp(GUARD);
    hear(GUARD, "My whistle", "whistleBack");
    assert(carrying(&g.p) < 0 && g.p.gold == 12);
    trailTo(-1.2f, 20); // Round Len, who is standing in the way
    trailTo(-1.2f, 12);
    // Three shadows
    enterHouse(TOR_HOUSE, "torsRoom");
    at(-3, -2.6f, KITTEN + TOR_HOUSE, "isn't a shadow", "shadowKitten");
    at(.4f, .3f, TOR_SITE, "OUTSIDE", "torHimself");
    at(3.6f, -.2f, PAPER_SHADE + 1, "No!", NULL);
    at(3.6f, 1.8f, PAPER_SHADE, "HONK", "gooseShadow");
    at(3.6f, -.2f, PAPER_SHADE + 1, "hops", "hareShadow");
    at(3.6f, -2.2f, PAPER_SHADE + 2, "just like that", "stagShadow");
    assert(g.p.homes & SHADES_DONE);
    leaveHouse(TOR_HOUSE);
    // Breakfast, the wrong way round and then the right way
    enterHouse(TALLA_HOUSE, "tallasKitchen");
    at(3.4f, -2, KITTEN + TALLA_HOUSE, "bread bin", "breadKitten");
    at(2, 1.7f, EGG_LEVER + 1, "ceiling", NULL);
    at(0, 1.7f, EGG_LEVER, "So far, so good", NULL);
    at(2, 1.7f, EGG_LEVER + 1, "Boing", "toastJumps");
    at(-2, 1.7f, EGG_LEVER + 2, "Perfect", "breakfastWorks");
    assert((g.p.homes & (TOAST_DONE | TOAST_TODAY)) == (TOAST_DONE | TOAST_TODAY) && g.p.gold == 22);
    leaveHouse(TALLA_HOUSE);
    trailTo(11, -3); // And round Talla
    trailTo(-1, -5);
    // Three clocks with three opinions
    enterHouse(CLOCK_HOUSE, "clockHouse");
    at(0, -.6f, COBB, "round one goes back", "askCobb");
    at(-3.6f, -2.6f, KITTEN + CLOCK_HOUSE, "three o'clock", "cuckooKitten");
    static const int turns[CLOCKS] = {2, 3, 3};
    for (int k = 0; k < CLOCKS; k++) {
        go(sites[CLOCK_DIAL + k].x, 2.4f);
        look(sites[CLOCK_DIAL + k].x, sites[CLOCK_DIAL + k].z, .02f);
        for (int i = 0; i < turns[k]; i++) {
            assert(nearest(&g) == CLOCK_DIAL + k && !(g.p.homes & CLOCKS_DONE));
            press(A);
        }
        assert(clockHour(&g, k) == 3);
    }
    assert(g.page == TALK && strstr(g.msg, "All together") && (g.p.homes & CLOCKS_DONE) && g.p.gold == 42);
    pauseSteps(20);
    mark("allTogether");
    sayGoodbye();
    go(0, 2);
    go(0, -1.6f);
    at(0, -.6f, COBB, "same thing", "cobbsChair");
    assert(g.p.gold == 42);
    leaveHouse(CLOCK_HOUSE);
    // Five kittens, and the one that was never lost
    enterHouse(CAT_HOUSE, "sleepyPaw");
    at(0, -.3f, TIBB, "hotel for cats", "tibb");
    at(0, -.3f, TIBB, "TOP", NULL);
    at(4.4f, 1.4f, KITTEN + CAT_HOUSE, "whole time", "wardrobeKitten");
    go(2, -.6f);
    at(0, -.3f, TIBB, "All six", NULL);
    assert((g.p.homes & CATS_HOME) && g.p.gold == 82);
    pauseSteps(20);
    go(-2.6f, -.8f);
    look(-6, 1, .2f);
    mark("allSix");
    at(-3.8f, .4f, CAT_BASKETS, "Humbug", "humbugComesHome");
    assert(houseCat(&g.p) == 0);
    leaveHouse(CAT_HOUSE);
    // And now there's enough for a share, and a humbug
    enterHouse(SWEET_HOUSE, "sugarAgain");
    go(0, -.3f);
    look(0, 1, .1f);
    press(A);
    press(A);
    assert(g.p.gold == 81);
    for (int i = 0; i < SWEETS; i++)
        press(DOWN);
    press(A);
    assert(g.p.gold == 81 && !shopShare(&g.p)); // Asked once
    mark("shareTheShop");
    press(B);
    assert(g.page == SWEET_COUNTER && !shopShare(&g.p));
    press(A);
    press(A);
    assert(g.p.gold == 21 && shopShare(&g.p) == 1 && valid(&g.p));
    press(B);
    leaveHouse(SWEET_HOUSE);
    trailTo(-4, -12); // The jar fills while you're out and about
    pauseSteps(60);
    assert(g.p.sweetTill > 0 && g.p.homes < HOMES_BITS);
}

static const Save finished = {.z = -27, .hp = 100, .area = FIELD, .gold = 2000, .flags = PRINTS | BOSS | HATCH, .puzzle = 3, .xp = 900};
static Save within(int house, unsigned bits) {
    Save p = finished;
    p.area = SWEET_SHOP + house;
    p.x = 0;
    p.z = -1.6f;
    p.homes = bits | 1u << house;
    return p;
}
static void refuse(unsigned bits, int area, int till) {
    Save p = finished;
    p.homes = bits;
    p.area = area;
    p.z = area == FIELD ? -27 : -1.6f;
    p.sweetTill = till;
    if (validHomes(&p))
        fprintf(stderr, "%x in %d should not be possible\n", bits, area);
    assert(!validHomes(&p));
}
void homesChecks(void) {
    enum { ALL = 63 };
    // Every sentence fits its box, in all six rooms and every state of them.
    int said = 0;
    for (int done = 0; done < 2; done++)
        for (int site = HOUSE_DOOR; site <= SPRING_DRAWERS; site++) {
            if (site < KITTEN)
                continue;
            int house = sites[site].area - SWEET_SHOP;
            unsigned bits = done ? (HOMES_BITS & ~(3u * CARRIED | 7u * HOUSE_CAT | 3u * SHOP_SHARE)) | 3u * SHOP_SHARE : ALL;
            if (site == KITTEN + CAT_HOUSE)
                bits = ALL | (ALL_KITTENS & ~((unsigned)FOUND_KITTEN << CAT_HOUSE));
            resume(&g, within(house, bits));
            if (!valid(&g.p))
                fprintf(stderr, "Not valid: %x in %d at %d\n", bits, g.p.area, site);
            assert(valid(&g.p));
            if (!homesOpen(&g.p, site))
                continue;
            const char *line = homesVisit(&g, site);
            assert(!line || (*line && strlen(line) <= 157));
            if (!valid(&g.p))
                fprintf(stderr, "Site %d (%s) left something impossible: homes %x at %.1f %.1f in %d\n", site, sites[site].name, g.p.homes, g.p.x, g.p.z, g.p.area);
            assert(valid(&g.p));
            said += line != NULL;
        }
    // And the other thing to do in each house, every way it can go.
    for (int house = 0; house < HOUSEHOLDS; house++)
        for (int done = 0; done < 2; done++) {
            resume(&g, within(house, done ? HOMES_BITS & ~(3u * CARRIED | 7u * HOUSE_CAT) : ALL));
            g.p.hp = 40;
            for (int i = 0; i < 5; i++) {
                const char *line = homesVisit(&g, HOMELY + house);
                assert(house == CAT_HOUSE ? !line && g.household.feather && g.notice : *line && strlen(line) <= 157);
                assert(valid(&g.p));
            }
            assert(g.p.hp == (house == SWEET_HOUSE || house == TALLA_HOUSE || (house == CLOCK_HOUSE && done) ? 100 : 40));
        }
    for (int i = 0; i < SWEETS; i++)
        assert(strlen(sweets[i].words) < 110 && strlen(sweets[i].eaten) < 110 && sweets[i].price > 0);
    // Things that can't have happened
    refuse(1u << 28, FIELD, 0);
    for (int i = 0; i < HOUSEHOLDS; i++) {
        refuse(ALL & ~(1u << i), SWEET_SHOP + i, 0);
        if (i != CAT_HOUSE)
            refuse((ALL & ~(1u << i)) | (unsigned)FOUND_KITTEN << i, FIELD, 0);
    }
    refuse(ALL | (unsigned)FOUND_KITTEN << CAT_HOUSE, FIELD, 0); // It's always the last
    refuse(ALL | ALL_KITTENS | CATS_HOME, FIELD, 0);
    refuse(ALL | ALL_KITTENS | MET_TIBB | HOUSE_CAT, FIELD, 0);
    refuse(ALL | ALL_KITTENS | MET_TIBB | CATS_HOME | 7u * HOUSE_CAT, FIELD, 0);
    refuse(ALL | TOAST_TODAY, FIELD, 0);
    refuse(ALL | CARRIED | RETURNED, FIELD, 0);
    refuse(ALL & ~1u & ~(unsigned)SHOP_SHARE, FIELD, 5);
    refuse(ALL | SHOP_SHARE, FIELD, -1);
    refuse(ALL | SHOP_SHARE, FIELD, 161 * DAY_TICKS);
    // The jar. It fills while you're out, stops when it's full, and pays once.
    int paid = 0;
    Save p = within(SWEET_HOUSE, ALL);
    p.gold = 2000;
    resume(&g, p);
    g.page = SWEET_COUNTER;
    g.row = SWEETS;
    for (int n = 0; n < SHOP_PARTS; n++) {
        int gold = g.p.gold;
        press(A);
        assert(shopShare(&g.p) == n && g.p.gold == gold);
        press(A);
        assert(shopShare(&g.p) == n + 1 && g.p.gold == gold - shopParts[n].price && shopRate(&g.p) == shopParts[n].rate);
        paid += shopParts[n].price;
    }
    press(A);
    press(A);
    assert(g.p.gold == 2000 - paid && shopShare(&g.p) == SHOP_PARTS); // Nothing left to sell you
    g.page = PLAY;
    for (int i = 0; i < DAY_TICKS; i++)
        mindShop(&g);
    assert(g.p.sweetTill == 20 * DAY_TICKS);
    for (int i = 0; i < 9 * DAY_TICKS; i++)
        mindShop(&g);
    assert(g.p.sweetTill == 160 * DAY_TICKS && valid(&g.p));
    g.page = SWEET_COUNTER;
    g.row = SWEETS + 1;
    g.p.gold = 9990;
    press(A);
    assert(g.p.gold == 9999 && g.p.sweetTill == 151 * DAY_TICKS); // The rest waits
    g.p.gold = 100;
    press(A);
    assert(g.p.gold == 251 && !g.p.sweetTill);
    press(A);
    assert(g.p.gold == 251);
    // Each lost thing goes to one person, once, and nobody else wants it.
    static const int whose[LOST_THINGS] = {SHEPHERD, GUARD, TRADER};
    for (int k = 0; k < LOST_THINGS; k++)
        for (int who = KEEPER; who <= STRANGER; who++) {
            Save q = finished;
            q.homes = ALL | (unsigned)(k + 1) * CARRIED;
            resume(&g, q);
            const char *line = handOver(&g, who);
            assert(!line == (who != whose[k]) && valid(&g.p));
            if (line)
                assert(strlen(line) <= 157 && g.p.gold == q.gold + 12 && carrying(&g.p) < 0 && !handOver(&g, who));
        }
    // Any kitten can come home, and they can take turns.
    resume(&g, within(CAT_HOUSE, ALL | ALL_KITTENS | MET_TIBB | CATS_HOME));
    for (int i = 0; i < 2 * KITTENS; i++) {
        const char *line = homesVisit(&g, CAT_BASKETS);
        assert(houseCat(&g.p) == i % KITTENS && valid(&g.p) && strlen(line) <= 157 && strstr(line, kittenNames[i % KITTENS]));
    }
    // The clocks can always be brought round, from wherever they've got to.
    for (int k = 0; k < CLOCKS; k++) {
        resume(&g, within(CLOCK_HOUSE, ALL));
        bool seen = false;
        for (int i = 0; i < 24; i++) {
            homesVisit(&g, CLOCK_DIAL + k);
            seen |= clockHour(&g, k) == 3;
        }
        assert(seen && !(g.p.homes & CLOCKS_DONE));
    }
    // It all comes back from the card, along with everything else that's new.
    p = finished;
    p.homes = HOMES_BITS & ~(3u * CARRIED | 7u * HOUSE_CAT);
    p.homes |= 5u * HOUSE_CAT;
    p.sweetTill = 12345;
    p.finery = 1;
    p.dressed = 1;
    p.followArea = WINDMERE + 1;
    Save back;
    assert(valid(&p) && writeSave(0, &p) && load(0, &back) > 0);
    assert(back.homes == p.homes && back.sweetTill == p.sweetTill && back.finery == 1 && back.followArea == p.followArea && back.xp == p.xp);
    // The board says where the next house is, and stops when they're all home.
    p = (Save){.hp = 100, .z = -27, .homes = ALL};
    for (int i = 0; i < KITTENS; i++) {
        if (i == CAT_HOUSE)
            continue;
        assert(sideOpen(&p, SIDE_KITTENS) && sideArea(&p, SIDE_KITTENS) == SWEET_SHOP + i);
        p.homes |= (unsigned)FOUND_KITTEN << i;
    }
    assert(sideArea(&p, SIDE_KITTENS) == CAT_HOTEL);
    p.homes |= ALL_KITTENS | MET_TIBB | CATS_HOME;
    assert(sideDone(&p, SIDE_KITTENS) && !sideOpen(&p, SIDE_KITTENS));
    printf("PASS %d things to hear in six houses, %d coins for a shop, three lost things and every kitten home\n", said, paid);
}
