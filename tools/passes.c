// Compile a second, sparse map from the same reciprocal links used by
// the compass. No quest, river or author-specified route is special.
#include "trailgrid.h"
#include <stdlib.h>
#include <assert.h>

enum { GATE_SPAN = 18 };
typedef struct {
    int w, h, cols, rows;
    const uint8_t *edges;
    uint8_t *seams;
    int *id;
    int n, crossings;
    Landing *gate;
    int *first;
    Passage *arc;
    int links, capacity;
    uint8_t *trail;
    int bytes, size;
} Survey;

static void *reserve(void *mem, size_t n, size_t stride) {
    void *v = realloc(mem, n * stride);
    if (!v) {
        perror("Compiling route graph");
        exit(1);
    }
    return v;
}
static int next(const Survey *s, int a, int d) {
    return a + stepX[d] + s->w * stepZ[d];
}
static void bridge(Survey *s, int a, int d) {
    int b = next(s, a, d);
    assert(s->edges[a] & (1 << d));
    assert(s->edges[b] & (1 << (d ^ 4)));
    s->seams[a] |= 1 << d;
    s->seams[b] |= 1 << (d ^ 4);
    s->crossings++;
}
// One doorway represents a whole contiguous run, but only if there
// is a certified path along BOTH lips of the seam. Keep extra doors
// along wide openings so a flag on open pasture gives a straight ride.
static void doors(Survey *s, int a, int d, int length) {
    int along = d ^ 2, across = 1 << d, onward = 1 << along, stride = next(s, 0, along);
    for (int j = 0; j < length;) {
        int p = a + j * stride;
        if (!(s->edges[p] & across)) {
            ++j;
            continue;
        }
        int n = 1;
        while (j + n < length) {
            int q = p + (n - 1) * stride;
            if (!(s->edges[q] & onward) || !(s->edges[next(s, q, d)] & onward) ||
                !(s->edges[q + stride] & across))
                break;
            n++;
        }
        int sections = (n + GATE_SPAN - 1) / GATE_SPAN;
        for (int i = 0; i < sections; i++)
            bridge(s, p + ((2 * i + 1) * n / (2 * sections)) * stride, d);
        j += n;
    }
}
static void selectDoors(Survey *s) {
    for (int z = 0; z < s->h; z += TRAIL_SIDE)
        for (int x = 0; x < s->w; x += TRAIL_SIDE) {
            int w = s->w - x < TRAIL_SIDE ? s->w - x : TRAIL_SIDE,
                h = s->h - z < TRAIL_SIDE ? s->h - z : TRAIL_SIDE;
            if (x + w < s->w)
                doors(s, z * s->w + x + w - 1, 0, h);
            if (z + h < s->h)
                doors(s, (z + h - 1) * s->w + x, 2, w);
        }
    // A diagonal-only gap can be the sole way into a tiny rock shelf.
    // Keep it unless two orthogonal steps already connect both sides.
    for (int a = 0; a < s->w * s->h; a++) {
        for (int d = 1; d < 4; d += 2) {
            if (!(s->edges[a] & (1 << d)))
                continue;
            int x = a % s->w, z = a / s->w;
            if (squareFor(s->cols, x, z) == squareFor(s->cols, x + stepX[d], z + 1))
                continue;
            int u = d - 1, v = d + 1;
            if ((s->edges[a] & (1 << u)) && (s->edges[next(s, a, u)] & (1 << v)))
                continue;
            if ((s->edges[a] & (1 << v)) && (s->edges[next(s, a, v)] & (1 << u)))
                continue;
            bridge(s, a, d);
        }
    }
    int squares = s->cols * s->rows;
    s->first = reserve(NULL, squares + 1, sizeof *s->first);
    s->gate = reserve(NULL, 2 * s->crossings + 1, sizeof *s->gate);
    for (int i = 0; i < squares; i++) {
        s->first[i] = s->n;
        int x0 = i % s->cols * TRAIL_SIDE, z0 = i / s->cols * TRAIL_SIDE;
        for (int z = z0; z < z0 + TRAIL_SIDE && z < s->h; z++)
            for (int x = x0; x < x0 + TRAIL_SIDE && x < s->w; x++) {
                int a = z * s->w + x;
                if (s->seams[a]) {
                    s->id[a] = s->n;
                    s->gate[s->n++] = (Landing){x, z, 0};
                }
            }
    }
    s->first[squares] = s->n;
    if (!s->n || s->n >= UINT16_MAX) {
        fprintf(stderr, "Invalid trail gateway count %d\n", s->n);
        exit(1);
    }
}

static void run(Survey *s, int d, int steps) {
    assert(steps > 0 && steps <= 32);
    if (s->bytes == s->size) {
        s->size = 2 * s->size + 4096;
        s->trail = reserve(s->trail, s->size, 1);
    }
    s->trail[s->bytes++] = ((steps - 1) << 3) | d;
}
static void recordArc(Survey *s, int target, int cost) {
    if (s->links == s->capacity) {
        s->capacity = s->capacity * 2 + 256;
        s->arc = reserve(s->arc, s->capacity, sizeof *s->arc);
    }
    s->arc[s->links++] = (Passage){target, cost, s->bytes};
}
static void path(Survey *s, const WalkTree *map, int start, int to, int target) {
    uint8_t move[TRAIL_AREA];
    int n = 0;
    if (map->cost[to] == UINT16_MAX)
        return;
    recordArc(s, target, map->cost[to]);
    while (start != to) {
        int d = map->back[to];
        move[n++] = d ^ 4;
        to = nextSquareStep(to, d);
    }
    while (n) {
        int d = move[--n], steps = 1;
        while (n && move[n - 1] == d && steps < 32) {
            --n;
            ++steps;
        }
        run(s, d, steps);
    }
}
static void connectDoors(Survey *s) {
    WalkTree tree;
    for (int i = 0; i < s->cols * s->rows; i++) {
        uint8_t edges[TRAIL_AREA] = {0};
        int x0 = i % s->cols * TRAIL_SIDE, z0 = i / s->cols * TRAIL_SIDE;
        for (int z = 0; z < TRAIL_SIDE && z0 + z < s->h; z++)
            memcpy(edges + z * TRAIL_SIDE, s->edges + (z + z0) * s->w + x0,
                   s->w - x0 < TRAIL_SIDE ? s->w - x0 : TRAIL_SIDE);
        sealEdges(edges);
        for (int k = s->first[i]; k < s->first[i + 1]; k++) {
            Landing *g = s->gate + k;
            g->first = s->links;
            int a = g->z * s->w + g->x;
            for (int d = 0; d < 8; d++) {
                if (s->seams[a] & (1 << d)) {
                    recordArc(s, s->id[next(s, a, d)], (d & 1) ? 14 : 10);
                    run(s, d, 1);
                }
            }
            int start = withinSquare(g->x, g->z);
            walkFrom(&tree, edges, start);
            for (int j = s->first[i]; j < s->first[i + 1]; j++) {
                Landing p = s->gate[j];
                if (j != k)
                    path(s, &tree, start, withinSquare(p.x, p.z), j);
            }
        }
    }
    s->gate[s->n] = (Landing){0, 0, s->links};
    recordArc(s, 0, 0);
}
static void verify(const Survey *s) {
    int *stack = reserve(NULL, s->n, sizeof *stack), n = 1;
    uint8_t *seen = calloc(s->n, 1);
    if (!seen)
        exit(1);
    seen[0] = 1;
    stack[0] = 0;
    for (int i = 0; i < n; i++) {
        int k = stack[i];
        for (unsigned j = s->gate[k].first; j < s->gate[k + 1].first; j++) {
            Passage p = s->arc[j];
            int a = s->gate[k].z * s->w + s->gate[k].x, cost = 0;
            for (unsigned t = p.trail; t < s->arc[j + 1].trail; t++) {
                int dir = s->trail[t] & 7;
                for (int r = s->trail[t] >> 3; r >= 0; r--) {
                    assert(s->edges[a] & (1 << dir));
                    a = next(s, a, dir);
                    cost += (dir & 1) ? 14 : 10;
                }
            }
            assert(cost == p.cost && a == s->gate[p.to].z * s->w + s->gate[p.to].x);
            if (!seen[p.to]) {
                seen[p.to] = 1;
                stack[n++] = p.to;
            }
        }
    }
    if (n != s->n) {
        fprintf(stderr, "%d unreachable trail gateways\n", s->n - n);
        exit(1);
    }
    free(stack);
    free(seen);

    // Account for every usable grid point, even a one-cell ledge on
    // the far border. It must reach a door within its own square.
    int total = s->w * s->h;
    stack = reserve(NULL, total, sizeof *stack);
    seen = calloc(total, 1);
    if (!seen)
        exit(1);
    n = 0;
    for (int i = 0; i < total; i++)
        if (s->seams[i]) {
            stack[n++] = i;
            seen[i] = 1;
        }
    for (int i = 0; i < n; i++) {
        int a = stack[i], sector = squareFor(s->cols, a % s->w, a / s->w);
        for (int d = 0; d < 8; d++)
            if (s->edges[a] & (1 << d)) {
                int b = next(s, a, d);
                if (!seen[b] && sector == squareFor(s->cols, b % s->w, b / s->w)) {
                    seen[b] = 1;
                    stack[n++] = b;
                }
            }
    }
    for (int i = 0; i < total; i++)
        if (s->edges[i] && !seen[i]) {
            fprintf(stderr, "Point %d %d has no local gateway\n", i % s->w, i / s->w);
            exit(1);
        }
    fprintf(stderr, "%d walkable points reach local gateways\n", n);
    free(stack);
    free(seen);
}

void routes(int width, int height, const uint8_t *edge) {
    Survey s = {.w = width,
                .h = height,
                .cols = (width + TRAIL_SIDE - 1) / TRAIL_SIDE,
                .rows = (height + TRAIL_SIDE - 1) / TRAIL_SIDE,
                .edges = edge};
    if (width > UINT16_MAX || height > UINT16_MAX || height > INT32_MAX / width)
        exit(1);
    s.id = reserve(NULL, width * height, sizeof *s.id);
    s.seams = calloc(width * height, 1);
    if (!s.seams)
        exit(1);
    selectDoors(&s);
    connectDoors(&s);
    verify(&s);
    int sectors = s.cols * s.rows;
    printf("enum {TRAIL_COLS=%d};\nstatic const uint16_t squareGate[]={", s.cols);
    for (int i = 0; i <= sectors; i++)
        printf("%d,", s.first[i]);
    puts("};\nstatic const Landing landings[]={");
    for (int i = 0; i <= s.n; i++)
        printf("{%u,%u,%u},\n", s.gate[i].x, s.gate[i].z, s.gate[i].first);
    puts("};\nstatic const Passage roadsBetween[]={");
    for (int i = 0; i < s.links; i++)
        printf("{%u,%u,%u},\n", s.arc[i].to, s.arc[i].cost, s.arc[i].trail);
    puts("};\nstatic const uint8_t strides[]={");
    for (int i = 0; i < s.bytes; i++)
        printf("%d,%s", s.trail[i], i % 48 == 47 ? "\n" : "");
    puts("};");
    fprintf(stderr, "%d m squares, %d gateways, %d certified connections, %zu route bytes\n",
            TRAIL_SIDE, s.n, s.links - 1,
            (sectors + 1) * sizeof(uint16_t) + (s.n + 1) * sizeof(Landing) +
                s.links * sizeof(Passage) + s.bytes);
    free(s.first);
    free(s.gate);
    free(s.id);
    free(s.arc);
    free(s.seams);
    free(s.trail);
}
