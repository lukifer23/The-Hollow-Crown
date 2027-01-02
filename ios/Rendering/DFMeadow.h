#pragma once
#include "DFLighting.h"
#include <stdint.h>

enum { DFGrass, DFFern, DFDaisy, DFMeadowForms, DFFirSpray=DFMeadowForms, DFLeafSpray, DFPlantForms, DFPlantBatch = 1024 };
typedef struct {
    float x, y, z;
    uint8_t r, g, b, bend;
} DFPlantPoint;
typedef struct {
    unsigned points, indices;
    DFPlantPoint point[144];
    uint16_t index[240];
} DFPlantMesh;

#ifdef __cplusplus
extern "C" {
#endif
void dfMeadowMesh(unsigned form, DFPlantMesh *mesh);
// Shared by the crown and its instanced sprays. Returns zero when the
// standard opaque pipeline is sufficient.
int dfCanopyOpening(float values[4]);
unsigned dfMetalDrawMeadow(unsigned form, const DFGroundPlant *plants, unsigned count);
#ifdef __cplusplus
}
#else
#include "../../src/render/visibility.h"
enum { DFPlantSide = 8 };
typedef struct {
    int i, j, area, count;
    uint8_t form[DFPlantSide*DFPlantSide];
    DFGroundPlant plants[DFPlantSide*DFPlantSide];
} DFPlantPatch;
// Borrowed until the slot is reused. Cached coordinates are in 8 m cells.
const DFPlantPatch *dfMeadowPatch(int area, int i, int j);
// The broad crown has two rings of eleven, three groups of four
// and two groups of five. A mature cedar has five skirts of seven.
typedef struct {
    int16_t x, y, z;
    uint8_t r, g, b;
} DFTreeTip;
typedef struct {
    float ground;
    unsigned count;
    DFTreeTip tip[2*11+3*4+2*5];
} DFTreeTips;
void dfHorizonTree(Tree tree, bool trunk);
void dfHillBoughs(Tree tree, float ground);
void dfVillageFir(Tree tree, float ground, bool close);
void dfMiddleLeaves(Tree tree, float ground, bool village, Color leaf);
void dfTreeBegin(DFTreeTips *tips, Tree tree, float ground);
void dfVillageBegin(int id, Tree tree, float ground);
void dfTreeTip(V p, Color color);
void dfTreeEnd(void);
#if defined(DF_REPLAY_AUDIT)
unsigned dfCheckTreeTips(bool checking);
#endif
float dfTreeClearance(void);
void dfCanopyBegin(const Frustum *lens, int quality);
void dfCanopyVillage(int id, Tree tree);
void dfCanopyTree(Tree tree, const DFTreeTips *tips);
void dfCanopyFinish(void);
void dfMeadow(const Game *g, int area, const Frustum *lens, int quality, float snow);
#endif
