#include "interface.h"

static void bevel(int x, int y, int r, Color fill, Color rim) {
    rect(x - r - 2, y - r + 2, 2 * r + 4, 2 * r - 4, rim, 255);
    rect(x - r + 2, y - r - 2, 2 * r - 4, 2 * r + 4, rim, 255);
    rect(x - r, y - r, 2 * r, 2 * r, fill, 255);
}
static void channel(int x, int y, int dx, int dy, int length, int radius, Color color) {
    int left = dx < 0 ? x - length : x, top = dy < 0 ? y - length : y;
    rect(left - radius, top - radius, dx ? length + 2 * radius : 2 * radius,
         dy ? length + 2 * radius : 2 * radius, color, 255);
}
static void elbow(int x, int y, int mask, bool flowing, bool hot, int tick) {
    Color pipe = flowing ? 0x1186a4 : 0x92604b;
    Color light = flowing ? 0x85f7f2 : 0xeeb466;
    bevel(x, y, 31, hot ? 0x3a493e : mask ? 0x2b3c4a : 0x172237, hot ? GOLD : 0x485361);
    if (!mask) {
        for (int j = -1; j <= 1; j += 2)
            for (int k = -1; k <= 1; k += 2)
                rect(x + 17 * j - 2, y + k * 17 - 2, 4, 4, 0x434960, 255);
        return;
    }
    if (hot)
        for (int k = -1; k <= 1; k += 2)
            for (int j = -1; j <= 1; j += 2) {
                rect(x + k * 31 - (k > 0 ? 11 : 0), y + j * 30, 14, 4, 0xffeba9, 255);
                rect(x + k * 30, y + j * 31 - (j > 0 ? 11 : 0), 4, 14, 0xffeba9, 255);
            }
    for (int layer = 0; layer < 3; layer++)
        for (int j = 0; j < 4; j++) {
            if (!(mask & (1 << j)))
                continue;
            int dx = j == 1 ? 1 : j == 3 ? -1 : 0, dy = j == 2 ? 1 : j == 0 ? -1 : 0;
            Color c = layer == 0 ? 0x171d2b : layer == 1 ? pipe : light;
            int r = layer == 0 ? 14 : layer == 1 ? 11 : 5;
            channel(x, y, dx, dy, 36 - r, r, c);
            if (layer == 2 && flowing) {
                int d = 8 + (tick / 3) % 23;
                rect(x + d * dx - 2, y + d * dy - 2, 4, 4, 0xffffff, 240);
            }
        }
    bevel(x, y, 8, flowing ? 0xa5fff2 : 0xd59b52, pipe);
    rect(x - 3, y - 3, 6, 6, flowing ? 0x15a6b5 : 0x724238, 255);
}

void sluicePanel(Game *g) {
    int side = g->sluice.bank;
    int state = side ? g->p.eastPipe : g->p.westPipe;
    Current flow = sendWater(side, state);
    int hot = g->sluice.cursor;
    rect(0, 0, 640, 480, INK, 132);
    panel(19, 19, 602, 442);
    icon(39, 36, 37, I_SPARK, TEAL);
    label(86, 35, 1, GOLD, "%s cistern", side ? "East" : "West");
    label(45, 81, 0, CREAM, "Turn the pipes. Fill %s on the right.",
          side ? "both lamps" : "the lamp");
    rect(44, 116, 551, 2, 0x495a70, 255);
    rect(45, 231, 41, 22, 0x119cc7, 255);
    rect(52, 237, 32, 9, 0x95fffa, 255);
    icon(36, 226, 31, I_SPARK, 0xfbf7cf);
    for (int j = 0; j < PIPE_COUNT; j++) {
        int x = 121 + (j % 4) * 72, y = 170 + (j / 4) * 72;
        int mask = canalCode(side, state, j);
        bool live = flow.connected & (1 << j);
        elbow(x, y, mask, live, j == hot, g->poseTime);
#if defined(__APPLE__)
        if (TOUCH_UI && mask) {
            char name[96];
            snprintf(name,sizeof name,"Turn pipe, row %d, column %d, %s%s%s%s%s",j/4+1,j%4+1,
                     live ? "flowing" : "dry",mask&FACING_N?", up":"",mask&FACING_E?", right":"",
                     mask&FACING_S?", down":"",mask&FACING_W?", left":"");
            touchCell(x-34,y-34,68,68,TOUCH_PIPE,j,A);
            touchName(name);
        }
#endif
        if (outletMask(side) & (1 << j)) {
            bool lit = live && (mask & FACING_E);
            Color c = lit ? TEAL : 0xeaa950;
            rect(x + 36, y - 10, 17, 20, lit ? 0x36d7d5 : 0x935a39, 255);
            icon(x + 46, y - 21, 40, I_LAMP, c);
            if (lit)
                icon(x + 67, y - 29, 19, I_CHECK, TEAL);
        }
    }
    int n = neededTurns(side, state, hot);
    bool clue = g->sluice.clue;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchButton(440,138,155,60,clue ? "Hide hint":"Hint",Y);
        touchButton(440,205,155,60,"Keep + exit",B);
        if (clue) {
            label(-518,288,0,GOLD,"Gold pipe");
            label(-518,316,0,CREAM,"%s",n==1?"Tap once":n==2?"Tap twice":"Tap 3 times");
        } else {
            label(-518,288,0,GOLD,"Gold frame");
            label(-518,316,0,CREAM,"Last turn");
        }
        rect(45,370,550,2,0x495a70,255);
        label(-320,388,0,TEAL,"Tap a pipe to turn it.");
        label(-320,419,0,CREAM,"Water runs through the blue pipes.");
        return;
    }
#endif
    int x = 443;
    label(x, 141, 0, TEAL, "A    Turn");
    label(x, 177, 0, CREAM, "Y    %s", clue ? "Hide hint" : "Hint");
    label(x, 213, 0, CREAM, "B    Keep + exit");
    rect(x, 251, 153, 2, 0x495a70, 255);
    if (clue) {
        label(x, 269, 0, GOLD, "Press A");
        label(x, 298, 0, CREAM, "%s", n == 1 ? "once." : n == 2 ? "twice." : "three times.");
    } else {
        label(x, 269, 0, GOLD, "Gold frame");
        label(x, 298, 0, CREAM, "Selected tile");
    }
    rect(45, 370, 550, 2, 0x495a70, 255);
    label(-320, 388, 0, TEAL, "Move with the stick or arrows");
    label(-320, 419, 0, CREAM, "Water runs through the blue pipes.");
}
void revealPanel(Game *g) {
    rect(0, 0, 640, 32, INK, 255);
    rect(0, 409, 640, 71, INK, 239);
    label(TOUCH_UI?36:-320, TOUCH_UI?432:419, 0, CREAM, "%s",
          g->reveal < 81    ? "The paddle wheel slows to a stop."
          : g->reveal < 164 ? "The river climbs."
                            : "Under the water, a door.");
    if (TOUCH_UI) touchButton(472,415,144,60,"Skip",A);
    else label(-320,448,0,GOLD,"A    Skip");
}
