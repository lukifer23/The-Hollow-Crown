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

// Read the positions from the same nooks and wall anchors as the close-up.
// Keep the front door at the bottom, even when the camera turns into a bay.
static void roomPlan(const Game *g) {
    int cx = 94, cy = 154;
    panel(cx - 76, cy - 79, 152, 181);
    rect(cx - 67, cy - 65, 134, 130, 0x26364c, 242);
    rect(cx - 52, cy - 46, 28, 40, 0x597586, 255); // bed
    rect(cx - 50, cy - 43, 24, 11, CREAM, 228);
    rect(cx + 24, cy - 33, 28, 20, 0xa97454, 255); // pantry
    rect(cx - 8, cy - 57, 16, 10, GOLD, 170);
    rect(cx - 6, cy - 55, 12, 6, SELECTED, 255);
    rect(cx - 18, cy - 11, 36, 37, SELECTED, 230);
    rect(cx - 16, cy - 9, 32, 33, 0x273a50, 255);
    rect(cx - 11, cy + 53, 22, 14, 0xac7758, 255);
    rect(cx + 4, cy + 57, 4, 4, CREAM, 255);
    label(-cx, cy + 69, 0, CREAM, "Front door");
    for (int k = SILL_FIRST; k <= BAY_LAST; k++) {
        bool bay = k >= BAY_FIRST;
        V at = bay ? (V){0} : shelfCenter(k);
        Point pos = bay ? roomBay(k) : (Point){at.x, at.z};
        bool chosen = g->room.spot == k;
        int span = bay ? 8 : 5;
        int x = cx + (int)roundf(pos.x * 10.75f), y = cy - (int)roundf(pos.z * 10.75f);
        bool full = previewPiece(g, k) != 0;
        if (chosen) {
            rect(x - span - 3, y - span - 3, span * 2 + 6, span * 2 + 6, INK, 255);
            rect(x - span - 2, y - span - 2, span * 2 + 4, span * 2 + 4, GOLD, 255);
        }
        rect(x - span, y - span, span * 2, span * 2, INK, 255);
        Color dot = chosen ? GOLD : full ? TEAL : 0x697992;
        rect(x - span + 2, y - span + 2, span * 2 - 4, span * 2 - 4, dot, 255);
        if (!full)
            rect(x - span + 3, y - span + 3, span * 2 - 6, span * 2 - 6, INK, 255);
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
    if (TOUCH_UI) drawText(-320,11,0,GOLD,placeName(e->spot),148);
    else label(-320, 11, 0, GOLD, "<   %s   >", placeName(e->spot));
    int n = bay ? BAY_LAST - BAY_FIRST + 1 : EAST_GLASS - SILL_FIRST + 1;
    for (int k = 0; k < n; k++) {
        int slot = (bay ? BAY_FIRST : SILL_FIRST) + k, piece = onDisplay(p, slot);
        int x = 320 - n * 9 + k * 18;
        rect(x + 2, 42, 14, 7, slot == e->spot ? GOLD : piece ? TEAL : 0x52607b, 255);
    }
    if (TOUCH_UI && !e->confirm) {
        touchButton(488,2,134,60,bay?"Shelves":"Nooks",R);
        touchButton(182,2,60,60,"<",LEFT);
        touchName("Previous spot");
        touchButton(398,2,60,60,">",RIGHT);
        touchName("Next spot");
        touchButton(488,149,134,60,"Prev piece",UP);
        touchButton(488,215,134,60,"Next piece",DOWN);
    } else if (!e->confirm)
        label(464, 20, 0, TEAL, "R1   %s", bay ? "Shelves" : "Nooks");
    roomPlan(g);
    panel(19, 305, 602, 162);
    icon(41, 319, 26,
         unknown  ? I_LOCK
         : making ? I_HAMMER
         : id     ? I_HOME
                  : I_PACK,
         unknown ? MUTED : GOLD);
    bool storing = e->confirm && !id;
    label(78, 314, 1, CREAM, "%s", pieceName(p, storing ? here : id));
    if (e->confirm) {
        label(442, 319, 0, GOLD, "%s%s", action, storing ? "?" : " here?");
    } else if (unknown)
        label(462, 317, 0, MUTED, "To discover");
    else if (id)
        label(418, 317, 0, TEAL, "%s", from ? placeName(from) : making ? "Pattern" : "Stored");
    if (making) {
        showCosts(p, id, 354);
    } else {
        const char *info = NULL;
        char line[96];
        if (unknown && id == NIGHT_GLASS && !(p->keeper & COURT_SIGNAL))
            info = "Somewhere in the mountain, a little light is waiting.";
        else if (unknown)
            info = pieceInfo(id)->source;
        else if (here && id != here) {
            snprintf(line, sizeof line, "Return %s to storage.", pieceName(p, here));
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
            info = bay ? "An empty nook. Try a chair or a pet bed."
                       : "An empty shelf. Try a gift or a lamp.";
        else if (id == NIGHT_GLASS)
            info = same ? (TOUCH_UI ? "Look up and choose your favorite sky." : "A   Look up and choose your favorite sky.")
                        : "A lantern from the old night press.";
        else if (id == BARLEY_BOX) {
            if (g->cart.songTime) {
                snprintf(line, sizeof line, "Wake me at the barley     /     %d of 6",
                         1 + (180 - g->cart.songTime) / 30);
                info = line;
            } else
                info = "Six bends from the fort to the farm.";
        } else if (id == TOR_TREE)
            info = "\"So we can see the same thing.\"   - Tor";
        else if (id == SHEPHERD_TOY)
            info = "Len left a tale in the reading chair.";
        else if (id == POT_LAMP)
            info = "A little copy of Old Bell's new house.";
        else if (id == VISITORS_CHAIR)
            info = "A bit from every town. The card says FOR WHOEVER'S NEXT.";
        else if (id == BOOK_STAND)
            info = "Walk up to it and press A. Everybody's in it.";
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
            info = bay ? "Try a new layout. Previewing is free."
                       : "Turn it to face the room or a window.";
        else
            info = "Try it here. Nothing moves until you confirm.";
        label(-320, 353, 0, unknown ? MUTED : CREAM, "%s", info);
    }
    rect(39, 385, 562, 1, GOLD, 127);
    if (e->confirm) {
        if (making && here && id != here)
            label(-320, 394, 0, CREAM, "Uses supplies. Store %s.", pieceName(p, here));
        else if (making)
            label(-320, 394, 0, CREAM, "Use supplies from your pack, then the pantry.");
        else if (!id)
            label(-320, 394, 0, CREAM, "Pick it again to bring it back for free.");
        else if (from && from != e->spot)
            label(-320, 394, 0, CREAM, "%s will be empty.", placeName(from));
        else
            label(-320, 394, 0, CREAM, "You can rearrange it again for free.");
        label(-320, 427, 0, TEAL, "A   %s and save         B   Back", action);
    } else {
        label(-320, 395, 0, CREAM, "Left / Right   Spot      Up / Down   Piece%s",
              id && !bay ? "      X   Turn" : "");
        label(-320, 427, 0, TEAL, "%s%sB   %s",
              !same && can                ? "A   Review       "
              : same && id == NIGHT_GLASS ? "A   Look up       "
              : same && id == BARLEY_BOX  ? "A   Play tune       "
                                          : "",
              here ? "Y   Store       " : "", same ? (e->fromFloor ? "Done" : "Loom") : "Cancel");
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
    // Read belongs to the original tale. It cannot tell us whether
    // the traveler has turned to Grandad's extra page since then.
    if (gift) {
        if (n == t.pages)
            label(476, 9, 0, GOLD, "Orrin's note");
        else
            label(465, 9, 0, GOLD, "Note on page %d", t.pages);
    } else if (t.read) {
        icon(477, 9, 24, I_CHECK, TEAL);
        label(510, 9, 0, TEAL, "%s", g->saved ? "Saved" : "Read");
    }
    panel(18, 293, 604, 174);
    icon(38, 307, 27,
         gift                      ? I_BELL
         : t.piece == LOFT_CUPS    ? I_TEA
         : t.piece == BRASS_WORK   ? I_HAMMER
         : t.piece == FOX_FRAME    ? I_BLOOM
         : t.piece == SHEPHERD_TOY ? I_UPDRAFT
         : t.piece == TIDE_SHIP    ? I_LAMP
                                   : I_HOME,
         GOLD);
    label(78, 302, 1, GOLD, "%s", t.title);
    label(491, 309, 0, MUTED, "Page   %d / %d", n, t.pages);
    paragraph(t.text, 40, 342, 560, CREAM);
    if (news)
        label(TOUCH_UI?-320:40,428,0,GOLD,TOUCH_UI?"Ask Orrin about the pie     Left   Back     B   Stand":"Ask Orrin about the pie");
    else if (gift && n == t.pages - 1)
        label(40, 428, 0, GOLD, "A   Read Orrin's note");
    else if (n < t.pages)
        label(40, 428, 0, TEAL, "A   Turn page");
    else
        label(40, 428, 0, GOLD, "The end");
    if (TOUCH_UI && news) return;
    if (n > 1)
        label(321, 428, 0, TEAL, "Left   Back");
    label(478, 428, 0, TEAL, "B   Stand");
}
