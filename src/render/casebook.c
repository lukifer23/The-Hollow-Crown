#include "interface.h"

static void strip(const char *s) {
    panel(16, 423, 608, 45);
    label(-320, 433, 0, CREAM, "%s", s);
}
static void choices(const char *const names[], int count, int row) {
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
    panel(16, 14, 608, 399);
    icon(32, 27, 35, I_BOOK, GOLD);
    label(79, 26, 1, GOLD, "The River in a Box");
    label(455, 31, 0, TEAL, "%d of %d notes",
          __builtin_popcount(p->riverCase / CASE_NOTE & CASE_NOTES), RIVER_NOTES);
    rect(32, 72, 576, 2, 0x9b7854, 245);
    for (int i = 0; i < RIVER_NOTES; ++i) {
        int y = 86 + i * 42;
        bool have = riverHas(p, i), here = i == f->row;
        rect(30, y, 233, 38, here ? SELECTED : 0x1c2940, 246);
        if (pair && i == f->first)
            icon(35, y + 6, 25, I_PIN, GOLD);
        else if (have)
            icon(36, y + 6, 24, I_CHECK, TEAL);
        else
            label(41, y + 6, 0, MUTED, "?");
        label(63, y + 7, 0, here ? GOLD : have ? CREAM : MUTED, "%s", riverNotes[i].tab);
    }
    // Keep a broad margin for the binding and a wide, dark ink stroke.
    rect(276, 86, 330, 248, 0xf2dfb6, 255);
    rect(284, 90, 2, 241, 0xac7454, 139);
    const int row = f->row;
    bool got = riverHas(p, row);
    int drawing[] = {I_PEOPLE,I_TEA,I_MEND,I_MOON,I_SUN,I_SPARK};
    icon(296, 97, 30, got ? drawing[row] : I_COMPASS, 0x6a3842);
    label(333, 99, 0, 0x6a3842, "%s", got ? riverNotes[row].tab : "Where to look");
    rect(298, 133, 288, 2, 0xb78b64, 210);
    paragraph(got ? riverNotes[row].note : riverNotes[row].lead, 298, 144, 292, INK);
    if (pair)
        label(35, 346, 0, GOLD, "Match with    /    %s", riverNotes[f->first].tab);
    else {
        const char *labels[] = {"Route", "Key", "Sugar"};
        for (int i = 0; i < 3; ++i) {
            bool made = p->riverCase & (CASE_ROUTE << i);
            icon(32 + i * 161, 345, 24, made ? I_CHECK : I_BOOK, made ? TEAL : MUTED);
            label(62 + i * 161, 345, 0, made ? TEAL : MUTED, "%s", labels[i]);
        }
    }
    label(36, 378, 0, TEAL, "%s", pair ? "B   Unpin" :
          p->riverCase & CASE_SOLVED ? "X   Tor's drawing" :
          f->byBridge ? "X   Call everyone to the bridge" : "X   Where to meet");
    label(507, 378, 0, MUTED, "Y   Hint");
    strip(!got ? "Up / Down     A   Follow clue      B   Back" :
          pair ? "Up / Down     A   Compare          B   Unpin" :
                 "Up / Down     A   Pin for comparison     B   Close");
}
static const char *plankAim(int i) {
    return i < 0 ? "<  Left" : i ? "Right  >" : "Middle";
}
static void fencing(const Game *g) {
    const FileView *f = &g->file;
    const bool run = f->slow;
    if (f->mode == FILE_LESSON || f->pause) {
        panel(33, 66, 574, 316);
        label(58, 90, 1, GOLD, "%s", f->pause ? "Rest on the bank" : run ? "Catch the painter" : "Padded swords");
        paragraph(run ?
            "Chase Dace along the painted boards. Hold left or right to follow. Let go for the middle. Tap A when she plants her heel. Catch up nine times." :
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
    label(-394, 356, 0, inTime ? GOLD : CREAM, "%s", cue);
    rect(34, 390, 572, 7, 0x554867, 255);
    int width = f->wind ? 0 : back ? 572 * f->counter / 59 : 572 * f->age / plankTime(f);
    if (width > 0)
        rect(34, 390, width, 7, inTime ? GOLD : TEAL, 255);
    strip(run ? "A   Catch       Select   Rest       B   Leave" :
                "Y   Guard    X   Strike    Select   Rest    B   Leave");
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
