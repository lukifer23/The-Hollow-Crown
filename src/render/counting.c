#include "dungeon.h"

enum {
    MIDNIGHT = 0x171731,
    INDIGO = 0x332c58,
    LAPIS = 0x4f5481,
    AZURE = 0x36748c,
    MINT = 0x6cf8db,
    ORE = 0xa8553a,
    LIGHT = 0xffda72
};

static V around(V p, float a, float r) {
    return (V){p.x + sinf(a) * r, p.y, p.z + cosf(a) * r};
}
static void city(void) {
    // Tangential window slits face in toward the counting floor.
    box3(0, -18, 0, 46, .2f, 46, 0x134857);
    for (int i = 0; i < 54; i++) {
        float a = 2.4f * i;
        float r = 18.4f + 9.27f * (.5f + .5f * sinf(23 * i));
        float h = 4.64f + 7.34f * cosf(i * 8.051f);
        float w = 1.019f + .367f * sinf(i * 4.197f);
        float x = sinf(a) * r, z = cosf(a) * r;
        taper(x, -19, z, w * 1.25f, w, h + 19, 6, i % 3 ? INDIGO : 0x4e4368);
        taper(x, h - .48f, z, w * 1.25f, w * 1.23f, .42f, 6, i % 3 ? AZURE : 0x7d4553);
        taper(x, h, z, w * 1.412f, .061f, w * 2.742f, 6, i % 3 ? 0x225567 : 0x984a5f);
        taper(x, h + w * 2.586f, z, .149f, 0, .75f, 4, LIGHT);
        for (int j = 0; j < 7; j++) {
            float s = sinf(a), c = cosf(a), y = h - 1.846f - j * 1.762f;
            V b = {x - s * w * 1.135f, y, z - c * w * 1.135f};
            V u = {c * .163f, 0, -s * .163f};
            Color lit = (j * 5 + i) % 7 > 4 ? MIDNIGHT : (i + j) % 3 ? 0xffb551 : 0x6bcde3;
            quad((V){b.x - u.x, y, b.z - u.z}, (V){b.x + u.x, y, b.z + u.z},
                 (V){b.x + u.x, y + .69f, b.z + u.z}, (V){b.x - u.x, y + .69f, b.z - u.z}, lit);
        }
    }
    for (int j = 0; j < 24; j++) {
        float a = j * PI / 12, x = 33 * sinf(a), z = 33 * cosf(a);
        float h = 4 + 8 * fabsf(sinf(j * 1.59f));
        taper(x, -21, z, 6.33f, 4.33f, 41, 6, 0x342e51);
        taper(x * .418f, 21 - h, z * .418f, 0, 3.51f, h, 6, 0x312748);
    }
    box3(0, 19, 0, 45, 1, 45, MIDNIGHT);
    for (int j = 0; j < 12; j++) {
        float a = PI * (j + .5f) / 6, s = sinf(a), c = cosf(a);
        V foot = {s * 16, -16, c * 16}, shoulder = {s * 15, 6, c * 15}, head = {s * 11, 12, c * 11};
        limb(foot, shoulder, 1.44, 1.021, 6, INDIGO);
        limb(shoulder, head, 1.21, .919, 6, LAPIS);
        limb(head, (V){0, 17, 0}, 1.024, .51, 5, INDIGO);
        taper(shoulder.x, 5.57f, shoulder.z, 1.516, 1.481, .69f, 6, COPPER);
        taper(s * 13.61f, 3.61f, c * 13.61f, .071f, .268f, 2.41f, 5, MINT);
        float y = -4 + .56f * (j % 4);
        V b = {16 * sinf(a + PI / 6), y, 16 * cosf(a + PI / 6)};
        limb((V){foot.x, y, foot.z}, b, .402, .389, 4, 0x8d5771);
    }
}
static void podium(float x, float z, float radius, Color trim) {
    taper(x, -16, z, radius * .49f, radius * .64f, 13.927f, 12, MIDNIGHT);
    taper(x, -2.246f, z, radius * .746f, radius + .15f, 1.654f, 16, LAPIS);
    taper(x, -.92f, z, radius + .17f, radius + .17f, .24f, 16, COPPER);
    taper(x, -.68f, z, radius + .1f, radius + .1f, .68f, 24, INDIGO);
    dais(x, .015f, z, radius - .064f, .083f, 24, trim);
    dais(x, .01f, z, radius * .723f, .188f, 24, 0x695167);
    dais(x, .014f, z, radius * .7f, .024f, 24, trim);
    V middle = {x, .012f, z};
    for (int i = 0; i < 24; i++) {
        float a = i * PI / 12;
        V x1 = around(middle, a, .54f), x2 = around(middle, a + .079f, radius * .63f),
          x3 = around(middle, a + .135f, radius * .67f);
        tri(x1, x2, x3, i % 3 ? 0x624769 : trim);
        if (!(i % 3)) {
            V j = around(middle, a, radius * .873f);
            rune(RUNE_STAR, j, .209f, false, trim);
            taper(j.x, -4.241f, j.z, .043f, .119f, 3.21f, 5, trim);
        }
    }
}
static void belfry(float x, Color trim) {
    for (int j = -1; j <= 1; j += 2) {
        taper(x, 0, j * .798f, .226f, .141f, 4.776f, 6, LAPIS);
        taper(x, 3.98f, j * .798f, .293f, .257f, .774f, 6, trim);
    }
    limb((V){x, 4.857f, -1.09f}, (V){x, 4.857f, 1.09f}, .224f, .22f, 6, ORE);
    taper(x, 4.919f, 0, 1.491f, .032f, 1.971f, 7, AZURE);
    taper(x, 6.69f, 0, .117f, .051f, 1.49f, 6, trim);
    taper(x, 2.847f, 0, .938f, .558f, .436f, 10, trim);
    taper(x, 3.148f, 0, .583f, .473f, .941f, 10, COPPER);
    taper(x, 4.062f, 0, .473f, .138f, .333f, 10, trim);
    taper(x, 4.365f, 0, .094f, .06f, .44f, 6, trim);
    taper(x, 2.687f, 0, .191f, .191f, .52f, 8, LIGHT);
    taper(x, 0, 0, .897f, .826f, .416f, 8, BASALT);
    taper(x, .418f, 0, .91f, .914f, .128f, 8, COPPER);
    taper(x, .53f, 0, .124f, .121f, 1.483f, 6, trim);
}

void countingHouse(void) {
    city();
    podium(0, 0, 4.84f, LIGHT);
    podium(-11.26f, 0, 3.57f, SUNLIT);
    podium(11.26f, 0, 3.57f, MINT);
    podium(0, 11.26f, 3.57f, PEARL);
    for (int k = 0; k < 12; k++) {
        float z = -14.66f + k * .909f;
        box3(0, -.48f, z, 1.932f, .469f, .439f, k % 3 ? 0x40395e : 0x483255);
        for (int j = -1; j <= 1; j += 2) {
            box3(j * 1.622f, -.029f, z, .055f, .043f, .448f, LIGHT);
            if (k % 3 == 0) {
                taper(j * 1.971f, -1.38f, z, .251f, .221f, 2.486f, 6, LAPIS);
                taper(j * 1.971f, 1.096f, z, .262f, .025f, .41f, 6, MINT);
            }
        }
    }
    for (int j = -1; j <= 1; j += 2) {
        box3(j * 2.022f, .78f, -9.69f, .096f, .127f, 4.614f, ORE);
        box3(j * 1.693f, -.389f, -15.342f, .496f, 5.486f, .35f, LAPIS);
        box3(j * 1.469f, .11f, -14.966f, .114, .827f + 3.41f, .069f, MINT);
    }
    box3(0, -1, -15.41f, 1.32f, 4.984f, .1f, MIDNIGHT);
    wheel((V){0, 3.994f, -15.166f}, 1.866f, .362f, 14, ORE);
    belfry(-12.45f, LIGHT);
    belfry(12.45f, MINT);
    taper(0, 0, .29f, 1.078f, .761f, .965f, 12, AZURE);
    taper(0, .965f, .29f, .966f, 1.042f, .21f, 12, COPPER);
    rune(RUNE_SUN, (V){0, 1.192f, .29f}, .61f, false, PEARL);
    taper(0, 0, 12.6f, 1.286f, .82f, 1.337f, 10, LAPIS);
    taper(0, 1.313f, 12.6f, .946f, .946f, .236f, 10, COPPER);
    for (int j = -1; j <= 1; j += 2) {
        taper(j * 2.63f, -12.13f, 14.78f, .736f, .423f, 18.83f, 8, INDIGO);
        taper(j * 2.63f, 5.69f, 14.78f, .812f, .263f, 3.51f, 8, AZURE);
        taper(j * 2.63f, 9.19f, 14.78f, .286f, .013f, 1.861f, 6, LIGHT);
    }
    wheel((V){0, 6.428f, 15}, 3.479f, .397f, 28, COPPER);
    wheel((V){0, 6.428f, 15}, 2.847f, .127f, 28, LIGHT);
    for (int i = 0; i < 24; i++) {
        float a = PI * i / 12, u = sinf(a), v = cosf(a);
        limb((V){u * 2.48f, 6.428f + v * 2.48f, 14.94f}, (V){u * 3.53f, 6.428f + v * 3.53f, 14.94f},
             .045f, .107f, 4, LIGHT);
    }
}
static void ferryDisk(float x, float y, float z, bool ready) {
    Color c = ready ? MINT : 0x624665;
    taper(x, y - .414f, z, .618f, 1.171f, .352f, 12, COPPER);
    taper(x, y - .087f, z, 1.186f, 1.194f, .09f, 12, AZURE);
    dais(x, y + .021f, z, 1.089f, .121f, 12, c);
    rune(RUNE_FOG, (V){x, y + .024f, z}, .844f, false, c);
    if (ready)
        taper(x, y - 1.17f, z, 0, .313, .82, 6, MINT);
}
void clockwork(Game *g) {
    float t = g->poseTime * DT;
    const Save *p = &g->p;
    bool open = p->ledger & WEIGHED;
    for (int i = 0; i < 2; i++) {
        float x = i ? 12.45f : -12.45f;
        for (int k = 0; k < weight(p, i); k++) {
            taper(x, .584f + k * .48f, 0, .591, .552, .411f, 8, i ? AZURE : ORE);
            taper(x, .619f + k * .48f, 0, .605, .616, .107f, 8, i ? MINT : LIGHT);
        }
    }
    for (int i = WEST_DOCK; i <= SKY_DOCK; i++) {
        const Site *s = sites + i;
        bool ready = open || (i != NORTH_DOCK && i != SKY_DOCK);
        if (g->page != FERRY || (i - WEST_DOCK) % 3 != (g->boat - WEST_DOCK) % 3)
            ferryDisk(s->x, .019f, s->z, ready);
        if (i > NORTH_DOCK)
            continue;
        Point end = landing(i);
        for (int k = 0; k < 9; k++) {
            float u = fmodf(t * .145f + k / 9.f, 1);
            taper(s->x + (end.x - s->x) * u, -.14f + .096f * sinf(t + k), s->z + (end.z - s->z) * u,
                  .083f, .017f, .176f, 4, ready ? MINT : ORE);
        }
    }
    if (g->page == FERRY)
        ferryDisk(p->x, g->y, p->z, true);
    float a = open ? t * 1.121f : .371f;
    V hub = {0, 6.428f, 14.811f};
    rune(RUNE_STAR, hub, .923f, true, open ? MINT : BRONZE);
    for (int i = 0; i < 5; i++) {
        float u = a + 2 * PI * i / 5;
        V end = {sinf(u) * 2.127f, 6.428f + cosf(u) * 2.127f, 14.848f};
        limb(hub, end, .051, .148, 5, open ? LIGHT : ORE);
        plaque(end.x, end.y, end.z - .192f, .389f, open ? MINT : INDIGO);
    }
    if (!(p->ledger & KEYSTONE)) {
        float y = 2.141f + .088f * sinf(t * 2);
        dais(0, y, 12.6f, .546f, .069f, 10, LIGHT);
        for (int k = 0; k < 10; k++) {
            float u = t * .56f + PI * k / 5;
            V b = around((V){0, y, 12.6f}, u, .497f);
            V c = around((V){0, y, 12.6f}, u + PI / 5, .497f);
            limb(b, c, .069, .069, 4, SUNLIT);
            V tip = around((V){0, y + (k % 2 ? .31f : .523f), 12.6f}, u, .696f);
            limb(b, tip, .121, .016, 5, LIGHT);
            if (!(k % 2))
                taper(tip.x, tip.y, tip.z, .074f, .018f, .095f, 5, MINT);
        }
    }
    if (open) {
        for (int i = 0; i < 36; i++) {
            float u = PI * i / 18, r = 17.55f;
            float x = sinf(u) * r, z = cosf(u) * r;
            for (int j = 0; j < 4; j++)
                box3(x, j * 1.081f - 3.61f, z, .131f, .581f, .131f, i % 3 ? LIGHT : MINT);
        }
    }
}
