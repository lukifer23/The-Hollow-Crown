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
void dfWayBack(const Game *g,int k);
#ifdef DF_REPLAY_AUDIT
extern int dfHayCoverage[LAIR_PROPS],dfBackCoverage,dfLampCoverage;
extern struct DFFindTrace { V edge; int faces; } dfFindTrace;
#endif

// Built with the room, followed by the parts that move on collection.
void dfWishingPool(void);
void dfHarpSeat(void);
void dfHollowFind(const Game *g,int k);

typedef struct {
    V pin;
    float s,c,angle;
} DFFindLid;
DFFindLid dfFindLid(int k,float open);

// Position of the actual find, distinct from the approach in the site table.
static inline V dfHollowFindAt(int k) {
    const Site *s=sites+HOLLOW_FIND+k;
    switch (k) {
    case OLD_HARROW: return (V){s->x,0,s->z+.90f};
    case THE_SPOUT: return (V){s->x+.2f,0,s->z+1.4f};
    case THE_DRAUGHT: return (V){s->x,0,s->z+.9f};
    default: return (V){s->x,0,s->z+1};
    }
}
