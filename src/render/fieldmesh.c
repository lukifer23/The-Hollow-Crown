#include "fieldmesh.h"

static V corner(float x, float z) {
    return (V){x, ground(x, z), z};
}

// Inside a page, 8 m faces suffice for the distant silhouette. At the
// perimeter keep every 2 m vertex, whatever the joining page's LOD.
void distantGround(int X, int Z) {
    for (int x = X; x < X + FIELD_CELL; x += 8)
        for (int z = Z; z < Z + FIELD_CELL; z += 8) {
            V p[] = {corner(x, z), corner(x + 8, z), corner(x + 8, z + 8), corner(x, z + 8)};
            bool edges[] = {z == Z, x + 8 == X + FIELD_CELL, z + 8 == Z + FIELD_CELL, x == X};
            V m = corner(x + 4, z + 4);
            for (int k = 0; k < 4; k++) {
                V a = p[k], b = p[(k + 1) % 4], prev = a;
                int n = edges[k] ? 4 : 1;
                for (int h = 1; h <= n; h++) {
                    V next =
                        h == n ? b
                               : corner(a.x + (b.x - a.x) * h * .25f, a.z + (b.z - a.z) * h * .25f);
                    float dx = next.x - prev.x, dz = next.z - prev.z;
                    float fall = (m.y - prev.y) * (dx - dz) +
                                 (next.y - prev.y) * (m.z - prev.z - m.x + prev.x);
                    float slope =
                        clamp(.947f - .038f * fall / (4 * (fabsf(dx) + fabsf(dz))), .68f, 1);
                    tri(prev, next, m, shade(0xffffff, slope));
                    prev = next;
                }
            }
        }
}

static void outline(Tree t) {
    static const Color leaves[] = {0x2b5d57, 0x266e58, 0xd98334, 0x719b39, 0x706d7f,
                                   0x78a23b, 0xb8a638, 0x276d6b, 0xd18487, 0xbfeefa,
                                   0x819fed, 0x30828b, 0x236472};
    int k = t.kind;
    float x = t.x, z = t.z, h = t.size, y = ground(x, z);
    bool rock = k == TREE_BOULDER, pine = k < 2 || k == TREE_CEDAR;
    float base = rock ? -.45f : pine ? 1.21f : 1.64f;
    float top = rock              ? 1.3f
                : pine            ? (k == TREE_CEDAR ? 9.8f : 7.1f)
                : k == TREE_BIRCH ? 6.7f
                                  : 5.55f;
    float half = rock ? 1.39f : pine ? 2.18f : k == TREE_BIRCH ? 1.65f : 2.55f;
    Color color = leaves[k];
    taper(x, y + base * h, z, half * h, 0, (top - base) * h, 4, color);
    if (!rock) {
        float width = .32f * h;
        tri((V){x - width, y - .55f, z - width}, (V){x + width, y - .55f, z + width},
            (V){x, y + 3.01f * h, z}, 0x604340);
        tri((V){x + width, y - .55f, z - width}, (V){x - width, y - .55f, z + width},
            (V){x, y + 3.01f * h, z}, 0x4d3a3b);
    }
}

void silhouette(int i, int j) {
    if (villageBlock(i, j)) {
        const Grove *v = grove(FIELD);
        for (int k = 0; k < v->count; k++) {
            Tree t = v->trees[k];
            if (blockX(t.x) == i && blockZ(t.z) == j)
                outline(t);
        }
        for (int n = 0; n < nhouses; ++n) {
            House h = houses[n];
            if (blockX(h.x) != i || blockZ(h.z) != j)
                continue;
            float y = ground(h.x, h.z);
            box3(h.x, y - 1, h.z, h.w, h.h + 1, h.d, 0xe5b478);
            taper(h.x, y + h.h, h.z, fmaxf(h.w, h.d) * 1.54f, 0, n == 1 || n == 2 ? 3.7f : 2.85f, 5,
                  h.roof);
            box3(h.x + .63f * h.w, y + h.h, h.z, .37f, 3.47f, .4f, 0xa46547);
        }
    } else {
        for (int k = 0; k < 64; k++) {
            Tree t;
            if (plantedTree(i, j, k, &t))
                outline(t);
        }
        wayside(i, j, true);
    }
}

static void youngTree(Tree t) {
    float x = t.x, z = t.z, h = t.size, y = ground(x, z);
    if (t.kind == TREE_BOULDER) {
        V a = {x, y - .59f * h, z}, b = {x + .29f * h, y + .97f * h, z - .19f * h};
        limb(a, b, 1.41f * h, .71f * h, 6, 0x777181);
        taper(b.x, b.y - .044f, b.z, .7f * h, 0, .26f * h, 6, 0x91a064);
    } else if (t.kind == TREE_CEDAR || t.kind == TREE_FERN || t.kind == TREE_FAN) {
        canopy(t, y);
    } else if (t.kind < 2) {
        taper(x, y - .61f, z, h * .33f, h * .1f, 4.8f * h, 5, 0x653f39);
        for (int j = 0; j < 3; ++j)
            taper(x, y + (1.28f + j * 1.32f) * h, z, (1.88f - .34f * j) * h, 0, 3.26f * h, 6,
                  shade(t.kind ? 0x236854 : 0x244e51, 1 + j * .15f));
    } else {
        static const Color colors[] = {0,        0,        0xd88540, 0x79a23f, 0,
                                       0x86b946, 0xc9ae46, 0,        0xe48c99};
        bool birch = t.kind == TREE_BIRCH;
        Color bark = birch ? 0xe4cead : 0x674039, leaf = colors[t.kind];
        float r = birch ? 1.41f : 2.21f;
        taper(x, y - .71f, z, h * .31f, h * .13f, 4.29f * h, 5, bark);
        taper(x, y + 2.13f * h, z, .64f * r * h, r * h, 1.51f * h, 6, shade(leaf, .69f));
        taper(x, y + 3.64f * h, z, r * h, .33f * r * h, (birch ? 3.11f : 1.77f) * h, 6, leaf);
        float dx = sinf(x + z) * h;
        taper(x + dx, y + 4.03f * h, z + .67f * h, h * .95f, .31f * h, 1.76f * h, 4,
              shade(leaf, 1.19f));
        if (t.kind == TREE_APPLE_TREE)
            for (int a = 0; a < 5; a++)
                taper(x + cosf(a * 2.51f) * 1.85f * h, y + 2.74f * h,
                      z + sinf(a * 2.51f) * 1.85f * h, .159f, .092f, .23f, 4, 0xf75532);
    }
}

bool fieldMesh(FieldMesh *p, int i, int j) {
    int x = i * FIELD_CELL, z = HEART_Z + j * FIELD_CELL;
    nv = 0;
    for (int u = x; u < x + FIELD_CELL; u += 16)
        for (int v = z; v < z + FIELD_CELL; v += 16)
            soil(FIELD, u, v);
    p->land = nv;
    wayside(i, j, false);
    p->crowns = 0;
    for (int k = 0; k < 64; k++) {
        Tree t;
        if (!plantedTree(i, j, k, &t))
            continue;
        int at = nv;
        youngTree(t);
        if (t.kind != TREE_BOULDER)
            p->spans[p->crowns++] = (Crown){at, nv, t};
    }
    if (nv > MAX_PAGE) {
        fprintf(stderr, "Hearthvale (%d,%d) exceeds draw budget with %d triangles\n", i, j, nv / 3);
        return false;
    }
    p->bounds[0] = measure(verts, p->land);
    p->bounds[1] = measure(verts + p->land, nv - p->land);
    return true;
}
