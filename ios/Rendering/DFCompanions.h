#pragma once
#include "animal.h"

void dfRiverHare(Rig *r,V at,float time,float phase,const HareMotion *motion,
                 const Model *coat,const Model *band);

void dfBellwing(Rig *r,V at,float scale,const Model *basic);
void dfLanternGlow(float strength,float t);

#ifdef DF_REPLAY_AUDIT
const Model *dfWingModel(int side);
unsigned dfCompanionFacets(int row);
#endif
