#pragma once
#include "render.h"

// A flat piece of wall, seen from the front. U runs along it, Y up it and D out
// of it toward the street. Everything below is fixed to one of these, so the
// same window fits a baker's shop, a palace or a cave with ambitions.
typedef struct {
    float x, z; // Where U is zero
    int nx, nz; // Which way it faces
} Face;
typedef struct {
    Color stone, trim, glass, frame;
    bool lit;
} Glazing;

V upon(const Face *f, float u, float y, float d);
// A whole block, a block against the wall (eight triangles) and just its front (two).
void slab(const Face *f, float u, float y, float d, float wide, float high, float deep, Color c);
void plate(const Face *f, float u, float y, float d, float wide, float high, Color c);
void facing(const Face *f, float u, float y, float d, float wide, float high, Color c);
// A flat shape with a round or a pointed top.
void lancet(const Face *f, float u, float y, float d, float half, float high, bool pointed, Color c);
void archBand(const Face *f, float u, float y, float d, float r, float thick, bool pointed, Color c);
void window(const Face *f, float u, float y, float half, float high, bool pointed, const Glazing *g);
void shutterPair(const Face *f, float u, float y, float half, float high, Color c);
void doorway(const Face *f, float u, float half, float high, Color stone, Color wood, Color metal);
void quoins(const Face *f, float u, int side, float y, float high, Color c);
void flowerBox(const Face *f, float u, float y, float half, int seed);
void climber(const Face *f, float u, float high, int lean, int seed);
void wallLantern(const Face *f, float u, float y, Color light);
void hangingSign(const Face *f, float u, float y, int trade);
void banner(const Face *f, float u, float top, float half, float drop, Color cloth, Color edge);
void sunCrest(const Face *f, float u, float y, float d, float r, Color c);
void balcony(const Face *f, float u, float y, float half, Color stone, Color rail);
void balustrade(const Face *f, float u, float y, float d, float half, Color c);
// A pitched roof whose courses you can count. Ridge runs along the way the wall faces.
void gable(const Face *f, float u, float y, float half, float rise, float depth, Color wall, Color roof, Color board);
// The inside of a building. One wall of a room, seen from the middle of it.
typedef struct {
    Color wall, panel, stone, metal;
} Lining;
enum { EAST_WALL, WEST_WALL, NORTH_WALL, SOUTH_WALL };
Face inside(int side, float w, float d);
// Skip is one bit for each bay that has something else in it.
void linedWall(const Face *f, float half, float high, int bays, unsigned skip, const Lining *l);
void barrelVault(float w, float d, float spring, float rise, int bays, Color roof, Color rib, bool stars);
void painting(const Face *f, float u, float y, float half, float high, int subject, Color frame);
void chandelier(float x, float y, float z, float r, float top, Color metal, Color light);
enum { SIGN_BOOT, SIGN_FISH, SIGN_BOOK, SIGN_KEY, SIGN_MUG, SIGN_TRADES };
// Dressed blocks across a wall, no two the same length. Damp goes up to a height.
// A candle color puts a small light in a slot here and there. Zero for none.
typedef struct {
    Color stone, low, high;
    float damp;
    Color candle;
} Bond;
void ashlar(const Face *f, float from, float to, float high, int rows, int seed, const Bond *b);
