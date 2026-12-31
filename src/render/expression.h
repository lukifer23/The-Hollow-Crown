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
#if defined(__APPLE__)
// Use identical contour samples on the face and both caps. Measure from
// the real camera, including conversations and over-the-shoulder views.
static inline bool applePortraitMesh(const Joint *head) {
    V p = transform(head,(V){0,1.61f,0});
    float dx = p.x-eye.x, dy = p.y-eye.y, dz = p.z-eye.z;
    float reach = appleDisplay.quality >= 3 ? 10.5f : appleDisplay.quality >= 2 ? 8.75f :
                  appleDisplay.quality == 1 ? 3.7f : 0;
    return dx*dx + dy*dy + dz*dz < reach*reach;
}
#endif
void expression(const Game *g, const Joint *head, Color skin, int who, int style);
