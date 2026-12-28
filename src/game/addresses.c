#include "game.h"

// The first stop is a suggestion. Either rubbing is good evidence and
// either crew can be the one that tries its new fittings first.
static const Chapter crates[] = {
    {1, {0, ORCHARD_CASE, "Check the bee crate"},
     "Two crates are late. Start at Windmere orchard or outside the inn at Bellwater.",
     "Walk to Windmere's apple trees. Press A at the gold crate near the honeycomb."},
    {1, {0, INN_CASE, "Check the supper crate"},
     "Two crates are late. Start at Bellwater inn or in Windmere orchard.",
     "Press A at the blue crate outside the inn, just west of Hettie. No need to buy the inn."},
    {1, {0, INN_CASE, "Copy the inn label"},
     "Bells in a hive! They belong on a supper table. Compare the other load at Bellwater.",
     "Look for Hettie by the inn. Go just west to the blue crate. Press A and copy the label."},
    {1, {0, ORCHARD_CASE, "Copy the bee label"},
     "Hettie got hinges small enough for a mouse door. Look among the apples at Windmere.",
     "Look for honeycomb under the apple trees. Press A at the gold crate and copy the label."},
    {1, {0, PRESS_CASE, "Set the address press"},
     "The labels are right. How did the crates trade places? Try the press at Talla's forge.",
     "Use the press just west of the smith in Brindlewick. Match the cuts on the two labels."},
    {1, {0, ORCHARD_CASE, "Fit the hive shutters"},
     "The cart took the new plates. Try the hinges on the gold crate in Windmere orchard.",
     "Return to the crate near the honeycomb. Press A to hang the shutters."},
    {1, {0, INN_CASE, "Hang the supper bells"},
     "The cart took the new plates. Hang the bells on the blue crate outside Bellwater inn.",
     "Find the blue crate just west of Hettie. Press A to hang the bells."},
    {0, {0, -1, "What the bees ordered"},
     "The bees have shutters. Hettie has bells. The press in Brindlewick takes orders again.",
     "Try the press or either crate. Bring sky glass for the smith or a trout for Hettie."}
};

static bool fitted(unsigned k) {
    return (k & BOTH_FITTED) == BOTH_FITTED;
}
bool validParcels(const Save *p) {
    unsigned k = p->parcels;
    if (!k)
        return p->tracked != Q_ADDRESS || hasLead(p, Q_ADDRESS);
    if ((k & ~ADDRESS_MASK) || !(k & BOTH_LABELS))
        return false;
    if (!(k & ((k & INN_FIRST) ? INN_LABEL : BEE_LABEL)))
        return false;
    if ((k & NEW_PLATE) && (k & BOTH_LABELS) != BOTH_LABELS)
        return false;
    if ((k & BOTH_FITTED) && !(k & NEW_PLATE))
        return false;
    unsigned sent = (k / TRADE_SENT) & 255, bought = k / RETURN_BOUGHT;
    if (bought & ~sent)
        return false;
    if (sent && !fitted(k))
        return false;
    // The first two jobs come straight from the crates, even if the
    // caravan hasn't come home yet or the inn is still for sale.
    for (int n = FIRST_SHOP; n < BUSINESSES; ++n)
        if ((sent & (1u << n)) && !business(p, n).known)
            return false;
    return true;
}

const Chapter *parcelChapter(const Save *p) {
    unsigned k = p->parcels;
    if (!(k & BOTH_LABELS))
        return crates + (p->area == BELLWATER);
    if (!(k & INN_LABEL))
        return crates + 2;
    if (!(k & BEE_LABEL))
        return crates + 3;
    if (!(k & NEW_PLATE))
        return crates + 4;
    if (fitted(k))
        return crates + 7;
    bool inn = !(k & GUEST_BELL) && ((k & BEE_SHUTTER) || p->area == BELLWATER ||
                                   (p->area != WINDMERE && (k & INN_FIRST)));
    return crates + (inn ? 6 : 5);
}
const Task *parcelTask(const Save *p, int quest) {
    if (quest != Q_ADDRESS || fitted(p->parcels))
        return NULL;
    const Task *t = &parcelChapter(p)->task;
    int area = sites[t->site].area;
    return p->area == area ? t : roadTo(p->area, area);
}
const char *parcelHint(const Save *p, int quest) {
    return quest == Q_ADDRESS ? parcelChapter(p)->hint : NULL;
}

const char *parcelAsk(Game *g, int site) {
    // The plate is a third way in. Read it without buying a share or
    // displacing a manual pin. Leave Talla and Hettie free to do business.
    if (site != PRESS_CASE || (g->p.parcels & BOTH_LABELS) == BOTH_LABELS)
        return NULL;
    if (!g->p.parcels) {
        copyLead(g, Q_ADDRESS);
        suggestQuest(g, Q_ADDRESS);
        return "Talla's note. 'Two loads lost. Copy the labels on the crates in Windmere orchard and outside Bellwater inn. Either one first.'";
    }
    return g->p.parcels & INN_LABEL
        ? "A spot for each label. One more to copy. Look for the gold crate in Windmere orchard."
        : "A spot for each label. One more to copy. Look for the blue crate outside the inn in Bellwater.";
}

static unsigned labelAt(int site) {
    return site == INN_CASE ? INN_LABEL : BEE_LABEL;
}
static unsigned fittingAt(int site) {
    return site == INN_CASE ? GUEST_BELL : BEE_SHUTTER;
}

void openParcel(Game *g, int site) {
    unsigned k = g->p.parcels;
    if (fitted(k)) {
        showOrders(g, site, site == INN_CASE ? INN_TRADE :
                            site == ORCHARD_CASE && business(&g->p, FIRST_SHOP).known ? FIRST_SHOP : WAGON_TRADE);
        return;
    }
    Consignment *c = &g->parcel;
    *c = (Consignment){.site = site, .mode = READ_RECEIPT};
    if (site == PRESS_CASE) {
        if (!(k & NEW_PLATE) && (k & BOTH_LABELS) == BOTH_LABELS) {
            c->mode = PLATE_FIT;
            c->turn[0] = 2;
            c->turn[1] = 1;
            c->turn[2] = 1;
        }
    } else if (!(k & labelAt(site)))
        c->mode = LABEL_COPY;
    else if ((k & NEW_PLATE) && !(k & fittingAt(site)))
        c->mode = DELIVERY_FIT;
    g->page = PARCEL_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}

bool correctStamp(const Consignment *c, int row) {
    static const int destination[] = {1, 2, 0}; // hinges, bells, receipt
    return c->turn[row] == destination[row];
}

static void strikePlate(Consignment *c, Game *g) {
    if ((g->p.parcels & (NEW_PLATE | BOTH_LABELS)) != BOTH_LABELS)
        return;
    for (int i = 0; i < 3; ++i)
        if (!correctStamp(c, i)) {
            c->row = i;
            c->message = BAD_CUT;
            g->sound = UI;
            return;
        }
    g->p.parcels |= NEW_PLATE;
    c->message = ADDRESSED;
}

void parcelInput(Game *g, Cmd cmd) {
    Consignment *c = &g->parcel;
    Save *p = &g->p;
    unsigned h = cmd.hit;
    if (c->mode >= ORDER_BOOK) {
        orderInput(g, h);
        return;
    }
    if (c->mode == READ_RECEIPT && c->message >= WORK_PAID && (h & (A | B))) {
        showOrders(g, c->site, c->row);
        return;
    }
    if (h & (B | SELECT | START)) {
        g->page = PLAY;
        g->notice = 0;
        return;
    }
    if (c->mode == READ_RECEIPT) {
        if (h == X && !fitted(p->parcels)) {
            trackQuest(g, Q_ADDRESS);
            g->save = 1;
            g->page = PLAY;
            note(g, parcelChapter(p)->task.goal);
        } else if (h == A)
            g->page = PLAY;
        return;
    }
    if (c->mode == PLATE_FIT) {
        int r = c->row;
        if (h & (UP | DOWN))
            c->row = (r + (h & UP ? 2 : 1)) % 3;
        else if (h & (LEFT | RIGHT)) {
            c->turn[r] = (c->turn[r] + (h & LEFT ? 2 : 1)) % 3;
            c->message = READ_FIRST;
        } else if (h == Y)
            c->hint = !c->hint;
        if (h != A) {
            if (h)
                g->sound = UI;
            return;
        }
    }
    if (h != A)
        return;
    int before = p->xp;
    int site = c->site;
    if (c->mode == LABEL_COPY) {
        if (p->parcels & labelAt(site))
            return;
        if (!p->parcels && site == INN_CASE)
            p->parcels |= INN_FIRST;
        p->parcels |= labelAt(site);
        leadQuest(g, Q_ADDRESS);
        c->message = COPIED;
    } else if (c->mode == PLATE_FIT) {
        strikePlate(c, g);
        if (c->message != ADDRESSED)
            return;
        gainExperience(p, 30);
    } else if (c->mode == DELIVERY_FIT) {
        if (!(p->parcels & NEW_PLATE) || (p->parcels & fittingAt(site)))
            return;
        p->parcels |= fittingAt(site);
        gainExperience(p, fitted(p->parcels) ? 65 : 25);
        c->message = HUNG_UP;
    } else
        return;
    c->xp = p->xp - before;
    c->mode = READ_RECEIPT;
    g->save = 1;
    g->sound = CHIME;
}
