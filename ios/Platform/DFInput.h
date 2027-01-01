#pragma once
// Framerate-independent input state for the iOS port. Touch, controller and
// test injection feed persistent levels and edge latches here; exactly one
// canonical Cmd is produced at each simulation tick.
#include "game.h"
#ifdef __cplusplus
extern "C" {
#endif

enum { DF_SOURCE_TOUCH = 0, DF_SOURCE_CONTROLLER = 1, DF_SOURCES = 2 };

void dfInputInit(void);
// Context change (page/area transition): no new hits for already-held actions
// until they are released; camera deltas and navigation repeat are cleared.
void dfInputContextChanged(void);
// Focus/background: cancel everything, requiring release of anything held.
void dfInputFocusLost(void);
// Disable a source (touch sheet leaves, controller disconnects): release its
// levels/buttons without injecting edges of its own.
void dfInputCancelSource(int source);

void dfInputSetMove(int source, float x, float z);
void dfInputSetHeld(unsigned buttons, int source);
void dfInputTap(unsigned bit);
void dfInputKey(unsigned bit);
void dfInputAddLook(float turn, float tilt);
void dfInputSetControllerActive(int active);
void dfInputSetAutoRepeat(int enabled);
// The same page also contains planning, lamp and letter menus. Steer
// only during flight. An explicit destination button still works then.
static inline bool dfSteeringFlight(const Game *g) {
    const NightRun *n=&g->winds.night;
    return g->page==ROUND_PAGE && !n->help &&
           (n->stage==NIGHT_OFF || n->stage==NIGHT_FLY || n->stage==NIGHT_FIGHT);
}

// Stable values for the frame trace. Only the guard bout removes Boost.
enum DFWingMode { DFOnGround, DFRoundWings, DFRimeWings, DFMailWings, DFGuardWings };
static inline int dfWingMode(const Game *g) {
    if (g->page==PLAY && g->p.area==KITE_SEA) return DFRimeWings;
    if (!dfSteeringFlight(g)) return DFOnGround;
    return g->winds.night.stage==NIGHT_FIGHT ? DFGuardWings :
           g->winds.night.stage==NIGHT_FLY ? DFMailWings : DFRoundWings;
}

// Each simulation tick consumes one bounded portion of camera motion.
// Latched hits are consumed only once, even during catch-up.
Cmd dfInputBuild(Game *g, int consumeMotion);
int dfInputBowChoice(const Game *g);
bool dfInputCanCallRowan(const Game *g);

// The touch stick owns a course until released or the active page changes.
void dfCameraTravel(const Game *g,Cmd *c);
void dfCameraLift(void);
void dfCameraReset(void);

// Test/diagnostic accessors.
unsigned dfInputCurrentHeld(void);
unsigned dfInputCurrentBlocked(void);
int dfInputControllerActive(void);
Point dfInputTouchVector(void);

#ifdef __cplusplus
}
#endif
