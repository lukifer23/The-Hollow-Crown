#include "interface.h"

// Puzzle pages for the drowned choir. Height, number and shape carry every
// answer. Color only repeats it.
enum { SEA = 0x2f7f8e, DEEP = 0x1c4c60, STONE = 0x8b7f86, SHADE = 0x4c4557, OAK = 0x6b4338 };
static void doorsBoard(const Game *g) {
    enum { FLOOR = 262, STEP = 40, WIDE = 108 };
    const LockPanel *t = &g->lock;
    const BreathBoard *b = breathBoards + t->board;
    int tip = -1;
    if (t->help)
        breathHint(b, t->state, &tip);
    label(-320, 60, 0, CREAM, "Bring the water to each gold mark. Then shut every door.");
    rect(52, 88, 536, 196, 0x7fa9ac, 255);
    for (int i = 0; i < 4; i++) {
        int x = 88 + i * (WIDE + 12), y = FLOOR - (int)(STEP * t->level[i]);
        rect(x, y, WIDE, 284 - y, SEA, 255);
        rect(x, y, WIDE, 4, 0xbfe9e4, 255);
        rect(x, 272, WIDE, 12, DEEP, 255);
        for (int h = 0; h < 4; h++)
            rect(x + WIDE - 9, FLOOR - STEP * h, 9, 2, SHADE, 255);
        if (!i) {
            label(-(x + WIDE / 2), 94, 0, 0x26304c, "The breath");
            continue;
        }
        int want = b->want[i - 1];
        if (want < 0)
            continue;
        bool right = breathHeight(t->state, i - 1) == want;
        int mark = FLOOR - STEP * want;
        rect(x, mark - 3, 18, 7, right ? 0x18574f : GOLD, 255);
        rect(x + WIDE - 18, mark - 3, 18, 7, right ? 0x18574f : GOLD, 255);
        if (right)
            icon(x + WIDE / 2 - 11, mark - 28, 22, I_CHECK, 0x18574f);
    }
    // Three doors hang between four waters. A raised door lets both sides meet.
    for (int i = 0; i < 3; i++) {
        int x = 196 + i * (WIDE + 12);
        bool open = breathGate(t->state, i), on = i == t->door;
        rect(x - 2, 88, 16, 196, STONE, 255);
        rect(x, open ? 92 : 138, 12, open ? 44 : 146, OAK, 255);
        if (open)
            rect(x - 2, 142, 16, 142, SEA, 255);
        rect(x - 34, 296, 80, 34, on ? SELECTED : 0x26304c, 255);
        if (on) {
            rect(x - 34, 296, 80, 3, GOLD, 255);
            rect(x - 34, 327, 80, 3, GOLD, 255);
        }
        label(-(x + 6), 303, 0, on ? CREAM : MUTED, "%s", open ? "Open" : "Shut");
        touchCell(x-42,88,96,245,TOUCH_GATE,i,A);
        touchName(open ? "Shut door" : "Open door");
        if (i == tip)
            icon(x + 30, 288, 22, I_SPARK, RUST);
    }
    if (tip == 3)
        label(-320, 340, 0, GOLD, "Star   /   Wait for one step of the breath.");
    else if (tip >= 0)
        label(-320, 340, 0, GOLD, "Star   /   Door %d. %s it.", tip + 1,
              breathGate(t->state, tip) ? "Shut" : "Open");
    else
        label(-320, 340, 0, MUTED, "Open doors share their water. Shut doors keep it.");
    label(-320, 374, 0, CREAM, "Left / Right   Door      A   Open or shut      Down   Wait");
    label(-320, 402, 0, CREAM, "X   Start again");
    label(-320, 430, 0, TEAL, "Y   %s      B   Leave the doors", t->help ? "Hide hint" : "Hint");
}
// A bell grows with its number, so the order can be read without any color.
static void bell(int x, int y, int id, bool home, float lean) {
    static const Color glaze[BELLS_HUNG] = {0xf0c75e, 0xe59a63, 0x7fc9b8, 0x86a9e0, 0xc39ad8};
    int w = 15 + 3 * id, h = 26 + 4 * id, s = (int)lean;
    Color c = glaze[id];
    rect(x - 2, y - 12, 4, 14, OAK, 255);
    inkFace((Point){x - w * .5f, y}, (Point){x + w * .5f, y}, (Point){x + w + s, y + h}, c, 255);
    inkFace((Point){x - w * .5f, y}, (Point){x + w + s, y + h}, (Point){x - w + s, y + h}, c, 255);
    rect(x - w - 3 + s, y + h, 2 * w + 6, 5, c, 255);
    label(-(x + s / 2), y + h / 2 - 7, 0, 0x26304c, "%d", id + 1);
    if (home)
        icon(x - 9, y + h + 9, 18, I_CHECK, TEAL);
}
static void ropesBoard(const Game *g) {
    const RopePanel *t = &g->ropes;
    const ChangeBoard *b = changeBoards + t->round;
    int tip = -1;
    if (t->help && !t->wait)
        changeHint(b, t->state, &tip);
    label(-320, 56, 0, CREAM, "Hang the bells in the order the window shows.");
    // The window is leaded glass with the wanted order in five lights.
    rect(120, 80, 400, 62, SHADE, 255);
    for (int i = 0; i < BELLS_HUNG; i++) {
        int x = 126 + 78 * i;
        rect(x, 86, 76, 50, t->wait ? 0xf6dc96 : 0xc9d7c9, 255);
        label(-(x + 38), 99, 1, 0x26304c, "%d", bellAt(b->goal, i) + 1);
    }
    rect(120, 152, 400, 7, OAK, 255);
    for (int i = 0; i < BELLS_HUNG; i++) {
        int id = bellAt(t->state, i);
        float lean = t->swing ? 5 * sinf(t->swing * .5f + i) * t->swing / 24.f : 0;
        bell(164 + 78 * i, 171, id, id == bellAt(b->goal, i), lean);
    }
    // Under each rope, five small pegs show which neighbors change places.
    for (int r = 0; r < CHANGE_ROPES; r++) {
        int x = 96 + 156 * r;
        bool on = r == t->rope;
        rect(x, 264, 136, 62, on ? SELECTED : 0x26304c, 255);
        if (on) {
            rect(x, 264, 136, 3, GOLD, 255);
            rect(x, 323, 136, 3, GOLD, 255);
        }
        label(x + 8, 270, 0, on ? CREAM : MUTED, "Rope %d", r + 1);
        for (int i = 0; i < BELLS_HUNG; i++) {
            int at = x + 20 + 24 * i;
            if (i < BELLS_HUNG - 1 && (b->rope[r] >> i & 1)) {
                rect(at, 299, 24, 3, GOLD, 255);
                inkFace((Point){at - 7, 300}, (Point){at + 2, 294}, (Point){at + 2, 307}, GOLD, 255);
                inkFace((Point){at + 31, 300}, (Point){at + 22, 294}, (Point){at + 22, 307}, GOLD, 255);
            }
            rect(at - 3, 311, 6, 6, on ? CREAM : MUTED, 255);
        }
        touchCell(x,264,136,62,TOUCH_ROPE,r,A);
        touchName("Pull rope");
        if (r == tip)
            icon(x + 108, 268, 22, I_SPARK, RUST);
    }
    if (t->wait)
        label(-320, 340, 0, TEAL, "That's it! The window lights up.");
    else if (tip >= 0)
        label(-320, 340, 0, GOLD, "Star   /   Pull rope %d.", tip + 1);
    else
        label(-320, 340, 0, MUTED, "Window %d of %d.   Arrows show which bells trade places.",
              t->round + 1, CHANGE_BOARDS);
    label(-320, 374, 0, CREAM, "Left / Right   Rope      A   Pull");
    label(-320, 402, 0, CREAM, "X   Start again");
    label(-320, 430, 0, TEAL, "Y   %s      B   Leave the ropes", t->help ? "Hide hint" : "Hint");
}
// The beam is drawn from the lamp to the water and up to the wall, so the rule
// can be seen working. The lit line has a frame and an arrow as well as a glow.
static void lightBoard(const Game *g) {
    enum { FLOOR = 300, UNIT = 21, WALL = 392, ACROSS = 40 };
    const LightPanel *t = &g->light;
    const GlimmerBoard *b = glimmerBoards + t->round;
    int tip = -1, done = t->state >> 7, line = glimmerLine(t->state);
    if (t->help && !t->wait)
        glimmerHint(b, t->state, &tip);
    label(-320, 56, 0, CREAM, "Bounce the light off the water. Light the gold marks in order.");
    rect(52, 80, 536, 232, 0x243149, 255);
    rect(WALL, 80, 196, 232, 0x7d7680, 255);
    for (int i = 1; i <= 9; i++) {
        int y = FLOOR - UNIT * i, word = -1;
        for (int k = 0; k < GLIMMER_WORDS; k++)
            if (b->word[k] == i)
                word = k;
        rect(WALL, y - 1, 8, 2, SHADE, 255);
        if (word < 0) {
            for (int k = 0; k < 5; k++)
                rect(WALL + 40 + 28 * k, y, 16 + (i * 7 + k * 5) % 9, 2, 0x656071, 255);
            continue;
        }
        bool read = word < done, next = word == done;
        rect(WALL + 34, y - 10, 156, 20, read ? 0xf6dc96 : next ? 0x5b5261 : 0x6f6975, 255);
        if (read)
            label(WALL + 42, y - 9, 0, 0x26304c, "%s", waterWords[t->round][word]);
        else
            label(WALL + 42, y - 9, 0, next ? GOLD : 0x3f3a49, "Mark %d", word + 1);
        if (next)
            inkFace((Point){WALL + 14, y - 7}, (Point){WALL + 14, y + 7}, (Point){WALL + 28, y}, GOLD, 255);
        else if (read)
            icon(WALL + 11, y - 9, 18, I_CHECK, 0x18574f);
    }
    float sea = FLOOR - UNIT * t->level, lx = WALL - ACROSS * (8 - t->lamp), ly = FLOOR - UNIT * 6;
    // Light first, then the water over its foot.
    float slope = t->tilt + 1, foot = lx + ACROSS * (6 - t->level) / slope;
    if (foot < WALL) {
        float hit = sea - UNIT * slope * (WALL - foot) / ACROSS;
        inkFace((Point){lx, ly}, (Point){foot - 7, sea}, (Point){foot + 7, sea}, 0xffe9a6, 190);
        if (hit >= 84) {
            inkFace((Point){foot - 6, sea}, (Point){foot + 6, sea}, (Point){WALL, hit}, 0xffe9a6, 190);
            if (line > 0)
                rect(WALL, (int)hit - 3, 10, 7, 0xfff6cf, 255);
        }
    } else
        inkFace((Point){lx, ly}, (Point){WALL, ly + UNIT * slope * (WALL - lx) / ACROSS - 5},
                (Point){WALL, ly + UNIT * slope * (WALL - lx) / ACROSS + 5}, 0xffe9a6, 90);
    rect(52, (int)sea, WALL - 52, 312 - (int)sea, SEA, 255);
    rect(52, (int)sea, WALL - 52, 3, 0xbfe9e4, 255);
    for (int w = 0; w < 4; w++)
        rect(52, FLOOR - UNIT * w, 9, 2, CREAM, 255);
    int rail = FLOOR - UNIT * 6 - 22;
    for (int a = 0; a < 7; a++) {
        int x = WALL - ACROSS * (8 - a);
        bool broken = b->rock >> a & 1;
        if (broken) {
            rect(x - 17, rail - 5, 12, 4, RUST, 255);
            rect(x + 5, rail + 3, 12, 4, RUST, 255);
        } else
            rect(x - 20, rail, 40, 4, 0xc98d43, 255);
    }
    icon((int)lx - 14, rail + 3, 28, I_LAMP, GOLD);
    static const char *const say[] = {"Lamp left", "Lamp right", "Water down",
                                      "Water up", "Tilt flatter", "Tilt steeper"};
    if (t->wait)
        label(-320, 322, 0, TEAL, "Three marks. The words stay lit.");
    else if (tip >= 0)
        label(-320, 322, 0, GOLD, "Star   /   %s.", say[tip]);
    else
        label(-320, 322, 0, MUTED, "Turn %d of %d.   %s", t->round + 1, GLIMMER_BOARDS,
              line > 0 ? "The light is on the wall." : "The light is missing the wall.");
    if (TOUCH_UI) {
        // Lamp travel, water level and tilt are independent axes.
        const int keys[] = {LEFT, RIGHT, DOWN, UP, L, R};
        const char *const names[] = {"Lamp left", "Lamp right", "Lower", "Raise", "Flatter", "Steeper"};
        for (int i=0; i<6; ++i)
            touchButton(36+95*i + 6*(i/2),356,90,46,names[i],keys[i]);
        touchButton(92,410,148,44,"Start again",X);
        touchButton(246,410,148,44,t->help ? "Hide hint" : "Hint",Y);
        touchButton(400,410,148,44,"Leave",B);
        return;
    }
    label(-320, 352, 0, CREAM, "Left / Right   Lamp        Up / Down   Water");
    label(-320, 378, 0, CREAM, "L1 / R1   Tilt the light        X   Start again");
    label(-320, 422, 0, TEAL, "Y   %s      B   Leave the lamp", t->help ? "Hide hint" : "Hint");
}
static void choicePage(const Game *g) {
    static const char *const title[] = {"Send her home to Osier", "Let her stay and sing"};
    static const char *const why[] = {
        "She hangs by her own river again. The March gets a smaller bell of its own.",
        "The deep sleeps easier. Osier gets its name back, cut into the stone."};
    label(-320, 66, 0, CREAM, "Sedge says yes. Jory says yes.");
    label(-320, 92, 0, CREAM, "The River Warden is waiting, with a very small cup.");
    for (int i = 0; i < 2; i++) {
        int y = 128 + i * 116;
        bool on = g->ropes.rope == i;
        rect(46, y, 548, 104, on ? SELECTED : 0x26304c, 255);
        if (on)
            rect(46, y, 5, 104, GOLD, 255);
        icon(76, y + 25, 52, i ? I_BELL : I_HOME, on ? GOLD : MUTED);
        label(162, y + 12, 0, on ? GOLD : CREAM, "%s", title[i]);
        paragraph(why[i], 162, y + 40, 415, on ? CREAM : MUTED);
        touchCell(46,y,548,104,TOUCH_ROPE,i,0);
        touchName(title[i]);
    }
    label(-320, 374, 0, TEAL, "Both are kind. Pick the one you like.");
    label(-320, 422, 0, CREAM, "Up / Down   Choose      A   Tell them      B   Think about it");
}
// The bout is watched, so the page stays at the edges.
static void boutPage(const Game *g) {
    static const char *const from[] = {"The oar comes from your left. Press Left.",
                                       "The oar comes down from above. Press Up.",
                                       "The oar comes from your right. Press Right."};
    const OarBout *b = &g->oars;
    panel(146, 12, 348, 62);
    label(-320, 19, 0, GOLD, "Padded oars");
    int met = b->turn + (b->land && b->blocked);
    for (int i = 0; i < OAR_TURNS; i++)
        icon(207 + i * 33, 43, 24, I_TEA, i < met ? TEAL : 0x4d5870);
    panel(60, 374, 520, 92);
    if (b->land)
        label(-320, 388, 0, b->blocked ? TEAL : GOLD, "%s",
              b->blocked ? "Tok! Beautifully met." : "Bop. Soft as a pillow. Same one again.");
    else if (!g->opt.mode || b->missed) {
        const char *const tips[] = {"Meet the oar on the left.", "Meet the oar above.", "Meet the oar on the right."};
        label(-320, 388, 0, CREAM, "%s", (TOUCH_UI ? tips : from)[oarSide(b->turn) + 1]);
    }
    else
        label(-320, 388, 0, CREAM, "Watch the oar. Meet it on the same side.");
    if (TOUCH_UI) {
        touchButton(75,416,112,44,"Left",LEFT);
        touchButton(193,416,112,44,"Above",UP);
        touchButton(311,416,112,44,"Right",RIGHT);
        touchButton(429,416,136,44,"Put it back",B);
    } else label(-320, 429, 0, MUTED, "Left / Up / Right   Meet it      B   Put it back");
}
void choirPanel(const Game *g) {
    if (g->page == OAR_BOUT) {
        boutPage(g);
        return;
    }
    static const char *const locks[] = {"The low water doors", "The middle water doors",
                                        "The high water doors"};
    if (g->page == BELL_CHOICE) {
        rect(0, 0, 640, 480, INK, 113);
        panel(20, 13, 600, 454);
        label(-320, 24, 1, GOLD, "Osier's bell");
        icon(48, 25, 28, I_BELL, GOLD);
        icon(564, 25, 28, I_TEA, TEAL);
        choicePage(g);
        return;
    }
    bool doors = g->page == WATER_DOORS, light = g->page == WATER_LIGHT;
    rect(0, 0, 640, 480, INK, 113);
    panel(20, 13, 600, 454);
    label(-320, 24, 1, GOLD, "%s", doors   ? locks[g->lock.board]
                                     : light ? "The words in the water"
                                             : "Five bells, three windows");
    icon(48, 28, 26, doors ? I_COMPASS : light ? I_LAMP : I_BELL, GOLD);
    icon(566, 28, 26, doors || light ? I_LAMP : I_BELL, TEAL);
    if (light)
        lightBoard(g);
    else if (doors)
        doorsBoard(g);
    else
        ropesBoard(g);
}
