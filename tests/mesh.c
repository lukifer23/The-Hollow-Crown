#ifdef NDEBUG
#undef NDEBUG
#endif
#include "fieldmesh.h"
#include "horizon.h"
#if defined(DF_IOS_PORT)
#include "DFShepherd.h"
#endif
#include <assert.h>
#include <stdlib.h>

// Every inside edge must have another face going the opposite way.
// Adjacent distant pages need identical breakpoints. A near page
// always forces two-metre intervals in its distant neighbor.
typedef struct {
    unsigned starts[4];
} Seams;
static float slack = .15001f; // Metres, and more from far away
static Seams inspectSurface(int x, int z, int count, bool near, unsigned neighbors) {
    Seams seams = {0};
    static signed char edges[289][289];
    int unmatched = 0;
    int total = 0;
    unsigned edge[4] = {0};
    assert(count > 0 && count % 3 == 0);
    for (int k = 0; k < count; k += 3) {
        const Vertex *v = verts + k;
        float twiceArea =
            (v[1].x - v[0].x) * (v[2].z - v[0].z) - (v[1].z - v[0].z) * (v[2].x - v[0].x);
        assert(twiceArea > 0 && twiceArea == floorf(twiceArea));
        total += (int)twiceArea;
        if (near) {
            float px = (v[0].x + v[1].x + 2 * v[2].x) * .25f,
                  pz = (v[0].z + v[1].z + 2 * v[2].z) * .25f;
            assert(fabsf(ground(px, pz) - (v[0].y + v[1].y + 2 * v[2].y) * .25f) < .0001f);
        }
        for (int n = 0; n < 3; n++) {
            Vertex a = v[n], b = v[(n + 1) % 3];
            assert(a.x >= x && a.x <= x + FIELD_CELL && a.z >= z && a.z <= z + FIELD_CELL);
            assert(ground(a.x, a.z) == a.y);
            int side = -1, segment = -1;
            if (a.x == b.x && (a.x == x || a.x == x + FIELD_CELL)) {
                side = a.x == x ? 0 : 1;
                segment = (int)(fminf(a.z, b.z) - z) / 2;
            } else if (a.z == b.z && (a.z == z || a.z == z + FIELD_CELL)) {
                side = a.z == z ? 2 : 3;
                segment = (int)(fminf(a.x, b.x) - x) / 2;
            }
            if (side >= 0) {
                assert(segment >= 0 && segment < 16);
                int n = (int)(fabsf(a.x - b.x) + fabsf(a.z - b.z)) / 2;
                assert(n == 1 || n == 4);
                assert(segment + n <= 16);
                if (near || (neighbors & (unsigned[]){WEST, EAST, SOUTH, NORTH}[side]))
                    assert(n == 1);
                unsigned bits = ((1u << n) - 1) << segment;
                assert(!(edge[side] & bits));
                edge[side] |= bits;
                seams.starts[side] |= 1u << segment;
                for (int i = 1; i < n; i++) {
                    float f = i / (float)n;
                    assert(fabsf(ground(a.x + f * (b.x - a.x), a.z + f * (b.z - a.z)) -
                                 (a.y + f * (b.y - a.y))) <= slack);
                }
            } else {
                int u = (int)(a.x - x + 17 * (a.z - z)) / 2,
                    v = (int)(b.x - x + 17 * (b.z - z)) / 2;
                assert(u >= 0 && u < 289 && v >= 0 && v < 289 && u != v);
                assert(!edges[u][v]);
                if (edges[v][u]) {
                    edges[v][u] = 0;
                    unmatched--;
                } else {
                    edges[u][v] = 1;
                    unmatched++;
                }
            }
        }
    }
    assert(total == FIELD_CELL * FIELD_CELL * 2);
    for (int k = 0; k < 4; k++)
        assert(edge[k] == 0xffff);
    assert(!unmatched);
    return seams;
}

static void cameras(void) {
    V pos = {-104, 51, 48};
    Bounds empty = measure(NULL, 0);
    for (int i = 0; i < 192; ++i) {
        float a = 2 * PI * i / 192, b = 1.23f * sinf(7 * a), s = sinf(a), c = cosf(a), sp = sinf(b),
              cp = cosf(b);
        float scale = i % 2 ? .792f : 1.143f;
        Frustum f = landscapeLens(a, b, scale, pos);
        assert(!inFrustum(&f, &empty));
        for (int d = 1; d <= 301; d += 30)
            for (int k = -2; k <= 2; ++k)
                for (int m = -2; m <= 2; ++m) {
                    float horizontal = k * d / (scale * 1.36f),
                          vertical = m * d / (scale * 1.8133f);
                    float along = d * cp + vertical * sp;
                    Vertex point = {.x = pos.x + s * along + c * horizontal,
                                    .y = pos.y + vertical * cp - d * sp,
                                    .z = pos.z + c * along - s * horizontal};
                    Bounds box = measure(&point, 1);
                    assert(inFrustum(&f, &box) == (abs(k) <= 1 && abs(m) <= 1));
                }
    }
}

static void walls(void) {
    // Look at the front of the southwestern house. A box behind it is
    // hidden. The same box must show the instant any corner sticks out.
    V from = {-9, 2, -18};
    Frustum f = landscapeLens(0, 0, 1, from);
    assert(f.walls > 0);
    Frustum other = openLens(0, 0, 1, from);
    assert(!other.walls);
    Bounds behind = {{-10, 0, -3}, {-8, 3, 1}};
    assert(inFrustum(&other, &behind));
    Frustum open = f;
    open.walls = 0;
    assert(inFrustum(&open, &behind) && !inFrustum(&f, &behind));
    Bounds roof = behind;
    roof.hi.y = 10;
    assert(inFrustum(&f, &roof));
    Bounds edge = behind;
    edge.hi.x = 1;
    assert(inFrustum(&f, &edge));
    Bounds front = {{-11, 1, -16}, {-7, 3, -14}};
    assert(inFrustum(&f, &front));
    f = landscapeLens(PI * .5f, 0, .792f, (V){-18, 2, -10});
    Bounds opposite = {{-4, 0, -11}, {-2, 3, -9}};
    assert(!inFrustum(&f, &opposite));
    opposite.lo.z = -20;
    assert(inFrustum(&f, &opposite));
}

// The cloth down the middle of Iris's wagon hides what's behind it from
// both sides. Not over the roof, past the wheels or under the boards.
static void wagon(void) {
    float y = ground(WAGON_X, WAGON_Z);
    for (int side = -1; side <= 1; side += 2) {
        V from = {WAGON_X, y + 1.9f, WAGON_Z - side * 5};
        Frustum f = landscapeLens(side > 0 ? 0 : PI, 0, 1, from), open = f;
        open.walls = 0;
        Bounds b = {{WAGON_X - 1, y + 1.4f, WAGON_Z + side * 3 - .5f}, {WAGON_X + 1, y + 2.6f, WAGON_Z + side * 3 + .5f}};
        assert(inFrustum(&open, &b) && !inFrustum(&f, &b));
        for (int k = 0; k < 4; k++) {
            Bounds out = b;
            if (k == 0)
                out.hi.y = y + 5;
            else if (k == 1)
                out.lo.y = y - 1.2f;
            else if (k == 2)
                out.lo.x = WAGON_X - 4;
            else
                out.hi.x = WAGON_X + 4;
            assert(inFrustum(&f, &out));
        }
        Bounds near = {{WAGON_X - 1, y + 1.4f, WAGON_Z - side * 2 - .5f}, {WAGON_X + 1, y + 2.6f, WAGON_Z - side * 2 + .5f}};
        assert(inFrustum(&f, &near));
    }
}

// A rejected box cannot peek over either mesh. Walk the corners and
// middle of each top edge at grid crossings independently of the test.
static bool blocked(V e, V p) {
    for (int axis = 0; axis < 2; axis++) {
        float a = axis ? e.x : e.z, b = axis ? p.x : p.z;
        if (a == b)
            continue;
        for (int k = (int)ceilf(fminf(a, b) / 8) * 8; k < fmaxf(a, b); k += 8) {
            float t = (k - a) / (b - a);
            float u = axis ? e.z + t * (p.z - e.z) : e.x + t * (p.x - e.x);
            int v = floorf(u / 8) * 8;
            float l = ground(axis ? k : v, axis ? v : k);
            float h = ground(axis ? k : v + 8, axis ? v + 8 : k);
            float coarse = l + (h - l) * ((u - v) / 8);
            float close = ground(axis ? k : u, axis ? u : k);
            if (e.y + t * (p.y - e.y) < fminf(coarse, close))
                return true;
        }
    }
    return false;
}

static void ridges(void) {
    buildRidges();
    int hits = 0, clear = 0;
    for (int i = -173; i < 181; i += 67)
        for (int j = -727; j < 205; j += 69) {
            if (!inCountry(i, j, 1))
                continue;
            V eye = {i, ground(i, j) + 2, j};
            Frustum f = landscapeLens(0, 0, 1, eye);
            frameRidges(&f);
            frameRidges(&f);
            for (int x = -204; x <= 205; x += 31)
                for (int z = -725; z <= 236; z += 33) {
                    float h = ground(x, z);
                    Bounds b = {{x - 4, h - 1, z - 4}, {x + 4, h + 4, z + 4}};
                    if (!behindRidge(&f, &b)) {
                        clear++;
                        continue;
                    }
                    hits++;
                    for (int dx = -4; dx <= 4; dx += 4)
                        for (int dz = -4; dz <= 4; dz += 4)
                            assert(blocked(eye, (V){x + dx, b.hi.y, z + dz}));
                    b.hi.y = 2500;
                    assert(!behindRidge(&f, &b));
                }
            f.eye.y -= 1.5f;
            frameRidges(&f);
            for (int k = 0; k < 4; k++)
                assert(!f.sector[k].count);
        }
    assert(hits > 500 && clear > 500);
    printf("PASS ridges screen %d boxes behind both terrain meshes, %d visible\n", hits, clear);
}

#if defined(DF_IOS_PORT)
static bool sameTip(Vertex a, Vertex b) {
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// The two arrival views look along the x axis. A loose feather
// across that path can look like a spike through the traveler.
static void perchClearance(void) {
    V saved = eye;
    for (int high = 0; high < 2; high++) {
        const Site *s = sites + (high ? HIGH_CALL : LOW_CALL);
        V center = {s->x, ground(s->x, s->z), s->z};
        for (int near = 0; near < 2; near++) {
            eye = center;
            eye.x -= near ? 4 : 19;
            float lane = 3, deepest = 0, highest = 0;
            int peak = 0, bad = 0;
            for (int i = 0; i < 256; i++) {
                nv = 0;
                dfPerchQuills(center, .137f * i, high);
                assert(nv > 0 && nv % 24 == 0);
                int n = nv / 8;
                if (nv / 3 > peak) peak = nv / 3;
                for (int k = 0; k < 8; k++) {
                    float anchor = 1;
                    for (int j = 0; j < n; j++) {
                        Vertex p = verts[n*k + j];
                        float h = p.y - ground(p.x, p.z);
                        assert(isfinite(h) && fabsf(p.x - s->x) < 4 && fabsf(p.z - s->z) < 4);
                        lane = fminf(lane, fabsf(p.z - s->z));
                        deepest = fminf(deepest, h);
                        highest = fmaxf(highest, h);
                        anchor = fminf(anchor, fabsf(h));
                        if (!(j % 3)) {
                            Vertex b = verts[n*k + j+1], c = verts[n*k + j+2];
                            if (sameTip(p, b) || sameTip(p, c) || sameTip(b, c)) bad++;
                        }
                    }
                    assert(anchor < .03f);
                }
            }
            assert(lane > 1.05f && deepest > -.012f && highest < .5f && highest > .3f);
            assert(!bad && peak <= (near ? 768 : 128));
            printf("PASS %s perch %s, lane %.4f m, height %.4f to %.4f m, %d faces, %d collapsed\n",
                   high ? "High" : "Low", near ? "near" : "far", lane, deepest, highest, peak, bad);
        }
    }
    nv = 0;
    eye = saved;
}

// Through the lookout frame the two towers can be in different
// streaming cells. The five panes on each dial include one bite
// missing at lower right. Keep that clue at both distances.
static void watchLandmarks(void) {
    for (int small = 0; small < 2; small++) {
        int dials = 0, banners = 0;
        for (int i = 0; i < nWorks; i++) {
            const WatchWork *w = watchWorks + i;
            bool hall = w->kind == WARD_HALL;
            if (!hall && w->kind != WARD_ARCH && w->kind != WARD_BEACON) continue;
            nv = 0;
            watchPage(blockX(w->x), blockZ(w->z), small);
            if (w->kind == WARD_BEACON) {
                bool cloth = false;
                for (int j = 0; j < nv; j++) {
                    Vertex p = verts[j];
                    if (p.x < w->x-w->w && fabsf(p.z-w->z) <= 1.2f &&
                        p.y > COURT_Y+7 && p.y < COURT_Y+18 && p.r > 2*p.g)
                        cloth = true;
                }
                assert(cloth);
                ++banners;
                continue;
            }
            float radius = hall ? 4.23f : 1.86f;
            float y = COURT_Y + (hall ? 12 : w->h+.26f);
            int whole = 0, bitten = 0;
            for (int k = 0; k < 5; k++) {
                float angle = 2*PI*k/5;
                float cy = y+.526f*radius*cosf(angle), cz = w->z+.526f*radius*sinf(angle);
                int pieces = 0;
                bool missing = false;
                for (int j = 0; j < nv; j += 3) {
                    const Vertex *v = verts+j;
                    if (v->r!=255 || v->g!=222 || v->b!=134 ||
                        fabsf(v->y-cy)>.001f || fabsf(v->z-cz)>.001f) continue;
                    ++pieces;
                    for (int n = 1; n <= 2; n++) {
                        float r = dist(v[n].y-cy, v[n].z-cz)/radius;
                        assert(r>.02f && r<.2f);
                        if (r<.10f) missing = true;
                    }
                }
                assert(pieces>=8 && missing==(k==3));
                if (missing) ++bitten;
                else ++whole;
            }
            assert(whole==4 && bitten==1);
            ++dials;
        }
        assert(banners==2 && dials==2);
    }
    nv = 0;
    puts("PASS both Last Watch banners and both five-sun clues at two distances");
}

// Count directed edges on the actual painted triangles. A chord
// skipping a folded tip can reveal the sky through a distant crown.
static int closedLeaves(int count) {
    int edges = 0;
    for (int i = 0; i < count; ++i) {
        if (verts[i].a != DFLeaves) continue;
        Vertex a = verts[i], b = verts[i - i%3 + (i+1)%3];
        assert(b.a == DFLeaves && !sameTip(a, b));
        int reversed = 0;
        for (int j = 0; j < count; ++j)
            if (verts[j].a == DFLeaves && sameTip(b, verts[j]) &&
                sameTip(a, verts[j - j%3 + (j+1)%3]))
                ++reversed;
        assert(reversed == 1);
        ++edges;
    }
    assert(edges > 0);
    return edges;
}

static bool broad(Tree t) {
    return t.kind == TREE_AMBER_TREE || t.kind == TREE_ASH || t.kind == TREE_BIRCH ||
           t.kind == TREE_APPLE_TREE || t.kind == TREE_PLUM;
}

// Rebuild the actual row order, including the separate stem ranges.
// The upload contains the unique vertices followed by native uint16
// indices. Check what the GPU will see, even at odd span starts.
static void treeRows(void) {
    uint16_t *indices = malloc(COUNT(verts)/2 * sizeof *indices);
    assert(indices);
    int rows = 0, smaller = 0, bytes = 0, packed = 0, odd = 0, offsets = 0;
    nv = 0;
    assert(!dfPackTreeRow(indices));
    tri((V){0,0,0}, (V){1,0,0}, (V){0,0,1}, 0xa48532);
    Vertex face[3];
    memcpy(face, verts, sizeof face);
    assert(!dfPackTreeRow(indices) && !memcmp(face, verts, sizeof face));
    for (int n = 0; n < SHEETS; ++n) {
        const Sheet *map = landscape + n;
        for (int row = 0; row < map->side; ++row) {
            nv = 0;
            for (int stems = 0; stems < 2; ++stems)
                for (int col = 0; col < map->side; ++col) {
                    int first = nv;
                    int i = map->left + col, j = map->bottom + row;
                    if (stems) trunks(i, j);
                    else silhouette(i, j);
                    if (nv > first) {
                        odd += first & 1;
                        ++offsets;
                    }
                }
            snowCaps(0);
            int full = nv * sizeof *verts;
            int kept = dfPackTreeRow(indices);
            ++rows;
            bytes += full;
            if (!kept) {
                packed += full;
                continue;
            }
            ++smaller;
            Vertex *out = verts + nv;
            int used = kept * sizeof *out + nv * sizeof *indices;
            assert(used < full && nv <= COUNT(verts)/2);
            packed += used;
            assert(!memcmp(out + kept, indices, nv * sizeof *indices));
            for (int k = 0; k < nv; ++k) {
                assert(indices[k] < kept);
                assert(!memcmp(out + indices[k], verts + k, sizeof *out));
            }
        }
    }
    assert(smaller > 0 && packed < bytes);
    nv = COUNT(verts)/2 + 3;
    assert(!dfPackTreeRow(indices));
    nv = 0;
    free(indices);
    printf("PASS %d of %d tree rows packed, %d to %d bytes, %d of %d odd span starts\n",
           smaller, rows, bytes, packed, odd, offsets);
}

static void treetops(void) {
    int trees = 0, edges = 0, distant = 0;
    const Grove *field = grove(FIELD);
    for (int n = 0; n < SHEETS; ++n) {
        const Sheet *sheet = landscape + n;
        for (int j = sheet->bottom; j < sheet->bottom + sheet->side; ++j)
            for (int i = sheet->left; i < sheet->left + sheet->side; ++i) {
                bool village = villageBlock(i, j);
                for (int k = 0; k < (village ? field->count : 64); ++k) {
                    Tree tree;
                    if (village) {
                        tree = field->trees[k];
                        if (blockX(tree.x) != i || blockZ(tree.z) != j) continue;
                    } else if (!plantedTree(i, j, k, &tree)) continue;
                    nv = 0;
                    middleTree(tree, village);
                    int count = nv;
                    dfHorizonTree(tree, true);
                    dfHorizonTree(tree, false);
                    assert(count > 0 && nv == 2*count);
                    assert(!memcmp(verts, verts+count, count * sizeof *verts));
                    if (broad(tree)) edges += closedLeaves(count);
                    ++trees;
                }
            }
    }
    for (int area = 0; area < AREAS; ++area) {
        if (area == FIELD || !outside(area)) continue;
        const Grove *v = grove(area);
        for (int k = 0; k < v->count; ++k) {
            Tree t = v->trees[k];
            if (!broad(t)) continue;
            nv = 0;
            farTree(t, countryGround(area,t.x,t.z), area);
            edges += closedLeaves(nv);
            ++distant;
        }
    }
    assert(trees && distant);
    nv = 0;
    printf("PASS %d matching field trees and rocks, %d distant broadleaf trees, "
           "%d directed leaf edges paired\n", trees, distant, edges);
}
#endif

#if defined(DF_IOS_PORT)
// Sample the actual resident triangles at each trunk centre, not just
// the 2 m source heights. The largest misses are inside the 8 m squares.
static float floorUnder(const Vertex *v, int count, float x, float z) {
    for (int k = 0; k < count; k += 3) {
        Vertex a = v[k], b = v[k+1], c = v[k+2];
        float u = x-a.x, w = z-a.z;
        float det = (b.x-a.x)*(c.z-a.z) - (b.z-a.z)*(c.x-a.x);
        float s = u*(c.z-a.z) - w*(c.x-a.x);
        float t = w*(b.x-a.x) - u*(b.z-a.z);
        if (s >= 0 && t >= 0 && s+t <= det)
            return a.y + ((b.y-a.y)*s + (c.y-a.y)*t)/det;
    }
    assert(!"root outside the page");
    return 0;
}
typedef struct {
    int trees, boulders, exposed, buried, triangles, peak;
    float below, above, stoneError;
} Footing;
static void watchFooting(Footing *f, int i, int j, int count) {
    f->triangles += count/3;
    if (count/3 > f->peak) f->peak = count/3;
    for (int slot = 0; slot < 64; slot++) {
        Tree t;
        if (!plantedTree(i, j, slot, &t)) continue;
        float gap = ground(t.x, t.z) - floorUnder(verts, count, t.x, t.z);
        if (t.kind == TREE_BOULDER) {
            f->boulders++;
            f->stoneError = fmaxf(f->stoneError, fabsf(gap));
            continue;
        }
        f->trees++;
        if (gap > .61f) f->exposed++;
        if (gap < -.61f) f->buried++;
        f->above = fmaxf(f->above,gap);
        f->below = fmaxf(f->below,-gap);
    }
}

// Reconstruct the normal from the playable height surface independently.
// Duplicated corners (including the distant joins) must agree to the byte.
enum { WATCH_DIM = SOUTH_SIDE * FIELD_CELL / 2 + 1 };
typedef struct {
    unsigned short seen[WATCH_DIM][WATCH_DIM];
    int unique, steep;
} WatchCheck;
static void inspectWatch(WatchCheck *check, const Vertex *data, int count, int sheet) {
    enum { west = COUNTRY_SIDE * FIELD_CELL, low = HEART_Z + PASS_ROW * FIELD_CELL,
           side = WATCH_DIM };
    for (int k = 0; k < count; k++) {
        Vertex v = data[k];
        if (sheet != PASS_SHEET) {
            assert(v.r == v.g && v.r == v.b);
            continue;
        }
        int x = (int)v.x, z = (int)v.z;
        int i = (x - west) / 2, j = (z - low) / 2;
        assert(i >= 0 && i < side && j >= 0 && j < side);
        assert(west + i * 2 == v.x && low + j * 2 == v.z && v.r >= 160 && v.a == 255);
        unsigned short packed = (unsigned short)(v.g * 256 + v.b);
        if (check->seen[i][j]) {
            assert(check->seen[i][j] == packed);
            continue;
        }
        int a = i ? x - 2 : x, b = i + 1 < side ? x + 2 : x;
        int c = j ? z - 2 : z, d = j + 1 < side ? z + 2 : z;
        float dx = (ground(b, z) - ground(a, z)) / (b - a);
        float dz = (ground(x, d) - ground(x, c)) / (d - c);
        float len = sqrtf(1 + dx * dx + dz * dz);
        assert(fabsf(v.g - 128 + 127 * dx / len) < .5001f);
        assert(fabsf(v.b - 128 + 127 * dz / len) < .5001f);
        check->seen[i][j] = packed;
        check->unique++;
        if (dx * dx + dz * dz > 1)
            check->steep++;
    }
}

static void measureWatch(WatchCheck *watch) {
    Footing feet = {0};
    static Vertex data[WATCH_POINTS];
    dfWatchVertices(data);
    inspectWatch(watch, data, WATCH_POINTS, PASS_SHEET);
    for (int i = 0; i < SOUTH_SIDE; ++i) {
        for (int j = 0; j < SOUTH_SIDE; ++j) {
            uint16_t indices[WATCH_INDICES];
            Bounds b;
            int count = dfWatchPage(i, j, data, indices, &b);
            assert(count == WATCH_INDICES);
            for (int k = 0; k < count; ++k) {
                assert(indices[k] < WATCH_POINTS);
                Vertex v = data[indices[k]];
                assert(b.lo.y <= v.y && b.hi.y >= v.y);
                verts[k] = v;
            }
            inspectSurface((int)b.lo.x,(int)b.lo.z,count,true,15);
            watchFooting(&feet,i+COUNTRY_SIDE,j+PASS_ROW,count);
        }
    }
    assert(feet.trees == 357 && feet.boulders == 194);
    assert(feet.above < .0001f && feet.below < .0001f && feet.stoneError < .0001f);
    assert(feet.triangles == SOUTH_COUNT * WATCH_INDICES / 3);
    printf("PASS Last Watch %d trees and %d boulders on grade, %d resident triangles, peak %d\n",
           feet.trees, feet.boulders, feet.triangles, feet.peak);
}
#endif

void meshChecks(void) {
    world();
#if defined(DF_IOS_PORT)
    watchLandmarks();
    perchClearance();
    treetops();
    treeRows();
    WatchCheck watch = {0};
    measureWatch(&watch);
    Footing feet = {0};
#endif
    cameras();
    walls();
    wagon();
    ridges();
    static Vertex data[SHEET_VERTICES];
    Seams above[HORIZON_SIDE] = {0}, left = {0};
    int peak = 0, pages = 0, high = 0;
    Seams border[SOUTH_BANDS][SOUTH_SIDE] = {0}, east[SOUTH_SIDE] = {0};
    for (int n = 0; n < SHEETS; n++) {
        const Sheet *sheet = landscape + n;
        horizonVertices(sheet, data);
        assert(sheet->vertices <= COUNT(data));
#if defined(DF_IOS_PORT)
        inspectWatch(&watch, data, sheet->vertices, n);
#endif
        for (int j = sheet->bottom; j < sheet->bottom + sheet->side; j++) {
            int row = 0;
            for (int i = sheet->left; i < sheet->left + sheet->side; i++) {
                int x = i * FIELD_CELL, z = HEART_Z + j * FIELD_CELL;
                int col = i - sheet->left, r = j - sheet->bottom;
                GroundPlan plan;
                planGround(sheet, &plan, data, col, r);
                Seams basic = {0};
                for (int mask = 0; mask <= 15; mask++) {
                    joinGround(sheet, &plan, col, r, mask);
                    assert(plan.adjacent == mask && plan.count <= MAX_INDICES);
                    for (int k = 0; k < plan.count; k++) {
                        assert(plan.indices[k] < sheet->vertices);
                        verts[k] = data[plan.indices[k]];
                        assert(plan.bounds.lo.y <= verts[k].y && plan.bounds.hi.y >= verts[k].y);
                    }
                    Seams here = inspectSurface(x, z, plan.count, false, mask);
                    if (!mask) {
#if defined(DF_IOS_PORT)
                        if (n == PASS_SHEET) watchFooting(&feet, i, j, plan.count);
#endif
                        basic = here;
                        if (r)
                            assert(above[col].starts[3] == here.starts[2]);
                        if (col)
                            assert(left.starts[1] == here.starts[0]);
                        if (n < SOUTH_BANDS && !r && i >= -SOUTH_SIDE / 2 && i < SOUTH_SIDE / 2)
                            border[n][i + SOUTH_SIDE / 2] = here;
                        if (!n && i == COUNTRY_SIDE - 1 && j >= PASS_ROW &&
                            j < PASS_ROW + SOUTH_SIDE)
                            east[j - PASS_ROW] = here;
                        if (n == PASS_SHEET && !col)
                            assert(east[r].starts[1] == here.starts[0]);
                        if (n && n <= SOUTH_BANDS && r == sheet->side - 1)
                            assert(border[n - 1][col].starts[2] == here.starts[3]);
                        above[col] = left = here;
                    }
                    for (int h = 0; h < 4; h++)
                        if (!(mask & (int[]){WEST, EAST, SOUTH, NORTH}[h]))
                            assert(here.starts[h] == basic.starts[h]);
                }
                // Far off it's simpler, but both pages along an edge still agree
                static Seams wasAbove[HORIZON_SIDE], wasLeft;
                const int simple = plan.count;
                joinGround(sheet, &plan, col, r, 2 << FAR_SHIFT | 15 << FAR_EDGES);
                slack = .60001f;
                assert(plan.count <= simple);
                for (int k = 0; k < plan.count; k++)
                    verts[k] = data[plan.indices[k]];
                Seams off = inspectSurface(x, z, plan.count, false, 0);
#if defined(DF_IOS_PORT)
                // Both detail thresholds on the valley side must meet
                // the fixed 2 m Watch boundary, including the last page.
                if (!n && i == COUNTRY_SIDE - 1 && j >= PASS_ROW && j < PASS_ROW + SOUTH_SIDE)
                    assert(basic.starts[1] == 0xffff && off.starts[1] == 0xffff);
#endif
                if (r)
                    assert(wasAbove[col].starts[3] == off.starts[2]);
                if (col)
                    assert(wasLeft.starts[1] == off.starts[0]);
                wasAbove[col] = wasLeft = off;
                slack = .15001f;
                joinGround(sheet, &plan, col, r, 2 << FAR_SHIFT); // Next to one that's nearer
                for (int k = 0; k < plan.count; k++)
                    verts[k] = data[plan.indices[k]];
                off = inspectSurface(x, z, plan.count, false, 0);
                for (int h = 0; h < 4; h++)
                    assert(off.starts[h] == basic.starts[h]);
                nv = 0;
                silhouette(i, j);
#if defined(DF_IOS_PORT)
                trunks(i, j);
#endif
                row += nv;
                assert(row <= COUNT(verts));
                if (row > high)
                    high = row;
                FieldMesh mesh;
                assert(fieldMesh(&mesh, i, j));
                inspectSurface(x, z, mesh.land, true, 15);
#if defined(DF_IOS_PORT)
                inspectWatch(&watch, verts, mesh.land, n);
#endif
                int last = 0;
                assert(mesh.soilCount == 4);
                for (int n = 0; n < mesh.plots; n++) {
                    const Plot *r = mesh.plot + n;
                    assert(r->start >= last && r->start < r->end && r->end <= mesh.nearTrees);
                    assert(n < mesh.soilCount ? r->end <= mesh.land : r->start >= mesh.detail);
                    for (int k = r->start; k < r->end; k++) {
                        Vertex v = verts[k];
                        Bounds b = r->bounds;
                        assert(v.x >= b.lo.x && v.x <= b.hi.x && v.y >= b.lo.y && v.y <= b.hi.y &&
                               v.z >= b.lo.z && v.z <= b.hi.z);
                    }
                    last = r->end;
                }
                assert(mesh.land <= mesh.detail && mesh.detail <= mesh.nearTrees &&
                       mesh.nearTrees <= nv);
                if (!villageBlock(i, j)) {
                    assert(nv <= MAX_PAGE && mesh.crowns <= COUNT(mesh.spans));
                    if (nv > peak)
                        peak = nv;
                }
                pages++;
            }
        }
    }
    assert(pages == PAGE_COUNT);
#if defined(DF_IOS_PORT)
    printf("Coarse comparison %d trees, %d exposed +%.4f m, %d buried -%.4f m, %d triangles, peak %d\n",
           feet.trees, feet.exposed, feet.above, feet.buried, feet.below, feet.triangles, feet.peak);
    assert(watch.unique == WATCH_DIM * WATCH_DIM && watch.steep > 0 && watch.steep < watch.unique);
    printf("PASS %d Last Watch ground normals across both meshes, %d above 45 degrees\n",
           watch.unique, watch.steep);
#endif
    nv = 0;
    printf("PASS %d terrain pages, 16 neighbor masks, paired edges, coverage at both LODs, 192 "
           "lenses, peak near "
           "%d and remote row %d triangles\n",
           pages, peak / 3, high / 3);
}
