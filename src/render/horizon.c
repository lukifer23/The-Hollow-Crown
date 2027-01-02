#include "horizon.h"
#if defined(DF_IOS_PORT)
#include "DFTerrain.h"
#endif
#include <assert.h>

_Static_assert(TILE_SIDE == 4 && FIELD_CELL == 32, "Four page intervals per edge");
_Static_assert(SHEET_VERTICES < 65536 && SHEET_VERTICES <= COUNT(verts),
               "GLES2 16-bit index range");

#define SHEET(w, i, j, t, k, c, e) {i, j, w, t, k, c, e, (k) + (c) + 2 * (e)}
#define GRID(w, i, j, t) SHEET(w, i, j, t, ((t) + 1) * ((t) + 1), (t) * (t), 3 * (t) * ((w) + 1))
const Sheet landscape[SHEETS] = {
    GRID(HORIZON_SIDE, -COUNTRY_SIDE, -COUNTRY_SIDE, TILES),
    GRID(SOUTH_SIDE, -SOUTH_SIDE / 2, -COUNTRY_SIDE - SOUTH_SIDE, SOUTH_SIDE *TILE_SIDE),
    GRID(SOUTH_SIDE, -SOUTH_SIDE / 2, FIRST_ROW, SOUTH_SIDE *TILE_SIDE),
    GRID(SOUTH_SIDE, COUNTRY_SIDE, PASS_ROW, SOUTH_SIDE *TILE_SIDE)};
_Static_assert(SHEETS == 4, "one horizon grid per survey");
#undef GRID
#undef SHEET
_Static_assert((int)SOUTH_SIDE <= (int)HORIZON_SIDE, "scratch index and vertex capacity");

static Vertex sample(const Sheet *sheet, int i, int j) {
    int x = i + sheet->left * FIELD_CELL, z = j + sheet->bottom * FIELD_CELL + HEART_Z;
    float y = ground(x, z);
    float slope = (ground(x + 2, z + 2) - ground(x - 2, z - 2)) * .25f;
    int col = (int)(255 * clamp(.947f - .038f * slope, .68f, 1));
#if defined(DF_IOS_PORT)
    if (sheet == &landscape[PASS_SHEET]) {
        DFCliff n = dfCliff(x, z);
        return (Vertex){x, y, z, col, n.x, n.z, 255};
    }
#endif
    return (Vertex){x, y, z, col, col, col, 255};
}

#if defined(DF_IOS_PORT)
// The Watch has three-metre height changes inside a single distant
// triangle. Retain its two-metre lattice all the way to the skyline.
// The sheet fits in 16-bit indices. Pages share all of their borders.
void dfWatchVertices(Vertex *data) {
    const Sheet *watch = &landscape[PASS_SHEET];
    for (int z = 0; z < WATCH_EDGE; ++z)
        for (int x = 0; x < WATCH_EDGE; ++x)
            data[z * WATCH_EDGE + x] = sample(watch, x * 2, z * 2);
}

int dfWatchPage(int col, int row, const Vertex *v, uint16_t *out, Bounds *bounds) {
    int start = (row * WATCH_EDGE + col) * WATCH_STEPS;
    Vertex corner = v[start];
    Bounds b = {{corner.x, corner.y, corner.z},
                {corner.x + (float)FIELD_CELL, corner.y, corner.z + (float)FIELD_CELL}};
    int n = 0;
    for (int z = 0; z <= WATCH_STEPS; ++z) {
        for (int x = 0; x <= WATCH_STEPS; ++x) {
            int a = start + z * WATCH_EDGE + x;
            b.lo.y = fminf(b.lo.y, v[a].y);
            b.hi.y = fmaxf(b.hi.y, v[a].y);
            if (x == WATCH_STEPS || z == WATCH_STEPS) continue;
            int d = a + WATCH_EDGE;
            out[n++] = a;
            out[n++] = a + 1;
            out[n++] = d + 1;
            out[n++] = a;
            out[n++] = d + 1;
            out[n++] = d;
        }
    }
    *bounds = b;
    assert(n == WATCH_INDICES);
    return n;
}
#endif

void horizonVertices(const Sheet *sheet, Vertex *data) {
    Vertex *v = data;
    for (int z = 0; z <= sheet->tiles; z++)
        for (int x = 0; x <= sheet->tiles; x++)
            *v++ = sample(sheet, x * 8, z * 8);
    for (int z = 0; z < sheet->tiles; z++)
        for (int x = 0; x < sheet->tiles; x++)
            *v++ = sample(sheet, x * 8 + 4, z * 8 + 4);
    // Three additional intermediate vertices per interval on page
    // boundaries. Both adjoining pages address exactly the same heights.
    for (int vertical = 0; vertical < 2; vertical++)
        for (int k = 0; k <= sheet->side; k++)
            for (int j = 0; j < sheet->tiles; j++)
                for (int i = 2; i < 8; i += 2) {
                    int u = 8 * j + i, w = FIELD_CELL * k;
                    *v++ = vertical ? sample(sheet, w, u) : sample(sheet, u, w);
                }
    assert(v == data + sheet->vertices);
}

static int mids(const Sheet *sheet, int x, int z, int side) {
    if (side == 0 || side == 2)
        return sheet->knots + sheet->centers +
               3 * ((z + (side == 2)) / TILE_SIDE * sheet->tiles + x);
    return sheet->knots + sheet->centers + sheet->edgePoints +
           3 * ((x + (side == 1)) / TILE_SIDE * sheet->tiles + z);
}

static int boundary(int i, int j) {
    return (i == 0 ? WEST : 0) | (i == 3 ? EAST : 0) | (j == 0 ? SOUTH : 0) | (j == 3 ? NORTH : 0);
}

static int segment(int i, int j, int k) {
    return 1 << (k * 4 + (k % 2 ? j : i));
}

static void include(Bounds *b, const Vertex *v) {
    if (v->y < b->lo.y)
        b->lo.y = v->y;
    if (v->y > b->hi.y)
        b->hi.y = v->y;
}

static void face(GroundPlan *p, int a, int b, int c) {
    assert(p->count + 3 <= MAX_INDICES);
    p->indices[p->count++] = a;
    p->indices[p->count++] = b;
    p->indices[p->count++] = c;
}

void joinGround(const Sheet *sheet, GroundPlan *p, int col, int row, unsigned adjacent) {
    if (p->adjacent == adjacent)
        return;
    p->adjacent = adjacent;
    p->count = 0;
    for (int j = 0; j < TILE_SIDE; j++)
        for (int i = 0; i < TILE_SIDE; i++) {
            int x = col * TILE_SIDE + i, z = row * TILE_SIDE + j;
            int a = z * (sheet->tiles + 1) + x, b = a + 1, d = a + sheet->tiles + 1, c = d + 1;
            int ring[] = {a, b, c, d, a};
            int m = sheet->knots + z * sheet->tiles + x;
            int sides = boundary(i, j), split = sides & adjacent & (NORTH | SOUTH | EAST | WEST);
            for (int k = 0; k < 4; k++)
                if ((sides & (1 << k)) && ((adjacent >> FAR_EDGES & (1 << k) ? p->bumpy : p->fine) & segment(i, j, k)))
                    split |= 1 << k;
            int diagonal = p->diagonal[j * TILE_SIDE + i];
            if (!split && p->flatFrom[j * TILE_SIDE + i] <= (adjacent >> FAR_SHIFT & 3)) {
                int t = diagonal - 1;
                face(p, ring[t], ring[t + 1], ring[t + 2]);
                face(p, ring[t + 2], ring[t + 3], ring[t]);
                continue;
            }
            for (int k = 0; k < 4; k++) {
                int prev = ring[k];
                if (split & (1 << k)) {
                    int q = mids(sheet, x, z, k);
                    for (int l = 0; l < 3; l++) {
                        int next = q + (k < 2 ? l : 2 - l);
                        face(p, prev, next, m);
                        prev = next;
                    }
                }
                face(p, prev, ring[k + 1], m);
            }
        }
}

void planGround(const Sheet *sheet, GroundPlan *p, const Vertex *data, int col, int row) {
    int x0 = (col + sheet->left) * FIELD_CELL, z0 = (row + sheet->bottom) * FIELD_CELL + HEART_Z;
    p->bounds = (Bounds){{x0, 1e5f, z0}, {x0 + FIELD_CELL, -1e5f, z0 + FIELD_CELL}};
    p->fine = p->bumpy = 0;
    p->adjacent = UINT16_MAX;
    for (int j = 0; j < TILE_SIDE; j++)
        for (int i = 0; i < TILE_SIDE; i++) {
            int x = col * TILE_SIDE + i, z = row * TILE_SIDE + j;
            int a = z * (sheet->tiles + 1) + x;
            int r[] = {a, a + 1, a + sheet->tiles + 2, a + sheet->tiles + 1, a};
            const Vertex *center = data + sheet->knots + z * sheet->tiles + x;
            include(&p->bounds, center);
            // Collapse a fan only when its better diagonal is within
            // 12 cm of the original center. Keep the other centers, unless it's
            // so far away that nobody could tell.
            float u = fabsf((data[r[0]].y + data[r[2]].y) * .5f - center->y);
            float v = fabsf((data[r[1]].y + data[r[3]].y) * .5f - center->y);
            const float bump = fminf(u, v);
            p->diagonal[j * TILE_SIDE + i] = u <= v ? 1 : 2;
            p->flatFrom[j * TILE_SIDE + i] = bump <= .12f ? 0 : bump <= .33f ? 1 : bump <= .6f ? 2 : NEVER_FLAT;
            for (int k = 0; k < 4; k++) {
                include(&p->bounds, data + r[k]);
                if (!(boundary(i, j) & (1 << k)))
                    continue;
                const Vertex *q = data + mids(sheet, x, z, k);
                float l = data[r[k < 2 ? k : k + 1]].y, h = data[r[k < 2 ? k + 1 : k]].y;
                for (int t = 0; t < 3; t++) {
                    include(&p->bounds, q + t);
                    const float bump = fabsf(q[t].y - (l + (h - l) * ((t + 1) * .25f)));
                    if (bump > .15f)
                        p->fine |= segment(i, j, k);
                    if (bump > .6f)
                        p->bumpy |= segment(i, j, k);
                }
            }
        }
#if defined(DF_IOS_PORT)
    // Match the permanent two-metre seam on the eastern spur.
    bool shared = (sheet == landscape && col == sheet->side - 1 &&
                   row + sheet->bottom >= PASS_ROW && row + sheet->bottom < PASS_ROW + SOUTH_SIDE);
    if (shared || (sheet == &landscape[PASS_SHEET] && !col)) {
        int edge = shared ? 1 : 3;
        for (int k = 0; k < TILE_SIDE; ++k) {
            p->fine |= segment(0, k, edge);
            p->bumpy |= segment(0, k, edge);
        }
    }
#endif
    joinGround(sheet, p, col, row, 0);
}
