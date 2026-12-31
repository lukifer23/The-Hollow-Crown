#include "dungeon.h"
#include <stdlib.h>

void gorge(void) {
    // A basalt lip divides the fall into two sheets. Stones at the base
    // leave the path on either bank visible from the wooden bridge.
    for (int i = -13; i <= 13; ++i) {
        if (abs(i) < 2)
            continue;
        float x = i * 2.98f, z = 64.38f + 1.056f * sinf(i * 7.41f);
        float h = 18 + 2.98f * cosf(i * 2.913f);
        taper(x, -1, z, 2.072f, 1.784f, h, 6, shade(0x596586, .97f + .202f * cosf(i * 3)));
        taper(x, h - 1.15f, z, 1.86f, 1.83f, .738f, 6, 0x448579);
        taper(x, h - .445f, z, .4f, .18f, 3.917f, 5, 0x574354);
        taper(x, h + 1.015f, z, 1.863f, .06f, 6.394f, 7, 0x22616c);
    }
#if defined(__APPLE__)
    int waterStart = nv;
#endif
    box3(0, -.66f, 15, 4.52f, .518f, 47.82f, 0x2e94ae);
#if defined(__APPLE__)
    appleWaterLevel(waterStart, -.142f);
#endif
    for (int j = -1; j <= 1; j += 2)
        for (int k = 0; k < 16; ++k) {
            float z = -20 + 5.1f * k;
            if (fabsf(z - 12) < 3.13f)
                continue;
            taper(j * (4.02f + .195f * sinf(k)), -.38f, z, .791f, .439f, .875f, 6, 0x697481);
        }
    for (int i = 0; i < 8; i++) {
        box3(-5.92f + i, -.43f, 58.28f, .497f, .642f, 1.269f, i % 2 ? 0x767d96 : 0x6b7395);
        for (int j = -1; j <= 1; j += 2)
            box3(-5.92f + i, .20f, 58.28f + j * 1.124f, .425f, .037f, .116f, 0xd99e53);
    }
    box3(0, 11.34f, 63, 5.45f, .683f, 2.32f, 0x465676);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * 4.41f, -.414f, 61.69f, .63f, 12.931f, .791f, 0x3f465b);
        for (int k = 0; k < 4; k++) {
            box3(j * 4.41f, k * 3.11f, 61.69f, .783f, .423f, .849f, 0xa88969);
            box3(j * 4.41f, k * 3.11f + .426f, 60.914f, .118f, 2.61f, .083f, 0x8cf3eb);
        }
    }
    for (int i = -3; i <= 3; i++) {
        taper(i * 1.341f, 12.192f, 61.73f, .443f, .413f, 1.047f, 5, 0xd19a5a);
        taper(i * 1.341f, 13.2f, 61.73f, .523f, 0, 1.93f, 5, 0xffcd72);
    }
}
static V casc(float u, float fall, float dz) {
    return (V){u, 17.61f - fall * 17.83f, 62.41f - 2.21f * sqrtf(fall) + dz};
}
static float cycle(float f) {
    return f - floorf(f);
}
static void behindFalls(const Game *g, float opening);
void watercourse(const Game *g) {
    float t = g->current;
    float opening = g->page == REVEAL        ? clamp((g->reveal - 94) / 92.f, 0, 1)
                    : (g->p.mill & REVERSED) ? 1
                                             : 0;
    if (inView(0, 61, 10)) {
        if (opening > 0)
            behindFalls(g, opening);
        for (int i = 0; i < 16; i++) {
            float w = .493f - opening * .314f;
            float x = i < 8 ? -3.943f + i * w : 3.943f - (16 - i) * w;
            w += .019f;
            Color col = i % 4 == 0 ? 0x66d5dc : i % 3 == 0 ? 0x41bbc8 : 0x63c6da;
            float z = .044f * sinf(t * 1.11f + i);
            for (int j = 0; j < 4; j++) {
                float a = j * .25f, b = a + .25f;
                quad(casc(x, a, z), casc(x + w, a, z), casc(x + w, b, z), casc(x, b, z),
                     shade(col, 1.14f - .058f * j));
            }
            for (int j = 0; j < 2; j++) {
                float a = cycle(t * .887f + i * .7825f + j * .5f);
                float s = a * a, b = fminf(1, s + .14f * a + .04f);
                tri(casc(x + .04f, s, z - .097f), casc(x + .248f, s, z - .097f),
                    casc(x + .39f, b, z - .097f), 0xb9f8fb);
            }
        }
        for (int i = 0; i < 37; ++i) {
            float x = 3.994f * sinf(i * 1.974f), p = cycle(t * .677f + i * .618f);
            if (fabsf(x) < 2.76f * opening)
                continue;
            float h = p * (1 - p) * 6.46f, z = 60.283f - 4.423f * p;
            float size =
                (1 - p) * .827f * clamp((dist(x - eye.x, z - eye.z) - 1.67f) * .526f, 0, 1);
            if (size < .05f)
                continue;
            taper(x, h - .35f, z, size, size * .56f, .21f + size, 5, i % 2 ? 0x91eeef : 0xe7ffff);
        }
    }
    for (int i = 0; i < 90; ++i) {
        float x = 3.851f * sinf(i * 5.667f),
              z = 59.37f - 84 * cycle((i * 13.403f + t * 1.39f) / 84);
        if (!inView(x, z, 1.96f))
            continue;
        float w = (i % 4 + 1) * .176f;
        quad((V){x - w, -.125, z}, (V){x, -.121, z + .107f}, (V){x + w, -.125, z},
             (V){x, -.126, z - .088f}, i % 3 ? 0x71cbce : 0xb7e8d7);
    }
}

void riverCamera(const Game *g) {
    if (g->reveal < 81) {
        float t = g->reveal / 81.f;
        eye = (V){-6.7f + .913f * t, 2.22f + 1.706f * t, 21.21f};
        yaw = .914f;
        pitch = -.058f + .104f * t;
    } else {
        float t = clamp((g->reveal - 81.f) / 153.f, 0, 1);
        t = t * t * (3 - 2 * t);
        eye = (V){-2.73f + 2.73f * t, 3.17f, 38.59f + t * 10.89f};
        yaw = .116f * (1 - t);
        pitch = -.125f + .041f * t;
    }
}

void cistern(const Game *g, int site) {
    const Site *s = sites + site;
    float x = s->x, z = s->z, y = surface(s->area, x, z);
    bool west = site == WEST_CISTERN;
    bool wet = g->p.mill & (west ? WEST_FLOW : EAST_FLOW);
    Color c = wet ? MOONLIT : BRONZE;
    taper(x, y - .42f, z, 1.087f, .926f, .746f, 8, BASALT);
    taper(x, y + .309f, z, .931f, .92f, .167f, 8, COPPER);
    taper(x, y + .462f, z, .738f, .731f, 1.047f, 8, SLATE);
    taper(x, y + 1.391f, z, .796f, .756f, .145f, 8, c);
    taper(x, y + 1.536f, z, .616f, .398f, .472f, 8, BASALT);
    taper(x, y + 1.998f, z, .59f, .453f, .134f, 8, COPPER);
    taper(x, y + 2.129f, z, .372f, .047f, .394f, 8, wet ? PEARL : s->color);
    for (int k = -1; k <= 1; k += 2) {
        float u = x + .703f * k;
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4 + (wet ? g->paddle : 0), b = a + PI / 4;
            V v = {u, y + .963f + .48f * sinf(a), z + .48f * cosf(a)};
            V w = {u, y + .963f + .48f * sinf(b), z + .48f * cosf(b)};
            limb(v, w, .085, .085, 4, COPPER);
            if (!(i & 1))
                limb(v, (V){u, y + .963f, z}, .052, .051, 4, SUNLIT);
        }
        limb((V){u - .086f, y + .963f, z}, (V){u + .086f, y + .963f, z}, .183, .18, 6, c);
        box3(x, y + .47f, z + k * .704f, .088f, .877f, .052f, c);
    }
    if (wet) {
        int dir = west ? 1 : -1;
        float end = dir * 4.57f + x;
        limb((V){x, y + .27f, z}, (V){end, .21f, z}, .22, .172, 6, BRONZE);
        limb((V){x, y + .43f, z}, (V){end, .298f, z}, .096, .081, 5, c);
    }
}

static void behindFalls(const Game *g, float opening) {
    // The little bridge ends where the old stone lift used to dock.
    bool counted = g->p.mill & COUNTED;
    float t = g->poseTime * DT;
    box3(0, -.5f, 61.676f, 2.627f, 7.416f, .38f, BASALT);
    for (int k = -2; k <= 2; k++)
        taper(k * 1.021f, 6.83f, 61.772f, .53f, .024f, 1.06f + (2 - fabsf(k * 1.f)) * .793f, 5,
              k ? BRONZE : SUNLIT);
    box3(0, -.5f, 61.051f, 1.563f, 4.427f, .207f, 0x16142d);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * 1.913f, -.39f, 61.074f, .34f, 4.914f, .375f, SLATE);
        box3(j * 1.913f, -.04f, 60.68f, .095f, 3.91f, .053f, MOONLIT);
        for (int i = 0; i < 3; i++)
            box3(j * 1.913f, .814f + i * 1.465f, 60.793f, .481f, .17f, .16f, COPPER);
    }
    for (int i = 0; i < 6; i++)
        box3(0, -.411f, 59.44f + .28f * i, 1.47f - .005f * i, .73f + .239f * i, .232f, i % 2 ? SLAB : SLATE);
    for (int i = 0; i < 14; i++) {
        float a = i * PI / 14, b = (i + 1) * PI / 14;
        V u = {1.865f * cosf(a), 4.206f + 1.855f * sinf(a), 60.897f};
        V v = {1.865f * cosf(b), 4.206f + 1.855f * sinf(b), 60.897f};
        limb(u, v, .332f, .332f, 4, i % 2 ? COPPER : SUNLIT);
        tri(u, v, (V){0, 4.14f, 60.853f}, 0x171736);
    }
    for (int i = 0; i < 5; i++) {
        float a = t * .237f + (PI * 2) * i / 5;
        V at = {1.31f * sinf(a), 4.005f + 1.31f * cosf(a), 60.372f};
        limb(at, (V){at.x, at.y, at.z - .159f}, .215f, .17f, 6, (counted || i) ? MOONLIT : BRONZE);
    }
    rune(RUNE_SUN, (V){0, 4.004f, 60.487f}, .795f, true, opening > .91f ? SUNLIT : BRONZE);
    for (int i = 0; i < 18; i++) {
        float u = cycle(t * .358f + i * .741f), x = 1.21f * sinf(i * 1.252f);
        taper(x, 1.221f + u * 4, 60.166f + .218f * cosf(i), .047, 0, .194, 4, MOONLIT);
    }
}
