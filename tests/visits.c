#include "conversations.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// Nine doors in three far towns, on the way through the story. Then the rules:
// toast, wool, bubbles, one large eye, five books, a portrait and a snail.
static void hear(int site, const char *word, const char *frame) {
    look(sites[site].x, sites[site].z, .1f);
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
static void at(int site, const char *word, const char *frame) {
    travelTo(site);
    hear(site, word, frame);
}
// Something to do, with nothing said about it.
static void does(int site) {
    travelTo(site);
    assert(nearest(&g) == site);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static void comeIn(int call, const char *outside, const char *inside) {
    const Site *s = sites + callDoor(call);
    float a = callFacing(call);
    trailTo(s->x + 2.2f * sinf(a), s->z + 2.2f * cosf(a));
    look(s->x, s->z, -.12f);
    pauseSteps(30);
    mark(outside);
    trailTo(s->x + .4f * sinf(a), s->z + .4f * cosf(a));
    look(s->x - sinf(a), s->z - cosf(a), .06f);
    if (nearest(&g) != callDoor(call))
        fprintf(stderr, "%s: nearest is %s\n", s->name, sites[nearest(&g)].name);
    assert(nearest(&g) == callDoor(call));
    press(A);
    assert(g.p.area == callArea(call) && sawCall(&g.p, call) && valid(&g.p));
    if (call >= FIRST_VISIT)
        assert(g.p.area == TOAST_ROOM + call - FIRST_VISIT);
    pauseSteps(80);
    mark(inside);
}
static void leaveBy(int call) {
    travelTo(callOut(call));
    assert(nearest(&g) == callOut(call));
    press(A);
    const Site *s = sites + callDoor(call);
    assert(g.p.area == callTown(call) && dist(g.p.x - s->x, g.p.z - s->z) < 2);
}
static void atCounter(int site, const char *frame, int news) {
    travelTo(site);
    look(sites[site].x, sites[site].z + 1, .1f);
    assert(nearest(&g) == site);
    press(A);
    // First local news and the sky. Brim has also used the stone.
    for (int i = 0; i < news; i++) {
        assert(g.page == TALK && journeyDone(&g.p) && *g.msg);
        printf("%s   /   %s\n", sites[site].name, g.msg);
        if (i == 0) {
            int xp = g.p.xp, gold = g.p.gold, heard = newsHeard(&g.p);
            pauseSteps(10);
            mark(site == BRIM ? "brimSays" : site == MADDER ? "madderSays" : "nibbleSays");
            press(Y);
            assert(g.page == SWEET_COUNTER && g.row == 0 && !g.household.sure);
            assert(business(&g.p, FIRST_SHOP + g.household.trade).site == site);
            assert(g.p.xp == xp && g.p.gold == gold && newsHeard(&g.p) == heard);
        }
        press(B);
        assert(g.page == PLAY && nearest(&g) == site);
        press(A);
    }
    assert(g.page == SWEET_COUNTER);
    pauseSteps(10);
    if (frame)
        mark(frame);
}
static void counter(int site, const char *frame) {
    atCounter(site, frame, 0);
    int gold = g.p.gold;
    press(A);
    assert(g.p.gold < gold && valid(&g.p));
    press(B);
    assert(g.page == PLAY);
}
// Off after one bubble at a time, by looking at them.
static void popAll(const char *frame) {
    for (int n = 0; n < 4000 && g.call.clock; n++) {
        int best = -1;
        float near = 99, high;
        for (int k = 0; k < BUBBLES; k++) {
            Point b = bubbleAt(k, g.call.clock + 20, &high);
            float d = dist(b.x - g.p.x, b.z - g.p.z);
            if (!(g.call.filed >> k & 1) && d < near && !occupied(&g, g.p.area, b.x, b.z, .32f))
                near = d, best = k;
        }
        if (n == 140 && frame)
            mark(frame);
        Cmd c = {0};
        if (best >= 0 && near > .2f) {
            Point b = bubbleAt(best, g.call.clock + 20, &high);
            float a = atan2f(b.x - g.p.x, b.z - g.p.z) - g.p.yaw;
            c = (Cmd){.x = sinf(a), .z = cosf(a)};
        }
        cmd(c);
        if (g.page == TALK)
            return;
    }
    assert(!g.call.clock);
}
// Only while he snores.
static void tiptoe(float x, float z, const char *frame) {
    for (int n = 0; n < 6000; n++) {
        float dx = x - g.p.x, dz = z - g.p.z, d = dist(dx, dz);
        if (d < .18f)
            return;
        Cmd c = {0};
        if (mossWatch(&g.call) == MOSS_ASLEEP) {
            float a = atan2f(dx, dz) - g.p.yaw;
            c = (Cmd){.x = sinf(a), .z = cosf(a)};
        } else if (mossWatch(&g.call) == MOSS_LOOKS && frame && g.call.jar) {
            look(5.1f, -1, .1f);
            mark(frame);
            frame = NULL;
        }
        cmd(c);
    }
    abort();
}
static void emberDoors(void) {
    comeIn(TOAST_WORKS, "toastDoor", "toastWorks");
    counter(POP, NULL);
    does(VISIT_AGAIN);
    pauseSteps(60);
    hear(VISIT_AGAIN, "warm bread", NULL); // Too soon
    does(VISIT_AGAIN);
    look(5, .6f, .02f);
    while (toastStage(g.call.clock) != TOAST_READY)
        cmd((Cmd){0});
    pauseSteps(20);
    mark("goldToast");
    int gold = g.p.gold;
    hear(VISIT_AGAIN, "Gold all over", NULL);
    assert((g.p.visits & TOAST_GOLDEN) && g.p.gold == gold + 20);
    leaveBy(TOAST_WORKS);
    comeIn(CHIMNEY_HATS, "hatDoor", "chimneyHats");
    at(PURL, "end of my wool", "purl");
    at(WOOL_STOP + 2, "There's only tea", NULL);
    at(WOOL_STOP, "tall clock", NULL);
    at(WOOL_STOP + 1, "ten past wool", NULL);
    at(WOOL_STOP + 2, "fluffy", NULL);
    at(WOOL_STOP + 3, "in a bow", "woolTrail");
    at(WOOL_STOP + 4, "YOUR foot", NULL);
    assert(g.p.visits & WOOL_WOUND);
    at(VISIT_AGAIN + 1, "down to your knees", NULL);
    leaveBy(CHIMNEY_HATS);
    comeIn(BUBBLE_HOUSE, "bubbleDoor", "bubbleHouse");
    at(SUDS, "Walk into all seven", "suds");
    does(VISIT_AGAIN + 2);
    popAll("bubbles");
    assert(g.page == TALK && strstr(g.msg, "soapy salute") && (g.p.visits & BUBBLES_DONE));
    pauseSteps(30);
    sayGoodbye();
    leaveBy(BUBBLE_HOUSE);
}

static void tuckIn(void) {
    static const char *const frames[COTS] = {"oneEye", NULL, NULL};
    for (int k = 0; k < COTS; k++) {
        does(BLANKETS);
        assert(g.call.jar);
        tiptoe(-3, -.4f, frames[k]);
        tiptoe(sites[COT + k].x, 2, NULL);
        look(sites[COT + k].x, 4, .1f);
        assert(g.call.jar && nearest(&g) == COT + k);
        press(A);
        assert(k == COTS - 1 || (g.page == PLAY && __builtin_popcount(g.call.filed) == k + 1));
    }
    assert(g.page == TALK && strstr(g.msg, "winks") && (g.p.visits & NEWTS_TUCKED));
    pauseSteps(30);
    mark("newtsAsleep");
    sayGoodbye();
}

// Catch up with the neighbors before asking about their work. The
// traveler knows the local news and the sky in a different order here.
static void localWord(int site, const char *wanted, const char *frame) {
    travelTo(site);
    look(sites[site].x, sites[site].z, .1f);
    for (int i = 0; i < 5; i++) {
        assert(g.page == PLAY && nearest(&g) == site);
        press(A);
        assert(g.page == TALK && g.dialog == site && *g.msg && valid(&g.p));
        printf("Word from %d: %s\n", site, g.msg);
        bool here = strstr(g.msg, wanted) != NULL;
        pauseSteps(30);
        if (here && frame)
            mark(frame);
        sayGoodbye();
        if (here)
            return;
    }
    assert(!"Missing news from the neighbors");
}

static void visitWorker(int trade) {
    int call = trade == QUIET_TRADE ? NEWT_NURSERY : trade == BAKERY_TRADE ? TWILLS_ROPES : TANGLE;
    int site = trade == QUIET_TRADE ? LULL : trade == BAKERY_TRADE ? TWILL : NETTLE;
    const char *name = trade == QUIET_TRADE ? "lullHelps" : trade == BAKERY_TRADE ? "twillHelps" : "nettleHelps";
    comeIn(call, trade == QUIET_TRADE ? "toLull" : trade == BAKERY_TRADE ? "toTwill" : "toNettle",
           trade == QUIET_TRADE ? "threeBeds" : trade == BAKERY_TRADE ? "fiveNotes" : "savedKnot");
    int before = g.p.gold;
    if (trade == QUIET_TRADE) {
        assert(!shopWork(&g.p, trade));
        localWord(site, "opens an eye", NULL);
        tuckIn();
    } else if (trade == BAKERY_TRADE) {
        assert(!shopWork(&g.p, trade));
        localWord(site, "Red, gold, green, gold, blue", NULL);
        static const int bells[] = {0, 1, 2, 1, 3};
        for (int i = 0; i < COUNT(bells); i++) {
            int bell = SMALL_BELL + bells[i];
            travelTo(bell);
            look(sites[bell].x, sites[bell].z, .1f);
            assert(nearest(&g) == bell);
            press(A);
            pauseSteps(24);
        }
        assert(g.page == TALK && strstr(g.msg, "spoons"));
        sayGoodbye();
    } else
        assert(g.p.calls & KNOT_DONE);
    const ShopWork *work = shopWork(&g.p, trade);
    assert(work && g.p.gold - before == (trade == BOWL_TRADE ? 0 : 20));
    localWord(site, work->neighbor, name);
    leaveBy(call);
    resumeTrip();
    assert(shopWork(&g.p, trade) && valid(&g.p));
    assert(g.p.gold - before == (trade == BOWL_TRADE ? 0 : 20));
}

// Look through the traveler's eyes too. In a crowd of friends, a
// dragon's wings can cover quite a bit of a shop window.
static void closerLook(float x, float z, float pitch, const char *frame) {
    assert(!g.opt.firstPerson);
    viewSwitch();
    assert(g.opt.firstPerson);
    look(x, z, pitch);
    pauseSteps(65);
    mark(frame);
    viewSwitch();
    assert(!g.opt.firstPerson);
}

// Continue a disposable copy of the finished Odyssey. Buy improvements
// at three doors, using only the traveler's own coins. Look back after
// each visit from the same street, including after a reload.
static void backTheShop(int call, int site, int trade, const char *before, const char *after) {
    const Site *door = sites + callDoor(call);
    const Counter *shop = counters + trade;
    int gold = g.p.gold;
    printf("Visiting %s at %d from %.2f %.2f with %d coins, stage %d\n",
           shop->title, g.p.area, g.p.x, g.p.z, gold, tradeShare(&g.p, trade));
    assert(!tradeShare(&g.p, trade));
    assert(shopCall[trade] == call && door->area == g.p.area);
    if (call == QUIET_KITCHEN) {
        assert(KITCHEN_NEST < deepWallCount && nestDoor(deepWalls + KITCHEN_NEST) == callDoor(call));
        const CryptWall *nest = deepWalls + KITCHEN_NEST;
        float a = callFacing(call);
        assert(dist(door->x - 3.75f * sinf(a) - nest->x, door->z - 3.75f * cosf(a) - nest->z) < .32f);
    }
    comeIn(call, before, shop->keeper);
    atCounter(site, NULL, site == BRIM ? 3 : 2);
    assert(g.household.trade == trade);
    for (int i = 0; i < SWEETS; i++)
        press(DOWN);
    assert(g.row == SWEETS);
    for (int n = 0; n < SHOP_PARTS; n++) {
        Business plan = business(&g.p, FIRST_SHOP + trade);
        assert(plan.known && plan.site == site && plan.cost == shop->parts[n].price && plan.steps == n);
        press(A);
        assert(g.household.sure && g.p.gold == gold && tradeShare(&g.p, trade) == n);
        if (n == SHOP_PARTS - 1) {
            press(B);
            assert(g.page == SWEET_COUNTER && !g.household.sure && g.p.gold == gold && tradeShare(&g.p, trade) == n);
            press(A);
        }
        press(A);
        gold -= shop->parts[n].price;
        assert(g.p.gold == gold && tradeShare(&g.p, trade) == n + 1);
        assert(tradeRate(&g.p, trade) == shop->parts[n].rate && valid(&g.p));
        assert(plan.more == tradeRate(&g.p, trade) - plan.rate);
    }
    assert(!!shopWork(&g.p, trade) == (trade == BOWL_TRADE));
    press(B);
    leaveBy(call);
    resumeTrip();
    assert(g.p.gold == gold && tradeShare(&g.p, trade) == SHOP_PARTS);
    Business built = business(&g.p, FIRST_SHOP + trade);
    assert(built.known && built.owned && !built.cost && built.steps == built.all && built.rate == tradeRate(&g.p, trade));
    visitWorker(trade);
    comeIn(call, trade == BOWL_TRADE ? "underBench" : trade == BAKERY_TRADE ? "littleBell" : "offToEat",
           trade == BOWL_TRADE ? "askBrim" : trade == BAKERY_TRADE ? "askMadder" : "askNibble");
    atCounter(site, NULL, 0);
    assert(g.household.trade == trade);
    for (int i = 0; i < SWEETS; i++)
        press(DOWN);
    assert(g.row == SWEETS && shopWork(&g.p, trade));
    pauseSteps(30);
    mark(trade == BOWL_TRADE ? "brimThanks" : trade == BAKERY_TRADE ? "madderThanks" : "nibbleThanks");
    int coins = g.p.gold;
    press(A);
    assert(g.p.gold == coins && !g.household.sure);
    press(B);
    leaveBy(call);
    float a = callFacing(call);
    trailTo(door->x + 2.2f * sinf(a), door->z + 2.2f * cosf(a));
    look(door->x, door->z, -.12f);
    pauseSteps(60);
    mark(after);
    if (call == QUIET_KITCHEN) {
        closerLook(8.85f, -9.8f, .239f, "supperTime");
        trailTo(6.95f, -9.4f);
        closerLook(8.7f, -9.96f, .554f, "threeNewts");
    } else if (call == UPSIDE_BAKERY)
        closerLook(6.65f, 22.63f, -.07f, "catchIt");
    else
        closerLook(57, -568, .096f, "noSeconds");
}

void shopWindows(bool late) {
    Save back;
    assert(load(0, &back) == SLOT_READY && back.area == SNUG && valid(&back));
    leaveBreakfast(&back);
    printf("Morning after Odyssey. Nursery %d, supper bells %d, mended nets %d at minute %d.\n",
           !!(back.visits & NEWTS_TUCKED), !!(back.calls & TUNE_DONE), !!(back.calls & KNOT_DONE), localMinute(&back));
    trailTo(-9, -22.6f);
    look(-10, -18.6f, .053f);
    use(AMBER_WAGON);
    assert(g.page == WAYBILL);
    int till = g.p.till;
    assert(till >= DAY_TICKS);
    press(A);
    int purse = back.gold + till / DAY_TICKS;
    assert(g.p.till == till % DAY_TICKS && g.p.gold == purse);
    printf("Caravan %d coins, purse %d to %d.\n", till / DAY_TICKS, back.gold, purse);
    press(A);
    assert(g.p.gold == purse);
    press(B);
    if (late) {
        // Wait outside the wagon with the same traveler and the same proceeds.
        waitUntil(12, 0);
        waitUntil(18, 0);
        assert(g.p.gold == purse);
    }
    ringFor(MAP_HUSHWATER);
    backTheShop(QUIET_KITCHEN, NIBBLE, QUIET_TRADE, "supper", "lowQueue");
    assert(shopWork(&g.p, QUIET_TRADE)->night == late);
    trailTo(-6.3f, -4.7f);
    look(-10.7f, -8, .12f);
    pauseSteps(54);
    mark("quietCorner");
    closerLook(-9.72f, -7.3f, .13f, "sleepHere");
    trailTo(-7.45f, -6.25f);
    look(-9.3f, -4.9f, -.075f);
    pauseSteps(60);
    mark("pillow");
    trailTo(-8.1f, -4.85f);
    look(-10.1f, -7, .08f);
    pauseSteps(54);
    mark("guestBed");
    ringFor(MAP_BELLBOUGH);
    backTheShop(UPSIDE_BAKERY, MADDER, BAKERY_TRADE, "morningLoaf", "bunsDown");
    assert(shopWork(&g.p, BAKERY_TRADE)->night == late);
    ringFor(MAP_VALE);
    assert(g.p.shore == back.shore && back.shore);
    crossSaltPass();
    assert(g.p.shore == back.shore);
    followLane("lamp_steps", 6, 9);
    backTheShop(SECOND_BOWL, BRIM, BOWL_TRADE, "firstBowl", "stillWaiting");
    assert(shopWork(&g.p, BOWL_TRADE)->night == late);
    trailTo(53.3f, -571.9f);
    look(57, -567.9f, .016f);
    pauseSteps(66);
    mark("seatForThree");
    trailTo(54.6f, -568.6f);
    look(57, -566, .068f);
    pauseSteps(80);
    mark("roomForAnother");
    trailTo(55.3f, -568.2f);
    look(57, -566.4f, .14f);
    pauseSteps(80);
    mark("closer");
    trailTo(54, -558);
    look(60, -558, .12f);
    pauseSteps(54);
    mark("alongShore");
    closerLook(60, -558, .02f, "fishRack");
    trailTo(56, -558);
    look(60, -558, .18f);
    pauseSteps(54);
    mark("nearShore");
    trailTo(55.9f, -560.35f);
    look(58, -557.7f, .146f);
    pauseSteps(74);
    mark("fishWall");
    trailTo(60.5f, -617);
    look(55, -617, .12f);
    pauseSteps(54);
    mark("byTheRope");
    closerLook(55, -617, .02f, "netRack");
    trailTo(58.7f, -617);
    look(55, -617, .19f);
    pauseSteps(54);
    mark("onTheRope");
    trailTo(58.45f, -615.15f);
    look(57, -617.35f, .16f);
    pauseSteps(74);
    mark("corkLine");
    assert(tradeShare(&g.p, QUIET_TRADE) == SHOP_PARTS && tradeShare(&g.p, BAKERY_TRADE) == SHOP_PARTS);
    assert(!shopShare(&g.p) && !tradeShare(&g.p, TOAST_TRADE) && !tradeShare(&g.p, COCOA_TRADE));
    const int made[] = {QUIET_TRADE, BAKERY_TRADE, BOWL_TRADE};
    int spent = 0;
    for (int i = 0; i < COUNT(made); i++)
        for (int j = 0; j < SHOP_PARTS; j++)
            spent += counters[made[i]].parts[j].price;
    assert(g.p.gold == purse + 40 - spent);
    printf("PASS supper, buns and chowder. %d spent with three partners, 40 earned helping two neighbors.\n", purse + 40 - g.p.gold);
}

static void hushDoors(void) {
    comeIn(QUIET_KITCHEN, "quietDoor", "midnightKitchen");
    counter(NIBBLE, "nibble");
    at(VISIT_AGAIN + 3, "without a sound", NULL);
    leaveBy(QUIET_KITCHEN);
    comeIn(NEWT_NURSERY, "newtDoor", "newtNursery");
    at(LULL, "opens an eye", NULL);
    tuckIn();
    leaveBy(NEWT_NURSERY);
    comeIn(BOOK_HOUSE, "bookDoor", "whisperLibrary");
    at(MUMBLE, "Thin moon on the left", NULL);
    static const int swaps[] = {0, 2, 1, 3, 2}; // 3 0 4 1 2
    for (int i = 0; i < COUNT(swaps); i++) {
        travelTo(MOON_SWAP + swaps[i]);
        look(g.p.x, 4, .05f);
        assert(nearest(&g) == MOON_SWAP + swaps[i] && !(g.p.visits & BOOKS_SORTED));
        press(A);
        if (i == 2)
            mark("moonBooks");
    }
    assert(g.page == TALK && strstr(g.msg, "fancied a walk") && (g.p.visits & BOOKS_SORTED));
    pauseSteps(30);
    mark("moonStory");
    sayGoodbye();
    leaveBy(BOOK_HOUSE);
}
static void cityDoors(void) {
    comeIn(PAINT_HOUSE, "paintDoor", "dabsStudio");
    at(DAB, "Not even your nose", "dab");
    does(PAINT_SPOT);
    pauseSteps(40);
    for (int i = 0; i < 20; i++) // A nose, probably
        cmd((Cmd){.z = 1});
    assert(!g.call.clock && !(g.p.visits & PORTRAIT_DONE));
    does(PAINT_SPOT);
    pauseSteps(100);
    mark("holdStill");
    for (int i = 0; i < STANDING_STILL && g.page == PLAY; i++)
        cmd((Cmd){0});
    assert(g.page == TALK && strstr(g.msg, "it's you") && (g.p.visits & PORTRAIT_DONE));
    pauseSteps(20);
    sayGoodbye();
    trailTo(.8f, 1.6f);
    look(.8f, 5, .1f);
    pauseSteps(20);
    mark("portrait");
    at(VISIT_AGAIN + 6, "Pears", NULL);
    leaveBy(PAINT_HOUSE);
    comeIn(TOY_HOUSE, "toyDoor", "toyMender");
    at(RATCHET, "Who should go first", NULL);
    does(WIND_UP);
    while (g.call.toy[0] < 150)
        cmd((Cmd){0});
    does(WIND_UP + 1);
    while (g.call.toy[0] < 290)
        cmd((Cmd){0});
    does(WIND_UP + 2);
    trailTo(-1, -2.6f);
    look(2.6f, .3f, .05f);
    for (int i = 0; i < 600 && g.page == PLAY; i++)
        cmd((Cmd){0});
    assert(g.page == TALK && strstr(g.msg, "All three at once") && (g.p.visits & TOYS_MET));
    pauseSteps(20);
    mark("toysMeet");
    sayGoodbye();
    leaveBy(TOY_HOUSE);
    comeIn(COCOA_HOUSE, "cocoaDoor", "chocolateTap");
    counter(FUDGE, "fudge");
    at(VISIT_AGAIN + 8, "Gurgle", NULL);
    leaveBy(COCOA_HOUSE);
}
void farDoorsWalk(void) {
    emberWalk();
    assert(sideOpen(&g.p, SIDE_VISITS) && !sideDone(&g.p, SIDE_VISITS));
    emberDoors();
    deepWalk();
    travelTo(NOD);
    hushDoors();
    travelTo(PILLOW_DOOR);
    use(PILLOW_DOOR);
    coastWalk();
    cityWalk();
    cityDoors();
    assert(visitsAllDone(&g.p) && sideDone(&g.p, SIDE_VISITS) && g.p.area == KINGS_REST);
    puts("PASS nine doors in three far towns, one gold slice, one small soapy duck and a portrait");
}

static Save within(int call, unsigned bits) {
    return (Save){.hp = 100, .area = NET_LOFT + call, .z = -1.6f, .gold = 2000, .flags = PRINTS | BOSS | HATCH, .puzzle = 3, .xp = 900, .knock = ENTERED_BOUGH, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
                  .visits = bits | 1u << (call - FIRST_VISIT)};
}
static void refuse(unsigned bits, int area, int toast, int quiet, int cocoa) {
    Save p = within(FIRST_VISIT, bits);
    p.visits = bits;
    p.area = area;
    p.toastTill = toast;
    p.quietTill = quiet;
    p.cocoaTill = cocoa;
    if (validFarCalls(&p))
        fprintf(stderr, "%x in %d should not be possible\n", bits, area);
    assert(!validFarCalls(&p));
}
static void waitTicks(int n) {
    for (int i = 0; i < n; i++)
        step(&g, (Cmd){0});
}
static const char *does_(int site) { // Says or doesn't, and it's all still possible
    const char *line = callsVisit(&g, site);
    assert(valid(&g.p) && (!line || (*line && strlen(line) <= 157)));
    return line;
}
void visitsChecks(void) {
    enum { ALL = (1 << FAR_CALLS) - 1, PUZZLES = TOAST_GOLDEN | WOOL_WOUND | BUBBLES_DONE | NEWTS_TUCKED | BOOKS_SORTED | PORTRAIT_DONE | TOYS_MET };
    // Every sentence fits its box, before and after, whichever order anybody tries things in.
    int said = 0;
    for (int done = 0; done < 2; done++)
        for (int first = VISIT_AGAIN; first < IVI_FRAMES; first++)
            for (int then = VISIT_AGAIN; then < IVI_FRAMES; then++) {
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
                    waitTicks(20);
                }
                assert(!done || g.p.gold == 2000); // Paid once
            }
    // In and out of every one, onto open ground, facing the right way, with the needle right from everywhere.
    static const int stop[] = {MAP_EMBER, MAP_HUSHWATER, MAP_CITY};
    for (int i = FIRST_VISIT; i < ALL_CALLS; i++) {
        resume(&g, within(i, ALL));
        callsVisit(&g, callOut(i));
        assert(g.p.area == callTown(i) && !occupied(&g, g.p.area, g.p.x, g.p.z, .32f) && valid(&g.p));
        for (float d = 0; d < 2; d += .1f)
            if (occupied(&g, g.p.area, g.p.x + d * sinf(g.p.yaw), g.p.z + d * cosf(g.p.yaw), .32f)) {
                fprintf(stderr, "%s: something's in the way, %.1f out\n", sites[callDoor(i)].name, d);
                abort();
            }
        callsVisit(&g, callDoor(i));
        assert(g.p.area == NET_LOFT + i && !occupied(&g, g.p.area, g.p.x, g.p.z, .32f));
        assert(areaWay(g.p.area, FIELD)->site == callOut(i) && areaWay(callTown(i), NET_LOFT + i)->site == callDoor(i));
        assert(farStopOf(NET_LOFT + i) == stop[(i - FIRST_VISIT) / 3]);
        for (int j = 0; j < ALL_CALLS; j++)
            if (j != i)
                assert(areaWay(NET_LOFT + i, NET_LOFT + j)->site == callOut(i));
    }
    // Things that can't have happened
    refuse(VISITS_BITS + 1u, FIELD, 0, 0, 0);
    for (int i = 0; i < FAR_CALLS; i++)
        refuse(ALL & ~(1u << i), TOAST_ROOM + i, 0, 0, 0);
    for (unsigned bit = TOAST_GOLDEN; bit < VISITS_BITS; bit <<= 1)
        refuse(bit, FIELD, 0, 0, 0);
    refuse(ALL, FIELD, 5, 0, 0);
    refuse(ALL, FIELD, 0, 5, 0);
    refuse(ALL, FIELD, 0, 0, 5);
    refuse(ALL | TOAST_SHARE, FIELD, -1, 0, 0);
    refuse(ALL | TOAST_SHARE, FIELD, 999 * DAY_TICKS, 0, 0);
    refuse(ALL | QUIET_SHARE, FIELD, 0, 999 * DAY_TICKS, 0);
    refuse(ALL | COCOA_SHARE, FIELD, 0, 0, 999 * DAY_TICKS);

    // Toast, at every stage. Only gold will do.
    static const int pull[] = {BREAD_WARM / 2, (BREAD_WARM + TOAST_GOLD) / 2, (TOAST_GOLD + TOAST_DARK) / 2, TOAST_DARK + 40};
    static const char *const comes[] = {"warm bread", "TING", "rather brown", "That's a hat"};
    for (int i = 0; i < COUNT(pull); i++) {
        resume(&g, within(TOAST_WORKS, ALL));
        assert(!does_(VISIT_AGAIN));
        waitTicks(pull[i]);
        assert(toastStage(g.call.clock) == i + 1 && strstr(does_(VISIT_AGAIN), comes[i]));
        assert(!(g.p.visits & TOAST_GOLDEN) == (i != 1) && g.p.gold == (i == 1 ? 2020 : 2000));
    }
    // Every bubble can be reached by somebody who can't jump, and it's enough to stand about.
    resume(&g, within(BUBBLE_HOUSE, ALL));
    int reached = 0;
    for (int clock = 60; clock < 60 * 60; clock++)
        for (int k = 0; k < BUBBLES; k++) {
            float high;
            Point b = bubbleAt(k, clock, &high);
            assert(fabsf(b.x) < 5.8f && fabsf(b.z) < 4.8f && high > .3f && high < 2);
            if (!occupied(&g, BUBBLE_ROOM, b.x, b.z, .32f))
                reached |= 1 << k;
        }
    assert(reached == (1 << BUBBLES) - 1);
    // Old Moss only minds about people with blankets, and he gives everybody longer next time.
    resume(&g, within(NEWT_NURSERY, ALL));
    does_(BLANKETS);
    for (int n = 0; n < 2000 && g.call.jar; n++)
        step(&g, (Cmd){.x = n / 20 % 2 ? 1 : -1});
    assert(!g.call.jar && g.call.woke == 1);
    does_(BLANKETS);
    waitTicks(2000); // Standing still is always all right
    assert(g.call.jar && g.call.woke == 1);
    // The books come out right by going along and back, the way anybody would.
    resume(&g, within(BOOK_HOUSE, ALL));
    waitTicks(2);
    int moves = 0;
    while (!(g.p.visits & BOOKS_SORTED))
        for (int k = 0; k < MOON_BOOKS - 1 && !(g.p.visits & BOOKS_SORTED); k++)
            if (g.call.book[k] > g.call.book[k + 1]) {
                does_(MOON_SWAP + k);
                assert(++moves < 11);
            }
    assert(moves == 5 && g.p.gold == 2020);
    // Snail, duck, mouse. Any other way round and somebody goes home early. Then they do it again.
    for (int way = 0; way < 2; way++) {
        resume(&g, within(TOY_HOUSE, ALL));
        for (int i = 0; i < TOYS; i++) {
            does_(WIND_UP + (way ? i : TOYS - 1 - i));
            waitTicks(150);
        }
        for (int n = 0; n < 900 && g.page == PLAY; n++)
            waitTicks(1);
        assert(!(g.p.visits & TOYS_MET) == !way);
        g.page = PLAY;
        waitTicks(900);
        assert(!g.call.toy[0] && !g.call.toy[1] && !g.call.toy[2] && g.p.gold == 2000 + 20 * way);
    }

    // Three shops: ask, buy, fill, stop, and pay once. None of them minds the others.
    static const int keeper[] = {POP, NIBBLE, FUDGE}, place[] = {TOAST_WORKS, QUIET_KITCHEN, COCOA_HOUSE};
    int paid = 0;
    for (int shop = TOAST_TRADE; shop <= COCOA_TRADE; shop++) {
        const Counter *c = counters + shop;
        for (int i = 0; i < SWEETS; i++)
            assert(strlen(c->goods[i].words) < 110 && strlen(c->goods[i].eaten) < 110 && c->goods[i].price > 0);
        resume(&g, within(place[shop - TOAST_TRADE], ALL));
        callsVisit(&g, keeper[shop - TOAST_TRADE]);
        assert(g.page == SWEET_COUNTER && g.household.trade == shop);
        g.p.hp = 40;
        press(A);
        assert(g.p.hp > 40 && g.p.gold == 2000 - c->goods[0].price && !g.p.homes && !g.p.calls);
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
        assert(g.p.gold == 2000 - spent);
        for (int other = 0; other < TRADES_OPEN; other++)
            assert(other == shop || !tradeShare(&g.p, other));
        paid += spent;
        int *till = tradeTill(&g.p, shop);
        for (int i = 0; i < DAY_TICKS; i++)
            mindShop(&g);
        assert(*till == c->parts[SHOP_PARTS - 1].rate * DAY_TICKS);
        for (int i = 0; i < 9 * DAY_TICKS; i++)
            mindShop(&g);
        assert(*till == tradeLimit(shop) && valid(&g.p));
        int owed = *till / DAY_TICKS, gold = g.p.gold;
        g.row = SWEETS + 1;
        press(A);
        press(A);
        assert(g.p.gold == gold + owed && !*till);
        press(B);
    }
    // It all comes back from the card.
    Save p = within(COCOA_HOUSE, VISITS_BITS), back;
    p.toastTill = 1234567;
    p.quietTill = 7654;
    p.cocoaTill = 99;
    assert(valid(&p) && writeSave(0, &p) && load(0, &back) > 0);
    assert(back.visits == p.visits && back.toastTill == p.toastTill && back.quietTill == p.quietTill && back.cocoaTill == p.cocoaTill && back.area == COCOA_ROOM &&
           back.xp == p.xp);
    // The board waits for each town, names the next door, and stops when they're all done.
    p = (Save){.hp = 100, .z = -27};
    static const unsigned finish[FAR_CALLS] = {TOAST_GOLDEN, WOOL_WOUND, BUBBLES_DONE, 0, NEWTS_TUCKED, BOOKS_SORTED, PORTRAIT_DONE, TOYS_MET, 0};
    for (int i = 0; i < FAR_CALLS; i++) {
        int call = FIRST_VISIT + i;
        if (i % 3 == 0) {
            assert(!sideOpen(&p, SIDE_VISITS) && !sideDone(&p, SIDE_VISITS)); // Nobody's been that far
            if (i == 0)
                p.ember = ENTERED_EMBER;
            else if (i == 3)
                p.deep = ENTERED_DEEP;
            else
                p.city = ENTERED_CITY;
        }
        assert(sideOpen(&p, SIDE_VISITS) && nextVisit(&p) == call && sideArea(&p, SIDE_VISITS) == callArea(call) && areaWay(callTown(call), callArea(call))->site == callDoor(call));
        visitNotice(p, SIDE_VISITS, call);
        p.visits |= 1u << i;
        assert(!finish[i] || nextVisit(&p) == call); // Looking in isn't the same as helping
        p.visits |= finish[i];
    }
    assert(sideDone(&p, SIDE_VISITS) && !sideOpen(&p, SIDE_VISITS));
    printf("PASS %d things to hear behind nine doors, %d coins for toast, quiet and chocolate, and the snail goes first\n", said, paid);
}
