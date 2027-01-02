#include "render.h"
#include "roads.h"
#if defined(__APPLE__)
#include "DFMeadow.h"
#endif
#include "wildflowers.h"
#include <stdlib.h>

// Most of the colour in Windmere is concentrated at the edge of the
// silhouette. Branches, blossom and fruit use the same seeded survey.
static float leafRand(int i) {
    // The same small integers recur on the near and far crowns and on
    // neighbouring trees. Remember the actual samples, including zeroes.
    static float sample[8192];
    static uint32_t set[COUNT(sample) / 32];
    const unsigned n = i;
    unsigned bit = 1u << (n % 32);
    if (n < COUNT(sample) && (set[n / 32] & bit))
        return sample[n];
    float v = sinf(i * 83.1f + 4.7f) * 19273.7f;
    v -= floorf(v);
    if (n < COUNT(sample)) {
        sample[n] = v;
        set[n / 32] |= bit;
    }
    return v;
}
#if defined(DF_IOS_PORT)
// Cool beneath the branches, warm at the top. Use the same colour
// at a shared corner so the district packer can keep it once, even
// when the two faces have different slopes.
static void leafLight(int first, float x, float y, float z, float r, float h, Color c) {
    float up = 1.f / h, side = 1.f / r;
    for (int k = first; k < nv; ++k) {
        Vertex *v = verts + k;
        float u = clamp((v->y - y) * up, 0, 1);
        float light = (.126f * (v->x - x) - .093f * (v->z - z)) * side;
        float tint = .52f + .73f*u + light;
        v->r = fminf(255, (c >> 16) * (tint + .09f*u));
        v->g = fminf(255, ((c >> 8) & 255) * tint);
        v->b = fminf(255, (c & 255) * tint + (1 - u) * 14);
        v->a = DFLeaves;
    }
}
#endif

// Boughs reach out unevenly and hang at different heights, so no two sides of
// a crown match. Each bough has a dark belly, a lit face and a brighter top.
void foliage(float x, float y, float z, float r, float h, int n, Color c) {
#if defined(__APPLE__)
    int first = nv;
#endif
    V low[8], mid[8], high[8];
    int seed = abs((int)(x * 7.3f) + (int)(z * 13.1f));
    float turn = seed * .77f, side[8];
    V tip = {x + .16f * r * sinf(turn), y + h, z + .16f * r * cosf(turn)};
    for (int k = 0; k < n; k++) {
        float a = turn + k * 2 * PI / n, b = a + .42f;
        side[k] = sinf(a);
        float out = r * (k % 2 ? .80f : 1.02f) * (.92f + .18f * leafRand(seed + k));
        float up = h * ((k % 2 ? .47f : .33f) + .09f * leafRand(seed * 3 + k));
        low[k] = (V){x + .42f * r * side[k], y + h * .1f * (k % 2), z + .42f * r * cosf(a)};
        mid[k] = (V){x + out * side[k], y + up, z + out * cosf(a)};
        high[k] = (V){x + .60f * r * sinf(b), y + h * (.74f + .1f * leafRand(seed * 5 + k)), z + .60f * r * cosf(b)};
    }
    for (int k = 0; k < n; k++) {
        int m = (k + 1) % n;
        float light = .93f + .15f * leafRand(seed * 7 + k) + .08f * side[k];
#if defined(__APPLE__)
        dfTreeTip(mid[k],shade(c,light));
#endif
        quad(low[k], low[m], mid[m], mid[k], shade(c, .66f * light));
        tri(mid[k], mid[m], high[k], shade(c, .98f * light));
        tri(mid[m], high[m], high[k], shade(c, .87f * light));
        tri(high[k], high[m], tip, shade(c, 1.19f * light));
    }
#if defined(DF_IOS_PORT)
    leafLight(first, x, y, z, r, h, c);
#elif defined(__APPLE__)
    appleMaterial(first,DFLeaves);
#endif
}
// The same crown from across a valley: the same boughs in the same places, with
// two of them sharing each bright top and a plain belly nobody can see into.
static void farFoliage(float x, float y, float z, float r, float h, int n, Color c) {
#if defined(DF_IOS_PORT)
    int first = nv;
    V low[8];
#endif
    V mid[8], high[8];
    n &= ~1;
    int seed = abs((int)(x * 7.3f) + (int)(z * 13.1f));
    float turn = seed * .77f, side[8];
    V tip = {x + .16f * r * sinf(turn), y + h, z + .16f * r * cosf(turn)};
    for (int k = 0; k < n; k++) {
        float a = turn + k * 2 * PI / n, b = a + PI / n;
        side[k] = sinf(a);
        float out = r * (k % 2 ? .80f : 1.02f) * (.92f + .18f * leafRand(seed + k));
        float up = h * ((k % 2 ? .47f : .33f) + .09f * leafRand(seed * 3 + k));
#if defined(DF_IOS_PORT)
        if (!(k & 1)) {
            float lower = r * (.48f + .24f * leafRand(seed * 7 + k));
            low[k] = (V){x + lower*side[k], y + up*.187f, z + lower*cosf(a)};
        }
#endif
        mid[k] = (V){x + out * side[k], y + up, z + out * cosf(a)};
        high[k] = (V){x + .66f * r * sinf(b), y + h * (.74f + .1f * leafRand(seed * 5 + k)), z + .66f * r * cosf(b)};
    }
    for (int k = 0; k < n; k += 2) {
        int m = k + 1, o = (k + 2) % n;
        float light = .93f + .15f * leafRand(seed * 7 + k) + .08f * side[k];
#if defined(DF_IOS_PORT)
        // The middle tip folds inwards. Run the lower edge through it
        // so the sky can't show through every second fold.
        tri(low[k], mid[m], mid[k], c);
        tri(low[o], mid[o], mid[m], c);
        tri(low[k], low[o], mid[m], c);
#else
        tri((V){x, y, z}, mid[o], mid[k], shade(c, .66f * light));
#endif
        tri(mid[k], mid[m], high[k], shade(c, .98f * light));
        tri(mid[m], mid[o], high[k], shade(c, .94f * light));
        tri(mid[o], high[o], high[k], shade(c, .87f * light));
        tri(high[k], high[o], tip, shade(c, 1.19f * light));
    }
#if defined(DF_IOS_PORT)
    for (int k = 2; k+2 < n; k += 2)
        tri(low[0], low[k+2], low[k], c);
    leafLight(first, x, y, z, r, h, c);
#endif
}
#if defined(DF_IOS_PORT)
// A small folded spray grows out of the main crown. The same apple,
// plum and birch branches will carry the second cluster up close.
void dfMiddleLeaves(Tree tree, float y, bool village, Color leaf) {
    float x = tree.x, z = tree.z, h = tree.size;
    bool birch = tree.kind == TREE_BIRCH;
    float bottom = village ? 1.85f : 2.09f;
    float r = h * (birch ? 1.41f : village ? 2.26f : 2.21f);
    farFoliage(x, y + bottom*h, z, r, (village ? 3.52f : 3.31f)*h, 6, leaf);

    float angle = x + z, a = sinf(angle), b = cosf(angle);
    float cx = x + h * (village ? 1.02f : birch ? .2f*a : a);
    float cz = z + h * (village || birch ? .1f : .67f);
    float base = y + h * (village ? 3.48f : birch ? 3.85f : 3.23f);
    float rise = h * (village ? 2.12f : birch ? 2.77f : 2.5f);
    float width = h * (village ? 1.18f : birch ? .98f : 1.13f);
    V low = {cx, base, cz};
    V high = {cx + width*.38f*b, base + rise, cz - width*.28f*a};
    V rim[5];
    for (int k = 0; k < 5; ++k) {
        float spread = k & 1 ? .94f*width : 1.07f*width;
        rim[k] = (V){cx + spread*a, base + rise*(.43f + .15f*a*b), cz + spread*b};
        float old = a;
        a = a * .309017f - b * .951057f;
        b = old * .951057f + b * .309017f;
    }
    int first = nv;
    for (int k = 0; k < 5; ++k) {
        V p = rim[k], q = rim[(k+1)%5];
        tri(low, q, p, leaf);
        tri(p, q, high, leaf);
    }
    leafLight(first, cx, base, cz, width, rise, shade(leaf, 1.09f));
}
#endif

static void crown(float x, float y, float z, float h, Color color) {
    foliage(x, y - .06f * h, z, 1.42f * h, 2.38f * h, 6, color);
}
static V appleAt(Tree b, float y, int k) {
    int i = k / 3, j = k % 3;
    float h = b.size, w = b.x * .581f + b.z * .41f + 2 * PI * i / 3, t = w - .67f + .76f * j;
    return (V){b.x + cosf(w) * 1.13f * h + .99f * h * cosf(t), y + h * (2.42f + .128f * i + .24f * cosf(j * 2.44f)), b.z + sinf(w) * 1.13f * h + .99f * h * sinf(t)};
}
// The inn's corner cedar used to grow through the eaves and hide
// the hanging letter box sign along the road. Raise the skirt above
// the bracket, keeping the trunk, collision and high branches intact.
// Both meshes use this same cut when the district is built.
static int firstBough(Tree b, int area) {
    const Site *box = sites + ROADHOUSE_BOX;
    return area == box->area && dist(b.x - box->x, b.z - box->z) < 2.33f * b.size ? 2 : 0;
}
void canopy(Tree b, float y, int area) {
    float x = b.x, z = b.z, h = b.size;
    bool birch = b.kind == TREE_BIRCH, apple = b.kind == TREE_APPLE_TREE;
    Color bark = birch ? 0xe3ccb0 : 0x633c3c;
    float a = x * .581f + z * .41f;
    if (b.kind == TREE_FERN || b.kind == TREE_FAN) {
        woodTree(b,y,false);
        return;
    }
    if (b.kind == TREE_CRYSTAL || b.kind == TREE_SNOW) {
        frostPine(b, y);
        return;
    }
    if (b.kind == TREE_CEDAR) {
        taper(x, y - .71f, z, .33f * h, .102f * h, 6.93f * h, 6, 0x4e3d4c);
        for (int j = firstBough(b, area); j < 5; j++) {
            float k = 1 - j * .132f;
#if defined(__APPLE__)
            int first = nv;
#endif
            taper(x, y + h * (1.59f + j * 1.27f), z, k * 2.33f * h, 0, h * 3.49f, 7,
                  shade(0x1e5d62, 1.f + .16f * j));
#if defined(__APPLE__)
            if (area == FIELD) {
                // The corner cedar at the inn omits the lower skirts.
                // Use the actual rim so its sign remains clear.
                appleMaterial(first,DFFir);
                for (int i=first;i<nv;i+=3)
                    dfTreeTip((V){verts[i].x,verts[i].y,verts[i].z},shade(0x1e5d62,1.f+.16f*j));
            }
#endif
        }
        return;
    }
    float height = birch ? 4.31f : 2.28f;
    for (int k = 0; apple && k < 9; k++) {
        V p = appleAt(b, y, k);
        linkBeam(p, (V){p.x, p.y + .144f, p.z}, .082f, .17f, 5, 0xaf2722);
        taper(p.x, p.y + .139f, p.z, .169f, .112f, .157f, 5, 0xf34922);
        tri((V){p.x, p.y + .252f, p.z}, (V){p.x + .116f, p.y + .382f, p.z + .054f},
            (V){p.x - .028f, p.y + .411f, p.z + .096f}, 0x587335);
    }
    taper(x, y - .62f, z, .284f * h, .141f * h, height * h + .67f, 6, bark);
    if (birch) {
        for (int i = 0; i < 4; i++)
            taper(x, y + (.46f + .68f * i) * h, z, (.277f - .019f * i) * h, (.27f - .019f * i) * h,
                  .093f * h, 6, 0x614449);
        // Tall and slim, in three loose skirts that lighten toward the top.
        foliage(x, y + 2.27f * h, z, 1.42f * h, 2.36f * h, 6, 0x8c9a3c);
        foliage(x + .16f * h, y + 3.71f * h, z - .1f * h, 1.17f * h, 2.12f * h, 5, 0xb5aa40);
        foliage(x - .07f * h, y + 5.02f * h, z + .06f * h, .79f * h, 1.86f * h, 5, 0xd6c44c);
        return;
    }
    Color leaves = apple ? 0x82ac3b : 0xdd858c;
    for (int i = 0; i < 3; ++i) {
        float w = a + 2 * PI * i / 3;
        float u = x + cosf(w) * 1.13f * h, v = z + sinf(w) * 1.13f * h;
        linkBeam((V){x, y + 1.36f * h, z}, (V){u, y + 2.64f * h, v}, .184f * h, .094f * h, 5, bark);
        crown(u, y + (1.97f + .126f * i) * h, v, h * .862f, shade(leaves, 1 - .115f * i));
    }
    crown(x, y + 3.08f * h, z, h, shade(leaves, 1.15f));
}

// Any tree that a district plants, from farther off than FAR_TREES. It has the same
// outline and the same colors as the one it stands in for, and fewer sides.
void farTree(Tree b, float y, int area) {
    float x = b.x, z = b.z, h = b.size;
    if (b.kind == TREE_BOULDER) {
        taper(x, y - .4f, z, h * 1.2f, h * .63f, h * 1.44f, 4, area == SPINE ? 0x6779a4 : 0x777684);
        if (area == SPINE)
            taper(x, y + h * 1.31f - .44f, z, h * .76f, h * .51f, h * .29f, 4, 0xe6f6ff);
        return;
    }
    if (b.kind == TREE_CRYSTAL) {
        frostPine(b, y);
        return;
    }
    if (b.kind == TREE_SNOW) {
        taper(x, y - 1, z, .311f * h, 0, h * 5.56f, 3, 0x563942);
        for (int i = 0; i < 4; i++) {
            float w = (1.962f - i * .326f) * h, u = x + .042f * i * h * sinf(z), k = y + h * (1.126f + 1.2f * i);
            taper(u, k, z, w, 0, 2.68f * h, 5, shade(0x1b4b64, 1 + .116f * i));
            taper(u, k + .31f * h, z, w * .916f, 0, 2.712f * h, 5, i > 1 ? 0xe6f6ff : 0xb9dcec);
        }
        return;
    }
    if (b.kind == TREE_CEDAR) {
        taper(x, y - .71f, z, .33f * h, 0, 6.93f * h, 3, 0x4e3d4c);
        for (int j = firstBough(b, area); j < 5; j++)
            taper(x, y + h * (1.59f + j * 1.27f), z, (1 - j * .132f) * 2.33f * h, 0, h * 3.49f, 5, shade(0x1e5d62, 1.f + .16f * j));
        return;
    }
    if (b.kind < 2) {
        taper(x, y - .5f, z, .32f * h, 0, 4 * h, 3, 0x683f36);
        for (int j = 0; j < 3; j++)
            taper(x, y + h * (1.2f + j * 1.35f), z, h * (1.86f - j * .34f), 0, h * 3.3f, 5, shade(b.kind ? 0x206353 : 0x244e51, 1 + j * .14f));
        return;
    }
    if (b.kind < TREE_BOULDER) {
        Color col = b.kind == 2 ? 0xd78336 : 0x67a13e;
        taper(x, y - .5f, z, .32f * h, .14f * h, 4 * h, 3, 0x683f36);
        farFoliage(x, y + 1.85f * h, z, 2.26f * h, 3.52f * h, 6, col);
        farFoliage(x + 1.02f * h, y + 3.5f * h, z + .1f * h, 1.18f * h, 2.2f * h, 6, shade(col, 1.13f));
        farFoliage(x - .82f * h, y + 3.32f * h, z - .55f * h, 1.06f * h, 1.72f * h, 6, shade(col, .95f));
        return;
    }
    if (b.kind == TREE_BIRCH) {
        taper(x, y - .62f, z, .284f * h, .141f * h, 4.31f * h + .67f, 3, 0xe3ccb0);
        farFoliage(x, y + 2.27f * h, z, 1.42f * h, 2.36f * h, 6, 0x8c9a3c);
        farFoliage(x + .16f * h, y + 3.71f * h, z - .1f * h, 1.17f * h, 2.12f * h, 6, 0xb5aa40);
        farFoliage(x - .07f * h, y + 5.02f * h, z + .06f * h, .79f * h, 1.86f * h, 6, 0xd6c44c);
        return;
    }
    Color leaves = b.kind == TREE_APPLE_TREE ? 0x82ac3b : 0xdd858c;
    taper(x, y - .62f, z, .284f * h, .141f * h, 2.28f * h + .67f, 3, 0x633c3c);
    for (int i = 0; i < 3; i++) {
        float w = x * .581f + z * .41f + 2 * PI * i / 3, k = h * .862f;
        farFoliage(x + cosf(w) * 1.13f * h, y + (1.97f + .126f * i) * h - .06f * k, z + sinf(w) * 1.13f * h, 1.42f * k, 2.38f * k, 6, shade(leaves, 1 - .115f * i));
    }
    farFoliage(x, y + 3.02f * h, z, 1.42f * h, 2.38f * h, 6, shade(leaves, 1.15f));
}

// From across a field an apple is two pixels wide.
void farApples(Tree b, float y) {
    for (int k = 0; k < 9; k++) {
        V p = appleAt(b, y, k);
        taper(p.x, p.y, p.z, .165f, 0, .33f, 3, 0xe63f22);
    }
}

static float drawRand(uint32_t *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return (*seed >> 8) * (1.f / 16777216);
}

Meadow meadow;
void fieldFlowers(Flowers *row, int a, int X, int Z) {
    int first = nv;
    row->count = 0;
    bool farm = a == WINDMERE;
    Parcel field;
    nearbyRoads(&field, a, X, Z);
    unsigned seed = 17403u * X + Z * 3299u;
    for (int i = 0; i < (a == SPINE ? 21 : (a == BLACKROOT || a == BELLBOUGH) ? 72 : COUNT(row->heads)); i++) {
        float x = X + drawRand(&seed) * 16, z = Z + drawRand(&seed) * 16;
        if (dist(x, z - 25) > 57 || landscapeBlocks(a, x, z, .15f, 0) || onLocalRoad(&field, x, z))
            continue;
        float h = .182f + .433f * drawRand(&seed), y = countryGround(a, x, z) - .068f;
        bool lavender = farm && z < 9 && x < -2;
        Color leaf = (a == BLACKROOT || a == BELLBOUGH) ? 0x2faa9b
                     : a == SPINE                       ? 0x6385b1
                     : farm                             ? 0xc4b349
                                                        : 0x458d6c;
        for (int j = -1; j <= 1; j++) {
            float u = x + .118f * j;
#if defined(__APPLE__)
            // A tapered, two-tone ribbon for the distant rows.
            tri((V){u-.081f,y,z+.036f*j}, (V){u+.063f,y,z-.062f},
                (V){u+.19f*j,y+h,z+.133f},shade(leaf,.75f+.12f*j));
            verts[nv-1].a = DFGrassTip;
            verts[nv-2].a = verts[nv-3].a = DFGrassRoot;
            Color tip = shade(leaf,1.22f+.16f*j);
            verts[nv-1].r = tip>>16; verts[nv-1].g = tip>>8; verts[nv-1].b = tip;
#else
            tri((V){u - .12f, y, z}, (V){u + .09f, y, z - .042f},
                (V){u + .203f * j, y + h, z + .13f}, shade(leaf, .93f + .247f * j));
#endif
        }
        if (lavender || drawRand(&seed) < .21f) {
            Color c = (a == BLACKROOT || a == BELLBOUGH) ? (i % 3 ? 0x85fff4 : 0xff8bda)
                      : a == SPINE                       ? 0xff8665
                      : lavender                         ? 0xad84ce
                      : farm                             ? 0xffed90
                                                         : 0x99fffa;
            float tall = lavender ? .45f : .193f;
            row->heads[row->count++] = (Blossom){x, y + h * .55f, z + .061f, tall, c};
        }
    }
    meadow.grass = nv - first;
    for (int i = 0; i < row->count; i++) {
        const Blossom *b = row->heads + i;
#if defined(__APPLE__)
        float y = countryGround(a,b->x,b->z) - .055f;
        bool lavender = b->height > .3f;
        meadowFlower((V){b->x,y,b->z},b->y-y+(lavender ? .22f : .108f),lavender ? .28f : .103f,b->color);
#else
        taper(b->x, b->y, b->z, .103f, .076f, b->height, 4, b->color);
#endif
    }
}
void distantFlowers(const Flowers *row) {
    for (int i = 0; i < row->count; i++) {
        const Blossom *b = row->heads + i;
        taper(b->x, b->y, b->z, .1f, 0, 1.4f * b->height, 3, b->color);
    }
}
// Rows of wheat outside the western mill
void harvest(int X, int Z) {
    // Two-sided stalks read at distance.
    for (int j = 0; j < 13; ++j)
        for (int i = 0; i < 26; ++i) {
            float x = -37 + j * .71f, z = 16 + i * .78f;
            if (x < X || x >= X + 16 || z < Z || z >= Z + 16)
                continue;
            float y = countryGround(WINDMERE, x, z) - .08f, h = 1.08f + .23f * sinf(x - z);
            tri((V){x - .23f, y, z}, (V){x + .31f, y, z - .17f}, (V){x + .12f, y + h, z}, 0xe6a947);
            tri((V){x - .27f, y + .57f, z}, (V){x + .29f, y + .55f, z},
                (V){x - .084f, y + h + .179f, z}, 0xffdf77);
        }
}

// The seal shows the place on the FAR side, even on a return journey.
// Lay the inlay in one plane on each face before rotating the whole gate.
static void roadSeal(float x, float y, float z, int side, int area, Color tile) {
    limb((V){x + .56f * side, y, z}, (V){x + 1.05f * side, y, z}, 1.04f, .98f, 8, 0xffca6b);
    limb((V){x + 1.05f * side, y, z}, (V){x + 1.13f * side, y, z}, .879f, .847f, 8,
         shade(tile, .56f));
    x += 1.165f * side;
#define INLAY(u, v) ((V){x, y + (v), z + (u)})
    if (area == WINDMERE) {
        for (int j = -1; j <= 1; j += 2) {
            quad(INLAY(0, .209f), INLAY(.326f * j, .304f), INLAY(.573f * j, .048f),
                 INLAY(0, -.185f), j > 0 ? 0xff8260 : 0xffc282);
            quad(INLAY(0, -.185f), INLAY(.573f * j, .048f), INLAY(.319f * j, -.455f),
                 INLAY(0, -.39f), j > 0 ? 0xeb4952 : 0xf9684d);
        }
        tri(INLAY(-.024f, .25f), INLAY(-.374f, .473f), INLAY(-.143f, .572f), 0xc0fc84);
        tri(INLAY(.034f, .217f), INLAY(.016f, .553f), INLAY(.182f, .573f), 0xfada88);
    } else if (area == SPINE) {
        tri(INLAY(-.65f, -.324f), INLAY(-.324f, .257f), INLAY(.05f, -.324f), 0x87ceff);
        x += .015f * side; // The near mountain, in front of the far one
        tri(INLAY(-.396f, -.324f), INLAY(.134f, .582f), INLAY(.614f, -.324f), 0xb6e9fd);
        x += .03f * side;
        tri(INLAY(-.192f, .024f), INLAY(.134f, .582f), INLAY(.426f, .031f), 0xffffff);
    } else if (area == BELLBOUGH) {
        // Two mouths of the copper line on the approach from Wick.
        for (int s = -1; s <= 1; s += 2) {
            float h = .25f * s;
            quad(INLAY(-.48f, h - .061f), INLAY(.047f, h - .061f), INLAY(.047f, h + .061f),
                 INLAY(-.48f, h + .061f), 0xffcd75);
            x += .015f * side;
            quad(INLAY(0, h - .072f), INLAY(.47f, h - .19f), INLAY(.47f, h + .19f),
                 INLAY(0, h + .072f), s > 0 ? 0x80ffea : 0xffaf61);
        }
    } else if (area == BLACKROOT) {
        quad(INLAY(-.344f, -.33f), INLAY(-.449f, .255f), INLAY(.394f, .571f), INLAY(-.146f, .018f),
             0x82ffcf);
        x += .015f * side;
        quad(INLAY(-.246f, -.388f), INLAY(.02f, -.041f), INLAY(.394f, .571f), INLAY(.409f, -.176f),
             0x49dcb9);
        x += .015f * side;
        tri(INLAY(-.477f, -.576f), INLAY(-.326f, -.569f), INLAY(.051f, .109f), 0xffdd82);
    } else if (area == BELLWATER) {
        for (int n = -1; n <= 1; n++) {
            float u = .325f * n, v = n ? .238f : .508f;
            quad(INLAY(u - .121f, v), INLAY(u + .134f, v), INLAY(u + .082f, -.128f),
                 INLAY(u - .088f, -.252f), n ? 0x64dffc : 0xf2ffff);
        }
        quad(INLAY(-.46f, -.363f), INLAY(.49f, -.279f), INLAY(.292f, -.42f), INLAY(-.11f, -.523f),
             0xd9fbff);
    } else {
        // Brindlewick's bell has no clapper.
        quad(INLAY(-.406f, -.186f), INLAY(-.277f, .302f), INLAY(.277f, .302f), INLAY(.406f, -.186f),
             0xffda79);
        tri(INLAY(-.3f, .29f), INLAY(0, .517f), INLAY(.3f, .29f), 0xffda79);
        quad(INLAY(-.54f, -.368f), INLAY(-.398f, -.18f), INLAY(.398f, -.18f), INLAY(.54f, -.368f),
             0xfff5b0);
    }
#undef INLAY
}

void roadArch(int site) {
    int start = nv;
    const Site *s = &sites[site];
    float x = s->x, z = s->z, y = countryGround(s->area, x, z);
    int area = sites[gateAt(site)->other].area;
    Color tile = area == BELLBOUGH   ? 0x784458
                 : area == BLACKROOT ? 0x167365
                 : area == SPINE     ? 0x475392
                 : area == BELLWATER ? 0x1f6592
                 : area == WINDMERE  ? 0xb44141
                                     : 0x993558;
    for (int j = -1; j <= 1; j += 2) {
        float u = z + 2.085f * j;
        box3(x, y - 1.54f, u, .53f, 2.43f, .52f, 0x676473);
        box3(x, y + .791f, u, .566f, .187f, .566f, 0xa99383);
        box3(x, y + .941f, u, .306f, 3.6f, .312f, 0x53333c);
        box3(x, y + 4.031f, u, .447f, .251f, .435f, 0xffc373);
        for (int k = -1; k <= 1; k += 2) {
            taper(x + k * .41f, y + 2.12f, u, .26f, .26f, .67f, 6,
                  area == BLACKROOT ? 0x6fffd8
                  : area == SPINE   ? 0xbdeaff
                                    : 0xffcc64);
            taper(x + k * .41f, y + 2.785f, u, .348f, .091f, .35f, 6, 0x44506a);
            limb((V){x + k * .22f, y + 3.093f, u}, (V){x + k * .22f, y + 4.342f, z + j * .64f},
                 .131f, .128f, 5, 0x6e3934);
        }
    }
    box3(x, y + 4.28f, z, .515f, .418f, 2.83f, 0x472e38);
    box3(x, y + 4.656f, z, .635f, .193f, 3.07f, 0xeaba62);
    box3(x, y + 4.841f, z, 1.01f, .152f, 3.33f, shade(tile, .76f));
    box3(x, y + 5.82f, z, .136f, .16f, 2.55f, 0xe5a560);
    for (int k = -1; k <= 1; k += 2) {
        float ridge = z + k * 2.43f, tip = z + k * 3.33f;
        quad((V){x + k * 1.01f, y + 4.99f, z - 3.33f}, (V){x + k * 1.01f, y + 4.99f, z + 3.33f},
             (V){x, y + 5.93f, z + 2.43f}, (V){x, y + 5.93f, z - 2.43f},
             shade(tile, k > 0 ? 1.28f : 1.05f));
        tri((V){x, y + 5.93f, ridge}, (V){x + 1.01f, y + 4.99f, tip},
            (V){x - 1.01f, y + 4.99f, tip}, tile);
        taper(x, y + 5.94f, ridge, .113f, .028f, .55f, 5, 0xffde84);
        for (int i = -1; i <= 1; i += 2) {
            limb((V){x, y + 5.936f, ridge}, (V){x + 1.01f * i, y + 4.989f, tip}, .087f, .074f, 4,
                 0xffcb72);
            float l = x + i * .46f, d = z + k * 2.787f;
            quad((V){l, y + 4.27f, d - .272f}, (V){l, y + 4.27f, d + .272f},
                 (V){l, y + 3.19f, d + .272f}, (V){l, y + 3.19f, d - .272f}, shade(tile, 1.34f));
            tri((V){l, y + 3.2f, d - .272f}, (V){l, y + 3.2f, d + .272f}, (V){l, y + 2.888f, d},
                0xffc860);
            l += i * .03f;
            quad((V){l, y + 3.35f, d}, (V){l, y + 3.61f, d + .157f}, (V){l, y + 3.863f, d},
                 (V){l, y + 3.61f, d - .157f}, 0xffdf88);
        }
        roadSeal(x, y + 4.849f, z, k, area, tile);
    }
    if (gateAt(site)->dz)
        for (int i = start; i < nv; i++) {
            float u = verts[i].x - x;
            verts[i].x = x + verts[i].z - z;
            verts[i].z = z - u;
        }
}
