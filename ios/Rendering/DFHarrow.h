#pragma once
#include "render.h"

void dfHarrowAdvance(const Game *g);
Point dfHarrowCenter(const Game *g);
void dfHarrowDraw(const Game *g,const Enemy *e,V ground,float yaw,float rest,float time);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    V center,hub[2],pin[2],tooth,brim;
    float yaw,sleep,clearance[2];
    int faces;
} DFHarrowTrace;
extern DFHarrowTrace dfHarrowTrace;
#endif
