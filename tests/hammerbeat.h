#pragma once
#include "game.h"

// Used by the journey, weapon matrix and interrupted-write tests.
static inline unsigned catchBeat(const Game *t) {
    const Triphammer *r = &t->furnace.ram;
    if (r->stage == RAM_FALL && r->tick <= 4)
        return L;
    if (r->stage == RAM_EXPOSED) {
        if (t->p.weapon == BOW && r->draw >= pullTime(bowLimb(&t->p)))
            return 0;
        return X;
    }
    if (r->stage == RAM_REST) {
        if (r->tick > 52 && r->z > -2.36f)
            return DOWN;
        if (r->tick < 41 && r->z < -.78f)
            return UP;
    }
    return 0;
}
