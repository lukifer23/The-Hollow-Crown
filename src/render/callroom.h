#pragma once
#include "dungeon.h"
#include "interface.h"
#include "joinery.h"
#include "thicket.h"

// What the rooms in callers.h, visits.h and parlor.h have between them. It's
// mostly tables.
static const float W = 6, D = 5;
extern const Color gay[6];
void table(float x, float z, float w, float d, float h, Color top);
void bowl(float x, float y, float z, float r, Color c, Color soup);
void coil(V c, float r, int turns, Color col);
void chair(V m, Color c);
void till(float x, float y, float z, int coins);
void teapot(V m, float s, Color c, bool lid);
// Outside, on a wall that can be anywhere and face anywhere
typedef struct {
    V at;
    float s, c;
} Wall;
V off(const Wall *w, float u, float y, float d);
void panel4(const Wall *w, float u, float y, float d, float wide, float high, Color c);
void crab(V at, float s, Color c, float t);
void parlorRoom(int call);
void parlorScene(const Game *g, int call);
void parlorFront(int call);
void lakeRoom(int call);
void lakeScene(const Game *g, int call);
void visitRoom(int call);
void visitScene(const Game *g, int call);
void visitFront(int call);
