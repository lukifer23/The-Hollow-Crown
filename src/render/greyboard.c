#include "dungeon.h"
#include "interface.h"

static void titlePost(const char *title) {
    panel(19, 10, 602, 53);
    icon(34, 24, 25, I_PACK, GOLD);
    label(-320, 19, 1, CREAM, "%s", title);
    icon(579, 24, 25, I_PACK, TEAL);
}
static void promptPost(const char *words) {
    panel(12, 421, 616, 49);
    label(-320, 432, 0, CREAM, "%s", words);
}
static void newsPost(const char *title, const char *text, const char *keys) {
    titlePost(title);
    panel(12, 279, 616, 136);
    paragraph(text, 34, 291, 572, CREAM);
    promptPost(keys);
}
void greyHUD(const Game *g) {
    const Save *p = &g->p;
    if (p->area == GREY_MILE) {
        int wind = g->grey.wind;
        bool thread = alongThread(g, p->x, p->z);
        bool safe = thread || inShelter(p->x, p->z);
        float away = frontLine(g) - p->z;
        bool coming = wind < 90 || (away > -.73f && away < 15.f);
        if (!coming && !g->grey.thread && !(p->bellows & BOX_OPEN && g->grey.cleanRun))
            return;
        rect(337, 59, 290, 36, INK, 225);
        if (coming) {
            for (int i = 0; i < 3; i++) {
                int height = 9 + i * 6;
                rect(352 + i * 14, 88 - height, 9, height, wind >= 1 + i * 31 ? GOLD : MUTED, 255);
            }
            label(-508, 65, 0, safe ? TEAL : GOLD, "%s",
                  thread      ? "On the thread"
                  : safe      ? "In shelter"
                  : wind < 90 ? "Three knocks"
                              : "Ash coming");
        } else if (g->grey.thread) {
            label(-482, 63, 0, thread ? TEAL : GOLD, "%s",
                  g->grey.spool == BRAZIER ? "To the kettle" : "To the night fire");
            rect(342, 90, 280 * g->grey.thread / NEEDLE_SPAN, 4, TEAL, 255);
        } else
            label(-482, 65, 0, TEAL, "Clean bag");
    } else if (p->area == BELLOWS_HALL || p->area == BIRCH_LOFT) {
        for (int side = 0; side < 2; side++) {
            bool held = feedHeld(p->bellows, side), live = feedOpen(g, side);
            int x = side ? 425 : 213;
            rect(x, 57, 202, 39, INK, 222);
            label(-(x + 101), 61, 0,
                  held   ? GOLD
                  : live ? TEAL
                         : CREAM,
                  "%s   %s", side ? "East" : "West",
                  held   ? "Held"
                  : live ? (side ? "Out" : "In")
                         : "Wait");
            int u = (g->grey.pressure + (side ? 240 : 0)) % 480;
            if (live && !held)
                rect(x + 6, 91, 190 * (228 - u) / 204, 3, TEAL, 255);
        }
    }
}
static void drill(const Game *g) {
    const WoodPost *p = &g->grey;
    bool pause = p->mode == GREY_PAUSE;
    titlePost(pause ? "A moment behind the gate" : "Three shutters");
    panel(12, 69, 616, 346);
    if (!p->advice) {
        label(32, 85, 0, GOLD, "One runs to the hot pan.");
        paragraph("Follow the arrows. Stand in the way. Press L just before it reaches you. A "
                  "strike with X can also turn it aside in mid-run.",
                  32, 121, 569, CREAM);
        label(32, 243, 0, TEAL, "The other follows your footprints.");
        paragraph("When the white forks close, move off them. B dodges. Stop both to shut a "
                  "shutter. Three shutters will bank the fire.",
                  32, 279, 572, CREAM);
    } else {
        label(32, 85, 0, GOLD, "Use what you know");
        const char *s = g->p.weapon == BOW     ? "Hold X to the chime. Release on its run."
                        : g->p.weapon == MAUL  ? "A maul can turn the last crouch."
                        : g->p.weapon == STAFF ? "A staff lets spells rest more quickly."
                                               : "Strike at close range as it runs.";
        label(32, 126, 0, CREAM, "%s", s);
        label(32, 164, 0, CREAM, "Release L to catch a second time.");
        const char *hands[] = {"A   Frost slows the low leap.",
                               "Y   Glow opens the plate at crouch.",
                               "R   Growing catches a low runner."};
        const char *lessons[] = {"A   Learn Frost first", "Y   Learn Glow first",
                                 "R   Learn Growing first"};
        for (int i = 0; i < 3; i++) {
            bool ready = handLearned(g->p.school, i);
            label(32, 214 + i * 36, 0, ready ? TEAL : MUTED, "%s", (ready ? hands[i] : lessons[i])+(TOUCH_UI ? 4 : 0));
        }
        paragraph(g->p.bellows & PASS_FREE ? "Practice only. You keep the road either way."
                                           : "You can leave and mend the screens instead.",
                  32, 337, 569, CREAM);
    }
    promptPost(pause ? "A   Resume     Y   Help     B   Leave"
                     : "A   Begin      Y   Help     B   Leave");
}

static void shutterWatch(const Game *g) {
    const GreyHold *h = &g->grey.hold;
    panel(12, 8, 616, 48);
    label(31, 19, 0, h->stun ? RUST : CREAM, "Hearts   %d", h->lives);
    label(-333, 19, 0, GOLD, "Shutters   %d / 3", h->stage);
    if (!TOUCH_UI) label(477, 19, 0, TEAL, "Start   Pause");
    panel(12, 379, 616, 90);
    const char *cue = packAdvice(g);
    if (h->draw)
        cue = h->draw >= pullTime(bowLimb(&g->p)) ? "Ready. Release as it runs."
                                                  : "Hold X to the chime.";
    else if (h->helper)
        cue = "Bark! The flame changed sides.";
    else if (!cue)
        cue = "L   Catch the low one      B   Dodge";
    if (TOUCH_UI) {
        touchDuel(g,h->draw && !strncmp(cue,"Hold",4) ? "Hold Bow until the chime." : cue,
                  h->cool,g->p.weapon==STAFF ? 146 : 218,h->frost,h->glow,h->root);
        return;
    }
    label(-320, 390, 0, TEAL, "%s", cue);
    label(32, 427, 0, CREAM, g->p.weapon == BOW ? "Hold X   Bow" : "X   Strike");
    unsigned k = g->p.school;
    if (!handLearned(k, 0) && !handLearned(k, 1) && !handLearned(k, 2)) {
        label(249, 427, 0, GOLD, "L   Catch         B   Dodge");
        return;
    }
    const char *types[] = {"A   Frost", "Y   Glow", "R   Growing"};
    for (int j = 0; j < 3; j++) {
        if (!handLearned(k, j))
            continue;
        int x = 178 + 142 * j;
        bool live = j == 0 ? h->frost : j == 1 ? h->glow : h->root;
        label(x, 427, 0, live ? TEAL : h->cool ? MUTED : GOLD, "%s", types[j]);
        if (h->cool)
            rect(x, 455, 108 * h->cool / (g->p.weapon == STAFF ? 146 : 218), 4, RUST, 255);
    }
}

static void liftWeight(const Game *g) {
    const WoodPost *w = &g->grey;
    int east = w->site == MASS_EAST;
    int a = woodWeight(g->p.bellows, east), b = woodWeight(w->preview, east);
    titlePost(east ? "East weight" : "West weight");
    panel(12, 283, 616, 133);
    label(-320, 295, 0, CREAM, "On the rod   %d      <   Try   %d   >", a, b);
    const char *text = w->advice ? (east ? "The right arm of the gauge has one mark."
                                         : "The left arm of the gauge has three marks.")
                       : feedHeld(w->preview, east) ? "The pointer holds. Ride at any time."
                                                    : "The pointer moves. Check the gauge.";
    label(-320, 351, 0, feedHeld(w->preview, east) ? TEAL : GOLD, "%s", text);
    promptPost("A   Set     Y   Look     B   Keep old");
}
static void choosePost(const Game *g) {
    const WoodPost *w = &g->grey;
    bool stamp = w->mode == GREY_STAMP;
    titlePost(stamp ? "Eleven days" : "A coal for the kettle");
    // Leave the eleven dates themselves visible while choosing custody.
    int centre = stamp ? 430 : 320;
    if (stamp)
        panel(235, 106, 392, 293);
    else
        panel(12, 181, 616, 234);
    const char *line =
        stamp ? "A hole each time the kiln sang. Eleven blank days. Who should keep the strip?"
              : "Find a carrier that will keep the coal alive without drawing the martens.";
    paragraph(line, stamp ? 258 : 32, stamp ? 133 : 197, stamp ? 345 : 574, CREAM);
    const char *choices[] = {"Tin scoop", "Iron fist", "Clay jug"};
    const char *types[] = {"Open at the top. Sparks fly.", "A warm lining and a tight lid.",
                           "A full jug of water."};
    const char *answers[] = {"Pellen reads it at every door.", "Winnow puts it up by the oven."};
    label(-centre, stamp ? 250 : 301, 0, GOLD, "<   %s   >",
          stamp ? (w->row ? "Bakery" : "Runners") : choices[w->row]);
    const char *extra = stamp         ? answers[w->row]
                        : !w->advice  ? types[w->row]
                        : w->row == 1 ? "The heat stays inside till you open it."
                        : w->row      ? "The coal would go out."
                                      : "They would follow the sparks.";
    if (stamp)
        paragraph(extra, 258, 309, 345, TEAL);
    else
        label(-centre, 358, 0, w->advice ? GOLD : TEAL, "%s", extra);
    promptPost(stamp ? "Left   Right      A   Send      B   Leave"
                     : "Left   Right       A   Try       B   Leave");
}
void greyPanel(const Game *g) {
    const WoodPost *w = &g->grey;
    switch (w->mode) {
    case GREY_INTRO:
        newsPost("Pellen   /   Last post",
                 "My sister tunes the reeds. I need the kiln record she keeps. Two brass martens "
                 "guard the road. They follow heat. Mend the screens and visit the fire, or take "
                 "the red gate.",
                 "A   I can help       B   Leave");
        break;
    case GREY_FIRE:
    case GREY_STAMP:
        choosePost(g);
        break;
    case GREY_BOARD:
        newsPost("The empty shelter",
                 "A runner has left the kettle full. That spout could whistle the martens right "
                 "off the road. The iron fist is still warm.",
                 "A   Light the fire       B   Wait");
        break;
    case GREY_GATE:
    case GREY_PAUSE:
        drill(g);
        break;
    case GREY_RUN:
        shutterWatch(g);
        break;
    case GREY_LOST:
        newsPost("A wet dispatch",
                 "Pellen hands you a dry bag. Catch the low runner as it reaches you. Step out of "
                 "the white forks. The screens are still there if you'd like another way.",
                 "A   Try again       B   Step out");
        break;
    case GREY_WIN:
        newsPost("The post goes through",
                 w->row == 2 ? "Practice done. The road is open."
                             : "The martens have settled. Follow the flags uphill. Neris keeps the "
                               "kiln reed in tune below the birches.",
                 "A   Back to the road");
        break;
    case GREY_WEIGHT:
        liftWeight(g);
        break;
    case GREY_GAUGE:
        newsPost(
            "Two strokes",
            "Three marks on the left arm, one on the right. Match each weight to its arm and the "
            "lifts will wait for you. Or take the west on the in breath and the east on the out.",
            "A   Close");
        break;
    case GREY_THANKS:
        newsPost("Pellen   /   Eleven days",
                 g->p.bellows & LEFT_LETTER
                     ? "Eleven. They told us it was two. Give me that. I'll take it down to Winnow "
                       "myself. She'll clear a place beside the price of bread."
                     : "Eleven. They told us it was two. I'll read it through every letter slot on "
                       "the hill. Even the ones I have to kneel down for.",
                 g->p.bellows & DRY_SATCHEL ? "A   Take the white ribbon"
                                            : "A   Hand over the bag");
        break;
    }
}
