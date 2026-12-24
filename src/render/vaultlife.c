#include "dungeon.h"

enum {
    INK_STONE = 0x20243d,
    ROSEWOOD = 0x77364b,
    JADE = 0x198080,
    GLAZE = 0x7bd4cc,
    CLAY = 0xa3543b,
    SAND = 0xd89b6a,
    RUST = 0x86413c,
    SILK = 0xffdb9f
};
// Replace the lower span of each wall with actual courses. A decal a
// few fingers' width in front will flicker at the far end on 16-bit depth.
void vaultWall(int a, int j, float w, float d, float top, Color high) {
    Color bed = a == TIDE_GLASS || a == HOURWELL ? 0x30586c : a == EMBER_RISE ? 0x754054 : 0x49446b;
    float x = j * w, z = j * d;
    for (int i = 0; i < 16; i++) {
        float p = -d + i * (d / 8), q = -d + (i + 1) * (d / 8);
        float b = surface(a, 0, p), h = surface(a, 0, q);
        quad((V){x, b + 2.5f, p}, (V){x, h + 2.5f, q}, (V){x, top + .16f, q}, (V){x, top + .16f, p},
             high);
        for (int k = 0; k < 4; k++) {
            float low = k == 0 ? -1.f : k * .625f, up = (k + 1) * .625f;
            int n = (i * 5 + k * 3 + 8 + k * j) % 7;
            quad((V){x, b + low, p}, (V){x, h + low, q}, (V){x, h + up, q}, (V){x, b + up, p},
                 shade(bed, .79f + .052f * n));
        }
    }
    float y = surface(a, 0, z);
    quad((V){-w, y + 2.5f, z}, (V){w, y + 2.5f, z}, (V){w, top + .16f, z}, (V){-w, top + .16f, z},
         shade(high, 1.1f));
    for (int k = 0; k < 4; k++) {
        float low = y + (k == 0 ? -1.f : k * .625f), up = y + (k + 1) * .625f;
        for (int i = 0; i < 15; i++) {
            float u = -w + (i * 2 + (k % 2 ? 1 : 0)) * (w / 14);
            float p = fmaxf(-w, u - w / 14), q = fminf(w, u + w / 14);
            if (p >= q - .001f)
                continue;
            quad((V){p, low, z}, (V){q, low, z}, (V){q, up, z}, (V){p, up, z},
                 shade(bed, .798f + .057f * ((i * 7 + k * j + 10) % 6)));
        }
    }
}
static V anglePoint(V p, float a, float r) {
    return (V){p.x + r * cosf(a), p.y + r * sinf(a), p.z};
}
// The wheel has square replaceable teeth. The small pin marks one
// revolution on the larger wheel of the paired bellows.
static void winding(V p, float r, int n, Color metal) {
    wheel(p, .89f * r, .185f * r, 2 * n, metal);
    wheel(p, r * .261f, r * .26f, n, BRONZE);
    for (int i = 0; i < n; i++) {
        float a = 2 * PI * i / n, k = 1.44f / n;
        quad(anglePoint(p, a - k, r * .878f), anglePoint(p, a + k, r * .878f),
             anglePoint(p, a + k * .87f, r), anglePoint(p, a - k * .87f, r), metal);
        if (i % 2 == 0)
            quad(anglePoint(p, a - k * .47f, r * .21f), anglePoint(p, a + k * .47f, r * .21f),
                 anglePoint(p, a + k * .44f, r * .766f), anglePoint(p, a - k * .47f, r * .766f),
                 metal);
    }
    limb(p, (V){p.x, p.y, p.z + .118f}, .11f * r, .14f * r, 7, SUNLIT);
}
static void draught(void) {
    for (int j = -1; j <= 1; j += 2) {
        float z = j == 1 ? -1 : 5.5f;
        float y = surface(EMBER_RISE, 0, z);
        // Copper receiver. The bellows hang above the three active vents.
        float x = j * 12.24f;
        taper(x, y + 3.1f, z, .36f, 1.15f, 1.27f, 9, BRONZE);
        for (int i = 0; i < 5; i++) {
            float h = y + 4.33f + i * .366f;
            taper(x, h, z, i % 2 ? .81f : 1.16f, i % 2 ? 1.17f : .81f, .382f, 9,
                  i % 2 ? RUST : 0xb94d2a);
        }
        taper(x, y + 6.124f, z, .816f, .826f, .197f, 9, SUNLIT);
        for (int k = -1; k <= 1; k += 2) {
            float t = z + k * 1.431f;
            box3(13.281f * j, y - .19f, t, .205f, 5, .163f, COPPER);
            box3(13.034f * j, y + .16f, t, .067f, 3.71f, .074f, 0xff984c);
            for (int i = 0; i < 3; i++)
                box3(13.187f * j, y + .14f + i * 1.285f, t, .29f, .238f, .235f, BRONZE);
            limb((V){x, y + 6.3f, z}, (V){10.01f * j, y + 7.44f, t}, .341f, .292f, 7, CLAY);
            limb((V){10.01f * j, y + 7.44f, t}, (V){10.01f * j, 14.98f, t}, .29f, .29f, 7, BRONZE);
        }
        winding((V){j * 10.12f, y + 7.21f, z - 1.52f}, 1.68f, 18, COPPER);
        winding((V){j * 10.12f, y + 7.21f, z + 1.52f}, 1.68f, 18, COPPER);
        // Embers mark the two safe ends of the run. No glowing bits
        // along the cross-wind where they might read as another hazard.
        float bx = 6, bz = j > 0 ? 11.97f : -7.5f, base = surface(EMBER_RISE, 0, bz);
        for (int k = -3; k <= 3; k++) {
            float t = bz + k * .402f;
            for (int i = 0; i < 5; i++) {
                float tx = bx + .89f * sinf(i + 3 * k + .25f);
                dais(tx, base + .02f, t, .051f + .044f * cosf(i * k), .04f, 6,
                     k % 2 ? CLAY : 0x443041);
            }
        }
        // A hanging iron flue and grate over the pilot and the upper lamp.
        float lx = 6, lz = j == 1 ? 11.8f : -7.5f;
        float h = j == 1 ? 11.04f : 6.11f;
        taper(lx, h, lz, 1.829f, .743f, 1.63f, 10, BRONZE);
        taper(lx, h + 1.59f, lz, .75f, .748f, 14.92f - h - 1.59f, 10, INK_STONE);
        taper(lx, h - .247f, lz, 1.867f, 1.872f, .288f, 10, COPPER);
        dais(lx, h - .257f, lz, 1.473f, 1.473f, 10, 0x421f36);
        for (int k = -2; k <= 2; k++)
            box3(lx, h - .31f, lz + .521f * k, 1.537f - .084f * k * k, .054f, .063f, 0xc45339);
        // Ash sweep around the hearth and a rake of boards at the wall.
        for (int i = 0; i < 4; i++) {
            float r = 1.53f + i * .171f;
            dais(lx, base + .028f, lz, r, .151f, 20, i % 2 ? 0x63374c : 0xba5841);
        }
        for (int k = -2; k <= 2; k++) {
            float u = lx + .72f * k;
            box3(u, base + .21f, j * 16.31f, .245f, 1.073f, .136f, INK_STONE);
            box3(u, base + .331f, j * 16.151f, .146f, .634f, .044f, 0xc95132);
            box3(u, base + .461f, j * 16.092f, .079f, .424f, .041f, 0xffaf57);
        }
        box3(6, base + 1.317f, j * 16.28f, 2.02f, .223f, .152f, BRONZE);
    }
}
static void spillways(void) {
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 10.29f;
        for (int i = -1; i < 2; i++) {
            float z = 2.f + i * 5.04f;
            // Copper flutes lead the overflowing basin back through the wall.
            float length = i ? 1.71f : 1.772f;
            box3(x + j * length, .007f, z, 1.52f, .014f, .625f, 0x185470);
            for (int n = -1; n <= 1; n += 2) {
                box3(x + j * 1.971f, .011f, z + .64f * n, 1.274f, .021f, .082f, GLAZE);
                limb((V){j * 13.6f, 5.12f, z + .85f * n}, (V){x + j * .32f, 7.37f, z}, .109f, .19f,
                     6, JADE);
                for (int k = 0; k < 4; k++) {
                    float u = x + j * (1.532f + .458f * k);
                    box3(u, .031f, z + n * .287f, .101f, .012f, .272f, 0x6da7ad);
                }
            }
            // Concentric drops, rivets and an iron catch against the limestone.
            dais(x, .056f, z, .867f, .063f, 20, 0x49bfd6);
            dais(x - .21f, .058f, z + .05f, .446f, .033f, 12, MOONLIT);
            for (int n = 0; n < 9; n++) {
                float a = 2 * PI * n / 9;
                dais(x + 1.691f * sinf(a), .028f, z + 1.691f * cosf(a), .105f, .105f, 5, BRONZE);
            }
            box3(j * 13.48f, .123f, z, .122f, 1.96f, .912f, 0x18354c);
            for (int n = -2; n <= 2; n++) {
                float h = 1.927f - .218f * fabsf((float)n);
                box3(j * 13.319f, .015f, z + .321f * n, .061f, h, .051f, 0x817788);
            }
            // Vary the mineral accretions under each joint. No alpha pass.
            for (int n = 0; n < 8; n++) {
                float t = z + (n - 3.5f) * .146f, h = 1.2f + .86f * cosf(n * 13.04f + i * 2.37f);
                float u = 13.428f * j;
                tri((V){u, 7.11f, t}, (V){u - j * .106f, 7.11f - h, t + .096f},
                    (V){u, 7.11f, t + .213f}, n % 2 ? JADE : GLAZE);
            }
        }
    }
}

// Marking time in the floor. Stop the arcs where the raised stair starts.
// A single pair of rails leads from each office to its own side door.
static void calendar(void) {
    for (int i = 0; i < 84; i++) {
        float a = PI * (1.066f * i / 83.f - .033f), s = sinf(a), c = cosf(a);
        float r = i % 7 ? 6.93f : 6.31f;
        tri((V){7.4f * c - .072f * s, .023f, -.5f - 7.4f * s - .072f * c},
            (V){r * c, .023f, -.5f - r * s},
            (V){7.4f * c + .072f * s, .023f, -.5f - 7.4f * s + .072f * c}, i % 7 ? SAND : SILK);
        if (i % 7 == 0)
            dais(5.97f * c, .021f, -.5f - 5.97f * s, .172f, .117f, 8, 0x81bfc6);
    }
    for (int j = -1; j <= 1; j += 2) {
        Color glass = j > 0 ? 0xff9050 : GLAZE;
        // Hanging cage of counterweights at either end of the golden wings.
        for (int k = -1; k <= 1; k += 2) {
            float x = 10.856f * j + k * .587f, z = .62f + k * .313f;
            float y = 5.69f + 1.86f * j * k;
            limb((V){j * 7.95f, 16.955f, z}, (V){x, 15.661f, z}, .075f, .081f, 5, BRONZE);
            limb((V){x, 15.664f, z}, (V){x, y, z}, .069f, .069f, 5, 0xc38b67);
            taper(x, y, z, .56f, .12f, .83f, 6, SAND);
            taper(x, y - 1.9f, z, .42f, .415f, 1.94f, 6, glass);
            for (int i = 0; i < 4; i++)
                taper(x, y - i * .646f - .037f, z, .456f, .444f, .178f, 6, COPPER);
            taper(x, y - 2.51f, z, .01f, .484f, .575f, 6, BRONZE);
            box3(j * 10.332f, .016f, -4 + k * .36f, 4.07f, .013f, .068f, 0x90615b);
            box3(j * 11.21f, .031f, -4 + k * .36f, 3.2f, .01f, .022f, glass);
        }
        // A star-path mosaic between the two calendar windows.
        for (int row = 0; row < 3; row++) {
            for (int i = 0; i < 12; i++) {
                float x = j * (5.56f + .373f * i),
                      z = -9.83f - row * 1.347f + .61f * cosf(row * 3 + i * .313f);
                dais(x, .022f, z, i % 5 ? .062f : .164f, .061f, 5, i % 5 ? 0x9992b6 : glass);
            }
        }
        for (int i = 0; i < 4; i++) {
            float x = j * (5.43f + i * .257f);
            box3(x, .013f, -13, .066f, .01f, 3.446f, i % 2 ? 0x856269 : BRONZE);
        }
        winding((V){10.86f * j, 15.643f, .476f}, 1.56f, 16, SAND);
        for (int i = 0; i < 3; i++) {
            float x = j * (6.1f + i * 2.021f), y = 12.1f + i * .762f;
            winding((V){x, y, 16.248f}, 1.089f, 14, i % 2 ? SAND : COPPER);
        }
    }
}
// Dispatch bags hang mouth down. A long spill from one torn seam lands
// beside the desk. These old letters carry the same red hand stamp.
static void stampRoom(void) {
    for (int j = -1; j <= 1; j += 2) {
        limb((V){j * 4.2f, 8.62f, -2.63f}, (V){j * 4.2f, 5.574f, -2.63f}, .062f, .067f, 5, BRONZE);
        limb((V){j * 4.2f, 5.617f, -2.63f}, (V){j * 1.4f, 5.617f, -2.63f}, .104f, .107f, 6, COPPER);
        for (int i = 0; i < 3; i++) {
            float x = j * (1.749f + i * 1.084f), z = -2.613f;
            float h = 5.39f - .279f * cosf(j * 1.31f + i);
            Color c = i == 1 ? JADE : 0xa7433d;
            taper(x, h - .04f, z, .208f, .104f, 5.679f - h, 6, BRONZE);
            taper(x, h - .841f, z, .321f, .487f, .848f, 6, c);
            taper(x, h - .889f, z, .214f, .308f, .151f, 6, SAND);
            taper(x, h - 1.03f, z, .374f, .192f, .188f, 6, c);
            box3(x, h - .604f, z - .424f, .19f, .31f, .015f, SILK);
            box3(x, h - .454f, z - .446f, .129f, .039f, .013f, BRONZE);
        }
    }
    for (int n = 0; n < 19; n++) {
        float x = -1.832f - .679f * sinf(n * 2.74f) - n * .129f, z = -2.67f + n * .344f;
        float y = .021f + .004f * (n % 4);
        float r = .128f + .064f * cosf(n * 6.79f);
        V a = {x - r, y, z + .14f}, b = {x + .23f, y, z + r};
        quad(a, b, (V){x + r, y, z - .11f}, (V){x - .23f, y, z - r}, 0xffdea5);
        a.y = b.y = y + .006f;
        tri(a, b, (V){x, y + .011f, z - .051f}, 0xb77852);
        dais(x, y + .016f, z, .046f, .046f, 5, ROSEWOOD);
    }
}
static void listeningTubing(void) {
    for (int j = -1; j <= 1; j += 2) {
        Color c = j > 0 ? 0xe18b55 : GLAZE;
        // The pipes behind each bell end in a matching fan of reeds.
        float x = j * 6;
        for (int i = 0; i < 7; i++) {
            float z = -2.9f + .959f * i, t = 12.06f * j;
            float y = 2.56f + .93f * cosf(i * 1.022f) + .38f * (j < 0 ? i : 6 - i);
            taper(t, 1.12f, z, .289f, .258f, y, 8, j > 0 ? RUST : 0x326f78);
            taper(t, y + 1.085f, z, .341f, .342f, .168f, 8, c);
            taper(t, y + 1.25f, z, .25f, .25f, .023f, 8, INK_STONE);
            limb((V){t, 1.096f, z}, (V){12.59f * j, .625f, z}, .28f, .27f, 6, BRONZE);
        }
        // Paired lines inlaid with the office colors. The path down
        // the middle stays clear while the player separates the voices.
        for (int k = -1; k <= 1; k += 2) {
            float u = x + j * k * .216f;
            box3(u, .014f, -6.93f, .099f, .014f, 5.135f, BRONZE);
            box3(u, .029f, -6.93f, .039f, .014f, 5.135f, c);
            box3(j * 4 + k * .216f, .012f, 6.964f, .10f, .014f, 2.682f, BRONZE);
            box3(j * 4 + k * .216f, .03f, 6.964f, .036f, .01f, 2.682f, c);
            limb((V){x + k * .216f, .012f, 2.608f}, (V){j * 4 + k * .216f, .012f, 4.307f}, .042f,
                 .036f, 5, c);
        }
        for (int i = 0; i < 7; i++) {
            float z = -3.71f - i * 1.238f;
            dais(x, .04f, z, .386f, .086f, 12, i % 2 ? COPPER : c);
        }
        // The standing wave of the last order can be read from the doors.
        for (int i = 0; i < 20; i++) {
            float h = .21f + .28f * (1 + cosf(i * .921f)) + .24f * cosf(i * .41f);
            float u = j * (.81f + i * .19f);
            skyStrip(HOURWELL, u, .057f, -7.6f - h, -7.6f + h, .017f, i % 4 ? 0x538b98 : c);
        }
    }
}
// Vesper's cast-off feathers were the pattern for this iron grille.
static void plumage(void) {
    for (int j = -1; j <= 1; j += 2) {
        for (int i = -1; i <= 1; i++) {
            float z = i * 7.848f;
            float x = j * 14.54f;
            for (int k = -1; k <= 1; k += 2) {
                for (int n = 0; n < 9; n++) {
                    float y = 2.22f + .752f * n;
                    float len = .96f + 1.12f * sinf((n + 1) * .281f);
                    V tip = {x, y - 2.18f, z + len * k};
                    tri((V){x, y, z}, tip, (V){x, y - .591f, z}, (n + i) % 3 ? 0x965159 : 0xc57552);
                    tri((V){x + .02f, y, z}, (V){tip.x + .02f, tip.y, tip.z}, (V){x + .02f, y - .623f, z + k * len * .617f},
                        (n + i) % 3 ? 0x7e4454 : 0x984b42);
                }
            }
            limb((V){x, 1.12f, z}, (V){x, 11.87f, z}, .085f, .123f, 5, BRONZE);
            taper(x, .49f, z, .001f, .175f, .776f, 6, SAND);
            winding((V){j * 9.513f, 12.673f, z}, 1.486f, 18, i ? COPPER : BRONZE);
            limb((V){j * 9.513f, 12.637f, z}, (V){x, 10.73f, z}, .099f, .114f, 6, BRONZE);
            limb((V){j * 9.513f, 12.673f, z}, (V){j * 9.513f, 19.951f, z}, .098f, .144f, 6, SAND);
        }
        // Broken flanges around the edge. Match the eclipse teeth, leave
        // Vesper's three resonators and every warning line uninterrupted.
        for (int i = 0; i < 52; i++) {
            float z = i * .479f - 12;
            float x = j * 13.87f;
            tri((V){x, .021f, z - .186f}, (V){x - j * (i % 4 ? .66f : 1.09f), .021f, z},
                (V){x, .021f, z + .207f}, i % 4 ? 0x6e4254 : 0xa15b4f);
        }
    }
}

// The Underfair. Glaziers, dyers and potters stored the best of their
// goods above the flood mark. A knotted tide rope still crosses the lock.
static void wares(void) {
    for (int j = -1; j <= 1; j += 2) {
        float x = 11.729f * j;
        for (int i = 0; i < 3; i++) {
            float z = 5.4f + 3.44f * i;
            for (int k = -1; k <= 1; k++) {
                float t = z + k * .823f;
                Color c = k < 0 ? SAND : k == 0 ? JADE : ROSEWOOD;
                if (i == 0) {
                    taper(x, 1.136f, t, .193f, .311f, .414f, 6, c);
                    taper(x, 1.55f, t, .314f, .11f, .182f, 6, shade(c, 1.32f));
                    taper(x, 1.716f, t, .094f, .172f, .187f, 6, SILK);
                } else if (i == 1) {
                    for (int n = 0; n <= k + 1; n++) {
                        box3(x, 1.137f + .18f * n, t, .381f, .169f, .342f, n % 2 ? 0xf2bb8d : c);
                        box3(x, 1.237f + .18f * n, t, .391f, .021f, .307f, n % 2 ? c : SILK);
                    }
                } else {
                    taper(x, 1.134f, t, .111f, .327f, .279f, 7, c);
                    taper(x, 1.399f, t, .374f, .36f, .089f, 7, SILK);
                    taper(x, 1.488f, t, .278f, .281f, .023f, 7, BRONZE);
                }
                // Trading marks stitched into the skirts.
                float u = j * 11.236f;
                box3(u, .391f, t, .049f, .542f, .336f, c);
                tri((V){u - .06f * j, .391f, t - .336f}, (V){u - .06f * j, .391f, t + .336f},
                    (V){u - .06f * j, .14f, t}, c);
                tri((V){u - .064f * j, .807f, t - .156f}, (V){u - .064f * j, .807f, t + .156f},
                    (V){u - .064f * j, .4f, t}, SILK);
            }
        }
        for (int i = 0; i < 18; i++) {
            float u = j * (3.77f + i * .568f), x2 = u + j * .568f;
            float h = 5.316f + .052f * (i - 7) * (i - 7), h2 = 5.316f + .052f * (i - 6) * (i - 6);
            float z = 2.13f * j;
            limb((V){u, h, z}, (V){x2, h2, z}, .034f, .034f, 4, SAND);
            if (i % 2 == 0) {
                V p = {u, h, z}, q = {x2, h2, z};
                tri(p, q, (V){u + j * .282f, h - .693f, z + .121f}, i % 4 ? SAND : GLAZE);
            }
        }
        limb((V){3.77f * j, 7.864f, 2.13f * j}, (V){3.77f * j, 11.03f, 0}, .063f, .071f, 6, COPPER);
        // Cork floats and braided hawsers by the canal edge.
        for (int k = -1; k <= 1; k += 2) {
            float u = j * 10.58f, z = 3.468f * k;
            for (int i = 0; i < 4; i++)
                dais(u, .054f, z, .693f - .123f * i, .084f, 16, i % 2 ? SAND : BRONZE);
        }
    }
}
void vaultWorks(int a) {
    switch (a) {
    case ORRERY:
        calendar();
        break;
    case TIDE_GLASS:
        spillways();
        break;
    case EMBER_RISE:
        draught();
        break;
    case POST_LOFT:
        stampRoom();
        break;
    case MERIDIAN:
        plumage();
        break;
    case HOURWELL:
        listeningTubing();
        break;
    case UNDERFAIR:
        wares();
        break;
    }
}
