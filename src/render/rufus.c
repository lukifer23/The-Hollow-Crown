#include "interface.h"
#include "roadtime.h"
#include "stencils.h"

enum {
    SKY_INK = 0x192541, DARK_TIN = 0x22233b, COPPER_RIM = 0xbc5537, GLINT = 0xffe894,
    NIGHT_COAT = 0x324c79, NIGHT_HILL = 0x273b61
};

static void triangle(int x, int y, int w, int h, Color color) {
    inkFace((Point){x - w, y + h}, (Point){x, y}, (Point){x + w, y + h}, color, 255);
}

void tinPrint(int x, int y, int tin, int step, Color light) {
    for (int r = 0; r < 11; ++r)
        for (int c = 0; c < 11; ++c)
            if (punches[tin][r][c] == '#')
                rect(x + (c - 5) * step - step / 2, y + (r - 5) * step - step / 2, step, step, light, 255);
}
static void glass(int x, int y, int tin, bool east, bool lit) {
    Color lacquer = east ? 0x318897 : COPPER_RIM;
    for (int j = 5; j > 0 && lit; j--)
        rect(x - 55 - 6 * j, y - 48 - 6 * j, 110 + 12 * j, 96 + 12 * j, GOLD, 11);
    rect(x - 4, y - 79, 8, 21, GOLD, 255);
    triangle(x, y - 76, 69, 27, lacquer);
    triangle(x, y - 69, 34, 19, GOLD);
    rect(x - 58, y - 51, 116, 106, GOLD, 255);
    rect(x - 52, y - 48, 104, 98, DARK_TIN, 255);
    if (tin)
        tinPrint(x, y, tin, 7, lit ? CREAM : GOLD);
    else
        icon(x - 21, y - 21, 42, I_LAMP, MUTED);
    for (int i = -1; i <= 1; i += 2) {
        rect(x - 63, y + i * 56 - 5, 126, 10, lacquer, 255);
        rect(x - 63, y + i * 56 - 5, 126, 2, GLINT, 255);
        for (int j = -1; j <= 1; j += 2)
            rect(x + j * 45 - 2, y + i * 42 - 2, 4, 4, GOLD, 255);
    }
}

static void lightKeys(const char *keys) {
    rect(29, 410, 582, 2, 0x455073, 255);
    label(-320, 424, 0, GOLD, "%s", keys);
}
static void offer(const Game *g) {
    const Save *p = &g->p;
    bool east = p->area == BELLWATER;
    label(-320, 24, 1, GOLD, "A Light for Rufus");
    glass(112, 168, TIN_CRESCENT, east, true);
    label(204, 84, 0, TEAL, "A note from the night driver");
    paragraph(lightVoice(p, east), 204, 117, 383, CREAM);
    label(-320, 253, 0, CREAM, "Give each inn its own sign. Then try a free ride.");
    for (int i = 0; i < 2; i++) {
        int y = TOUCH_UI ? 284+66*i : 293 + i * 54;
        bool pick = g->haul.row == i;
        if (TOUCH_UI) {
            const char *name=i ? "Leave it for another day" : "Help Dinah make the signs";
            touchBox(63,y,514,62,11,pick ? GOLD : TEAL,255);
            touchBox(65,y+2,510,58,9,pick ? SELECTED : SKY_INK,255);
            label(-320,y+19,0,pick ? GOLD : CREAM,"%s",name);
            touchCell(63,y,514,62,TOUCH_ROAD,i,0);
            touchName(name);
            touchStatus("",pick);
            continue;
        }
        rect(63, y, 514, 45, pick ? GOLD : SKY_INK, 255);
        rect(67, y + 3, 506, 39, pick ? SELECTED : SKY_INK, 255);
        label(94, y + 8, 0, pick ? GOLD : CREAM, "%s%s", pick ? ">  " : "   ",
              i ? "Leave it for another day" : "Help Dinah make the signs");
    }
    lightKeys(TOUCH_UI ? "A   Answer     B   Leave" : "Up / Down   Choose     A   Answer     B   Leave");
}

static void changeSign(void) {
    touchButton(69,156,132,64,"Previous",LEFT);
    touchButton(439,156,132,64,"Next",RIGHT);
}

static void cutTin(const Game *g, int east) {
    const Save *p = &g->p;
    int tin = g->haul.row, other = windowSign(p->roadLamps, !east);
    bool through = passengerRoute(p->lateCart, 0) == VIA_SHELTER;
    label(-320, 24, 1, GOLD, "%s", east ? "Hettie's lamp" : "Marn's lamp");
    label(-320, 75, 0, TEAL, "%s", through ? "Dinah has saved the brass pins from the shutters."
                                            : "Dinah has beaten a bent shield flat for the tin.");
    glass(320, 192, tin, east, true);
    if (TOUCH_UI) changeSign();
    else {
        label(162, 165, 1, GOLD, "<");
        label(452, 165, 1, GOLD, ">");
    }
    label(-320, 265, 0, GOLD, "%s", cutoutName(tin));
    paragraph(cutoutMaker(tin), 58, 299, 529, CREAM);
    if (other)
        label(-320, 369, 0, TEAL, "%s already has a sign   /   %s", east ? "Marn" : "Hettie", cutoutName(other));
    else
        label(-320, 369, 0, TEAL, "You can swap the tin later for free.");
    lightKeys(TOUCH_UI ? "A   Hang sign     B   Back" : "Left / Right   Pick     A   Hang sign     B   Back");
}

static void lampBench(const Game *g, int east) {
    const Save *p = &g->p;
    unsigned k = p->roadLamps;
    bool ready = bothSigns(k);
    label(-320, 22, 1, GOLD, "%s", ready ? "The night cart" : "One lamp to go");
    for (int i = 0; i < 2; i++) {
        int x = 171 + 298 * i, tin = windowSign(k, i);
        bool here = i == east;
        glass(x, 154, tin, i, here || ready);
        label(-x, 221, 0, here ? GOLD : MUTED, "%s%s", here ? "Here   " : "", i ? "Bellwater" : "Brindlewick");
        label(-x, 248, 0, tin ? CREAM : TEAL, "%s", tin ? cutoutName(tin) : "Needs a sign");
    }
    paragraph(lightVoice(p, east), 48, 290, 548, CREAM);
    if (TOUCH_UI) touchStartPrompt(371);
    if (ready)
        label(-320, 371, 0, TEAL, "A   Try the cart      Y   Change this sign");
    else
        label(-320, 371, 0, TEAL, "Y   Change this sign");
    lightKeys(k & NIGHT_RUN ? "B   Leave" : "X   Follow this story       B   Leave");
}

static void callCart(const Game *g, int east) {
    const Haul *w = &g->haul;
    const Save *p = &g->p;
    bool night = roadNight(localMinute(p));
    int goal = windowSign(p->roadLamps, !east);
    label(-320, 22, 1, GOLD, "To %s", east ? "Brindlewick" : "Bellwater");
    label(-320, 72, 0, CREAM, "Show Rufus the sign at %s inn.", east ? "Marn's" : "Hettie's");
    glass(320, 188, w->row, !east, true);
    if (TOUCH_UI) changeSign();
    else {
        label(162, 173, 1, GOLD, "<");
        label(452, 173, 1, GOLD, ">");
    }
    label(-320, 262, 0, GOLD, "%s", cutoutName(w->row));
    if (w->turn[0])
        label(-320, 299, 0, TEAL, "Look for this picture   /   %s", cutoutName(goal));
    else if (TOUCH_UI)
        label(-320,299,0,w->score ? GOLD : TEAL,"%s",
              w->score ? "That won't take us there. Tap Hint for a clue." : "Choose the sign above or tap Hint.");
    else
        label(-320, 299, 0, w->score ? GOLD : TEAL, "%s", w->score ? "That won't take us there. Try Y for a clue."
                                                                   : "Left / Right   Choose     Y   Remind me");
    label(-320, 355, 0, CREAM, "Free ride   /   Half an hour on the road");
    if (TOUCH_UI) {
        label(-320,424,0,GOLD,"Y   %s     A   %s     B   Back",w->turn[0] ? "Hide hint" : "Hint",
              night ? "Ring and ride" : "Wait until dusk and ride");
        return;
    }
    lightKeys(night ? "A   Ring and ride       B   Back" : "A   Wait until dusk and ride     B   Back");
}

// A paper theatre above the road. Reuse the sign the player actually
// picked. The tiny brass crank turns once per wheel circumference.
static void roundel(float x, float y, float rx, float ry, Color ink) {
    Point a = {x + rx, y};
    for (int i = 1; i <= 20; ++i) {
        float angle = PI * i / 10;
        Point b = {x + rx * cosf(angle), y + ry * sinf(angle)};
        inkFace((Point){x, y}, a, b, ink, 255);
        a = b;
    }
}
static void strip(float x, float y, float u, float v, float w, Color c) {
    float d = fmaxf(dist(u - x, v - y), 1);
    float a = (v - y) * w / d, b = (x - u) * w / d;
    Point p = {x - a, y - b}, q = {u + a, v + b};
    inkFace(p, q, (Point){x + a, y + b}, c, 255);
    inkFace(p, q, (Point){u - a, v - b}, c, 255);
}
static void pony(int x, float phase) {
    const Color sable = 0x512d36, flank = 0xbc6345, nose = 0xe6955f, stocking = 0xfce1b7;
    int y = 286 + (int)(2 * cosf(phase * 2));
    // Diagonal pairs. A fore knee folds up. A hock bends back.
    for (int side = -1; side <= 1; side += 2)
        for (int end = -1; end <= 1; end += 2) {
            float a = phase + (side * end < 0 ? PI : 0);
            float lift = fmaxf(0, -cosf(a));
            int at = x + 23 * end + side * 3;
            // The planted hoof stays over one moving pebble. The return
            // stroke lifts it clear and folds the leg toward the knee.
            float swing = asinf(sinf(a)) * (2 / PI);
            int toe = at - (int)(17 * swing);
            int knee = (toe + at) / 2 + (int)((4 + 7 * lift) * end);
            int ground = 343 - (int)(14 * lift);
            Color coat = side > 0 ? flank : sable;
            strip(at, y + 6, knee, y + 33, 5, coat);
            roundel(knee, y + 33, 5, 5, coat);
            strip(knee, y + 33, toe, ground, 3, side > 0 ? stocking : sable);
            rect(toe - 4, ground - 4, 11, 6, INK, 255);
        }
    strip(x - 29, y - 6, x - 47, y + 3, 5, sable);
    strip(x - 44, y, x - 64, y + 12 + 7 * sinf(phase), 7, sable);
    roundel(x, y, 42, 22, flank);
    roundel(x + 15, y + 5, 17, 14, nose);
    strip(x + 20, y - 3, x + 39, y - 34, 16, flank);
    strip(x + 14, y - 15, x + 32, y - 46, 6, sable);
    triangle(x + 36, y - 66, 7, 25, flank);
    triangle(x + 49, y - 64, 5, 22, nose);
    roundel(x + 44, y - 37, 15, 17, flank);
    strip(x + 45, y - 38, x + 64, y - 23, 11, flank);
    roundel(x + 65, y - 21, 11, 10, stocking);
    roundel(x + 69, y - 24, 2, 2, sable);
    roundel(x + 49, y - 40, 3, 3, INK);
    strip(x + 53, y - 24, x + 64, y - 35, 2, SKY_INK);
    strip(x + 16, y - 24, x + 35, y + 12, 4, SKY_INK);
    roundel(x + 25, y - 5, 5, 5, GOLD);
    strip(x + 17, y - 4, x - 104, y - 4, 4, 0xa96134);
    strip(x + 56, y - 19, x - 100, y - 26, 1.5f, GOLD);
}

static void nightRide(const Game *g, int east) {
    int t = g->haul.age, tin = windowSign(g->p.roadLamps, east);
    label(-320, 31, 1, GOLD, "%s", east ? "East to Bellwater" : "West to Brindlewick");
    rect(28, 89, 584, 269, SKY_INK, 255);
    for (int j = 0; j < 38; j++)
        rect(39 + j * 193 % 550, 99 + j * 131 % 99, 2, 2, CREAM, 187);
    roundel(510, 141, 34, 34, GLINT);
    roundel(498, 129, 31, 31, SKY_INK);
    for (int i = 0; i < 8; i++) {
        int x = 69 + (i * 69 + 552 - t / 3) % 552;
        if (x < 568) {
            triangle(x, 196 + i * 97 % 49, 40, 93, NIGHT_COAT);
            rect(x - 38, 258, 77, 78, NIGHT_COAT, 255);
        }
    }
    rect(28, 260, 584, 80, NIGHT_HILL, 255);
    for (int i = 0; i < 8; i++) {
        int x = 57 + (i * 77 + 1232 - t * 2) % 616;
        if (x < 581) {
            int y = 228 + (i % 3) * 12;
            triangle(x, y - 45, 24, 111, INK);
            triangle(x, y, 29, 72, INK);
            rect(x - 3, y + 60, 6, 42, INK, 255);
        }
    }
    rect(28, 332, 584, 26, NIGHT_COAT, 255);
    for (int i = 0; i < 13; i++) {
        int x = 32 + (i * 43 + 1118 - 2 * t) % 559;
        rect(x, 335 + 6 * (i % 4), 13, 2, MUTED, 125);
    }
    int x = 144 + t / 2, y = 279 + (int)(2 * sinf(t * .39f));
    float turn = 2.5f * t / 31;
    roundel(x + 173, 344, 70, 5, NIGHT_HILL);
    pony(x + 175, 2.5f * t * PI / 34);
    // Two bundled travellers. Rufus wears the blue sash.
    for (int i = 0; i < 2; i++) {
        int u = x + i * 47 - 6;
        roundel(u, y - 24, 22, 27, i ? 0x248ea4 : COPPER_RIM);
        roundel(u, y - 55, 16, 17, i ? 0xcf875e : 0xe5a078);
        roundel(u + 10, y - 57, 2, 2, INK);
        roundel(u - 3, y - 68, 19, 11, i ? NIGHT_COAT : 0x9d3544);
        rect(u - 23, y - 69, 47, 6, i ? GOLD : GLINT, 255);
        strip(u - 12, y - 45, u + 11, y - 11, 4, i ? 0x1e4669 : GOLD);
    }
    strip(x + 45, y - 31, x + 86, y - 18, 7, 0x197690);
    roundel(x + 83, y - 19, 6, 6, 0xe8a879);
    rect(x - 70, y - 3, 149, 35, COPPER_RIM, 255);
    rect(x - 75, y - 3, 158, 6, GOLD, 255);
    rect(x - 65, y + 26, 144, 5, 0x683849, 255);
    roundel(x, 314, 32, 32, INK);
    roundel(x, 314, 28, 28, GOLD);
    roundel(x, 314, 24, 24, NIGHT_HILL);
    for (int i = 0; i < 8; ++i) {
        float a = turn + i * PI / 4;
        strip(x, 314, x + 26 * cosf(a), 314 + 26 * sinf(a), 2, GOLD);
    }
    roundel(x, 314, 8, 8, COPPER_RIM);
    rect(x - 74, y - 63, 4, 67, GOLD, 255);
    rect(x - 91, y - 59, 38, 38, INK, 255);
    triangle(x - 72, y - 73, 22, 15, COPPER_RIM);
    tinPrint(x - 72, y - 40, tin, 3, GLINT);
    label(-320, 371, 0, CREAM, "Look for the %s.", cutoutName(tin));
    lightKeys("A or B   Skip the ride");
}

static void homeLamp(const Game *g, int east) {
    const Haul *w = &g->haul;
    label(-320, 27, 1, GOLD, "%s", east ? "Hettie's inn" : "The Copper Kettle");
    glass(320, 159, windowSign(g->p.roadLamps, east), east, true);
    const char *line = w->score ?
        (east ? "Rufus calls out before the pony even turns the corner. Hettie opens her door. 'You knew it was me!'"
              : "'That's Marn's!' Rufus lets go of your sleeve. You hadn't noticed him holding it. Three bowls wait by the fire.")
        : (east ? "A girl in a wet apron helps you down. Hettie has left the porch light on for the late shift."
                : "Rufus catches the last step before it can creak. 'Quiet now. The dog's asleep by the fire.'");
    if (east && dinahVisiting(&g->p))
        line = "A tap on the glass. Dinah is waving from inside the inn. Hettie has saved her a seat. Go in and see.";
    else if (east && !(g->p.inn & INN_OPENED))
        line = w->score ? "Hettie waves from the step. 'You found me! The inn is shut, mind. I'm just keeping the lamp lit.'"
                        : "No guests yet. Rufus walks you to the step. 'Hettie used to fill this house. I'd love to see that again.'";
    paragraph(line, 46, 248, 548, CREAM);
    if (w->xp)
        label(-320, 337, 0, GOLD, "First journey   /   +%d XP", w->xp);
    label(-320, 373, 0, TEAL, "Free rides after dark at both lamps.");
    lightKeys("A   Step down");
}

void rufusPanel(const Game *g) {
    int east = g->p.area == BELLWATER;
    if (g->haul.mode == LIGHT_CART || g->haul.mode == LIGHT_WELCOME)
        rect(0, 0, 640, 480, SKY_INK, 255);
    panel(12, 9, 616, 462);
    switch (g->haul.mode) {
    case LIGHT_OFFER: offer(g); break;
    case LIGHT_CUT: cutTin(g, east); break;
    case LIGHT_BENCH: lampBench(g, east); break;
    case LIGHT_CALL: callCart(g, east); break;
    case LIGHT_CART: nightRide(g, east); break;
    case LIGHT_WELCOME: homeLamp(g, east); break;
    }
}
