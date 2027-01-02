#pragma once
#include "rig.h"

// The first 66 ticks follow the trade. The guests have one extra
// second to settle while the player reads. Both halves can be skipped.
enum { DFKettlePass=66, DFKettleEnd=126, DFLampTicks=60 };
static inline int dfKettleAge(const Game *g) {
    if (g->opt.steady || appleDisplay.reduceMotion) return DFKettleEnd;
    if (g->clay.mode==LIGHT_FEAST) return DFLampTicks-g->clay.flash;
    if (g->clay.flash) return DFKettlePass-g->clay.flash;
    int start=appleDisplay.potMoved-1;
    int age=g->poseTime-start;
    return start>=0 && age>=DFKettlePass && age<DFKettleEnd ? age : DFKettleEnd;
}

bool dfShoreCrab(const Joint *base,float time,float phase,float pace,float size,float call,float tuck);
void dfKettleLamp(const Game *g,float time,V origin,Color glaze,float range);
void dfKettleTable(const Game *game,float time,V origin,const Color colors[5]);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    V hip[6],knee[6],ankle[6],toe[6],eyes[2],palm[2];
    float fold[6],lift,call,peek;
} DFCrabTrace;
typedef struct {
    DFCrabTrace crab[3];
    Joint pot[5];
    float age,lid[5],clearance;
    int seen[5],faces;
} DFKettleTrace;
extern DFKettleTrace dfKettleTrace;
extern DFCrabTrace dfShoreTrace;
void dfTestShoreStep(const Joint *base,float phase,float pace,float tuck);
typedef struct { Joint lamp; V knot; float age,warm; } DFLampTrace;
extern DFLampTrace dfLampTrace;
#endif
