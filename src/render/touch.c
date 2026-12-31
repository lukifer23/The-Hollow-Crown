#include "interface.h"
#if defined(__APPLE__)
#include <ctype.h>
#include <stdlib.h>

// The original interface stores many action names in localized-looking
// strings, including conditional actions on one-off pages. Reuse the name
// and enabled state at draw time. Never infer a row from its printed text.
typedef struct { const char *word; int button; } Key;
static const Key keys[] = {
    {"L1 + stick click", L|WONDER}, {"Hold A", A}, {"Hold Y", Y}, {"Hold X", X},
    {"Hold B", B}, {"Hold R1", R}, {"Hold L1", L}, {"Hold L2", SPRINT}, {"Hold R2", SHOT},
    {"L1 + A", L|A}, {"L1 + X", L|X}, {"L1 + Y", L|Y}, {"L1 + B", L|B},
    {"L1 + R1", L|R}, {"L1 + R2", L|SHOT}, {"L1 + L2", L|SPRINT},
    {"A or R2", A}, {"A or B", A}, {"B or A", B}, {"A / B", A},
    {"Up / Down", 0}, {"Left / Right", 0}, {"Left/Right", 0}, {"Left Right", 0}, {"Up/Down", 0}, {"L1 / R1", 0}, {"L / R", 0},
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
        // Quest directions need the verb for the activity. A letter in a
        // conversation can open a station, a return trip, or a cooking page.
        {"Tap Left or Right to ready Sunsteel","Use Gear to equip Sunsteel"},
        {"Tap Left or Right.","Tap Gear, then Prev or Next."},
        {"Left and Right change the grip","Gear lets you switch weapons"},
        {"Hold Up to call","Hold Face in Gear to call"},
        {"Hold Up in open country","Hold Face in Gear in open country"},
        {"Hold Down to come","Hold Home to come"},
        {"Hold L1, tap Up","Hold Guard and tap Face in Gear"},
        {"Hold L1 and tap Up","Hold Guard and tap Face in Gear"},
        {"Hold L1 and press A for Stories","Tap Stories"},
        {"Hold L1, press A, then R1 for Questions","Tap Stories, then Questions"},
        {"Hold L1 and R2","Hold Guard and Shoot"},
        {"tap Left or Right","use Gear"},
        {"Map   Select, A","Open Map"},
        {"Check the name beside A, then press A once.","Tap the name above the controls."},
        {"the name appears beside A","the name appears above the controls"},
        {"the name beside A","the name above the controls"},
        {"A then Y under the sun","Use the stair under the sun"},
        {"A then Y at the sky wheel","Use the sky wheel"},
        {"A then Y at the split wheel","Use the split wheel"},
        {"A then Y by the boots","Climb down by the boots"},
        {"A then Y to return","Choose the return trip"},
        {"A at the sign, then Y for the wagon","Choose the wagon at the sign"},
        {"A at the sign, then Y to come home","Choose the ride home at the sign"},
        {"press A at the sign then Y","choose the wagon at the sign"},
        {"Press A at the seal, then Y","Use the seal"},
        {"A at the red gate for the gap","Use the red gate for the gap"},
        {"A at the wagon","Use the wagon"},
        {"A at the bench","Use the bench"},
        {"A at each crate","Use each crate"},
        {"A at the lamp","Use the lamp"},
        {"A at the wheel. A second time","Use the wheel. Tap again"},
        {"A at the stall","A tap at the stall"},
        {"A then X to ride home","Choose the ride home"},
        {"Press A then Y","Choose the activity"},
        {"Press A, then Y","Choose the activity"},
        {"press A then Y","choose the activity"},
        {"press A, then Y","choose the activity"},
        {"press A and then Y","choose the activity"},
        {"Press A then X","Choose the activity"},
        {"Press A, then X","Choose the activity"},
        {"press A then X","choose the activity"},
        {"press A, then X","choose the activity"},
        {"A then Y","Choose the activity"},
        {"Wait for A at each pair","Tap Go at each pair"},
        {"Lined up. A to go.","Lined up. Tap Go."},
        {"Tap left or right to steer.","Tap Port or Starboard to steer."},
        {"with Left or Right. A waits in place.","by tapping a nearby berth. Wait stays put."},
        {"A waits one stroke.","Tap Wait to skip one stroke."},
        {"Choose Left, Right or A","Choose a berth or Wait"},
        {"Wait here. Press A.","Tap Wait here."},
        {"stay by me with A","tap Wait here"},
        {"Each press is one stroke","Each tap is one stroke"},
        {"Press Y before you start.","Tap Try the clock before you start."},
        {"B stops the clock.","Tap Stop clock to stop."},
        {"X takes a stroke back.","Tap Undo."},
        {"X to undo or Y to start over.","Tap Undo or Start over."},
        {"Y again for fresh food.","Tap Start over again for fresh food."},
        {"A on a lamp takes it back.","Tap a lamp to take it back."},
        {"Y shows a good place for a lamp.","Hint shows a good place for a lamp."},
        {"Left or Right picks an eye. Down moves its crossing.","Tap the top or bottom of an eye to turn it."},
        {"All four match. Try A.","All four match. Tap Test."},
        {"Try Up or Down. L shows a turn.","Tap above or below. Hint shows a turn."},
        {"Up or Down changes hands.","Tap either hand."},
        {"Use Up or Down for a second passenger.","Tap the guest card for a second mouse."},
        {"Left or Right slides the spool.","Use the spool buttons."},
        {"Press A when level.","Tap Sail when level."},
        {"Press A when the boat is level.","Tap Sail when the boat is level."},
        {"Left and Right to change it.","Tap the arrows to change it."},
        {"Left and Right on the two rows below.","the arrows on the two rows below."},
        {"Use Up or Down to choose","Tap to choose"},
        {"Use Up or Down to reach the quilt. A reads a story","Scroll to the quilt. Tap to read a story"},
        {"A pins a note.","Tap to pin a note."},
        {"A on a second one","Tapping a second one"},
        {"A on another","Tapping another"},
        {"A on a blank","Tapping a blank"},
        {"A on one note","Tap one note"},
        {"A on the arrows","Frost on the arrows"},
        {"Y on the dry side","Glow on the dry side"},
        {"R1 before a leap","Grow before a leap"},
        {"X inside the ring","Strike inside the ring"},
        {"try A on Reed's","tap Reed's"},
        {"Try A at","Tap Action at"}, {"Try A by","Tap Action by"},
        {"Use A on","Tap Action on"}, {"Use A for","Tap Action for"},
        {"Use A beside","Tap Action beside"}, {"use A","tap Action"},
        {"All the beats match. Press X.","All the beats match. Tap Test."},
        {"X tests the turn.","Tap Test to check."},
        {"press Y for Supplies. Press Y again to cook.","tap Supplies, then Cook."},
        {"Press X for Ideas","Tap Ideas"}, {"press X for Ideas","tap Ideas"},
        {"L1 Guard","Guard"}, {"L Guard now!","Guard now!"},
        {"Press Y to compare","Tap Details to compare"}, {"Press Y for the list","Tap Details for the list"},
        {"Press R1.", "Tap Questions."}, {"press R1.", "tap Questions."},
        {"B to dismount","Tap Dodge to dismount"}, {"Press Y to swap","Tap Swap"},
        {"Swim with the stick", "Drag on the left to swim"},
        {"A pulls the sled", "Tap Pull to move the sled"}, {"A turns", "Tap to turn"},
        {"L points to", "Hint points to"}, {"L shows one", "Hint shows one"},
        {"Press R at the frame", "Tap Test at the frame"}, {"R for roots", "Grow for roots"},
        {"Jump with Y", "Tap Jump"}, {"R thaw", "Tap to thaw"},
        {"Footprints!   /   A   Read","Footprints!   /   Tap Action to read"},
        {"Iron cool   /   A   Reach in","Iron cool   /   Tap Action to reach in"},
        {"Steer with the stick or Left / Right","Drag on the left to steer"},
        {"Move with the stick or arrows","Drag on the left to move"},
        {"A takes a step", "Tap Step to cross"}, {"X moves", "Low moves"},
        {"Y moves", "High moves"}, {"Y backs", "High backs"},
        {"R2 then Y for a path home to the bell.", "Open Waypoints for a path home."},
        {"press X for stories", "tap Stories"}, {"Press R1 for Questions", "Tap Questions"},
        {"Press R1 to ask", "Tap Questions to ask"}, {"Press R1 for", "Tap Questions for"},
        {"with A", "with Action"}, {"and A", "and Action"}, {"or A", "or Action"},
        {"Dodge with B", "Tap Dodge"}, {"Press Y to jump", "Tap Jump"},
        {"Hold forward and Y", "Move forward and hold Jump"},
        {"B on the roots", "Dodge on the roots"}, {"L1 + stick click", "Grow"},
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
        {"X", "Attack"}, {"Y", "Jump"}, {"B", "Dodge"}, {"L","Guard"}, {"R","Cast"}
    };
    size_t n = 0;
    for (const char *p = source; *p && n + 1 < capacity;) {
        const char *replacement = NULL;
        if ((p == source || !isalnum((unsigned char)p[-1])) &&
            isalpha((unsigned char)*p)) {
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
    int r = h >= 38 ? 9 : 6;
    touchBox(x,y,w,h,r,primary ? 0x67cbbd : 0x486780,240);
    touchBox(x+1,y+1,w-2,h-3,r-1,primary ? 0x174d50 : 0x20364b,253);
    drawText(x+inset, y+(h-24)/2, 0, primary ? GOLD : CREAM, name, w-12);
    touchCell(x, y, w, h, TOUCH_ACTION, 0, button);
    touchName(name);
}

// At a stop the player and its pin can project to the same pixel. Keep
// the pin in place and give the player an adjacent, connected label.
static bool nearPin(int x, int y, int w, int h) {
    for (int i=0; i<appleDisplay.count; ++i) {
        const TouchRegion *r = appleDisplay.regions+i;
        if ((r->target == TOUCH_MARK || r->target == TOUCH_REGION) &&
            abs(r->x+r->w/2-x) < w && abs(r->y+r->h/2-y) < h) return true;
    }
    return false;
}
void touchLocation(int x, int y, enum TouchTarget target) {
    if (!TOUCH_UI) return;
    if (nearPin(x,y,12,12)) {
        static const int dx[] = {0,1,-1,1,-1,1,-1,0};
        static const int dy[] = {-1,-1,-1,0,0,1,1,1};
        for (int j=1; j<=3; j++) for (int i=0; i<COUNT(dx); ++i) {
            int u = x+54*j*dx[i], v = y+48*j*dy[i];
            if (u < 72 || u > 331 || v < 101 || v > 378 || nearPin(u,v,42,32)) continue;
            for (int k=7; k<=48*j; k++)
                rect(x+54*dx[i]*k/48-1,y+dy[i]*k-1,2,2,CREAM,218);
            rect(u-28,v-19,56,38,0x245d59,247);
            rect(u-28,v+17,56,2,TEAL,225);
            drawText(u-16,v-11,0,CREAM,"You",42);
            touchCell(u-28,v-19,56,38,target,0,0);
            touchName("Your position");
            return;
        }
    }
    touchCell(x-17,y-17,34,34,target,0,0);
    touchName("Your position");
}

typedef struct { int button, width; bool hold; char name[192]; } Action;
static struct {
    int count, last;
    int site;
    Action items[32];
} toolbar;

static void stripSpaces(char *s) {
    char *end = s + strlen(s);
    while (end != s && end[-1] == ' ') *--end = 0;
}

static Action commandName(int button, const char *name, bool hold) {
    Action item = {.button = button, .hold = hold};
    touchWording(name, item.name, sizeof item.name);
    return item;
}
static int rowWidth(Action *items, int n, bool footer) {
    int width = -6;
    for (int i=0; i<n; ++i) {
        int w = textWidth(items[i].name, 0) + (footer ? 24 : 16);
        items[i].width = w < 64 ? 64 : w;
        width += items[i].width + 6;
    }
    return width;
}
static void drawActions(int x, int top, int h, Action *items, int n, bool footer) {
    int width = rowWidth(items, n, footer);
    int center = x < 0 ? -x : 0;
    int limit = x < 0 ? (center < 320 ? center : 640-center)*2 - 36 : 625 - x;
    if (limit < 40) limit = 40;
    float fit = width > limit ? (float)limit / width : 1.f;
    if (x < 0) x = center - (int)(width*fit)/2;
    for (int i=0; i<n; ++i) {
        int w = (int)((items[i].width+6)*fit)-6;
        if (w >= 20) {
            touchButton(x,top,w,h,items[i].name,items[i].button);
            if (items[i].hold && appleDisplay.count)
                appleDisplay.regions[appleDisplay.count-1].target = TOUCH_PRESS;
        }
        x += w + 6;
    }
}

// Some puzzle panels used three text baselines just 22 pixels apart.
// Measure the complete action set before laying out a shared bottom row.
// Keep controls inside a specific card or beside artwork at their source.
void touchBeginActions(void) {
    toolbar.count = toolbar.last = 0;
    toolbar.site = 0;
}
void touchStartPrompt(int baseline) { toolbar.site = baseline; }

// Fit both a site and its optional second action between the UIKit
// controls. Keep the printed names and hit rectangles together.
static void siteActions(void) {
    DFPrompt p = appleDisplay.prompt;
    int n = toolbar.count, gap = 8;
    int span = p.w - (n-1)*gap, total = 0;
    if (span <= 0 || p.h <= 0 || !n) return;
    int minimum = (int)fmin(84,span/n);
    for (int i=0; i<n; ++i) {
        Action *a = &toolbar.items[i];
        a->width = (int)fmax(minimum,textWidth(a->name,0)+52);
        total += a->width;
    }
    int available = (int)fmin(total,span);
    int x = p.x + (span-available)/2;
    for (int i=0; i<n; ++i) {
        Action *a = &toolbar.items[i];
        int w = i+1 == n ? available :
                minimum+(int)((available-minimum*(n-i))*(a->width-minimum)/
                              fmax(1,total-minimum*(n-i)));
        bool primary = a->button == A;
        int radius = p.h/2;
        touchBox(x,p.y,w,p.h,radius,primary ? GOLD : TEAL,246);
        touchBox(x+2,p.y+2,w-4,p.h-4,radius-2,primary ? 0x14464d : INK,249);
        int left = 14;
        if (w >= textWidth(a->name,0)+45) {
            int symbol = primary ? I_PIN : a->button == (L|A) ? I_BOOK : I_SPARK;
            icon(x+12,p.y+(p.h-22)/2,22,symbol,primary ? GOLD : TEAL);
            left = 39;
        }
        int len = textWidth(a->name,0), room = w-left-13;
        drawText(x+left+(room>len ? (room-len)/2 : 0),p.y+(p.h-24)/2,0,CREAM,a->name,room);
        touchCell(x,p.y,w,p.h,a->hold ? TOUCH_PRESS : TOUCH_ACTION,0,a->button);
        touchName(a->name);
        available -= w;
        total -= a->width;
        x += w+gap;
    }
}
static void actionLine(int x, int y, Action *items, int n) {
    bool footer = y >= 372 && x < 0 && appleDisplay.page != PLAY;
    if (((footer && x == -320) || (toolbar.site && y == toolbar.site)) &&
        toolbar.count+n <= COUNT(toolbar.items)) {
        if (toolbar.last < y) toolbar.last = y;
        for (int i=0; i<n; i++) {
            int j = 0;
            while (j < toolbar.count && (toolbar.items[j].button != items[i].button ||
                   strcmp(toolbar.items[j].name, items[i].name))) ++j;
            if (j == toolbar.count) toolbar.items[toolbar.count++] = items[i];
        }
        return;
    }
    int h = footer ? 38 : 27;
    drawActions(x,y-(h-24)/2,h,items,n,footer);
}

static void nearbyPlaces(void) {
    // Only the modal remains hittable. Choosing a name focuses its normal
    // map card, so following and setting a pin still need confirmation.
    appleDisplay.count = 0;
    int count = appleDisplay.nearby.count, first = appleDisplay.nearby.first;
    int rows = count < NEARBY_ROWS ? count : NEARBY_ROWS;
    int top = (480-98-rows*46)/2;
    rect(0,0,640,480,INK,158);
    panel(66,top,508,98+rows*46);
    label(89,top+15,1,GOLD,"Nearby places");
    touchButton(456,top+10,98,44,"Close",0);
    appleDisplay.regions[appleDisplay.count-1].target = TOUCH_DISMISS;
    for (int i=0; i<rows; i++) {
        int y = top+62+i*46;
        const TouchRegion *p = &appleDisplay.nearby.points[first+i];
        rect(85,y,456,43,i ? 0x1d2f48 : SELECTED,250);
        icon(101,y+10,23,p->value ? I_PIN : I_PEOPLE,i ? TEAL : GOLD);
        drawText(137,y+10,0,CREAM,p->name,388);
        touchCell(85,y,456,43,TOUCH_CHOICE,first+i,0);
        touchName(p->name);
    }
    if (count > rows) {
        int track = rows*46, thumb = track*rows/count;
        rect(550,top+62,4,track,INK,255);
        rect(550,top+62+first*(track-thumb)/(count-rows),4,thumb,TEAL,255);
        label(-320,top+62+track,0,MUTED,"%d to %d of %d",first+1,first+rows,count);
    } else label(-320,top+62+rows*46,0,MUTED,"Tap a place to see its map card.");
}
void touchFinishActions(void) {
    if (!TOUCH_UI) return;
    if (appleDisplay.nearby.count) {
        touchBeginActions();
        nearbyPlaces();
        return;
    }
    if (!toolbar.count) return;
    if (toolbar.site) {
        siteActions();
        touchBeginActions();
        return;
    }
    Action *items = toolbar.items;
    int n = toolbar.count;
    int width = rowWidth(items,n,true);
    int y = toolbar.last-9;
    if (y > 432) y = 432;
    if (width <= 755 || n < 3) {
        drawActions(-320,y,42,items,n,true);
    } else {
        int split = 1, left = -6, best = width;
        for (int i=1; i<n; i++) {
            left += items[i-1].width+6;
            int right = width-left-6;
            int longer = left > right ? left : right;
            if (longer < best) split = i, best = longer;
        }
        drawActions(-320,395,37,items,split,true);
        drawActions(-320,437,37,items+split,n-split,true);
    }
    touchBeginActions();
}

// Leave the same room for the player, guard and spells throughout a fight.
// Context text can change every tick, but a held target must stay put.
void touchDuel(const Game *g, const char *hint, int recovery, int total, int frost, int glow, int vine) {
    if (!TOUCH_UI) return;
    const char *line = hint ? hint : "";
    if (begins(line,"L   ")) line = "Guard as the blow lands or dodge.";
    else if (begins(line,"Y   ") || begins(line,"X   ") || begins(line,"A   ")) line += 4;
    else if (begins(line,"Bare! X")) line = "Bare! Attack to take off one catch.";
    char clean[192];
    touchWording(line,clean,sizeof clean);
    drawText(-320,386,0,TEAL,clean,565);
    touchHoldButton(19,416,81,46,"Guard",L);
    touchButton(105,416,81,46,"Dodge",B);
    const int keys[] = {A,Y,R};
    const char *const names[] = {"Frost","Glow","Grow"};
    int left[] = {frost,glow,vine};
    for (int i=0; i<3; ++i) if (handLearned(g->p.school,i)) {
        int x = 191+86*i;
        touchButton(x,416,81,46,names[i],keys[i]);
        if (left[i]) rect(x,416,81,3,TEAL,255);
        if (recovery && total) rect(x,459,(int)clamp(81.f*recovery/total,1,81),3,RUST,255);
    }
    touchButton(449,416,81,46,"Pause",START);
    touchHoldButton(535,416,86,46,g->p.weapon == BOW ? "Bow" : "Attack",X);
}

// Flight needs simultaneous steering, elevation and an action. Keep the
// center of the sky clear for the dragon, incoming weather and the target.
void touchFlight(const Game *g) {
    const WindTrip *w = &g->winds;
    bool peak = w->peak.here;
    bool kite = !peak && w->near == GO_KITE + 1;
    touchCell(16,12,133,42,TOUCH_ACTION,0,LEFT);
    touchName("Previous destination");
    touchCell(149,12,176,42,TOUCH_ACTION,0,RIGHT);
    touchName("Next destination");
    touchButton(16,54,86,44,"Land",START);
    touchButton(16,104,86,45,"Guide",UP);
    touchHoldButton(16,157,86,45,"Home",DOWN);
    touchHoldButton(16,352,86,49,"Boost",SPRINT);
    touchHoldButton(530,184,94,49,"Rise",Y);
    touchHoldButton(530,241,94,49,"Dive",B);
    touchButton(530,298,94,49,"Loop",X);
    touchButton(512,355,112,52,peak ? "Breathe" : kite ? "Catch" : "Flap",A);
    if (w->racing) touchButton(16,210,119,44,"Practice",L);
    if (w->racing || w->done) touchButton(16,262,119,44,w->racing ? "Restart" : "Again",R);
    else if (!peak && w->goal == GO_LOFT && carryingFurl(&g->p) && w->lee < 2)
        touchButton(16,210,128,44,w->direct ? "White flags" : "Fly direct",R);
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
                    items[count++] = commandName(key->button, name, begins(key->word,"Hold "));
                } else if (begins(name, "Zoom")) {
                    items[count++] = commandName(L,"Zoom -",false);
                    items[count++] = commandName(R,"Zoom +",false);
                } else if (!strcmp(name, "Places") && appleDisplay.page == MAP) {
                    items[count++] = commandName(RIGHT,"Places",false);
                } else if (!strcmp(name,"Index") && appleDisplay.page == FIELD_GUIDE) {
                    items[count++] = commandName(DOWN,"Index",false);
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
    if (toolbar.site && y == toolbar.site) {
        DFPrompt p = appleDisplay.prompt;
        int width = (int)fmin(p.w,textWidth(clean,0)+32);
        int center = p.x+p.w/2;
        touchBox(center-width/2,p.y,width,p.h,p.h/2,INK,226);
        drawText(-center,p.y+(p.h-24)/2,0,color,clean,width-20);
        return true;
    }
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
