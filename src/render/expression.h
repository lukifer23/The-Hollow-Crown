#pragma once
#include "rig.h"

typedef struct {
    V point;
    uint8_t r, g, b, light;
    uint16_t u, v;
} PrintVertex;
// One strip for each half of the face, six spans across by eight high.
enum { PORTRAIT_POINTS = 2 * 6 * 8 * 6 };
extern PrintVertex prints[(RESIDENTS + 1) * PORTRAIT_POINTS];
extern int printCount;
void expression(const Game *g, const Joint *head, Color skin, int who, int style);
