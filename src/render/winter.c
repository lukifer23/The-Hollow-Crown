#include "wall.h"
#include "dungeon.h"

enum {
    POWDER = 0xe7f9ff,
    SKY_ICE = 0x95ddfa,
    ROCK = 0x52648c,
    ROPE = 0x7c4343,
    ROSE = 0xe4513f,
    WALL = 0x424f71,
    FROST = 0xbdd6fb
};
void frostPine(Tree b, float y) {
    float x = b.x, z = b.z, h = b.size;
    if (b.kind == TREE_CRYSTAL) {
        // Large prisms catch the blue evening light at their tips.
        for (int i = -1; i <= 1; i++) {
            float height = h * (i == 0 ? 2.07f : i < 0 ? 1.15f : .881f);
            V root = {x, y - .24f, z}, point = {x + i * h * .56f, y + height, z + .19f * i};
            limb(root, point, .32f * h, .21f * h, 5, i ? 0x449ec7 : 0x699bda);
            limb(point, (V){point.x + i * .13f, point.y + .51f * h, point.z + .08f}, .224f * h, 0,
                 5, SKY_ICE);
        }
        return;
    }
    taper(x, y - 1, z, .311f * h, .127f * h, h * 5.56f, 5, 0x563942);
    for (int i = 0; i < 4; i++) {
        float w = (1.962f - i * .326f) * h, u = x + .042f * i * h * sinf(z),
              k = y + h * (1.126f + 1.2f * i);
        taper(u, k, z, w, 0, 2.68f * h, 7, shade(0x1b4b64, 1 + .116f * i));
        taper(u, k + .31f * h, z, w * .916f, 0, 2.712f * h, 7, i > 1 ? POWDER : FROST);
    }
}

static void peaks(void) {
    for (int k = 0; k < 46; k++) {
        float a = (2 * PI * k) / 46, s = sinf(a), c = cosf(a);
        float r = 68 + 3.18f * sinf(k * 4.81f), x = s * r, z = 25 + c * r;
        float h = 25 + 12.41f * sinf(k * 2.416f) + fmaxf(0, 18 * c);
        float w = 10.18f + 3.68f * sinf(k * 1.619f);
        V apex = {x + c * 4.223f, h, z - s * 4.223f};
        V base[9], cap[9];
        for (int j = 0; j < 9; j++) {
            float u = a + j * PI / 4;
            V b = {x + w * sinf(u), -3, z + w * cosf(u)};
            float t = .63f + .062f * cosf(k + j * 5.66f);
            base[j] = b;
            cap[j] =
                (V){b.x + (apex.x - b.x) * t, b.y + (apex.y - b.y) * t, b.z + (apex.z - b.z) * t};
        }
        for (int j = 0; j < 8; j++) {
            float v = .94f + .16f * cosf(j * 2.41f + k);
            tri(apex, cap[j], cap[j + 1], shade(POWDER, v));
            quad(base[j], base[j + 1], cap[j + 1], cap[j], shade(k % 2 ? ROCK : 0x7389ba, v));
        }
    }
}

static void lodge(float x, float z, bool crimson) {
    float y = countryGround(SPINE, x, z);
    Color timber = crimson ? 0x842d36 : 0x1d526a;
    box3(x, y - .23f, z, 3.5f, 3.22f, 3.417f, timber);
    for (int k = 0; k < 6; k++) {
        box3(x, y + .51f * k, z, 3.574f, .059f, 3.448f, shade(timber, .807));
    }
    box3(x, y - .722f, z, 3.691f, 1.04f, 3.59f, ROCK);
    box3(x, y + 2.73f, z, 3.839f, .284f, 3.791f, ROPE);
    // Steep snow roof, visible ridge poles and a carved lit gable.
    for (int d = -1; d <= 1; d += 2) {
        float tip = z + 3.51f * d;
        tri((V){x - 3.5f, y + 2.816f, tip}, (V){x + 3.5f, y + 2.816f, tip}, (V){x, y + 6.424f, tip},
            timber);
        wheel((V){x, y + 4.12f, tip + .03f * d}, .567f, .136f, 8, 0xffcb6c);
        for (int i = -1; i <= 1; i += 2) {
            float u = x + 3.34f * i;
            box3(u, y + 1.243f, z + 3.3f * d, .217f, 1.794f, .263f, ROPE);
            u = x + 2 * i;
            box3(u, y + 1.62f, z + d * 3.471f, .818f, .897f, .088f, 0x4f3033);
            for (int j = -1; j <= 1; j += 2)
                for (int k = -1; k <= 1; k += 2)
                    box3(u + j * .331f, y + 1.62f + k * .339f, z + d * 3.594f, .283f, .278f, .052f,
                         k > 0 ? 0xffca61 : 0xff963e);
            box3(u, y + .774f, z + d * 3.663f, .89f, .126f, .188f, POWDER);
        }
        float u = x + 4.43f * d;
        for (int k = 0; k < 2; k++) {
            float v = y + 2.52f + k * .38f;
            quad((V){u, v, z - 4.15f}, (V){u, v, z + 4.15f}, (V){x, v + 4.13f, z + 4.15f},
                 (V){x, v + 4.13f, z - 4.15f}, k ? d < 0 ? POWDER : FROST : timber);
        }
        box3(u, y + 2.67f, z, .216f, .207f, 4.17f, POWDER);
        for (int i = 0; i < 2; i++) {
            float v = z + (i ? 4.16f : -4.16f);
            limb((V){u, y + 2.68f, v}, (V){x, y + 6.94f, v}, .285f, .211f, 5, 0xb14a37);
        }
        for (int i = 0; i < 11; i++) {
            float v = z - 3.77f + i * .73f, h = .35f + .421f * fabsf(cosf(i * .46f));
            taper(u, y + 2.56f - h, v, .021f, .14f, h, 4, SKY_ICE);
        }
        box3(x, y + .81f, tip, .703f, 1.473f, .132f, 0x472d39);
        box3(x, y + 1.826f, tip + .16f * d, .322f, .307f, .047f, SUNLIT);
    }
    // Snowflakes somebody painted, a warm window at each side, and lamps under the eaves
    static const Color lamps[] = {0xff9d5c, 0xffe08a, 0x8fe0d0, 0xf59ac0};
    for (int d = -1; d <= 1; d += 2) {
        Wall side = {x + 3.574f * d, y, z, d, 0, 3.4f};
        farPane(side, 0, 1.1f, .5f, crimson ? 0x2f6f7f : 0xb14a37, true);
        panelAt(side, 0, .93f, .72f, .1f, .2f, POWDER);
        for (int j = -1; j <= 1; j += 2)
            for (int i = 0; i < 6; i++) {
                float a = i * PI / 3, u = 2.05f * j, c = cosf(a), q = sinf(a);
                quad(pt(side, u - .035f * q, 1.6f + .035f * c, .064f), pt(side, u + .4f * c, 1.6f + .4f * q, .064f), pt(side, u + .035f * q, 1.6f - .035f * c, .064f),
                     pt(side, u, 1.6f, .064f), POWDER);
                quad(pt(side, u + .24f * c, 1.6f + .24f * q, .066f), pt(side, u + .33f * cosf(a + .4f), 1.6f + .33f * sinf(a + .4f), .066f), pt(side, u + .3f * c, 1.6f + .3f * q, .066f),
                     pt(side, u + .33f * cosf(a - .4f), 1.6f + .33f * sinf(a - .4f), .066f), 0xffe0b0);
            }
        for (int i = 0; i < 7; i++) {
            V p = {x + 3.75f * d, y + 2.44f, z - 3 + i};
            int first = nv;
            linkBeam(p, (V){p.x, p.y - .2f, p.z}, .1f, 0, 4, lamps[(i + (d > 0)) & 3]);
            linkBeam(p, (V){p.x, p.y + .08f, p.z}, .1f, 0, 4, lamps[(i + (d > 0)) & 3]);
            for (int k = first; k < nv; k++)
                verts[k].a = 0;
        }
    }
    box3(x, y + 6.88f, z, .223f, .206f, 4.113f, POWDER);
    taper(x + 2.09f, y + 4.1f, z + 1.36f, .56f, .43f, 2.71f, 7, ROCK);
    taper(x + 2.09f, y + 6.81f, z + 1.36f, .67f, .67f, .31f, 7, POWDER);
}

static void sanctuary(void) {
    float y = countryGround(SPINE, 0, 63);
    for (int i = 0; i < 3; i++) {
        float v = y + i * 4.25f;
        taper(0, v - 1, 67, 5.22f - i * .61f, 4.806f - i * .57f, 4.89f, 8, i % 2 ? 0x7b3542 : WALL);
        taper(0, v + 1.234f, 67, 5.266f - i * .58f, 5.06f - i * .58f, 1.334f, 8, 0xffa249);
        taper(0, v + 2.651f, 67, 5.67f - i * .63f, 5.67f - i * .63f, .42f, 8, ROPE);
        taper(0, v + 2.997f, 67, 6.28f - i * .63f, 4.476f - i * .63f, 1.294f, 8, 0x216087);
        taper(0, v + 3.283f, 67, 6.18f - i * .63f, 4.503f - i * .63f, 1.33f, 8, POWDER);
        for (int j = 0; j < 16; j++) {
            float a = 2 * PI * j / 16, w = (j % 2 ? 4.87f : 5.26f) - i * .58f;
            taper(w * sinf(a), v, 67 + w * cosf(a), .208f, .185f, 2.827f, 5, j % 2 ? ROPE : ROSE);
        }
    }
    taper(0, y + 12.87f, 67, 3.153f, .075f, 5.32f, 8, 0x34699c);
    taper(0, y + 17.07f, 67, .619f, .103f, 2.983f, 7, SUNLIT);
    box3(0, y + 1.09f, 61.97f, 1.83f, 2.323f, .318f, 0x302e48);
    box3(0, y + .162f, 61.69f, 2.272f, .242f, .36f, ROCK);
    wheel((V){0, y + 1.75f, 61.591f}, 1.305f, .082f, 18, SUNLIT);
    rune(RUNE_SUN, (V){0, y + 1.75f, 61.50f}, .869f, true, PEARL);
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 4.8f;
        taper(x, y - 1, 58, .852f, .342f, 9.14f, 8, ROSE);
        for (int i = 0; i < 5; i++)
            taper(x, y + i * 1.963f, 58, .896f - i * .11f, .881f - i * .11f, .277f, 8, SUNLIT);
        V b = {x, y + 7.74f, 58};
        for (int i = 1; i <= 5; i++) {
            float a = .46f * i;
            V c = {b.x - j * cosf(a) * .81f, b.y + .941f, b.z + sinf(a) * .477f};
            limb(b, c, .64f - .11f * i, .573f - .11f * i, 6, PEARL);
            b = c;
        }
    }
    // A line of votive cloth over the last stretch of the ascent.
    V last = {-4.8f, y + 6.31f, 58};
    for (int i = 1; i <= 15; i++) {
        float t = i / 15.f;
        V b = {9.6f * t - 4.8f, y + 6.31f - 4.76f * t * (1 - t), 58};
        limb(last, b, .053f, .053f, 4, ROPE);
        tri(last, b, (V){b.x - .247f, b.y - .973f, 57.67f},
            i % 3 == 0 ? SUNLIT
            : i % 2    ? ROSE
                       : 0x49c5de);
        last = b;
    }
}

static void stormGong(void) {
    float x = -33, z = 30, y = countryGround(SPINE, x, z);
    for (int j = -1; j <= 1; j += 2) {
        box3(x + j * 1.291f, y + .94f, z, .182f, 1.933f, .216f, ROPE);
        box3(x + j * 1.291f, y + 2.984f, z, .231f, .083f, .252f, SUNLIT);
        limb((V){x + j * .292f, y + 2.31f, z}, (V){x + j * .688f, y + 3.12f, z}, .055, .051, 4,
             ROPE);
    }
    box3(x, y + 3.124f, z, 1.75f, .11f, .274f, ROSE);
    box3(x, y + 3.312f, z, 1.817f, .12f, .311f, POWDER);
    limb((V){x, y + 1.53f, z - .101f}, (V){x, y + 1.53f, z + .13f}, 1.03f, 1.032f, 14, COPPER);
    wheel((V){x, y + 1.53f, z - .153f}, .941f, .126f, 14, SUNLIT);
    rune(RUNE_STAR, (V){x, y + 1.53f, z - .208f}, .467f, true, PEARL);
}
static void fieldStove(void) {
    float y = countryGround(SPINE, 25, 1);
    taper(25, y - .18, 1, .661f, .424f, .676f, 7, ROCK);
    taper(25, y + .43f, 1, .52f, .441f, .687f, 7, 0xfb7323);
    for (int i = 0; i < 7; i++) {
        float x = 25 + .487f * sinf(i * PI * 2 / 7), z = 1 + .487f * cosf(i * PI * 2 / 7);
        taper(x, y + .442f, z, .081f, .071f, .611f, 4, WALL);
    }
    taper(25, y + 1.06f, 1, .614f, .394f, .3f, 7, WALL);
    taper(25, y + 1.36f, 1, .352f, .163f, .27f, 7, COPPER);
}
static void lake(void) {
    for (int j = -1; j <= 1; j += 2)
        for (int i = 0; i < 25; i++) {
            float u = (i - 12) * 1.213f;
            float r = .724f + .32f * sinf(i * 7.11f);
            float h = .31f + .31f * cosf(i * 2.817f);
            V rock = {j * (14.41f + .27f * cosf(i)), 4.47f, 26 + u};
            for (int k = 0; k < 2; k++) {
                if (!k || j > 0 || fabsf(u) > 2.32f) {
                    taper(rock.x, rock.y, rock.z, r + .41f, r, .54f + h, 6, 0x6d99be);
                    taper(rock.x, rock.y + .51f + h, rock.z, r + .074f, r * .67f, .303f, 6, POWDER);
                }
                rock = (V){u, 4.47f, 26 + 14.41f * j};
            }
        }
    for (int i = 0; i <= 6; i++) {
        float z = 9.48f + .49f * i;
        box3(0, 4.88f, z, 1.84f, .14f, .242f, i % 2 ? 0x85514a : 0xb67053);
        if (!(i % 3))
            for (int sign = -1; sign <= 1; sign += 2) {
                taper(sign * 1.73f, 4.54f, z, .177f, .152f, 1.12f, 5, ROPE);
                taper(sign * 1.73f, 5.64f, z, .246f, .178f, .327f, 6, PEARL);
            }
    }
}
void snowLandmarks(void) {
    peaks();
    lodge(-8, -4, true);
    lodge(25, 6, false);
    sanctuary();
    lake();
    iceSheet();
    emberGate();
    // Mail blankets and a ring of blue nesting stones.
    taper(26.32f, 5.111f, 42.7f, 3.496f, 3.572f, .083f, 18, 0x365181);
    dais(26.32f, 5.201f, 42.7f, 3.501f, .117f, 18, 0xe49049);
    dais(26.32f, 5.202f, 42.7f, 3.248f, .052f, 18, 0x77cadd);
    for (int i = 0; i < 15; i++) {
        float a = 2.575f + 2 * PI * i / 20;
        float x = 26.32f + 3.366f * sinf(a), z = 42.7f - 3.301f * cosf(a);
        float h = .357f + .214f * cosf(i * 2.671f);
        taper(x, 4.897f, z, .661f, .46f, h + .241f, 6, 0x426796);
        taper(x, 5.127f + h, z, .46f, .307f, .174f, 6, FROST);
    }
    stormGong();
    fieldStove();
}
static float wrap(float x, float w) {
    return x - w * floorf(x / w);
}
void winterScene(Game *g) {
    iceMotion(g);
    if (g->page == SKATING)
        return;
    courierDragon(g);
    float t = g->poseTime * DT;
    for (int b = 0; b < 2; b++) {
        float x = b ? -8 : 25, z = b ? -4 : 6;
        float y = countryGround(SPINE, x, z);
        for (int j = 0; j < 6; j++) {
            float v = wrap(t * 1.221f + j, 6);
            taper(x + 2.06f + v * .56f, y + 7.13f + v * .744f, z + 1.36f - .177f * v,
                  .216f + .088f * v, .331f + .091f * v, .537f, 6, FROST);
        }
    }
    for (int i = 0; i < 162; i++) {
        float y = wrap(17.33f * i - t * (1.67f + .137f * (i % 5)) - eye.y, 17) - 6.74f;
        float x = wrap(i * 7.6425f + t * .916f - eye.x, 27) - 13.5f;
        float z = wrap(18.311f * i + t * .193f - eye.z, 29) - 14.5f;
        if (x * x + z * z < 1.87f || !inView(eye.x + x, eye.z + z, .54f))
            continue;
        float w = .016f + (i % 3) * .013f;
        V v = {eye.x + x, eye.y + y, eye.z + z};
        tri((V){v.x - w, v.y, v.z + w}, (V){v.x + w, v.y - w, v.z - w},
            (V){v.x, v.y + 1.61f * w, v.z}, POWDER);
        tri((V){v.x - w, v.y, v.z - w}, (V){v.x + w, v.y - w, v.z + w},
            (V){v.x, v.y + 1.61f * w, v.z}, POWDER);
    }
}
