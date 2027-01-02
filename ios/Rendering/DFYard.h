#pragma once
#include "render.h"

// Only the moving board and its actors use this pose. Commands, warnings
// and the line-up checks always read the original workshop.
typedef struct {
    bool braking;
    V feet;
    float height[TREAD_POSTS], turn[TREAD_POSTS], rise, time, stride, yaw;
    float pace, direction, lean, draw, wheel, dodge, flash, guard, recoil;
} DFYardPose;

typedef struct { V tail, tip; } DFYardArrow;
extern DFYardPose dfYard;
void dfYardPrepare(const Game *g, Cmd c);
void dfYardAdvance(const Game *g,unsigned held);
void dfYardSample(const Game *g,float back);
void dfYardNock(const Game *g,DFYardArrow *arrow);
bool dfYardFlight(const Game *g,DFYardArrow *arrow);
#ifdef DF_REPLAY_AUDIT
extern struct DFYardTrace {
    bool flying;
    V tail,tip,end;
    float flight;
} dfYardTrace;
#endif
