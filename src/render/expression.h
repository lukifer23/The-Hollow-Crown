#pragma once
#include "rig.h"

typedef struct {
    V point;
    uint8_t r, g, b, light;
    uint16_t u, v;
} PrintVertex;
// Each half of the face uses six spans across in a portrait or four in the field.
enum { PORTRAIT_POINTS = 2 * 6 * 8 * 6, FIELD_FACE_POINTS = 2 * 4 * 8 * 6 };
extern PrintVertex prints[(RESIDENTS + 1) * PORTRAIT_POINTS];
extern int printCount;
// The same surface, with a woodcut on it. Corners go left, right, then the top.
void hangWoodcut(V a, V b, V c, V d, int frame, int plate);
void expression(const Game *g, const Joint *head, Color skin, int who, int style);
