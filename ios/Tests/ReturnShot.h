#pragma once
#include "game.h"

// All four feathers, no mirror shield. The pan returns a 24-point spark,
// halved by the Rook's closed armor. A perfect guard opens it instead.
static inline bool dfPanLanded(const Game *g) {
    return g->page==PLAY && g->p.area==TRAINING && g->p.badges==GRADUATED &&
           panInHand(&g->p) && !mirrorShield(&g->p) && g->parade.active &&
           g->parade.act==ROOK_ACT && g->parade.ribbons==g->parade.initial &&
           g->enemy[ROOK].hp==encounters[ROOK].hp-12 && g->fight.reflected &&
           g->fight.lastTarget==ROOK && g->fight.amount==12 && valid(&g->p);
}
