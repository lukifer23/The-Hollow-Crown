#include "trestle.h"
#include "interface.h"
#include <math.h>

static void heading(int sign, const char *title) {
    panel(28, 10, 584, 50);
    icon(46, 21, 26, sign, GOLD);
    label(-320, 18, 1, GOLD, "%s", title);
    icon(568, 21, 26, sign, TEAL);
}
static void keys(const char *words) {
    panel(12, 418, 616, 52);
    label(-320, 431, 0, CREAM, "%s", words);
}
static void page(int sign, const char *title, const char *words, const char *action) {
    heading(sign, title);
    panel(16, 282, 608, 130);
    paragraph(words, 38, 297, 564, CREAM);
    keys(action);
}
static void pick(int row, const char *first, const char *other) {
    for (int i = 0; i < 2; ++i) {
        int x = 22 + i * 303;
        panel(x, 211, 293, 65);
        if (row == i) {
            rect(x + 7, 218, 279, 51, SELECTED, 255);
            icon(x + 16, 232, 22, I_CHECK, GOLD);
        }
        label(-x - 152, 231, 0, i == row ? GOLD : CREAM, "%s", i ? other : first);
    }
}
// A real skiff and a throwing ring in the channel. The ruler directly
// underneath uses the same scale at both tides. Its bracket is a catch.
static void toss(const Game *g) {
    const Save *p = &g->p;
    const Quaybook *s = &g->quay;
    int wind = sideWind(s, p->quay & FLOOD_UP) / PLANK_SPAN;
    int boat = 320 + rowlock(s, 0) * 38 / PLANK_SPAN;
    int radius = (p->tallrain & FAST_KNOT ? 58 : 42) * 38 / PLANK_SPAN;
    int aim = 320 + 38 * s->aim, land = aim + 38 * wind;
    bool vane = p->quay & PENNANT_ON;
    panel(14, 10, 612, 54);
    label(36, 24, 0, GOLD, "Skiff %d of 3", s->lane + 1);
    label(-306, 24, 0, TEAL, "%s", s->hold ? "Held still" : "Moving");
    if (wind)
        label(417, 24, 0, CREAM, "Wind %d %s", wind > 0 ? wind : -wind,
              wind > 0 ? "right" : "left");
    else
        label(417, 24, 0, CREAM, "No wind");
    panel(6, 268, 628, 145);
    int l = boat - radius, r = boat + radius;
    rect(19, 281, 602, 76, DEEP_ESTUARY, 255);
    rect(l, 290, 2 * radius, 12, TEAL, 255);
    rect(l - 4, 287, 5, 19, CREAM, 255);
    rect(r - 1, 287, 5, 19, CREAM, 255);
    if (!s->hold && !s->text) {
        int d = rowlock(s, 1) > rowlock(s, 0) ? 1 : -1;
        int a = boat + d * (radius + 11);
        inkFace((Point){a, 287}, (Point){a, 305}, (Point){a + d * 14, 296}, CREAM, 255);
    }
    for (int i = -6; i <= 6; ++i) {
        int x = 320 + i * 38;
        rect(x - 1, 312, 3, i ? 10 : 15, CREAM, 200);
    }
    inkFace((Point){aim - 11, 349}, (Point){aim + 11, 349}, (Point){aim, 324}, GOLD, 255);
    if (vane || s->text) {
        Color c = s->text > 1 ? RUST : CREAM;
        rect(land - 11, 293, 22, 7, INK, 255);
        rect(land - 3, 286, 6, 21, INK, 255);
        rect(land - 9, 295, 18, 3, c, 255);
        rect(land - 1, 288, 2, 17, c, 255);
    }
    if (s->flight) {
        int n = ROPE_FLIGHT - s->flight;
        float u = n / (float)ROPE_FLIGHT;
        int x = aim + 38 * wind * u;
        rect(x - 5, 320 - 24 * u, 10, 10, INK, 255);
        rect(x - 3, 322 - 24 * u, 6, 6, GOLD, 255);
    }
    const char *advice = s->text == 1   ? "Caught between the posts!"
                         : s->text == 2 ? "Too far left. Try a little to the right."
                         : s->text == 3 ? "Too far right. Try a little to the left."
                         : s->flight    ? "Here it comes!"
                         : vane         ? "Wind tail   +   where your line will fall"
                         : s->hold      ? "One notch per step of wind. Aim upwind."
                                        : "Lead the boat by half a second. Allow for wind.";
    label(-320, 369, 0, s->text > 1 ? RUST : TEAL, "%s", advice);
    keys(s->text == 1 ? "A   Next skiff       B   Leave"
         : s->text    ? "A   Try this one again       B   Leave"
         : s->flight  ? "B   Leave"
         : s->hold    ? "Left / right   Aim    A   Throw    X   Let go    B   Leave"
                      : "Left / right   Aim    A   Throw    X   Hold still    B   Leave");
}
void quayPanel(const Game *g) {
    const Quaybook *s = &g->quay;
    const Save *p = &g->p;
    unsigned k = p->quay;
    bool flood = k & FLOOD_UP, pay = ribbonCost(p) > 0;
    switch (s->mode) {
    case QUAY_OUT:
        page(I_HOME, "Two Doors Down",
             k ? "Back to the docks of Trestle. The houses there have a better view of the sea "
                 "than most of the boats."
               : "A letter from a post runner. 'I have lost the house where I left the names of "
                 "the boatbuilders. Please come to Trestle. Netty.'",
             "A   Sail to Trestle       B   Stay aboard");
        break;
    case QUAY_HOME:
        page(I_COMPASS, "The Long Table",
             "Our tender is waiting. The tide at Trestle will be just as we left it when we come "
             "back.",
             g->p.sleeve & NETTLE_SAILED ? "A  Ship    X  Other shores    B  Stay" : "A   Go aboard       B   Stay");
        break;
    case QUAY_WATCH:
        page(I_BELL, flood ? "High water" : "Low water",
             flood ? "The water laps at the market. A whole flight of steps has gone missing. I "
                     "can ring for the next watch."
                   : "The west steps are dry. The market stands on long, black legs. I can ring "
                     "for the next watch.",
             flood ? "A   Wait for low water    X   Look down    B   Leave"
                   : "A   Wait for high water    X   Look down    B   Leave");
        break;
    case QUAY_CHANGE:
        heading(I_BELL, flood ? "Here comes the tide" : "There goes the tide");
        keys("A   Finish the watch");
        break;
    case QUAY_SHOP:
        page(I_MEND, "A scrap of red",
             pay ? "'Three coins for a length of thread. Or take a bit of old bunting out of the "
                   "bin behind the west steps. Just as good.'"
                 : "Venn pulls a coil of red thread out of a box of buns. 'Madder sent this over "
                   "for her partners. It's yours.'",
             pay ? "A   See price    X   Read note    B   Leave"
                 : "A   Look    X   Read note    B   Leave");
        break;
    case QUAY_PAY:
        page(I_COIN, "One length of thread",
             p->gold < ribbonCost(p)
                 ? "Too few coins. There is free thread in the bin behind the west steps."
             : pay ? "Three coins. You can undo the knot and use the thread again. Or try the free "
                     "bin behind the steps."
                   : "A gift from the bakery. You can undo the knot and use the thread again.",
             p->gold < ribbonCost(p) ? "B   Back to Venn"
             : pay                   ? "A   Pay 3 coins       B   Back"
                                     : "A   Take the gift       B   Back");
        label(-320, 374, 0, GOLD, "In your purse   %d", p->gold);
        break;
    case QUAY_LOFT:
        page(I_MEND, "The rag bin",
             "An old string of flags. The last one says PLEASE HELP YOURSELF in ninety little "
             "stitches.",
             "A   Take free thread       B   Leave");
        break;
    case QUAY_TIE:
        page(I_PIN, "A little experiment",
             s->row ? "Tie a bow to the mooring ring on the landing. Then wait a watch at the bell "
                      "and look for the thread."
                    : "Tie a bow to the handle of the blue door. Then wait a watch at the bell and "
                      "look for the thread.",
             "Left / right   Pick    A   Tie    X   Look    B   Leave");
        pick(s->row, "Blue door", "Iron ring");
        break;
    case QUAY_KNOT: {
        bool here = ribbonSlip(p) == loadedSlip(p);
        page(I_PIN, "A red bow",
             !here ? "The ring stayed put. The door didn't. I can take the thread back and try "
                     "again at the other landing."
                   : "The thread is right here. Wait for the next watch at the tide bell, or take "
                     "the thread back and try again.",
             here ? "A   Untie    X   Look    B   Leave tied" : "A   Untie       B   Leave tied");
        break;
    }
    case QUAY_ROLL:
        page(I_BOOK, "Two doors. One handle.",
             "My red bow! A brass latch inside the door presses against a roll of dry paper. The "
             "end sticks out past the bolt.",
             "A   Take the roll       X   Look       B   Leave");
        break;
    case QUAY_CHOOSE:
    case QUAY_CHECK:
        page(I_PEOPLE, s->mode == QUAY_CHECK ? "Shall we cut the letters?" : "Twenty-three names",
             s->row ? "One name on each oar. One oar is for steering. The name written with a "
                      "toe will have the last word."
                    : "One long name on the prow. Every time a sailor hails the boat, all "
                      "twenty-three will hear their names called.",
             s->mode == QUAY_CHECK ? "A   Carve for good       B   Choose again"
                                   : "Left / right   Pick       A   Read back       B   Leave");
        pick(s->row, "On the prow", "On the oars");
        break;
    case QUAY_LAUNCH:
        page(I_FISH, k & NAME_PROW ? "One very long name" : "All hands",
             k & NAME_PROW ? "The harbor master has to take two breaths to hail her. Try a line to "
                             "three skiffs. A star for three moving catches on the first throw."
                           : "Twenty-three names dip in the water. Try a line to three skiffs. A "
                             "star for three moving catches on the first throw.",
             "X   Throw a line       A   Leave");
        break;
    case QUAY_SEW:
        page(I_MEND, "Venn's wind tail",
             k & PENNANT_ON ? "'I can unpick it and keep it for you. You'll still have to watch "
                              "the skiff. You'll have to judge the wind, too.'"
                            : "Venn holds up a little flag. 'I'll sew this on for free. A cross "
                              "over the water will show where the wind carries your line.'",
             k & PENNANT_ON ? "A   Remove    X   Read note    B   Leave"
                            : "A   Fit wind tail    X   Read note    B   Leave");
        break;
    case QUAY_CAST:
        toss(g);
        break;
    case QUAY_LANDED:
        page(I_CHECK, !s->miss && !s->practice ? "A star for the crew" : "Three safe lines",
             !s->miss && !s->practice
                 ? "Not one wet sleeve. From the smallest skiff comes the sound of two little "
                   "hands clapping."
                 : "The harbor is full of people pulling their boats together. Come back for a "
                   "star with three first throws and no holds.",
             "A   Back to the pier");
        break;
    }
}
