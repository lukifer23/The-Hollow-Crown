#include "interface.h"
#include "roadtime.h"

enum {
    NIGHT_PAPER = 0x1b2941, PINE_INK = 0x24545d, DENIM_INK = 0x426386,
    HIGH_CLOUD = 0xffbd88, ROAD_EDGE = 0x81544a, LIGHT_BRASS = 0xec9a53
};

static void peakInk(int x, int y, int half, int height, Color col) {
    inkFace((Point){x - half, y}, (Point){x, y - height}, (Point){x + half, y}, col, 255);
}

static void surveySky(int x, int y, int high) {
    for (int i = 0; i < 3; ++i) {
        int u = x + (i - 1) * 37;
        int h = high == i ? 55 : 31;
        peakInk(u, y, 35, h, high == i ? TEAL : 0x85abc5);
        inkFace((Point){u, y - h}, (Point){u + 35, y}, (Point){u + 4, y}, DENIM_INK, 255);
        peakInk(u, y - h * 2 / 3, 12, h / 3, CREAM);
    }
}

static void vaneInk(int x, int y, int setting) {
    int side = setting - 1;
    int neck = x + side * 18;
    rect(x - 2, y - 15, 4, 15, RUST, 255);
    rect(x - 49, y - 8, 99, 4, GOLD, 255);
    rect(x - 19, y - 32, 39, 18, CREAM, 255);
    rect(x - 14, y - 21, 29, 10, CREAM, 255);
    rect(neck - 5, y - 49, 11, 30, CREAM, 255);
    rect(neck - 9, y - 55, 19, 15, CREAM, 255);
    rect(neck + 3 * side - 2, y - 52, 4, 4, INK, 255);
    if (side) {
        rect(neck + (side == 1 ? 10 : -23), y - 47, 14, 6, LIGHT_BRASS, 255);
        rect(x + (side == 1 ? -26 : 14), y - 37, 13, 14, CREAM, 255);
        inkFace((Point){x + 60 * side, y - 6}, (Point){x + 45 * side, y - 15},
                (Point){x + 45 * side, y + 3}, GOLD, 255);
    } else
        rect(neck - 7, y - 46, 15, 9, LIGHT_BRASS, 255);
    rect(x - 10, y - 30, 20, 10, 0x9ecacf, 255);
}

static void postBellInk(int x, int y, int setting) {
    int off = (setting - 1) * 26;
    rect(x - 4, y - 55, 8, 13, GOLD, 255);
    rect(x - 13, y - 48, 26, 18, GOLD, 255);
    rect(x - 21, y - 42, 42, 23, GOLD, 255);
    rect(x - 14, y - 42, 7, 20, CREAM, 255);
    rect(x - 24, y - 26, 49, 8, LIGHT_BRASS, 255);
    for (int i = 0; i < 12; ++i)
        rect(x - 3 + (off * i) / 11, y - 18 + i, 6, 6, GOLD, 255);
    rect(x + off - 6, y - 10, 13, 11, CREAM, 255);
    rect(x - 30, y - 21, 61, 6, GOLD, 255);
}

static void oldChart(int y) {
    rect(42, y, 556, 98, DENIM_INK, 255);
    for (int i = 0; i < 6; ++i)
        rect(42, y + 45 + 7 * i, 556, 7, HIGH_CLOUD, 30 + 39 * i);
    for (int i = 0; i < 4; ++i) {
        int u = 122 + i * 102 + (i % 2) * 39;
        int v = y + 8 + (i * 13) % 19;
        rect(u, v, 42, 4, CREAM, 182);
        rect(u + 13, v - 4, 18, 5, CREAM, 182);
    }
    surveySky(320, y + 68, trueSky(1));
    for (int i = 0; i < 12; ++i)
        peakInk(67 + 46 * i, y + 84, 25, 12 + i * 13 % 22, PINE_INK);
    rect(42, y + 82, 556, 16, PINE_INK, 255);
    for (int i = 0; i < 23; ++i)
        rect(59 + 23 * i, y + 87, 16, 3, GOLD, 255);
    for (int side = -1; side <= 1; side += 2) {
        int x = 320 + side * 191;
        rect(x - 6, y + 53, 12, 32, ROAD_EDGE, 255);
        rect(x - 26, y + 73, 52, 13, NIGHT_PAPER, 255);
        if (side < 0)
            vaneInk(x, y + 62, trueSky(0));
        else
            postBellInk(x, y + 62, trueSky(2));
    }
}

static void roadKeys(const char *keys) {
    rect(35, 411, 570, 2, DENIM_INK, 255);
    label(-320, 425, 0, GOLD, "%s", keys);
}

static void optionInk(int y, int symbol, bool pick, const char *name, const char *line) {
    rect(43, y, 554, 76, pick ? GOLD : DENIM_INK, 255);
    rect(47, y + 4, 546, 68, pick ? SELECTED : NIGHT_PAPER, 255);
    if (pick)
        label(57, y + 21, 0, GOLD, ">");
    icon(78, y + 19, 39, symbol, pick ? GOLD : MUTED);
    label(133, y + 9, 0, pick ? GOLD : TEAL, "%s", name);
    label(133, y + 38, 0, CREAM, "%s", line);
    if (TOUCH_UI) {
        touchCell(43,y,554,76,TOUCH_ROAD,y==317,0);
        touchName(name);
        touchStatus(line,pick);
    }
}

static void glassPanel(const Haul *w) {
    static const char *const legend[3] = {"Goose", "Peak", "Bell"};
    static const char *const spot[3] = {"Left", "Middle", "Right"};
    static const char *const advice[] = {
        "A crank moves this mirror and the next.",
        "Look again. Match the view above.",
        "Try Left on this crank.", "Try Right on this crank.",
        "It fits. Press A to take the map."
    };
    label(-320, 19, 1, GOLD, "Fit the skyline");
    oldChart(66);
    rect(128, 213, 385, 6, LIGHT_BRASS, 255);
    for (int i = 0; i < GLASSES; ++i) {
        bool pick = i == w->row;
        int x = 130 + 190 * i, slot = w->turn[i];
        rect(x - 82, 175, 164, 87, pick ? GOLD : MUTED, 255);
        rect(x - 76, 181, 152, 75, pick ? SELECTED : NIGHT_PAPER, 255);
        if (!i)
            vaneInk(x, 246, slot);
        else if (i == 1)
            surveySky(x, 246, slot);
        else
            postBellInk(x, 246, slot);
        label(-x, 266, 0, pick ? GOLD : CREAM, "%s%s", pick ? "> " : "", legend[i]);
        if (TOUCH_UI) {
            bool matched=slot==trueSky(i);
            label(-x,294,0,matched ? TEAL : CREAM,"%s%s",spot[slot],matched ? ", fits" : "");
            touchCell(x-82,175,164,145,TOUCH_ROAD,i,0);
            touchName(legend[i]);
            char info[40];
            snprintf(info,sizeof info,"%s%s",spot[slot],matched ? ", fits" : "");
            touchStatus(info,pick);
        } else
            label(-x, 294, 0, slot == trueSky(i) ? TEAL : CREAM, "%s%s",
                  spot[slot], slot == trueSky(i) ? "  OK" : "");
    }
    label(-320, 332, 0, GOLD, "%s + %s", legend[w->row], legend[(w->row + 1) % 3]);
    if (TOUCH_UI) {
        label(-320,366,0,CREAM,"%s",w->score==0 ? "Tap a mirror. Turning it also moves the next." :
                          w->score==4 ? "It fits. Tap Fit to take the map." : advice[w->score]);
        roadKeys("Left   Turn left    Right   Turn right    A   Fit    Y   Hint    B   Back");
        return;
    }
    label(-320, 366, 0, CREAM, "%s", advice[w->score]);
    roadKeys("Up / Down   Pick    < >   Turn    A   Fit    Y   Hint    B   Back");
}

static void atPost(const Game *g) {
    const Save *p = &g->p;
    bool east = p->area == BELLWATER;
    label(-320, 23, 1, GOLD, "The Long Way Home");
    oldChart(80);
    if (p->turn & MAIL_COACH) {
        bool night = roadNight(localMinute(p));
        label(-320, 190, 0, CREAM, "%s", night ? "Corin has put the coach to bed." :
                                                         "The day's letters are on board.");
        optionInk(231, I_COMPASS, !g->haul.row, "Walk into Hares' Turn", "Both gates are open.");
        optionInk(317, night ? I_MOON : I_SUN, g->haul.row,
                  east ? "Ride to Brindlewick" : "Ride to Bellwater",
                  night ? "Wait until dawn, then ride for free." : "Five minutes. No fare.");
        roadKeys(TOUCH_UI ? "A   Go      B   Stay" : "Up / Down   Choose      A   Go      B   Stay");
    } else if (p->turn & DRY_WALK) {
        label(-320, 204, 0, TEAL, "Olwen has left a note");
        paragraph("Try the covered walk. It's dry all the way to the other gate now. If you have a trout, we can cook it for you.", 64, 257, 506, CREAM);
        label(-320, 358, 0, GOLD, "Rufus still drives between the inns at night.");
        roadKeys("A   Walk into Hares' Turn      B   Stay");
    } else {
        bool started = p->turn & TURN_HERE;
        label(-320, 196, 0, TEAL, "%s", started ? "Back to Hares' Turn" : "A map in the lining of Rufus's coat");
        paragraph(started ? turnChapter(p)->story :
                  "This used to be the post road. Some of the houses are missing from the map. One of them is mine.      - Olwen",
                  61, 238, 513, CREAM);
        label(-320, 357, 0, GOLD, "%s", started ? turnChapter(p)->task.goal : "Find the table south of the path.");
        roadKeys("A   Walk in      X   Follow this story      B   Stay");
    }
}

static void findWitness(const Game *g) {
    label(-320, 24, 1, GOLD, "A second pair of hands");
    label(-320, 83, 0, TEAL, "Who will hold the map?");
    paragraph("The hares used to measure the road. They stopped at the last gate. We need to go as far as the last door.", 53, 124, 534, CREAM);
    optionInk(231, I_HOME, !g->haul.row, "Olwen   /   Carried the post", "I went on foot. Even in the rain.");
    optionInk(317, I_SUN, g->haul.row, "Corin   /   Drives the coach", "I know it by the sound of the wheels.");
    roadKeys(TOUCH_UI ? "A   Ask      X   Follow      B   Leave" :
                        "Up / Down   Pick      A   Ask      X   Follow      B   Leave");
}

static void postChallenge(const Save *p) {
    label(-320, 23, 1, GOLD, "Swift and Sure");
    label(-320, 80, 0, RUST, "Optional fight   /   North of the gold line");
    icon(81, 135, 52, I_SHIELD, GOLD);
    paragraph("Stand on either light and hold L1. That holds one hare still.", 158, 128, 428, CREAM);
    icon(81, 228, 52, I_BLADE, TEAL);
    paragraph(p->weapon ? "Face the other. Guard its spring. Strike with X as it rests. They swap sides." :
              "Ask Talla in Brindlewick for a weapon. You can come back later.", 158, 212, 427, CREAM);
    label(-320, 330, 0, TEAL, "Walk south across gold to leave the fight.");
    label(-320, 368, 0, CREAM, "%s", turnSurveyed(p->turn) ?
              "Your survey is safe." : "You can set the mirrors instead.");
    roadKeys(!p->weapon ? "A   Leave them asleep      B   Back" :
             p->turn & WOUND_HARES ? "A   Reset the hares      B   Leave" :
                                      "A   Wake both hares      B   Leave");
}

static void twoOffers(const Game *g) {
    unsigned k = g->p.turn;
    bool walk = g->haul.row;
    label(-320, 21, 1, GOLD, "One road to keep");
    if (g->haul.mode == TURN_OFFER) {
        paragraph(k & WITH_OLWEN ?
                  "Olwen taps the last door. 'A coach can bring the doctor. A roof can keep her dry on the way back.'" :
                  "Corin folds the map. 'I could get the glass here by noon. But that roof would help a lot of sore feet.'",
                  50, 88, 540, CREAM);
        label(-320, 196, 0, TEAL, "Both plans open both gates.");
        optionInk(231, I_SUN, !walk, "The public coach", "Free by day. A glass cart. No roof.");
        optionInk(317, I_HOME, walk, "The neighbors' walk", "A roof. A supper pot. No day coach.");
        roadKeys(TOUCH_UI ? "A   Read terms      B   Leave" :
                            "Up / Down   Choose      A   Read terms      B   Leave");
        return;
    }
    oldChart(79);
    label(-320, 201, 0, GOLD, "%s", walk ? "Sign for the covered walk?" : "Sign for the public coach?");
    paragraph(walk ? "Neighbors keep the roof and cook for walkers. The coach needs more height, so it takes the long road." :
                       "Make room for the tall coach and its glass cart. Walkers can use the road but lose the shelter.",
              54, 243, 528, CREAM);
    label(-320, 360, 0, RUST, "This choice lasts. Rufus still drives at night.");
    roadKeys("A   Sign the map      B   Read both offers again");
}

static void lastDoor(const Game *g) {
    const Save *p = &g->p;
    bool walk = p->turn & DRY_WALK;
    label(-320, 22, 1, GOLD, "%s", walk ? "The covered walk" : "The mail coach");
    oldChart(72);
    if (g->haul.score)
        label(-320, 188, 0, TEAL, "Road open   /   +%d XP   /   Witnessed by %s", g->haul.xp, turnHelper(p));
    else
        label(-320, 188, 0, TEAL, "%s", walk ? "No rain on the way home." : "Five minutes from post to post.");
    paragraph(walk ?
              "Olwen takes the first letter to the very last door. She lets herself in. Corin has written to ask if she'd like some supper." :
              "Corin goes on foot from the last stop. He puts a letter through Olwen's door. Inside is a ticket for the very first ride.",
              54, 233, 528, CREAM);
    label(-320, 363, 0, GOLD, "%s", picnicReady(p->picnic) ? "Surveyor   /   Plimsoll, by her own foot" :
                                                             "The smallest signature is a goose print.");
    roadKeys(g->haul.score ? "A   Finish      B   Close" : "A   Close");
}

static void cartMenu(const Save *p) {
    bool walk = p->turn & DRY_WALK;
    label(-320, 21, 1, GOLD, "%s", walk ? "Corin's supper pot" : "Olwen's glass cart");
    icon(139, 116, 84, walk ? I_FISH : I_SPARK, walk ? TEAL : GOLD);
    paragraph(walk ? "One trout. Four coins. I'll do the washing up." :
                     "Right off the coach. If it breaks on the way here I make tiny windows.", 257, 98, 313, CREAM);
    label(-320, 247, 0, GOLD, "%s", walk ? "One trout supper   /   1 trout + 4 coins" : "One sky glass   /   8 coins");
    label(-320, 293, 0, CREAM, "You have %d coins", p->gold);
    if (walk)
        label(-320, 344, 0, TEAL, "River trout   %d     /     Suppers   %d", stock(p, TROUT), stock(p, SUPPER));
    else
        label(-320, 344, 0, TEAL, "Sky glass in your pack   %d", stock(p, SKY_GLASS));
    roadKeys(walk ? "A   Cook one      B   Leave" : "A   Buy one      B   Leave");
}

void turnPanel(const Game *g) {
    panel(12, 9, 616, 462);
    switch (g->haul.mode) {
    case TURN_ENTRY: atPost(g); break;
    case TURN_HELP: findWitness(g); break;
    case TURN_DISKS: glassPanel(&g->haul); break;
    case TURN_FIGHT: postChallenge(&g->p); break;
    case TURN_OFFER:
    case TURN_SEAL: twoOffers(g); break;
    case TURN_OPEN: lastDoor(g); break;
    case TURN_FOOD: cartMenu(&g->p); break;
    }
}
