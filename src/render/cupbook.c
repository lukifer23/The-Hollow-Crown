#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

// All the important marks on the real machinery have a printed counterpart.
// Keep the middle clear for the people, and repeat the position as a number.
static void legend(const char *words) {
    panel(16, 423, 608, 45);
    label(-320, 433, 0, CREAM, "%s", words);
}
static void heading(const char *title) {
    panel(19, 14, 602, 56);
    label(-320, 25, 1, GOLD, "%s", title);
}
static void choose(const FileView *f, const char *const choices[], int count) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfCaseChoices(choices,count,f->row,338);
        return;
    }
#endif
    int w = 576 / count;
    for (int i = 0; i < count; i++) {
        bool here = f->row == i;
        rect(34 + i * w, 357, w - 5, 39, here ? SELECTED : INK, 255);
        label(-(31 + i * w + w / 2), 364, 0, here ? GOLD : CREAM, "%s", choices[i]);
    }
}
static void hoist(const Game *g) {
    unsigned k = g->p.thirdCup;
    heading(k & LOWER_PIN ? "2    Level with the floor" : "1    Catch the safety pin");
    int hint = hoistHint(k);
    for (int i = 0; i < 2; i++) {
        int x = i ? 481 : 20, load = panLoad(k, i), target = panMark(k, i);
        panel(x, 83, 139, 186);
        label(-(x + 70), 94, 0, i ? TEAL : RUST, "%s", i ? "Square" : "Round");
        for (int n = 0; n < 4; n++) {
            int y = 208 - n * 27;
            rect(x + 18, y + 7, 10, 10, load == n ? GOLD : SELECTED, 255);
            if (target == n)
                icon(x + 91, y + 1, 22, I_PIN, load == n ? TEAL : CREAM);
            label(-(x + 65), y, 0, load == n ? GOLD : MUTED, "%d", n);
        }
        label(-(x + 70), 235, 0, target == load ? TEAL : CREAM, "%d  /  %d", load, target);
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfPanControls(g,hint);
        return;
    }
#endif
    panel(19, 280, 602, 132);
    label(-320, 291, 0, CREAM, "Left    Both up one       Right    Up one and two");
    label(-320, 324, 0, TEAL, "After 3 comes 0. Bring both blocks to the pins.");
    label(-320, 366, 0, GOLD, "%s",
          hint == A           ? "Both lined up. Press A."
          : g->file.text == 1 ? hint == LEFT ? "Pull left next." : "Pull right next."
          : g->file.text == 2 ? "One of the blocks is still out of line."
                              : "X   Back to this stop      Y   Ask Maud");
    legend("<  >   Wind           A   Catch           B   Leave");
}

static void birthdays(const Game *g) {
    const FileView *f = &g->file;
    heading("Everybody's day");
    panel(19, 267, 602, 145);
    label(-320, 279, 0, CREAM, "Who shall we ask to the weigh house?");
    for (int i = 0; i < CELEBRANTS; i++) {
        bool here = i == f->row, done = g->p.thirdCup & (BESS_DAY << i);
        int x = 37 + 191 * i;
#if defined(__APPLE__)
        if (TOUCH_UI) {
            touchCell(x,321,181,71,TOUCH_EVIDENCE,i,0);
            touchName(birthdayName(i));
        }
#endif
        rect(x, 321, 181, 71, here ? SELECTED : INK, 255);
        icon(x + 15, 331, 25, done ? I_CHECK : I_PEOPLE, done ? TEAL : GOLD);
        label(-(x + 99), 328, 0, here ? GOLD : CREAM, "%s", birthdayName(i));
        label(-(x + 90), 358, 0, done ? TEAL : CREAM, "%s", done ? "Again" : "An invitation");
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchButton(22,410,295,62,"Another day",B);
        touchButton(323,410,295,62,"Invite",A);
        return;
    }
#endif
    legend("<  >   Choose       A   Invite       B   Another day");
}
static void help(const Game *g) {
    const FileView *f = &g->file;
    int next = birthdayHint(g);
    heading(f->point == 0   ? "Up on the box"
            : f->point == 1 ? "The fish takes flight"
                            : "Maud's morning off");
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfBirthday(g,next);
        return;
    }
#endif
    panel(19, 280, 602, 132);
    if (!f->point) {
        bool across = g->p.thirdCup & OLD_ABOVE;
        label(-320, 293, 0, CREAM, "%s",
              across ? "Find the mark at the far right."
                     : "Line up the pencil with the highest mark.");
        label(-320, 329, 0, GOLD, "Pencil  %d        Tallest at  3", f->row);
        const char *hint = next == UP      ? "A little higher."
                           : next == DOWN  ? "A little lower."
                           : next == RIGHT ? "A little to the right."
                                           : "A little to the left.";
        label(-320, 367, 0, TEAL, "%s",
              next == A ? "A   Draw the line"
              : f->text ? hint
              : across  ? "Left and right   Move the pencil"
                        : "Up and down   Move the pencil");
    } else if (f->point == 1) {
        label(-320, 293, 0, CREAM, "Pull against the wind. Keep the fish up for Kit.");
        label(-320, 329, 0, GOLD, "Gusts   %d / 3      %s", f->step,
              next == A      ? "It's steady!"
              : next == LEFT ? "Wind blowing right  >"
                             : "<  Wind blowing left");
        label(-320, 367, 0, TEAL, "%s",
              next == A ? "A   Tie the string"
              : f->text ? next == LEFT ? "Pull left." : "Pull right."
                        : "<  >   Tug the string");
    } else {
        label(-320, 293, 0, CREAM, "Left    Add 2        Right    Add 5");
        label(-320, 329, 0, GOLD, "Boat %d     Load   %d / %d", f->step + 1, f->row,
              cargoWeight(f));
        label(-320, 367, 0, TEAL, "%s",
              next == A   ? "A   Send it on its way"
              : next == X ? "Press X to unload and try again."
              : f->text   ? next == LEFT ? "Add 2 on the left." : "Add 5 on the right."
                          : "Match the load on each boat.");
    }
    legend("X   Reset        Y   A hand        B   Back to the table");
}
void cupPanel(const Game *g) {
    const FileView *f = &g->file;
    int mode = f->mode;
    if (mode == FILE_PANS)
        return hoist(g);
    if (mode == FILE_TABLE)
        return birthdays(g);
    if (mode == FILE_HELP)
        return help(g);
    bool pick = mode == FILE_WHERE || mode == FILE_DAY || mode == FILE_MEASURE;
    const char *title = mode == FILE_MEASURE                        ? "The tallest mark"
                        : mode == FILE_DAY || mode == FILE_GIFT     ? birthdayName(f->point)
                        : mode == FILE_LETTER                       ? "Another place at the table"
                        : mode == FILE_MEET                         ? "Tea for three"
                        : mode == FILE_PROOF                        ? "The pieces fit"
                        : mode == FILE_START || mode == FILE_RETURN ? "The lift"
                        : mode == FILE_THREAD ? f->row ? "The square handle" : "The round handle"
                        : mode == FILE_WHERE  ? "Where did Maud go?"
                                              : "The third cup";
    if (mode == FILE_GIFT || mode == FILE_MEASURE || mode == FILE_MEET || mode == FILE_END) {
        panel(16, 12, 202, 42);
        label(-117, 20, 0, GOLD, "%s", title);
    } else
        heading(title);
    bool note = mode == FILE_SHOW || mode == FILE_LETTER || mode == FILE_PROOF;
    if (mode == FILE_LETTER) {
        rect(248, 73, 144, 170, 0xf2dfb6, 255);
        drawChapterAt(252, 78, 136, 160, NOTCH_PLATE);
    } else if (note || mode == FILE_WHERE) {
        panel(256, 90, 128, 96);
        icon(288, 105, 64,
             mode == FILE_PROOF   ? I_CHECK
             : mode == FILE_WHERE ? I_COMPASS
                                  : I_BOOK,
             GOLD);
    }
    int y = pick ? 228 : 259;
    panel(19, y, 602, 412 - y);
    paragraph(cupWords(g), 41, y + 15, 554, CREAM);
    if (mode == FILE_WHERE)
        choose(f, (const char *[]){"Lantern loft", "Drying house", "Tide court"}, 3);
    if (mode == FILE_MEASURE)
        choose(f, (const char *[]){"On its hinges", "Above the pegs"}, 2);
    if (mode == FILE_DAY)
        choose(f,
               (const char *[]){birthdayPick(f->point, 0), birthdayPick(f->point, 1),
                                birthdayPick(f->point, 2)},
               3);
#if defined(__APPLE__)
    if (TOUCH_UI && pick) {
        touchButton(22,411,295,62,mode==FILE_MEASURE ? "Later" : "Back",B);
        touchButton(323,411,295,62,mode==FILE_MEASURE ? "Hang it" : "Try it",A);
        return;
    }
#endif
    legend(mode == FILE_MEASURE ? "<  >   Choose       A   Hang it       B   Later"
           : pick               ? "<  >   Choose          A   Try it          B   Back"
           : mode == FILE_MEET  ? "A   Sit together        B   Come back later"
           : mode == FILE_GIFT  ? "A   Back to the table      Select   Leave"
           : note               ? lookForHatch(f) ? "A   Find the hatch          B   Casebook"
                                                  : "A   Casebook         Select   Close"
                                : "A   Continue");
}
