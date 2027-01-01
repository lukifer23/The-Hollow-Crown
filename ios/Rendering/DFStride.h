#pragma once
#include "game.h"

// Presentation only. The game owns the stride clock, the traveled distance,
// footfall sounds and the instant a jump begins or ends.
typedef struct DFWalkPose {
    GroundStep shoe[2]; // local flat sole centers, clearance, heel and yaw
    float height, floor; // supported pelvis height and filtered terrain
    float flight,still,bank,effort,turn,trail;
    int area;
} DFWalkPose;

// Returns the pelvis heading. Game facing and attack aim stay authoritative.
float dfStrideAdvance(const Game *g);
bool dfStrideContact(const Game *g,int k,GroundStep *foot);
bool dfStrideSample(const Game *g,float yaw,DFWalkPose *out);
