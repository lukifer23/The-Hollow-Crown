#include "game.h"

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

static const int shopCall[TRADES_OPEN] = {-1, SECOND_BOWL, UPSIDE_BAKERY, TOAST_WORKS, QUIET_KITCHEN, COCOA_HOUSE};
static const int keeper[TRADES_OPEN] = {DILLY, BRIM, MADDER, POP, NIBBLE, FUDGE};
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
static Business inn(const Save *p) {
    bool own = p->inn & OWN_INN;
    Business b = {.name = own ? innTitle(p) : "An inn for sale", .place = "Bellwater", .steps = own + mendedCount(p), .all = 1 + REPAIRS,
                  .rate = innRate(p), .waiting = p->innTill / DAY_TICKS, .most = innTillLimit(p),
                  .site = own ? INN_DESK : SALE_BOARD, .known = completed(p, Q_BELL) || p->inn, .owned = own};
    // Nobody stays until three things are mended, so before that they're all one price.
    Save after = *p;
    if (!own) {
        b.next = "The inn, and three repairs";
        b.cost = INN_PRICE;
        after.inn |= OWN_INN;
    }
    for (int i = 0; i < REPAIRS && (!(after.inn & INN_OPENED) || after.inn == p->inn); i++) {
        int cheap = -1;
        for (int k = 0; k < REPAIRS; k++)
            if (!mended(&after, k) && (cheap < 0 || repairs[k].coins < repairs[cheap].coins))
                cheap = k;
        if (cheap < 0)
            break;
        b.cost += repairs[cheap].coins;
        after.inn |= (unsigned)MENDED << cheap;
        if (own)
            b.next = b.next ? "The repairs, up to three" : repairs[cheap].job;
        if (mendedCount(&after) >= OPENING)
            after.inn |= INN_OPENED;
    }
    b.more = innRate(&after) - b.rate;
    return b;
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
    g->page = MONEY;
    g->row = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}
void moneyInput(Game *g, unsigned h) {
    if (h & (B | START | SELECT)) {
        g->page = h & SELECT ? PLAY : g->money.from;
        g->row = h & SELECT ? 0 : g->money.row;
        g->notice = 0;
        return;
    }
    if (h & (UP | DOWN)) {
        g->row = (g->row + (h & UP ? BUSINESSES - 1 : 1)) % BUSINESSES;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if ((h & X) && completed(&g->p, Q_ADDRESS)) {
        showOrders(g, -1, g->row);
        return;
    }
    if (!(h & A))
        return;
    Business b = business(&g->p, g->row);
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
