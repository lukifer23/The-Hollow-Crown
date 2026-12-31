#pragma once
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
void dfMetalDiscardDepth(void);
// Allocates the Metal device, command queue, shader library and the 640x480
// default surface. Returns 1 on success; on failure dfGLLastError() explains.
int dfGLInit(void);
void dfGLShutdown(void);
int dfGLBeginFrame(int width, int height);
typedef struct {
    unsigned draws, triangles, uploadBytes, residentDraws, passes;
    double gpuMs;
    int presented;
} DFMetalMetrics;
DFMetalMetrics dfMetalMetrics(void);
void dfGLDrain(void);
const char *dfGLLastError(void);
const char *dfGLRendererName(void);
// The actual MTLDevice owned by the backend. The CAMetalLayer must use this
// same object before any drawable is acquired; call after dfGLInit succeeds.
void *dfGLDevice(void);
// Matches the presentation surface to the logical render surface. Width and
// height are drawable pixels. Not needed for offscreen host tests.
int dfGLPresent(void *metalLayer, int drawableWidth, int drawableHeight);
#ifdef __cplusplus
}
#endif
