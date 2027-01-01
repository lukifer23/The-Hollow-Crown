#pragma once
#include "rig.h"

// One shoulder frame for the dragon, passenger and the crossing's ground contact.
bool dfSailback(const Game *g,SkyPose pose,float seconds,float range,Joint *shoulders);

void dfPerchQuills(V center,float seconds,bool high);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    int faces,wingFaces;
    float blink,jaw,fold,contact[4],clear[4];
    V feet[4],knees[4],elbow[2],wrist[2],muzzle,tail;
} DFSailTrace;
extern DFSailTrace dfSailTrace;
#endif
