#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

// The winged seal matches the sign on the cart and its stops.
static void seal(int x, int y) {
    for (int s = -1; s <= 1; s += 2) {
        for (int j = -1; j <= 1; j++)
            rect(x + (s < 0 ? -19 : 9), y + j * 8, 10, 3, GOLD, 240);
        rect(x + (s < 0 ? -12 : 1), y - 9, 11, 22, 0xd27839, 255);
        rect(x + (s < 0 ? -10 : 1), y - 7, 9, 15, 0xffc862, 255);
        rect(x + (s < 0 ? -9 : 4), y - 14, 5, 4, TEAL, 255);
    }
    rect(x - 5, y - 10, 10, 7, INK, 255);
}
static void inks(int y, const char *s) {
    rect(52, y - 4, 536, 32, 0x1d3848, 255);
    label(-320, y, 0, TEAL, "%s", s);
}
static void bookHead(const Game *g) {
    const Save *p = &g->p;
    rect(0, 0, 640, 480, INK, 124);
    panel(23, 14, 594, 452);
    seal(69, 49);
    label(105, 29, 1, GOLD, "The Amber Caravan");
    icon(467, 36, 26, I_COIN, GOLD);
    label(500, 37, 0, CREAM, "%d", p->gold);
    rect(48, 79, 545, 2, GOLD, 132);
    if (g->deskBook.review)
        return;
    static const char *const tabs[] = {"Ledger", "Stock", "Routes"};
    label(49, 95, 0, MUTED, "L1");
    for (int i = 0; i < DESK_TABS; i++) {
        int x = 93 + i * 154;
        bool selected = i == g->deskBook.tab;
        rect(x, 91, 146, 34, selected ? SELECTED : 0x1f2e45, 255);
        label(-x - 73, 96, 0, selected ? GOLD : CREAM, "%s", tabs[i]);
    }
    label(565, 95, 0, MUTED, "R1");
}

static void accounts(const Game *g) {
    const Save *p = &g->p;
    int k = p->partnership;
    if (!k) {
        label(56, 144, 0, GOLD, "A proposal from Iris");
        paragraph("Dad says count the passengers. I say count the parcels. Everyone gets a seat if "
                  "we can keep the wheels on.",
                  56, 182, 525, CREAM);
        label(56, 273, 0, TEAL, "You can help us start a trading line.");
    } else {
        label(55, 142, 0, GOLD, "%d / 5   %s", k, runs[k - 1].project);
        label(391, 142, 0, MUTED, "Invested   %d", spendToDate(k));
        int coins = p->till / DAY_TICKS, limit = tillLimit(p);
        icon(55, 181, 27, I_COIN, GOLD);
        label(92, 182, 0, TEAL, "%d / %d available", coins, limit);
        label(339, 182, 0, CREAM, "%d per day on the road", freightRate(p, k));
        int width = 528;
        rect(56, 219, width, 10, 0x34445c, 255);
        int part = p->till % DAY_TICKS;
        rect(56, 219, coins == limit ? width : width * part / DAY_TICKS, 10, GOLD, 255);
        label(56, 238, 0, MUTED, "%s",
              coins == limit ? "Full. Take your share to earn more."
                             : "Next coin   /   Time on foot or riding");
        label(56, 270, 0, CREAM, "Up to 8 days. Rest and cart trips pay nothing.");
    }
    rect(54, 306, 531, 1, MUTED, 136);
    if (k < RUNS) {
        const Contract *n = runs + k;
        label(55, 319, 0, CREAM, "Next     %s", n->project);
        label(444, 319, 0, GOLD, "%d coins", n->cost);
        label(55, 351, 0, MUTED, "%s    /    %d per day    /    %s", n->road, freightRate(p, k + 1),
              item(n->offer.item)->name);
    } else {
        int open = 0, done = 0;
        for (int i = 0; i < k; i++) {
            open += openForBusiness(p, i);
            done += !!delivered(p, i);
        }
        label(55, 320, 0, TEAL, "%d / 5 stops visited     %d / 5 orders filled", open, done);
        int jars, coins;
        jars = otherJars(p, &coins);
        if (p->dispatch & PENNY_ROUND)
            label(55, 352, 0, CREAM, "Penny's basket   /   %d more from %d jars", coins, jars);
        else
            label(55, 352, 0, CREAM, "%s",
              roundOffered(p) ? "Penny wants a job. Iris has written it all down."
              : done == RUNS  ? "Every stop supplied. Thank you!    - Iris"
              : done < open ? "Supply a stop to change its terms."
                            : "Visit a new stop to open its order.");
    }
    if (g->notice)
        inks(380, g->msg);
    const char *buttons = g->deskBook.copy ? "X  Find Iris       B  Pack"
                          : k == 0         ? "X  Read offer      B  Close"
                          : k < RUNS       ? "A  Collect     X  Read offer     B  Close"
                          : roundOffered(p) ? "A  Collect     X  Read offer     B  Close"
                                           : "A  Collect      B  Close";
    label(-320, 417, 0, GOLD, "%s", buttons);
}

static void cargoRows(const Game *g) {
    const Save *p = &g->p;
    bool stockTab = g->deskBook.tab == STOCKROOM;
    int row = g->row;
    const Contract *c = runs + row;
    for (int i = 0; i < RUNS; i++) {
        bool funded = i < p->partnership, service = openForBusiness(p, i);
        int y = 136 + i * 36;
        if (i == row)
            rect(47, y, 546, 34, SELECTED, 255);
        int left = stockTab ? I_PACK : delivered(p, i) ? I_CHECK : I_COMPASS;
        icon(56, y + 5, 24, funded ? left : I_LOCK, funded ? GOLD : MUTED);
        label(91, y + 5, 0, funded ? CREAM : MUTED, "%s",
              stockTab ? item(runs[i].offer.item)->name : runs[i].road);
        if (!funded)
            label(331, y + 5, 0, MUTED, "Stage %d", i + 1);
        else if (stockTab) {
            label(300, y + 5, 0, CREAM, "Held   %d", stock(p, runs[i].offer.item));
            label(452, y + 5, 0, GOLD, "%d coins", unitCost(p, i));
        } else {
            label(319, y + 5, 0, service ? TEAL : MUTED, "%s",
                  service ? "Free seat" : "Visit first");
            label(458, y + 5, 0, CREAM, "%d min", runs[i].minutes);
        }
    }
    rect(54, 324, 530, 1, MUTED, 151);
    bool unlocked = row < p->partnership;
    const char *info =
        stockTab                 ? item(c->offer.item)->detail
        : !lineVisited(p, row)   ? c->visit
        : delivered(p, row) == 1 ? "The pantry has supplies. One coin off this line's goods."
        : delivered(p, row) == 2 ? "The crew has supplies. You earn an extra coin a day."
                                 : "At the stop, press A at the sign then Y. Take the cart home or "
                                   "fill an order with X.";
    if (g->notice)
        inks(355, g->msg);
    else
        paragraph(info, 55, 335, 527, CREAM);
    bool review = !g->deskBook.copy && unlocked && (stockTab || lineVisited(p, row));
    if (review)
        label(-320, 416, 0, GOLD, "Up / Down    A  %s    B  Back",
              stockTab ? "Review price" : "Book seat");
    else
        label(-320, 416, 0, GOLD, "Up / Down    B  Back");
}

static void slip(const Game *g) {
    const Save *p = &g->p;
    int mode = g->deskBook.review;
    int row = mode == BACK_RUN ? p->partnership : g->row;
    const Contract *c = runs + row;
    const char *yes = NULL, *extra = NULL;
    if (mode == BACK_RUN) {
        label(56, 106, 0, TEAL, "Iris proposes    /    %s", c->project);
        paragraph(c->letter, 56, 151, 527, CREAM);
        if (c->cost > p->gold)
            label(56, 240, 0, GOLD, "Costs %d     /     Short by %d", c->cost, c->cost - p->gold);
        else
            label(56, 240, 0, GOLD, "Invest %d now     /     %d coins left", c->cost,
                  p->gold - c->cost);
        label(56, 273, 0, CREAM, "Earn %d a day   /   All paid back in %d days", freightRate(p, row + 1),
              payback(&(Business){.cost = c->cost, .more = freightRate(p, row + 1) - freightRate(p, row)}));
        label(56, 306, 0, TEAL, "%s    /    %s for %d", c->road, item(c->offer.item)->name,
              -c->offer.coins);
        if (!lineVisited(p, row))
            extra = "Free rides after your first visit";
        yes = "Invest";
    } else if (mode == HIRE_ROUND) {
        int coins, jars = otherJars(p, &coins);
        label(56, 106, 0, TEAL, "Iris proposes    /    Penny's round");
        paragraph("Penny goes out walking every night. She could take a basket, stop at all your shops and bring the coins "
                  "back here. She's very careful. She only eats pencils.",
                  56, 146, 527, CREAM);
        if (p->gold < ROUND_PRICE)
            label(56, 250, 0, GOLD, "Costs %d     /     Short by %d", ROUND_PRICE, ROUND_PRICE - p->gold);
        else
            label(56, 250, 0, GOLD, "Pay %d once     /     %d coins left", ROUND_PRICE, p->gold - ROUND_PRICE);
        label(56, 281, 0, CREAM, "%d jars    /    %d coins in them now", jars, coins);
        label(56, 312, 0, TEAL, "It won't earn you any more. It saves you the walk.");
        yes = "Pay";
    } else if (mode == BUY_GOODS) {
        const Item *good = item(c->offer.item);
        label(56, 110, 0, TEAL, "One order from %s", c->road);
        label(56, 158, 1, GOLD, "%s", good->name);
        paragraph(good->detail, 56, 209, 524, CREAM);
        label(56, 289, 0, CREAM, "Price    %d coins      /      Held    %d", unitCost(p, row),
              stock(p, good->id));
        yes = "Buy one";
    } else if (mode >= LOAD_MEAL) {
        bool tools = mode == LOAD_TOOLS;
        const Request *order = &c->request[tools];
        const Item *good = item(order->cargo.item);
        label(56, 101, 0, TEAL, "%s    /    One order only", c->road);
        label(56, 143, 0, GOLD, "%s", tools ? "Pack for the crew" : "Fill the pantry");
        label(56, 185, 0, CREAM, "%s    x%d     /     Held    %d", good->name, order->cargo.count,
              stock(p, good->id));
        label(56, 227, 0, GOLD, "Receive %d coins", order->price);
        paragraph(tools
                      ? "The crew can run another shift. Earn one more coin per active day."
                      : "Iris will take one coin off the price of this route's goods from now on.",
                  56, 266, 520, TEAL);
        extra = "X   Compare the other offer";
        yes = "Deliver";
    } else {
        bool home = mode == HOMEWARD;
        label(56, 108, 0, TEAL, "Free seat    /    %s", home ? c->road : "Brindlewick");
        label(56, 151, 1, GOLD, "To %s", home ? "Brindlewick" : c->road);
        int arrival = (localMinute(p) + c->minutes) % 1440;
        label(56, 206, 0, CREAM, "%d minutes    /    Arrive %02d:%02d", c->minutes, arrival / 60,
              arrival % 60);
        int done = delivered(p, row);
        if (!done) {
            const Request *a = c->request, *b = a + 1;
            label(56, 250, 0, MUTED, "Choose one supply order at this stop.");
            label(56, 282, 0, CREAM, "%d %s    or    %d %s", a->cargo.count,
                  item(a->cargo.item)->name, b->cargo.count, item(b->cargo.item)->name);
        } else
            label(56, 254, 0, TEAL, "Order filled   /   %s", done == 1 ? "Pantry" : "Crew");
        extra =
            home ? (!done ? "X   Choose an order" : NULL) : "A at the sign, then Y to come home";
        yes = "Ride";
    }
    const char *problem = freightProblem(g, mode);
    if (g->notice)
        inks(344, g->msg);
    else if (problem)
        label(-320, 347, 0, RUST, "%s", problem);
    else if (extra && (!TOUCH_UI || (mode<LOAD_MEAL && mode!=HOMEWARD)))
        label(-320, 347, 0, TEAL, "%s", extra);
    if (TOUCH_UI) {
        touchOrderBar(yes,mode>=LOAD_MEAL ? "Other order" :
                          mode==HOMEWARD && extra ? "Choose an order" : NULL,!problem);
        return;
    }
    for (int k = 0; k < 2; k++) {
        int x = 61 + 262 * k;
        rect(x, 388, 247, 40, k == g->deskBook.agree ? SELECTED : 0x20324a, 255);
        label(-x - 123, 396, 0,
              k && problem             ? MUTED
              : k == g->deskBook.agree ? GOLD
                                       : CREAM,
              "%s  %s", k == g->deskBook.agree ? "A" : " ", k ? yes : "Cancel");
    }
    label(-320, 432, 0, MUTED, "%s",
          mode >= LOAD_MEAL ? "Left / Right    X  Other order    B  Back"
                            : "Left / Right   Choose       B  Back");
}
void waybill(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI && !g->deskBook.review) {
        dfCaravan(g);
        return;
    }
#endif
    bookHead(g);
    if (g->deskBook.review)
        slip(g);
    else if (g->deskBook.tab == ACCOUNTS)
        accounts(g);
    else
        cargoRows(g);
}
