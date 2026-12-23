#include "dungeon.h"

static void jet(V a, V b, float width, float t) {
    limb(a, b, width, width * .66f, 6, 0x3bc6ca);
    for (int k = 0; k < 6; k++) {
        float q = fmodf(t * 1.42f + k * .167f, 1);
        V p = {a.x + (b.x - a.x) * q + width * .85f * sinf(k * 43.f), a.y + (b.y - a.y) * q,
               a.z + (b.z - a.z) * q - width * .85f * cosf(k * 43.f)};
        limb(p, (V){p.x, p.y + .16f, p.z}, .048f, .033f, 4, MOONLIT);
    }
}

static void purl(float x, float y, float z, float t, float size) {
    float u = sinf(t * 2.617f), v = cosf(t * 1.7f);
    y += .044f * u;
    Color fur = 0x935033, belly = 0xffd795;
#define OT(X, Y, Z) ((V){x + size * (X), y + size * (Y), z + size * (Z)})
#define COAT(x, y, z, a, b, c, r, q, n, hue)                                                       \
    limb(OT(x, y, z), OT(a, b, c), size *r, size *q, n, hue)
    COAT(0, .17f, .56f, .37f * v, .075f, 1.39f, .32f, .173f, 7, fur);
    COAT(.37f * v, .075f, 1.39f, .57f * v, .16f + u * .086f, 1.91f, .173f, .047f, 7, 0x6d412c);
    COAT(0, .17f, .55f, 0, .541f, -.11f, .456f, .35f, 8, fur);
    COAT(0, .31f, .07f, 0, .74f, -.204f, .39f, .318f, 8, belly);
    COAT(0, .685f, -.171f, 0, .8f, -.22f, .415f, .38f, 8, 0x2bc2ae);
    // Rounded crown and cream cheek pads sit behind the eyes. Wobble
    // the whole face together as the animal turns to sniff the air.
    float c = .045f * v;
    COAT(0, .738f, -.174f, c, 1.137f, -.285f, .319f, .525f, 10, fur);
    COAT(c, 1.137f, -.285f, c, 1.443f, -.285f, .525f, .436f, 10, 0xac622f);
    COAT(c, 1.443f, -.285f, c, 1.576f, -.275f, .436f, .204f, 10, 0xa65a32);
    COAT(c, 1.167f, -.814f, c, 1.133f, -.968f, .104f, .063f, 7, 0x251a2e);
    COAT(c, .865f, -.46f, c, .948f, -.68f, .231f, .199f, 9, belly);
    COAT(c, .734f, -.545f, c, .731f, -.613f, .095f, .072f, 7, 0xffbc4e);
    for (int s = -1; s <= 1; s += 2) {
        COAT(c + .348f * s, 1.359f, -.21f, c + .471f * s, 1.55f, -.195f, .161f, .121f, 7, 0x753b24);
        COAT(c + .458f * s, 1.504f, -.224f, c + .455f * s, 1.5f, -.343f, .115f, .076f, 6, 0xcc784d);
        COAT(c + .154f * s, 1.022f, -.577f, c + .135f * s, 1.061f, -.839f, .216f, .17f, 8, belly);
        COAT(c + .221f * s, 1.305f, -.578f, c + .244f * s, 1.315f, -.742f, .107f, .074f, 8,
             0x261625);
        COAT(c + .244f * s, 1.315f, -.739f, c + .252f * s, 1.313f, -.764f, .071f, .042f, 8,
             0x140f27);
        COAT(c + .244f * s, 1.347f, -.746f, c + .238f * s, 1.348f, -.775f, .032f, .022f, 6, PEARL);
        COAT(.364f * s, .5f, -.124f, .177f * s, .63f + .092f * u, -.55f, .174f, .105f, 6, fur);
        COAT(.289f * s, .14f, .28f, .341f * s, .117f, -.29f, .211f, .152f, 6, 0x753d2e);
        for (int k = -1; k <= 1; k++)
            COAT(c + .133f * s, 1.017f + .028f * k, -.83f, c + .515f * s, 1.02f + .087f * k, -.91f,
                 .014f, .003f, 3, PEARL);
    }
#undef COAT
#undef OT
}

static void pumpMotion(const Save *p, float t) {
    bool wet = p->works & RAIN_RUNNING;
    for (int k = -1; k <= 1; k += 2) {
        bool lit = p->works & (k < 0 ? POST_DELIVERED : RAIN_RUNNING);
        Color c = !lit ? 0x37748a : k < 0 ? SUNLIT : MOONLIT;
        V at = {1.12f * k, 4.37f, -2.49f};
        wheel(at, .861f, .153f, 12, c);
        at.z -= .035f;
        rune(k < 0 ? RUNE_STAR : RUNE_MOON, at, .594f, true, c);
        wheel((V){k * .781f, 2.1f, 13.72f}, .46f, .21f, 10, c);
        if (wet)
            jet((V){2.25f * k, 5.64f, -1.41f}, (V){2.5f * k, .52f, -1.74f}, .135f, t + k + 1);
    }
    float a = wet ? t * 1.89f : .15f;
    for (int i = 0; i < 10; i++) {
        float u = cosf(a + i * .6283185f), v = sinf(a + i * .6283185f);
        taper(2.64f * u, .696f, 2.64f * v, .106f, .19f, .54f, 5, wet ? MOONLIT : COPPER);
    }
    if (floodUnlocked(p)) {
        for (int i = 0; i < 5; i++)
            box3(0, .11f + i * .669f, 13.786f, 1.35f, .077f, .016f, MOONLIT);
    }
}

static void stairMotion(const Save *p, float t) {
    bool wet = p->works & RAIN_RUNNING;
    if (!(p->works & DRIFT_LIFTED)) {
        limb((V){4.48f, 1.77f, -4.63f}, (V){6.43f, 1.89f, -3.35f}, .079f, .083f, 6, 0xffcb86);
        limb((V){4.47f, 1.741f, -4.65f}, (V){4.95f, 1.775f, -4.31f}, .216f, .152f, 4, 0xf78336);
    }
    for (int i = 0; i < 8; i++) {
        float a = i * PI * .25f + (wet ? t * 1.123f : 0);
        limb((V){-5.4f, 5.18f, 5.863f},
             (V){-5.4f + 1.27f * cosf(a), 5.18f + 1.27f * sinf(a), 5.87f}, .129f, .081f, 5, COPPER);
    }
    plaque(-5.4f, 5.18f, 5.738f, .35f, wet ? MOONLIT : SUNLIT);
    if (!wet)
        return;
    for (int i = 0; i < 16; i++) {
        float y = .285f + i * .25f, z = i - 8.f;
        Color c = i % 2 ? 0x30b4c4 : 0x31889e;
        quad((V){-2.89f, y, z}, (V){2.89f, y, z}, (V){2.89f, y + .24f, z + 1},
             (V){-2.89f, y + .24f, z + 1}, c);
        for (int k = 0; k < 4; k++) {
            float x = 1.21f * k - 2 + .32f * sinf(i * 4 + k);
            float u = fmodf(t * 2.17f + k * .547f + i * .861f, 1);
            tri((V){x - .54f, y + .283f - .24f * u, z + 1 - u},
                (V){x + .35f, y + .283f - .24f * u, z + 1 - u},
                (V){x, y + .37f - .24f * u, z + 1.36f - u}, MOONLIT);
        }
    }
    for (int i = -2; i <= 2; i++)
        jet((V){1.02f * i, 6.13f, 7.91f}, (V){1.03f * i, 4.23f, 7.16f}, .297f, t + i + 2);
    limb((V){-2.63f, 6.39f, 7.91f}, (V){2.63f, 6.39f, 7.91f}, .395f, .395f, 8, BRONZE);
}

static void forkMotion(const Save *p, float t) {
    int side = p->works & GANNET_FLOW ? -1 : p->works & OSIER_FLOW ? 1 : 0;
    float x = side == 0 ? .677f * sinf(t) : 1.13f * side;
    tri((V){0, 1.43f, .58f}, (V){-x * .35f, 1.39f, 1.43f}, (V){x, 1.47f, 1.87f}, SUNLIT);
    taper(0, 1.26f, 1, .261f, .063f, 1.43f, 7, MOONLIT);
    if (side) {
        for (int j = 2; j < 12; j++) {
            Color c = fmodf(t * 3.87f + 12 - j, 4) < .84f ? MOONLIT : 0x2fa6b6;
            box3(side * (j + .5f), .047f, j * .66f + 1, .51f, .021f, .383f, c);
        }
        for (int s = -1; s <= 1; s += 2)
            jet((V){0, 2.69f, 1}, (V){x, 1.34f, 1 + .52f * s}, .1f, t + s + 1);
    }
}

void runningWorks(const Game *g, float t) {
    switch (g->p.area) {
    case PUMP_HALL:
        pumpMotion(&g->p, t);
        break;
    case RAIN_STAIR:
        stairMotion(&g->p, t);
        break;
    case PAPER_LOCK:
        lockWaters(g, t);
        if (!(g->p.works & PURL_FREE) && g->page != LOCK_PILOT)
            purl(6.96f, .022f, 2, t, .91f);
        break;
    case FLOODGATE:
        forkMotion(&g->p, t);
        break;
    }
}

static void farmBed(const Save *p, float t) {
    for (int k = -1; k <= 1; k += 2) {
        for (int j = 0; j < 9; j++) {
            float x = 80 + k * (2.69f + j * .51f), z = -62.2f - .103f * j;
            float y = ground(x, z);
            box3(x, y - .091f, z, .26f, .208f, .367f, COPPER);
            box3(x, y + .117f, z, .24f, .036f, .284f, 0x218fa5);
            if (!(j % 2)) {
                float u = x + .094f * sinf(t * 2.2f + j);
                float h = .61f + .3f * cosf(j);
                limb((V){x, y, z - .48f}, (V){u, y + h, z - .46f}, .056f, .029f, 4, 0x317956);
                for (int s = -1; s <= 1; s += 2)
                    tri((V){x, y + .121f, z - .51f}, (V){x + s * .394f, y + .52f, z - .41f},
                        (V){u, y + .384f, z - .55f}, 0x54ba3f);
                if (!(p->works & BED_PICKED)) {
                    taper(u, y + h - .068f, z - .48f, .16f, .251f, .233f, 6, 0x47c3f2);
                    rune(RUNE_STAR, (V){u, y + h + .14f, z - .64f}, .296f, true, MOONLIT);
                }
            }
        }
    }
}

void irrigation(const Game *g, float t) {
    const Save *p = &g->p;
    if ((p->works & GANNET_FLOW) && inView(80, -62, 10))
        farmBed(p, t);
    if ((p->works & PURL_FREE) && inView(150, 41, 3))
        purl(150.89f, ground(150.89f, 41.32f), 41.32f, t, .88f);
    if ((p->works & MILL_FLOW) && inView(146, 41, 9)) {
        float y = ground(146, 46);
        for (int i = -1; i <= 1; i++)
            jet((V){146 + i * .36f, y + 6.91f, 40.91f}, (V){143 + i * .22f, y + .14f, 40.57f}, .22f,
                t + i + 1);
        for (int i = 0; i < 12; i++) {
            float v = fmodf(t * 2.11f + i * .19f, 1);
            float x = 142 + v * 1.59f, z = 40.39f + sinf(i);
            taper(x, ground(x, z) + .13f + v * (1.21f - v), z, .151f, .1f, .08f, 5, MOONLIT);
        }
    }
    if (inView(waymarks[OSIER].x, waymarks[OSIER].z, 5) &&
        dist(eye.x - waymarks[OSIER].x, eye.z - waymarks[OSIER].z) < 110)
        osierLanding(g, t);
    if ((p->works & OSIER_FLOW) && inView(-166, 36, 9)) {
        for (int i = 0; i < 7; i++) {
            float a = t * .531f + i * 2.399f;
            float x = -166 + cosf(a) * (i + 1), z = 32.2f + 2 * sinf(a);
            float y = waterline(x) + .04f;
            dais(x, y, z, .39f + .12f * sinf(a * 5), .047f, 10, MOONLIT);
            float rise = sinf(1.45f * t + i * .877f);
            if (rise > .6f)
                limb((V){x, y + .83f * (rise - .73f), z}, (V){x + .52f, y - .069f, z + .18f}, .123f,
                     .027f, 6, SUNLIT);
        }
    }
}
