#pragma once
#include "rig.h"

// The lost patrol signals share the encounter clock, never the traveler's.
void dfPatrolAdvance(const Game *g);
Impact dfPatrolBurst(const Game *g,int index);
bool dfPatrolDraw(const Game *g,const Enemy *enemy,int kind,V ground,float time);

int dfPatrolSubmit(const Rig *r,const Model *const *parts,int n,V ground,float size,
                   float contours,int coverage,int kind);
void dfGlassAdvance(const Game *g);
bool dfGlassDraw(const Game *g,const Enemy *enemy,V ground,float time);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    V core,head,tail,fore[2],wrist[2],wing[2],cape[2],heel[2],lower[2],feeler[2],leg[2],silk[2];
    float charge,kick,drift,heading,slope,opening,clearance[2],length[2];
    int faces,coverage;
} DFFlareTrace;
extern DFFlareTrace dfFlareTrace[3];
typedef struct {
    V spark,root,eye[2],hip[2],knee[2],ankle[2],heel[2],toe[2],shoulder[2],elbow[2],fist[2],shoot[2];
    float contact[2],lift[2],wind,impact,stagger,weight,heading;
    unsigned faces;
    int coverage;
} DFPatrolTrace;
extern DFPatrolTrace dfMillTrace;
#endif
