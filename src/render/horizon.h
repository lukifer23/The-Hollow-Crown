#pragma once
#include "visibility.h"

// A page has four 8 m squares along each side. Even with all edges
// refined, at most 64 fan triangles and 48 edge splits are needed.
enum {
    SHEETS = SURVEY_COUNT,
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
    WEST = 8,
    FAR_SHIFT = 4, // How far off, above the four sides: 1 past 150 m, 2 past 250
    FAR_EDGES = 6, // Then the sides where the page over the edge is just as far off
    NEVER_FLAT = 3
};
// The surveys share a height field, but not a vertex buffer. Keep
// the largest possible index stream and reuse it for each sheet.
typedef struct {
    int left, bottom, side;
    int tiles, knots, centers, edgePoints, vertices;
} Sheet;
extern const Sheet landscape[SHEETS];

typedef struct {
    Bounds bounds;
    uint16_t indices[MAX_INDICES];
    // One bit per 8 m interval along the four outside edges.
    uint16_t fine, bumpy; // Bumpy: even from 250 m
    uint16_t count;
    // Which way to fold a square in two, and how far off it has to be (0 to 2)
    // before that's out by less than a pixel. NEVER_FLAT keeps its middle.
    uint8_t diagonal[TILE_SIDE * TILE_SIDE], flatFrom[TILE_SIDE * TILE_SIDE];
    uint16_t adjacent;
} GroundPlan;

void horizonVertices(const Sheet *sheet, Vertex *data);
void planGround(const Sheet *sheet, GroundPlan *p, const Vertex *data, int col, int row);
void joinGround(const Sheet *sheet, GroundPlan *p, int col, int row, unsigned adjacent);

#if defined(DF_IOS_PORT)
enum {
    WATCH_STEPS = FIELD_CELL / 2,
    WATCH_EDGE = SOUTH_SIDE * WATCH_STEPS + 1,
    WATCH_POINTS = WATCH_EDGE * WATCH_EDGE,
    WATCH_INDICES = 6 * WATCH_STEPS * WATCH_STEPS
};
void dfWatchVertices(Vertex *data);
int dfWatchPage(int col, int row, const Vertex *v, uint16_t *out, Bounds *bounds);
#endif
