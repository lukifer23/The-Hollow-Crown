#pragma once
// Hit regions are emitted alongside the art that owns their coordinates.
// Values are menu identities, never pointers into a transient draw list.
void drawText(int x, int y, int size, Color color, const char *text, int maxWidth);
enum TouchTarget {
    TOUCH_ACTION, TOUCH_ROW, TOUCH_LETTER, TOUCH_TAB, TOUCH_FILTER, TOUCH_NOTICE, TOUCH_JOB,
    TOUCH_IDEA, TOUCH_IDEA_TAB, TOUCH_HOLD, TOUCH_MARK, TOUCH_FLAG, TOUCH_STOP, TOUCH_FAR,
    TOUCH_REGION, TOUCH_STORY, TOUCH_GUIDE, TOUCH_PRESS, TOUCH_ORDER, TOUCH_SPY, TOUCH_SHEET,
    TOUCH_GATE, TOUCH_ROPE, TOUCH_CHOICE, TOUCH_DISMISS, TOUCH_PIECE, TOUCH_COLUMN, TOUCH_SWATCH
};
#if defined(__APPLE__)
typedef struct {
    int x, y, w, h;
    enum TouchTarget target;
    int value, button, split;
    char name[96];
} TouchRegion;
typedef struct {
#ifdef DF_REPLAY_AUDIT
    FILE *trace;
#endif
    TouchRegion regions[192];
    struct { TouchRegion points[192]; int count, first; } nearby;
    int count, page;
    int width, height, x, y, hudWidth, hudHeight;
    int sceneWidth, sceneHeight;
    float wide, poseBack, tickBack, strikeBack, dodgeBack, landBack;
    int qualityCap;
    bool touch;
    struct { int first, rows, count; bool valid; } list;
    struct { float left, top, scale; } atlas;
} AppleDisplay;
extern AppleDisplay appleDisplay;
static inline void touchCell(int x, int y, int w, int h, enum TouchTarget target, int value, int button) {
    if (appleDisplay.touch && appleDisplay.count < (int)(sizeof appleDisplay.regions / sizeof(TouchRegion)))
        appleDisplay.regions[appleDisplay.count++] = (TouchRegion){x,y,w,h,target,value,button,0,{0}};
}
static inline void touchRegion(int x, int y, int w, int h, int row, int button, int split) {
    int before = appleDisplay.count;
    touchCell(x,y,w,h,TOUCH_ROW,row,button);
    if (before != appleDisplay.count) appleDisplay.regions[before].split = split;
}
static inline void touchName(const char *name) {
    if (!appleDisplay.touch || !appleDisplay.count) return;
    TouchRegion *r = &appleDisplay.regions[appleDisplay.count-1];
    snprintf(r->name, sizeof r->name, "%s", name);
}
// The viewport belongs to the finger. A tap inside it can change focus
// without moving the selected row out from under that finger.
static inline int touchList(int row, int count, int rows, int initial) {
    if (!appleDisplay.touch) return initial;
    int first = appleDisplay.list.valid ? appleDisplay.list.first : initial;
    if (first > row) first = row;
    if (first + rows <= row) first = row + 1 - rows;
    if (first + rows > count) first = count - rows;
    if (first < 0) first = 0;
    appleDisplay.list.first = first;
    appleDisplay.list.count = count;
    appleDisplay.list.rows = rows;
    appleDisplay.list.valid = true;
    return first;
}
enum { NEARBY_ROWS = 7 };
void touchDuel(const Game *g, const char *hint, int recovery, int total, int frost, int glow, int vine);
void touchLocation(int x, int y, enum TouchTarget target);
void touchFlight(const Game *g);
void touchBeginActions(void);
void touchFinishActions(void);
static inline void touchReset(void) {
    touchBeginActions();
    appleDisplay.list.count = 0;
    appleDisplay.count = 0;
    appleDisplay.atlas.scale = 0;
}
void touchPause(const Game *g, const char *journey);
void touchSettings(const Game *g);
void touchHelp(const Game *g);
void touchButton(int x, int y, int w, int h, const char *name, int button);
static inline void touchHoldButton(int x, int y, int w, int h, const char *name, int button) {
    int before = appleDisplay.count;
    touchButton(x,y,w,h,name,button);
    if (before < appleDisplay.count) appleDisplay.regions[before].target = TOUCH_PRESS;
}
bool touchLabel(int x, int y, int size, Color color, char *line);
void touchWording(const char *source, char *out, size_t capacity);
#define TOUCH_UI (appleDisplay.touch)
#define WORLD_WIDE appleDisplay.wide
#else
#define TOUCH_UI false
#define WORLD_WIDE 1.f
#define touchCell(...) ((void)0)
#define touchRegion(...) ((void)0)
#define touchName(...) ((void)0)
#define touchList(row,count,rows,initial) (initial)
#define touchDuel(...) ((void)0)
#define touchLocation(...) ((void)0)
#define touchFlight(...) ((void)0)
#define touchReset() ((void)0)
#define touchFinishActions() ((void)0)
#define touchButton(...) ((void)0)
#define touchHoldButton(...) ((void)0)
#endif
