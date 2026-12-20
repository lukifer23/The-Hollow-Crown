#include <stdlib.h>
#include "footpaths.h"
#include "footpaths.inc"

// Sparse weighted A*. The budget is per search, independent of the size
// of the world. Only the trail of turns survives a request.
enum { VISITS = 12288, HASH = 32768 };
typedef struct {
    uint16_t x, z, via, slot;
    int cost, rank;
} Node;
typedef struct {
    Node nodes[VISITS + 1];
    uint16_t table[HASH], heap[VISITS + 1];
    int used, count;
} Search;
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
static void offer(Search *s, int i, int parent, int cost, int u, int v) {
    Node *n = &s->nodes[i];
    if (n->cost <= cost || (n->cost < INT32_MAX && !n->slot))
        return;
    int dx = abs(u - n->x), dz = abs(v - n->z);
    n->cost = cost;
    n->via = parent;
    n->rank = cost + 12 * (dx > dz ? dx : dz) + 5 * (dx > dz ? dz : dx);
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

static int route(Search *s, Footmap m, int x, int z, int u, int v) {
    s->count = s->used = 0;
    memset(s->table, 0, sizeof s->table);
    offer(s, nodeFor(s, x, z), 0, 0, u, v);
    while (s->count) {
        int i = take(s);
        Node n = s->nodes[i];
        if (n.x == u && n.z == v)
            return i;
        unsigned exits = mask(m, n.x, n.z);
        for (int d = 0; d < 8; d++) {
            if (!(exits & (1u << d)))
                continue;
            int child = nodeFor(s, n.x + stepX[d], n.z + stepZ[d]);
            if (!child)
                return 0;
            offer(s, child, i, n.cost + (d % 2 ? 14 : 10), u, v);
        }
    }
    return 0;
}

static float gap(Point a, Point b) {
    return dist(a.x - b.x, a.z - b.z);
}
static bool joinPath(const Game *g, Point point, Point other, bool start, int *u, int *v,
                     bool downhill) {
    const Save *p = &g->p;
    Footmap m = maps[p->area];
    int x = roundf(point.x * m.scale) - m.x, z = roundf(point.z * m.scale) - m.z;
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
                if (start && !gradeLine(p->area, point, a, p->riding ? .49f : .32f, downhill))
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
static bool anchor(const Game *g, Point p, Point other, bool start, int *u, int *v) {
    if (joinPath(g, p, other, start, u, v, false))
        return true;
    return start && g->p.area == FIELD && joinPath(g, p, other, start, u, v, true);
}

// Keep the centres of traversable edges until a full, wider line of
// sight is available. This lets the needle turn early around corners.
static bool linkLeg(GuidePath *t, Point from, int x, int z, int u, int v);
static bool valleyLeg(GuidePath *t, Point from, Point to, int x, int z, int u, int v);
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
static bool plan(const Game *g, GuidePath *t, Point from, Point to) {
    const Save *p = &g->p;
    t->start = from;
    t->checked = from;
    t->goal = to;
    t->area = p->area;
    t->riding = p->riding != 0;
    t->site = goal(g)->site;
    t->pin = g->pin;
    t->planned = g->tick;
    t->explored = t->next = t->count = 0;
    if (gap(from, to) < 24 && footLine(p->area, from, to, .59f)) {
        t->bends[t->count++] = to;
        return true;
    }
    int x = 0, z = 0, u = 0, v = 0;
    if (!anchor(g, from, to, true, &x, &z) || !anchor(g, to, from, false, &u, &v))
        return false;
    // The lamp steps join the two southern surveys on a narrow spur.
    // Break long trips here so the coast and uplands can share one open set.
    if (p->area == FIELD &&
        ((from.z > -445 && to.z < REACH_EDGE) || (to.z > -445 && from.z < REACH_EDGE))) {
        Point pass = {-3, -475};
        int bx = (int)pass.x - maps[FIELD].x, bz = (int)pass.z - maps[FIELD].z;
        return valleyLeg(t, from, pass, x, z, bx, bz) && valleyLeg(t, pass, to, bx, bz, u, v);
    }
    return valleyLeg(t, from, to, x, z, u, v);
}

static bool valleyLeg(GuidePath *t, Point from, Point to, int x, int z, int u, int v) {
    // Greywater divides the region all the way to the boundary. The two
    // approaches can be solved independently with the same bounded workspace.
    if (t->area == FIELD && (from.z - greyZ(from.x)) * (to.z - greyZ(to.x)) < 0) {
        float best = 1e6f;
        int bx = 0, bz = 0;
        for (int i = 0; i < nCrossings; i++) {
            Point a = {crossings[i], roundf(greyZ(crossings[i]))};
            float cost = gap(from, a) + gap(to, a);
            if (cost < best) {
                best = cost;
                bx = (int)a.x - maps[FIELD].x;
                bz = (int)a.z - maps[FIELD].z;
            }
        }
        if (!linkLeg(t, from, x, z, bx, bz))
            return false;
        from = spot(maps[FIELD], bx, bz);
        x = bx;
        z = bz;
    }
    // To climb onto the west headland from the cut, choose one of the
    // two shoulders of the cliff. Searching straight into its 60 m face
    // can exhaust the entire open set long before either pass is reached.
    if (t->area == FIELD) {
        Point a = spot(maps[FIELD], x, z), b = spot(maps[FIELD], u, v);
        if (a.x > b.x) {
            Point tmp = a;
            a = b;
            b = tmp;
        }
        if (a.x < -34 && b.x > -32 && a.z < -265 && a.z > -402 && b.z < -245 &&
            surface(FIELD, a.x, a.z) > 24) {
            Point north = {-45, -265}, south = {-58, -402};
            Point pass =
                gap(a, north) + gap(b, north) <= gap(a, south) + gap(b, south) ? north : south;
            int bx = (int)pass.x - maps[FIELD].x, bz = (int)pass.z - maps[FIELD].z;
            if (!linkLeg(t, from, x, z, bx, bz))
                return false;
            from = pass;
            x = bx;
            z = bz;
        }
    }
    return linkLeg(t, from, x, z, u, v);
}
// A shortcut crosses a sequence of unit squares. Use the wider baked
// edges on their perimeter. For a cardinal or diagonal line follow
// exactly the certified edges. The immediate step also uses live collision.
static bool corridor(Footmap m, Node a, Node b) {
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

static bool linkLeg(GuidePath *t, Point from, int x, int z, int u, int v) {
    Footmap m = maps[t->area];
    Search s;
    int last = route(&s, m, x, z, u, v);
    if (s.used > t->explored)
        t->explored = s.used;
    // A flag can be on a narrow shelf approachable only from behind.
    // The compiled edges are reciprocal. Start inside the shelf on a
    // bounded retry and use the exact same storage and smoothing pass.
    bool reverse = !last && t->area == FIELD;
    if (reverse) {
        last = route(&s, m, u, v, x, z);
        if (s.used > t->explored)
            t->explored = s.used;
    }
    if (!last)
        return false;
    // The open set is no longer needed. Reuse its storage in reverse.
    int n = 0;
    for (int l = last; l; l = s.nodes[l].via)
        s.heap[n++] = l;
    if (reverse)
        for (int i = 0; i < n / 2; i++) {
            uint16_t tmp = s.heap[i];
            s.heap[i] = s.heap[n - 1 - i];
            s.heap[n - 1 - i] = tmp;
        }
    Node prev = s.nodes[s.heap[n - 1]];
    if (gap(spot(m, prev.x, prev.z), from) > .05f && t->count < COUNT(t->bends))
        t->bends[t->count++] = spot(m, prev.x, prev.z);
    while (n > 0) {
        int edge = n - 1, skip = 1;
        Point target = spot(m, s.nodes[s.heap[edge]].x, s.nodes[s.heap[edge]].z);
        while (edge > 0) {
            int k = edge > skip ? edge - skip : 0;
            Node b = s.nodes[s.heap[k]];
            Point ahead = spot(m, b.x, b.z);
            if (!corridor(m, prev, b)) {
                if (skip == 1)
                    break;
                skip = 1;
                continue;
            }
            target = ahead;
            edge = k;
            if (skip < 8)
                skip *= 2;
        }
        // On a steep face a line between two certified headings can
        // climb faster than either. Recheck the final shortcut against the
        // actual triangles and shorten it toward the first proven edge.
        if (t->area == FIELD) {
            Point a = spot(m, prev.x, prev.z);
            while (edge + 1 < n && !footLine(FIELD, a, target, .49f)) {
                edge += (n - edge) / 2;
                Node b = s.nodes[s.heap[edge]];
                target = spot(m, b.x, b.z);
            }
        }
        // On long trips through several passes, fold consecutive short
        // kinks only when the combined segment has extra riding clearance.
        if (t->count >= 2 && t->area == FIELD && t->count >= COUNT(t->bends) / 2 &&
            gap(t->bends[t->count - 2], target) < 36 &&
            footLine(FIELD, t->bends[t->count - 2], target, .56f)) {
            t->bends[t->count - 1] = target;
        } else {
            if (t->count == COUNT(t->bends))
                return false;
            t->bends[t->count++] = target;
        }
        prev = s.nodes[s.heap[edge]];
        n = edge;
    }
    return true;
}

void previewTrail(const Game *g, GuidePath *trail, Point to) {
    trail->found = plan(g, trail, (Point){g->p.x, g->p.z}, to);
}
static float offTrack(Point a, Point b, Point p) {
    float dx = b.x - a.x, dz = b.z - a.z;
    float t = clamp(((p.x - a.x) * dx + (p.z - a.z) * dz) / (dx * dx + dz * dz + .0001f), 0, 1);
    return gap(p, (Point){a.x + t * dx, a.z + t * dz});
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
    for (int i = 0; i < RESIDENTS; ++i) {
        int id = actorSite(i);
        if (id == g->guide.site)
            continue;
        Site s = liveSite(g,id);
        if (s.area != p->area || fabsf(s.x-at.x) >= near || fabsf(s.z-at.z) >= near)
            continue;
        Point pos = {s.x,s.z};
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
    bool special = air || runningCourse(p->riding) || p->area == LEDGER || site == COACH_TARGET ||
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
            rebuild = offTrack(t->start, aim, at) > 2.42f ||
                      !gradeLine(p->area, at, aim, p->riding ? .49f : .32f, true);
        }
    }
    if (rebuild)
        t->found = plan(g, t, at, to);
    if (!t->found) {
        if (!waypoint(g, next))
            return false;
        *remaining = gap(at, *next);
        return true;
    }
    while (t->next + 1 < t->count && gap(at, t->bends[t->next]) < 1.4f &&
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
    if (t->next + 1 == t->count && *remaining < .78f) {
        *next = to;
        *remaining = gap(at, to);
    }
    passResident(g,at,next,remaining);
    return true;
}
