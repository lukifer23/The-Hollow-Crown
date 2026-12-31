#include "tallrain.h"
#include "interface.h"
#include <math.h>

// Sundrift's clocks read from the crown clockwise. The long hand is
// a needle. The short one is a hollow spoon, legible even at overlap.
static Point rim(float h, float r, float sideways) {
    float a = h * .52359878f, s = sinf(a), c = cosf(a);
    return (Point){172 + r * s + sideways * c, 200 - r * c + sideways * s};
}
static void rosette(int n, Point p, float r, float nick, Color ink) {
    Point a = {p.x, p.z - r};
    for (int i = 1; i <= 2 * n; ++i) {
        float t = i * 3.14159265f / n, d = i & 1 ? nick : r;
        Point b = {p.x + d * sinf(t), p.z - d * cosf(t)};
        inkFace(p, a, b, ink, 255);
        a = b;
    }
}
static void gild(int h, int which, Color ink) {
    int r = which ? 64 : 90;
    if (which)
        rosette(10, rim(h, 55, 0), 15, 14, ink);
    inkFace(rim(h, -14, -5), rim(h, -14, 5), rim(h, r, 0), ink, 255);
    if (which)
        rosette(8, rim(h, 55, 0), 8, 7, LEDGER_INK);
    else
        inkFace(rim(h, 75, -8), rim(h, 75, 8), rim(h, 93, 0), ink, 255);
}
static void tablet(const char *t) {
    panel(32, 10, 576, 50);
    icon(51, 21, 26, I_SUN, GOLD);
    icon(563, 21, 26, I_LAMP, TEAL);
    label(-320, 18, 1, GOLD, "%s", t);
}
static void bottom(const char *msg) {
    panel(12, 418, 616, 52);
    label(-320, 431, 0, CREAM, "%s", msg);
}
static void exchange(const char *title, const char *words, const char *action) {
    tablet(title);
    panel(16, 282, 608, 130);
    paragraph(words, 38, 297, 564, CREAM);
    bottom(action);
}
static void dial(const Game *g) {
    const Sandbook *s = &g->sand;
    int goal = shadeMark(s->station);
    bool lit = g->p.sundrift & (WEST_SHADE << s->station);
    bool glow = handLearned(g->p.school, BRIGHT_HAND);
    unsigned knot = g->p.tallrain;
    tablet(s->station ? "The clock of Three" : "The clock of Five");
    panel(15, 65, 610, 272);
    Point hub = rim(0, 0, 0);
    rosette(24, hub, 126, 119, GOLD);
    rosette(24, hub, 117, 116, lit ? SELECTED : LEDGER_INK);
    for (int i = 0; i < 12; i++) {
        Point p = rim(i, 105, 0);
        if (i == goal)
            rosette(6, p, 17, 7, GOLD);
        else
            label(-(int)p.x, (int)p.z - 11, 0, CREAM, "%d", i ? i : 12);
    }
    if (s->step && !lit) {
        int copy[] = {s->hand[0], s->hand[1]};
        shadeTurn(copy, s->station, s->pick, 1, knot);
        for (int i = 0; i < 2; i++) {
            for (int r = 22; r < (i ? 53 : 81); r += 11)
                rosette(4, rim(copy[i], r, 0), 3, 3, TEAL);
            rosette(i ? 8 : 3, rim(copy[i], i ? 55 : 83, 0), 7, 6, TEAL);
        }
    }
    for (int i = 1; i >= 0; --i) {
        bool hold = (i == s->pick && !lit);
        int y = 119 + 42 * i, h = s->hand[i];
        Color c = hold ? GOLD : CREAM;
#if defined(__APPLE__)
        if (TOUCH_UI && !lit) {
            int top = 103 + 64*i;
            touchChoiceButton(319,top,63,60,"Left",TOUCH_DIAL,i,LEFT);
            touchName(i ? "Short hand left" : "Long hand left");
            touchChoiceButton(536,top,65,60,"Right",TOUCH_DIAL,i,RIGHT);
            touchName(i ? "Short hand right" : "Long hand right");
            touchBox(386,top,146,60,7,hold ? SELECTED : LEDGER_INK,248);
            label(-459,top+18,0,c,"%s    %d",i ? "Short" : "Long",h ? h : 12);
            touchCell(386,top,146,60,TOUCH_DIAL,i,0);
            touchName(i ? "Select short hand" : "Select long hand");
        } else
#endif
        {
            if (hold)
                rect(322, y - 4, 273, 34, SELECTED, 255);
            label(338, y, 0, c, "%s %s", hold ? ">" : " ", i ? "Short" : "Long");
            label(-555, y, 0, c, "%d", h ? h : 12);
        }
        gild(h, i, c);
    }
    rosette(12, hub, 11, 10, OLD_BRASS);
    rosette(8, hub, 6, 6, GOLD);
    label(-458, 80, 0, GOLD, "Meet on star %d", goal);
    if (lit) {
        paragraph((g->p.sundrift & TWIN_SHADE) == TWIN_SHADE
                      ? "Both shadows meet. The lid of the well has slid open."
                      : "A shadow falls across the well. One more clock.",
                  333, 215, 258, TEAL);
        bottom("A or B   Step away");
        return;
    }
    if (TOUCH_UI && s->step) {
        label(326,232,0,TEAL,"Glow   %ds   /   Next turn",(s->step+59)/60);
        touchButton(323,266,277,60,"End preview",R);
    } else if (s->step) {
        label(333, 215, 0, TEAL, "Glow   %ds", (s->step + 59) / 60);
        paragraph(TOUCH_UI ? "Dots show one turn right." : "Dots show one turn right. R to end.", 333, 248, 258, CREAM);
    } else {
        paragraph(knot & FAST_KNOT   ? "Mooring knot holds the other hand still."
                  : knot & SLIP_KNOT ? "Slip knot pulls the follower backwards."
                  : s->station       ? "Short pulls long twice. Long pulls short once."
                                     : "Short pulls both. Long turns alone.",
                  TOUCH_UI?323:333, TOUCH_UI?239:208, TOUCH_UI?278:258, TEAL);
        if (glow && !TOUCH_UI)
            label(333, 292, 0, GOLD, "R   Glow preview");
    }
    panel(15, 342, 610, 70);
    if (s->note == MISALIGNED)
        label(-320, 349, 0, RUST, "Both tips must point to the star.");
    else if (s->clue) {
        int pick;
        int d = shadeHint(s->hand, s->station, knot, &pick);
        if (d)
            label(-320, 349, 0, TEAL, "Turn the %s hand %s by %d.", pick ? "short" : "long",
                  d < 0 ? "left" : "right", d < 0 ? -d : d);
        else
            label(-320, 349, 0, TEAL, TOUCH_UI ? "Now tap Test shadow." : "Now try A.");
    } else
        label(-320, 349, 0, GOLD, TOUCH_UI ? "Turn each hand to the star." : "Up/down   Pick hand      Left/right   Turn");
    label(-320, 378, 0, CREAM, "A   Test shadow     X   Reset");
    bottom(TOUCH_UI && glow && !s->step ? "R   Glow preview     Y   Hint     B   Step away" : "Y   Hint       B   Step away");
}

static void glass(int x, const Sandbook *s, int i) {
    int cap = i ? 3 : 5, y = 279 - 28 * cap;
    bool chosen = i == s->pick;
    touchCell(x-66,76,132,241,TOUCH_GLASS,i,0);
    touchName(i ? "Select short glass" : "Select tall glass");
    Color edge = chosen ? GOLD : MUTED;
    int height = 28 * s->glass[i] + 28 * (s->from[i] - s->glass[i]) * s->step / 20;
    if (chosen)
        rect(x - 63, 86, 126, 34, SELECTED, 255);
    label(-x, 90, 0, edge, "%s%s", chosen ? "> " : "", i ? "Short" : "Tall");
    rect(x - 46, y, 92, 280 - y, edge, 255);
    rect(x - 41, y, 82, 275 - y, INK, 255);
    if (height > 0) {
        rect(x - 40, 275 - height, 80, height, 0x248eb2, 255);
        rect(x - 40, 275 - height, 80, 4, TEAL, 255);
    }
    rect(x - 54, y - 4, 108, 8, edge, 255);
    rect(x - 52, 280, 104, 7, edge, 255);
    for (int j = 1; j <= cap; j++) {
        rect(x - 40, 275 - j * 28, 18, 3, CREAM, 255);
        rect(x + 23, 275 - j * 28, 17, 3, CREAM, 255);
    }
    label(-x, 292, 0, edge, "%d / %d", s->glass[i], cap);
}
static void water(const Game *g) {
    const Sandbook *s = &g->sand;
    unsigned k = g->p.sundrift, locks = waterLatch(s->glass);
    const unsigned latch[] = {LATCH_FOUR, LATCH_TWO, LATCH_ONE};
    const char *name[] = {"Wheel", "Drawer", "Stair"};
    const char *what[] = {"4 tall", "2 tall", "1 short"};
    tablet("The water clock");
    panel(12, 64, 616, 262);
    glass(104, s, 0);
    glass(245, s, 1);
    if (s->step) {
        int i = s->flow / GLASS_MOVES, flow = s->flow % GLASS_MOVES;
        float f = (20 - s->step) * .05f, x = i ? 245 : 104;
        Point drop = {x, 123 + f * 79};
        if (flow == POUR_ACROSS)
            drop = (Point){x + (i ? -1 : 1) * (48 + 45 * f), 163 - 79 * f * (1 - f)};
        if (flow == TIP_WATER)
            drop = (Point){x + (i ? 61 : -61), 169 + f * 99};
        rosette(6, drop, 7, 6, s->cooled ? CREAM : TEAL);
    }
    if (!TOUCH_UI) label(325, 85, 0, TEAL, "L   Pick hint");
    for (int i = 0; i < 3; i++) {
        int y = TOUCH_UI ? 91+62*i:125+40*i;
        bool open = k & latch[i], ready = locks & latch[i];
        touchCell(321,y-18,285,60,TOUCH_LATCH,i,0);
        touchName(name[i]);
        if (s->station == i)
            rect(321, TOUCH_UI ? y-18:y-5, 285, TOUCH_UI ? 60:35, SELECTED, 255);
        label(330, y, 0, ready ? GOLD : CREAM, "%s", name[i]);
        label(452, y, 0, ready ? GOLD : CREAM, "%s", what[i]);
        if (open)
            icon(566, y - 1, 21, I_CHECK, TEAL);
    }
    if (TOUCH_UI && handLearned(g->p.school, ICE_HAND))
        touchButton(321,261,136,60,s->cooled ? "Thaw":"Frost",R);
    else if (handLearned(g->p.school, ICE_HAND))
        label(325, 246, 0, s->cooled ? TEAL : GOLD,
              s->cooled ? (TOUCH_UI ? "R   Thaw" : "Ice on     R thaw") : "R   Frost one cup");
    if (TOUCH_UI) {
        label(466,265,0,TEAL,"%s",k&SHORT_POUR?"Star won":s->turns<99?"Star at 6":"Empty both");
        if (s->turns<99) label(466,292,0,MUTED,"Moves  %d",s->turns);
        else label(466,292,0,MUTED,"to reset");
    } else if (k & SHORT_POUR)
        label(325, 286, 0, TEAL, "Six moves   Won!");
    else if (s->turns < 99)
        label(325, 286, 0, MUTED, "Moves  %d    Star at 6", s->turns);
    else
        label(325, 286, 0, MUTED, "Empty both to reset");
    panel(12, 331, 616, 82);
    if (s->note == WATER_SET)
        label(-320, 341, 0, TEAL, "Open!%s%s%s", locks & LATCH_FOUR ? "   Wheel" : "",
              locks & LATCH_TWO ? "   Drawer" : "", locks & LATCH_ONE ? "   Stair" : "");
    else if (s->note == EMPTY_GLASS)
        label(-320, 341, 0, RUST, "No water moved. Check the levels.");
    else if (s->clue) {
        int hint = glassHint(s->glass, latch[s->station]);
        if (hint < 0)
            label(-320, 341, 0, TEAL, TOUCH_UI ? "Catch the %s now." : "X   Catch the %s now.", name[s->station]);
        else if (s->cooled && hint % GLASS_MOVES == POUR_ACROSS)
            label(-320, 341, 0, TEAL, TOUCH_UI ? "Thaw first for a full pour." : "R   Thaw first for a full pour.");
        else {
            const char *move[] = {"Fill", "Empty", "Pour from"};
            label(-320, 341, 0, TEAL, "%s the %s glass.", move[hint % GLASS_MOVES],
                  hint / GLASS_MOVES ? "short" : "tall");
        }
    } else if (s->note == WRONG_LEVEL)
        label(-320, 341, 0, RUST, "No catch here. Match one of the levels.");
    else
        label(-320, 341, 0, GOLD, TOUCH_UI ? "Tap a glass to select it or a level for a hint." : "Left/right   Pick glass    Up fill    Down empty");
    label(-320, 375, 0, CREAM, TOUCH_UI ? "Up   Fill    Down   Empty    A   Pour across    X   Catch level" : "A   Pour across      X   Catch level");
    bottom(TOUCH_UI ? "Y   Hint     B   Leave" : "Y   Hint       B   Leave water here");
}

static void readClock(const Game *g) {
    const Save *p = &g->p;
    const Chapter *c = sandChapter(p);
    tablet("The Minute Garden");
    panel(19, 67, 602, 343);
    label(-320, 83, 0, GOLD, "%s", c->task.goal);
    paragraph(c->story, 43, 123, 554, CREAM);
    rect(47, 240, 546, 2, OLD_BRASS, 255);
    if (g->p.pets & WALKIES && !(p->sundrift & TWIN_SHADE)) {
        icon(47, 253, 23, I_PAW, GOLD);
        label(82, 253, 0, GOLD, "Sasha is following an orange print.");
    } else
        label(43, 253, 0, GOLD, "Tavi's notes");
    paragraph(sandHint(p, Q_SUNDRIFT), 43, 290, 554, TEAL);
    bottom(p->sundrift & LENS_SET ? "X   Catch lens      A or B   Close" : "A or B   Close");
}
static void gardenChoice(const Sandbook *s) {
    bool lamp = s->pick;
    if (s->mode == SAND_CHECK) {
        exchange(lamp ? "Send it below?" : "Send it up?",
                 lamp ? "The water will stay here for good. The day shift will come down for a "
                        "minute in a garden of lamplight."
                      : "The water will go up to the market for good. The night shift will come up "
                        "for a minute in the sun.",
                 "A   Send the water        B   Choose again");
        return;
    }
    tablet("A minute for both shifts");
    panel(24, TOUCH_UI ? 165:187, 592, TOUCH_UI?245:223);
    for (int i = 0; i < 2; i++) {
        int y = TOUCH_UI ? 193+63*i:205+47*i;
        if (s->pick == i)
            rect(46, TOUCH_UI ? y-18:y-4, 548, TOUCH_UI ? 60:37, SELECTED, 255);
        touchCell(46,y-18,548,60,TOUCH_GARDEN,i,0);
        touchName(i ? "Under the lamps" : "In the market");
        icon(69, y, 24, i ? I_LAMP : I_SUN, s->pick == i ? GOLD : MUTED);
        label(112, y, 0, s->pick == i ? GOLD : CREAM, "%s",
              i ? "Under the lamps" : "In the market");
    }
    paragraph(lamp ? "Keep the flowers in the cool. The people who light the streets will get the "
                     "first look at them."
                   : "Let the flowers grow among the stalls. People coming off the night shift can "
                     "sit in the morning sun.",
              51, 309, 534, CREAM);
    bottom(TOUCH_UI ? "A   Look      B   Later" : "Up/down   Choose      A   Look      B   Later");
}
void sandPanel(const Game *g) {
    const Sandbook *s = &g->sand;
    unsigned k = g->p.sundrift;
    switch (s->mode) {
    case SAND_SAIL:
        exchange("Sundrift",
                 k ? "West of the rain, a hundred chimneys of sand. Two hands above them."
                   : "A brass tooth taped to the chart. A note in orange ink. Our clocks keep "
                     "perfect time. Please come at once.   Tavi",
                 "A   Sail to Sundrift      B   Stay");
        break;
    case SAND_DEPART:
        exchange("The Long Table",
                 "A line of salt on the jetty where the tide got to yesterday. A clean blue "
                 "handkerchief on the mast.",
                 g->p.sleeve & NETTLE_SAILED ? "A  Ship    X  Other shores    B  Stay" : "A   Back to the ship      B   Stay");
        break;
    case SAND_INTRO:
        exchange("Tavi",
                 "The gloves? Hot brass. Dad stitched a sun on the thumb so I'd know which hand to "
                 "put it on. He stitched it on both thumbs.",
                 "A   Listen       B   Later");
        break;
    case SAND_TELL:
        exchange("Tavi",
                 "I fixed that gap in the wheel. Now I go on duty the second Dad gets off. We used "
                 "to have a whole minute. The flowers died too.",
                 "A   See the notes       B   Later");
        break;
    case SAND_READ:
        readClock(g);
        break;
    case SAND_DIAL:
        dial(g);
        break;
    case SAND_BELOW:
        exchange("The well",
                 "Two shadows make one. There are steps inside. Water sounds different down there. "
                 "Like somebody counting.",
                 "A   Climb down       B   Stay");
        break;
    case SAND_RISE:
        exchange("A disc of sky",
                 "Past the counterweights to the well lip. All the way up I can smell oranges.",
                 "A   Climb out       B   Stay");
        break;
    case SAND_STAIR:
        exchange(
            "The lamp keepers' stair",
            "A second way in. There's a little shelf on every landing. Just big enough for a mug.",
            g->p.area == UNDERGLASS ? "A   Up to the awning       B   Stay"
                                    : "A   Down to the lamps       B   Stay");
        break;
    case SAND_POUR:
        water(g);
        break;
    case SAND_MINUTE:
        exchange("The tooth was hollow",
                 "Inside, in Dad's writing. One minute of water for the garden. One minute of "
                 "daylight for you and me.",
                 "A   Fit the hollow tooth      B   Later");
        break;
    case SAND_CHOOSE:
    case SAND_CHECK:
        gardenChoice(s);
        break;
    case SAND_WOKEN:
        exchange("The minute nobody works",
                 k & SUN_GARDEN ? "The pipe rings all the way up to the awning. I hear someone in "
                                  "the market drag a second chair across the sand."
                                : "The first flower opens under a lamp. I can hear footsteps "
                                  "hurrying down the stairs. Then slowing down.",
                 "A   Leave the wheel");
        break;
    case SAND_LENS:
        exchange("The catch lens",
                 k & LENS_FOUND ? "On the velvet, a ring where the lens used to be. Tavi knows how "
                                  "the little clip works."
                                : "A brass clip with a blue lens. Through it I can see the water "
                                  "gather before it drops. I wonder what Tavi used it for.",
                 k & LENS_FOUND ? "A or B   Close" : "A   Take to Tavi       B   Leave it");
        break;
    case SAND_FIT:
        exchange(k & LENS_FITTED ? "Catch lens on" : "Catch lens off",
                 k & LENS_FITTED ? "Against Tambour. Take it off for a longer strike and the usual "
                                   "L timing. Fit it again free in the book."
                                 : "Against Tambour. More time to catch a blow with L, but a "
                                   "shorter strike. Take it off free in the book.",
                 k & LENS_FITTED ? "A   Take off       B   Leave on"
                                 : "A   Clip on       B   Leave off");
        break;
    case SAND_REST:
    case SAND_CUPS:
        panel(17, 318, 606, 94);
        if (s->mode == SAND_REST) {
            label(-320, 332, 0, GOLD, "Dad     What time is it?");
            label(-320, 368, 0, CREAM, "Tavi     I haven't the faintest idea.");
            bottom("A   Pass the sugar       B   Back to the flowers");
        } else {
            label(-320, 332, 0, GOLD, "Dad     Good.");
            label(-320, 368, 0, CREAM, "They sit a little longer.");
            bottom("A or B   Back to the flowers");
        }
        break;
    case SAND_BED:
        exchange(
            k & GARDEN_SHOOT ? "A second flower" : "One minute",
            s->note == SPROUTED ? "The new stem has leant all the way over to the next chair. The "
                                  "flower opens exactly where a hand would rest."
            : k & GARDEN_PLUM
                ? "They're taking a minute on the ship too. Even when the potatoes are boiling."
            : k & GARDEN_STORY ? "A minute off at sea. I'll tell Plum on the Long Table. There's "
                                 "an empty square at the end of every watch."
                               : "Two names on each little plate. One for the day shift. One for "
                                 "the night. I wonder if we could do this aboard the ship.",
            !(k & GARDEN_SHOOT) && handLearned(g->p.school, GREEN_HAND)
                ? (k & GARDEN_STORY ? "X   Sit     R   Growing     B   Leave"
                                    : "A  Remember    X  Sit    R  Growing    B  Leave")
                : (k & GARDEN_STORY ? "X   Sit       B   Leave"
                                    : "A  Remember for Plum    X  Sit    B  Leave"));
        break;
    }
}
