#pragma once
#include "game.h"

// The renderer borrows a snapshot for a frame. Input, audio, collisions and
// saving always use the current game. A cut invalidates both cameras.
void dfMotionReset(void);
void dfMotionBeforeStep(const Game *current);
// Track action changes at simulation cadence, even on a 60 Hz display
// where the renderer has no need for a second full game snapshot.
void dfMotionClearAction(void);
void dfMotionStep(Game *g, Cmd c);
void dfMotionAdvance(const Game *current);
bool dfMotionFlight(const Game *current);
static inline bool dfPostCard(const Game *g) {
    return g->page==AIRMAIL && g->p.area==KITE_SEA &&
           (g->flight.card==FIRST_LIGHT || g->flight.card==MAIL_REPLY || g->flight.card==GATE_RETURN);
}
bool dfMotionActivity(const Game *current);
Game *dfMotionSample(Game *current, float fraction);
// Share terrain upload work across all samples of one fixed gameplay tick.
bool dfMotionDraw(Game *picture, const Game *current);
