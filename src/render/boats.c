#include "interface.h"
#include "dungeon.h"

// Dot folds a boat out of each lesson. The little sail reappears
// beside a technique that has yet to be spent on this stretch.
static void paperBoat(int x, int y, Color cloth) {
    for (int i = 0; i < 7; ++i)
        rect(x + i * 2, y + 16 + i, 34 - i * 4, 1, cloth, 255);
    rect(x + 15, y, 2, 17, GOLD, 255);
    for (int i = 0; i < 7; ++i)
        rect(x + 19, y + 1 + i * 2, 2 + 2 * i, 2, cloth, 255);
}
static void watchTop(const char *title, const char *by) {
    panel(14, 10, 612, 65);
    paperBoat(31, 29, TEAL);
    label(81, 25, 1, GOLD, "%s", title);
    if (by)
        label(467, 32, 0, CREAM, "%s", by);
}
static void watchPad(const char *line) {
    panel(14, 420, 612, 48);
    label(-320, 432, 0, GOLD, "%s", line);
}

static const char *const messages[] = {
    [CART_OK] = "",
    [CART_TOO_FAR] = "One lane at a time. Try a closer one.",
    [CART_ROUGH] = "A bump! One splash out of the pot.",
    [CART_BLOCKED] = "Thorns. Go round or cut a way through.",
    [CART_FULL] = "Two ready. Take one out with X first.",
    [CART_FIRST_TRY] = "Try both questions first. Press A.",
    [CART_RETRY] = "Have another go.",
    [CART_SET] = "Packed for the watch walk.",
    [CART_UNSET] = "Back in the book.",
    [CART_NO_MATCH] = "No boat fits here. Try another move.",
    [CART_USED] = "Already used on this stretch.",
    [CART_WORKED] = "The boat held!",
    [CART_EARLY] = "Too soon. Let the oar fall first.",
    [CART_LATE] = "Too late this time.",
    [CART_WRONG] = "Catch the heavy end on its own post.",
    [CART_SLIP] = "Missed the turn. Find the next post.",
    [CART_GUARD] = "Held!",
    [CART_OUT] = "Finish under a roof. B steps back.",
    [CART_COUNTER] = "A clean answer!",
    [CART_NAME] = "Look under your name in Traveler.",
    [CART_ROOT] = "The roots took one blow for you.",
    [CART_RELEASE] = "Let go of L1 to move or strike.",
    [CART_NEEDED] = "Get one more answer past the oar."
};
static const char *sideName(int i) {
    static const char *const sides[] = {"Left", "Middle", "Right"};
    return sides[i];
}
static void boatBook(const Game *g) {
    const Save *p = &g->p;
    const Escort *e = &g->escort;
    int j = e->skill;
    const CartLesson *l = cartLessons + j;
    const char *proof = learnFrom(p, j);
    static const int tool[] = {I_BLADE, I_BOW, I_SPARK, I_SHIELD, I_PAW, I_HAMMER};
    watchTop("Paper boats", "Owlhold");
    panel(14, 83, 196, 280);
    for (int i = 0; i < SKILL_COUNT; ++i) {
        int y = 103 + i * 42;
        if (j == i) {
            rect(22, y - 6, 180, 35, SELECTED, 255);
            rect(22, y - 6, 4, 35, GOLD, 255);
        }
        icon(32, y, 22, tool[i], j == i ? GOLD : MUTED);
        label(61, y, 0, j == i ? CREAM : MUTED, "%s", disciplines[i].name);
        if (cartReady(p, i))
            icon(175, y, 19, I_CHECK, TEAL);
    }
    panel(217, 83, 409, 280);
    label(236, 98, 1, GOLD, "%s", l->name);
    label(236, 144, 0, TEAL, "%s   /   %s", l->teacher, proof ? proof : "Try two questions");
    label(236, 184, 0, GOLD, "Shelter");
    paragraph(l->shelter, 236, 210, 368, CREAM);
    label(236, 267, 0, GOLD, "Guard");
    paragraph(l->guard, 236, 293, 368, CREAM);
    panel(14, 370, 612, 44);
    if (e->message)
        label(-320, 380, 0, GOLD, "%s", messages[e->message]);
    else
        label(-320, 380, 0, CREAM, "West yard   /   Take two. Each works once per stop.");
    watchPad(cartReady(p, j) ? "Up / Down   A  Try   X  Put back   Y  Title   B  Back" :
             "Up / Down   A  Try   X  Pack   Y  Title   B  Back");
}
static void examplePage(const Escort *e) {
    const CartLesson *l = cartLessons + e->skill;
    const CartExample *ex = cartExample(e->skill, e->exercise);
    watchTop(l->name, l->teacher);
    panel(14, 84, 612, 326);
    label(39, 104, 0, TEAL, "Fold %d of 2      /      %s", e->exercise + 1, disciplines[e->skill].name);
    paragraph(ex->scene, 39, 145, 552, CREAM);
    for (int i = 0; i < 3; ++i) {
        int x = 34 + i * 193;
        bool on = i == e->choice;
        rect(x, 227, 183, 54, on ? SELECTED : INK, 255);
        if (on)
            rect(x, 276, 183, 5, GOLD, 255);
        label(-x - 91, 241, 0, on ? GOLD : CREAM, "%s", ex->action[i]);
    }
    if (e->message == CART_RETRY) {
        label(39, 306, 0, GOLD, "%s", messages[e->message]);
        paragraph(ex->hint, 39, 339, 539, CREAM);
    } else
        label(39, 333, 0, MUTED, "Take your time. Nothing gets used up.");
    watchPad("Left / Right   Choose      A   Try it      B   Leave");
}
static void launchBoat(const Game *g) {
    const CartLesson *l = cartLessons + g->escort.skill;
    watchTop("Ready to sail", l->teacher);
    panel(14, 83, 612, 327);
    icon(47, 123, 38, I_CHECK, TEAL);
    label(103, 119, 1, GOLD, "%s", l->title);
    paragraph("You can wear this title or go without. It changes how your name looks on the Traveler page.",
              46, 185, 540, CREAM);
    label(46, 270, 0, TEAL, "For the watch walk");
    paragraph("Pack this boat for Dot's soup cart in the west yard at Owlhold. You can change both boats for free.",
              46, 304, 540, CREAM);
    watchPad(cartReady(&g->p, g->escort.skill) ? "A   Back to the book" :
             "X   Pack it      A   Leave it in the book");
}
static void watchNames(const Game *g) {
    const Save *p = &g->p;
    int title = g->escort.title;
    watchTop("My title", "Traveler");
    panel(14, 83, 612, 327);
    icon(299, 106, 42, title == DRIVER_TITLE ? I_STOVE : title ? I_CROWN : I_BOOK, TEAL);
    label(-320, 167, 1, GOLD, "%s", watchTitle(p, title));
    label(-320, 220, 0, CREAM, "%s", !title ? "Your own name is plenty." :
          title == DRIVER_TITLE ? "The wardens trust you with supper." : learnFrom(p, title - 1));
    label(43, 274, 0, TEAL, "Wearing   /   %s", watchTitle(p, distinction(p)));
    paragraph(watchTrust(p) >= 2 ? "A title leaves your rank, equipment and both boats alone." :
              "For more titles, try the lessons. The wardens have one for helping in Owlhold.",
              43, 317, 544, CREAM);
    watchPad("Left / Right    Try one     A   Choose     B   Cancel");
}

static void littleFlags(unsigned k, unsigned base, int leg, int x, int y) {
    if (k & (base << leg)) {
        icon(x, y, 23, I_CHECK, TEAL);
        if (k & (base << (6 + leg)))
            icon(x + 29, y, 23, I_SPARK, GOLD);
    } else
        label(x, y, 0, MUTED, "Open");
}
static const char *reliefName(const Save *p) {
    return reliefWarden(p) == DOT ? "Dot" : "Brock";
}
static void supperBoard(const Game *g) {
    const Escort *e = &g->escort;
    unsigned k = g->p.convoy;
    int n = watchStop(k);
    watchTop("The watch walk", "Dot's cart");
    panel(14, 83, 612, 327);
    label(-320, 100, 0, TEAL, "Stop %d of 3     /     %s", e->leg + 1, stopName(e->leg));
    const char *const labels[] = {"Shelter", "Guard", "Paper boats"};
    const char *const hints[] = {"Take your time", "Oar drill", "Pack a skill"};
    for (int i = 0; i < 3; ++i) {
        int x = 29 + 195 * i;
        bool on = i == e->choice;
        rect(x, 139, 189, 123, on ? SELECTED : INK, 250);
        if (TOUCH_UI) {
            int turn=(3+i-e->choice)%3;
            touchCell(x,139,189,123,TOUCH_ACTION,0,turn==1 ? RIGHT : turn ? LEFT : 0);
            touchName(labels[i]);
            touchStatus(hints[i],on);
        }
        if (on)
            rect(x, 139, 189, 4, GOLD, 255);
        label(-x - 94, 155, 0, on ? GOLD : CREAM, "%s", labels[i]);
        label(-x - 94, 189, 0, on ? CREAM : MUTED, "%s", hints[i]);
        if (i < 2)
            littleFlags(k, i ? RED_ROAD : BLUE_ROAD, e->leg, x + 70, 223);
        else
            paperBoat(x + 75, 222, TEAL);
    }
    const char *task = n == 3 ? k & DRIVER_CUP ? "The spare bowl is warm." : "Next, take a bowl to the Owlhold stove." :
                       n == 0 ? "First, bring soup past the mill." :
                       n == 1 ? "Next stop, the wash house." : "Last stop, the yard gate.";
    if (k & DRIVER_CUP && e->choice != 2) {
        if (e->relief.together) {
            label(38,285,0,GOLD,TOUCH_UI ? "%s    /    %s" : "%s    /    %s    /    X   Go alone",
                  reliefWarden(&g->p) == DOT ? "Night watch" : "Day watch", reliefName(&g->p));
            if (TOUCH_UI) label(-320,425,0,CREAM,"X   Go alone");
            paragraph(e->choice ? "At the change, guard the other side. Your partner can refill one spill. A star still takes a dry run." :
                      "Meet your partner to pass the handles. Get one splash back. No hurry. Keep every drop to earn a star.",
                      38, 324, 561, CREAM);
        } else {
            if (TOUCH_UI) {
                label(38,285,0,GOLD,"%s",task);
                label(-320,425,0,CREAM,"X   Take a shift with %s",reliefName(&g->p));
            } else label(38,285,0,GOLD,"X   Take a shift with %s",reliefName(&g->p));
            paragraph(e->choice ? "Guard against a padded oar. Take a shift to try a change of watch halfway." :
                      "Take a quiet walk. Or take a shift and meet a friend halfway to the roof.", 38, 324, 561, CREAM);
        }
    } else {
        label(38, 285, 0, GOLD, "%s", task);
        paragraph(e->choice == 2 ? "Fold up to two tricks to take along. A clean run earns a star." :
                  e->choice ? "Guard against a padded oar. No wounds or lost gear. A star means you kept every drop." :
                  "Choose a path to shelter. No fighting. Both ways count. A star means you kept every drop.",
                  38, 324, 561, CREAM);
    }
    watchPad(n ? "Up / Down  Stop    Left / Right  Way    A  See    B  Leave" :
                 "Left / Right    Choose a way      A   See      B   Leave");
}
static void supperBrief(const Game *g) {
    const Escort *e = &g->escort;
    bool intro = e->mode == CART_WELCOME;
    watchTop(intro ? "The last bowl" : stopName(e->leg), intro ? "Dot" : e->armed ? "Guard" : "Shelter");
    panel(14, 83, 612, 325);
    if (intro) {
        paragraph("I put a flag in the soup. When the wheels go over a bump the flag bows, like the Queen.", 43, 111, 550, CREAM);
        paragraph("We practise with cold water. Brock did the first one with soup. We've still got the spoon marks on the ceiling.", 43, 208, 550, CREAM);
        paragraph(watchTrust(&g->p) >= 2 ? "We've seen what you can do. Take the handles. I've got the flag." :
                  watchTrust(&g->p) ? "I know that fold! Bring your paper boats. They work on this road." :
                  "Three stops. Walk under cover or guard the cart. We'll take turns pushing.",
                  43, 313, 550, GOLD);
    } else if (e->armed) {
        paragraph("Move to the named post. Hold L1 as the heavy end falls. If you start too early your arm tires.", 39, 105, 555, CREAM);
        paragraph("Let go. Wait out the feint. Move to meet the sweep. Press X when the oar lifts to answer it.", 39, 205, 555, CREAM);
        label(39, 309, 0, GOLD, "Land %d replies. Three spills end the run.", watchLimit(e->leg));
        label(39, 353, 0, TEAL, "%s", e->relief.together ? "At the cart, guard the empty side with L1." :
              TOUCH_UI ? "Pause to leave. Retries are free." : "Start   Pause or leave    /    Free retries");
    } else {
        paragraph("Start at the bottom. Pick a wheel track in the next row. Go straight or move one lane across.", 39, 105, 555, CREAM);
        paragraph("Level road is safe. Thorns stop you. Bumps cost one splash. Three spills send you back to this stop.", 39, 205, 555, CREAM);
        label(39, 309, 0, GOLD, "Finish under the little roof at the top.");
        label(39, 353, 0, TEAL, "%s", e->relief.together ? "At the change, pass the cart to your friend." :
              TOUCH_UI ? "Undo a move or pause to leave." : "B   Undo       Start   Pause or leave");
    }
    watchPad(intro ? "A   See the stops       B   Later" : "A   Set off        B   Change your mind");
}
static void warmAgain(const Game *g) {
    const Escort *e = &g->escort;
    int n = watchStop(g->p.convoy);
    if (e->mode == CART_REST) {
        panel(48,131,544,TOUCH_UI ? 244 : 212);
        label(-320, 158, 1, GOLD, "Take a breather");
        paragraph("Leaving resets this attempt. You keep all your stamps and paper boats.", 77, 219, 486, CREAM);
        if (TOUCH_UI) {
            touchButton(82,292,230,64,"Carry on",A);
            touchButton(328,292,230,64,"Back to the cart",B);
        } else label(-320,297,0,TEAL,"A   Carry on       B   Back to the cart");
        return;
    }
    watchTop(!e->won ? "Back to the pump" : e->clean ? "Every last drop" : "Soup delivered", stopName(e->leg));
    panel(14, 273, 612, 137);
    if (e->won) {
        icon(37, 293, 23, e->clean ? I_SPARK : I_CHECK, GOLD);
        if (e->first && e->award)
            label(72, 292, 0, GOLD, "%s   /   %d XP", e->clean ? "Star and stamp" : "Stamp", e->award);
        else
            label(72, 292, 0, GOLD, "%s", e->first ? "Stamp   /   XP full" :
                  e->claimed ? "Your record has changed" : "Kept your best mark");
        paragraph(e->relief.refilled ? "Your partner topped up the pot. That saved a splash. For a star, bring every drop from the start." :
                  e->relief.together ? (reliefWarden(&g->p) == DOT ?
                  "Dot folds up the flag. 'If the pot still looks heavy at the end, you've done it right.'" :
                  "Brock checks the ceiling. 'No fresh spots. Good.'") :
                  n == 3 ? g->p.convoy & DRIVER_CUP ? "Dot takes the cart. There's always room for one more bowl." :
                  "One bowl left. Go back through the yard door and press A by the stove in Owlhold." :
                  n == 1 ? "Dot lets the flag bow. Next, bring the cart past the wash house." :
                  "Dot wrings out her socks. One more stretch to the yard gate.", 37, 332, 561, CREAM);
    } else {
        label(37, 293, 0, RUST, "%s", e->hurts >= 3 ? "Three spills" : "Too few replies");
        paragraph(!e->armed ? "Look for level road. Use B to back up from a bad turn." :
                  e->message == CART_WRONG ? "Move before you guard. Hold L1 only as the oar falls." :
                  "Release L1 before moving to the sweep. Meet it there. Press X when the oar lifts.",
                  37, 334, 556, CREAM);
    }
    watchPad(e->won ? "A   Back to the cart" : "A   Try again      B   Choose another way");
}
static void shelterBanner(const Game *g) {
    const Escort *e = &g->escort;
    panel(12, 331, 616, 79);
    for (int i = 0; i < 3; ++i) {
        const char *s = cartGround(shelterLane(e->leg, e->turn, i));
        int x = 19 + i * 202;
        if (e->lane == i) {
            rect(x, 338, 195, 32, SELECTED, 252);
            rect(x, 338, 4, 32, GOLD, 255);
        }
        label(-x - 97, 342, 0, e->lane == i ? GOLD : CREAM, "%s", s);
    }
    int skill = cartHand(g);
    bool play = boatWindow(g, skill);
    const char *next = e->message ? messages[e->message] :
          e->moving ? "Rolling" : play ? cartLessons[skill].shelter :
          deckWidth(e) > 1 ? messages[CART_TOO_FAR] :
          e->turn + 1 == watchTurns(e->leg) ? "Only the roof is safe at the end." :
          skill == BLADES ? messages[CART_BLOCKED] : skill >= 0 ? "Bumpy. One splash if you cross." :
          steadyTrail(g) ? "Level road. Look one row ahead before you roll." : "Level road";
    label(-320, 377, 0, play ? GOLD : TEAL, "%s", next);
    watchPad(play ? "Left/Right    Y  Boat    A  Roll    B  Undo    Start  Pause" :
             "Left / Right    A   Roll     B   Undo     Start   Pause");
}
static const char *oarOrder(const Game *g) {
    const Escort *e = &g->escort;
    switch (e->phase) {
    case APPROACH_CART: return "Move to the post";
    case LOWER_OAR: return e->guard > cartGuard(g) ? "Let go. Guard again!" :
                          e->guard || e->propped ? "Hold steady" : "Heavy blow! Hold L1";
    case FALSE_STEP: return e->leg ? "Feint! Let go of L1" : "Release L1";
    case SWEEP_STEP: return e->guard ? "Release L1 to move" : "Meet the sweep";
    case REPLY_STEP: return e->strike ? "Answered!" : e->caught ? "Now! Press X" : "Missed the turn";
    default: return e->message ? messages[e->message] : "On we go";
    }
}
static void oarBanner(const Game *g) {
    const Escort *e = &g->escort;
    int skill = watchSkill(&g->p, e->active);
    bool reveal = e->phase != FALSE_STEP || showSweep(g);
    int target = e->phase == FALSE_STEP ? sweepSide(e->leg, e->turn) : e->side;
    panel(12, 334, 616, 77);
    label(-320, 343, 0, GOLD, "%s    %s", oarOrder(g), reveal && e->phase != SALUTE_STEP ? sideName(target) : "");
    rect(37, 372, 565, 4, SELECTED, 255);
    rect(37, 372, 1 + 564 * (e->length - e->age) / e->length, 4, GOLD, 255);
    if (skill < 0 || e->message == CART_ROOT)
        label(-320, 382, 0, CREAM, "%s", e->message ? messages[e->message] : "Catch it on your post. Answer as it lifts.");
    else {
        bool ready = boatWindow(g, skill);
        label(-320, 382, 0, ready ? GOLD : MUTED, "%s   /   %s", cartLessons[skill].name,
              ready ? (TOUCH_UI ? "Tap Use now" : "Y   Now") : e->spent & (1u << skill) ? "Used" :
              TOUCH_UI ? "Wait for your moment" : "Watch for Y");
    }
    if (TOUCH_UI)
        watchPad(skill < 0 ? "Hold L1   Guard     X   Answer     Start   Pause" :
                 "Hold L1   Guard     X   Hit     R1   Boat     Y   Use     Start   Pause");
    else watchPad(skill < 0 ? "Left / Right    L1   Guard     X   Answer     Start   Pause" :
             "Left/Right   L1 Guard   X Hit   R1 Boat   Y Use   Start Pause");
}
static void reliefBanner(const Game *g) {
    const Escort *e = &g->escort;
    const CartRelief *r = &e->relief;
    int partner = reliefSide(g), want = e->armed ? -partner : partner;
    const char *who = reliefName(&g->p);
    label(275, 23, 0, CREAM, "New watch");
    panel(12, 334, 616, 77);
    if (r->reach) {
        label(-320, 345, 0, r->slipped ? RUST : GOLD, "%s",
              r->slipped ? "One splash over the side" : r->refilled ? "One splash back in the pot!" :
              e->armed ? "Both sides covered" : "Handles passed");
        label(-320, 380, 0, CREAM, "%s", e->armed ? "Let go of L1" : "Back to your wheel track");
    } else {
        label(-320, 342, 0, GOLD, "%s   /   %s      %s   /   %s", who, sideName(1 + partner),
              e->armed ? "Guard" : "Pass", sideName(1 + want));
        if (e->armed) {
            int left = reliefLimit(g) + 1 - r->time;
            rect(37, 372, 565, 4, SELECTED, 255);
            rect(37, 372, 1 + 564 * left / reliefLimit(g), 4, GOLD, 255);
        }
        const char *hint = e->armed ? "Cover the side your partner left open." :
                                      "Pass the handles on your partner's side.";
        if (r->side == want)
            hint = e->armed ? "Hold L1 to brace the load" : "Press A to pass the cart";
        label(-320, 381, 0, TEAL, "%s", hint);
    }
    watchPad(e->armed ? (TOUCH_UI ? "Hold L1   Brace     Start   Pause" : "Left / Right    L1   Brace     Start   Pause") :
             "Left / Right    A   Pass     B   Undo     Start   Pause");
}
void escortPanel(const Game *g) {
    const Escort *e = &g->escort;
    switch (e->mode) {
    case CART_LEAVES: boatBook(g); return;
    case CART_LESSON: examplePage(e); return;
    case CART_LEARNED: launchBoat(g); return;
    case CART_NAMES: watchNames(g); return;
    case CART_WELCOME:
    case CART_RULES: supperBrief(g); return;
    case CART_BOARD: supperBoard(g); return;
    case CART_REST:
    case CART_RESULT: warmAgain(g); return;
    }
    panel(12, 10, 616, 51);
    label(30, 23, 0, GOLD, "%s   %d/%d", stopName(e->leg), e->turn + 1, watchTurns(e->leg));
    if (e->armed && !e->relief.time)
        label(275, 23, 0, CREAM, "Replies %d/%d", e->connects, watchLimit(e->leg));
    label(453, 23, 0, e->hurts ? RUST : TEAL, "Soup %d/3", 3 - e->hurts);
    if (e->relief.time)
        reliefBanner(g);
    else if (e->armed)
        oarBanner(g);
    else
        shelterBanner(g);
}
