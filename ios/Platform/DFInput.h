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
void dfInputAddLook(float turn, float tilt);
void dfInputSetControllerActive(int active);
void dfInputSetAutoRepeat(int enabled);

// Builds the command for this simulation tick. consumeMotion is true only for
// the first tick of a presentation frame; latched hits are consumed by the
// first tick that runs after they happened.
Cmd dfInputBuild(Game *g, int consumeMotion);

// Test/diagnostic accessors.
unsigned dfInputCurrentHeld(void);
unsigned dfInputCurrentBlocked(void);
int dfInputControllerActive(void);

#ifdef __cplusplus
}
#endif
