#pragma once
#include "render.h"

typedef struct { int first, panel, face, level, figure; } DFSight;
DFSight dfSightBegin(const Game *g,V top,float halfWidth);
void dfSightEnd(DFSight sight);
int dfSightSubmit(void);
void dfSightPrints(void);

static inline bool dfSightEnabled(const Game *g) {
    return g->page==PLAY && !g->opt.firstPerson && !g->wild.progress && !g->cart.active &&
           !g->line.active && !g->p.riding && outside(g->p.area);
}

// Snowball, torso, then one of the four hats, including the sprig.
static inline float dfSnowHeight(const Save *p) {
    int size=snowRolled(p);
    static const float top[]={2.06f,2.f,2.22f,2.02f};
    return size>=3 ? top[snowmen(p)%4] : size==2 ? 1.46f : size==1 ? .92f : 0;
}
