#pragma once
#include "rig.h"

// The lost patrol signals share the encounter clock, never the traveler's.
void dfPatrolAdvance(const Game *g);
Impact dfPatrolBurst(const Game *g,int index);
bool dfPatrolDraw(const Game *g,const Enemy *enemy,int kind,V ground,float time);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    V spark,root,eye[2],hip[2],knee[2],ankle[2],heel[2],toe[2],shoulder[2],elbow[2],fist[2],shoot[2];
    float contact[2],lift[2],wind,impact,stagger,weight,heading;
    unsigned faces;
    int coverage;
} DFPatrolTrace;
extern DFPatrolTrace dfMillTrace;
#endif
