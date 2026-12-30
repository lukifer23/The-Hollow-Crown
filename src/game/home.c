#include "room.h"

// Tea retains the cupboard field from the first preview.
#define PANTRY_ITEMS(F)                                                                            \
    F(SUN_TEA, stored)                                                                             \
    F(STARBLOOM, storedHerbs)                                                                      \
    F(TROUT, storedFish)                                                                           \
    F(COMB, storedHoney) F(SKY_GLASS, storedGlass) F(NECTAR, storedCordial) F(SUPPER, storedSupper) \
    F(HUSHFIN_FISH, storedHush) F(STAIR_EEL, storedEels) F(BELL_SOUP, storedSoup)

int inPantry(const Save *p, int id) {
    switch (id) {
#define GET(i, field)                                                                              \
    case i:                                                                                        \
        return p->field;
        PANTRY_ITEMS(GET)
#undef GET
    default:
        return 0;
    }
}
// A delivery and a meal can both use a shelf without touching the pack.
static bool adjustShelf(Save *p, int id, int delta) {
    int after = inPantry(p, id) + delta;
    if (after < 0 || after > 99)
        return false;
    switch (id) {
#define SET(i, field) case i: p->field = after; return true;
        PANTRY_ITEMS(SET)
#undef SET
    default:
        return false;
    }
}
bool spendFromShelf(Save *p, int id) {
    return homePot(p) && adjustShelf(p, id, -1);
}
int transferStock(Save *p, int id, bool take, bool stack) {
    int packed = stock(p, id), home = inPantry(p, id);
    int available = take ? home : packed, space = 99 - (take ? packed : home);
    bool local = (p->area == HOME && (p->flags & DEED)) ||
                 (p->area == SCHOOLROOM && (p->lark & EIGHTH_LIGHT));
    if (available <= 0 || space <= 0 || !local)
        return 0;
    int n = stack ? (available < space ? available : space) : 1;
    int delta = take ? n : -n;
    Save next = *p;
    if (!changeStock(&next, id, delta))
        return 0;
    if (!adjustShelf(&next, id, -delta))
        return 0;
    *p = next;
    return n;
}
// Iris stocks the same five lines as the wagon. A delivery goes straight
// to the cottage. Neither the school nor the copy of the ledger can order.
bool servesCottage(const Save *p) {
    return p->area == HOME && (p->flags & DEED) && (p->amber & AMBER_RETURN) &&
           p->partnership > 0 && p->partnership <= RUNS;
}

HamperPrice basketPrice(const Game *g) {
    const Save *p = &g->p;
    int i = g->hamper.run, n = g->hamper.count;
    if (!servesCottage(p) || i >= p->partnership || !n || n > HAMPER_LIMIT)
        return (HamperPrice){.problem = "Check your routes at the wagon."};
    int id = runs[i].offer.item, unit = unitCost(p, i);
    int amount = g->hamper.wagon ? p->till / DAY_TICKS : p->gold;
    HamperPrice b = {.item = id, .unit = unit, .cost = n * unit + DROP_FEE, .balance = amount};
    if (inPantry(p, id) + n > 99)
        b.problem = "Make room in the pantry first.";
    else if (amount < b.cost)
        b.problem = g->hamper.wagon ? "Too little at the wagon." : "Too little in your purse.";
    return b;
}

static void orderBasket(Game *g, unsigned h) {
    if (h & (B | START | SELECT | SHOT)) {
        if (!g->hamper.confirm || (h & (START | SELECT)))
            g->hamper.count = 0;
        g->hamper.confirm = false;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (!servesCottage(&g->p)) {
        g->hamper.count = 0;
        return;
    }
    if (h == A) {
        HamperPrice b = basketPrice(g);
        if (b.problem) {
            g->hamper.confirm = false;
            note(g, b.problem);
            return;
        }
        if (!g->hamper.confirm) {
            g->hamper.confirm = true;
            g->notice = 0;
            g->sound = UI;
            return;
        }
        Save next = g->p;
        if (!adjustShelf(&next, b.item, g->hamper.count))
            return;
        if (g->hamper.wagon) {
            next.till -= b.cost * DAY_TICKS;
            // The wagon settles this bill directly. These takings never
            // enter the purse, so keepLedger won't see either transfer.
            if (next.travels[LEDGER_SINCE]) {
                tally(&next, LEDGER_EARNED, b.cost);
                tally(&next, LEDGER_SPENT, b.cost);
            }
        } else
            next.gold -= b.cost;
        char msg[96];
        snprintf(msg, sizeof msg, "Stored %d %s   /   %d from %s", g->hamper.count,
                 item(b.item)->name, b.cost, g->hamper.wagon ? "wagon" : "purse");
        g->p = next;
        g->hamper.count = 0;
        g->hamper.confirm = false;
        g->save = 1;
        g->sound = CHIME;
        note(g, msg);
        return;
    }
    if (g->hamper.confirm)
        return;
    int lines = g->p.partnership;
    if (h == UP || h == DOWN)
        g->hamper.run = (g->hamper.run + lines + (h == DOWN ? 1 : -1)) % lines;
    else if (h == LEFT || h == RIGHT)
        g->hamper.count = 1 + (g->hamper.count - 1 + HAMPER_LIMIT + (h == RIGHT ? 1 : -1)) % HAMPER_LIMIT;
    else if (h == X)
        g->hamper.wagon = !g->hamper.wagon;
    else
        return;
    g->notice = 0;
    g->sound = UI;
}

void openPantry(Game *g) {
    g->hamper.count = 0;
    g->page = PANTRY;
    g->take = false;
    g->notice = g->row = 0;
}
void pantryInput(Game *g, Cmd c) {
    unsigned h = c.hit;
    if (g->hamper.count) {
        orderBasket(g, h);
        return;
    }
    if (h == SHOT && servesCottage(&g->p)) {
        g->hamper.run = 0;
        for (int i = 0; i < g->p.partnership; ++i)
            if (runs[i].offer.item == goods[g->row].id)
                g->hamper.run = i;
        g->hamper.count = 1;
        g->hamper.confirm = g->hamper.wagon = false;
        g->notice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (h & (B | START)) {
        g->page = PLAY;
        g->notice = 0;
        return;
    }
    if (h & (UP | DOWN | LEFT | RIGHT | L | R)) {
        int rows = bagRows(&g->p);
        g->row = (g->row + rows + !!(h & DOWN) - !!(h & UP)) % rows;
        if (h & (LEFT | RIGHT | L | R))
            g->take = !g->take;
        g->notice = 0;
        return;
    }
    // The miniature lives here, never in the school cupboard that shares
    // this inventory. Moving stock keeps priority for a combined press.
    if (!(h & (A | X))) {
        if (h & Y && hasMusicBox(&g->p))
            windParade(g);
        return;
    }
    int id = goods[g->row].id;
    int n = transferStock(&g->p, id, g->take, h & X);
    if (!n) {
        bool empty = g->take ? !inPantry(&g->p, id) : !stock(&g->p, id);
        note(g, empty ? (g->take ? "None stored" : "None in pack")
                      : (g->take ? "Pack full" : "Pantry full"));
        return;
    }
    char msg[80];
    snprintf(msg, sizeof msg, "%s   %s  x %d", g->take ? "Packed" : "Stored", item(id)->name, n);
    note(g, msg);
    g->save = 1;
    g->sound = CHIME;
}

Needlework decor(const Save *p) {
    int fabric = p->flags & DECOR ? 1 : p->fabric;
    int shelf = p->shelf ? p->shelf : (p->flags & DECOR ? 2 : 1);
    return (Needlework){fabric, p->emblem, shelf};
}

void openLoom(Game *g) {
    g->page = WEAVING;
    g->loom = decor(&g->p);
    g->notice = g->row = 0;
}
void loomInput(Game *g, Cmd c) {
    unsigned h = c.hit;
    if (h & (B | START)) {
        g->page = PLAY;
        return;
    }
    if (h & R) {
        openRoom(g);
        return;
    }
    if ((h & X) && (g->p.fleet & SHARED_LIGHT)) {
        g->folds = (Launch){.launch = LAUNCH_TICKS, .design = g->p.fleet};
        g->page = PAPER_FLEET;
        return;
    }
    // Only the preview changes until the player chooses to keep the work.
    if (h & Y) {
        openCloset(g);
        return;
    }
    g->row = (g->row + 3 + !!(h & DOWN) - !!(h & UP)) % 3;
    int d = !!(h & RIGHT) - !!(h & LEFT);
    if (g->row == 0)
        g->loom.fabric = (g->loom.fabric + 4 + d) % 4;
    if (g->row == 1)
        g->loom.emblem = (g->loom.emblem + 4 + d) % 4;
    if (g->row == 2)
        g->loom.shelf = 1 + (g->loom.shelf + 2 + d) % 3;
    if (h & A) {
        if (g->loom.fabric == 1)
            g->p.flags |= DECOR;
        else
            g->p.flags &= ~DECOR;
        g->p.fabric = g->loom.fabric;
        g->p.emblem = g->loom.emblem;
        g->p.shelf = g->loom.shelf;
        g->page = PLAY;
        g->save = 1;
        g->sound = CHIME;
        note(g, "Cottage decorated");
    }
}

void openCloset(Game *g) {
    Save *p = &g->p;
    g->previous =
        (Appearance){p->coat, p->hair, p->skin, p->style, p->features, p->outfit, p->stitching};
    g->atCloset = g->page == PLAY;
    g->trims = g->closeUp = false;
    g->row = g->notice = 0;
    g->spin = 0;
    g->page = DRESSING;
}

void restoreAppearance(Save *p, Appearance a) {
    p->outfit = a.outfit;
    p->coat = a.coat;
    p->hair = a.hair;
    p->skin = a.skin;
    p->style = a.style;
    p->features = a.features;
    p->stitching = a.stitching;
}

void dress(Game *g, bool accept) {
    if (accept) {
        g->save = 1;
        g->sound = CHIME;
    } else
        restoreAppearance(&g->p, g->previous);
    g->page = g->atCloset ? PLAY : WEAVING;
    if (g->atCloset && accept)
        note(g, "Ready for the road");
    g->atCloset = g->trims = false;
    g->closeUp = false;
    g->spin = 0;
    g->row = 0;
}

bool knowsSign(const Save *p, int sign) {
    switch (sign) {
    case SIGN_SUN:
    case SIGN_PINE:
    case SIGN_SWALLOW:
        return true;
    case SIGN_HARE:
        return p->flags & REED || broughtSign(p, sign);
    case SIGN_WING:
        return p->flags & HATCH || broughtSign(p, sign);
    case SIGN_KETTLE:
        return p->borrowers & HULL_LIT || broughtSign(p, sign);
    default:
        return false;
    }
}

// There is no face, complexion or build option on the cottage mirror.
// Inputs and labels both look up this same set of editable fields.
int lookRows(const Game *g) {
    return (g->page == DRESSING ? 4 : 5) - g->trims;
}
int lookRow(const Game *g, int row) {
    if (g->trims)
        return (g->page == DRESSING ? TRIM_DYE : FRAME_CUT) + row;
    if (g->page == DRESSING && row == 3)
        return CHANGE_OUTFIT;
    return COAT_DYE + row;
}
void tailor(Game *g, int change) {
    Save *p = &g->p;
    Tailoring *t = &p->stitching;
    int i = lookRow(g, g->row);
    if (i == CHANGE_OUTFIT) {
        int o = outfitRow(p->outfit);
        do {
            o = (o + change + noutfits) % noutfits;
        } while (!canWear(p, outfits[o].id));
        p->outfit = outfits[o].id;
        return;
    }
    if (i == CLOAK_SIGN) {
        // There are always at least three starting patterns. A new
        // friend unlocks a design without changing any existing selection.
        do {
            t->sign = (t->sign + change + CLOAK_SIGNS) % CLOAK_SIGNS;
        } while (!knowsSign(p, t->sign));
        return;
    }
    int *part[] = {&p->coat,     &p->style, &p->hair, &p->skin,
                   &p->features, &t->cut,   &t->trim, &t->streak};
    static const int counts[] = {DYES_COAT, HAIRCUTS,  DYES_HAIR,   SKIN_TONES,
                                 FEATURES,  BODY_CUTS, THREAD_DYES, THREAD_DYES};
    _Static_assert(COUNT(part) == COUNT(counts), "every choice wraps in both directions");
    _Static_assert(COUNT(part) == CLOAK_SIGN, "appearance rows");
    *part[i] = (*part[i] + change + counts[i]) % counts[i];
}
