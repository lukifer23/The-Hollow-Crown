#pragma once
#include "visibility.h"

// A page has four 8 m squares along each side. Even with all edges
// refined, at most 64 fan triangles and 48 edge splits are needed.
enum {
    HORIZON_SIDE = COUNTRY_SIDE * 2,
    TILE_SIDE = FIELD_CELL / 8,
    TILES = TILE_SIDE * HORIZON_SIDE,
    KNOTS = (TILES + 1) * (TILES + 1),
    CENTERS = TILES * TILES,
    EDGE_POINTS = 3 * TILES * (HORIZON_SIDE + 1),
    SHEET_VERTICES = KNOTS + CENTERS + 2 * EDGE_POINTS,
    MAX_INDICES = 3 * (4 * TILE_SIDE * TILE_SIDE + 12 * TILE_SIDE),
    SOUTH = 1,
    EAST = 2,
    NORTH = 4,
    WEST = 8
};
typedef struct {
    Bounds bounds;
    uint16_t indices[MAX_INDICES];
    // One bit per 8 m interval along the four outside edges.
    uint16_t fine;
    uint16_t count;
    uint8_t diagonal[TILE_SIDE * TILE_SIDE], adjacent;
} GroundPlan;

void horizonVertices(Vertex *data);
void planGround(GroundPlan *p, const Vertex *data, int col, int row);
void joinGround(GroundPlan *p, int col, int row, unsigned adjacent);
