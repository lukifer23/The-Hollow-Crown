#include "DFInput.h"
#include "DFTouchInput.h"
#include "fieldcraft.h"
#include <math.h>
#include <string.h>

static float srcMoveX[DF_SOURCES], srcMoveZ[DF_SOURCES];
static unsigned srcHeld[DF_SOURCES];
static unsigned guardedRelease;
static enum { RideNone, RideStart, RideCalling, RideDown } rideAction;
static int bowHover, bowRelease;
// One dedicated Draw contact. Guard and Shoot can also belong to
// independent fingers, which must retain their own button levels.
static bool drawDown, drawWaiting, interruptedBow;
static unsigned otherFingers;
static unsigned blocked;       // held bits that must be released before reuse
static unsigned edges[DF_SOURCES];    // discrete new actions since the last tick
static float lookX, lookY;     // bounded unconsumed displacement, in camera units
static float runTurn, runTilt; // held camera velocity, sampled per simulation tick
static int controllerActive;
static int draggingReel;
static float reelTarget;
static int autoRepeat = 1;
static int navDirection, repeatIn;
static int waitForCenter = 1;
static int statesReady;
// The bandstand accepts a single onset per tick. Keep two complete sweeps
// in touch order, including repeated taps on the same key between frames.
static unsigned keys[NOTE_KEYS*2];
static int firstKey, keyCount;

void dfInputInit(void) {
    memset(srcMoveX, 0, sizeof srcMoveX);
    memset(srcMoveZ, 0, sizeof srcMoveZ);
    memset(srcHeld, 0, sizeof srcHeld);
    blocked = 0;
    rideAction=RideNone;
    drawDown = drawWaiting = interruptedBow = false;
    otherFingers = 0;
    memset(edges, 0, sizeof edges);
    keyCount = firstKey = 0;
    guardedRelease = 0;
    bowHover = bowRelease = DFBowNoDrop;
    lookX = lookY = runTurn = runTilt = 0;
    dfCameraReset();
    draggingReel = 0;
    controllerActive = 0;
    autoRepeat = 1;
    navDirection = repeatIn = 0;
    waitForCenter = 1;
    statesReady = 1;
}
static void ensure(void) {
    if (!statesReady)
        dfInputInit();
}

static unsigned anyHeld(void) {
    unsigned h = 0;
    for (int i = 0; i < DF_SOURCES; i++)
        h |= srcHeld[i];
    return h;
}

void dfInputSetMove(int source, float x, float z) {
    ensure();
    if (source < 0 || source >= DF_SOURCES)
        return;
    if (x < -1.f) x = -1.f;
    if (x > 1.f) x = 1.f;
    if (z < -1.f) z = -1.f;
    if (z > 1.f) z = 1.f;
    if (fabsf(x) < .02f) x = 0;
    if (fabsf(z) < .02f) z = 0;
    srcMoveX[source] = x;
    srcMoveZ[source] = z;
}

void dfInputSetHeld(unsigned buttons, int source) {
    ensure();
    if (source < 0 || source >= DF_SOURCES)
        return;
    unsigned oldAny = anyHeld();
    srcHeld[source] = buttons;
    if (source==DF_SOURCE_TOUCH && !(buttons&SPRINT)) runTurn=runTilt=0;
    unsigned newAny = anyHeld();
    unsigned pressed = newAny & ~oldAny;
    unsigned released = oldAny & ~newAny;
    // Release frees blocked bits; press edges latch only when not blocked.
    blocked &= ~released;
    edges[source] |= pressed & ~blocked;
}

void dfInputTap(unsigned bit) {
    ensure();
    // A tap for an action already held or awaiting release is not a new press.
    if (bit & (anyHeld() | blocked))
        return;
    // A single combined request from the named Grow prompt or the
    // Guard accessibility action is deliberate. Two independent
    // fingers on Guide and Guard never make that request.
    if (bit==(L|WONDER)) {
        if (guardedRelease) return;
        guardedRelease=WONDER;
    }
    edges[DF_SOURCE_TOUCH] |= bit;
}

void dfInputKey(unsigned bit) {
    ensure();
    if (!bit || controllerActive) return;
    if (keyCount==(int)COUNT(keys)) {
        firstKey=(firstKey+1)%COUNT(keys);
        --keyCount;
    }
    keys[(firstKey+keyCount++)%COUNT(keys)]=bit;
}
void dfInputAddLook(float turn, float tilt) {
    ensure();
    // UIKit can batch a whole swipe into one callback. Integrate by
    // distance and allow up to three simulation steps for a large flick.
    if (!isfinite(turn) || !isfinite(tilt)) return;
    lookX = clamp(lookX+turn, -12, 12);
    lookY = clamp(lookY+tilt, -9, 9);
}

void dfInputSetControllerActive(int active) {
    ensure();
    if (!!active!=!!controllerActive) {
        rideAction=RideNone;
        dfCameraReset();
    }
    controllerActive = active ? 1 : 0;
    if (!controllerActive) {
        // Disconnecting the pad clears its persistent state.
        dfInputCancelSource(DF_SOURCE_CONTROLLER);
    }
}

void dfInputSetAutoRepeat(int enabled) { autoRepeat = enabled ? 1 : 0; }

// Lower a nocked arrow on the next simulation tick. Losing the last
// input source is never a deliberate release of the string.
static void interruptBow(unsigned held) {
    if ((held & SHOT) || bowRelease) interruptedBow=true;
    drawDown=drawWaiting=false;
    otherFingers=0;
}

void dfInputContextChanged(void) {
    ensure();
    rideAction=RideNone;
    interruptBow(anyHeld());
    blocked |= anyHeld();
    memset(edges, 0, sizeof edges);
    keyCount = firstKey = 0;
    guardedRelease = 0;
    bowHover = bowRelease = DFBowNoDrop;
    lookX = lookY = runTurn = runTilt = 0;
    dfCameraReset();
    navDirection = repeatIn = 0;
    waitForCenter = 1;
    draggingReel = 0;
}

void dfInputFocusLost(void) {
    ensure();
    rideAction=RideNone;
    interruptBow(anyHeld());
    blocked = 0;
    for (int i = 0; i < DF_SOURCES; i++) {
        srcHeld[i] = 0;
        srcMoveX[i] = srcMoveZ[i] = 0;
    }
    memset(edges, 0, sizeof edges);
    keyCount = firstKey = 0;
    guardedRelease = 0;
    bowHover = bowRelease = DFBowNoDrop;
    lookX = lookY = runTurn = runTilt = 0;
    dfCameraReset();
    navDirection = repeatIn = 0;
    waitForCenter = 1;
    draggingReel = 0;
}

void dfInputCancelSource(int source) {
    ensure();
    if (source < 0 || source >= DF_SOURCES)
        return;
    unsigned oldAny = anyHeld();
    if (source==DF_SOURCE_TOUCH) interruptBow(srcHeld[source]);
    else if ((srcHeld[source]&SHOT) && !(srcHeld[DF_SOURCE_TOUCH]&SHOT)) interruptedBow=true;
    edges[source] = 0;
    lookX = lookY = runTurn = runTilt = 0;
    dfCameraReset();
    srcHeld[source] = 0;
    srcMoveX[source] = srcMoveZ[source] = 0;
    unsigned newAny = anyHeld();
    blocked &= ~(oldAny & ~newAny);
    if (source == DF_SOURCE_TOUCH) {
        rideAction=RideNone;
        keyCount = firstKey = draggingReel = 0;
        guardedRelease = 0;
        bowHover = bowRelease = DFBowNoDrop;
    }
    if (source == DF_SOURCE_CONTROLLER)
        controllerActive = 0;
}

unsigned dfInputCurrentHeld(void) { ensure(); return anyHeld(); }
unsigned dfInputCurrentBlocked(void) { ensure(); return blocked; }
int dfInputControllerActive(void) { return controllerActive; }
Point dfInputTouchVector(void) {
    return (Point){srcMoveX[DF_SOURCE_TOUCH],srcMoveZ[DF_SOURCE_TOUCH]};
}

static unsigned navigate(Game *g, Point l) {
    (void)g;
    // Hold-to-start then repeat, matching src/platform/input.c.
    if (dist(l.x, l.z) < .3f) {
        waitForCenter = 0;
        navDirection = 0;
        return 0;
    }
    if (waitForCenter || !autoRepeat)
        return 0;
    unsigned d = fabsf(l.x) > fabsf(l.z) ? (l.x > 0 ? RIGHT : LEFT) : (l.z > 0 ? UP : DOWN);
    if (!navDirection && fmaxf(fabsf(l.x), fabsf(l.z)) > .52f) {
        navDirection = (int)d;
        repeatIn = 24;
        return d;
    }
    if (navDirection == (int)d && --repeatIn <= 0) {
        repeatIn = 9;
        return d;
    }
    return 0;
}

int dfInputBowChoice(const Game *g) {
    if (!g || g->page!=PLAY || !drawing(g) || g->fight.action.released)
        return DFBowNoDrop;
    return !g->p.riding && !g->y && !g->dodge && g->energy>=rollStamina(g) ?
           DFBowRoll : DFBowLower;
}

// One tap owns only the whistle. Travel and look contacts continue
// normally. If anything interrupts it, a later tick cannot resume it.
bool dfInputCanCallRowan(const Game *g) {
    return g && g->page==PLAY && !g->pen.open && !g->p.riding &&
           (g->p.sunhart&COURIER) && outside(g->p.area) && !rowing(g) &&
           !g->cart.active && !g->line.active && !g->parade.active &&
           !g->wild.progress && !g->bout.running;
}

void dfTouchStopWhistle(void) {
    if (rideAction==RideCalling || rideAction==RideStart) rideAction=RideNone;
}

void dfTouchRowan(bool dismount) {
    ensure();
    if (controllerActive) return;
    if (dismount) rideAction=RideDown;
    else if (rideAction==RideNone) rideAction=RideStart;
    else dfTouchStopWhistle();
}

static void ridingInput(Game *g,Cmd *cmd) {
    if (rideAction==RideNone) return;
    int wanted=rideAction;
    rideAction=RideNone;
    if (controllerActive || !g || g->page!=PLAY || g->pen.open ||
        ((cmd->hit|cmd->held)&~(unsigned)SPRINT)) return;
    if (wanted==RideDown) {
        // A stale dismissal must never become a dodge on foot.
        if (g->p.riding) {
            cmd->held|=B;
            cmd->hit|=B;
        }
        return;
    }
    if (!dfInputCanCallRowan(g) || (blocked&UP)) return;
    if (wanted==RideStart) cmd->held|=DF_ROWAN_CALL;
    else if (!g->whistle) return;
    cmd->held|=UP;
    rideAction=RideCalling;
}

Cmd dfInputBuild(Game *g, int consumeMotion) {
    ensure();
    float mx = 0, mz = 0;
    if (controllerActive) {
        mx = srcMoveX[DF_SOURCE_CONTROLLER];
        mz = srcMoveZ[DF_SOURCE_CONTROLLER];
    } else {
        mx = srcMoveX[DF_SOURCE_TOUCH];
        mz = srcMoveZ[DF_SOURCE_TOUCH];
    }
    float dead = deadPercent(g ? g->opt.deadzone : 0) * .01f;
    Point l = shapeStick(mx, mz, dead);
    unsigned raw = anyHeld();
    // blocked bits stay unavailable until their physical holders are released.
    blocked &= raw;
    unsigned hit = (edges[0] | edges[1]) & ~blocked;
    if (keyCount) {
        if (!g || g->page!=BAND_PAGE || controllerActive || hit) keyCount=0;
        else {
            hit=keys[firstKey];
            firstKey=(firstKey+1)%COUNT(keys);
            --keyCount;
        }
    }
    // The bench and the loose hammer read their own draw counter.
    // A missing held bit releases it, even on the first tick after a
    // pause. Leave a shot already in flight (including the bench's
    // retained tension for its range readout) entirely alone.
    if (g && g->page==WORKSHOP && g->bench.draw && !g->bench.arrow &&
        (interruptedBow || g->bench.mode==FLOOR_REST))
        g->bench.draw=0;
    if (interruptedBow) {
        if (g && !g->fight.action.released) lowerBow(g);
        interruptedBow=false;
    }
    // During recovery the game won't accept a fresh Sunstring press.
    // Wait only for a live Draw contact. Repeating both levels without
    // the Shoot edge would silently change that gesture into Guard.
    if (drawWaiting && !controllerActive && !(blocked&DF_DRAW_CHORD) &&
        g && g->page==PLAY && g->p.weapon && !g->p.riding) {
        if (g->attack || g->cool>1 || g->dodge || (hit&B)) {
            unsigned wait=DF_DRAW_CHORD & ~otherFingers;
            raw &= ~wait;
            hit &= ~wait;
            if (hit&B) {
                blocked|=wait;
                drawWaiting=false;
            }
        } else {
            hit |= SHOT;
            drawWaiting=false;
        }
    }
    // Resolve the drop on the same game tick as releasing the string.
    // The regular dodge path lowers the bow and charges stamina. If the
    // roll is unavailable, put the arrow away without firing or rolling.
    if (bowRelease && !controllerActive) {
        int available=dfInputBowChoice(g);
        if (bowRelease==DFBowRoll && available==DFBowRoll && !(blocked&B))
            hit |= B;
        else if (available)
            lowerBow(g);
    }
    // A touch which began and ended between display callbacks still occupies
    // one simulation tick (including any modifier that went down with it).
    unsigned held = (raw | hit) & ~blocked;
    if (guardedRelease && (hit & guardedRelease) && !(blocked & L)) held |= L;
    // In the original game the guide button doubles as Growing with
    // Guard held. Only an explicit choice may spend mana on touch.
    // Preserve physical controller chords and the live Guard contact.
    if (g && g->page==PLAY && (hit & edges[DF_SOURCE_TOUCH] & WONDER) &&
        guardedRelease!=WONDER) {
        held &= ~L;
        hit &= ~L;
    }
    guardedRelease = 0;
    bowRelease = DFBowNoDrop;
    memset(edges, 0, sizeof edges);

    Cmd c = {l.x, l.z, 0, 0, held, hit};
    // Aim for the finger at the normal steering speed. The game remains
    // in charge of clamping, fish motion, alignment, time and catch logic.
    if (!controllerActive && draggingReel && g && g->page == ANGLING &&
        g->rod.mode == REEL && (held & A))
        c.x = clamp((reelTarget - g->rod.cursor) / .037f, -1, 1);
    if (consumeMotion) {
        float parts = fmaxf(1, fmaxf(fabsf(lookX) * .25f, fabsf(lookY) / 3.f));
        c.turn = lookX / parts;
        c.tilt = lookY / parts;
        lookX -= c.turn;
        lookY -= c.tilt;
        if (!controllerActive && g && g->page==PLAY && (held&SPRINT)) {
            c.turn=clamp(c.turn+runTurn,-4,4);
            c.tilt=clamp(c.tilt+runTilt,-3,3);
        }
        if (!controllerActive) dfCameraTravel(g,&c);
    }
    if (g) {
        if (g->page == MAP && g->desk.mode == MOVE_CURSOR) {
            waitForCenter = 1;
            navDirection = 0;
        } else if (g->page != PLAY && g->page != ANGLING && g->page != PAD_CHECK &&
                   !dfSteeringFlight(g)) {
            c.hit |= navigate(g, l);
        } else {
            // Leaving menus: the next menu entry starts fresh, not mid-repeat.
            navDirection = 0;
            waitForCenter = 1;
        }
    }
    ridingInput(g,&c);
    return c;
}

// ---- ObjC-safe bridge ------------------------------------------------------
_Static_assert(DF_BIT_A == A && DF_BIT_B == B && DF_BIT_X == X && DF_BIT_Y == Y &&
               DF_BIT_L == L && DF_BIT_R == R && DF_BIT_SPRINT == SPRINT && DF_BIT_SHOT == SHOT &&
               DF_BIT_UP == UP && DF_BIT_DOWN == DOWN && DF_BIT_LEFT == LEFT && DF_BIT_RIGHT == RIGHT &&
               DF_BIT_START == START && DF_BIT_SELECT == SELECT && DF_BIT_WONDER == WONDER &&
               DF_BIT_BLADE == CHOOSE_BLADE && DF_BIT_BOW == CHOOSE_BOW &&
               DF_BIT_STAFF == CHOOSE_STAFF && DF_BIT_MAUL == CHOOSE_MAUL, "Cmd mapping");
void dfTouchSetMove(float x, float z) {
    dfCameraLift();
    dfInputSetMove(DF_SOURCE_TOUCH,x,z);
}
void dfTouchSetReel(int active, float cursor) {
    ensure();
    draggingReel = active && isfinite(cursor);
    if (draggingReel) reelTarget = clamp(cursor,-1,1);
}
void dfTouchSetContacts(unsigned buttons,int draw) {
    ensure();
    otherFingers=buttons;
    if (!draw || !drawDown) drawWaiting=draw!=0;
    drawDown=draw!=0;
    dfInputSetHeld(buttons|(drawDown ? DF_DRAW_CHORD : 0),DF_SOURCE_TOUCH);
}
void dfTouchSetHeld(unsigned buttons) {
    bool draw=(buttons&DF_DRAW_CHORD)==DF_DRAW_CHORD;
    dfTouchSetContacts(draw ? buttons&~DF_DRAW_CHORD : buttons,draw);
}
void dfTouchTap(unsigned bit) { dfInputTap(bit); }
// The guard finger lifts between game ticks. Carry its existing hold
// through the chosen action for one tick without a second parry edge.
void dfTouchGuardRelease(unsigned action) {
    ensure();
    if (controllerActive || guardedRelease || !(srcHeld[DF_SOURCE_TOUCH] & L) ||
        (action!=X && action!=R && action!=A && action!=Y && action!=WONDER) ||
        (blocked & (L|action)) || (anyHeld() & action)) return;
    edges[DF_SOURCE_TOUCH] |= action;
    guardedRelease=action;
}
static int activeDrop(int choice) {
    unsigned held = srcHeld[DF_SOURCE_TOUCH]&~blocked;
    if (controllerActive || (held&DF_DRAW_CHORD)!=DF_DRAW_CHORD) return DFBowNoDrop;
    return choice==DFBowRoll || choice==DFBowLower ? choice : DFBowNoDrop;
}
void dfTouchBowHover(int choice) {
    ensure();
    bowHover=activeDrop(choice);
}
int dfTouchBowTarget(void) { return bowHover; }
void dfTouchBowRelease(int choice) {
    ensure();
    bowRelease=activeDrop(choice);
    bowHover=DFBowNoDrop;
}
void dfTouchAddLook(float turn, float tilt) { dfInputAddLook(turn, tilt); }
void dfTouchSetRunLook(float turn,float tilt) {
    ensure();
    bool active=(srcHeld[DF_SOURCE_TOUCH]&SPRINT) && !(blocked&SPRINT) && !controllerActive;
    runTurn=active && isfinite(turn) ? clamp(turn,-1,1) : 0;
    runTilt=active && isfinite(tilt) ? clamp(tilt,-1,1) : 0;
}
void dfTouchCancelShot(void) {
    ensure();
    // The finger left Shoot. Drop even a press shorter than one tick.
    // Other contacts, especially a moving thumb, still own their input.
    if (!(srcHeld[DF_SOURCE_TOUCH]&SHOT)) return;
    edges[DF_SOURCE_TOUCH]&=~SHOT;
    if (!(srcHeld[DF_SOURCE_CONTROLLER]&SHOT)) interruptedBow=true;
    dfInputSetHeld(srcHeld[DF_SOURCE_TOUCH]&~SHOT,DF_SOURCE_TOUCH);
}
void dfTouchCancel(void) {
    dfInputCancelSource(DF_SOURCE_TOUCH);
    dfInputSetMove(DF_SOURCE_TOUCH, 0, 0);
}
void dfControllerSetActive(int active) { dfInputSetControllerActive(active); }
void dfControllerSetMove(float x, float z) { dfInputSetMove(DF_SOURCE_CONTROLLER, x, z); }
void dfControllerSetHeld(unsigned buttons) { dfInputSetHeld(buttons, DF_SOURCE_CONTROLLER); }
void dfControllerAddLook(float turn, float tilt) { dfInputAddLook(turn, tilt); }
void dfControllerCancel(void) {
    dfInputCancelSource(DF_SOURCE_CONTROLLER);
    dfInputSetMove(DF_SOURCE_CONTROLLER, 0, 0);
}
