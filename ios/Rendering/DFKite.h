#pragma once
#include "render.h"

// The original flight camera owns the facing and the approach fade.
void dfWindFeather(V center, V right, float time, float gain, float distance);

// Scenery sits below the existing bell and the flight floor.
void dfCompass(SkyPoint site, float radius, int post);
void dfMovingLandings(const Game *g, float seconds);
void dfTwinMills(SkyPoint site);
void dfGildedNest(SkyPoint site);
void dfFrostOrchard(SkyPoint site);
void dfFirstHearth(SkyPoint site);
void dfSouthGate(SkyPoint site);
void dfGateCloth(SkyPoint site, float seconds);
void dfSunFire(V bed, float seconds, float heat);
void dfMillCloth(SkyPoint site, float seconds);

bool dfIslandRanges(int *start);
#ifdef DF_REPLAY_AUDIT
// The Mac pixel check draws the identical camera once without pruning.
extern bool dfAllIslands;
typedef struct {
    V pivot;
    float open;
    int first,end;
} DFPear;
extern DFPear dfPears[9];
#endif
