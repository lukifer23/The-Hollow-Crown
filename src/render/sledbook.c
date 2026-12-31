#include "winterview.h"

// A toy ridge on the bench. Numerals show the entire cost for this load.
// Two rails mark a drift. The bright arrow points along just the edge the
// player is examining. Neither inspecting nor drawing a road spends coal.
enum {
    SNOW_INK = 0x16263b,
    WOODLAND = 0x23504f,
    PALE_WOOD = 0xf5d48b,
    MAP_PAPER = 0x31516a,
    TORCH_RED = 0xd6523a,
    OPEN_SKY = 0xd2f6fc
};

static int px(int i) {
    return 55 + 87 * (i % SLED_COLS);
}
static int pz(int i) {
    return 104 + 75 * (i / SLED_COLS);
}

static void snowTile(int x, int y, int n, Color c) {
    rect(x - n + 4, y - n, 2 * n - 8, n * 2, c, 255);
    rect(x - n, y - n + 4, 2 * n, n * 2 - 8, c, 255);
}

static void fir(int x, int y, int r) {
    rect(x - 2, y - 2, 4, r / 2, 0x1d263b, 255);
    for (int i = 0; i < 2; i++) {
        int a = y - i * r / 2;
        inkFace((Point){x - r, a}, (Point){x, a - r - 4}, (Point){x + r, a},
                i ? 0x487579 : 0x213b4c, 255);
    }
}

// The wren wears a little hat. Its angular tail points upward even in
// the small token in the right-hand column.
static void wren(int x, int y, Color c) {
    inkFace((Point){x - 6, y}, (Point){x - 16, y - 8}, (Point){x - 8, y + 8}, c, 255);
    rect(x - 7, y - 1, 15, 10, c, 255);
    rect(x, y - 8, 10, 10, c, 255);
    rect(x + 6, y - 6, 3, 3, INK, 255);
    inkFace((Point){x + 10, y - 5}, (Point){x + 15, y - 2}, (Point){x + 10, y}, GOLD, 255);
    rect(x - 2, y - 11, 14, 3, 0xff9077, 255);
    rect(x + 1, y - 15, 8, 5, TORCH_RED, 255);
    rect(x - 6, y, 7, 5, 0xab5c39, 255);
}

static void figurePin(int x, int y, int n, Color coat) {
    inkFace((Point){x - 9, y + 11}, (Point){x, y - 8}, (Point){x + 9, y + 11}, coat, 255);
    rect(x - 5, y - 10, 10, 10, 0xffd594, 255);
    rect(x - 7, y - 12, 14, 5, coat, 255);
    rect(x - 7, y + 1, 14, 3, PALE_WOOD, 255);
    if (n) {
        rect(x - 2, y - 15, 5, 5, CREAM, 255);
        rect(x + 5, y - 8, 3, 8, coat, 255);
    } else
        rect(x - 6, y - 16, 12, 4, coat, 255);
}

static void hearth(int x, int y) {
    icon(x - 14, y - 14, 28, I_HOME, CREAM);
    inkFace((Point){x - 6, y + 8}, (Point){x + 2, y - 5}, (Point){x + 6, y + 8}, RUST, 255);
    rect(x - 2, y + 3, 4, 6, GOLD, 255);
}

static void lampPost(int x, int y, int sign) {
    rect(x - 3, y - 9, 6, 19, 0xcc9560, 255);
    rect(x - 10, y - 9, 20, 4, PALE_WOOD, 255);
    rect(x - 6, y - 1, 12, 3, 0x9d6b40, 255);
    if (sign) {
        rect(x - 7, y - 8, 15, 13, 0xffd76b, 255);
        rect(x - 4, y - 6, 9, 9, CREAM, 255);
    }
}

static void marker(const WhiteMap *m, const Sleigh *s, int spot, bool chosen) {
    int x = px(spot), y = pz(spot);
    char mark = sledPost(m, spot);
    if (chosen)
        snowTile(x, y, 23, GOLD);
    if ((mark == 'A' && (s->aboard & 1)) || (mark == 'B' && (s->aboard & 2)) ||
        (mark == '*' && (s->aboard & SLED_WREN)) || (mark == '+' && (s->taken & (1u << spot))))
        mark = '.';
    if (mark == '.' && !chosen) {
        snowTile(x, y, 11, SNOW_INK);
        rect(x - 5, y - 5, 10, 10, 0xa9c7cf, 255);
        rect(x - 2, y - 2, 4, 4, INK, 255);
        return;
    }
    snowTile(x, y, 19, mark == 'E' ? TORCH_RED : mark == '+' ? WOODLAND : SNOW_INK);
    switch (mark) {
    case 'A':
    case 'B':
        figurePin(x, y, mark == 'B', mark == 'A' ? 0xfe8363 : 0x82e2db);
        break;
    case '+':
        icon(x - 15, y - 15, 30, I_STOVE, TEAL);
        break;
    case '*':
        wren(x, y, PALE_WOOD);
        break;
    case 'E':
        hearth(x, y);
        break;
    case 'H':
        lampPost(x, y, true);
        break;
    default:
        rect(x - 6, y - 6, 12, 12, PALE_WOOD, 255);
        break;
    }
}

static void toySled(int x, int y, unsigned load) {
    rect(x - 20, y + 12, 41, 5, INK, 255);
    rect(x - 19, y + 11, 37, 3, 0xffedbf, 255);
    rect(x - 19, y - 7, 38, 14, 0x9e4627, 255);
    rect(x - 16, y - 4, 32, 9, 0xfa995d, 255);
    if (load & 1)
        figurePin(x - 8, y - 8, 0, 0xd64737);
    if (load & 2)
        figurePin(x + 7, y - 8, 1, 0x42c8bc);
    for (int i = -1; i <= 1; i += 2)
        rect(x + i * 12 - 2, y + 5, 4, 6, 0xf8cb7c, 255);
    rect(x - 21, y - 2, 42, 5, 0xffc467, 255);
    rect(x + 17, y - 12, 4, 14, TORCH_RED, 255);
    rect(x + 18, y + 8, 5, 5, 0xffedbf, 255);
}

static void linkRoad(const WhiteMap *m, const Sleigh *s, int n, int dir, int chosen) {
    Sleigh here = *s;
    here.spot = n;
    int cost = sledCharge(m, &here, dir);
    if (!cost)
        return;
    int x = px(n), y = pz(n);
    bool side = dir == SLED_RIGHT;
    int next = n + (side ? 1 : SLED_COLS);
    int mid = (x + px(next)) / 2, h = (y + pz(next)) / 2;
    bool selected = (n == s->spot && next == chosen) || (next == s->spot && n == chosen);
    bool cord = needleCrossing(m, &here, dir);
    bool deep = m->grid[2 * (n / SLED_COLS) + !side][2 * (n % SLED_COLS) + side] == '2';
    Color ink = selected ? GOLD : cord ? TEAL : deep ? OPEN_SKY : 0x9fb8c7;
    int w = side ? 87 : 6, len = side ? 6 : 75;
    rect(x - (side ? 0 : 3), y - (side ? 3 : 0), w, len, ink, 255);
    if (deep)
        rect(x - !side, y - side, side ? w : 2, side ? 2 : len, MAP_PAPER, 255);
    rect(mid - 9, h - 12, 19, 24, selected ? GOLD : SNOW_INK, 255);
    label(-mid, h - 12, 0, selected ? INK : cord ? TEAL : CREAM, "%d", cost);
    if (selected) {
        int a = px(chosen) - px(s->spot), b = pz(chosen) - pz(s->spot);
        int dx = (a > 0) - (a < 0), dy = (b > 0) - (b < 0);
        Point tip = {mid + dx * 22, h + dy * 20};
        inkFace(tip, (Point){tip.x - 8 * dx + 7 * dy, tip.z - 8 * dy + 7 * dx},
                (Point){tip.x - 8 * dx - 7 * dy, tip.z - 8 * dy - 7 * dx}, GOLD, 255);
    }
}

static void sledPanel(const Game *g) {
    const Palace *w = &g->palace;
    const RailLesson *l = &w->lesson;
    const Sleigh *s = &l->sled;
    bool high = g->p.area == UPPER_GEAR;
    const WhiteMap *m = whiteChart(high);
    Sleigh ghost = *s;
    int dir = l->face;
    int fee = sledCharge(m, s, dir);
    if (fee) {
        ghost.moves = 0;
        ghost.coal = m->coal;
        sledStep(m, &ghost, dir);
    }
    int chosen = fee ? ghost.spot : -1;
    palaceHead(trialTitle(high, false));
    panel(12, 67, 427, 300);
    rect(16, 71, 419, 292, MAP_PAPER, 255);
    for (int i = 0; i < 12; i++) {
        int x = 97 + 87 * (i % 4), y = 145 + 75 * (i / 4);
        fir(x - 10, y - 6, 10);
        fir(x + 11, y + 9, 14);
    }
    for (int i = 0; i < ROAD_POSTS; i++) {
        linkRoad(m, s, i, SLED_RIGHT, chosen);
        linkRoad(m, s, i, SLED_DOWN, chosen);
    }
    if (TOUCH_UI) {
        // Pick a real adjacent stop. The displayed fee still needs an
        // explicit Pay tap before changing coal or the saved route.
        const int keys[]={UP,LEFT,RIGHT,DOWN};
        const int offsets[]={-SLED_COLS,-1,1,SLED_COLS};
        const char *const names[]={"North","West","East","South"};
        for (int k=0;k<4;++k) {
            int cost=sledCharge(m,s,k);
            if (!cost) continue;
            int to=s->spot+offsets[k],cx=px(to),cy=pz(to);
            touchBox(cx-31,cy-31,62,62,17,k==dir ? GOLD : TEAL,218);
            touchBox(cx-29,cy-29,58,58,15,k==dir ? SELECTED : MAP_PAPER,255);
            touchCell(cx-31,cy-31,62,62,TOUCH_ACTION,0,keys[k]);
            touchName(names[k]);
            char price[28];
            snprintf(price,sizeof price,"%d coal",cost);
            touchStatus(price,dir==k);
        }
    }
    for (int i = 0; i < ROAD_POSTS; i++)
        marker(m, s, i, i == chosen);
    int x = px(s->spot), y = pz(s->spot);
    if (l->slide) {
        x += (px(l->from) - x) * l->slide / 12;
        y += (pz(l->from) - y) * l->slide / 12;
    }
    snowTile(x, y, 24, INK);
    snowTile(x, y, 20, SELECTED);
    toySled(x, y + 3, s->aboard);
    panel(446, 67, 182, 300);
    label(-537, 83, 0, GOLD, "Coal   %d / %d", s->coal, m->coal);
    rect(465, 115, 144, 8, MAP_PAPER, 255);
    rect(465, 115, 144 * s->coal / m->coal, 8, GOLD, 255);
    label(-537, 137, 0, CREAM, "Steps   %d / %d", s->moves, ROAD_MOVES);
    label(-537, 175, 0, CREAM, "Aboard   %d / 2", __builtin_popcount(s->aboard & ROAD_PAIR));
    figurePin(490, 226, 0, s->aboard & 1 ? 0xfc6d43 : MAP_PAPER);
    figurePin(537, 226, 1, s->aboard & 2 ? TEAL : MAP_PAPER);
    if (s->aboard & SLED_WREN)
        wren(583, 226, PALE_WOOD);
    else
        icon(568, 210, 30, I_SPARK, MAP_PAPER);
    if (needleCrossing(m, s, dir)) {
        Sleigh plain = *s;
        plain.threaded = false;
        label(-537, 259, 0, TEAL, "Needle   %d to %d", sledCharge(m, &plain, dir), fee);
    } else
        label(-537, 259, 0, MUTED, "%s", s->threaded ? (s->used ? "Thread spent" : "Thread ready")
                                                     : fee ? "Road chosen" : "Pick a road");
    if (TOUCH_UI) {
        if (fee) {
            char pay[32];
            snprintf(pay,sizeof pay,"Pay %d coal",fee);
            touchButton(458,294,158,62,pay,A);
        } else label(-537,312,0,TEAL,"Tap a post");
        panel(12,373,616,40);
        label(-320,381,0,GOLD,"%s",sledCall(g));
        palaceKeys(s->moves ? "X   Undo     L   Start over     Y   Help     B   Leave"
                            : "Y   Help     B   Leave");
        return;
    }
    if (fee)
        label(-537, 299, 0, fee > s->coal ? RUST : GOLD, "A   Pay %d", fee);
    else
        label(-537, 299, 0, CREAM, "A   Move");
    label(-537, 331, 0, s->moves ? TEAL : MUTED, "X   Undo");
    panel(12, 373, 616, 46);
    label(-320, 383, 0, GOLD, "%s", sledCall(g));
    palaceKeys(s->moves ? "B   Leave      Y   Help      L   Start over"
                        : "B   Leave      Y   Help");
}

static void whiteRules(const Game *g) {
    const Save *p = &g->p;
    bool high = p->area == UPPER_GEAR;
    bool resume = high ? p->lastTrip : p->whiteTrip;
    bool thread = g->palace.lesson.next;
    palaceHead(trialTitle(high, false));
    panel(14, 68, 612, 350);
    figurePin(53, 110, 0, 0xf9785b);
    figurePin(86, 110, 1, TEAL);
    hearth(118, 110);
    label(154, 97, 0, GOLD, "Take both people to the house.");
    paragraph(TOUCH_UI ? "Tap a lit post, then pay for the ride. Each number shows the cost in coal with your riders. Take up to 14 steps. No clock."
                     : "Choose a road with the arrows. A pulls the sled. Each number is the coal it "
              "costs with your riders. Take up to 14 steps. No clock.",
              36, 143, 560, CREAM);
    icon(34, 258, 32, I_STOVE, TEAL);
    label(78, 262, 0, TEAL, "A stove adds up to 7 coal once.");
    wren(50, 319, PALE_WOOD);
    label(78, 306, 0, CREAM, "Extra star   /   Bring the wren too.");
    const char *line = resume ? "A   Carry on from the last post."
                       : p->watchfire & NEEDLE_KEPT
                           ? (thread ? "Thread ready   /   R1 puts the Needle away."
                                     : "R1   Take the Needle for a cheaper crossing.")
                           : "First rescue   /   Lamplighter's Needle";
    if (TOUCH_UI) {
        if (resume)
            label(35,363,0,GOLD,"Resume at the last post.");
        else if (p->watchfire & NEEDLE_KEPT) {
            touchButton(40,346,232,62,thread ? "Put Needle away" : "Take Needle",R);
            label(298,365,0,GOLD,"For a cheaper crossing.");
        } else label(35,363,0,GOLD,"%s",line);
    } else label(35, 363, 0, GOLD, "%s", line);
    palaceKeys(resume ? "A  Resume      X  Marks      Y  Help      B  Leave"
                      : "A  Begin      X  Marks      Y  Help      B  Leave");
}

static void whiteHelp(const Game *g) {
    const Palace *w = &g->palace;
    bool high = g->p.area == UPPER_GEAR;
    palaceHead(w->advice == 2 ? "One way home"
               : w->advice    ? "A word from Malka"
                              : "How the sled works");
    panel(14, 68, 612, 350);
    if (!w->advice) {
        paragraph(
            high
                ? "One coal on a plain road. Two on a double line. Add one for each person on the "
                  "sled. "
                  "In deep snow with riders, add one more. The numbers do the sums."
                : "Each step costs one coal. Two over a double line. Each person on board adds one "
                  "more coal per step. The numbers do the sums. The wren weighs nothing.",
            36, 94, 565, CREAM);
        paragraph(g->p.watchfire & NEEDLE_KEPT
                      ? "Take the Needle with R1 before a trip. Your first double line with riders "
                        "costs as little as a plain road."
                      : "A stove gives up to seven. Passengers board when you reach them. X undoes "
                        "a step. B keeps your place.",
                  36, 271, 565, TEAL);
        palaceKeys("A   A small hint        B   Back");
    } else if (w->advice == 1) {
        paragraph(high ? "See that stove near the top of the pass? Visit it just before you go up "
                         "to the ridge. "
                         "Bring the wren down from the left if you like."
                       : "You can reach the stove on the right without taking a passenger. But "
                         "then who will "
                         "you have to go back for?",
                  36, 101, 561, CREAM);
        label(36, 307, 0, GOLD, "Want to see a whole trip?");
        label(36, 353, 0, MUTED, "Or press B and try your own way.");
        palaceKeys("A   Show one route       B   Back");
    } else {
        label(36, 94, 0, GOLD, "From the lantern, one step at a time");
        paragraph(high ? "Go up twice. Right twice to the stove. Up to the ridge. Right twice for "
                         "the first watcher. "
                         "Down three times for the other. Left to the house."
                       : "Up twice, then right three times, right along the top. Down to the "
                         "stove. Right for "
                         "the second watcher. Down twice to the house.",
                  36, 152, 561, CREAM);
        label(36, 356, 0, TEAL, "L on the board starts a new trip.");
        palaceKeys("A   Rules        B   Back");
    }
}

static void watchResult(const Game *g) {
    const Palace *w = &g->palace;
    bool high = g->p.area == UPPER_GEAR, red = w->site == UPPER_RAIL || w->site == LOWER_RAIL;
    bool first = w->lesson.award;
    bool star = w->lesson.star;
    palaceHead(trialTitle(high, red));
    panel(14, 69, 612, 348);
    bool review = w->mode == WATCH_MARKS;
    if (review || w->advice) {
        unsigned k = g->p.watchfire;
        label(37, 95, 0, GOLD, "My marks     /     Star for a clean run or a wren");
        static const char *const marks[] = {"Hollow Forge", "White Road", "Upper rail",
                                            "Upper sled"};
        for (int i = 0; i < 4; i++) {
            int y = 153 + 43 * i;
            bool met = k & (1u << i);
            icon(44, y - 3, 31, met ? I_CHECK : I_BEZEL, met ? TEAL : MUTED);
            label(88, y, 0, met ? CREAM : MUTED, "%s", marks[i]);
            label(399, y, 0, met ? TEAL : MUTED, "%s",
                  met                            ? "Done"
                  : i >= 2 && !(k & LOWER_STAMP) ? "Lower first"
                                                 : "Open");
            if (k & (16u << i))
                icon(554, y - 6, 34, I_SUN, GOLD);
        }
        label(37, 355, 0, GOLD, "%s",
              k & LOWER_STAMP ? "Try again freely. Each mark pays once."
                              : "Finish either lower trial to try both above.");
    } else {
        icon(34, 85, 35, star ? I_SUN : red ? I_SHIELD : I_HOME, GOLD);
        label(80, 92, 0, GOLD, "%s",
              star    ? "A new star!"
              : first ? "First stamp"
                      : "Practice complete");
        if (w->result)
            label(457, 92, 0, TEAL, "+%d XP", w->result);
        else if (first)
            label(440, 92, 0, TEAL, "XP full");
        const char *story =
            high ? (red ? "The armor bows. Above you, boots on the iron stair. A second watch has "
                          "come to take your place."
                        : "Two figures at the fire. Malka pulls her little wooden self out of the "
                          "sled and goes home with it in her pocket.")
                 : (red ? "A spring rolls out of the empty cuff. 'You put it on a copper ring,' "
                          "says Malka. 'It remembers the way back.'"
                        : "One of the figures has a long silver needle in its sleeve. The other "
                          "has a little length of road.");
        paragraph(story, 37, 140, 565, CREAM);
        if (!high || !red)
            label(37, 239, 0, CREAM, "See your tools   /   Select, Skills, Y");
        label(37, 281, 0, TEAL, "%s",
              red ? (high                        ? "Malka can go home now."
                     : g->p.ashbank & BAKER_RING ? "Return spring   /   Faster reply on a parry."
                                                 : "Return spring   /   Fit the bakery ring.")
                  : "Needle   /   R1 before the next sled trip.");
        label(37, 326, 0, GOLD, "%s",
              g->p.watchfire & APPLE_SHELTER  ? "There's a place to rest in Windmere."
              : g->p.watchfire & WINTER_FRAME ? "Take the frame to Windmere's pip."
              : g->p.watchfire & UPPER_STAMP  ? "Try the forge in the First Furnace."
                                              : "Far stair   /   Try the upper gear.");
        label(37, 372, 0, MUTED, "%s",
              !red && !(g->p.watchfire & LETTER_LANDED)
                  ? "Show the Needle to Pellen on the Grey Mile."
              : g->p.watchfire & BELL_KEPT ? "Display your tools at the cottage."
                                           : "An old bell waits below the court.");
    }
    palaceKeys(review      ? "B   Back"
               : w->advice ? "Y   Back to result     A   Leave"
                           : "Y   My marks          A   Leave");
}

void practicePanel(const Game *g) {
    switch (g->palace.mode) {
    case WHITE_RULES:
        whiteRules(g);
        break;
    case WHITE_RUN:
        sledPanel(g);
        break;
    case WHITE_HELP:
        whiteHelp(g);
        break;
    case WHITE_ERASE:
        palaceHead("Start this route again?");
        panel(14, 132, 612, 202);
        paragraph(
            "Put the sled back at the lantern. Only this route starts over. Keep every stamp, "
            "star and tool you have earned.",
            36, 165, 562, CREAM);
        palaceKeys("A   Start over          B   Keep my place");
        break;
    case WATCH_MARKS:
    case WATCH_RESULT:
        watchResult(g);
        break;
    default:
        craftPanel(g);
        break;
    }
}
