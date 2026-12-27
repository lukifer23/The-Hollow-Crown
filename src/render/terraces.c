#include "tallrain.h"

static void strip(float x, float z, float xx, float zz, float r, float off, Color c) {
    float u = xx - x, v = zz - z, d = r / dist(u, v);
    V a = {x + v * d, 0, z - u * d}, b = {x - v * d, 0, z + u * d}, e = {xx - v * d, 0, zz + u * d},
      f = {xx + v * d, 0, zz - u * d};
    a.y = rainHeight(a.z) + off;
    b.y = rainHeight(b.z) + off;
    e.y = rainHeight(e.z) + off;
    f.y = rainHeight(f.z) + off;
    quad(a, b, e, f, c);
}
void riverBand(float x, float z, float dx, float dz, float w, Color c) {
    strip(x, z, x + dx, z + dz, w, .029f, c);
}

static void bank(float a, float b) {
    float h = rainHeight(a), k = rainHeight(b);
    for (float x = -36; x < 36; x += 3) {
        Color south = shade(FOREST_FLOOR, 1 - .011f * fabsf(x));
        Color north = shade(FOREST_FLOOR, 1 - .011f * fabsf(x + 3));
        quad3((V){x, h, a}, (V){x, k, b}, (V){x + 3, k, b}, (V){x + 3, h, a}, south, south, north,
              north);
    }
}
static void flood(float z, float sign) {
    float h = rainHeight(z);
    for (int i = -1; i <= 1; i += 2) {
        float a = z + i * 1.51f;
        box3(0, h - .581f, a, 36, .568f, .048f, MANGROVE);
        for (int m = 0; m < 31; m++) {
            float x = m * 2.124f - 31.776f;
            float v = .03f + .045f * sinf(m * 17.64f + i);
            tri((V){x - .47f, h - .508f, a - i * .084f}, (V){x + .546f, h - .508f, a - i * .091f},
                (V){x + .078f, h - .503f, a - i * (v + .14f)}, 0x85ddbc);
        }
    }
    for (int i = -2; i < 2; i++) {
        float a = z + i * .75f, b = a + .75f;
        Color c = i < 0 ? 0x197886 : 0x1b7e89;
        quad3((V){-36, h - .531f, a}, (V){-36, h - .531f, b}, (V){36, h - .531f, b},
              (V){36, h - .531f, a}, c, shade(c, i < 0 ? 1.19f : .8f),
              shade(c, i < 0 ? 1.19f : .8f), c);
    }
    for (int n = -1; n <= 1; n++) {
        float x = n * 15;
        box3(x, h - .38f, z, 1.76f, .23f, 1.55f, DARK_BARK);
        for (int i = 0; i < 9; i++) {
            float u = z + (.36f * i - 1.44f);
            box3(x, h - .197f, u, 1.8f, .219f, .172f, shade(0xbc7740, .83f + .097f * (i % 3)));
            for (int j = -1; j <= 1; j += 2)
                if (!(i % 2))
                    box3(x + 1.63f * j, h + .022f, u, .043f, .019f, .044f, DRY_BRASS);
        }
        for (int j = -1; j <= 1; j += 2) {
            float u = x + 1.98f * j;
            for (int side = -1; side <= 1; side += 2) {
                taper(u, h - .55f, z + 1.177f * side, .162f, .114f, 1.34f, 6, MANGROVE);
                taper(u, h + .656f, z + 1.177f * side, .133f, .141f, .236f, 6, WAKE_RED);
            }
            for (int m = 0; m < 2; m++)
                linkBeam((V){u, h + .255f + .33f * m, z - 1.2f},
                         (V){u, h + .255f + .33f * m, z + 1.2f}, .063f, .063f, 5, OLD_BRASS);
        }
        // Small current marks on the center beam.
        for (int j = -1; j <= 1; j += 2)
            tri((V){x + .38f * sign, h + .033f, z}, (V){x - .12f * sign, h + .033f, z + j * .141f},
                (V){x - .04f * sign, h + .033f, z}, PENCIL);
    }
}
// A broken fold in each leaf keeps the underside visible looking up.
void palmCrown(V p, float span, int n, Color light) {
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI / n + p.z * 1.59f, s = sinf(a), c = cosf(a);
        float len = span * (.88f + .186f * sinf(17 * i + 2 * p.x));
        V stem = {s * len, 0, c * len}, w = {c * len, 0, -s * len};
        V mid = add(p, stem, .53f);
        mid.y += .155f * len;
        V tip = add(p, stem, 1);
        tip.y -= len * (.219f + .119f * sinf(i * 3.7f));
        Color base = shade(light, .84f + .1f * cosf(i * .94f));
        for (int sign = -1; sign <= 1; sign += 2) {
            V e = add(mid, w, .174f * sign);
            e.y -= len * .094f;
            Color g = shade(base, sign > 0 ? 1.13f : .84f);
            // The rib and sunlit tip are shared. Four triangles fold
            // along a single crease, with the darker half underneath.
            Color rib = shade(base, 1.135f), tipColor = shade(base, 1.24f);
            tri3(p, mid, e, shade(light, .71f), rib, g);
            tri3(e, mid, tip, g, rib, tipColor);
        }
    }
}
// Along the buttress roots, in little pockets of sunlight. The
// orange spikes and broad leaves stay low beside the main paths.
static void shelterLeaves(V root, float r, int seed) {
    bool flowers = seed % 3 == 1;
    for (int i = 0; i < 7; i++) {
        float a = seed * 1.121f + i * 2.4f;
        float length = (.59f + .121f * (i % 4)) * r;
        V f = {sinf(a), 0, cosf(a)}, w = {f.z, 0, -f.x};
        V tip = add(root, f, length), heart = add(root, f, .473f * length);
        tip.y = rainHeight(tip.z) + length * (.32f + .13f * (i % 3));
        heart.y += length * .71f;
        V left = add(heart, w, -.19f * length), right = add(heart, w, .183f * length);
        left.y -= .126f * length;
        right.y -= .082f * length;
        Color edge = i % 2 ? 0x4b9045 : 0x337e56;
        // Cut each wing from the edge to the raised rib. A root-tip
        // diagonal would put the same vertical face in both wings.
        quad3(left, root, heart, tip, edge, 0x184e3c, 0x659d42, 0xadc350);
        quad3(right, tip, heart, root, shade(edge, .72f), 0xadc350, 0x659d42, 0x184e3c);
    }
    if (flowers) {
        V top = root;
        top.y += 1.197f * r;
        linkBeam(root, top, .031f, .023f, 4, 0x7a8631);
        for (int i = 0; i < 6; i++) {
            V base = top;
            base.y -= i * .073f * r;
            float s = (i % 2 ? 1 : -1) * r;
            tri3(base, (V){base.x + s * .21f, base.y + .186f, base.z - .083f},
                 (V){base.x - s * .046f, base.y + .145f, base.z + .056f}, 0xb83224, 0xffc526,
                 0xfa6939);
        }
    }
}
static void tree(float x, float z, float r, int i) {
    float h = rainHeight(z);
    V foot = {x, h - .216f, z};
    V fork = {x + .11f, h + 4.52f + r, z - .025f};
    V top = {x + 1.1f * sinf(i * 5.3f), h + 6.6f + r * 3.5f, z + 1.2f * cosf(i * 2.45f)};
    Color bark = shade(MANGROVE, .93f + .11f * sinf(i));
    linkBeam(foot, fork, r, r * .644f, 7, bark);
    limb(fork, top, r * .673f, r * .29f, 6, shade(bark, .8f));
    for (int k = 0; k < 5; k++) {
        float a = k * 1.2566f + i * 4.7f;
        V root = {x + 1.53f * r * sinf(a), h - .13f, z + 1.53f * r * cosf(a)};
        root.y = rainHeight(root.z) - .14f;
        linkBeam((V){x, h + 1.32f * r, z}, root, .31f * r, .134f * r, 4, bark);
    }
    palmCrown(top, 2.584f + 2.211f * r, 11, i % 2 ? 0x357950 : 0x337450);
    V end = {x - 2.45f * cosf(i), top.y - 1.965f, z + 2.85f * sinf(i)};
    limb(fork, end, r * .477f, .12f, 5, shade(bark, .93f));
    palmCrown(end, 2.234f + 1.38f * r, 7, i % 3 ? 0x579346 : 0x69aa48);
    if (!(i % 2)) {
        V v = end;
        v.y -= 1.52f + r * .64f;
        limb(end, v, .036f, .021f, 4, 0x254c3e);
        for (int j = 0; j < 3; j++) {
            V t = v;
            t.y += j * .399f;
            tri(t, (V){t.x + .244f, t.y + .183f, t.z - .157f},
                (V){t.x + .044f, t.y + .187f, t.z + .103f}, YOUNG_FERN);
        }
    }
    palmCrown((V){x + .64f * r, h + .338f, z - .345f * r}, 1.13f * r, 6, FROND);
    float a = i * 4.371f;
    V roots = {x + r * 1.31f * sinf(a), 0, z + r * 1.31f * cosf(a)};
    roots.y = rainHeight(roots.z) - .046f;
    shelterLeaves(roots, .62f + .59f * r, i);
}
// A paper roll and a shaded frame. The painted map itself is live.
static void surveyPost(int i) {
    float x = sites[TALL_MOTH + i].x, z = sites[TALL_MOTH + i].z + .97f, h = rainHeight(z);
    Color c = (Color[]){DRY_BRASS, GREEN_FOAM, 0xff815e}[i];
    for (int j = -1; j <= 1; j += 2) {
        box3(x + .773f * j, h - .1f, z, .098f, 2.548f, .111f, MANGROVE);
        taper(x + .773f * j, h + 2.44f, z, .172f, .028f, .265f, 5, c);
    }
    box3(x, h + .71f, z, .808f, 1.287f, .126f, DARK_BARK);
    box3(x, h + .822f, z - .13f, .66f, 1.069f, .029f, 0xffe3a2);
    box3(x, h + 1.93f, z, .963f, .133f, .34f, c);
    for (int j = 0; j <= i; j++)
        taper(x + (j - .5f * i) * .265f, h + 2.066f, z, .133f, .062f, .324f, 6, c);
}
static void tent(float x, float z, float wide, Color cloth) {
    float h = rainHeight(z);
    for (int s = -1; s <= 1; s += 2) {
        box3(x + s * (wide - .24f), h, z + .69f, .088f, 2.59f, .093f, MANGROVE);
        box3(x + s * (wide - .24f), h + 2.3f, z + .69f, .108f, .327f, .108f, DRY_BRASS);
    }
    for (int k = -4; k < 4; k++) {
        float a = x + wide * k / 4, b = a + wide / 4;
        Color tint = (k & 1) ? cloth : 0xffdd93;
        for (int side = -1; side <= 1; side += 2)
            quad((V){a, h + 3.15f, z}, (V){b, h + 3.15f, z}, (V){b, h + 2.51f, z + side * 1.92f},
                 (V){a, h + 2.51f, z + side * 1.92f}, tint);
        tri((V){a, h + 2.51f, z - 1.92f}, (V){b, h + 2.51f, z - 1.92f},
            (V){.5f * (a + b), h + 2.247f, z - 1.92f}, tint);
    }
}
static void market(void) {
    tent(-5.97f, -27.16f, 2.45f, WAKE_RED);
    tent(-10.71f, -26.78f, 2.169f, LEDGER_INK);
    // Crossed soles and a cup of warm resin.
    box3(-10.71f, .621f, -26.78f, 1.632f, .152f, .58f, 0x9b5629);
    for (int side = -1; side <= 1; side += 2) {
        box3(-10.71f + side * 1.414f, 0, -26.78f, .092f, .62f, .49f, DARK_BARK);
        float x = -11.39f + side * .18f;
        box3(x, .78f, -26.8f, .145f, .146f, .34f, 0x392938);
        box3(x, .902f, -26.62f, .148f, .218f, .16f, OLD_BRASS);
        box3(x, .879f, -26.989f, .141f, .065f, .139f, WAKE_RED);
    }
    taper(-10.15f, .772f, -26.64f, .317f, .392f, .343f, 9, MANGROVE);
    taper(-10.15f, 1.114f, -26.64f, .352f, .34f, .027f, 9, FIG_PULP);
    limb((V){-10.2f, 1.05f, -26.64f}, (V){-9.92f, 1.557f, -26.74f}, .042f, .037f, 5, PENCIL);
    // The unsold maps. Hang them at the back, above the cart.
    for (int i = 0; i < 6; i++) {
        float x = -7.59f + i * .646f;
        box3(x, .91f - .04f * i, -26.44f, .31f, .983f, .026f, shade(0xffdc8d, 1 - i * .021f));
        for (int j = 0; j < 3; j++)
            limb((V){x + .13f * sinf(i + j), 1.685f - .04f * i - j * .219f, -26.473f},
                 (V){x + .13f * sinf(i + j + 1), 1.466f - .04f * i - j * .219f, -26.473f}, .022f,
                 .021f, 3, 0x26797b);
    }
    // Two piers on the estuary. The ferryman's lies east of the ship's.
    for (int n = 0; n < 2; n++) {
        float x = n ? 7.73f : 0;
        for (int j = 0; j < 12; j++)
            box3(x, -.16f, -31.28f - j * .657f, 1.66f, .187f, .317f,
                 shade(0xa56843, 1 - (j % 3) * .076f));
        for (int s = -1; s <= 1; s += 2)
            for (int k = 0; k < 4; k++) {
                taper(x + s * 1.718f, -.6f, -31.352f - k * 2.17f, .124f, .115f, 1.29f, 6,
                      DARK_BARK);
                taper(x + s * 1.718f, .594f, -31.352f - k * 2.17f, .137f, .138f, .27f, 6,
                      n ? WAKE_RED : DRY_BRASS);
            }
    }
}
static void wallsOfRain(void) {
    // Buttress roots at the boundary, with three layers of more
    // distant blue hills behind. The sea is open to the south.
    for (int j = 0; j < 3; j++) {
        for (int i = 0; i < 10; i++) {
            float u = -31.5f + 7 * i;
            float x = j == 0 ? -33.97f : j == 1 ? 33.97f : u;
            float z = j == 2 ? 39.49f : u;
            float h = rainHeight(z);
            float y = 6.82f + 2.48f * sinf(i * 14.41f + j);
            Color wall = i % 2 ? 0x264b40 : 0x365d45;
            taper(x, h - 3, z, 5.57f, 3.74f, y + 1, 7, wall);
            taper(x, h + y - 2.12f, z, 3.91f, 2.01f, 1.31f, 7, 0x457144);
            palmCrown((V){x, h + y - .62f, z}, 5.5f, 7, FROND);
            if (i % 2 == 1) {
                float xx = j == 2 ? x : x * .916f, zz = j == 2 ? z * .903f : z;
                V top = {xx, h + y + 3.05f, zz};
                limb((V){xx, h - 1, zz}, top, .68f, .34f, 6, DARK_BARK);
                palmCrown(top, 5.9f, 9, 0x265c46);
            }
        }
    }
    for (int i = 0; i < 18; i++) {
        float u = i * (2 * PI / 18), s = sinf(u), c = cosf(u);
        float height = (c < -.65f ? 6 : 17) + 5 * sinf(i * 13.513f);
        taper(53 * s, -4, 55 * c, 15.6f, 3.97f, height, 7, 0x417280);
        taper(66 * s + 4, -4, 68 * c, 20, 2.03f, height * 1.45f, 7, 0x739ca1);
    }
}
static void brassGrove(void) {
    float h = rainHeight(31);
    box3(2, h, 31, 3.367f, .471f, 2.645f, 0x704739);
    box3(2, h + .463f, 31, 3.32f, .158f, 2.62f, 0xc38746);
    for (int s = -1; s <= 1; s += 2) {
        float x = 2 + 3.02f * s;
        taper(x, h + .61f, 29.36f, .364f, .252f, 4.85f, 8, WAKE_RED);
        taper(x, h + 5.43f, 29.36f, .461f, .589f, .361f, 8, OLD_BRASS);
        taper(x, h + 5.75f, 29.36f, .368f, .024f, 1.052f, 8, DRY_BRASS);
        for (int i = 0; i < 4; i++)
            taper(x, h + 1.11f + i * 1.264f, 29.36f, .391f - i * .028f, .391f - i * .028f, .12f, 7,
                  DRY_BRASS);
    }
    box3(2, h + 4.9f, 29.36f, 3.498f, .361f, .238f, LEDGER_INK);
    for (int i = -3; i <= 3; i++) {
        float a = 2 + i;
        limb((V){a, h + 6.731f, 31}, (V){a, h + 5.375f, 28.327f}, .077f, .072f, 5, OLD_BRASS);
        for (int s = -1; s <= 1; s += 2) {
            quad((V){a - .479f, h + 6.712f, 31}, (V){a + .479f, h + 6.712f, 31},
                 (V){a + .479f, h + 5.36f, 31 + s * 2.667f},
                 (V){a - .479f, h + 5.36f, 31 + s * 2.667f}, i % 2 ? 0x166855 : 0x215450);
        }
    }
    box3(2, h + 1.11f, 31.15f, 2.61f, 3.55f, .138f, 0x15444c);
    for (int n = -1; n <= 1; n++) {
        float x = 2 + 1.786f * n;
        box3(x, h + 1.364f, 30.97f, .79f, 3.065f, .05f, n ? 0x743329 : 0x973827);
        for (int s = -1; s <= 1; s += 2)
            limb((V){x + s * .653f, h + 2.336f, 30.85f}, (V){x, h + 3.68f, 30.85f}, .07f, .053f, 4,
                 DRY_BRASS);
    }
}
static void stair(void) {
    const float x = -18.88f, z = -.89f, h = rainHeight(z);
    for (int i = 0; i < 5; i++) {
        box3(x, h, z - .645f + i * .336f, 1.237f - i * .114f, .338f + i * .331f, .162f,
             shade(0x50818b, 1.f - i * .06f));
    }
    for (int s = -1; s <= 1; s += 2)
        taper(x + 1.08f * s, h, z + .679f, .193f, .141f, 1.75f, 6, OLD_BRASS);
    limb((V){x - 1.08f, h + 1.63f, z + .679f}, (V){x + 1.08f, h + 1.63f, z + .679f}, .123f, .123f,
         6, DRY_BRASS);
    taper(21.07f, 0, -20.38f, 1.255f, .96f, 1.119f, 8, 0x36585a);
    taper(21.07f, 1.117f, -20.38f, 1.f, .92f, .215f, 8, 0x4e8589);
    float fx = 21.35f, fz = 27.67f, fy = rainHeight(fz);
    taper(fx, fy, fz, 1.48f, .784f, 7.262f, 10, 0x8c4827);
    for (int i = 0; i < 6; i++) {
        V end = {fx + 3.11f * sinf(i * 1.047f), fy + 4.633f + .266f * i,
                 fz + 3.11f * cosf(i * 1.047f)};
        limb((V){fx, fy + 2.37f, fz}, end, .574f, .152f, 6, MANGROVE);
        palmCrown(end, 3.334f, 8, i % 2 ? YOUNG_FERN : 0x5bac4d);
        V tip = end;
        tip.y -= .766f;
        limb(end, tip, .047f, .082f, 4, FROND);
        taper(tip.x, tip.y - .413f, tip.z, .21f, .129f, .424f, 6, FIG_PULP);
        taper(tip.x, tip.y - .531f, tip.z, .087f, .22f, .137f, 6, 0xffc32f);
    }
    palmCrown((V){fx, fy + 7.374f, fz}, 5.21f, 11, 0x8fbd51);
    limb((V){fx - .54f, fy + 2.51f, fz - 1.10f}, (V){fx + .24f, fy + 1.168f, fz - 1.464f}, .048f,
         .114f, 6, FIG_PULP);
}
void tallrainRoom(void) {
    static const int slices[] = {-36, -18, -12, -11, -8, -7, 0, 2, 9, 11, 14, 15, 21, 36};
    for (int i = 0; i < COUNT(slices) - 1; i++) {
        int a = slices[i], b = slices[i + 1];
        if (a == -11 || a == 11)
            continue;
        bank(a, b);
        // End the footpaths at the edge of the last plank. The
        // nine planks span 3.224 m over the 3 m channel.
        float start = a + (a == -8 || a == 14 ? .112f : 0);
        float end = b - (b == -11 || b == 11 ? .112f : 0);
        for (int j = -1; j <= 1; j++)
            strip(j * 15, start, j * 15, end, j ? .76f : 1.395f, .022f, j ? 0xa59352 : 0xb6a05c);
    }
    bank(36, 45);
    // The steamer lies below the landing. The wet sand shows the old level.
    box3(0, -.803f, -50, 39, .134f, 14.09f, 0x227685);
    box3(0, -1.05f, -36, 36, 1.045f, .025f, 0x673839);
    riverBand(-19, -21, 40, 0, .755f, 0xc9a25c);
    // Cross the middle terrace on its level strip.
    riverBand(-19, .94f, 37, 0, .623f, 0xb8a24e);
    riverBand(-17, 23, 39, 3, .784f, 0xc69746);
    riverBand(-11, -28, 19, -1, .896f, 0xc59758);
    flood(-9.5f, -1);
    flood(12.5f, 1);
    wallsOfRain();
    int n;
    const RainTree *forest = rainTrees(&n);
    for (int i = 0; i < n; i++)
        tree(forest[i].x, forest[i].z, forest[i].r, i);
    for (int i = 0; i < RAIN_STATIONS; i++)
        surveyPost(i);
    market();
    brassGrove();
    stair();
}
