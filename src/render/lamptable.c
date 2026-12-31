#include "interface.h"

// The wardens' map. Gold posts have light, dark posts don't, and a paw marks
// a den. Shape as well as color separates all four, for tired or color-blind eyes.
enum { ACROSS = 100, DOWN_STEP = 54, PARCHMENT = 0xe6cc98, ROADWAY = 0x9a6a48, SHADOW = 0x2b2740 };
static void disc(int x, int y, int r, Color c) {
    Point a = {x + r, y};
    for (int i = 1; i <= 14; i++) {
        Point b = {x + r * cosf(PI * i / 7), y + r * sinf(PI * i / 7)};
        inkFace(a, b, (Point){x, y}, c, 255);
        a = b;
    }
}
static void lane(Point a, Point b, float w, Color c) {
    float d = dist(b.x - a.x, b.z - a.z), u = (b.z - a.z) / d * w, v = (a.x - b.x) / d * w;
    Point p = {a.x + u, a.z + v}, q = {a.x - u, a.z - v}, r = {b.x - u, b.z - v},
          s = {b.x + u, b.z + v};
    inkFace(p, q, r, c, 255);
    inkFace(r, s, p, c, 255);
}
static void board(const Game *g) {
    const RoadTable *t = &g->road;
    const NightRoad *r = nightRoads + t->road;
    int lit = litPosts(r, t->lamps), low = 9, high = 0, used = 0;
    for (int i = 0; i < r->posts; i++) {
        low = low < r->at[i][1] ? low : r->at[i][1];
        high = high > r->at[i][1] ? high : r->at[i][1];
        used += !!(t->lamps & (1 << i));
    }
    int top = 210 - (low + high) * DOWN_STEP / 2, left = 320 - 2 * ACROSS;
#define AT(i) ((Point){left + r->at[i][0] * ACROSS, top + r->at[i][1] * DOWN_STEP})
    label(-320, 62, 0, CREAM, "Light every post. Leave each den dark.");
    rect(68, 92, 504, 238, 0x7c5140, 255);
    rect(72, 96, 496, 230, PARCHMENT, 255);
    for (int i = 0; i < r->paths; i++) {
        int a = r->path[i][0], b = r->path[i][1];
        bool glow = (t->lamps & (1 << a)) || (t->lamps & (1 << b));
        lane(AT(a), AT(b), 7, ROADWAY);
        lane(AT(a), AT(b), 4, glow ? GOLD : 0xc4a273);
    }
    bool lift = false;
    int tip = t->help ? roadTip(r, t->lamps, &lift) : -1;
    for (int i = 0; i < r->posts; i++) {
        Point p = AT(i);
        int x = p.x, y = p.z;
        bool den = r->dens & (1 << i), lamp = t->lamps & (1 << i), bright = lit & (1 << i);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            char caption[80];
            snprintf(caption, sizeof caption, "%s %d, %s%s", den ? "Den" : "Post", i+1,
                     lamp ? "remove lamp" : "place lamp", bright ? ", lit" : ", dark");
            touchCell(x-26, y-26, 52, 52, TOUCH_LAMP, i, A);
            touchName(caption);
        }
#endif
        disc(x, y, 24, i == t->post ? 0xffffff : i == tip ? RUST : 0x6b4338);
        disc(x, y, 20, bright ? 0xffd66e : SHADOW);
        if (den)
            icon(x - 13, y - 13, 26, I_PAW, bright ? RUST : TEAL);
        else if (lamp) {
            disc(x, y, 16, INK);
            icon(x - 13, y - 13, 26, I_LAMP, GOLD);
        } else if (bright)
            disc(x, y, 6, 0xfff6d0);
        else
            disc(x, y, 5, 0x5b5a7c);
        if (i == tip)
            icon(x + 11, y - 32, 24, I_SPARK, RUST);
        if (i == t->post)
            for (int k = 0; k < 4; k++) {
                rect(x + (k & 1 ? 16 : -30), y + (k & 2 ? 26 : -30), 14, 4, INK, 255);
                rect(x + (k & 1 ? 26 : -30), y + (k & 2 ? 16 : -30), 4, 14, INK, 255);
            }
    }
#undef AT
    if (t->wait && t->issue == OUT_OF_LAMPS)
        label(-320, 341, 0, RUST, "No lamps left. A on a lamp takes it back.");
    else if (t->wait && t->issue == LIGHT_IN_DEN)
        label(-320, 341, 0, RUST, "Somebody growled. There's a light in a den.");
    else if (t->wait && t->issue == DARK_POST)
        label(-320, 341, 0, RUST, "There's still a dark post on this road.");
    else if (tip >= 0)
        label(-320, 341, 0, GOLD, lift ? "Star   /   Take this lamp back" : "Star   /   A lamp goes here");
    else if (roadReady(r, t->lamps))
        label(-320, 341, 0, TEAL, "All bright!   X   Light the road");
    else
        label(-320, 341, 0, MUTED, "A lamp lights its post and each post next door.");
    for (int i = 0; i < r->lamps; i++)
        icon(320 - 15 * r->lamps + 30 * i, 366, 26, I_LAMP, i < r->lamps - used ? GOLD : 0x4c4660);
    label(-320, 402, 0, CREAM, "D-pad   Move      A   Lamp      X   Test");
    label(-320, 430, 0, TEAL, "Y   %s      B   Leave the table", t->help ? "Hide hint" : "Hint");
}
static void chooseBlink(const Game *g) {
    int row = !g->road.goodnight;
    icon(292, 88, 56, I_LAMP, GOLD);
    label(-320, 166, 0, CREAM, "The handle turns. The whole window fills with gold.");
    label(-320, 200, 0, GOLD, "What will you say to the road?");
    rect(103, 256 + 56 * row, 434, 44, SELECTED, 255);
    rect(103, 256 + 56 * row, 6, 44, GOLD, 255);
    for (int i=0; i<2; ++i) {
        const char *reply = i ? "All clear! The road is safe." : "Goodnight, whoever's out there.";
        label(-320, 266 + i*56, 0, row == i ? GOLD : CREAM, "%s", reply);
        touchCell(103, 250 + i*56, 434, 56, TOUCH_BLINK, i, 0);
        touchName(reply);
    }
    label(-320, 424, 0, TEAL, "Up / Down   Choose      A   Blink      B   Back");
}
void roadPanel(const Game *g) {
    bool lamp = g->road.mode == CHOOSE_BLINK;
    rect(0, 0, 640, 480, INK, 113);
    panel(20, 13, 600, 454);
    label(-320, 24, 1, GOLD, "%s", lamp ? "The great lamp" : nightRoads[g->road.road].name);
    icon(48, 28, 26, I_LAMP, GOLD);
    icon(566, 28, 26, I_PAW, TEAL);
    if (lamp)
        chooseBlink(g);
    else
        board(g);
}
