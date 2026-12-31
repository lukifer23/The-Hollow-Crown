#include "interface.h"
#if defined(__APPLE__)
#include <ctype.h>

// The original interface stores many action names in localized-looking
// strings, including conditional actions on one-off pages. Reuse the name
// and enabled state at draw time. Never infer a row from its printed text.
typedef struct { const char *word; int button; } Key;
static const Key keys[] = {
    {"L1 + A", L|A}, {"L1 + X", L|X}, {"L1 + Y", L|Y}, {"L1 + B", L|B},
    {"L1 + R1", L|R}, {"L1 + R2", L|SHOT}, {"L1 + L2", L|SPRINT},
    {"A or B", A}, {"B or A", B}, {"A / B", A},
    {"Up / Down", 0}, {"Left / Right", 0}, {"L1 / R1", 0}, {"L / R", 0},
    {"L2 / R2", 0}, {"D-pad", 0}, {"Stick", 0}, {"Arrows", 0},
    {"START", START}, {"SELECT", SELECT}, {"Start", START}, {"Select", SELECT},
    {"L1", L}, {"R1", R}, {"L2", SPRINT}, {"R2", SHOT},
    {"Left", LEFT}, {"Right", RIGHT}, {"Down", DOWN}, {"Up", UP},
    {"A", A}, {"B", B}, {"X", X}, {"Y", Y}, {"L", L}, {"R", R}
};

static bool begins(const char *s, const char *word) {
    return !strncmp(s, word, strlen(word));
}
static const Key *prefix(const char *s) {
    for (int i = 0; i < COUNT(keys); ++i) {
        const char *word = keys[i].word;
        if (!begins(s, word)) continue;
        const char *end = s + strlen(word);
        if (begins(end, "  ") || (!*end && strlen(word) > 2 && !keys[i].button))
            return keys + i;
    }
    return NULL;
}

// Inline directions also occur in story prose. Do this before measuring
// paragraphs, so translated instructions still wrap within their panel.
void touchWording(const char *source, char *out, size_t capacity) {
    static const struct { const char *from, *to; } terms[] = {
        {"R2 then Y for a path home to the bell.", "Open Waypoints for a path home."},
        {"Hold A to", "Hold to"}, {"Hold A", "Hold Action"}, {"hold A", "hold Action"},
        {"Press Start", "Tap Pause"}, {"press Start", "tap Pause"},
        {"Click a stick", "Tap Guide"}, {"click a stick", "tap Guide"},
        {"Left stick", "Move"}, {"Right stick", "Look"},
        {"Left / Right", "Swipe sideways"}, {"Up / Down", "Scroll"},
        {"L1 + A", "Stories"}, {"L1 + X", "Guard + Attack"}, {"L1 + Y", "Guard + Jump"},
        {"L1 + R1", "Guard + Cast"}, {"L1 + R2", "Guard + Shoot"},
        {"Start + Select", "Pause"}, {"Select then Left twice", "Book, then Outfits"},
        {"X can bring them back later.", "Restore brings them back later."},
        {"X can still bring them back.", "Restore brings them back."},
        {"Let go of A first", "Lift your finger first"},
        {"Press A", "Tap Action"}, {"press A", "tap Action"}, {"Tap A", "Tap Action"},
        {"tap A", "tap Action"}, {"A to", "Action to"},
        {"Hold L2", "Hold Run"}, {"Press L2 once", "Tap Run once"},
        {"L1", "Guard"}, {"R1", "Cast"}, {"L2", "Run"}, {"R2", "Shoot"},
        {"left stick", "movement pad"}, {"right stick", "camera drag"},
        {"D-pad", "Swipe"}, {"Select", "Book"}, {"START", "Pause"}, {"SELECT", "Book"},
        {"X", "Attack"}, {"Y", "Jump"}, {"B", "Dodge"}
    };
    size_t n = 0;
    for (const char *p = source; *p && n + 1 < capacity;) {
        const char *replacement = NULL;
        if ((p == source || !isalnum((unsigned char)p[-1])) &&
            strchr("APCHLRXYBSDUTchplrt", *p)) {
            for (int i = 0; i < COUNT(terms); ++i) {
                if (*p != terms[i].from[0] || !begins(p, terms[i].from)) continue;
                size_t len = strlen(terms[i].from);
                if (isalnum((unsigned char)p[len]) || p[len] == '\'') continue;
                replacement = terms[i].to;
                p += len;
                break;
            }
        }
        if (!replacement) out[n++] = *p++;
        else while (*replacement && n + 1 < capacity) out[n++] = *replacement++;
    }
    out[n] = 0;
}

void touchButton(int x, int y, int w, int h, const char *name, int button) {
    if (!TOUCH_UI) return;
    int length = textWidth(name, 0);
    int inset = length + 12 <= w ? (w - length) / 2 : 6;
    bool primary = button == A;
    rect(x, y, w, h, primary ? 0x245d59 : 0x293f56, 247);
    rect(x, y+h-2, w, 2, primary ? TEAL : 0x52718a, 221);
    drawText(x+inset, y+(h-24)/2, 0, primary ? GOLD : CREAM, name, w-12);
    touchCell(x, y, w, h, TOUCH_ACTION, 0, button);
    touchName(name);
}

typedef struct { int button; char *name; int width; } Action;
static void stripSpaces(char *s) {
    char *end = s + strlen(s);
    while (end != s && end[-1] == ' ') *--end = 0;
}

static void actionLine(int x, int y, Action *items, int n) {
    int width = -6;
    bool footer = y >= 380 && x < 0 && appleDisplay.page != PLAY;
    for (int i = 0; i < n; ++i) {
        int w = textWidth(items[i].name, 0) + (footer ? 28 : 16);
        items[i].width = w < 64 ? 64 : w;
        width += items[i].width + 6;
    }
    int center = x < 0 ? -x : 0;
    int limit = x < 0 ? (center < 320 ? center : 640-center)*2 - 46 : 616 - x;
    if (limit < 40) limit = 40;
    float fit = width > limit ? (float)limit/width : 1.f;
    if (x < 0) x = center - (int)(width*fit)/2;
    int h = footer ? 38 : 27;
    int top = y - (h-24)/2;
    for (int i = 0; i < n; ++i) {
        int w = (int)((items[i].width+6)*fit)-6;
        if (w >= 20) touchButton(x, top, w, h, items[i].name, items[i].button);
        x += w+6;
    }
}

// A prompt has a reserved double-space after the key. This preserves
// articles ("A new friend"), initials, single letters in the name editor,
// and normal prose that happens to contain an action word.
bool touchLabel(int x, int y, int size, Color color, char *line) {
    if (!*line || !line[1]) return false;
    if (appleDisplay.page == PLAY && begins(line, "X   Attack       L1")) return true;
    if (begins(line, "< >   Filter")) return true;
    char *s = line;
    while (*s == ' ') ++s;
    const Key *key = prefix(s);
    // A row can combine a live count or story status with a trailing action.
    // Preserve the status and leave its button separately hittable.
    if (!size && !key && strlen(s) > 3) {
        for (char *p = s+2; *p; ++p) {
            if (p[-2] != ' ' || p[-1] != ' ' || *p == ' ' || !(key = prefix(p))) continue;
            p[-1] = 0;
            stripSpaces(s);
            size_t len = strlen(s);
            if (len && s[len-1] == '/') s[len-1] = 0;
            stripSpaces(s);
            char clean[256];
            touchWording(s, clean, sizeof clean);
            int prefixWidth = textWidth(clean,0);
            int left = x < 0 ? -x - (prefixWidth+textWidth(p,0))/2 : x;
            if (left < 24) left = 24;
            int room = 598-left-textWidth(p,0);
            if (room < 60) room = 60;
            if (prefixWidth > room) prefixWidth = room;
            drawText(left,y,0,color,clean,prefixWidth);
            x = left+prefixWidth+12;
            s = p;
            break;
        }
    }
    if (key && !size) {
        Action items[10];
        int count = 0;
        while (key && count < COUNT(items)-1) {
            char *name = s + strlen(key->word);
            while (*name == ' ') ++name;
            const Key *next = prefix(name);
            char *p = name;
            if (!next) {
                for (; *p; ++p) {
                    if (p > name+1 && p[-1] == ' ' && p[-2] == ' ' && *p != ' ' &&
                        (next = prefix(p))) {
                        p[-1] = 0;
                        break;
                    }
                }
            }
            if (p != name) {
                stripSpaces(name);
                if (key->button && *name) {
                    items[count++] = (Action){key->button, name, 0};
                } else if (begins(name, "Zoom")) {
                    items[count++] = (Action){L, "Zoom -", 0};
                    items[count++] = (Action){R, "Zoom +", 0};
                } else if (!strcmp(name, "Places") && appleDisplay.page == MAP) {
                    items[count++] = (Action){RIGHT, "Places", 0};
                } else if (isdigit((unsigned char)*name)) {
                    drawText(x,y,0,color,name,0);
                }
            }
            s = p;
            key = next;
        }
        if (count) actionLine(x, y, items, count);
        return true;
    }

    char clean[512];
    touchWording(line, clean, sizeof clean);
    if (!strcmp(clean, line)) return false;
    int width = x < 0 ? 2 * (-x < 320 ? -x : 640+x) - 20 : 632-x;
    if (x < 0 && textWidth(clean, size) > width) x = -x-width/2;
    drawText(x,y,size,color,clean,width);
    return true;
}

#include "handbook.h"
#include "level.h"

void touchPause(const Game *g, const char *journey) {
    int top = g->card ? 81 : 36;
    int spacing = g->card ? 42 : 47;
    panel(28, top, 584, 468-top);
    icon(52, top+18, 36, I_BELL, GOLD);
    drawText(103, top+9, 1, GOLD, places[g->p.area].name, 470);
    drawText(104, top+44, 0, TEAL, journey, 470);
    const char *primary[] = {"Resume", "What next?", "Field notes", "Save now", "Settings",
                             "Touch controls", "Save and return to title"};
    const char *secondary[] = {"Quests", "Story", "World map", "Travels", "Portrait", "Recap"};
    const int buttons[] = {X, Y, L, R, SPRINT, SHOT};
    for (int i=0; i<7; ++i) {
        int y = top+78+i*spacing;
        bool hot = i == g->row;
        rect(49, y, 304, spacing-4, hot ? SELECTED : 0x1d2f48, 252);
        if (hot) rect(49, y, 4, spacing-4, GOLD, 255);
        drawText(65, y+(spacing-28)/2, 0, hot ? GOLD : CREAM, primary[i], 281);
        if (i == 3 && g->saved) drawText(262, y+(spacing-28)/2, 0, TEAL, "Saved", 80);
        touchRegion(49, y, 304, spacing-4, i, A, 0);
        touchName(primary[i]);
        if (i < 6)
            touchButton(371, y, 220, spacing-4, secondary[i], buttons[i]);
    }
}

void touchSettings(const Game *g) {
    const Settings *s = &g->opt;
    const char *names[] = {"Difficulty", "Default guide", "Aim assist", "Look speed", "Invert vertical",
                           "Master volume", "Music", "Effects", "World detail", "Performance",
                           "Movement dead zone", "Steady camera", "View", "Running", "Auto turn"};
    const char *mode[] = {"Story", "Adventure", "Legend"};
    const char *running[] = {"Hold Run", "Tap Run", "Always"};
    const char *detail[] = {"Low", "Balanced", "High", "Ultra"};
    const char *values[] = {mode[s->mode], s->guide && s->trail ? "With lights" : NULL,
                            NULL,NULL,NULL,NULL,NULL,NULL,detail[s->res],NULL,NULL,
                            s->steady ? "On" : "Off", s->firstPerson ? "First person" : "Third person",
                            running[s->running], NULL};
    int numbers[] = {0,s->guide,s->assist,s->speed,s->invert,s->volume,s->music,s->effects,
                     0,s->stats,deadPercent(s->deadzone),
                     s->steady,s->firstPerson,s->running,s->follow};
    panel(30, 10, 580, 460);
    label(52, 23, 1, GOLD, "Settings");
    if (!g->shelf.settings) touchButton(412, 20, 171, 39, "My guide", Y);
    int first = touchList(g->row, COUNT(names), 8, g->row-3);
    for (int i=first; i<first+8; i++) {
        int y = 68 + (i-first)*42;
        rect(46, y, 535, 40, i == g->row ? SELECTED : 0x1c2d45, 255);
        drawText(57, y+8, 0, i == g->row ? GOLD : CREAM, names[i], 230);
        char val[32];
        if (i == 10) snprintf(val, sizeof val, "%d%%", numbers[i]);
        else if (i == 3 || (i >= 5 && i <= 7)) snprintf(val, sizeof val, "%d", numbers[i]);
        else snprintf(val, sizeof val, "%s", values[i] ? values[i] : numbers[i] ? "On" : "Off");
        drawText(440-textWidth(val,0)/2, y+8, 0, TEAL, val, 160);
        rect(294, y, 49, 40, 0x324d61, 255);
        rect(530, y, 51, 40, 0x324d61, 255);
        label(-318, y+8, 0, CREAM, "-");
        label(-555, y+8, 0, CREAM, "+");
        touchRegion(46, y, 246, 41, i, 0, 0);
        touchName(names[i]);
        touchRegion(294, y, 52, 41, i, LEFT, 0);
        char action[80];
        snprintf(action,sizeof action,"Decrease %s",names[i]);
        touchName(action);
        touchRegion(346, y, 235, 41, i, RIGHT, 0);
        snprintf(action,sizeof action,"Increase %s, %s",names[i],val);
        touchName(action);
    }
    rect(590, 68, 4, 334, 0x34435b, 255);
    rect(590, 68 + 334*first/COUNT(names), 4, 334*8/COUNT(names), GOLD, 255);
    label(54, 424, 0, MUTED, "%d / %d", g->row+1, COUNT(names));
    touchButton(333, 414, 248, 43, "Save and back", B);
}

static FieldLeaf touchNotes(const Save *p, int page, FieldInk *ink) {
    switch (page) {
    case NOTE_FEET:
        return (FieldLeaf){"On foot", {
            {"Drag on the left", "Walk in any direction."}, {"Drag on the right", "Turn and look around."},
            {"Action", "Talk or use the nearest object."}, {"Run", "Move faster while walking."},
            {"Jump", p->secondFire ? "Hold to glide." : "Leap over obstacles."},
            {"Gear", "Face ahead or use an item."}, {"Book", "Open your journal."},
            {"Pause", "Save, change settings or rest."}}};
    case NOTE_ROUTE:
        return (FieldLeaf){"Pick up a trail", {
            {"Pause", "Open Recap to retrace your steps."}, {"Guide", "Find something to do."},
            {"Swipe up or down", "Scroll through lists and tasks."}, {"Tap a row", "Read its details."},
            {"Swipe sideways", "Change tabs or turn a page."}, {"Track quest", "Follow it and clear your pin."},
            {"Map", "View your route or tap a place."}, {"Waypoints", "Drag the cursor. Pinch to zoom."}}};
    case NOTE_FRIENDS:
        return (FieldLeaf){"Finding friends", {
            {"Book", "Open Friends."}, {"Swipe up or down", "Find a name or a clue."},
            {"Tap a clue", "Follow the story or visit."}, {"Guide", "Ask for something to do."},
            {"People", "See who you know on the map."}, {"Notices", "Read the board from your book."},
            {"At a doorway", "Tap the name to go inside."}, {"After going in", "Look for the name at the top."}}};
    case NOTE_PACK:
        return (FieldLeaf){"In your pack", {
            {"Book", "Tap Pack in your journal."}, {"Tap a weapon", "Check its strength and reach."},
            {"Equip", "Carry the chosen weapon."}, {"Supplies", "Check or use an item."},
            {"Money", "Look at your purse."}, {"Skills", "See your training and ranks."},
            {"Bestiary", "Read about wildlife."}, {"Hold Guard", "Wait for the sketch to finish."}}};
    case NOTE_GUARD:
        return (FieldLeaf){"Ready for danger", {
            {"Weapons", "Ask at the Brindlewick forge."}, {"Gear", "Change weapons or use an item."},
            {"Attack", "Strike with your weapon."}, {"Guard", "Hold to block a hit."},
            {"Dodge", "Roll away from danger."}, {"Cast", "Cast a spark."},
            {"Shoot", "Shoot an arrow."}, {"Guard and Shoot", "Release Shoot at full draw."}}};
    case NOTE_HOME:
        return (FieldLeaf){"Out and about", {
            {"World map", "Open it from Pause."}, {"Road signs", "Tap a destination to read it."},
            {"At a waybell", "Choose a stop, then travel."}, {"Low health", "Visit the Brindlewick bell."},
            {"Fishing", "Hold and release to reel in."}, {"Your catch", "Keep it inside the band."},
            {"Mining", "Look for rocks with a blue seam."},
            {p->flags & DEED ? "At home" : "At the bell", p->flags & DEED ? "Tap Room to move furniture." : "Read the board for work."}}};
    case NOTE_KEEP: {
        FieldLeaf leaf = fieldLeaf(p, page, ink);
        leaf.lines[0] = (FieldLine){"Pause", "Tap Save now."};
        leaf.lines[6].name = "Story";
        leaf.lines[7].name = "Travels";
        return leaf;
    }
    case NOTE_SPELLS: {
        FieldLeaf leaf = fieldLeaf(p, page, ink);
        for (int i=0; i<NOTE_ROWS && leaf.lines[i].name; i++) {
            const char *s = leaf.lines[i].name;
            if (!strcmp(s, "A")) leaf.lines[i].name = "Action";
            if (!strcmp(s, "Y")) leaf.lines[i].name = "Jump";
            if (!strcmp(s, "Click a stick")) leaf.lines[i].name = "Guide";
            if (!strcmp(s, "L2 in Skills")) leaf.lines[i].name = "Skills";
        }
        return leaf;
    }
    default: {
        FieldLeaf leaf = fieldLeaf(p, page, ink);
        snprintf(ink->purse, sizeof ink->purse, "%d / %d coins. Open Money.", p->gold, MAX_COINS);
        leaf.lines[6].use = "Open Skills and check Sunmarks.";
        return leaf;
    }
    }
}

void touchHelp(const Game *g) {
    bool intro = g->page == PAD_CHECK;
    FieldInk ink;
    FieldLeaf leaf = touchNotes(&g->p, intro ? NOTE_FEET : g->row, &ink);
    panel(17,16,606,448);
    icon(40,38,32,I_BOOK,GOLD);
    label(86,29,1,GOLD,"%s",intro ? "Touch controls" : leaf.title);
    if (!intro) label(506,44,0,TEAL,"%d / %d",g->row+1,fieldLeaves(&g->p));
    for (int i=0; i<NOTE_ROWS && leaf.lines[i].name; i++) {
        int y = 95+i*39;
        if (!(i&1)) rect(34,y-5,572,36,0x2d405e,187);
        char name[96], use[192];
        touchWording(leaf.lines[i].name, name, sizeof name);
        touchWording(leaf.lines[i].use, use, sizeof use);
        drawText(45,y,0,TEAL,name,185);
        drawText(247,y,0,CREAM,use,348);
    }
    if (intro) touchButton(206,412,228,41,"Back",B);
    else {
        touchButton(38,412,174,41,"Previous",L);
        touchButton(227,412,184,41,"Back",B);
        touchButton(426,412,174,41,"Next",R);
    }
}
#endif
