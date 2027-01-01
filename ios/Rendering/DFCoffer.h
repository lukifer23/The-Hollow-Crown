#pragma once
#include "render.h"

void dfRiverChest(const Game *g,V base);

#if defined(DF_REPLAY_AUDIT)
extern struct DFCofferTrace { V lip; int faces; } dfCofferTrace;
#endif
