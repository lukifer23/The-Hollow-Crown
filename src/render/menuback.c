#include "interface.h"
#include "roadtime.h"

enum {
    STAMP = 0x863f35, OCEAN = 0x306688, LINEN = 0xffe4af, PAPER_EDGE = 0xc09058,
    SEAM = 0x40567a, INDIGO = 0x1a2a49, DEEP_RED = 0xb94d3d
};

static void menuKeys(const char *keys) {
    rect(36, 411, 568, 2, SEAM, 255);
    label(-320, 424, 0, GOLD, "%s", keys);
}

// A piece of each inn's actual window, printed on the wrapping.
// The letters can still be delivered after changing the two tins.
static void parcelInk(int x, int y, int tin, int side, bool here) {
    Color ribbon = side ? OCEAN : STAMP;
    rect(x - 93, y - 37, 186, 80, PAPER_EDGE, 255);
    rect(x - 93, y - 37, 186, 68, LINEN, 255);
    rect(x - 94, y - 8, 188, 15, ribbon, 255);
    rect(x - 38, y - 38, 17, 82, ribbon, 255);
    rect(x - 41, y - 38, 2, 82, ribbon, 255);
    rect(x - 19, y - 38, 2, 82, ribbon, 255);
    for (int s = -1; s <= 1; s += 2) {
        int u = x - 30 + 17*s;
        inkFace((Point){u + 9*s, y-18}, (Point){u + 9*s, y+17}, (Point){x-30, y}, CREAM, 255);
        inkFace((Point){u + 6*s, y-13}, (Point){u + 6*s, y+12}, (Point){x-30, y}, ribbon, 255);
    }
    rect(x - 36, y - 6, 13, 13, GOLD, 255);
    rect(x + 20, y - 28, 55, 55, PAPER_EDGE, 255);
    rect(x + 22, y - 26, 51, 51, CREAM, 255);
    tinPrint(x + 47, y, tin, 4, ribbon);
    if (!here)
        rect(x - 94, y - 39, 188, 84, INK, 146);
}

static void twoLabels(const Game *g, bool pickup) {
    const Save *p = &g->p;
    const Haul *w = &g->haul;
    bool sent = p->postscript & BOTH_DELIVERED, east = w->turn[0] == ROADHOUSE_BOX;
    int sign = windowSign(p->roadLamps, east);
    label(-320, 24, 1, GOLD, "%s", pickup ? "All Roads Lead Somewhere" :
          east ? "Hettie's blue box" : "Marn's red box");
    if (pickup)
        paragraph(sent ? "One parcel gone. One to go. And a letter tucked under the string." :
                  "Under a very warm goose, two parcels. Both marked RETURN TO SENDER. Both sent back again.", 50, 76, 546, CREAM);
    else {
        label(-320, 72, 0, TEAL, "On the box   /   %s", cutoutName(sign));
        label(-320, 108, 0, CREAM, "%s", sent ? "The last parcel, and a letter on an old menu." :
              "Who gets which? Compare the labels.");
    }
    for (int i = 0; i < 2; ++i) {
        int x = 183 + i * 274, tin = windowSign(p->roadLamps, i);
        bool delivered = p->postscript & (i ? CUSHION_DELIVERED : KNOCKER_DELIVERED);
        bool pick = !delivered && (sent || i == w->row);
        rect(x - 130, 151, 260, 167, pick ? GOLD : SEAM, 255);
        rect(x - 126, 155, 252, 159, pick ? SELECTED : INDIGO, 255);
        label(-x, 160, 0, pick ? GOLD : MUTED, "%s%s", pick ? "> " : "",
              pickup ? (i ? "Bellwater" : "Brindlewick") : (i ? "Soft and square" : "A clanking ring"));
        parcelInk(x, 226, tin, i, !delivered);
        label(-x, 278, 0, delivered ? MUTED : CREAM, "%s", delivered ? "Delivered" :
              pickup ? (i ? "For Hettie" : "For Marn") : cutoutName(tin));
    }
    if (pickup) {
        paragraph(sent ? letterChapter(p)->hint : "Pick which way to go first. Either order will do. The goose is coming off duty.", 53, 338, 535, TEAL);
        menuKeys(sent ? "A   Check the address      B   Back" :
                 p->postscript ? "Left / right    A   Set course    B   Leave" :
                                 "Left / right    A   Take both    B   Leave");
    } else {
        const char *clue = w->turn[1] == 2 ? (east ? "Choose the soft square for Hettie. Press A." :
                  "Choose the clanking ring for Marn. Press A.") :
            w->turn[1] ? (east ? "For two tired knees. Best put your feet up." :
                  "For the one who knows every knock by heart.") :
            w->score ? "A note flutters out. Try the other parcel. Both are safe." :
                  "The sender traced a window on the paper. What else is on the label?";
        paragraph(clue, 53, 337, 535, w->score ? RUST : TEAL);
        menuKeys(sent ? "A   Deliver parcel and note     B   Wait" :
                 "Left / right    X   Hint    A   Post    B   Back");
    }
}

static void menuLetter(const Game *g) {
    const Haul *w = &g->haul;
    bool reread = w->mode == GOOSE_GUESTS;
    bool first = g->p.postscript & EAST_FIRST;
    bool east = reread ? (w->turn[1] == 1 ? first : !first) : w->turn[0] == ROADHOUSE_BOX;
    bool wrote = east == first;
    const char *words = east ?
        (wrote ? "Dear Marn, I tried your cushion. Heard myself say, oh, she knows. Forty years of writing on menus. Shall we have breakfast? Halfway, where the goose sits." :
                 "Dear Marn, yes. I will bring your cushion and sit on it. I should warn you, I look nothing like my handwriting.") :
        (wrote ? "Dear Hettie, your knocker woke the baby upstairs. Beautiful tone. Forty years of writing on menus. Come and have breakfast with me? Halfway, where the goose sits." :
                 "Dear Hettie, yes. I'll come. Your knocker's up. When it sounded the first time, I ran. I thought it was you.");
    label(-320, 24, 1, GOLD, "On the back of a menu");
    rect(55, 81, 539, 243, PAPER_EDGE, 255);
    rect(49, 75, 539, 243, LINEN, 255);
    for (int j = 0; j < 24; ++j)
        rect(68 + 21*j, 93, 11, 6, east ? OCEAN : DEEP_RED, 255);
    paragraph(words, 75, 118, 489, INK);
    label(403, 263, 1, east ? OCEAN : STAMP, "%s", east ? "Hettie" : "Marn");
    if (reread) {
        paragraph(wrote ? "The date on the back is TOMORROW. Just like the note Avis left with the spoon." :
                        "Rufus has crossed out RETURN TO SENDER. Underneath, in tiny writing, 'Delivered with the help of one goose.'",
                  54, 333, 533, TEAL);
        menuKeys(wrote ? "A   Read the reply     B   Back to the table" : "A   Back to the table");
        return;
    }
    paragraph(letterChapter(&g->p)->hint, 54, 341, 533, TEAL);
    menuKeys("A   Fold away     B   Close");
}

static void firstMorning(const Save *p) {
    bool wait = betweenBreakfasts(p);
    label(-320, 25, 1, GOLD, "Halfway");
    paragraph(p->inn & OWN_INN ? "Hettie left the keys with you. For the first time in forty years she's brought the good cups out." :
              "Two menus, tucked into the hem of the blue cloth. Someone has brought the good cups.", 53, 88, 538, CREAM);
    rect(52, 166, 536, 118, OCEAN, 255);
    for (int i = 0; i < 16; i++)
        rect(58 + 33*i, 166, 10, 118, TEAL, 68);
    for (int i = 0; i < 4; i++)
        rect(52, 175 + 30*i, 536, 10, TEAL, 68);
    for (int s = -1; s <= 1; s += 2) {
        int x = 320 + 104*s;
        rect(x + 37*s - 15, 208, 30, 33, CREAM, 255);
        rect(x + 37*s - 8, 216, 16, 17, OCEAN, 255);
        rect(x - 39, 198, 78, 52, LINEN, 255);
        rect(x - 42, 193, 84, 10, GOLD, 255);
        rect(x - 47, 250, 94, 7, CREAM, 255);
        rect(x - 31, 257, 62, 5, LINEN, 255);
        tinPrint(x, 225, windowSign(p->roadLamps, s > 0), 3, OCEAN);
    }
    paragraph(wait ? "Breakfast is from six until ten. Wait here? Time will pass until six in the morning." :
                     "It's breakfast time. Leave the washing up to me, says a little note. Signed with a webbed foot.", 53, 319, 533, TEAL);
    menuKeys(wait ? "A   Wait until six    B   Come back later" : "A   Sit down     B   Come back later");
}

static void sameTable(const Game *g) {
    const Haul *w = &g->haul;
    const Save *p = &g->p;
    bool east = p->postscript & EAST_FIRST;
    bool walk = p->turn & DRY_WALK;
    static const char *const names[] = {"Hares' Turn", "Marn", "Hettie", "Marn", "Hettie", "Marn", "All Roads Lead Somewhere"};
    const char *const words[] = {
        walk ? "They come in under the new roof. Hettie has a cushion and two spoons. Corin leans out and offers soup." :
               "The mail coach sets them down. Olwen has brought a piece of blue glass to hold the menus down.",
        east ? "I got your invitation at the Kettle. I was writing the very same thing. Look. Here, under the eggs." :
               "You came. I kept adding things to the invitation so it would need a parcel. So somebody would have to get it there.",
        "Nobody ever asks an innkeeper the important questions. Did you eat, Marn?",
        "I did the eggs. I cut the bread. I put the butter on the sill to soften.",
        "That would be a no. Sit. I brought enough for two. Enough for three if the goose stops helping.",
        "I'd forgotten. When somebody else pours, the tea comes right to the top.",
        "A place kept for you. Press A at either inn's letter box for a free meal. One helping each day."
    };
    int page = w->row;
    panel(12, 256, 616, 214);
    label(37, 273, 0, GOLD, "%s", names[page]);
    label(539, 273, 0, MUTED, "%d / %d", page + 1, MENU_PAGES);
    paragraph(words[page], 38, 309, 559, CREAM);
    if (w->xp)
        label(39, 390, 0, TEAL, "Story complete     +%d XP", w->xp);
    else if (page == MENU_PAGES - 1)
        label(39, 390, 0, TEAL, "%s", w->turn[2] ? "Two menus, kept in the blue cloth." : "Story complete     XP full");
    bool last = page == MENU_PAGES - 1;
    if (w->turn[2])
        menuKeys(last ? "X   Read the letters    A   Back to the road" : "A   Read on    X   Letters    B   Leave");
    else
        menuKeys(last ? "A   Back to the road" : "A   Read on    B   Leave the table");
}

static void menuBoard(const Game *g) {
    const Haul *w = &g->haul;
    bool east = w->turn[0] == ROADHOUSE_BOX, eaten = g->p.postscript & HOT_PLATE;
    label(-320, 23, 1, GOLD, "%s", east ? "Hettie's menu" : "Marn's menu");
    const char *note = east ? "Both knees are very well, thank you. You'll know which is which. Bother on the left. Blast on the right." :
                     "You can always tell Hettie's knock. She taps with the handle of a spoon. Once for every letter I owe her.";
    paragraph(note, 47, 76, 549, CREAM);
    for (int i = 0; i < 2; ++i) {
        int y = 165 + 77*i;
        bool here = !eaten && i == w->row;
        rect(46, y, 548, 70, here ? GOLD : SEAM, 255);
        rect(50, y+4, 540, 62, here ? SELECTED : INDIGO, 255);
        tinPrint(87, y+35, windowSign(g->p.roadLamps, i), 4, here ? GOLD : MUTED);
        label(133, y+8, 0, here ? GOLD : CREAM, "%s%s", here ? "> " : "",
              i ? "Hettie's plum tea" : "Marn's thick toast");
        label(133, y+35, 0, TEAL, "%s", i ? "15 health and all your magic" : "45 health and all your energy");
    }
    paragraph(eaten ? w->score == 2 ? "There. That's better. Come back after dawn." :
              "You've eaten today. Try either letter box after dawn." :
              w->score ? "You're full. We can keep it for later." :
              "On the house. Eat here, once a day between both inns. We'll send the plates back with the post.", 51, 329, 538, CREAM);
    menuKeys(eaten ? "A   Close" : "Up / down    A   Eat here    B   Later");
}

void breakfastPost(const Game *g) {
    int mode = g->haul.mode;
    if (mode == GOOSE_GUESTS) {
        if (g->haul.turn[1]) {
            panel(12, 9, 616, 462);
            menuLetter(g);
        } else
            sameTable(g);
        return;
    }
    panel(12, 9, 616, 462);
    switch (mode) {
    case GOOSE_PICKUP:
    case GOOSE_SORT: twoLabels(g, mode == GOOSE_PICKUP); break;
    case GOOSE_REPLY: menuLetter(g); break;
    case GOOSE_MEET: firstMorning(&g->p); break;
    case GOOSE_KITCHEN: menuBoard(g); break;
    }
}
