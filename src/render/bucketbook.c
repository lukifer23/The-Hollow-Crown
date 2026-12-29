#include "interface.h"

// Three stripes from the pitch. Most of the screen still belongs to the
// place where the player stopped. Only work at the bench fills the page.
static void heading(const char *title) {
    panel(14, 10, 612, 53);
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 3; i++)
            rect(34 + j * 533 + i * 13, 16, 10, 38, i == 1 ? TEAL : GOLD, 236);
    label(-320, 19, 1, CREAM, "%s", title);
}
static void keys(const char *s) {
    panel(14, 427, 612, 43);
    label(-320, 435, 0, TEAL, "%s", s);
}
static void words(const char *title, const char *line, const char *press) {
    heading(title);
    panel(14, 284, 612, 137);
    paragraph(line, 37, 297, 566, CREAM);
    keys(press);
}
// The traveler can stand directly between the camera and the speaker.
// Use the same portrait as Ivi's book, fetched only when she is here.
static void maker(const Game *g, int x, int y) {
    int page = g->lastHello - 1;
    if (page < 0 || page >= FOLK_PAGES || everybody[page].site != JEMIMA_CART)
        return;
    rect(x - 2, y - 2, LEAF_WIDTH + 4, LEAF_HEIGHT + 4, GOLD, 255);
    fieldPlate(LEAF_FOLK + page, x, y, PICTURE);
}

static void slot(int y, const char *name, bool selected) {
    if (selected) {
        rect(293, y, 319, 38, SELECTED, 255);
        rect(293, y, 6, 38, GOLD, 255);
        label(306, y + 6, 0, GOLD, ">");
    }
    label(331, y + 6, 0, selected ? GOLD : CREAM, "%s", name);
}

// A black iron rim, the pale hub and five moving spokes. The bent
// red spoke has a double tip, readable without relying on its color.
static void wheelMark(int x, int y, int r, float phase, int spokes, bool open) {
    for (int j = 0; j < 28; ++j) {
        float a = 2 * PI * j / 28;
        rect(x + (int)(sinf(a) * r) - 5, y - (int)(cosf(a) * r) - 5, 10, 10,
             j < 11 ? 0xffda86 : 0xb4783e, 255);
    }
    for (int i = 0; i < spokes; i++) {
        float a = phase + 2 * PI * i / 5;
        for (int j = 1; j <= 5; j++) {
            int u = x + (int)(sinf(a) * r * j / 5);
            int v = y - (int)(cosf(a) * r * j / 5);
            int n = i ? 2 : j >= 4 ? 6 : 3;
            rect(u - n, v - n, 2 * n + 1, 2 * n + 1, i ? 0xe8b571 : RUST, 255);
        }
    }
    rect(x - 8, y - 8, 17, 17, INK, 255);
    rect(x - 6, y - 6, 13, 13, open ? TEAL : GOLD, 255);
    if (open) {
        rect(x - 3, y - 14, 7, 17, CREAM, 255);
        rect(x - 7, y - 17, 15, 5, CREAM, 255);
    }
}

static void yard(const Game *g) {
    const IronHoop *r = &g->haul.iron;
    bool caught = r->phase == IRON_OPEN, lock = r->phase == IRON_AIM;
    panel(12, 9, 616, 409);
    label(32, 23, 1, GOLD, "The loose hoop");
    for (int i = 0; i < r->hearts; ++i)
        icon(300 + 29 * i, 25, 26, I_HEART, RUST);
    label(484, 27, 0, CREAM, "Pins   %d / 3", 3 - r->pins);
    for (int j = 0; j < 3; j++) {
        int x = 155 + 165 * j;
        bool aim = r->aimed == j, post = r->post == j;
        rect(x - 79, 67, 158, 268, aim && lock ? 0x874125 : aim ? 0x22435b : 0x203145, 255);
        if (aim) {
            for (int y = 121; y < 300; y += 22)
                if ((!caught && !lock) || y < 140 || y > 168)
                    rect(x - 2, y, 4, 12, caught ? TEAL : lock ? CREAM : MUTED, 202);
        }
        rect(x - 60, 310, 120, 15, post ? 0xb56732 : 0x384455, 255);
        if (post) {
            rect(x - 46, 285, 92, 40, 0x804321, 255);
            rect(x - 49, 282, 98, 5, GOLD, 255);
            label(-x, 293, 0, CREAM, "POST");
        }
    }
    int x = 155 + r->lane * 165 + (r->from - r->lane) * 165 * r->step / 12;
    rect(x - 43, 219, 86, 43, r->hurt ? 0x922918 : SELECTED, 255);
    rect(x - 43, 259, 86, 4, TEAL, 255);
    icon(x - 37, 224, 31, r->guard ? I_SHIELD : I_PEOPLE, CREAM);
    label(x - 2, 228, 0, TEAL, "You");
    if (r->swing)
        icon(x - 21, 173, 42, g->p.weapon == BOW ? I_BOW :
             g->p.weapon == STAFF ? I_SPARK : g->p.weapon == MAUL ? I_HAMMER : I_BLADE, GOLD);
    if (r->guard)
        rect(x - 38, 211, 76, 6, GOLD, 255);
    if (r->phase != IRON_SHORT) {
        int n = r->phase == IRON_GATHER ? 1 + r->tick * 4 / r->span : 5;
        int y = 104 + (int)(r->z * 204);
        int hx = 155 + 165 * r->aimed;
        wheelMark(hx, y, 26, caught ? 0 : g->haul.age * .081f, n, caught);
        if (lock)
            label(-hx, 145, 0, CREAM, "LOCKED");
        else if (caught)
            label(-hx, 141, 0, TEAL, "X   Pin");
    }
    rect(50, 345, 540, 5, 0x344258, 255);
    rect(50, 345, 540 * (r->span - r->tick) / r->span, 5, caught ? TEAL : GOLD, 255);
    label(-320, 367, 0, CREAM, "%s", hoopCue(r));
    keys("Left / Right   Step     L1   Guard     X   Hit     Start   Rest");
}

static void plans(const Haul *w, bool musical) {
    static const char *const note[] = {"Big    / Low", "Middle", "Small   / High", "Lid   / Clack"};
    static const char *const part[] = {"Top", "Middle", "Bottom"};
    heading(musical ? "The rain chain" : "A packing case lid");
    panel(14, 69, 612, 348);
    label(-320, 90, 0, TEAL, "%s", musical ? "Hang low, middle, high. Leave out the lid." :
                                                  "Turn all three planks to join the stripe.");
    for (int i = 0; i < 3; i++) {
        int y = 142 + 58 * i, v = w->turn[i];
        bool on = w->row == i;
        rect(32, y, 571, 52, on ? SELECTED : 0x283249, 255);
        if (on) {
            rect(32, y, 6, 52, GOLD, 255);
            label(51, y + 13, 0, GOLD, ">");
        }
        label(82, y + 13, 0, on ? GOLD : MUTED, "%s", part[i]);
        label(215, y + 12, 0, on ? CREAM : MUTED, "<");
        label(553, y + 12, 0, on ? CREAM : MUTED, ">");
        if (musical) {
            icon(263, y + 8, 33, v == 3 ? I_WARD : I_BELL, v == 3 ? MUTED : GOLD);
            label(316, y + 13, 0, CREAM, "%s", note[v]);
        } else {
            rect(253, y + 5, 267, 42, 0x8d5037, 255);
            int x = 369 + 49 * hubOffset(w, i);
            rect(x - 65, y + 5, 24, 42, CREAM, 255);
            rect(x - 58, y + 5, 10, 42, RUST, 255);
            rect(270, y + 23, 7, 7, INK, 255);
            rect(497, y + 23, 7, 7, INK, 255);
        }
    }
    label(-320, 341, 0, w->score ? RUST : CREAM, "%s",
          w->score ? (musical ? "Try changing the first wrong note." : "A break in the stripe. Turn another plank.") :
          musical ? "Listen as you turn. Size tells you the note." : "No cost. The crate holds enough wood.");
    keys(musical ? "Up / Down   Pick    Left / Right   Tune    A   Hang    B   Back" :
                   "Up / Down   Pick    Left / Right   Turn    A   Nail    B   Back");
}

static void foundRim(unsigned k) {
    static const char *const lines[RIMS] = {
        [LIFT_RIM] = "A turn, a tug and it is free. Somebody has written EAST on the axle. In very hopeful letters.",
        [DOG_RIM] = "Sasha hauls on the apron string. Out comes a wheel, some reeds and a very surprised snail.",
        [APPLE_RIM] = "A tug on Ama's apron string brings the wheel up. The knot has a little apple on it.",
        [CRATE_RIM] = "Three planks, a ring of nails and a very round lid. The original wheel can retire.",
        [SPARE_RIM] = "Twelve coins for a spare. The cooper has written a guarantee. Good for exactly one hill."
    };
    const char *line = lines[rimFrom(k)];
    words("Back to Jemima", line ? line : "It will fit. Now for the cart.",
          "A   Close      X   Point to the cart");
}

void haulPanel(const Game *g) {
    const Haul *w = &g->haul;
    unsigned k = g->p.wheel;
    const char *back = "A   Close";
    if (w->mode >= GOOSE_PICKUP) {
        breakfastPost(g);
        return;
    }
    if (w->mode >= TURN_ENTRY) {
        turnPanel(g);
        return;
    }
    if (w->mode >= LIGHT_OFFER) {
        rufusPanel(g);
        return;
    }
    if (w->mode >= CHOOSE_SLATE) {
        slatePanel(g);
        return;
    }
    if (w->mode >= BEND_PIPE) {
        gatePanel(g);
        return;
    }
    if (w->mode >= TAKE_COVER) {
        settingPanel(g);
        return;
    }
    switch (w->mode) {
    case CART_STOP:
        heading("Jemima  /  Bucket maker");
        panel(14, 74, 612, 345);
        maker(g, 32, 95);
        label(-156, 330, 0, GOLD, "Windmere");
        label(-156, 364, 0, CREAM, "East to Brindlewick");
        paragraph("Twelve buckets for Vico. Four wheels to take them. I've counted twice. One has gone on ahead.",
                  300, 95, 306, CREAM);
        slot(230, "Track wheel / Set compass", w->row == 0);
        slot(274, "Build a wheel / Free", w->row == 1);
        slot(318, "Buy a spare / 12 coins", w->row == 2);
        slot(362, "Another time", w->row == 3);
        keys("Up / Down   Choose       A   Select       B   Leave");
        break;
    case TRACK_STOP:
        words("The track splits",
              "One groove goes downhill to the reeds. It hums when a spoke comes round. Try light, cold or roots. The red sign is a practice yard.",
              g->p.pets & WALKIES ? "A   Walk on       Y   Ask Sasha" : "A   Close     Look for reeds downhill");
        break;
    case DOG_STOP:
        words("Sasha found a string", "Sasha catches one end in her teeth, braces all four paws and looks back at you. Pull together?",
              "A   Pull       B   Let go");
        break;
    case MILL_STOP: {
        bool ready = w->age % 144 < 22 || w->age % 144 > 122 || w->score >= 2;
        heading("A wheel in the reeds");
        panel(157, 179, 326, 236);
        rect(295, 200, 50, 7, ready ? TEAL : GOLD, 255);
        wheelMark(320, 244, 30, w->score >= 2 ? 0 : w->age * 2 * PI / 144, 5, ready);
        label(-320, 304, 1, ready ? TEAL : GOLD, "%s", ready ? "Lift it!" : "Wait for the tip");
        label(-320, 359, 0, CREAM, "Double tip at the top");
        keys("A   Lift       B   Let go");
        break;
    }
    case SAW_RIM:
    case DRAW_ORDER:
        plans(w, w->mode == DRAW_ORDER);
        break;
    case BUY_RIM: {
        char text[153];
        if (g->p.gold < RIM_PRICE)
            snprintf(text, sizeof text, "You have %d coins. Save them! Go back and pick the crate. We can build one for free.", g->p.gold);
        else
            snprintf(text, sizeof text, "Cooper's spare. Fits any cart that asks nicely. Spend 12 of your %d coins?", g->p.gold);
        words("A spare wheel", text, g->p.gold < RIM_PRICE ? "B   Back to the cart" : "A   Spend 12 coins       B   Back");
        break;
    }
    case FOUND_RIM:
        foundRim(k);
        break;
    case SEND_CART:
        words("Four again?", "That's just the size! Give it a push and I'll meet you by Vico in Brindlewick. Walk east with me if you like.",
              "A   Fit the wheel    X   Fit and follow    B   Later");
        maker(g, 24, 66);
        break;
    case YARD_STOP:
        words("Danger  /  The loose hoop",
              "Stand in the lane with the raised post. When the hoop locks, step aside. Let it bounce back. Hit the loose pin three times.",
              "A   Enter the yard       B   Walk away");
        break;
    case HURTLING:
        yard(g);
        break;
    case YARD_REST:
        words("Behind the rail", "Let the hoop follow you to the POST. Cross a lane when it locks. Step back after the rebound, then press X at the pin.",
              "Start   Return       B   Leave the yard");
        break;
    case HOOP_RESULT:
        if (!w->iron.hearts)
            words("Back at the rail", "Take three fresh hearts. Try again or leave through the gate. The road is safe.",
                  "A   Try again       B   Leave the yard");
        else
            words("The last pin", w->score ? "The hoop stops. A good wheel rolls up to your boots. Take it back to the striped cart."
                  : "Quiet now. Three pins click back into place. Ready for another round.", back);
        break;
    case ON_WAY:
        if (cartAge(k) == CART_TICKS) {
            words("All four wheels", "We made it! Twelve buckets and one very tired pair of feet. Help me lift the stack?", "A   Unload the buckets       B   Later");
            maker(g, 24, 66);
        } else
            words("Jemima is on the road", "Her stripe. Her table. No buckets yet. You can wait here or go and meet her on the road.",
                  "A   Wait at the stall       B   Walk away");
        break;
    case CART_PAY: {
        char text[150];
        snprintf(text, sizeof text, "All twelve delivered. Talla wants to try something with three of them. Ask her at the forge.   %s",
                 w->xp ? "" : "Full experience.");
        heading("Safe delivery");
        panel(14, 286, 612, 135);
        paragraph(text, 32, 298, 574, CREAM);
        if (w->xp)
            label(-320, 380, 0, GOLD, "The Wheel That Went Ahead    /    +%d XP", w->xp);
        keys(back);
        break;
    }
    case AFTER_HAUL:
        if (!(g->p.lid & EXTRA_LID)) {
            words("Jemima  /  A spare lid",
                  k & TALLA_ORDER
                      ? "Twelve buckets and thirteen lids. Pip's put a drawing on the spare one. I'd know that duck anywhere."
                      : "Talla has hooks for a rain chain. And here's a spare lid. Pip drew a little duck on it.",
                  k & WATER_MUSIC ? "A   Play the tune     Y   Take the lid     B   Leave"
                  : k & TALLA_ORDER ? "A   Hang buckets     Y   Take the lid     B   Leave"
                                    : "Y   Take the lid      A or B   Leave");
        } else if (k & WATER_MUSIC)
            words("The rain chain", (g->p.parcels & TRADE_SENT)
                    ? "I make buckets at home in Windmere. I can see your glass shine on Talla's press all the way down the hill."
                    : "I've sent the wagon grease home. A wheel that squeaks a little is much easier to find.",
                    "A   Play the tune       B   Leave");
        else if (k & TALLA_ORDER)
            words("Talla's hooks", "Three hooks and three buckets. If you hang them in order, the water will run from one note to the next.",
                  "A   Hang the buckets       B   Later");
        else
            words("Jemima", "See Talla at the forge. She has three hooks and a song she thinks the rain might like.", back);
        maker(g, 24, 66);
        break;
    case THREE_CUPS:
        words("A choir under the hedge", "Three cups catch the drops. Two full, one almost empty. Have a listen. You can tap them again on a dry day.", "A   Listen       B   Leave");
        break;
    case RING_PAILS: {
        heading(g->p.area == FIELD ? "Talla's rain chain" : "The little cups");
        panel(14, 282, 612, 136);
        int t = w->age % 144;
        int now = t < 24 ? 0 : t < 48 ? 1 : t < 84 ? 2 : t < 97 ? 3 : 1;
        for (int j = 0; j < 4; j++) {
            int x = 154 + j * 110;
            icon(x - 21, 347 - j * 13 - (j == now ? 13 : 0), 42, I_BELL, j == now ? GOLD : MUTED);
        }
        keys("A   Finish listening");
        break;
    }
    }
}
