#include "desert.h"

// A long, vaulted cistern. The feet of the arches stand outside the
// walking floor. Small lights double in the glazed toe of the wall.
static V nave(int side, float x, float y, float z) {
    return side < 2 ? (V){x, y, (side ? 1 : -1) * (20 + z)}
                    : (V){(side == 2 ? 1 : -1) * (16 + z), y, x};
}
static void arcade(int side) {
    int count = side < 2 ? 8 : 10;
    float width = count * 2;
    for (int i = 0; i < count; i++) {
        float mid = 4 * i - width + 2;
        V a = nave(side, mid - 2, -.03f, .16f), b = nave(side, mid + 2, -.03f, .16f);
        quad3(a, b, nave(side, mid + 2, 10, .16f), nave(side, mid - 2, 10, .16f), 0x246577,
              0x246577, 0x101431, 0x101431);
        V column = nave(side, mid - 2, 0, .535f);
        taper(column.x, 0, column.z, .49f, .39f, 5.06f, 8, 0x316680);
        taper(column.x, 5, column.z, .414f, .597f, .48f, 8, GOLD_LEAF);
        taper(column.x, 5.418f, column.z, .512f, .328f, 4.9f, 8, TILE);
        for (int j = 0; j < 8; j++) {
            float t = PI * j / 8, u = PI * (j + 1) / 8;
            V p = nave(side, mid + 2 * cosf(t), 5.427f + 2.524f * sinf(t), .037f);
            V q = nave(side, mid + 2 * cosf(u), 5.427f + 2.524f * sinf(u), .037f);
            V r = nave(side, mid + 1.617f * cosf(t), 5.427f + 2.041f * sinf(t), .044f);
            V s = nave(side, mid + 1.617f * cosf(u), 5.427f + 2.041f * sinf(u), .044f);
            quad(p, q, s, r, j % 2 ? TILE : 0x65b3ae);
            tri(r, s, nave(side, mid, 5.427f, .05f), 0x132441);
        }
        quad(nave(side, mid - 1.617f, 5.427f, .044f), nave(side, mid + 1.617f, 5.427f, .044f),
             nave(side, mid + 1.617f, 2, .044f), nave(side, mid - 1.617f, 2, .044f), 0x132441);
        V light = nave(side, mid, 4.9f, .002f);
        limb(nave(side, mid, 7.59f, 0), light, .023f, .032f, 4, OLD_BRASS);
        taper(light.x, 4.43f, light.z, .211f, .314f, .644f, 6, i % 3 ? LAMP_WICK : MILK);
        taper(light.x, 5.032f, light.z, .375f, .081f, .252f, 6, OLD_BRASS);
        taper(light.x, 4.27f, light.z, .076f, .243f, .204f, 6, OLD_BRASS);
        quad3(nave(side, mid - .9f, 2.02f, .01f), nave(side, mid + .9f, 2.02f, .01f),
              nave(side, mid + .14f, 4.307f, .01f), nave(side, mid - .14f, 4.307f, .01f), 0x152345,
              0x152345, 0x9a4836, 0x9a4836);
    }
}
static V floorPoint(float x, float z) {
    return (V){x, surface(UNDERGLASS, x, z), z};
}
static Color tile(V p) {
    float light = .27f * (1 + sinf(p.x * 1.68f - p.z * 2.2f)) + .4f * clamp((p.z + 13) / 22, 0, 1);
    float amber = clamp(1 - dist(p.x, p.z - 15) * .19f, 0, 1);
    return mixed(mixed(0x1d3d61, 0x318e94, light), 0xb59069, amber);
}
static void pavement(void) {
    for (int z = -20; z < 20; z += 2) {
        for (int x = -16; x < 16; x += 2) {
            V a = floorPoint(x, z), b = floorPoint(x + 2, z), c = floorPoint(x + 2, z + 2),
              d = floorPoint(x, z + 2);
            quad3(a, b, c, d, tile(a), tile(b), tile(c), tile(d));
            if ((x / 2 + z / 2) % 3 == 0) {
                V p = floorPoint(x + 1, z + 1);
                p.y += .022f;
                float slope = z >= 4 && z < 10 ? .12f : 0;
                quad((V){p.x - .48f, p.y, p.z}, (V){p.x, p.y + slope, p.z + .48f},
                     (V){p.x + .48f, p.y, p.z}, (V){p.x, p.y - slope, p.z - .48f}, 0x26717b);
            }
        }
        for (int i = -1; i <= 1; i += 2) {
            for (int k = 0; k < 2; k++) {
                float x = i * (k ? 2.91f : 2.28f);
                V p = floorPoint(x, z), q = floorPoint(x, z + 2);
                p.y += .032f;
                q.y += .032f;
                float w = k ? .097f : .431f;
                quad(p, q, (V){q.x + w * i, q.y, q.z}, (V){p.x + w * i, p.y, p.z},
                     k ? GOLD_LEAF : 0x164468);
            }
        }
    }
    // Ribs run overhead and frame the large skylight at the entrance.
    for (int j = -2; j <= 2; j++) {
        float z = j * 7.88f;
        for (int i = 0; i < 12; i++) {
            float a = PI * i / 12, b = PI * (i + 1) / 12;
            V p = {16.01f * cosf(a), 7.95f + 5.21f * sinf(a), z};
            V q = {16.01f * cosf(b), 7.95f + 5.21f * sinf(b), z};
            limb(p, q, .214f, .232f, 5, i % 2 ? 0x387f8a : 0x284764);
            if (j < 2) {
                p.y += .21f;
                q.y += .21f;
                quad3(p, q, (V){q.x, q.y, z + 7.88f}, (V){p.x, p.y, z + 7.88f}, 0x102240, 0x16284e,
                      0x171c3a, 0x182341);
            }
        }
    }
    for (int i = -1; i <= 1; i += 2) {
        box3(0, 9, 18 * i, 16.25f, .28f, 2.25f, 0x10243d);
        taper(0, 8.88f, 18 * i, 3.385f, 3.399f, .206f, 18, MILK);
#if defined(__APPLE__)
        dfInteriorFixture(0,8.68f,18*i,15.4f,i<0 ? TOPAZ : 0xffaf5a,1.41f,0);
#endif
        taper(0, 8.833f, 18 * i, 3.069f, 3.067f, .103f, 18, i < 0 ? TOPAZ : 0xffaf5a);
    }
}
static void apparatus(void) {
    taper(0, -.147f, -5, 1.566f, 1.526f, .509f, 16, LAMP_SHADE);
    taper(0, .335f, -5, 1.53f, 1.422f, .161f, 16, OLD_BRASS);
    for (int i = -1; i <= 1; i += 2) {
        float x = i * .687f, h = (i < 0 ? 5 : 3) * .313f;
        taper(x, .461f, -5, .529f, .452f, .206f, 10, TILE);
        for (int j = 0; j < 4; j++)
            taper(x + (j & 1 ? .417f : -.417f), .564f, -5 + (j & 2 ? .297f : -.297f), .044f, .049f,
                  h + .21f, 6, GOLD_LEAF);
        for (int j = 0; j <= (i < 0 ? 5 : 3); j++)
            box3(x, .648f + j * .313f, -5.44f, .276f, .043f, .039f, MILK);
        taper(x, .636f + h, -5, .54f, .485f, .166f, 10, OLD_BRASS);
        taper(x, .795f + h, -5, .481f, .065f, .234f, 10, TILE);
        limb((V){x, .406f, -5.95f}, (V){x, .95f, -6.061f}, .047f, .047f, 6, OLD_BRASS);
        ball((V){x, .983f, -6.061f}, .148f, i < 0 ? LAMP_WICK : TOPAZ);
    }
    box3(11, -.062f, 3.24f, 1.088f, 1.074f, .837f, DATEWOOD);
    box3(11, .973f, 3.24f, 1.141f, .142f, .868f, GOLD_LEAF);
    for (int j = 0; j < 3; j++) {
        float x = 10.4f + j * .585f;
        taper(x, 1.099f, 3.24f, .206f, .151f, .289f + j * .231f, 9, TILE);
        taper(x, 1.373f + j * .231f, 3.24f, .163f, .024f, .107f, 9, TOPAZ);
    }
    for (int i = -1; i <= 1; i += 2) {
        float x = i * 1.222f;
        taper(x, 1.426f, 16.5f, .494f, .282f, 3.72f, 8, CLOCK_BLUE);
        taper(x, 5.103f, 16.5f, .384f, .163f, .448f, 8, GOLD_LEAF);
        // Stair and the ladder to the well lip.
        taper(i * .784f, -.06f, -19.341f, .131f, .139f, 9.11f, 7, TILE);
        taper(-11 + i * .931f, -.08f, 3.71f, .128f, .13f, 9.49f, 7, OLD_BRASS);
    }
    for (int i = 0; i < 19; i++)
        box3(0, i * .472f, -19.341f, .75f, .12f, .118f, MILK);
    taper(0, 1.426f, 16.4f, 1.985f, 1.882f, .461f, 18, CLOCK_BLUE);
    taper(0, 1.862f, 16.4f, 1.894f, 1.913f, .155f, 18, OLD_BRASS);
}
void cisternRoom(void) {
    pavement();
    for (int i = 0; i < 4; i++)
        arcade(i);
    apparatus();
}
void lampStair(bool down) {
    for (int j = 0; j < 9; j++) {
        float h = (down ? .081f : 3.555f) + j * .478f;
        box3(-11, h, 2.522f + j * .208f, .883f, .139f, .221f, j % 2 ? TILE : GOLD_LEAF);
    }
}
static void hollowTooth(unsigned k, float t) {
    bool turning = k & SPARE_TOOTH;
    float y = k & LATCH_FOUR ? 4.237f : 1.706f;
    // A hollow tooth pours from the rim once a turn. The wheel rests
    // low in its cradle until the four-cup catch has been opened.
    V center = {0, y, 15.774f};
    for (int i = 0; i < 16; i++) {
        float a = i * PI / 8 + (turning ? t * .252f : 0), b = a + PI / 8;
        V u = {1.711f * sinf(a), y + 1.711f * cosf(a), center.z};
        V v = {1.711f * sinf(b), y + 1.711f * cosf(b), center.z};
        if (u.y < 2 && v.y < 2)
            continue;
        limb(u, v, .177f, .177f, 6, i % 2 ? OLD_BRASS : OCHRE);
        if (i % 2 == 0 && center.y > 2)
            limb(center, u, .115f, .087f, 5, TILE);
        if (i == 0 && !turning)
            continue;
        V tooth = {2.11f * sinf(a), y + 2.11f * cosf(a), center.z};
        limb(u, tooth, .159f, .142f, 6, i ? GOLD_LEAF : TOPAZ);
        if (i == 0)
            limb(tooth, (V){tooth.x, tooth.y, tooth.z - .189f}, .096f, .074f, 6, CLOCK_BLUE);
    }
    if (y > 2) {
        limb(center, (V){0, y, 15.345f}, .646f, .52f, 12, TILE);
        petalRosette((V){0, y, 15.315f}, .453f, 7, GOLD_LEAF);
        ball((V){0, y, 15.28f}, .115f, TOPAZ);
    }
}
void cisternLife(const Game *g) {
    unsigned k = g->p.sundrift;
    float t = g->poseTime * DT;
    hollowTooth(k, t);
    lampStair(k & LATCH_ONE);
    float z = k & LATCH_TWO ? 1.874f : 2.459f;
    box3(11, .461f, z, 1.027f, .334f, .121f, TILE);
    for (int i = -1; i <= 1; i += 2)
        ball((V){11 + .311f * i, .652f, z - .154f}, .109f, MILK);
    if (k & LATCH_TWO) {
        box3(11, .412f, 2.153f, 1.013f, .07f, .355f, TILE);
        if (!(k & LENS_FOUND))
            taper(11, .487f, 2.211f, .251f, .164f, .071f, 9, TOPAZ);
    }
    for (int i = 0; i < 2; i++) {
        int n = (k & WATER_LINES) / CUP_LEVEL;
        float level = i ? n % 4 : n / 4;
        if (g->page == SAND_PAGE && g->sand.mode == SAND_POUR)
            level = g->sand.glass[i] + (g->sand.from[i] - g->sand.glass[i]) * g->sand.step / 20.f;
        if (level > .015f) {
            float x = i ? .687f : -.687f;
            taper(x, .665f, -5, .416f, .416f, .313f * level, 10, 0x27c6cf);
            taper(x, .647f + level * .313f, -5, .413f, .417f, .033f, 10, TOPAZ);
        }
    }
    for (int i = 0; i < 28; i++) {
        float v = fmodf(t * .714f + i * .23f, 1);
        float x = (i % 2 ? 1 : -1) * 2.492f, z = -16 + 32 * v;
        V u = floorPoint(x, z);
        u.y += .047f;
        limb(u, (V){x, u.y + .013f, z + .262f}, .052f, .022f, 4, TOPAZ);
    }
    flowerMinute(g, true);
}
