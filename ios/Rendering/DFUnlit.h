#pragma once

#include "rig.h"

// World actors, offscreen movement and the book use the same bind pose.
// The book has no world clock and never mutates a traveler's pose history.
void dfUnlitAdvance(const Game *g);
void dfUnlitShadow(const Game *g,int id,float *x,float *z,float *size,int *alpha);
bool dfUnlitDraw(const Game *g,int id,const Enemy *e,int kind,V ground,float t,bool lit);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    int state,flash,faces,health,live,impact;
    float heading;
    bool lit,gather;
} DFDimTrace;
extern DFDimTrace dfDimTrace[3];
typedef struct {
    V foot,other,hinge,tip;
    float lift,heading,wind,release,gap,low,heel,rim;
    int tick,faces,warning;
} DFUnlitTrace;
extern DFUnlitTrace dfUnlitTrace[DEEP_END-DEEP_FOES];
#endif
