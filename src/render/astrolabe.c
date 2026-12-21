#include "dungeon.h"

// A sun and four satellites suspended from the folded wings of the post.
// All three armillary bands share a center but turn about different axes.
static const float hub = -.5f;
static void shell(V at, float r, int n, Color c) {
    // The underside is seen from the foot of the instrument, the top from
    // the northern stairs. Build one closed lantern without internal caps.
    const float h[] = {-1, -.73f, -.21f, .38f, .84f, 1};
    const float k[] = {0, .68f, .978f, .92f, .54f, 0};
    for (int j = 0; j < 5; j++)
        for (int i = 0; i < n; i++) {
            float a = i * PI * 2 / n, b = (i + 1) * PI * 2 / n;
            float x = r * sinf(a), z = r * cosf(a), u = r * sinf(b), v = r * cosf(b);
            V l = {at.x + x * k[j], at.y + r * h[j], at.z + z * k[j]},
              m = {at.x + u * k[j], l.y, at.z + v * k[j]};
            V t = {at.x + x * k[j + 1], at.y + r * h[j + 1], at.z + z * k[j + 1]},
              s = {at.x + u * k[j + 1], t.y, at.z + v * k[j + 1]};
            Color d = shade(c, .81f + .1f * j + .096f * sinf(a + j * .53f));
            if (j)
                tri(l, m, t, d);
            if (j != 4)
                tri(m, s, t, shade(d, .95f));
        }
}
static V orbit(V origin, float angle, float r, float tilt, float turn) {
    float x = cosf(angle) * r, y = sinf(angle) * r, z = y * cosf(tilt);
    return (V){origin.x + x * cosf(turn) - z * sinf(turn), origin.y + y * sinf(tilt),
               origin.z + x * sinf(turn) + z * cosf(turn)};
}
static void ecliptic(V p, int n, float r, float tilt, float turn, float width, Color c) {
    V a = orbit(p, 0, r, tilt, turn), b = orbit(p, 0, r - width, tilt, turn);
    for (int i = 1; i <= n; i++) {
        float t = i * PI * 2 / n;
        V d = orbit(p, t, r, tilt, turn), e = orbit(p, t, r - width, tilt, turn);
        quad(a, b, e, d, i % 4 ? c : shade(c, .61f));
        if (i % 2 == 0) {
            V u = orbit(p, t, r + .13f, tilt, turn);
            V v = orbit(p, t - .019f, r, tilt, turn);
            V w = orbit(p, t + .019f, r, tilt, turn);
            tri(u, v, w, PEARL);
        }
        a = d;
        b = e;
    }
}
static void gildedWing(int side, float spread) {
    // Mechanical lamellae overlap at a common pin. They lift to reveal
    // longer flight feathers after the fifth lock is set.
    V pin = {side * .89f, 6.71f, hub + .76f};
    V elbow = {side * 3.96f, 8.84f + spread, hub + .66f};
    V tip = {side * 7.73f, 10.09f + spread * 1.62f, hub + .08f};
    limb(pin, elbow, .27f, .183f, 7, COPPER);
    limb(elbow, tip, .188f, .04f, 7, SUNLIT);
    for (int i = 0; i < 10; i++) {
        float u = i * .1f;
        V a = {side * (2.97f + 4.5f * u), 7.98f + 2.13f * u + spread * (1 + .56f * u),
               hub + .70f - .61f * u};
        V b = {a.x + side * .45f, a.y + .201f, a.z - .052f};
        V t = {side * (4.12f + 3.65f * u + spread * (1.3f + u)),
               a.y - 3.21f + u * .47f + spread * u, a.z - .53f + u * .28f};
        V bend = {a.x + (t.x - a.x) * .622f + .35f * side, a.y - 1.04f, a.z - .255f};
        quad(a, b, bend, t, i % 2 ? 0x946135 : 0xbf7c39);
        tri(b, bend, t, i % 2 ? 0xf7bf5a : 0xe8a245);
        limb(a, t, .053f, .012f, 4, 0xffed9a);
    }
    shell(elbow, .304f, 7, SUNLIT);
    limb((V){side * 4.26f, 16.5f, hub + .67f}, elbow, .058f, .058f, 4, BRONZE);
}

void hangingSky(void) {
    skyDesk(SKY_LOG);
    // A circular pool, ringed by steps too narrow to walk on.
    taper(0, 0, hub, 2.74f, 2.56f, .51f, 32, 0x2e2039);
    taper(0, .49f, hub, 2.51f, 2.72f, .19f, 32, COPPER);
    taper(0, .67f, hub, 2.615f, 2.43f, .23f, 32, SLATE);
    dais(0, .916f, hub, 2.39f, .19f, 40, SUNLIT);
    dais(0, .922f, hub, 2.2f, 2.2f, 40, 0x387491);
    dais(0, .03f, hub, 3.6f, .083f, 48, SUNLIT);
    dais(0, .025f, hub, 3.87f, .147f, 48, COPPER);
    for (int i = 0; i < 36; i++) {
        float a = i * PI / 18;
        float x = 2.56f * sinf(a), z = hub + 2.56f * cosf(a);
        taper(x, .19f, z, .096f, .085f, .545f, 5, 0xe59d51);
        V point = {3.55f * sinf(a), .041f, hub + 3.55f * cosf(a)};
        float u = i % 3 ? 3.32f : 3.09f;
        tri(point, (V){u * sinf(a - .026f), .041f, hub + u * cosf(a - .026f)},
            (V){u * sinf(a + .026f), .041f, hub + u * cosf(a + .026f)}, 0xeaa556);
    }
    // Front face of the suspension, where the wings meet.
    taper(0, 9.16f, hub, .13f, .21f, 9.91f, 8, BRONZE);
    for (int k = 0; k < 5; k++) {
        float r = 1.9f - .26f * k;
        dais(0, 14.01f + k * .79f, hub, r, .246f, 22, SUNLIT);
    }
    wheel((V){0, 6.07f, hub + .31f}, 4.61f, .185f, 52, 0xb9844a);
    wheel((V){0, 6.07f, hub + .27f}, 4.41f, .041f, 52, PEARL);
    for (int i = 0; i < 12; i++) {
        float a = PI * i / 6;
        rune(i % 3 ? RUNE_STAR : RUNE_SUN,
             (V){4.50f * sinf(a), 6.07f + 4.5f * cosf(a), hub + .191f}, i % 3 ? .21f : .39f, true,
             0xf5ac55);
    }
    // Two low paths to the side houses. Their arches match the map tint.
    for (int j = -1; j <= 1; j += 2) {
        Color c = j > 0 ? 0x994744 : 0x226577;
        for (int k = -1; k <= 1; k += 2) {
            box3(9 * j, .01f, -4 + 1.11f * k, 5.58f, .026f, .035f, SUNLIT);
            if (k == 1)
                box3(9 * j, .015f, -4, 5.58f, .012f, 1.059f, c);
        }
        for (int i = 0; i < 9; i++) {
            float x = (5.3f + i) * j;
            tri((V){x, .052f, -4.3f}, (V){x, .052f, -3.7f}, (V){x + .48f * j, .052f, -4}, 0xe6ac5b);
        }
    }
    // A miniature of the vault. The teeth are visible when looking down.
    taper(0, 4, 12.6f, 1.04f, .62f, .62f, 12, BRONZE);
    taper(0, 4.60f, 12.6f, .6f, 1.03f, .28f, 12, COPPER);
    taper(0, 4.87f, 12.6f, 1.03f, 1.03f, .158f, 16, 0x32436b);
    dais(0, 5.036f, 12.6f, .955f, .074f, 24, SUNLIT);
    for (int i = 0; i < 8; i++) {
        float u = PI * i * .25f;
        rune(i == 2   ? RUNE_SUN
             : i == 0 ? RUNE_MOON
                      : RUNE_STAR,
             (V){.77f * sinf(u), 5.05f, 12.6f + .77f * cosf(u)}, .115f, false,
             i == 2 ? PEARL : MOONLIT);
    }
    for (int k = 0; k < 3; k++)
        wheel((V){0, 8.51f, 16.35f - k * .036f}, 3.26f - k * .239f, .117f, 36,
              k == 1 ? SUNLIT : BRONZE);
}

void watchSkyEngine(const Game *g) {
    unsigned w = g->p.skyworks;
    float time = g->poseTime * DT, spread = (w & FIRED_POST) ? 1.f : 0;
    if (g->vault.lit == FIRED_POST && g->vault.chime)
        spread = clamp((float)g->speaking / 53, 0, 1);
    V core = {0, 6.07f, hub};
    static const int fire[] = {FIRED_GLASS, FIRED_RIVER, FIRED_SMITH, FIRED_LAMP, FIRED_POST};
    if (inView(0, hub, 8)) {
        gildedWing(-1, spread);
        gildedWing(1, spread);
        // A single bright sun, with the five unlit seats on its hour ring.
        ecliptic(core, 48, 3.77f, .36f, .35f * sinf(time * .279f), .129f, SUNLIT);
        ecliptic(core, 44, 3.13f, 1.18f, .31f + time * .178f, .101f, 0x6ceadc);
        ecliptic(core, 40, 2.71f, -.82f, time * -.121f, .162f, 0xe89242);
        shell(core, 1.32f, 15, 0xffd159);
        V c = core;
        c.z -= 1.05f;
        Color flame = spread > .5f ? PEARL : SUNLIT;
        for (int i = 0; i < 14; i++) {
            float a = i * PI / 7 + time * .1f;
            V p = orbit(core, a, 1.98f + .223f * sinf(5 * a + time), PI / 2, 0);
            tri(orbit(c, a - .17f, 1.26f, PI / 2, 0), orbit(c, a + .17f, 1.26f, PI / 2, 0), p,
                flame);
        }
        for (int j = 0; j < 5; j++) {
            float u = 2 * PI * j / 5 + time * .127f;
            V p = orbit(core, u, 3.77f, .36f, .35f * sinf(time * .279f));
            shell(p, .356f, 7, w & fire[j] ? j < 2 ? MOONLIT : PEARL : 0x75628a);
            if (w & fire[j])
                dais(p.x, p.y, p.z, .54f, .056f, 12, flame);
        }
        for (int i = 0; i < 23; i++) {
            float h = (g->poseTime + i * 41) % 152 / 152.f, a = 6.28f * h + i * 2.19f;
            float r = 2.05f - 1.81f * h;
            taper(r * sinf(a), .94f + h * 4.51f, hub + r * cosf(a), .042f, .012f, .153f, 4,
                  MOONLIT);
        }
    }
    if (inView(0, 12.6f, 3.1f)) {
        float a = skyWheel(w, SKY_HAND) * PI / 4;
        limb((V){0, 5.079f, 12.6f}, (V){.653f * sinf(a), 5.085f, 12.6f + .653f * cosf(a)}, .103f,
             .023f, 5, SUNLIT);
        for (int j = 0; j < 5; j++) {
            float u = j * PI * .4f;
            V p = {2.46f * sinf(u), 8.51f + 2.46f * cosf(u), 16.167f};
            wheel(p, .434f, .085f, 16, 0xc28240);
            p.z -= .052f;
            rune(RUNE_STAR, p, .304f, true, (w & fire[j]) ? PEARL : SLATE);
        }
        rune(RUNE_SUN, (V){0, 8.51f, 16.261f}, 1.45f, true, w & FIRED_POST ? PEARL : 0x8e5466);
    }
}
