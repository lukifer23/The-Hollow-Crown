#pragma once
#include "game.h"

// Side swing and lift in the traveler's moving frame.
typedef struct { Point cape, hem, tuft, ends; } DFTravelCloth;

// Presentation only. The game owns the stride clock, the traveled distance,
// footfall sounds and the instant a jump begins or ends.
typedef struct DFWalkPose {
    GroundStep shoe[2]; // local flat sole centers, clearance, heel and yaw
    float height, floor; // supported pelvis height and filtered terrain
    float flight,bank,effort,turn,trail;
    DFTravelCloth cloth;
    int area;
} DFWalkPose;

// Returns the pelvis heading. Game facing and attack aim stay authoritative.
float dfStrideAdvance(const Game *g);
bool dfStrideContact(const Game *g,int k,GroundStep *foot);
bool dfStrideSample(const Game *g,float yaw,DFWalkPose *out);

/* A stationary person turns over one support at a time. Pose values are
   absolute headings so a change of mind cannot flip the planted boot. */
typedef struct {
    float body, heading[2], lift[2];
    bool active;
} DFPivotPose;

typedef struct {
    DFPivotPose from, to;
    float start, arc;
    int age, ticks, lead;
} DFPivot;

void dfPivotAdvance(DFPivot *feet, float face, float spin, float goal);
DFPivotPose dfPivotSample(const DFPivot *feet, float back);
