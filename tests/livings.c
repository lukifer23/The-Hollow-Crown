#include "pilot.h"
#include "market.h"
#include "earnings.h"
#include "trades.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// Ten travelers, ten travel days each, one way of living apiece. Every price,
// rate, limit and morning is the game's own. Who works how hard is ours: two
// jobs a day, four beds, one supper, one order. Nobody played these.
enum { DAYS = 10, JOBS_A_DAY = 2 };
enum { NEWCOMER, PEACEFUL, FISHER, GROWER, PROSPECTOR, COOK, INVESTOR, OWNER, HOARDER, SPENDER, LIVINGS };
static const char *const name[LIVINGS] = {"beginner", "peaceful", "fisher", "grower", "prospector", "cook", "investor", "owner", "hoarder", "spender"};
static Game t;
typedef struct {
    int work, shops, spent, missed, short_; // Coins. Days with nothing in reach to buy
} Sum;

static int waiting(const Save *p) {
    int sum = 0;
    for (int k = 0; k < BUSINESSES; ++k)
        sum += business(p, k).waiting;
    return sum;
}
// The board's own slips and the board's own pay
static int jobsToday(Save *p, bool peaceful) {
    int coins = 0, done = 0;
    for (int slot = 0; slot < JOB_SLOTS && done < JOBS_A_DAY; ++slot) {
        int id = offeredJob(p, slot);
        if (id && jobOpen(p, id) && !(peaceful && slot == HUNT))
            coins += jobPay(p, slot, id, commissionAt(id) ? commissionAt(id)->right[jobVariant(p, slot)] : 0), ++done;
    }
    return coins;
}
// Dearest seed that grows overnight in the rows it likes
static int gardenToday(Save *p) {
    memset(&t, 0, sizeof t);
    resume(&t, *p);
    int before = t.p.gold;
    for (int bed = 0; bed < PLOTS; ++bed) {
        if (bedReady(&t.p, bed))
            clubVisit(&t, PLOT + bed);
        if (!bedCrop(bedAt(t.p.patch, bed))) {
            t.p.gold -= crops[GOURD].seed;
            t.p.patch |= (unsigned)GOURD << BED_BITS * bed;
        }
        if (!(bedAt(t.p.patch, bed) & WET))
            clubVisit(&t, PLOT + bed);
    }
    int coins = barrowWorth(&t.p);
    t.p.barrow &= ~0u << WALKED;
    t.p.gold += coins;
    *p = safeProfile(&t);
    return p->gold - before;
}
static int sellAll(Save *p, int good, int price) {
    int n = stock(p, good), coins = n * price;
    assert(n && changeStock(p, good, -n));
    p->gold += coins;
    return coins;
}
static int priceAt(int stall, int good) {
    for (int i = 0; i < stalls[stall].count; ++i)
        if (stalls[stall].deals[i].item == good)
            return stalls[stall].deals[i].coins;
    assert(!"Nobody buys that");
    return 0;
}
// Six bites is one good morning at the water. Six rocks is all there are.
static int catchToday(Save *p) {
    changeStock(p, TROUT, 6);
    return sellAll(p, TROUT, priceAt(SELL, TROUT));
}
static int rocksToday(Save *p) {
    memset(&t, 0, sizeof t);
    int glass = 0;
    for (int k = 0; k < ROCKS_HERE; ++k)
        if (hollowAt(p, k) % 3) // Two in three, for somebody who's getting good at it
            ++glass;
    if (!glass)
        return 0;
    changeStock(p, SKY_GLASS, glass);
    return sellAll(p, SKY_GLASS, priceAt(SELL, SKY_GLASS));
}
// The order of the day. The ingredients come out of the same morning's work.
static int orderPays(Save *p) {
    int coins = dishes[orderToday(p, NULL)].coins;
    p->gold += coins;
    return coins;
}
static void travelDay(Save *p) {
    memset(&t, 0, sizeof t);
    resume(&t, *p);
    for (int i = 0; i < DAY_TICKS; ++i)
        serveCustomers(&t, true);
    *p = safeProfile(&t);
    passTime(p, DAY_TICKS);
}
// Never more than the purse holds. The rest stays where it was.
static int emptyTills(Save *p) {
    int got = 0;
    for (int k = 0; k < BUSINESSES; ++k) {
        int n = canCollect(p, business(p, k).waiting);
        int *till = k == WAGON_TRADE ? &p->till : k == INN_TRADE ? &p->innTill : tradeTill(p, k - FIRST_SHOP);
        *till -= n * DAY_TICKS;
        p->gold += n;
        got += n;
    }
    return got;
}
// Whatever pays for itself soonest and can be paid for today
static bool buyBest(Save *p, int *spent) {
    int best = -1;
    for (int k = FIRST_SHOP; k < BUSINESSES; ++k) {
        Business b = business(p, k), was = best < 0 ? b : business(p, best);
        if (b.cost && b.cost <= p->gold && (best < 0 || payback(&b) < payback(&was)))
            best = k;
    }
    if (best < 0)
        return false;
    int cost = business(p, best).cost;
    p->gold -= cost;
    *spent += cost;
    buyShare(p, best - FIRST_SHOP);
    return true;
}
static int allThereIs(void) {
    int sum = INN_PRICE + spendToDate(RUNS);
    for (int k = 0; k < REPAIRS; ++k)
        sum += repairs[k].coins;
    for (int k = 0; k < COTTAGE_WORKS; ++k)
        sum += cottageWorks[k].price;
    for (int k = 0; k < FINERY_COUNT; ++k)
        sum += finery[k].price;
    for (int k = 0; k < TRADES_OPEN; ++k)
        for (int n = 0; n < SHOP_PARTS; ++n)
            sum += counters[k].parts[n].price;
    return sum;
}

// The cheapest anybody can ever get one of each thing for coins, however they
// go about it. Then what's paid for it. A chain that ends in a profit could be
// walked round forever.
void noCoinMill(void) {
    enum { DEAR = 9999, THINGS = 64 };
    int cost[THINGS];
    for (int i = 0; i < THINGS; ++i)
        cost[i] = DEAR;
    for (int i = 0; i < stalls[BUY].count; ++i)
        cost[stalls[BUY].deals[i].item] = -stalls[BUY].deals[i].coins;
    for (int k = 0; k < RUNS; ++k) { // With the order filled, so a coin off
        int good = runs[k].offer.item, price = -runs[k].offer.coins - 1;
        assert(good > 0 && good < THINGS);
        cost[good] = price < cost[good] ? price : cost[good];
    }
    const Deal *made[24] = {&rackTrade};
    int n = 1;
    for (int i = 0; i < stalls[KITCHEN].count; ++i)
        made[n++] = stalls[KITCHEN].deals + i;
    assert(n < COUNT(made));
    for (int again = 0; again < n; ++again)
        for (int i = 0; i < n; ++i) {
            int sum = -made[i]->coins;
            for (int k = 0; k < COUNT(made[i]->needs); ++k)
                if (made[i]->needs[k].count)
                    sum += cost[made[i]->needs[k].item] * made[i]->needs[k].count;
            if (made[i]->item && sum < cost[made[i]->item])
                cost[made[i]->item] = sum;
        }
    int sold = 0;
    for (int i = 0; i < stalls[SELL].count; ++i) {
        const Deal *d = stalls[SELL].deals + i;
        if (cost[d->item] < DEAR)
            printf("%s costs %d at the very least and sells for %d\n", item(d->item)->name, cost[d->item], d->coins), ++sold;
        assert(cost[d->item] > d->coins);
    }
    printf("PASS %d things that can be bought or made, and no way round at a profit\n", sold);
}

void livingsTable(void) {
    noCoinMill();
    int total = allThereIs(), kept[LIVINGS], missed[LIVINGS];
    puts("living,days,work,shops,spent,missed,purse,waiting,rate");
    for (int who = 0; who < LIVINGS; ++who) {
        Save p = shopper();
        p.gold = 0;
        p.club = IN_CLUB;
        p.pot |= BOOKS_RIGHT;
        if (who >= OWNER) {
            for (int k = 0; k < TRADES_OPEN; ++k)
                for (int n = 0; n < SHOP_PARTS; ++n)
                    buyShare(&p, k);
            p.amber = amberHousehold();
            p.partnership = RUNS;
            p.inn = READ_SALE | MET_HETTIE | SAW_INN | OWN_INN | (MENDED * ((1u << REPAIRS) - 1)) | INN_OPENED | HIRED_BRAM | HIRED_FIG;
        }
        if (who == GROWER)
            p.gold = PLOTS * crops[GOURD].seed; // Burdock pays five to join
        assert(valid(&p));
        Sum sum = {0};
        int start = p.gold;
        for (int day = 0; day < DAYS; ++day) {
            int before = waiting(&p) + coinsEachDay(&p), coins = 0;
            switch (who) {
            case NEWCOMER: case INVESTOR: coins = jobsToday(&p, false), p.gold += coins; break;
            case PEACEFUL: coins = jobsToday(&p, true), p.gold += coins; break;
            case FISHER: coins = catchToday(&p); break;
            case GROWER: coins = gardenToday(&p); break;
            case PROSPECTOR: coins = rocksToday(&p); break;
            case COOK: coins = orderPays(&p); break;
            }
            sum.work += coins;
            while (who == INVESTOR && buyBest(&p, &sum.spent))
                ;
            before = waiting(&p) + coinsEachDay(&p);
            travelDay(&p);
            sum.missed += before - waiting(&p);
            if (who != HOARDER)
                sum.shops += emptyTills(&p);
            if (who == SPENDER) { // Every coin, every day, until there's nothing left to want
                int most = total - sum.spent, n = p.gold < most ? p.gold : most;
                p.gold -= n;
                sum.spent += n;
            }
            assert(valid(&p) && p.gold == start + sum.work + sum.shops - sum.spent);
        }
        kept[who] = p.gold + sum.spent + waiting(&p);
        missed[who] = sum.missed;
        printf("%s,%d,%d,%d,%d,%d,%d,%d,%d\n", name[who], DAYS, sum.work, sum.shops, sum.spent, sum.missed, p.gold, waiting(&p), coinsEachDay(&p));
    }
    // The hoarder loses two days in ten and nothing else. Nobody else loses a coin.
    for (int who = 0; who < LIVINGS; ++who)
        assert(!missed[who] == (who != HOARDER) && kept[who] > 0);
    printf("Everything there is to buy costs %d\n", total);
}
