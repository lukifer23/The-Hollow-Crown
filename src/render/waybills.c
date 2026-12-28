#include "interface.h"
#include "dungeon.h"

// The burnished clip, a coloured band and a punched hole repeat on each
// paper. The destination and the next action can both be read without it.
static void parcelTag(int x, int y, int w, int symbol, Color ink, const char *name) {
    rect(x, y + 3, w, 58, 0x0a0d1a, 240);
    rect(x, y, w, 58, 0xf6e4ba, 255);
    rect(x, y, 7, 58, ink, 255);
    rect(x + w - 19, y + 21, 5, 17, 0xcba878, 255);
    rect(x + w - 24, y + 26, 15, 6, INK, 255);
    rect(x + w - 16, y + 28, 24, 2, 0xbe8057, 255);
    icon(x + 13, y + 13, 32, symbol, ink);
    label(x + 54, y + 17, 0, INK, "%s", name);
}

static void bottomSlip(const char *buttons) {
    panel(14, 419, 612, 49);
    label(-320, 432, 0, GOLD, "%s", buttons);
}

static void pressBoard(const Consignment *c) {
    static const char *const things[] = {"Hinges", "Bells", "Receipt"};
    static const char *const towns[] = {"Brindlewick", "Windmere", "Bellwater"};
    static const int symbols[] = {I_HAMMER, I_BELL, I_BOOK};
    static const int signs[] = {I_HAMMER, I_BLOOM, I_TEA};
    static const char *const help[] = {"Who needs shutters by the apple trees?",
        "Who will call the guests to supper?", "Leave Talla a copy here at the forge."};
    panel(14, 12, 612, 398);
    label(-320, 27, 1, GOLD, "The address press");
    label(-320, 78, 0, CREAM, "Hinges for the hives. Bells for the inn.");
    label(-320, 105, 0, MUTED, "Talla keeps the receipt.");
    for (int i = 0; i < 3; i++) {
        int y = 144 + i * 65, k = c->turn[i];
        bool hot = c->row == i;
        rect(35, y, 566, 56, hot ? SELECTED : INK, 235);
        if (hot)
            rect(36, y, 5, 56, GOLD, 255);
        icon(56, y + 13, 29, symbols[i], hot ? GOLD : TEAL);
        label(100, y + 16, 0, CREAM, "%s", things[i]);
        label(236, y + 16, 0, MUTED, "to");
        if (hot) {
            label(299, y + 16, 0, GOLD, "<");
            label(568, y + 16, 0, GOLD, ">");
        }
        icon(335, y + 13, 29, signs[k], hot ? GOLD : TEAL);
        label(377, y + 16, 0, hot ? GOLD : CREAM, "%s", towns[k]);
    }
    label(-320, 345, 0, c->message == BAD_CUT ? RUST : TEAL, "%s",
          c->message == BAD_CUT ? "This line needs a different address." : "Up / Down   Pick a line     Left / Right   Turn");
    label(-320, 375, 0, CREAM, "%s", c->hint ? help[c->row] : "The three brass wheels turn separately.");
    bottomSlip("A   Stamp       Y   Clue       B   Leave");
}

static const char *crateStory(const Game *g) {
    const Consignment *c = &g->parcel;
    bool inn = c->site == INN_CASE;
    unsigned k = g->p.parcels;
    if (c->mode == LABEL_COPY && inn && (g->p.inn & INN_OPENED))
        return "The supper queue stretches round the crate. Hettie tries the two little hinges. 'How am I meant to ring these?'";
    if (c->mode == LABEL_COPY)
        return inn ? "A pair of hinges, no bigger than a thumb. Hettie holds one to her ear. 'If this is a supper bell, no wonder we're empty.'"
                   : "A bee walks all the way round the rim of a brass bell. Then she goes home. The hive has no door.";
    if (c->mode == DELIVERY_FIT)
        return inn ? "Someone has left a beam over the blue crate. A bell for soup and a second for pudding. Hettie hands you the string."
                   : "The carpenter has left two little shutters. The bees are coming and going through a hole below them. The wind gets in above.";
    if (c->message == ADDRESSED)
        return "Under the fresh ink are two much older cuts. The press copied those addresses onto the driver's sheet. The crate labels were right all along.";
    if (c->site == PRESS_CASE)
        return "Two new addresses gleam on the brass. The drivers have taken the loads. The last screws and strings are waiting at each crate.";
    if (k & (inn ? GUEST_BELL : BEE_SHUTTER))
        return inn ? (g->p.inn & INN_OPENED)
                   ? "The guests come to the first bell. At the second, the driver comes back with a spoon in each pocket."
                   : "Hettie rings for soup. No guests yet. From the road, six cart drivers arrive for pudding."
                   : "A bee pushes the new shutter with both front feet. She shuts it, opens it, shuts it again and comes out through the hole.";
    if ((k & BOTH_LABELS) == BOTH_LABELS)
        return "Neither string has been untied. Both labels are right. What does the driver read when the cart comes to a fork?";
    return inn ? "The label reads HIVE SHUTTERS. Someone has drawn three apples and a very small key. Windmere. How did it get here?"
               : "The label reads SUPPER BELLS. Below it, a blue bowl. Bellwater. Even the spelling is right.";
}

static void readCrate(const Game *g) {
    const Consignment *c = &g->parcel;
    bool inn = c->site == INN_CASE, press = c->site == PRESS_CASE;
    bool copy = c->mode == LABEL_COPY, fit = c->mode == DELIVERY_FIT;
    bool done = completed(&g->p, Q_ADDRESS);
    const char *name = inn ? "Bellwater inn" : press ? "Talla's forge" : "Windmere orchard";
    bool wrong = !(g->p.parcels & NEW_PLATE);
    bool bells = inn != wrong;
    panel(14, 12, 612, 398);
    label(-320, 28, 1, GOLD, "What the bees ordered");
    parcelTag(37, 89, 270, press ? I_HAMMER : inn ? I_TEA : I_BLOOM, 0x28586a, name);
    parcelTag(329, 89, 265, press ? I_BOOK : bells ? I_BELL : I_MEND, 0x994126,
            press ? "The new plate" : bells ? "Supper bells" : "Tiny hinges");
    paragraph(crateStory(g), 47, 173, 540, CREAM);
    rect(46, 278, 547, 2, GOLD, 112);
    if (copy || fit) {
        label(-320, 305, 0, TEAL, "%s", copy ? "Leave the load. Copy the label." :
              inn ? "Hang both bells from the beam." : "Fit the shutters to the hive.");
        label(-320, 348, 0, MUTED, "%s", copy ?
              (g->p.parcels ? "You have the other label already." : "Keep the copy in your journal.") :
              "No coins or tools needed.");
        bottomSlip(copy ? "A   Copy the label       B   Later" : inn ? "A   Hang the bells       B   Later" :
                   "A   Fit the hinges       B   Later");
        return;
    }
    if (c->message == HUNG_UP || c->message == ADDRESSED)
        label(-320, 293, 0, GOLD, "%s    /    +%d XP", done ? "Both crews home" :
              press ? "Loads sent" : "Fitted", c->xp);
    else
        label(-320, 293, 0, GOLD, "%s", c->message == COPIED ? "Label copied" : "Copied in your journal");
    paragraph(done ? "Orders are open at both crates and the press. See Money to check them from the road." :
              parcelChapter(&g->p)->hint, 47, 332, 542, TEAL);
    bottomSlip(done ? "A   Close      Use this crate again for orders" : "X   Track this story       A / B   Close");
}

static void showWork(const Game *g, const WorkOrder *o) {
    const Consignment *c = &g->parcel;
    const Save *p = &g->p;
    int n = c->row;
    bool sent = p->parcels & (TRADE_SENT << n), back = p->parcels & (RETURN_BOUGHT << n);
    if (!o) {
        icon(385, 113, 64, I_BOOK, MUTED);
        Business b = business(p, n);
        bool heard = farState(p, farStopOf(sites[b.site].area)) != PLACE_HIDDEN;
        paragraph(heard ? "A shop here takes orders. Step inside and its name will go in your book."
                        : "A blank page. Word of this place hasn't reached you yet.", 258, 196, 326, CREAM);
        if (heard)
            paragraph(c->accounts ? "Press A to find the door."
                                  : "Find the door from Money in your Pack.", 258, 299, 326, TEAL);
        return;
    }
    label(255, 104, 0, GOLD, "%s", sent ? back ? "Both trips paid" : "A parcel for you" : "Outward load");
    if (back) {
        paragraph(o->delivery, 255, 146, 333, CREAM);
        label(255, 270, 0, TEAL, "Sent   %d %s", o->units, item(o->need)->name);
        label(255, 306, 0, TEAL, "Got   %s", item(o->back)->name);
        return;
    }
    if (!sent) {
        paragraph(o->use, 255, 141, 336, CREAM);
        label(255, 209, 0, GOLD, "Send %d %s", o->units, item(o->need)->name);
        label(255, 242, 0, TEAL, "Have %d     /     Earn %d coins", stock(p, o->need), o->pay);
        paragraph(o->source, 255, 285, 339, MUTED);
        return;
    }
    label(255, 146, 0, CREAM, "1 %s", item(o->back)->name);
    label(255, 180, 0, GOLD, "Pay %d coins", returnPrice(p, n));
    label(255, 226, 0, TEAL, "Regular fare   %d", o->price);
    if (business(p, n).owned)
        label(255, 256, 0, TEAL, "Your share   -1");
    const char *route = returnRoute(p, n);
    if (route)
        label(255, 286, 0, TEAL, "%s   -1", route);
    label(255, 325, 0, MUTED, "Yours to buy once.");
}

static void ordersPage(const Game *g) {
    const Consignment *c = &g->parcel;
    const Save *p = &g->p;
    panel(14, 12, 612, 398);
    label(40, 29, 1, GOLD, "The order book");
    icon(470, 32, 27, I_COIN, GOLD);
    label(510, 35, 0, CREAM, "%d", p->gold);
    rect(37, 79, 556, 2, GOLD, 139);
    for (int i = 0; i < BUSINESSES; i++) {
        const WorkOrder *o = orderFor(p, i);
        bool sent = p->parcels & (TRADE_SENT << i), back = p->parcels & (RETURN_BOUGHT << i);
        bool on = i == c->row;
        int y = 98 + i * 32;
        if (on) {
            rect(34, y, 200, 32, SELECTED, 255);
            rect(34, y + 2, 4, 28, GOLD, 255);
        }
        icon(46, y + 3, 25, !o ? I_BOOK : back ? I_CHECK : sent ? I_PACK : I_PIN, on ? GOLD : TEAL);
        if (o)
            label(81, y + 4, 0, on ? GOLD : CREAM, "%s", o->crew);
        else {
            Business b = business(p, i);
            if (farState(p, farStopOf(sites[b.site].area)) != PLACE_HIDDEN)
                label(81, y + 4, 0, on ? GOLD : MUTED, "%s", b.place);
            else
                label(81, y + 4, 0, on ? GOLD : MUTED, "Page %d", i + 1);
        }
    }
    const WorkOrder *order = orderFor(p, c->row);
    showWork(g, order);
    const char *issue = orderProblem(p, c->row);
    bool paid = p->parcels & (RETURN_BOUGHT << c->row);
    label(-320, 370, 0, paid || !g->notice ? TEAL : RUST, "%s",
          paid ? "Both receipts are in this book." : g->notice ? g->msg :
          issue ? issue : c->accounts ? "Sign at either crate or at the press." : "Read the slip before you sign.");
    bool door = !order && farState(p, farStopOf(sites[business(p, c->row).site].area)) != PLACE_HIDDEN;
    bottomSlip(c->accounts ? order ? "Up / Down     A   Pin the press     B   Money"
                           : door ? "Up / Down     A   Pin the door      B   Money"
                                  : "Up / Down      B   Money" :
               issue ? "Up / Down   Pick an order       B   Leave" :
               "Up / Down      A   Read slip      B   Leave");
}

static void signPage(const Game *g) {
    const Consignment *c = &g->parcel;
    const Save *p = &g->p;
    const WorkOrder *o = orderFor(p, c->row);
    if (!o)
        return;
    bool paid = c->mode == READ_RECEIPT;
    bool buying = c->mode == RETURN_CONFIRM || (paid && c->message == BOUGHT_CARGO);
    int id = buying ? o->back : o->need;
    panel(14, 12, 612, 398);
    label(-320, 29, 1, GOLD, "%s", paid ? buying ? "In your pack" : "Load sent" :
          buying ? "Buy the return parcel?" : "Send these goods?");
    parcelTag(42, 94, 241, I_PEOPLE, 0x305b74, o->crew);
    parcelTag(303, 94, 284, I_PACK, 0x893e2b, item(id)->name);
    if (paid) {
        label(-320, 177, 0, TEAL, "%s %d coins    /    Purse %d", buying ? "Paid" : "Earned",
              buying ? c->focus : o->pay, p->gold);
        paragraph(buying ? item(id)->detail : o->delivery, 48, 226, 537, CREAM);
        label(-320, 358, 0, GOLD, "%s", buying ? "Both trips paid. See your Pack." : "One return parcel. Buying it is optional.");
        bottomSlip("A / B   Order book");
    } else {
        int change = buying ? 1 : -o->units;
        label(51, 184, 0, CREAM, "%s %d %s", buying ? "Receive" : "Send", buying ? 1 : o->units, item(id)->name);
        label(51, 221, 0, TEAL, "Pack      %d   to   %d", stock(p, id), stock(p, id) + change);
        label(51, 263, 0, CREAM, "%s %d coins", buying ? "Pay" : "Earn", buying ? c->focus : o->pay);
        label(51, 301, 0, TEAL, "Purse    %d   to   %d", p->gold, p->gold + (buying ? -c->focus : o->pay));
        label(-320, 359, 0, GOLD, "%s", g->notice ? g->msg : "Once only. B keeps everything as it is.");
        bottomSlip(buying ? "A   Buy parcel       B   Cancel" : "A   Send load       B   Cancel");
    }
}

void parcelPanel(const Game *g) {
    const Consignment *c = &g->parcel;
    rect(0, 0, 640, 480, INK, 146);
    if (c->mode == PLATE_FIT)
        pressBoard(c);
    else if (c->mode == ORDER_BOOK)
        ordersPage(g);
    else if (c->mode >= ORDER_CONFIRM || c->message >= WORK_PAID)
        signPage(g);
    else
        readCrate(g);
}
