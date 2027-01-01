#pragma once
#include "render.h"

// Generated on room entry. The decorative geometry stays grounded
// in the fixed hollows from the campaign.
void dfFieldFloor(int first);
void dfFieldHedge(float x,float z,float radius,float height,int seed);
void dfFieldHills(void);
void dfFieldBank(int side);
void dfHarvestMargin(void);
void dfFurrows(void);
void dfHayChaff(void);
void dfHayricks(const Game *g);
#ifdef DF_REPLAY_AUDIT
extern int dfHayCoverage[LAIR_PROPS];
#endif
