#include "tallrain.h"
#include <stdlib.h>
#include "interface.h"

static void pennants(const char *s) {
    panel(62, 10, 516, 51);
    for (int i = 0; i < 2; i++) {
        int x = i ? 531 : 81;
        rect(x + 11, 16, 3, 10, PENCIL, 255);
        icon(x, 23, 25, I_BELL, TEAL);
    }
    label(-320, 18, 1, GOLD, "%s", s);
}
static void keys(const char *s) {
    panel(11, 418, 618, 50);
    label(-320, 431, 0, CREAM, "%s", s);
}
static void aside(const char *title, const char *story, const char *buttons) {
    pennants(title);
    panel(16, 280, 608, 132);
    paragraph(story, 39, 295, 562, CREAM);
    keys(buttons);
}

// A continuous double edge still reads as a river in greyscale.
// The head and the foot of a bend stick right through its bamboo strip.
static void stream(int x, int y, int bits, int w, Color ink) {
    if (bits & LINE_LEFT)
        rect(x - 35, y - w, 35 + w, 2 * w, ink, 255);
    if (bits & LINE_RIGHT)
        rect(x - w, y - w, 35 + w, 2 * w, ink, 255);
    if (bits & LINE_UP)
        rect(x - w, y - 31, 2 * w, 31 + w, ink, 255);
    if (bits & LINE_DOWN)
        rect(x - w, y - w, 2 * w, 31 + w, ink, 255);
}
static void bamboo(const Game *g) {
    const Rainbook *r = &g->rain;
    int k = r->place;
    char title[50];
    snprintf(title, sizeof title, "%s bend", bankName(k));
    pennants(title);
    panel(36, 67, 568, 344);
    label(-320, 79, 0, CREAM, "Make one river between the two pins.");
    for (int j = 0; j < 3; j++) {
        int y = 158 + j * 62;
        bool selected = r->row == j;
        bool tug = k && !(g->p.tallrain & FAST_KNOT) && j == r->row + (k == 1 ? 1 : -1);
        if (selected) {
            rect(134, y - 31, 372, 62, GOLD, 255);
            for (int n = 0; n < 2; n++) {
                int x = n ? 533 : 107, dx = n ? 18 : -18;
                inkFace((Point){x, y - 14}, (Point){x + dx, y}, (Point){x, y + 14}, GOLD, 255);
            }
        }
        if (tug)
            icon(79, y - 12, 25, I_RUSH, TEAL);
        // Water frozen on the stair becomes tracing paper. It can
        // show which joins hold, even if the first one is broken.
        if (g->p.tallrain & FROST_STONE) {
            int x = r->tile[j];
            bool joins = j ? (bendCell(r, j - 1, x) & LINE_DOWN) : x == bankPin(k, false);
            if (joins)
                icon(568, y - 12, 24, I_CHECK, TEAL);
        }
        rect(145, y - 29, 350, 58, selected ? 0xffe6a3 : 0xbe8f51, 255);
        for (int i = 0; i < RIVER_SPAN; i++) {
            int x = 180 + i * 70;
            rect(x - 34, y - 28, 2, 56, 0x7a4a28, 111);
            rect(x - 27, y - 22, 31, 3, 0xfff9cb, 128);
            int bits = bendCell(r, j, i);
            stream(x, y, bits, 12, LEDGER_INK);
            stream(x, y, bits, 8, 0x118292);
            stream(x, y, bits, 3, 0xc1fffe);
        }
    }
    for (int j = 0; j < 2; j++) {
        int x = 180 + 70 * bankPin(k, j), y = j ? 321 : 119;
        rect(x - 4, y - 8, 8, 16, CREAM, 255);
        rect(x - 11, y - 6, 22, 12, GOLD, 255);
        rect(x - 6, y - 4, 12, 8, INK, 255);
    }
    label(-320, 337, 0, r->message ? RUST : GOLD, "%s",
          r->message                         ? "A break here. Check both ends of this strip."
          : k && (g->p.tallrain & FAST_KNOT) ? "Mooring knot. One strip rolls at a time."
          : k == 1                           ? "Each strip pulls the one below."
          : k == 2                           ? "Each strip pulls the one above."
                                             : "Keep the water away from both edges.");
    label(-320, 372, 0, TEAL, "Up / Down   Pick a strip     Left / Right   Roll");
    keys("A  Test the river      X  Start over      B  Leave");
}

// Upstrokes, downstrokes, written names and the two actual pitches
// are all taken from the same call. Nobody has to play by ear.
static void phrase(int x, int y, int call, const Rainbook *r) {
    int total = callBeat(call, 2) < 0 ? 2 : 3;
    rect(x - 53, y + 18, 106, 2, MUTED, 180);
    for (int i = 0; i < total; i++) {
        int note = callBeat(call, i);
        int j = x + (i * 2 + 1 - total) * 17, h = y + (note ? 6 : 31);
        bool now = r->blink && r->ear == call && i == (r->blink - 1) / 24;
        if (now)
            rect(j - 14, y - 3, 28, 44, CREAM, 255);
        Color ink = now ? INK : note ? GOLD : TEAL;
        rect(j - 9, h - 5, 18, 10, ink, 255);
        rect(j + (note ? 5 : -9), note ? h : h - 12, 4, 13, ink, 255);
    }
}
static void legend(const Game *g) {
    const Rainbook *r = &g->rain;
    unsigned k = g->p.tallrain;
    pennants(k & FERRY_HOME ? "The new channel" : "Pinda's chart");
    panel(25, 68, 590, 341);
    label(49, 81, 0, TEAL, "Bend");
    label(221, 81, 0, TEAL, "Leave ringing");
    label(474, 81, 0, TEAL, "Other bell");
    for (int i = 0; i < 3; i++) {
        int y = 114 + 64 * i;
        bool found = k & (MOTH_BANK << i);
        if (i == r->place)
            rect(38, y, 564, 60, SELECTED, 255);
        label(52, y + 17, 0, CREAM, "%s", bankName(i));
        if (found) {
            phrase(191, y + 11, i, r);
            label(269, y + 17, 0, GOLD, "%s", bankSound(i));
            label(475, y + 17, 0, TEAL, "%s",
                  k & (MOTH_WRAP << i) ? "Wrapped"
                  : k & NEW_CHANNEL    ? "Silent"
                                       : "Free");
        } else
            label(159, y + 17, 0, MUTED, "Find the bamboo board");
    }
    const char *where[] = {"Left of the jetty, before the first bridge.",
                           "To the right, on the middle bank.",
                           "Left of the grove, beyond both channels."};
    label(-320, 318, 0, GOLD, "%s", where[r->place]);
    label(-320, 361, 0, CREAM, "%s",
          k & FERRY_HOME    ? (k & RINGER_STAR ? "Bell stamp  /  A perfect answer"
                                               : "Try a perfect answer for a bell stamp.")
          : k & NEW_CHANNEL ? "Red scarf! Go to the steps by the landing."
                            : "At the grove wrap the calls missing here.");
    keys(r->back == RAIN_ROPES ? "Up / Down    X  Hear a call    B  Back to bells"
                               : "Up / Down    X  Hear    R  Knots    B  Close");
}
// A paper boat crosses the same five columns as the bamboo chart.
// Show the current by direction, count and words, even with sound off.
static void paperBoat(const Rainbook *r) {
    pennants("The paper ferry");
    int drift = paperDrift(r), dock = paperDock(r);
    int landing = r->pick + drift;
    panel(28, 69, 584, 337);
    label(-320, 82, 0, CREAM, "Start where the water will take you to the flag.");
    for (int i = 0; i < RIVER_SPAN; i++) {
        int x = 124 + 98 * i;
        rect(x - 48, 121, 96, 180, i % 2 ? 0x234c61 : 0x29576a, 255);
        if (i == dock) {
            rect(x - 38, 300, 76, 9, 0xc08c56, 255);
            rect(x - 3, 252, 5, 51, CREAM, 255);
            inkFace((Point){x, 252}, (Point){x + 36, 266}, (Point){x, 278}, GOLD, 255);
        }
        if (i == r->pick) {
            rect(x - 45, 122, 90, 4, GOLD, 255);
            inkFace((Point){x - 33, 150}, (Point){x + 34, 150}, (Point){x, 174}, CREAM, 255);
            inkFace((Point){x - 17, 154}, (Point){x, 128}, (Point){x + 6, 154}, GOLD, 255);
            inkFace((Point){x + 6, 151}, (Point){x, 128}, (Point){x + 18, 151}, 0xa17b39, 255);
        }
        for (int j = 0; j < abs(drift); j++) {
            int a = x + (drift < 0 ? 10 - j * 25 : 0), d = drift < 0 ? -1 : 1;
            inkFace((Point){a - 6 * d, 189}, (Point){a + 12 * d, 203}, (Point){a - 6 * d, 217},
                    TEAL, 255);
        }
        if (r->message && i == landing)
            rect(x - 27, 277, 54, 6, RUST, 255);
    }
    label(-320, 319, 0, GOLD, "%d / 2     %s", r->score + 1,
          drift < 0 ? "Two places left" : "One place right");
    label(-320, 362, 0, r->message ? RUST : TEAL, "%s",
          !r->message      ? "Which place will you set off from?"
          : landing < dock ? "You went too far left. Try again."
                           : "You went too far right. Try again.");
    keys("Left / Right   Move      A  Cross      B  Back");
}
static void knotBook(const Game *g) {
    const Save *p = &g->p;
    const Rainbook *r = &g->rain;
    unsigned k = p->tallrain;
    if (!(k & TIDE_LESSON) && !knotCredit(p)) {
        aside("A lesson in the margin",
              "Pinda has drawn two knots. 'Try my paper ferry first. Land it twice, and I'll show "
              "you how Mum does it. All you need is a little string.'",
              "A  Try the ferry      B  Back");
        return;
    }
    pennants("A lesson in the margin");
    panel(25, 69, 590, 339);
    label(-320, 84, 0, GOLD, "%s",
          k & TIDE_LESSON           ? "Pinda's two knots"
          : p->passage & WATCH_STAR ? "Plum told me about your perfect watch."
                                    : "So you're the one who set the mill going!");
    label(-320, 119, 0, TEAL, "%s",
          k & TIDE_LESSON ? "Change freely. One knot at a time."
                          : "You know currents. Take a length of line.");
    static const char *const names[] = {"Mooring knot", "Slip knot", "Untie the line"};
    int on = k & FAST_KNOT ? 0 : k & SLIP_KNOT ? 1 : 2;
    for (int i = 0; i < 3; i++) {
        int y = 157 + i * 41;
        if (i == r->pick)
            rect(40, y, 560, 40, SELECTED, 255);
        label(64, y + 7, 0, i == r->pick ? GOLD : CREAM, "%s", names[i]);
        if (i == on)
            label(454, y + 7, 0, TEAL, "Now");
    }
    paragraph(r->pick == 0 ? "Roll one bamboo strip at a time. Hold L to stand fast in the current "
                             "on the bell floor. Let go to walk."
              : r->pick == 1 ? "Dodge with the current to strike as soon as you land. Wear plain "
                               "soles and leave the water running."
                             : "Let the bamboo strips turn together again. Move while guarding, "
                               "with the usual rest after a dodge.",
              54, 296, 530, CREAM);
    keys("Up / Down    A  Choose    X  Practice    B  Back");
}
static void ropes(const Game *g) {
    const Rainbook *r = &g->rain;
    unsigned k = g->p.tallrain;
    pennants("Three wrong bells");
    panel(19, 68, 602, 342);
    label(-320, 80, 0, GOLD, "Wrap the bells missing from your chart.");
    for (int i = 0; i < 3; i++) {
        int y = 116 + i * 78;
        label(38, y + 24, 0, i == r->place ? GOLD : MUTED, "%s", bankName(i));
        for (int j = 0; j < 2; j++) {
            int x = 124 + j * 244, call = bellCall(i, j);
            bool keep = bankSign(i) == j, muted = !keep && (k & (MOTH_WRAP << i));
            bool active = i == r->place && j == r->pick;
            rect(x, y, 234, 74, active ? GOLD : LEDGER_INK, 255);
            rect(x + 4, y + 4, 226, 66, active ? SELECTED : INK, 255);
            // Keep a whole line for the longer calls on Ibis bend.
            phrase(x + 117, y + 7, call, r);
            if (muted)
                icon(x + 182, y + 22, 31, I_CHECK, TEAL);
            else if (keep && (k & SAW_BEACON))
                icon(x + 188, y + 13, 24, I_LAMP, GOLD);
            label(-x - 117, y + 47, 0, muted ? TEAL : CREAM, "%s",
                  muted ? "Wrapped" : bankSound(call));
        }
    }
    label(-320, 365, 0, r->message ? RUST : TEAL, "%s",
          r->message == 1   ? "It's on our chart! Leave it free."
          : r->message == 2 ? "One wrapped at this bend. Pick another."
          : k & SAW_BEACON  ? "Keep the three with lamps ringing."
                            : "Up / Down  Bend     Left / Right  Bell");
    keys("Y  Chart    X  Listen    A  Wrap    B  Back");
}

static void onTheFloor(const Game *g) {
    const Tambour *d = &g->drum;
    if (g->rain.mode == RAIN_STOP) {
        aside("Time out",
              "Stay below the shadows. When the brass pad opens, get close and strike. Wait for "
              "the end of his answer, then press L. Your map and tied bells are safe.",
              "A  Continue      B  Step out to the ropes");
        return;
    }
    panel(12, 9, 616, 55);
    icon(28, 24, 24, I_BELL, GOLD);
    label(60, 23, 0, CREAM, "Tambour     %d / 3", d->round + 1);
    for (int i = 0; i < (g->opt.mode ? 3 : 5); i++)
        icon(254 + i * 26, 24, 23, I_HEART, i < d->lives ? RUST : SELECTED);
    label(410, 23, 0, GOLD, "%s",
          d->frost                                                 ? "Ice holds"
          : (g->p.tallrain & FAST_KNOT) && d->guard && drumFlow(d) ? "Tied fast"
          : drumFlow(d) > 0                                        ? "Flow right"
          : drumFlow(d) < 0                                        ? "Flow left"
          : d->roots                                               ? "Roots ready"
          : d->glow                                                ? "Pad lit"
          : g->p.tallrain & SHOES_ON                               ? "Grip on"
                                                                   : "Dry boards");
    if (TOUCH_UI) touchButton(536,14,82,44,"Pause",START);
    else label(548, 23, 0, MUTED, "Start");
    int left = d->length - d->beat;
    int span = echoWindow(g);
    const char *call = "";
    int w = 410;
    bool near = dist(3.18f * drumSide(d) - d->x, drumPlateZ(d) - d->z) <= drumReach(&g->p, d);
    bool bow = g->p.weapon == BOW;
    switch (d->step) {
    case DRUM_LOOK:
        call = d->round ? "Two shadows. Move clear." : "See the shadow? Step aside.";
        break;
    case DRUM_SWEEP:
        call = "B  Dodge the swing";
        break;
    case DRUM_REACH:
        call = !near ? "Closer to the pad"
               : bow ? (d->draw >= pullTime(bowLimb(&g->p)) ? "Release X" : "Hold X to draw")
                     : "X  Strike the brass pad";
        break;
    case DRUM_LIFT:
        call = "Wait for his answer";
        break;
    case DRUM_ECHO:
        call = left <= span ? "L  Catch!"
               : d->guard   ? "Let go. Wait for the mark."
                            : "Press L at the mark";
        break;
    case DRUM_LAND:
        call = "Caught!";
        break;
    case DRUM_RESET:
        call = "Next swing from the other side";
        break;
    }
    panel(13, 385, 614, 87);
    if (TOUCH_UI) {
        if (d->text) call = drumMessage(d);
        else if (d->step == DRUM_ECHO) call = left <= span ? "Guard now!" : "Release Guard. Wait for the teal bar.";
        if (call[0] && call[1] == ' ' && call[2] == ' ') {
            call += 2;
            while (*call == ' ') ++call;
        }
        label(-320,391,0,d->step == DRUM_ECHO && left <= span ? TEAL : GOLD,"%s",call);
    } else label(-320, 391, 0, d->step == DRUM_ECHO && left <= span ? TEAL : GOLD, "%s", call);
    rect(114, 420, w + 2, 10, SELECTED, 255);
    rect(115, 422, w * d->beat / d->length, 6, CREAM, 255);
    if (d->step == DRUM_ECHO) {
        int x = 115 + w * (d->length - span) / d->length;
        rect(x, 418, 525 - x, 14, TEAL, 210);
        rect(x - 2, 415, 5, 20, GOLD, 255);
        rect(114 + w * d->beat / d->length, 418, 5, 15, INK, 255);
    }
    if (TOUCH_UI) {
        label(-320,444,0,CREAM,"B   Dodge   Hold L1   Guard   Hold X   %s%s%s%s",
              bow ? "Draw" : "Strike",
              handLearned(g->p.school, ICE_HAND) ? "   A   Frost" : "",
              handLearned(g->p.school, BRIGHT_HAND) ? "   Y   Glow" : "",
              handLearned(g->p.school, GREEN_HAND) ? "   R   Grow" : "");
        return;
    }
    if (d->text)
        label(-320, 436, 0, CREAM, "%s", drumMessage(d));
    else if (d->step == DRUM_LIFT || d->step == DRUM_ECHO)
        label(-320, 436, 0, CREAM, "Let go of L between catches.");
    else if (d->cool)
        label(-320, 436, 0, CREAM, "Hands ready in %d     B  Dodge   L  Guard",
              (d->cool + 59) / 60);
    else if (handLearned(g->p.school, ICE_HAND) || handLearned(g->p.school, BRIGHT_HAND) ||
             handLearned(g->p.school, GREEN_HAND))
        label(-320, 436, 0, CREAM, "B  Dodge   L  Guard%s%s%s",
              handLearned(g->p.school, ICE_HAND) ? "   A  Frost" : "",
              handLearned(g->p.school, BRIGHT_HAND) ? "   Y  Glow" : "",
              handLearned(g->p.school, GREEN_HAND) ? "   R  Grow" : "");
    else
        label(-320, 436, 0, CREAM, "B  Dodge   L  Guard   Start  Rest or leave");
}
static void pitchPot(const Game *g) {
    char story[238];
    const Rainbook *r = &g->rain;
    const Save *p = &g->p;
    unsigned k = p->tallrain;
    bool on = k & SHOES_ON, made = k & RESIN_SHOES, own = k & POD_FOUND;
    int cost = pitchCost(p);
    switch (r->mode) {
    case RAIN_PAY:
        snprintf(
            story, sizeof story, "One pod costs %d coins%s. You have %d. %s", cost,
            p->partnership ? " with the shop discount" : "", p->gold,
            p->gold < cost
                ? "Too few. There's a free one under the great fig, across both bridges on the "
                  "right."
                : "Or pick one up free by the great fig, at the far right beyond both channels.");
        aside("Rubber from a fig", story,
              p->gold < cost ? "B  Back" : "A  Buy one     B  Keep my coins");
        return;
    case RAIN_BENCH:
        aside(on     ? "Take off the soles?"
              : made ? "Put on the soles?"
                     : "Cut a pair of soles?",
              on ? "Quicker on dry wood. The flood will push you further. You'll keep the soles "
                   "here to put back on for free."
                 : "These grip wet boards on the bell floor. A little slower on dry wood. Keep "
                   "both pairs. Come back here to change for free.",
              made ? "A  Change soles    B  As I was" : "A  Use one pod and fit    B  Leave it");
        return;
    case RAIN_BASKET:
        aside("The great fig",
              own ? "One pod makes a pair of soles. Somebody left two little half moons of rubber "
                    "and a drawing of a very small shoe."
                  : "A dry pod, rattling in its husk. Take it to the walking bench by Pinda. You "
                    "can use the rubber inside to grip the bell floor.",
              k & VINE_PATH ? (own ? "X  Vine to the stair    B  Leave"
                                   : "A  Pick up     X  Vine to stair     B  Leave")
              : own         ? "B  Leave"
                            : "A  Take a pod    B  Leave");
        return;
    }
    if (!own) {
        snprintf(story, sizeof story,
                 "Wet boards? Try rubber soles on the bell floor. Bring a pod from the great fig "
                 "beyond the far right bridge. Or buy one here for %d coins.",
                 cost);
        aside("The walking bench", story, "A  See price     B  Leave");
    } else
        aside("The walking bench",
              made
                  ? on ? "Rubber soles on. They'll grip the wet boards on the bell floor. Slower "
                         "on dry wood."
                       : "Plain soles on. Fast on dry wood. The rubber pair is hanging on your peg."
                  : "You've got a fig pod. Cut the rubber to fit your boots and save the old "
                    "soles. It costs nothing to try.",
              made ? "A  Compare soles     B  Leave" : "A  Try rubber soles     B  Leave");
}

void rainPanel(const Game *g) {
    const Rainbook *r = &g->rain;
    unsigned k = g->p.tallrain;
    switch (r->mode) {
    case RAIN_OUT:
        aside("Tallrain",
              k & MAP_POSTED   ? "A new chart for the bow. It smells very faintly of oranges."
              : k & FERRY_HOME ? "Room here for our map. Pinda has drawn the Long Table with the "
                                 "roof off so you can see who's at supper."
              : k & SAILED_EAST
                  ? "The river is high. We'd better go back and see about that ferry."
                  : "Plum has taken a letter off the end of a fishing line. LAST FERRY OVERDUE. "
                    "Below it is a map of a river, rubbed out all down the middle.",
              k & FERRY_HOME ? (k & MAP_POSTED ? "A  Sail     X  Read chart     B  Stay"
                                               : "A  Sail     X  Post chart     B  Stay")
                             : "A  Sail east     B  Stay aboard");
        break;
    case RAIN_BACK:
        aside("The Long Table",
              "Plum keeps the little boat at the landing. Your chart goes with you. The bells will "
              "stay as you left them.",
              g->p.sleeve & NETTLE_SAILED ? "A  Ship    X  Other shores    B  Stay" : "A  Back aboard     B  Stay ashore");
        break;
    case RAIN_ASK:
        aside("Pinda",
              "I draw the river every morning. Mum says once a year would do. This morning I wore "
              "out two pencils trying to find it.",
              "A  What happened?      B  Later");
        break;
    case RAIN_STORY:
        aside("Two pencils",
              "Last night it went down a different valley. Mum's ferry goes by the bells. Half of "
              "them ring over dry ground now. Can you trace the three bends for her?",
              "A  Take a sheet      B  Later");
        break;
    case RAIN_CHART:
        bamboo(g);
        break;
    case RAIN_LINE:
        pennants("A call over water");
        panel(57, 218, 526, 193);
        label(-320, 232, 0, GOLD, "%s bend", bankName(r->place));
        phrase(320, 273, r->place, r);
        label(-320, 325, 0, CREAM, "%s", bankSound(r->place));
        label(-320, 367, 0, TEAL, "On the chart. Leave this one ringing.");
        keys("X  Listen again      A  Fold up the chart");
        break;
    case RAIN_KNOTS:
        knotBook(g);
        break;
    case RAIN_TRY:
        paperBoat(r);
        break;
    case RAIN_LEGEND:
        legend(g);
        break;
    case RAIN_ROPES:
        ropes(g);
        break;
    case RAIN_GATE:
        if (k & NEW_CHANNEL)
            aside("The keeper",
                  "Tambour taps three times on the floor and bows. A practice bout won't change "
                  "the bells. Answer all three swings without a miss for a stamp.",
                  "X  Practice    Y  Chart    B  Leave");
        else
            aside("The keeper",
                  "He rings for the old channel. Wrap the three wrong bells in cloth, or cross the "
                  "bell floor and catch his answer three times. You can change your mind.",
                  "A  Ropes    X  A bout with Tambour    B  Leave");
        break;
    case RAIN_LISTEN:
        if (!r->pick)
            aside("The bell floor",
                  g->p.weapon == BOW
                      ? "Move out of the shadows. When the pad opens, hold X to draw, then "
                        "release. Wait for the mark at the end of his answer. Press L to catch it."
                      : "Move out of the shadows. When the pad opens, get close and strike with X. "
                        "Wait for the mark at the end of his answer. Press L to catch it.",
                  "Y  More    A  Begin    B  Back");
        else
            aside("The high water",
                  "Dodge with B. Try A to still the flood, Y for a wider opening, R for roots to "
                  "catch a swing. Use hands learned at Osier. Start pauses or lets you leave.",
                  "Y  Back a page    A  Begin    B  Back");
        break;
    case RAIN_MARCH:
    case RAIN_STOP:
        onTheFloor(g);
        break;
    case RAIN_KNOCKED:
        aside("Take five",
              "Tambour picks you up by the collar and sets you down on a dry plank. Try drawing "
              "him to one side. You can always go back to the ropes.",
              "A  Try again    B  Back");
        break;
    case RAIN_REST:
        aside(r->score ? "A bell stamp" : "Three clear notes",
              k & FERRY_HOME
                  ? (r->score
                         ? "A tiny brass mark on the map. The keeper has put your name beside his."
                         : "Tambour sets the bells down very carefully, one by one. The ferry "
                           "stays on its new course.")
                  : "A bell rings downstream. Twice. The second note is nearer. A little square of "
                    "red comes round the corner. Look for the steps east of the landing.",
              "A  Step down");
        break;
    case RAIN_HOME:
        aside("Last boat",
              "A red scarf flies from the ferry roof. Pinda goes straight past her mum and "
              "counts the passengers. Then she comes running back.",
              "A  Catch the rope     B  Wait");
        break;
    case RAIN_POST:
        aside("First oranges",
              "'I shall need a new map,' says Mum. 'Every morning, I think.' She pays for the "
              "first two in oranges. One for Pinda. One for the cook on the Long Table.",
              "A  Keep a copy");
        break;
    case RAIN_COAT:
    case RAIN_PAY:
    case RAIN_BENCH:
    case RAIN_BASKET:
        pitchPot(g);
        break;
    case RAIN_STAIRWAY:
        aside("The water stair",
              r->message == 1
                  ? "An unfamiliar hand. Learn it at Osier. The bridges are open either way."
              : k & VINE_PATH   ? k & FROST_STONE
                                      ? "A vine runs to the great fig. The ice made a clear sheet. "
                                        "Look for ticks beside each good join on the bamboo boards."
                                      : "The vine goes both ways. Freeze the water to make a tracing "
                                        "sheet for the boards."
              : k & FROST_STONE ? "A clear sheet of ice. It marks each good join on the boards. "
                                  "There's a sleeping root underneath."
                                : "A sheet of water runs down three steps, each as wide as a strip "
                                  "on the boards. An old root winds up to the great fig.",
              k & VINE_PATH ? "A  Frost     X  Climb to fig     B  Leave"
                            : "A  Frost     R  Growing     B  Leave");
        break;
    case RAIN_STONE:
        aside("Six little windows",
              r->message == 1 ? "You can learn Glow at Osier. The chart will work even in the dark."
              : k & SAW_BEACON ? "Three lights in the grove. One on each bell to keep ringing. "
                                 "Look for a lamp by the call when you reach the ropes."
                               : "Six pieces of glass. Under three of them you can see clear to "
                                 "the bottom of the river.",
              "Y  Glow     B  Leave");
        break;
    }
}
