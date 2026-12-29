#pragma once
#include "game.h"

// The two original story lists use flags instead of Chapter records.
// The actual next stop can still be a local door or a missing ingredient.
const Task *valleyStep(const Save *p, int quest);

bool companionGlance(const Game *g, int who, float x, float z, float *yaw);

const char *exerciseHint(const Game *g);
static inline bool timedLesson(const Game *g) {
    return g->p.area == TRAINING && g->bout.running && g->p.tracked == Q_FEN &&
           !g->pin && !g->arrived;
}

// Until Rue gives her performance, the diving hood takes a ticket
// instead of taking the traveler back below the lake.
#define RILL_TICKET_GOAL "Show ticket at Rill's hood"
static inline bool rillWaiting(const Save *p) {
    return (p->curtain & (LAST_SEAT | GAVE_SHOW)) == LAST_SEAT;
}

// Arrival lasts until inspection, a new direction or walking away.
// Positive arrivals are ordinary sites. Negative ones use the same
// numbering as the Places page. Neither is another saved pin.
static inline int arrivedPlace(const Game *g) {
    return g->arrived < 0 && !g->pin && g->p.area == FIELD ? -1 - g->arrived : -1;
}

static inline bool sharesClue(int site) {
    return site == EDA || site == JORY || site == BESS || site == KIT;
}

static inline bool atLandmark(const Game *g, int site) {
    const Save *p = &g->p;
    if (site == -4)
        return arrivedPlace(g) >= 0;
    if (p->area != FIELD || !(site == ROAD_TARGET || site == CLASS_TARGET ||
                              site == HART_TARGET || site == POT_TARGET ||
                              site == LINE_TARGET || site == WORKS_TARGET))
        return false;
    int mark = nearbyPlace(g);
    if (mark < 0)
        return false;
    switch (site) {
    case HART_TARGET:
        return !followsLane(p) && p->garland != WAKING_WOOD && mark == garlandMark(p);
    case POT_TARGET: return mark == potteryLead(p);
    case LINE_TARGET: return mark == lineLead(p);
    case CLASS_TARGET: return mark == classLead(p);
    case ROAD_TARGET: return mark == roadLead(p);
    default: return mark == SPLIT_MILL || mark == FOUNTAIN_HEAD;
    }
}

// Check the actual action under the player's thumb. A different nearby
// prompt wins over distance alone. Any unpicked bloom serves Len.
static inline bool atPrompt(const Game *g, int site) {
    int id = g->target;
    if (id < 0)
        return atLandmark(g, site) && !foesNear(g, SIGHT_FOE);
    if (site == -3)
        return id >= HERB1 && id <= HERB4 && !(g->p.picked & (1 << (id - HERB1)));
    return id == (site == -10 ? nextApple(&g->p) : site);
}

static inline bool canPrompt(const Game *g) {
    return !g->tern.call && !g->wild.progress;
}

// Same turn words on the needle and on the requested next step.
enum { WALK_ON, FACE_BACK, FACE_RIGHT, FACE_LEFT };
static inline int whichTurn(float angle) {
    return fabsf(angle) < .36f ? WALK_ON : fabsf(angle) > 2.55f ? FACE_BACK :
           angle > 0 ? FACE_RIGHT : FACE_LEFT;
}
