#include "desert.h"

// The gate from the sea is low and wide. The long perspective between
// the two clocks ends at the round mouth of the well.
static V dune(float x, float z) {
    return (V){x, duneHeight(x, z), z};
}
static Color sunlit(V p) {
    float drift =
        .52f + .27f * sinf(p.z * .43f + p.x * .24f) + .14f * sinf(p.x * .54f - p.z * .64f);
    float way = fabsf(p.x - 2.6f * sinf(.11f * p.z));
    return mixed(mixed(0xe49b51, 0xffda83, drift), 0xffe1a6, clamp((5 - way) * .21f, 0, 1));
}
static void sandSea(void) {
    for (int z = -DUNE_D; z < DUNE_D; z += 2)
        for (int x = -DUNE_W; x < DUNE_W; x += 2) {
            V a = dune(x, z), b = dune(x + 2, z), c = dune(x + 2, z + 2), d = dune(x, z + 2);
            quad3(a, b, c, d, sunlit(a), sunlit(b), sunlit(c), sunlit(d));
        }
    // Thin bands of fine red sand on the two flanks. Split on the same
    // seams as the floor to keep the paint out of the slopes.
    for (int side = -1; side <= 1; side += 2)
        for (int j = 0; j < 20; j++) {
            float z = -26 + 3 * j;
            for (int i = 0; i < 6; i++) {
                float x = (10 + i * 2) * side;
                float v = z + .86f * sinf(.74f * i + j), w = z + .86f * sinf(.74f * (i + 1) + j);
                if ((z < -18 || z > -6) && (z < 10 || z > 18) && (v + 1 < -18 || v - 1 > -6) &&
                    (v + 1 < 10 || v - 1 > 18)) {
                    V a = dune(x, v), b = dune(x + side * 2, w);
                    a.y += .037f;
                    b.y += .037f;
                    V c = b, d = a;
                    c.z += .14f * (6 - i);
                    d.z += .14f * (7 - i);
                    Color u = mixed(sunlit(a), OCHRE, .22f);
                    quad3(a, b, c, d, u, u, sunlit(b), sunlit(a));
                }
            }
        }
    quad3((V){-126, -1.2f, -126}, (V){126, -1.2f, -126}, (V){126, -1.2f, -36},
          (V){-126, -1.2f, -36}, 0x275677, 0x387d97, 0x37caaf, 0x42c0ba);
    for (int x = -DUNE_W; x < DUNE_W; x += 2) {
        V a = dune(x, -36), b = dune(x + 2, -36);
        quad(a, b, (V){b.x, -1.6f, -36}, (V){a.x, -1.6f, -36}, OCHRE);
    }
    // A range of dunes in three overlapping colours. Open to the sea.
    for (int j = 0; j < 3; j++) {
        V low = {0}, ridge = {0};
        for (int i = 0; i <= 42; i++) {
            float t = (i - 21) * .1122f, s = sinf(t), c = cosf(t);
            float d = (c > 0 ? 36 : 30) / fmaxf(fabsf(s), fabsf(c)) + 17 * j;
            float high = 9 + 5.6f * j + 3 * sinf(2.1f * i + j) + 3.4f * cosf(.58f * i - j);
            V base = {s * (d - 9), -3, c * (d - 9)}, top = {s * (d + 12), high, c * (d + 12)};
            Color k = mixed(0xd36436, 0xa67690, .34f * j);
            if (i) {
                V fold = between3(low, top, .59f);
                fold.y -= 2;
                tri(low, base, fold, k);
                tri(fold, base, top, mixed(k, SUN_PLASTER, .34f));
                tri(fold, top, ridge, mixed(k, 0xffecaa, .49f));
                tri(fold, ridge, low, mixed(k, 0xffdf8c, .23f));
            }
            ridge = top;
            low = base;
        }
    }
    for (int i = -6; i <= 6; i++) {
        float x = i * 8 + 4, h = 10 + 8 * cosf(i * 4.2f);
        taper(x, 2, 53, 6, 3.8f, h, 7, 0xb35b38);
        taper(x, h + 1.8f, 53, 4.4f, 4.5f, 1.7f, 7, 0xe48e49);
    }
}
static void datePalm(float x, float z, float h) {
    V root = dune(x, z);
    root.y -= .21f;
    V bend = {x + h * .081f, root.y + .6f * h, z + .25f},
      head = {x + .117f * h, root.y + h, z - .07f};
    limb(root, bend, .297f, .198f, 6, 0x985023);
    limb(bend, head, .199f, .166f, 6, 0xb05923);
    palmCrown(head, h * .396f, 9, 0xa2c94a);
    for (int i = 0; i < 3; i++) {
        float a = i * 2 * PI / 3;
        V p = {head.x + .317f * sinf(a), head.y - .13f, head.z + .317f * cosf(a)};
        limb(p, (V){p.x, p.y - .46f, p.z}, .172f, .061f, 5, 0xaf311f);
    }
}
static void plankEnd(void) {
    for (int j = 0; j < 14; j++)
        box3(0, -.021f, -36.47f + .478f * j, 2.35f, .047f, .232f, j % 2 ? 0xa9572c : 0x9d492b);
    for (int side = -1; side <= 1; side += 2) {
        for (int j = 0; j < 3; j++) {
            float x = side * 2.529f, z = -35.69f + 2.875f * j;
            taper(x, -.043f, z, .163f, .164f, 1.071f, 7, DATEWOOD);
            taper(x, .962f, z, .203f, .187f, .241f, 7, MILK);
            taper(x, .778f, z, .196f, .186f, .101f, 7, TILE);
        }
    }
    // The tender takes you back to the ship.
    for (int i = -1; i <= 1; i += 2) {
        float z = -38.56f + i * .99f;
        V a = {-3.81f, .29f, -38.56f}, b = {-2, .11f, z}, c = {2, .11f, z},
          d = {3.81f, .29f, -38.56f};
        for (int j = 0; j < 3; j++) {
            V u = j == 0 ? a : j == 1 ? b : c, v = j == 0 ? b : j == 1 ? c : d;
            quad(u, v, (V){v.x * .87f, -1.5f, v.z - i * .43f},
                 (V){u.x * .87f, -1.5f, u.z - i * .43f}, TILE);
            limb(u, v, .087f, .087f, 5, MILK);
        }
    }
    box3(0, -.47f, -38.56f, 2.053f, .38f, .927f, DATEWOOD);
    taper(.464f, -.26f, -38.56f, .098f, .064f, 5.4f, 7, DATEWOOD);
    tri((V){.622f, 4.96f, -38.56f}, (V){.622f, .61f, -38.56f}, (V){3.15f, .834f, -38.56f}, MILK);
    tri((V){.34f, 3.91f, -38.56f}, (V){.34f, .46f, -38.56f}, (V){-2.36f, .62f, -38.56f}, OLD_RED);
}
static void duneStalls(float x, float z, Color tint) {
    for (int i = -1; i <= 1; i += 2) {
        float u = x + 3.166f * i;
        taper(u, -.103f, z, .127f, .1f, 3.73f, 7, DATEWOOD);
        taper(u, 3.48f, z, .219f, .017f, .421f, 7, GOLD_LEAF);
        taper(u, -.094f, z - 2.24f, .114f, .086f, 3.12f, 7, DATEWOOD);
        taper(u, 2.91f, z - 2.24f, .188f, .066f, .348f, 7, GOLD_LEAF);
    }
    for (int j = 0; j < 11; j++) {
        float a = x + (j - 5.5f) * .62f, b = a + .62f;
        Color c = j % 2 ? MILK : tint;
        V left = {a, 3, z - 2.29f}, right = {b, 3, z - 2.29f}, mid = {a, 3.51f, z},
          m = {b, 3.51f, z};
        quad(left, right, m, mid, c);
        quad(mid, m, (V){b, 2.796f, z + 1.86f}, (V){a, 2.796f, z + 1.86f}, c);
        quad(left, right, (V){b, 2.747f, z - 2.29f}, (V){a, 2.747f, z - 2.29f}, c);
        tri((V){a, 2.747f, z - 2.29f}, (V){b, 2.747f, z - 2.29f}, (V){a + .31f, 2.532f, z - 2.29f},
            c);
    }
    box3(x, 0, z + 1.38f, 3.321f, 2.83f, .41f, OCHRE);
    box3(x, .114f, z + .891f, 3.154f, .4f, .11f, TILE);
    for (int j = -2; j <= 2; j++) {
        float xx = x + 1.174f * j;
        box3(xx, .932f, z + .956f, .445f, 1.315f, .041f, DATEWOOD);
        box3(xx, 1.183f, z + .893f, .429f, .076f, .132f, GOLD_LEAF);
        for (int i = -1; i < 2; i++) {
            float u = xx + .254f * i, d = .18f + .052f * ((i + j + 4) % 3);
            taper(u, 1.226f, z + .826f, .102f, .072f, d, 6, (j + i) % 2 ? TILE : SUN_PLASTER);
            taper(u, 1.212f + d, z + .826f, .086f, .081f, .06f, 6, MILK);
        }
    }
}
void desertRoom(int area) {
    if (area == UNDERGLASS) {
        cisternRoom();
        return;
    }
    sandSea();
    plankEnd();
    duneStalls(6.22f, -23.065f, OLD_RED);
    duneStalls(-9, -17.08f, TILE);
    for (int i = -1; i <= 1; i += 2) {
        datePalm(i * 14, -29.3f, 5.5f + i * .85f);
        datePalm(i * 25, -12.3f, 6.77f - i * .65f);
        datePalm(i * 9.6f, 27.68f, 6.86f);
        datePalm(i * 12.54f, 29.04f, 4.94f);
        for (int j = 0; j < 4; j++) {
            float x = i * (34.6f + 1.4f * cosf(j)), z = j * 7.6f - 23.91f,
                  h = 6.54f + 1.95f * sinf(j + i);
            box3(x, -1, z, 2.5f, h, 3.13f, 0xdd8142);
            box3(x, h - 1.325f, z, 2.632f, .283f, 3.32f, MILK);
            taper(x, h - 1.154f, z, 2.246f, 1.56f, 1.1f, 10, TILE);
            taper(x, h - .121f, z, 1.62f, .05f, 1.314f, 10, 0x328e99);
            for (int k = -1; k < 2; k++)
                box3(x - 2.49f * i, h - 3.54f, z + 1.53f * k, .043f, 1.486f, .44f, CLOCK_BLUE);
        }
    }
    // Thumbprints from the jam jar. Lead both ways from the low red
    // canopy, over the blank sand and up to the feet of the clocks.
    for (int side = 0; side < 2; ++side)
        for (int n = 0; n < 19; ++n) {
            float f = (n + .45f) / 19;
            float x = 4.37f + (side ? 14.63f : -24.37f) * f + .39f * sinf(n * 1.58f);
            float z = -24.84f + (side ? 30.49f : 24.67f) * f;
            float y = duneHeight(x, z);
            taper(x, y - .02f, z, .113f, .097f, .063f, 6, 0xda4c20);
            taper(x + .116f, y - .011f, z + .073f, .052f, .051f, .066f, 6, 0xee8037);
        }
    brassClock(-20, 2, false);
    brassClock(19, 8, true);
    // The stone cover and the ladder change when the two shadows meet.
    taper(0, 2.91f, 28, 2.55f, 2.385f, .252f, 20, OCHRE);
    taper(0, 3.114f, 28, 2.35f, 2.297f, .66f, 20, TILE);
    taper(0, 3.722f, 28, 2.48f, 2.503f, .185f, 20, MILK);
    taper(0, 3.877f, 28, 2.137f, 2.132f, .076f, 20, 0x192339);
    box3(13, -.08f, -22, .997f, .355f, .978f, DATEWOOD);
    box3(13, .258f, -22, .94f, .069f, .911f, TILE);
}
