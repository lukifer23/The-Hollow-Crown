#include "render.h"

static unsigned advanceSeed(unsigned *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return *seed >> 8;
}

static void stile(float x, float z, float dx, float dz, int count) {
    V last = {0};
    for (int j = 0; j <= count; ++j) {
        float u = x + j * dx, v = z + j * dz, h = ground(u, v);
        taper(u, h - .28f, v, .126f, .117f, 1.35f, 4, 0x774334);
        taper(u, h + 1.07f, v, .164f, 0, .19f, 4, 0xd28c51);
        if (j) {
            for (int k = 0; k < 2; k++) {
                float rise = .43f + k * .38f;
                V a = {last.x, last.y + rise, last.z}, b = {u, h + rise, v};
                limb(a, b, .076f, .086f, 4, k ? 0xbd7547 : 0x90593d);
            }
        }
        last = (V){u, h, v};
    }
}

static void sheaf(float x, float y, float z) {
    taper(x, y - .18f, z, .49f, .34f, .97f, 7, 0xc5902e);
    taper(x, y + .79f, z, .34f, .52f, .78f, 7, 0xf5b52f);
    taper(x, y + .68f, z, .38f, .37f, .19f, 7, 0x934331);
    taper(x, y + 1.57f, z, .51f, 0, .38f, 7, 0xffe271);
}

static void farmland(int i, int j) {
    // Three runs of split rail leave the cart track and gate unobstructed.
    if (i == 2 && j == -3) {
        stile(72, -59, 2.2f, .08f, 8);
        sheaf(75, ground(75, -59), -59);
        sheaf(74, ground(74, -59.5f), -59.5f);
        sheaf(85, ground(85, -60), -60);
    }
    if (i == 2 && j == -4) {
        // Leave a rider-width lane around each end of the west fence.
        stile(62.95f, -71.4f, 1.76f, -.23f, 2);
        stile(70.6f, -72.32f, 2.36f, .25f, 3);
        stile(72, -84, 2.5f, 0, 9);
        for (int n = 0; n < 4; n++)
            sheaf(63.14f, ground(63.14f, -80 + n * 1.2f), -80 + n * 1.2f);
    }
    if (i == 1 && j == -3) {
        stile(33, -47, 2.24f, -.65f, 13);
        stile(39, -57, 2.12f, -.64f, 10);
    }
}
static void tufts(int i, int j) {
    int X = FIELD_CELL * i, Z = HEART_Z + FIELD_CELL * j;
    unsigned seed = 872911u + (unsigned)i * 71581u + (unsigned)j * 765791u;
    const Relief *r = reliefAt(i, j);
    for (int row = 0; row < 16; row++) {
        for (int col = 0; col < 16; col++) {
            if (!(r->verge[row] & (1 << col)))
                continue;
            unsigned n = advanceSeed(&seed);
            float x = X + col * 2 + .18f + (n & 63) * .026f;
            float z = Z + row * 2 + .18f + ((n >> 6) & 63) * .026f;
            int district = districtAt(x, z);
            bool crop = district == 1 && x > 34 && x < 93 && z > -91 && z < -47;
            if (crop && x > 57 && x < 75 && z < -71.3f)
                crop = false; // Keep the yard and brush path clear.
            if (crop) {
                if (dist(x - 80, z + 58) < 5.21f || (fabsf(x - 68) < 6.5f && fabsf(z + 78) < 4.66f))
                    continue;
                x = X + col * 2 + .66f;
            } else if (n & 1)
                continue;
            float y = ground(x, z) - .1f;
            float h = .2f + .311f * ((n >> 12) & 31) / 32.f;
            bool river = greyDepth(x, z) > -2.18f;
            bool wood = district == 2 || district == 7;
            Color hue = crop            ? 0xe7a83c
                        : river         ? 0x43856a
                        : wood          ? 0x428255
                        : district == 1 ? 0xb59336
                                        : 0x62983e;
            if (river || crop)
                h = h * 1.71f + .26f;
            int count = crop ? 6 : 3;
            for (int k = 0; k < count; k++) {
                float u = x + k * (crop ? .178f : .09f);
                float lean = .13f * k - .13f;
                V head = {u + lean, y + h * (1.1f - .12f * (k % 3)), z + .086f * k};
                tri((V){u - .14f, y, z - .13f}, (V){u + .122f, y, z + .14f}, head,
                    shade(hue, .85f + .21f * (k % 3)));
                if (crop) {
                    tri(head, (V){head.x + .11f, head.y - .08f, head.z + .05f},
                        (V){head.x + .08f, head.y + .28f, head.z}, k % 2 ? 0xffdc71 : 0xffc135);
                }
            }
            if (!crop && (n >> 18) < 13) {
                Color petal = river             ? 0xe693b4
                              : wood            ? 0x82e7cb
                              : ((n >> 15) & 1) ? 0xffd73d
                                                : 0xffead5;
                for (int k = 0; k < 3; k++) {
                    float u = x + .17f * k, v = z + (k == 1 ? .19f : -.08f),
                          a = y + h * (1.1f - .129f * k);
                    tri((V){u - .146f, a, v}, (V){u + .149f, a, v - .04f},
                        (V){u, a + .168f, v + .11f}, petal);
                    tri((V){u - .06f, a + .11f, v - .093f}, (V){u + .069f, a + .07f, v + .173f},
                        (V){u, a - .116f, v}, petal);
                }
            }
        }
    }
}

void verge(int i, int j) {
    tufts(i, j);
    farmland(i, j);
}
