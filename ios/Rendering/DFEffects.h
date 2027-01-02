#pragma once

// Frame-local visual effects. The scene supplies actual emitter locations
// and animation phases. These functions never advance the simulation.
#ifdef __cplusplus
extern "C" {
#endif
void dfFXClear(void);
typedef struct {
    float x,y,z,yaw,gx,gz,heading,age,strength;
    unsigned material,seed;
} DFStepSource;
void dfFXFoot(DFStepSource step);
typedef float (*DFRainFloor)(int area, float x, float z);
void dfFXWeather(int area, int fishing, DFRainFloor floorHeight);
#ifdef DF_REPLAY_AUDIT
// Leave out only the steam in the next batch for a matched comparison.
void dfFXColdFrame(void);
#endif
void dfFXSteam(float x, float y, float z, float size, float time);
void dfFXSmoke(float x, float y, float z, float size, float time, unsigned color);
void dfFXFlame(float x, float y, float z, float size, unsigned color, float time);
void dfFXLight(float x, float y, float z, float radius, unsigned color, float energy);
void dfFXFlare(float x, float y, float z, float size, unsigned color, float opacity);
void dfFXImpact(float x, float y, float z, float power, unsigned color, float life);
void dfMetalDrawEffects(void);
#ifdef __cplusplus
}
#include "DFLighting.h"
struct DFEffectBatch {
    DFParticle sprites[DFEffectCapacity+DFWeatherCapacity];
    DFImpression impressions[DFPrintCapacity];
    unsigned count, precipitation, prints, scuffs, windowDust;
};
const DFEffectBatch &dfFXPrepare(DFLighting &lighting, const DFInterior *hall);
#endif
