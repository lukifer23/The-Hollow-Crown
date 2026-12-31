#include "conversations.h"
#include "memories.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

static const Save eastern = {.hp = 100, .area = OWLHOLD, .z = -6, .knock = ENTERED_BOUGH, .hold = HOLD_BITS};

// Stand still and look, the way the hint asks. Nothing is chased.
static void study(int kind, const char *seen, const char *lens) {
    Roost h = roadPerch(&g, kind);
    look(h.at.x, h.at.z, .04f);
    assert(watchingRoad(&g) == kind);
    bool first = !(g.p.roadLife[kind] & ACTION_NOTED); // Waiting by a lamp may already have done it.
    for (int i = 0; i < 2 * FLOWER_STUDY && !(g.p.roadLife[kind] & ACTION_NOTED); i++)
        cmd((Cmd){0});
    assert((g.p.roadLife[kind] & ACTION_NOTED) && (!first || g.p.latestNote == LEAF_TOAST + kind + 1));
    if (seen)
        mark(seen);
    for (int i = 0; i < 40; i++)
        cmd((Cmd){.held = L, .hit = i ? 0 : L});
    assert(g.wild.road == kind + 1);
    if (lens)
        markHeld(lens, (Cmd){.held = L});
    cmd((Cmd){0});
}
// Read a page of prints. The first try can be wrong and costs nothing.
static void readPage(int n, bool stumble, const char *ask, const char *told) {
    const TrackPage *page = trackPages + n;
    int xp = g.p.xp;
    unsigned before = g.p.tracks;
    seek(page->site, NULL);
    press(A);
    assert(g.page == TRACK_BOOK && g.track.print == n && !g.track.step);
    pauseSteps(20);
    if (ask)
        mark(ask);
    for (int step = 0; step < ASKED; step++) {
        const TrackQuestion *q = page->question + step;
        assert(g.track.step == step && !g.track.right);
        if (stumble && !step) {
            while (g.track.pick == q->answer)
                press(DOWN);
            press(A);
            assert(!g.track.right && g.track.errors == 1 && g.p.tracks == before && g.p.xp == xp);
            pauseSteps(10);
            mark("lookAgain");
            press(Y);
            assert(g.track.help && g.track.pick == q->answer);
            pauseSteps(10);
            mark("matchStar");
        }
        while (g.track.pick != q->answer)
            press(DOWN);
        press(A);
        assert(g.track.right && g.p.tracks == before);
        pauseSteps(24);
        if (step && told)
            mark(told);
        press(A);
    }
    assert(g.page == PLAY && g.p.tracks == (before | page->fact) && g.p.xp == xp + 6);
    // Look again later and it's still written there, with nothing more to win.
    assert(nearest(&g) == page->site);
    press(A);
    assert(g.page == TALK && g.p.tracks == (before | page->fact) && g.p.xp == xp + 6);
    press(A);
    assert(g.page == PLAY);
}
static void landMarch(int site, int water, const char *wait, const char *caught) {
    const Water *w = waters + water;
    int had = stock(&g.p, w->item), river = g.p.catches, trout = g.p.fish;
    assert(nearest(&g) == site);
    press(A);
    assert(g.page == ANGLING && g.rod.water == water);
    for (int i = 0; i < 2400 && g.rod.mode != BITE; i++) {
        if (i == 66 && wait)
            mark(wait);
        cmd((Cmd){0});
    }
    assert(g.rod.mode == BITE);
    press(A);
    for (int i = 0; i < 700 && g.rod.mode == REEL; i++) {
        float e = g.rod.trout - g.rod.cursor;
        cmd((Cmd){.held = A | (e > .049f ? RIGHT : e < -.049f ? LEFT : 0)});
    }
    assert(g.rod.mode == LANDED && stock(&g.p, w->item) == had + 1 && catchCount(&g.p, water) &&
           catchBest(&g.p, water) >= w->low && catchBest(&g.p, water) <= w->high);
    assert(g.p.catches == river && g.p.fish == trout); // The river keeps its own book.
    pauseSteps(30);
    if (caught)
        mark(caught);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static void hangUp(void) {
    press(B);
    if (g.page == TALK)
        press(B);
    assert(g.page == PLAY);
}
static void through(int site) {
    seek(site, NULL);
    use(site);
}

void roadsideWalk(bool returning) {
    int xp = g.p.xp;
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_TRACKS; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_TRACKS);
    mark("lampNotice");
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == Q_TRACKS && !g.p.tracks);
    for (int hop = 0; hop < 9 && g.p.area != OWLHOLD; hop++)
        through(goal(&g)->site);
    seek(DOTS_LOG, NULL);
    press(A);
    assert(g.page == TALK && g.p.tracks == READ_GAP && strstr(g.msg, "Forty lamps"));
    pauseSteps(30);
    mark("lampLog");
    press(A);
    if (!returning) {
        go(3, -6);
        go(3.2f, 1.6f);
        go(-3.6f, 1.6f);
        study(LANTERN_OWL, "smallOwl", "owlLens");
    }
    resumeTrip();
    through(HOLD_OUT);
    seek(TRACK_POST, NULL);
    mark("prints");
    readPage(0, !returning, "whoStood", "whichWay");
    if (!returning) {
        go(32.6f, 14.6f);
        study(TOAST_MOTH, "toastMoth", "mothLens");
        resumeTrip();
    }
    readPage(1, false, "howMany", "lastNight");
    through(HOLD_DOOR);
    readPage(2, false, "stillWet", "sameToes");
    if (!returning) {
        visitReader(DOT, NULL);
        greetReader(DOT, NULL);
        askReader("small feet", "biggerFoot");
        hangUp();
    }
    resumeTrip();
    through(MARCH_DOOR);
    readPage(3, false, "birdOnTop", "fourOfThem");
    if (!returning) {
        go(-26, 16);
        go(-17, 16);
        go(-13.2f, 15.4f);
        study(CURTSEY_BIRD, "curtsey", "birdLens");
    }
    seek(TRACK_STAIR, NULL);
    readPage(4, false, "wayHome", "closeNow");
    seek(HOLT, NULL);
    mark("slipway");
    press(A);
    assert(g.page == TRACK_BOOK && g.track.gift && (g.p.tracks & FOUND_HOLT));
    pauseSteps(12);
    if (!returning) {
        press(DOWN);
        mark("lowLamp");
    } else
        mark("keepThem");
    press(A);
    assert(g.page == PLAY && (g.p.tracks & BEEN_KIND) && !(g.p.tracks & HUNG_LOW) == returning);
    study(STAIR_OTTER, "holt", "otterLens");
    resumeTrip();
    assert((g.p.tracks & BEEN_KIND) && nearest(&g) == HOLT);
    press(A);
    assert(g.page == TALK);
    press(A);
    if (!returning) {
        static const Point walk[] = {{-8, -9}, {-2, 0}, {-6, 12}, {-6, 24}, {-9, 34}, {-16, 43}, {-17.4f, 50.2f}};
        for (int i = 0; i < COUNT(walk); i++)
            go(walk[i].x, walk[i].z);
        landMarch(QUAY_LINE, QUAY_WATER, "quayFloat", "firstHushfin");
        go(-19.4f, 50.2f);
        study(HUSHFIN, NULL, "fishLens");
        static const Point steps[] = {{-16, 43}, {-9, 34}, {-6, 24}, {-2, 20}, {9, 20}, {25, 20}, {26, 17}, {34, 10}, {36, 0}, {33.6f, -3.6f}, {32.4f, -6}, {32.4f, -9.4f}};
        for (int i = 0; i < COUNT(steps); i++)
            go(steps[i].x, steps[i].z);
        landMarch(STEP_LINE, STEP_WATER, "stepFloat", "firstEel");
        static const Point back[] = {{32.4f, -6}, {33.6f, -3.6f}, {36, 0}, {34, 10}, {26, 17}, {25, 20}, {9, 20}, {-2, 20}, {-6, 18}, {-8.6f, 18.8f}};
        for (int i = 0; i < COUNT(back); i++)
            go(back[i].x, back[i].z);
        look(sites[POLLARD].x, sites[POLLARD].z, .1f);
        press(A);
        for (int i = 0; i < 4 && g.page == TALK; i++)
            press(A);
        assert(g.page == SHOP && g.shop == SOUP_BOAT);
        pauseSteps(10);
        mark("pollardsPot");
        press(X);
        assert(g.shopNeeds);
        mark("redStepFish");
        press(B);
        assert(!g.shopNeeds && !g.p.soup);
        press(A);
        assert(g.p.soup == 1 && !g.p.hushfins && !g.p.eels);
        press(B);
        assert(g.page == PLAY);
        greetReader(POLLARD, NULL);
        askReader("out of these two", "bellSoup");
        hangUp();
    }
    resumeTrip();
    through(MARCH_OUT);
    seek(DOT, NULL);
    int before = g.p.xp;
    press(A);
    assert(g.page == TALK && (g.p.tracks & JUNIOR) && completed(&g.p, Q_TRACKS) && g.p.xp == before + 60);
    pauseSteps(40);
    mark("junior");
    hangUp();
    wearReward(WARDEN_SASH, "sashFront", "sashBack");
    if (g.page != PLAY)
        press(B);
    press(START);
    press(Y);
    press(LEFT);
    assert(g.page == RECAP && storyCard(&g.p, g.row).quest == Q_TRACKS &&
           storyCard(&g.p, g.row).plate == 24);
    mark("ottersCut");
    press(B);
    if (g.page != PLAY)
        press(B);
    resumeTrip();
    assert(valid(&g.p) && g.p.outfit == WARDEN_SASH && g.p.xp == xp + 5 * 6 + 60);
    if (!returning)
        for (int k = 0; k < 5; k++) // The other two live under the March.
            assert((research(&g.p, LEAF_TOAST + k) >= PICTURE));
    puts(returning ? "PASS five prints, four otters and a Junior Nightwarden after every other story"
                   : "PASS five prints, four otters, five new pages, two catches and a pot of soup");
}

// Every history of the trail, each with one next step and a place to stand.
static bool roadRules(unsigned k) {
    unsigned walk = k & ~(unsigned)HUNG_LOW, line = 0;
    static const unsigned order[] = {READ_GAP, READ_POST, READ_BEND, READ_HALL, READ_ROW,
                                     READ_STAIR, FOUND_HOLT, BEEN_KIND, JUNIOR};
    bool ok = walk == 0;
    for (int i = 0; i < COUNT(order); i++)
        ok |= walk == (line |= order[i]);
    return ok && (!(k & HUNG_LOW) || (k & BEEN_KIND));
}
static void trackStates(void) {
    int good = 0;
    for (unsigned k = 0; k <= TRACK_BITS; k++)
        for (int road = 0; road < 3; road++) {
            Save p = eastern;
            p.march = road == 0 ? 0 : road == 1 ? ENTERED_MARCH : ENTERED_MARCH | ROW_SET;
            p.tracks = k;
            bool ok = roadRules(k) && (!(k & READ_ROW) || road) && (!(k & READ_STAIR) || road == 2);
            assert(validTracks(&p) == ok && valid(&p) == ok);
            if (!ok)
                continue;
            good++;
            const Chapter *c = trackChapter(&p);
            assert(strlen(c->story) < 240 && strlen(c->hint) < 170);
            assert(completed(&p, Q_TRACKS) == !!(k & JUNIOR));
            const Task *next = trackTask(&p, Q_TRACKS);
            assert(!next == !!(k & JUNIOR) && (!next || sites[next->site].area == OWLHOLD));
            assert(canWear(&p, WARDEN_SASH) == !!(k & JUNIOR));
            // What the holt says is only for somebody who has been there.
            assert(trackSiteOpen(&p, HOLT) == !!(k & READ_STAIR));
            int open = 0;
            for (int i = 0; i < PRINTS_READ; i++)
                open += trackSiteOpen(&p, trackPages[i].site) && !(k & trackPages[i].fact);
            assert(open == (nextPrint(&p) >= 0) && open <= 1);
            Save disk;
            assert(writeSave(2, &p) && load(2, &disk) == 1 && disk.tracks == k);
            p.hold &= ~OWL_BADGE;
            assert(!k || !valid(&p));
        }
    printf("PASS %d honest histories of the lamp road, one open print and one next step\n", good);
}
static void answers(void) {
    static Game t;
    for (int n = 0; n < PRINTS_READ; n++)
        for (int step = 0; step < ASKED; step++) {
            const TrackQuestion *q = trackPages[n].question + step;
            assert(q->answer >= 0 && q->answer < trackChoices(q) && q->right && q->wrong);
            if (q->kind == ASK_WAY)
                assert(q->answer == trackPages[n].heading);
            if (q->kind == ASK_AGE)
                assert(q->answer == trackPages[n].age);
            if (q->kind == ASK_COUNT)
                assert(q->pick[q->answer] == trackPages[n].walkers);
            for (int pick = 0; pick < trackChoices(q); pick++)
                for (int mode = 0; mode < 2; mode++) {
                    t = (Game){.p = eastern, .page = TRACK_BOOK, .track = {.print = n, .step = step, .pick = pick}};
                    t.opt.mode = mode;
                    trackInput(&t, (Cmd){.hit = A});
                    assert(t.track.right == (pick == q->answer) && !t.p.tracks && !t.p.xp && t.p.hp == 100 && !t.save);
                    if (pick == q->answer)
                        continue;
                    trackInput(&t, (Cmd){.hit = A});
                    assert(t.track.errors == 2 && t.track.help == (mode == 0));
                    trackInput(&t, (Cmd){.hit = Y});
                    trackInput(&t, (Cmd){.hit = A});
                    assert(t.track.right);
                    // Closing the page halfway leaves no trace of it.
                    trackInput(&t, (Cmd){.hit = B});
                    assert(t.page == PLAY && !t.p.tracks && !t.save);
                }
        }
    puts("PASS ten questions, every answer, a hint for each and no penalty");
}
static void animals(void) {
    static Game t;
    static const struct {
        int area;
        unsigned hold, march, tracks;
    } home[ROAD_KINDS] = {{BELLBOUGH, HOLD_BITS, 0, 0},
                          {OWLHOLD, HOLD_BITS, 0, 0},
                          {MARCH, HOLD_BITS, ENTERED_MARCH | ROW_SET, 127},
                          {MARCH, HOLD_BITS, ENTERED_MARCH | ROW_SET, 0},
                          {MARCH, HOLD_BITS, ENTERED_MARCH | ROW_SET, 0},
                          {CHOIR, HOLD_BITS, MARCH_BITS, 0},
                          {CHOIR, HOLD_BITS, MARCH_BITS, 0}};
    for (int k = 0; k < ROAD_KINDS; k++) {
        Save p = eastern;
        p.march = home[k].march;
        if (home[k].area == CHOIR)
            p.choir = THIRD_LOCK * 2 - 1;
        assert(!roadHome(&(Save){.hp = 100}, k));
        p.tracks = home[k].tracks;
        assert(roadHome(&p, k) && !(research(&p, LEAF_TOAST + k) >= PICTURE));
        for (int bits = 0; bits < 8; bits++) {
            unsigned v = roadDistricts[k] | (bits & 1 ? DUSK_NOTED : 0) | (bits & 2 ? RAIN_NOTED : 0) |
                         (bits & 4 ? ACTION_NOTED : 0);
            p.roadLife[k] = (uint16_t)v;
            bool ok = !((bits & 2) && !outside(home[k].area));
            assert(valid(&p) == ok);
            if (!ok)
                continue;
            Save disk;
            assert(writeSave(2, &p) && load(2, &disk) == 1 &&
                   !memcmp(disk.roadLife, p.roadLife, sizeof p.roadLife) && (research(&disk, LEAF_TOAST + k) >= PICTURE));
        }
        p.roadLife[k] = (uint16_t)(roadDistricts[k] ^ 1);
        assert(!valid(&p));
        p.roadLife[k] = roadDistricts[k];
        Save none = {.hp = 100};
        none.roadLife[k] = roadDistricts[k];
        assert(!valid(&none));
        // A busy traveler never finds one by accident.
        resume(&t, p);
        t.page = PLAY;
        t.p.area = home[k].area;
        Roost h = roadPerch(&t, k);
        t.p.x = h.at.x - 3;
        t.p.z = h.at.z;
        t.p.yaw = PI * .5f;
        t.moving = false;
        t.tick = STRIKE_TICKS; // Quiet again after the bell.
        assert(watchingRoad(&t) == k);
        t.p.yaw = -PI * .5f;
        assert(watchingRoad(&t) != k);
        if (k == WICK_SNAIL) { // Round the back of the column there's only column.
            t.p.x = h.at.x;
            t.p.z = h.at.z - 3 * cosf(h.yaw);
            t.p.yaw = h.yaw;
            assert(watchingRoad(&t) < 0);
            t.p.z = h.at.z + 3 * cosf(h.yaw);
            t.p.yaw = h.yaw + PI;
            assert(watchingRoad(&t) == k);
        }
        t.p.yaw = PI * .5f;
        t.moving = true;
        assert(watchingRoad(&t) < 0);
    }
    puts("PASS seven animals at home, seven stamped pages, and none of them startled");
}
// The parcel cupboard can be a traveler's first store. Use the same
// ten stacks before and after buying the cottage, including March goods.
static void sharedShelves(Save full) {
    static Game t;
    full.area = SCHOOLROOM;
    full.x = full.z = 0;
    full.placesRead |= (1 << SHAREHOUSE) | (1 << BARGE);
    full.lark = BOTH_TRACES | EIGHTH_LIGHT;
    for (int j = 0; j < SHUTTERS; j++)
        full.lark |= firstRay(j) << (3 + 3 * j);
    assert(!(full.flags & DEED) && valid(&full));
    for (int row = 0; row < ngoods; row++) {
        int id = goods[row].id;
        Save p = full;
        if (row < VALLEY_GOODS) {
            assert(changeStock(&p, id, 99));
            assert(transferStock(&p, id, false, true) == 99);
            assert(changeStock(&p, id, 99));
        }
        assert(stock(&p, id) == 99 && inPantry(&p, id) == 99 && valid(&p));
        assert(writeSave(2, &p) && load(2, &p) == SLOT_READY);
        init(&t);
        resume(&t, p);
        interact(&t, CLASS_PANTRY);
        assert(t.page == PANTRY && !t.take);
        for (int j = 0; j < row; j++)
            pantryInput(&t, (Cmd){.hit = DOWN});
        t.save = 0;
        pantryInput(&t, (Cmd){.hit = X});
        assert(!t.save && t.notice && t.row == row && stock(&t.p, id) == 99 && inPantry(&t.p, id) == 99);
        assert(changeStock(&t.p, id, -2));
        pantryInput(&t, (Cmd){.hit = RIGHT});
        pantryInput(&t, (Cmd){.hit = X});
        assert(t.save && stock(&t.p, id) == 99 && inPantry(&t.p, id) == 97);
        assert(writeSave(2, &t.p) && load(2, &p) == SLOT_READY && inPantry(&p, id) == 97);
        p.area = HOME;
        p.flags |= PRINTS | HATCH | BOSS | PAID | DEED;
        p.puzzle = 3;
        assert(valid(&p));
        resume(&t, p);
        interact(&t, STORE);
        assert(t.page == PANTRY && !t.take);
        for (int j = 0; j < row; j++)
            pantryInput(&t, (Cmd){.hit = DOWN});
        t.save = 0;
        pantryInput(&t, (Cmd){.hit = A});
        assert(t.save && stock(&t.p, id) == 98 && inPantry(&t.p, id) == 98);
        pantryInput(&t, (Cmd){.hit = X});
        assert(stock(&t.p, id) == 97 && inPantry(&t.p, id) == 99);
        passTime(&t.p, DAY_TICKS * 4);
        assert(writeSave(2, &t.p) && load(2, &p) == SLOT_READY);
        assert(inPantry(&p, id) == 99 && stock(&p, id) == 97);
    }
    t = (Game){.p = full};
    t.p.area = FIELD;
    t.p.x = 5;
    t.p.z = -8;
    t.p.eels = t.p.storedEels = 0;
    t.p.hushfins = 0;
    assert(valid(&t.p) && !stock(&t.p, HUSHFIN_FISH) && inPantry(&t.p, HUSHFIN_FISH));
    assert(recipeSource(&t, HUSHFIN_FISH) == CLASS_PANTRY);
    t.p.soup = 0;
    consume(&t, BELL_SOUP);
    assert(t.notice && strstr(t.msg, "at school"));
    openShop(&t, SOUP_BOAT);
    trading(&t, (Cmd){.hit = X});
    trading(&t, (Cmd){.hit = A});
    assert(t.page == PLAY && spotPin(&t) == CLASS_PANTRY && spotArea(&t) == SCHOOLROOM);
    t.p.lark = BOTH_TRACES;
    assert(recipeSource(&t, HUSHFIN_FISH) == QUAY_LINE);
    puts("PASS ten stacks between school and cottage, four days away, reload and parcel cupboard pin");
}

static void larder(void) {
    static Game t;
    Save p = eastern;
    p.march = ENTERED_MARCH | ROW_SET | ANSWERED_BLUE | MET_POLLARD | MARKET_SET;
    // A stale prompt must never create a catch whose crossing isn't open.
    t = (Game){.p = p, .page = PLAY};
    t.p.area = MARCH;
    t.p.march = ENTERED_MARCH | ROW_SET;
    t.p.x = sites[QUAY_LINE].x;
    t.p.z = sites[QUAY_LINE].z;
    assert(siteStands(&t, QUAY_LINE) && !siteStands(&t, STEP_LINE));
    interact(&t, STEP_LINE);
    assert(t.page == PLAY && t.notice && !t.save && !t.p.marchCatch[1]);
    t.p.march = ENTERED_MARCH;
    t.notice = 0;
    interact(&t, QUAY_LINE);
    assert(t.page == PLAY && t.notice && !t.save && !t.p.marchCatch[0]);

    assert(valid(&p) && bagRows(&p) == VALLEY_GOODS && stallRows(&p, SELL) == stalls[SELL].count - 2);
    p.hushfins = 1;
    assert(!valid(&p)); // A fish nobody caught.
    p.marchCatch[0] = 1;
    assert(!valid(&p));
    p.marchBest[0] = waters[QUAY_WATER].low;
    assert(valid(&p) && bagRows(&p) == ngoods && stallRows(&p, SELL) == stalls[SELL].count);
    // Sell the last marsh fish with trout still in row zero. The journal
    // remembers the catch, so a second press must stay on the empty row.
    Save customer = p;
    customer.area = FIELD;
    customer.x = 5;
    customer.z = -8;
    customer.fish = 1;
    customer.wheel = MET_JEMIMA | RIM_UNIT * CRATE_RIM | ON_AXLE | GOODS_IN | CART_UNIT * CART_TICKS;
    assert(valid(&customer));
    resume(&t, customer);
    openShop(&t, SELL);
    step(&t, (Cmd){.hit = UP});
    step(&t, (Cmd){.hit = UP});
    assert(stalls[SELL].deals[t.row].item == HUSHFIN_FISH);
    int selling = t.row;
    step(&t, (Cmd){.hit = A});
    assert(t.p.gold == 5 && !t.p.hushfins && t.p.marchCatch[0] == 1);
    step(&t, (Cmd){0});
    t.save = 0;
    step(&t, (Cmd){.hit = A});
    assert(t.row == selling && t.p.gold == 5 && t.p.fish == 1 && !t.save && valid(&t.p));
    step(&t, (Cmd){.hit = LEFT});
    assert(t.shop == BUY && stallRows(&t.p, BUY) == 5);
    puts("PASS last hushfin, empty row, one sale and trout still in pack");
    p.marchBest[0] = waters[QUAY_WATER].high + 1;
    assert(!valid(&p));
    p.marchBest[0] = waters[QUAY_WATER].high;
    p.soup = 1;
    assert(!valid(&p)); // Soup takes one of each.
    p.marchCatch[1] = 9999;
    p.marchBest[1] = waters[STEP_WATER].high;
    p.eels = p.storedEels = p.storedHush = p.storedSoup = p.soup = p.hushfins = 99;
    assert(valid(&p));
    Save disk;
    assert(writeSave(2, &p) && load(2, &disk) == 1 && disk.eels == 99 && disk.storedEels == 99 &&
           disk.storedHush == 99 && disk.storedSoup == 99 && disk.soup == 99 && disk.hushfins == 99 &&
           disk.marchCatch[0] == 1 && disk.marchCatch[1] == 9999 &&
           disk.marchBest[1] == waters[STEP_WATER].high && !disk.catches && !disk.longest);
    sharedShelves(disk);
    // A full pack leaves the fish where it is.
    resume(&t, p);
    t.p.catchWait = 0;
    castAt(&t, STEP_WATER);
    assert(t.page != ANGLING && t.notice);
    t.p.eels = 98;
    t.p.hp = 40;
    castAt(&t, STEP_WATER);
    assert(t.page == ANGLING && t.rod.size >= waters[STEP_WATER].low && t.rod.size <= waters[STEP_WATER].high);
    // The quay waits until the bell has stopped, in every mode.
    for (int mode = 0; mode < 3; mode++)
        for (int start = 0; start < 1500; start += 125) {
            resume(&t, p);
            t.p.hushfins = 0;
            t.opt.mode = mode;
            t.tick = start;
            castAt(&t, QUAY_WATER);
            int i = 0;
            for (; i < 3000 && t.rod.mode != BITE; i++) {
                t.tick++;
                angleLine(&t, (Cmd){0});
            }
            assert(t.rod.mode == BITE && i < 2400 && marchBell(t.tick) <= 0);
        }
    puts("PASS March catches, records, a full larder, full pack and a quiet bell before every bite");
}

// The second board: every slip, each road, and pay at either bell.
static void readyRoad(Game *v, int slot) {
    int id = heldJob(&v->p, slot);
    const Job *j = jobAt(id);
    if (j->kind == GATHER) {
        if (j->item == STAIR_EEL)
            v->p.marchCatch[1] = 2, v->p.marchBest[1] = waters[STEP_WATER].low;
        int now = stock(&v->p, j->item);
        if (now < j->count)
            assert(changeStock(&v->p, j->item, j->count - now));
    } else
        v->p.jobs[slot] |= (uint32_t)(jobGoal(id) | (jobMethod(id) == SORTING ? 1 << 2 : 0)) << 8;
    assert(jobReady(&v->p, slot) && valid(&v->p));
}
static void wardenJobs(void) {
    static const unsigned roads[][5] = {{0, 0}, {ENTERED_MARCH | ROW_SET, 0},
                                        {ENTERED_MARCH | ROW_SET | ANSWERED_BLUE | MARKET_SET | MET_POLLARD, 0},
                                        {ENTERED_MARCH | ROW_SET | ANSWERED_BLUE | MARKET_SET | MET_POLLARD, JUNIOR * 2 - 1},
                                        {MARCH_BITS, JUNIOR * 2 - 1, MET_WARDEN * 2 - 1},
                                        {MARCH_BITS, JUNIOR * 2 - 1, MET_WARDEN * 2 - 1,
                                         READ_RED_SIGN | ENTERED_BRIAR},
                                        {MARCH_BITS, JUNIOR * 2 - 1, MET_WARDEN * 2 - 1, BRIAR_BITS, ENTERED_WILD}};
    unsigned seen = 0;
    for (int road = 0; road < COUNT(roads); road++)
        for (int day = 0; day < 8; day++)
            for (int slot = 0; slot < JOB_SLOTS; slot++) {
                static Game v;
                Save p = eastern;
                p.flags = ARMED;
                p.weapon = SWORD;
                p.sunrises = day;
                p.march = roads[road][0];
                p.tracks = roads[road][1];
                p.choir = roads[road][2];
                p.briar = roads[road][3];
                p.wild = roads[road][4];
                p.x = sites[WARDEN_BOARD].x;
                p.z = sites[WARDEN_BOARD].z;
                assert(valid(&p));
                resume(&v, p);
                assert(eastward(&v.p) && boardSite(&v.p) == WARDEN_BOARD && atBellBoard(&v));
                int id = offeredJob(&v.p, slot);
                assert(roadJob(id) && jobAt(id)->kind == slot && jobOpen(&v.p, id));
                if (!commissionAt(id))
                    seen |= 1u << (id - LONG_NIGHT_TEA);
                assert(acceptJob(&v, slot) && heldJob(&v.p, slot) == id && valid(&v.p));
                Save shot = safeProfile(&v), disk;
                assert(writeSave(2, &shot) && load(2, &disk) == 1 && !memcmp(disk.jobs, shot.jobs, sizeof disk.jobs));
                Point to;
                assert(jobPoint(&v, slot, &to) && !solid(workArea(&v, slot), to.x, to.z, .3f));
                readyRoad(&v, slot);
                int gold = v.p.gold, xp = v.p.xp;
                v.p.area = BELLBOUGH;
                v.p.x = 0;
                v.p.z = 60;
                assert(!finishJob(&v, slot) && v.p.gold == gold);
                // Either board pays. Nobody walks back across the map.
                bool village = day & 1;
                const Site *b = sites + (village ? NOTICEBOARD : WARDEN_BOARD);
                v.p.area = b->area;
                v.p.x = village ? -.07f : b->x;
                v.p.z = village ? 1 : b->z;
                assert(finishJob(&v, slot) && v.p.gold == gold + jobAt(id)->pay && v.p.xp == xp);
                assert(!heldJob(&v.p, slot) && !finishJob(&v, slot) && valid(&v.p));
                int next = offeredJob(&v.p, slot);
                assert(village == !roadJob(next));
            }
    assert(seen == (1u << (PIES_TONIGHT - LONG_NIGHT_TEA)) - 1);
    // Before the owl is on the scarf there is no second board at all.
    Save p = eastern;
    p.hold &= ~OWL_BADGE;
    assert(!eastward(&p) && !roadJob(offeredJob(&p, GATHER)));
    p.jobs[GATHER] = LONG_NIGHT_TEA;
    assert(!valid(&p));
    p = eastern;
    p.jobs[GATHER] = SOUP_EELS;
    assert(!valid(&p));
    // Friends going home stay on dry stone and keep up.
    for (int id = KEVIN_HOME; id <= SPOON_HOME; id = id == BUTTON_HOME ? SPOON_HOME : id + 1) {
        static Game v;
        p = eastern;
        p.march = roads[4][0];
        p.tracks = roads[4][1];
        p.choir = roads[4][2];
        p.area = laneArea(id);
        p.jobs[ESCORT] = id;
        Point at = lanePoint(id, 0);
        p.x = at.x;
        p.z = at.z;
        assert(valid(&p));
        resume(&v, p);
        for (int i = 0; i < 6000 && !jobReady(&v.p, ESCORT); i++) {
            Point pal = v.labor.goosing ? v.labor.goose : at;
            v.p.x = pal.x + .8f;
            v.p.z = pal.z + .8f;
            workStep(&v, (Cmd){0});
            assert(!solid(p.area, v.labor.goose.x, v.labor.goose.z, .3f));
        }
        assert(jobReady(&v.p, ESCORT));
    }
    // Three dens. Each wakes for its own slip, in its own place, and a
    // fright counts as nothing but a fright.
    for (int id = PATH_WOLVES; id <= DOCK_WOLVES; id = id == FERN_WOLVES ? DOCK_WOLVES : id + 1) {
        static Game v;
        int den = id == DOCK_WOLVES ? JOB_POOL + ROAD_POOL : JOB_POOL + id - PATH_WOLVES;
        int first = ASH_WOLVES + den * WOLVES;
        p = eastern;
        p.flags = ARMED;
        p.weapon = SWORD;
        p.area = BELLBOUGH;
        if (id == DOCK_WOLVES)
            p.march = roads[4][0], p.tracks = roads[4][1], p.choir = roads[4][2];
        p.x = 0;
        p.z = 60;
        resume(&v, p);
        for (int n = ASH_WOLVES; n < CRYPT_FOES; n++)
            assert(!hostile(&v, n));
        p.jobs[HUNT] = id;
        assert(valid(&p));
        resume(&v, p);
        for (int n = ASH_WOLVES; n < CRYPT_FOES; n++)
            assert(hostile(&v, n) == (n >= first && n < first + WOLVES));
        for (int k = 0; k < WOLVES; k++) {
            strike(&v, first + k, SWORD, 500);
            assert(jobProgress(&v.p, HUNT) == (k ? 3 : 1) && !hostile(&v, first + k));
            resume(&v, safeProfile(&v));
        }
        assert(jobReady(&v.p, HUNT) && v.p.cleared == p.cleared && v.p.xp == p.xp &&
               v.p.gold == p.gold && v.p.flags == p.flags);
    }
    puts("PASS ten jobs on the wardens' board, every road, either bell pays once, two friends home");
}
// Hushfins can only be studied while they can be seen.
static void bellTime(void) {
    static Game v;
    Save p = eastern;
    p.area = MARCH;
    p.march = MARCH_BITS;
    p.x = -19.4f;
    p.z = 50.2f;
    assert(valid(&p));
    resume(&v, p);
    Roost h = roadPerch(&v, HUSHFIN);
    v.p.yaw = atan2f(h.at.x - p.x, h.at.z - p.z);
    int seen = 0;
    for (v.tick = 0; v.tick < TIDE_TICKS; v.tick++) {
        bool now = watchingRoad(&v) == HUSHFIN;
        assert(now == !(marchBell(v.tick) > 0));
        seen += now;
    }
    assert(seen == TIDE_TICKS - STRIKE_TICKS);
    puts("PASS hushfins hide for the bell and come back after it");
}
void roadsideChecks(void) {
    bellTime();
    trackStates();
    answers();
    animals();
    larder();
    wardenJobs();
}

// A finished 0.76 traveler reads the log and the first print, then stops.
void roadOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    Save old = g.p;
    assert(!old.tracks && !old.marchCatch[0] && hasPage(availableLeads(&old), Q_TRACKS) &&
           journalRow(&old, Q_TRACKS) < 0 && samePages(finishedStories(&old), firstPages(Q_TRACKS)));
    assert((research(&old, LEAF_DUMPLING) >= PICTURE));
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    // The river has a notice of its own by now, and the newest goes on top.
    assert(g.index.leads && g.index.count == 2 + sidesOpen(&g.p) + caseNotice() && g.index.ids[0] == Q_KEEPER &&
           g.index.ids[1] == Q_TRACKS);
    while (g.index.ids[g.index.cursor] != Q_TRACKS)
        press(DOWN);
    press(X);
    if (g.page == BOOK)
        press(B);
    if (!outside(g.p.area)) {
        go(0, -3);
        use(LEAVE);
    }
    for (int hop = 0; hop < 9 && g.p.area != OWLHOLD; hop++)
        through(goal(&g)->site);
    seek(DOTS_LOG, NULL);
    press(A);
    press(A);
    through(HOLD_OUT);
    readPage(0, false, NULL, NULL);
    resumeTrip();
    assert(g.p.tracks == (READ_GAP | READ_POST) && g.p.gold == old.gold && g.p.xp == old.xp + 6 &&
           samePages(finishedStories(&g.p), finishedStories(&old)) && g.p.march == old.march &&
           g.p.hold == old.hold && g.p.knock == old.knock && g.p.outfit == old.outfit);
    puts("PASS a finished 0.76 traveler reads Dot's log and keeps every earlier record");
}
