#pragma once
#include "render.h"

// All three settings and the open bread bin are part of the room.
// Only the steam and the guest in the bread bin move.
void dfStewTable(void);
void dfBreadBin(void);
void dfSpiceJar(V m,int index);
extern const V dfCrumbPlace,dfBreadArc,dfLadleBase,dfLadleTip;
