#include "interface.h"
#include "conversations.h"

// Pip's drawing, in the same brass and red enamel as the press outside.
static void oval(float x, float y, float a, float b, Color color) {
    Point center = {x, y}, last = {x + a, y};
    for (int i = 1; i <= 12; ++i) {
        float angle = i * PI / 6;
        Point next = {x + a * cosf(angle), y + b * sinf(angle)};
        inkFace(center, last, next, color, 255);
        last = next;
    }
}
static void duck(float x, float y, int face, bool felt) {
    int neck = x + face * 24;
    inkFace((Point){x - face * 23, y - 2}, (Point){x - face * 44, y - 14},
            (Point){x - face * 31, y + 10}, 0xe38930, 255);
    oval(x, y + 4, 35, 19, 0xb76830);
    oval(x, y, 34, 17, GOLD);
    oval(x - face * 6, y + 3, 18, 9, 0xe88a31);
    oval(x - face * 5, y, 13, 6, 0xffe99b);
    oval(neck, y - 16, 17, 16, GOLD);
    oval(neck - face * 3, y - 25, 8, 3, CREAM);
    oval(neck + face * 6, y - 17, 3.8f, 4.2f, INK);
    oval(neck + face * 21, y - 10, 12, 5, 0xf46d3b);
    if (felt) {
        oval(neck + face * 23, y - 10, 13, 7, 0xe37f98);
        rect(neck + face * 15 - 2, y - 18, 5, 16, CREAM, 255);
    }
}
static void steam(int x, int y, int t) {
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 8; ++i) {
            int h = (i * 12 + t + j * 7) % 96;
            rect(x + 23 * j + (int)(sinf((h + t * .21f) * .085f) * 8), y - h,
                 7 + h / 14, 12, CREAM, 210 - 2 * h);
        }
}
static void footing(const char *s) {
    panel(14, 427, 612, 43);
    label(-320, 435, 0, TEAL, "%s", s);
}
static void pressPanel(const Game *g) {
    const Haul *w = &g->haul;
    int tilt = lidTilt(w), dir = w->turn[0] ? 1 : -1;
    int hole = 320 + 80 * (w->row - 2);
    int y = 235, slope = tilt * 14;
    panel(14, 64, 612, 358);
    label(-320, 78, 0, CREAM, "Lift the lid level. Keep the bill out of the steam.");
    // Chain over the chosen hole. A hanging lid drops on its heavy side.
    for (int i = 0; i < 9; i++) {
        int r = i % 2 ? 2 : 4;
        rect(hole - r, 109 + i * 12, r * 2 + 1, 10, MUTED, 255);
    }
    cordStrip(109, y - slope, 422, 2 * slope, 25, 0x874234);
    cordStrip(104, y - slope, 432, 2 * slope, 8, RUST);
    cordStrip(104, y - slope + 23, 432, 2 * slope, 6, 0xfab264);
    for (int i = -2; i <= 2; ++i) {
        int cx = 320 + i * 80, cy = y + (int)roundf(i * slope * .37f);
        oval(cx, cy + 15, 9, 9, CREAM);
        oval(cx, cy + 15, 6, 6, cx == hole ? TEAL : INK);
        if (cx == hole) {
            rect(cx - 3, 214, 7, cy - 198, TEAL, 255);
            inkFace((Point){cx - 12, cy + 46}, (Point){cx, cy + 33},
                    (Point){cx + 12, cy + 46}, TEAL, 255);
        }
    }
    int solder = y + (int)roundf(slope * .37f);
    rect(382, solder + 28, 36, 15, MUTED, 255);
    rect(389, solder + 43, 22, 4, 0x7489a0, 255);
    duck(320 + 80 * dir, y - 24 + .37f * slope * dir, dir, g->p.lid & IVI_FELT);
    steam(456, y - 8 + slope * 2 / 3, w->age);
    label(-320, 310, 0, GOLD, "%s", tilt > 0 ? "Right side low" : tilt < 0 ? "Left side low"
          : lidCool(w, g->p.lid) ? "Level and cool" : "Level, but hot!");
    const char *line = w->score == 1 ? "Slide the hook toward the low side."
                     : w->score == 2 ? g->p.tracked == Q_LID ? "Turn the duck away or ask Ivi for felt."
                                      : "Turn it or track One More Setting to ask Ivi."
                     : w->score == 3 ? "Hang halfway between the duck and the patch."
                     : "The duck weighs as much as the silver patch.";
    label(-320, 348, 0, CREAM, "%s", line);
    label(-320, 382, 0, MUTED, "Left / Right   Hook       Up / Down   Turn duck");
    footing("A   Test lift       Y   Hint       B   Leave");
}

static void pair(const Game *g, int id) {
    // Names and portraits are read from one book. Never reveal a friend
    // who is still a rumor in this traveler's copy.
    for (int page = 0; page < FOLK_PAGES; ++page) {
        if (everybody[page].site != id || !folkMet(&g->p, page))
            continue;
        int x = id == INNKEEPER ? 359 : 33;
        rect(x - 2, 64, LEAF_WIDTH + 4, LEAF_HEIGHT + 4, GOLD, 255);
        fieldPlate(LEAF_FOLK + page, x, 66, PICTURE);
        return;
    }
}

static const char *soupWords(const Game *g) {
    const Save *p = &g->p;
    if (g->haul.row == 0) {
        if (g->haul.mode == MORE_SOUP)
            return p->lid & TAP_TWICE
                ? "Pip taps twice. From the far side of the village, somebody taps back. Then another. Marn has brought the big pot."
                : "One low knock. Marn puts down the spoon and sits down too. Nobody here has to ask whose place this is.";
        return p->lid & TAP_TWICE
            ? "Two little taps. Marn comes out with the spoon. 'How many?' Pip holds up one finger. 'Just you. Somebody else is serving.'"
            : "One low knock. Marn puts a hand to the lid. 'Still hot! Who are we waiting for?' Pip pulls out a chair. 'You.'";
    }
    if (g->haul.row == 1) {
        if (p->breakfast == TABLE_DUCK)
            return "Marn sets the ladle beside the little lid. Two ducks, beak to beak. Pip studies them. 'I think they know each other.'";
        if (p->breakfast == TABLE_DOOR)
            return "Marn holds up the ladle with the little door on it. 'Well, we have a front door and a knocker. That's very nearly a house.'";
        return (p->lid & IVI_FELT) ? "Marn inspects Ivi's tiny pink sleeve. 'Pip! Was that the other sock?' The one on the kettle is exactly the same size."
                                   : "A family walks by. They can smell the onions. Two minutes later they come back with three loaves and another chair.";
    }
    return supperShower(p)
        ? "Rain drums on the awning. A small, surprised voice from under it. 'I didn't know the soup tasted like that when it was hot.'"
        : "Marn stretches both feet into the evening sun. The cook finishes first. For once, everyone else can do the washing up.";
}

void settingPanel(const Game *g) {
    const Haul *w = &g->haul;
    const Save *p = &g->p;
    bool later = w->mode == MORE_SOUP, here = supperTime(p);
    panel(14, 10, 612, 49);
    label(-320, 18, 1, CREAM, "%s", w->mode == TRY_HANDLE ? "Pip's balancing press" :
          later ? "The supper slate" : "One More Setting");
    if (w->mode == TRY_HANDLE) {
        pressPanel(g);
        return;
    }
    const char *line = NULL, *keys = "A   Close";
    if (w->mode == TAKE_COVER)
        line = p->lid & PIP_DESIGN ? "One copper lid. No bucket. Try Pip's press beside the forge in Brindlewick. You can ask Ivi about the steam."
                                   : "One copper lid. No bucket. A drawing of a duck on the back, signed by Pip. Find Pip in Brindlewick.";
    else if (w->mode == LEVEL_DUCK)
        line = "The lid lifts without a wobble. Pip scratched a note under the rim. 'Bring this to the table beside the Copper Kettle.'";
    else if (w->mode == SET_PLACES) {
        line = here ? "Supper is ready. Marn is still serving. Pip wants you to knock on the lid. That's how you call the cook."
             : localMinute(p) >= 19 * 60 + 35 || localMinute(p) < 360
                ? "Supper has finished. You can stay until supper tomorrow. Only the knock will move the clock."
                : "You can help set the table and stay until supper. Only the knock will move the clock.";
        keys = "A   Choose a knock       B   Later";
    } else if (w->mode == KNOCK_FOR_MARN) {
        line = here ? "What shall we play on the lid?" : "Stay until 6.50 pm and call Marn to supper?";
        panel(14, 201, 612, 95);
        for (int i = 0; i < 2; ++i) {
            if (i == w->row)
                rect(41, 209 + i * 39, 558, 39, SELECTED, 255);
            label(59, 215 + i * 39, 0, i == w->row ? GOLD : CREAM, "%s  %s",
                  i == w->row ? ">" : " ", i ? "Two taps for company" : "One quiet knock");
        }
        keys = here ? "A   Call Marn       B   Back" : "A   Wait and knock       B   Back";
    } else if (later && !here)
        line = "One more bowl, every evening. Come at 6.42 pm. We clear the table at 7.35 pm. If it rains we eat under the awning.";
    else {
        pair(g, PIP);
        pair(g, INNKEEPER);
        line = soupWords(g);
        if (w->row < 2)
            keys = "A   More       B   Close";
    }
    if (w->mode <= KNOCK_FOR_MARN || (later && !here)) {
        panel(244, 90, 152, 99);
        duck(320, 146, (p->lid & BILL_EAST) ? 1 : -1, p->lid & IVI_FELT);
    }
    panel(14, 301, 612, 120);
    paragraph(line, 36, 307, 566, CREAM);
    if (w->mode == HOT_TOGETHER && w->xp > 0)
        label(-320, 389, 0, GOLD, "One More Setting   /   +%d XP", w->xp);
    footing(keys);
}
