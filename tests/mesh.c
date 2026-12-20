#ifdef NDEBUG
#undef NDEBUG
#endif
#include "fieldmesh.h"
#include "horizon.h"
#include <assert.h>

// Every inside edge must have another face going the opposite way.
// Adjacent distant pages need identical breakpoints. A near page
// always forces two-metre intervals in its distant neighbor.
typedef struct {
    unsigned starts[4];
} Seams;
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
                                 (a.y + f * (b.y - a.y))) <= .15001f);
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
    Bounds behind = {{-10, 0, -3}, {-8, 3, 1}};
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

void meshChecks(void) {
    world();
    cameras();
    walls();
    static Vertex data[SHEET_VERTICES];
    horizonVertices(data);
    Seams above[HORIZON_SIDE] = {0}, left = {0};
    int peak = 0, pages = 0, high = 0;
    for (int j = -COUNTRY_SIDE; j < COUNTRY_SIDE; j++) {
        int row = 0;
        for (int i = -COUNTRY_SIDE; i < COUNTRY_SIDE; i++) {
            int x = i * FIELD_CELL, z = HEART_Z + j * FIELD_CELL;
            int col = i + COUNTRY_SIDE, r = j + COUNTRY_SIDE;
            GroundPlan plan;
            planGround(&plan, data, col, r);
            Seams basic = {0};
            for (int mask = 0; mask <= 15; mask++) {
                joinGround(&plan, col, r, mask);
                assert(plan.adjacent == mask && plan.count <= MAX_INDICES);
                for (int k = 0; k < plan.count; k++) {
                    assert(plan.indices[k] < SHEET_VERTICES);
                    verts[k] = data[plan.indices[k]];
                    assert(plan.bounds.lo.y <= verts[k].y && plan.bounds.hi.y >= verts[k].y);
                }
                Seams here = inspectSurface(x, z, plan.count, false, mask);
                if (!mask) {
                    basic = here;
                    if (r)
                        assert(above[col].starts[3] == here.starts[2]);
                    if (col)
                        assert(left.starts[1] == here.starts[0]);
                    above[col] = left = here;
                }
                for (int h = 0; h < 4; h++)
                    if (!(mask & (int[]){WEST, EAST, SOUTH, NORTH}[h]))
                        assert(here.starts[h] == basic.starts[h]);
            }
            nv = 0;
            silhouette(i, j);
            row += nv;
            assert(row <= COUNT(verts));
            if (row > high)
                high = row;
            FieldMesh mesh;
            assert(fieldMesh(&mesh, i, j));
            inspectSurface(x, z, mesh.land, true, 15);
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
    nv = 0;
    printf("PASS %d terrain pages, 16 neighbor masks, paired edges, coverage at both LODs, 192 "
           "lenses, peak near "
           "%d and remote row %d triangles\n",
           pages, peak / 3, high / 3);
}
