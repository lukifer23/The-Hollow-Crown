#include "dungeon.h"

// Copper conducts sound across the cut. The blue glass at either end
// catches the morning light. Both distance bands keep the same skyline.
enum {
    TAR = 0x402a40,
    OAK = 0x884338,
    IRON = 0x38405b,
    VERDIGRIS = 0x358886,
    SALT = 0xf4d6a3,
    FLARE = 0xff9343,
    AZURE = 0x3acce8
};

static void spool(float x, float y, float z, bool small) {
    taper(x, y - 1, z, 2.05f, 1.72f, 1.7f, 8, IRON);
    taper(x, y + .71f, z, 1, .9f, 1.81f, 9, OAK);
    taper(x, y + 2.5f, z, 1.54f, 1.43f, .37f, 8, COPPER);
    taper(x, y + 2.87f, z, .8f, .55f, .71f, 7, VERDIGRIS);
    taper(x, y + 3.58f, z, .57f, 0, .69f, 7, SUNLIT);
    if (small)
        return;
    for (int i = 0; i < 6; i++)
        taper(x, y + .73f + .23f * i, z, 1.24f, 1.15f, .214f, 13, i % 2 ? 0xbc8270 : 0xe6aa77);
    for (int i = 0; i < 5; i++) {
        float a = i * 2 * PI / 5;
        limb((V){x, y + 2.33f, z}, (V){x + sin(a) * 2.1f, y + 2.28f, z + cos(a) * 2.1f}, .18f,
             .098f, 5, TAR);
    }
    for (int k = 0; k < 2; k++) {
        float a = .53f + k * .21f;
        V prev = {x + cosf(a), y + 1.91f, z + sinf(a)};
        for (int i = 1; i <= 6; i++) {
            float u = x + .76f + i * .445f, v = z + sinf(a) - i * .5f;
            V p = {u, ground(u, v) + .11f + .165f * (i < 4) * (4 - i) * (4 - i), v};
            limb(prev, p, .098f, .097f, 5, 0xd8a16e);
            prev = p;
        }
    }
}

static V linePoint(float t) {
    Point at = wirePoint(t);
    return (V){at.x, wireHeight(t), at.z};
}

void bellWire(int i, int j, bool small) {
    if (j < -12 || j > -11 || i < -3 || i > 2)
        return;
    V a = linePoint(0);
    for (int k = 1; k <= WIRE_SPANS; k++) {
        V b = linePoint(k / (float)WIRE_SPANS);
        if (blockX((a.x + b.x) * .5f) == i && blockZ((a.z + b.z) * .5f) == j) {
            limb(a, b, .15f, .15f, 4, 0x693843);
            if (k % 3 == 1) {
                // Leave the underside of the cable clear for the rollers.
                limb(b, (V){b.x, b.y, b.z - 1.28f}, .123f, .086f, 4, COPPER);
                taper(b.x, b.y - .26f, b.z - 1.28f, .31, .31, .53, 5, COPPER);
                if (!small) {
                    taper(b.x, b.y - .74f, b.z - 1.28f, .25, .12, .59, 5, VERDIGRIS);
                    taper(b.x, b.y - .94f, b.z - 1.28f, .122, .122, .32, 4, SUNLIT);
                }
            }
        }
        a = b;
    }
}

static void mast(float x, float y, float z, bool small) {
    taper(x, y - 1, z, .82f, .7f, 1.4f, 6, IRON);
    taper(x, y + .4f, z, .71f, .62f, 1.43f, 6, AZURE);
    taper(x, y + 1.83f, z, 1.1f, 0, 1.23f, 7, VERDIGRIS);
    taper(x, y + 2.66f, z, .27f, 0, .92f, 5, SUNLIT);
    if (!small) {
        for (int k = 0; k < 6; k++) {
            float a = k * PI / 3;
            taper(x + .69f * sinf(a), y + .2f, z + .69f * cosf(a), .098f, .091f, 1.72f, 4, TAR);
        }
    }
}

static void windlass(float x, float y, float z, bool small) {
    // Two spokes through each side of a great wooden spool. The cable
    // is led over a high saddle, leaving both sides clear for a jump.
    box3(x, y - 2, z, 3.83f, 2.93f, 2.51f, IRON);
    box3(x, y + .91f, z, 3.81f, .24f, 2.57f, SALT);
    for (int side = -1; side <= 1; side += 2) {
        float v = z + side * 1.93f;
        for (int k = -1; k <= 1; k += 2) {
            limb((V){x + 3.24f * k, y + .81f, v}, (V){x, y + 11, v}, .51f, .32f, 5, OAK);
            if (!small) {
                box3(x + 3 * k, y + 1.11f, v, .65f, .78f, .573f, COPPER);
                limb((V){x + 3.56f * k, y + 1.32f, v}, (V){x, y + 3.61f, v}, .21f, .23f, 5, TAR);
            }
        }
        V o = {x, y + 5.73f, v + .091f * side};
        wheel(o, 3.31f, .47f, 16, VERDIGRIS);
        wheel(o, 2.84f, .17f, 16, SUNLIT);
        for (int k = 0; k < 8; k++) {
            float a = PI * k * .25f;
            V rim = {x + 3.24f * sinf(a), o.y, o.z};
            rim.y += 3.24f * cosf(a);
            limb(o, rim, .19f, .11f, 4, TAR);
            if (!small) {
                limb((V){rim.x, rim.y, o.z}, (V){rim.x, rim.y, o.z + .38f * side}, .14f, .16f, 4,
                     SUNLIT);
            }
        }
        limb((V){x, o.y, z}, (V){x, o.y, o.z + .65f * side}, 1.04f, .76f, 9, COPPER);
        box3(x, y + 10.1f, v, 1.29f, .91f, .56f, IRON);
    }
    limb((V){x, y + 10.84f, z - 2.23f}, (V){x, y + 10.84f, z + 2.23f}, .49f, .49f, 8, COPPER);
    mast(x, y + 10.7f, z, small);
    if (!small) {
        for (int j = 0; j < 12; j++) {
            float a = j * PI / 6, u = x + 1.89f * sinf(a), h = y + 5.73f + 1.89f * cosf(a);
            limb((V){u, h, z - 1.79f}, (V){u, h, z + 1.79f}, .53f, .53f, 5,
                 j % 2 ? 0x8e4f38 : 0xb56537);
        }
        // The hand brake has a broad, worn grip on the east side.
        limb((V){x + 3.53f, y + .89f, z - .42f}, (V){x + 3.72f, y + 2.28f, z + .67f}, .168f, .131f,
             5, IRON);
        limb((V){x + 3.72f, y + 2.28f, z + .67f}, (V){x + 4.04f, y + 2.28f, z + .67f}, .224f, .178f,
             7, FLARE);
        taper(x + 3.48f, y + .8f, z - .42f, .47f, .33f, .73f, 6, BRONZE);
    }
}

static void signalHouse(const Waymark *m, float y, bool small) {
    float x = m->x, z = m->z, u = x - m->w;
    roadworks(m, y, small);
    taper(x, y + 4.2f, z, 1.45f, 1.19f, 2.89f, 6, IRON);
    mast(x, y + 6.97f, z, small);
    box3(u - .07f, y + .84f, z, .18f, 1.96f, 2.24f, TAR);
    for (int i = -1; i <= 1; i++) {
        float v = z + i * 1.41f;
        box3(u - .21f, y + 1.13f, v, .13f, 1.45f, .587f, 0x63f5fd);
        if (small)
            continue;
        box3(u - .28f, y + 1.76f, v, .089f, .092f, .58f, IRON);
        box3(u - .28f, y + .977f, v, .113f, .134f, .62f, COPPER);
        box3(u - .27f, y + 1.13f, v, .083f, 1.46f, .047f, IRON);
    }
    if (!small) {
        // The entrance faces the salt gate. Hand spans are scratched up
        // the post until the last cut crosses the lintel itself.
        float v = z - m->d - .273f;
        box3(x, y + 2.56f, v + .164f, 1.42f, .216f, .151f, 0xe8bc81);
        for (int k = 0; k < 9; k++) {
            float h = y + .83f + k * .219f;
            box3(x - 1.21f, h, v, k == 8 ? .32f : .133f, .061f, .035f, 0x582934);
            if (k % 3 == 2)
                box3(x - 1.39f, h, v, .072f, .077f, .034f, FLARE);
        }
        box3(x + .724f, y + 1.04f, v + .097f, .086f, .49f, .146f, COPPER);
        box3(x + .561f, y + 1.41f, v + .043f, .234f, .109f, .108f, SUNLIT);
    }
}

static void runner(float x, float y, float z, bool small) {
    // The bell is gone. The salt has kept an impression of the lip.
    for (int k = -1; k <= 1; k += 2) {
        float u = x + k * 1.87f;
        box3(u, y - .54f, z, .37f, 1.45f, 4.46f, TAR);
        box3(u, y + .21f, z, .405f, .245f, 4.45f, VERDIGRIS);
        for (int a = -1; a <= 1; a += 2) {
            limb((V){u, y + .17f, z + a * 3.64f}, (V){u, y + 1.62f, z + a * 5.12f}, .49f, .29f, 5,
                 OAK);
            if (!small)
                taper(u, y + 1.45f, z + a * 5.09f, .34f, .22f, .52f, 5, COPPER);
        }
    }
    box3(x, y + .825f, z, 2.67f, .41f, 4.05f, OAK);
    if (!small)
        for (int i = -6; i <= 6; i++)
            box3(x, y + 1.19f, z + i * .616f, 2.61f, .1f, .276f, i % 2 ? 0xa35f47 : 0xc78253);
    for (int k = -1; k <= 1; k += 2) {
        float u = x + 2.5f * k;
        box3(u, y + 1.17f, z, .11f, .32f, 4.12f, TAR);
        for (int s = -1; s <= 1; s += 2) {
            float v = z + 2.67f * s;
            float top = y + (s == k ? 4.58f : 2.47f);
            limb((V){u, y + 1, v}, (V){u - .4f * k, top, v + .65f * s}, .32f, .168f, 5, IRON);
            limb((V){u, y + 1.25f, z + s * .7f}, (V){u - .37f * k, top - .23f, v + .57f * s}, .19f,
                 .215f, 5, OAK);
            taper(u - .4f * k, top - .15f, v + .65f * s, .25f, .128f, .45f, 6, SUNLIT);
        }
    }
    dais(x, y + 1.314f, z, 2.29f, .32f, 22, 0x339886);
    if (!small) {
        dais(x, y + 1.316f, z, 2.18f, .031f, 22, MOONLIT);
        for (int j = 0; j < 12; j++) {
            float a = j * PI / 6;
            taper(x + 2.16f * cosf(a), y + 1.31f, z + 2.16f * sinf(a), .12f, .07f, .09f, 4,
                  0x67c2a4);
        }
    }
}

static void mouthpipes(float x, float y, float z, bool small) {
    box3(x, y - 1.98f, z, 3.65f, 2.97f, 2.22f, IRON);
    box3(x, y + .62f, z, 3.64f, .37f, 2.33f, OAK);
    for (int i = 0; i < REEDS; i++) {
        float u = x - 3 + i, h = reedHeight[i], v = z - 1.3f + .118f * (i - 3) * (i - 3);
        int sides = small ? 5 : 8;
        taper(u, y + .728f, v, .569f, .45f, h, sides, i % 2 ? VERDIGRIS : 0x4e6376);
        taper(u, y + h + .61f, v, .45f, .697f, .65f, sides, COPPER);
        taper(u, y + h + 1.263f, v, .559f, .539f, .026f, sides, TAR);
        if (small)
            continue;
        taper(u, y + h - .11f, v, .51f, .51f, .152f, sides, SUNLIT);
        float a = y + 1.41f + .17f * (i % 3);
        limb((V){u, a + .32f, v}, (V){u, a, z + 1.96f}, .35f, .32f, 7, COPPER);
        limb((V){u, a, z + 1.96f}, (V){u, a, z + 2.29f}, .32f, .45f, 8, OAK);
        plaque(u, a, z + 2.314f, .277f, BASALT);
    }
}

static void saltLock(float x, float y, float z, bool small) {
    // Sea-green doors carry the scale of the old tide on their braces.
    box3(x, y - 1.7f, z, 4.23f, 16.44f, 1.28f, 0x215167);
    box3(x, y + 14.42f, z, 5.04f, 1.65f, 1.61f, IRON);
    box3(x, y + 15.71f, z, 4.88f, .436f, 1.71f, COPPER);
    for (int s = -1; s <= 1; s += 2) {
        float u = x + 4.35f * s;
        taper(u, y - 2, z, 2.37f, 1.526f, 23, 7, 0x695573);
        taper(u, y + 20.63f, z, 1.68f, 2.21f, 1.39f, 7, VERDIGRIS);
        taper(u, y + 22, z, 2.2f, .916f, 1.24f, 7, SALT);
        taper(u, y + 23.17f, z, .93f, 0, 11.19f, 7, VERDIGRIS);
        taper(u, y + 26.25f, z, .85f, .82f, .48f, 6, SUNLIT);
        taper(u, y + 32.33f, z, .35f, 0, 3.76f, 5, SUNLIT);
        box3(x + .145f * s, y + .106f, z, .132f, 14.4f, 1.45f, COPPER);
        for (int k = 0; k < 5; k++) {
            float h = y + 1.2f + k * 3.16f;
            box3(x + 2.2f * s, h, z, 1.88f, .37f, 1.47f, k == 3 ? SALT : 0x477e85);
            if (small)
                continue;
            taper(u, h - .11f, z, 2.38f - .096f * k, 2.37f - .096f * k, .67f, 7, IRON);
            taper(u, h + .51f, z, 2.35f - .098f * k, 2.33f - .098f * k, .11f, 7, COPPER);
            for (int i = 0; i < 4; i++) {
                float a = x + s * (.7f + .65f * i);
#if defined(__APPLE__)
                // Keep the bright studs clear of the strap at grazing angles.
                plaque(a, h + .16f, z + 1.495f, .149f, SUNLIT);
#else
                plaque(a, h + .16f, z + 1.47f, .149f, SUNLIT);
#endif
            }
        }
        if (!small) {
            for (int i = 0; i < 3; i++)
                box3(u, y + 16.02f + 2.14f * i, z + 1.68f, .22f, 1.73f, .22f, AZURE);
            box3(u, y - .86f, z, 1.38f, 1.17f, 2.46f, 0xd6c2ae);
        }
        limb((V){u, y + 19, z}, (V){x, y + 14, z}, .77f, .81f, 5, IRON);
    }
    V bow = {x, y + 3.03f, z + 2.53f};
    limb((V){x, y + 2.17f, z}, (V){x, y + 2.17f, z + 2.54f}, .59f, .476f, 7, BRONZE);
    wheel(bow, 1.47f, .43f, 16, SUNLIT);
    wheel((V){x, y + 3.03f, z + 2.48f}, 1.62f, .66f, 16, COPPER);
    V top = {x, y + 20.26f, z};
    wheel(top, 4.58f, .69f, 20, SUNLIT);
    rune(RUNE_MOON, top, 2.89f, true, MOONLIT);
}

void bellcutSite(int id, float y, bool small) {
    const Waymark *m = waymarks + id;
    float x = m->x, z = m->z;
    switch (id) {
    case BELL_CUT:
        spool(x, y, z, small);
        break;
    case HIGH_WINCH:
        windlass(x, y, z, small);
        break;
    case LAMP_HOUSE:
        signalHouse(m, y, small);
        break;
    case BELL_RUNNER:
        runner(x, y, z, small);
        break;
    case HUSH_CAVE:
        mouthpipes(x, y, z, small);
        break;
    case SALT_GATE:
        saltLock(x, y, z, small);
        break;
    }
}
