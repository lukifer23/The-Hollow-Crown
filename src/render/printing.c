#include "dungeon.h"

enum { MULBERRY = 0x713254, TIN = 0x6c6b9b, FILM = 0x5bd3cb, DARK = 0x141839, PAPER = 0xffde94 };
static void pinwheel(float x, float y, float z, float r, int points, float phase, Color c) {
    V m = {x, y, z};
    for (int i = 0; i < 2 * points; i++) {
        float a = phase + i * PI / points, b = a + PI / points;
        float r0 = i % 2 ? r : r * .385f, r1 = i % 2 ? r * .385f : r;
        tri(m, (V){x + r0 * sinf(a), y + r0 * cosf(a), z},
            (V){x + r1 * sinf(b), y + r1 * cosf(b), z}, i % 2 ? c : shade(c, .8f));
    }
}
static void tympan(void) {
    // The big round window is glazed in three layers. The same punched
    // stars reappear in the spool and on the traveler's little lantern.
    V center = {0, 7.69f, 13.3f};
    for (int k = 0; k < 24; k++) {
        float a = k * PI / 12, b = a + PI / 12;
        tri(center, (V){4.05f * sinf(a), center.y + 4.05f * cosf(a), center.z},
            (V){4.05f * sinf(b), center.y + 4.05f * cosf(b), center.z},
            k % 2 ? 0x2c4993 : 0x333777);
    }
    wheel((V){0, center.y, 13.18f}, 4.18f, .34f, 48, BRONZE);
    wheel((V){0, center.y, 13.14f}, 4.1f, .087f, 48, SUNLIT);
    wheel((V){0, center.y, 13.12f}, 3.78f, .06f, 48, PAPER);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6;
        pinwheel(3.35f * sinf(a), center.y + 3.35f * cosf(a), 13.06f, .29f, 4, a, PEARL);
    }
    rune(RUNE_MOON, (V){-.2f, center.y, 13.02f}, 2.71f, true, 0xffbb61);
    pinwheel(.8f, 8.2f, 13, .91f, 7, 0, PEARL);
    for (int i = -3; i <= 3; i++) {
        box3(i * 2.47f, 1.51f, 12.7f, 1.21f, 2.01f, .71f, 0x632e3c);
        box3(i * 2.47f, 3.46f, 12.7f, 1.236f, .147f, .785f, 0xd3854f);
        for (int j = 0; j < 4; j++) {
            float y = 1.62f + j * .464f;
            box3(i * 2.47f, y, 11.94f, 1.12f, .412f, .089f, (i + j) % 2 ? 0x874351 : 0x9c4952);
            box3(i * 2.47f, y + .086f, 11.8f, .212f, .211f, .053f, SUNLIT);
        }
        if (i) {
            float height = i % 2 ? .69f : 1.22f;
            taper(i * 2.47f, 3.621f, 12.7f, .51f, .51f, height, 9, BRONZE);
            taper(i * 2.47f, 3.671f, 12.7f, .55f, .55f, height - .1f, 9, i % 3 ? FILM : MULBERRY);
            taper(i * 2.47f, 3.61f + height, 12.7f, .61f, .61f, .114f, 9, SUNLIT);
        }
    }
}
static void printBench(void) {
    // A tabletop iron screw press, broad oak handle and the open brass
    // shutter into which the glass slides. Keep the player's side clear.
    dais(0, 1.527f, 6.5f, 2.07f, 2.07f, 28, MULBERRY);
    dais(0, 1.552f, 6.5f, 2.11f, .08f, 28, SUNLIT);
    box3(0, 1.53f, 6.5f, 1.24f, .94f, .83f, BRONZE);
    box3(0, 2.33f, 6.5f, 1.32f, .17f, .88f, 0xd98958);
    box3(0, 1.63f, 5.65f, 1.05f, .55f, .073f, MULBERRY);
    for (int j = -1; j <= 1; j += 2) {
        taper(j, 2.5f, 6.56f, .132f, .132f, 1.47f, 8, TIN);
        for (int k = 0; k < 4; k++)
            taper(j, 2.5f + k * .46f, 6.56f, .184f, .186f, .082f, 8, SUNLIT);
        pinwheel(j * .72f, 1.91f, 5.526f, .213f, 5, 0, PEARL);
    }
    box3(0, 3.85f, 6.56f, 1.31f, .24f, .287f, 0x804652);
    box3(0, 3.95f, 6.555f, 1.34f, .052f, .31f, SUNLIT);
    taper(0, 3.04f, 6.56f, .127f, .127f, 1.54f, 9, SLATE);
    for (int k = 0; k < 9; k++) {
        float y = 3.07f + .15f * k;
        limb((V){-.13f, y, 6.56f}, (V){.13f, y + .081f, 6.56f}, .06f, .06f, 5, COPPER);
    }
    limb((V){-1.4f, 4.49f, 6.11f}, (V){1.4f, 4.49f, 7.01f}, .082f, .083f, 7, SUNLIT);
    taper(0, 2.93f, 6.56f, .647f, .242f, .24f, 8, BRONZE);
    box3(0, 2.865f, 6.56f, .832f, .096f, .479f, SUNLIT);
    box3(0, 2.51f, 6.48f, .824f, .071f, .56f, DARK);
    box3(0, 2.588f, 6.44f, .72f, .015f, .534f, PEARL);
    pinwheel(0, 3.967f, 6.215f, .32f, 6, 0, MOONLIT);
}
static void ribbonBook(void) {
    box3(-6, 1.01f, -4, 1.35f, .13f, .67f, 0xb76143);
    for (int j = -1; j <= 1; j += 2) {
        float x = -6 + 1.07f * j;
        box3(x, 0, -4, .17f, 1.01f, .58f, BRONZE);
        box3(x, 0, -4, .264f, .14f, .641f, SUNLIT);
    }
    box3(-6, 1.14f, -4, .68f, .052f, .48f, 0x882c44);
    for (int j = -1; j <= 1; j += 2) {
        box3(-6 + j * .308f, 1.171f, -4, .295f, .073f, .435f, PAPER);
        for (int k = 0; k < 6; k++)
            box3(-6 + j * .31f, 1.248f, -4.35f + k * .064f, .19f + .023f * (k % 3), .009f, .011f,
                 BRONZE);
    }
    box3(-6.579f, 1.251f, -4.18f, .033f, .012f, .505f, MULBERRY);
    box3(-6.579f, .603f, -4.68f, .033f, .66f, .014f, MULBERRY);
    rune(RUNE_MOON, (V){-6.32f, 1.261f, -3.8f}, .148f, false, 0x353776);
    for (int n = 0; n < 3; n++)
        rune(RUNE_STAR, (V){-5.89f + .147f * n, 1.261f, -3.765f - .11f * (n % 2)}, .065f, false,
             MULBERRY);
    for (int j = 0; j < 2; j++) {
        float x = -7.13f + .249f * j, z = -3.87f + j * .209f;
        box3(x, 1.14f, z, .104f, .052f, .232f, DARK);
        box3(x, 1.184f, z, .103f, .106f, .215f, 0xc54243);
        taper(x, 1.257f, z + .082f, .108f, .124f, .198f, 8, 0xe05239);
        taper(x, 1.428f, z + .082f, .134f, .14f, .067f, 8, 0xffc561);
        dais(x, 1.5f, z + .082f, .103f, .103f, 8, 0x352344);
        for (int k = 0; k < 3; k++)
            box3(x, 1.295f, z - .143f + .043f * k, .079f, .011f, .009f, PAPER);
    }
    taper(-5, 1.14f, -3.83f, .126f, .083f, .223f, 8, DARK);
    limb((V){-5, 1.349f, -3.83f}, (V){-4.67f, 1.93f, -3.84f}, .013f, .027f, 5, PEARL);
    limb((V){-4.85f, 1.6f, -3.84f}, (V){-4.67f, 1.93f, -3.84f}, .069f, .009f, 5, FILM);
}

void nightPress(void) {
    tympan();
    printBench();
    ribbonBook();
#if defined(__APPLE__)
    int ribbons=nv;
#endif
    // The three ribbons meet at the paper feed. Stitches end exactly
    // where the tiled approach breaks over the step.
    for (int j = -1; j <= 1; j++) {
        float x = j * 2.1f;
        Color c = j == 0 ? 0x913959 : j < 0 ? 0x195378 : 0x237774;
        for (int k = 0; k < 3; k++) {
            const float zs[] = {-13.5f, 0, 4, 4.41f};
            skyStrip(NIGHT_ROOM, x, j ? .1f : 1.82f, zs[k], zs[k + 1], .027f, c);
            skyStrip(NIGHT_ROOM, x + (j ? 0 : 1.68f), .041f, zs[k], zs[k + 1], .043f, PAPER);
            if (!j)
                skyStrip(NIGHT_ROOM, -1.68f, .041f, zs[k], zs[k + 1], .043f, PAPER);
        }
    }
    for (int k = 0; k < 6; k++) {
        for (int j = -1; j <= 1; j += 2)
            rune(k % 2 ? RUNE_STAR : RUNE_MOON, (V){j * 1.25f, .052f, k * 2 - 11.3f}, .225f, false,
                 PAPER);
    }
#if defined(__APPLE__)
    appleMaterial(ribbons,DFRug);
#endif
    // Loom at the east wall. Broad swathes of blue ribbon fan down
    // through overhead bobbins to a feeding drum.
    for (int j = -1; j <= 1; j += 2) {
        box3(10.4f, 0, -4 + 2.42f * j, 1.03f, 1.95f, .215f, 0x783747);
        box3(10.4f, 1.88f, -4 + 2.42f * j, 1.07f, .139f, .253f, COPPER);
        limb((V){10.42f, 1.98f, -4 + 2.42f * j}, (V){9.17f, 7.25f, -4 + 2.42f * j}, .087f, .085f, 6,
             BRONZE);
    }
    limb((V){10.4f, 1.1f, -6.76f}, (V){10.4f, 1.1f, -1.24f}, .926f, .926f, 12, 0xdf985a);
    limb((V){9.17f, 7.25f, -6.73f}, (V){9.17f, 7.25f, -1.27f}, .137f, .137f, 8, SUNLIT);
    for (int i = 0; i < 5; i++) {
        float z = -5.72f + i * .86f;
        Color c = i % 2 ? 0x695cbe : 0x479497;
        quad((V){9.49f, 1.16f, z - .35f}, (V){9.49f, 1.16f, z + .35f}, (V){9.09f, 7.23f, z + .35f},
             (V){9.09f, 7.23f, z - .35f}, c);
        for (int k = 0; k < 11; k++) {
            float x = 9.39f - .035f * k, y = k * .51f + 1.52f;
            quad((V){x, y + .191f, z}, (V){x, y, z - .133f}, (V){x, y - .191f, z},
                 (V){x, y, z + .133f}, k % 3 ? PAPER : DARK);
        }
        V prev = {9.1f, 7.27f, z};
        for (int k = 1; k <= 9; k++) {
            float f = k / 9.f;
            V mid = {9.1f - 20.59f * f, 7.27f + 2.18f * f - 1.77f * sinf(f * PI),
                     z + f * (i - 2) * 3.1f};
            quad((V){prev.x, prev.y, prev.z - .35f}, (V){prev.x, prev.y, prev.z + .35f},
                 (V){mid.x, mid.y, mid.z + .35f}, (V){mid.x, mid.y, mid.z - .35f},
                 shade(c, .86f + k * .063f));
            if (k % 2) {
                float t = mid.y - .66f - (i + k) % 3 * .59f;
                box3(mid.x, t, mid.z, .019f, mid.y - t, .019f, SUNLIT);
                pinwheel(mid.x, t, mid.z, .334f, 5, 1.55f * k, k % 3 ? PEARL : MOONLIT);
            }
            prev = mid;
        }
    }
}

bool nightCamera(int id) {
    if (id == LOST_PLANS) {
        eye = (V){-6.06f, 3.16f, -5.26f};
        yaw = 0;
        pitch = 1.253f;
        return true;
    }
    if (id == NIGHT_PRESS) {
        eye = (V){1.68f, 3.5f, 3.34f};
        yaw = -.489f;
        pitch = .185f;
        return true;
    }
    return false;
}
static void tube(const Game *g, int i, float t) {
    const Site *s = sites + WATER_SIGHT + i;
    bool filled = hasSlide(&g->p, i + 1);
    Color gold = filled ? MOONLIT : SUNLIT;
    float x = s->x, z = s->z, y = surface(s->area, x, z);
    // Suspended instruments, above the walking envelope. Support chords
    // are entirely overhead so no older standing position needs moving.
    V a = {x - .62f, y + 3.73f, z - .31f}, b = {x + .56f, y + 4.42f, z + .48f};
    float top = vaultRoof(s->area);
    limb(a, b, .19f, .36f, 10, 0x506280);
    for (int k = 0; k < 4; k++) {
        float f = .33f * k;
        V p = {a.x + (b.x - a.x) * f, a.y + (b.y - a.y) * f, a.z + (b.z - a.z) * f};
        float r = .236f + .197f * f;
        limb(p, (V){p.x + .093f, p.y + .055f, p.z + .062f}, r, r, 10, gold);
        if (k == 0 || k == 3)
            limb(p, (V){p.x, top + 1.2f, p.z}, .036f, .036f, 5, BRONZE);
    }
    limb((V){x - .82f, a.y - .116f, z - .444f}, a, .114f, .125f, 8, FILM);
    pinwheel(x, y + 2.57f + .081f * cosf(t * 1.47f), z, .423f, 5, t * .55f, gold);
    for (int k = 0; k < 24; k++) {
        float u = k * PI / 12, v = (k + 1) * PI / 12;
        V p[4];
        for (int j = 0; j < 4; j++) {
            float r = j < 2 ? 1.21f : .995f, beta = j == 0 || j == 3 ? u : v;
            p[j].x = x + r * cosf(beta);
            p[j].z = z + r * sinf(beta);
            p[j].y = surface(s->area, p[j].x, p[j].z) + .069f;
        }
        quad(p[0], p[1], p[2], p[3], k % 3 ? gold : SLATE);
    }
}
void nightScene(const Game *g) {
    int a = g->p.area;
    float t = g->poseTime * DT;
    if (a == NIGHT_ROOM) {
        float phase = t * .25f;
        int n = picturesMade(&g->p);
        for (int i = 0; i < 3; i++) {
            float x = (i - 1) * .43f;
            pinwheel(x, 2.697f, 5.94f, .123f, 5, t, i < n ? MOONLIT : SLATE);
        }
        for (int k = 0; k < 16; k++) {
            float f = k * PI / 8 + phase;
            pinwheel(1.81f * sinf(f), 5.7f + .44f * sinf(f * 2), 6.5f + 1.81f * cosf(f),
                     .109f + .057f * sinf(t * 3 + k), 4, f, k % 3 ? PAPER : FILM);
        }
    } else if (a == HOURWELL) {
        skyDoor(NIGHT_SHUTTER, true);
        for (int i = -1; i <= 1; i++) {
            float y = 1.34f + (i ? 0 : .54f);
            V end = {-11.91f, y, -6 + i * .47f};
            limb((V){-12.24f, y, end.z}, end, .192f, .195f, 9, SUNLIT);
            limb(end, (V){-11.88f, y, end.z}, .113f, .115f, 9, DARK);
        }
    } else if (a >= TIDE_GLASS && a <= POST_LOFT && (g->p.printer & BORROWED_GLASS))
        tube(g, a - TIDE_GLASS, t);
}
