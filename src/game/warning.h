#pragma once
#include "game.h"
#include "fieldmagic.h"
#include "memories.h"
#include "fieldcraft.h"

// The floor warning and contact sample the same expanding ring.
enum { PULSE_STEPS = 26 };
#define PULSE_EDGE .484f
static inline float pulseRadius(int kind, int elapsed) {
    return elapsed * ringReach(kind) / PULSE_STEPS;
}

// These windups also clear any buffered jump in motion.c.
static inline bool attackLocksJump(const Game *g) {
    int form = g->fight.action.form;
    return g->attack && (form == GREAT_TOLL || form == STARWEAVE || form == SUNWHEEL);
}

// Ordinary melee strikes cover a forward sector plus the area
// immediately beside the attacker. Shared with the floor warning.
#define BLOW_NEAR 1.03f
#define BLOW_MIN_COS .26f

typedef struct {
    int count, damage;
    float angle[3], reach;
} ShotPlan;
ShotPlan shotPlan(int n, const Enemy *e, int mode);
void firePlan(Game *g, int n);
static inline bool windGust(int kind, const Enemy *e) {
    return kind == HUFFER || (kind == DRAUGHT && !e->pulse && !e->move);
}

// A chilled foe spends every other tick waiting, until the ice melts.
static inline int releaseDelay(const Enemy *e) {
    if (!e->wind)
        return 0;
    int pauses = e->wind - (e->chill & 1);
    return e->wind + (pauses < e->chill / 2 ? pauses : e->chill / 2);
}
bool rootsInTime(const Game *g, int n);
// No cue before the blow, after the ice melts, or on a traveling shot.
enum { NO_ICE_STEP, WAIT_FOR_ICE, ROLL_ON_ICE };
int glassCue(const Game *g, int n);
// A press this much too soon waits on the ice instead of missing the blow.
#define ICE_LEAD 8
bool iceHolds(const Game *g);

// A opens the chest. L1 + A answers the fighter's prompt, even if
// the foe is outside the six-step check for close combat. Keep the
// explicit Stories choice by a friend and the lesson at the valve.
static inline bool storyButton(const Game *g) {
    return g->target >= 0 && memoryIndex(g->target) >= 0;
}
static inline bool frostOpponent(const Game *g, int id) {
    return id >= 0 && !g->enemy[id].fading && canChill(g, id) &&
           frostAvailable(g) && !storyButton(g) && !canCool(g);
}

static inline float fanReach(int n) {
    return FROST_REACH + species[encounters[n].kind].radius;
}

// Number of pixels drawn in the strip under the opponent's name.
// A fresh call has a name and no gold yet. The very next frame can
// already be wider, so distinguish that from no call at all.
static inline int warningStrip(const Game *g, int id) {
    const Enemy *e = g->enemy + id;
    if (!e->wind)
        return -1;
    int n = e->windLength
                ? e->windLength
                : (e->pulse ? 72 : species[encounters[id].kind].windup) + (g->opt.mode == 0 ? 12 : 0);
    return 218 * (n - e->wind) / n;
}
