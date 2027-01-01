#pragma once
#include "rig.h"

// One world-space pose for the traveler, hooves and their contact shadows.
typedef struct DFReins {
    HoofTracks road;
    float pitch[4],roll[4],yaw[4],face,incline,turn;
} DFReins;
int dfSunhartLook(Rig *r,V origin,int post,float size,float t,float phase,float speed,HartSpring spring);
void dfReinsAdvance(const Game *g);
void dfReinsSample(const Game *g,DFReins *out,HartSpring *step);

#if defined(DF_REPLAY_AUDIT)
enum { DFReinsPlay=1,DFReinsSide,DFReinsFront,DFReinsBack,DFReinsClose };
typedef struct {
    V muzzle,tail,chest,saddle,withers,ears[2],stifle[2];
    V dock,tuft,tip,brass[2],clapper[2];
    V stud[2],socket[2],hand[2],tread[2],mail,roll;
    float slack[2],collar[2],ankleGap[2];
    V shoulder[4],knee[4],ankle[4],foot[4],toe[4];
    float blink,gap[4],seam[4];
    int faces,sign;
    unsigned held;
} DFRowanTrace;
extern DFRowanTrace dfRowanTrace;
extern int dfReinsView;
void dfRecordHart(const Joint *bones,HartSpring spring,int faces);
#endif
