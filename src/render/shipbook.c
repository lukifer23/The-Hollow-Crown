#include "dungeon.h"
#include "interface.h"
#include <stdlib.h>

// A gilt edge and a brass screw at each end of the board. Leave the
// middle of the screen clear for the deck, the table and the horizon.
static void brass(const char *title) {
    panel(68, 10, 504, 51);
    icon(83, 23, 24, I_COMPASS, TEAL);
    icon(533, 23, 24, I_COMPASS, TEAL);
    label(-320, 18, 1, GOLD, "%s", title);
}
static void hands(const char *s) {
    panel(10, 418, 620, 50);
    label(-320, 431, 0, CREAM, "%s", s);
}
static void paper(const char *title, const char *s, const char *controls) {
    brass(title);
    panel(18, 283, 604, 129);
    paragraph(s, 40, 297, 560, CREAM);
    hands(controls);
}
static void logbook(const Game *g) {
    const ShipWatch *t = &g->helm;
    const Save *p = &g->p;
    static const char *const from[] = {"Brindlewick", "Bellbough", "Windmere and Blackroot",
                                       "King's Rest", "Old Osier", "Saltwake"};
    static const char *const gift[] = {
        "Talla drove the last rivet. She held the iron while I struck. I can still see the dent "
        "where I very nearly hit her thumb.",
        "Twill spliced the three ropes. Each runs back through the next. He left the bells on. You "
        "can hear the sail go up.",
        "Ama sent apple wood for the table. Wick put a lamp at each end so that everybody's face "
        "would be in the light.",
        "Dab painted a bowl of pears on the underside of the boat. 'Fair's fair,' said Dab. 'The "
        "fish never get to see a picture.'",
        "Rill cut the new ribs. Jory bent them. They stood at either end of each one, whistling "
        "two different tunes.",
        "Nettle sewed the sail. Brim fitted the kitchen. I put in the stair. Nip went down it "
        "backwards, step by step.  /  Plum"};
    brass("The builders' book");
    panel(18, 239, 604, 173);
    label(39, 254, 0, GOLD, "%s", from[t->choice]);
    label(529, 254, 0, MUTED, "%d / 6", t->choice + 1);
    paragraph(gift[t->choice], 39, 291, 560, CREAM);
    hands(p->passage & FIRST_VOYAGE ? "Left / Right    X  Sit down for supper    B  Close"
                                    : "Left / Right       A  Turn page       B  Close");
}
static void supper(const Game *g) {
    const ShipWatch *t = &g->helm;
    const Save *p = &g->p;
    const char *words[][3] = {
        {p->parlors & CRAB_FOUND ? "You found him three times under the buckets. Do you know where "
                                   "I first found Nip? In a boot. Mine."
                                 : "Do you know where I first found Nip? In a boot. Mine. I "
                                   "thought he'd come in out of the rain.",
         "I put him back on the beach. Next morning he was there again. This went on for a week. "
         "It was getting expensive in socks.",
         "Then I found the hole. He was putting little shells in it to keep my foot dry. Here, "
         "Nip. The tail's for you."},
        {"Pass the apples. We used to smell the wind off the orchards long before we saw the "
         "roofs. Cloves meant somebody was home.",
         "When the light came I ran up the steps and looked inland. There were hills behind the "
         "orchard. Two whole hills.",
         "All those years I thought the world ended at my kitchen window."},
        {tradeShare(p, BOWL_TRADE) ? "You know the jar we share at the Second Bowl? First time I "
                                     "put it out, somebody dropped a pea in it."
                                   : "First day at the Second Bowl. I put out a jar for the "
                                     "takings. Somebody dropped a pea in it.",
         "I grew it in a cup. Split the pods with the neighbors. Everyone on the street had peas "
         "that summer.",
         "I still take one out before I cook. Here. Put it by the porthole for the morning. We'll "
         "see if it likes the sea."}};
    static const char *const speaker[] = {"Plum", "Brim", "Brim"};
    char title[70];
    snprintf(title, sizeof title, "%s   /   %s", speaker[t->load], menuAboard(t->load));
    paper(title, words[t->load][t->choice],
          t->choice == 2 ? "A  Clear the table     B  Stand up" : "A  Listen     B  Stand up");
}
static void rigging(const ShipWatch *t) {
    brass("All three flags to the top");
    panel(46, 116, 548, 294);
    int level = t->sign;
    for (int i = 0; i < 3; i++, level /= 3) {
        int x = 161 + 142 * i, y = 241 - 49 * (level % 3);
        bool chosen = i == t->choice;
        if (chosen)
            rect(x - 53, 129, 106, 168, SELECTED, 255);
        for (int j = 0; j < 3; ++j)
            rect(x - 29, 152 + 49 * j, 49, 4, j ? MUTED : GOLD, 226);
        rect(x - 13, 138, 5, 132, CREAM, 255);
        inkFace((Point){x - 8, y - 4}, (Point){x + 38, y + 8}, (Point){x - 8, y + 25},
                level % 3 == 2 ? GOLD : RUST, 255);
        label(-x, 269, 0, chosen ? GOLD : CREAM, "%d", i + 1);
    }
    paragraph("Pull one up and the next goes down. The last pulls on the first. Over the top and "
              "round to the bottom!",
              69, 312, 510, CREAM);
    hands("Left / Right     A  Pull      X  Reset      B  Leave");
}
static void kitchen(const ShipWatch *t) {
    static const char *const names[] = {"Fish", "Apple", "Peas", "Salt", "Cloves"};
    static const int signs[] = {I_FISH, I_BLOOM, I_LEAF, I_SPARK, I_PIN};
    static const char *const tasting[] = {
        "Free from the chest. Try one of each kind.", "One food and one seasoning, please.",
        "Salty apples! Pass me the cloves.", "Poor fish. All I can taste is cloves."};
    brass("Brim's potato soup");
    panel(15, 228, 610, 184);
    label(-201, 242, 0, TEAL, "Food");
    label(-495, 242, 0, TEAL, "Seasoning");
    for (int i = 0; i < SEA_TASTES; i++) {
        int x = 33 + 114 * i + (i >= 3 ? 11 : 0);
        bool in = t->recipe & (1 << i);
        rect(x, 275, 108, 82, i == t->choice ? SELECTED : 0x1c2c44, 255);
        if (in)
            rect(x, 351, 108, 6, GOLD, 255);
        icon(x + 39, 281, 31, in ? I_CHECK : signs[i], in ? GOLD : MUTED);
        label(-x - 54, 318, 0, in ? GOLD : CREAM, "%s", names[i]);
    }
    label(-320, 371, 0, t->until ? RUST : CREAM, "%s", tasting[t->until ? t->error : 0]);
    hands("Left / Right     A  In or out     X  Stir     B  Leave");
}

// Same left and right as the stern view. The rider on the lower rail
// shows exactly where the ship will be when it reaches the two marks.
// Always leave room for the tide and two full turns away from the gate.
static const char *const watches[] = {"First watch", "Round the spit", "On the home tide",
                                      "The night watch"};
static void wheelPanel(const Game *g) {
    const ShipWatch *t = &g->helm;
    if (t->mode == SEA_STOP) {
        paper("Hove to",
              "The tide can wait. Leave the wheel and this watch will start again at the first "
              "pair of buoys. Earlier watches are safe.",
              "A  Carry on      B  Leave the wheel");
        return;
    }
    if (t->mode == SEA_HELM) {
        brass(watches[t->leg]);
        panel(18, 236, 604, 176);
        paragraph("Bring the little ship between the posts. Tap left or right to steer. The tide "
                  "has a hand on the wheel too.",
                  39, 249, 562, CREAM);
        label(-320, 339, 0, GOLD, "%s", t->slow ? "Wait for A at each pair" : "Under way at once");
        label(-320, 373, 0, TEAL, "%s",
              t->leg == 3                    ? "Star for no misses, no help, no waiting."
              : (g->p.passage & BOW_COMPASS) ? "Nip whistles once for left, twice for right."
                                             : "Miss a pair? Try just that pair again.");
        hands("A  Sail        X  Change pace        B  Leave");
        return;
    }
    int n = t->mark, stream = buoyStream(t->leg, n), goal = helmGoal(t);
    int center = buoyCenter(t->leg, n), gap = goal - center;
    bool waiting = t->slow && !t->step;
    panel(10, 10, 269, 52);
    panel(400, 10, 230, 52);
    label(24, 24, 0, CREAM, "%s   %d / 4", watches[t->leg], n + 1);
    if (!stream)
        label(-515, 24, 0, TEAL, "Slack water");
    else
        label(-515, 24, 0, TEAL, "Tide  %d %s", abs(stream), stream < 0 ? "left" : "right");
    panel(14, 329, 612, 83);
    int x = 320 + center * 41, boat = 320 + goal * 41;
    for (int i = -6; i <= 6; ++i) {
        int u = 320 + i * 41;
        rect(u - 2, 354, 5, 9, MUTED, 255);
    }
    for (int a = -1; a <= 1; a += 2) {
        int u = x + a * 23;
        rect(u - 3, 339, 6, 39, GOLD, 255);
        inkFace((Point){u, 334}, (Point){u + 16 * a, 342}, (Point){u, 350}, GOLD, 255);
    }
    Color cloth = gap ? CREAM : TEAL;
    inkFace((Point){boat, 337}, (Point){boat - 13, 361}, (Point){boat, 361}, cloth, 255);
    inkFace((Point){boat + 4, 343}, (Point){boat + 12, 361}, (Point){boat + 4, 361}, cloth, 255);
    inkFace((Point){boat - 18, 364}, (Point){boat, 379}, (Point){boat + 18, 364}, cloth, 255);
    if (t->rest)
        label(-320, 378, 0, t->error ? RUST : TEAL, "%s",
              t->error < 0   ? "Too far left. Same pair again."
              : t->error > 0 ? "Too far right. Same pair again."
                             : "Through!");
    else if (t->leg == 3 && gap)
        label(-320, 378, 0, CREAM, "Find the gap between the posts");
    else if (gap && (g->p.passage & BOW_COMPASS) && t->leg && !t->trim)
        label(-320, 378, 0, GOLD, "%s",
              gap < 0 ? "Nip whistles twice. Steer right" : "Nip whistles once. Steer left");
    else if (gap)
        label(-320, 378, 0, CREAM, "%s%s", waiting ? "Set the wheel.  " : "",
              gap < 0 ? "Steer right" : "Steer left");
    else
        label(-320, 378, 0, TEAL, "%s", waiting ? "Lined up. A to go." : "Steady as you go");
    rect(35, 403, 570, 5, SELECTED, 255);
    if (t->step)
        rect(35, 403, t->step * 570 / SEA_PACE, 5, GOLD, 255);
    char s[100];
    if (TOUCH_UI) {
        snprintf(s,sizeof s,"Left   Port     Right   Starboard     %s%s     B   Pause",
                 t->slow ? "A   Go     X   Sail" : "X   Wait", g->p.pets & WALKIES ? "     Y   Sasha" : "");
        hands(s);
        return;
    }
    snprintf(s, sizeof s, "Steer L / R   %s%s   B  Pause", t->slow ? "A  Go   X  Sail" : "X  Wait",
             g->p.pets & WALKIES ? "   Y  Sasha" : "");
    hands(s);
}
// Iron turns the live red end clockwise. The long side also carries
// an arrowhead, so direction can be read without identifying the tint.
static void liftCompass(int degrees) {
    panel(36, 77, 182, 173);
    float x = 126, y = 165;
    for (int k = 0; k < 24; k++) {
        float a = k * PI / 12, b = (k + 1) * PI / 12;
        inkFace((Point){x, y}, (Point){x + 59 * sinf(a), y - 59 * cosf(a)},
                (Point){x + 59 * sinf(b), y - 59 * cosf(b)}, 0x284764, 255);
        int r = k % 6 ? 55 : 49;
        float dx = sinf(a), dy = -cosf(a);
        inkFace((Point){x + dx * r, y + dy * r},
                (Point){x + 60 * dx - 3 * dy, y + 60 * dy + 3 * dx},
                (Point){x + 60 * dx + 3 * dy, y + 60 * dy - 3 * dx}, k % 6 ? MUTED : GOLD, 255);
    }
    float a = degrees * PI / 180, dx = sinf(a), dy = -cosf(a);
    Point l = {x - 6 * dy, y + 6 * dx}, r = {x + 6 * dy, y - 6 * dx};
    inkFace(l, r, (Point){x - 31 * dx, y - 31 * dy}, CREAM, 255);
    inkFace(l, r, (Point){x + 44 * dx, y + 44 * dy}, RUST, 255);
    inkFace((Point){x + 45 * dx, y + 45 * dy},
            (Point){x + 26 * dx - 11 * dy, y + 26 * dy + 11 * dx},
            (Point){x + 26 * dx + 11 * dy, y + 26 * dy - 11 * dx}, RUST, 255);
    rect(x - 4, y - 4, 8, 8, GOLD, 255);
    label(-126, 81, 0, GOLD, "N");
    label(-199, 153, 0, GOLD, "E");
}
static void experimentPanel(const ShipWatch *t) {
    liftCompass(needleAngle(t));
    brass("The cook's lift");
    // Put the reading beside the animated lift. Keep a record of what
    // happened with the same load at two heights, and at the same height
    // with two different loads.
    panel(18, 266, 604, 145);
    static const char *const heights[] = {"low", "halfway", "high"};
    label(40, 280, 0, GOLD, "%s   /   %s", t->brick ? "Brick" : "Stone", heights[t->height]);
    label(331, 280, 0, TEAL, "Needle  %s",
          !needleAngle(t)       ? "north"
          : needleAngle(t) > 45 ? "east"
                                : "a bit east");
    for (int i = 0; i < 3; ++i) {
        bool done = t->trial & (1 << i);
        int x = 33 + i * 193;
        icon(x, 328, 22, done ? I_CHECK : I_BOOK, done ? TEAL : MUTED);
        label(x + 29, 326, 0, done ? TEAL : CREAM, "%s",
              i == 0   ? "Stone low"
              : i == 1 ? "Stone high"
                       : "Brick high");
    }
    label(-320, 370, 0, CREAM, "%s",
          !t->until       ? "Do both weights pull the needle?"
          : t->error == 2 ? "Already in the log."
          : t->error      ? "Try a reading from the list."
                          : "In the log.");
    hands("Up / Down    Y  Swap    A  Record    B  Leave");
}
static void where(const ShipWatch *t) {
    bool ask = t->mode == SEA_SET;
    bool bow = ask ? t->load : t->choice;
    paper(ask   ? "Shall we make it so?"
          : bow ? "Move the compass"
                : "Change the weight",
          bow ? "Keep the stone. Nip will mind the compass at the bow, well away from the lift. "
                "One whistle for left, two for right."
              : "Use a brick in the lift. Brim can hold the pot with one hand. You can still read "
                "the compass from the wheel.",
          ask ? "A  Yes, keep this       B  Think again"
              : "Left / Right     A  Choose      B  Later");
}

void shipPanel(const Game *g) {
    const ShipWatch *t = &g->helm;
    unsigned k = g->p.passage;
    const char *ok = "A  Back";
    switch (t->mode) {
    case SEA_SIGN:
        paper("The Long Table",
              !k ? "Plum needs a fourth hand for the first voyage. There's a kitchen, an "
                   "unfinished sail and one place left at dinner."
                 : "There's a little boat waiting for you. Take it back out to the Long Table? You "
                   "can come home from the same end of the ship.",
              g->p.sleeve & NETTLE_SAILED ? "A  Board    X  Other shores    B  Stay" :
              (g->p.sleeve & HOME_SLEEVE) && !(g->p.sleeve & TIDE_SLEEVE) ?
                  "A  Board    X  Shore end    B  Stay" : "A  Go aboard     B  Stay ashore");
        break;
    case SEA_LEAVE:
        paper("Back to Saltwake?",
              k & FIRST_VOYAGE ? "Nip waves with both claws. The stair to the kitchen smells of "
                                 "supper. Your place will be here when you come back."
                               : "Plum will keep the watch while you're away. You can pick up your "
                                 "work from the last entry in the log.",
              "A  Take the tender     B  Stay aboard");
        break;
    case SEA_MANIFEST:
        logbook(g);
        break;
    case SEA_TABLE:
        supper(g);
        break;
    case SEA_HALYARDS:
        if (k & RIGGED)
            paper("Up to the sky",
                  "The ship pulls on the rope around the bollard. It's like holding Sasha's lead "
                  "when there's a rabbit in the hedge.",
                  ok);
        else
            rigging(t);
        break;
    case SEA_READY:
        paper("A sail in three pieces",
              "One bell, two, three. The patched sail fills with wind. Nip lets go of the rope. "
              "The ship takes a step away from land.",
              k & FED_CREW ? "20 XP       A  To the deck" : "Next, dinner below.       A  Back");
        break;
    case SEA_STEW:
        kitchen(t);
        break;
    case SEA_DISH:
        paper(menuAboard(t->load),
              t->load == 0   ? "Brim shreds the fish with two forks and slides it into the soup. A "
                               "small red hand feels along the top of the stove."
              : t->load == 1 ? "The apples melt away. There's a little brown star on each "
                               "spoonful. The whole ship smells like a house in winter."
                             : "Green as the first day of spring. Brim fills four bowls. One is a "
                               "seashell. The smell is bringing people down the stairs.",
              t->first && (k & RIGGED) ? "20 XP     Full health      A  Back"
              : k & FIRST_VOYAGE       ? "Full health    A  Back to the galley"
                                       : "Full health     A  Back");
        break;
    case SEA_HELM:
    case SEA_STOP:
    case SEA_RUN:
        wheelPanel(g);
        break;
    case SEA_RESULT:
        if (!t->leg)
            paper("Two bells",
                  "First bell. Dinner comes up through the hatch. Second bell. Down goes the empty "
                  "tray. Plum drops a bowl.",
                  "A  Look up");
        else if (t->leg == 1)
            paper("Clear water",
                  k & BOW_COMPASS
                      ? "Two whistles. You turn right. The last rock slips away on your left and "
                        "there's nothing in front of you. Absolutely nothing."
                      : "The tray goes down. You hold your breath. North stays where it is. You "
                        "can see the last lighthouse get smaller and smaller.",
                  ok);
        else if (t->leg == 2)
            paper("Land ho!",
                  "At first you think it's a bird. Then there's a second one. Then a little line "
                  "of gold across the water.",
                  "85 XP      A  Look closer");
        else
            paper(t->first ? "A star for the night watch" : "In before dawn",
                  t->first ? "Four pairs clean through, by your own hand. Plum draws a star in the "
                             "log and blows the ink dry."
                  : k & WATCH_STAR
                      ? "The star in the book is dry now. Plum knows a good place for breakfast."
                      : "Everyone's safe. Try all four again without missing, waiting or calling "
                        "Sasha to earn a star in the log.",
                  ok);
        break;
    case SEA_REPORT:
        paper("North by Soup",
              "The compass says EAST. Nobody's come or gone. Plum lets the anchor fall. 'Someone's "
              "turned my ship. There are only four of us.'",
              "A  Investigate     Log by the wheel");
        break;
    case SEA_LIFT:
        experimentPanel(t);
        break;
    case SEA_TESTED:
        paper("The stone in the sling",
              "Stone up, east. Stone down, north. Brick up, still north. The black stone pulls at "
              "iron. The needle's made of iron too!",
              "A  Tell Plum");
        break;
    case SEA_CHANGE:
    case SEA_SET:
        where(t);
        break;
    case SEA_NORTH:
        paper("True north",
              k & BOW_COMPASS ? "Plum screws the compass to the bow. Nip polishes it on his "
                                "sleeve. 'Where on earth did he get a sleeve?'"
                              : "Out comes the stone. Up goes a brick. Nip keeps the stone in his "
                                "bucket. He's going to fish for lost nails.",
              "A  Back       Take the wheel again");
        break;
    case SEA_HOME:
        paper("The first crossing",
              "Saltwake. Every window lit. 'They've kept a place for us,' says Plum. 'All right "
              "then. We'll keep a place for them.'",
              "A  Back       Supper by the builders' book");
        break;
    }
}
