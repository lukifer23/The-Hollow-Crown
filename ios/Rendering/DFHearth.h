#pragma once
#include "render.h"
#include "masonry.h"

// A turned section belongs to the lower ring. Follow the profile back
// down inside the lip, so even a view from above sees the hollow neck.
typedef struct {
    float y, radius;
    Color dye;
    unsigned char finish;
} DFLatheRing;
void dfTurn(float x,float y,float z,float size,int sides,const DFLatheRing *rings,int count);

// Built in place with the original rooms. Static pieces share the room's
// resident vertex buffer. Only the moving fire uses the frame stream.
void dfEarthenware(float x,float y,float z,float radius,Color clay);
enum DFPlanting { DFIndoorLeaves, DFPrimroses, DFViolets, DFIndoorFern };
void dfHousePlant(float x,float z,float size,enum DFPlanting form,Color glaze);
void dfCopperPot(void);
void dfStool(float x,float z);
void dfSurfaceFinish(int first,bool fabric);
void dfPress(float x);
void dfPull(float x,float y,float z);
void dfBolster(void);
void dfCoverlet(Color cloth,Color border);
void dfKindling(float seconds);
void dfPendant(float x,Color fabric);

void dfDrapes(const Face *wall,float u,Color cloth);
void dfSeatPads(float x,float z,float turn,Color fabric);
void dfJoineryShell(float halfWidth);
bool dfHasRafters(int area);
void dfRafterEye(const Game *g,V *camera);
