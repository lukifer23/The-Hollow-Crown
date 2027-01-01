#include "render.h"
#ifdef DF_IOS_PORT
#include "DFKite.h"

// A post and its shelf are built contiguously. Retain the boundaries
// without moving any triangles or splitting a single island across cells.
static int first[PERCHES+1];

bool dfIslandRanges(int *start) {
    if (first[0] || first[PERCHES]!=nv) return false;
    for (int i=0;i<=PERCHES;++i) start[i]=first[i];
    return true;
}
#endif

// Sunlit top, cool shadow. Rings have matching point counts and deterministic
// ridges, with the sides narrowing into blue slate below the frost line.
static V cliff(SkyPoint p, float a, float radius, float y) {
    float r = radius * (1 + .071f * sinf(3 * a + p.x) + .042f * sinf(7 * a - p.z));
    return (V){p.x + r * sinf(a), p.y + y, p.z + r * cosf(a)};
}
#ifndef DF_IOS_PORT
// Contrasting paving stones and four points on the rim serve as a
// compass rose. Each keep uses its own enamel for the inner circle.
static void inlay(SkyPoint p, float r, int site) {
    Color colors[PERCHES] = {0x4b9579, 0xb55c44, 0x864d5a, 0x235375, 0x335688};
    Color tile = colors[site];
    taper(p.x, p.y - 12, p.z, r * .827f, r * .796f, .245f, 18, 0x5493a0);
    taper(p.x, p.y - 11.76f, p.z, r * .579f, r * .578f, .111f, 18, 0xe3ae63);
    taper(p.x, p.y - 11.67f, p.z, r * .532f, r * .53f, .082f, 18, tile);
    for (int k = 0; k < 24; ++k) {
        float a = 2 * PI * k / 24, s = sinf(a), c = cosf(a);
        V pa = {p.x + r * .612f * s, p.y - 11.73f, p.z + r * .612f * c};
        V pb = {p.x + r * .817f * s, p.y - 11.73f, p.z + r * .817f * c};
        float half = (k % 6 == 0 ? .796f : .254f);
        V v = {p.x + r * .721f * s, p.y - 11.704f, p.z + r * .721f * c};
        V left = {v.x - half * c, v.y, v.z + half * s},
          right = {v.x + half * c, v.y, v.z - half * s};
        if (k % 6 == 0) {
            pb.x += 1.35f * s;
            pb.z += 1.35f * c;
            tri(pa, pb, left, 0xfff5c2);
            tri(pa, pb, right, 0xf9aa49);
        } else
            quad(pa, left, pb, right, k % 2 ? 0x68a3a2 : 0xabccd9);
        if (k % 3)
            continue;
        float x = p.x + 3.036f * s, z = p.z + 3.036f * c;
        V u = {x - .594f * c, p.y - 11.514f, z + .594f * s};
        V w = {x + .594f * c, p.y - 11.514f, z - .594f * s};
        tri(u, w, (V){p.x + 5.17f * s, p.y - 11.506f, p.z + 5.17f * c}, shade(tile, 1.33f));
        tri(u, w, (V){p.x + 1.438f * s, p.y - 11.506f, p.z + 1.438f * c}, shade(tile, .85f));
    }
}
#endif
static void shelf(SkyPoint p, float r, int site) {
    static const float section[][2] = {{.051f, -23},    {.286f, -18.6f}, {.72f, -14.95f},
                                       {.91f, -13.07f}, {1, -12.4f},     {.97f, -12}};
    static const Color hue[] = {0x41537e, 0x536496, 0x847692, 0x436779, 0xb7ddf2};
    for (int j = 0; j < 15; j++) {
        float a = j * (2 * PI / 15), b = a + 2 * PI / 15;
        for (int k = 0; k < 5; k++) {
            Color c = shade(hue[k], .96f - .265f * sinf(a) + .104f * ((j * 7) % 3));
            V q = cliff(p, a, r * section[k][0], section[k][1]);
            V u = cliff(p, b, r * section[k][0], section[k][1]);
            V v = cliff(p, b, r * section[k + 1][0], section[k + 1][1]);
            V w = cliff(p, a, r * section[k + 1][0], section[k + 1][1]);
            tri(q, w, u, c);
            tri(w, u, v, shade(c, 1.14f));
        }
        V u = cliff(p, a, r * .97f, -12), v = cliff(p, b, r * .97f, -12);
        tri(u, v, (V){p.x, p.y - 12, p.z}, 0xdfedf5);
        if (j % 3) {
            V q = cliff(p, a, .81f * r, -13.24f);
            taper(q.x, q.y - 3.7f, q.z, .051f, .99f + sin(a) * .59f, 4.236f, 5,
                  j % 2 ? 0xb6e0f4 : 0x74c0d7);
        } else {
            V s = cliff(p, a, r * 1.21f, -15 - j * .15f);
            taper(s.x, s.y - 2, s.z, .02f, 1.14f, 2.19f, 6, 0x475172);
            taper(s.x, s.y + .19f, s.z, 1.14f, .76f, .288f, 6, 0xdde9fa);
        }
    }
#ifdef DF_IOS_PORT
    dfCompass(p, r, site);
#else
    inlay(p, r, site);
#endif
}

#ifndef DF_IOS_PORT
static void pearTree(float x, float y, float z, float scale) {
    const Color leaves[] = {0x148c75, 0x36988c, 0x65c398};
    V joint = {x - .219f, y + 1.741f * scale, z};
    limb((V){x, y, z}, joint, .69f * scale, .39f * scale, 6, 0x553444);
    for (int j = 0; j < 4; j++) {
        float a = j * 2 * PI / 3;
        float dx = j == 3 ? 0 : cosf(a) * 1.455f * scale;
        float dz = j == 3 ? 0 : sinf(a) * 1.485f * scale;
        V c = {x + dx, y + (j == 3 ? 4.13f : 2.641f + j * .234f) * scale, z + dz};
        limb(joint, c, .282f, .136f, 5, 0x854745);
        float r = scale * (j == 3 ? 1.972f : 1.617f);
        taper(c.x, c.y - .72f * scale, c.z, r * .38f, r, .84f * scale, 7, leaves[j % 3]);
        taper(c.x, c.y + .12f * scale, c.z, r, r * .65f, .812f * scale, 7, leaves[(j + 1) % 3]);
        taper(c.x, c.y + .93f * scale, c.z, r * .682f, r * .302f, .497f * scale, 7, 0xc9eeef);
        for (int k = 0; k < 3; k++) {
            float t = k * 2.094f + j;
            V v = {c.x + r * .987f * cosf(t), c.y - scale * .233f, c.z + r * .987f * sinf(t)};
            taper(v.x, v.y, v.z, .192f, .421f, .35f, 5, 0xf1932a);
            taper(v.x, v.y + .35f, v.z, .421f, .066f, .566f, 5, 0xffda43);
        }
    }
}
static void windmill(float x, float y, float z) {
    taper(x, y, z, 1.926f, 1.236f, 4.884f, 10, 0xffe8b6);
    for (int k = 0; k < 2; k++) {
        taper(x, y + .873f + 2.5f * k, z, 1.902f - .252f * k, 1.87f - .252f * k, .229f, 10,
              0xbd5542);
        for (int l = 0; l < 6; l++) {
            float a = l * PI / 3, r = k ? 1.31f : 1.576f;
            taper(x + r * sinf(a), y + 1.48f + k * 2.24f, z + r * cosf(a), .283f, .217f, .754f, 6,
                  0x282c4a);
        }
    }
    taper(x, y + 4.752f, z, 1.937f, 1.82f, .267f, 9, 0xd3643c);
    taper(x, y + 5, z, 1.846f, .154f, 1.49f, 9, 0x354f78);
    taper(x, y + 6.49f, z, .28f, .027f, .81f, 7, 0xffc45a);
}
static void nestGarden(SkyPoint p) {
    float y = p.y - 11.7f;
    for (int k = 0; k < 25; k++) {
        float a = k * 2 * PI / 25;
        V u = cliff(p, a, 6.39f, -11.45f);
        V v = cliff(p, a + .494f, 6.48f, -9.81f);
        limb(u, v, .624f, .358f, 5, k % 2 ? 0x8b4e38 : 0xa56948);
        V tip = {v.x + cosf(a), v.y + .769f, v.z + .336f};
        limb(v, tip, .355f, .021f, 4, 0xf7c55e);
    }
    for (int i = 0; i < 3; i++) {
        float a = i * 2.0944f - .216f;
        float x = p.x + 3.55f * cosf(a), z = p.z + 3.55f * sinf(a);
        taper(x, y, z, 1.321f, 1.797f, 1.283f, 9, 0xbe652b);
        taper(x, y + 1.283f, z, 1.806f, 1.676f, 1.396f, 9, 0xffb739);
        taper(x, y + 2.679f, z, 1.696f, 1.611f, .279f, 9, 0xfffaba);
        taper(x, y + 2.958f, z, 1.614f, .973f, 1.429f, 9, 0xe99431);
        taper(x, y + 4.387f, z, .978f, .248f, .69f, 9, 0xffd351);
        for (int j = 0; j < 7; j++) {
            float b = j * 2 * PI / 7;
            taper(x + 1.645f * cosf(b), y + 1.676f, z + 1.645f * sinf(b), .23f, 0, .62f, 4,
                  0x8d421f);
        }
    }
}

static void arch(SkyPoint p, bool home) {
    float y = p.y - 11.59f;
    for (int k = 0; k < (home ? 2 : 10); k++) {
        float a = home ? PI * (k + .5f) : k * 2 * PI / 10;
        float h = home ? 5.723f : 3.967f + 2.135f * cosf(2 * a);
        V v = cliff(p, a, home ? 4.5f : 7.155f, -11.73f);
        taper(v.x, v.y, v.z, 1.287f, .746f, h, 7, 0x694563);
        taper(v.x, v.y + .56f, v.z, 1.211f, 1.103f, .456f, 7, 0xdb7140);
        taper(v.x, v.y + h, v.z, 1.017f, .991f, .346f, 7, 0xfda54b);
        taper(v.x, v.y + h + .346f, v.z, .892f, .04f, 1.116f, 7, 0xffdc73);
        if (home) {
            V end = {p.x, y + 7.321f, p.z};
            limb((V){v.x, v.y + h, v.z}, end, .491f, .262f, 6, 0x703855);
            limb((V){v.x, v.y + h + .786f, v.z}, end, .292f, .237f, 6, 0xffce71);
        } else {
            float b = a + PI / 5;
            V top = cliff(p, a, 7.155f, -11.566f + h);
            V next = cliff(p, b, 7.155f, -11.566f + 3.967f + 2.135f * cosf(2 * b));
            V loop = {(top.x + next.x) * .5f, (top.y + next.y) * .5f - .72f,
                      (top.z + next.z) * .5f};
            limb(top, loop, .163f, .139f, 4, 0xf8aa37);
            limb(loop, next, .139f, .163f, 4, 0xf8aa37);
            V seal = {loop.x, loop.y - .715f, loop.z};
            taper(seal.x, seal.y, seal.z, .487f, .27f, .734f, 5, 0x68ddd9);
        }
    }
    if (!home) {
        taper(p.x, y, p.z, 3, 2.459f, .639f, 12, 0x704963);
        taper(p.x, y + .639f, p.z, 2.045f, 3.172f, 2.083f, 12, 0x23669a);
        taper(p.x, y + 2.722f, p.z, 3.174f, 3.192f, .417f, 12, 0xfdbc3f);
        taper(p.x, y + 3.139f, p.z, 2.952f, 2.782f, .17f, 12, 0x132451);
    }
}

static V cloudVertex(int x, int z) {
    float u = x * 18.47f + z * 13.31f;
    return (V){x * 13.35f, -14.7f + 1.77f * sinf(u) + 2.01f * cosf(z * 1.555f - x * .494f),
               z * 13.35f};
}
static void cloudbanks(void) {
    for (int i = -20; i < 20; i++)
        for (int j = -20; j < 20; j++) {
            V a = cloudVertex(i, j), b = cloudVertex(i + 1, j);
            V c = cloudVertex(i + 1, j + 1), d = cloudVertex(i, j + 1);
            tri(a, b, c, shade(0x91beda, 1 + (a.y + 14.7f) * .021f));
            tri(a, d, c, shade(0x9abfdb, 1 + (c.y + 14.7f) * .026f));
        }
    for (int i = 0; i < 87; i++) {
        float a = 2.4f * i, r = 15.36f * sqrtf(i);
        float x = r * cosf(a), z = r * sinf(a), y = -9.81f + 3.377f * sinf(a * 1.9f);
        for (int j = 0; j < 3; j++) {
            float u = x + (j - 1) * (8.74f + 1.31f * cosf(i)), v = z + 2.11f * j * sinf(i * 5.1f);
            float w = (j == 1 ? 11.53f : 7.441f) * (1 + .2f * sinf(i * 2.156f + j));
            float h = (j == 1 ? 5.67f : 2.93f) * (1 + .3f * cosf(1.74f * i + j));
            V lid = {u - w * .11f, y + h * 1.27f, v};
            for (int n = 0; n < 6; n++) {
                float b = n * PI / 3;
                V lo = {u + w * cosf(b), y, v + w * .821f * sinf(b)};
                V hi = {u + w * cosf(b + PI / 3), y, v + w * .821f * sinf(b + PI / 3)};
                V c = {.55f * lo.x + .45f * u, y + h, .55f * lo.z + .45f * v};
                V d = {.55f * hi.x + .45f * u, y + h, .55f * hi.z + .45f * v};
                quad((V){lo.x, -18, lo.z}, lo, hi, (V){hi.x, -18, hi.z}, 0x99b6d9);
                quad(lo, c, d, hi, shade(0xccdef1, .99f - .061f * cosf(b)));
                tri(c, d, lid, shade(0xe7ecf6, .981f + .036f * sinf(a) - .022f * cosf(b)));
            }
        }
    }
}
#endif
void buildKiteSea(void) {
#ifndef DF_IOS_PORT
    cloudbanks();
#endif
    for (int i = 0; i < PERCHES; i++) {
#ifdef DF_IOS_PORT
        first[i]=nv;
#endif
        SkyPoint p = perches[i].sky;
        shelf(p, i == SKY_HEARTH ? 12.72f : 10.62f, i);
#ifdef DF_IOS_PORT
        if (i == PEAR_WATCH)
            dfFrostOrchard(p);
        else if (i == TWIN_MILLS)
            dfTwinMills(p);
        else if (i == GOLD_ROOST)
            dfGildedNest(p);
        else if (i == SKY_HEARTH)
            dfFirstHearth(p);
        else
            dfSouthGate(p);
#else
        float y = p.y - 11.74f;
        if (i == PEAR_WATCH) {
            pearTree(p.x - 4.565f, y, p.z + 3.36f, 1.13f);
            pearTree(p.x + 4.793f, y, p.z + .131f, .967f);
            pearTree(p.x - 2.296f, y, p.z - 4.855f, 1.018f);
        } else if (i == TWIN_MILLS) {
            windmill(p.x - 4.56f, y, p.z + .57f);
            windmill(p.x + 4.56f, y, p.z - .57f);
        } else if (i == GOLD_ROOST)
            nestGarden(p);
        else
            arch(p, i == WIND_DOOR);
#endif
    }
#ifdef DF_IOS_PORT
    first[PERCHES]=nv;
#endif
}
