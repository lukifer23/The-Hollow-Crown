#include "dungeon.h"
#include "interface.h"

// The controls preview what moves in the room itself. Leave the top
// half of the frame clear for the shafts, the hand wheel and the drop.
static void hearing(const char *title, const char *text, const char *keys) {
    panel(14, 12, 612, 52);
    label(-320, 20, 1, GOLD, "%s", title);
    panel(13, 275, 614, 141);
    paragraph(text, 34, 286, 573, CREAM);
    panel(13, 421, 614, 48);
    label(-320, 432, 0, TEAL, "%s", keys);
}
static void adjustment(const Abbey *w) {
    static const char *const name[] = {"Prism", "Water", "Rose"};
    static const char *const labels[][4] = {{"Covered", "Wing", "Hearth", "Star"},
                                            {"Dry", "First fork", "Second fork", "Third fork"},
                                            {"Plain", "One cut", "Two cuts", "Three cuts"}};
    static const char *const ask[] = {"A beam through the wing will light the glass eye of the "
                                      "bell below. The stair down is on the right.",
                                      "Try the middle fork. Too far left and it drains away. Too "
                                      "far right and the bath fills up.",
                                      "The map in the ice shows three cuts. Line them up to lower "
                                      "the prism and open the shortcut."};
    static const char *const effect[][4] = {
        {"The shutter closes over the shaft. Something is written in the lead at the foot of the "
         "window.",
         "Light runs down the little wing into the dark. A dot of gold appears at the foot of the "
         "long stair.",
         "A bar of sunlight warms a row of empty seats. The shaft below stays dark.",
         "The light hangs on the vault of the ceiling. Nothing reaches the shaft."},
        {"No water will get through. Can you remember what the letters said in the warm glass?",
         "The water runs through a grate and disappears down a hole in the floor.",
         "One drop at a time. The first one waits for you in the cage below the bell.",
         "Water splashes into the copper bath by the window. The pipe to the bell is dry."},
        {"A small rose turns. Another just like it on the map in the frost. Was the middle plain?",
         "One cut in the lead. The bar on the little stair stays in place.",
         "Two cuts. The latch moves a little. The wheel will turn a little further.",
         "Three cuts meet. One last push will slide the prism to the wing and let down the short "
         "stair."}};
    int row = w->row, m = w->mode - ABBEY_PRISM;
    char title[62];
    snprintf(title, sizeof title, "%s  /  %s", name[m], labels[m][row]);
    hearing(title, w->advice ? ask[m] : effect[m][row],
            "Left Right   Try     A   Set     B   Leave     Y   Clue");
}
void abbeyPanel(const Game *g) {
    const Abbey *w = &g->abbey;
    unsigned k = g->p.debt;
    const char *back = "A   Back", *stop = "A   Yes     B   Leave";
    switch (w->mode) {
    case ABBEY_EVIDENCE: {
        const CaseNote *clue = &debtNotes[w->row];
        panel(13, 308, 614, 108);
        const char *body = clue->note;
        if (w->site == ACCOUNT_BOOK && k & BILL_STRUCK)
            body = k & ALL_THE_NAMES
                       ? "Eleven fires. A line through every single one. Between the lines the boy "
                         "has written his name again, a little bigger each time."
                       : "One stroke of the pen. A blank below the total. Somebody has drawn a "
                         "little bed in it and over the bed a bell with no tongue.";
        paragraph(body, 34, 317, 573, CREAM);
        panel(13, 421, 614, 48);
        label(-320, 432, 0, TEAL, "A   Compare notes     B   Put away");
        break;
    }
    case ABBEY_PRISM:
    case ABBEY_GATE:
    case ABBEY_ROSE:
        adjustment(w);
        break;
    case ABBEY_WRONG:
        hearing("A silent bell",
                pipeSetting(k, PRISM_STEP) != 1
                    ? (g->p.deep & KNOWS_GLOW
                           ? "No light. Try Glow in the glass foot on the right, or set the prism "
                             "on the walk above to the wing."
                           : "No light. Above us there's a prism. Read the warm window to know "
                             "which way to turn it.")
                    : "There's a ray of light but the water is missing. The long handle on the "
                      "left can send it three ways.",
                back);
        break;
    case ABBEY_PROOF:
        if (!w->row)
            hearing("One small drop",
                    "The light makes a fine gold thread. Which way will the drop run when the bell "
                    "speaks?",
                    "A   Release     B   Leave");
        else
            hearing("Up",
                    k & DEBT_THEORY
                        ? "Straight up to the tower. The clerk charged us for every drop that "
                          "left. I can take this to the hearing bench in the yard."
                        : "Upwards. The tongue lifts, the bell rings and the drop goes UP. Now I "
                          "can try a theory with X in my notes.",
                    back);
        break;
    case ABBEY_APPEAL:
        hearing(!w->row ? "Call every name" : "Strike the sum",
                w->advice ? "Either way the whole bill will go. I can call the roll so everyone "
                            "hears their own name, or let the boy sleep."
                : !w->row ? "The clerk sets the pen down. 'Once for each name, then?' A boy in a "
                            "wool coat stands up. He wants to read his own."
                          : "'Or I can put a line through the sum.' The child is half asleep on "
                            "Sivren's knee. There's ink enough for one good line.",
                "Left Right   Choose     A   Read     B   Wait     Y   Help");
        break;
    case ABBEY_REPLY:
        hearing("Nothing owing",
                k & ALL_THE_NAMES ? "'Here.' On the third try, the boy gets it out. Sivren crosses "
                                    "off his name. They stand together till the very last one."
                                  : "The pen runs the length of the page. Sivren gathers up the "
                                    "boy and carries him under the bell. Nobody makes a sound.",
                back);
        break;
    case ABBEY_MEAL:
        hearing("A point of order",
                "'A pie without a lid. Is it a pie? We have sat on this for a week. In the "
                "meantime, could you ask Winnow to bake it for the boy?'",
                stop);
        break;
    }
}
