#include "room.h"

// Tea retains the cupboard field from the first preview.
#define PANTRY_ITEMS(F)                                                                            \
    F(SUN_TEA, stored)                                                                             \
    F(STARBLOOM, storedHerbs)                                                                      \
    F(TROUT, storedFish)                                                                           \
    F(COMB, storedHoney) F(SKY_GLASS, storedGlass) F(NECTAR, storedCordial) F(SUPPER, storedSupper)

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
        g->row = (g->row + ngoods + !!(h & DOWN) - !!(h & UP)) % ngoods;
        if (h & (LEFT | RIGHT | L | R))
            g->take = !g->take;
        g->notice = 0;
        return;
    }
    if (!(h & (A | X)))
        return;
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
        Save *p = &g->p;
        g->previous = (Appearance){p->coat, p->hair, p->skin, p->style, p->features};
        g->row = 0;
        g->page = DRESSING;
        g->closeUp = false;
        g->spin = 0;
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

void dress(Game *g, bool accept) {
    if (accept) {
        g->save = 1;
        g->sound = CHIME;
    } else {
        g->p.coat = g->previous.coat;
        g->p.hair = g->previous.hair;
        g->p.skin = g->previous.skin;
        g->p.style = g->previous.style;
        g->p.features = g->previous.features;
    }
    g->page = WEAVING;
    g->closeUp = false;
    g->spin = 0;
    g->row = 0;
}
