#include "interface.h"
#include <stdlib.h>

// Two boards in the March. Every state has a shape and a word as well as a
// colour, so neither needs good colour vision or sound.
enum { WATER_INK = 0x2f7f8e, DEEP_INK = 0x1c4c60, WOOD_INK = 0xb98350, DARK_WOOD = 0x6b4338 };
static void ropesBoard(const Game *g) {
    const TidePanel *t = &g->tide;
    const TideBoard *b = tides + t->board;
    int left = 320 - b->boats * 46, tip = -1, way = 0;
    if (t->help)
        tideTip(b, t->state, &tip, &way);
    label(-320, 60, 0, CREAM, "Bring every deck to its gold mark.");
    rect(52, 88, 536, 164, 0x7fb3b9, 255);
    rect(52, 218, 536, 34, WATER_INK, 255);
    rect(52, 238, 536, 14, DEEP_INK, 255);
    for (int i = 0; i < b->boats; i++) {
        int x = left + 92 * i + 46, mark = 202 - 27 * b->stair[i], y = 202 - (int)(27 * t->deck[i]);
        bool right = boatHeight(t->state, i) == b->stair[i];
        rect(x - 38, 102, 5, 140, DARK_WOOD, 255);
        rect(x + 33, 102, 5, 140, DARK_WOOD, 255);
        for (int h = 0; h < BOAT_HEIGHTS; h++)
            rect(x - 42, 202 - 27 * h + 2, 4, 2, DARK_WOOD, 255);
        // The mark is a pair of pegs. A tick replaces them once the deck is home.
        rect(x - 46, mark, 13, 7, right ? TEAL : GOLD, 255);
        rect(x + 33, mark, 13, 7, right ? TEAL : GOLD, 255);
        inkFace((Point){x - 27, 212}, (Point){x + 27, 212}, (Point){x + 17, 230},
                t->stuck == i ? RUST : 0x9c4b44, 255);
        inkFace((Point){x - 27, 212}, (Point){x + 17, 230}, (Point){x - 17, 230},
                t->stuck == i ? RUST : 0x7d3c3a, 255);
        rect(x - 3, y, 6, 214 - y, DARK_WOOD, 255);
        rect(x - 30, y, 60, 8, t->stuck == i ? RUST : WOOD_INK, 255);
        rect(x - 30, y + 8, 60, 3, DARK_WOOD, 255);
        if (right)
            icon(x - 11, y - 25, 22, I_CHECK, 0x18574f);
        // What the chosen rope will do to this boat if it is hauled in.
        int pull = b->rope[t->rope][i];
        for (int k = 0; k < abs(pull); k++) {
            int c = 262 + 9 * k, s = pull > 0 ? 1 : -1;
            inkFace((Point){x - 11, c + 5 + 6 * s}, (Point){x + 11, c + 5 + 6 * s},
                    (Point){x, c + 5 - 7 * s}, pull > 0 ? GOLD : TEAL, 255);
        }
        if (!pull)
            rect(x - 5, 268, 10, 3, MUTED, 160);
    }
    for (int i = 0; i < b->ropes; i++) {
        int x = 320 - b->ropes * 45 + 90 * i + 45;
        bool on = i == t->rope;
        rect(x - 38, 290, 76, 38, on ? SELECTED : 0x26304c, 255);
        if (on) {
            rect(x - 38, 290, 76, 3, GOLD, 255);
            rect(x - 38, 325, 76, 3, GOLD, 255);
        }
        for (int k = 0; k < 7; k++)
            rect(x - 29 + 8 * k, 295 + (k % 2 ? 3 : 0), 9, 5, on ? 0xe6c98d : 0x8f8068, 255);
        label(-x, 303, 0, on ? CREAM : MUTED, "%d", i + 1);
        if (i == tip)
            icon(x + 18, 283, 22, I_SPARK, RUST);
    }
    if (t->stuck >= 0)
        label(-320, 340, 0, RUST, "Boat %d can't go any %s. Try another rope.", t->stuck + 1,
              boatHeight(t->state, t->stuck) ? "higher" : "lower");
    else if (tip >= 0)
        label(-320, 340, 0, GOLD, "Star   /   Rope %d. %s", tip + 1, way > 0 ? "Haul it in" : "Let it out");
    else
        label(-320, 340, 0, MUTED, "Hauling in moves boats the way the arrows point.");
    label(-320, 374, 0, CREAM, "Left / Right   Rope      Up   Haul in      Down   Let out");
    label(-320, 402, 0, CREAM, "X   Start again");
    label(-320, 430, 0, TEAL, "Y   %s      B   Leave the ropes", t->help ? "Hide hint" : "Hint");
}
// A bar for a long blink and a round dot for a short one.
static void blinkMark(int x, int y, int bit, Color c, float grow) {
    int h = (int)(6 * grow), w = (int)(17 * grow);
    if (bit)
        rect(x - w, y - h, 2 * w, 2 * h, c, 255);
    else
        for (int i = -h; i <= h; i++) {
            int w = (int)sqrtf(h * h - i * i);
            rect(x - w, y + i, 2 * w + 1, 1, c, 255);
        }
}
static void blinks(int x, int y, int word, int slots, Color c, float grow) {
    for (int i = 0; i < slots; i++) {
        int at = x + (int)(44 * grow) * i;
        if (i < blinkCount(word))
            blinkMark(at, y, word >> i & 1, c, grow);
        else
            rect(at - 11, y - 1, 22, 2, 0x5b6a86, 255);
    }
}
static void signalBoard(const Game *g) {
    const SignalPanel *s = &g->blue;
    const BlinkWord *word = blinkWords + blinkRounds[s->round];
    bool lit = blinkLit(word->asked, s->tick);
    label(-320, 58, 0, CREAM, "Find her blinks on the slate. Send the answer beside them.");
    // Her light, then the blinks so far as marks.
    rect(52, 84, 260, 96, 0x18294a, 255);
    rect(56, 88, 252, 88, lit ? 0x3f7fae : 0x203455, 255);
    icon(80, 104, 56, I_TEA, lit ? 0xd6f3ff : 0x5a7ba6);
    int shown = 1, left = s->tick;
    for (int i = 0; i < blinkCount(word->asked) && left >= 0; i++) {
        int bit = word->asked >> i & 1;
        shown = (2 << i) | (shown & ((1 << i) - 1)) | bit << i;
        left -= (bit ? 4 : 2) * BEAT;
    }
    blinks(178, 132, shown, blinkCount(word->asked), 0xbfeaff, 1.1f);
    label(-182, 156, 0, MUTED, "The blue light");
    rect(328, 84, 260, 96, 0x4a3524, 255);
    rect(332, 88, 252, 88, s->flash ? 0xc48a3f : 0x5f452f, 255);
    icon(354, 104, 56, I_LAMP, s->flash ? 0xfff3c4 : GOLD);
    blinks(452, 132, s->sent, blinkCount(word->reply), s->wrong && s->wait ? RUST : GOLD, 1.1f);
    label(-458, 156, 0, MUTED, "Your lamp");
    // The slate, chalked in Pollard's round hand.
    rect(52, 190, 536, 158, 0x8a5b41, 255);
    rect(58, 196, 524, 146, 0x202a38, 255);
    for (int i = 0; i < BLINK_WORDS; i++) {
        int y = 211 + 28 * i;
        bool star = s->errors >= 2 && !g->opt.mode && i == blinkRounds[s->round];
        Color c = star ? GOLD : CREAM;
        blinks(84, y, blinkWords[i].asked, blinkCount(blinkWords[i].asked), 0x9fdcff, .7f);
        label(178, y - 10, 0, c, "%s", blinkWords[i].ask);
        // On Story the star takes the arrow's place after two wrong answers.
        if (star)
            icon(338, y - 11, 22, I_SPARK, RUST);
        else
            inkFace((Point){343, y - 6}, (Point){343, y + 6}, (Point){353, y}, MUTED, 255);
        blinks(378, y, blinkWords[i].reply, blinkCount(blinkWords[i].reply), GOLD, .7f);
        label(462, y - 10, 0, c, "%s", blinkWords[i].answer);
    }
    if (s->wait)
        label(-320, 354, 0, s->wrong ? RUST : TEAL, "%s",
              s->wrong ? "The blue light tips to one side. Not that one."
                       : "The blue light bounces. She understood!");
    else
        label(-320, 354, 0, MUTED, "Message %d of %d.   Dot is short, bar is long.", s->round + 1,
              BLINK_ROUNDS);
    label(-320, 386, 0, CREAM, "A   Short      X   Long      Down   Wipe");
    label(-320, 420, 0, TEAL, "Y   See it again      B   Leave the lamp");
}
void marchPanel(const Game *g) {
    bool ropes = g->page == TIDE_ROPES;
    rect(0, 0, 640, 480, INK, 113);
    panel(20, 13, 600, 454);
    label(-320, 24, 1, GOLD, "%s", ropes ? tides[g->tide.board].name : "The blue light");
    icon(48, 28, 26, ropes ? I_RUSH : I_LAMP, GOLD);
    icon(566, 28, 26, I_TEA, TEAL);
    if (ropes)
        ropesBoard(g);
    else
        signalBoard(g);
}
