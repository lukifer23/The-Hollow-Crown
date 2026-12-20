#include "render.h"
#include <stdlib.h>

// Most of the colour in Windmere is concentrated at the edge of the
// silhouette. Branches, blossom and fruit use the same seeded survey.
static void crown(float x, float y, float z, float h, Color color) {
    taper(x, y, z, .55f * h, 1.38f * h, 1.13f * h, 6, shade(color, .77f));
    taper(x, y + 1.13f * h, z, 1.38f * h, .53f * h, 1.11f * h, 6, color);
}
void canopy(Tree b, float y) {
    float x = b.x, z = b.z, h = b.size;
    bool birch = b.kind == TREE_BIRCH, apple = b.kind == TREE_APPLE_TREE;
    Color bark = birch ? 0xe3ccb0 : 0x633c3c;
    float a = x * .581f + z * .41f;
    if (b.kind == TREE_FERN || b.kind == TREE_FAN) {
        woodTree(b,y);
        return;
    }
    if (b.kind == TREE_CRYSTAL || b.kind == TREE_SNOW) {
        frostPine(b, y);
        return;
    }
    if (b.kind == TREE_CEDAR) {
        taper(x, y - .71f, z, .33f * h, .102f * h, 6.93f * h, 6, 0x4e3d4c);
        for (int j = 0; j < 5; j++) {
            float k = 1 - j * .132f;
            taper(x, y + h * (1.59f + j * 1.27f), z, k * 2.33f * h, 0, h * 3.49f, 7,
                  shade(0x1e5d62, 1.f + .16f * j));
        }
        return;
    }
    float height = birch ? 4.31f : 2.28f;
    taper(x, y - .62f, z, .284f * h, .141f * h, height * h + .67f, 6, bark);
    if (birch) {
        for (int i = 0; i < 4; i++)
            taper(x, y + (.46f + .68f * i) * h, z, (.277f - .019f * i) * h, (.27f - .019f * i) * h,
                  .093f * h, 6, 0x614449);
        taper(x, y + 2.418f * h, z, .73f * h, 1.43f * h, 1.679f * h, 6, 0x708838);
        taper(x, y + 4.089f * h, z, 1.43f * h, .32f * h, 2.657f * h, 6, 0xc6b441);
        return;
    }
    Color leaves = apple ? 0x82ac3b : 0xdd858c;
    for (int i = 0; i < 3; ++i) {
        float w = a + 2 * PI * i / 3;
        float u = x + cosf(w) * 1.13f * h, v = z + sinf(w) * 1.13f * h;
        limb((V){x, y + 1.36f * h, z}, (V){u, y + 2.64f * h, v}, .184f * h, .094f * h, 5, bark);
        crown(u, y + (1.97f + .126f * i) * h, v, h * .862f, shade(leaves, 1 - .115f * i));
        if (apple) {
            for (int j = 0; j < 3; ++j) {
                float t = w - .67f + .76f * j;
                float X = u + .99f * h * cosf(t), Z = v + .99f * h * sinf(t);
                float Y = y + h * (2.42f + .128f * i + .24f * cosf(j * 2.44f));
                taper(X, Y, Z, .082f, .17f, .144f, 5, 0xaf2722);
                taper(X, Y + .139f, Z, .169f, .112f, .157f, 5, 0xf34922);
                tri((V){X, Y + .252f, Z}, (V){X + .116f, Y + .382f, Z + .054f},
                    (V){X - .028f, Y + .411f, Z + .096f}, 0x587335);
            }
        }
    }
    crown(x, y + 3.08f * h, z, h, shade(leaves, 1.15f));
}

static float drawRand(uint32_t *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return (*seed >> 8) * (1.f / 16777216);
}

void fieldPlants(int a, int X, int Z) {
    bool farm = a == WINDMERE;
    unsigned seed = 17403u * X + Z * 3299u;
    for (int i = 0; i < (a == SPINE ? 21 : a == BLACKROOT ? 72 : 102); i++) {
        float x = X + drawRand(&seed) * 16, z = Z + drawRand(&seed) * 16;
        if (dist(x, z - 25) > 57 || landscapeBlocks(a, x, z, .15f, 0) || onTrail(a, x, z, 0))
            continue;
        float h = .182f + .433f * drawRand(&seed), y = countryGround(a, x, z) - .068f;
        bool lavender = farm && z < 9 && x < -2;
        Color leaf = a == BLACKROOT ? 0x2faa9b : a == SPINE ? 0x6385b1 : farm ? 0xc4b349 : 0x458d6c;
        for (int j = -1; j <= 1; j++) {
            float u = x + .118f * j;
            tri((V){u - .12f, y, z}, (V){u + .09f, y, z - .042f},
                (V){u + .203f * j, y + h, z + .13f}, shade(leaf, .93f + .247f * j));
        }
        if (lavender || drawRand(&seed) < .21f) {
            Color c = a == BLACKROOT ? (i % 3 ? 0x85fff4 : 0xff8bda) : a == SPINE ? 0xff8665 : lavender ? 0xad84ce : farm ? 0xffed90 : 0x99fffa;
            taper(x, y + h * .55f, z + .061f, .103f, .076f, lavender ? .45f : .193f, 4, c);
        }
    }
    if (!farm)
        return;
    // Harvest rows outside the western mill. Two-sided stalks read at distance.
    for (int j = 0; j < 13; ++j)
        for (int i = 0; i < 26; ++i) {
            float x = -37 + j * .71f, z = 16 + i * .78f;
            if (x < X || x >= X + 16 || z < Z || z >= Z + 16)
                continue;
            float y = countryGround(a, x, z) - .08f, h = 1.08f + .23f * sinf(x - z);
            tri((V){x - .23f, y, z}, (V){x + .31f, y, z - .17f}, (V){x + .12f, y + h, z}, 0xe6a947);
            tri((V){x - .27f, y + .57f, z}, (V){x + .29f, y + .55f, z},
                (V){x - .084f, y + h + .179f, z}, 0xffdf77);
        }
}

void roadArch(int site) {
    int start = nv;
    const Site *s = &sites[site];
    float x = s->x, z = s->z, y = countryGround(s->area, x, z);
    Color tile = site == FOREST_ROAD ? 0x1b9382 : s->color == 0x9eefff ? 0x377084 : 0xa04439;
    for (int j = -1; j <= 1; j += 2) {
        float u = z + 2.085f * j;
        box3(x, y - 1.54f, u, .53f, 2.43f, .52f, 0x676473);
        box3(x, y + .791f, u, .566f, .187f, .566f, 0xa99383);
        box3(x, y + .941f, u, .306f, 3.6f, .312f, 0x53333c);
        box3(x, y + 4.031f, u, .447f, .251f, .435f, 0xffc373);
        for (int k = -1; k <= 1; k += 2) {
            taper(x + k * .41f, y + 2.12f, u, .26f, .26f, .67f, 6, site == FOREST_ROAD ? s->color : 0xffcc64);
            taper(x + k * .41f, y + 2.785f, u, .348f, .091f, .35f, 6, 0x44506a);
            limb((V){x + k * .22f, y + 3.093f, u}, (V){x + k * .22f, y + 4.342f, z + j * .64f},
                 .131f, .128f, 5, 0x6e3934);
        }
    }
    box3(x, y + 4.28f, z, .515f, .418f, 2.83f, 0x472e38);
    box3(x, y + 4.656f, z, .635f, .193f, 3.07f, 0xeaba62);
    box3(x, y + 4.841f, z, .866f, .374f, 3.2f, tile);
    box3(x, y + 5.193f, z, .552f, .296f, 2.936f, shade(tile, 1.18f));
    for (int k = -1; k <= 1; k += 2)
        limb((V){x + .56f * k, y + 4.43f, z}, (V){x + .92f * k, y + 4.43f, z}, .571f, .445f, 8,
             s->color);
    if (gateAt(site)->dz)
        for (int i = start; i < nv; i++) {
            float u = verts[i].x - x;
            verts[i].x = x + verts[i].z - z;
            verts[i].z = z - u;
        }
}
