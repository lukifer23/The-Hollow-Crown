#include "interface.h"

// The closed spine and page shadow lie outside the illustration. No alpha
// cut-outs over the scene, even on an RGBA framebuffer read by the shell.
#define PAPER 0xf6e4bd
#define PRESS 0x633424
#define SEA 0x195958
#define RIBBON 0x8e3c2a
#define RULE 0xbb874d
enum { MIDDLE = 155, TITLE_X = 466, TEXT_X = 325, TEXT_WIDTH = 282 };

static void openBook(void) {
    rect(0, 0, 640, 480, INK, 255);
    rect(5, 6, 630, 403, 0x623522, 255);
    rect(8, 9, 624, 396, 0xa77340, 255);
    for (int i = 0; i < 3; i++) {
        rect(10 + 2 * i, 12, 620 - 4 * i, 390 - 2 * i, 0xcca872, 255);
        rect(11 + 2 * i, 12, 618 - 4 * i, 389 - 2 * i, 0x986f43, 255);
    }
    rect(15, 12, 610, 382, PAPER, 255);
    for (int i = 0; i < 7; i++)
        rect(287 + i * 2, 12, 27 - i * 4, 382, PRESS, 7 + i * 4);
    for (int i = 0; i < 4; i++) {
        int x = i < 2 ? 23 : 616, y = (i % 2) ? 385 : 20, s = i < 2 ? 1 : -1, t = i % 2 ? -1 : 1;
        for (int j = 0; j < 2; j++) {
            rect(x + (s < 0 ? -31 + j * 9 : 0), y + j * t * 5, 32 - j * 9, 1, RULE, 255);
            rect(x + j * s * 5, y + (t < 0 ? -31 + j * 9 : 0), 1, 32 - j * 9, RULE, 255);
        }
    }
    for (int y = 30; y < 394; y += 44) {
        rect(297, y, 7, 5, 0x63391e, 189);
        rect(296, y + 1, 9, 2, 0xe9c285, 255);
    }
    rect(35, 61, 241, 1, RULE, 255);
    rect(324, 61, 284, 1, RULE, 255);
}

static const char *const stageText[] = {"Unseen", "First sighting", "Illustrated", "Field note"};
static void plateSide(const Save *p, int k, int stage) {
    char buf[8];
    label(-MIDDLE, 23, 1, INK, "%s", plateName(p, k, buf));
    label(-MIDDLE, 67, 0, SEA, "%s", folio[k].type);
    fieldPlate(k, MIDDLE - LEAF_WIDTH / 2, 91, stage);
    label(-MIDDLE, 310, 0, PRESS, "%s", folio[k].home);
    rect(35, 340, 241, 1, RULE, 255);
    int x = MIDDLE - 22 - textWidth(stageText[stage], 0) / 2;
    icon(x, 351, 24, stage == FIELD_NOTE ? I_CHECK : stage == PICTURE ? I_BOOK : I_PAW, SEA);
    label(x + 32, 351, 0, SEA, "%s", stageText[stage]);
    for (int j = 0; j < 3; j++)
        rect(111 + j * 30, 380, 26, 3, j < stage ? SEA : 0xcca872, 255);
}

static void leafIndex(const Save *p, int k, const int *list, int n) {
    label(-TITLE_X, 72, 0, SEA, "Contents");
    for (int j = 0; j < n; j++) {
        int y = 104 + 34 * j, i = list[j], level = research(p, i);
        char buffer[8];
        bool active = i == k;
        if (active)
            rect(320, y - 3, 292, 31, SEA, 255);
        label(329, y, 0, active ? CREAM : INK, "%s", plateName(p, i, buffer));
        if (level == FIELD_NOTE)
            icon(579, y, 22, I_CHECK, active ? GOLD : SEA);
        for (int m = 0; m < 3; m++)
            rect(505 + m * 23, y + 10, 19, 5,
                 m < level ? (active ? GOLD : SEA)
                 : active  ? 0x629390
                           : 0xc8ac80,
                 255);
    }
    label(-320, 415, 0, TEAL, "Up / Down   Choose a page      L1 / R1   Section");
    label(-320, 446, 0, CREAM, "A   Read       B   Back");
}

void fieldBookPanel(const Game *g) {
    const Save *p = &g->p;
    int k = g->row, stage = research(p, k);
    const Plate *q = folio + k;
    int list[PLATE_COUNT], pos = 0, n = leafNumbers(p, q->group, list);
    while (pos < n && list[pos] != k)
        ++pos;
    openBook();
    plateSide(p, k, stage);
    label(-TITLE_X, 25, 0, PRESS, "L1   %s   %d / %d   R1", divisions[q->group], pos + 1, n);
    if (g->folioView == LEAF_INDEX) {
        leafIndex(p, k, list, n);
        return;
    }
    bool wild = k < KINDS, illustrated = stage >= PICTURE, detail = g->folioView == LEAF_DETAIL;
    const char *title = detail ? (stage == FIELD_NOTE ? "In the margin" : "What to watch for")
                        : wild && !illustrated ? "Where to look"
                                               : "From the field";
    label(TEXT_X, 78, 1, detail ? SEA : RIBBON, "%s", title);
    const char *copy = detail ? (stage == FIELD_NOTE ? q->answer : q->question)
                       : wild ? (illustrated ? kinds[k].notes : kinds[k].habitat)
                              : q->opening;
    paragraph(copy, TEXT_X, 123, TEXT_WIDTH, INK);
    const char *place = firstPlace(p, k);
    if (place) {
        label(TEXT_X, 280, 0, SEA, "First seen    %s", place);
        unsigned v = p->observations[k];
        label(TEXT_X, 305, 0, PRESS, "%s  /  %s", v & DUSK_NOTED ? "Night" : "Day",
              v & RAIN_NOTED ? "Rain" : "Dry");
    } else if (k == LEAF_TROUT) {
        label(TEXT_X, 280, 0, SEA, "Catches   %d     Best   %d cm", p->catches, p->longest);
    }
    if (wild && !illustrated) {
        paragraph(g->p.riding ? "B to dismount. Face it and hold L1 to draw."
                              : "Stand still, face it and hold L1 to sketch.",
                  TEXT_X, 332, TEXT_WIDTH, PRESS);
    } else if (wild && k >= IVI_PAGES) {
        rect(318, 331, 290, 33, SEA, 255);
        label(-463, 335, 0, GOLD, "%s",
              p->area == FIELD ? "X   Call      Y   Find Ivi" : "X   Imitate the call");
    } else if (!detail && stage == FIELD_NOTE) {
        label(TEXT_X, 343, 0, SEA, "R2   Read the field note");
    }
    label(-320, 415, 0, TEAL, "Left / Right   Page      %s      B   Back",
          p->latestNote ? "Down   Index      Up   Latest" : "Up / Down   Index");
    const char *action = !wild                           ? ""
                         : k < IVI_PAGES && !p->softStep ? "A   Track quest"
                         : fieldPin(g) == k              ? "A   End trail"
                         : outside(p->area)              ? "A   Find animal"
                                                         : "A   Return";
    label(-320, 446, 0, CREAM, "%s%s%s%s", action, wild ? "      R2   " : "A or R2   ",
          detail ? "Field page" : "Notes", wild && illustrated ? "      L2   Live model" : "");
}
