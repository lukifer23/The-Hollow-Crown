#pragma once
#include "render.h"
// Anything that hangs on a wall, or grows up one. See village.c.
// u goes along the wall from its middle, d comes out of it toward you.
typedef struct {
    float x, y, z, nx, nz, width;
} Wall;
V pt(Wall w, float u, float y, float d);
void panelAt(Wall w, float x, float y, float a, float h, float d, Color c);
void disc(Wall w, float x, float y, float r, float d, Color c);
void glass(Wall w, float x, float y, float r, Color paint, bool shutters);
void farPane(Wall w, float x, float y, float r, Color paint, bool shutters); // The same from a few steps off, for round the back
void plinth(Wall w, int seed);
void windowBox(Wall w, float u, float y, float half, Color box, const Color bloom[2], int seed);
void vine(Wall w, float u, float top, float lean, Color bloom, int seed);
void barrel(Wall w, float u, Color c);
