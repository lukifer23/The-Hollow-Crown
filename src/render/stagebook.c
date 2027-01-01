#include "dungeon.h"
#include "interface.h"
#if defined(DF_IOS_PORT)
#include "DFPanels.h"
#endif

// On the way down there is no breath bar. Give all that space to
// the shore line, the turn through the houses and the current.
static void caption(const char *title) {
    panel(20, 11, 600, 56);
    label(-320, 23, 1, GOLD, "%s", title);
}
static void keys(const char *text) {
    panel(15, 424, 610, 45);
    label(-320, 434, 0, CREAM, "%s", text);
}
static void readBill(const char *title, const char *line, const char *help) {
    caption(title);
    panel(23, 291, 594, 126);
    paragraph(line, 42, 304, 557, CREAM);
    keys(help);
}
static void stageReturn(const char *title, const char *line, const char *action,
                        const char *next, const char *help) {
#if defined(DF_IOS_PORT)
    if (TOUCH_UI) {
        dfStageAfter(title, line, next, action);
        return;
    }
#else
    (void)action;
    (void)next;
#endif
    readBill(title, line, help);
}
static void decision(int row, const char *text, const char *a, const char *b) {
    panel(19, 257, 602, 158);
    paragraph(text, 40, 271, 561, CREAM);
    rect(34 + 288 * row, 356, 282, 43, SELECTED, 255);
    label(-175, 365, 0, !row ? GOLD : CREAM, "%s", a);
    label(-464, 365, 0, row ? GOLD : CREAM, "%s", b);
    keys("Left / Right   Pick      A   Choose      B   Leave");
}
static void looking(const Game *g) {
    const GreenWater *u = &g->green;
    const DiveGoal *t = diveGoals + u->chosen;
    int near = nearDiveGoal(u);
    bool pull = canHook(u) && (g->p.curtain & LIFELINE);
    float dx = t->x - u->x, dz = t->z - u->z;
    panel(13, 9, 406, 72);
    label(27, 18, 0, GOLD, "%s   /   %d m", t->name, (int)t->depth);
    label(27, 46, 0, CREAM, "Here   %.1f m     %s", u->depth,
          u->depth > t->depth + .91f   ? (TOUCH_UI ? "Rise" : "L1   Rise")
          : u->depth < t->depth - .91f ? (TOUCH_UI ? "Sink" : "R1   Sink")
                                       : "Level");
    // Scale and direction never depend on camera distance or tint.
    panel(449, 10, 178, 146);
    for (int i = 0; i < ruinCount; i++) {
        const SunkenBlock *b = ruins + i;
        rect(538 + (int)((b->x - b->w) * 7), 105 - (int)((b->z + b->d) * 7), 14 * b->w, 14 * b->d,
             b->top < u->depth + .59f ? 0x7f7881 : SELECTED, 255);
    }
    for (int i = 0; i < DIVE_GOALS; i++) {
        int x = 538 + (int)(7 * diveGoals[i].x), y = 105 - (int)(7 * diveGoals[i].z);
        bool aim = i == u->chosen;
        rect(x - 7, y - 7, 14, 14, aim ? GOLD : TEAL, 255);
        rect(x - 4, y - 4, 8, 8, INK, 255);
        if (aim) {
            rect(x - 1, y - 12, 2, 24, GOLD, 255);
            rect(x - 12, y - 1, 24, 2, GOLD, 255);
        }
    }
    int x = 538 + (int)(7 * u->x), y = 105 - (int)(7 * u->z);
    rect(x - 5, y - 5, 11, 11, INK, 255);
    rect(x - 3, y - 3, 7, 7, CREAM, 255);
    float r = dist(dx, dz);
    if (r > 1.756f) {
        float a = dx / r, b = -dz / r;
        inkFace((Point){x + 18 * a, y + 18 * b}, (Point){x + 8 * a - 5 * b, y + 8 * b + 5 * a},
                (Point){x + 8 * a + 5 * b, y + 8 * b - 5 * a}, CREAM, 255);
    }
    const char *what = NULL;
    if (u->turn)
        what = "Hand over hand";
    else if (near >= 0) {
        if (near == DOWN_SCRIPT)
            what = g->p.curtain & PROMPT_CARD ? "A   Read the card" : "A   Take the paper";
        else if (near == DOWN_WIRE)
            what = g->p.curtain & HAS_SPOOL ? "A   Look in the basket" : "A   Take the wire";
        else
            what = g->p.curtain & LIFELINE ? "A   Down the actors' stair" : "A   Look at the stair";
    } else if (pull)
        what = "A   Catch the hook under the arch";
    else if (greenCurrent(u->z, u->depth) > .021f)
        what = "Current to the right. Rise above 4 m";
    else if (u->hold)
        what = "Swim to the cross and match its depth";
    if (what) {
        panel(71, 367, 498, 45);
        if (TOUCH_UI && !strncmp(what,"A   ",4))
            drawText(-320,377,0,GOLD,what+4,460);
        else label(-320, 377, 0, GOLD, "%s", what);
    }
    keys(TOUCH_UI ? "Hold L1   Rise    Hold R1   Sink    Hold L2   Swift    Y   Find    A   Use    B   Surface" :
                    "L1   Rise    R1   Sink    Y   Find    A   Use    B   Surface");
}
static void thread(const GreenWater *u) {
    caption("A line through the green");
    panel(20, 214, 600, 203);
    label(-320, 226, 0, CREAM, "Take the wire in at the wide end of each eye.");
    int n = u->turn;
    for (int i = 0; i < 4; i++) {
        int x = 113 + 138 * i;
        if (n == i)
            rect(x - 57, 269, 112, 85, SELECTED, 255);
        int f = lacingTurn(i) == LEFT ? -1 : 1;
        if (n == i) {
            touchCell(x-64,269,64,85,TOUCH_ACTION,0,LEFT);
            touchName("Thread from the left");
            touchCell(x,269,64,85,TOUCH_ACTION,0,RIGHT);
            touchName("Thread from the right");
        }
        for (int k = 0; k < 7; k++) {
            int w = 7 - k;
            rect(x + f * (30 - k * 10) - 4, 310 - w * 4, 9, w * 8, i < n ? GOLD : TEAL, 255);
        }
        if (i < n) {
            rect(x - 49, 307, 98, 6, CREAM, 255);
            label(-x, 270, 0, CREAM, "In");
        }
    }
    if (TOUCH_UI) {
        drawText(-320,370,0,GOLD,n==4 ? "All four eyes threaded." :
                 u->message==2 ? "Stuck. Try the other side." :
                 u->message==1 ? (lacingTurn(n)==LEFT ? "Start at the left." : "Start at the right.") :
                 "Tap the wide end of the highlighted eye.",555);
        keys(n==4 ? "A   Tie off the wire    X   Unthread    Y   Help    B   Put down" :
                    "X   Unthread    Y   Help    B   Put down");
        return;
    }
    label(-320, 370, 0, GOLD, "%s",
          n == 4            ? "A   Tie off the wire"
          : u->message == 2 ? "Stuck. Try the other side."
          : u->message == 1
              ? lacingTurn(n) == LEFT ? "Left   /   Start here" : "Right   /   Start here"
              : TOUCH_UI ? "Tap the wide end of the highlighted eye."
              : "Left or Right   /   Start at the wide end");
    keys("X   Unthread     Y   Help     B   Put down");
}
static void board(const Game *g) {
    const GreenWater *d = &g->green;
    unsigned k = g->p.curtain;
    WaterPath p;
    stageWater(k, &p);
    int n = houseRound(k);
    if (n >= 3)
        return;
    panel(12, 12, 616, 395);
    label(36, 29, 1, GOLD, "Shutter %d", n + 1);
    label(261, 38, 0, CREAM, "From the left to the right");
    int ox = 74, oy = 107, w = 78;
    for (int i = 0; i < HOUSE_TILES; i++) {
        int x = ox + w * (i % 4), y = oy + w * (i / 4), valve = -1;
        for (int j = 0; j < ELBOWS; j++)
            if (hingeAt(n, j) == i)
                valve = j;
        if (!p.mask[i]) {
            rect(x - 2, y - 2, 4, 4, SELECTED, 255);
            continue;
        }
        bool moving = valve >= 0, lit = (p.through & (1 << i)) != 0;
        bool selected = valve == d->row;
        rect(x - 37, y - 37, 75, 75, selected ? GOLD : moving ? MUTED : SELECTED, 255);
        rect(x - 32, y - 32, 65, 65, selected ? SELECTED : INK, 255);
        Color c = lit ? TEAL : 0x828298;
        for (int j = 0; j < 4; j++)
            if (p.mask[i] & (1 << j)) {
                int dx = j == 1 ? 1 : j == 3 ? -1 : 0, dy = j == 2 ? 1 : j == 0 ? -1 : 0;
                rect(x - (dx < 0 ? 39 : 8), y - (dy < 0 ? 39 : 8), dx ? 47 : 16, dy ? 47 : 16, c,
                     255);
            }
        if (moving) {
            rect(x - 12, y - 14, 24, 28, selected ? GOLD : INK, 255);
            label(-x, y - 12, 0, selected ? INK : CREAM, "%d", valve + 1);
        }
        if (i == p.hot && d->message == 1)
            label(-(x + 21), y - 31, 0, RUST, "!");
    }
    rect(17, oy + w * (p.source / 4) - 7, 18, 14, TEAL, 255);
    rect(348, oy + w * (p.outlet / 4) - 7, 21, 14, p.works ? GOLD : CREAM, 255);
    label(381, 92, 0, GOLD, "Wheel %d of 5", d->row + 1);
    paragraph(n == 0   ? "The water lights up every pipe it can get through. Join the two ends."
              : n == 1 ? "Turning 1 turns 2 back. Set 1 first, then set 2."
                       : "Turning 1 turns 2 back. Turning 3 turns 4 back.",
              382, 135, 219, CREAM);
    paragraph(p.works           ? "Water all the way! Press A to try it."
              : d->message == 1 ? "Stuck by the ! mark. Try turning a wheel."
              : d->message == 2 ? "X turns this wheel a quarter turn."
                                : "A tests the flow. Select resets this board.",
              382, 285, 216, p.works ? GOLD : TEAL);
    keys("Left / Right   Pick     X   Turn     Y   Hint     B   Leave");
}
static void live(const Game *g) {
    const Singer *s = &g->fin;
    int n = houseRound(g->p.curtain);
    const char *action = s->state == FIN_RISE     ? "Watch the mouth"
                         : s->state == FIN_LASH   ? "Charge on the marked line"
                         : s->state == FIN_DASH   ? "Brace or dodge!"
                         : s->state == FIN_SWEEP  ? "Fan strike inside the ring"
                         : s->state == FIN_DRAG   ? "Current! Shelter behind a post"
                         : s->state == FIN_BREATH ? (TOUCH_UI ? "Breath   /   Cut now" : "Breath   /   X   Cut now")
                         : s->state == FIN_WIN    ? "Free!"
                         : s->exposed             ? (TOUCH_UI ? "Stunned   /   Cut now" : "Stunned   /   X   Cut now")
                                                  : "Clear. Get into position.";
    panel(11, 8, 618, 58);
    for (int i = 0; i < 3; i++) {
        int x = 25 + i * 25;
        rect(x, 24, 18, 22, i < s->lives ? GOLD : SELECTED, 255);
        rect(x + 5, 20, 8, 5, CREAM, 255);
    }
    label(115, 20, 0, CREAM, "Catch %d", n + 1);
    label(243, 20, 0, s->state == FIN_LASH || s->state == FIN_SWEEP ? RUST : GOLD, "%s", action);
    rect(243, 50, 369, 6, SELECTED, 255);
    if (s->length)
        rect(243, 50, 369 * s->age / s->length, 6, TEAL, 255);
    if (s->warning || n == 2 || s->shield || s->grit < 100) {
        panel(15, 377, 610, 40);
        const char *notice = s->warning ? finWarning(s->warning)
                             : n == 2   ? (s->hits ? "One end free" : "Two ends on this chain")
                                        : "Guard";
        label(28, 385, 0, CREAM, "%s", notice);
        rect(502, 392, 108, 14, SELECTED, 255);
        rect(505, 395, s->grit, 8, s->grit > 22 ? TEAL : RUST, 255);
    }
    keys(TOUCH_UI ? "X   Cut     Hold L1   Brace     B   Dodge     Start   Pause" :
                    "X   Cut     L1   Brace     B   Dodge     Start   Pause");
}
void greenPanel(const Game *g) {
    const GreenWater *u = &g->green;
    unsigned k = g->p.curtain;
    int n = houseRound(k);
    switch (u->mode) {
    case HOOD_PAGE:
        readBill("Rill's diving hood",
                 u->message
                     ? "Swim with the stick. Y changes the cross on the chart. L1 takes you up, R1 "
                       "down. Press A when the depth matches. B brings you safely back."
                 : k & GAVE_SHOW ? "The little lamps sing when a boat goes by. Down at the old "
                                   "ticket rail the play is starting again."
                 : k & SAW_STAGE ? "The end of your line runs right into the theatre. Go straight "
                                   "down or swim out to the old roofs."
                 : k & LIFELINE  ? "Pass the chimney on either side. Sink with R1. In the current, "
                                   "press A to catch the hook under the arch."
                 : k & HAS_SPOOL
                     ? "Teasel's spring wire. Run it through the eyes on the brass hood and you'll "
                       "have a line to pull you through the current."
                     : "Rill heard clapping under the nets. Take her hood. There's air all day but "
                       "it needs wire. Dive for some in the old basket shop, or buy it next door.",
                 k & SAW_STAGE   ? "A   Swim    X   Straight down    Y   Help    B   Back"
                 : k & LIFELINE  ? "A   Dive       Y   Help       B   Back"
                 : k & HAS_SPOOL ? "A   Thread the line      Y   Help      B   Back"
                                 : "A   Dive    X   Find the counter    Y   Help    B   Back");
        break;
    case SPOOL_PAGE:
        readBill("Teasel's counter",
                 k & HAS_SPOOL
                     ? "You've got enough. Save the rest for someone else. Take it to the brass "
                       "dome here on the bank."
                     : "Spring wire, seven coins a spool. There's a free one at our old shop. Swim "
                       "left of the red chimney and go down four metres. Take Rill's hood.",
                 k & HAS_SPOOL ? "A   Find the hood     B   Back"
                               : "A   Find the hood     X   Price     B   Back");
        break;
    case SPOOL_CONFIRM: {
        char s[150];
        snprintf(s, sizeof s, "You have %d coins. %s", g->p.gold,
                 g->p.gold < SPOOL_PRICE ? "Save your pennies. The first spool is free if you go "
                                           "down to the shop and fetch it."
                                         : "Take a spool for seven? It's the same wire you can "
                                           "find for free down at the basket shop.");
        readBill("Seven for the wire", s,
                 g->p.gold < SPOOL_PRICE ? "B   Back" : "A   Pay 7 coins       B   Keep my coins");
        break;
    }
    case SPOOL_RECEIPT:
        readBill("A length of spring wire",
                 "Let go with one hand and it twangs like the first note of a song. There's a "
                 "brass eye for each turn on Rill's hood.",
                 "A   Find the hood      B   Back");
        break;
    case THREAD_LINE:
        thread(u);
        break;
    case BELOW_WATER:
        looking(g);
        break;
    case SURFACE_LINE:
        readBill("Back to the bank?",
                 "You keep everything you've found. Next time you start at the top of the rope. "
                 "The brass hood has plenty of air if you'd like to stay.",
                 "A   Back to Osier     B   Keep swimming");
        break;
    case DIVER_FOUND:
        readBill(diveGoals[u->chosen].name,
                 u->chosen == DOWN_SCRIPT
                     ? "A corner of the prompt book. 'Last shutter. Wheel 1 turns 2 back. Wheel 3 "
                       "turns 4 back. Bring two dry socks and a voice like a drain.'"
                 : u->chosen == DOWN_THEATER ? "The stair tries to suck you in. Put a line through "
                                               "the eyes of your hood before you go any further."
                 : u->message ? "An old wicker basket. A coil of spring wire. A little bubble "
                                "comes out of the middle and sings the whole way up."
                              : "No need for another coil. The basket's woven like a little star.",
                 "X   Up to the bank      A   Keep swimming");
        break;
    case STAGE_LANDING:
        readBill("The drowned stage",
                 "You break the surface. There is air under the lake. A patch of carpet. A notice "
                 "on an easel. Someone draws a breath the size of a house.",
                 "A   Step inside");
        break;
    case STAGE_BILL:
        stageReturn("Tonight only",
                 "Every seat one penny except for the river. The curtain pumps the water out. Free "
                 "its three catches. Beware of our singer. She is all brass and teeth.",
                 "Go on", "The red rail or the left wing",
                 "A   Go on     /     The red rail or the left wing");
        break;
    case STAGE_RULES:
#if defined(DF_IOS_PORT)
        if (TOUCH_UI) {
            dfStageChoice(g,"Rattlefin",
                u->message ? "Hold Brace just before impact or duck behind a pillar. Tap Cut when she breathes in or is stunned. Lose three lights and step back."
                : n==0 ? "She's caught in the curtain. Free her with the shutters or follow the pull and tap Cut as she breathes in."
                : n==1 ? "A rush along the line. Get behind a post or brace late. Run in and tap Cut while she's stunned."
                       : "Brace just as the ring fills, or dodge out. Two ends to cut. A clean round earns the singer's badge.",
                "Shutter board","Fight");
            break;
        }
#endif
        caption("Rattlefin    /    Y   How to fight");
        decision(u->row,
                 u->message ? "L1 just before impact. Or duck behind a pillar. X cuts the chain on "
                              "a breath or a stun. Lose three lights and step back."
                 : n == 0 ? "She's caught in the curtain. Work the shutters or follow the pull and "
                            "press X as she breathes in."
                 : n == 1 ? "A rush along the line. Get behind a post or brace late with L1. Run "
                            "in and press X while she's stunned."
                          : "Brace just as the ring fills, or dodge out. Two ends to cut. A clean "
                            "round earns the singer's badge.",
                 "Shutter board", "Fight");
        break;
    case STAGE_PIPES:
#if defined(DF_IOS_PORT)
        if (TOUCH_UI) {
            dfStageBoard(g);
            break;
        }
#endif
        board(g);
        break;
    case STAGE_FIGHT:
        live(g);
        break;
    case STAGE_STOP:
        readBill("Hold the note",
                 "Rattlefin hangs on the last beat. You can leave now. The catches you freed and "
                 "the pipes you turned will stay that way.",
                 "A   Carry on      X   Step back");
        break;
    case STAGE_REST:
        readBill("Three lights out",
                 "The curtain pushes you back onto dry boards. All the catches you opened are "
                 "safe. You can try again or use the shutter board in the left wing.",
                 "A   Try again     X   Mark the board     B   Leave");
        break;
    case STAGE_WIN:
        stageReturn(n == 1   ? "One light"
                 : n == 2 ? "Two lights"
                          : "The actors' stair",
                 n == 1 ? "A step comes out of the wall. Something smaller than your thumb tumbles "
                          "down it. Two catches left. You can switch sides at any time."
                 : n == 2 ? "The steps are turning round. The clapping is slowing down. One knot "
                            "left, with an end on each side."
                 : k & SINGER_BADGE
                     ? "A scale falls into your palm. A singer's badge for a last round without a "
                       "scratch. And there, at the top, one seat facing the wrong way."
                     : "The stair opens. Rattlefin shakes the last chain off her tail. There is a "
                       "single seat at the back of the stage. It faces the door.",
                 "Step down", NULL, "A   Step down");
        break;
    case STAGE_CHAIR: {
        const char *line="'Reserved for the last one in.' One chair facing the door. A little square of "
                         "paper. All the names have washed away.";
#if defined(DF_IOS_PORT)
        if (TOUCH_UI) {
            dfStageChoice(g,"The last seat",line,"Leave it empty","Put my name");
            break;
        }
#endif
        caption("The last seat");
        decision(u->row,line,"Leave it empty","Put my name");
        break;
    }
    case STAGE_BOW:
        stageReturn("On the other side",
                 k & TOOK_SEAT ? "You sit. You can see every way out of the theatre. 'Last one in "
                                 "waits for the last one out.' On the bank, Rill is calling places."
                               : "You turn the paper over. 'Last one in waits for the last one "
                                 "out.' On the bank, Rill is calling places.",
                 k & TOOK_SEAT ? "Stand up" : "Go on", "Go back to the hood",
                 k & TOOK_SEAT ? "A   Stand up     /     Go back to the hood"
                               : "A   Go back to the hood");
        break;
    case STAGE_RILL:
        readBill("Places, please",
                 "Rill has all the boats in a row. The curtain is pumping just enough water to "
                 "make a little fountain. Little Rue holds up three fingers.",
                 "A   Start the show     B   Later");
        break;
    case STAGE_ENCORE:
        readBill(k & SINGER_BADGE ? "Little Rue   /   Singer's badge" : "A play by Little Rue",
                 u->row == 0   ? "'The day the water came, my gran ran back into the school. "
                                 "Everybody was safe on the roof. The rooms were dark.'"
                 : u->row == 1 ? "'She opened the door of every desk. She lifted every little lid. "
                                 "And she said, if anybody's in there, come with me.'"
                 : k & TOOK_SEAT ? "You wait at the door. Rue counts everybody twice. Rattlefin "
                                   "plays three notes, just for you."
                                 : "The chair is empty. Trumpet goes back for it. Rattlefin holds "
                                   "the very last note till they're both out.",
                 u->row == 2 ? "A   Take a bow" : "A   Go on");
        break;
    }
}
