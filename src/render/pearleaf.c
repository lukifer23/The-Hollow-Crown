#include "dungeon.h"
#include <stdlib.h>
#include <stdio.h>
#include "interface.h"

static const char *const hosts[] = {"Pinda", "Tavi", "Netty", "Hester"};
static const int seals[] = {I_BELL, I_SUN, I_FISH, I_LEAF};

static void heading(int stamp, const char *name) {
    panel(24, 12, 592, 54);
    icon(42, 26, 25, stamp, GOLD);
    icon(569, 26, 25, I_LEAF, TEAL);
    label(-320, 20, 1, CREAM, "%s", name);
}
static void footnote(const char *s) {
    panel(12, 420, 616, 49);
    label(-320, 432, 0, CREAM, "%s", s);
}
static void tell(int stamp, const char *name, const char *line, const char *keys) {
    heading(stamp, name);
    panel(13, 276, 614, 137);
    paragraph(line, 37, 292, 566, CREAM);
    footnote(keys);
}

static const char *firstCourse(const Save *p, int i) {
    switch (i) {
    case 0:
        return p->tallrain & CAUGHT_ECHO
                   ? "I put an orange in each roll. When you caught the echo, Mum could hear the "
                     "ferry bell twice. So my lid takes two strokes to open the first time."
                   : "Mum sent rolls with orange peel. The same cloth we put round those clappers "
                     "kept them hot all the way here. One stroke and I'll lift the lid.";
    case 1:
        return p->sundrift & SUN_GARDEN
                   ? "Carrots in the market garden! I promised Dad a whole minute in the sun. I "
                     "let my clock run slow now. Three strokes to the first helping."
                   : "I grew carrots under glass. See the scratch on each one? It came out of the "
                     "ground with a minute hand. Two strokes till the first helping.";
    case 2:
        return p->quay & NAME_OARS
                   ? "There's a little oar for each dumpling. I had to take all the names down. "
                     "They're shy. Give me one stroke to get the lid off."
                   : "Here come the dumplings. I painted the whole name on the pot. Look! The "
                     "lid's up already. Round it comes again in four strokes.";
    default:
        return p->farstep & STRAPS_CUT
                   ? "The keepers sent a loaf. It's tied up with a bit of the old strap. You can "
                     "see I've got it undone already. Next lid in four strokes."
                   : "It's a loaf with feet. Came down the hill by itself. I had to put a lid on "
                     "it. In three strokes you can see for yourself.";
    }
}

static void introduction(const Game *g) {
    const Supper *m = &g->meal;
    static const char *const hands[] = {
        "Take the boat round the cloth with Left or Right. A waits in place. Each press is one "
        "stroke. Be here when my lid goes up and the roll falls in.",
        "My clock keeps going while you row. Watch the numbers. A 1 means I'll open on your next "
        "stroke. If you're early, stay by me with A.",
        "Want a fast run? Press Y before you start. Pick the next stroke before the bar fills. "
        "Steer every time or the boat will wait. B stops the clock.",
        "The lids lift every four strokes. Pick up both loaves and come back to the little house "
        "while they're hot. X takes a stroke back. L shows one."};
    int i = m->guest;
    tell(seals[i], hosts[i], m->story ? hands[i] : firstCourse(&g->p, i),
         m->story ? "A   Back to the yard" : "A   How to row       B   Back");
}

static void dinner(const Game *g) {
    const Save *p = &g->p;
    bool tray = p->pearYard & LATE_TRAY;
    const char *s;
    switch (g->meal.story) {
    case 0:
        s = "We sat down. A little wave came all the way from the far end of the table. On top of "
            "it was one dumpling standing up with an oar.";
        break;
    case 1:
        s = p->sleeve & FOUR_LETTERS
                ? "Nettle's coat was over the back of a chair. In the quiet between two helpings "
                  "we heard all four buttons knock against the wood."
                : "Somewhere in the middle of telling us about her first voyage, Nettle fell "
                  "asleep. Pinda finished it for her. She made the sea a little rougher.";
        break;
    case 2:
        s = tray ? "When the tray was ready, Netty picked it up. Hester took a spoon. Tavi took a "
                   "spoon. Pinda took the whole pot. They went out in a line."
                 : "We heard the gate. Nobody got up. Netty pulled the chair out with her foot and "
                   "passed a bowl along. A cold hand brushed mine.";
        break;
    default:
        s = tray ? "We went after them with the bread. The night watch had never had so much "
                   "company. In the morning Pip put wheels on the table."
                 : "The person who'd been on watch knew a song about a mouse. By the time we got "
                   "to the last verse there was a mouse on the table, listening.";
    }
    tell(I_TEA, g->meal.story == 3 ? "Home by supper" : "Under the pears", s,
         g->meal.story == 3 ? "A   Leave the table" : "A   Stay a little longer       B   Leave");
}

static void lastPlace(const Game *g) {
    const Supper *m = &g->meal;
    if (m->story) {
        tell(I_MOON, "The last place",
             m->row ? "Keep a chair out, even after the gate is shut. Whoever comes off watch will "
                      "always have somebody to eat with. Shall we make it a custom?"
                    : "Send the last tray out every night. The watch will get their supper while "
                      "it's hot. Shall we make it a custom?",
             "A   Yes, every night       B   Think again");
        return;
    }
    heading(I_MOON, "The last place");
    panel(12, 242, 616, 171);
    paragraph("One bowl left. The watch can't come in yet. Pip's waiting to see what we'll do.", 36,
              254, 565, CREAM);
    for (int i = 0; i < 2; i++) {
        int y = 318 + 40 * i;
        if (m->row == i) {
            rect(21, y - 3, 598, 37, SELECTED, 255);
            icon(32, y + 3, 24, I_LEAF, GOLD);
        }
        label(68, y + 1, 0, i == m->row ? GOLD : CREAM, "%s",
              i ? "Keep a chair out under the pears." : "Carry a tray to the watch.");
    }
    footnote("Up / Down   Choose       A   Think it over       B   Later");
}

// A counter is the number of strokes before the lid rises, wherever
// the boat is. The shape, position, name and word all survive without colour.
static const int bx[] = {320, 180, 180, 180, 320, 460, 460, 460};
static const int by[] = {295, 295, 198, 101, 101, 101, 198, 295};

static void toy(int x, int y, int age) {
    y += 2 * sinf(age * .097f);
    rect(x - 2, y - 17, 4, 24, INK, 255);
    inkFace((Point){x - 4, y - 17}, (Point){x - 4, y + 2}, (Point){x - 18, y + 2}, CREAM, 255);
    inkFace((Point){x + 2, y - 13}, (Point){x + 2, y + 2}, (Point){x + 15, y + 2}, GOLD, 255);
    rect(x - 18, y + 5, 36, 5, 0x8f342c, 255);
    rect(x - 13, y + 10, 26, 4, INK, 255);
    rect(x - 10, y + 14, 20, 2, TEAL, 255);
}

static void berth(const DishBoat *b, int j, int age) {
    int x = bx[j], y = by[j], i = j / 2;
    bool here = j == b->place[b->steps], guest = j & 1, asking = guest && (b->want & (1u << i));
    Color c = here ? GOLD : asking ? TEAL : MUTED;
    rect(x - 27, y - 24, 54, 48, INK, 255);
    rect(x - 24, y - 21, 48, 42, here ? 0xaf6832 : 0x215462, 255);
    if (guest) {
        int k = x < 320 ? x - 91 : x + 91;
        label(-k, y - 26, 0, c, "%s", hosts[i]);
        int n = boatLid(b, i);
        bool fed = b->cargo[b->steps] & (1u << i);
        if (!asking || fed)
            label(-k, y + 1, 0, fed ? GOLD : MUTED, "%s", fed ? "Aboard" : "Later");
        else if (n)
            label(-k, y + 1, 0, CREAM, "Lid in %d", n);
        else
            label(-k, y + 1, 0, GOLD, "Open!");
        if (!here)
            icon(x - 13, y - 13, 26, fed ? I_CHECK : seals[i], fed ? GOLD : c);
    } else if (!j) {
        if (!here)
            icon(x - 14, y - 15, 29, I_HOME, GOLD);
        label(-x, y + 22, 0, GOLD, "Home");
    } else if (!here)
        rect(x - 5, y - 5, 10, 10, TEAL, 255);
    if (here)
        toy(x, y, age);
}

// Point along the water to the two destinations. At a corner the
// directions need not be opposites, so show the two arrows separately.
static void oar(int x, int y, int dx, int dy, Color c) {
    rect(x - 14, y - 14, 28, 28, INK, 255);
    inkFace((Point){x + 11 * dx, y + 11 * dy}, (Point){x - 7 * dx - 9 * dy, y - 7 * dy + 9 * dx},
            (Point){x - 7 * dx + 9 * dy, y - 7 * dy - 9 * dx}, c, 255);
}

static void soupRun(const Game *g) {
    const DishBoat *b = &g->meal.boat;
    int left = b->warm - b->steps;
    bool extra =
        !b->covered && b->warm < COURSE_CAP && (g->p.pets & WALKIES || g->p.sleeve & FOUR_LETTERS);
    panel(10, 10, 620, 460);
    label(30, 22, 1, CREAM, "%s", b->want == BREAD_PORTS ? "Bread boat" : "Stew boat");
    label(-316, 26, 0, left > 2 ? GOLD : RUST, "%d strokes left", left);
    if (extra && TOUCH_UI)
        touchButton(451,6,160,62,g->p.pets & WALKIES ? "Sasha  +1" : "Coat  +1",R);
    else if (extra)
        label(441, 26, 0, TEAL, "%s", g->p.pets & WALKIES ? "R   Sasha  +1" : "R   Coat  +1");
    else
        label(439, 26, 0, TEAL, b->covered ? "One extra stroke" : "Shortest  %d", b->par);
    for (int i = 0; i < 8; i++) {
        int j = (i + 1) % 8, x = bx[i], y = by[i];
        rect((x < bx[j] ? x : bx[j]) - 7, (y < by[j] ? y : by[j]) - 7, abs(bx[j] - x) + 14,
             abs(by[j] - y) + 14, 0x31788c, 255);
    }
    for (int i = 0; i < 8; i++)
        berth(b, i, g->meal.age);
    int at = b->place[b->steps];
    for (int i = 0; i < 2; i++) {
        int next = (at + (i ? 7 : 1)) % 8;
        int x = bx[next] - bx[at], y = by[next] - by[at];
        x = (x > 0) - (x < 0);
        y = (y > 0) - (y < 0);
        label(-(i ? 363 : 277), 129, 0, CREAM, "%s", i ? "Right" : "Left");
        oar(i ? 363 : 277, 172, x, y, i ? TEAL : GOLD);
        oar((bx[next] + bx[at]) / 2, (by[next] + by[at]) / 2, x, y, i ? TEAL : GOLD);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            int key = i ? RIGHT : LEFT;
            touchCell((i ? 363 : 277)-40, 131, 80, 63, TOUCH_ACTION, 0, key);
            touchName(i ? "Row right" : "Row left");
            int half = by[next] == 101 ? 31 : 36;
            touchCell(bx[next]-36, by[next]-half, 72, 2*half, TOUCH_ACTION, next+1, key);
            touchName(i ? "Right berth" : "Left berth");
        }
#endif
    }
    if (!b->clock) {
        if (TOUCH_UI) {
            touchButton(251,196,138,62,"Wait here",A);
        } else {
            label(-320, 202, 0, CREAM, "A    Wait here");
            label(-320, 232, 0, MUTED, "L    One hint");
        }
    } else {
        label(-320, 199, 0, CREAM, "%s next", b->order > 0 ? "Left" : b->order ? "Right" : "Wait");
        rect(240, 238, 160, 10, SELECTED, 255);
        rect(240, 238, 160 * b->beat / BOAT_TICKS, 10, GOLD, 255);
    }
    static const char *const hint[] = {"",
                                       "Left one berth.",
                                       "Wait here. Press A.",
                                       "Right one berth.",
                                       "Too far to row. X takes a stroke back.",
                                       "Y again for fresh food. Keep rowing to cancel."};
    const char *line = b->hint                         ? hint[b->hint]
                       : !left                         ? "Gone cold. X to undo or Y to start over."
                       : b->cargo[b->steps] == b->want ? "All aboard! Back to the little house."
                       : b->clock ? "Choose Left, Right or A before the bar fills."
                       : b->steps ? "Be at the lid when it opens. A waits one stroke."
                                  : "Move one berth. A lid with 1 opens next stroke.";
    label(-320, 351, 0, GOLD, "%s", line);
    label(-320, 392, 0, CREAM, TOUCH_UI && !b->clock ? "X   Undo     L   Hint" : "Left / Right   Row      A   Wait      X   Undo      L   Hint");
    label(-320, 429, 0, TEAL, "Y   %s           B   %s",
          b->steps || b->beat ? "Start over"
          : b->clock          ? "Stop clock"
                              : "Try the clock",
          b->clock ? "Stop clock" : "Leave");
}

void supperPanel(const Game *g) {
    const Supper *m = &g->meal;
    unsigned k = g->p.pearYard;
    switch (m->mode) {
    case YARD_NOTE:
        tell(I_LEAF, "A note from Pip",
             m->story ? supperChapter(&g->p)->hint
                      : "The last one off watch always gets cold supper. I've made a boat to fetch "
                        "it. Ask Pinda by the bells and Hester at the little tree for bread. Mind "
                        "the table. It's deep.",
             "A   Look around");
        break;
    case AT_THE_HEAD:
        introduction(g);
        break;
    case ABOARD_FERRY:
        soupRun(g);
        break;
    case LAST_PLACE:
        lastPlace(g);
        break;
    case AT_SUPPER:
        dinner(g);
        break;
    case SERVED: {
        const DishBoat *b = &m->boat;
        char s[248];
        if (b->want == BREAD_PORTS)
            tell(I_TEA, "A boat full of bread",
                 "Two hot loaves. Ask Tavi at the clock and Netty by the sign for the rest of "
                 "supper. Bring all four helpings back in one trip.",
                 "A   To the yard");
        else {
            snprintf(s, sizeof s, "%d strokes. Best %d. Shortest way %d.%s %s", b->steps,
                     (k / BEST_STEW) & 31, b->par,
                     b->clock && !b->helped ? " A full run under sail!" : "",
                     k & HOME_BY_SUPPER
                         ? "Marn put another pot on. Stay as long as you like."
                         : "There's one bowl left. Try the empty bench at the far end.");
            tell(I_TEA, "Stew for everybody", s, "A   Back to the yard");
        }
        break;
    }
    case OLD_SEAT: {
        char s[232];
        snprintf(s, sizeof s, "%s Best stew run, %d strokes. %s",
                 k & LATE_TRAY ? "The tray goes out at dusk." : "There's always company here.",
                 (k / BEST_STEW) & 31,
                 k & UNDER_SAIL ? "You brought supper in under sail."
                                : "Try the stew on the clock without hints or undo.");
        tell(I_LEAF, k & LATE_TRAY ? "The late tray" : "The extra chair", s,
             "X   Remember supper       A / B   Stand up");
        break;
    }
    }
}
