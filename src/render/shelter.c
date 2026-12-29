#include <stdlib.h>
#include "interface.h"

// Across a roof beam, each brass pin has to drop through the full
// column. The notch under the hole remains visible with sound off.
static void brassPin(int x, int y, int length) {
    rect(x - 4, y, 8, length, 0x8e451f, 255);
    rect(x - 3, y, 4, length, GOLD, 255);
    rect(x - 15, y - 4, 30, 10, 0xa44a24, 255);
    rect(x - 15, y - 6, 30, 8, GOLD, 255);
    rect(x - 11, y - 5, 19, 3, CREAM, 255);
}

static void shutter(const Haul *w, int leg) {
    int need = shelterPins(leg, 3), aligned = openPins(w, leg);
    const char *name[] = {"Dinah", "Rufus", "Avis"};
    label(-320, 22, 1, GOLD, "Shelter for %s", name[leg]);
    label(-320, 60, 0, CREAM, "Slide the holes under the gold pins.");
    for (int i = 0; i < 5; ++i) {
        int x = 160 + i * 80;
        if (need & (1 << i)) {
            rect(x - 21, 98, 42, 206, 0x443842, 255);
            brassPin(x, 104, 20);
        }
    }
    for (int row = 0; row < 3; ++row) {
        int y = 153 + 61 * row, holes = shelterHoles(leg, row, w->turn[row]);
        bool pick = row == w->row, ready = aligned & (1 << row);
        rect(116, y - 29, 408, 57, pick ? GOLD : INK, 255);
        rect(121, y - 24, 398, 47, pick ? 0xb66c45 : 0x754736, 255);
        rect(121, y - 24, 398, 4, pick ? 0xedb16b : 0x996645, 255);
        rect(121, y + 19, 398, 4, 0x582d30, 255);
        label(37, y - 15, 1, pick ? GOLD : CREAM, "%d", row + 1);
        if (pick) {
            label(78, y - 16, 1, GOLD, "<");
            label(539, y - 16, 1, GOLD, ">");
        }
        if (ready)
            icon(567, y - 15, 30, I_CHECK, TEAL);
        for (int i = 0; i < 5; ++i) {
            int x = 160 + 80 * i;
            if (holes & (1 << i)) {
                rect(x - 19, y - 16, 38, 34, 0xdd9d60, 255);
                rect(x - 17, y - 16, 34, 31, INK, 255);
                if (need & (1 << i))
                    brassPin(x, y - 6, 19);
            } else if (need & (1 << i)) {
                rect(x - 6, y - 19, 12, 14, INK, 255);
                rect(x - 2, y - 19, 4, 11, GOLD, 255);
                label(-x, y - 8, 0, CREAM, "x");
            } else {
                rect(x - 22, y - 7, 30, 3, 0x633c33, 255);
                rect(x - 11, y + 6, 32, 2, 0xd09256, 255);
            }
        }
    }
    if (aligned == 7)
        label(-320, 318, 0, TEAL, "All three beams fit. Press A to let the cart through.");
    else if (w->score == 2) {
        int n = easyTurn(w, leg, w->row);
        label(-320, 318, 0, GOLD, "Slide beam %d %s %s.", w->row + 1, n > 0 ? "right" : "left",
              abs(n) == 1 ? "once" : "twice");
    } else
        label(-320, 318, 0, w->score ? GOLD : CREAM, "%s", w->score ?
              "A cross stops the pin. Slide a hole under it." : "The holes wrap round at the ends.");
    label(-320, 369, 0, CREAM, "Up / Down   Beam        Left / Right   Slide");
    label(-320, 429, 0, GOLD, "A   Fit pins        Y   Hint        B   Leave");
}

void slatePanel(const Game *g) {
    const Haul *w = &g->haul;
    int leg = cartsHome(g->p.lateCart);
    panel(19, 10, 602, 397);
    panel(19, 419, 602, 46);
    if (w->mode == SHELTER_PINS && leg < NIGHT_CARTS) {
        shutter(w, leg);
        return;
    }
    icon(58, 30, 28, I_STOVE, GOLD);
    icon(555, 30, 28, I_STOVE, GOLD);
    label(-320, 27, 1, GOLD, "Three lamps in the cut");
    label(-320, 86, 0, CREAM, "The last one swings. Avis is waving.");
    label(-320, 118, 0, CREAM, "The gold line marks the start of danger.");
    for (int row = 0; row < 2; ++row) {
        int y = 172 + row * 56;
        bool pick = row == w->row;
        rect(50, y, 540, 47, pick ? SELECTED : INK, 255);
        if (pick)
            rect(50, y, 6, 47, GOLD, 255);
        icon(71, y + 10, 26, row ? I_TEA : I_PEOPLE, pick ? GOLD : MUTED);
        label(118, y + 11, 0, pick ? GOLD : CREAM, "%s", row ? "Ask them to wait" : "Go down to the carts");
    }
    label(-320, 303, 0, TEAL, "%s", w->row ? "They have blankets. Come back when ready."
                                           : "Repair the shelter or fight the patrols.");
    label(-320, 362, 0, CREAM, "Up / Down   Choose");
    label(-320, 429, 0, GOLD, "A   Answer        B   Leave");
}
