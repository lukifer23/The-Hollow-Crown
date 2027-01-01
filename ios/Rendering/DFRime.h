#pragma once
#include "rig.h"

// The courier keeps her original head, bell, gaze and saddle frame.
float dfRimeThrust(float ticks,float carried);
bool dfRimeCoat(const Game *g,const Joint *courier);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    int faces;
    float stroke, speed, climb, tuck;
    V socket[2], hand[2], tread[2], pad;
    float slack[2], collar[2];
    V hip[4],knee[4],ankle[4],foot[4],claw[4];
    V shoulder[2],elbow[2],wrist[2],tip[2],primary[2],fan[2],tail;
} DFRimeTrace;
extern DFRimeTrace dfRimeTrace;
#endif
