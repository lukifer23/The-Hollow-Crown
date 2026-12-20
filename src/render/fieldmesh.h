#pragma once
#include "visibility.h"

enum { MAX_PAGE = 8000 * 3 };
typedef struct {
    int start, end;
    Tree tree;
} Crown;
typedef struct {
    int land;
    int crowns;
    Crown spans[64];
    Bounds bounds[2];
} FieldMesh;

// The same CPU builder supplies validation and runtime. Geometry goes to
// the renderer's staging array. Near pages begin a fresh range at zero.
// Distant layers append to a static row in ground and silhouette passes.
bool fieldMesh(FieldMesh *page, int i, int j);
void distantGround(int x, int z);
void silhouette(int i, int j);
