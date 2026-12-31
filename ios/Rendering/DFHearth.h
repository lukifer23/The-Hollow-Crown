#pragma once
#include "render.h"

// Built in place with the original rooms. Static pieces share the room's
// resident vertex buffer. Only the moving fire uses the frame stream.
void dfEarthenware(float x,float y,float z,float radius,Color clay);
void dfCopperPot(void);
void dfStool(float x,float z);
void dfSurfaceFinish(int first,bool fabric);
void dfPress(float x);
void dfPull(float x,float y,float z);
void dfBolster(void);
void dfCoverlet(Color cloth,Color border);
void dfKindling(float seconds);
