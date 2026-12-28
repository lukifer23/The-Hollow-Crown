#include "pilot.h"
#include "earnings.h"
#include "conversations.h"
#include <limits.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Game t;
static void tap(unsigned b) {
    step(&t, (Cmd){.hit = b, .held = b});
    step(&t, (Cmd){0});
}
// Everybody's front door has been knocked at, and nothing has been bought.
static Save shopper(void) {
    Save p = {.hp = 100, .gold = 900, .z = -5};
    p.homes = 1u << SWEET_HOUSE;
    p.calls = (1u << SECOND_BOWL) | (1u << UPSIDE_BAKERY);
    p.visits = (1u << (TOAST_WORKS - FIRST_VISIT)) | (1u << (QUIET_KITCHEN - FIRST_VISIT)) | (1u << (COCOA_HOUSE - FIRST_VISIT));
    assert(valid(&p));
    return p;
}
static void walkAbout(int ticks) {
    for (int i = 0; i < ticks; i++)
        step(&t, (Cmd){.z = i & 64 ? -1 : 1});
}
// Out for a walk, the way anybody would be. From 0.992 to 0.997 five of these
// earned nothing by themselves, and the tests had only ever filled the jars by hand.
static void eachAlone(void) {
    for (int k = 0; k < TRADES_OPEN; k++) {
        Save p = shopper();
        buyShare(&p, k);
        assert(valid(&p) && inBusiness(&p) && !*tradeTill(&p, k));
        t = (Game){0};
        resume(&t, p);
        walkAbout(700);
        int till = *tradeTill(&t.p, k);
        assert(till > 0 && till <= 700 * tradeRate(&t.p, k) && valid(&t.p));
        for (int other = 0; other < TRADES_OPEN; other++)
            assert(other == k || !*tradeTill(&t.p, other));
    }
    Save p = shopper();
    assert(!inBusiness(&p) && !coinsEachDay(&p));
    t = (Game){0};
    resume(&t, p);
    walkAbout(700);
    assert(t.p.gold == p.gold && !t.p.pot && !t.p.sweetTill && !t.p.bowlTill);
    puts("PASS every shop pays, with nothing else to its name");
}
// A share bought before anybody noticed. It's put right once, and only once.
static void backPay(void) {
    for (int k = BOWL_TRADE; k < TRADES_OPEN; k++) {
        Save p = shopper();
        buyShare(&p, k);
        p.pot = 0;
        t = (Game){0};
        resume(&t, p);
        walkAbout(4);
        int *till = tradeTill(&t.p, k), owed = *till / DAY_TICKS;
        assert(owed == tradeRate(&p, k) * SHOP_DAYS && t.p.pot & BOOKS_RIGHT && valid(&t.p));
        *till = 0;
        resume(&t, t.p);
        walkAbout(200);
        assert(*tradeTill(&t.p, k) < DAY_TICKS);
        // Whoever had another business was paid all along.
        Save rich = p;
        rich.homes += SHOP_SHARE;
        resume(&t, rich);
        walkAbout(200);
        assert(*tradeTill(&t.p, k) < DAY_TICKS && !(t.p.pot & BOOKS_RIGHT));
        // And whoever has something in the jar already isn't owed any more.
        Save some = p;
        *tradeTill(&some, k) = 100;
        resume(&t, some);
        walkAbout(200);
        *tradeTill(&t.p, k) = 0;
        walkAbout(200);
        assert(*tradeTill(&t.p, k) < DAY_TICKS && t.p.pot & BOOKS_RIGHT);
    }
    puts("PASS five shops put their books right, one time each");
}
// The page never says anything that the shop doesn't do.
static void honest(void) {
    Save p = shopper();
    for (int k = FIRST_SHOP; k < BUSINESSES; k++) {
        Business b = business(&p, k);
        assert(b.known && !b.owned && !b.rate && b.cost && b.more > 0);
        for (int n = 0; n < SHOP_PARTS; n++) {
            b = business(&p, k);
            int days = payback(&b), before = b.rate;
            assert(days > 0 && days <= 25 && days * b.more >= b.cost && (days - 1) * b.more < b.cost);
            buyShare(&p, k - FIRST_SHOP);
            assert(business(&p, k).rate == before + b.more && valid(&p));
        }
        b = business(&p, k);
        assert(b.owned && b.steps == b.all && !b.cost && !payback(&b) && b.most >= b.rate * SHOP_DAYS);
    }
    p.inn = READ_SALE | MET_HETTIE | SAW_INN;
    Business b = business(&p, INN_TRADE);
    Save own = p;
    own.inn |= OWN_INN | MENDED * 7 | INN_OPENED;
    assert(b.known && !b.owned && b.cost > INN_PRICE && b.more > 0 && innRate(&own) == b.more);
    int spent = 0;
    for (;;) {
        b = business(&own, INN_TRADE);
        if (!b.cost)
            break;
        assert(b.more > 0 && ++spent <= REPAIRS);
        for (int i = 0; i < REPAIRS; i++)
            if (!mended(&own, i) && !strcmp(repairs[i].job, b.next)) {
                own.inn |= (unsigned)MENDED << i;
                break;
            }
        assert(innRate(&own) == b.rate + b.more);
    }
    assert(spent == REPAIRS - OPENING);
    Save w = {.hp = 100, .gold = 900, .z = -5};
    for (int n = 0; n < RUNS; n++) {
        w.partnership = n;
        b = business(&w, WAGON_TRADE);
        assert(b.cost == runs[n].cost && b.rate == freightRate(&w, n) && b.rate + b.more == freightRate(&w, n + 1) && payback(&b) <= 14);
    }
    puts("PASS the money page tells the truth, and everything pays for itself inside 25 days");
}
static void page(void) {
    for (int all = 0; all < 2; all++) {
        Save p = all ? shopper() : (Save){.hp = 100, .z = -5};
        for (int k = 0; k < BUSINESSES; k++) {
            t = (Game){0};
            resume(&t, p);
            tap(SELECT);
            if (t.page != BOOK)
                tap(SELECT);
            t.bookTab = PACK;
            tap(SPRINT);
            assert(t.page == MONEY && !t.row);
            for (int i = 0; i < k; i++)
                tap(DOWN);
            assert(t.row == k);
            tap(A);
            if (all && k >= FIRST_SHOP) {
                assert(t.page == PLAY && t.pin && spotPin(&t) == business(&p, k).site);
            } else if (k == FIRST_SHOP) // Its door is in the village, for anybody to see
                assert(t.page == PLAY && spotPin(&t) == HOUSE_DOOR + SWEET_HOUSE);
            else if (t.page == MONEY) {
                assert(t.notice && !t.pin);
                tap(B);
                assert(t.page == BOOK && t.bookTab == PACK);
            }
            assert(t.p.gold == p.gold && valid(&t.p));
        }
    }
    puts("PASS the money page opens from the pack, and points the way to all eight");
}
// Exercise each live A handler. These are local transaction fixtures, not
// starting profiles. The walks supply the prerequisites and actual arrivals.
static void unopened(void) {
    static const struct { int site, coins, item, count; } stash[] = {
        {CHEST, 12, SUN_TEA, 2},
        {WEST_CHEST, 18, SKY_GLASS, 2}, {EAST_CHEST, 26, NECTAR, 1},
        {HOLLOW_STUMP, 20, SKY_GLASS, 2}, {LOST_CART, 30, NECTAR, 1},
        {COURT_CHEST, 22, SKY_GLASS, 1}, {ISLET_CHEST, 28, NECTAR, 1},
        {CLINKER_CHEST, 25, SKY_GLASS, 2}, {TOOL_CHEST, 35, NECTAR, 1},
        {DARK_NICHE, 20, SKY_GLASS, 1}, {LANTERN_CHEST, 30, SKY_GLASS, 2},
        {BLANKET_CHEST, 40, NECTAR, 1}, {SHELL_CHEST, 40, SKY_GLASS, 2},
        {FRAME_CHEST, 50, NECTAR, 1}, {POLISH_CHEST, 45, SKY_GLASS, 2},
        {HELMET_CHEST, 55, NECTAR, 1}, {CELLAR_CASK, 30, NECTAR, 1},
        {OLD_SLED, 35, NECTAR, 1}, {PLUG_CHEST, 45, SKY_GLASS, 2},
        {LOST_CHEST, 45, SKY_GLASS, 2}, {CLOAK_BOX, 50, SKY_GLASS, 2},
        {BUTTON_TIN, 55, SKY_GLASS, 2}, {HUSH_JAR, 60, SKY_GLASS, 2},
        {SLEDGE_CHEST, 60, SKY_GLASS, 3}, {GULLY_CHEST, 45, SKY_GLASS, 2},
        {HOLLOW_FIND, 25, COMB, 1}, {HOLLOW_FIND + 1, 30, SKY_GLASS, 2},
        {HOLLOW_FIND + 2, 30, NECTAR, 1}, {HOLLOW_FIND + 3, 35, SKY_GLASS, 2},
    };
    for (int i = 0; i < COUNT(stash); ++i) {
        int id = stash[i].site, item = stash[i].item, count = stash[i].count;
        int exact = 9999 - stash[i].coins;
        for (int route = 0; route < 3; ++route) {
            int gold = route == 0 ? 9999 : route == 1 ? exact + 1 : exact;
            int held = route == 2 ? 100 - count : 0;
            t = (Game){.page = PLAY, .p = {.area = sites[id].area, .hp = 100,
                                           .gold = gold, .deep = KNOWS_GLOW}};
            assert(changeStock(&t.p, item, held));
            interact(&t, id);
            if (t.page != TALK || t.p.gold != gold || stock(&t.p, item) != held || t.p.xp ||
                !strstr(t.msg, route == 2 ? "bag" : "purse")) {
                fprintf(stderr, "Partial treasure at %s, %d coins left, %s\n", sites[id].name, t.p.gold, t.msg);
                abort();
            }
            t.p.gold = exact;
            if (held)
                assert(changeStock(&t.p, item, -1));
            int before = stock(&t.p, item);
            t.page = PLAY;
            t.save = 0;
            interact(&t, id);
            assert(t.save && t.p.gold == 9999 && stock(&t.p, item) == before + count);
            int xp = t.p.xp;
            t.p.gold = 0;
            assert(changeStock(&t.p, item, -count));
            t.page = PLAY;
            interact(&t, id);
            assert(!t.p.gold && t.p.xp == xp && stock(&t.p, item) == before);
        }
    }
    printf("PASS %d finds, full pack, full purse, one short, exact fit and return\n", (int)COUNT(stash));
}
static void lastCoin(void) {
    assert(MAX_COINS == 9999 && MAX_XP == 99999);
    static const int prices[] = {INT_MIN, -1, 0, 1, 3, 35, 80, 90, 100, 120, 9999, INT_MAX};
    for (int start = 0; start <= MAX_COINS; ++start)
        for (int i = 0; i < COUNT(prices); ++i) {
            int ask = prices[i];
            int paid = ask < 0 ? 0 : ask > 9999 - start ? 9999 - start : ask;
            Save p = {.gold = start, .xp = 10001};
            assert(gainCoins(&p, ask) == paid && p.gold == start + paid && p.xp == 10001);
            assert(gainCoins(&p, INT_MAX) == 9999 - start - paid && p.gold == 9999);
        }
    t = (Game){.page = PLAY, .p = {.gold = 9998}};
    coinNotice(&t, 100, "A song for everyone");
    assert(t.p.gold == MAX_COINS && !strcmp(t.msg, "A song for everyone    +1 coin"));
    coinNotice(&t, 80, "Another song");
    assert(!strcmp(t.msg, "Another song    Purse full") && t.p.gold == MAX_COINS);
    puts("PASS every purse from empty to full, split payments and accurate notices");
}

static void forABloom(void) {
    for (int room = 0; room <= 11; ++room) {
        Save p = shopper();
        p.gold = MAX_COINS - room;
        p.herbs = 1;
        p.tracked = Q_LAMP;
        resume(&t, p);
        Site len = liveSite(&t, SHEPHERD);
        t.p.x = len.x;
        t.p.z = len.z - .95f;
        t.p.yaw = 0;
        assert(nearest(&t) == SHEPHERD);
        tap(A);
        char text[72];
        int paid = room < 10 ? room : 10;
        assert(t.page == TALK && !t.p.herbs && t.p.flags & FAVOR);
        assert(t.p.gold == p.gold + paid && t.receipt.coins == paid && t.receipt.xp == 20);
        assert(talkReceipt(&t, text, sizeof text));
        assert(!!strstr(text, "Purse full") == (room < 10));
        if (room == 1)
            assert(!strcmp(text, "+20 XP   +1 coin   Purse full"));
        if (!room)
            assert(!strcmp(text, "+20 XP   Purse full"));
        tap(B);
        assert(t.page == PLAY && !talkReceipt(&t, text, sizeof text));
        tap(A);
        assert(t.page == TALK && !talkReceipt(&t, text, sizeof text));
        assert(t.p.gold == p.gold + paid && t.p.xp == 20);
    }
}
void moneyChecks(void) {
    forABloom();
    lastCoin();
    unopened();
    eachAlone();
    backPay();
    honest();
    page();
}
