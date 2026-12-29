#include "render.h"

// Between the walking range and the horizon a sunlit gap between trees
// can still cover several pixels. Retain the foot, shade, tier heights,
// overhangs and lateral growth of each tree. A crossed pair gives the
// stem some width from every compass direction.
static void stem(float x, float y, float z, float r, float h, Color bark) {
    V tip = {x, y + h, z};
    tri((V){x - r, y - .61f, z - r}, (V){x + r, y - .61f, z + r}, tip, bark);
    tri((V){x + r, y - .61f, z - r}, (V){x - r, y - .61f, z + r}, tip, shade(bark, .78f));
}

static void fir(Tree t, float y, bool village) {
    float x = t.x, z = t.z, h = t.size;
    bool cedar = t.kind == TREE_CEDAR;
    stem(x, y, z, h * .322f, h * 4.6f, 0x704234);
    if (village) {
        Color c = t.kind == TREE_PINE ? 0x244e51 : 0x206353;
        for (int j = 0; j < 3; j++)
            taper(x, y + h * (1.2f + 1.35f * j), z, h * (1.86f - j * .34f), 0, h * 3.3f, 5,
                  shade(c, 1 + j * .14f));
        return;
    }
    float skirt = fmaxf(2.18f, (cedar ? 1.62f : 1.45f) * h + .35f);
    float size = (cedar ? 9.98f : 7.1f) * h;
    float a = sinf(x * .239f - z * .774f);
    Color base = cedar                 ? (a > .13f ? 0x205c62 : 0x1e5563)
                 : t.kind == TREE_PINE ? 0x245a52
                                       : 0x23614a;
    int layers = cedar ? 4 : 3;
    for (int j = 0; j < layers; j++) {
        float u = j / (float)(layers - 1);
        float lift = skirt + u * (size - h * 3.14f - skirt);
        float r = (cedar ? 2.31f : 1.88f) * h * (1 - (cedar ? .52f : .42f) * u);
        taper(x, y + lift - .039f * h, z, r, 0, 3.179f * h, 5,
              shade(base, 1 + .46f * u + .093f * a));
    }
}

void middleTree(Tree t, bool village) {
    float x = t.x, z = t.z, h = t.size, y = ground(x, z);
    if (t.kind == TREE_BOULDER) {
        taper(x, y - .49f, z, h * 1.33f, h * .61f, h * 1.52f, 4, village ? 0x777684 : 0x777181);
        return;
    }
    if (t.kind < TREE_AMBER_TREE || t.kind == TREE_CEDAR) {
        fir(t, y, village);
        return;
    }
    if (t.kind == TREE_FERN || t.kind == TREE_FAN) {
        woodTree(t, y, true);
        return;
    }
    if (t.kind >= TREE_SNOW) {
        canopy(t, y, FIELD);
        return;
    }
    bool birch = t.kind == TREE_BIRCH;
    static const Color leaf[] = {0, 0, 0xd88540, 0x79a23f, 0, 0x86b946, 0xc9ae46, 0, 0xe48c99};
    Color c = village ? (t.kind == TREE_AMBER_TREE ? 0xd78336 : 0x67a13e) : leaf[t.kind];
    stem(x, y, z, .342f * h, h * 3.72f, birch ? 0xe4cead : 0x674039);
    float rim = h * (village ? 3.48f : 3.64f), radius = h * (birch ? 1.41f : 2.25f);
    // The same uneven crown as the near tree, so nothing changes shape on the way in.
    foliage(x, y + (village ? 1.85f : 2.09f) * h, z, radius, rim + h * (birch ? 3.11f : 1.829f) - (village ? 1.85f : 2.09f) * h, village ? 7 : 6, c);
    float dx = village ? h : sinf(x + z) * h;
    taper(x + dx, y + (village ? 4.25f : 4.03f) * h, z + (village ? 0 : .67f) * h, .96f * h, 0,
          h * (village ? 1.47f : 1.76f), 4, shade(c, 1.21f));
}
