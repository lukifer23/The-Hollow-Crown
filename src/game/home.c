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
// A spoonful in the big room never has to make a detour through a full pack.
bool spendFromShelf(Save *p, int id) {
    if (!homePot(p) || inPantry(p, id) <= 0)
        return false;
    switch (id) {
#define SPEND(i, field) case i: p->field--; return true;
        PANTRY_ITEMS(SPEND)
#undef SPEND
    default:
        return false;
    }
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
    switch (id) {
#define SET(i, field)                                                                              \
    case i:                                                                                        \
        next.field -= delta;                                                                       \
        break;
        PANTRY_ITEMS(SET)
#undef SET
    default:
        return 0;
    }
    *p = next;
    return n;
}
void openPantry(Game *g) {
    g->page = PANTRY;
    g->take = false;
    g->notice = g->row = 0;
}
void pantryInput(Game *g, Cmd c) {
    unsigned h = c.hit;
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
