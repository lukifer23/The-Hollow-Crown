#pragma once
#include "render.h"

// The original flight camera owns the facing and the approach fade.
void dfWindFeather(V center, V right, float time, float gain, float distance);

bool dfIslandRanges(int *start);
#ifdef DF_REPLAY_AUDIT
// The Mac pixel check draws the identical camera once without pruning.
extern bool dfAllIslands;
#endif
