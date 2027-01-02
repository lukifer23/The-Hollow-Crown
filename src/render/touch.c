#include "interface.h"
#if defined(__APPLE__)
#include <ctype.h>
#include "standing.h"
#include "DFTouchInput.h"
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

// A combat cue can be both a warning and a direct action. Separate
// the action before translating its text so "Jump" is said just once.
int touchCue(const char *source,char *out,size_t capacity) {
    const Key *key=prefix(source);
    if (key && key->button) {
        source+=strlen(key->word);
        while (*source==' ') ++source;
    }
    touchWording(source,out,capacity);
    return key ? key->button : 0;
}

// Inline directions also occur in story prose. Do this before measuring
// paragraphs, so translated instructions still wrap within their panel.
void touchWording(const char *source, char *out, size_t capacity) {
    static const struct { const char *from, *to; } terms[] = {
        // Quest directions need the verb for the activity. A letter in a
        // conversation can open a station, a return trip, or a cooking page.
        // The same shoulder button takes a Needle at the sled and
        // casts in the field. Resolve the location before single keys.
        {"Press R1 before a new sled trip.", "Tap Take Needle before a new sled trip."},
        {"Take the Needle with R1 before a trip.", "Tap Take Needle before you begin."},
        {"R1 before the next sled trip.", "Tap Take Needle before a trip."},
        {"X undoes a step. B keeps your place.", "Tap Undo to go back a step. Leave keeps your place."},
        {"Catch a blow with L1 just as it lands.", "Tap Guard just as the blow lands."},
        {"The spring lets you answer with X", "The spring lets you attack"},
        {"press A to wake the lift.", "tap the lift to wake it."},
        {"Cast Glow with L1 + Y.", "Slide from Guard to Glow."},
        {"catch a blow just in time with L1.", "tap Guard just as a blow lands."},
        {"Press A to weave a shelter.", "Tap the tree to weave a shelter."},
        {"Press A to tuck it under a stone.", "Tap 'A windfall' to tuck it under a stone."},
        {"Stand still and hold L1.", "Stand still and hold the sketch prompt."},
        {"Press A to look at the cups. Press Y, then tap A twice.",
         "Choose 'Tap the mug'. Use 'Tap the cup' twice."},
        {"At the kiln southwest of the boat press A, then Y.",
         "At the kiln southwest of the boat, choose 'Turn the wheel'."},
        {"Go back to the boat. Press A then Y.", "Go back to the boat and choose 'Trade pots'."},
        {"Visit the old boat again. Press A then Y to hang the tiny cup with a light in it.",
         "At the boat, choose 'Hang lamp', then 'Light the lamp'."},
        {"hold L1. Press Y for Glow, then click a stick for Growing.",
         "slide from Guard to Glow. Then slide from Guard to Grow."},
        {"Hold L1 and click a stick. Let go of L1.", "Slide from Guard to Grow and lift."},
        {"Hold L1 and click either stick for Growing.", "Hold Guard, slide to Grow and lift."},
        {"Hold L1 and click either stick here.", "Hold Guard here, slide to Grow and lift."},
        {"Hold L1 and click either stick.", "Slide from Guard to Grow and lift."},
        {"Now hold L1 and click a stick", "Slide from Guard to Grow and lift"},
        {"hold L1 and click a stick", "slide from Guard to Grow"},
        {"Hold L1 and tap Y here.", "Slide from Guard to Glow here."},
        {"Find the pip with A first", "Tap the pip first"},
        {"Glow with L1 and Y. Freeze it with L1 and A.", "Slide from Guard to Glow. Then slide from Guard to Frost."},
        {"Hold L1 and tap A here to cool the iron.", "Slide from Guard to Frost to cool the iron."},
        {"Hold L1 and tap Y to shine Glow on the stitches.", "Slide from Guard to Glow to light the stitches."},
        {"reach in with A.", "tap Reach in."},
        {"L1 + A   Freeze the light", "Slide from Guard to Frost"},
        {"Let go of L1 and reach in with A", "Lift and tap Reach in"},
        {"L1 + Y for Glow.", "Slide from Guard to Glow."},
        {"L1 + A to chill a foe.", "Slide from Guard to Frost to chill a foe."},
        {"Press A on the portrait","Tap Come with me"},
        {"with X on the portrait","in Friends"},
        {"say hello with A","tap Say hello"},
        {"Press A at Step up","Tap Step up"},
        {"Press A at the lead","Tap the lead"},
        {"Press Y to jump","Tap Jump"},
        {"L2 takes one from the pantry.","Tap Use pantry to add one."},
        {"Try L2 for","Tap Pack + pantry for"},
        {"Use A for crops from the barrow.","Tap Add for crops from the barrow."},
        {"Learn this at the inn. Open the pot with Y.","Learn this at the inn. Tap the pot to cook."},
        {"Tap Left or Right to ready Sunsteel","Use Gear to equip Sunsteel"},
        {"Tap Left or Right.","Choose a weapon in Gear."},
        {"Call with L1, X, R1 and R2, a moment before you'd do it yourself.",
         "Tap Guard, Cut, Spark or Arrow a moment early."},
        {"Guard late with L1, or roll.","Tap Guard just before impact or use Dodge."},
        {"X, R1 and R2 all count.","Attack, Cast and Shoot all count."},
        {"Left and Right change the grip","Gear lets you switch weapons"},
        {"Hold Up to call Rowan again","Tap Rowan in Gear to ride again"},
        {"Hold Up to call him","Tap Rowan in Gear"},
        {"Hold Up in open country to call Rowan","In open country, tap Rowan in Gear"},
        {"Hold Up in open country","Open Gear outdoors, tap Rowan"},
        {"Use A beside Rowan to mount","Beside Rowan, tap Ride the post road"},
        {"Press A beside him to ride through eight gold gates","Tap Ride the post road and head through eight gold gates"},
        {"Hold L2 to gallop","Gallop on the open road"},
        {"B gets you down","Tap Dismount to hop off"},
        {"press B to dismount","tap Dismount"},
        {"B to dismount","Tap Dismount"},
        {"B   Dismount","Dismount"},
        {"X opens the letters. Y shows an address. Choose a post on the map. Fly forward and use A above its bell.",
         "Open Letters. Read or pin an address. Fly to the bell, dive and tap Deliver."},
        {"Press A when you see the blue brazier.","Tap Light the fire by the blue brazier."},
        {"Practice now. R starts a fresh clock.","Practice now. Tap Restart for a fresh clock."},
        {"Furl has your collar   /   Up for the sheltered way","Furl has your collar. Tap Guide for the sheltered way."},
        {"Hold Down","Hold Home"},
        {"Hold L1, tap Up","Hold Guard and tap Face in Gear"},
        {"Hold L1 and tap Up","Hold Guard and tap Face in Gear"},
        {"Hold L1 and press A for Stories","Tap Stories"},
        {"Hold L1, press A, then R1 for Questions","Tap Stories, then Questions"},
        {"In the field hold L1 and R2. Let R2 go.","In the field, hold Draw. Lift to fire."},
        {"R2 fires. Hold L1 + R2 for a stronger shot. Release R2.",
         "Tap Shoot or hold Draw for a stronger shot. Lift to fire."},
        {"Hold L1 and R2","Hold Draw"},
        {"Hold L1 + R2","Hold Draw"},
        {"Let go of R2","Lift your finger"},
        {"Release R2 when the bar fills.","Lift when the bar fills."},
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
        {"Try L1 or R1 for another bell.","Tap Places to find another bell."},
        {"Press X to look closer.","Tap Closer to explore."},
        {"Press X for Ideas","Tap Ideas"}, {"press X for Ideas","tap Ideas"},
        {"crooked Y.","crooked Y."}, // Una is talking about handwriting.
        {"Start pauses. Check your kit with Y.","Tap Pause during a bout. Tap Kit to check your gear."},
        {"Start pauses or lets you leave.","Tap Pause to rest or leave."},
        {"Try A to still the flood, Y for a wider opening, R for roots",
         "Try Frost to still the flood, Glow for a wider opening, Grow for roots"},
        {"L1 Guard","Guard"}, {"L Guard now!","Guard now!"},
        {"Press Y to compare","Tap Details to compare"}, {"Press Y for the list","Tap Details for the list"},
        {"Press R1.", "Tap Questions."}, {"press R1.", "tap Questions."},
        {"Press Y to swap","Tap Swap"},
        {"Swim with the stick", "Drag to swim"},
        {"A pulls the sled", "Tap Pull to move the sled"}, {"A turns", "Tap to turn"},
        {"L points to", "Hint points to"}, {"L shows one", "Hint shows one"},
        {"Press R at the frame", "Tap Test at the frame"}, {"R for roots", "Grow for roots"},
        {"Jump with Y", "Tap Jump"}, {"R thaw", "Tap to thaw"},
        {"Footprints!   /   A   Read","Footprints!   /   Tap Action to read"},
        {"Iron cool   /   A   Reach in","Iron cool   /   Tap Action to reach in"},
        {"Steer with the stick or Left / Right","Drag to steer"},
        {"Move with the stick or arrows","Drag to move"},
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
        {"Left / right", "Swipe sideways"}, {"Left / Right", "Swipe sideways"}, {"Up / Down", "Scroll"},
        {"L1 + A", "Stories"}, {"L1 + X", "Guard + Attack"}, {"L1 + Y", "Guard + Jump"},
        {"L1 + R1", "Guard + Cast"}, {"L1 + R2", "Draw"},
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
        // Burdock signs the Muddy Knees slip and a chalk note with his
        // initial. Both are story text, including the leading dash.
        bool signature = p-source>=2 && p[-2]=='-' && p[-1]==' ' && *p=='B' &&
                         (!p[1] || p[1]=='.');
        if (!signature && (p == source || !isalnum((unsigned char)p[-1])) &&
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

// Dense groups open the nearby list. Keep edge targets wholly inside
// the chart so no pin can steal a page turn or a navigation command.
void touchMapCell(int x,int y,enum TouchTarget target,int row) {
    int side = (int)clamp(appleDisplay.minTap,38,96);
    touchCell((int)clamp(x-side/2,19,380-side),(int)clamp(y-side/2,65,(side>67 ? 480-side:413)-side),
              side,side,target,row,0);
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
            touchMapCell(u,v,target,0);
            touchName("Your position");
            return;
        }
    }
    touchMapCell(x,y,target,0);
    touchName("Your position");
}

typedef struct { int button, width; bool hold; char name[192]; } Action;
static struct {
    int count, site;
    char caption[192];
    Color tint;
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
    int minimum=(int)clamp(appleDisplay.minTap,64,96);
    for (int i=0; i<n; ++i) {
        int w = textWidth(items[i].name, 0) + (footer ? 24 : 16);
        items[i].width = w < minimum ? minimum : w;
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
    toolbar.count = 0;
    toolbar.site = 0;
    toolbar.caption[0] = 0;
}
void touchStartPrompt(int baseline) { toolbar.site = baseline; }

// The return offer and a nearby site are mutually exclusive. Give
// them the same bottom strip so neither hides the traveler's feet.
void touchSuggestion(const char *name, int button) {
    if (toolbar.count || toolbar.site) return;
    touchStartPrompt(434);
    toolbar.items[toolbar.count++] = commandName(button,name,false);
}

#if defined(DF_IOS_PORT)
// Leave the positions fixed while the traveler moves along the horn.
// Out-of-reach pedals remain visible but do not accept a tap.
void touchHornKeys(const Game *g) {
    static const char *const names[PEDALS]={"Low","Middle","High"};
    static const Color key[PEDALS]={0xff9877,0xffdd74,0x81d7fb};
    DFPrompt p=appleDisplay.prompt;
    int gap=6,w=(int)fmin(119,(p.w-(PEDALS-1)*gap)/PEDALS);
    if (w<appleDisplay.minTap || p.h<=0) {
        if (!toolbar.count) toolbar.items[toolbar.count++]=commandName(A,sites[g->target].name,false);
        return;
    }
    int x=p.x+(p.w-PEDALS*w-(PEDALS-1)*gap)/2;
    for (int k=0;k<PEDALS;++k,x+=w+gap) {
        int site=HORN_PEDAL+k;
        bool active=dfPedalInReach(g,site);
        Color ink=active ? key[k] : MUTED;
        touchBox(x,p.y,w,p.h,11,ink,active ? 251 : 164);
        touchBox(x+2,p.y+2,w-4,p.h-7,9,active ? INK : 0x273444,249);
        drawText(-x-w/2,p.y+(p.h-29)/2,0,ink,names[k],w-8);
        if (active) {
            touchCell(x,p.y,w,p.h,TOUCH_PEDAL,site,A);
            touchName(sites[site].name);
        }
    }
}
#endif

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
            int symbol = primary ? I_PIN : a->button == (L|A) ? I_BOOK :
                         a->button & VIEW_TRIP ? I_MOON : a->button == WONDER ? I_COMPASS : I_SPARK;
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
    // Signs and travel cards can print each choice at a different x.
    // Defer that whole line so every button receives a full footer row.
    bool bottom=x>=0 && y>=418 && touchWidth()==640 && appleDisplay.page!=PLAY;
    if (((footer && x == -320) || bottom || (toolbar.site && y == toolbar.site) ||
         (appleDisplay.page==BOOK && y>300 && n==1 && items[0].button==Y)) &&
        toolbar.count+n <= COUNT(toolbar.items)) {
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
    appleDisplay.reading[0] = appleDisplay.chart[0] = 0;
    appleDisplay.tapReading = false;
    bool index = appleDisplay.nearby.directory;
    int center = touchWidth()/2, offset = center-320;
    int count = appleDisplay.nearby.count, first = appleDisplay.nearby.first;
    int capacity = touchNearbyRows(), rows = count < capacity ? count : capacity;
    if (first+rows>count) appleDisplay.nearby.first = first = count-rows;
    int pitch = (int)clamp(appleDisplay.minTap,48,360/capacity);
    appleDisplay.list.pitch = pitch;
    int top = (480-112-rows*pitch)/2;
    rect(0,0,touchWidth(),480,INK,158);
    panel(offset+66,top,508,112+rows*pitch);
    bool world = appleDisplay.nearby.points[0].target==TOUCH_FAR;
    label(offset+89,top+23,1,GOLD,"%s",index ? (world ? "World places" : "In this area") : "Nearby places");
    touchChoiceButton(offset+451,top+7,103,pitch,"Close",TOUCH_DISMISS,0,0);
    for (int i=0; i<rows; i++) {
        int y = top+76+i*pitch;
        const TouchRegion *p = &appleDisplay.nearby.points[first+i];
        bool hot = index ? p->value==appleDisplay.nearby.current : i==0;
        touchBox(offset+85,y+2,456,pitch-4,9,hot ? SELECTED : 0x1d2f48,250);
        int mark = p->target==TOUCH_FAR ? I_FAR : p->value ? I_PIN : I_PEOPLE;
        icon(offset+101,y+(pitch-24)/2,23,mark,hot ? GOLD : TEAL);
        drawText(offset+137,y+(pitch-24)/2,0,CREAM,p->name,388);
        touchCell(offset+85,y,456,pitch,TOUCH_CHOICE,first+i,0);
        touchName(p->name);
    }
    if (count > rows) {
        int track = rows*pitch, thumb = track*rows/count;
        rect(offset+550,top+76,4,track,INK,255);
        rect(offset+550,top+76+first*(track-thumb)/(count-rows),4,thumb,TEAL,255);
        label(-center,top+79+track,0,MUTED,"%d to %d of %d",first+1,first+rows,count);
    } else label(-center,top+79+rows*pitch,0,MUTED,"Tap a place to see its map card.");
}
// Keep the same end stops when a changing status or hint changes the
// preceding line. Only text space is flexible after the hit width has
// been assigned to every button.
static void actionBar(Action *items,int count) {
    int height=(int)clamp(appleDisplay.minTap,48,96);
    if ((appleDisplay.page==BOOK || appleDisplay.page==KEEPSAKES ||
         appleDisplay.page==POTTERY || appleDisplay.page==RECAP) && height<61) height=61;
    const int gap=6, columns=(608+gap)/(height+gap);
    int rows=(count+columns-1)/columns;
    for (;rows>0;--rows) {
        int n=(count+rows-1)/rows;
        int width=rowWidth(items,n,true)-gap*(n-1);
        int y=476-height-(rows-1)*(height+4);
        int caption=0;
        if (rows==1 && toolbar.caption[0]) {
            // A status and its actions share a baseline. Only reserve
            // spare width after allocating a full target for every action.
            int available=608-n*(height+gap);
            if (available>0) caption=(int)fmin(textWidth(toolbar.caption,0)+24,available);
        }
        int lead=caption ? caption+gap : 0;
        int span=(int)fmin(608-lead-(n-1)*gap,width);
        int excess=width-height*n;
        int x=touchWidth()/2-(lead+span+gap*(n-1))/2;
        if (caption>0) {
            touchBox(x,y,caption,height,9,INK,239);
            drawText(-x-caption/2,y+(height-24)/2,0,toolbar.tint,toolbar.caption,caption-16);
            x+=lead;
        }
        for (int i=0;i<n;++i) {
            int available=span-height*(n-i);
            int add=items[i].width-height;
            int w=i==n-1 ? span : height+(excess>0 ? (available*add+excess/2)/excess : 0);
            touchChoiceButton(x,y,w,height,items[i].name,
                              items[i].hold ? TOUCH_PRESS : TOUCH_ACTION,0,items[i].button);
            x+=w+gap;
            span-=w;
            excess-=add;
        }
        items+=n;
        count-=n;
    }
}

void touchResumeGame(void) {
    if (!TOUCH_UI) return;
    Action resume=commandName(SELECT,"Resume game",false);
    actionLine(-320,431,&resume,1);
}

void touchOrderBar(const char *accept,const char *other,bool enabled) {
    int span=other ? 189 : 286;
    touchButton(30,395,span,64,"Cancel",B);
    if (other) touchButton(226,395,188,64,other,X);
    int x=610-span;
    if (enabled)
        touchChoiceButton(x,395,span,64,accept,TOUCH_ORDER,1,A);
    else {
        touchBox(x,395,span,64,10,0x1a283a,246);
        drawText(-x-span/2,415,0,MUTED,accept,span-16);
    }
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
    actionBar(toolbar.items,toolbar.count);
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
    touchHoldButton(19,414,81,61,"Guard",L);
    touchButton(105,414,81,61,"Dodge",B);
    const int keys[] = {A,Y,R};
    const char *const names[] = {"Frost","Glow","Grow"};
    int left[] = {frost,glow,vine};
    for (int i=0; i<3; ++i) if (handLearned(g->p.school,i)) {
        int x = 191+86*i;
        touchButton(x,414,81,61,names[i],keys[i]);
        if (left[i]) rect(x,416,81,3,TEAL,255);
        if (recovery && total) rect(x,470,(int)clamp(81.f*recovery/total,1,81),3,RUST,255);
    }
    touchButton(449,414,81,61,"Pause",START);
    touchHoldButton(535,414,86,61,g->p.weapon == BOW ? "Bow" : "Attack",X);
}

// A prompt has a reserved double-space after the key. This preserves
// articles ("A new friend"), initials, single letters in the name editor,
// and normal prose that happens to contain an action word.
bool touchLabel(int x, int y, int size, Color color, char *line) {
    if (!*line || !line[1]) return false;
    if (appleDisplay.page == PLAY && begins(line, "X   Attack       L1")) return true;
    if (begins(line, "< >   Filter")) return true;
    // The quest title describes the action in the Casebook footer.
    if (appleDisplay.page==BOOK && !strcmp(line,"Y   Open the casebook")) {
        drawText(x,y,size,color,"Open the casebook",0);
        return true;
    }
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
            if (x==-320 && y>=410 && appleDisplay.page!=PLAY && !toolbar.site && !toolbar.caption[0]) {
                const char *caption=begins(clean,"<  >") || begins(clean,"< >") ? "Swipe sideways" : clean;
                if (!strcmp(caption,"Move") || !strcmp(caption,"Move   Choose")) caption="Swipe to move";
                snprintf(toolbar.caption,sizeof toolbar.caption,"%s",caption);
                toolbar.tint=color;
                s=p;
                break;
            }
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
    if (appleDisplay.page==WAYSIDE && y==425 && !size && !toolbar.caption[0]) {
        snprintf(toolbar.caption,sizeof toolbar.caption,"%s",clean);
        toolbar.tint=color;
        return true;
    }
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

static FieldLeaf touchNotes(const Save *p, int page, FieldInk *ink) {
    switch (page) {
    case NOTE_FEET:
        return (FieldLeaf){"On foot", {
            {TOUCH_MOVE_RIGHT ? "Drag on the right" : "Drag on the left", dfTouchCameraFollow() ? "Steer. Hold to face your path." : "Walk in any direction."},
            {TOUCH_MOVE_RIGHT ? "Drag on the left" : "Drag on the right", dfTouchCameraFollow() ? "Look freely. Pauses follow." : "Turn and look around."},
            {"Action", "Talk or use the nearest object."}, {"Run", "Move faster while walking."},
            {"Jump", p->secondFire ? "Hold to glide." : "Leap over obstacles."},
            {"Gear", p->weapon ? "Pick a weapon, Face or Item." : "Face ahead or use an item."},
            {"Stick center", "Hold for the eye. Drag to look."},
            {"Book / Pause", "Check quests or save your game."}}};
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
            {"Shoot", "Shoot an arrow."}, {"Hold Draw", "Drag to aim. Lift to fire."}}};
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
            if (!strcmp(s, "Hold L1 first"))
                leaf.lines[i] = (FieldLine){"Hold Guard", "Slide to a spell and lift."};
            if (!strcmp(s, "A")) leaf.lines[i].name = "Frost";
            if (!strcmp(s, "Y")) leaf.lines[i].name = "Glow";
            if (!strcmp(s, "Click a stick"))
                leaf.lines[i] = (FieldLine){"Grow", "Roots can hold foes still."};
            if (!strcmp(s, "Let go of L1"))
                leaf.lines[i] = (FieldLine){"Cancel", "Slide off before lifting."};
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
    if (intro || g->row==NOTE_FEET) {
        if (g->opt.running==RUN_ALWAYS) {
            leaf.lines[3].name="Walk";
            leaf.lines[3].use="Hold while steering to slow down.";
        } else if (g->opt.running==RUN_PRESSED) {
            leaf.lines[3].use="Tap once to run. Tap again to walk.";
        } else {
            leaf.lines[3].use="Hold or push past the stick rim.";
        }
    }
    panel(17,16,606,448);
    icon(40,38,32,I_BOOK,GOLD);
    label(86,29,1,GOLD,"%s",intro ? "Touch controls" : leaf.title);
    if (!intro) label(506,44,0,TEAL,"%d / %d",g->row+1,fieldLeaves(&g->p));
    for (int i=0; i<NOTE_ROWS && leaf.lines[i].name; i++) {
        int y = 82+i*38;
        if (!(i&1)) rect(34,y-5,572,36,0x2d405e,187);
        char name[96], use[192];
        touchWording(leaf.lines[i].name, name, sizeof name);
        touchWording(leaf.lines[i].use, use, sizeof use);
        drawText(45,y,0,TEAL,name,185);
        drawText(247,y,0,CREAM,use,348);
    }
    int height=appleDisplay.minTap>55 ? appleDisplay.minTap : 55;
    if (intro) {
        touchChoiceButton(27,458-height,190,height,"Arrange controls",TOUCH_ADJUST,TOUCH_PLACE_BUTTONS,0);
        touchChoiceButton(223,458-height,164,height,dfTouchCameraFollow() ? "Camera follows" : "Free camera",
                          TOUCH_ADJUST,TOUCH_CAMERA,0);
        touchChoiceButton(393,458-height,133,height,appleDisplay.quietFeedback ? "Haptics off" : "Haptics on",
                          TOUCH_ADJUST,TOUCH_FEEDBACK,0);
        touchButton(532,458-height,81,height,"Back",B);
    } else {
        touchButton(38,458-height,174,height,"Previous",L);
        touchButton(227,458-height,184,height,"Back",B);
        touchButton(426,458-height,174,height,"Next",R);
    }
}
#endif
