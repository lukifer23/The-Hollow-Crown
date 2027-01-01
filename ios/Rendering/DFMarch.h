#pragma once
#include "rig.h"

// Independent boot contacts in world space, measured from the ankle
// projection. The sampled lift is in rig units, parallel to the floor.
typedef struct {
    Point spot;
    float yaw,lift,pitch;
} DFSole;
typedef struct {
    DFSole foot[2];
    float weight,pace,heading;
} DFStance;
typedef struct {
    DFStance now,last;
    DFSole start,landing;
    Point center,velocity;
    float progress;
    int side,period;
} DFMarch;

void dfMarchStep(DFMarch *walk,Point at,float bearing,float scale,bool continuous,bool falling);
void dfMarchStride(DFMarch *walk,Point at,float bearing,float scale,bool continuous,bool falling,float support);
DFStance dfMarchSample(const DFMarch *walk,float back);
V dfBend(V root,V end,V pole,float upper,float lower);
