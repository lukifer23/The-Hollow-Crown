#include <stdlib.h>
#include "roster.h"
#include "standing.h"
#include "trailgrid.h"
#include "footpaths.inc"

// A stale generated table sized by today's AREAS would leave whole new
// destinations silently zero-filled. Require a survey of every area.
_Static_assert((int)SURVEY_AREAS == AREAS, "Regenerate footpaths for this world");

// A* on nearby steps or regional junctions. Reuse the same sparse
// workspace, then keep only the turns. A local edge costs 10, a
// diagonal 14. Long journeys use an admissible octile lower bound.
enum { VISITS = 4096, HASH = 8192, NEARBY = 1536 };
typedef struct {
    uint16_t x, z;
} Junction;
typedef struct {
    Junction at[VISITS];
    int count;
} Steps;
typedef struct {
    uint16_t x, z, via, slot;
    int cost, rank;
} Node;
typedef struct {
    Node nodes[VISITS + 1];
    uint16_t table[HASH], heap[VISITS + 1];
    int used, count;
} Search;
_Static_assert(HASH > VISITS && !(HASH & (HASH - 1)),
               "Search requires a sparse power-of-two table");
_Static_assert(sizeof(Search) + sizeof(Steps) + 2 * sizeof(WalkTree) + 4 * TRAIL_AREA < 122880,
               "Route scratch must fit 120 KiB");
static unsigned mask(Footmap m, int x, int z) {
    if ((unsigned)x >= (unsigned)m.cols * PATH_SIDE || (unsigned)z >= (unsigned)m.rows * PATH_SIDE)
        return 0;
    int tile = m.pages[(z / PATH_SIDE) * m.cols + x / PATH_SIDE];
    return links[tile][(z % PATH_SIDE) * PATH_SIDE + x % PATH_SIDE];
}

static int nodeFor(Search *s, int x, int z) {
    unsigned h = ((unsigned)x * 33461u ^ (unsigned)z * 2269u) & (HASH - 1);
    while (s->table[h]) {
        int i = s->table[h];
        Node n = s->nodes[i];
        if (n.x == x && n.z == z)
            return i;
        h = (h + 1) & (HASH - 1);
    }
    if (s->used == VISITS)
        return 0;
    int i = ++s->used;
    s->table[h] = i;
    s->nodes[i] = (Node){.x = x, .z = z, .cost = INT32_MAX};
    return i;
}

static void put(Search *s, int slot, int index) {
    s->heap[slot] = index;
    s->nodes[index].slot = slot;
}
static int estimate(int x, int z, int u, int v, int straight, int extra) {
    int dx = abs(u - x), dz = abs(v - z);
    return straight * (dx > dz ? dx : dz) + extra * (dx > dz ? dz : dx);
}
static void offer(Search *s, int i, int parent, int cost, int estimateLeft) {
    Node *n = &s->nodes[i];
    if (n->cost <= cost || (n->cost < INT32_MAX && !n->slot))
        return;
    n->cost = cost;
    n->via = parent;
    n->rank = cost + estimateLeft;
    int k = n->slot ? n->slot : ++s->count;
    while (k > 1 && n->rank < s->nodes[s->heap[k / 2]].rank) {
        put(s, k, s->heap[k / 2]);
        k /= 2;
    }
    put(s, k, i);
}

static int take(Search *s) {
    int root = s->heap[1], last = s->heap[s->count--];
    s->nodes[root].slot = 0;
    if (s->count) {
        int k = 1;
        while (2 * k <= s->count) {
            int child = 2 * k;
            if (child < s->count &&
                s->nodes[s->heap[child + 1]].rank < s->nodes[s->heap[child]].rank)
                child++;
            if (s->nodes[last].rank <= s->nodes[s->heap[child]].rank)
                break;
            put(s, k, s->heap[child]);
            k = child;
        }
        put(s, k, last);
    }
    return root;
}

static float gap(Point a, Point b) {
    return dist(a.x - b.x, a.z - b.z);
}
static float offTrack(Point a, Point b, Point p) {
    float dx = b.x - a.x, dz = b.z - a.z;
    float t = clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / (dx * dx + dz * dz + .0001f), 0, 1);
    return gap(p, (Point){a.x + t * dx, a.z + t * dz});
}

// The footpaths were surveyed before anything was built. Chairs come out
// on the green, a cottage gains a sunroom and a pond, and a hurdle is
// lifted across and dropped. The feet already know about all of those, so
// ask what they'd ask. NULL is a plan that takes no notice of any of it.
static float berth(const Save *p) { // Outdoors everything's wide enough for Rowan, so is this
    return p->riding || p->area == FIELD ? .53f : .36f;
}
// Water, a missing floor or a bolted door. The feet stop at the very edge, so
// that's where a route may go. Anything over a berth is asking what's nearby.
static bool gulf(const Save *p, Point a, float r) {
    bool wide = r > berth(p) + .01f;
    float near = wide ? r : 0, side = wide ? r : .12f; // Not down the very edge of a raft
    return boatsStop(p, a.x, a.z, near) || boatsStop(p, a.x - side, a.z, near) || boatsStop(p, a.x + side, a.z, near);
}
static bool barred(const Game *g, Point a, float r) {
    if (gulf(&g->p, a, r))
        return true;
    // Out of doors people are on their way somewhere. passResident() sees to them.
    return (outside(g->p.area) ? otherOccupants : occupied)(g, g->p.area, a.x, a.z, r);
}
// Stride over open ground, and only feel the way beside something
static bool openLine(const Game *g, Point a, Point b, float r) {
    enum { STRIDE = 1 };
    float d = gap(a, b);
    for (float s = 0; s <= d;) {
        float t = d > 0 ? s / d : 0;
        Point q = {a.x + (b.x - a.x) * t, a.z + (b.z - a.z) * t};
        if (!barred(g, q, r + STRIDE))
            s += STRIDE;
        else if (barred(g, q, r))
            return false;
        else
            s += .16f;
    }
    return !barred(g, b, r);
}
// People are usually wanted for themselves. Being in the way of
// a route to them isn't a reason to go round.
static bool openUpTo(const Game *g, Point a, Point b, float r) {
    if (!barred(g, b, r))
        return openLine(g, a, b, r);
    float d = gap(a, b), part = d > 1 ? (d - 1) / d : 0;
    return openLine(g, a, (Point){a.x + (b.x - a.x) * part, a.z + (b.z - a.z) * part}, r);
}

static int route(Search *s, Footmap m, int x, int z, int u, int v, int limit, const Game *g) {
    s->count = s->used = 0;
    memset(s->table, 0, sizeof s->table);
    float r = g ? berth(&g->p) : 0;
    uint8_t beside[(VISITS + 8) / 8]; // Has something near enough to check each step from here
    memset(beside, 0, sizeof beside);
    offer(s, nodeFor(s, x, z), 0, 0, estimate(x, z, u, v, 12, 5));
    beside[1 / 8] |= 1 << 1 % 8;
    while (s->count) {
        int i = take(s);
        Node n = s->nodes[i];
        if (n.x == u && n.z == v)
            return i;
        unsigned exits = mask(m, n.x, n.z);
        bool close = g && beside[i / 8] & 1 << i % 8;
        for (int d = 0; d < 8; d++) {
            if (!(exits & (1u << d)))
                continue;
            int a = n.x + stepX[d], b = n.z + stepZ[d], known = s->used;
            int child = nodeFor(s, a, b);
            if (!child || s->used > limit)
                return 0;
            if (g && s->used > known && barred(g, spot(m, a, b), r + 1.1f))
                beside[child / 8] |= 1 << child % 8;
            if (close && beside[child / 8] & 1 << child % 8 && !openLine(g, spot(m, n.x, n.z), spot(m, a, b), r))
                continue;
            offer(s, child, i, n.cost + (d % 2 ? 14 : 10), estimate(a, b, u, v, 12, 5));
        }
    }
    return 0;
}

// Is it a straight walk from here to somewhere you could touch it?
static bool withinReach(const Save *p, Point a, Point to) {
    float d = gap(a, to), part = d > .78f ? (d - .78f) / d : 0;
    return !part || gradeLine(p->area, a, (Point){a.x + (to.x - a.x) * part, a.z + (to.z - a.z) * part}, p->riding ? .51f : .34f, false);
}
static bool joinPath(const Game *g, GuidePath *t, Point point, Point other, bool start, int *u, int *v,
                     bool downhill, bool mindful) {
    const Save *p = &g->p;
    Footmap m = maps[p->area];
    int x = roundf(point.x * m.scale) - m.x, z = roundf(point.z * m.scale) - m.z;
    // Right up against something there's no first step that's clear of it, so don't try them all
    if (mindful && start && barred(g, point, berth(p) - .04f))
        return false;
    float best = 1e5f;
    int limit = (downhill ? 20 : start ? 4 : p->area == FIELD ? 7 : 3) * m.scale;
    for (int r = 0; r <= limit; r++) {
        for (int i = -r; i <= r; i++)
            for (int j = -r; j <= r; j++) {
                if ((abs(i) != r && abs(j) != r) || !mask(m, x + i, z + j))
                    continue;
                Point a = spot(m, x + i, z + j);
                float score = gap(a, point) + .22f * (gap(a, other) - gap(point, other));
                if (score >= best)
                    continue;
                if (mindful && (barred(g, a, berth(p)) || (start && !openLine(g, point, a, berth(p) - .04f))))
                    continue;
                t->felt += gap(a, point);
                if (start && !gradeLine(p->area, point, a, p->riding ? .49f : .32f, downhill))
                    continue;
                // Finish where there's a way to walk the rest, if there's anywhere like that
                if (!start && !withinReach(p, a, point) && (score += 2) >= best)
                    continue;
                best = score;
                *u = x + i;
                *v = z + j;
            }
        if (best < (r + .5f) / m.scale * .78f)
            break;
    }
    return best < 1e5f;
}

// A glider can come to rest on a steep spur outside the reversible
// graph. Allow a final descent to reach the reversible graph.
static bool anchor(const Game *g, GuidePath *t, Point p, Point other, bool start, int *u, int *v, bool mindful) {
    if (joinPath(g, t, p, other, start, u, v, false, mindful))
        return true;
    return start && g->p.area == FIELD && joinPath(g, t, p, other, start, u, v, true, mindful);
}

// Keep the centres of traversable edges until a full, wider line of
// sight is available. This lets the needle turn early around corners.
static bool linkLeg(const Game *g, GuidePath *t, Point from, int x, int z, int u, int v);
// The footpath bake keeps only the component connected to Brindlewick.
// A flag lands directly on a certified junction, including at a page seam.
// Never quietly snap across a wide river or off the edge of a cliff.
bool flagLanding(Point want, Point *landing) {
    if (!inCountry(want.x, want.z, 0))
        return false;
    Footmap m = maps[FIELD];
    int cx = (int)roundf(want.x * m.scale) - m.x, cz = (int)roundf(want.z * m.scale) - m.z;
    if (want.x == roundf(want.x) && want.z == roundf(want.z) && mask(m, cx, cz)) {
        *landing = spot(m, cx, cz);
        return true;
    }
    float best = 4.01f, groundHere = ground(want.x, want.z);
    for (int i = -4; i <= 4; i++)
        for (int j = -4; j <= 4; j++) {
            if (!mask(m, cx + i, cz + j))
                continue;
            Point q = spot(m, cx + i, cz + j);
            float d = gap(q, want);
            if (d >= best || fabsf(ground(q.x, q.z) - groundHere) > 3.5f)
                continue;
            best = d;
            *landing = q;
        }
    return best <= 4.f;
}
static bool planPast(const Game *g, GuidePath *t, Point from, Point to, bool mindful) {
    const Save *p = &g->p;
    t->byRoad = false;
    t->start = from;
    t->checked = from;
    t->goal = to;
    t->area = p->area;
    t->riding = p->riding != 0;
    t->mindful = mindful;
    t->site = goal(g)->site;
    t->pin = g->pin;
    t->planned = g->tick;
    t->explored = t->next = t->count = 0;
    if (gap(from, to) < 24 && footLine(p->area, from, to, .59f) && (!mindful || openUpTo(g, from, to, berth(p) - .04f))) {
        t->bends[t->count++] = to;
        return true;
    }
    int x = 0, z = 0, u = 0, v = 0;
    if (!anchor(g, t, from, to, true, &x, &z, mindful) || !anchor(g, t, to, from, false, &u, &v, mindful))
        return false;
    return linkLeg(mindful ? g : NULL, t, from, x, z, u, v);
}
// Round whatever's there. When there's no way round, as if it weren't.
static bool plan(const Game *g, GuidePath *t, Point from, Point to) {
    t->felt = 0;
    return planPast(g, t, from, to, true) || planPast(g, t, from, to, false);
}

// A shortcut crosses a sequence of unit squares. Use the wider baked
// edges on their perimeter. For a cardinal or diagonal line follow
// exactly the certified edges. The immediate step also uses live collision.
static bool corridor(Footmap m, Junction a, Junction b) {
    int x = a.x, z = a.z;
    int dx = abs(b.x - x), dz = abs(b.z - z);
    int sx = b.x > x ? 1 : -1, sz = b.z > z ? 1 : -1;
    int n = dx >= dz ? dx : dz;
    if (!dx || !dz || dx == dz) {
        int d = 0;
        while (d < 8 && (stepX[d] != (dx ? sx : 0) || stepZ[d] != (dz ? sz : 0)))
            d++;
        if (d == 8)
            return !n;
        for (int i = 0; i < n; i++) {
            if (!(mask(m, x, z) & (1 << d)))
                return false;
            x += stepX[d];
            z += stepZ[d];
        }
        return true;
    }
    int width = dx < dz ? dx : dz;
    for (int i = 0; i < n; ++i) {
        int lo = i * width / n, hi = ((i + 1) * width - 1) / n;
        for (int j = lo; j <= hi; j++) {
            int u = x + sx * (dx > dz ? i : j) - (sx < 0),
                v = z + sz * (dx > dz ? j : i) - (sz < 0);
            // E, NE and N from the SW corner. W, SW and S from
            // the NE corner. NW from the SE corner closes the X.
            if ((mask(m, u, v) & 7) != 7 || (mask(m, u + 1, v + 1) & 112) != 112 ||
                !(mask(m, u + 1, v) & 8))
                return false;
        }
    }
    return true;
}

// Only the endpoint squares are filled at runtime. Interior maps and
// short local trips continue to use individual footpath edges.
static void localTree(WalkTree *tree, int x, int z) {
    Footmap m = maps[FIELD];
    uint8_t edges[TRAIL_AREA] = {0};
    int u = x / TRAIL_SIDE * (TRAIL_SIDE / PATH_SIDE),
        v = z / TRAIL_SIDE * (TRAIL_SIDE / PATH_SIDE);
    for (int j = 0; j < TRAIL_SIDE / PATH_SIDE && j + v < m.rows; j++)
        for (int i = 0; i < TRAIL_SIDE / PATH_SIDE && i + u < m.cols; i++) {
            const uint8_t *data = links[m.pages[(v + j) * m.cols + u + i]];
            for (int k = 0; k < PATH_SIDE; k++)
                memcpy(edges + (j * PATH_SIDE + k) * TRAIL_SIDE + i * PATH_SIDE,
                       data + k * PATH_SIDE, PATH_SIDE);
        }
    sealEdges(edges);
    walkFrom(tree, edges, withinSquare(x, z));
}

// The entry tree points backwards to the player. Reverse that part
// once. At the far end we already face the right way.
static bool appendTree(Steps *path, const WalkTree *tree, int x, int z, int root, bool entry) {
    if (entry)
        path->at[path->count++] = (Junction){x, z};
    while (withinSquare(x, z) != root) {
        int d = tree->back[withinSquare(x, z)];
        x += stepX[d];
        z += stepZ[d];
        if (path->count == COUNT(path->at))
            return false;
        path->at[path->count++] = (Junction){x, z};
    }
    if (entry)
        for (int i = 0, j = path->count - 1; i < j; i++, j--) {
            Junction tmp = path->at[i];
            path->at[i] = path->at[j];
            path->at[j] = tmp;
        }
    return true;
}

static bool appendRoad(Steps *path, int a, int b) {
    int x = landings[a].x, z = landings[a].z;
    for (unsigned i = landings[a].first; i < landings[a + 1].first; i++) {
        if (roadsBetween[i].to != b)
            continue;
        for (unsigned j = roadsBetween[i].trail; j < roadsBetween[i + 1].trail; j++) {
            int d = strides[j] & 7;
            for (int n = strides[j] >> 3; n >= 0; n--) {
                if (path->count == COUNT(path->at))
                    return false;
                x += stepX[d];
                z += stepZ[d];
                path->at[path->count++] = (Junction){x, z};
            }
        }
        return true;
    }
    return false;
}

// Search gateway IDs, borrowing the same queue and visited table as a
// local request. Exact entry and exit costs prevent a spur on one side
// of a knife edge being mistaken for an approach on the other side.
static bool regional(Search *s, Steps *path, int x, int z, int u, int v) {
    WalkTree start, end;
    int a = squareFor(TRAIL_COLS, x, z), b = squareFor(TRAIL_COLS, u, v);
    s->count = s->used = 0;
    localTree(&start, x, z);
    if (a == b && start.cost[withinSquare(u, v)] != UINT16_MAX)
        return appendTree(path, &start, u, v, withinSquare(x, z), true);
    localTree(&end, u, v);
    memset(s->table, 0, sizeof s->table);
    for (int i = squareGate[a]; i < squareGate[a + 1]; i++) {
        Landing g = landings[i];
        int cost = start.cost[withinSquare(g.x, g.z)];
        if (cost == UINT16_MAX)
            continue;
        int node = nodeFor(s, i, 0);
        if (!node)
            return false;
        offer(s, node, 0, cost, estimate(g.x, g.z, u, v, 10, 4));
    }
    int final = 0, best = INT32_MAX;
    while (s->count) {
        int i = take(s);
        Node n = s->nodes[i];
        if (n.rank >= best)
            break;
        int id = n.x;
        Landing g = landings[id];
        if (id >= squareGate[b] && id < squareGate[b + 1]) {
            int finish = end.cost[withinSquare(g.x, g.z)];
            if (finish != UINT16_MAX && n.cost + finish < best) {
                best = n.cost + finish;
                final = i;
            }
        }
        for (unsigned k = g.first; k < landings[id + 1].first; k++) {
            Passage arc = roadsBetween[k];
            int cost = n.cost + arc.cost;
            if (cost >= best)
                continue;
            int next = nodeFor(s, arc.to, 0);
            if (!next)
                return false;
            if (s->nodes[next].cost > cost) {
                Landing e = landings[arc.to];
                offer(s, next, i, cost, estimate(e.x, e.z, u, v, 10, 4));
            }
        }
    }
    if (!final)
        return false;
    int n = 0;
    for (int i = final; i; i = s->nodes[i].via)
        s->heap[n++] = s->nodes[i].x;
    Landing g = landings[s->heap[n - 1]], h = landings[s->heap[0]];
    if (!appendTree(path, &start, g.x, g.z, withinSquare(x, z), true))
        return false;
    while (--n > 0)
        if (!appendRoad(path, s->heap[n], s->heap[n - 1]))
            return false;
    return appendTree(path, &end, h.x, h.z, withinSquare(u, v), false);
}

// Regional roads are precomputed. Splice only the stretches that would
// cross something, reusing the local search and its existing workspace.
static bool aroundThings(const Game *g, Search *s, Steps *path) {
    Footmap m = maps[FIELD];
    const float r = berth(&g->p);
    for (int i = 1; i < path->count; ++i) {
        Junction a = path->at[i - 1];
        if (openLine(g, spot(m, a.x, a.z), spot(m, path->at[i].x, path->at[i].z), r))
            continue;
        // Back to the road at the first two steps that are both clear
        int last = i;
        while (last + 1 < path->count && (barred(g, spot(m, path->at[last].x, path->at[last].z), r) ||
                                          !openLine(g, spot(m, path->at[last].x, path->at[last].z),
                                                    spot(m, path->at[last + 1].x, path->at[last + 1].z), r)))
            last++;
        Junction b = path->at[last];
        int k = route(s, m, a.x, a.z, b.x, b.z, NEARBY, g);
        if (!k)
            return false;
        int n = 0;
        for (; k; k = s->nodes[k].via)
            s->heap[n++] = k;
        int first = i - 1, tail = path->count - last - 1;
        if (first + n + tail > COUNT(path->at))
            return false;
        memmove(path->at + first + n, path->at + last + 1, tail * sizeof(Junction));
        path->count = first + n + tail;
        i = first + n - 1;
        while (n > 0) {
            Node p = s->nodes[s->heap[--n]];
            path->at[first++] = (Junction){p.x, p.z};
        }
    }
    return true;
}

static bool directions(const Game *g, GuidePath *t, Steps *path, int x, int z, int u, int v) {
    Search s;
    path->count = 0;
    if (t->area != FIELD || estimate(x, z, u, v, 10, 4) < 660) {
        int at = route(&s, maps[t->area], x, z, u, v, t->area == FIELD ? NEARBY : VISITS, g);
        t->explored = s.used;
        if (at) {
            int n = 0;
            for (int k = at; k; k = s.nodes[k].via)
                s.heap[n++] = k;
            while (n > 0) {
                Node p = s.nodes[s.heap[--n]];
                path->at[path->count++] = (Junction){p.x, p.z};
            }
            return true;
        }
        if (t->area != FIELD)
            return false;
    }
    bool found = regional(&s, path, x, z, u, v);
    if (s.used > t->explored)
        t->explored = s.used;
    return found && (!g || aroundThings(g, &s, path));
}

static bool linkLeg(const Game *g, GuidePath *t, Point from, int x, int z, int u, int v) {
    Footmap m = maps[t->area];
    Steps path;
    if (!directions(g, t, &path, x, z, u, v))
        return false;
    Junction prev = path.at[0];
    if (gap(spot(m, x, z), from) > .05f && path.count > 1)
        t->bends[t->count++] = spot(m, x, z);
    int index = 0;
    do {
        int edge = index, skip = 1;
        while (edge + 1 < path.count) {
            int k = edge + skip < path.count ? edge + skip : path.count - 1;
            if (!corridor(m, prev, path.at[k])) {
                if (skip == 1)
                    break;
                skip = 1;
                continue;
            }
            edge = k;
            if (skip < 8)
                skip *= 2;
        }
        Junction next = path.at[edge];
        Point target = spot(m, next.x, next.z);
        if (t->area == FIELD || g) {
            // On a steep face, a cross-slope shortcut can climb faster
            // than either of the certified headings on its perimeter.
            Point a = spot(m, prev.x, prev.z);
            while (edge > index + 1 && (!footLine(t->area, a, target, t->area == FIELD ? .49f : .41f) ||
                                        (g && !openLine(g, a, target, berth(&g->p))))) {
                edge = index + (edge - index) / 2;
                next = path.at[edge];
                target = spot(m, next.x, next.z);
            }
        }
        if (t->count >= 2 && t->area == FIELD && t->count >= COUNT(t->bends) / 2 &&
            gap(t->bends[t->count - 2], target) < 36 &&
            footLine(FIELD, t->bends[t->count - 2], target, .56f) &&
            (!g || openLine(g, t->bends[t->count - 2], target, berth(&g->p))))
            t->bends[t->count - 1] = target;
        else {
            if (t->count == COUNT(t->bends))
                return false;
            t->bends[t->count++] = target;
        }
        if (edge == index && index + 1 < path.count)
            return false;
        index = edge;
        prev = next;
    } while (index + 1 < path.count);
    return true;
}

void previewTrail(const Game *g, GuidePath *trail, Point to) {
    trail->found = plan(g, trail, (Point){g->p.x, g->p.z}, to);
}
// Somebody's stopped on the very corner we're making for
static bool taken(const Game *g, Point a) {
    unsigned locals = outside(g->p.area) ? roster(g->p.area)->neighbors : 0;
    while (locals) {
        int i = takeFirst(&locals);
        Point pos;
        if (actorSite(i) != g->guide.site && residentAtSite(g, g->p.area, i, &pos) && gap(pos, a) < (g->p.riding ? .82f : .65f) + .1f)
            return true;
    }
    return false;
}
// The road graph knows stone and wood. A resident can stop in the
// corridor for a conversation, especially by the foot of the bell.
// Check only the next few strides, and offer the shortest clear side of
// that person. This changes the needle, never the traveller's velocity.
static void passResident(const Game *g, Point at, Point *aim, float *remaining) {
    const Save *p = &g->p;
    if (!outside(p->area) || g->target == g->guide.site)
        return;
    float r = p->riding ? .49f : .32f, space = r + .33f;
    Point center = {0};
    float near = TALK_RANGE;
    unsigned locals = roster(p->area)->neighbors;
    while (locals) {
        int i = takeFirst(&locals);
        int id = actorSite(i);
        if (id == g->guide.site)
            continue;
        Point pos;
        if (!residentAtSite(g, p->area, i, &pos) ||
            fabsf(pos.x-at.x) >= near || fabsf(pos.z-at.z) >= near)
            continue;
        float d = gap(pos, at);
        if (d >= near || offTrack(at,*aim,pos) > space+.06f ||
            (pos.x-at.x)*(aim->x-at.x)+(pos.z-at.z)*(aim->z-at.z) <= 0)
            continue;
        center = pos;
        near = d;
    }
    if (near >= TALK_RANGE)
        return;
    float length = gap(at,*aim);
    float part = fminf(1, (near+1.5f)/fmaxf(.01f,length));
    Point beyond = {at.x + part*(aim->x-at.x),at.z + part*(aim->z-at.z)};
    float best = 1e6f, angle = atan2f(at.x-center.x, at.z-center.z);
    Point turn = *aim;
    for(int side=-1;side<=1;side+=2) {
        Point prev=at, first=at;
        float cost=0;
        for(int i=1;i<=5;i++) {
            float a=angle+side*i*(PI/6);
            Point q = {center.x+(space+.208f)*sinf(a),center.z+(space+.208f)*cosf(a)};
            if (offTrack(prev,q,center) < fminf(near,space)-.001f ||
                occupied(g,p->area,q.x,q.z,r) || !footLine(p->area,prev,q,r))
                break;
            cost+=gap(prev,q);
            prev=q;
            if (i==1 || (offTrack(at,q,center)>space+.04f && footLine(p->area,at,q,r)))
                first=q;
            float via=cost+gap(q,beyond);
            if(via<best && offTrack(q,beyond,center)>=space && footLine(p->area,q,beyond,r)){
                turn=first;
                best=via;
                break;
            }
        }
    }
    if (best<1e6f) {
        *remaining += best-gap(at,beyond);
        *aim = turn;
    }
}

// Enter a marked road at the closest point on the selected itinerary.
// Its centerline is tested at mounted width. Route the two short ends
// normally, including an approach from behind the post. A longer detour
// or a missing link falls through to the ordinary walking graph.
static bool followLane(const Game *g, GuidePath *t, Point at, Point to) {
    if (g->p.area != FIELD || !g->viaSign || !guidedTravel(g))
        return false;
    const Finger *arm = itinerary(g->viaSign, placeIndex(g));
    if (!arm)
        return false;
    const Point *lane = arm->path;
    float best = 7.5f;
    Point join = {0};
    int first = 0;
    for (int i = 1; i < arm->count; i++) {
        Point a = lane[i - 1], b = lane[i];
        float dx = b.x - a.x, dz = b.z - a.z;
        float part = clamp(((at.x - a.x) * dx + (at.z - a.z) * dz) / (dx * dx + dz * dz), 0, 1);
        Point near = {a.x + dx * part, a.z + dz * part};
        float d = gap(at, near);
        if (d <= best) {
            best = d;
            first = i;
            join = near;
        }
    }
    if (!first || (first == arm->count - 1 && gap(at, to) < gap(lane[first], to)))
        return false;
    GuidePath finish;
    if (!plan(g, &finish, lane[arm->count - 1], to) || !plan(g, t, at, join))
        return false;
    if (t->count + arm->count - first + finish.count > COUNT(t->bends))
        return false;
    // Avoid a redundant first step back to our feet after a reload.
    if (gap(at, join) < .22f && footLine(FIELD, at, lane[first], .49f))
        t->count = 0;
    for (int k = first; k < arm->count; k++) {
        if (t->count && gap(t->bends[t->count - 1], lane[k]) < .07f)
            continue;
        t->bends[t->count++] = lane[k];
    }
    for (int k = 0; k < finish.count; k++) {
        if (t->count && gap(t->bends[t->count - 1], finish.bends[k]) < .07f)
            continue;
        t->bends[t->count++] = finish.bends[k];
    }
    t->byRoad = true;
    t->goal = to;
    t->explored += finish.explored;
    return t->count > 0;
}

// The vents are safe to walk through, but the coal is not. Add a bend
// on either side of each live blast while carrying it. Use the ordinary
// plan for the approach in case the forge is between us and the gap.
static bool leadCoal(const Game *g, GuidePath *t, Point at, Point to) {
    static const Point path[] = {
        {-5.6f, -2.9f}, {-5.6f, 1.26f}, {5.6f, 3.34f}, {5.6f, 7.71f}, {6, 10.27f}};
    int first = at.z < -1.65f ? 0 : at.z < -.35f ? 1 : at.z < 4.85f ? 2 : at.z < 6.15f ? 3 : 4;
    if (!plan(g, t, at, path[first]) || t->count + COUNT(path) - first - 1 > COUNT(t->bends))
        return false;
    for (int i = first + 1; i < COUNT(path); i++)
        t->bends[t->count++] = path[i];
    t->goal = to;
    return true;
}
bool guideTurn(Game *g, Point *next, float *remaining) {
    GuidePath *t = &g->guide;
    const Save *p = &g->p;
    Point to, at = {p->x, p->z};
    if (!destination(g, &to)) {
        t->found = false;
        t->count = t->planned = 0;
        return false;
    }
    int site = goal(g)->site;
    bool air = g->gait.gliding || g->gait.over || p->area == KITE_SEA;
    // Once in sight, point across the water or up at the balloon.
    bool watching = site == SPY_TARGET && spyPin(g) >= 0 &&
                    gap(at, to) < (outings[spyPin(g)].high > 0 ? 90 : 13);
    bool special = watching || air || runningCourse(p->riding) || site == COACH_TARGET ||
                   (site == PETAL_TARGET && (onLily(p) || g->y > 0)) ||
                   (site == SIGNAL_TARGET && onDisk(p));
    if (special) {
        t->found = false;
        t->count = t->planned = 0;
        *next = to;
        *remaining = gap(at, to);
        return true;
    }
    bool rebuild = t->area != p->area || t->pin != g->pin || t->site != site ||
                   (!t->count && !t->planned) || t->riding != (p->riding != 0) ||
                   gap(t->goal, to) > (gap(at, to) > 20 ? 3 : .84f);
    if (!rebuild && gap(t->checked, at) > .37f) {
        t->checked = at;
        if (!t->found)
            rebuild = gap(t->start, at) > 1;
        else {
            Point aim = t->bends[t->next];
            float d = gap(at, aim), ahead = d > 3 ? 3 / d : 1; // Something may have come down since
            Point soon = {at.x + (aim.x - at.x) * ahead, at.z + (aim.z - at.z) * ahead};
            rebuild = offTrack(t->start, aim, at) > 2.42f ||
                      !gradeLine(p->area, at, aim, p->riding ? .49f : .32f, true) ||
                      (t->mindful && t->next + 1 < t->count && !openLine(g, at, soon, berth(p) - .06f));
        }
    }
    bool windy =
        p->area == EMBER_RISE && g->vault.coal && site == RISE_WICK && !(p->skyworks & STORED_WIND);
    if (rebuild)
        t->found =
            (windy && leadCoal(g, t, at, to)) || followLane(g, t, at, to) || plan(g, t, at, to);
    if (!t->found) {
        if (!waypoint(g, next))
            return false;
        *remaining = gap(at, *next);
        // In a tight corner that isn't on the map. Lead them out of it
        Point out;
        if (!outside(p->area) && p->area != STARLESS && p->area != LEDGER && nextStep(p->area, at, *next, .32f, &out))
            *next = out;
        return true;
    }
    while (t->next + 1 < t->count && gap(at, t->bends[t->next]) < (windy ? .62f : 1.4f) &&
           (!t->mindful || gap(at, t->bends[t->next]) < .2f || openUpTo(g, at, t->bends[t->next + 1], berth(p) - .06f)) &&
           // A galloping rider can step a fraction beyond a sharp turn.
           // Accept a downhill join instead of pointing back at their feet.
           gradeLine(p->area, at, t->bends[t->next + 1], p->riding ? .54f : .404f,
                     gap(at, t->bends[t->next]) < .55f)) {
        t->start = at;
        t->next++;
    }
    *next = t->bends[t->next];
    *remaining = gap(at, *next);
    for (int i = t->next + 1; i < t->count; i++)
        *remaining += gap(t->bends[i - 1], t->bends[i]);
    // The map leaves out a gap that's only just wide enough, like the one to the
    // cottage's back door. Once there's a straight way in, don't call them back
    const float body = p->riding ? .49f : .32f;
    bool straightIn = gap(at, to) < 4.5f && gap(t->bends[t->count - 1], to) > .78f && withinReach(p, at, to) &&
                      (!t->mindful || openUpTo(g, at, to, body - .02f));
    if (straightIn || (t->next + 1 == t->count && *remaining < .78f)) {
        *next = to;
        *remaining = gap(at, to);
    }
    if (t->next + 1 < t->count && gap(at, *next) < 2.4f && taken(g, *next))
        *next = t->bends[t->next + 1]; // On to the one after, past them
    passResident(g,at,next,remaining);
    return true;
}
