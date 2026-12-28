#include "winterview.h"

static void warning(const Game *g) {
    const Palace *w = &g->palace;
    const RailFight *r = &w->rail;
    panel(12, 7, 616, 49);
    label(31, 19, 0, CREAM, "Tries   %d", r->lives);
    label(-242, 19, 0, GOLD, "Catches   %d / %d", r->broken, gloveCatches(&g->p));
    int heat = r->heat * 156 / HOT_GLOVE;
    rect(448, 20, 156, 21, 0x4b3546, 255);
    if (heat)
        rect(448, 20, heat, 21, heat > 115 ? RUST : GOLD, 255);
    label(376, 19, 0, CREAM, "%s", r->steam ? "Hot!" : "Heat");
    if (r->steam)
        label(-526, 18, 0, CREAM, "Let go of L");
    static const char *const side[] = {"Left", "Middle", "Right"};
    bool drop = r->stage == DROP_GLOVE;
    int to = w->target;
    panel(12, 386, 616, 84);
    if (r->stage == RESET_GLOVE)
        label(-320, 396, 0, RUST, "%s valve shut. Try for the next one.", side[w->last]);
    else if (!gloveKnown(g))
        label(-320, 396, 0, CREAM, "%s",
              w->mirror ? "Two hands   /   Watch the reflection" : "The hand draws back");
    else {
        bool planted = r->vine && w->root == to;
        const char *action = w->mirror && r->flare      ? "Glow will turn the blow"
                             : planted                  ? "Roots will take the blow"
                             : drop && overValve(r, to) ? (r->guard ? "Hold L" : "L   Guard now!")
                             : overValve(r, to)         ? "Watch the hand"
                                                        : "Move into the ring";
        label(-320, 396, 0, drop ? GOLD : CREAM, "%s valve   /   %s", side[to], action);
    }
    const char *call = gloveCue(g);
    if (w->opening && r->draw)
        label(-320, 433, 0, TEAL, "%s",
              r->draw >= pullTime(bowLimb(&g->p)) ? "Let go of X!" : "Keep drawing...");
    else if (w->opening && !r->lash && !r->delay && !r->cast)
        label(-320, 433, 0, TEAL, "%s catch open   /   %s", side[w->last],
              g->p.weapon == BOW ? "Hold X to draw" : "X   Strike");
    else if (call && (!w->opening || r->lash))
        label(-320, 433, 0, GOLD, "%s", call);
    else if (r->recover)
        label(-320, 433, 0, TEAL, "Spells in %d     B   Roll     Start   Pause",
              (r->recover + 59) / 60);
    else
        label(-320, 433, 0, TEAL, "L   Guard     B   Roll     Start   Pause");
}

static void rules(const Game *g) {
    const Palace *w = &g->palace;
    bool lost = w->mode == GLOVE_LOST, pause = w->mode == GLOVE_BREAK;
    bool high = g->p.area == UPPER_GEAR;
    palaceHead(lost    ? "The safety chain held"
               : pause ? "Rest at the rail"
               : high  ? "The Queen's other hand"
                       : "Armor of the Last Fire");
    panel(14, 69, 612, 349);
    if (w->advice) {
        const char *const magic[] = {"A   Frost cools your guard and slows the arm.",
                                     "Y   Glow turns a reflected blow aside.",
                                     "R   Plant roots on one valve for one blow."};
        for (int i = 0; i < 3; i++) {
            bool ready = handLearned(g->p.school, i);
            label(34, 86 + 38 * i, 0, ready ? TEAL : MUTED, "%s%s", ready ? "" : "Learn   ",
                  magic[i]);
        }
        paragraph("Roll through the marked ring with B to save it without opening a catch. "
                  "Guard at the last moment to keep cool and wake a bound cuff.",
                  34, 208, 563, CREAM);
        label(34, 361, 0, GOLD, "%s",
              g->p.weapon == BOW ? "Draw as you cross. Let go at the chime."
                                 : "Watch the heat. Release L to cool off.");
    } else {
        const char *main =
            lost ? "The crew pulled you out. All your earlier work is safe. "
                   "Keep a foot inside the marked valve. Lift your guard with L "
                   "as the ring closes, then release it."
                 : "Stand on the marked valve. Hold L as the glove comes down. "
                   "Let go, then strike the open catch with X or run to the next valve. "
                   "Holding L too long gets hot.";
        label(34, 85, 0, GOLD, "%s",
              lost    ? "Try again or go to the crew bench."
              : pause ? "B   Leave the bout. Keep the crews' work."
                      : "Red rail   /   Optional. The crews can do it too.");
        paragraph(main, 34, 131, 568, CREAM);
        label(34, 286, 0, TEAL, "%s",
              high ? "Two hands? Trust the one with a ring."
                   : "The armor obeys Veska up on the high walk.");
        label(34, 324, 0, CREAM, "%s",
              g->p.weapon == BOW ? "Draw with X as you move. Let go at the chime."
                                 : "Get close to the catch before you strike.");
        label(34, 369, 0, CREAM, "B   Roll     Start   Pause and retreat");
    }
    palaceKeys(pause  ? "A   Resume     Y   Help     B   Retreat"
               : lost ? "A   Retry     Y   Help     B   Leave"
                      : "A   Begin     Y   Help     B   Leave");
}

void armorPanel(const Game *g) {
    if (g->palace.mode == GLOVE_FIGHT)
        warning(g);
    else
        rules(g);
}
