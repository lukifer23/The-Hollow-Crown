#include "dungeon.h"

// The barge market predates the waterworks. The same long feeler and
// two wings appear on the road, in this window and on the bridge locks.
enum {
    TILE = 0x415765,
    INK = 0x20233e,
    FIR = 0x20505d,
    GLASS = 0x4eb2b2,
    WAX = 0xffc35e,
    BONE = 0xffe29c,
    RUST = 0xa54837,
    TIGER = 0xec8b32,
    COAL = 0x39263a,
    FLOOR = 0x704741
};

static void flagstone(float x, float y, float z, float w, float d, Color c) {
    quad((V){x - w, y, z - d}, (V){x + w, y, z - d}, (V){x + w, y, z + d}, (V){x - w, y, z + d}, c);
}

static void brooch(void) {
    // Blue leaded panes, cut facets radiating from a golden body
    // and two long, asymmetric antennae.
    float y = 6.71f, z = 16.4f;
    V center = {0, y, z};
    for (int i = 0; i < 24; i++) {
        float a = PI * i / 12, b = PI * (i + 1) / 12;
        V p = {3.82f * sinf(a), y + 3.82f * cosf(a), z};
        V q = {3.82f * sinf(b), y + 3.82f * cosf(b), z};
        tri(center, p, q, i % 2 ? 0x17405d : 0x1f5d70);
    }
    wheel((V){0, y, z - .037f}, 3.84f, .29f, 24, 0xb76d40);
    wheel((V){0, y, z - .056f}, 3.62f, .073f, 24, BONE);
    wheel((V){0, y, z - .058f}, 3.11f, .08f, 24, GLASS);
    for (int s = -1; s <= 1; s += 2) {
        for (int j = 0; j < 2; j++) {
            V root = {.22f * s, y + .19f, z - .26f},
              upper = {(j ? 1.75f : 2.02f) * s, y + (j ? -.4f : 1.38f), z - .21f},
              point = {(j ? 1.74f : 2.82f) * s, y + (j ? -1.98f : 1.39f), z - .17f},
              lower = {(j ? .68f : 2.34f) * s, y + (j ? -1.46f : .17f), z - .24f};
            V mid = {(j ? 1.07f : 1.73f) * s, y + (j ? -.96f : .64f), z - .51f};
            tri(root, upper, mid, 0xffed9e);
            tri(upper, mid, point, 0xffac26);
            tri(root, mid, lower, j ? 0xebb03e : 0xffc944);
            tri(mid, point, lower, j ? 0xe76520 : 0xf18d1b);
        }
        V elbow = {.76f * s, y + 1.89f, z - .19f},
          tip = {s * (s < 0 ? 2.47f : 1.f), y + 2.29f, z - .22f};
        limb((V){0, y + 1.06f, z - .26f}, elbow, .089f, .073f, 4, WAX);
        limb(elbow, tip, .082f, .052f, 4, BONE);
        plaque(tip.x, tip.y, z - .28f, .175f, 0xffffcc);
    }
    plaque(0, y + 1.07f, z - .62f, .49f, BONE);
    taper(0, y - 2.14f, z - .75f, .09f, .51f, 2.44f, 6, TIGER);
    taper(0, y + .3f, z - .75f, .51f, .24f, .42f, 6, WAX);
    for (int j = 0; j < 3; j++)
        taper(0, y - 1.53f + j * .45f, z - .75f, .23f + .076f * j, .25f + .076f * j, .128f, 6,
              0xfff69d);
}

static void floatLamp(float x, float y, float z, float r) {
#if defined(__APPLE__)
    dfInteriorFixture(x,y-.16f*r,z,3.85f+3*r,0xffb44f,1.05f,2.28f*r);
#endif
    box3(x, y + r, z, .029f, 11 - y, .027f, 0x403140);
    taper(x, y + r * .71f, z, r * .76f, .08f, r * .44f, 6, 0xa86a44);
    taper(x, y, z, r * .91f, r * .68f, r * .79f, 6, 0xffd963);
    taper(x, y - r * .88f, z, r * .44f, r * .91f, r * .88f, 6, 0xffab34);
    taper(x, y - r, z, r * .19f, r * .5f, r * .22f, 6, RUST);
    taper(x, y - r * 1.64f, z, .049f, .1f, r * .71f, 4, 0xf17538);
}
static void entry(bool west) {
    float x = west ? -13.84f : 0, z = west ? -7.25f : -16.84f;
    box3(x, -.1f, z, west ? .09f : 1.88f, 3.43f, west ? 1.88f : .09f, 0x170e24);
    for (int s = -1; s <= 1; s += 2) {
        float u = west ? x : x + 1.86f * s, v = west ? z + 1.86f * s : z;
        taper(u, 0, v, .34f, .29f, 3.36f, 6, 0x684547);
        taper(u, 2.38f, v, .34f, .34f, .2f, 6, WAX);
        floatLamp(west ? u + .56f : u, 2.07f, west ? v : v + .56f, .284f);
        V foot = {west ? u + .07f : u, 2.78f, west ? v : v + .07f}, top = {x, 4.48f, z};
        limb(foot, top, .31f, .17f, 5, 0xc86b35);
        // Two upward chevrons can be seen from across the canal.
        for (int i = 0; i < 2; i++)
            limb((V){west ? x + .11f : x + .69f * s, 1.31f + i * .56f,
                     west ? z + .69f * s : z + .11f},
                 (V){west ? x + .11f : x, 1.77f + i * .56f, west ? z : z + .11f}, .075f, .075f, 4,
                 BONE);
    }
    for (int i = 0; i < 3; i++)
        box3(x + (west ? .8f - i * .21f : 0), .033f, z + (west ? 0 : .8f - i * .21f),
             west ? .069f : 1.52f, .015f, west ? 1.52f : .069f, 0xae7662);
}

// The merchants rolled the bright edges down at night. Small room
// repeats use a single sheet for each slope and shadow, no alpha.
static void awning(int s, float z, int shadeId) {
    float x = s * 11.37f;
    Color a = shadeId ? 0x1b8985 : RUST, b = shadeId ? 0x69d4b0 : 0xff9e3d;
    box3(12.73f * s, 0, z, 1.46f, .99f, 1.68f, 0x674049);
    box3(12.7f * s, .95f, z, 1.56f, .17f, 1.71f, 0xaf6753);
    box3(13.77f * s, 1.15f, z, .2f, 3.71f, 1.61f, COAL);
    for (int j = 0; j < 6; j++) {
        Color c = j % 2 ? a : b;
        float u = z - 1.71f + j * .57f;
        quad((V){x, 3.05f, u}, (V){x, 3.05f, u + .57f}, (V){14 * s, 4.79f, u + .57f},
             (V){14 * s, 4.79f, u}, c);
        quad((V){x, 3.05f, u}, (V){x, 3.05f, u + .57f}, (V){x, 2.82f, u + .5f},
             (V){x, 2.82f, u + .07f}, shade(c, .79f));
        tri((V){x, 2.82f, u + .07f}, (V){x, 2.82f, u + .5f}, (V){x, 2.63f, u + .284f}, BONE);
    }
    box3(s * 11.59f, 1.09f, z - 1.58f, .089f, 2.05f, .078f, 0x793d32);
    for (int j = 0; j < 3; j++) {
        float v = z + (j - 1) * .77f;
        taper(s * 12.68f, 1.11f, v, .3f, .37f, .23f, 6, j % 2 ? 0x8b5140 : 0xd68a53);
        taper(s * 12.68f, 1.34f, v, .37f, .16f, j == shadeId ? .6f : .36f, 6,
              j % 2 ? 0xb86d53 : 0xee9755);
    }
}

static void street(int s) {
    // The arcade continues beyond both ends of the canal.
    box3(s * 14.22f, -1.95f, 0, .19f, 14, 17.26f, TILE);
    box3(0, -.004f, s * 17.23f, 14.19f, 12, .19f, s > 0 ? 0x493e58 : 0x44384d);
    for (int i = -2; i <= 2; i++) {
        float z = i * 6.32f;
        box3(s * 13.97f, .14f, z, .23f, 8.74f, .51f, 0x654f5f);
        limb((V){s * 14, 5.35f, z}, (V){s * 9.1f, 10.94f, z}, .36f, .29f, 6, 0x915949);
        box3(s * 6.54f, 10.9f, z, 6.55f, .39f, .35f, 0x543449);
        if (i != 0) {
            floatLamp(s * 8.7f, 6.53f + (i % 2) * .34f, z, .54f);
            floatLamp(s * 5.77f, 5.76f - (i % 2) * .63f, z - .65f, .29f);
        }
    }
    for (int i = 0; i < 3; i++)
        awning(s, 5.4f + i * 3.44f, (s > 0) ^ (i % 2));

    // A landing pier and piles give the flood a clear edge.
    flagstone(0, 0, 10.1f * s, 14.05f, 6.97f, 0x453748);
    for (int j = 0; j < 14; j++)
        for (int i = 0; i < 7; i++) {
            float x = -13 + 2 * j, z = s * (4.13f + i * 2);
            float glow = .87f + .044f * ((j * 13 + i * 7) % 6);
            Color c =
                s < 0 ? (j == 6 || j == 7 ? 0x985f46 : 0x624d54) : (i >= 3 ? 0x407473 : 0x3c616e);
            flagstone(x, .006f, z, .989f, .987f, shade(c, glow));
        }
    for (int j = 0; j < 26; j++) {
        float x = -13.48f + 1.079f * j;
        box3(x, -1.33f, 3.47f * s, .522f, 1.36f, .33f, shade(0x774049, .8f + .12f * (j % 4)));
    }
    for (int j = 0; j < 7; j++) {
        float x = -12 + 4 * j;
        if (fabsf(x) < 2)
            continue;
        flagstone(x, .017f, s * 4.13f, .11f, .82f, 0xe3a65a);
    }
    for (int j = 0; j < 2; j++) {
        float u = 3.22f + j * .41f;
        box3(u * s, .851f, 15.61f, .066f, 2.62f, 1.26f, 0xffb843);
    }
    // A cross beam for the two independently counterweighted leaves.
    box3(s * 12.21f, -.14f, -11, .5f, 5.4f, 1.23f, 0x4b3444);
    box3(s * 12.21f, 4.68f, -11, .74f, .47f, 1.43f, 0xa65c46);
    box3(s * 12.21f, .95f, -11, .56f, .175f, 1.27f, 0xde8946);
    box3(s * 13.84f, -2, 0, .19f, 5.08f, 3.06f, 0x142038);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 12, b = a + PI / 12;
        float x = 13.61f * s;
        quad((V){x, 1.39f + 3 * sinf(a), 3 * cosf(a)}, (V){x, 1.39f + 3 * sinf(b), 3 * cosf(b)},
             (V){x, 1.39f + 3.49f * sinf(b), 3.45f * cosf(b)},
             (V){x, 1.39f + 3.49f * sinf(a), 3.45f * cosf(a)}, i % 2 ? 0x765169 : 0x966974);
        tri((V){x + .01f * s, 1.39f, 0}, (V){x + .01f * s, 1.39f + 3 * sinf(b), 3 * cosf(b)},
            (V){x + .01f * s, 1.39f + 3 * sinf(a), 3 * cosf(a)}, 0x142038);
    }
    for (int i = 0; i < 6; i++)
        box3(s * 13.52f, -1.68f, (i - 2.5f) * .93f, .052f, 5.33f - fabsf(i - 2.5f) * .23f, .07f,
             0x684758);

    // The bag office. Loose sheets hang below a striped pelmet.
    for (int j = 0; j < 4; j++) {
        float u = (.97f + j * 1.94f) * s;
        Color c = j % 2 ? 0x2d988f : 0x2c6472;
        quad((V){u - .97f, 3.22f, 14.21f}, (V){u + .97f, 3.22f, 14.21f}, (V){u + .97f, 4.24f, 17},
             (V){u - .97f, 4.24f, 17}, c);
        tri((V){u - .97f, 3.22f, 14.21f}, (V){u + .97f, 3.22f, 14.21f}, (V){u, 2.54f, 14.21f}, c);
        box3(u, 1.28f, 16.03f, .82f, 1.33f, .031f, 0xbc7342);
        for (int i = 0; i < 3; i++)
            box3(u + (i - 1) * .43f, 1.35f + (j % 2) * .19f, 15.94f, .16f, .61f - .09f * i, .047f,
                 i % 2 ? WAX : BONE);
        box3(u + .91f, 1.19f, 14.55f, .088f, 2.12f, .09f, FLOOR);
    }
    for (int j = 0; j < 6; j++) {
        float u = -12 + j * 4;
        float f = 5.51f + .014f * u * u;
        limb((V){u, f, s * 3.67f}, (V){u + 4, f + .112f * u + .224f, s * 3.67f}, .034f, .034f, 3,
             FLOOR);
        for (int i = 0; i < 3; i++) {
            float x = u + .59f + i * 1.32f, y = 5.51f + .014f * x * x;
            if (fabsf(x) < 3.58f)
                continue;
            tri((V){x - .47f, y, s * 3.67f}, (V){x + .47f, y, s * 3.67f},
                (V){x, y - 1.03f + .09f * i, s * 3.67f}, (i + j) % 2 ? 0xe06d37 : 0x51c7ac);
        }
    }
}

void underfairHall(void) {
    for (int s = -1; s <= 1; s += 2)
        street(s);
    flagstone(0, 11.93f, 0, 14.1f, 17.07f, INK);
    flagstone(0, -.84f, 0, 14.08f, 3.18f, 0x095462);
    for (int k = 0; k < 12; k++) {
        float x = -12.77f + k * 2.3f;
        flagstone(x, -.835f, 0, 1.11f, 2.99f, k % 3 ? 0x137285 : 0x2c857c);
    }
    box3(0, 0, 15.66f, 8, 1.21f, 1.34f, 0x633847);
    box3(0, 1.11f, 15.66f, 8.07f, .16f, 1.41f, 0xaf603e);
    brooch();
    entry(false);
    entry(true);
    box3(6.8f, 0, 12.4f, 1.33f, .96f, .66f, 0x663e35);
    box3(6.8f, .96f, 12.4f, 1.44f, .11f, .73f, 0xb56b43);
    box3(6.8f, 1.07f, 12.36f, 1.07f, .046f, .32f, 0xf1b651);
    markCargo();
    for (int j = 0; j < 24; j++)
        box3(5.78f + j * .09f, 1.121f, 12.15f, .012f, .006f, j % 4 ? .07f : .12f, COAL);
    floatLamp(6.8f, 2.81f, 12.4f, .49f);
    for (int n = FREIGHT_1; n <= FREIGHT_6; n++) {
        const Site *s = &sites[n];
        float x = s->x, z = s->z;
        box3(x, 0, z, 1.1f, .13f, .77f, COAL);
        box3(x, .13f, z, 1.03f, .71f, .65f, n <= FREIGHT_3 ? 0x6c433d : 0x554051);
        box3(x, .84f, z, 1.12f, .1f, .76f, 0x915e4a);
        // Dots on both faces and a knotted seam down each edge.
        int num = goodAt(n);
        for (int side = -1; side <= 1; side += 2) {
            box3(x, .217f, z + side * .672f, .78f, .54f, .036f, 0x312639);
            for (int j = 0; j < num; j++) {
                float u = x + .219f * (2 * (j % 3) + 1 - (num > 3 ? 3 : num));
                float y = .49f + (num <= 3 ? 0 : j < 3 ? .124f : -.124f);
                wheel((V){u, y, z + side * .722f}, .106f, .103f, 6, WAX);
            }
        }
        floatLamp(x, 4.1f, z, .343f);
    }
    box3(0, 5.03f, -11.04f, 12.21f, .3f, .28f, 0x854332);
    for (int s = -1; s <= 1; s += 2) {
        for (int j = 0; j < 3; j++) {
            float x = s * (1.84f + j * 4.1f);
            limb((V){x, 5.33f, -11.04f}, (V){x - 1.61f * s, 7.46f, -11.04f}, .13f, .13f, 5,
                 0x6a4642);
        }
        for (int k = 0; k < 2; k++)
            flagstone(s * (1.66f + k * .15f), .016f, -10.39f, .047f, 6.49f, 0xe19546);
        // Amber tiles count the hooks at the approach to each basket.
        int side = s > 0;
        for (int i = 0; i < panHooks(side); i++)
            dais(5 * s + .67f * (i - (panHooks(side) - 1) * .5f), .023f, -6.07f, .275f, .095f, 8,
                 side ? 0xaaf9df : WAX);
        for (int j = 0; j < 2; j++)
            box3(s * 5.04f, 7, -4.47f + j * .32f, .34f, 4, .075f, 0x845347);
    }
}
