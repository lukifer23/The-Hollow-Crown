#include "pilot.h"
#include "earnings.h"
#include "market.h"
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
    assert(t.p.gold == MAX_COINS && !strcmp(t.msg, "A song for everyone   +1/100  Purse full"));
    assert(t.receipt.purseFull);
    coinNotice(&t, 80, "Another song");
    assert(!strcmp(t.msg, "Another song    Purse full") && t.p.gold == MAX_COINS);
    puts("PASS every purse from empty to full, split payments and accurate notices");
}

// Just enough, one short, nothing and everything between. Keep the
// home and the light even when the traveler can't accept every coin.
static void giftsAtHome(void) {
    for (int lamp = 0; lamp <= 1; lamp++) {
        int amount = lamp ? 18 : 35, flag = lamp ? BEACON : PAID, id = lamp ? LANTERN : KEEPER;
        for (int room = 0; room <= amount + 1; room++) {
            Save p = shopper();
            p.gold = MAX_COINS - room;
            p.flags = lamp ? FAVOR | REED : ARMED | PRINTS | WOOD | BOSS | HATCH | HEARD;
            p.herbs = lamp ? 2 : 0;
            p.puzzle = lamp ? 0 : 3;
            p.weapon = lamp ? 0 : SWORD;
            p.tracked = lamp ? Q_LAMP : Q_BELL;
            assert(valid(&p));
            resume(&t, p);
            interact(&t, id);
            assert(t.page == TALK && (t.p.flags & flag) && !t.p.herbs);
            assert(t.p.gold == p.gold + (room < amount ? room : amount) && t.p.xp == 40);
            assert(!!strstr(t.msg, lamp ? "18 coins" : "35 coins") == (room >= amount));
            assert(strstr(t.msg, lamp ? "heals" : "cottage") && t.receipt.purseFull == (room < amount));
            assert(valid(&t.p));
            p = t.p;
            resume(&t, p);
            interact(&t, id);
            assert(t.p.gold == p.gold && t.p.xp == p.xp);
        }
    }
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
        assert(!!strstr(t.msg, "Ten coins for") == (room >= 10) && strstr(t.msg, "Reed"));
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

// Try every possible bundle of repairs instead of reusing the book's
// cheapest-first choice. One short for each item outside the ready set.
static void estimateChecks(void) {
    int quotes = 0, ways = 0;
    for (int i = 0; i < REPAIRS; ++i)
        for (int j = 0; j < i; ++j)
            assert(repairs[i].goods.item != repairs[j].goods.item);
    const int combinations = 1 << REPAIRS;
    for (int made = -1; made < combinations; ++made) {
        int done = made < 0 ? 0 : made, n = __builtin_popcount((unsigned)done);
        int jobs = n < OPENING ? OPENING - n : n < REPAIRS;
        for (int goods = 0; goods < combinations; ++goods) {
            Save p = shopper();
            p.inn = READ_SALE | MET_HETTIE | SAW_INN | (made >= 0 ? OWN_INN : 0) |
                    (unsigned)done * MENDED | (n >= OPENING ? INN_OPENED : 0);
            for (int k = 0; k < REPAIRS; ++k) {
                int have = repairs[k].goods.count - !(goods & (1 << k));
                if (have)
                    assert(changeStock(&p, repairs[k].goods.item, have));
            }
            assert(valid(&p));
            Business b = business(&p, INN_TRADE);
            for (int pack = 0; pack <= 1; ++pack) {
                InnPlan plan = innPlan(&p, pack);
                int best = INT_MAX, including = INT_MAX;
                for (int mask = 0; mask < combinations; ++mask) {
                    if ((done & mask) || __builtin_popcount((unsigned)mask) != jobs)
                        continue;
                    int total = made < 0 ? INN_PRICE : 0;
                    for (int k = 0; k < REPAIRS; ++k)
                        if ((mask & (1 << k)) && !(pack && (goods & (1 << k))))
                            total += repairs[k].coins;
                    if (total < best)
                        best = total;
                    if (plan.first >= 0 && (mask & (1 << plan.first)) && total < including)
                        including = total;
                }
                assert(jobs == plan.jobs && best == plan.coins && plan.coins <= b.cost);
                assert(jobs ? including == best : plan.first == -1);
                assert(pack || (plan.coins == b.cost && plan.more == b.more));
                assert(plan.more == (jobs ? (n < OPENING ? 6 : 2) : 0));
                ++quotes;
            }
            if (n == REPAIRS)
                continue;
            InnPlan plan = innPlan(&p, true);
            p.gold = plan.coins;
            resume(&t, p);
            openMoney(&t);
            tap(DOWN);
            tap(Y);
            assert(t.page == MONEY && t.money.details && !t.pin);
            tap(B);
            assert(t.page == MONEY && !t.money.details && t.row == INN_TRADE && !t.pin);
            tap(Y);
            if (n >= OPENING) {
                assert(t.money.repair == -1);
                tap(X);
            }
            if (made >= 0) {
                int seen = 0;
                for (int step = 0; step < REPAIRS - n; ++step) {
                    assert(t.money.repair >= 0 && t.money.repair < REPAIRS);
                    int bit = 1 << t.money.repair;
                    assert(!((done | seen) & bit) && !t.pin && t.page == MONEY);
                    seen |= bit;
                    tap(DOWN);
                }
                assert((seen | done) == combinations - 1 && t.money.repair == plan.first);
            }
            tap(A);
            int target = made < 0 ? SALE_BOARD : repairs[plan.first].site;
            assert(t.page == PLAY && spotPin(&t) == target);
            Save pin = safeProfile(&t);
            assert(valid(&pin));
            if (made >= 0) {
                assert(pin.followArea == sites[target].area + 1 && pin.followRepair == (unsigned)plan.first + 1);
                resume(&t, pin);
                assert(spotPin(&t) == target && safeProfile(&t).followRepair == pin.followRepair);
                Save bad = pin;
                bad.followArea = 0;
                assert(!valid(&bad));
                bad = pin;
                bad.followRepair = REPAIRS + 1;
                assert(!valid(&bad));
                bad = pin;
                bad.followNotice = 1;
                assert(!valid(&bad));
                bad = pin;
                bad.inn |= (unsigned)MENDED << plan.first;
                if (mendedCount(&bad) >= OPENING)
                    bad.inn |= INN_OPENED;
                assert(!valid(&bad));
                bad.followRepair = 0;
                assert(valid(&bad));
            } else
                assert(!pin.followRepair);
            assert(t.p.gold == p.gold && t.p.inn == p.inn && t.p.tracked == p.tracked);
            for (int k = 0; k < REPAIRS; ++k)
                assert(stock(&t.p, repairs[k].goods.item) == stock(&p, repairs[k].goods.item));
            ++ways;
        }
    }
    assert(quotes == 2 * combinations * (combinations + 1) && ways == combinations * combinations);
    printf("PASS %d inn estimates and %d pins for the sale board or a repair\n", quotes, ways);
}

// Three collection desks, eight businesses. A day fraction is real
// income. Keep it even if only the very last coin will fit.
static int *balance(Save *p, int k) {
    return k == WAGON_TRADE ? &p->till : k == INN_TRADE ? &p->innTill : tradeTill(p, k - FIRST_SHOP);
}
static void openJar(int k) {
    if (k == WAGON_TRADE)
        openFreight(&t);
    else if (k == INN_TRADE)
        interact(&t, INN_DESK);
    else {
        openCounter(&t, k - FIRST_SHOP);
        tap(UP);
        assert(t.row == SWEET_ROWS - 1);
    }
    assert(t.page == (k == WAGON_TRADE ? WAYBILL : k == INN_TRADE ? INN_BOOK : SWEET_COUNTER));
}
static void purseAndJars(void) {
    Save p = shopper();
    p.inn = READ_SALE | MET_HETTIE | SAW_INN | OWN_INN | MENDED * 7 | INN_OPENED;
    p.amber = amberHousehold();
    p.partnership = 1;
    for (int i = 0; i < TRADES_OPEN; i++)
        buyShare(&p, i);
    p.pot |= BOOKS_RIGHT;
    assert(valid(&p));
    int attempts = 0;
    for (int k = 0; k < BUSINESSES; k++) {
        Business b = business(&p, k);
        assert(b.owned && b.rate && b.most >= 3);
        int jar[] = {0, DAY_TICKS - 1, DAY_TICKS, 3 * DAY_TICKS + 17, b.most * DAY_TICKS};
        int room[] = {0, 1, 2, b.most, MAX_COINS};
        for (int i = 0; i < COUNT(jar); i++)
            for (int j = 0; j < COUNT(room); j++) {
                Save start = p;
                start.gold = MAX_COINS - room[j];
                *balance(&start, k) = jar[i];
                assert(valid(&start));
                resume(&t, start);
                Business quote = business(&t.p, k);
                int take = jar[i] / DAY_TICKS;
                if (take > room[j])
                    take = room[j];
                assert(quote.waiting == jar[i] / DAY_TICKS && canCollect(&start, quote.waiting) == take);
                openJar(k);
                if (t.page == SWEET_COUNTER)
                    assert(strstr(counterPrompt(&t, quote.waiting), take ? "Collect" : "Check"));
                assert(t.p.gold == start.gold && *balance(&t.p, k) == jar[i]);
                tap(A);
                int keep = jar[i] - take * DAY_TICKS;
                assert(t.p.gold == start.gold + take && *balance(&t.p, k) == keep);
                Save back = safeProfile(&t);
                assert(valid(&back));
                resume(&t, back);
                openJar(k);
                if (t.page == SWEET_COUNTER)
                    assert(strstr(counterPrompt(&t, keep / DAY_TICKS), "Check"));
                tap(A);
                assert(t.p.gold == start.gold + take && *balance(&t.p, k) == keep);
                for (int other = 0; other < BUSINESSES; other++)
                    assert(other == k || !*balance(&t.p, other));
                ++attempts;
            }
    }
    printf("PASS %d purse limits and fractional balances across all eight desks, no second claim\n", attempts);
}

// A visit from the pack is only a look, even with coins waiting.
void readAccount(int k, const char *picture) {
    int gold = g.p.gold, pin = g.pin, tracked = g.p.tracked;
    assert(g.page == PLAY);
    press(SELECT);
    for (int i = 0; i < 16 && g.bookTab != PACK; ++i)
        press(R);
    assert(g.page == BOOK && g.bookTab == PACK);
    press(SPRINT);
    for (int i = 0; i < k; ++i)
        press(DOWN);
    assert(g.page == MONEY && g.row == k && !g.money.details && business(&g.p, k).known);
    int held = *balance(&g.p, k);
    press(Y);
    assert(g.page == MONEY && g.row == k && g.money.details);
    mark(picture);
    press(B);
    assert(g.page == MONEY && g.row == k && !g.money.details && *balance(&g.p, k) == held);
    press(SELECT);
    assert(g.page == PLAY && g.p.gold == gold && g.pin == pin && g.p.tracked == tracked);
}

static void directionsForPay(Save back) {
    for (int i = 0; i < 2; ++i) {
        int person = i ? BURDOCK : FATHOM;
        unsigned key = i ? R : L;
        Save p = back;
        p.tracked = Q_BELL;
        resume(&t, p);
        followSpot(&t, HEALER);
        int pin = t.pin;
        openMoney(&t);
        tap(key);
        assert(t.page == MONEY && t.pin == pin && strstr(t.msg, "Purse full"));
        --t.p.gold;
        tap(L | R);
        assert(t.page == MONEY && t.pin == pin);
        tap(key);
        assert(t.page == PLAY && spotPin(&t) == person && siteStands(&t, person));
        assert(t.p.tracked == Q_BELL && t.p.fishPay == 3 && t.p.clubPay == 5);
        assert(t.p.gold == MAX_COINS - 1 && goal(&t)->site == person);
        Save saved = safeProfile(&t);
        assert(valid(&saved));
        resume(&t, saved);
        assert(t.p.tracked == Q_BELL && t.p.gold == MAX_COINS - 1);
        assert(t.p.fishPay == 3 && t.p.clubPay == 5);
        if (i)
            assert(clubVisit(&t, person) && t.p.clubPay == 4 && t.p.fishPay == 3);
        else
            assert(tackleVisit(&t, person) && t.p.fishPay == 2 && t.p.clubPay == 5);
        assert(t.p.gold == MAX_COINS && valid(&t.p));
    }
}

// First catch and club dues both arrive without a chance to make
// room. Having spent a few coins, return to each keeper separately.
static void collectLater(void) {
    Save p = shopper();
    p.gold = MAX_COINS - 1;
    p.tackle = MET_FATHOM;
    resume(&t, p);
    t.rod.kind = OLD_FISH;
    t.rod.size = fishes[OLD_FISH].low;
    landed(&t);
    assert(t.p.gold == MAX_COINS && t.rod.fresh);
    assert(clubVisit(&t, BURDOCK) && t.p.club & IN_CLUB);
    Save back = safeProfile(&t);
    assert(valid(&back));
    assert(back.fishPay == 3 && back.clubPay == 5);
    directionsForPay(back);
    Save bad = back;
    bad.fishPay = 5;
    assert(!valid(&bad));
    bad = back;
    bad.clubPay = 6;
    assert(!valid(&bad));
    back.gold -= 10;
    resume(&t, back);
    int start = t.p.gold;
    tackleVisit(&t, FATHOM);
    int fish = t.p.gold - start;
    clubVisit(&t, BURDOCK);
    int club = t.p.gold - start - fish;
    assert(fish == 3 && club == 5 && !t.p.fishPay && !t.p.clubPay);
    resume(&t, safeProfile(&t));
    tackleVisit(&t, FATHOM);
    clubVisit(&t, BURDOCK);
    assert(t.p.gold == start + 8);
    openMoney(&t);
    int pin = t.pin;
    tap(R);
    tap(L);
    assert(t.page == MONEY && t.pin == pin);
    puts("PASS Fathom and Burdock return the missing three and five coins once");
}

// Compare each offer with the actual confirmation and the rate afterward.
// The household starts with introductions only, then acquires every share.
// The same twenty-three purchases, but two collection habits. Count
// travel ticks, not rests or time at the counter. Reload between desks.
static void tenDays(Save start, int daily) {
    start.inn = READ_SALE | MET_HETTIE | SAW_INN | OWN_INN | (MENDED * ((1u << REPAIRS) - 1)) |
                INN_OPENED | HIRED_BRAM | HIRED_FIG;
    start.innLarder = 3 * DAY_TICKS;
    assert(valid(&start) && !start.gold && innGuests(&start) == 8 && innWages(&start) == 4);
    for (int often = 0; often < 2; ++often) {
        Save p = start;
        int earned = 0, missed = 0, inn = 0, wages = 0, suppersSold = 0;
        int held[BUSINESSES] = {0};
        for (int day = 0; day < 10; ++day) {
            int dinner = day < 3 ? 8 : 0;
            int net = 16 + dinner - 4;
            assert(coinsEachDay(&p) == daily + net);
            inn += net;
            wages += 4;
            suppersSold += dinner;
            earned += daily + net;
            resume(&t, p);
            for (int i = 0; i < DAY_TICKS; ++i)
                serveCustomers(&t, true);
            p = safeProfile(&t);
            assert(valid(&p) && p.innLarder == (day < 3 ? (2 - day) * DAY_TICKS : 0));
            for (int k = 0; k < BUSINESSES; ++k) {
                Business b = business(&p, k);
                held[k] += k == INN_TRADE ? net : b.rate;
                if (held[k] > b.most) {
                    missed += held[k] - b.most;
                    held[k] = b.most;
                }
                assert(*balance(&p, k) == held[k] * DAY_TICKS && b.waiting == held[k]);
                if (!often && day < 9)
                    continue;
                resume(&t, p);
                openJar(k);
                tap(A);
                assert(t.p.gold == p.gold + held[k] && !*balance(&t.p, k));
                held[k] = 0;
                p = safeProfile(&t);
                assert(valid(&p));
            }
        }
        assert(earned == p.gold + missed && (often ? !missed : missed > 0));
        printf("PASS ten travel days, collect %s. Net quoted %d, collected %d, missed %d. "
               "Inn gross %d incl %d suppers, wages %d, net %d before supplies\n",
               often ? "daily" : "once", earned, p.gold, missed, inn + wages, suppersSold, wages, inn);
    }
}

static void offers(void) {
    Save p = shopper();
    p.amber = amberHousehold();
    p.pot |= BOOKS_RIGHT;
    int costs = 0, offers = 0, daily = 0, first = 0, firstRate = 0;
    for (int k = 0; k < BUSINESSES; k++) {
        if (k == INN_TRADE)
            continue; // The keys and all five payments use a different confirmation.
        Business b = business(&p, k);
        assert(!b.owned && b.known);
        first += b.cost;
        firstRate += b.more;
        for (int level = 0; level < b.all; level++) {
            assert(b.cost && b.steps == level && b.rate + b.more > b.rate);
            for (int shortBy = 1; shortBy >= 0; shortBy--) {
                p.gold = b.cost - shortBy;
                resume(&t, p);
                if (k == WAGON_TRADE) {
                    openFreight(&t);
                    tap(X);
                    tap(RIGHT);
                    tap(B);
                    tap(X);
                    tap(RIGHT);
                } else {
                    openCounter(&t, k - FIRST_SHOP);
                    tap(UP);
                    tap(UP);
                    assert(t.row == SWEETS);
                    assert(strstr(counterPrompt(&t, 0), shortBy ? "Check" : "Review cost"));
                    tap(A);
                    if (!shortBy) {
                        assert(t.household.sure && strstr(counterPrompt(&t, 0), "Yes, pay"));
                        tap(B);
                        assert(!t.household.sure);
                        tap(A);
                    }
                }
                assert(t.p.gold == p.gold && business(&t.p, k).steps == level);
                tap(A);
                if (t.page == SWEET_COUNTER && !shortBy && level + 1 == b.all) {
                    assert(strstr(counterPrompt(&t, 0), "Ask"));
                    int paid = t.p.gold;
                    tap(A);
                    assert(t.p.gold == paid && !t.household.sure);
                }
                Business changed = business(&t.p, k);
                if (shortBy) {
                    assert(t.notice && t.p.gold == p.gold && changed.steps == level && changed.rate == b.rate);
                } else {
                    assert(!t.p.gold && changed.steps == level + 1 && changed.rate == b.rate + b.more);
                    assert(payback(&b) * b.more >= b.cost && (payback(&b) - 1) * b.more < b.cost);
                    printf("Stake %d step %d costs %d adds %d payback %d travel days\n",
                           k, level + 1, b.cost, b.more, payback(&b));
                    daily += b.more;
                    costs += b.cost;
                    ++offers;
                    p = safeProfile(&t);
                    assert(valid(&p));
                    resume(&t, p);
                    b = business(&t.p, k);
                    assert(b.steps == level + 1 && b.rate == changed.rate);
                }
            }
        }
        assert(!b.cost && !b.more && !b.next);
    }
    assert(offers == TRADES_OPEN * SHOP_PARTS + RUNS && coinsEachDay(&p) == daily);
    tenDays(p, daily);
    // One travel day of customers. No bonus from a reload followed by a
    // long idle. Having a full purse leaves all the takings in place.
    p.gold = MAX_COINS;
    resume(&t, p);
    for (int i = 0; i < DAY_TICKS; ++i)
        serveCustomers(&t, true);
    Save day = safeProfile(&t);
    assert(valid(&day));
    resume(&t, day);
    for (int i = 0; i < 1201; ++i)
        serveCustomers(&t, false);
    for (int k = 0; k < BUSINESSES; k++) {
        Business b = business(&t.p, k);
        assert(*balance(&t.p, k) == b.rate * DAY_TICKS && b.waiting == b.rate);
    }
    assert(t.p.gold == MAX_COINS);
    printf("PASS %d shares and wagon runs through refusal, cancel, exact price, reload and a travel day. "
           "First stakes %d for %d a day, all %d for %d before meals or cargo\n",
           offers, first, firstRate, costs, daily);
}

// Follow a working relationship over both orders of introduction and
// both endings. A rest advances the local day. Only travel fills the jar.
static void basketByTheDoor(Save noon, Save dusk) {
    const Site *door = sites + callDoor(UPSIDE_BAKERY);
    for (int night = 0; night < 2; night++) {
        Save p = night ? dusk : noon;
        p.knock |= ENTERED_BOUGH;
        p.area = door->area;
        p.x = door->x;
        p.z = door->z;
        resume(&t, p);
        assert(p.area == BELLBOUGH && valid(&p));
        assert(t.page == PLAY);
        t.poseTime = 0;
        int peals = 0;
        for (int j = 0; j < 2 * BASKET_TICKS; ++j) {
            step(&t, (Cmd){0});
            if (t.sound == TONE_MIDDLE) {
                assert(t.poseTime % BASKET_TICKS == BASKET_LOW);
                ++peals;
            }
        }
        assert(peals == (night ? 0 : 2) && t.p.gold == p.gold && t.p.xp == p.xp);
        t.poseTime = BASKET_LOW;
        t.sound = SPLASH;
        basketBell(&t);
        assert(t.sound == SPLASH);
        t.sound = 0;
        t.fight.conflict = 1;
        basketBell(&t);
        assert(!t.sound);
        t.fight.conflict = 0;
        t.page = TALK;
        basketBell(&t);
        assert(!t.sound);
        t.page = PLAY;
        t.p.z = door->z - 7;
        basketBell(&t);
        assert(!t.sound);
        t.p.z = door->z;
        t.p.calls &= ~TUNE_DONE;
        basketBell(&t);
        assert(!t.sound);
    }
}

static void afterClosing(void) {
    static const int trades[] = {BOWL_TRADE, BAKERY_TRADE, QUIET_TRADE};
    static const int help[] = {KNOT_DONE, TUNE_DONE, NEWTS_TUCKED};
    static const int doors[] = {TANGLE, TWILLS_ROPES, NEWT_NURSERY};
    static const char *const friends[] = {"Nettle", "Twill", "Lull"};
    static const int days[] = {1, 3, 10, 30, 365};
    for (int i = 0; i < COUNT(trades); i++) {
        int k = trades[i], other = (i + 1) % COUNT(trades);
        Save plain = shopper();
        unsigned *book = k == QUIET_TRADE ? &plain.visits : &plain.calls;
        *book |= 1u << (doors[i] - (k == QUIET_TRADE ? FIRST_VISIT : 0));
        assert(valid(&plain));
        for (int first = 0; first < 2; first++) {
            Save p = plain;
            unsigned *entry = k == QUIET_TRADE ? &p.visits : &p.calls;
            if (first)
                *entry |= help[i];
            for (int n = 0; n < SHOP_PARTS; n++) {
                assert(!shopWork(&p, k) && valid(&p));
                buyShare(&p, k);
            }
            assert(!!shopWork(&p, k) == first);
            *entry |= help[i];
            assert(valid(&p) && !shopWork(&p, trades[other]));
            const ShopWork *morning = shopWork(&p, k);
            assert(morning && !morning->night && strstr(morning->counter, friends[i]));
            Save early = p;
            passTime(&p, 12 * 60 * MINUTE_TICKS - 1);
            assert(shopWork(&p, k) == morning);
            passTime(&p, 1);
            const ShopWork *late = shopWork(&p, k);
            if (k == BAKERY_TRADE && first)
                basketByTheDoor(early, p);
            assert(late && late->night && strstr(late->counter, friends[i]));
            assert(strcmp(morning->counter, late->counter) && strcmp(morning->neighbor, late->neighbor));
            assert(strlen(late->neighbor) < sizeof t.msg && strlen(morning->neighbor) < sizeof t.msg);
            assert(writeSave(1, &p));
            Save back;
            assert(load(1, &back) == SLOT_READY && shopWork(&back, k) == late);
            passTime(&back, 12 * 60 * MINUTE_TICKS - 1);
            assert(shopWork(&back, k) == late);
            passTime(&back, 1);
            assert(shopWork(&back, k) == morning && !*tradeTill(&back, k));
            resume(&t, back);
            for (int day = 1, next = 0; next < COUNT(days); day++) {
                if (day <= SHOP_DAYS + 1)
                    for (int tick = 0; tick < DAY_TICKS; tick++)
                        serveCustomers(&t, true);
                passTime(&t.p, DAY_TICKS);
                if (day != days[next])
                    continue;
                int waiting = tradeRate(&t.p, k) * (day < SHOP_DAYS ? day : SHOP_DAYS);
                assert(shopWork(&t.p, k) == morning && *tradeTill(&t.p, k) == waiting * DAY_TICKS);
                assert(t.p.gold == p.gold && t.p.xp == p.xp && valid(&t.p));
                next++;
            }
        }
    }
    for (int ending = 0; ending < 2; ending++) {
        Save p = beenEverywhere();
        if (ending)
            p.table ^= RETURNED_HOURS | SHARED_DAWN;
        for (int i = 0; i < COUNT(trades); i++)
            while (tradeShare(&p, trades[i]) < SHOP_PARTS)
                buyShare(&p, trades[i]);
        assert(valid(&p) && journeyDone(&p));
        for (int pick = 0; pick < SOUVENIRS; pick++) {
            Save linked = dawnAgain(&p, pick);
            assert(valid(&linked));
            for (int i = 0; i < COUNT(trades); i++)
                assert(shopWork(&p, trades[i]) && !shopWork(&linked, trades[i]));
        }
    }
    printf("PASS three neighbors, day and night, both orders, reload, 1/3/10/30/365 days, both endings and every keepsake\n");
}

void moneyChecks(void) {
    noCoinMill();
    afterClosing();
    offers();
    collectLater();
    purseAndJars();
    estimateChecks();
    giftsAtHome();
    forABloom();
    lastCoin();
    unopened();
    eachAlone();
    backPay();
    honest();
    page();
}
