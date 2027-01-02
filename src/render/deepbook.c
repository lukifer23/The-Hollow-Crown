#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

// Three pages for Hushwater. Sizes, joining lines and words carry every answer.
enum { QUILTBG = 0x232b52, WOODY = 0x6b4a52, TIN = 0x9aa0b8, COPPERY = 0xc07a4a, NIGHTINK = 0x262a4a, DOZING = 0x3c4674, AWAKE = 0x9ff4ea };
static void help(const char *thing, bool on) {
    label(-320, 430, 0, TEAL, "Y   %s      B   Leave the %s", on ? "Hide hint" : "Hint", thing);
}
static void pan(int x, int y, int size, bool up) {
    int half = 22 + 11 * size;
    rect(x - half, y, 2 * half, 24, up ? GOLD : NIGHTINK, 255);
    rect(x - half + 3, y + 3, 2 * half - 6, 18, size % 2 ? COPPERY : TIN, 255);
    rect(x - half - 2, y, 2 * half + 4, 5, CREAM, 255);
    rect(x + half, y + 7, 22, 8, 0x6f64ae, 255); // A sock on its handle
    label(-x, y + 4, 0, NIGHTINK, "%d", size + 1);
}
static void panPage(const Game *g) {
    static const char *const nights[] = {"The breakfast pans", "The dinner pans", "Tuck's birthday pans"};
    const PanPanel *t = &g->pans;
    const PanBoard *b = panBoards + t->round;
    int from = -1, to = -1, floor = 300;
    if (t->help && !t->wait)
        panHint(b, t->state, &from, &to);
    label(-320, 60, 0, CREAM, "%s.   All on the shelf hook, please.", nights[t->round]);
    for (int k = 0; k < PAN_HOOKS; k++) {
        static const char *const where[] = {"Hob", "Drainer", "Shelf"};
        int x = 122 + 198 * k, n = 0;
        bool on = k == t->hook;
        rect(x - 94, 92, 188, 238, on ? SELECTED : QUILTBG, 255);
        if (on) {
            rect(x - 94, 92, 188, 3, GOLD, 255);
            rect(x - 94, 327, 188, 3, GOLD, 255);
        }
        label(-x, 98, 0, k == SHELF_HOOK ? GOLD : on ? CREAM : MUTED, "%s", where[k]);
        rect(x - 84, floor + 1, 168, 8, WOODY, 255);
        for (int i = b->pans - 1; i >= 0; i--) // Biggest at the bottom
            if (panAt(t->state, i) == k && i != t->holding - 1)
                pan(x, floor - 26 * ++n + 1, i, false);
        if (t->holding && on)
            pan(x, 132, t->holding - 1, true);
        if ((k == from && !t->holding) || (k == to && t->holding && t->from == from))
            icon(x + 62, 98, 22, I_SPARK, RUST);
    }
    if (t->wait)
        label(-320, 340, 0, TEAL, "Not a sound. You could hear a sock drop.");
    else if (t->clang)
        label(-320, 340, 0, GOLD, "Caught it! That would have gone CLANG.");
    else if (from >= 0 && t->holding && t->from != from)
        label(-320, 340, 0, GOLD, "Star   /   Put that one back first.");
    else if (from >= 0)
        label(-320, 340, 0, GOLD, "Star   /   %s to %s.", from == 0 ? "Hob" : from == 1 ? "Drainer" : "Shelf",
              to == 0 ? "hob" : to == 1 ? "drainer" : "shelf");
    else
        label(-320, 340, 0, MUTED, "Lot %d of %d.   Small sits in big. Only the top one lifts.", t->round + 1, PAN_BOARDS);
    label(-320, 374, 0, CREAM, "Left / Right   Hook      A   %s", t->holding ? "Put it down" : "Pick up the top pan");
    label(-320, 402, 0, CREAM, "X   Start again");
    help("pans", t->help);
}
static void thread(Point a, Point b, Color c) {
    float x = b.x - a.x, y = b.z - a.z, d = fmaxf(1, sqrtf(x * x + y * y)), u = -y / d * 2, v = x / d * 2;
    inkFace((Point){a.x + u, a.z + v}, (Point){b.x + u, b.z + v}, (Point){b.x - u, b.z - v}, c, 255);
    inkFace((Point){a.x + u, a.z + v}, (Point){b.x - u, b.z - v}, (Point){a.x - u, a.z - v}, c, 255);
}
static void diamond(int x, int y, int r, Color c) {
    inkFace((Point){x - r, y}, (Point){x, y - r}, (Point){x + r, y}, c, 255);
    inkFace((Point){x - r, y}, (Point){x + r, y}, (Point){x, y + r}, c, 255);
}
static void lakePage(const Game *g) {
    enum { MIDDLE = 208 };
    const LakePanel *t = &g->lake;
    const LakeBoard *b = lakeBoards + t->round;
    int tip = -1;
    if (t->help && !t->wait)
        lakeHint(b, t->state, &tip);
    label(-320, 60, 0, CREAM, "Wake them all. A nudge changes a crystal and its friends.");
    rect(48, 92, 544, 238, 0x141b38, 255);
    for (int i = 0; i < b->crystals; i++)
        for (int j = i + 1; j < b->crystals; j++)
            if (b->joined[i] >> j & 1) {
                bool near = i == t->at || j == t->at;
                thread((Point){320 + 10 * b->x[i], MIDDLE + 10 * b->y[i]}, (Point){320 + 10 * b->x[j], MIDDLE + 10 * b->y[j]}, near ? GOLD : 0x4a5690);
            }
    for (int i = 0; i < b->crystals; i++) {
        int x = 320 + 10 * b->x[i], y = MIDDLE + 10 * b->y[i];
        bool lit = t->state >> i & 1;
        diamond(x, y, 33, i == t->at ? GOLD : NIGHTINK);
        diamond(x, y, 29, lit ? AWAKE : DOZING);
        if (lit) // Open eyes, or shut ones. Never only a color.
            for (int s = -1; s <= 1; s += 2)
                rect(x + 8 * s - 2, y - 5, 5, 9, NIGHTINK, 255);
        else
            for (int s = -1; s <= 1; s += 2)
                rect(x + 8 * s - 4, y, 9, 2, CREAM, 255);
        if (i == tip)
            icon(x + 20, y - 34, 22, I_SPARK, RUST);
    }
    int up = 0;
    for (int i = 0; i < b->crystals; i++)
        up += t->state >> i & 1;
    if (t->wait)
        label(-320, 340, 0, TEAL, "All awake! Look at the water.");
    else if (tip >= 0)
        label(-320, 340, 0, GOLD, "Star   /   Nudge that one next.");
    else
        label(-320, 340, 0, MUTED, "Patch %d of %d.   Awake   %d of %d", t->round + 1, LAKE_BOARDS, up, b->crystals);
    label(-320, 374, 0, CREAM, "Left / Right   Choose      A   Nudge it");
    label(-320, 402, 0, CREAM, "X   Start again");
    help("lake", t->help);
}
// Watched as much as played, so this one stays at the edges of the picture.
static void songPage(const Game *g) {
    const SongPanel *t = &g->song;
    bool out = sleeperOut(t);
    int need = humNeeded(t);
    const char *line = t->done                    ? "It's turning over. Hold very still."
                       : t->missed && !out        ? t->tries >= 2 ? "Eider's carrying it with you. Same line again." : "Nearly! We'll sing that line again."
                       : out && t->hum >= need    ? "Lovely. Now let it breathe in."
                       : out                      ? TOUCH_UI ? "Breathing out   /   Hold Hum" : "Breathing out   /   Hold A and hum"
                                                  : "Breathing in   /   Shh";
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfLowSong(t, out, need, line);
        return;
    }
#endif
    panel(146, 12, 348, 62);
    label(-320, 19, 0, GOLD, "The low song");
    for (int i = 0; i < LOW_LINES; i++)
        icon(224 + i * 40, 43, 24, I_BELL, i < t->line ? TEAL : 0x4d5870);
    panel(60, 352, 520, 114);
    rect(96, 394, 448, 18, QUILTBG, 255);
    int full = 448 * (t->hum < need ? t->hum : need) / need;
    if (out && !t->done) // How much of this line is sung, and how much breath is left
        rect(96, 394, full, 18, 0x2f8a80, 255);
    rect(96, 414, (int)(448 * t->out), 4, out ? GOLD : MUTED, 255);
    label(-320, 364, 0, t->done || out ? TEAL : t->missed ? GOLD : CREAM, "%s", line);
    label(-320, 429, 0, MUTED, "Hold A   Hum      B   Stop for now");
}
void deepPanel(const Game *g) {
    if (g->page == LOW_SONG) {
        songPage(g);
        return;
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfHushwater(g);
        return;
    }
#endif
    bool pans = g->page == PAN_STACK;
    rect(0, 0, 640, 480, INK, 113);
    panel(20, 13, 600, 454);
    label(-320, 24, 1, GOLD, "%s", pans ? "Quiet pans" : "The dark lake");
    icon(48, 28, 26, pans ? I_TEA : I_LAMP, GOLD);
    icon(566, 28, 26, pans ? I_BELL : I_SPARK, TEAL);
    if (pans)
        panPage(g);
    else
        lakePage(g);
}
