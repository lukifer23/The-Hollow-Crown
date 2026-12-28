#include "dungeon.h"
#include "interface.h"

static void heading(const char *name) {
    panel(14, 10, 612, 49);
    label(-320, 18, 1, GOLD, "%s", name);
}
static void instruction(const char *prompt) {
    panel(14, 426, 612, 44);
    label(-320, 434, 0, TEAL, "%s", prompt);
}
static void words(const char *name, const char *line, const char *prompt) {
    heading(name);
    panel(14, 268, 612, 153);
    paragraph(line, 32, 279, 573, CREAM);
    instruction(prompt);
}
static void choice(int row, int n, bool on, const char *text) {
    int y = 411 - 37 * (n - row);
    if (on) {
        rect(27, y, 586, 35, 0x583a40, 255);
        rect(27, y, 6, 35, GOLD, 255);
    }
    label(45, y + 4, 0, on ? GOLD : CREAM, "%s", text);
}
static const char *sayIt(int n) {
    switch (n) {
    case NO_NAME:
        return "I won't give you a name. If you must take the fire from somebody, you can meet "
               "them yourself.";
    case ROPE_PROOF:
        return "Sivren slept on the rope. The spoon still moved. Those eleven bells were yours.";
    case WAX_PROOF:
        return "The kiln was shut. The wax was whole. You put eleven fires on the bill. Who used "
               "them?";
    case PIPE_PROOF:
        return "The light in the glass and the words in the lead both lead uphill. Your tower took "
               "those fires.";
    case MY_TRIAL:
        return "We kept three rooms warm through the fourth bell. I'll show you how it works. Give "
               "Malka the other key.";
    default:
        return "Show me what happens when you shut the pipes. Let me try it with Malka before you "
               "send an order.";
    }
}
static const char *herAnswer(int n) {
    switch (n) {
    case SEALED_REPLY:
        return "You sent my invitation back. Twenty-seven years I have sat in this coat waiting "
               "for somebody to do that.";
    case NO_NAME:
        return "I do meet them. They come up in the morning to fetch their share of the cold. I "
               "will tell Sivren you wouldn't do it.";
    case ROPE_PROOF:
        return "That bell weighs the return. His father made it for me. We buried him on a morning "
               "so cold the ropes stood up by themselves.";
    case WAX_PROOF:
        return "I did. Eleven nights on the east line. The braces would have split with the frost. "
               "I can show you every one I saved.";
    case PIPE_PROOF:
        return "Up to the tower and down to the feet of the hill. I sent your first fire to a "
               "street whose name you don't know.";
    case MY_TRIAL:
        return "You found one bell. Winter has a great many bells. Ask Malka how many she can sit "
               "through without closing her eyes.";
    default:
        return "At the fourth bell I take back both fires. Try it on the relay. Then find somebody "
               "who'll stay awake every night of the year.";
    }
}
static void answerChoices(const Game *g) {
    const Audience *a = &g->audience;
    if (a->mode == SHOW_PROOF) {
        heading("The Abbey   /   Evidence");
        const char *pairs[] = {"The rope and the spoon", "The bill and the wax",
                               "Two faces of the window"};
        int n = audienceProof(&g->p, 2) ? 3 : 2;
        panel(14, 284, 612, 137);
        for (int i = 0; i < n; i++)
            choice(i, n, a->row == i, pairs[audienceProof(&g->p, i) - ROPE_PROOF]);
    } else {
        heading("Whose fire shall I take?");
        const char *ask[] = {"I won't give you a name.", "Show her the evidence.",
                             "Let me try the relay.", "Show her the fourth bell."};
        int n = relayMove(g->p.audience) == 4 ? 4 : 3;
        panel(14, 396 - 37 * n, 612, 25 + 37 * n);
        for (int i = 0; i < n; i++)
            choice(i, n, a->row == i, ask[i]);
    }
    instruction("Move     A   Consider     B   Back");
}
static const char *nextPull(const Save *p, int result, bool hint) {
    if (hint) {
        switch (relayHint(p)) {
        case -1:
            return "L back to bell two. Fill the box.";
        case BANK_COAL | LOFT_COAL:
            return "Send to the loft and the box.";
        case BANK_COAL | BREAD_COAL:
            return "Send to the baker and the box.";
        case BANK_COAL | LINEN_COAL:
            return "Send to the wash and the box.";
        case LOFT_COAL:
            return "Use the box for the loft.";
        case BREAD_COAL:
            return "Use the box for the baker.";
        case LINEN_COAL:
            return "Use the box for the wash.";
        default:
            return "Feed both rooms marked Need.";
        }
    }
    switch (result) {
    case BAD_DRAFT:
        return "Mark the places to send fire.";
    case OUT_OF_FIRE:
        return "Empty box. L back to bell two.";
    case TWO_BRICKS:
        return relayMove(p->audience) == 3 ? "One brick left in the box."
                                           : "Send exactly two fires.";
    case CELLAR_SHUT:
        return "No space left in the box.";
    case COLD_LOFT:
        return "The loft goes cold. Try again.";
    case COLD_BREAD:
        return "The bakery goes cold. Try again.";
    case COLD_LINEN:
        return "The wash goes cold. Try again.";
    }
    int turn = relayMove(p->audience);
    if (turn >= 2 && relayHint(p) < 0)
        return "You need a spare. L goes back.";
    if (turn == 3)
        return "Tower shut. Use the saved brick.";
    if (turn == 1)
        return "One room needs heat. Save a brick.";
    return "Heat a room and it holds a bell.";
}
static void watch(const Game *g) {
    const Audience *a = &g->audience;
    const Save *p = &g->p;
    int turn = relayMove(p->audience);
    int held = heldEmbers(p, turn);
    int stored = bankedBrick(p->audience);
    const char *names[] = {"Loft", "Baker", "Wash", "Box"};
    panel(14, 10, 612, 51);
    label(31, 20, 0, GOLD, "Bell   %d / 4", turn + 1);
    label(298, 20, 0, CREAM, "%s",
          turn < 3 ? "Two fires to send"
          : stored ? "One brick left"
                   : "No brick left");
    panel(14, 244, 612, 177);
    for (int i = 0; i < 4; i++) {
        int x = 20 + 150 * i, bit = 1 << i;
        bool on = a->row == i, lit = a->marks & bit;
        if (on) {
            rect(x + 5, 253, 140, 108, 0x593941, 252);
            rect(x + 8, 356, 134, 5, GOLD, 255);
        }
        label(-(x + 75), 257, 0, on ? GOLD : CREAM, "%s", names[i]);
        label(-(x + 75), 289, 0, CREAM, "%s",
              i == 3       ? (stored ? "Full" : "Empty")
              : held & bit ? "Holds"
                           : "Need");
        label(-(x + 75), 321, 0, lit ? TEAL : MUTED, "%s", lit ? "Send" : "-");
    }
    label(-320, 377, 0, GOLD, "%s", nextPull(p, a->result, a->advice));
    instruction("A   Mark    X   Pull    L   Undo    Y   Hint    B   Back");
}

void audiencePanel(const Game *g) {
    const Audience *a = &g->audience;
    const Save *p = &g->p;
    unsigned k = p->audience;
    switch (a->mode) {
    case WRIT_SHEET:
        words(
            "The order on the wire",
            k & MET_VESKA
                ? "A copy under the seal. 'Warm Sivren's loft. Charge another house at the fourth "
                  "bell.' I can take the lift back to Veska when I know my answer."
                : "A copy under the seal. 'Warm Sivren's loft. Charge another house at the fourth "
                  "bell. The Keeper alone may turn the key.' Take the lift or send it back.",
            k & MET_VESKA ? "A   Back" : "A   Consider returning it     B   Keep it");
        break;
    case RETURN_SEALED:
        words("Send it back sealed?",
              "I can decline the audience. The order will stand. I can still try the relay and "
              "bring the result to Malka.",
              "A   Decline the meeting     B   Go back");
        break;
    case VESKA_GREETS:
        words("Veska   /   Keeper",
              p->debt & ALL_THE_NAMES
                  ? "You read every name. Tell me whether you remember this one. Sivren. Rope "
                    "loft. The small bed inside the chimney breast."
                  : "You crossed out the figure and let the boy sleep. You know his father's name. "
                    "Sivren. Rope loft. The small bed inside the chimney breast.",
              "A   Look down     B   Leave");
        break;
    case VESKA_LIGHTS:
        words("The little window",
              "There. He'll be warm tonight. I have one brass key, one order to give. At the "
              "fourth bell I must take that fire from somebody else.",
              a->age < LOFT_CATCHES ? "A   See the window     B   Leave"
                                    : "A   Listen     B   Leave");
        break;
    case VESKA_ASKS:
    case SHOW_PROOF:
        answerChoices(g);
        break;
    case ANSWER_READ:
        words("My answer", sayIt(a->pending), "A   Say it     B   Think again");
        break;
    case VESKA_REPLIES:
        words("Veska",
              p->palace & STREET_FIRES
                  ? "The third cart was late. I walked down to ask why. They gave me a pair of "
                    "gloves and put me on the wheel. We arrived in time."
              : p->palace & WATCHED_FIRE
                  ? "I had forgotten how hard it is to keep awake with somebody else in the "
                    "room. I can let my eyes close. I never could before."
                  : herAnswer(veskaAnswer(k)),
              "A   Back");
        break;
    case RELAY_BOARD:
        watch(g);
        break;
    case RELAY_HELD:
        words("Four bells",
              !veskaAnswer(k) ? "The shutter fell. Three windows stayed lit. I can take the paper "
                                "up to Veska or send back her invitation."
              : k & OATH_MADE ? "Faint marks in the paper. Three roofs and a box. Somebody has "
                                "drawn the holes in a different hand below mine."
                              : "The shutter fell. Three windows stayed lit. A narrow strip of "
                                "paper comes out of the side. Malka can read it.",
              "A   Back");
        break;
    case KEY_OFFER:
        heading("Malka   /   Engineer");
        panel(14, 236, 612, 185);
        paragraph("You got through the shutoff. Someone has to keep the box full. I could do it. "
                  "Where do you need me?",
                  33, 247, 568, CREAM);
        choice(0, 2, a->row == 0, "Give the street the spare key.");
        choice(1, 2, a->row == 1, "Stay and witness each order.");
        instruction("Move     A   Consider     B   Leave");
        break;
    case KEY_CONFIRM:
        words("Who takes the watch?",
              a->row ? "Malka keeps her post. She can warn the street before the shutters fall. "
                       "The tower will still hold both keys."
                     : "Malka leaves the Queen's service. The street gets her key and the work of "
                       "keeping watch. She'll lose her place at the tower.",
              "A   Ask her     B   Think again");
        break;
    case KEY_KEPT:
        words("Malka",
              p->palace & STREET_FIRES
                  ? (k & ON_THE_STREET
                         ? "Yesterday they gave me back the key. I asked them what they wanted me "
                           "to do with it. Open the cart shed, they said."
                         : "I still take my turn on the watch. There are six carts to keep in "
                           "repair. All those years I thought we only had one.")
              : p->palace & WATCHED_FIRE
                  ? (k & ON_THE_STREET
                         ? "The street has picked a witness. It's the woman who used to read the "
                           "names for me when the room got dark."
                         : "I went to sign my name and found another hand there. A girl had come "
                           "up from the linen room. She had brought two pens.")
              : k & ON_THE_STREET
                  ? "My first morning on the wheel, she put this key in my pocket. It went "
                    "straight through. This one goes to the street. They can take turns."
                  : "I used to sign here. The little line to the right was for somebody else. For "
                    "twenty-seven winters I've put my thumb over it. No more.",
              completed(p, Q_WINTER) ? "A   Back" : p->palace & FAMILY_FIRE
                          ? "X   Follow to breakfast     A   Back"
                          : "X   Follow to the palace     A   Back");
        break;
    case ORDER_CLOSED:
        words(
            "The order on the wire",
            p->palace & STREET_FIRES
                ? "A line through the old order. On the back, a list of streets, with a cart "
                  "beside each name. The little wheels turn on brass pins."
            : p->palace & WATCHED_FIRE
                ? "The old order is still here. Sewn over the last line is a strip of linen. "
                  "Two names. Beneath them a promise to wake the street before turning the keys."
            : k & OATH_MADE
                ? "Someone has folded the old order round my strip of paper. Four little holes "
                  "let the light through. Three roofs and a box."
            : veskaAnswer(k) == SEALED_REPLY
                ? "The seal goes back uphill. Sivren's window warms. At the fourth bell the tower "
                  "will take both fires. The Keeper alone holds the shutoff. Can the relay hold?"
                : "Sivren's little room. One fire. Underneath, where a second name should be, "
                  "someone has written my answer.",
            "A   Back");
        break;
    }
}
