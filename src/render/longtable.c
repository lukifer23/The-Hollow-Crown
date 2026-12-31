#if defined(__APPLE__)
#include "DFInterior.h"
#endif
#include "rig.h"
#include <stdlib.h>
#include "longtable.h"
#include "manners.h"

static void lamp(V c, float s) {
    taper(c.x, c.y, c.z, .17f * s, .15f * s, .09f * s, 6, TAR_LINE);
    taper(c.x, c.y + .09f * s, c.z, .14f * s, .12f * s, .28f * s, 6, 0xffe49b);
    taper(c.x, c.y + .37f * s, c.z, .18f * s, .075f * s, .12f * s, 6, COPPER);
    for (int i = -1; i <= 1; i += 2)
        limb((V){c.x + i * .14f * s, c.y + .06f * s, c.z},
             (V){c.x + i * .125f * s, c.y + .39f * s, c.z}, .018f * s, .018f * s, 4, END_GRAIN);
}

void tender(const Game *g, V at) {
    float x = at.x + 1.68f, z = at.z - 2.34f;
    float y = surface(FIELD, x, z), t = g->poseTime * DT;
    // The tender rests broadside on the rollers even when the voyage
    // isn't ready. Only the three flags offer passage.
    for (int k = -1; k <= 1; k += 2)
        limb((V){x + .71f * k, y + .12f, z - .82f}, (V){x + .71f * k, y + .12f, z + .82f}, .116f,
             .116f, 6, ELM);
    rowBoat((V){x, y + .38f, z}, PI / 2, 0, GREEN_PAINT, true);
    taper(x + .582f, y + .32f, z, .078f, .05f, 3.2f, 6, END_GRAIN);
    lamp((V){x + .582f, y + 3.518f, z}, .944f);
    if (!voyageOpen(&g->p))
        return;
    V top = {x + .582f, y + 3.48f, z};
    for (int k = 0; k < 3; k++) {
        float a = top.y - .517f * k;
        V end = {top.x + 1.219f, a - .32f + .106f * sinf(t * 3 + k),
                 top.z + .21f + .22f * cosf(t * 2 + k)};
        tri((V){top.x, a, top.z}, end, (V){top.x, a - .477f, top.z},
            k == 0   ? LIFE_RING
            : k == 1 ? VANILLA
                     : OCHRE);
    }
    if (dist(g->p.x - x, g->p.z - z) < 13) {
        limb((V){x - .92f, y + .645f, z + .41f}, (V){top.x, y + 2.16f, z}, .026f, .022f, 4, ELM);
        coil((V){x - .18f, y + .669f, z}, .18f, 2, 0xffc170);
        coil((V){x - 1.5f, y + .07f, z + 1.66f}, .311f, 3, ELM);
        limb((V){x - 1.34f, y + .75f, z + .218f}, (V){x - 1.44f, y + .08f, z + 1.57f}, .032f, .031f,
             4, ELM);
    }
}
static void wheelhouse(void) {
    box3(0, 0, -6.47f, .38f, .92f, .25f, NAVY_PAINT);
    box3(0, .886f, -6.454f, .424f, .18f, .285f, OCHRE);
    V center = {0, 1.05f, -6.89f};
    limb((V){0, 1.05f, -7.02f}, (V){0, 1.05f, -6.46f}, .157f, .148f, 10, BRONZE);
    V last = {0, 1.75f, -6.89f};
    for (int j = 1; j <= 16; j++) {
        float a = 2 * PI * j / 16;
        V p = {.7f * sinf(a), 1.05f + .7f * cosf(a), -6.89f};
        limb(last, p, .065f, .065f, 6, ELM);
        if (!(j & 1)) {
            V grip = between3(center, p, 1.27f);
            limb(center, p, .032f, .044f, 5, OCHRE);
            limb(p, grip, .068f, .048f, 6, j == 16 ? VANILLA : ELM);
            ball(grip, .065f, j == 16 ? LIFE_RING : OCHRE);
        }
        last = p;
    }
    limb((V){0, 1.05f, -7.1f}, (V){0, 1.05f, -7.01f}, .092f, .14f, 8, OCHRE);
}
static void pilothouse(float x, float z) {
    table(x, z, .54f, 1.35f, .906f, ELM);
    box3(x, .965f, z, .432f, .077f, .67f, NAVY_PAINT);
    for (int s = -1; s <= 1; s += 2) {
        box3(x, 1.04f, z + s * .3f, .394f, .065f, .283f, VANILLA);
        for (int n = -2; n <= 2; n++)
            box3(x + n * .12f, 1.107f, z + s * .274f, .013f, .006f, .21f - (n + 2) * .018f,
                 0x996755);
        lamp((V){x, .959f, z + 1.04f * s}, .95f);
    }
}
static void shipDeck(void) {
    box3(0, -.65f, 0, 6.16f, .602f, 14.21f, END_GRAIN);
    for (int row = 0; row < 24; row++) {
        float a = row * .5f - 6, b = a + .485f;
        for (int k = 0; k < 5; k++) {
            float z = k == 0 ? -14.05f : -14 + 5.6f * k + (row % 3 - 1) * 1.45f;
            float f = k == 4 ? 14.05f : -14 + 5.6f * (k + 1) + (row % 3 - 1) * 1.45f - .026f;
            quad((V){a, 0, z}, (V){b, 0, z}, (V){b, 0, f}, (V){a, 0, f},
                 shade(0xbe7850, .85f + .033f * ((row * 7 + k * 3) % 9)));
        }
    }
    for (int side = -1; side <= 1; side += 2) {
        float x = 6.f * side;
        box3(x, 0, 0, .15f, .34f, 14.07f, GREEN_PAINT);
        box3(x, .859f, 0, .144f, .153f, 14.09f, ELM);
        box3(x, .83f, 0, .127f, .047f, 14.08f, OCHRE);
        for (int i = -7; i <= 7; i++) {
            box3(x, .18f, i * 2, .084f, .71f, .107f, NAVY_PAINT);
            if (abs(i) == 6 || !i)
                lamp((V){x, 1.01f, 2 * i}, 1.29f);
        }
        box3(0, 0, side * 14.f, 5.91f, .351f, .12f, GREEN_PAINT);
        box3(0, .794f, side * 14.f, 5.93f, .162f, .131f, ELM);
        for (int j = -2; j <= 2; j++)
            box3(j * 2, .26f, 14.f * side, .119f, .571f, .105f, NAVY_PAINT);
        // A paired mast leaves the walk through the middle open.
        float u = 5.97f * side;
        taper(u, .19f, 5.27f, .209f, .142f, 10.5f, 9, ELM);
        for (int j = 0; j < 3; j++) {
            float k = 1.19f + 3.86f * j;
            taper(u, k, 5.27f, .229f, .237f, .21f, 8, j ? OCHRE : END_GRAIN);
        }
        for (int s = -1; s <= 1; s += 2)
            limb((V){u, .92f, 5.27f + s * 7.39f}, (V){u, 9.69f, 5.27f}, .041f, .037f, 4, END_GRAIN);
        limb((V){u, .88f, 12.29f}, (V){1.59f * side, 5.05f, 14.05f}, .049f, .049f, 4, TAR_LINE);
        for (int i = 0; i <= 7; i++) {
            float p = (i + .5f) / 8.f;
            V c = {u * (1 - p) + 1.59f * side * p, .88f + 4.17f * p, 12.29f + 1.76f * p};
            tri(c, (V){c.x + .58f * side, c.y - .413f, c.z - .17f},
                (V){c.x + .13f * side, c.y - .93f, c.z + .08f},
                (Color[]){VANILLA, LIFE_RING, GREEN_PAINT, OCHRE}[i % 4]);
        }
    }
    limb((V){-6.14f, 9.45f, 5.27f}, (V){6.14f, 9.45f, 5.27f}, .135f, .135f, 8, END_GRAIN);
    for (int s = -1; s <= 1; s += 2) {
        taper(1.59f * s, .91f, 14.03f, .114f, .068f, 4.62f, 7, ELM);
        lamp((V){1.59f * s, 5.53f, 14.03f}, 1.2f);
    }
    // A pair of narrow inlays leads from the tender to the helm.
    for (int i = -1; i <= 1; i += 2) {
        box3(i * .98f, .005f, -11.02f, .049f, .01f, 2.63f, VANILLA);
        box3(i * 1.11f, .009f, -11.02f, .034f, .009f, 2.63f, GREEN_PAINT);
    }
    wheelhouse();
    pilothouse(4.71f, -8.4f);
    for (int s = -1; s <= 1; s += 2) {
        taper(s > 0 ? 4.87f : -4.65f, 0, s > 0 ? 6.12f : -6.72f, .56f, .38f, .729f, 10, ELM);
        taper(s > 0 ? 4.87f : -4.65f, .729f, s > 0 ? 6.12f : -6.72f, .48f, .496f, .093f, 10, OCHRE);
    }
    // Halyard pins, with one colored pendant for each town's sailcloth.
    box3(-2.57f, 0, 6.21f, 1.f, .9f, .368f, NAVY_PAINT);
    box3(-2.57f, .88f, 6.21f, 1.05f, .125f, .451f, ELM);
    for (int j = 0; j < 3; j++) {
        float x = -3.22f + j * .658f;
        Color dye = (Color[]){LIFE_RING, OCHRE, GREEN_PAINT}[j];
        taper(x, .99f, 6.13f, .12f, .057f, .49f, 6, dye);
        limb((V){x, 1.34f, 6.13f}, (V){-5.96f, 7.92f + j * .4f, 5.27f}, .026f, .032f, 4, VANILLA);
        coil((V){x, 1.02f, 6.13f}, .214f, 2, dye);
    }
    taper(0, 0, 12.46f, .577f, .232f, .946f, 8, NAVY_PAINT);
    limb((V){0, 1.13f, 11.97f}, (V){0, 1.53f, 13.2f}, .159f, .231f, 10, OCHRE);
    taper(0, .943f, 12.46f, .176f, .186f, .364f, 8, ELM);
    limb((V){0, 1.13f, 11.92f}, (V){0, 1.13f, 11.97f}, .13f, .172f, 10, 0x4fc8c8);
    box3(-5.19f, .006f, -.72f, .647f, .02f, 1.57f, TAR_LINE);
    for (int j = 0; j < 4; j++)
        box3(-4.69f - .31f * j, .027f, -.72f, .104f, .066f, 1.39f, ELM);
    for (int s = -1; s <= 1; s += 2) {
        box3(-5.17f, 0, -.72f + 1.54f * s, .67f, .61f, .108f, GREEN_PAINT);
        lamp((V){-4.68f, .61f, -.72f + 1.54f * s}, 1.08f);
    }
    // A life ring hangs at the return ladder.
    for (int n = 0; n < 16; n++) {
        float a = 2 * PI * n / 16, b = 2 * PI * (n + 1) / 16;
        limb((V){.56f * sinf(a), .787f + .56f * cosf(a), -13.83f},
             (V){.56f * sinf(b), .787f + .56f * cosf(b), -13.83f}, .117f, .117f, 6,
             (n % 4 == 0) ? VANILLA : LIFE_RING);
    }
    box3(0, -1.87f, 0, 84, .119f, 86, 0x216b87);
}

// A rail on every shelf. The jars have to stay put when Plum takes
// the wheel. A stack of four cups and the gear for a much smaller cook.
static void cupboard(void) {
    for (int side = -1; side <= 1; side += 2) {
        float u = side * 2.68f;
        box3(u, 1.93f, 9.866f, 1.31f, 1.71f, .108f, NAVY_PAINT);
        for (int k = -1; k <= 1; k += 2)
            box3(u + k * 1.29f, 1.87f, 9.725f, .072f, 1.91f, .21f, ELM);
        for (int k = 0; k < 3; k++) {
            float y = 1.912f + .834f * k;
            box3(u, y, 9.713f, 1.34f, .13f, .273f, ELM);
            box3(u, y + .037f, 9.428f, 1.344f, .047f, .021f, OCHRE);
            if (k == 2)
                continue;
            for (int j = -2; j <= 2; j++) {
                float x = u + .479f * j;
                float h = .302f + .097f * ((k + j + 4) % 3);
                if (side == 1 && k == 0) {
                    if (j == 2) {
                        bowl(x, y + .13f, 9.638f, .109f, VANILLA, BRONZE);
                    } else {
                        linkBeam((V){x, y + .13f, 9.677f}, (V){x, y + .373f, 9.677f}, .118f, .166f,
                                 7, VANILLA);
                        taper(x, y + .373f, 9.677f, .169f, .17f, .034f, 7, LIFE_RING);
                    }
                } else {
                    int n = (2 + j + 3 * k + (side + 1)) % 5;
                    Color glaze = (Color[]){0xf2bc5d, 0xd35234, 0x5fcfc4, 0xf2e6c8, 0x589970}[n];
                    V shoulder = {x, y + .131f + h * .74f, 9.677f};
                    linkBeam((V){x, y + .131f, 9.677f}, shoulder, .144f, .183f, 7, glaze);
                    linkBeam(shoulder, (V){x, y + .131f + h, 9.677f}, .183f, .103f, 7, glaze);
                    taper(x, y + .126f + h, 9.677f, .115f, .117f, .061f, 7, OCHRE);
                    // Maker's stamps on the front of the jars.
                    quad((V){x - .048f, y + .214f, 9.499f}, (V){x + .048f, y + .214f, 9.499f},
                         (V){x + .048f, y + .288f, 9.499f}, (V){x - .048f, y + .288f, 9.499f},
                         END_GRAIN);
                }
            }
            box3(u, y + .239f, 9.451f, 1.298f, .053f, .038f, BRONZE);
        }
    }
    // Fiddle rails and the bent timbers of the hull.
    for (int side = -1; side <= 1; side += 2)
        for (int i = -2; i <= 2; i++) {
            float z = i * 4.f;
            box3(4.91f * side, 1.1f, z, .121f, 3.78f, .138f, ELM);
            limb((V){4.91f * side, 3.21f, z}, (V){4.06f * side, 4.848f, z}, .137f, .169f, 5, ELM);
            box3(4.86f * side, 1.29f, z, .128f, .161f, .143f, OCHRE);
        }
    for (int j = -1; j <= 1; j += 2) {
        float x = 3.17f * j, z = 3.11f;
        limb((V){x, CEILING_AT, z}, (V){x, 3.39f, z}, .029f, .024f, 5, TAR_LINE);
        lamp((V){x, 2.747f, z}, 1.39f);
#if defined(__APPLE__)
        dfInteriorFixture(x,3.04f,z,5.72f,0xffd58c,1.07f,.53f);
#endif
    }
    // A woven mat lies flat on the floor. It points the way to the stove.
    for (int i = 0; i < 12; i++) {
        float z = 1.32f + i * .277f;
        Color stripe = i % 4 == 0 ? LIFE_RING : i % 4 == 1 ? VANILLA : GREEN_PAINT;
        quad((V){-1.46f, .012f, z}, (V){1.46f, .012f, z}, (V){1.46f, .012f, z + .277f},
             (V){-1.46f, .012f, z + .277f}, stripe);
    }
    for (int s = -1; s <= 1; s += 2) {
        float x = s * 1.29f;
        quad((V){x - .048f, .02f, 1.32f}, (V){x + .048f, .02f, 1.32f}, (V){x + .048f, .02f, 4.644f},
             (V){x - .048f, .02f, 4.644f}, END_GRAIN);
    }
}

static void forecastle(void) {
    static const Decor hull = {0xc3784c, 0x275967, 0xffd592, 0xb06d40};
    roomShell(&hull, 5, 10);
    cupboard();
    // Riveted portholes let in the blue of the open sea.
    for (int s = -1; s <= 1; s += 2)
        for (int n = -1; n <= 1; n++) {
            float x = s * 4.942f, z = 6.21f * n + .71f;
            V c = {x, 2.31f, z};
#if defined(__APPLE__)
            dfInteriorWindow(x-.243f*s,c.y-.57f,z,-s,0,.57f,1.14f,DFCircular,0x86e6ec);
#endif
            limb(c, (V){x - .147f * s, 2.31f, z}, .811f, .761f, 14, END_GRAIN);
            limb((V){x - .153f * s, 2.31f, z}, (V){x - .206f * s, 2.31f, z}, .721f, .704f, 14,
                 OCHRE);
            limb((V){x - .211f * s, 2.31f, z}, (V){x - .236f * s, 2.31f, z}, .569f, .57f, 14,
                 0x86e6ec);
            for (int j = 0; j < 8; j++) {
                float a = j * PI / 4;
                V h = {x - .217f * s, 2.31f + .644f * cosf(a), z + .644f * sinf(a)};
                limb(h, (V){h.x - .037f * s, h.y, h.z}, .045f, .032f, 5, 0xffd77c);
            }
            for (int q = -1; q <= 1; q += 2)
                limb((V){x - .238f * s, 2.31f + .545f * q, z - .34f},
                     (V){x - .238f * s, 2.31f - .545f * q, z + .34f}, .039f, .038f, 5, 0x955033);
        }
    // Step well opposite the cook and the iron frame of the dinner lift.
    for (int i = 0; i < 8; i++) {
        float y = .31f * i;
        box3(-4.39f, y, -1.637f + .247f * i, .59f, .122f, .185f, ELM);
        box3(-4.375f, y + .081f, -1.797f + .247f * i, .593f, .047f, .044f, OCHRE);
    }
    limb((V){-3.79f, .61f, -1.89f}, (V){-3.79f, 3.2f, .288f}, .068f, .073f, 6, END_GRAIN);
    for (int i = -1; i <= 1; i += 2) {
        box3(-4.22f + i * .548f, 0, -7.9f, .113f, 4.88f, .249f, NAVY_PAINT);
        box3(-4.22f + i * .378f, .038f, -7.85f, .032f, 4.374f, .046f, BRONZE);
    }
    for (int j = 0; j < 2; j++)
        box3(-4.22f, .09f + j * 3.91f, -7.91f, .713f, .206f, .282f, ELM);
    // The roll doubles as the table runner. Four little copper feet on
    // the benches keep them from skating about on the way over the bar.
    table(3.33f, -3.61f, .726f, 1.447f, .727f, ELM);
    box3(3.33f, .799f, -3.61f, .323f, .015f, 1.45f, VANILLA);
    for (int i = -1; i <= 1; i += 2) {
        float stitch = 3.33f + i * .256f;
        quad((V){stitch - .028f, .825f, -5.066f}, (V){stitch + .028f, .825f, -5.066f},
             (V){stitch + .028f, .825f, -2.154f}, (V){stitch - .028f, .825f, -2.154f}, LIFE_RING);
        box3(3.33f + i * 1.14f, .403f, -3.61f, .257f, .106f, 1.39f, GREEN_PAINT);
        for (int s = -1; s <= 1; s += 2) {
            box3(3.33f + i * 1.14f, 0, -3.61f + s * 1.065f, .229f, .41f, .118f, ELM);
            box3(3.33f + i * 1.14f, .05f, -3.61f + s * 1.065f, .246f, .14f, .133f, OCHRE);
        }
    }
    lamp((V){3.33f, .82f, -3.61f}, 1.06f);
    // Four spoons hang on the two crosspieces at the stern.
    table(-.18f, -8.85f, 1.42f, .544f, .719f, GREEN_PAINT);
    for (int j = -1; j <= 1; j += 2) {
        box3(-.18f + 1.28f * j, .783f, -8.89f, .089f, 1.359f, .112f, ELM);
        taper(-.18f + 1.28f * j, 2.04f, -8.89f, .144f, .049f, .3f, 7, OCHRE);
        bowl(-.18f + 1.059f * j, .791f, -8.69f, .231f, VANILLA, GREEN_PAINT);
    }
    box3(-.18f, 1.746f, -8.89f, 1.409f, .143f, .11f, ELM);
    // The backboard and the bronze stay on the ship. The painted
    // panel is flush to the wood. Leave the whole floor passable.
    box3(-4.927f, .63f, 4.57f, .101f, 1.55f, .684f, ELM);
    quad((V){-4.81f, .697f, 3.956f}, (V){-4.81f, .697f, 5.184f},
         (V){-4.81f, 2.101f, 5.184f}, (V){-4.81f, 2.101f, 3.956f}, GREEN_PAINT);
    box3(-4.716f, 1.99f, 4.57f, .211f, .092f, .55f, ELM);
    taper(-4.522f, 1.72f, 4.57f, .267f, .12f, .317f, 9, OCHRE);
    taper(-4.522f, 1.697f, 4.57f, .294f, .29f, .078f, 9, COPPER);
    // Stove. A single forward chimney leaves sightlines between the two
    // worktops, a short distance from the cook.
    box3(.12f, 0, 6.65f, 1.49f, .738f, .832f, 0x983d36);
    box3(.12f, .713f, 6.65f, 1.529f, .172f, .862f, TAR_LINE);
    box3(.12f, .137f, 5.807f, .65f, .451f, .047f, TAR_LINE);
    box3(.12f, .19f, 5.747f, .53f, .371f, .023f, LIFE_RING);
#if defined(__APPLE__)
    dfInteriorFixture(.12f,.39f,5.58f,3.66f,0xff924c,1.04f,.56f);
#endif
    for (int i = -2; i <= 2; i++)
        box3(.12f + .22f * i, .126f, 5.702f, .037f, .47f, .032f, END_GRAIN);
    taper(.12f, .882f, 6.5f, .448f, .716f, .302f, 13, COPPER);
    taper(.12f, 1.184f, 6.5f, .716f, .601f, .294f, 13, 0xc66341);
    taper(.12f, 1.478f, 6.5f, .632f, .612f, .076f, 13, OCHRE);
    for (int j = -1; j <= 1; j += 2) {
        taper(.12f + 1.148f * j, .885f, 6.8f, .197f, .182f, .336f, 8,
              j == 1 ? VANILLA : GREEN_PAINT);
        taper(.12f + 1.148f * j, 1.22f, 6.8f, .222f, .157f, .113f, 8, OCHRE);
    }
    taper(.12f, 2.763f, 6.89f, 1.17f, .302f, .867f, 9, 0x964938);
    taper(.12f, 3.63f, 6.89f, .294f, .306f, 1.38f, 10, TAR_LINE);
    for (int i = -1; i <= 1; i += 2) {
        box3(0, .09f, i * 9.78f, 4.6f, 1.095f, .134f, GREEN_PAINT);
        box3(0, 1.16f, i * 9.78f, 4.64f, .146f, .163f, ELM);
        for (int j = -1; j <= 1; j++)
            lamp((V){j * 2.83f, 1.32f, i * 9.738f}, 1.49f);
    }
}
void shipRoom(int area) {
    if (area == GALLEY)
        forecastle();
    else
        shipDeck();
}

static void compass(float x, float z, bool lost) {
    taper(x, .82f, z, .33f, .271f, .204f, 9, NAVY_PAINT);
    taper(x, 1.018f, z, .32f, .438f, .155f, 12, OCHRE);
    taper(x, 1.175f, z, .418f, .439f, .089f, 12, END_GRAIN);
    taper(x, 1.257f, z, .404f, .403f, .019f, 16, VANILLA);
    for (int s = -1; s <= 1; s += 2) {
        V a = {x - .086f, 1.29f, z - .086f}, b = {x + .086f, 1.29f, z + .086f};
        V tip = {x + .364f * s * lost, 1.29f, z + .364f * s * !lost};
        tri(a, b, tip, s == 1 ? LIFE_RING : NAVY_PAINT);
    }
    taper(x, 1.299f, z, .055f, .043f, .026f, 6, OCHRE);
}
static void afterDeck(const Game *g, float t) {
    const Save *p = &g->p;
    eastwardChart(g);
    westChart(g);
    if (quayOpen(&g->p))
        townFlag(g);
    if (farstepOpen(p))
        signalHorn(false);
    unsigned k = p->passage;
    bool bow = k & BOW_COMPASS;
    float x = bow ? 4.87f : -4.65f, z = bow ? 6.12f : -6.72f;
    compass(x, z, (k & ADRIFT) && !(k & TRUE_NORTH));
    if (!bow) {
        taper(4.87f, .823f, 6.12f, .393f, .317f, .33f, 9, LIFE_RING);
        taper(4.87f, 1.101f, 6.12f, .324f, .336f, .079f, 9, ELM);
        crab((V){4.87f, 1.18f, 6.12f}, 1.12f, 0xff9454, t);
    } else {
        crab((V){4.54f, .012f, 5.287f}, 1.22f, 0xff9454, t);
        contact(SHIP_DECK, 4.54f, 5.287f, .32f, .23f, 174);
    }
    if ((k & ADRIFT) && !(k & TRUE_NORTH)) {
        limb((V){.69f, 1.05f, -6.89f}, (V){5.98f, .952f, -6.89f}, .018f, .019f, 4, VANILLA);
        ball((V){.69f, 1.05f, -6.89f}, .107f, LIFE_RING);
    }
    if (k & WATCH_STAR) {
        for (int i = 0; i < 5; i++) {
            float a = i * 2 * PI / 5;
            tri((V){4.35f, 1.17f, -8.336f}, (V){4.35f, 1.17f, -8.464f},
                (V){4.35f + .185f * sinf(a), 1.17f, -8.4f + .185f * cosf(a)}, OCHRE);
        }
    }
    figure(g, (Guest){6, 3, 3, 2, 5, FERRY_COAT}, (V){4.44f, 0, -2.12f}, -PI / 2, 5, 117);
    Frame mast = stood((V){0, 9.44f, 5.27f}, 0, 1);
    cutSail(&mast, 11.6f, 4.68f, t, k & RIGGED);
    seaCliffs(t, (k & ADRIFT) && !(k & FIRST_VOYAGE));
    leadingLights(t);
}

// Brim hangs the whole curl from a hook on the copper hood. One
// continuous strip, dark on the inside. Keep it with the current
// traveler, out of the reusable galley mesh.
static void orangePeel(float t) {
    V hook = {.937f, 2.811f, 6.472f};
    linkBeam(hook, (V){.937f, 2.623f, 6.472f}, .033f, .027f, 5, OCHRE);
    V a = {0}, b = {0};
    for (int i = 0; i <= 28; i++) {
        float f = i / 28.f, angle = i * .546f;
        float width = .045f * (1 - f*f) + .015f;
        float r = .022f + .143f * sinf(f * 2.68f);
        V c = {hook.x + r * sinf(angle) + .043f * f * sinf(t * 1.52f),
               2.68f - f * .714f, hook.z - r * cosf(angle)};
        V e = {c.x, c.y + width, c.z};
        c.y -= width;
        if (i)
            quad3(a, b, e, c, 0xe76a18, 0xffc238, 0xffd54f, 0xfa7514);
        a = c;
        b = e;
    }
}
static void bellPulls(const Game *g, float t) {
    // On the first voyage one plain pull. Four hands can work the
    // new sleeve. Roll them with the ship, with a little lag at each end.
    float roll = sinf(t * 1.54f);
    float ring = 0;
    if (g->page == SLEEVE_PAGE && g->hem.mode == HEM_SAIL && g->hem.age >= 28) {
        float age = (g->hem.age - 28) * DT;
        ring = .11f * sinf(age * 19) * clamp(1 - age, 0, 1);
    }
    V tongue = {-4.522f, 1.581f, 4.57f + .03f * roll + ring};
    limb(tongue, (V){-4.522f, 1.754f, 4.57f}, .085f, .047f, 7, BRONZE);
    if (!(g->p.sleeve & TIDE_SLEEVE)) {
        V end = {-4.54f, .911f, 4.57f + .064f * roll};
        linkBeam(end, tongue, .034f, .034f, 5, VANILLA);
        taper(end.x, end.y - .111f, end.z, .064f, .076f, .141f, 6, BRONZE);
        return;
    }
    static const Color yarn[] = {0xffbb4e, 0x9fe5ff, 0xff7e6c, 0xb5e473};
    for (int j = 0; j < 4; ++j) {
        float z = 4.57f + (j - 1.5f) * .284f;
        float y = .866f + (j == 1 || j == 2 ? .079f : 0);
        V tip = {-4.68f, y, z + .047f * sinf(t * 1.54f + .19f * j)};
        linkBeam(tip, (V){-4.68f, 2.017f, z}, .035f, .035f, 5, VANILLA);
        taper(tip.x, y - .104f, tip.z, .104f, .062f, .152f, 7, yarn[j]);
    }
}
static void soupTable(const Game *g, float t, bool sitting) {
    bellPulls(g, t);
    unsigned k = g->p.passage;
    Color soup = (Color[]){0xffc569, 0xff9155, 0xc5d54d, 0xffc569}[shipSupper(&g->p)];
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2) {
            bowl(3.33f + i * .481f, .797f, -3.61f + j * .636f, .205f, j == 1 ? 0xa9d9db : VANILLA,
                 k & FED_CREW ? soup : BRONZE);
        }
    if (sitting) {
        // Taking a place does not move the saved traveler, even for one
        // frame. The ordinary menu close returns to the near bench.
        traveler(g, (V){2.19f, 0, -4.211f}, PI / 2);
        figure(g, (Guest){0, 3, 1, 1, 3, SMITH_APRON | SITTING_DOWN}, (V){4.47f, 0, -3.012f},
               -1.834f, 0, 92);
        if (g->page == SLEEVE_PAGE)
            figure(g, (Guest){3, 2, 3, 2, 1, 4 | SITTING_DOWN}, (V){2.19f, 0, -3.012f}, 1.94f, 0, 91);
        else
            figure(g, (Guest){6, 3, 3, 2, 5, FERRY_COAT | SITTING_DOWN}, (V){2.19f, 0, -3.012f}, 1.94f,
                   0, 117);
        taper(4.458f, .505f, -4.211f, .26f, .246f, .158f, 9, LIFE_RING);
        taper(4.458f, .642f, -4.211f, .259f, .27f, .038f, 9, OCHRE);
        crab((V){4.458f, .684f, -4.211f}, 1.355f, 0xff8a5a, t);
    } else {
        bool talk = g->page == TALK && g->dialog == GALLEY_BRIM;
        bool fruit = talk && (g->p.tallrain & RETURN_CARGO);
        int before = stats.actors;
        figure(g, (Guest){0, 3, 1, 1, 3, SMITH_APRON}, (V){4.12f, 0, 4.46f},
               talk ? -1.811f : -PI / 2, talk ? 0 : 5, 92);
        if (fruit && stats.actors > before) {
            V at = handsNow[1];
            at.y += .102f;
            at.x -= .056f;
            ferryOrange(at, (V){.024f, .063f, -.148f});
        }
    }
    if ((g->p.tallrain & RETURN_CARGO) && !(g->page == TALK && g->dialog == GALLEY_BRIM))
        orangePeel(t);
    taper(.12f, 1.485f, 6.5f, .568f, .573f, .047f, 11, k & FED_CREW ? soup : 0xe8b770);
    for (int j = 0; j < 11; j++) {
        float a = j * 2.41f, r = .113f + .111f * (j % 4), lift = .012f * sinf(4 * t + j);
        taper(.12f + r * cosf(a), 1.532f + lift, 6.5f + r * sinf(a), .072f, .062f, .031f, 5,
              j % 3 ? VANILLA : GREEN_PAINT);
    }
    for (int j = 0; j < 6; j++) {
        float u = fmodf(t * .5f + j * .31f, 1);
        sparkle((V){.12f + .38f * sinf(j * 4 + t + u), 1.59f + u, 6.48f + .24f * cosf(j + u)}, t,
                .046f + .034f * u, VANILLA);
    }
    lampPool(GALLEY, .12f, 5.419f, 2.62f, 90);
    glowPool(GALLEY, .08f, 5.129f, 1.653f, 63, 0xff8b42);
    lampPool(GALLEY, 3.33f, -3.61f, 2.86f, 98);
}
static void spoonRack(const Game *g, float t) {
    bool test = g->page == SHIP_PAGE && g->helm.mode == SEA_LIFT;
    bool brick =
        test ? g->helm.brick : (g->p.passage & TRUE_NORTH) && !(g->p.passage & BOW_COMPASS);
    float f = test ? g->helm.height * .5f : (g->p.passage & ADRIFT) ? 1 : 0;
    float y = .613f + 2.44f * f;
    limb((V){-4.46f, y + .39f, -7.648f}, (V){-4.46f, 4.09f, -7.648f}, .036f, .037f, 5, VANILLA);
    if (brick)
        box3(-4.46f, y, -7.65f, .262f, .428f, .236f, 0xe47841);
    else
        taper(-4.46f, y, -7.65f, .234f, .273f, .413f, 6, TAR_LINE);
    box3(-4.46f, y - .062f, -7.65f, .291f, .062f, .281f, ELM);
    float other = 3.103f - 2.44f * f;
    limb((V){-3.88f, other, -7.641f}, (V){-3.88f, 4.07f, -7.641f}, .036f, .037f, 5, VANILLA);
    box3(-3.88f, other, -7.63f, .244f, .084f, .406f, OCHRE);
    for (int i = 0; i < 4; i++) {
        V peg = {-.98f + .526f * i, 1.779f, -8.695f};
        V tip = {peg.x + (!brick && i < 3 ? -.294f : 0) + .022f * sinf(2 * t + i), 1.159f, -8.696f};
        Color c = i == 3 ? OCHRE : 0xbdd7df;
        limb(peg, tip, .029f, .044f, 5, c);
        limb((V){tip.x, tip.y, tip.z - .029f}, (V){tip.x, tip.y, tip.z + .027f}, .129f, .104f, 8,
             c);
    }
}

void shipScene(const Game *g) {
    float t = g->poseTime * DT;
    if (g->p.area == SHIP_DECK)
        afterDeck(g, t);
    else {
        soupTable(g, t, false);
        spoonRack(g, t);
    }
}
bool sleeveSupper(const Game *g) {
    return g->page == SLEEVE_PAGE && g->p.area == GALLEY &&
                   (g->hem.mode == HEM_SAIL || g->hem.mode == HEM_KNOT ||
                    g->hem.mode == HEM_CHOOSE);
}
// Set the arrival on each existing landing. Both friends are on
// permanent ground. The party and the traveler's feet never move.
static bool passengerView(const Game *g) {
    if (g->page != SLEEVE_PAGE)
        return false;
    if (g->p.area == NET_LOFT && (g->hem.mode == HEM_OFFER || g->hem.mode == HEM_RULE)) {
        eye = (V){2.42f, 1.933f, -1.938f};
        yaw = .452f;
        pitch = .273f;
        day = 1;
        setSightline();
        callScene(g);
        return true;
    }
    if (g->p.area == GALLEY && g->hem.mode == HEM_RULE && g->hem.frame.frame == SHIP_FRAME) {
        eye = (V){-.941f, 1.551f, 4.21f};
        yaw = -1.471f;
        pitch = .198f;
        day = 1;
        setSightline();
        shipScene(g);
        return true;
    }
    if (g->hem.mode != HEM_LAND)
        return false;
    static const Guest host[] = {{0, 3, 4, 2, 3, FERRY_COAT}, {2, 4, 2, 0, 1, SMITH_APRON},
                                 {3, 3, 2, 1, 4, POST_RIDER}, {4, 3, 5, 3, 4, MOSSCLOAK}};
    static const int label[] = {PINDA, TAVI, NETTY, HESTER};
    int i = sleevePort(g->p.area);
    if (i < 0 || i >= COUNT(host))
        return false;
    float z = g->p.z;
    eye = (V){0, 1.59f, z - 2.619f};
    yaw = 0;
    pitch = .176f;
    setSightline();
    int was = guestHabit;
    guestHabit = WAVING;
    figure(g, host[i], (V){.744f, 0, z + .324f}, -PI + .793f, 0, label[i]);
    guestHabit = HANDS_TOGETHER;
    figure(g, (Guest){3, 2, 3, 2, 1, 4}, (V){-.78f, 0, z}, PI - .732f, 0, 91);
    guestHabit = was;
    return true;
}
bool shipCamera(const Game *g) {
    if (passengerView(g))
        return true;
    if (g->p.area == SHIP_DECK && g->page == SAND_PAGE && g->sand.mode == SAND_SAIL) {
        eye = (V){-2.54f, 1.85f, 7.956f};
        yaw = -.285f;
        pitch = .294f;
        setSightline();
        afterDeck(g, g->poseTime * DT);
        return true;
    }
    if (g->page == TALK && g->p.area == GALLEY && g->dialog == GALLEY_BRIM) {
        eye = (V){1.78f, 1.653f, 3.821f};
        yaw = 1.304f;
        pitch = .215f;
        day = 1;
        setSightline();
        shipScene(g);
        return true;
    }
    bool invited = sleeveSupper(g);
    if (g->page != SHIP_PAGE && !invited)
        return false;
    int mode = invited ? SEA_TABLE : g->helm.mode;
    if (mode == SEA_SIGN) {
        V landing = {sites[SALT_TENDER].x, 0, sites[SALT_TENDER].z};
        eye = (V){15.91f, surface(FIELD, 13.68f, -707.34f) + 1.95f, -699.4f};
        yaw = -2.712f;
        pitch = .152f;
        setSightline();
        tender(g, landing);
        return true;
    }
    if (mode == SEA_LIFT || mode == SEA_CHANGE || mode == SEA_TESTED || mode == SEA_SET ||
        mode == SEA_NORTH) {
        eye = (V){-2.28f, 3.05f, .57f};
        yaw = -3.032f;
        pitch = .308f;
        day = 1;
        setSightline();
        spoonRack(g, g->poseTime * DT);
        return true;
    }
    if (mode == SEA_HOME || mode == SEA_REPORT) {
        day = mode == SEA_HOME ? .436f : .85f;
        eye = (V){0, 2.86f, 10.15f};
        yaw = 0;
        pitch = .101f;
        setSightline();
        float t = g->poseTime * DT;
        if (mode == SEA_HOME)
            shoreLights(t, -1.75f, 43.f);
        else
            leadingLights(t);
        return true;
    }
    if (mode == SEA_STEW || mode == SEA_DISH) {
        eye = (V){-1.14f, 2.743f, 1.397f};
        yaw = .246f;
        pitch = .326f;
        day = 1;
        setSightline();
        soupTable(g, g->poseTime * DT, false);
        return true;
    }
    if (mode != SEA_TABLE)
        return false;
    eye = invited ? (V){4.097f, 2.012f, -5.465f} : (V){4.59f, 3.083f, -8.41f};
    yaw = invited ? -.655f : -.294f;
    pitch = invited ? .356f : .537f;
    day = 1;
    setSightline();
    soupTable(g, g->poseTime * DT, true);
    spoonRack(g, g->poseTime * DT);
    return true;
}
