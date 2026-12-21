#include "dungeon.h"

// All of this belongs to the cached rooms. Keep the traveler's line on
// the tiled floor clear. Nothing projects into an old standing position.
enum {
    MAHOGANY = 0x5f3843,
    VERDIGRIS = 0x318487,
    LACQUER = 0xa43939,
    TWINE = 0xe4ac63,
    FLAX = 0xeed695,
    BLUE_IRON = 0x445178,
    CHAR = 0x29233b,
    LATERITE = 0xae5940,
    HOT = 0xff9d30
};
static void hotBars(float x, float y, float z, int n) {
    for (int i = 0; i < n; i++) {
        float u = x + .214f * (i - (n - 1) * .5f),
              h = .49f + .41f * cosf(i * 1.17f) * cosf(i * .24f);
        limb((V){u, y, z}, (V){u + .09f, y + .19f + h, z + .04f}, .18f, .019f, 4,
             i % 2 ? 0xff6c27 : 0xffaf26);
        taper(u, y, z + .09f, .133f, .006f, h * .69f, 4, 0xffe98e);
    }
}
static void paperSlip(float x, float y, float z, float s, float r, bool sealed) {
    float h = sinf(r) * s, k = cosf(r) * s;
    quad((V){x - k + h * 1.31f, y, z - h - k * 1.31f}, (V){x + k + h * 1.31f, y, z + h - k * 1.31f},
         (V){x + k - h * 1.31f, y, z + h + k * 1.31f}, (V){x - k - h * 1.31f, y, z - h + k * 1.31f},
         sealed ? FLAX : 0xc5a976);
    for (int i = 0; i < 4; i++) {
        float w = i == 3 ? .215f : .655f, v = .81f - .32f * i;
        float u = x - h * v, t = z + k * v;
        quad((V){u - k * .715f, y + .012f, t - h * .715f}, (V){u + k * w, y + .012f, t + h * w},
             (V){u + k * w + h * .09f, y + .012f, t + h * w - k * .09f},
             (V){u - k * .715f + h * .09f, y + .012f, t - h * .715f - k * .09f}, MAHOGANY);
    }
    if (sealed)
        dais(x + .41f * k + .71f * h, y + .014f, z + .41f * h - .71f * k, s * .28f, s * .28f, 8,
             LACQUER);
}
static void tallow(float x, float y, float z, float size) {
    taper(x, y, z, .164f, .132f, .066f, 6, BRONZE);
    taper(x, y + .055f, z, .069f, .066f, size, 6, FLAX);
    for (int k = 0; k < 3; k++) {
        float w = size * (k == 1 ? .5f : .22f), u = x + .066f * sinf(k * 3.7f),
              v = z + .066f * cosf(k * 3.7f);
        taper(u, y + size - w + .037f, v, .01f, .018f, w, 4, PEARL);
    }
    taper(x, y + size + .055f, z, .051f, .001f, .146f, 5, SUNLIT);
}
// Five places for the officers. Keep the child's stool by the mat plain.
static void longTables(void) {
    for (int s = -1; s <= 1; s += 2) {
        float z = s * 5.91f;
        for (int i = -1; i <= 1; i++) {
            float at = z + i * 1.68f;
            if (s < 0 && i == 0)
                continue;
            if (s < 0)
                at = z + i * .84f;
            paperSlip(.731f, 1.14f, at - .274f, .175f, .42f * i, i != 1);
            if (i == 1 && s == 1)
                tallow(.91f, 1.15f, at + .619f, .176f);
            else
                tallow(.948f, 1.15f, at + .59f, .27f);
        }
        // Two torn crimson standards. Bands of three brass feathers point
        // toward the court. A gap down the spine breaks the royal device.
        for (int j = -1; j <= 1; j += 2) {
            float t = j * 5.48f;
            float x = s > 0 ? 7.93f : -8.05f;
            float base = s > 0 ? 4.6f : 3.74f;
            V top = {x, 11.62f, t};
            limb((V){x, top.y, t - 1.22f}, (V){x, top.y, t + 1.22f}, .065f, .069f, 6, SUNLIT);
            for (int k = -3; k < 3; k++) {
                float u = t + k * .337f, xx = x - .117f * s * sinf(k * 1.84f);
                float end = base + fabsf((float)k) * .392f + (k == 1 && j == -1 ? 1 : 0);
                Color red = k % 2 ? 0xb03443 : 0x872641;
                quad((V){x, top.y, u}, (V){x, top.y, u + .337f}, (V){x - .084f * s, end, u + .337f},
                     (V){xx, end, u}, red);
                tri((V){xx, end + .04f, u}, (V){x - .084f * s, end + .04f, u + .337f},
                    (V){xx, end - .51f, u + .09f}, shade(red, .79f));
                if (k == -3 || k == 2) {
                    float zz = u + (k < 0 ? .119f : .194f);
                    limb((V){x - s * .149f, top.y, zz}, (V){x - s * .207f, end, zz}, .023f, .037f,
                         4, TWINE);
                }
            }
            float xx = x - s * .248f;
            for (int i = -1; i <= 1; i++) {
                float h = 8.91f + i * .598f;
                tri((V){xx, h, t - .72f}, (V){xx, h - .96f, t}, (V){xx, h - .34f, t + .07f},
                    i ? TWINE : PEARL);
                tri((V){xx, h, t + .72f}, (V){xx, h - .96f, t}, (V){xx, h - .34f, t - .07f},
                    i ? TWINE : PEARL);
            }
        }
    }
}
// Wax caught on a half-peeled sheet, rolls awaiting collection and
// bands of paper which still mark the scribes' last page.
static void inkHouse(void) {
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            for (int i = 0; i < 6; i++) {
                float x = j * 4.54f + (i - 2.5f) * .558f, z = k * 4.093f;
                float y = .23f + .754f * ((i * 3 + (j * k + 1) / 2) % 6);
                box3(x, y - .223f, z, .211f, .272f, .063f, i == 2 ? VERDIGRIS : 0xc59759);
                box3(x, y - .141f, z - .022f * k, .104f, .055f, .012f, MAHOGANY);
            }
            for (int i = 0; i < 7; i++) {
                float x = j * 4.54f + (i - 3) * .499f, z = 4.204f * k;
                float y = 4.984f;
                limb((V){x, y, z - .247f * k}, (V){x, y, z + .536f * k}, .143f, .163f, 6,
                     i % 2 ? FLAX : TWINE);
                limb((V){x, y, z - .284f * k}, (V){x, y, z - .242f * k}, .091f, .091f, 6, BRONZE);
            }
            box3(j * 4.54f, 4.746f, k * 4.5f, 2.12f, .092f, .54f, MAHOGANY);
        }
        for (int k = 0; k < 4; k++)
            paperSlip(j * (2.16f + k * .585f), .041f + .003f * k, 2.6f + .34f * sinf(k * 7 + j),
                      .276f, k * 2.71f, k % 2);
        tallow(j * 1.692f, 1.264f, 3.11f, .43f);
    }
}
static void bellowsWall(void) {
    // A corbelled furnace surround. A double feed of ember and salt
    // runs to the die but never obscures any of the three ground seals.
    for (int j = -1; j <= 1; j += 2) {
        for (int i = 0; i < 6; i++) {
            box3(j * (1.73f + .036f * (i % 3)), i * .53f, -4.284f, .276f, .501f, .29f,
                 i % 2 ? 0x744251 : 0x955652);
            box3(j * 1.74f, .1f + i * .53f, -3.982f, .185f, .269f, .023f, 0x673846);
        }
        for (int k = 0; k < 4; k++) {
            float x = j * (2.29f + .92f * k);
            box3(x, .17f, -4.912f, .476f, .089f, .114f, BRONZE);
            box3(x, .311f, -4.914f, .42f, .53f, .083f, MAHOGANY);
            // Tongs, wedges, mallets. Almost flat against the lower wall.
            for (int m = -1; m <= 1; m += 2) {
                float cx = x + .108f * m;
                limb((V){cx, .32f, -4.81f}, (V){cx - .028f * m, 1.17f, -4.785f}, .037f, .031f, 4,
                     TWINE);
                if (k % 2)
                    box3(cx, .978f, -4.756f, .104f, .166f, .065f, BLUE_IRON);
                else
                    limb((V){cx, 1.05f, -4.79f}, (V){x + .163f * m, 1.246f, -4.78f}, .044f, .013f,
                         5, 0xa3a1bb);
            }
        }
        limb((V){j * 1.96f, 5.04f, -4.76f}, (V){j * 2.47f, 4.82f, -2.51f}, .16f, .152f, 6, COPPER);
        limb((V){j * 2.47f, 4.82f, -2.51f}, (V){j * 5.9f, 5.47f, -2.51f}, .16f, .152f, 6, BRONZE);
        for (int k = 0; k < 4; k++) {
            float x = j * (2.91f + .72f * k), h = 4.9f + .14f * k;
            wheel((V){x, h - .34f, -2.51f}, .37f, .089f, 10, SUNLIT);
        }
        for (int k = 0; k < 12; k++) {
            float x = j * (1.78f + .285f * k), z = -3.45f + .279f * sinf(k * 2.9f);
            dais(x, .028f, z, .109f, .109f, 6, k % 4 ? 0x4d3644 : 0xce6742);
        }
    }
    box3(0, 3.08f, -4.253f, 2.17f, .281f, .418f, 0xac5958);
    box3(0, 3.34f, -4.236f, 2.25f, .117f, .458f, SUNLIT);
    hotBars(0, .77f, -4.024f, 10);
}

// Each berth has a different hem. Whoever got up in the night left
// two counterpanes on their pegs. The odd boots remain in full view.
static void bedtime(void) {
    for (int i = 0; i < 6; i++) {
        float x = (i - 2.5f) * 1.97f;
        for (int v = 0; v < 2; v++) {
            float y = .73f + v * 1.21f;
            Color cloth = (v + i) % 3 == 0 ? 0x327176 : i % 2 ? 0x9c332f : 0x454669;
            float end = y - .17f - ((2 * i + v) % 5) * .082f;
            if (i == 4 && !v)
                end = .492f; // Both boots show below the tucked hem.
            for (int k = -2; k <= 2; k++) {
                float u = x + .08f + .268f * k, z = 2.414f + .029f * cosf(i + k * 3.1f);
                float bottom = end + .041f * sinf(k * 1.91f + i);
                box3(u, bottom, z, .135f, y - bottom, .066f, shade(cloth, 1 - .05f * (k % 3)));
                box3(u, bottom + .025f, z - .072f, .134f, .048f, .01f, i % 3 ? TWINE : PEARL);
                box3(u, y - .067f, 2.524f, .135f, .066f, .124f, cloth);
            }
            if ((i + v) % 2 == 0)
                box3(x + .369f, y - .144f, 2.306f, .128f, .102f, .02f, LATERITE);
        }
        if (i == 1 || i == 4) {
            limb((V){x - .82f, 2.276f, 2.435f}, (V){x + .82f, 2.276f, 2.435f}, .054f, .054f, 5,
                 TWINE);
            for (int j = -3; j < 3; j++) {
                float u = x + j * .208f, z = 2.31f + .07f * (j % 2),
                      bottom = .92f + .085f * cosf(i + j * 1.22f);
                Color c = i == 4 ? VERDIGRIS : LACQUER;
                box3(u, bottom, z, .107f, 2.31f - bottom, .057f, j % 2 ? c : shade(c, .75f));
                box3(u, bottom + .099f, z - .062f, .107f, .061f, .012f, FLAX);
            }
        }
    }
    // A cook's rail beside the chimney. Tilt the spoons out over the coals.
    limb((V){-5.91f, 3.29f, -1.91f}, (V){-5.91f, 3.29f, 1.51f}, .074f, .074f, 6, BLUE_IRON);
    for (int j = -2; j <= 2; j++) {
        float z = -.18f + .656f * j, y = 2.24f + .3f * sinf(j * 3.83f);
        limb((V){-5.91f, 3.31f, z}, (V){-5.789f, y, z}, .042f, .05f, 5, TWINE);
        float r = j % 2 ? .156f : .274f;
        limb((V){-5.79f, y, z}, (V){-5.652f, y, z}, r * .674f, r, 9, j % 2 ? SLAB : COPPER);
        limb((V){-5.652f, y, z}, (V){-5.625f, y, z}, r * .838f, r * .838f, 9, CHAR);
    }
    taper(-5.92f, 1.048f, -.18f, .472f, .472f, .004f, 12, 0xa14a32);
    for (int j = -1; j <= 1; j += 2) {
        limb((V){-5.89f, .89f, -.18f + j * .44f}, (V){-5.89f, 1.043f, -.18f + j * .673f}, .074f,
             .084f, 6, BLUE_IRON);
        box3(-4.18f, .016f, -1.22f + .147f * j, .316f, .416f, .037f, MAHOGANY);
        taper(-5.91f + j * .213f, 1.049f, -.31f, .081f, .082f, .024f, 6, TWINE);
    }
    limb((V){-5.73f, 1.053f, -.066f}, (V){-5.48f, 1.69f, .21f}, .082f, .041f, 6, TWINE);
    box3(-4.18f, .433f, -1.22f, .36f, .094f, .251f, LATERITE);
    // The watch divided one round loaf six ways.
    for (int j = 0; j < 6; j++) {
        float x = -4.7f + j * .17f;
        taper(x, .959f, -1.751f, .113f, .077f, .123f, 6, j % 2 ? 0xb86437 : TWINE);
    }
    tallow(-2.65f, .953f, -1.72f, .326f);
}

static float pool(float x, float y, float z, float size) {
    float q = fmaxf(0, 1 - (x * x + y * y + z * z) / (size * size));
    return q * q;
}
// Bake the open hearth, filtered light from the water, and the lamp shafts
// into the room before packing. Keep saturated glass and brass cues luminous.
static void borrowedLight(int a, int start) {
    float w = places[a].width, d = places[a].depth;
    for (int i = start; i < nv; i++) {
        Vertex *v = verts + i;
        float x = v->x, y = v->y, z = v->z, u = fabsf(x), t = fabsf(z);
        if (v->r >= 236 || v->g >= 235 || v->b >= 237)
            continue;
        float wall = clamp(1 - fminf(w - u, d - t) * .303f, 0, 1);
        float warm = 0, cold = 0;
        switch (a) {
        case GREAT_HALL:
            warm = pool(x - 6, y - 4, z, 6) + pool(x - .9f, y - 1, t - 5.91f, 4);
            cold = pool(u - 3.25f, y - 3, t - 5.87f, 6);
            break;
        case SCRIPTORIUM:
            warm = pool(u - 1.68f, y - 1, z - 3.42f, 3);
            cold = pool(u - 4.79f, y - 2, t - 4.4f, 3.8f);
            break;
        case SHIELD_FORGE:
            warm = 1.56f * pool(x, y - 1, z + 3.7f, 6.1f);
            cold = pool(u - 3.96f, y - 2, z - 4.9f, 3.6f);
            break;
        case WATCH_MESS:
            warm = pool(x + 5.57f, y - 1, z + .18f, 5) + .47f * pool(x, y - 3, z - .6f, 4);
            cold = pool(u - 4.4f, y - 2, t - 4, 3);
            break;
        case TIDE_GLASS:
            cold = pool(u - 9, y - 3, z - 2, 9) + pool(x, y, z, 6);
            break;
        case EMBER_RISE:
            warm = pool(u - 9, y - 1, z + 1, 6) + pool(u - 9, y - 4, z - 5.5f, 7);
            break;
        case HOURWELL:
            warm = pool(u - 6, y - 2, z - .5f, 5);
            cold = pool(x, y, z - .5f, 8);
            break;
        default:
            cold = pool(u - w + .5f, y - 4, t - d * .452f, 8);
            warm = pool(x, y - 1, z - 1, 6) * .42f;
            break;
        }
        float f = 1.002f - .119f * wall - .17f * clamp((y - 5) * .098f, 0, 1);
        v->r = (unsigned char)clamp(v->r * (f + warm * .352f) + warm * 22, 0, 255);
        v->g = (unsigned char)clamp(v->g * (f + warm * .101f + cold * .226f) + 9 * cold + 6 * warm,
                                    0, 255);
        v->b = (unsigned char)clamp(v->b * (f + wall * .056f + cold * .263f) + cold * 17 + 4 * wall,
                                    0, 255);
    }
}
void lastShift(int area, int start) {
    switch (area) {
    case GREAT_HALL:
        longTables();
        break;
    case SCRIPTORIUM:
        inkHouse();
        break;
    case SHIELD_FORGE:
        bellowsWall();
        break;
    case WATCH_MESS:
        bedtime();
        break;
    default:
        vaultWorks(area);
        break;
    }
    borrowedLight(area, start);
}
