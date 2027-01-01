#include "interface.h"

#if defined(__APPLE__)
static void clayControls(const Pottery *c,const char **names) {
    panel(306,8,318,314);
    icon(322,19,29,I_TEA,GOLD);
    label(365,17,1,CREAM,"Old Bell");
    for (int i=0;i<3;++i) {
        int y=54+i*67;
        bool active=i==c->row, fits=c->size[i]==clayForm[i];
        touchBox(316,y,128,62,9,active ? SELECTED : INK,255);
        label(327,y+6,0,active ? GOLD : CREAM,"%s",names[i]);
        if (c->hints) label(327,y+32,0,TEAL,"Fit  %d",clayForm[i]);
        else for (int j=0;j<clayForm[i];++j)
            rect(331+j*15,y+36,8,17,TEAL,255);
        touchCell(316,y,128,62,TOUCH_CLAY,i,0);
        touchName(names[i]);
        char desc[56];
        snprintf(desc,sizeof desc,"Width %d, %d marks",c->size[i],clayForm[i]);
        touchStatus(desc,active);
        for (int k=0;k<2;++k) {
            touchChoiceButton(449+104*k,y,62,62,k ? "+" : "-",TOUCH_CLAY,i,k ? RIGHT : LEFT);
            snprintf(desc,sizeof desc,"%s %s",k ? "Widen" : "Narrow",names[i]);
            touchName(desc);
            snprintf(desc,sizeof desc,"Width %d",c->size[i]);
            touchStatus(desc,false);
        }
        label(-532,y+19,0,c->hints && fits ? TEAL : GOLD,"%d",c->size[i]);
    }
    touchButton(316,255,62,62,"<",L);
    touchName("Previous glaze");
    touchButton(553,255,62,62,">",R);
    touchName("Next glaze");
    label(-466,274,0,GOLD,"%s",glazeName(c->glaze));
}
#endif

static void wheelNotes(const Game *g) {
    const Pottery *c = &g->clay;
    const char *rows[] = {"Foot", "Belly", "Lid"};
#if defined(__APPLE__)
    if (TOUCH_UI && !c->step) {
        clayControls(c,rows);
        panel(22,327,596,82);
        if (c->message)
            label(-320,340,0,RUST,"%s the %s.",c->size[c->row]>clayForm[c->row] ? "Narrow" : "Widen",rows[c->row]);
        else label(-320,340,0,CREAM,"%s",c->hints ? "Match the three numbers." : "Match each width to its marks.");
        label(-320,371,0,TEAL,"Choose any glaze, then fire the pot.");
        label(-320,428,0,GOLD,"Y   %s     A   Fire the pot     B   Leave",
              c->hints ? "Count marks" : "Show numbers");
        return;
    }
#endif
    panel(341, 29, 277, 263);
    icon(366, 48, 26, I_TEA, GOLD);
    label(408, 46, 1, CREAM, "Old Bell");
    bool explain = c->hints || c->step;
    label(-499, 90, 0, TEAL, "%s", explain ? "Fit" : "Marks");
    label(543, 90, 0, GOLD, "Yours");
    for (int i = 0; i < 3; i++) {
        int y = 126 + 44 * i;
        if (c->row == i && !c->step) {
            rect(356, y - 6, 245, 36, SELECTED, 255);
            rect(356, y - 6, 4, 36, GOLD, 255);
        }
        label(373, y, 0, CREAM, "%s", rows[i]);
        if (explain)
            label(-499, y, 0, TEAL, "%d", clayForm[i]);
        else
            for (int j = 0; j < clayForm[i]; ++j) {
                int x = 496 + 5 * (2 * j - clayForm[i] + 1);
                rect(x, y + 4, 6, 14, TEAL, 255);
                rect(x + 1, y + 6, 2, 9, CREAM, 255);
            }
        label(-565, y, 0, explain && c->size[i] == clayForm[i] ? GOLD : CREAM,
              c->row == i && !c->step ? "< %d >" : "%d", c->size[i]);
    }
    label(-479, 254, 0, GOLD, "%s glaze", glazeName(c->glaze));

    panel(22, 313, 596, 151);
    if (c->step) {
        label(47, 324, 1, GOLD, "%s",
              g->p.borrowers & HULL_LIT ? "The old pattern" : "Cool enough to carry");
        paragraph(g->p.borrowers & HULL_LIT
                      ? "A copy of the pot Old Bell wears. Three notches on the foot, four on the "
                        "belly and two on the lid."
                      : "I set it in the oven by the wheel. When the glaze cooled, I tapped it "
                        "with my nail. A little voice answered from the boat.",
                  47, 363, 548, CREAM);
        label(46, 428, 0, TEAL, "A   Back");
        return;
    }
    if (c->message) {
        const char *less[] = {"It will slip off. Narrow the foot.",
                              "It will roll. Narrow the belly.", "The lid hangs over the rim."};
        const char *more[] = {"Those knees! Open the foot wider.",
                              "A little more room in the belly.", "Too small. Widen the lid."};
        label(44, 329, 0, RUST, "%s",
              c->size[c->row] > clayForm[c->row] ? less[c->row] : more[c->row]);
    } else
        label(44, 329, 0, CREAM, "%s",
              explain ? "Match the three numbers. Pick any glaze."
                      : "Count the cuts on each part of the pot.");
    label(44, 363, 0, TEAL, "Up / Down    Part          Left / Right    Width");
    label(44, 395, 0, TEAL, "L1 / R1    Glaze             Y    %s",
          explain ? "Count marks" : "Show numbers");
    label(44, 429, 0, GOLD, "A    Fire the pot             B    Leave");
}

static void tradeNotes(const Game *g) {
    const Save *p = &g->p;
    const Pottery *c = &g->clay;
    int free = 4 - tradedPots(p);
    for (int i = 0; i < 3; i++) {
        int x = 149 + 143 * i;
        bool chosen = c->row == i;
        rect(x - 69, 16, 138, 65, chosen ? SELECTED : INK, 232);
        rect(x - 69, 79, 138, 3, chosen ? GOLD : TEAL, 255);
        label(-x, 22, 0, chosen ? GOLD : CREAM, "%s", potName(i));
        int size = roomFor(p, i);
        bool moved = size > free;
        label(-x, 50, 0, moved ? TEAL : CREAM, moved ? "Fits   %d" : "Wears   %d", size);
        if (TOUCH_UI && !c->step) {
            touchCell(x-69,16,138,283,TOUCH_CLAY,i,0);
            touchName(potName(i));
            char info[24];
            snprintf(info,sizeof info,moved ? "Fits %d" : "Wears %d",size);
            touchStatus(info,chosen);
        }
    }
    panel(23, TOUCH_UI ? 301 : 313, 594, TOUCH_UI ? 177 : 150);
    if (c->step) {
        static const char *const answer[] = {
            "Button settles in, then lifts one claw and waves the smallest crab over.",
            "Pin vanishes inside. Two eyes peek out of the spout. One tiny cup left over.",
            "Old Bell folds in one knee. Then another. The lid lets out a very long sigh."};
        label(48, TOUCH_UI ? 308 : 322, 1, GOLD, "%s   /   Size %d", potName(c->row), free + 1);
        paragraph(answer[c->row], 48, TOUCH_UI ? 347 : 363, 544, CREAM);
        if (TOUCH_UI) {
            touchButton(119,400,262,69,"Take the empty pot",A);
            touchButton(392,400,129,69,"Leave",B);
        } else label(48, 426, 0, TEAL, "A   Take the empty pot");
        return;
    }
    label(48, TOUCH_UI ? 313 : 325, 1, GOLD, "Spare pot   /   Size %d", free);
    int size = roomFor(p, c->row);
    label(48, TOUCH_UI ? 357 : 369, 0, c->message ? RUST : CREAM, "%s",
          c->message ? (size > free ? "Already snug. Try a different crab."
                                    : "Too big! Try a bigger crab.")
          : c->hints ? "Choose the crab one size below the spare."
                     : "Each one needs the next size up.");
    if (TOUCH_UI) {
        label(-320,428,0,GOLD,"Y   %s     A   Offer to %s     B   Leave",
              c->hints ? "Hide hint" : "Hint",potName(c->row));
        return;
    }
    label(48, 398, 0, TEAL, "Left / Right    Pick a crab        Y   Hint");
    label(48, 428, 0, GOLD, "A    Offer to %s         B    Leave", potName(c->row));
}

void potteryPanel(const Game *g) {
    const Pottery *c = &g->clay;
    if (c->mode == THROW_POT) {
        wheelNotes(g);
        return;
    }
    if (c->mode == SHARE_POTS) {
        tradeNotes(g);
        return;
    }
    bool tap = c->mode == KNOCK_TWICE;
    bool lit = (g->p.borrowers & HULL_LIT) != 0;
    const char *head = tap   ? (c->step == 2 ? "A full table" : "Mugs on the old boat")
                       : lit ? "Supper by lamplight"
                             : "A hook on the mast";
    const char *line =
        tap ? (c->step == 2 ? "Three lids answer. The biggest crab has to sleep with its legs out "
                              "in the rain. A clay tag on its pot reads 'Old Bell, west kiln'."
               : c->step
                   ? "A soft tick, then another. Something is moving under the bench. One more tap."
                   : "Saltwake crabs answer two taps. The little cup has a crack mended in gold. "
                     "Will it ring?")
        : lit ? (g->p.flags & DEED ? "One for the boat, one for my cottage. Pin keeps climbing "
                                     "back up the mast to see what became of that little cup."
                                   : "One for the boat, one for me. When I find a place of my own "
                                     "I can hang mine by the window.")
              :

              "Pin's first house fits over the wick. Beside it, a twin for the person who got "
              "everybody settled.";
    panel(23, 298, 594, 166);
    label(46, 307, 1, GOLD, "%s", head);
    paragraph(line, 46, 349, 545, CREAM);
    label(46, 428, 0, TEAL, "A    %s",
          tap   ? (c->step == 2 ? "Find the kiln" : "Tap the cup")
          : lit ? "Back"
                : "Light the lamp");
    label(487, 428, 0, CREAM, "B    Leave");
}
