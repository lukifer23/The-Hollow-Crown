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
        label(-526, 18, 0, CREAM, TOUCH_UI ? "Release guard" : "Let go of L");
    static const char *const side[] = {"Left", "Middle", "Right"};
    bool drop = r->stage == DROP_GLOVE;
    int to = w->target;
    int cueY=TOUCH_UI ? 380 : 396;
    panel(12, cueY-10, 616, TOUCH_UI ? 110 : 84);
    if (TOUCH_UI && w->opening && r->draw) {
        int full=pullTime(bowLimb(&g->p));
        label(-320,cueY,0,TEAL,"%s",r->draw>=full ? "Release Draw!" : "Keep drawing...");
        rect(175,cueY+25,290,4,INK,255);
        rect(175,cueY+25,(int)clamp(290.f*r->draw/full,0,290),4,GOLD,255);
    } else if (TOUCH_UI && w->opening && !r->lash && !r->delay && !r->cast) {
        label(-320,cueY,0,TEAL,"%s catch open   /   %s",side[w->last],
              g->p.weapon==BOW ? "Hold Draw" : "Strike now");
    } else if (r->stage == RESET_GLOVE)
        label(-320, cueY, 0, RUST, "%s valve shut. Try for the next one.", side[w->last]);
    else if (!gloveKnown(g))
        label(-320, cueY, 0, CREAM, "%s",
              w->mirror ? "Two hands   /   Watch for the ring" : "The hand draws back");
    else {
        bool thin = g->p.area == UPPER_GEAR && practiceOpen(&g->p);
        bool off = thin && !r->chill && !overGrate(g, 0) && !overGrate(g, 1) && !overGrate(g, 2);
        bool planted = r->vine && w->root == to;
        const char *action = off && !(planted && (g->p.watchfire & WINTER_FRAME))
                                 ? (to == 1 ? "Down to the ring" : "Up to the ring")
                             : w->mirror && r->flare    ? "Glow will turn the blow"
                             : planted                  ? "Roots will take the blow"
                             : drop && overGrate(g, to) ? (r->guard ? (TOUCH_UI ? "Hold Guard" : "Hold L") : (TOUCH_UI ? "Guard now!" : "L   Guard now!"))
                             : overGrate(g, to)         ? "Watch the hand"
                                                        : "Move into the ring";
        label(-320, cueY, 0, drop ? GOLD : CREAM, "%s valve   /   %s", side[to], action);
    }
    if (TOUCH_UI) {
        label(-320,438,0,TEAL,"Hold L1   Guard     B   Roll     Hold X   %s     A   Frost     Y   Glow     R   Grow     Start   Pause",
              g->p.weapon == BOW ? "Draw" : "Strike");
        return;
    }
    const char *call = gloveCue(g);
    if (w->opening && r->draw)
        label(-320, 433, 0, TEAL, "%s",
              r->draw >= pullTime(bowLimb(&g->p)) ? "Let go of X!" : "Keep drawing...");
    else if (w->opening && !r->lash && !r->delay && !r->cast)
        label(-320, 433, 0, TEAL, "%s catch open   /   %s", side[w->last],
              g->p.weapon == BOW ? "Hold X to draw"
              : w->lesson.bell   ? "X   Strike or ring"
                                 : "X   Strike");
    else if (call && (!w->opening || r->lash))
        label(-320, 433, 0, GOLD, "%s", call);
    else if (r->recover)
        label(-320, 433, 0, TEAL, "Spells in %d     B   Roll     Start   Pause",
              (r->recover + 59) / 60);
    else
        label(-320, 433, 0, TEAL, "L   Guard     B   Roll     Start   Pause");
}

static void practiceSign(const Game *g) {
    const Palace *w = &g->palace;
    bool high = g->p.area == UPPER_GEAR;
    bool lost = w->mode == GLOVE_LOST, pause = w->mode == GLOVE_BREAK;
    bool won = g->p.watchfire & (high ? GUARD_CLEAR : FORGE_CLEAR);
    palaceHead(lost ? "The chain held" : pause ? "Rest at the rail" : trialTitle(high, true));
    panel(14, 69, 612, 349);
    label(34, 87, 0, GOLD, "%s",
          lost    ? "The crew caught you. Nothing lost."
          : pause ? "Retreat ends only this attempt."
                  : "Red rail   /   Optional sparring");
    paragraph(
        high ? "The outer rings are up. The middle is down. Stay on a ring when the hand falls. "
               "Two hands? Trust the one with a ring."
             : "Nobody inside. The crew wind the armor with a key. Stand on the marked valve. "
               "Lift your guard as the ring closes. Release it to cool off.",
        34, 129, 568, CREAM);
    label(34, 266, 0, TEAL, TOUCH_UI ? "Guard the blow or roll away. Pause to rest." :
          "L   Catch the blow     B   Roll     Start   Rest");
    label(34, 302, 0, CREAM, "%s",
          TOUCH_UI ? (g->p.weapon==BOW ? "Hold Draw and release at full strength." : "Strike the catch before it shuts.") :
          g->p.weapon == BOW ? "Draw with X. Let go at the full draw."
                             : "X   Strike the catch before it shuts.");
    label(34, 343, 0, GOLD, "%s",
          won    ? "Star   /   Finish without losing a try."
          : high ? "First win   /   Work the orchard gate."
                 : "First win   /   Spring for the copper ring.");
    label(34, 379, 0, MUTED, "Or take the sled at the blue bench.");
    palaceKeys(pause  ? "A   Resume     Y   Help     B   Retreat"
               : lost ? "A   Retry     Y   Help     B   Leave"
                      : "A  Begin      X  Marks      Y  Help      B  Leave");
}

static void rules(const Game *g) {
    const Palace *w = &g->palace;
    bool lost = w->mode == GLOVE_LOST, pause = w->mode == GLOVE_BREAK;
    bool high = g->p.area == UPPER_GEAR;
    bool practice = practiceOpen(&g->p);
    palaceHead(practice ? trialTitle(high, true)
               : lost    ? "The safety chain held"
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
                  TOUCH_UI ? magic[i]+4 : magic[i]);
        }
        paragraph(TOUCH_UI ? "Roll through the marked ring to save it without opening a catch. Guard at the last moment to keep cool and wake a bound cuff." :
                  "Roll through the marked ring with B to save it without opening a catch. "
                  "Guard at the last moment to keep cool and wake a bound cuff.",
                  34, 208, 563, CREAM);
        label(34, 361, 0, GOLD, "%s",
              g->p.weapon == BOW ? "Draw as you cross. Let go at the chime."
                                 : TOUCH_UI ? "Watch the heat. Release Guard to cool off."
                                            : "Watch the heat. Release L to cool off.");
    } else {
        const char *main =
            lost ? "The crew pulled you out. All your earlier work is safe. "
                   "Keep a foot inside the marked valve. Lift your guard with L "
                   "as the ring closes, then release it."
                 : "Stand on the marked valve. Hold L as the glove comes down. "
                   "Let go, then strike the open catch with X or run to the next valve. "
                   "Holding L too long gets hot.";
        if (TOUCH_UI) main=lost ?
            "The crew pulled you out. Your earlier work is safe. Stand in the marked valve. Hold Guard as the ring closes, then release it." :
            "Stand on the marked valve. Hold Guard as the glove falls. Let go, then strike the open catch or run to the next valve. A long guard gets hot.";
        label(34, 85, 0, GOLD, "%s",
              lost    ? "Try again or go to the crew bench."
              : pause ? (TOUCH_UI ? "Retreat keeps the crews' work." : "B   Leave the bout. Keep the crews' work.")
                      : "Red rail   /   Optional. The crews can do it too.");
        paragraph(main, 34, 131, 568, CREAM);
        label(34, 286, 0, TEAL, "%s",
              high ? "Two hands? Trust the one with a ring."
                   : "The armor obeys Veska up on the high walk.");
        label(34, 324, 0, CREAM, "%s",
              g->p.weapon == BOW ? (TOUCH_UI ? "Draw as you move. Release at the chime." :
                                               "Draw with X as you move. Let go at the chime.")
                                 : "Get close to the catch before you strike.");
        label(34, 369, 0, CREAM, TOUCH_UI ? "Roll to dodge. Pause to rest or retreat." :
              "B   Roll     Start   Pause and retreat");
    }
    palaceKeys(practice ? "B   Back"
               : pause  ? "A   Resume     Y   Help     B   Retreat"
               : lost   ? "A   Retry     Y   Help     B   Leave"
                        : "A   Begin     Y   Help     B   Leave");
}

void armorPanel(const Game *g) {
    if (g->palace.mode == GLOVE_FIGHT)
        warning(g);
    else if (practiceOpen(&g->p) && !g->palace.advice)
        practiceSign(g);
    else
        rules(g);
}
