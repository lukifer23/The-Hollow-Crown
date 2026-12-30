#include "conversations.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// Seven doors in two other towns. Two walks from the very first morning, one
// to the sea and one to the big tree, and then the rules from the outside.
static void hear(int site, const char *word, const char *frame) {
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s, nearest is %d at %.1f %.1f\n", sites[site].name, nearest(&g), g.p.x, g.p.z);
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || !strstr(g.msg, word))
        fprintf(stderr, "%s says: %s\n", sites[site].name, g.msg);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word) && valid(&g.p));
    pauseSteps(30);
    if (frame)
        mark(frame);
    sayGoodbye();
}
static void at(float x, float z, int site, const char *word, const char *frame) {
    go(x, z);
    look(sites[site].x, sites[site].z, .1f);
    hear(site, word, frame);
}
void chooseVisit(int side, int call, const char *host, const char *frame) {
    int before = g.p.tracked, id = QUEST_COUNT + side;
    press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != id; ++i)
        press(UP);
    if (g.index.ids[g.index.cursor] != id)
        fprintf(stderr, "No notice for %s in %s at %.2f, %.2f. Bell %d\n", host, places[g.p.area].name,
                g.p.x, g.p.z, completed(&g.p, Q_BELL));
    assert(g.index.ids[g.index.cursor] == id && strstr(noticeAction(&g.p, side), host));
    mark(frame);
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == before && goal(&g)->site == callDoor(call));
}

static void comeIn(int call, const char *outside, const char *inside) {
    const Site *s = sites + CALL_DOOR + call;
    float a = callFacing(call);
    if (call < SALT_CALLS)
        trailTo(s->x + 2.4f * sinf(a), s->z + 2.4f * cosf(a));
    else
        go(s->x + 2.4f * sinf(a), s->z + 2.4f * cosf(a));
    look(s->x, s->z, -.12f);
    pauseSteps(30);
    mark(outside);
    go(s->x + .5f * sinf(a), s->z + .5f * cosf(a));
    look(s->x - sinf(a), s->z - cosf(a), .06f);
    assert(nearest(&g) == CALL_DOOR + call);
    press(A);
    assert(g.p.area == NET_LOFT + call && (g.p.calls >> call & 1) && valid(&g.p));
    pauseSteps(80);
    mark(inside);
}
static void leaveBy(int call) {
    go(0, -2.9f);
    look(0, -4.2f, .1f);
    assert(nearest(&g) == CALL_OUT + call);
    press(A);
    const Site *s = sites + CALL_DOOR + call;
    assert(g.p.area == callTown(call) && dist(g.p.x - s->x, g.p.z - s->z) < 2);
}
static void counter(float x, float z, int site, const char *frame) {
    go(x, z);
    look(sites[site].x, sites[site].z + 1, .1f);
    assert(nearest(&g) == site);
    press(A);
    assert(g.page == SWEET_COUNTER);
    pauseSteps(10);
    mark(frame);
}
void saltDoorsWalk(void) {
    init(&g);
    press(A);
    press(A);
    walkToPass();
    resumeTrip();
    followLane("lamp_steps", 6, 9);
    int gold = g.p.gold;
    // Choose Brim first, then get distracted on the way to lunch.
    const Site *brim = &sites[CALL_DOOR + SECOND_BOWL];
    trailTo(brim->x - 2.5f, brim->z);
    assert(!g.p.calls);
    chooseVisit(SIDE_CALLS, SECOND_BOWL, "Brim", "findBrim");
    assert(spotPin(&g) == BRIM);
    // Pull whichever's on top
    comeIn(TANGLE, "tangleDoor", "tangle");
    at(2.4f, .1f, NETTLE, "Three ropes", "nettle");
    at(-1.7f, 1.2f, NET_ROPE, "green one is lying", NULL);
    at(0, 1.2f, NET_ROPE + 1, "red one is sitting", NULL);
    at(1.7f, 1.2f, NET_ROPE + 2, "Swoosh", "greenRope");
    at(-1.7f, 1.2f, NET_ROPE, "The claw waves", NULL);
    at(0, 1.2f, NET_ROPE + 1, "cup of tea", "crabInAKnot");
    assert((g.p.calls & KNOT_DONE) && g.p.gold == gold + 20);
    at(-2.9f, .8f, CALL_AGAIN + TANGLE, "Over, under", NULL);
    leaveBy(TANGLE);
    assert(spotPin(&g) == BRIM && goal(&g)->site == CALL_DOOR + SECOND_BOWL);
    mark("backForLunch");
    // Nobody ever stops at one
    comeIn(SECOND_BOWL, "bowlDoor", "secondBowl");
    assert(goal(&g)->site == BRIM);
    counter(0, 0, BRIM, "chowder");
    press(A);
    assert(g.p.gold == gold + 18);
    press(B);
    go(2, -.6f);
    at(2.8f, .2f, CALL_AGAIN + SECOND_BOWL, "You taste", NULL);
    go(1.6f, -.8f);
    leaveBy(SECOND_BOWL);
    trailTo(sites[CALL_DOOR + RIGHT_SHELL].x - 6, sites[CALL_DOOR + RIGHT_SHELL].z + 2);
    comeIn(RIGHT_SHELL, "shellDoor", "rightShell");
    at(0, .1f, WINKLE, "house with a LID", "winkle");
    at(-3, -.2f, CRAB_HOUSE + 1, "scuttling", NULL);
    at(-3, -1.8f, CRAB_HOUSE, "Clink", "gerald");
    at(-3, .2f, CRAB_HOUSE + 1, "like a queen", "duchess");
    at(-3, 2.2f, CRAB_HOUSE + 2, "thumb", "bibAndBob");
    assert(g.p.calls & CRABS_DONE);
    go(-2.6f, -.6f);
    at(2.8f, -2.4f, CALL_AGAIN + RIGHT_SHELL, "", NULL);
    leaveBy(RIGHT_SHELL);
    // Four o'clock. In here.
    comeIn(DRY_ROOM, "dryDoor", "dryRoom");
    at(-2.6f, .3f, EBB, "The tide comes in at four", "ebb");
    at(0, 1.9f, TIDE_LIFT + 2, "without a cushion", NULL);
    at(2.6f, .9f, TIDE_LIFT + 1, "slides off", NULL);
    go(.6f, 1);
    go(.8f, -2.2f);
    at(1.5f, -2.6f, TIDE_LIFT, "Up goes the chair", NULL);
    go(.6f, -2.2f);
    go(.6f, 1);
    at(2.6f, .9f, TIDE_LIFT + 1, "pretending", "cushionUp");
    go(.6f, 1);
    at(0, 1.9f, TIDE_LIFT + 2, "it can't reach", "dryCat");
    assert((g.p.calls & TIDE_DONE) && g.p.gold == gold + 58);
    go(.4f, 0);
    leaveBy(DRY_ROOM);
    assert(callsSeen(&g.p) == SALT_CALLS && !callsAllDone(&g.p));
}
void treeDoorsWalk(void) {
    knockEntry();
    go(0, 12);
    int gold = g.p.gold;
    comeIn(UPSIDE_BAKERY, "bakeryDoor", "upsideBakery");
    counter(0, 0, MADDER, "buns");
    int before = g.p.gold;
    press(A);
    assert(before < 2 || g.p.gold == before - 2);
    press(B);
    at(-2.9f, 1.2f, CALL_AGAIN + UPSIDE_BAKERY, "", "dough");
    go(0, -1);
    leaveBy(UPSIDE_BAKERY);
    go(0, 11.5f);
    // Everybody home
    comeIn(ECHO_OFFICE, "echoDoor", "echoOffice");
    at(0, -.3f, HARK, "where echoes come", "hark");
    static const char *const jars[ECHOES] = {"Moo", "PLOP", "YODEL"}, *const home[ECHOES] = {"a cow looks up", "a hat comes OUT", "It can stay"};
    go(-2.8f, .4f);
    go(-2.4f, 2.6f);
    look(-2.2f, 4, .1f);
    hear(ECHO_HOLE, "listen to it first", NULL);
    for (int k = 0; k < ECHOES; k++) {
        go(-2.8f, 2);
        at(-3.2f, -1.8f + 1.8f * k, ECHO_JAR + k, jars[k], k ? NULL : "firstJar");
        go(-2.8f, 2);
        go(-2.2f, 2.6f);
        if (k == 1) {
            look(-2.2f, 4, .1f);
            hear(ECHO_HOLE, "gone home already", NULL);
        }
        if (k == 0)
            at(0, 2.6f, ECHO_HOLE + 1, "no-o-o-o", NULL);
        at(-2.2f + 2.2f * k, 2.6f, ECHO_HOLE + k, home[k], k == 2 ? "echoesHome" : NULL);
        go(-2.2f, 2.6f);
    }
    assert((g.p.calls & ECHOES_DONE) && g.p.gold == before - (before > 1 ? 2 : 0) + 20);
    go(-2.6f, 0);
    leaveBy(ECHO_OFFICE);
    go(0, 12);
    go(-2, 9);
    // Red, gold, green, gold, blue. With one wrong note first.
    comeIn(TWILLS_ROPES, "ropeDoor", "twillsRopes");
    at(-2.6f, -.6f, TWILL, "Red, gold, green, gold, blue", "twill");
    static const int tries[] = {0, 1, 1, 0, 1, 2, 1, 3};
    for (int i = 0; i < COUNT(tries); i++) {
        go(-2.1f + 1.4f * tries[i], 2.6f);
        look(g.p.x, 4, .02f);
        assert(nearest(&g) == SMALL_BELL + tries[i] && !(g.p.calls & TUNE_DONE));
        press(A);
        if (i == 2)
            assert(!g.call.step); // From the beginning, then
        if (i == 5)
            mark("smallBells");
        pauseSteps(24);
    }
    assert(g.page == TALK && strstr(g.msg, "spoons") && (g.p.calls & TUNE_DONE));
    mark("supper");
    sayGoodbye();
    go(1.5f, .5f);
    leaveBy(TWILLS_ROPES);
    assert(callsSeen(&g.p) == CALLS - SALT_CALLS && g.p.gold == gold + 40 - (gold > 1 ? 2 : 0) && valid(&g.p));
}

static Save within(int call, unsigned bits) {
    return (Save){.hp = 100, .area = NET_LOFT + call, .z = -1.6f, .gold = 2000, .flags = PRINTS | BOSS | HATCH, .puzzle = 3, .xp = 900, .knock = ENTERED_BOUGH,
                  .calls = bits | 1u << call};
}
static void refuse(unsigned bits, int area, int bowl, int bakery) {
    Save p = within(0, bits);
    p.calls = bits;
    p.area = area;
    p.bowlTill = bowl;
    p.bakeryTill = bakery;
    if (validCalls(&p))
        fprintf(stderr, "%x in %d should not be possible\n", bits, area);
    assert(!validCalls(&p));
}
static void fourOClock(void) {
    const Save visit = within(DRY_ROOM, 0);
    Save back;
    resume(&g, visit);
    assert(!drySteps(&g));
    callsVisit(&g, TIDE_LIFT + 2);
    assert(!drySteps(&g) && !strcmp(liveSite(&g, TIDE_LIFT + 2).name, "Ask the cat"));
    callsVisit(&g, TIDE_LIFT);
    assert(drySteps(&g) == 1 && !strcmp(liveSite(&g, TIDE_LIFT).name, "Check the chair"));
    assert(!strcmp(liveSite(&g, TIDE_LIFT + 1).name, "Lift the cushion"));
    // An unfinished stack belongs to this visit, just like the rope puzzle.
    assert(writeSave(1, &g.p) && load(1, &back) == SLOT_READY);
    resume(&g, back);
    assert(!drySteps(&g) && !strcmp(liveSite(&g, TIDE_LIFT).name, "Lift the chair"));
    const char *const checks[LIFTS] = {"Check the chair", "Check the cushion", "Watch the cat"};
    for (int i = 0; i < LIFTS; i++) {
        callsVisit(&g, TIDE_LIFT + i);
        assert(drySteps(&g) == i + 1 && !strcmp(liveSite(&g, TIDE_LIFT + i).name, checks[i]));
    }
    assert(g.p.gold == visit.gold + 20 && g.p.xp == visit.xp + 25 && (g.p.calls & TIDE_DONE));
    assert(valid(&g.p) && writeSave(1, &g.p) && load(1, &back) == SLOT_READY);
    resume(&g, back);
    assert(!g.call.step && drySteps(&g) == LIFTS);
    for (int i = 0; i < LIFTS; i++) {
        assert(!strcmp(liveSite(&g, TIDE_LIFT + i).name, checks[i]));
        callsVisit(&g, TIDE_LIFT + i);
    }
    assert(g.p.gold == back.gold && g.p.xp == back.xp && !g.save);
}
// A one-time thank-you can finish even with no coin room. Don't
// contradict the receipt, or pay a second time after spending.
static void giftsAtTheDoor(void) {
    static const struct {
        unsigned done;
        int steps[7];
    } visit[] = {
        {KNOT_DONE, {NET_ROPE + 2, NET_ROPE, NET_ROPE + 1}},
        {CRABS_DONE, {CRAB_HOUSE, CRAB_HOUSE + 1, CRAB_HOUSE + 2}},
        {TIDE_DONE, {TIDE_LIFT, TIDE_LIFT + 1, TIDE_LIFT + 2}},
        {ECHOES_DONE, {ECHO_JAR, ECHO_HOLE, ECHO_JAR + 1, ECHO_HOLE + 1, ECHO_JAR + 2, ECHO_HOLE + 2}},
        {TUNE_DONE, {SMALL_BELL, SMALL_BELL + 1, SMALL_BELL + 2, SMALL_BELL + 1, SMALL_BELL + 3}},
    };
    static const int capacity[] = {0, 1, 19, 20, 21};
    for (size_t i = 0; i < sizeof visit / sizeof *visit; ++i)
        for (size_t j = 0; j < sizeof capacity / sizeof *capacity; ++j) {
            int room = capacity[j], site = visit[i].steps[0];
            Save p = within(callOf(sites[site].area), (1u << CALLS) - 1);
            p.gold = MAX_COINS - room;
            resume(&g, p);
            const char *line = NULL;
            for (int k = 0; visit[i].steps[k]; ++k) {
                site = visit[i].steps[k];
                line = callsVisit(&g, site);
            }
            assert((g.p.calls & visit[i].done) && valid(&g.p) && g.p.xp == p.xp + 25);
            assert(g.p.gold == p.gold + (room < 20 ? room : 20) && g.receipt.purseFull == (room < 20));
            assert(line && strlen(line) <= 157 && !!strstr(line, "20 coins") == (room >= 20));
            Save back = g.p;
            back.gold -= 20;
            resume(&g, back);
            callsVisit(&g, site);
            assert(g.p.gold == back.gold && g.p.xp == back.xp && valid(&g.p));
        }
}
void callersChecks(void) {
    giftsAtTheDoor();
    fourOClock();
    enum { ALL = (1 << CALLS) - 1, PUZZLES = KNOT_DONE | CRABS_DONE | TIDE_DONE | ECHOES_DONE | TUNE_DONE };
    // Every sentence fits its box, before and after, whichever order anybody tries things in.
    int said = 0;
    for (int done = 0; done < 2; done++)
        for (int first = CALL_AGAIN; first <= SMALL_BELL_LAST; first++)
            for (int then = CALL_AGAIN; then <= SMALL_BELL_LAST; then++) {
                if (sites[first].area != sites[then].area)
                    continue;
                resume(&g, within(callOf(sites[first].area), ALL | (done ? PUZZLES : 0)));
                assert(valid(&g.p));
                for (int k = 0; k < 6; k++) {
                    int site = k % 2 ? then : first;
                    const char *line = callsVisit(&g, site);
                    if (line && (!*line || strlen(line) > 157))
                        fprintf(stderr, "%s: %zu\n", sites[site].name, strlen(line));
                    assert(!line || (*line && strlen(line) <= 157));
                    assert(valid(&g.p) && g.p.area == sites[site].area && strlen(g.msg) < sizeof g.msg);
                    said += line != NULL;
                    g.page = PLAY;
                }
                assert(!done || g.p.gold == 2000); // Paid once
            }
    // In and out of every one, and always out onto open ground, facing the right way.
    for (int i = 0; i < CALLS; i++) {
        Save p = within(i, ALL);
        resume(&g, p);
        callsVisit(&g, CALL_OUT + i);
        assert(g.p.area == callTown(i) && !occupied(&g, g.p.area, g.p.x, g.p.z, .32f) && valid(&g.p));
        for (float d = 0; d < 2; d += .1f)
            assert(!occupied(&g, g.p.area, g.p.x + d * sinf(g.p.yaw), g.p.z + d * cosf(g.p.yaw), .32f));
        callsVisit(&g, CALL_DOOR + i);
        assert(g.p.area == NET_LOFT + i && !occupied(&g, g.p.area, g.p.x, g.p.z, .32f));
        // Home by the needle from any of them
        int at = g.p.area, steps = 0;
        while (at != callTown(i)) {
            const Task *t = areaWay(at, FIELD);
            assert(t && sites[t->site].area == at && ++steps < 3);
            at = callTown(i);
        }
        const Task *in = areaWay(callTown(i), NET_LOFT + i);
        assert(in && in->site == CALL_DOOR + i && farStopOf(NET_LOFT + i) == (i < SALT_CALLS ? MAP_VALE : MAP_BELLBOUGH));
        for (int j = 0; j < i; j++) // And between any two
            assert(areaWay(NET_LOFT + i, NET_LOFT + j)->site == CALL_OUT + i && areaWay(callTown(j), NET_LOFT + j)->site == CALL_DOOR + j);
    }
    // Things that can't have happened
    refuse(CALLS_BITS + 1u, FIELD, 0, 0);
    for (int i = 0; i < CALLS; i++)
        refuse(ALL & ~(1u << i), NET_LOFT + i, 0, 0);
    refuse(KNOT_DONE, FIELD, 0, 0);
    refuse(CRABS_DONE, FIELD, 0, 0);
    refuse(TIDE_DONE, FIELD, 0, 0);
    refuse(ECHOES_DONE, FIELD, 0, 0);
    refuse(TUNE_DONE, FIELD, 0, 0);
    refuse(BOWL_SHARE, FIELD, 0, 0);
    refuse(BAKERY_SHARE, FIELD, 0, 0);
    refuse(ALL, FIELD, 5, 0);
    refuse(ALL, FIELD, 0, 5);
    refuse(ALL | BOWL_SHARE, FIELD, -1, 0);
    refuse(ALL | BOWL_SHARE, FIELD, 169 * DAY_TICKS, 0);
    refuse(ALL | BAKERY_SHARE, FIELD, 0, 177 * DAY_TICKS);
    // Both shops: ask, buy, fill, stop, and pay once.
    int paid = 0;
    for (int shop = BOWL_TRADE; shop <= BAKERY_TRADE; shop++) {
        const Counter *c = counters + shop;
        for (int i = 0; i < SWEETS; i++)
            assert(strlen(c->goods[i].words) < 110 && strlen(c->goods[i].eaten) < 110 && c->goods[i].price > 0);
        resume(&g, within(shop == BOWL_TRADE ? SECOND_BOWL : UPSIDE_BAKERY, ALL));
        callsVisit(&g, shop == BOWL_TRADE ? BRIM : MADDER);
        assert(g.page == SWEET_COUNTER && g.household.trade == shop);
        g.p.hp = 40;
        press(A);
        assert(g.p.hp > 40 && g.p.gold == 2000 - c->goods[0].price && g.p.homes == 0);
        g.p.gold = 2000;
        g.row = SWEETS;
        int spent = 0;
        for (int n = 0; n < SHOP_PARTS; n++) {
            press(A);
            assert(tradeShare(&g.p, shop) == n);
            press(A);
            spent += c->parts[n].price;
            assert(tradeShare(&g.p, shop) == n + 1 && g.p.gold == 2000 - spent && tradeRate(&g.p, shop) == c->parts[n].rate && valid(&g.p));
        }
        press(A);
        press(A);
        assert(g.p.gold == 2000 - spent && !shopShare(&g.p) && !tradeShare(&g.p, BOWL_TRADE + BAKERY_TRADE - shop)); // One shop at a time
        paid += spent;
        int *till = tradeTill(&g.p, shop);
        for (int i = 0; i < DAY_TICKS; i++)
            mindShop(&g);
        assert(*till == c->parts[SHOP_PARTS - 1].rate * DAY_TICKS);
        for (int i = 0; i < 9 * DAY_TICKS; i++)
            mindShop(&g);
        assert(*till == tradeLimit(shop) && !g.p.sweetTill && valid(&g.p));
        int owed = *till / DAY_TICKS, gold = g.p.gold;
        g.row = SWEETS + 1;
        press(A);
        assert(g.p.gold == gold + owed && !*till);
        press(A);
        assert(g.p.gold == gold + owed);
        press(B);
    }
    // It all comes back from the card, and an older card has none of it.
    Save p = within(ROPE_ROOM - NET_LOFT, CALLS_BITS), back;
    p.bowlTill = 1234567;
    p.bakeryTill = 7654;
    assert(valid(&p) && writeSave(0, &p) && load(0, &back) > 0);
    assert(back.calls == p.calls && back.bowlTill == p.bowlTill && back.bakeryTill == p.bakeryTill && back.area == ROPE_ROOM && back.xp == p.xp);
    // The board names the next door, waits for the big tree, and stops when they're all done.
    p = (Save){.hp = 100, .z = -27, .calls = 1};
    static const unsigned finish[CALLS] = {KNOT_DONE, 0, CRABS_DONE, TIDE_DONE, 0, ECHOES_DONE, TUNE_DONE};
    for (int i = 0; i < CALLS; i++) {
        if (i == SALT_CALLS) {
            assert(!sideOpen(&p, SIDE_CALLS) && !sideDone(&p, SIDE_CALLS)); // Nobody's been to Bellbough
            p.knock = ENTERED_BOUGH;
        }
        if (i || finish[i])
            assert(sideOpen(&p, SIDE_CALLS) && nextCall(&p) == i && sideArea(&p, SIDE_CALLS) == callArea(i) && areaWay(callTown(i), callArea(i))->site == CALL_DOOR + i);
        visitNotice(p, SIDE_CALLS, i);
        p.calls |= 1u << i | finish[i];
    }
    assert(sideDone(&p, SIDE_CALLS) && !sideOpen(&p, SIDE_CALLS));
    printf("PASS %d things to hear behind seven doors, %d coins for a chowder house and a bakery, and every door leads back out\n", said, paid);
}
