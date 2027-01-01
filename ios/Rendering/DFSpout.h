#pragma once
#include "render.h"

void dfSpoutAdvance(const Game *g);
V dfSpoutShoe(const Game *g);
float dfPailAngle(float wet);
float dfSpoutBucketAngle(const Game *g);
void dfSpoutDraw(const Game *g,const Enemy *e,V floor,float yaw,float rest,float t);
void dfSpoutBucket(V nozzle,float time,float wet);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    V shoe,sleeve,cap,pivot,grip,nozzle,lip,spray[3];
    Point shadow;
    float yaw,stroke,tilt,dry,sleep,flow,tip,water,spill,bottom;
    int faces,bucket;
} DFSpoutTrace;
extern DFSpoutTrace dfSpoutTrace;
#endif
