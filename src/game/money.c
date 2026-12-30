#include "conversations.h"

bool inBusiness(const Save *p) {
    if (p->partnership || p->inn & INN_OPENED)
        return true;
    for (int k = 0; k < TRADES_OPEN; k++)
        if (tradeShare(p, k))
            return true;
    return false;
}
// From 0.992 to 0.997 the five far shops only paid anybody who had a wagon, an
// inn or the Sugar Mouse as well. Whoever was left out finds a full jar, once.
void settleJars(Game *g) {
    Save *p = &g->p;
    if (p->pot & BOOKS_RIGHT || p->partnership || p->inn & INN_OPENED || shopShare(p))
        return;
    bool owed = false;
    for (int k = BOWL_TRADE; k < TRADES_OPEN; k++)
        if (tradeShare(p, k) && !*tradeTill(p, k)) {
            *tradeTill(p, k) = tradeRate(p, k) * SHOP_DAYS * DAY_TICKS;
            owed = true;
        }
    for (int k = BOWL_TRADE; k < TRADES_OPEN; k++)
        if (tradeShare(p, k))
            p->pot |= BOOKS_RIGHT; // Once, whether or not anything was owed
    if (!owed)
        return;
    note(g, "Your shop owed you coins! Your jar's full.");
    g->save = 1;
}

static const int keeper[TRADES_OPEN] = {DILLY, BRIM, MADDER, POP, NIBBLE, FUDGE};

// An owner can serve you during a greeting. Keep the conversation
// local to the shop. Questions, visits and scenes own their own keys.
int counterOffer(const Game *g) {
    if (g->page != TALK || g->stories.mode)
        return -1;
    for (int trade = 0; trade < TRADES_OPEN; trade++)
        if (keeper[trade] == g->dialog && g->p.area == sites[g->dialog].area)
            return trade;
    return -1;
}

static Business wagon(const Save *p) {
    int n = p->partnership;
    Business b = {.name = "The Amber Caravan", .place = "Brindlewick", .steps = n, .all = RUNS, .rate = freightRate(p, n),
                  .waiting = p->till / DAY_TICKS, .most = tillLimit(p), .site = AMBER_WAGON,
                  .known = p->amber & AMBER_RETURN, .owned = n > 0};
    if (n < RUNS) {
        b.next = runs[n].project;
        b.cost = runs[n].cost;
        b.more = freightRate(p, n + 1) - b.rate;
    }
    return b;
}
// All five jobs take different goods. Nothing leaves the pack in a quote.
// Any three open the door. Prefer a repair we can cover, then the cheapest
// remaining bill. Once open, compare just the next repair.
InnPlan innPlan(const Save *p, bool pack) {
    Save after = *p;
    InnPlan plan = {.first = -1};
    if (!(p->inn & OWN_INN)) {
        plan.coins = INN_PRICE;
        after.inn |= OWN_INN;
    }
    do {
        int next = -1, least = 0;
        for (int k = 0; k < REPAIRS; k++) {
            if (mended(&after, k))
                continue;
            const Repair *r = repairs + k;
            int price = pack && stock(p, r->goods.item) >= r->goods.count ? 0 : r->coins;
            if (next < 0 || price < least) {
                next = k;
                least = price;
            }
        }
        if (next < 0)
            break;
        if (!plan.jobs)
            plan.first = next;
        plan.jobs++;
        plan.coins += least;
        after.inn |= (unsigned)MENDED << next;
        if (mendedCount(&after) >= OPENING)
            after.inn |= INN_OPENED;
    } while (!(after.inn & INN_OPENED));
    plan.more = innRate(&after) - innRate(p);
    return plan;
}

static Business inn(const Save *p) {
    bool own = p->inn & OWN_INN;
    InnPlan plan = innPlan(p, false);
    Business b = {.name = own ? innTitle(p) : "An inn for sale", .place = "Bellwater", .steps = own + mendedCount(p), .all = 1 + REPAIRS,
                  .rate = innRate(p), .waiting = p->innTill / DAY_TICKS, .most = innTillLimit(p),
                  .site = own ? INN_DESK : SALE_BOARD, .known = completed(p, Q_BELL) || p->inn, .owned = own,
                  .cost = plan.coins, .more = plan.more};
    if (!own)
        b.next = "The inn, and three repairs";
    else if (plan.jobs > 1)
        b.next = "The repairs, up to three";
    else if (plan.first >= 0)
        b.next = repairs[plan.first].job;
    return b;
}

int canCollect(const Save *p, int waiting) {
    int room = MAX_COINS - p->gold;
    return waiting < room ? waiting : room;
}

Business business(const Save *p, int k) {
    if (k == WAGON_TRADE)
        return wagon(p);
    if (k == INN_TRADE)
        return inn(p);
    int trade = k - FIRST_SHOP, n = tradeShare(p, trade), call = shopCall[trade];
    const Counter *c = counters + trade;
    Save copy = *p;
    Business b = {.name = c->title, .steps = n, .all = SHOP_PARTS, .rate = tradeRate(p, trade), .waiting = *tradeTill(&copy, trade) / DAY_TICKS,
                  .most = tradeLimit(trade) / DAY_TICKS, .site = keeper[trade], .owned = n > 0};
    b.known = call < 0 ? p->homes >> SWEET_HOUSE & 1 : sawCall(p, call);
    b.place = call < 0 ? "Brindlewick" : call < SALT_CALLS ? "Saltwake" : places[callTown(call)].name;
    if (n < SHOP_PARTS) {
        b.next = c->parts[n].name;
        b.cost = c->parts[n].price;
        b.more = c->parts[n].rate - b.rate;
    }
    return b;
}
int coinsEachDay(const Save *p) {
    int sum = 0;
    for (int k = 0; k < BUSINESSES; k++)
        sum += business(p, k).rate;
    return sum;
}
int payback(const Business *b) {
    return b->more > 0 ? (b->cost + b->more - 1) / b->more : 0;
}

void openMoney(Game *g) {
    g->money.from = g->page;
    g->money.row = g->row;
    g->money.repair = -1;
    g->money.details = false;
    g->page = MONEY;
    g->row = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}
void moneyInput(Game *g, unsigned h) {
    if (g->money.details && (h & (B | Y)) && !(h & (SELECT | START))) {
        if (g->row == INN_TRADE && (g->p.inn & INN_OPENED) && g->money.repair >= 0)
            g->money.repair = -1;
        else
            g->money.details = false;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (h & (B | START | SELECT)) {
        g->page = h & SELECT ? PLAY : g->money.from;
        g->row = h & SELECT ? 0 : g->money.row;
        g->notice = 0;
        return;
    }
    if (h & (UP | DOWN)) {
        int d = h & UP ? -1 : 1;
        if (g->money.details) {
            if (g->money.repair < 0)
                return;
            // Never move a pin until A. Skip jobs already done.
            int i = g->money.repair;
            do {
                i = (i + d + REPAIRS) % REPAIRS;
            } while (mended(&g->p, i) && i != g->money.repair);
            g->money.repair = i;
        } else
            g->row = (g->row + d + BUSINESSES) % BUSINESSES;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if ((h & Y) && business(&g->p, g->row).known) {
        g->money.details = true;
        g->money.repair = g->row == INN_TRADE && (g->p.inn & OWN_INN) && !(g->p.inn & INN_OPENED)
                              ? innPlan(&g->p, true).first : -1;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (g->money.details && (h & X) && g->row == INN_TRADE &&
        g->money.repair < 0 && (g->p.inn & INN_OPENED)) {
        g->money.repair = innPlan(&g->p, true).first;
        if (g->money.repair >= 0)
            g->sound = RUSTLE;
        return;
    }
    if (!g->money.details && (h & X) && completed(&g->p, Q_ADDRESS)) {
        showOrders(g, -1, g->row);
        return;
    }
    // First catches, club and hunt prizes can outlive a story. Use an
    // ordinary site pin. Don't claim anything or disturb an existing
    // direction when there's no room or no balance. Require a single key.
    if (!g->money.details && (h == L || h == R || h == SHOT)) {
        if (!(h == L ? g->p.fishPay : h == R ? g->p.clubPay : g->p.huntPay))
            return;
        if (g->p.gold == MAX_COINS) {
            note(g, "Purse full. Spend a few coins first.");
            return;
        }
        followSpot(g, h == L ? FATHOM : h == R ? BURDOCK : HUNT_BOOK);
        g->page = PLAY;
        g->row = 0;
        g->sound = CHIME;
        note(g, h == L ? "Ask Fathom for your fishing money" :
                h == R ? "Ask Burdock for your club money" : "Check the hunt book at Owlhold for your pay");
        return;
    }
    if (!(h & A))
        return;
    Business b = business(&g->p, g->row);
    if (g->money.details && g->row == INN_TRADE && b.owned) {
        int repair = g->money.repair;
        if ((unsigned)repair < REPAIRS && !mended(&g->p, repair))
            b.site = repairs[repair].site;
    }
    int area = sites[b.site].area;
    if (b.known)
        followSpot(g, b.site);
    else if (g->row >= FIRST_SHOP && farState(&g->p, farStopOf(area)) != PLACE_HIDDEN) {
        int call = shopCall[g->row - FIRST_SHOP];
        followSpot(g, call < 0 ? HOUSE_DOOR + SWEET_HOUSE : callDoor(call));
    } else {
        note(g, "You'll hear about this one later on");
        return;
    }
    g->page = PLAY;
    g->row = 0;
    g->sound = CHIME;
    note(g, "The needle knows the way");
}
