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
// The game recomputes proximity on the next play step. In the first
// frame back from dialogue the old object may already have been taken.
// Honor the same explicit resident priority as nearest().
static inline int dfOfferedSite(const Game *g) {
    int id=g->target;
    if (g->page!=PLAY || id<0) return id;
    // The Draught can still be nearby during the latch cooldown.
    // Match shutDoor() even while nearest() keeps returning this site.
    if (id>=HOLLOW_DOOR && id<HOLLOW_DOOR+LAIR_PROPS &&
        g->hollow.door[id-HOLLOW_DOOR]) return -1;
    return id<SITES && (siteStands(g,id) || visitingSite(g)==id) ? id : -1;
}
// Share terrain upload work across all samples of one fixed gameplay tick.
bool dfMotionDraw(Game *picture, const Game *current);
