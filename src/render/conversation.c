#include "interface.h"
#include "memories.h"
#include "conversations.h"

static void brass(int x, int mark, bool selected) {
    touchCell(x,376,265,50,TOUCH_STAMP,mark,0);
    touchName(mark == TABLE_DUCK ? "A brass duck" : "An open door");
    Color c = selected ? GOLD : MUTED;
    int y = 376;
    rect(x, y, 265, 50, selected ? SELECTED : 0x1d2b43, 255);
    if (selected)
        rect(x, y + 48, 265, 2, GOLD, 255);
    if (mark == TABLE_DOOR)
        icon(x + 13, y + 9, 31, I_HOME, c);
    else {
        // Bent nail with a head, a bill and a turned-up tail.
        rect(x + 16, y + 25, 22, 10, c, 255);
        rect(x + 12, y + 20, 7, 9, c, 255);
        rect(x + 32, y + 13, 10, 18, c, 255);
        rect(x + 40, y + 18, 7, 4, c, 255);
        rect(x + 37, y + 15, 3, 3, INK, 255);
        rect(x + 23, y + 26, 7, 4, INK, 255);
    }
    label(x + 61, y + 12, 0, c, "%s", mark == TABLE_DUCK ? "A brass duck" : "An open door");
    if (selected)
        icon(x + 222, y + 12, 25, I_CHECK, GOLD);
}

void questionsPanel(const Game *g) {
    int mode = g->stories.mode;
    bool topics = mode == QUESTIONS, tea = mode == SALT_TEA, table = mode >= TABLE_INVITE;
    int top = topics ? 246 : 292;
    rect(0, top, 640, 480 - top, INK, 255);
    rect(0, top, 640, 2, GOLD, 230);
    icon(35, top + 10, 29, table || tea ? I_TEA : I_PEOPLE, GOLD);
    label(77, top + 4, 1, GOLD, "%s",
          mode == TABLE_INVITE ? "Copper Kettle" : speakerName(g->dialog));
    if (tea)
        label(408, top + 12, 0, MUTED, "Tea at the loft");
    else if (table)
        label(379, top + 12, 0, MUTED, "A Place at the Table");
    else if (memoryIndex(g->dialog) >= 0)
        label(493, top + 12, 0, TEAL, "X   Stories");
    if (topics) {
        int n = questionCount(g), first = g->stories.topic / 4 * 4;
        first = touchList(g->stories.topic, n, 4, first);
        if (n > 4)
            label(293, top + 12, 0, MUTED, "%d / %d", g->stories.topic + 1, n);
        for (int i = first; i < n && i < first + 4; ++i) {
            Question q = questionAt(g, i);
            int y = 293 + (i - first) * 37;
            touchCell(31, y, 578, 37, TOUCH_STORY, i, A);
            touchName(q.question);
            bool chosen = g->stories.topic == i;
            rect(31, y, 578, 34, chosen ? SELECTED : 0x1d2b43, 255);
            if (chosen)
                rect(31, y, 4, 34, GOLD, 255);
            if (q.heard)
                icon(44, y + 5, 23, I_CHECK, TEAL);
            else
                icon(46, y + 6, 21, I_SPARK, GOLD);
            label(81, y + 4, 0, chosen ? GOLD : CREAM, "%s", q.question);
            if (chosen && !TOUCH_UI)
                label(565, y + 4, 0, GOLD, "A");
        }
        label(40, 446, 0, MUTED, "Up / Down    Choose");
        label(294, 446, 0, TEAL, "A    %s",
              questionAt(g, g->stories.topic).heard ? "Ask again" : "Ask");
        label(501, 446, 0, TEAL, "B    Leave");
        return;
    }
    paragraph(g->msg, 40, 342, 560, CREAM);
    if (teaChoice(g)) {
        for (int k = 0; k < 2; k++) {
            int x = 43 + 277 * k;
            bool hot = g->stories.stamp == k + 1;
            touchCell(x, 379, 266, 50, TOUCH_STAMP, k+1, 0);
            touchName(k ? "Two stars" : "A little sun");
            rect(x, 379, 266, 50, hot ? SELECTED : 0x1d2b43, 255);
            icon(x + 17, 388, 30, k ? I_SPARK : I_SUN, hot ? GOLD : TEAL);
            label(x + 61, 391, 0, hot ? GOLD : CREAM, "%s", k ? "Two stars" : "A little sun");
        }
        label(40, 442, 0, TEAL, "Left / Right    Pick");
        label(288, 442, 0, TEAL, "A   Paint");
    } else if (tea) {
        label(40, 442, 0, TEAL, "A    Continue");
        if (g->stories.course >= 5)
            label(246, 442, 0, GOLD, "Cups for home");
    } else if (tableChoice(g)) {
        brass(40, TABLE_DUCK, g->stories.stamp == TABLE_DUCK);
        brass(334, TABLE_DOOR, g->stories.stamp == TABLE_DOOR);
        label(40, 442, 0, TEAL, "Left / Right   Pick");
        label(288, 442, 0, TEAL, "A   Stamp");
    } else if (mode == AT_TABLE) {
        label(40, 442, 0, TEAL, "A    Continue");
        if (!g->stories.returningGuest && g->p.breakfast) {
            icon(235, 441, 25, I_CHECK, GOLD);
            label(269, 442, 0, GOLD, "Gift for home");
        }
    } else {
        label(40, 442, 0, TEAL, "%s", mode == TABLE_INVITE ? "A    Join them" : "A    Questions");
    }
    label(497, 442, 0, TEAL, "B    Leave");
}
