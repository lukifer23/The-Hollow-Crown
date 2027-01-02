#pragma once

#include "DFFigureData.h"
#include "humanoid.h"

// Cloth panels deform on the CPU, even when worn by a batched rig.
enum { DFUnbatched=255 };
void dfFigureClear(int quality);
void dfFigureBegin(const Rig *rig,V origin,unsigned kind);
// Returns true when the rig is close enough for the detailed Metal pass.
bool dfFigureFits(V origin,float scale,int blocks);
// Projected height in the current off-axis view, or zero for a
// bounding sphere entirely outside the color pass.
float dfFigurePixels(V center,float radius,float height);
// Height at the same range on the optical axis. Stable through a turn,
// including when only the actor's shadow remains in the color pass.
float dfFigureAtRange(V center,float meters);
void dfFigureContours(float pixels);
bool dfFigureBeginScaled(const Rig *rig,V origin,unsigned kind,float scale);
// Batch a reduced mesh across all quality levels without subdividing it.
bool dfFigureBeginLinear(const Rig *rig,unsigned kind,int blocks);
void dfFigureShape(unsigned shape);
void dfFigureHair(Rig *rig,const Pose *pose,int style);
void dfFigureEnd(void);
bool dfFigureModel(const Rig *rig,const Model *model);
int dfFigureCheckpoint(void);
void dfFigureCoverage(int first,int level);
// An actor leaving the scene also loses its shadow. Lens cutaways
// only affect the color pass.
void dfFigureDissolve(int first,int level);
void dfFigureClearance(int first,float depth);
int dfFigureSubmit(void);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    int corners, pinned, tips, painted;
    V excursion, ends[3], local[3];
    float peak;
} DFHairTrace;
DFHairTrace dfReadHair(void);
int dfLinearRigFaces(unsigned index,unsigned *shape);
#endif
