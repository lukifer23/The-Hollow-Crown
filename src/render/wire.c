#include "interface.h"

static void footer(const char *actions) {
    label(-320, 425, 0, TEAL, "%s", actions);
}
static void instructions(const char *text) {
    paragraph(text, 49, 339, 542, CREAM);
}
static void reedNotes(const Game *g) {
    int line = g->p.line;
    const Cable *l = &g->line;
    const char *words[] = {"'Rain on the roof.'", "'A star in my pocket.'", "'Home by tea.'"};
    int symbol = reedGlass[l->reed];
    label(45, 296, 1, GOLD, "The singers' hollow");
    label(475, 306, 0, TEAL, "%d of 3", __builtin_popcount(line & GLASS_WORDS));
    if (l->hint)
        instructions("Move from mouth to mouth. Sound the three with painted collars. The shortest "
                     "painted pipe goes first in the address.");
    else if (l->soundTime && symbol < 0)
        instructions("A breath of wind. This pipe has no paint on its collar. Perhaps the sound "
                     "has gone right through.");
    else if (l->soundTime)
        instructions(words[symbol]);
    else if ((line & GLASS_WORDS) == GLASS_WORDS)
        instructions(line & WIRE_LIGHT ? "Even in sleep the pipes whisper the address."
                                       : "All three voices. Take their song to the three blue "
                                         "panes at the east end of the wire.");
    else
        instructions("A child has cut a face in each pipe. Three have painted collars. What "
                     "happens when you blow?");
    if (l->soundTime && !l->hint && symbol >= 0) {
        label(49, 378, 0, GOLD, "%s   /   %s painted pipe", glassNames[symbol],
              symbol == 0   ? "Shortest"
              : symbol == 1 ? "Middle"
                            : "Tallest");
    }
    if (TOUCH_UI) {
        // Follow the closer camera's seven visible mouths. Index
        // zero is on the right because we face south into the hollow.
        int pitch=64;
#if defined(DF_IOS_PORT)
        pitch=touchPipePitch();
#endif
        for (int i=0;i<REEDS;++i) {
            char name[80];
            int symbol=reedGlass[i];
            bool heard=symbol>=0 && (line & (GLASS_RAIN<<symbol));
            snprintf(name,sizeof name,"Play pipe %d%s%s",REEDS-i,symbol>=0 ? ", painted" : "",
                     heard ? ", heard" : "");
            touchCell(320+(3-i)*pitch-pitch/2,57,pitch,177,TOUCH_REED,i,A);
            touchName(name);
            touchStatus(heard ? "Heard" : "",l->reed==i);
        }
        footer("A  Blow     Y  Hint      B  Leave");
    } else footer("Left / Right      A  Blow      Y  Hint      B  Leave");
}

static void loadTest(const Game *g) {
    const Cable *l = &g->line;
    label(45, 296, 1, GOLD, "The west brake");
    if (g->p.line & WIRE_BRAKE) {
        instructions((g->p.line & GLASS_WORDS) == GLASS_WORDS
                         ? "Perfect. The brake holds. The post still needs a signal from the wick "
                           "house across the valley."
                         : "The brake holds. A little hand points to three painted pipes in the "
                           "singers' hollow to the south.");
        footer("B   Leave the windlass");
        return;
    }
    int pull = wirePull(l);
    label(436, 305, 0, pull == 7 ? TEAL : GOLD, "Pull   %d / 7", pull);
    if (l->tested)
        instructions(l->tested < 0 ? "The blue stone drags the brake shut. Slide a weight farther "
                                     "right. The double one pulls twice as hard."
                                   : "Too heavy. The blue stone has lifted clear. Bring one weight "
                                     "back toward the middle.");
    else if (l->hint)
        instructions("The top weight counts once. The bottom one counts twice. Try the top at "
                     "three and the bottom at two.");
    else {
        label(52, 340, 0, CREAM, "Slide the weights. Balance the pull at seven.");
        label(52, 378, 0, l->block ? MUTED : TEAL, "%c Single    %d", l->block ? ' ' : '>',
              l->peg[0]);
        label(300, 378, 0, l->block ? TEAL : MUTED, "%c Double    %d x 2", l->block ? '>' : ' ',
              l->peg[1]);
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchChoiceButton(22,414,115,62,"Single -",TOUCH_WINCH,0,LEFT);
        touchChoiceButton(143,414,115,62,"Single +",TOUCH_WINCH,0,RIGHT);
        touchButton(264,414,112,62,"Test",A);
        touchChoiceButton(382,414,115,62,"Double -",TOUCH_WINCH,1,LEFT);
        touchChoiceButton(503,414,115,62,"Double +",TOUCH_WINCH,1,RIGHT);
        touchButton(18,10,128,62,l->hint ? "Hide hint" : "Hint",Y);
        touchButton(498,10,124,62,"Leave",B);
    } else
#endif
    {
        footer("Up / Down   Pick     Left / Right   Slide     A   Test");
        rect(149, 17, 342, 39, INK, 211);
        label(-320, 26, 0, CREAM, "Y   Hint                 B   Leave");
    }
}
static void panes(const Game *g) {
    const Cable *l = &g->line;
    label(45, 296, 1, GOLD, "The child's address");
    if (g->p.line & WIRE_LIGHT) {
        instructions("A warm reply from the wire. The brake is still locked. Take the high path to "
                     "the big wheel on the west side.");
        footer("B   Leave the wick house");
        return;
    }
    int words = g->p.line & GLASS_WORDS;
    if (l->hint && words == GLASS_WORDS)
        instructions(
            "Your notes, from low to tall. Rain on the roof. A star in my pocket. Home by tea.");
    else if (l->hint || l->tested < 0)
        instructions("Only the voices can wake the lamps. Sound the three painted pipes in the "
                     "singers' hollow southwest of here.");
    else {
        for (int i = 0; i < 3; i++)
            label(-156 - i * 164, 341, 0, i == l->pane ? GOLD : CREAM, "%s%s",
                  i == l->pane ? "> " : "", glassNames[l->glass[i]]);
        label(-320, 377, 0, CREAM, "%s",
              l->tested              ? (TOUCH_UI ? "No reply. Check your notes." : "No reply. Y shows your notes.")
              : words == GLASS_WORDS ? "Shortest painted pipe first. Tallest last."
                                     : "The address is hidden in the singers' hollow.");
    }
    if (TOUCH_UI) {
        for (int i=0;i<3;++i) {
            char name[80];
            snprintf(name,sizeof name,"Turn pane %d, %s",i+1,glassNames[l->glass[i]]);
            touchCell(320+(i-1)*150-67,86,134,186,TOUCH_PANE,i,UP);
            touchName(name);
            touchStatus("",l->pane==i);
        }
        touchButton(18,10,144,62,l->hint ? "Hide notes" : "Notes",Y);
        touchButton(498,10,124,62,"Leave",B);
        touchBox(179,13,282,48,9,INK,228);
        label(-320,25,0,CREAM,"Tap a pane to turn it");
        footer("A   Send");
    } else {
        footer("Left / Right   Pick     Up / Down   Turn     A   Send");
        rect(149, 17, 342, 39, INK, 211);
        label(-320, 26, 0, CREAM, "Y   Notes                 B   Leave");
    }
}
void lineHud(const Game *g) {
    const Cable *l = &g->line;
    if (l->active) {
        if (TOUCH_UI) {
            touchButton(18,11,124,60,"Face line",UP);
            touchButton(500,11,122,60,"Pause",START);
            touchHoldButton(18,394,152,64,"Brake",A);
            touchButton(470,394,152,64,"Reverse",B);
            if (g->p.secondFire && g->y > 6)
                touchHoldButton(244,394,152,64,"Glide",Y);
        } else {
            rect(21,419,598,44,INK,218);
            label(-320,430,0,TEAL,"Hold A   Brake      B   Reverse%s",
                  g->p.secondFire && g->y > 6 ? "      Hold Y   Glide" : "");
        }
        rect(225, 20, 190, 7, INK, 200);
        rect(228, 22, 184, 3, CREAM, 220);
        rect(222 + 184 * l->distance, 16, 11, 15, l->braking ? GOLD : TEAL, 255);
        return;
    }
    panel(23, 288, 594, 173);
    if (g->inspected == HUSH_CAVE)
        reedNotes(g);
    else if (!wireReady(&g->p)) {
        if (g->inspected == HIGH_WINCH)
            loadTest(g);
        else
            panes(g);
    } else if (l->letter) {
        label(45, 296, 1, GOLD, "Under the floorboards");
        instructions("'Dad, they wrote EMPTY on the last load. I hid inside. When I sneezed, it "
                     "rang all round me. I'm going down to the salt gate.'");
        footer("A   Fold the letter");
    } else {
        label(45, 296, 1, GOLD, "The copper post");
        instructions(g->inspected == HIGH_WINCH
                         ? "The wick house answers. A line of lights runs east along the wire. "
                           "Take the cradle across the valley?"
                         : "The west brake answers. A line of lights runs west along the wire. "
                           "Take the cradle across the valley?");
        footer((g->p.line & WIRE_LETTER) ? "A   Ride       Y   Letter       B   Leave"
                                         : "A   Ride                       B   Leave");
    }
}
