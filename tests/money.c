#include "pilot.h"
#include <assert.h>
#include <stdio.h>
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
void moneyChecks(void) {
    eachAlone();
    backPay();
    honest();
    page();
}
