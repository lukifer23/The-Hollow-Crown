#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

static void strip(const char *s) {
    panel(16, 423, 608, 45);
    label(-320, 433, 0, CREAM, "%s", s);
}
static void choices(const char *const names[], int count, int row) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfCaseChoices(names,count,row,338);
        touchButton(22,411,295,62,"Back",B);
        touchButton(323,411,295,62,"Say it",A);
        return;
    }
#endif
    int width = 552 / count;
    for (int i = 0; i < count; ++i) {
        rect(44 + i * width, 353, width - 6, 40, i == row ? SELECTED : INK, 255);
        label(-(41 + i * width + width / 2), 361, 0, i == row ? GOLD : CREAM, "%s", names[i]);
    }
    strip("<  >   Choose          A   Say it          B   Leave");
}
static void notebook(const Game *g) {
    const Save *p = &g->p;
    const FileView *f = &g->file;
    bool pair = f->mode == FILE_PAIR;
    const CaseNote *clues = cluesFor(f->kind);
    static const struct {
        const char *title;
        int symbol[RIVER_NOTES];
        const char *pair[3];
    } sheet[] = {
        {"The River in a Box", {I_PEOPLE,I_TEA,I_MEND,I_MOON,I_SUN,I_SPARK}, {"Route","Key","Sugar"}},
        {"Five to Midnight", {I_CROWN,I_LOCK,I_STOVE,I_MEND,I_PEOPLE,I_PIN}, {"Star","Brass","Post"}},
        {"The third cup", {I_TEA,I_PEOPLE,I_BOOK,I_LAMP,I_SPARK,I_BELL}, {"Time","Door","Lift"}},
        {"North by soup", {I_PEOPLE,I_LAMP,I_PIN,I_TEA,I_BELL,I_MEND}, {"Course","Iron","Bells"}},
        {"Two doors down", {I_PEOPLE,I_MEND,I_PIN,I_BOOK,I_SPARK,I_BELL}, {"East","West","Rails"}},
        {"The debt of bells", {I_BOOK,I_BELL,I_LOCK,I_TEA,I_PIN,I_LAMP}, {"Kiln","Peal","Pipe"}}
    };
    const unsigned pages[] = {p->riverCase, p->minuteCase, p->thirdCup, p->passage, p->quay, p->debt};
    _Static_assert(COUNT(sheet)==CASE_KINDS && COUNT(pages)==CASE_KINDS, "all casebook spreads");
    unsigned bits = pages[f->kind];
    const char *action=pair ? "B   Unpin" :
          f->kind==DEBT_FILE ? bits & BILL_STRUCK ? "X   A clean page" :
          bits & DEBT_THEORY ? "X   The test" : "X   Whose fire?" :
          f->kind==SLIP_FILE ? bits & NAMES_DRY ? "X   The missing roll" :
          bits & HOUSE_THEORY ? "X   How to test it" : "X   Where is the door?" :
          f->kind==BEARING_FILE ? bits & TRUE_NORTH ? "X   A true bearing" :
          bits & GUESSED_WEIGHT ? "X   Test the theory" : "X   What turned north?" :
          f->kind==SALT_FILE ? bits & DOOR_HUNG ? "X   The invitation" :
          bits & FOUND_HOIST ? "X   Read the notes" : "X   Where is Maud?" :
          f->kind==PALACE_FILE ? bits & MINUTE_DONE ? "X   Read the letter" :
          f->fromBook ? "X   Where to sign" : "X   Answer the letter" :
          p->riverCase & CASE_SOLVED ? "X   Tor's drawing" :
          f->byBridge ? "X   Call everyone to the bridge" : "X   Where to meet";
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfCaseNotes(g,bits,sheet[f->kind].title,sheet[f->kind].symbol,sheet[f->kind].pair,
                    f->kind==RIVER_FILE && f->byBridge && !(bits&CASE_SOLVED) ? "Call to the bridge" : action+4);
        return;
    }
#endif
    panel(16, 14, 608, 399);
    icon(32, 27, 35, I_BOOK, GOLD);
    label(79, 26, 1, GOLD, "%s", sheet[f->kind].title);
    label(455, 31, 0, TEAL, "%d of %d notes",
          __builtin_popcount(bits / CASE_NOTE & CASE_NOTES), RIVER_NOTES);
    rect(32, 72, 576, 2, 0x9b7854, 245);
    for (int i = 0; i < RIVER_NOTES; ++i) {
        int y = 86 + i * 42;
        bool have = (bits & (CASE_NOTE << i)) != 0, here = i == f->row;
        rect(30, y, 233, 38, here ? SELECTED : 0x1c2940, 246);
        if (pair && i == f->first)
            icon(35, y + 6, 25, I_PIN, GOLD);
        else if (have)
            icon(36, y + 6, 24, I_CHECK, TEAL);
        else
            label(41, y + 6, 0, MUTED, "?");
        label(63, y + 7, 0, here ? GOLD : have ? CREAM : MUTED, "%s", clues[i].tab);
    }
    // Keep a broad margin for the binding and a wide, dark ink stroke.
    rect(276, 86, 330, 248, 0xf2dfb6, 255);
    rect(284, 90, 2, 241, 0xac7454, 139);
    const int row = f->row;
    bool got = (bits & (CASE_NOTE << row)) != 0;
    icon(296, 97, 30, got ? sheet[f->kind].symbol[row] : I_COMPASS, 0x6a3842);
    label(333, 99, 0, 0x6a3842, "%s", got ? clues[row].tab : "Where to look");
    rect(298, 133, 288, 2, 0xb78b64, 210);
    paragraph(got ? clues[row].note : clues[row].lead, 298, 144, 292, INK);
    if (pair)
        label(35, 346, 0, GOLD, "Match with    /    %s", clues[f->first].tab);
    else {
        for (int i = 0; i < 3; ++i) {
            bool made = bits & (CASE_ROUTE << i);
            icon(32 + i * 161, 345, 24, made ? I_CHECK : I_BOOK, made ? TEAL : MUTED);
            label(62 + i * 161, 345, 0, made ? TEAL : MUTED, "%s", sheet[f->kind].pair[i]);
        }
    }
    label(36, 378, 0, TEAL, "%s", action);
    label(507, 378, 0, MUTED, "Y   Hint");
    strip(!got ? "Up / Down     A   Follow clue      B   Back" :
          pair ? "Up / Down     A   Compare          B   Unpin" :
                 "Up / Down     A   Pin for comparison     B   Close");
}
static const char *plankAim(int i) {
    if (TOUCH_UI) return i < 0 ? "Left" : i ? "Right" : "Middle";
    return i < 0 ? "<  Left" : i ? "Right  >" : "Middle";
}
static void fencing(const Game *g) {
    const FileView *f = &g->file;
    const bool run = f->slow;
    if (f->mode == FILE_LESSON || f->pause) {
        panel(33, 66, 574, 316);
        label(58, 90, 1, GOLD, "%s", f->pause ? "Rest on the bank" : run ? "Catch the painter" : "Padded swords");
        paragraph(run ?
            (TOUCH_UI ? "Drag to follow Dace. Let go for the middle. Tap Catch when she plants her heel. Catch up nine times." :
            "Chase Dace along the painted boards. Hold left or right to follow. Let go for the middle. Tap A when she plants her heel. Catch up nine times.") :
            TOUCH_UI ? "Drag to move. Let go for the middle. Tap Guard as Dace strikes. Then step across and tap Strike. Watch for a second blow." :
            "Hold the marked side or let go for the middle. Tap Y as Dace strikes. Then step across and press X to answer. Watch for a feint and a second blow.",
            58, 149, 524, CREAM);
        label(58, 306, 0, TEAL, "Three misses end the lesson. Nobody gets hurt.");
        label(58, 338, 0, MUTED, "You can also ask Fathom about the boot.");
        strip(f->pause ? "Select   Continue        B   Leave" : "A   Begin        B   Leave");
        return;
    }
    if (f->mode == FILE_RESULT) {
        panel(22, 255, 596, 157);
        label(42, 272, 1, GOLD, "%s", f->won ? run ? "On her heels" : f->strain ? "Five touches" : "Five clean touches" : "A breather");
        paragraph(f->won ?
            "Dace turns. The brass patch on her left boot is a crescent, points to the toe. It's in the casebook." :
            "Dace offers a hand. 'Left and right for the sides. Let go for the middle. Shall we try it again?'",
            42, 318, 554, CREAM);
        strip(run ? "A   Retry    X   Duel    Y   Notes    B   Leave" : "A   Retry       Y   Notes       B   Leave");
        return;
    }
    panel(16, 12, 608, 49);
    static const char *const attack[] = {"Downstroke", "Left bind", "Right bind", "Feint", "Two blows"};
    label(32, 25, 0, GOLD, "%s", run ? "Chase" : attack[plankMove(f)]);
    label(256, 25, 0, CREAM, "%d of %d", f->point, run ? 9 : PLANK_ATTACKS);
    label(437, 25, 0, RUST, "%d / 3 misses", f->strain);
    panel(16, 347, 608, 65);
    bool back = f->counter != 0;
    int target = back ? plankReturn(f) : plankSide(f);
    int left = plankTime(f) - f->age;
    bool inTime = back || (left <= (run ? 31 : 18));
    bool there = fabsf(f->here - target) <= .34f && (!back || fabsf(f->there - target) <= .39f);
    const char *hold = run ? "Follow her" : plankMove(f) == FALSE_TAP && f->age < 51 ? "Wait for the turn" :
        f->second ? "Second strike" : "Ready";
    const char *cue = f->wind ? f->text == 1 ? run ? "Caught up!" : "Touch!" :
        f->text == 2 ? "Missed the return" : "Missed. Same step again." :
        !inTime ? hold : !there ? "Step into line" : back ? "X   Strike!" : run ? "A   Catch!" :
        f->parry ? "Guard up" : f->step ? "Recovering" : "Y   Guard!";
    label(35, 356, 0, TEAL, "%s", f->wind ? "" : plankAim(target));
    if (TOUCH_UI && (cue[0]=='X' || cue[0]=='Y' || cue[0]=='A') && cue[1]==' ' && cue[2]==' ')
        cue+=4;
    label(-394, 356, 0, inTime ? GOLD : CREAM, "%s", cue);
    rect(34, 390, 572, 7, 0x554867, 255);
    int width = f->wind ? 0 : back ? 572 * f->counter / 59 : 572 * f->age / plankTime(f);
    if (width > 0)
        rect(34, 390, width, 7, inTime ? GOLD : TEAL, 255);
    strip(run ? "A   Catch       Select   Rest       B   Leave" :
                "Y   Guard    X   Strike    Select   Rest    B   Leave");
}
static void lanternPanel(const Game *g) {
    const FileView *f=&g->file;
    bool open=(g->p.minuteCase & (CASE_NOTE << BRASS_STAR))!=0;
    int m=localMinute(&g->p);
    int hour=open?(m/60)%12:f->point, minute=open?m%60:f->step*5;
    const char *hint=f->text==2?"Five to midnight. Both hands should point at eleven.":
              f->text==1?(hour==11?"The short shadow fits. Turn the long hand.":
                           minute==55?"The long shadow fits. Turn the short hand.":
                                      "Two shadows miss the slot. Check the clock outside."):
              "Set the two shadows to the time when the city clock stopped.";
#if defined(__APPLE__)
    if (TOUCH_UI && !open) {
        dfCaseClock(f,hour,minute,hint);
        return;
    }
#endif
    panel(319,20,304,391);
    label(343,38,1,GOLD,"%s",open?"A little clock":"Shadow clock");
    label(342,96,1,CREAM,"%d : %02d",hour?hour:12,minute);
    rect(343,145,248,2,0xc88d5b,254);
    if (open) {
        paragraph("It tells the time in your room now. Outside, the city clock still says five to midnight. The key is on the desk.",343,169,247,CREAM);
        strip("A   Back to the room");
        return;
    }
    for(int i=0;i<2;i++){
        int y=162+i*44;
        rect(335,y,268,39,i==f->row?SELECTED:INK,255);
        label(345,y+8,0,i==f->row?GOLD:CREAM,"%s",i?"Long hand":"Short hand");
        label(521,y+8,0,i==f->row?GOLD:TEAL,"< %02d >",i?minute:(hour?hour:12));
    }
    paragraph(hint,344,263,252,CREAM);
    label(346,379,0,TEAL,"Y   Hint       B   Leave");
    strip("Up / Down   Pick      < >   Turn      A   Open");
}
static void linenPanel(const FileView *f) {
    const char *const shades[]={"Honey","Sea glass","Rose"};
    const char *const cloths[]={"Diamonds","Sails","Orchard"};
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfCaseRoom(f,shades[f->point],cloths[f->step]);
        return;
    }
#endif
    panel(16,291,608,124);
    for(int i=0;i<2;i++){
        int y=304+i*53;
        rect(32,y,572,45,i==f->row?SELECTED:INK,255);
        label(49,y+11,0,i==f->row?GOLD:CREAM,"%s",i?"Bedcover":"Window light");
        label(-413,y+11,0,i==f->row?GOLD:CREAM,"<    %s    >",i?cloths[f->step]:shades[f->point]);
    }
    strip("Up / Down   Pick    < >   Try    A   Keep    B   Undo");
}
static void teaPanel(const FileView *f) {
    const char *const names[]={"Alone","Posy","Bettany","Quill","Cat"};
    const char *const facts[]={"One cup and a quiet hour.","Posy  /  Lamplighter","Bettany  /  Baker",
                               "Quill  /  Palace clerk","Gray cat  /  By the quay"};
    panel(19,18,602,55);
    label(-320,30,1,GOLD,"Put the kettle on");
    panel(19,291,602,117);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        drawText(40,301,0,TEAL,facts[f->row],560);
        dfCaseChoices(names,5,f->row,334);
        touchButton(22,409,256,62,"Back",B);
        touchButton(284,409,334,62,"Set the table",A);
        return;
    }
#endif
    label(40,308,0,TEAL,"%s",facts[f->row]);
    for(int i=0;i<5;i++){
        rect(33+i*115,349,111,42,i==f->row?SELECTED:INK,255);
        label(-(88+i*115),358,0,i==f->row?GOLD:CREAM,"%s",names[i]);
    }
    strip("< >   Choose        A   Set the table        B   Back");
}
static void minutePanel(const Game *g) {
    const FileView *f=&g->file;
    if(f->mode==FILE_DIAL)
        return lanternPanel(g);
    if(f->mode==FILE_ROOM)
        return linenPanel(f);
    if(f->mode==FILE_TEA)
        return teaPanel(f);
    panel(19,14,602,57);
    const char *title=f->mode==FILE_START?"The West Window":
        f->mode==FILE_VISIT?"Tea for two":f->mode==FILE_PROOF?"The pieces fit":
        f->mode==FILE_LETTER?"Under the drawer":
        f->mode==FILE_INSCRIPTION?"On the blue door":
        f->mode==FILE_RETURN?"Three hundred years later":
        f->mode==FILE_NAME?"The night porter":"Five to Midnight";
    if(f->mode==FILE_VISIT && !westGuest(&g->p))
        title="A quiet cup";
    label(-320,25,1,GOLD,"%s",title);
    bool choice=f->mode==FILE_NAME || f->mode==FILE_INSCRIPTION;
    if (f->mode==FILE_LETTER || (f->mode==FILE_SHOW && f->text==2)) {
        rect(248,73,144,170,0xf2dfb6,255);
        drawChapterAt(252,78,136,160,f->mode==FILE_LETTER?PORTER_PLATE:STAR_BOW_PLATE);
    }
    int y=choice?208:250;
    panel(19,y,602,412-y);
    paragraph(minuteText(g),41,y+16,554,CREAM);
    if (f->mode==FILE_NAME)
        choices((const char *[]){"Edda","Isel","Pella"},3,f->row);
    else if(f->mode==FILE_INSCRIPTION)
        choices((const char *[]){"The night shift","Isel, night porter"},2,f->row);
    else
        strip(f->mode==FILE_VISIT || f->mode==FILE_START || f->mode==FILE_RETURN ?
              "A   Back to the room" : f->mode==FILE_LETTER && !(g->p.minuteCase&MINUTE_DONE) ?
              "A   Choose an inscription       B   Later" : "A   Casebook          B   Close");
}

void filePanel(const Game *g) {
    const FileView *f = &g->file;
    if (onPlank(g)) {
        fencing(g);
        return;
    }
    if (f->mode == FILE_NOTES || f->mode == FILE_PAIR) {
        notebook(g);
        return;
    }
    if (f->kind==DEBT_FILE) {
        panel(20, 33, 600, 377);
        label(-320, 55, 1, GOLD, "%s", f->mode==FILE_PROOF ? "The pieces fit" : "The debt of bells");
        icon(296, 101, 48, I_BELL, TEAL);
        paragraph(debtText(g), 54, 173, 533, CREAM);
        if (f->mode==FILE_NAME) {
            static const char *const answers[] = {"Free heat", "A return", "A fire"};
            choices(answers, COUNT(answers), f->point);
        } else
            strip("A   Back to the notes");
        return;
    }
    if (f->kind==SLIP_FILE) {
        panel(20, 33, 600, 377);
        label(-320, 55, 1, GOLD, "%s", f->mode==FILE_PROOF ? "The pieces fit" : "Two doors down");
        icon(296, 101, 48, I_HOME, TEAL);
        paragraph(slipText(g), 54, 173, 533, CREAM);
        if (f->mode==FILE_NAME) {
            static const char *const answers[] = {"Two doors", "A runner", "It floats"};
            choices(answers, COUNT(answers), f->point);
        } else
            strip("A   Back to the notes");
        return;
    }
    if (f->kind==BEARING_FILE) {
        panel(20, 33, 600, 377);
        label(-320, 55, 1, GOLD, "%s", f->mode==FILE_PROOF ? "The pieces fit" : "North by soup");
        icon(296, 101, 48, I_COMPASS, TEAL);
        paragraph(bearingText(g), 54, 173, 533, CREAM);
        if (f->mode==FILE_NAME) {
            static const char *const answers[] = {"The wheel", "The weight", "The soup"};
            choices(answers, COUNT(answers), f->point);
        } else
            strip("A   Back to the notes");
        return;
    }
    if (f->kind==SALT_FILE) {
        cupPanel(g);
        return;
    }
    if (f->kind==PALACE_FILE) {
        minutePanel(g);
        return;
    }
    panel(19, 14, 602, 57);
    label(-320, 25, 1, GOLD, "%s", f->mode == FILE_PIER ? "The bridge step" :
           f->mode == FILE_MEET || f->mode == FILE_NAME ? "At the crossing" :
           f->mode == FILE_PROOF ? "The pieces fit" :
           f->mode == FILE_REASON ? "The first turn" : "The River in a Box");
    if (torsDrawing(g)) {
        rect(248, 73, 144, 167, 0xf2dfb6, 255);
        drawChapterAt(252, 78, 136, 156, LITTLE_RIVER_PLATE);
    }
    bool choice = f->mode == FILE_NAME || f->mode == FILE_END;
    int top = choice ? 221 : f->mode == FILE_EXHIBIT ? 315 : 244;
    panel(19, top, 602, 412 - top);
    paragraph(fileText(g), 41, top + 16, 554, CREAM);
    if (choice) {
        if (f->mode == FILE_NAME)
            choices((const char *[]){"Dilly", "Fathom", "Dace"}, 3, f->row);
        else
            choices((const char *[]){"Under the window", "On wheels"}, 2, f->row);
    } else if (f->mode == FILE_PIER)
        strip("A   Chase    X   Duel    Y   Notes    B   Leave");
    else if (f->mode == FILE_EXHIBIT)
        strip("X   Wind the key       A   Notes       B   Leave");
    else if (f->mode == FILE_PROOF)
        strip("A   Back to the book       B   Leave");
    else
        strip("A   Continue            B   Leave");
}
