#pragma once
#include "rig.h"

// Four independent pads, front pair first. Positions stay in world
// space through turns. Heights and reach are in the animal's own scale.
typedef struct {
    Point at;
    float yaw,lift,pitch;
} DFPad;

typedef struct {
    DFPad pad[4];
    Point center;
    float yaw,phase,drive,trot,bound,lean;
} DFStride;

typedef struct {
    DFStride prev,now;
    float age[4],span[4],height[4];
    unsigned queued[4];
    Point travel;
    float swing;
} DFPaws;

void dfPadStep(DFPaws *feet,Point center,float yaw,float scale,float sit,float lie,
               float leap,float seed,bool linked);
DFStride dfPadSample(const DFPaws *feet,float back);
