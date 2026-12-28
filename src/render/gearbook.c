#include "winterview.h"

void palaceHead(const char *name) {
    panel(14, 10, 612, 51);
    label(-320, 18, 1, GOLD, "%s", name);
}

void palaceKeys(const char *keys) {
    panel(14, 426, 612, 44);
    label(-320, 435, 0, TEAL, "%s", keys);
}

void palaceWords(const char *name, const char *body, const char *keys) {
    palaceHead(name);
    panel(14, 263, 612, 157);
    paragraph(body, 33, 277, 572, CREAM);
    palaceKeys(keys);
}

void palaceChoice(int y, bool selected, const char *text) {
    if (selected) {
        rect(28, y, 584, 37, 0x593941, 255);
        rect(28, y, 6, 37, GOLD, 255);
        label(42, y + 6, 0, GOLD, ">");
    }
    label(66, y + 6, 0, selected ? GOLD : CREAM, "%s", text);
}

static const char *const flueRoom[] = {"Rope loft", "Bakery", "Linen room"};

static void underGlass(const Game *g) {
    const Save *p = &g->p;
    const char *text = (p->palace & FAMILY_FIRE)
                           ? "The great table overhead. There is a mark on the glass left by my "
                             "own two feet. From below they look like a pair of ears."
                       : (p->palace & FLUE_STATE) == FIRES_EVEN
                           ? "The stair has come down behind the bakery pipe. I can hear the "
                             "crews up there. Nobody's been on the same beat for years."
                       : g->palace.advice
                           ? "Look for a pipe with three or four lit windows. Send one fire from "
                             "there to a room with only one. I can turn the pipes back with L."
                           : "Through the glass I can see the Queen's table. Six fires hold it up. "
                             "A pair for every room will lower the stair. Each pipe has a handle.";
    palaceWords("The floor of the palace", text,
                (p->palace & FLUE_STATE) == FIRES_EVEN ? "A   Back" : "Y   Clue     A   Back");
}

static void pipePanel(const Game *g) {
    const Save *p = &g->p;
    const Palace *w = &g->palace;
    int from = w->site - LOFT_PIPE, to = (from + 1 + w->row) % 3;
    int give = palaceFire(p, from), get = palaceFire(p, to);
    palaceHead("Six fires   /   Two in each room");
    panel(14, 250, 612, 170);
    for (int i = 0; i < 3; i++) {
        int x = 124 + 196 * i;
        int n = palaceFire(p, i);
        if (i == from || i == to) {
            rect(x - 95, 261, 190, 83, i == from ? 0x533848 : 0x264452, 255);
            rect(x - 95, 341, 190, 3, i == from ? GOLD : TEAL, 255);
        }
        label(-x, 265, 0, i == from ? GOLD : i == to ? TEAL : CREAM, "%s  %d", flueRoom[i], n);
        for (int j = 0; j < 4; j++) {
            int u = x - 56 + j * 31;
            rect(u, 300, 20, 27, j < n ? GOLD : MUTED, 255);
            rect(u + 3, 303, 14, 21, j < n ? 0xd36b37 : INK, 255);
            if (j < n)
                rect(u + 8, 303, 4, 21, CREAM, 255);
        }
    }
    if (give == 1)
        label(-320, 356, 0, GOLD, "One is all we have. Try the fuller pipe.");
    else
        label(-320, 356, 0, CREAM, "One fire from %s to %s", flueRoom[from], flueRoom[to]);
    const char *direction = w->advice   ? "Send to a room with one lit window."
                            : give == 1 ? "B   Step away"
                                        : "Left / Right   Choose a room";
    if (give > 1 && !w->advice)
        label(-320, 385, 0, TEAL, "%s     %d and %d after", direction, give - 1, get + 1);
    else
        label(-320, 385, 0, TEAL, "%s", direction);
    palaceKeys(give == 1 ? "L   Reset fires     Y   Clue     B   Back"
                         : "A   Send     L   Reset fires     Y   Clue     B   Back");
}

static void plumb(const Game *g) {
    const Palace *w = &g->palace;
    int first = firstEmber(&g->p);
    const char *clue = first == BREAD_COAL   ? "The little stove began with a fire under a loaf."
                       : first == LINEN_COAL ? "The little stove began with warm sheets."
                                             : "A fire warmed the room over the bell rope first.";
    palaceHead("The first engineer's plummet");
    panel(14, 192, 612, 228);
    paragraph(w->advice
                  ? clue
                  : "The brass weight leans toward a bell before it rings. Hang it over the room "
                    "that got the first fire from the east wheel.",
              34, 201, 570, CREAM);
    if (w->result)
        label(-320, 277, 0, RUST, "The hook stays shut. Try another room.");
    for (int i = 0; i < 3; i++)
        palaceChoice(299 + i * 38, w->row == i, flueRoom[i]);
    palaceKeys("Move   Choose     A   Hang     Y   Clue     B   Back");
}

static void pressure(const Game *g) {
    const Palace *w = &g->palace;
    bool high = g->p.area == UPPER_GEAR, test = w->mode == CREW_RESULT;
    int n = high ? 5 : 4;
    int beat = test ? w->age / BEAT_TIME : -1;
    if (test && beat > w->result)
        beat = w->result;
    unsigned k = g->p.palace;
    int first = n;
    palaceHead(high ? "Upper gear   /   Five bells" : "Lower gear   /   Four bells");
    panel(14, 69, 612, 350);
    label(36, 79, 0, GOLD, "Crew");
    for (int i = 0; i < 3; i++) {
        int y = 110 + i * 40;
        if (i == w->row && !test) {
            rect(29, y, 580, 38, 0x55374a, 255);
            rect(29, y, 5, 38, GOLD, 255);
            label(40, y + 6, 0, GOLD, ">");
        }
        label(63, y + 6, 0, !test && i == w->row ? GOLD : CREAM, "%s", flueRoom[i]);
    }
    label(63, 243, 0, TEAL, "Hear");
    label(63, 278, 0, GOLD, "Need");
    for (int b = 0; b < n; b++) {
        int x = 236 + b * (high ? 84 : 108);
        int voices = gearVoices(k, high, b), rings = gearBeat(k, high, b);
        bool right = rings == gearNeed(high, b);
        if (!right && first == n)
            first = b;
        if (b == beat)
            rect(x - 32, 78, 64, 227, right ? SELECTED : 0x7f3442, 245);
        label(-x, 79, 0, CREAM, "%d", b + 1);
        for (int i = 0; i < 3; i++) {
            int y = 117 + 40 * i;
            if (voices & (1 << i))
                icon(x - 13, y, 26, I_BELL, GOLD);
            else
                rect(x - 7, y + 12, 14, 3, MUTED, 224);
        }
        if (!right)
            rect(x - 24, 270, 48, 3, RUST, 255);
        label(-x, 243, 0, right ? TEAL : RUST, "%d", rings);
        label(-x, 278, 0, GOLD, "%d", gearNeed(high, b));
    }
    rect(32, 311, 576, 2, 0x867471, 255);
    if (test) {
        if (beat == w->result && beat < n) {
            bool few = gearBeat(k, high, beat) < gearNeed(high, beat);
            label(-320, 327, 0, RUST, "Beat %d   /   %s", beat + 1,
                  few ? "Too few bells" : "Too many bells");
            label(-320, 368, 0, CREAM, "Keep the parts and try a different turn.");
        } else
            label(-320, 351, 0, GOLD, "Listen to the crews...");
        palaceKeys("A   Continue     B   Leave");
        return;
    }
    if (first == n)
        label(-320, 327, 0, TEAL, "All the beats match. Press X.");
    else if (w->advice == 2)
        label(-320, 327, 0, TEAL, "%s",
              high ? "Reset. Loft left once. Bakery right twice."
                   : "Reset. Leave the loft. Bakery right twice.");
    else if (w->advice)
        label(-320, 327, 0, CREAM, "The linen bells skip a beat. Try them on 2 and 4.");
    else if (k & PLUMMET)
        label(-320, 327, 0, TEAL, "The plummet leans to beat %d. Start there.", first + 1);
    else
        label(-320, 327, 0, CREAM, "Match Hear to Need. A line marks a mismatch.");
    label(-320, 367, 0, CREAM, "%s",
          w->advice == 2 && first != n ? "Move the linen room right once. X tests the turn."
                                       : "Up / Down   Pick crew     Left / Right   Shift bells");
    palaceKeys(w->advice == 1 ? "X   Test     L   Reset     Y   Show moves     B   Back"
                              : "X   Test     L   Reset     Y   Clue     B   Back");
}

void palacePanel(const Game *g) {
    const Palace *w = &g->palace;
    switch (w->mode) {
    case UNDER_GLASS:
        underGlass(g);
        break;
    case MOVE_FIRE:
        pipePanel(g);
        break;
    case TAKE_PLUMB:
        plumb(g);
        break;
    case CREW_RESULT:
    case CREW_TABLE:
        pressure(g);
        break;
    case SIGNED_RAIL:
    case GLOVE_FIGHT:
    case GLOVE_BREAK:
    case GLOVE_LOST:
        armorPanel(g);
        break;
    case GEAR_TURNS: {
        bool high = g->p.area == UPPER_GEAR;
        bool red = palaceMethod(g->p.palace, high) == BY_GLOVE;
        palaceWords(high ? "The table overhead" : "One more floor",
                    high  ? red ? "The last catch gives. Through the empty wrist I can see a line "
                                  "of handwriting. 'If all else fails, take my room first. V.'"
                                : "On the fifth beat the linen crew keep singing. One voice above "
                                  "the rest. The gear turns under them like a very slow dance."
                    : red ? "The glove lets go. Up the stair, behind a sheet of glass, "
                            "another hand has started to move. I can ask the crews for help."
                          : "The two crews on the last bell have never met. They are shouting "
                            "their names across the shaft. The upper gear has five beats.",
                    high ? "Far stair to the table     A   Back"
                         : "Far stair to the upper gear     A   Back");
        break;
    }
    default:
        if (w->mode >= WHITE_RULES)
            practicePanel(g);
        else
            morningPanel(g);
        break;
    }
}
