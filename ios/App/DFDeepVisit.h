#pragma once
#include "game.h"

// Present only in the Underdeep recording. Record the whole trip's
// discoveries, including the last trip back through the save banks.
// Inside the room, keep the combatants and crystals separate by ID.
typedef struct {
    uint32_t bits;
    uint16_t glow,alive;
    int16_t hp,first;
    uint8_t awake,dozing,splits,wave,puffs,blots,inhale,lit;
} DFDeepVisit;
_Static_assert(DEEP_END-DEEP_FOES<=16 && WAKERS<=8 && PROJECTILES<256,
               "Underdeep measurement masks");

static inline DFDeepVisit dfDeepVisit(const Game *g) {
    DFDeepVisit v={.bits=g->p.deep,.glow=g->fight.glow};
    if (g->p.area!=UNLIT_ROOMS) return v;
    const Enemy *big=g->enemy+BIG_DIM_FOE;
    v.hp=big->hp;
    v.splits=big->toy;
    v.wave=big->wave;
    v.first=g->waker[0];
    for (int k=0;k<WAKERS;k++) {
        if (g->waker[k]>0) v.awake|=1u<<k;
        if (g->waker[k]<0) v.dozing|=1u<<k;
    }
    for (int i=DEEP_FOES;i<DEEP_END;i++) {
        const Enemy *e=g->enemy+i;
        if (e->hp<=0) continue;
        v.alive|=1u<<(i-DEEP_FOES);
        if (encounters[i].kind==SNUFFER && e->wind) v.inhale|=1u<<(i-DEEP_FOES);
    }
    for (int i=0;i<PROJECTILES;i++) {
        const Missile *m=g->fight.shots+i;
        if (m->left<=0 || !deepFoe(m->owner)) continue;
        if (encounters[m->owner].kind==SNUFFER) v.puffs++;
        if (m->owner==BIG_DIM_FOE) v.blots++;
    }
    v.lit=big->hp>0 && inLight(g,big->x,big->z);
    return v;
}
