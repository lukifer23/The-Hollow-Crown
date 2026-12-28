#include "game.h"

typedef struct {
    int site, item, count, coins;
    const char *label;
} Find;
static const Find finds[FIND_IDS] = {
    [FIND_KITE_BRACE] = {FORGE_STRAP, NO_ITEM, 1, 0, "Kite strap"},
    [FIND_HEM] = {HALL_LINING, NO_ITEM, 0, 9,
                  "Sewn into the lining for whoever took the last watch."},
    [FIND_FILTER] = {SIEVE, SKY_GLASS, 2, 0,
                     "Tiny blue panes. A sieve caught them before they reached the pumps."},
    [FIND_SOOT] = {CHIMNEY_SHELF, SKY_GLASS, 1, 4, "The sweep kept every spark that hardened."},
    [FIND_PASSAGE] = {FERRY_PURSE, NO_ITEM, 0, 12, ""},
    [FIND_BUOY] = {LOCK_BOX, NECTAR, 2, 5,
                   "'A dip in the lock? Dry your socks. Have a drink on us.'"},
};
_Static_assert(COUNT(((Save *)0)->recovered) == FIND_IDS, "extend the traveler's cache record");
_Static_assert(LOCK_BOX - FORGE_STRAP + 1 == FIND_IDS, "each site has one cache");

static int findId(int site) {
    for (int i = 0; i < FIND_IDS; i++)
        if (finds[i].site == site)
            return i;
    return -1;
}
bool findReady(const Save *p, int site) {
    switch (site) {
    case FORGE_STRAP:
        return p->watch & MOULD_FREE;
    case HALL_LINING:
        return p->watch & WATCH_GLASS;
    case SIEVE:
        return p->skyworks & CATS_EYE;
    case CHIMNEY_SHELF:
        return p->skyworks & SAW_RISE;
    case FERRY_PURSE:
        return p->keeper & COURT_SIGNAL;
    case LOCK_BOX:
        return p->amber & FAIR_SPAN;
    }
    return false;
}
static unsigned full(Find f) {
    return (unsigned)(f.count + 16 * f.coins);
}
bool validFinds(const Save *p) {
    for (int i = 0; i < FIND_IDS; i++) {
        int v = p->recovered[i];
        if (!v)
            continue;
        Find f = finds[i];
        if (!findReady(p, f.site) || (v & 15) > f.count || (v >> 4) > f.coins)
            return false;
    }
    return true;
}
bool findEmpty(const Save *p, int site) {
    int id = findId(site);
    return id < 0 || p->recovered[id] == full(finds[id]);
}
void openFind(Game *g, int site) {
    Save *p = &g->p;
    int id = findId(site);
    if (id < 0 || p->area != sites[site].area || !findReady(p, site) || findEmpty(p, site))
        return;
    Find f = finds[id];
    int was = p->recovered[id];
    int goods = f.count - (was & 15), pay = f.coins - (was >> 4);
    if (pay > MAX_COINS - p->gold)
        pay = MAX_COINS - p->gold;
    // Neither a full pack nor a full purse forfeits the other half.
    // The strap has no inventory slot. Its recovery IS ownership.
    if (f.item) {
        int room = 99 - stock(p, f.item);
        if (goods > room)
            goods = room;
        if (goods && !changeStock(p, f.item, goods))
            return;
    }
    p->gold += pay;
    p->recovered[id] = (uint8_t)(was + goods + 16 * pay);
    if (goods || pay) {
        g->save = 1;
        g->sound = id == FIND_KITE_BRACE ? STEEL : CHIME;
    }
    g->page = TALK;
    g->dialog = site;
    g->speaking = g->stories.mode = g->notice = 0;
    if (id == FIND_KITE_BRACE) {
        snprintf(g->msg, sizeof g->msg,
                 "A spring sewn inside the leather! Kite strap fitted. A perfect guard away from "
                 "training gives back 24 stamina.");
        return;
    }
    const char *detail = id != FIND_PASSAGE ? f.label
                         : (p->keeper & RAISED_WING)
                             ? "The raised wing has pulled up a pouch. 'For the next boat down.'"
                             : "The horn shook a pouch from its pipe. 'For the next boat down.'";
    char taken[48] = "", coins[24] = "";
    if (pay)
        snprintf(coins, sizeof coins, "%s%d coin%s.", goods ? " " : "", pay, pay == 1 ? "" : "s");
    if (goods)
        snprintf(taken, sizeof taken, "%s x%d.", item(f.item)->name, goods);
    if (!findEmpty(p, site)) {
        const char *left = (p->recovered[id] & 15) != f.count
                               ? "Make room in your pack. The rest stays here."
                               : "Leave room in your purse. The rest stays here.";
        snprintf(g->msg, sizeof g->msg, "%s%s%s%s", taken, coins, (pay || goods) ? " " : "", left);
    } else
        snprintf(g->msg, sizeof g->msg, "%s %s%s", detail, taken, coins);
}
