#include "dungeon.h"

void beetleLamp(V p) {
    for (int s = -1; s <= 1; s += 2) {
        V grip = {p.x + .129f * s, p.y, p.z};
        limb(p, grip, .029f, .029f, 5, 0x734039);
        limb(grip, (V){grip.x, p.y - .224f, p.z}, .018f, .018f, 4, 0x873338);
    }
    taper(p.x, p.y - .554f, p.z, .086f, .164f, .087f, 6, BRONZE);
    taper(p.x, p.y - .467f, p.z, .139f, .188f, .156f, 6, 0xffac3c);
    taper(p.x, p.y - .311f, p.z, .188f, .127f, .131f, 6, 0xffed82);
    taper(p.x, p.y - .18f, p.z, .164f, .06f, .061f, 6, COPPER);
}
// All six loads have a real silhouette on the stall, in both hands and on
// the bridge. The art and weight follow one bundle through all three places.
static void parcel(int n) {
    switch (n) {
    case 1:
        taper(0, 0, 0, .441f, .441f, .1f, 8, 0xce763b);
        taper(0, .1f, 0, .339f, .339f, .65f, 8, 0xe45439);
        for (int i = 0; i < 5; i++)
            taper(0, .15f + .125f * i, 0, .356f, .346f, .036f, 8, 0xffad62);
        taper(0, .75f, 0, .441f, .441f, .136f, 8, 0xd7783d);
        taper(0, .886f, 0, .143f, .143f, .037f, 6, 0x643838);
        break;
    case 2:
        box3(0, 0, 0, .41f, .68f, .35f, 0x186670);
        box3(0, .65f, 0, .46f, .16f, .39f, 0x35a293);
        for (int s = -1; s <= 1; s += 2) {
            box3(s * .321f, 0, 0, .036f, .831f, .402f, 0xffca5e);
            V tip = {0, .21f, .36f * s};
            tri(tip, (V){-.2f, .4f, .36f * s}, (V){-.17f, .55f, .36f * s}, 0x94fac2);
            tri(tip, (V){.2f, .41f, .36f * s}, (V){.16f, .68f, .36f * s}, 0xffdd7a);
        }
        break;
    case 3:
        taper(0, 0, 0, .34f, .45f, .38f, 7, 0xb67536);
        taper(0, .37f, 0, .48f, .5f, .096f, 8, 0xfbbd57);
        for (int k = 0; k < 5; k++) {
            float a = k * PI * .5f, x = k < 4 ? .267f * sinf(a) : 0,
                  z = k < 4 ? .267f * cosf(a) : 0;
            float h = k < 4 ? .45f : .637f;
            Color c = k == 1 ? 0xffab21 : 0xf2472d;
            taper(x, h - .073f, z, .137f, .19f, .164f, 6, c);
            taper(x, h + .091f, z, .19f, .136f, .093f, 6, c);
            taper(x, h + .184f, z, .026f, .023f, .081f, 4, 0x6d4225);
        }
        break;
    case 4:
        taper(0, 0, 0, .281f, .46f, .41f, 8, 0xf99426);
        taper(0, .41f, 0, .46f, .265f, .318f, 8, 0xffc13e);
        taper(0, .707f, 0, .29f, .336f, .127f, 8, 0x712639);
        taper(0, .83f, 0, .336f, .253f, .073f, 8, 0x9b6641);
        taper(0, .367f, 0, .472f, .465f, .096f, 8, 0x8c3b34);
        break;
    case 5:
        for (int i = 0; i < 4; i++) {
            box3(0, i * .19f, 0, i % 2 ? .42f : .449f, .18f, .345f,
                 i == 0   ? 0x794997
                 : i == 1 ? 0x41848c
                 : i == 2 ? 0xcb4848
                          : 0x67c3ae);
            box3(0, .041f + i * .19f, 0, .362f, .069f, .359f, 0xebae53);
        }
        box3(0, 0, 0, .055f, .777f, .381f, 0xffe7af);
        break;
    case 6:
        for (int s = -1; s <= 1; s += 2) {
            wheel((V){0, .49f, .21f * s}, .436f, .187f, 12, s < 0 ? 0xd58239 : 0xffba4c);
            for (int j = 0; j < 3; j++) {
                float a = j * PI / 3;
                limb((V){.288f * sinf(a), .49f + .288f * cosf(a), .21f * s},
                     (V){-.288f * sinf(a), .49f - .288f * cosf(a), .21f * s}, .043f, .057f, 4,
                     0xac5635);
            }
        }
        limb((V){0, .49f, -.283f}, (V){0, .49f, .281f}, .17f, .17f, 6, 0x7e3f36);
        for (int j = 0; j < 12; j++) {
            float a = j * PI / 6;
            box3(.426f * sinf(a), .406f + .426f * cosf(a), 0, .083f, .168f, .217f,
                 j % 2 ? 0xe49539 : 0xc2743a);
        }
        break;
    }
}
void freight(V p, int n, float scale, float angle) {
    int start = nv;
    parcel(n);
    float s = sinf(angle) * scale, c = cosf(angle) * scale;
    for (int j = start; j < nv; j++) {
        Vertex *v = verts + j;
        float x = v->x, z = v->z;
        v->x = p.x + c * x + s * z;
        v->z = p.z + c * z - s * x;
        v->y = p.y + scale * v->y;
    }
}

static void pan(unsigned w, int side) {
    Site s = sites[SHORT_PAN + side];
    float x = s.x, z = s.z;
    unsigned mask = panGoods(w, side);
    int count = __builtin_popcount(mask), max = panHooks(side);
    bool done = correctLoad(w, side);
    Color light = done ? 0xa4ffce : side ? 0x66dff8 : 0xffcb70;
    float h = .673f - .044f * panTotal(mask);
    box3(x, h, z, 1.26f, .13f, .97f, 0x692e36);
    box3(x, h + .13f, z, 1.23f, .12f, .89f, 0xbd7246);
    for (int i = 0, j = 0; i < 6; i++)
        if (mask & (1u << i)) {
            float u = x + .724f * (j - (count - 1) * .5f);
            freight((V){u, h + .25f, z}, i + 1, .716f, j * .37f);
            ++j;
        }
    for (int d = -1; d <= 1; d += 2) {
        float u = x + 1.19f * d;
        for (int k = -1; k <= 1; k += 2)
            limb((V){u, h + .05f, z + .89f * k}, (V){u, 3.39f, z}, .047f, .047f, 4, 0xdf9253);
        box3(u, h + .187f, z, .057f, .38f, .939f, 0x88463c);
        box3(x, h + .367f, z + .89f * d, 1.23f, .116f, .045f, 0x954f42);
        limb((V){u, 3.39f, z}, (V){x, 3.94f, z}, .055f, .055f, 4, 0xfaac59);
    }
    box3(x, 3.94f, z, .046f, 7.07f, .046f, 0x845639);
    // A number of hooks and an inscribed target above each basket.
    box3(x, 2.19f, z, 1.05f, .91f, .11f, 0x322139);
    box3(x, 2.19f, z, 1.068f, .073f, .122f, light);
    int target = panNeed(side);
    for (int j = 0; j < target; j++) {
        int row = j / 5, k = j % 5;
        float u = x + .313f * (k - 2);
        wheel((V){u, 2.844f - row * .285f, z - .123f}, .114f, .114f, 6, light);
    }
    for (int i = 0; i < max; i++) {
        float u = x + .65f * (i - (max - 1) * .5f);
        wheel((V){u, 2.02f, z}, .18f, i < count ? .18f : .046f, 8, light);
    }
}

// The hinge runs along each *side* of the lane. The player sees the
// stranded pair through the open gap between two raised leaves.
static V plank(int side, float z, float d, float h, float c, float s) {
    return (V){side * (1.909f - d * c + h * s), .025f + d * s + h * c, z};
}
static void leaf(int side, float open) {
    float a = open * 1.317f, c = cosf(a), s = sinf(a);
    float x = side * 1.911f;
    limb((V){x, -.065f, -3.27f}, (V){x, -.065f, 3.27f}, .141f, .141f, 6, 0x743336);
    for (int i = 0; i < 17; i++) {
        float z = i * .378f - 3.21f;
        quad(plank(side, z, 0, 0, c, s), plank(side, z, 1.91f, 0, c, s),
             plank(side, z + .373f, 1.91f, 0, c, s), plank(side, z + .373f, 0, 0, c, s),
             i % 2 ? 0x98553f : 0xb16c42);
    }
    for (int k = 0; k < 2; k++) {
        float d = k ? 1.84f : .187f;
        limb(plank(side, -3.21f, d, .016f, c, s), plank(side, 3.21f, d, .016f, c, s), .035f, .035f,
             4, k ? 0xffdb6b : 0xe6a74d);
    }
    for (int i = -1; i <= 1; i += 2) {
        float z = i * 3.18f;
        limb(plank(side, z, 0, 0, c, s), plank(side, z, 1.916f, 0, c, s), .074f, .074f, 5,
             0x69353e);
        limb((V){x, 0, 0}, (V){x, 0, z}, .093f, .093f, 5, 0x69353e);
        limb((V){x, .813f, 0}, (V){x, 0, z}, .046f, .047f, 4, 0xd68039);
    }
    taper(x, .036f, 0, .137f, .097f, .834f, 5, 0x69353e);
    taper(x, .87f, 0, .163f, 0, .213f, 5, SUNLIT);
}
static void horn(float x, float z) {
    taper(x, 0, z, .44f, .327f, .125f, 8, BRONZE);
    taper(x, .123f, z, .145f, .128f, .936f, 8, COPPER);
    V neck = {x, 1.09f, z};
    limb(neck, (V){x, 1.24f, z - .213f}, .13f, .186f, 6, SUNLIT);
    limb((V){x, 1.24f, z - .213f}, (V){x, 1.381f, z - .467f}, .152f, .288f, 8, COPPER);
    limb((V){x, 1.381f, z - .467f}, (V){x, 1.46f, z - .597f}, .288f, .434f, 9, SUNLIT);
    limb((V){x, 1.46f, z - .597f}, (V){x, 1.475f, z - .617f}, .367f, .367f, 9, 0x472333);
}
void fairScene(const Game *g) {
    unsigned w = g->p.amber;
    for (int i = FREIGHT_1; i <= FREIGHT_6; i++) {
        float x = sites[i].x, z = sites[i].z;
        int n = goodAt(i);
        if (n != g->caravan.carrying && goodsHere(w, n) && inView(x, z, 1.45f) &&
            !blocksView(g, (V){x, 1.915f, z}, .545f)) {
            dais(x, .956f, z, .48f, .48f, 8, 0x563a40);
            freight((V){x, .963f, z}, n, 1, 0);
        }
    }
    if (!(w & FAIR_SPAN))
        horn(.78f, -4.46f);
    float opening = w & FAIR_SPAN ? (float)g->caravan.lowering / SPAN_TICKS : 1;
    opening = opening * opening * (3 - 2 * opening);
    for (int s = -1; s <= 1; s += 2) {
        if (inView(sites[SHORT_PAN + (s > 0)].x, -4.5f, 3))
            pan(w, s > 0);
        leaf(s, opening);
    }
    float t = g->tick * DT;
    for (int i = 0; i < 45; i++) {
        float x = fmodf(i * 4.73f + t * 1.04f, 26) - 13;
        float z = -2.79f + fmodf(i * 3.15f, 5.61f);
        float h = -.82f + .019f * sinf(t * 2 + i * .47f);
        float u = .32f + .12f * (i % 4);
        tri((V){x - u, h, z}, (V){x + u, h, z}, (V){x, h, z + .089f}, i % 7 ? 0x65cec3 : 0xf8cf76);
    }
}
