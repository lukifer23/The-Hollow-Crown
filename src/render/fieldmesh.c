#include "fieldmesh.h"
#if defined(DF_IOS_PORT)
#include "DFTerrain.h"

// A corner belongs to as many as six triangles. Sample it once per
// patch, including the final row shared with the neighbouring page.
static void watchGround(int x, int z, int count) {
    enum { side = FIELD_CELL / 2 + 1 };
    DFCliff face[side][side];
    for (int i = 0; i < side; i++)
        for (int j = 0; j < side; j++)
            face[i][j] = dfCliff(x + i * 2, z + j * 2);
    for (int k = 0; k < count; k++) {
        Vertex *v = &verts[k];
        DFCliff n = face[((int)v->x - x) / 2][((int)v->z - z) / 2];
        v->g = n.x;
        v->b = n.z;
    }
}

// A row is immutable. Reuse the interior packer and keep both the
// vertices and their indices in one buffer. Leave the source intact
// when the row is too large or sharing would cost more than it saves.
int dfPackTreeRow(uint16_t *indices) {
    if (!nv || nv > COUNT(verts)/2) return 0;
    Vertex *out = verts + nv;
    int kept = packRoom(verts, nv, out, indices);
    if (!kept || kept * sizeof *out + nv * sizeof *indices >= nv * sizeof *out)
        return 0;
    memcpy(out + kept, indices, nv * sizeof *indices);
    return kept;
}
#endif

static void outline(Tree t, bool trunk) {
#if defined(DF_IOS_PORT)
    dfHorizonTree(t, trunk);
#else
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
    if (!trunk)
        taper(x, y + base * h, z, half * h, 0, (top - base) * h, 4, color);
    else if (!rock) {
        float width = .32f * h;
        tri((V){x - width, y - .55f, z - width}, (V){x + width, y - .55f, z + width},
            (V){x, y + 3.01f * h, z}, 0x604340);
        tri((V){x + width, y - .55f, z - width}, (V){x - width, y - .55f, z + width},
            (V){x, y + 3.01f * h, z}, 0x4d3a3b);
    }
#endif
}

// Kept apart from the crowns. From far enough away they're thinner than a
// pixel and nobody has to draw them.
void trunks(int i, int j) {
    const Grove *v = grove(FIELD);
    Tree t;
    if (!villageBlock(i, j)) {
        for (int k = 0; k < 64; k++)
            if (plantedTree(i, j, k, &t))
                outline(t, true);
    } else
        for (int k = 0; k < v->count; k++)
            if (blockX(v->trees[k].x) == i && blockZ(v->trees[k].z) == j)
                outline(v->trees[k], true);
}

void silhouette(int i, int j) {
    if (villageBlock(i, j)) {
        const Grove *v = grove(FIELD);
        for (int k = 0; k < v->count; k++) {
            Tree t = v->trees[k];
            if (blockX(t.x) == i && blockZ(t.z) == j)
                outline(t, false);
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
                outline(t, false);
        }
        wayside(i, j, true);
    }
}

static void brush(int index, Color color) {
    verts[index].r = color >> 16;
    verts[index].g = color >> 8;
    verts[index].b = color;
}

// Spend the old trunk cap on a flared base instead. The narrow end
// disappears into the top spray. Paint the foot in cool moss shades.
static void rootFan(Tree t, float y, float height, float a, float b, Color bark) {
    V foot[5], shaft[5];
    float u = a, v = b;
    float h = t.size;
    V tip = {t.x + .133f * a * h, y + .88f * height, t.z + .154f * b * h};
    for (int k = 0; k < 5; k++) {
        float s = (.554f + .172f * v) * h;
        foot[k] = (V){t.x + s * u, y - .447f, t.z + s * v};
        shaft[k] = (V){t.x + (.223f * u + .036f * b) * h, y + (.72f + .21f * u) * h,
                       t.z + (.223f * v + .029f * a) * h};
        float old = u;
        u = u * .309017f - v * .951057f;
        v = old * .951057f + v * .309017f;
    }
    for (int k = 0; k < 5; k++) {
        int j = (k + 1) % 5;
        float light = 1.f + .33f * (shaft[k].x - t.x) / h - .76f * (shaft[k].z - t.z) / h;
        Color low = shade(0x3f5248, light);
        Color wood = shade(bark, light);
        quad(foot[k], foot[j], shaft[j], shaft[k], wood);
        brush(nv - 6, low);
        brush(nv - 5, low);
        brush(nv - 1, low);
        tri(shaft[k], shaft[j], tip, wood);
        brush(nv - 1, 0x301d33);
    }
}

// Fold the hem of each spray into five uneven branch tips. Offsets
// depend only on the tree, so a patch can be evicted and rebuilt.
static void hillPine(Tree t, float y, bool close) {
    float x = t.x, z = t.z, h = t.size;
    bool cedar = t.kind == TREE_CEDAR;
    float seed = x * .239f - z * .774f;
    float a = sinf(seed), b = cosf(seed);
    float skirt = fmaxf(2.18f, (cedar ? 1.62f : 1.45f) * h + .35f);
    int layers = cedar ? 5 : 3;
    float height = (cedar ? 9.98f : 7.1f) * h;
    Color base = cedar                 ? (a > .13f ? 0x205c62 : 0x1e5563)
                 : t.kind == TREE_PINE ? 0x245a52
                                       : 0x23614a;
#if defined(__APPLE__)
    int trunk = nv;
#endif
    if (close) rootFan(t, y, height, a, b, cedar ? 0x643a42 : 0x764638);
#if defined(__APPLE__)
    appleMaterial(trunk,DFPost);
    int spray = nv;
#endif
    // Each of the five long tips survives at a distance. Join them
    // directly, retaining the twist, hanging skirt and crown colours.
    // The central tier on a cedar fits under its neighbours at distance.
    for (int j = 0; j < layers; j++) {
        float f = (float)j / (layers - 1);
        float r = (cedar ? 2.31f : 1.88f) * h * (1.f - (cedar ? .52f : .42f) * f);
        float lift = skirt + f * (height - h * 3.14f - skirt);
        V tip = {x + .17f * h * a, y + lift + h * 3.14f, z + .15f * h * b};
        Color green = shade(base, 1 + .46f * f + .093f * a);
        V first = {0}, prev = {0};
        float u = a, v = b;
        bool visible = close || !cedar || j != 2;
        for (int k = 0; visible && k <= 10; k++) {
            float l = k % 2 ? .724f : 1.f;
            float drop = (k % 2 ? .23f : -.117f) + .084f * u;
            V rim = k == 10 ? first : (V){x + l * r * u, y + lift + drop * h, z + l * r * v};
#if defined(__APPLE__)
            if (close && k < 10 && !(k&1)) dfTreeTip(rim,shade(green,1.05f+.137f*v+.047f*u));
#endif
            if (k == 0)
                first = rim;
            else if (close || !(k & 1)) {
                tri(prev, rim, tip,
                    shade(green, .996f + .137f * v + .047f * u + (k % 2 ? -.032f : .06f)));
                brush(nv - 1, shade(green, j == layers - 1 ? 1.37f : .68f));
            }
            if (close || !(k & 1)) prev = rim;
            float old = u;
            u = u * .809017f - v * .587785f;
            v = old * .587785f + v * .809017f;
        }
        float old = a;
        a = .86f * a - .51f * b;
        b = .51f * old + .86f * b;
    }
#if defined(__APPLE__)
    appleMaterial(spray,DFFir);
#endif
}

#if defined(DF_IOS_PORT)
void dfHillBoughs(Tree t, float y) {
    hillPine(t, y, false);
}
#endif

static void youngTree(Tree t) {
    float x = t.x, z = t.z, h = t.size, y = ground(x, z);
    if (t.kind == TREE_BOULDER) {
        V a = {x, y - .59f * h, z}, b = {x + .29f * h, y + .97f * h, z - .19f * h};
        limb(a, b, 1.41f * h, .71f * h, 6, 0x777181);
        taper(b.x, b.y - .044f, b.z, .7f * h, 0, .26f * h, 6, 0x91a064);
    } else if (t.kind == TREE_FERN || t.kind == TREE_FAN) {
        canopy(t, y, FIELD);
    } else if (t.kind < 2 || t.kind == TREE_CEDAR) {
        hillPine(t, y, true);
    } else {
        static const Color colors[] = {0,        0,        0xd88540, 0x79a23f, 0,
                                       0x86b946, 0xc9ae46, 0,        0xe48c99};
        bool birch = t.kind == TREE_BIRCH;
        Color bark = birch ? 0xe4cead : 0x674039, leaf = colors[t.kind];
        float r = birch ? 1.41f : 2.21f;
#if defined(__APPLE__)
        int trunk = nv;
#endif
        taper(x, y - .71f, z, h * .31f, h * .13f, 4.29f * h, 5, bark);
#if defined(__APPLE__)
        appleMaterial(trunk,DFPost);
#endif
        float dx = sinf(x + z) * h;
        foliage(x, y + 2.09f * h, z, r * h, (birch ? 3.3f : 3.31f) * h, 6, leaf);
        if (birch)
            foliage(x + .2f * dx, y + 4.1f * h, z + .1f * h, .98f * h, 2.65f * h, 5, shade(leaf, 1.1f));
        else
            foliage(x + dx, y + 3.4f * h, z + .67f * h, 1.13f * h, 2.41f * h, 5, shade(leaf, 1.13f));
        if (t.kind == TREE_APPLE_TREE)
            for (int a = 0; a < 5; a++)
                taper(x + cosf(a * 2.51f) * 1.85f * h, y + 2.74f * h,
                      z + sinf(a * 2.51f) * 1.85f * h, .159f, .092f, .23f, 4, 0xf75532);
    }
}

// A plot is optional. Unlisted vertices always draw, including any
// excess on a crowded page. No per-plot vertex buffers or uploads.
void endPlot(FieldMesh *p, int start) {
    if (start < nv && p->plots < COUNT(p->plot))
        p->plot[p->plots++] = (Plot){measure(verts + start, nv - start), start, nv};
}

bool fieldMesh(FieldMesh *p, int i, int j) {
    int x = i * FIELD_CELL, z = HEART_Z + j * FIELD_CELL;
    nv = p->plots = 0;
    for (int u = x; u < x + FIELD_CELL; u += 16)
        for (int v = z; v < z + FIELD_CELL; v += 16) {
            int start = nv;
            soil(FIELD, u, v);
            endPlot(p, start);
        }
    p->soilCount = p->plots;
    p->land = nv;
#if defined(DF_IOS_PORT)
    if (surveyAt(i, j) == PASS_SHEET)
        watchGround(x, z, p->land);
#endif
    Tree trees[64];
    int count = 0;
    for (int k = 0; k < 64; k++) {
        Tree t;
        if (!plantedTree(i, j, k, &t))
            continue;
        trees[count++] = t;
        middleTree(t, false);
    }
    p->detail = nv;
    verge(p, i, j);
    int decorations = nv;
    wayside(i, j, false);
    endPlot(p, decorations);
    p->nearTrees = nv;
    p->crowns = 0;
    for (int k = 0; k < count; ++k) {
        Tree t = trees[k];
        int at = nv;
#if defined(__APPLE__)
        dfTreeBegin(&p->branches[p->crowns],t,ground(t.x,t.z));
#endif
        youngTree(t);
#if defined(__APPLE__)
        dfTreeEnd();
#endif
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
