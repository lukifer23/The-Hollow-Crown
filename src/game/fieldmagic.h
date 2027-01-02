#pragma once
#include "game.h"

// Centers shared by the visible models and solid fixtures in old
// districts. The interaction sites stand on the approach, not inside.
#define GLASS_ARCH_X 6.04f
#define GLASS_ARCH_Z (-11.12f)
#define RAIN_TUB_X (-11.6f)
#define RAIN_TUB_Z (-9.4f)
#define PAPER_BOAT_X (-9.54f)
#define PAPER_BOAT_Z (-7.52f)
#define PAN_RACK_X 7.34f
#define PAN_RACK_Z (-11.42f)
#define OLD_VALVE_X 6.86f
#define OLD_VALVE_Z (-.74f)

// Jump and Glow share an input. A wave can come from a different
// opponent than the one whose health bar is on screen.
static inline bool blocksGlow(const Game *g, int n) {
    const Enemy *e = g->enemy + n;
    return hostile(g, n) && e->pulse && (e->wind || e->wave) &&
           dist(e->x - g->p.x, e->z - g->p.z) < 9;
}

// A lit valve stays cold for one visit. Only removing the glass is
// permanent. Use the same reach for the input and for the actual cast.
enum { VENT_LIT = -1 };
static inline bool canCool(const Game *g) {
    unsigned k = g->p.school;
    return (k & TUB_LESSON) && !(k & VALVE_GLASS) &&
           nearRune(g, STEAM_VALVE, k & LONG_FROST ? 2.8f : 4.5f);
}
static inline bool canReflect(const Game *g) {
    unsigned both = PAN_LESSON | TUB_LESSON;
    return (g->p.school & (both | VALVE_GLASS)) == both &&
           g->magic.vent != VENT_LIT && nearRune(g, STEAM_VALVE, 4);
}
static inline bool beaconNear(const Casts *c, int site) {
    return c->beacon && dist(c->bx - sites[site].x, c->bz - sites[site].z) < 4;
}
