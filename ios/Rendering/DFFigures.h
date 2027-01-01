#pragma once

#include "DFFigureData.h"
#include "humanoid.h"

// Cloth panels deform on the CPU, even when worn by a batched rig.
enum { DFUnbatched=255 };
void dfFigureClear(int quality);
void dfFigureBegin(const Rig *rig,V origin,unsigned kind);
// Returns true when the rig is close enough for the detailed Metal pass.
bool dfFigureBeginScaled(const Rig *rig,V origin,unsigned kind,float scale);
void dfFigureShape(unsigned shape);
void dfFigureHair(const Rig *rig,const Pose *pose);
void dfFigureEnd(void);
bool dfFigureModel(const Rig *rig,const Model *model);
int dfFigureCheckpoint(void);
void dfFigureCoverage(int first,int level);
void dfFigureClearance(int first,float depth);
int dfFigureSubmit(void);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    int corners, pinned, tips, painted;
    V excursion;
    float peak;
} DFHairTrace;
DFHairTrace dfReadHair(void);
#endif
