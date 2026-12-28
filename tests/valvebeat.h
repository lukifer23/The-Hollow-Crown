#pragma once
#include "game.h"

// Only start moving towards a target after the valve is unambiguous.
// Leave each opening in view, even if the traveler has a quick sword.
static inline unsigned meetGlove(const Game *t) {
    const Palace *w = &t->palace;
    const RailFight *r = &w->rail;
    if (r->stage == DROP_GLOVE && r->tick <= 4)
        return L;
    unsigned move = 0;
    if (gloveKnown(t)) {
        float gap = valveX(w->target) - r->x;
        move = gap > .08f ? RIGHT : gap < -.08f ? LEFT : 0;
        if (practiceOpen(&t->p) && t->p.area == UPPER_GEAR && !w->opening) {
            float dz = railDepth(t, w->target) - r->z;
            move |= dz > .08f ? UP : dz < -.08f ? DOWN : 0;
        }
    }
    if (!w->opening)
        return move;
    if (r->spark > 6)
        return 0;
    if (t->p.weapon != BOW)
        return X;
    // The long horn bow needs a walking draw on the upper crossing.
    return move | (r->draw >= pullTime(bowLimb(&t->p)) ? 0 : X);
}
