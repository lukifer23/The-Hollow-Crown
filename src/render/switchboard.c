#include "interface.h"

// Copper on blue enamel. The call uses round seals, the return uses square
// ones. Both terminate in a visible socket, even on a silent handheld.
enum { WIDTH_STEP = 78, BRONZE = 0xbd7351, BRASS = 0xffcd74, INDIGO = 0x192740, PATINA = 0x256269 };
static void disc(int x, int y, int r, Color c) {
    Point a = {x + r, y};
    for (int i = 1; i <= 12; i++) {
        Point b = {x + r * cosf(PI * i / 6), y + r * sinf(PI * i / 6)};
        inkFace(a, b, (Point){x, y}, c, 255);
        a = b;
    }
}
static void socket(int x, int y, bool square, bool lit, bool inlet) {
    Color lip = square ? TEAL : BRASS;
    Color fill = lit ? lip : INDIGO;
    if (square) {
        rect(x - 23, y - 23, 46, 46, lip, 255);
        rect(x - 20, y - 20, 40, 40, INK, 255);
        rect(x - 17, y - 17, 34, 34, fill, 255);
    } else {
        disc(x, y, 24, lip);
        disc(x, y, 21, INK);
        disc(x, y, 18, fill);
    }
    if (inlet) {
        float d = square ? -1 : 1;
        inkFace((Point){x - 6 * d, y - 9}, (Point){x - 6 * d, y + 9}, (Point){x + 9 * d, y}, INK,
                255);
    } else
        icon(x - 12, y - 12, 24, lit ? I_CHECK : I_BELL, lit ? INK : lip);
}
static void spoke(int x, int y, int direction, int length, int radius, Color c) {
    if (direction & (VALVE_N | VALVE_S))
        rect(x - radius, y - (direction == VALVE_N ? length : 0), 2 * radius, length, c, 255);
    else
        rect(x - (direction == VALVE_W ? length : 0), y - radius, length, 2 * radius, c, 255);
}
static void wheel(int x, int y, int mask, Color paint, bool selected, bool tip) {
    rect(x - 38, y - 38, 76, 76, selected ? CREAM : tip ? GOLD : 0x593c48, 255);
    rect(x - 35, y - 35, 70, 70, selected ? 0x406474 : INDIGO, 255);
    disc(x, y, 31, selected ? 0x202640 : 0x101834);
    for (int i = 0; i < 4; i++) {
        int dx = i & 1 ? 28 : -28, dy = i & 2 ? 28 : -28;
        rect(x + dx - 2, y + dy - 2, 4, 4, tip ? GOLD : BRONZE, 255);
    }
    for (int k = 0; k < 3; k++) {
        int r = k == 0 ? 13 : k == 1 ? 10 : 5;
        Color c = k == 0 ? 0x331d30 : k == 1 ? BRONZE : paint;
        for (int d = 1; d <= 8; d *= 2)
            if (mask & d)
                spoke(x, y, d, 39, r, c);
        disc(x, y, r, c);
    }
    disc(x, y, 5, CREAM);
    if (tip)
        icon(x + 9, y - 34, 24, I_SPARK, GOLD);
    if (selected) {
        // Lipped corner brackets on top of the joints.
        for (int k = 0; k < 4; k++) {
            rect(x + (k & 1 ? 21 : -38), y + (k & 2 ? 34 : -38), 17, 4, CREAM, 255);
            rect(x + (k & 1 ? 34 : -38), y + (k & 2 ? 21 : -38), 4, 17, CREAM, 255);
        }
    }
}
static void wiringPanel(const Game *g) {
    const Switchboard *b = &g->board;
    const Save *p = &g->p;
    int i = b->station;
    const Wiring *w = boughLines + i;
    int l = 320 - w->columns * 39, r = 640 - l, t = 224 - 39 * w->rows;
    bool sent = false, replied = false;
    unsigned copper = connectedPipe(p, i, false, &sent);
    unsigned reed = i == ON_CROWN ? connectedPipe(p, i, true, &replied) : 0;
    bool ready = sent && (i != ON_CROWN || replied);
    int tip = b->help && !ready ? nextBend(p, i) : -1;
    label(-320, 68, 0, CREAM, "%s",
          i == ON_CROWN ? "Join the two circles and the two squares."
                        : "Turn the pipes to join the two circles.");
    for (int q = 0; q < (i == ON_CROWN ? 2 : 1); q++) {
        int y = t + 39 + (q ? 2 : w->start) * WIDTH_STEP,
            z = t + 39 + (q ? 2 : w->finish) * WIDTH_STEP;
        bool ok = q ? replied : sent;
        rect(l - 40, y - 9, 41, 18, BRONZE, 255);
        rect(r - 1, z - 9, 41, 18, BRONZE, 255);
        rect(l - 40, y - 5, 41, 10, q && !ok ? 0x613f3c : q ? TEAL : BRASS, 255);
        rect(r - 1, z - 5, 41, 10, q ? TEAL : ok ? BRASS : 0x613f3c, 255);
        socket(l - 53, y, q, !q || ok, !q);
        socket(r + 53, z, q, q || ok, q);
    }
    for (int cell = 0; cell < w->columns * w->rows; cell++) {
        int x = l + 39 + (cell % w->columns) * WIDTH_STEP,
            y = t + 39 + (cell / w->columns) * WIDTH_STEP;
        int mask = exitsAt(p, i, cell);
        Color c = (copper & (1u << cell)) ? BRASS : (reed & (1u << cell)) ? TEAL : 0x7d5260;
        if (mask) {
            wheel(x, y, mask, c, b->cell == cell, cell == tip);
            if (TOUCH_UI) {
                char name[84];
                snprintf(name,sizeof name,"Turn pipe in row %d, column %d",cell/w->columns+1,
                         cell%w->columns+1);
                touchCell(x-37,y-37,74,74,TOUCH_VALVE,cell,A);
                touchName(name);
                touchStatus(cell==tip ? "Turn this pipe" : "",cell==b->cell);
            }
        } else
            icon(x - 20, y - 20, 40, I_LEAF, 0x355167);
    }
    if (ready)
        label(-320, 359, 0, TEAL, "%s", TOUCH_UI ? "All connected!" : "All connected!   X   Listen");
    else if (tip >= 0) {
        int turns = valveTurns(p, i, tip);
        label(-320, 359, 0, GOLD, "Star   /   Turn %d %s to the right", turns,
              turns == 1 ? "time" : "times");
    } else if (b->wait) {
        label(-320, 359, 0, RUST, "%s",
              sent ? "The call got through. Check the squares."
                   : "The note stopped. Follow the bright pipe.");
    } else
        label(-320, 359, 0, MUTED, TOUCH_UI ? "Tap pipes to turn them. Follow the light." : "Follow the light from the arrow.");
    if (TOUCH_UI)
        label(-320,400,0,CREAM,"X   %s",ready ? "Listen" : "Test");
    else
        label(-320, 400, 0, CREAM, "D-pad   Move      A   Turn      X   Test");
    label(-320, 430, 0, TEAL, "Y   %s      B   Leave and keep turns",
          b->help ? "Hide hint" : "Hint");
}

static void punches(int y, const Switchboard *b, bool answer) {
    rect(179, y - 32, 282, 66, INK, 255);
    rect(182, y - 29, 276, 60, answer ? 0xe6c692 : 0x34435c, 255);
    for (int i = 0; i < 3; i++) {
        int x = 234 + i * 86;
        bool silent = i >= b->length || (answer && b->wait > 48 - 18 * i);
        Color c = answer ? INK : TEAL;
        if (i)
            rect(x - 44, y - 24, 2, 48, 0x815442, 200);
        if (silent) {
            rect(x - 11, y - 1, 22, 3, answer ? INK : GOLD, 210);
        } else if (b->tune & (1 << i)) {
            inkFace((Point){x - 13, y + 1}, (Point){x, y - 16}, (Point){x + 13, y + 1}, c, 255);
            label(-x, y + 1, 0, c, "High");
        } else {
            label(-x, y - 22, 0, c, "Low");
            rect(x - 13, y + 5, 26, 9, c, 255);
        }
    }
}
static void receipt(const Game *g) {
    const Switchboard *b = &g->board;
    bool copy = b->mode == PUNCHED;
    icon(295, 69, 50, I_CROWN, BRASS);
    if (copy) {
        label(-320, 119, 0, CREAM, "I sent   /   NO");
        punches(178, b, false);
        label(-320, 222, 0, CREAM, "The crown stamped   /   %s", b->wait > 12 ? "..." : "YES");
        punches(281, b, true);
        if (!b->wait) {
            label(-320, 344, 0, GOLD, "My own three marks! It changed the answer.");
            label(-320, 380, 0, CREAM, "A second line runs under the stamp.");
            label(-320, 424, 0, TEAL, "A   Follow it       B   Leave");
        }
    } else {
        label(-320, 133, 0, GOLD, "May we take one hour from this house?");
        label(-320, 177, 0, CREAM, "Answer NO. Sign it with any three knocks.");
        punches(252, b, false);
        if (TOUCH_UI) {
            touchButton(112,315,204,66,"Low knock",LEFT);
            touchButton(324,315,204,66,"High knock",RIGHT);
            label(-320,424,0,TEAL,"A   Send refusal");
        } else {
            label(-320, 318, 0, TEAL, "Left   Low knock        Right   High knock");
            label(-320, 370, 0, b->length == 3 ? GOLD : MUTED, "A   Send refusal");
        }
        label(-320, 424, 0, CREAM, "X   Clear        B   Leave");
    }
}
static void chooseCall(const Game *g) {
    bool hot = g->board.meal;
    icon(292, 85, 56, I_BELL, TEAL);
    label(-320, 169, 0, CREAM, "Water sloshes against a hull. Somebody whistles.");
    label(-320, 203, 0, GOLD, "What will you say?");
    rect(103, 262 + 56 * hot, 434, 44, SELECTED, 255);
    rect(103, 262 + 56 * hot, 6, 44, GOLD, 255);
    label(-320, 272, 0, hot ? CREAM : GOLD, "Do you hear a great bell?");
    label(-320, 328, 0, hot ? GOLD : CREAM, "Your supper's getting cold!");
    label(-320, 424, 0, TEAL, "Up / Down   Choose      A   Call      B   Back");
}
void switchPanel(const Game *g) {
    const Switchboard *b = &g->board;
    rect(0, 0, 640, 480, INK, 113);
    panel(20, 13, 600, 454);
    label(-320, 27, 1, GOLD, "%s", boughLines[b->station].name);
    icon(48, 30, 26, I_BELL, BRONZE);
    icon(566, 30, 26, I_LEAF, TEAL);
    if (b->mode == TURN_VALVES)
        wiringPanel(g);
    else if (b->mode == CHOOSE_CALL)
        chooseCall(g);
    else
        receipt(g);
}
