#include <stdlib.h>
#include "interface.h"

// Thick wood, dark bore. A pearl moves through every connected bend.
// The shape and the moving pearl carry the same information as the tint.
static void dotBore(int x, int y, int radius, Color color) {
    rect(x - radius + 3, y - radius, radius * 2 - 5, radius * 2 + 1, color, 255);
    rect(x - radius, y - radius + 3, radius * 2 + 1, radius * 2 - 5, color, 255);
}
static void elbow(const Haul *w, int id, bool live) {
    const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    int x = 272 + 96 * (id % 2), y = 164 + 96 * (id / 2);
    bool pick = id == w->row;
    rect(x - 47, y - 47, 94, 94, pick ? GOLD : 0x665250, 255);
    rect(x - 42, y - 42, 84, 84, pick ? 0x46321d : INK, 255);
    for (int r = 16; r >= 8; r -= 8) {
        Color c = r > 8 ? 0xdb9461 : live ? TEAL : 0x443036;
        for (int j = 0; j < 2; j++) {
            int n = (w->turn[id] + j) & 3;
            rect(x + (dx[n] < 0 ? -48 : -r), y + (dy[n] < 0 ? -48 : -r),
                 dx[n] ? 48 + r : r * 2 + 1, dy[n] ? 48 + r : r * 2 + 1, c, 255);
        }
        dotBore(x, y, r, c);
    }
    if (live) {
        int clock = w->age % 96, toward = w->turn[id];
        // The four corners are visited from west, south, west and north.
        bool enterFirst = toward == (int[]){2, 3, 3, 0}[id];
        int port = (toward + ((clock < 48) != enterFirst)) & 3;
        int step = abs(clock - 48);
        dotBore(x + dx[port] * step, y + dy[port] * step, 5, CREAM);
    }
    if (pick) {
        int px = x - 41, py = y - 41;
        inkFace((Point){px, py}, (Point){px + 16, py}, (Point){px, py + 16}, CREAM, 255);
    }
}
static void pipePage(const Haul *w) {
    int path = breathPath(w);
    label(-320, 77, 0, CREAM, "Send the wind round to the little bell.");
    label(-139, 146, 0, TEAL, "Wind");
    for (int i = -1; i <= 1; i++) {
        int x = 143 + (w->age / 3 + 11 * i + 39) % 27, y = 260 + 13 * i;
        rect(x - 42, y, 58, 4, i ? 0x8db8dc : CREAM, 255);
    }
    rect(184, 244, 40, 33, 0xdb9461, 255);
    rect(183, 252, 42, 17, TEAL, 255);
    inkFace((Point){162, 245}, (Point){181, 260}, (Point){162, 275}, CREAM, 255);
    for (int i = 0; i < 4; i++)
        elbow(w, i, path & (1 << i));
    rect(416, 244, 41, 33, 0xdb9461, 255);
    rect(416, 252, 42, 17, 0x443036, 255);
    label(-498, 146, 0, GOLD, "Bell");
    dotBore(498, 276, 12, RUST);
    dotBore(498, 236, 29, GOLD);
    rect(469, 234, 59, 37, GOLD, 255);
    rect(458, 263, 81, 10, 0xffbd51, 255);
    rect(475, 234, 8, 25, CREAM, 255);
    label(-320, 326, 0, w->score ? GOLD : TEAL, "%s",
          w->score ? "Start at the arrow. Go up, across and down." :
          path ? "Follow the little white beads." : "Where can the wind get in?");
    label(-320, 375, 0, MUTED, "D-pad   Choose a bend      A   Turn right");
}
void gatePanel(const Game *g) {
    const Haul *w = &g->haul;
    bool pipes = w->mode == BEND_PIPE;
    panel(14, 10, 612, 49);
    label(-320, 18, 1, CREAM, "%s", pipes ? "The wolf in the whistle" : "Eleven white sails");
    panel(14, 64, 612, 355);
    if (pipes)
        pipePage(w);
    else {
        bool sure = w->mode == CHECK_FLOCK;
        label(-320, 90, 0, CREAM, "Which way shall we swing the gate?");
        label(-320, 132, 0, TEAL, "Len will bring the flock back this way.");
        for (int i = 0; i < 2; i++) {
            int y = 200 + i * 51;
            if (i == w->row)
                rect(44, y - 9, 552, 43, SELECTED, 255);
            // Two little landscapes at the ends of the choices. The
            // pointer and the path name stay readable in either colour.
            if (i) {
                for (int j = 0; j < 4; ++j) {
                    int x = 454 + 29 * j;
                    rect(x, y + 16, 24, 3, TEAL, 255);
                    rect(x + 5, y + 21, 17, 2, 0x6bb8d5, 255);
                }
                icon(488, y - 4, 23, I_FISH, CREAM);
                icon(547, y - 4, 21, I_LEAF, GOLD);
            } else {
                for (int j = 0; j < 29; ++j) {
                    int h = j < 10 ? j * 2 : j < 17 ? (17 - j) * 2 : j < 24 ? (j - 17) : (29 - j);
                    rect(454 + 4 * j, y + 21 - h, 4, h + 2, 0x80b880, 255);
                }
                icon(471, y + 1, 16, I_BLOOM, CREAM);
                icon(526, y - 5, 22, I_SUN, GOLD);
            }
            label(66, y, 0, i == w->row ? GOLD : CREAM, "%s   %s", i == w->row ? ">" : " ",
                  i ? "Down to the spring" : "Up to the ridge");
        }
        label(-320, 321, 0, GOLD, "%s", sure ? "Keep this path for the flock?" :
              w->row ? "Water even in the hottest part of the day." : "Fresh grass and a good long view.");
        label(-320, 369, 0, MUTED, "Up / Down   Choose the path");
    }
    panel(14, 427, 612, 43);
    label(-320, 435, 0, TEAL, "%s", pipes ? "Y   Hint       B   Leave" :
          w->mode == CHECK_FLOCK ? "A   Swing gate       B   Leave" : "A   Choose       B   Leave");
}
