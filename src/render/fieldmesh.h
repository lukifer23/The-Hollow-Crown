#pragma once
#include "visibility.h"
#if defined(__APPLE__)
#include "DFMeadow.h"
#endif

enum { MAX_PAGE = 8000 * 3 };
typedef struct {
    int start, end;
    Tree tree;
} Crown;
typedef struct {
    Bounds bounds;
    int start, end;
} Plot;
typedef struct {
    // Ground, middle trees, shared buildings and verge, close trees.
    // Either foliage tier draws in one contiguous batch.
    int land, detail, nearTrees;
    int crowns;
    Crown spans[64];
#if defined(__APPLE__)
    DFTreeTips branches[64];
#endif
    Bounds bounds[2];
    int soilCount, plots;
    Plot plot[32];
} FieldMesh;

// The same CPU builder supplies validation and runtime. Geometry goes to
// the renderer's staging array. Near pages begin a fresh range at zero.
// Distant silhouettes append to a single static row.
bool fieldMesh(FieldMesh *page, int i, int j);
void silhouette(int i, int j);
void trunks(int i, int j);
#if defined(DF_IOS_PORT)
// Provide nv indices. A positive return is the vertex count at verts+nv,
// followed by the indices. Zero keeps the original row.
int dfPackTreeRow(uint16_t *indices);
#endif
void verge(FieldMesh *p, int i, int j);
void endPlot(FieldMesh *p, int start);
