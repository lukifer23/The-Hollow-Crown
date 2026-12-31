#include "dungeon.h"
#include "interface.h"

// All three stops use the same towel ticket. A check is enough to go
// home. You can come back for the gold edge on a different Thursday.
static const char *const games[] = {"Salty socks", "Tea for a goose", "The slip jig"};
static const char *const floats[] = {"The fish sock", "The goose", "The boots"};
static const char *const stars[] = {"Catch all three without a miss.",
                                    "Serve the goose on the far right.", "Finish in seven slides."};
static const char *const prompts[] = {
    "Slide the net under the sock. Each flag blows it one peg that way. Miss one and it comes "
    "round again.",
    "Balance the tray. A goose weighs two buns. The pot weighs three. Farther out tips it more. "
    "Try both ends!",
    "Slide until you hit a spool or the rim. Ring all three bells on the way. Stop at the flag."};
static const int stamps[] = {I_FISH, I_TEA, I_BELL};

static void heading(const char *title) {
    panel(76, 9, 488, 49);
    icon(92, 21, 24, I_SPARK, TEAL);
    icon(524, 21, 24, I_SPARK, TEAL);
    label(-320, 16, 1, GOLD, "%s", title);
}
static void strip(const char *controls) {
    panel(12, 420, 616, 47);
    label(-320, 431, 0, CREAM, "%s", controls);
}
static void line(const char *title, const char *words, const char *controls) {
    heading(title);
    panel(22, 291, 596, 123);
    paragraph(words, 44, 304, 555, CREAM);
    strip(controls);
}
static void menu(const Save *p, int town) {
    heading("The traveling fair");
    panel(19, 282, 602, 131);
    icon(43, 297, 29, stamps[town], GOLD);
    label(87, 298, 0, CREAM, "%s    /    %s", midwayPlace(town), games[town]);
    for (int i = 0; i < 3; i++) {
        int x = 36 + i * 190;
        bool earned = p->thursday & midwayStamp(i), star = p->thursday & midwayStar(i);
        rect(x, 342, 183, 51, i == town ? SELECTED : 0x1d2d46, 255);
        if (star)
            rect(x, 389, 183, 4, GOLD, 255);
        icon(x + 7, 355, 24, earned ? I_CHECK : stamps[i], star ? GOLD : earned ? TEAL : MUTED);
        label(x + 37, 355, 0, earned ? CREAM : MUTED, "%s", midwayPlace(i));
    }
    strip(midwayCanMarch(p)          ? "A  Play     X  Send on     Y  Parade     B  Leave"
          : p->thursday & SOCK_STAMP ? "A  Play        X  Send the fair on        B  Leave"
                                     : "A  Catch the socks         B  Leave");
}
static const char *aside(const Thursday *t) {
    static const char *const notes[] = {"",
                                        "That place is taken.",
                                        "Oops. X lifts the last plate.",
                                        "A spool or the edge. Try another way.",
                                        "Ring all three before you stop here.",
                                        "It got away. Same sock again!",
                                        "Sasha caught the other end!",
                                        "Sasha holds the net a peg wider."};
    return t->until ? notes[t->note] : "";
}
// Keep the flags beside the count even when the sock sails across
// the middle peg. The pole is always on the upwind end.
static void windsock(int wind) {
    int d = wind < 0 ? -1 : 1;
    for (int n = 0; n < wind * d; n++) {
        int x = 477 + 36 * n;
        rect(x - d * 11 - 1, 21, 3, 32, CREAM, 255);
        for (int j = 0; j < 6; j++)
            rect(x + d * (4 * j - 8) - 2, 22 + j * 2, 4, 23 - j * 4, GOLD, 255);
    }
}
static void playing(const Game *g) {
    const Thursday *t = &g->midway;
    const char *note = aside(t);
    bool dog = g->p.pets & WALKIES;
    if (t->mode == TIN_CATCH) {
        int wind = sockWind(t);
        panel(12, 10, 616, 51);
        icon(30, 23, 26, I_FISH, GOLD);
        label(70, 22, 0, CREAM, "Caught  %d / 3", t->count + !!(t->hook && t->won));
        label(269, 22, 0, TEAL, "Wind   %d %s", wind < 0 ? -wind : wind,
              wind < 0 ? "left" : "right");
        windsock(wind);
        if (dog)
            icon(578, 22, 25, I_PAW, t->paw ? GOLD : MUTED);
        panel(12, 350, 616, 65);
        label(-320, 357, 0, GOLD, "%s",
              *note           ? note
              : TOUCH_UI ? "Swipe to slide the net under the sock"
              : t->deliberate ? "Left / Right   Move the net.  A   One gust"
                              : "Left / Right   Slide the net under the sock");
        label(-320, 383, 0, TEAL, "%s",
              dog ? (t->paw ? "Y   Thank Sasha and try alone" : "Y   Ask Sasha to help")
                  : "One flag moves it one peg.");
        if (TOUCH_UI && t->deliberate) label(-320,431,0,CREAM,"A   One gust");
        strip(t->deliberate ? "X  Let the wind blow    Start  Pause    B  Back"
                            : "X  Step by step    Start  Pause    B  Back");
    } else if (t->mode == TIN_BALANCE) {
        heading("Tea for a goose");
        panel(12, 341, 616, 73);
        bool full = t->count == TEA_PLATES, busy = teaSeat(t, t->pos) >= 0;
        int tip = teaTip(t, true);
        label(-320, 349, 0, t->won ? TEAL : GOLD, "%s",
              t->won      ? "Not a drop spilt!"
              : *note     ? note
              : full      ? "Still tipping. X lifts the last plate."
              : busy      ? "Place taken"
              : !t->count ? "Next is the goose. She weighs two buns."
                          : "Put a bun on the tray.");
        if (tip)
            label(-320, 380, 0, CREAM, "%s  /  %d too heavy on the %s",
                  full || busy ? "Tray" : "If placed here", tip < 0 ? -tip : tip,
                  tip < 0 ? "left" : "right");
        else
            label(-320, 380, 0, TEAL, "%s", t->won ? "A very steady goose." : "Level here");
        strip(t->won ? "A  Take the stamp"
                     : "Left / Right   Move      A  Place      X  Lift      B  Back");
    } else {
        panel(12, 10, 616, 51);
        label(39, 23, 0, GOLD, "The slip jig");
        label(229, 23, 0, CREAM, "Bells  %d / 3",
              !!(t->struck & 1) + !!(t->struck & 2) + !!(t->struck & 4));
        label(461, 23, 0, TEAL, "Slides  %d", t->moves);
        label(-320, 371, 0, CREAM, "%s",
              t->won           ? "All three bells and both boots!"
              : *note          ? note
              : t->struck == 7 ? "Now stop at the flag."
                               : "Cross the three bells. Stop at the flag.");
        strip(t->won ? "A  Take the stamp" : "D-pad   Slide      X  Start over      B  Back");
    }
}

void ticketPanel(const Game *g) {
    const Save *p = &g->p;
    const Thursday *t = &g->midway;
    int town = t->town;
    bool home = hasMusicBox(p);
    const char *where = midwayPlace(midwayTown(p));
    switch (t->mode) {
    case TIN_TALK:
        line("Knot, parade leader",
             "'I go first. By the time I turn round it's all gone.'\nCould you fetch him a parade? "
             "One stamp from each town. Then back here to the sea.",
             "A  I'll be the leader      B  Later");
        break;
    case TIN_MENU:
        menu(p, town);
        break;
    case TIN_ROADS:
    case TIN_ORDER: {
        bool travel = t->mode == TIN_ROADS;
        int chosen = t->choice;
        heading(travel ? "Send the fair on" : home ? "Wind up the parade" : "Who goes first?");
        panel(20, 288, 600, 125);
        label(-320, 301, 1, GOLD, "<   %s   >", travel ? midwayPlace(chosen) : floats[chosen]);
        if (travel) {
            label(-320, 345, 0, TEAL, "%s   /   %s", games[chosen],
                  p->thursday & midwayStamp(chosen) ? "Stamped" : "Needs a stamp");
            label(-320, 376, 0, CREAM, "The fish flies. You make your own way.");
        } else if (home)
            label(-320, 354, 0, CREAM, "Finish the tune to keep this order.");
        else
            label(-320, 354, 0, CREAM, "The little parade at home will go this way too.");
        strip(travel ? "Left / Right   Town     A  Send      B  Back"
                     : "Left / Right   Choose     A  March      B  Back");
        break;
    }
    case TIN_CORD:
    case TIN_GONE: {
        bool away = t->mode == TIN_CORD;
        heading(away ? "A cord without a fish" : "Off it goes!");
        panel(20, 289, 600, 124);
        label(-320, 301, 0, GOLD, "The fair's in %s.", where);
        label(-320, 340, 0, CREAM, "%s",
              (const char *[]){"South of the Tangle, by the sea.", "South of the Copper Kettle.",
                               "By the evening pot."}[midwayTown(p)]);
        label(-320, 375, 0, TEAL, "%s",
              p->thursday & FRONT_SEAT ? "You can call it from any empty cord."
                                       : "Follow the fair in Stories.");
        strip(away && p->thursday & FRONT_SEAT ? "X  Call the fair here         B  Leave"
                                               : "A  Back to the road");
        break;
    }
    case TIN_RULES:
        heading(games[town]);
        panel(17, 273, 606, 141);
        paragraph(prompts[town], 36, 285, 567, CREAM);
        icon(35, 379, 23, I_SPARK, GOLD);
        label(69, 379, 0, GOLD, "%s", stars[town]);
        strip(town == AT_TANGLE ? "A  Live wind    X  Step by step    B  Back"
                                : "A  Have a go          B  Back");
        break;
    case TIN_BREAK:
        panel(86,178,468,TOUCH_UI ? 158 : 118);
        label(-320, 196, 1, GOLD, "A breather");
        if (TOUCH_UI) {
            touchButton(118,248,198,64,"Carry on",A);
            touchButton(324,248,198,64,home ? "Pantry" : "Back to the fair",B);
        } else label(-320,250,0,CREAM,"%s",
                     home ? "A  Carry on      B  Pantry" : "A  Carry on      B  Back to the fair");
        break;
    case TIN_CATCH:
    case TIN_BALANCE:
    case TIN_SLIDE:
        playing(g);
        break;
    case TIN_STAMP: {
        bool all = (p->thursday & ALL_STAMPS) == ALL_STAMPS;
        heading(t->bright  ? "Gold at the edges"
                : t->first ? "A stamp on your towel"
                           : "Another turn");
        panel(19, 284, 602, 130);
        label(-320, 297, 0, GOLD, "%s   /   %s", midwayPlace(town),
              t->first ? "Stamped!" : "Stamp kept");
        label(-320, 337, 0, CREAM, "%s",
              (const char *[]){"'I've got two left socks. Is that right?'",
                               "'Do geese take sugar?'",
                               "'My feet keep trying to join in.'"}[town]);
        label(-320, 375, 0, TEAL, "%s",
              midwayCanMarch(p) ? "Y at the fair starts the parade."
              : all             ? "X at the fair. Send it back to Saltwake."
                                : "X at the fair sends it on to another town.");
        strip("A  Back to the fair");
        break;
    }
    case TIN_MARCH:
        heading(home ? "The cottage music box" : "A seat for Knot");
        strip(home       ? "A  Make the crab wave     Start  Pause     B  Stop"
              : t->until ? "He saw you!      A  Wave again     B  Stop"
                         : "A  Wave to Knot       Start  Pause       B  Stop");
        break;
    case TIN_REPLY:
        if (home) {
            line(
                "Above the tea jars",
                t->wave
                    ? "The little claw catches in the last tooth of the wheel. Even after the "
                      "music stops, it waves once more."
                    : "From inside the cupboard comes a very small clink. The cups were listening.",
                "A  Wind it again       B  Pantry");
            break;
        }
        line(t->first ? "The audience" : "One more time",
             t->wave ? "'You waved at me! I had a whole hand free to wave back. Actually "
                       "two.'\nKnot has appointed himself the audience."
                     : "'Oh. That's what I was walking in front of.'\nKnot climbs back on the "
                       "thimble. 'Could we have the bit with the goose again?'",
             t->first ? "A  Back    Music box in your cottage pantry" : "A  Back to the fair");
        break;
    }
}
