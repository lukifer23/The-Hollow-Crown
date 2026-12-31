#include "dungeon.h"
#include "interface.h"
#include <stdio.h>

// At the inn, compare the five real jobs. A quote leaves the choice of
// materials at the work site, even when the whole job is in the pack.
static void repairList(const Save *p, const Business *b, int pick) {
    InnPlan plan = innPlan(p, true);
    bool open = p->inn & INN_OPENED;
    if (open) {
        label(49, 92, 0, CREAM, "Open for guests");
        label(284, 92, 0, TEAL, "+%d a day per job", b->more);
    } else if (b->owned) {
        label(49, 92, 0, CREAM, "Keys paid for");
        label(284, 92, 0, TEAL, "Mend %d more to open", plan.jobs);
    } else {
        label(49, 92, 0, CREAM, "Keys   %d coins", INN_PRICE);
        label(284, 92, 0, TEAL, "Mend any %d to open", OPENING);
    }
    label(49, 133, 0, MUTED, "Job");
    label(253, 133, 0, MUTED, "Pack / need");
    label(483, 133, 0, MUTED, "Or pay");
    for (int i = 0; i < REPAIRS; ++i) {
        int y = 164 + 29 * i;
        const Repair *r = repairs + i;
        if (i == pick) {
            rect(38, y - 3, 560, 27, SELECTED, 255);
            label(42, y, 0, GOLD, ">");
        }
        label(60, y, 0, i == pick ? GOLD : CREAM, "%s", r->name);
        if (mended(p, i)) {
            label(253, y, 0, TEAL, "Mended");
            continue;
        }
        int have = stock(p, r->goods.item), need = r->goods.count;
        label(253, y, 0, have >= need ? TEAL : CREAM, "%d/%d  %s", have, need, item(r->goods.item)->name);
        label(483, y, 0, CREAM, "%d coins", r->coins);
    }
    rect(48, 319, 544, 1, MUTED, 130);
    if (open) {
        const Repair *r = repairs + pick;
        int shortBy = r->goods.count - stock(p, r->goods.item);
        label(49, 330, 0, GOLD, "%s", r->job);
        if (shortBy > 0)
            label(49, 360, 0, CREAM, "Find %d more %s or pay %d coins.", shortBy, item(r->goods.item)->name, r->coins);
        else
            label(49, 360, 0, TEAL, "You can do this job with what you have.");
    } else {
        label(49, 330, 0, GOLD, "Least still needed to open");
        label(49, 360, 0, CREAM, "Coins alone   %d", b->cost);
        label(307, 360, 0, TEAL, "With your pack   %d", plan.coins);
    }
    label(49, 399, 0, MUTED, "Press X at a repair to offer goods instead.");
    label(-320, 438, 0, CREAM, b->owned ? "Up / Down   A  Find job   B  Back" : "A  Find sale board       B  Back");
}

static void statement(const Game *g, const Business *b) {
    const Save *p = &g->p;
    int k = g->row;
    icon(48, 31, 30, k == WAGON_TRADE ? I_PACK : k == INN_TRADE ? I_HOME : I_HEART, GOLD);
    label(90, 28, 1, GOLD, "%s", b->name);
    icon(484, 34, 23, I_COIN, GOLD);
    label(517, 36, 0, CREAM, "%d", p->gold);
    rect(48, 70, 545, 2, GOLD, 132);
    if (k == INN_TRADE && (!(p->inn & INN_OPENED) || (unsigned)g->money.repair < REPAIRS)) {
        repairList(p, b, g->money.repair);
        return;
    }
    int take = canCollect(p, b->waiting);
    label(50, 91, 0, CREAM, "%s   /   %s", b->place, k == WAGON_TRADE ? "Iris" :
          k == INN_TRADE ? "The inn desk" : counters[k - FIRST_SHOP].keeper);
    if (b->owned) {
        label(50, 127, 0, GOLD, "%d of %d waiting", b->waiting, b->most);
        label(396, 127, 0, TEAL, "%d a day", b->rate);
        rect(51, 161, 532, 8, MUTED, 100);
        rect(51, 161, 532 * b->waiting / b->most, 8, GOLD, 255);
        label(50, 190, 0, CREAM, "Fits in purse   %d", take);
        label(321, 190, 0, CREAM, "Left there   %d", b->waiting - take);
        label(50, 221, 0, TEAL, "%s", b->waiting > take ? "Make room. The rest will wait for you." :
              b->waiting == b->most ? "Full! Collect before you earn more." :
              k == WAGON_TRADE ? "At the wagon, open Ledger and press A." :
              k == INN_TRADE ? "At the desk, choose Empty the till." : "Choose Your jar. Press A to collect.");
    } else {
        label(50, 135, 0, GOLD, "A first share");
        paragraph("Pay in person. Coins come in as you travel. Sleeping or leaving the game never costs you anything.", 50, 169, 530, CREAM);
    }
    rect(48, 259, 545, 1, MUTED, 130);
    if (b->next) {
        label(50, 279, 0, GOLD, "%s", b->next);
        label(50, 310, 0, CREAM, "%d coins     /     +%d a day", b->cost, b->more);
        label(50, 340, 0, TEAL, p->gold < b->cost ? "Short by %d" : "%d left after paying",
              p->gold < b->cost ? b->cost - p->gold : p->gold - b->cost);
        if (k == INN_TRADE) {
            const Repair *r = repairs + innPlan(p, false).first;
            label(50, 385, 0, MUTED, "Or offer %s x%d on the job.", item(r->goods.item)->name, r->goods.count);
        } else
            label(50, 385, 0, MUTED, "Earn that back in %d days if you collect.", payback(b));
    } else {
        label(50, 279, 0, GOLD, "All improvements paid for");
        paragraph(k == WAGON_TRADE ? "Look at the signs by your stops. Each crew you supply adds a coin a day on that run." :
                  k == INN_TRADE ? "Bram can cook for paying guests. Put fish, honeycomb or starbloom in the larder at the desk." :
                  "Your share keeps paying as you travel. At the counter you can come back for coins whenever you like.",
                  50, 314, 530, CREAM);
    }
    label(-320, 438, 0, CREAM, k == INN_TRADE && b->next ? "X  Repairs     A  Find desk     B  Back" :
                                                           "A  Show me the way       B  Back");
}

// What everything you own has made, on one page. No sums to do.
void moneyPanel(const Game *g) {
    const Save *p = &g->p;
    int each = 0, waiting = 0, owned = 0;
    Business b = business(p, g->row);
    rect(0, 0, 640, 480, INK, 124);
    panel(23, 14, 594, 452);
    if (g->money.details && b.known) {
        statement(g, &b);
        return;
    }
    icon(48, 31, 30, I_COIN, GOLD);
    label(90, 28, 1, GOLD, "Money");
    icon(467, 34, 26, I_COIN, GOLD);
    label(500, 36, 0, CREAM, "%d", p->gold);
    rect(48, 70, 545, 2, GOLD, 132);
    for (int k = 0; k < BUSINESSES; k++) {
        Business line = k == g->row ? b : business(p, k);
        int y = 80 + 27 * k;
        bool hot = g->row == k;
        if (hot)
            rect(42, y - 1, 556, 27, SELECTED, 255);
        icon(50, y + 2, 21, k == WAGON_TRADE ? I_PACK : k == INN_TRADE ? I_HOME : I_HEART, line.owned ? GOLD : MUTED);
        char name[64];
        bool heardOf = k < FIRST_SHOP || farState(p, farStopOf(sites[line.site].area)) != PLACE_HIDDEN;
        snprintf(name, sizeof name, line.known ? "%s" : !heardOf ? "Somewhere a long way off" : k == WAGON_TRADE ? "A wagon in %s" : k == INN_TRADE ? "An inn at %s" : "A shop in %s", line.known ? line.name : line.place);
        label(82, y + 2, 0, hot ? GOLD : line.known ? CREAM : MUTED, "%s", name);
        if (line.owned) {
            if (line.waiting == line.most)
                label(352, y + 2, 0, GOLD, "Full");
            else {
                each += line.rate;
                label(352, y + 2, 0, TEAL, "%d a day", line.rate);
            }
            label(464, y + 2, 0, line.waiting ? GOLD : MUTED, "%d waiting", line.waiting);
            owned++;
            waiting += line.waiting;
        } else if (line.known)
            label(352, y + 2, 0, MUTED, "%d coins to start", k == INN_TRADE ? INN_PRICE : line.cost);
    }
    rect(48, 301, 545, 1, MUTED, 110);
    char text[200];
    if (!b.known && g->row == WAGON_TRADE)
        snprintf(text, sizeof text, "Help the family with the broken orange wagon at the south end of Brindlewick.");
    else if (!b.known && g->row == INN_TRADE)
        snprintf(text, sizeof text, "Ring the bell in Brindlewick. Then look for a board outside the inn at Bellwater.");
    else if (!b.known && farState(p, farStopOf(sites[b.site].area)) == PLACE_HIDDEN)
        snprintf(text, sizeof text, "Somewhere out there a shop needs a partner. Keep an eye out for new towns.");
    else if (!b.known)
        snprintf(text, sizeof text, "A shop in %s needs a partner. Press A to find its door.", b.place);
    else if (g->row == INN_TRADE && !(p->inn & INN_OPENED)) {
        InnPlan plan = innPlan(p, true);
        if (!b.owned)
            snprintf(text, sizeof text, "Keys cost %d coins. Mend any three things with coins or supplies. Press Y to compare.", INN_PRICE);
        else if (plan.coins)
            snprintf(text, sizeof text, "Open after %d more job%s. With what's in your pack you can finish for %d coin%s.",
                     plan.jobs, plan.jobs == 1 ? "" : "s", plan.coins, plan.coins == 1 ? "" : "s");
        else
            snprintf(text, sizeof text, "You have supplies for the repairs. Open without spending another coin! Press Y for the list.");
    } else if (b.waiting && b.waiting == b.most)
        snprintf(text, sizeof text, "Full! Visit to collect before more coins can come in. They'll keep until you visit.");
    else if (b.cost && b.more > 0)
        snprintf(text, sizeof text, "%s. Pay %d coins once, and get %d more every day. You'll have it all back in %d day%s.", b.next, b.cost, b.more, payback(&b),
                 payback(&b) == 1 ? "" : "s");
    else if (b.cost)
        snprintf(text, sizeof text, "%s, for %d coins.", b.next, b.cost);
    else
        snprintf(text, sizeof text, "Everything's paid for. The jar stops at %d coins, and then it waits for you.", b.most);
    paragraph(text, 52, 309, 532, CREAM);
    if (g->notice)
        label(-320, 386, 0, GOLD, "%s", g->msg);
    else if (owned)
        label(-320, 386, 0, TEAL, "Altogether   %d a day   /   %d waiting", each, waiting);
    else
        label(-320, 386, 0, TEAL, "A share earns coins while you're out walking.");
    if (TOUCH_UI) {
        char fish[32] = "", club[32] = "", hunt[32] = "";
        if (p->fishPay) snprintf(fish,sizeof fish,"L1  Fathom %u    ",p->fishPay);
        if (p->clubPay) snprintf(club,sizeof club,"R1  Burdock %u    ",p->clubPay);
        if (p->huntPay) snprintf(hunt,sizeof hunt,"R2  Brock %u    ",p->huntPay);
        label(-320,437,0,CREAM,"%s%s%s%sA  Way    %sB  Back",fish,club,hunt,b.known ? "Y  Details    " : "",
              completed(p,Q_ADDRESS) ? "X  Orders    " : "");
        return;
    }
    if (p->fishPay || p->clubPay || p->huntPay) {
        char fish[32] = "", club[32] = "", hunt[32] = "";
        if (p->fishPay)
            snprintf(fish, sizeof fish, "  L1 Fathom %u", p->fishPay);
        if (p->clubPay)
            snprintf(club, sizeof club, "  R1 Burdock %u", p->clubPay);
        if (p->huntPay)
            snprintf(hunt, sizeof hunt, "  R2 Brock %u", p->huntPay);
        bool all = p->fishPay && p->clubPay && p->huntPay;
        label(-320, 411, 0, GOLD, "%s%s%s%s%s", !b.known ? "" : all ? "Y Info   " : "Y Details    /    ",
              all ? "Owed" : "Find pay", fish, club, hunt);
    } else
        label(-320, 411, 0, MUTED, b.known ? "Y  Details     /     Pay and collect in person" :
                                             "Visit to buy a share or collect your coins.");
    label(-320, 437, 0, CREAM, completed(p, Q_ADDRESS) ? "Up / Down    A  Way    X  Orders    B  Back" : "Up / Down      A  Show me the way      B  Back");
}
