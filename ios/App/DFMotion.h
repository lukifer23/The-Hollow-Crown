#pragma once
#include "game.h"

// The renderer borrows a snapshot for a frame. Input, audio, collisions and
// saving always use the current game. A cut invalidates both cameras.
void dfMotionReset(void);
void dfMotionBeforeStep(const Game *current);
Game *dfMotionSample(Game *current, float fraction);
