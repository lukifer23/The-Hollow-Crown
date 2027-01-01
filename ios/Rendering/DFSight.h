#pragma once
#include "render.h"

typedef struct { int first, panel, face, level, figure, groom; } DFSight;
DFSight dfSightBegin(const Game *g,V top,float halfWidth);
void dfSightEnd(DFSight sight);
// A moving obstacle and all its fittings share a coverage value.
int dfSightLevel(const Game *g,V top,float halfWidth);
int dfSightVolume(const Game *g,V top,float halfWidth,float feather);
DFSight dfSightGroup(void);
void dfFriendEnd(DFSight sight,const Game *g,V center,float radius,float wing);
void dfHouseholdEnd(DFSight sight,const Game *g,V center,float radius,int pet);
#ifdef DF_REPLAY_AUDIT
int dfFriendVisibility(int pet);
#endif
int dfSightSubmit(void);
void dfSightPrints(void);

static inline bool dfSightEnabled(const Game *g) {
    return g->page==PLAY && !g->opt.firstPerson && !g->wild.progress && !g->cart.active &&
           !g->line.active && outside(g->p.area);
}

// The original floating marker is 62 cm tall. Keep it attached to
// the site while limiting the projected height to about 8 percent
// of the image. Ease into full size before distant markers get small.
static inline float dfMarkerScale(float depth,float zoom) {
    float q=fmaxf(0,depth-.18f)/fmaxf(.1f,zoom)*.14f;
    if (q<=.78f) return q;
    float tail=clamp((1.22f-q)/.44f,0,1);
    return 1-.22f*tail*tail;
}

// Snowball, torso, then one of the four hats, including the sprig.
static inline float dfSnowHeight(const Save *p) {
    int size=snowRolled(p);
    static const float top[]={2.06f,2.f,2.22f,2.02f};
    return size>=3 ? top[snowmen(p)%4] : size==2 ? 1.46f : size==1 ? .92f : 0;
}
