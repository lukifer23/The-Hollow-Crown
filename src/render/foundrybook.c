#include "winterview.h"

// Both objects can be learned without hearing a note or naming a color.
static void ledger(bool bell) {
    palaceHead(bell ? "The last page of the ledger" : "From the old orchard");
    panel(14, 68, 612, 349);
    paragraph(
        bell
            ? "One clapper for the loft, two for the foundry. The founder cracked the bell casting "
              "the last of the pipes. One knock will still carry across the shaft."
            : "Malka's mother saved the gate when the last tree died. Lay one branch on the other. "
              "Both ends should reach the high marks. Leave room for the stem in the middle.",
        35, 94, 565, CREAM);
    paragraph(bell ? "At the rail, time L well to fill the bell. X rings a catch you cannot reach, "
                     "once. Or ring "
                     "the lift in this vault."
                   : "A frame can shelter a new tree in Windmere. On the upper rail, planted roots "
                     "will hold "
                     "you even between rings.",
              35, 266, 565, TEAL);
    palaceKeys("B   Back");
}

static void farLatches(const Game *g) {
    const Palace *w = &g->palace;
    const RailLesson *l = &w->lesson;
    bool have = g->p.watchfire & BELL_KEPT;
    palaceHead(have ? "The Last Bell" : "The silent foundry");
    if (have) {
        panel(14, 235, 612, 181);
        paragraph("A crack across the lip, like a road on a map. Guard at the last moment to "
                  "keep one blow. X rings a distant catch at the rail.",
                  35, 252, 565, CREAM);
        label(35, 365, 0, TEAL, "See the bell   /   Select, Skills, Y");
        palaceKeys(w->result == 3 && w->age <= 24
                       ? "The lift answers..."
                       : "A   Lift to lower gear     Y   Ledger     B   Leave");
        return;
    }
    panel(14, 69, 612, 346);
    label(-156, 93, 0, GOLD, "Clappers");
    label(-484, 93, 0, GOLD, "Latches");
    for (int i = 0; i < 4; i++) {
        int x = i * 142 + 107 + (i >= 2 ? 4 : 0);
        int note = i < 2 ? i + 1 : 4 - i;
        bool done = i >= 2 && (w->result & (1 << (i - 2)));
        bool over = w->row == i;
        rect(x - 54, 141, 108, 126, over ? GOLD : 0x32465b, 255);
        rect(x - 50, 145, 100, 118, over ? 0x723a2f : 0x17293b, 255);
        icon(x - 25, 155, 50,
             i < 2  ? I_BELL
             : done ? I_CHECK
                    : I_LOCK,
             done   ? TEAL
             : over ? GOLD
                    : CREAM);
        for (int n = 0; n < note; n++)
            rect(x - 5 + n * 19 - (note - 1) * 10, 222, 10, 20, done ? TEAL : CREAM, 255);
        if (over)
            inkFace((Point){x - 10, 287}, (Point){x + 10, 287}, (Point){x, 274}, GOLD, 255);
    }
    if (l->slide) {
        int x = 107 + 142 * l->from;
        int y = 141 + 24 - l->slide;
        int u = x + (142 * (l->next - l->from) + 4) * (24 - l->slide) / 24;
        rect(x, y, u - x + 4, 4, 0xb4dafb, 240);
        rect(u - 6, y - 4, 12, 12, CREAM, 255);
    }
    const char *tip = l->message == 1   ? "X   Empty the bell before taking a note."
                      : l->message == 2 ? "Take a note from a clapper first."
                      : l->message == 3 ? "The marks differ. Try the other note."
                      : l->message == 4 ? "One latch open. Find the next note."
                      : l->turn         ? "Carry the note across to a matching lock."
                                        : "Take one note. Open both latches.";
    label(-320, 310, 0, l->message == 3 ? RUST : CREAM, "%s", tip);
    label(-320, 359, 0, TEAL, "%s",
          l->turn == 2 ? "Two marks in the bell"
          : l->turn    ? "One mark in the bell"
                       : "Bell empty   /   Left or right to pick");
    palaceKeys("A   Ring       X   Empty       Y   Ledger       B   Leave");
}

static void branchFrame(const Game *g) {
    const Palace *w = &g->palace;
    const RailLesson *l = &w->lesson;
    bool have = g->p.watchfire & WINTER_FRAME;
    palaceHead(have ? "The Orchard in Winter" : "The old orchard gate");
    panel(14, 69, 612, 348);
    if (have) {
        for (int i = 0; i < 3; i++)
            icon(210 + i * 80, 96, 53, i == 1 ? I_BLOOM : I_LEAF, i == 1 ? GOLD : TEAL);
        paragraph("The new frame opens like a fan. Even between the upper rings, roots "
                  "can take a blow for me now.",
                  36, 185, 562, CREAM);
        const char *home = g->p.watchfire & APPLE_SHELTER ? "Rest by the apple tree in Windmere."
                           : g->p.school & APPLE_TREE     ? "A   Shelter the tree in Windmere."
                                                          : "Cress knows where to plant a pip.";
        label(-320, 277, 0, CREAM, TOUCH_UI ? "See the frame in Book under Skills." :
                                               "See the frame   /   Select, Skills, Y");
        label(-320, 336, 0, TEAL, "%s", TOUCH_UI && home[0]=='A' && home[1]==' ' ? home+4 : home);
        palaceKeys("Y   Malka's note      A   Leave");
        return;
    }
    label(-320, 87, 0, CREAM, "Turn the two branches. Match all three marks.");
    for (int i = 0; i < 3; i++) {
        int x = 280 + 120 * i, a = framePart(0, l->turn, i), b = framePart(1, l->next, i);
        int target = i == 1 ? 2 : 5;
        rect(x - 39, 137, 78, 190, INK, 255);
        for (int j = 0; j < a + b; j++) {
            rect(x - 26, 300 - j * 30, 52, 26, j < a ? 0xa45a39 : 0x348272, 255);
            rect(x - 23, 302 - j * 30, 46, 4, j < a ? 0xf5d48b : TEAL, 255);
        }
        rect(x - 39, 327 - target * 30, 78, 4, CREAM, 255);
        label(-x, 337, 0, target == a + b ? TEAL : CREAM, "%d / %d", a + b, target);
        if (target == a + b)
            icon(x + 33, 337, 24, I_CHECK, TEAL);
    }
    for (int i = 0; i < 2; i++) {
        int y = 162 + (1 - i) * 95;
        bool chosen = i == w->row;
        rect(36, y, 163, 57, chosen ? SELECTED : 0x1b2941, 255);
        rect(36, y, 6, 57, i ? TEAL : 0xf5d48b, 255);
        label(51, y + 15, 0, chosen ? GOLD : CREAM, "%s%s", chosen ? "> " : "", i ? "Top" : "Foot");
    }
    label(-320, 381, 0, l->message ? RUST : TEAL, "%s",
          l->message ? "Still a gap. Nothing spent."
                     : "Up or down to pick. Left or right to turn.");
    palaceKeys("A   Join      Y   Malka's note      B   Leave");
}

void craftPanel(const Game *g) {
    bool bell = g->palace.mode == BELL_FOUNDRY;
    if (g->palace.advice)
        ledger(bell);
    else if (bell)
        farLatches(g);
    else
        branchFrame(g);
}
