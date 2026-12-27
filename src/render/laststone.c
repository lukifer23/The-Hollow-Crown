#include "farwood.h"

// Farstep sits on a shelf above the sound. Tracks pass from the slate
// strand through a single red shelter into bright lichens and a line of
// silver firs. The river of darker bark is where the trees put their feet.
static Color moor(float x, float z) {
    float light = .5f + .23f * sinf(x * .48f + z * .12f) + .17f * sinf(z * .4f - x * .81f) +
                  .1f * sinf(x * .56f + z * .78f);
    float trail = fminf(fabsf(fabsf(x) - 18), fabsf(z - 20.6f));
    if (z < -2)
        trail = fminf(trail, fminf(fabsf(z + 18.8f), fabsf(x)));
    Color c = mixed(0x32634e, 0xa9b95a, light);
    c = mixed(c, mixed(0xc38a52, 0xf6ce76, light), 1 - easy(.5f, 3.6f, trail));
    if (fabsf(x) < 13 && z >= -8 && z <= 14) {
        float far = dist(x * .085f, (z - 3) * .095f);
        c = mixed(0x374451, 0x59604c, light);
        c = mixed(c, 0x926347, .55f * (1 - easy(.68f, 1.21f, far)));
    }
    if (z < -22)
        c = mixed(c, mixed(0x938584, 0xebc582, light), easy(22, 29, -z));
    return c;
}
static void needleFan(V at, float r, float hi, int n, Color col, float lean) {
    V peak = {at.x + lean, at.y + hi, at.z};
    V a = {at.x, at.y, at.z + r};
    for (int i = 1; i <= n; ++i) {
        float u = i * 2 * PI / n;
        float scale = i == n ? 1 : i % 2 ? .88f : 1.13f;
        V b = {at.x + sinf(u) * scale * r, at.y + ((i % 2 && i < n) ? .17f : 0) * hi,
               at.z + cosf(u) * scale * r};
        tri3(a, b, peak, shade(col, .78f), shade(col, .94f), shade(col, 1.33f));
        a = b;
    }
}
void farstepFir(V base, float h, float r, int layers, int sides, Color c) {
    V a = base;
    a.y += h * .30f;
    a.x += .14f * r;
    linkBeam(base, add(a, (V){0, 1, 0}, h * .21f), r * .168f, r * .11f, 5, STEP_BARK);
    for (int j = 0; j < layers; j++) {
        float f = (float)j / layers;
        V v = add(a, (V){.33f * r, .48f * h, 0}, f);
        needleFan(v, r * (1 - .68f * f), h * (.31f - .09f * f + .48f / layers), sides,
                  shade(c, .86f + .5f * f), r * .32f);
    }
}
static void hummock(float x, float z, float s, int seed) {
    boulder(x, -.17f * s, z, s, .83f * s, seed % 2 ? 0x51414b : 0x554554, seed);
    boulder(x, .323f * s, z, .82f * s, .45f * s, seed % 3 ? 0x9fbc52 : 0x5f9053, seed + 7);
}
void farstepTracks(V p, float size, Color c) {
    // Three long toes emerge from the heel, like the end of a rake.
    V end = add(p, (V){0, 0, .47f}, size);
    for (int i = -1; i <= 1; i++) {
        V v = add(p, (V){.344f * i, 0, i ? .77f : 1}, size);
        tri(p, add(end, (V){.204f * i - .092f, 0, 0}, size), v, c);
        tri(p, v, add(end, (V){.204f * i + .092f, 0, 0}, size), c);
    }
}
static void stand(void) {
    for (int i = 0; i < 36; ++i) {
        float a = 2 * PI * i / 36, r = 71 + (19 * i % 29);
        float x = r * sinf(a), z = r * cosf(a);
        float h = sinf(2 * a + 4) * 5 + 18 + (i * 17 % 11);
        taper(x, -12, z, 23, 9, h, 6, i % 3 ? 0x527d7e : 0x67999a);
        needleFan((V){x, h - 17, z}, 16, 13 + i % 5 * 5, 7, 0x6e9094, -6);
    }
    // Firs of two ages. Leave gaps looking back towards the landing.
    for (int side = -1; side <= 1; side += 2) {
        for (int j = -4; j <= 4; j++) {
            float z = 6.91f * j;
            float h = 13 + (j * j * 17 % 13);
            float x = side * (30.7f + j % 2 * 2);
            taper(x, -5, z, 8.8f, 6, 5.4f + j * j % 4, 7, STEP_SLATE);
            farstepFir((V){x, 0, z}, h, 4.9f, 4, 8, j % 2 ? 0x154953 : 0x29675e);
            farstepFir((V){x + side * 4, 0, z + 3}, h + 11, 6.5f, 3, 6, 0x295559);
            farstepFir((V){x - side * 2, 0, z + 3}, h * .49f, 2.38f, 3, 6, 0x497e56);
            hummock(side * 27.77f, z + 2, 1.1f + .25f * (j * j % 5), 27 + j);
            float u = side * (j + 4) * 3.39f;
            // Keep a window onto the procession through the middle of the wood.
            if (j < 0)
                continue;
            farstepFir((V){u, 0, 33.8f + j % 2}, h + 5, 5.89f, 4, 8, 0x265b58);
            farstepFir((V){u + 1.57f, 0, 30.53f}, h * .4f, 2.99f, 3, 6, 0x3a875f);
            taper(u, -4, 33, 6.62f, 4.75f, 4.37f, 5, 0x52655b);
        }
        for (int j = 0; j < 7; j++) {
            float x = side * (7 + j * 3.66f);
            taper(x, -5, -32, 6.8f, 4.69f, 6.1f - j * .15f, 6, 0x546278);
            farstepFir((V){x, .2f, -32.6f}, 6 + j * 2, 2.55f + j * .21f, 3, 6, 0x29685b);
        }
    }
    quad((V){-118, -2, -114}, (V){118, -2, -114}, (V){118, -2, 82}, (V){-118, -2, 82}, 0x4aa1ae);
    for (int j = 0; j < 8; j++) {
        float x = j % 2 ? 9 : -11, z = -33 - j * 7;
        tri((V){x - 15, -1.96f, z - .94f}, (V){x + 14, -1.96f, z}, (V){x - 9, -1.96f, z + .71f},
            0xa7d8c5);
    }
}
static void moss(void) {
    for (int i = -13; i < 13; i++) {
        float x = 2 * i;
        for (int j = -15; j < 15; j++) {
            float z = 2 * j;
            quad3((V){x, 0, z}, (V){x + 2, 0, z}, (V){x + 2, 0, z + 2}, (V){x, 0, z + 2},
                  moor(x, z), moor(x + 2, z), moor(x + 2, z + 2), moor(x, z + 2));
        }
    }
    // The crossing is the heartwood of a much older tree. Low-contrast
    // growth rings stay below the painted lines in either of the two games.
    for (int j = 0; j < 7; j++) {
        float r = 1.55f * (j + 1);
        for (int i = 0; i < 36; i++) {
            float a = i * PI / 18, b = (i + 1) * PI / 18;
            V p = {sinf(a), 0, cosf(a) * .91f}, q = {sinf(b), 0, cosf(b) * .91f};
            float x = r + .28f * sinf(a * 3 + j * .35f);
            float y = r + .28f * sinf(b * 3 + j * .35f);
            V heart = {.53f, .012f, 3};
            quad(add(heart, p, x), add(heart, q, y), add(heart, q, y + .099f),
                 add(heart, p, x + .099f), j < 4 ? 0x785942 : 0x515144);
        }
    }
    for (int side = -1; side <= 1; side += 2) {
        box3(0, -4, side * 29.6f, 26, 3.966f, .4f, STEP_SLATE);
        box3(side * 25.9f, -4, 0, .13f, 3.98f, 29.36f, STEP_SLATE);
        for (int i = 0; i < 17; i++) {
            float x = (i % 2 == 0 ? .88f : -.88f) * side + 16 * side;
            float z = -13 + i * 2;
            farstepTracks((V){x, .021f, z}, 1 + .16f * (i % 3), 0x815335);
        }
        // Between the landing and the tent the first few steps are
        // small. They stop abruptly below the tree with the yellow leaf.
        for (int i = 0; i < 9; ++i)
            farstepTracks(
                (V){1.38f + i * .413f + side * .318f, .023f, -25.71f + i * .824f + side * .147f},
                .384f, 0xa46b3d);
        for (int i = 0; i < 185; i++) {
            float x = side * (1 + (i * 259 % 919) * .026f), z = (i * 101 % 703) * .078f - 27;
            if ((fabsf(x) < 14 && z > -10 && z < 16) || fabsf(fabsf(x) - 18) < 2 ||
                fabsf(z + 19) < 1.9f || fabsf(z - 21) < 2.2f)
                continue;
            float h = .11f + .07f * (i % 4);
            for (int j = -1; j <= 1; j++)
                tri3((V){x - .052f, 0, z}, (V){x + .073f, 0, z + .055f},
                     (V){x + (j + .22f) * h * .78f, h * (j == 0 ? 1.33f : 1), z + .074f * j},
                     0x497451, 0x61873c, i % 7 ? 0xcdce54 : 0xffb52f);
        }
    }
}
static void signalTent(void) {
    // Split the red fly at the doorway, with a dark inner layer,
    // doubled seams and a brass finial on the ridge.
    float x = -5.1f, z = -15.5f;
    V top = {x, 2.86f, z - 1.46f}, end = {x, 2.86f, z + 1.46f};
    box3(x, .015f, z, 1.57f, .13f, 1.46f, STEP_BARK);
    for (int side = -1; side <= 1; side += 2) {
        V foot = {x + side * 2.01f, 0, z - 1.46f};
        V back = {foot.x, 0, z + 1.46f};
        V mid = between3(top, foot, .49f);
        mid.x -= side * .164f;
        V rear = {mid.x, mid.y, back.z};
        quad(foot, mid, rear, back, 0xac2531);
        quad(mid, top, end, rear, STEP_RED);
        tri(back, end, rear, 0xab2c31);
        tri((V){x, .06f, back.z}, back, end, 0x9f2b26);
        limb(foot, mid, .054f, .067f, 5, STEP_WAX);
        limb(mid, top, .067f, .054f, 5, STEP_CREAM);
        limb(back, end, .057f, .063f, 4, STEP_BARK);
        V hem = {x + side * .91f, .052f, foot.z - .064f};
        tri(foot, mid, hem, 0xff5940);
        tri(mid, hem, top, 0xec342b);
        linkBeam(hem, top, .052f, .023f, 4, STEP_WAX);
        for (int j = 1; j <= 4; j++) {
            V a = between3(mid, rear, j * .2f);
            V b = between3(top, end, j * .2f);
            a.x += side * .034f;
            b.x += side * .034f;
            tri(add(a, (V){0, 0, -.24f}, 1), add(a, (V){0, 0, .24f}, 1), between3(a, b, .58f),
                STEP_WAX);
        }
    }
    limb(add(top, (V){0, 0, -.21f}, 1), add(end, (V){0, 0, .18f}, 1), .094f, .113f, 6, STEP_BARK);
    taper(x, 2.76f, z - 1.45f, .086f, .051f, .97f, 6, STEP_BARK);
    ball((V){x, 3.74f, z - 1.45f}, .128f, STEP_WAX);
    tri((V){x, 3.26f, z - 1.45f}, (V){x, 3.62f, z - 1.45f}, (V){x - 1.37f, 3.54f, z - 1.71f},
        STEP_CREAM);
    box3(x, .13f, z + .56f, .73f, 1.03f, .04f, STEP_PITCH);
}
static void rubbings(void) {
    boulder(-18, -.08f, -.4f, 1.107f, 1.04f, STEP_SLATE, 3);
    // A print on the face. Its three toes recur on the trail.
    V bud = {-18, .36f, -1.49f};
    ball(bud, .156f, STEP_LICHEN);
    for (int j = -1; j <= 1; j++) {
        V end = {bud.x + .391f * j, j == 0 ? .967f : .81f, -1.18f};
        limb(bud, end, .074f, .035f, 5, STEP_WAX);
    }
    V split = {0, 1.15f, 21.61f};
    limb((V){0, -.03f, 21.62f}, split, .72f, .522f, 9, STEP_BARK);
    for (int i = -1; i <= 1; i += 2) {
        V tip = {i * .72f, 2.4f - .19f * i, 21.56f};
        limb(split, tip, .414f, .288f, 7, STEP_HEART);
        limb(tip, add(tip, (V){i * .063f, .081f, 0}, 1), .246f, .213f, 7, STEP_CREAM);
        for (int k = 0; k < 3; k++) {
            float u = .36f + .18f * k;
            V a = between3(split, tip, u), b = between3(split, tip, u + .056f);
            limb(a, b, .433f - .126f * u, .42f - .126f * u, 7, STEP_WAX);
        }
    }
    // The nest has learned the family's whistle. Two reeds, one tall.
    V perch = {18, 1.32f, -.37f};
    limb((V){18, -.06f, -.42f}, perch, .32f, .136f, 7, STEP_BARK);
    for (int i = -1; i <= 1; i += 2) {
        limb((V){18, .52f, -.41f}, (V){18 + i * .42f, i < 0 ? 2.13f : 1.815f, -.53f}, .108f, .06f,
             7, STEP_BARK);
        limb((V){18 + i * .376f, 1.43f, -.7f}, (V){18 + i * .5f, i < 0 ? 2.21f : 1.944f, -.73f},
             .052f, .108f, 6, i < 0 ? STEP_WAX : STEP_LAKE);
    }
    for (int i = 0; i < 15; i++) {
        float a = i * PI * 2 / 15, b = a + PI * .41f;
        V p = {18 + .47f * sinf(a), 1.32f, -.37f + .47f * cosf(a)};
        V q = {18 + .66f * sinf(b), 1.624f, -.37f + .66f * cosf(b)};
        limb(p, q, .112f, .074f, 4, i % 2 ? STEP_HEART : 0xdb9a54);
    }
    taper(18, 1.24f, -.37f, .29f, .5f, .305f, 8, STEP_BARK);
    for (int i = 0; i < 3; i++)
        ball((V){17.81f + .192f * i, 1.609f, -.39f + (i % 2) * .18f}, .132f,
             i == 1 ? STEP_CREAM : 0xacc5dc);
    // A cone tucked in the high corner.
    for (int i = 0; i < 5; i++)
        boulder(22 + .4f * cosf(i), -.05f, 22.54f + .31f * sinf(i), .331f, .49f, STEP_SLATE, i + 3);
    for (int i = 0; i < 4; i++)
        taper(22, .348f + i * .109f, 22.48f, .17f - .025f * i, .205f - .043f * i, .154f, 7,
              i % 2 ? STEP_WAX : 0xeb763a);
    taper(22, .77f, 22.48f, .041f, .031f, .21f, 5, STEP_FIR);
}
static void gap(void) {
    // The low roots at the edge of the open shelf change height, but
    // the fold of the ground underneath them is always impassable.
    for (int s = -1; s <= 1; s += 2) {
        for (int side = 0; side < 2; side++) {
            for (int i = 0; i < 12; i++) {
                float x = side ? s * 12.17f : (i - 5.5f) * 2;
                float z = side ? 3 + (i - 5.5f) * 1.72f : 3 + s * 10.25f;
                if (!side && (i == 5 || i == 6))
                    continue;
                V a = {x, .43f + .19f * cosf(i * 1.6f), z};
                V b = {x + (side ? -.32f * s : 1.03f), .32f + .213f * sinf(i * 1.6f),
                       z + (side ? .96f : -.19f * s)};
                V c = {x + (side ? 0 : -1.106f), .09f, z + (side ? -1 : 0)};
                linkBeam(c, a, .32f, .403f, 5, STEP_BARK);
                linkBeam(a, b, .406f, .31f, 5, STEP_HEART);
                needleFan(add(a, (V){0, .29f, 0}, 1), .417f, .26f, 6, STEP_LICHEN, .16f);
            }
        }
        for (int i = 0; i < 2; ++i) {
            float z = i ? 14.31f : -7.75f;
            float h = i ? 1.28f : 2.43f;
            float x = s * 1.13f;
            taper(x, -.02f, z, .272f, .169f, h, 7, STEP_BARK);
            taper(x, h - .613f, z, .212f, .208f, .312f, 7, s < 0 ? STEP_WAX : STEP_LAKE);
            taper(x, h - .224f, z, .225f, .18f, .114f, 7, STEP_CREAM);
            taper(x, h - .052f, z, .271f, 0, .448f, 6, STEP_RED);
        }
    }
    // Two staves, and far across from them the keeper's tally.
    box3(0, .57f, -7.73f, 1.26f, .376f, .19f, STEP_BARK);
    for (int s = -1; s <= 1; s += 2)
        for (int j = 0; j < (s < 0 ? 1 : 2); ++j)
            box3(s * .65f + (s < 0 ? 0 : .237f * j - .119f), .612f, -7.935f, .054f, .284f, .029f,
                 s < 0 ? STEP_WAX : 0x76efff);
    box3(0, 0, 14.42f, 1.036f, 1.03f, .296f, STEP_SLATE);
    box3(0, 1.015f, 14.42f, .983f, .158f, .273f, 0x95b046);
    for (int i = 0; i < 39; i++) {
        float x = .91f - .19f * (i % 10) - .057f * (i % 10 / 5);
        box3(x, .117f + .22f * (3 - i / 10), 14.734f, .02f, .158f, .015f, STEP_CREAM);
    }
}
void farstepRoom(void) {
    stand();
    moss();
    signalTent();
    gap();
    rubbings();
    for (int i = -2; i <= 2; i++)
        box3(0, .017f, -28.22f + i * .542f, 2, .132f, .25f, shade(STEP_HEART, 1 + .048f * i));
    for (int i = -1; i <= 1; i += 2) {
        taper(1.79f * i, 0, -28.81f, .164f, .12f, 1.21f, 6, STEP_BARK);
        taper(1.79f * i, 1.07f, -28.81f, .143f, .153f, .17f, 6, STEP_WAX);
    }
}
