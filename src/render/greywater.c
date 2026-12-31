#include "dungeon.h"

// Water follows Greywater's two shelves. The central 128 metres retain the
// village's original paint and first bridge. Only the veil itself falls.
float waterline(float x) {
    return x > 198 ? 18.65f : -.35f;
}

static void footbridge(float x) {
    float z = greyZ(x), y = waterline(x) + .61f;
    box3(x, y - .46f, z, 2.14f, .46f, 5.75f, 0x8d5b3e);
    for (int s = -1; s <= 1; s += 2) {
        float u = x + 2.16f * s;
        box3(u, y - .51f, z, .19f, .62f, 5.82f, 0x59414b);
        box3(u, y + .833f, z, .09f, .13f, 5.54f, 0x916045);
        for (int a = -2; a <= 2; a++) {
            float v = z + a * 2.67f;
            box3(u, y - 1.94f, v, .149f, 3.18f, .157f, 0x653e37);
            taper(u, y + 1.21f, v, .25f, .213f, .15f, 4, 0xd5ad71);
        }
    }
    for (int i = 0; i < 17; i++)
        quad((V){x - 2, y + .011f, z - 5.72f + i * .68f},
             (V){x + 2, y + .011f, z - 5.72f + i * .68f},
             (V){x + 2, y + .011f, z - 5.09f + i * .68f},
             (V){x - 2, y + .011f, z - 5.09f + i * .68f},
             shade(0xbc865d, .93f + .061f * sinf(i * 13.73f)));
}

// A Romanesque arch. Stone fills between the curved soffit and level deck,
// leaving the old waterway open below it.
static void vanishedBridge(void) {
    float z = -18;
    box3(128, 5.86f, z, 9.5f, .67f, 2.2f, 0x867781);
    for (int i = 0; i < 14; i++) {
        float a = PI * i / 14, b = PI * (i + 1) / 14;
        float x0 = 128 - 6.9f * cosf(a), x1 = 128 - 6.9f * cosf(b);
        float y0 = .38f + 4.81f * sinf(a), y1 = .38f + 4.81f * sinf(b);
        quad((V){x0, y0, z - 2.14f}, (V){x0, y0, z + 2.14f}, (V){x1, y1, z + 2.14f},
             (V){x1, y1, z - 2.14f}, 0x695664);
        for (int s = -1; s <= 1; s += 2) {
            float v = z + 2.14f * s;
            quad((V){x0, y0, v}, (V){x0, 5.91f, v}, (V){x1, 5.91f, v}, (V){x1, y1, v}, 0x917e7d);
            v += s * .05f;
            quad((V){x0, y0, v}, (V){128 - 7.81f * cosf(a), y0 + .58f, v},
                 (V){128 - 7.81f * cosf(b), y1 + .58f, v}, (V){x1, y1, v},
                 i % 2 ? 0xbeb199 : 0xd5c4a7);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        float v = z + 2.12f * s;
        box3(128 + s * 8.12f, .06f, z, 1.24f, 5.89f, 2.14f, 0x9b887d);
        box3(128, 6.46f, v, 9.5f, .46f, .17f, 0xb49e88);
        for (int n = -2; n <= 2; n++) {
            box3(128 + 4.48f * n, 6.38f, v, .32f, 1.24f, .32f, 0x776572);
            if (n == -1 || n == 1) {
                float post = 128 + 4.48f * n;
                box3(post, 6.68f, v + s * .37f, .15f, .28f, .19f, 0x7b4034);
                wheel((V){post, 6.24f, v + s * .55f}, .68f, .16f, 10, 0xffac39);
            }
            taper(128 + 4.48f * n, 7.61f, v, .58f, .28f, .36f, 4, 0xefbb68);
            for (int k = 0; k < 3; ++k)
                box3(128 + 4.48f * n, 6.75f + k * .169f, v, .326f, .045f, .329f, 0xb4b3b1);
        }
    }
    for (int i = 0; i < 16; i++)
        box3(119.3f + 1.16f * i, 6.49f, z, .565f, .053f, 1.98f, i % 2 ? 0xb49d82 : 0xc2a88c);
}

static void pool(void) {
#if defined(__APPLE__)
    int water = nv;
#endif
    V center = {-166, -.345f, 12};
    for (int k = 0; k < 48; k++) {
        float a = 2 * PI * k / 48, b = 2 * PI * (k + 1) / 48;
        V u = {center.x + 33 * sinf(a), center.y, center.z + 25.7f * cosf(a)};
        V v = {center.x + 33 * sinf(b), center.y, center.z + 25.7f * cosf(b)};
        tri(center, u, v, 0x308e9a);
    }
#if defined(__APPLE__)
    appleWater(water);
#else
    for (int i = 0; i < 65; i++) {
        float t = 2 * PI * i / 65;
        float r = 16.38f + .221f * (i * 31 % 62);
        float u = -166 + r * cosf(t), v = 12 + r * sinf(t) * .75f;
        float w = .26f + .06f * (i % 9);
        tri((V){u - w, -.287f, v}, (V){u + .14f, -.287f, v - .18f}, (V){u + w, -.287f, v},
            i % 4 ? 0x58b6b0 : 0xc2ebce);
    }
#endif
}
static bool inPool(float x, float z) {
    return dist((x + 166) / 33, (fabsf(z - 12) + 4.2f) / 25.7f) < .98f;
}
void greywaterBanks(void) {
    pool();
    endLandmark();
    for (int x = -256; x < 256; x += 2) {
        if (x % FIELD_CELL == 0)
            endLandmark();
        if ((x >= -64 && x < 64) || (x >= 194 && x < 200))
            continue;
        float z = greyZ(x), v = greyZ(x + 2), y = waterline(x);
        if (inPool(x, z) && inPool(x + 2, v)) // It's all one water in there
            continue;
#if defined(__APPLE__)
        int water = nv;
#endif
        quad((V){x, y, z - 4.12f}, (V){x + 2, y, v - 4.12f}, (V){x + 2, y, v + 4.12f},
             (V){x, y, z + 4.12f}, 0x399ba9);
        for (int k = -1; k <= 1; k += 2) {
            float a = z + k * 2.63f, b = v + k * 2.63f;
            quad((V){x, y + .02f, a}, (V){x + 2, y + .02f, b}, (V){x + 2, y + .02f, v + k * 4.12f},
                 (V){x, y + .02f, z + k * 4.12f}, 0x49b9b2);
        }
#if defined(__APPLE__)
        appleWater(water);
#else
        float a = z + sin(x * .75f) * 2.6f;
        tri((V){x, y + .064f, a}, (V){x + .81f, y + .064f, a + .15f}, (V){x + 1.82f, y + .064f, a},
            0x89d7c3);
#endif
    }
    endLandmark();
    for (int i = 0; i < nCrossings; i++)
        if (crossings[i]) {
            footbridge(crossings[i]);
            endLandmark();
        }
    vanishedBridge();
    endLandmark();
    // A sheet over the lip and vertical ribbons of foam.
    for (int i = 0; i < 16; ++i) {
        float z = 52 + i * .5f, u = 195.14f + .53f * sinf(i * 4.34f);
        quad((V){194, -.35f, z}, (V){194, -.35f, z + .51f}, (V){198, -.35f, z + .51f},
             (V){198, -.35f, z}, 0x77d1ce);
        quad((V){200, 18.65f, z}, (V){200, 18.65f, z + .51f}, (V){196.4f, 18.65f, z + .51f},
             (V){196.4f, 18.65f, z}, 0x65caca);
#if defined(__APPLE__)
        appleWater(nv - 12); // The two horizontal shelves above and below the drop.
#endif
        quad((V){196.4f, 18.65f, z}, (V){196.4f, 18.65f, z + .51f}, (V){194.3f, -.36f, z + .51f},
             (V){194.3f, -.36f, z}, 0x459daf);
        tri((V){196.21f, 18.63f, z}, (V){196.27f, 18.63f, z + .52f}, (V){u - 1.9f, .22f, z},
            i % 3 ? 0x89dee0 : 0xdefff2);
        taper(193.9f + .53f * cosf(i * 1.9f), -.43f, z, .81f, .62f, .64f + .19f * sinf(i * 2), 6,
              0xbcece3);
    }
}

void spray(const Game *g) {
    if (!inView(194, 56, 10) || dist(eye.x - 194, eye.z - 56) > 103)
        return;
    float t = g->poseTime * DT;
    for (int i = 0; i < 38; i++) {
        float a = fmodf(i * .114f + t * .49f, 1.f);
        float y = 18.16f - 18.6f * a * a, z = 52.11f + .21f * ((i * 17) % 38),
              x = 196.12f - 3.1f * a;
        tri((V){x, y, z - .08f}, (V){x, y, z + .11f}, (V){x - .12f, y - .44f - a * 1.29f, z},
            0xe2fffa);
        float u = 194 - a * 2.8f;
        taper(u, .09f + a * (1 - a) * 5.2f, z, .143f, 0, .269f, 4, 0xc7f7eb);
    }
}
