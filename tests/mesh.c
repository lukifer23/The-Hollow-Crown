#ifdef NDEBUG
#undef NDEBUG
#endif
#include "fieldmesh.h"
#include <assert.h>

// The two levels have different interiors, but exactly the same perimeter.
// A coarse triangle spanning two 2 m edge segments could otherwise leave
// a crack only visible when the adjacent page enters the near cache.
static void inspectSurface(int x, int z, int count, bool near) {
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
                assert(fabsf(a.z - b.z) == 2);
                side = a.x == x ? 0 : 1;
                segment = (int)(fminf(a.z, b.z) - z) / 2;
            } else if (a.z == b.z && (a.z == z || a.z == z + FIELD_CELL)) {
                assert(fabsf(a.x - b.x) == 2);
                side = a.z == z ? 2 : 3;
                segment = (int)(fminf(a.x, b.x) - x) / 2;
            }
            if (side >= 0) {
                assert(segment >= 0 && segment < 16);
                unsigned bit = 1u << segment;
                assert(!(edge[side] & bit));
                edge[side] |= bit;
            }
        }
    }
    assert(total == FIELD_CELL * FIELD_CELL * 2);
    for (int k = 0; k < 4; k++)
        assert(edge[k] == 0xffff);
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

void meshChecks(void) {
    world();
    cameras();
    int peak = 0, pages = 0, high = 0;
    for (int j = -COUNTRY_SIDE; j < COUNTRY_SIDE; j++) {
        int row = 0;
        for (int i = -COUNTRY_SIDE; i < COUNTRY_SIDE; i++) {
            int x = i * FIELD_CELL, z = HEART_Z + j * FIELD_CELL;
            nv = 0;
            distantGround(x, z);
            inspectSurface(x, z, nv, false);
            silhouette(i, j);
            row += nv;
            assert(row <= COUNT(verts));
            if (row > high)
                high = row;
            FieldMesh mesh;
            assert(fieldMesh(&mesh, i, j));
            inspectSurface(x, z, mesh.land, true);
            if (!villageBlock(i, j)) {
                assert(nv <= MAX_PAGE && mesh.crowns <= COUNT(mesh.spans));
                if (nv > peak)
                    peak = nv;
            }
            pages++;
        }
    }
    nv = 0;
    printf("PASS %d terrain pages, matched edges and coverage at both LODs, 192 lenses, peak near "
           "%d and remote row %d triangles\n",
           pages, peak / 3, high / 3);
}
