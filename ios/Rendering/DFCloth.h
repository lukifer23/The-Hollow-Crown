#pragma once
#include "humanoid.h"

// Distances in the bind pose, axes from this frame's posed cloak.
typedef struct {
    V across, up, forward;
    float wave, ripple, swing, load, curl, drag, gust, lift;
    int splits;
    float fullness, twist;
    const Rig *rig;
    // Optional embroidered overlay on the traveler's pieced quilt.
    const Model *panel;
    unsigned fabric, piping, stitch;
} DFDrape;

DFDrape dfDrape(const Rig *rig, const Pose *pose, int quality);
V dfClothPoint(const DFDrape *cloth, V world, float x, float y);
void dfDrawCloth(const Rig *rig, const Model *model, DFDrape *cloth);
void dfSewDiamond(const DFDrape *cloth,float x,float y,float half,Color top,Color bottom);
void dfArrowCase(const Joint *holder,const Pose *pose,bool forged);
bool dfPracticeBanner(float x,float z,int side,float seconds);
void dfClothClear(void);
int dfClothSubmit(void);
bool dfHatShell(const Joint *j,int id);
