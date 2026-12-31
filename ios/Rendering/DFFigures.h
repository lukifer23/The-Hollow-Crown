#pragma once

#include "DFFigureData.h"
#include "rig.h"

// Cloth panels deform on the CPU, even when worn by a batched rig.
enum { DFUnbatched=255 };
void dfFigureClear(int quality);
void dfFigureBegin(const Rig *rig,V origin,unsigned kind);
void dfFigureBeginScaled(const Rig *rig,V origin,unsigned kind,float scale);
void dfFigureShape(unsigned shape);
void dfFigureEnd(void);
bool dfFigureModel(const Rig *rig,const Model *model);
int dfFigureCheckpoint(void);
void dfFigureCoverage(int first,int level);
void dfFigureClearance(int first,float depth);
int dfFigureSubmit(void);
