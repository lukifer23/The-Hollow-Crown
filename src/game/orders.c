#include "earnings.h"

// One load each way. These eight permanent receipt positions follow
// Money, including the two jobs the traveler opens before investing.
static const WorkOrder work[] = {
    [WAGON_TRADE] = {"Talla", "Glass sights for the address press", "Mine on the tower road or ask Vico for glass.",
        "Talla strikes a brass frame for the glass. Now the driver can read the cuts in fog.", SKY_GLASS, 1, 10, SUN_TEA, 8},
    [INN_TRADE] = {"Hettie", "Fish for the supper bell crew", "Fish in the river. A trout will do.",
        "Hettie rings twice. One bowl for the driver and one for whoever held the horses.", TROUT, 1, 7, SUPPER, 11},
    [FIRST_SHOP + SWEET_TRADE] = {"Dilly", "Petals for the Sugar Mouse", "Grow starbloom or buy it from Vico.",
        "The mice come back with little purple ears. One has eaten its own.", STARBLOOM, 3, 11, NECTAR, 9},
    [FIRST_SHOP + BOWL_TRADE] = {"Brim", "A warm drink for the net crew", "Brew sun tea at the Kettle or visit Vico.",
        "A mug fits in each loop of the net. Brim sends a fish in return.", SUN_TEA, 2, 14, TROUT, 8},
    [FIRST_SHOP + BAKERY_TRADE] = {"Madder", "Honey for buns that hang upside down", "Find honeycomb by the apples or try Vico.",
        "The honey stays on. The buns stay up. The baker is still on the ceiling.", COMB, 2, 9, SUN_TEA, 8},
    [FIRST_SHOP + TOAST_TRADE] = {"Pop", "Cordial for the toast cutters", "Cook honeycomb with starbloom at the Kettle.",
        "Pop makes a very small toast to the first glass. The second one is enormous.", NECTAR, 2, 15, COMB, 5},
    [FIRST_SHOP + QUIET_TRADE] = {"Nibble", "A meal for the night shift", "Cook a trout with honeycomb at the Kettle.",
        "The spoons wear socks. So does the glass in your return parcel.", SUPPER, 1, 12, SKY_GLASS, 11},
    [FIRST_SHOP + COCOA_TRADE] = {"Fudge", "New valves for the chocolate pipe", "Try the seam in the Listening Mine or Vico.",
        "No drips. A small crowd waits under the tap, just in case.", SKY_GLASS, 2, 20, NECTAR, 9}
};
_Static_assert(COUNT(work) == BUSINESSES && BUSINESSES == 8, "One outward and return receipt per business");

const WorkOrder *orderFor(const Save *p, int row) {
    if ((unsigned)row >= BUSINESSES || (p->parcels & BOTH_FITTED) != BOTH_FITTED)
        return NULL;
    return row < FIRST_SHOP || business(p, row).known ? work + row : NULL;
}

// A returning crew can carry a parcel for one coin less. Ordinary carriers
// are always available. The drying shift depends on the chosen repair.
const char *returnRoute(const Save *p, int row) {
    switch (row) {
    case WAGON_TRADE:
    case FIRST_SHOP + QUIET_TRADE:
        return completed(p, Q_TRESTLE) ? "Trestle timber cart" : NULL;
    case INN_TRADE:
    case FIRST_SHOP + BOWL_TRADE:
        return completed(p, Q_VOYAGE) ? "Ship's stores" : NULL;
    case FIRST_SHOP + SWEET_TRADE:
    case FIRST_SHOP + BAKERY_TRADE:
        return p->crop == 3601 ? "Garden harvest" : NULL;
    case FIRST_SHOP + TOAST_TRADE:
    case FIRST_SHOP + COCOA_TRADE:
        return completed(p, Q_FURNACE) && tenderHours(p) ? "Kiln drying shift" : NULL;
    default:
        return NULL;
    }
}
int returnPrice(const Save *p, int row) {
    const WorkOrder *o = orderFor(p, row);
    return o ? o->price - business(p, row).owned - !!returnRoute(p, row) : 0;
}

const char *orderProblem(const Save *p, int row) {
    const WorkOrder *o = orderFor(p, row);
    if (!o)
        return "Visit the shop first";
    if (p->parcels & (RETURN_BOUGHT << row))
        return "Both receipts paid";
    if (p->parcels & (TRADE_SENT << row)) {
        if (p->gold < returnPrice(p, row))
            return "Short of coins. Your parcel will wait.";
        if (stock(p, o->back) >= 99)
            return "Pack full. Your parcel will wait.";
    } else {
        if (stock(p, o->need) < o->units)
            return "Bring the goods in your pack";
        if (!fitsPurse(p, o->pay))
            return "Make room in your purse first";
    }
    return NULL;
}

void showOrders(Game *g, int site, int row) {
    g->parcel = (Consignment){.mode = ORDER_BOOK, .site = site, .row = row, .accounts = site < 0};
    g->page = PARCEL_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}

static void signOrder(Game *g) {
    Consignment *c = &g->parcel;
    Save *p = &g->p;
    int n = c->row;
    const WorkOrder *o = orderFor(p, n);
    const char *reason = orderProblem(p, n);
    if (reason || !o) {
        c->mode = ORDER_BOOK;
        if (reason)
            note(g, reason);
        return;
    }
    // Never interpret a second acceptance as a purchase. Recheck the
    // current leg and the quoted price before touching either balance.
    bool buying = p->parcels & (TRADE_SENT << n);
    if ((c->mode == RETURN_CONFIRM) != buying || c->accounts) {
        c->mode = ORDER_BOOK;
        note(g, "Check the latest slip before signing.");
        return;
    }
    if (buying) {
        int price = returnPrice(p, n);
        if (price != c->focus) {
            c->mode = ORDER_BOOK;
            note(g, "Fare changed. Check the new price.");
            return;
        }
        if (!changeStock(p, o->back, 1))
            return;
        p->gold -= price;
        p->parcels |= RETURN_BOUGHT << n;
        c->message = BOUGHT_CARGO;
    } else {
        if (packFind(p, o->pay, o->need, -o->units, "Missing stock"))
            return;
        p->parcels |= TRADE_SENT << n;
        c->message = WORK_PAID;
    }
    c->mode = READ_RECEIPT;
    g->notice = 0;
    g->sound = CHIME;
    g->save = 1;
}

void orderInput(Game *g, unsigned h) {
    Consignment *c = &g->parcel;
    int n = c->row;
    if (h & (B | SELECT | START)) {
        if (c->mode != ORDER_BOOK) {
            c->mode = ORDER_BOOK;
        } else {
            g->page = c->accounts ? MONEY : PLAY;
            if (c->accounts)
                g->row = n;
        }
        g->notice = 0;
        return;
    }
    if (c->mode != ORDER_BOOK) {
        if (h == A)
            signOrder(g);
        return;
    }
    if (h & (UP | DOWN)) {
        c->row = (n + (h & UP ? BUSINESSES - 1 : 1)) % BUSINESSES;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (h != A)
        return;
    if (c->accounts) {
        if (!orderFor(&g->p, n)) {
            // Money already knows the door and when it's fair to name it.
            g->row = n;
            moneyInput(g, A);
            return;
        }
        followSpot(g, PRESS_CASE);
        g->noticeRoute = SIDE_ORDERS + 1;
        g->page = PLAY;
        g->row = 0;
        note(g, "Address press west of Talla's forge");
        return;
    }
    const char *reason = orderProblem(&g->p, n);
    if (reason) {
        note(g, reason);
        return;
    }
    c->mode = g->p.parcels & (TRADE_SENT << n) ? RETURN_CONFIRM : ORDER_CONFIRM;
    c->focus = returnPrice(&g->p, n);
    g->notice = 0;
    g->sound = RUSTLE;
}
