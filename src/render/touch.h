#pragma once
// Hit regions are emitted alongside the art that owns their coordinates.
// Values are menu identities, never pointers into a transient draw list.
void drawText(int x, int y, int size, Color color, const char *text, int maxWidth);
enum TouchAdjustment { TOUCH_PLACE_BUTTONS, TOUCH_FEEDBACK, TOUCH_CAMERA };
enum TouchTarget {
    TOUCH_ACTION, TOUCH_ROW, TOUCH_LETTER, TOUCH_TAB, TOUCH_FILTER, TOUCH_NOTICE, TOUCH_JOB,
    TOUCH_IDEA, TOUCH_IDEA_TAB, TOUCH_HOLD, TOUCH_MARK, TOUCH_FLAG, TOUCH_STOP, TOUCH_FAR,
    TOUCH_REGION, TOUCH_STORY, TOUCH_GUIDE, TOUCH_PRESS, TOUCH_ORDER, TOUCH_SPY, TOUCH_SHEET,
    TOUCH_GATE, TOUCH_ROPE, TOUCH_CHOICE, TOUCH_DISMISS, TOUCH_PIECE, TOUCH_COLUMN, TOUCH_SWATCH,
    TOUCH_MEMORY, TOUCH_STAMP, TOUCH_RING, TOUCH_TRACE,
    TOUCH_LAMP, TOUCH_BLINK, TOUCH_EYE, TOUCH_DIAL, TOUCH_GLASS, TOUCH_LATCH, TOUCH_GARDEN, TOUCH_COTTAGE,
    TOUCH_PLACE_FILTER, TOUCH_INGREDIENT, TOUCH_PLAYBACK, TOUCH_REPAIR, TOUCH_DELIVERY, TOUCH_QUANTITY,
    TOUCH_FAR_LIST, TOUCH_SITE_LIST, TOUCH_PATCH, TOUCH_ADJUST, TOUCH_TUNE, TOUCH_BEATS,
    TOUCH_EVIDENCE, TOUCH_BELLOWS, TOUCH_WEIGHT, TOUCH_CART,
    TOUCH_TRIAL, TOUCH_GRIP, TOUCH_PLANK, TOUCH_NEST, TOUCH_FLYER, TOUCH_TAG,
    TOUCH_PIPE, TOUCH_HOLE, TOUCH_GROWTH, TOUCH_BOUGH, TOUCH_PAN, TOUCH_SCHOOL,
    TOUCH_SHUTTER, TOUCH_DIAL_HAND, TOUCH_DIAL_MARK, TOUCH_ROAD, TOUCH_RELIC,
    TOUCH_CLAY, TOUCH_FURNACE, TOUCH_INSCRIPTION, TOUCH_SOCKET,
    TOUCH_VALVE, TOUCH_REED, TOUCH_PANE, TOUCH_WINCH, TOUCH_BEARING, TOUCH_PEDAL,
    TOUCH_STAGE_WHEEL, TOUCH_TURN_RELIC, TOUCH_JOB_ANSWER, TOUCH_BENCH_ROW,
    TOUCH_HOOK, TOUCH_CRYSTAL
};
#if defined(__APPLE__)
void touchYardPlanks(const Yard *y);
static inline int touchPlankKey(const Yard *y,int tile) {
    if (y->mode!=YARD_FLOOR || y->bout || y->stepping || (unsigned)tile>=GRID_CELLS) return 0;
    if (needsHand(y) || (y->lit && (y->active ? -y->load : y->load)>=3)) return 0;
    int from=y->tile[y->active], d=tile-from;
    if (yardStep(y->round,from,y->tile[1-y->active],d)!=tile) return 0;
    return d==5 ? UP : d==-5 ? DOWN : d==1 ? RIGHT : LEFT;
}
// The puzzle cycles through three places. Direct taps on a destination
// still take one normal forward or backward move.
static inline int touchCartKey(int from, int to) {
    if (from==to) return 0;
    return (from+1)%3==to ? A : DOWN;
}
enum { REEL_FLOAT = 1, REEL_BAND = 2, DF_PLATE_STEP = 10 };
static inline int touchLessonEnd(const Game *g) {
    int form = g->lesson.form==FORMS ? SWEEP_OUT : g->lesson.form;
    return (forms[form].duration + 33)*3 - 1;
}
typedef struct { int x, y, w, h; } DFPrompt;
typedef struct {
    // UIKit supplies control bounds in the same 640 x 480 space used
    // to paint the HUD. Dynamic messages share space with those controls.
    DFPrompt occupied[34];
    int controls, count, displayed, header;
    bool movementRight;
    struct { DFPrompt frame; char text[356]; } messages[8];
} DFPlayOverlay;
void touchBox(int x, int y, int w, int h, int radius, Color color, int alpha);
typedef struct {
    int x, y, w, h;
    enum TouchTarget target;
    int value, button, split;
    char name[96];
    char status[48];
    bool selected;
} TouchRegion;
typedef struct {
    int key, tick, dragTick;
    float angle, zoom, target, zoomTo, offset, zoomFrom, turnStart, zoomStart;
} DFMirrorState;
#ifdef DF_REPLAY_AUDIT
typedef struct {
    V left, right, neck;
    float brace, fold, tension, recovery, age, facing;
    int drawn, weapon;
} DFPoseTrace;
typedef struct {
    V hip, knee, shin, ankle, heel, ball, toe, shoulder, elbow, wrist;
    float lift, pitch, turn;
} DFStepTrace;
typedef struct {
    V waist;
    DFStepTrace leg[2];
    V hem[2], localHem[2], clasp[2];
    int clothSplits;
    float height, breadth, speed, phase, direction, gradeX, gradeZ, pivot, landing, plant;
    bool airborne, seated;
} DFWalkTrace;
enum { DFSignalPlay=1, DFSignalFront, DFSignalRear, DFSignalSide, DFSignalLeft };
enum { DFHoundPlay=1, DFHoundProfile, DFHoundFront, DFHoundRear, DFHoundSide };
enum { DFGuestFront=1, DFGuestLeft, DFGuestRight, DFGuestBack, DFGuestField };
typedef struct {
    V shoulder, elbow, forearm, wrist, knuckle, finger, palm, sleeve, cuff, across, along, eye;
    V waist, hip[2], knee[2], shin[2], boot[2], heel[2], ball[2], toe[2];
    float lift[2];
    float weight;
    int habit, open, detailed, drawn;
} DFGuestTrace;
typedef struct {
    V hand, bow, point, support, skirt, shoe, disk, diskX, diskY;
    float age, draw, brace;
    int weapon, first, nocked, blade, guard, maul, azure, note;
} DFGripTrace;
typedef struct {
    V tip, tail;
    bool drawn;
} DFShotTrace;
#endif
typedef struct {
#ifdef DF_REPLAY_AUDIT
    FILE *trace;
    const Game *actorOwner;
    DFPoseTrace pose;
    DFWalkTrace walk;
    int walkView, guestView, houndView, signalView, signalFoe, hollowView;
    bool sceneOnly;
    DFGuestTrace guest;
    DFGripTrace grip;
    DFShotTrace shots[PROJECTILES];
    int eyelid;
    struct { float nock, tail, tip; } range;
    struct { V seat, wing[2]; int type; SkyPose shepherd; } flight;
#endif
    TouchRegion regions[192];
    struct { TouchRegion points[192]; int count, first, current; bool directory; } nearby;
    int count, page;
    char vitals[144], objective[164], reading[1536], chart[96];
    DFPrompt readingFrame;
    bool tapReading, reduceMotion;
    DFMirrorState mirror;
    int tuneAt, studying;
    // Borrowed while drawing one of several samples of a simulation tick.
    struct { const Game *source; int cells, rows; bool prepared; } paging;
    int width, height, x, y, hudWidth, hudHeight;
    int sceneWidth, sceneHeight;
    int panelLimit, panelWidth, minTap;
    DFPrompt prompt;
    DFPlayOverlay overlay;
    int vaultOpened;  // Pose clock plus one, zero when loading a solved room.
    int potMoved;     // Same convention for a guest settling in.
    float wide, battleShift, poseBack, tickBack, strikeBack, dodgeBack, landBack, lessonBack;
    struct {
        float night, fire, loop, flap, takeoff, burst, carriedThrust;
        unsigned newLetter;
        bool firstLight;
        int postEdge; // 1 above, -1 below, 0 until the player pans
    } air;
    struct { float age, recovery, flash; } ride;
    int qualityCap, quality;
    bool touch, quietFeedback;
    struct { int first, rows, count, pitch; bool valid; } list;
    struct { float left, top, scale; int right; } atlas;
} AppleDisplay;
extern AppleDisplay appleDisplay;
// Some touch menus have room for a second column. Layout, hit testing,
// accessibility and Metal must agree on the same centered content area.
static inline int touchWidth(void) {
    return appleDisplay.panelWidth > 640 ? appleDisplay.panelWidth : 640;
}
// Shared pages may keep a centered 640-unit column while the steering
// controls move out to the edges of the safe area.
static inline int touchInset(void) { return (touchWidth()-640)/2; }
// Camera magnification and the seven tappable pipe mouths move together.
static inline int touchPipePitch(void) { return appleDisplay.minTap>64 ? appleDisplay.minTap:64; }
// Gameplay uses the whole drawable. Convert a projected point from
// the camera's 480-line coordinate system back to the inset HUD.
static inline void touchAimPoint(int *x, int *y) {
    const AppleDisplay *a = &appleDisplay;
    if (!a->hudWidth || !a->hudHeight) return;
    float s = a->height / 480.f;
    float u = .5f*a->width + (*x-320)*s;
    float v = (*y-240*a->battleShift)*s;
    *x = (int)roundf((u-a->x)*640.f/a->hudWidth);
    *y = (int)roundf((v-a->y)*480.f/a->hudHeight);
}
typedef struct { float scale, x, y; } AppleProjection;
// Puzzles and portraits are composed against the safe-area panels.
// Keep the scene full bleed while centering their lens on the panel.
// x is in the same units as the game's shift, before aspect correction.
static inline AppleProjection touchProjection(bool aligned) {
    const AppleDisplay *a = &appleDisplay;
    if (!aligned || !a->width || !a->height || !a->hudHeight)
        return (AppleProjection){1,0,0};
    return (AppleProjection){
        (float)a->hudHeight/a->height,
        (2*a->x + a->hudWidth - a->width)*.75f/a->height,
        (float)(a->height - 2*a->y - a->hudHeight)/a->height
    };
}
static inline void touchCell(int x, int y, int w, int h, enum TouchTarget target, int value, int button) {
    if (appleDisplay.touch && appleDisplay.count < (int)(sizeof appleDisplay.regions / sizeof(TouchRegion)))
        appleDisplay.regions[appleDisplay.count++] = (TouchRegion){x,y,w,h,target,value,button,0,{0},{0},false};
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
// Focus and the stored choice can differ while the player is previewing.
static inline void touchStatus(const char *status,bool selected) {
    if (!appleDisplay.touch || !appleDisplay.count) return;
    TouchRegion *r=&appleDisplay.regions[appleDisplay.count-1];
    snprintf(r->status,sizeof r->status,"%s",status);
    r->selected=selected;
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
static inline int touchNearbyRows(void) {
    int limit = appleDisplay.minTap ? 360/appleDisplay.minTap : NEARBY_ROWS;
    return limit>=NEARBY_ROWS ? NEARBY_ROWS : limit>=3 ? limit : 3;
}
void touchResumeGame(void);
void touchOrderBar(const char *accept,const char *other,bool enabled);
void touchDuel(const Game *g, const char *hint, int recovery, int total, int frost, int glow, int vine);
void touchMapCell(int x,int y,enum TouchTarget target,int row);
void touchLocation(int x, int y, enum TouchTarget target);
void touchFlight(const Game *g,const char *name,int metres);
void touchWindReport(const Game *g,const char *hint);
void touchBeginActions(void);
void touchStartPrompt(int baseline);
void touchHornKeys(const Game *g);
void touchSuggestion(const char *name, int button);
void touchFinishActions(void);
static inline void touchReset(void) {
    touchBeginActions();
    appleDisplay.list.count = appleDisplay.list.pitch = 0;
    appleDisplay.panelWidth = 0;
    appleDisplay.count = 0;
    appleDisplay.atlas.scale = 0;
    appleDisplay.tapReading = false;
    appleDisplay.atlas.right = 380;
    appleDisplay.vitals[0] = appleDisplay.objective[0] = appleDisplay.reading[0] = appleDisplay.chart[0] = 0;
}
void touchPause(const Game *g, const char *journey);
void touchSettings(const Game *g);
void touchContents(const Game *g, const char *kind, const char *result);
void touchAtlasHeader(const Game *g, float across);
void touchAtlasHelp(const Game *g, Point at, bool dots, float passed);
void touchHelp(const Game *g);
void touchButton(int x, int y, int w, int h, const char *name, int button);
static inline void touchChoiceButton(int x, int y, int w, int h, const char *name,
                                     enum TouchTarget target, int value, int button) {
    int before = appleDisplay.count;
    touchButton(x,y,w,h,name,button);
    if (before < appleDisplay.count) {
        appleDisplay.regions[before].target = target;
        appleDisplay.regions[before].value = value;
    }
}
static inline void touchHoldButton(int x, int y, int w, int h, const char *name, int button) {
    touchChoiceButton(x,y,w,h,name,TOUCH_PRESS,0,button);
}
bool touchLabel(int x, int y, int size, Color color, char *line);
void touchWording(const char *source, char *out, size_t capacity);
int touchCue(const char *source,char *out,size_t capacity);
#define TOUCH_UI (appleDisplay.touch)
#define TOUCH_MOVE_RIGHT (appleDisplay.overlay.movementRight)
#define WORLD_WIDE appleDisplay.wide
#else
#define TOUCH_UI false
#define TOUCH_MOVE_RIGHT false
#define touchInset() 0
#define WORLD_WIDE 1.f
#define touchAimPoint(...) ((void)0)
#define touchCell(...) ((void)0)
#define touchRegion(...) ((void)0)
#define touchName(...) ((void)0)
#define touchStatus(...) ((void)0)
#define touchList(row,count,rows,initial) (initial)
#define touchOrderBar(...) ((void)0)
#define touchDuel(...) ((void)0)
#define touchMapCell(...) ((void)0)
#define touchLocation(...) ((void)0)
#define touchFlight(...) ((void)0)
#define touchReset() ((void)0)
#define touchFinishActions() ((void)0)
#define touchStartPrompt(...) ((void)0)
#define touchButton(...) ((void)0)
#define touchBox(x,y,w,h,r,c,a) rect(x,y,w,h,c,a)
#define touchHoldButton(...) ((void)0)
#endif
