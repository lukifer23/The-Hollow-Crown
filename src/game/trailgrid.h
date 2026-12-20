#pragma once
#include "footpaths.h"

// Only the two endpoint squares are solved live. The host uses the same
// fill to precompute distances between all the entrances to a square.
enum { TRAIL_SIDE = 32, TRAIL_AREA = TRAIL_SIDE * TRAIL_SIDE };
_Static_assert(TRAIL_SIDE % PATH_SIDE == 0, "A search square needs whole link tiles");
_Static_assert(TRAIL_AREA * 14 < UINT16_MAX, "Costs use tenths of a metre");

typedef struct {
    uint16_t x, z;
    uint32_t first;
} Landing;
typedef struct {
    uint16_t to, cost;
    uint32_t trail;
} Passage;
typedef struct {
    uint16_t cost[TRAIL_AREA];
    uint8_t back[TRAIL_AREA];
} WalkTree;

static inline int squareFor(int cols, int x, int z) {
    return z / TRAIL_SIDE * cols + x / TRAIL_SIDE;
}
static inline int withinSquare(int x, int z) {
    return z % TRAIL_SIDE * TRAIL_SIDE + x % TRAIL_SIDE;
}

// Close the outward half-edges. Even a diagonal at a corner has to
// stay inside the square. A partial last square is zero padded.
static inline void sealEdges(uint8_t *edges) {
    for (int k = 0; k < TRAIL_SIDE; k++) {
        edges[k] &= 0x1f;
        edges[TRAIL_AREA - TRAIL_SIDE + k] &= 0xf1;
        edges[k * TRAIL_SIDE] &= 0xc7;
        edges[k * TRAIL_SIDE + TRAIL_SIDE - 1] &= 0x7c;
    }
}
static inline int nextSquareStep(int here, int d) {
    return here + stepX[d] + TRAIL_SIDE * stepZ[d];
}
static inline void walkFrom(WalkTree *tree, const uint8_t *edges, int start) {
    // Each point appears in the ring at most once at a time. A cheaper
    // diagonal approach can put an already visited point back in flight.
    uint16_t ring[TRAIL_AREA];
    uint8_t queued[TRAIL_AREA] = {0};
    memset(tree->cost, 0xff, sizeof tree->cost);
    tree->cost[start] = 0;
    int head = 0, tail = 1;
    ring[0] = start;
    while (head < tail) {
        int a = ring[head++ % TRAIL_AREA];
        queued[a] = 0;
        for (int d = 0; d < 8; d++) {
            if (!(edges[a] & (1 << d)))
                continue;
            int b = nextSquareStep(a, d);
            int cost = tree->cost[a] + (d & 1 ? 14 : 10);
            if (tree->cost[b] <= cost)
                continue;
            tree->cost[b] = cost;
            tree->back[b] = d ^ 4;
            if (!queued[b]) {
                queued[b] = 1;
                ring[tail++ % TRAIL_AREA] = b;
            }
        }
    }
}
