#include "dungeon.h"
#include "interface.h"
#include <stdio.h>

// What everything you own has made, on one page. No sums to do.
void moneyPanel(const Game *g) {
    const Save *p = &g->p;
    int each = coinsEachDay(p), waiting = 0, owned = 0;
    rect(0, 0, 640, 480, INK, 124);
    panel(23, 14, 594, 452);
    icon(48, 31, 30, I_COIN, GOLD);
    label(90, 28, 1, GOLD, "Money");
    icon(467, 34, 26, I_COIN, GOLD);
    label(500, 36, 0, CREAM, "%d", p->gold);
    rect(48, 70, 545, 2, GOLD, 132);
    for (int k = 0; k < BUSINESSES; k++) {
        Business b = business(p, k);
        int y = 80 + 27 * k;
        bool hot = g->row == k;
        if (hot)
            rect(42, y - 1, 556, 27, SELECTED, 255);
        icon(50, y + 2, 21, k == WAGON_TRADE ? I_PACK : k == INN_TRADE ? I_HOME : I_HEART, b.owned ? GOLD : MUTED);
        char name[64];
        bool heardOf = k < FIRST_SHOP || farState(p, farStopOf(sites[b.site].area)) != PLACE_HIDDEN;
        snprintf(name, sizeof name, b.known ? "%s" : !heardOf ? "Somewhere a long way off" : k == WAGON_TRADE ? "A wagon in %s" : k == INN_TRADE ? "An inn at %s" : "A shop in %s", b.known ? b.name : b.place);
        label(82, y + 2, 0, hot ? GOLD : b.known ? CREAM : MUTED, "%s", name);
        if (b.owned) {
            label(352, y + 2, 0, TEAL, "%d a day", b.rate);
            label(464, y + 2, 0, b.waiting ? GOLD : MUTED, "%d waiting", b.waiting);
            owned++;
            waiting += b.waiting;
        } else if (b.known)
            label(352, y + 2, 0, MUTED, "%d coins to start", b.cost);
    }
    rect(48, 301, 545, 1, MUTED, 110);
    Business b = business(p, g->row);
    char text[200];
    if (!b.known && g->row == WAGON_TRADE)
        snprintf(text, sizeof text, "There's an orange wagon at the south end of Brindlewick, and it's lost a wheel. Help the family it belongs to, and they'll want a partner.");
    else if (!b.known && g->row == INN_TRADE)
        snprintf(text, sizeof text, "An old inn by the road at Bellwater. There'll be a board outside it, once the bell has rung.");
    else if (!b.known && farState(p, farStopOf(sites[b.site].area)) == PLACE_HIDDEN)
        snprintf(text, sizeof text, "There's somebody out there who'd like a partner. Keep walking, and one day you'll knock at their door.");
    else if (!b.known)
        snprintf(text, sizeof text, "There's a business here that would like a partner. It's in %s, behind a door you haven't knocked at.", b.place);
    else if (b.cost && b.more > 0)
        snprintf(text, sizeof text, "%s. Pay %d coins once, and get %d more every day. You'll have it all back in %d day%s.", b.next, b.cost, b.more, payback(&b),
                 payback(&b) == 1 ? "" : "s");
    else if (b.cost)
        snprintf(text, sizeof text, "%s, for %d coins.", b.next, b.cost);
    else
        snprintf(text, sizeof text, "Everything's paid for. The jar stops at %d coins, and then it waits for you.", b.most);
    paragraph(text, 52, 309, 532, CREAM);
    if (g->notice)
        label(-320, 372, 0, GOLD, "%s", g->msg);
    else if (owned)
        label(-320, 372, 0, TEAL, "Altogether   %d a day   /   %d waiting", each, waiting);
    else
        label(-320, 372, 0, TEAL, "Pay once. Coins come in while you're out walking.");
    label(-320, 399, 0, MUTED, "Go and see them to pay, or to empty your jar.");
    label(-320, 432, 0, CREAM, "Up / Down      A  Show me the way      B  Back");
}
