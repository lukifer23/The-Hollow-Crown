#include "interface.h"
#include "room.h"
#include "conversations.h"

static void showCosts(const Save *p, int id, int y) {
    const Furnishing *plan = pieceInfo(id);
    int x = plan->material[1].count ? 78 : 207;
    for (int i = 0; i < 2; i++) {
        Cost c = plan->material[i];
        if (!c.count)
            continue;
        int n = stock(p, c.item) + inPantry(p, c.item);
        Color color = n >= c.count ? TEAL : RUST;
        icon(x, y, 23, n >= c.count ? I_CHECK : I_PACK, color);
        label(x + 33, y, 0, color, "%s   %d / %d", item(c.item)->name, n, c.count);
        x += 268;
    }
}

void roomPanel(const Game *g) {
    const RoomEdit *e = &g->room;
    const Save *p = &g->p;
    int id = e->choice, here = onDisplay(p, e->spot), from = placedAt(p, id);
    bool bay = e->spot >= BAY_FIRST;
    bool unknown = id && !knownDesign(p, id);
    bool making = id && !unknown && needsSupplies(p, id);
    bool same = here == id && e->turn == displayTurn(p, id);
    bool can = !unknown && (!id || readyToMake(p, id));
    const char *action = !id               ? "Store"
                         : making          ? "Make"
                         : from == e->spot ? "Turn"
                         : from            ? "Move"
                                           : "Place";
    rect(0, 0, 640, 64, INK, 236);
    rect(0, 62, 640, 2, GOLD, 255);
    icon(22, 19, 28, bay ? I_HOME : I_LAMP, GOLD);
    label(59, 16, 1, CREAM, "%s", bay ? "Nooks" : "Shelves");
    label(-320, 11, 0, GOLD, "<   %s   >", placeName(e->spot));
    int n = bay ? 4 : 10;
    for (int k = 0; k < n; k++) {
        int slot = (bay ? BAY_FIRST : SILL_FIRST) + k, piece = onDisplay(p, slot);
        int x = 320 - n * 9 + k * 18;
        rect(x + 2, 42, 14, 7, slot == e->spot ? GOLD : piece ? TEAL : 0x52607b, 255);
    }
    if (!e->confirm)
        label(464, 20, 0, TEAL, "R1   %s", bay ? "Shelves" : "Nooks");
    panel(19, 305, 602, 162);
    icon(41, 319, 26,
         unknown  ? I_LOCK
         : making ? I_HAMMER
         : id     ? I_HOME
                  : I_PACK,
         unknown ? MUTED : GOLD);
    label(78, 314, 1, CREAM, "%s", pieceName(p, id));
    if (e->confirm) {
        label(442, 319, 0, GOLD, "%s here?", action);
    } else if (unknown)
        label(462, 317, 0, MUTED, "To discover");
    else if (id)
        label(418, 317, 0, TEAL, "%s", from ? placeName(from) : making ? "Pattern" : "Stored");
    if (making) {
        showCosts(p, id, 354);
    } else {
        const char *info = NULL;
        char line[96];
        if (unknown)
            info = pieceInfo(id)->source;
        else if (here && id != here) {
            snprintf(line, sizeof line, "%s goes into storage.", pieceName(p, here));
            info = line;
        } else if (from && from != e->spot) {
            snprintf(line, sizeof line, "Move from %s.", placeName(from));
            info = line;
        } else if (g->notice && same) {
            info = g->msg;
            if (g->saved && !g->save) {
                snprintf(line, sizeof line, "%.50s     /     Saved", g->msg);
                info = line;
            }
        } else if (!id)
            info = "Use Up or Down to preview a piece.";
        else if (id == POT_LAMP)
            info = "A little copy of Old Bell's new house.";
        else if (id == READING_CHAIR)
            info = "Walk to the chair and press A to read.";
        else if (id == WING_NEST && watchesTown(p))
            info = "Cinder still keeps watch at the bell.";
        else if ((id == WING_NEST && following(p, BELLWING)) ||
                 (id == HARE_BASKET && following(p, HARE)))
            info = "Naps here and comes along outside.";
        else if (id == HARE_BASKET || id == WING_NEST)
            info = "A sleeping spot while your friend rests at home.";
        else if (same)
            info = bay ? "Leave the floor free for friends." : "Try turning it towards the light.";
        else
            info = "Try it here. Nothing moves until you confirm.";
        label(-320, 353, 0, unknown ? MUTED : CREAM, "%s", info);
    }
    rect(39, 385, 562, 1, GOLD, 127);
    if (e->confirm) {
        if (making && here && id != here)
            label(-320, 394, 0, CREAM, "Uses supplies. %s goes into storage.", pieceName(p, here));
        else if (making)
            label(-320, 394, 0, CREAM, "Use supplies from your pack, then the pantry.");
        else
            label(-320, 394, 0, CREAM, "You can change your mind at any time.");
        label(-320, 427, 0, TEAL, "A   %s and save         B   Back", action);
    } else {
        label(-320, 395, 0, CREAM, "Left / Right   Spot      Up / Down   Piece%s",
              id && !bay ? "      X   Turn" : "");
        label(-320, 427, 0, TEAL, "%s%sB   %s", !same && can ? "A   Review       " : "",
              here ? "Y   Store       " : "", same ? "Loom" : "Cancel");
    }
}

void bedsidePanel(const Game *g) {
    StoryLeaf t = bedtimePage(g);
    if (!t.count)
        return;
    int n = g->reader.leaf + 1;
    bool gift = t.bit == SIX_CHAIRS && orrinEnding(&g->p);
    bool news = t.bit == SIX_CHAIRS && n == t.pages && !gift;
    rect(0, 0, 640, 43, INK, 235);
    icon(21, 10, 24, I_BOOK, GOLD);
    label(55, 9, 0, GOLD, "Story   %d / %d", g->reader.story + 1, t.count);
    if (t.count > 1)
        label(-320, 9, 0, TEAL, "L1 / R1    Change story");
    else
        label(-352, 9, 0, MUTED, "Look for stories in keepsakes");
    if (t.read) {
        icon(477, 9, 24, I_CHECK, TEAL);
        label(510, 9, 0, TEAL, "%s", g->saved ? "Saved" : "Read");
    }
    panel(18, 293, 604, 174);
    icon(38, 307, 27,
         gift                    ? I_BELL
         : t.piece == LOFT_CUPS  ? I_TEA
         : t.piece == BRASS_WORK ? I_HAMMER
         : t.piece == FOX_FRAME  ? I_BLOOM
         : t.piece == TIDE_SHIP  ? I_LAMP
                                 : I_HOME,
         GOLD);
    label(78, 302, 1, GOLD, "%s", t.title);
    label(491, 309, 0, MUTED, "Page   %d / %d", n, t.pages);
    paragraph(t.text, 40, 342, 560, CREAM);
    if (news)
        label(40, 428, 0, GOLD, "Ask Orrin about the pie");
    else if (n < t.pages)
        label(40, 428, 0, TEAL, "A   Turn page");
    else
        label(40, 428, 0, GOLD, "The end");
    if (n > 1)
        label(321, 428, 0, TEAL, "Left   Back");
    label(478, 428, 0, TEAL, "B   Stand");
}
