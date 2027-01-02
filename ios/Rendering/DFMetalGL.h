#pragma once
#include "DFInterior.h"
#include "DFSky.h"
// Host-facing entry points for the Metal implementation of the engine's fixed
// GLES2 subset (DFMetalGL.mm). The renderer itself uses the gl* functions in
// src/render/glapple.h; these functions manage the device, default surface and
// presentation.
#ifdef __cplusplus
extern "C" {
#endif
enum DFMetalSurface {
    K_WORLD, K_WORLD_SNOW, K_LEAVES, K_SOIL, K_MEADOW, K_SOIL_SNOW, K_MEADOW_SNOW, K_FACES, K_QUAD
};
unsigned dfMetalProgram(enum DFMetalSurface surface);
unsigned dfMetalPortraitSheet(void);
unsigned dfMetalStudioSheet(void);
void dfMetalSubmitPaint(void);
unsigned dfMetalChartSheet(int index);
unsigned dfMetalWorldSheet(void);
unsigned dfMetalNightSheet(void);
enum { DFPortraitStudio=1, DFKeepsakeStudio=2 };
unsigned dfMetalRoomShade(const unsigned char *field,int width,int height,int blockers);
typedef struct {
    float x, y, z, yaw, pitch, lens, shift, wide, verticalShift;
    float clipScale, clipOffset;
    float seconds, day, minute, cloud, rain, wind;
    int quality, exterior;
    float mist, fog, snow, lying;
    int studio, shelter, kite, valley;
    const DFInterior *interior;
    DFRoomShade roomShade;
} DFEnvironment;
void dfMetalBeginWorld(const DFEnvironment *environment);
void dfMetalFinishWorld(void);
// Constrain only the opaque terrain ranges issued after the mark.
unsigned dfMetalCasterMark(void);
unsigned dfMetalShadowMask(float x0,float y0,float z0,float x1,float y1,float z1);
void dfMetalBoundCasters(unsigned first,unsigned maps);
int dfMetalPrepareSky(int quality, int kite);
// Pass the field's fully opaque haze colour, or zero for another region.
int dfMetalDrawSky(unsigned haze);
int dfMetalPaintSky(enum DFIslandSky kind, float level, float amount);
void dfMetalPrintCoverage(unsigned level);
void dfMetalDrawCrossing(const void *corners,unsigned count);
// Standard 16-byte positions and paint, followed on the GPU by signed
// pattern coordinates in units of 1/8192 m. Reuse the shadow geometry.
void dfMetalDrawCloth(const void *corners,const void *pattern,unsigned count);
// Allocates the Metal device, command queue, shader library and the 640x480
// default surface. Returns 1 on success; on failure dfGLLastError() explains.
int dfGLInit(void);
void dfGLShutdown(void);
int dfGLBeginFrame(int width, int height, void *metalLayer);
void dfGLUseDrawable(void *drawable);
typedef struct {
    unsigned draws, triangles, uploadBytes, residentDraws, passes;
    unsigned shadowDraws, shadowTriangles, shadowSize, allocatedKiB, floorBytes, blockerBytes;
    unsigned boughs, boughTriangles;
    unsigned localLights, particles, windowDust, shadowLevels, plants, plantDraws, precipitation;
    unsigned skyDraws, skyTextures, islandSky, impressions, scuffs, crossingTriangles, crossingFaces;
    unsigned figureRigs, figureTriangles, figureStoreKiB, figureUploadBytes;
    unsigned figureLinear, figureRounded, figureCarvedLinear, figurePeltLinear;
    double gpuMs, displaySeconds, displayDelayMs;
    double streamWaitMs, drawableWaitMs;
    int presented, gpuFrame, displayFrame;
} DFMetalMetrics;
DFMetalMetrics dfMetalMetrics(void);
void dfGLDrain(void);
// Trim only recreatable frame resources. World geometry and textures
// stay resident and keep their stable identifiers.
void dfMetalTrim(unsigned scene,unsigned depth);
int dfMetalMemoryPressure(void);
// Failure may invalidate a persistent resource, including a room or terrain upload.
int dfMetalInterrupted(void);
int dfMetalTileDepth(void);
#ifdef DF_REPLAY_AUDIT
// Only the offscreen host owns a readable surface at drawable resolution.
int dfMetalReadBGRA(void *out, int width, int height);
// Opaque paint by material before postprocessing, bloom and UI.
typedef struct { unsigned count; double red, green, blue; } DFPaint;
int dfMetalReadPaint(DFPaint colors[256]);
// Next offline draw only. Compare zero radiance to an empty light list.
void dfMetalDarkLamps(int keepPositions);
#endif
const char *dfGLLastError(void);
const char *dfGLRendererName(void);
// The actual MTLDevice owned by the backend. The CAMetalLayer must use this
// same object before any drawable is acquired; call after dfGLInit succeeds.
void *dfGLDevice(void);
// Present the drawable acquired during the compositing pass.
void dfMetalResetProfile(int enabled);
int dfGLPresent(int profileFrame);
#ifdef __cplusplus
}
#endif
