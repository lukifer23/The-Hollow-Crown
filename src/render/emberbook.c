#include "interface.h"

// Three pages for Emberfall. Marks, numbers and arrows carry every answer.
enum { BOXBG = 0x1f2e45, COLD = 0x3d4a68, OAK = 0x6b4338, IRON = 0x565266, STONECUT = 0xa08d86, INKY = 0x26304c };
static Color warmth(int h) {
    static const Color c[HEAT_TOP + 1] = {0x4a3a48, 0x6a3a40, 0x8a3a38, 0xa83e34, 0xc24a34, 0xd65c34, 0xe57236,
                                          0xee8a3c, 0xf4a244, 0xf8ba54, 0xfbd070, 0xfde49a, 0xfff6d8};
    return c[h < 0 ? 0 : h > HEAT_TOP ? HEAT_TOP : h];
}
static void help(const char *thing, bool on) {
    label(-320, 430, 0, TEAL, "Y   %s      B   Leave the %s", on ? "Hide hint" : "Hint", thing);
}
#if defined(__APPLE__)
static void workshopButtons(bool hints, int place) {
    int left=44, width=178;
    if (place!=ON_GROUND && place>=0) {
        touchChoiceButton(left,393,134,60,"To ground",TOUCH_CART,ON_GROUND,touchCartKey(place,ON_GROUND));
        left+=140;
        width=132;
    }
    touchButton(left,393,width,60,"Reset",X);
    touchButton(left+width+6,393,width,60,hints ? "Hide hint" : "Hint",Y);
    touchButton(left+2*width+12,393,596-(left+2*width+12),60,"Leave",B);
}
#endif
static void heatPage(const Game *g) {
    enum { LEFT_EDGE = 86, CELL = 36, BAR = 128 };
    static const char *const jobs[] = {"A hinge", "A ladle", "The lift's own tap"}, *const levers[] = {"Small bellows", "Big bellows", "Open the flue"};
    const HeatPanel *t = &g->heat;
    const HeatBoard *b = heatBoards + t->round;
    int tip = -1;
    if (t->help && !t->wait)
        heatHint(b, t->heat, &tip);
    label(-320, 60, 0, CREAM, "%s.   Bring the fire to %d, no more and no less.", jobs[t->round], b->want);
    // Thirteen squares, cold to white hot. The number is what counts.
    for (int i = 0; i <= HEAT_TOP; i++) {
        int x = LEFT_EDGE + CELL * i;
        rect(x, BAR, CELL - 3, 58, i <= (int)(t->glow + .5f) ? warmth(i) : COLD, 255);
        label(-(x + CELL / 2 - 1), BAR + 20, 0, i <= (int)(t->glow + .5f) && i > 5 ? INKY : CREAM, "%d", i);
    }
    int wx = LEFT_EDGE + CELL * b->want + CELL / 2 - 1, hx = LEFT_EDGE + CELL * t->heat + CELL / 2 - 1;
    inkFace((Point){wx - 11, BAR - 20}, (Point){wx + 11, BAR - 20}, (Point){wx, BAR - 3}, GOLD, 255);
    label(-wx, BAR - 42, 0, GOLD, "Want");
    inkFace((Point){hx - 11, BAR + 78}, (Point){hx + 11, BAR + 78}, (Point){hx, BAR + 61}, CREAM, 255);
    label(-hx, BAR + 80, 0, CREAM, "Now");
    for (int i = 0; i < HEAT_LEVERS; i++) {
        int x = 48 + 186 * i, d = b->lever[i];
        bool on = i == t->lever, stuck = heatPull(b, t->heat, i) == t->heat;
        rect(x, 238, 172, 84, on ? SELECTED : BOXBG, 255);
        if (on) {
            rect(x, 238, 172, 3, GOLD, 255);
            rect(x, 319, 172, 3, GOLD, 255);
        }
        label(-(x + 86), 245, 0, on ? CREAM : MUTED, "%s", levers[i]);
        label(-(x + 86), 271, 1, stuck ? MUTED : d > 0 ? GOLD : 0x9fd4ec, d > 0 ? "+%d" : "%d", d);
#if defined(__APPLE__)
        if (TOUCH_UI && !t->wait) {
            char action[64];
            snprintf(action,sizeof action,"%s, %+d",levers[i],d);
            touchCell(x,238,172,84,TOUCH_BELLOWS,i,A);
            touchName(action);
        }
#endif
        if (i == tip)
            icon(x + 142, 282, 22, I_SPARK, RUST);
    }
    if (t->wait)
        label(-320, 340, 0, TEAL, "Perfect! Ondra gets the hammer.");
    else if (tip >= 0)
        label(-320, 340, 0, GOLD, "Star   /   %s next.", levers[tip]);
    else
        label(-320, 340, 0, MUTED, "Job %d of %d.   It won't go under 0 or over %d.", t->round + 1, HEAT_BOARDS, HEAT_TOP);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (!t->wait) {
            label(-320, 365, 0, CREAM, "Tap the bellows or flue to change the heat.");
            workshopButtons(t->help,-1);
        }
        return;
    }
#endif
    label(-320, 374, 0, CREAM, "Left / Right   Choose      A   Pull");
    label(-320, 402, 0, CREAM, "X   Start again");
    help("bellows", t->help);
}
static void stone(int x, int y, int weight, bool on) {
    int r = 13 + weight;
    rect(x - r, y - r + 4, 2 * r, 2 * r - 4, on ? GOLD : INKY, 255);
    rect(x - r + 3, y - r + 7, 2 * r - 6, 2 * r - 10, STONECUT, 255);
    label(-x, y - 9, 0, INKY, "%d", weight);
}
static void cartPage(const Game *g) {
    enum { MIDDLE = 320, HIGH = 118 };
    const CartPanel *t = &g->carts;
    const CartBoard *b = cartBoards + t->round;
    int tip = -1, to = 0;
    if (t->help && !t->wait)
        cartHint(b, t->state, &tip, &to);
    label(-320, 60, 0, CREAM, "Use every stone. Make both carts weigh the same.");
    int dip = (int)(26 * t->tilt), left = HIGH - dip, right = HIGH + dip;
    // A rope over a wheel, and a cart on either end.
    rect(MIDDLE - 5, 88, 10, 34, OAK, 255);
    inkFace((Point){170, left - 13}, (Point){470, right - 13}, (Point){470, right - 8}, OAK, 255);
    inkFace((Point){170, left - 13}, (Point){470, right - 8}, (Point){170, left - 8}, OAK, 255);
    for (int s = 0; s < 2; s++) {
        int x = s ? 470 : 170, y = s ? right : left, n = 0, side = s ? RIGHT_CART : LEFT_CART;
#if defined(__APPLE__)
        if (TOUCH_UI) {
            int from=cartPlace(t->state,t->stone);
            touchBox(x-112,y+8,224,76,7,from==side ? SELECTED : BOXBG,250);
            if (!t->wait && from!=side) {
                char action[80];
                snprintf(action,sizeof action,"Put %d in %s cart, weighs %d",
                         b->weight[t->stone],s ? "right" : "left",cartWeight(b,t->state,side));
                touchCell(x-112,y+8,224,100,TOUCH_CART,side,touchCartKey(from,side));
                touchName(action);
            }
        }
#endif
        rect(x - 1, y - 10, 3, 18, CREAM, 255);
        rect(x - 112, y + 8, 224, 4, IRON, 255);
        rect(x - 112, y + 8, 4, 72, IRON, 255);
        rect(x + 108, y + 8, 4, 72, IRON, 255);
        rect(x - 112, y + 76, 224, 8, IRON, 255);
        if (b->stuck[s]) {
            stone(x - 86, y + 52, b->stuck[s], false);
            n++;
        }
        for (int i = 0; i < b->stones; i++)
            if (cartPlace(t->state, i) == side)
                stone(x - 86 + 43 * n++, y + 52, b->weight[i], i == t->stone);
        label(-x, y + 88, 0, t->wait ? TEAL : CREAM, TOUCH_UI ? "%s cart · %d" : "%s   %d",
              s ? "Right" : "Left", cartWeight(b, t->state, side));
    }
    rect(48, 250, 544, 72, BOXBG, 255);
    for (int i = 0; i < b->stones; i++) {
        int x = 320 - 52 * (b->stones - 1) + 104 * i, place = cartPlace(t->state, i);
        static const char *const where[] = {"Ground", "Left", "Right"};
        if (i == t->stone) {
            rect(x - 48, 250, 96, 72, SELECTED, 255);
            rect(x - 48, 250, 96, 3, GOLD, 255);
            rect(x - 48, 319, 96, 3, GOLD, 255);
        }
        if (place == ON_GROUND)
            stone(x, 276, b->weight[i], i == t->stone);
        else
            label(-x, 262, 1, MUTED, "%d", b->weight[i]);
        label(-x, 298, 0, place ? TEAL : MUTED, "%s", where[place]);
#if defined(__APPLE__)
        if (TOUCH_UI && !t->wait) {
            char action[64];
            snprintf(action,sizeof action,"%d, %s%s",b->weight[i],where[place],i==t->stone ? ", selected" : "");
            touchCell(x-48,250,96,72,TOUCH_WEIGHT,i,0);
            touchName(action);
        }
#endif
        if (i == tip)
            icon(x + 24, 252, 22, I_SPARK, RUST);
    }
    if (t->wait)
        label(-320, 340, 0, TEAL, "Level! Listen to that rope stop creaking.");
    else if (tip >= 0)
        label(-320, 340, 0, GOLD, "Star   /   Put the %d in the %s cart.", b->weight[tip], to == LEFT_CART ? "left" : "right");
    else
        label(-320, 340, 0, MUTED, "Rope %d of %d.   Heavier goes down.", t->round + 1, CART_BOARDS);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (!t->wait) {
            label(-320,365,0,CREAM,"Tap a stone, then a cart.");
            workshopButtons(t->help,cartPlace(t->state,t->stone));
        }
        return;
    }
#endif
    label(-320, 374, 0, CREAM, "Left / Right   Stone      A   Move it to the next place");
    label(-320, 402, 0, CREAM, "X   Start again");
    help("carts", t->help);
}
// Watched as much as played, so this one stays at the edges of the picture.
static void pullPage(const Game *g) {
    const PullPanel *t = &g->pull;
    bool out = breathingOut(t);
    panel(146, 12, 348, 62);
    label(-320, 19, 0, GOLD, "The splinter");
    for (int i = 0; i < PULLS; i++)
        icon(224 + i * 40, 43, 24, I_SPARK, i < t->notch ? TEAL : 0x4d5870);
    panel(60, 352, 520, 114);
    // Out goes right, in goes left, and the bar grows and shrinks with the breath.
    int wide = 40 + (int)(180 * t->out);
    rect(320 - 224, 394, 448, 18, BOXBG, 255);
    rect(320 - wide, 394, 2 * wide, 18, out ? 0x2f8a80 : 0x7a5a50, 255);
    for (int s = -1; s <= 1; s += 2) {
        int x = 320 + s * (wide - 8), d = (out ? 10 : -10) * s;
        inkFace((Point){x, 396}, (Point){x, 410}, (Point){x + d, 403}, CREAM, 255);
    }
    const char *line = t->done ? "Pop!" : t->early ? "Not yet. Wait till it breathes out." : t->pulled && out ? "Good. Now let it breathe in." : out ? "Breathing out   /   Pull now" : "Breathing in   /   Wait";
    label(-320, 364, 0, t->done || (out && !t->pulled) ? TEAL : t->early ? GOLD : CREAM, "%s", line);
    label(-320, 429, 0, MUTED, "A   Pull gently      B   Let go for now");
}
void emberPanel(const Game *g) {
    if (g->page == SLOW_PULL) {
        pullPage(g);
        return;
    }
    bool fire = g->page == FORGE_HEAT;
    rect(0, 0, 640, 480, INK, 113);
    panel(20, 13, 600, 454);
    label(-320, 24, 1, GOLD, "%s", fire ? "The right sort of hot" : "Two carts, one rope");
    icon(48, 28, 26, fire ? I_SPARK : I_HAMMER, GOLD);
    icon(566, 28, 26, fire ? I_HAMMER : I_SPARK, TEAL);
    if (fire)
        heatPage(g);
    else
        cartPage(g);
}
