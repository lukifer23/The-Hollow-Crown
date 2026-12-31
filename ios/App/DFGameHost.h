#pragma once
// Shared game host used by the iOS view controller (and testable from host
// tools). Owns the canonical Game, fixed-step accumulator and Metal surface.
#ifdef __cplusplus
extern "C" {
#endif
#include <stdbool.h>
#include <stdint.h>

// dataDir is the writable Application Support directory; resourcesDir holds
// manifest.txt and the generated blobs. Returns 1 on success.
int dfHostStart(const char *dataDir, const char *resourcesDir);
void dfHostStop(void);
// Advance simulation/render and present into a CAMetalLayer (may be NULL for
// offline frame runs). dt is seconds since the previous presentation.
void dfHostFrame(double dt, void *metalLayer, int drawableWidth, int drawableHeight);
// A whole in-memory command queue entry. The oldest queued command is used on
// the next simulation tick; an empty queue produces a neutral Cmd.
typedef struct {
    float x, z, turn, tilt;
    unsigned held, hit;
} DFCmd;
void dfHostPushCmd(DFCmd c);
void dfHostClearInput(void);
// Lifecycle: safe to call repeatedly. Pauses simulation/audio and clears
// pending input; resume resets timing so no backlog is simulated.
void dfHostPause(void);
void dfHostResume(void);
// Diagnostics / tests.
const void *dfHostGame(void);
int dfHostReady(void);
const char *dfHostError(void);
#ifdef __cplusplus
}
#endif
