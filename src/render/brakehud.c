#include "interface.h"

static void stave(const Game *g, int x, int y) {
    const HillCart *l = &g->cart;
    int where = l->songTime ? (180 - l->songTime) / 30 : l->active ? l->turn : -1;
    unsigned sung = g->p.chimes | l->ringing;
    for (int i = 0; i < 6; i++) {
        bool hot = i == where;
        int u = x + 27 * i + (i >= 3 ? 12 : 0);
        Color ink = hot ? GOLD : sung & (1 << i) ? TEAL : MUTED;
        rect(u, y, 22, 23, hot ? 0x805937 : 0x263650, 242);
        if (sung & (1 << i))
            icon(u + 1, y + 1, 20, I_BELL, ink);
        else
            label(-(u + 11), y, 0, ink, "%d", i + 1);
    }
}

// A small square from the hem. One stitch spans four native pixels,
// wide enough to read the crossed sails without a texture swap.
static void sampler(void) {
    const Color sea = 0x206364, oat = 0xffce72, red = 0xb54837, dark = 0x462542;
    rect(22, 20, 170, 203, INK, 183);
    rect(25, 17, 164, 200, 0xffdba6, 255);
    rect(31, 23, 152, 188, sea, 255);
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < 14; i++)
            rect(35 + i * 10, 27 + k * 176, 6, 3, oat, 255);
        for (int i = 0; i < 17; i++)
            rect(35 + k * 140, 34 + i * 10, 4, 5, oat, 255);
    }
    // Evening, round the sweep of four long lattice arms.
    for (int i = -5; i <= 5; i++) {
        int w = (int)sqrtf(30 - i * i);
        rect(141 - 3 * w, 56 + 3 * i, 6 * w + 1, 3, oat, 255);
    }
    for (int i = 0; i < 11; i++) {
        int w = 11 + i;
        rect(107 - w, 92 + i * 4, w * 2, 4, 0xffefc2, 255);
        rect(107 + w - 9, 92 + i * 4, 9, 4, 0xe6a774, 255);
    }
    for (int i = 0; i < 6; i++)
        rect(107 - i * 4, 72 + 4 * i, 4 + i * 8, 4, red, 255);
    rect(102, 117, 10, 19, dark, 255);
    for (int s = -1; s <= 1; s += 2) {
        int x = 107 + s * 43;
        rect(x, 115, 3, 24, oat, 255);
        for (int i = 0; i < 3; i++) {
            rect(x - 6, 112 + i * 7, 5, 5, oat, 255);
            rect(x + 3, 109 + i * 7, 5, 5, oat, 255);
        }
        for (int d = -1; d <= 1; d += 2)
            for (int k = 0; k < 10; k++) {
                int u = 104 + s * 4 * k, v = 85 + d * 4 * k;
                rect(u - 1, v - 1, 8, 8, dark, 255);
                rect(u, v, 6, 6, k % 2 ? CREAM : oat, 255);
                if (k >= 5)
                    rect(u + d * 5, v - s * 5, 6, 6, CREAM, 255);
            }
    }
    rect(101, 82, 12, 12, red, 255);
    rect(104, 85, 6, 6, oat, 255);
    rect(49, 139, 116, 4, oat, 255);
    for (int k = 0; k < 8; k++) {
        int y = 153 + 5 * k;
        rect(83 + 3 * k, y, 7, 5, oat, 255);
        rect(127 - 3 * k, y, 7, 4, oat, 255);
        rect(135 - 3 * k, y, 3, 3, RUST, 255);
    }
}
static void cartPage(const Game *g) {
    const Save *p = &g->p;
    bool upper = g->inspected == CART_HIGH, lower = g->inspected == CART_LOW;
    bool drive = upper || (!lower && p->carriage >= CART_BIRCHES);
    bool fare = p->carriage == CART_OPEN && (upper || lower);
    bool tune = p->chimes == CART_SONG;
    const char *text =
        upper ? "A spring pulls the cart uphill. On the way down, hold the brake on the side of "
                "each arrow. Six bends. Six chances to ring a note."
        : p->carriage < CART_BIRCHES
            ? "A little brass bell to call a cart. No answer. The slate says, 'If you see mine at "
              "the fort, bring it down. Don't oil the brakes!   - Vico'"
        : !lower ? "'Wake me at the barley. I want to see the mill go round.' A child's message "
                   "stitched on the blanket. Someone has sewn the V twice."
        : p->carriage < CART_DELIVERED ? "There's a red cart waiting at the birches. One more run "
                                         "and it'll be home under the windmill."
        : fare && tune ? "The other drivers have learned the tune. Gran's music box is yours. Look "
                         "in Shelves at the cottage to give it a home."
        : fare ? "The mill turns a little at a time. There's a plank for standing on, just high "
                 "enough for a child to see over the barley."
               : "For half a turn each sail catches the light. Then it lets go. Under the seat, a "
                 "label. 'If lost, return to Vico of Brindlewick.'";
    if (!upper && !lower && drive)
        sampler();
    panel(20, 244, 600, 222);
    label(39, 255, 1, GOLD, "%s", upper ? "Ox road" : lower ? "By the barley" : "The birches");
    stave(g, 418, 264);
    paragraph(text, 40, 302, 556, CREAM);
    if (fare && TOUCH_UI) {
        label(40,385,0,TEAL,"Free ride to %s    /    45 minutes",upper ? "Gannet" : "Last Watch");
        label(-320,425,0,TEAL,"X   Ride free");
    } else if (fare)
        label(40, 389, 0, TEAL, "X   Free ride to %s    /    45 minutes",
              upper ? "Gannet" : "Last Watch");
    else if (drive && p->carriage >= CART_DELIVERED && !tune)
        label(40, 389, 0, TEAL, "Brake before a stop to keep the note.");
    else if (drive)
        label(40, 389, 0, TEAL, "%s",
              TOUCH_UI ? (!g->opt.mode ? "Hold a brake or use Assist." : "Hold the brake on the marked side.") :
              !g->opt.mode ? "L1 / R1    Brake     or hold A for help"
                           : "L1    Left brake       R1    Right brake");
    else
        label(40, 389, 0, TEAL, "%s", cartChapter(p)->task.goal);
    label(40, 426, 0, GOLD, "A   %s",
          drive  ? (upper ? "Drive to the birches" : "Drive to Gannet")
          : fare ? "Step off"
                 : "Follow");
    if (tune)
        label(303, 426, 0, TEAL, "Y   Play tune");
    label(506, 426, 0, CREAM, "B   Back");
}

static void arrow(int x, int y, int side, Color c) {
    rect(x - 17, y - 4, 34, 9, c, 255);
    for (int i = 0; i < 16; i++)
        rect(x + side * (23 - i), y - i, 1, 1 + 2 * i, c, 255);
}

void cartHUD(const Game *g) {
    if (!g->cart.active) {
        cartPage(g);
        return;
    }
    const HillCart *l = &g->cart;
    int key = cartHandle(g);
    float delta = cartToTurn(g);
    bool cue = key && delta <= cartWindow(g);
    bool ready = l->pressure == cartHold(g);
    panel(12, 12, 616, 56);
    label(30, 28, 0, CREAM, "%s   /   %.0f m", l->second ? "Gannet Farm" : "Birches",
          ceilf(cartRemaining(g)));
    stave(g, 277, 28);
    if (TOUCH_UI) {
        touchButton(425,10,85,60,"Pause",START);
        touchButton(516,10,100,60,"Go back",B);
        touchHoldButton(20,391,170,65,"Left brake",L);
        touchHoldButton(450,391,170,65,"Right brake",R);
        if (!g->opt.mode) touchHoldButton(248,391,144,65,"Assist",A);
        if (key) {
            int x = key == L ? 20 : 450;
            Color c = ready ? TEAL : l->stalled ? RUST : GOLD;
            panel(x,313,170,74);
            arrow(x + 27,344,key == L ? -1 : 1,c);
            if (cue) {
                label(x+49,330,0,c,"%s",ready ? "Release" : l->stalled ? "Restart" : "Hold");
                rect(x+12,367,146,6,0x293b52,255);
                rect(x+12,367,146*l->pressure/cartHold(g),6,c,255);
            } else label(x+49,330,0,CREAM,"%.0f m",ceilf(delta));
        }
        if (l->flash && l->turn > 0) {
            bool sang = l->ringing & (1 << (l->turn-1));
            panel(219,78,202,41);
            label(-320,86,0,sang ? GOLD : TEAL,sang ? "Clear note!" : "Rolling again");
        }
        return;
    }
    label(489, 28, 0, TEAL, "B   Go back");
    if (cue) {
        int side = key == L ? -1 : 1;
        int x = side < 0 ? 22 : 390;
        Color c = ready ? TEAL : l->stalled ? RUST : GOLD;
        panel(x, 347, 228, 108);
        arrow(x + 42, 381, side, c);
        label(x + 74, 361, 1, c, "%s  %s", ready ? "Set" : "Hold", side < 0 ? "L1" : "R1");
        rect(x + 16, 408, 196, 6, 0x293b52, 255);
        rect(x + 16, 408, 196 * l->pressure / cartHold(g), 6, c, 255);
        if (ready)
            label(-(x + 114), 421, 0, CREAM, "Release brake");
        else if (l->stalled)
            label(-(x + 114), 421, 0, CREAM, "Hold to restart");
        else
            label(-(x + 114), 421, 0, CREAM, "%s   /   %.0f m", side < 0 ? "Left" : "Right",
                  ceilf(delta));
    } else if (l->flash) {
        panel(219, 78, 202, 41);
        bool sang = l->ringing & (1 << (l->turn - 1));
        label(-320, 86, 0, sang ? GOLD : TEAL, sang ? "Clear note!" : "Rolling again");
    } else if (key) {
        panel(165, 408, 310, 54);
        label(-320, 421, 0, MUTED, "Next    %s   /   %.0f m", key == L ? "L1   left" : "R1   right",
              ceilf(delta));
    }
}
