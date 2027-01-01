#pragma once
#include "rig.h"

void dfKeeperBeat(const Enemy *enemy,const Enemy *prior,float *windup,float *impact);

// Keep the hand-painted silhouette at distance. Use the original strike
// and recoil pose and the same disintegration clock for every fitting.
void dfKeeper(Rig *rig,const Enemy *enemy,const Model *frame,const Model *hands,
              float time,float windup,float impact);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    V fist[2];
    float wheel,iris,stroke,windup,impact,light;
    int detailed;
} DFKeeperTrace;
extern DFKeeperTrace dfKeeperTrace;
#endif
