#include "dungeon.h"
#include "interface.h"

static const Color silk[] = {GOLD, 0x8bdcff, 0xff9d8b, 0xb9ec85, CREAM};
static const int mark[] = {I_BELL, I_BLOOM, I_FISH, I_LEAF, I_HOME};
static const char *const shores[] = {"Tallrain", "Sundrift", "Trestle", "Farstep", "Saltwake"};
static const char *const hems[] = {"Nettle's sample", "The shore end", "The ship end"};
static const char *const names[] = {"Pinda", "Tavi", "Netty", "Hester"};
static const char *const cordNames[] = {"bell", "flower", "fish", "leaf"};

// A silk-wrapped patch. Thread colours repeat from the timber frame
// to the letters. Shape and the black piping carry the same information.
static void patch(int x, int y, int i) {
    rect(x - 19, y - 16, 38, 33, INK, 255);
    rect(x - 16, y - 19, 32, 39, INK, 255);
    rect(x - 17, y - 14, 34, 29, silk[i], 255);
    rect(x - 14, y - 17, 28, 35, silk[i], 255);
    icon(x - 13, y - 13, 26, mark[i], INK);
}
static void rule(int y) {
    for (int x = 47; x < 594; x += 17)
        rect(x, y, 10, 2, 0xb48354, 228);
}
static void cap(int i, const char *title) {
    panel(26, 10, 588, 55);
    icon(47, 25, 25, i, GOLD);
    icon(568, 25, 25, i, TEAL);
    label(-320, 21, 1, CREAM, "%s", title);
}
static void keys(const char *controls) {
    panel(14, 421, 612, 48);
    label(-320, 432, 0, CREAM, "%s", controls);
}
static void story(int i, const char *title, const char *text, const char *controls) {
    cap(i, title);
    panel(14, 270, 612, 144);
    paragraph(text, 36, 285, 566, CREAM);
    keys(controls);
}
// Each brass link shows both loops. Their matching shape survives
// the night palette and the selected loop still gets its underline.
static void brass(int x, Color c) {
    for (int i = -1; i <= 1; i += 2) {
        int u = x + i * 6, v = 312 + i * 2;
        rect(u - 7, v - 4, 15, 9, c, 255);
        rect(u - 5, v - 6, 11, 13, c, 255);
        rect(u - 4, v - 3, 9, 7, INK, 255);
    }
    rect(x - 5, 311, 11, 3, c, 255);
}
static void helpingHand(int x, int age) {
    int y = 70 + (age / 20 & 1);
    const Color shell = 0xff8a5a;
    rect(x - 11, y - 3, 23, 10, shell, 255);
    rect(x - 8, y + 7, 17, 2, 0xd95641, 255);
    for (int s = -1; s <= 1; s += 2) {
        int claw = x + s * 16, eye = x + s * 6;
        int lift = ((age / 12 + s) & 2) ? 2 : 0;
        rect(eye - 3, y - 9, 7, 7, CREAM, 255);
        rect(eye - 1, y - 7, 3, 4, INK, 255);
        rect(x + 12 * s - 3, y - 1, 7, 4, shell, 255);
        rect(claw - 4, y - 5 - lift, 9, 7, shell, 255);
        rect(claw - 5, y - 10 - lift, 4, 6, shell, 255);
        rect(claw + 2, y - 9 - lift, 4, 5, shell, 255);
        rect(claw - 4, y + 5, 7, 3, shell, 255);
        rect(claw - 2, y + 9, 6, 2, shell, 255);
    }
}
static void sample(const Sleeve *s, int age) {
    const int top = 118, pitch = 52, x = 92, width = 456, step = width / s->count;
    const Color walnut = 0x6b442e, oak = 0xb27d50;
    rect(x - 12, top - 27, width + 24, 212, walnut, 255);
    rect(x - 6, top - 23, width + 12, 203, oak, 255);
    rect(x, top - 19, width, 195, 0x172737, 255);
    for (int i = 0; i < s->count; i++) {
        int left = x + step * i;
        int u = left + step / 2;
        bool pin = s->frame == TIDE_FRAME && i == 2;
        bool tied = s->frame == SHIP_FRAME && (i == 1 || i == 4);
        bool hot = i == s->cursor;
        Color rim = hot ? GOLD : pin || tied ? 0xe4a266 : MUTED;
#if defined(__APPLE__)
        if (TOUCH_UI && !pin) {
            for (int down=0; down<2; ++down) {
                char name[48];
                snprintf(name, sizeof name, "Turn %seye %d %s", tied ? "brass " : "",
                         i+1, down ? "down" : "up");
                touchCell(left, 86+down*121, step, 121, TOUCH_EYE, i, down ? DOWN : UP);
                touchName(name);
            }
        }
#endif
        if (hot) {
            rect(left, top - 24, step, 204, GOLD, 255);
            rect(left + 3, top - 20, step - 6, 197, 0x2e535f, 255);
        } else if (i) {
            rect(left, top - 17, 2, 191, 0x597480, 210);
        }
        rect(u - 7, top - 35, 14, 11, walnut, 255);
        rect(u - 4, top - 34, 8, 8, rim, 255);
        if (pin)
            icon(u - 12, 304, 24, I_LOCK, rim);
        else if (tied)
            brass(u, rim);
        else
            label(-u, 303, 0, rim, "%d", i + 1);
        if (hot) {
            rect(u - 24, 325, 48, 3, rim, 255);
            if (s->miss == -3)
                helpingHand(u, age);
            else
                icon(u - 12, 58, 24, I_PIN, rim);
        }
    }
    for (int i = 0; i < s->count; i++) {
        // Lay the upper strand last. Its outline breaks the other
        // strand at the crossing, even on a monochrome display.
        for (int part = 0; part < 2; part++)
            for (int j = 0; j < PILOT_ENDS; j++) {
                int from = pullCord(s, j, i);
                int to = pullCord(s, j, i + 1);
                if ((to > from) != part)
                    continue;
                int y = top + from * pitch, rise = (to - from) * pitch;
                int xx = x + i * step;
                cordStrip(xx, y - 8, step, rise, 17, INK);
                cordStrip(xx, y - 5, step, rise, 11, silk[j]);
                cordStrip(xx, y - 4, step, rise, 2, 0xfffbeb);
                for (int a = 7 + j * 4; a < step - 3; a += 28)
                    cordStrip(xx + a, y + rise * a / step - 3, 3, 3 * rise / step, 7, 0x784331);
                int lead = age % 156, head = lead * width / 136 - i * step;
                if (s->glow && head >= 0 && head < step && lead < 136) {
                    int v = y + rise * head / step;
                    rect(xx + head - 7, v - 7, 15, 15, INK, 255);
                    rect(xx + head - 5, v - 5, 11, 11, CREAM, 255);
                    rect(xx + head - 2, v - 2, 5, 5, silk[j], 255);
                }
            }
    }
#if defined(__APPLE__)
    // Each column is a rocker. Keep the arrows beside the strands.
    if (TOUCH_UI) for (int i=0; i<s->count; ++i) {
        if (s->frame == TIDE_FRAME && i == 2) continue;
        int u = x + step*i + step/2;
        for (int sign=-1; sign<=1; sign+=2) {
            int y = sign<0 ? 104 : 288;
            inkFace((Point){u-8,y-3*sign}, (Point){u+8,y-3*sign}, (Point){u,y+4*sign},
                    i == s->cursor ? GOLD : CREAM, 245);
        }
    }
#endif
    for (int j = 0; j < PILOT_ENDS; j++) {
        int y = top + j * pitch;
        rect(59, y - 5, 33, 11, silk[j], 255);
        int out = pullCord(s, j, s->count);
        rect(x + width, top + out * pitch - 5, 33, 11, silk[j], 255);
        patch(52, y, j);
        patch(588, y, s->goal[j]);
        if (pullCord(s, s->goal[j], s->count) == j)
            icon(614, y - 10, 20, I_CHECK, TEAL);
        if (s->miss == 1 + j)
            icon(6, y - 11, 22, I_PIN, GOLD);
    }
}
static void weaving(const Game *g) {
    const Sleeve *s = &g->hem.frame;
    panel(6, 6, 628, 468);
    label(30, 18, 1, GOLD, "%s", hems[s->frame]);
    label(344, 23, 0, CREAM, "Turns %d    Fewest %d", s->turns, s->best);
    rule(55);
    sample(s, g->hem.age);
    if (s->miss > 0)
        label(-320, 337, 0, RUST, "Trace the %s. It ends at the %s.", cordNames[s->miss - 1],
              cordNames[s->goal[pullCord(s, s->miss - 1, s->count)]]);
    else if (s->miss == -3)
        label(-320, 337, 0, TEAL, "Knot turned this one. Mind your fingers.");
    else if (s->miss == -2)
        label(-320, 337, 0, TEAL, "All four match. Try A.");
    else if (s->hint)
        label(-320, 337, 0, GOLD, "Turn this eye %s once.", s->hint > 0 ? "down" : "up");
    else
        label(-320, 337, 0, TEAL, "%s",
              s->frame == SHIP_FRAME   ? "The two brass eyes turn together."
              : s->frame == TIDE_FRAME ? "The middle eye is pinned. Work round it."
              : TOUCH_UI               ? "Tap the top or bottom of an eye to turn it."
                                       : "Join matching patches. Follow each cord.");
    rule(372);
    label(-320, 388, 0, CREAM, "Left / Right  Pick      Up / Down  Turn      A  Test");
    label(-320, 426, 0, GOLD, "L  Hint%s%s   X  Reset   B  Help",
          sleeveGlow(&g->p) ? "   R  Light" : "", g->p.calls & KNOT_DONE ? "   Y  Knot" : "");
}

static const char *letter(const Save *p, int who) {
    switch (who) {
    case 0:
        return p->tallrain & CAUGHT_ECHO
                   ? "Dear Nettle, I took the keeper out in our ferry. It rang each time we went "
                     "under a tree. Mum says to ask if you want a go. Bring a hat."
                   : "Dear Nettle, Mum says the wraps kept us off the rocks. Can you teach us to "
                     "tie one without teeth? All the oranges you can eat.";
    case 1:
        return p->sundrift & LAMP_GARDEN
                   ? "Dad and I keep a minute for visitors beneath the lamps. Best come on a dark "
                     "night. Can you still make a fox with your hands?"
                   : "There's a minute of sun in the stripes of the old awning. Dad and I would "
                     "like you to have it. I'll bring the sugar.";
    case 2:
        return p->quay & NAME_OARS
                   ? "Found your name in Plum's book, under Sails. Come see our names. You'll have "
                     "to follow the oars. They go for a row on fine days."
                   : "You know that boat with the very long name? They're out of blue paint. Bring "
                     "a small pot. I know just where to take you.";
    default:
        return p->farstep & HORN_TRAIL
                   ? "Bring a length of your finest cord. Our smallest tree has made a horn of its "
                     "own and would like to wear it round its middle."
                   : "Could you come out and measure a foot? I think it's grown since we left the "
                     "print. I'll lend you my handkerchief.";
    }
}
static void invitation(const Game *g) {
    int i = g->hem.letter;
    cap(I_BOOK, "For the sail maker");
    panel(18, 98, 604, 289);
    patch(63, 137, i);
    label(100, 121, 1, silk[i], "%s  /  %s", names[i], shores[i]);
    label(513, 126, 0, MUTED, "%d / 4", i + 1);
    rule(169);
    paragraph(letter(&g->p, i), 49, 190, 538, CREAM);
    rule(337);
    label(-320, 347, 0, silk[i], "%s",
          (g->p.sleeve & (PINDA_BUTTON << i))      ? "A button stitched to the corner"
          : (g->p.sleeve & (SAILED_TOGETHER << i)) ? "We came together. Ask again about the visit."
                                                   : "An invitation for Nettle");
    keys("Left / Right    Another letter         B    Fold");
}
static void workbox(const Game *g) {
    unsigned k = g->p.sleeve;
    cap(I_MEND, "Nettle's button tin");
    panel(18, 77, 604, 329);
    for (int i = 0; i < FRAMES_TO_SEW; ++i) {
        int y = 94 + 51 * i;
        bool done = (k & (HOME_SLEEVE << i)) != 0;
        if (g->hem.row == i)
            rect(38, y, 564, 46, SELECTED, 255);
        icon(55, y + 10, 26, done ? I_MEND : I_LOCK, done ? GOLD : MUTED);
        label(104, y + 8, 0, done ? CREAM : MUTED, "%s", hems[i]);
        if (k & (NEAT_HEM << i)) {
            label(419, y + 8, 0, GOLD, "Neat hem");
            icon(551, y + 8, 28, I_SPARK, GOLD);
        }
    }
    rule(253);
    for (int i = 0; i < PILOT_ENDS; ++i) {
        int u = 113 + 138 * i;
        patch(u, 292, i);
        label(-u, 320, 0, silk[i], "%s", names[i]);
        if (k & (PINDA_BUTTON << i))
            icon(u + 25, 280, 24, I_CHECK, TEAL);
    }
    label(-320, 366, 0, CREAM, "%s",
          k & FOUR_LETTERS                     ? "All four sewn to Nettle's coat."
          : (k & FOUR_BUTTONS) == FOUR_BUTTONS ? "Show Nettle the four buttons."
          : (k & NETTLE_SAILED)                ? "Sail together. Ask each host for a button."
          : (k & TIDE_SLEEVE)                  ? "Try the galley bell rope, left of the stove."
                                               : "Press X at the tender for the shore end.");
    keys("Up / Down    A  Practice    Y  Letters    B  Leave");
}
static void pickShore(const Game *g) {
    unsigned k = g->p.sleeve;
    cap(I_COMPASS, k & NETTLE_SAILED ? "Other shores" : "Your first passenger");
    panel(20, 82, 600, 322);
    int n = PILOT_ENDS + !!(k & NETTLE_SAILED);
    for (int i = 0; i < n; i++) {
        bool here = i == g->hem.origin;
        int y = 98 + 58 * i;
        if (i == g->hem.row)
            rect(37, y, 566, 55, SELECTED, 255);
        patch(69, y + 26, i);
        label(113, y + 10, 1, here ? MUTED : silk[i], "%s", shores[i]);
        label(384, y + 15, 0, here ? MUTED : CREAM, "%s",
              here                      ? "Here"
              : i == PILOT_ENDS         ? "Home"
              : k & (PINDA_BUTTON << i) ? "Button sewn"
                                        : names[i]);
        if (i < PILOT_ENDS && (k & (SAILED_TOGETHER << i)))
            icon(549, y + 14, 24, I_CHECK, TEAL);
    }
    if (n == PILOT_ENDS)
        label(-320, 350, 0, GOLD, "Nettle wants you to pick the first stop.");
    keys("Up / Down    Pick     A    Look     B    Stay");
}

static const char *passenger(const Save *p, int shore) {
    switch (shore) {
    case 0:
        return p->tallrain & CAUGHT_ECHO
                   ? "The keeper plays one clear note. A sleeve jumps in Nettle's hand. Pinda "
                     "sends a little umbrella with a hole cut for her hat."
                   : "Pinda throws a rope. Nettle misses it by a mile. 'I thought I'd like to see "
                     "what happened.' It lands in a little heap of oranges.";
    case 1:
        return p->sundrift & LAMP_GARDEN
                   ? "The clock misses a beat. Light runs down the rope. 'A whole minute,' says "
                     "Nettle. 'How extravagant.' Tavi has saved her a place."
                   : "Tavi waves a white cloth from the shade. Nettle has been counting the "
                     "stitches in the awning. At the first flower she loses count.";
    case 2:
        return p->quay & NAME_OARS
                   ? "One by one the oars come up out of the water. Someone calls the names as "
                     "they go past. Netty has kept a bench free for two."
                   : "The harbor master is halfway through the name of the boat. Nettle draws "
                     "breath and takes the other half. Netty is applauding.";
    default:
        return p->farstep & HORN_TRAIL
                   ? "A small horn blows inside a pocket. Hester turns it out. A tree the height "
                     "of a thumb is standing on Nettle's toe."
                   : "The pier has grown a row of tiny footprints. Nettle goes ashore with one "
                     "foot inside each. Hester puts a hand out for balance.";
    }
}
static const char *pattern(const Save *p, int frame) {
    if (frame == HOME_FRAME)
        return p->tallrain & CAUGHT_ECHO
                   ? "Pinda sent the echo keeper's pattern. Cross the fish and the leaf. Left or "
                     "Right picks an eye. Down moves its crossing. After the bottom pair it runs "
                     "straight again."
                   : "Pinda sent the pattern for wrapping bells. Cross the bell and the flower. "
                     "Left or Right picks an eye. Down moves its crossing. After the bottom pair "
                     "it runs straight again.";
    if (frame == TIDE_FRAME)
        return p->sundrift & LAMP_GARDEN
                   ? "Tavi drew this by lamplight. A pin holds the middle eye shut. Move the "
                     "others until each thread ends at its own patch. L points to a helpful turn."
                   : "Tavi traced the stripes on the awning. There's a brass pin in the middle "
                     "eye. Work on either side of it. L points to a helpful turn.";
    return p->quay & NAME_OARS
               ? "The oars pull in pairs. So do the two eyes with brass loops. Hester marked the "
                 "far end. Match the four patches and let her hear the bells."
               : "To fit all the names, Netty linked two eyes with brass loops. Turn one and both "
                 "move. Hester marked the far end. Match all four patches.";
}
void sleevePanel(const Game *g) {
    const Crossing *c = &g->hem;
    const Sleeve *s = &c->frame;
    const Save *p = &g->p;
    unsigned k = p->sleeve;
    switch (c->mode) {
    case HEM_OFFER:
        story(I_PACK, "Four invitations",
              k & HOME_SLEEVE ? "Three sleeves, one for each length of rope. Come and try for the "
                                "fewest turns without help. You can start again with X."
                              : "I sewed the sail. I've never seen it from the other side. Only I "
                                "know who is tugging at the line. Help me make a sleeve so anyone "
                                "can read it. Then I could go too.",
              k & HOME_SLEEVE ? "A  Open the tin     Y  Letters     B  Leave"
                              : "A  Try a sample     Y  Letters     B  Leave");
        break;
    case HEM_LETTER:
        invitation(g);
        break;
    case HEM_LOG:
        workbox(g);
        break;
    case HEM_RULE:
        story(I_MEND, hems[s->frame], pattern(p, s->frame), "A  Take the threads      B  Leave");
        break;
    case HEM_TURN:
        weaving(g);
        break;
    case HEM_SAIL:
        story(I_TEA, "A place at the table",
              "Halfway through the soup a bell rings. Nettle starts to get up. The new hand has "
              "already answered it. She tries a spoonful. Still hot.",
              "A  Where shall we go?      B  Another day");
        break;
    case HEM_CHOOSE:
        pickShore(g);
        break;
    case HEM_KNOT:
        story(mark[c->row], shores[c->row],
              c->row == PILOT_ENDS
                  ? "Take the line home to Saltwake? The tender will come back for you."
              : !(k & NETTLE_SAILED)
                  ? "The first place she sees from the other side of the sail. Nettle will "
                    "remember. You can visit every shore together after this."
              : k & (PINDA_BUTTON << c->row)
                  ? "The line pulls gently. There's room for two. Go back for another visit?"
                  : "Take Nettle across. Find your host and ask about the visit. Bring back a "
                    "button for her coat.",
              "A  Sail together      B  Choose again");
        break;
    case HEM_LAND:
        story(mark[c->row], shores[c->row], passenger(p, c->row), "A  Go ashore");
        break;
    case HEM_SET:
        story(I_MEND, !s->helped && s->turns == s->best ? "A neat hem" : "Four clear calls",
              k & NETTLE_SAILED ? "A tug on one end, an answer on the other. You can sail from the "
                                  "bell rope, the tender or any of the landings."
              : k & SHIP_SLEEVE ? "Now for a passenger. Go back to the bell rope in the galley "
                                  "to choose Nettle's first trip."
              : k & TIDE_SLEEVE ? "Both ends answer. Nettle is going aboard. Find the ship's bell "
                                  "rope in the galley, to the left of the stove."
                                : "Try it on the tender. Press X before boarding at the end of the "
                                  "long pier. If you see Bess, ask how to put a light on a thread.",
              "A  Put it away");
        break;
    }
}
