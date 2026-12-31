#pragma once
#include "DFLighting.h"
#include <stdint.h>

enum { DFGrass, DFFern, DFDaisy, DFMeadowForms, DFPlantBatch = 1024 };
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
void dfMeadow(const Game *g, int area, const Frustum *lens, int quality, float snow);
#endif
