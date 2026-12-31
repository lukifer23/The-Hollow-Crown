#include "interface.h"
#include "dungeon.h"

// A chart of the entire known world, as surveyed by Captain Plimsoll.
static void tinyChart(void) {
    rect(23, 72, 268, 234, 0x1d1626, 142);
    rect(20, 68, 266, 232, 0xf9e3ac, 255);
    rect(25, 73, 256, 222, 0xa85c32, 255);
    rect(28, 76, 250, 216, 0xffecc2, 255);
    rect(46, 144, 214, 84, 0x7dc7c4, 255);
    for (int j = 0; j < 4; ++j)
        for (int n = 0; n < 3; ++n) {
            int x = 55 + n * 69 + (j % 2) * 6, y = 154 + j * 19;
            rect(x, y, 15, 3, TEAL, 240);
            rect(x + 14, y - 3, 9, 3, TEAL, 240);
            rect(x + 22, y, 15, 3, TEAL, 240);
        }
    for (int j = 0; j < 2; ++j) {
        int x = j ? 105 : 197, y = j ? 235 : 133;
        for (int a = -7; a <= 7; ++a) {
            rect(x + a, y + a, 4, 4, 0x982f37, 255);
            rect(x - a, y + a, 4, 4, 0x982f37, 255);
        }
    }
    label(-153, 82, 0, INK, "Plimsoll's map");
    label(-153, 105, 0, INK, "ALSO HERE");
    label(-153, 255, 0, INK, "HERE");
}

static void weightTag(const ButtonBoat *b, int i, int x) {
    rect(x, 14, 287, 64, 0x132534, 239);
    rect(x, 14, 6, 64, i == MICE ? 0xbebea6 : passengers[i].scarf, 255);
    if (i == MICE) {
        label(x + 19, 20, 0, CREAM, "No second mouse");
        label(x + 19, 46, 0, GOLD, "%s", TOUCH_UI ? "Tap to invite" : "Up / Down   Invite");
        return;
    }
    label(x + 18, 20, 0, CREAM, "%s", passengers[i].name);
    label(x + 18, 46, 0, GOLD, "%s", i == TEACAKE && b->wet ? "cup + rain" : passengers[i].load);
    for (int k = 0; k < boatWeight(b, i); ++k)
        icon(x + 245 - k * 29, 32, 26, I_PACK, GOLD);
}

static void weighingIn(const Game *g) {
    const ButtonBoat *b = &g->tub;
    int lean = listToRight(b);
    bool last = seatsTaken(buttonLog(g)) == MICE - 1;
    weightTag(b, b->pilot, 14);
    if (!last)
        weightTag(b, b->guest, 339);
    else {
        panel(339, 14, 287, 64);
        label(-482, 32, 0, CREAM, "Last passenger");
    }
    panel(14, TOUCH_UI ? 354 : 361, 612, TOUCH_UI ? 120 : 107);
    if (b->mode == CAST_OFF) {
        label(-320, 379, 0, CREAM, "%s",
              b->age < TIE_OFF     ? "All aboard!"
              : b->age < CROSS_TUB ? "Mind the deep bit!"
                                   : "Nearly there!");
        label(-320, 420, 0, GOLD, "B   Back to shore");
        return;
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (!last) {
            touchCell(339,14,287,64,TOUCH_ACTION,0,DOWN);
            touchName("Next guest");
            touchButton(339,85,140,60,"Prev guest",UP);
            touchButton(486,85,140,60,"Next guest",DOWN);
        }
        touchButton(14,287,143,60,"Spool left",LEFT);
        touchButton(483,287,143,60,"Spool right",RIGHT);
    }
#endif
    const char *cue = lean == 0 ? "Level!" : lean > 0 ? "Right side low" : "Left side low";
    bool cup = b->wet && (b->pilot == TEACAKE || b->guest == TEACAKE);
    label(-320, TOUCH_UI ? 360 : 370, 0, GOLD, "%s%s", cue, cup ? "    /    Rain adds one pack to the cup" : "");
    if (lean && (b->hint || b->lean || g->p.guideChoice == GUIDE_HAND)) {
        int steps = lean > 0 ? lean : -lean;
        label(-320, TOUCH_UI ? 386 : 401, 0, CREAM, TOUCH_UI ? "Tap %s   /   %d %s" : "Press %s   /   %d %s",
              TOUCH_UI ? (lean > 0 ? "Spool left" : "Spool right") : (lean > 0 ? "Left" : "Right"), steps,
              steps == 1 ? "notch" : "notches");
    } else if (b->hint)
        label(-320, TOUCH_UI ? 386 : 401, 0, CREAM, "One pack weighs one notch.");
    else
        label(-320, TOUCH_UI ? 386 : 401, 0, CREAM, "%s",
              last ? "Left / Right   Slide the spool"
                   : "Up / Down   Guest      Left / Right   Spool");
    label(-320, 434, 0, GOLD, "A   Sail     Y   Help     B   Leave");
}

void buttonPanel(const Game *g) {
    const ButtonBoat *b = &g->tub;
    unsigned landed = buttonLog(g);
    if (b->mode == AT_THE_QUAY || b->mode == CAST_OFF) {
        weighingIn(g);
        return;
    }
    panel(14, 419, 612, 49);
    if (b->mode == PLIMSOLLS_MAP) {
        tinyChart();
        panel(14, 314, 612, 97);
        label(36, 323, 0, GOLD, "The Button Ferry     /     %d of 4 across", seatsTaken(landed));
        paragraph("Take one or two mice. Slide the blue spool to balance them. One notch per "
                  "pack.",
                  36, 351, 561, CREAM);
        label(-320, 432, 0, GOLD, "A   Board     X   Follow     B   Leave");
    } else if (b->mode == TEA_FOR_FIVE) {
        panel(14, 311, 612, 101);
        paragraph("'You could have walked on that rug!'   'Of course,' says Chive. 'But she spent "
                  "a week making us that map.'",
                  36, 322, 566, CREAM);
        label(-320, 432, 0, GOLD, "A   Play again for fun     B   Leave");
    } else if (picnicReady(landed)) {
        panel(14, 307, 612, 104);
        label(36, 318, 0, GOLD, "All ashore!");
        if (b->xp)
            label(465, 318, 0, GOLD, "+%d XP", b->xp);
        else if (!b->again && g->p.xp == MAX_XP)
            label(465, 318, 0, GOLD, "XP full");
        paragraph("Skein unrolls the rug. It reaches from here to the far bank. They set a place "
                  "for the goose.",
                  36, 349, 565, CREAM);
        label(-320, 432, 0, GOLD, "A   Tea for five     B   Leave");
    } else {
        panel(14, 348, 612, 61);
        label(-320, 366, 0, CREAM, "%d of 4 across.   %s", seatsTaken(landed),
              b->again ? "A fine run!" : "Safe on shore.");
        label(-320, 432, 0, GOLD, "A   Next trip     B   Leave");
    }
}
