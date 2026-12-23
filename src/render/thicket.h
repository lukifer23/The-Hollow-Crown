#pragma once
#include "render.h"

// Shared by the woods past the red sign. Hedges, trees, lamps, and the small
// frame that their creatures are built in.
enum {
    LEAFDARK = 0x24443a,
    LEAFGREEN = 0x34604a,
    LEAFLIT = 0x5a8a4e,
    THORN = 0xe6d3a8,
    BARK = 0x4b3238,
    TURFDARK = 0x2f4a3e,
    PATHSOIL = 0x6b5848,
    ROSE = 0xe86a7c,
    LAMPGOLD = 0xffd06a,
    ICEWHITE = 0xe4f9ff,
    ICEBLUE = 0x9bdcf0
};
static inline void aglow(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
static inline Color blend(Color a, Color b, float u) {
    Color c = 0;
    for (int k = 0; k < 24; k += 8) {
        float x = a >> k & 255, y = b >> k & 255;
        c |= (Color)(x + (y - x) * u) << k;
    }
    return c;
}
// A tiny frame of reference, forward along the yaw. Height can squash.
typedef struct {
    V o;
    float s, c, k, h;
} Stand;
static inline V in(const Stand *q, float side, float up, float ahead) {
    side *= q->k;
    ahead *= q->k;
    return (V){q->o.x + side * q->c + ahead * q->s, q->o.y + up * q->k * q->h,
               q->o.z - side * q->s + ahead * q->c};
}
static inline void part(const Stand *q, V a, V b, float r, float s, int n, Color c) {
    limb(in(q, a.x, a.y, a.z), in(q, b.x, b.y, b.z), r * q->k, s * q->k, n, c);
}
static inline void eyes(const Stand *q, float w, float y, float z, float r, Color c) {
    int first = nv;
    for (int k = -1; k <= 1; k += 2)
        part(q, (V){w * k, y - r, z}, (V){w * k, y + r, z + .02f}, r, r * .8f, 5, c);
    aglow(first);
}
static inline float windUp(const Enemy *e) {
    return e->wind ? fmaxf(0, 1 - e->wind / (float)(e->windLength ? e->windLength : 48)) : 0;
}
void hedgerow(const CryptWall *w, int seed, int seen, float gap);
void woodTrunk(float x, float z, float r, float h, int i);
void woodBeyond(float x, float z, float r, float h, int i);
void woodLamp(float x, float z, float h);
// The same three nuisances, and their much larger relations.
void hedgeback(const Enemy *e, V pos, float t, bool rattle);
void gloamcap(const Enemy *e, V pos, float t, bool lamp);
void strawWarden(const Enemy *e, V pos, float t, bool tall);
