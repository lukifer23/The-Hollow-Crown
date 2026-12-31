#pragma once
#include "render.h"

// The shoe history is presentation state. Advance it once per game tick
// regardless of the number of frames displayed for that tick.
void dfTracksReset(void);
void dfTracksStep(const Game *g);
void dfTracksDraw(const Game *g);
float dfTreadPressure(float x,float z,float *across,float *along);
