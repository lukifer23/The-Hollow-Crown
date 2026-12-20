#include "interface.h"

// Reading the book is independent of the destination. Only X moves the needle.
static const char *outcome(const Save *p, int id) {
    switch (id) {
    case Q_BELL:
        return "A cottage of your own";
    case Q_LAMP:
        return "The flood lantern burns again";
    case Q_SCORE:
        return "The bell can call dawn or night";
    case Q_ROAD:
        return "Fen taught you Long stride";
    case Q_RIDE:
        return "Rowan answers your whistle";
    case Q_WILD:
        return "Ivi taught you Soft step";
    case Q_RIVER:
        return "A stair behind the falls";
    case Q_LEDGER:
        return "Five windows in the crown";
    case Q_RIME:
        return "Rime heard the gong";
    case Q_FEN:
        return "Captain Clack offers a rematch";
    case Q_SIGNALS:
        return "The bow is now Kingfisher";
    case Q_QUILT:
        return "Pip made you the Patchwork coat";
    case Q_ROOTS:
        return "Wick lent you Leafwing";
    case Q_PETALS:
        return wingInk(p) == 1 ? "Fox wrote back   /   Pink wings"
                              : "Fox wrote back   /   Green wings";
    default:
        return chapter(p, id)->task.goal;
    }
}

void contentsPanel(const Game *g) {
    const QuestList *q = &g->index;
    static const char *const names[] = {"All", "Open", "Here", "Done"};
    rect(0, 0, 640, 480, INK, 146);
    panel(17, 12, 606, 456);
    icon(41, 29, 36, I_BOOK, GOLD);
    label(89, 25, 1, GOLD, "Quest list");
    label(-488, 32, 0, TEAL, "%d of %d complete", q->totals[LIST_DONE], q->totals[LIST_ALL]);

    for (int i = 0; i < LIST_FILTERS; ++i) {
        int x = 43 + i * 140;
        bool selected = q->filter == i;
        rect(x, 73, 133, 34, selected ? SELECTED : 0x202e45, 255);
        if (selected)
            rect(x, 105, 133, 2, TEAL, 255);
        label(-x - 66, 78, 0,
              selected       ? CREAM
              : q->totals[i] ? MUTED
                             : 0x8290a2,
              "%s  %d", names[i], q->totals[i]);
    }
    label(24, 78, 0, GOLD, "<");
    label(599, 78, 0, GOLD, ">");

    const int rows = 6;
    int first = q->cursor > 2 ? q->cursor - 2 : 0;
    if (first + rows > q->count)
        first = q->count > rows ? q->count - rows : 0;
    int pick = q->ids[q->cursor];
    for (int row = 0; row < rows && first + row < q->count; ++row) {
        int k = first + row, id = q->ids[k], y = 119 + row * 37;
        bool done = q->complete & (1u << id), hot = k == q->cursor;
        if (hot || row % 2 == 0)
            rect(40, y, 546, 36, hot ? 0x334e60 : 0x1a273e, 255);
        if (hot)
            rect(40, y, 4, 36, GOLD, 255);
        icon(51, y + 5, 26, done ? I_CHECK : questIcon(id), done ? TEAL : GOLD);
        label(87, y + 6, 0, hot ? GOLD : CREAM, "%s", questTitle(id));
        if (g->p.tracked == id && !done)
            icon(391, y + 7, 22, I_PIN, TEAL);
        char dist[30];
        const char *tag = questRegion(id);
        bool here = !done && q->metres[id] >= 0;
        if (here) {
            snprintf(dist, sizeof dist, "%d m", q->metres[id]);
            tag = dist;
        }
        label(577 - textWidth(tag, 0), y + 6, 0, here ? TEAL : MUTED, "%s", tag);
    }
    if (q->count > rows) {
        rect(595, 119, 4, 220, 0x34435b, 255);
        rect(595, 119 + first * 220 / q->count, 4, rows * 220 / q->count, GOLD, 255);
    }
    bool done = q->complete & (1u << pick);
    rect(41, 351, 553, 1, 0x7a715e, 255);
    icon(49, 362, 26, done ? questIcon(pick) : I_COMPASS, done ? GOLD : TEAL);
    label(87, 363, 0, done ? GOLD : TEAL, "%s",
          done ? outcome(&g->p, pick) : questStep(g, pick)->goal);
    label(-551, 363, 0, MUTED, "%d / %d", q->cursor + 1, q->count);
    label(-320, 400, 0, MUTED, "Left / Right   Filter        Up / Down   Choose");
    label(-320, 430, 0, CREAM, "%s",
          done ? "A   Read        Y   Hint        B   Back"
               : "A   Read       Y   Hint       X   Follow       B   Back");
}
