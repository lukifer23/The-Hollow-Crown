#if defined(__APPLE__)
#include "DFInterior.h"
#endif
#if defined(DF_IOS_PORT)
#include "DFWarden.h"
#endif
#include "dungeon.h"
#define window tallWindow
#include "masonry.h"
#undef window

// The drowned choir. Warm lamps sit above green water, and the colored windows
// are lit from below. Stone, bells and glass are baked once. The water, rafts
// and whoever lives here follow the traveler's own history.
enum {
    PAVING = 0x8d8a92,
    DAMP = 0x59626f,
    RIB = 0xb3a596,
    CHOIRSTONE = 0x55566b,
    HOLLOW = 0x2c3149,
    WATERLINE = 0x3f7f76,
    BEAM = 0x7a4c3a,
    BRASS = 0xc98d43,
    WICKLIGHT = 0xffd66e,
    SEDGEGRASS = 0x6f8f4e,
    RIVERSKIN = 0x6f9285,
    BELLY = 0xa9bfa2,
    RIVERCOAT = 0x3b5a78
};
static void aglow(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
static const float columns[] = {-7.8f, 0, 7.8f};

static void paving(void) {
    static const float edge[][2] = {{-17, -9.1f}, {-6.5f, -1.3f}, {1.3f, 6.5f}, {9.1f, 17}};
    box3(0, -1.9f, 0, 14, .3f, 17, HOLLOW);
    for (int k = 0; k < 4; k++) {
        float a = edge[k][0], b = edge[k][1], mid = (a + b) / 2, half = (b - a) / 2;
        box3(0, -1.7f, mid, 14, 1.66f, half, DAMP);
        int rows = (int)ceilf((b - a) / 1.95f);
        float deep = (b - a) / rows;
        for (int j = 0; j < rows; j++)
            for (int i = 0; i < 12; i++) {
                float shift = j % 2 ? .4f : 0, lo = i ? -14 + i * 2.333f + shift : -14;
                float hi = i < 11 ? -14 + (i + 1) * 2.333f + shift - .05f : 14;
                float z = a + j * deep;
                quad((V){lo, 0, z}, (V){hi, 0, z}, (V){hi, 0, z + deep - .05f},
                     (V){lo, 0, z + deep - .05f},
                     shade(PAVING, .8f + .055f * ((3 * i + 5 * j + 2 * k + i * j) % 6)));
            }
        // A pale lip, so the edge is never a surprise.
        for (int s = 0; s < 2; s++) {
            float z = s ? b - .13f : a + .13f;
            if (fabsf(z) < 16)
                box3(0, .0f, z, 14, .07f, .13f, RIB);
        }
    }
}
static void window(int side, float z, int kind) {
    static const Color glass[3][3] = {{0x5fb8c9, 0x8fdcc8, 0xf2d27a},
                                      {0xe08a62, 0xf2c56a, 0x7fb6d8},
                                      {0xa98ad6, 0x76c7c0, 0xf0a9a0}};
    float x = 13.93f * side, w = 1.25f, low = 2.3f, high = 6.1f;
#if defined(__APPLE__)
    dfChoirGlass(x-.083f*side,low,z,-side,w,3.85f,glass[kind]);
#endif
    for (int i = 0; i < 2; i++) {
        float at = z + (i ? 1 : -1) * (w + .16f);
        limb((V){x, low - .2f, at}, (V){x, high, at}, .16f, .15f, 6, RIB);
        limb((V){x, high, at}, (V){x, high + 1.75f, z}, .15f, .11f, 6, RIB);
    }
    box3(x, low - .42f, z, .3f, .24f, w + .5f, RIB);
    int first = nv;
    for (int r = 0; r < 5; r++)
        for (int c = 0; c < 3; c++)
            box3(x - .02f * side, low + r * .77f, z - w + (c + .5f) * 2 * w / 3, .05f, .7f,
                 w / 3 - .04f, shade(glass[kind][(r * 2 + c + r * c) % 3], 1.02f - .08f * r));
    // Each window has one picture. A fish, a bell and a boat.
    float px = x - .09f * side;
    Color ink = 0xfff3cd;
    if (kind == 0) {
        taper(px, 4.05f, z, .09f, .09f, .42f, 6, ink);
        box3(px, 4.06f, z, .02f, .4f, .52f, ink);
        box3(px, 3.93f, z - .72f, .02f, .66f, .16f, ink);
    } else if (kind == 1) {
        box3(px, 4.0f, z, .02f, .2f, .68f, ink);
        box3(px, 4.2f, z, .02f, .62f, .46f, ink);
        box3(px, 4.82f, z, .02f, .22f, .2f, ink);
    } else {
        box3(px, 3.85f, z, .02f, .34f, .72f, ink);
        box3(px, 4.19f, z, .02f, .95f, .05f, ink);
        box3(px, 4.4f, z + .28f, .02f, .55f, .24f, ink);
    }
    tri((V){x, high, z - w}, (V){x, high, z + w}, (V){x, high + 1.6f, z}, glass[kind][2]);
    tri((V){x, high, z + w}, (V){x, high, z - w}, (V){x, high + 1.6f, z}, glass[kind][2]);
    aglow(first);
}
static void arch(float z, float reach, float spring, float top, float r, Color c) {
    V last = {-reach, spring, z};
    for (int i = 1; i <= 10; i++) {
        float u = i / 10.f, a = PI * u;
        V next = {-reach * cosf(a), spring + (top - spring) * powf(sinf(a), .72f), z};
        limb(last, next, r, r, 5, c);
        last = next;
    }
}
static void shell(void) {
    for (int k = -1; k <= 1; k += 2) {
        box3(14.35f * k, -1.9f, 0, .35f, 13, 17.7f, k > 0 ? CHOIRSTONE : shade(CHOIRSTONE, 1.1f));
        box3(0, -1.9f, 17.35f * k, 14, 13, .35f, shade(CHOIRSTONE, k > 0 ? .92f : 1.04f));
        // Old tide lines. Nobody has ever needed a ladder longer than this.
        for (int i = 0; i < 3; i++)
            box3(13.94f * k, .5f + .42f * i, 0, .03f, .07f, 17, // Clear of the proudest stones
                  i ? shade(WATERLINE, .8f) : WATERLINE);
        box3(13.9f * k, 8.6f, 0, .14f, .2f, 17, RIB);
        const Bond old = {CHOIRSTONE, WATERLINE, 0x7d7688, 1.5f, 0};
        Face long_ = inside(k > 0 ? EAST_WALL : WEST_WALL, 14, 17), end = inside(k > 0 ? NORTH_WALL : SOUTH_WALL, 14, 17);
        ashlar(&long_, -17, 17, 8.6f, 9, 40 + k, &old);
        ashlar(&end, -14, 14, 10.6f, 11, 340 + k, &old);
        V a = {14 * k, 10.6f, -17}, b = {14 * k, 10.6f, 17}, c = {0, 13.4f, 17}, d = {0, 13.4f, -17};
        quad(a, b, c, d, 0x272c44);
        quad(d, c, b, a, 0x272c44);
    }
    for (int i = 0; i < 3; i++) {
        window(-1, -12.6f + 7.9f * (i ? i + .02f : 0), i);
        window(1, -12.6f + 7.9f * (i ? i + .02f : 0), (i + 1) % 3);
    }
    for (int i = 0; i < 5; i++)
        arch(-15.6f + 7.8f * i, 13.8f, 5.6f, 12.4f, .2f, i % 2 ? RIB : shade(RIB, .86f));
    // Columns stand in the channels, so the water has something to climb.
    for (int i = 0; i < COUNT(columns); i++)
        for (int k = -1; k <= 1; k += 2) {
            float x = 6.1f * k, z = columns[i];
            taper(x, -1.7f, z, .95f, .74f, 2, 10, DAMP);
            taper(x, .3f, z, .78f, .7f, .2f, 10, RIB);
            taper(x, .5f, z, .58f, .5f, 7.4f, 10, PAVING);
            taper(x, 7.9f, z, .52f, .95f, .7f, 10, RIB);
            limb((V){x, 8.5f, z}, (V){0, 12.2f, z}, .2f, .14f, 5, RIB);
            limb((V){x, 8.5f, z}, (V){13.7f * k, 9.8f, z}, .18f, .14f, 5, RIB);
            box3(x, 3.1f, z, .66f, .1f, .66f, BRASS);
        }
}
static void balconies(void) {
    for (int k = -1; k <= 1; k += 2) {
        box3(12.9f * k, 8.76f, 0, 1.1f, .18f, 17, BEAM);
        for (int i = 0; i < 17; i++)
            limb((V){11.85f * k, 8.9f, -16 + 2 * i}, (V){11.85f * k, 9.75f, -16 + 2 * i}, .07f, .06f,
                 5, BEAM);
        box3(11.85f * k, 9.75f, 0, .09f, .1f, 17, RIB);
    }
}
static void steps(void) {
    // The last dry red steps, and the wet ones Joss rows past.
    for (int i = 0; i < 4; i++)
        box3(0, 0, -16.75f + .32f * i, 2.1f + .16f * i, .72f - .18f * i, .2f, i % 2 ? 0xb1523f : 0xc4634a);
    for (int k = -1; k <= 1; k += 2) {
        box3(2.55f * k, 0, -16.5f, .3f, 2.9f, .4f, RIB);
        taper(2.55f * k, 2.9f, -16.5f, .4f, .1f, .5f, 6, RIB);
    }
    box3(0, .7f, -16.96f, 2.2f, 3.3f, .05f, HOLLOW);
}
static void oarStand(void) {
    float x = 6.1f, z = 9.6f;
    box3(x, 0, z, .8f, .16f, .3f, 0x7a4c3a);
    for (int k = -1; k <= 1; k += 2)
        limb((V){x + .7f * k, .1f, z}, (V){x + .7f * k, 1.25f, z}, .07f, .06f, 5, 0x7a4c3a);
    limb((V){x - .82f, 1.2f, z}, (V){x + .82f, 1.2f, z}, .055f, .055f, 5, 0x8a5a3e);
    for (int k = -1; k <= 1; k++) {
        limb((V){x + .42f * k, .16f, z - .22f}, (V){x + .42f * k, 2.1f, z + .06f}, .05f, .05f, 5, 0xb87b46);
        limb((V){x + .42f * k, 1.62f, z}, (V){x + .42f * k, 2.2f, z + .07f}, .13f, .17f, 6, 0xe5d5b0);
        limb((V){x + .42f * k, 1.72f, z}, (V){x + .42f * k, 1.79f, z + .01f}, .165f, .165f, 6,
             k ? 0xd8553f : 0x7fc9b8);
    }
}
static void lockPost(int id) {
    const Site *s = sites + id;
    float k = s->x < 0 ? -1 : 1, x = s->x + .75f * k;
    box3(x, 0, s->z, .3f, 1.1f, .62f, BEAM);
    box3(x, 1.1f, s->z, .4f, .09f, .72f, BRASS);
    for (int i = -1; i <= 1; i++) {
        limb((V){x - .1f * k, 1.15f, s->z + .4f * i}, (V){x - .38f * k, 1.75f, s->z + .4f * i}, .045f,
             .04f, 5, BRASS);
        taper(x - .38f * k, 1.7f, s->z + .4f * i, .1f, .07f, .17f, 6, 0xd8553f);
    }
}
static void ropeRack(void) {
    const Site *s = sites + CHANGE_ROPES_SITE;
    float x = s->x - 1;
    static const Color glaze[] = {0xf0c75e, 0xe59a63, 0x7fc9b8, 0x86a9e0, 0xc39ad8};
    for (int k = -1; k <= 1; k += 2)
        limb((V){x, 0, s->z + 1.9f * k}, (V){x, 5.4f, s->z + 1.9f * k}, .14f, .12f, 6, BEAM);
    box3(x, 5.3f, s->z, .16f, .2f, 2.2f, BEAM);
    for (int i = 0; i < 5; i++) {
        float z = s->z + 1.4f - .7f * i, r = .2f + .035f * i, h = .4f + .06f * i;
        limb((V){x, 5.3f, z}, (V){x, 4.9f, z}, .03f, .03f, 4, BRASS);
        taper(x, 4.9f - h, z, r, r * .45f, h, 8, glaze[i]);
        taper(x, 4.86f - h, z, r * 1.15f, r, .06f, 8, shade(glaze[i], .8f));
    }
    for (int i = 0; i < 3; i++) {
        float z = s->z + .9f * (i - 1);
        limb((V){x + .3f, 5.2f, z}, (V){x + .34f, 1.2f, z}, .035f, .035f, 4, 0xe3cfa2);
        taper(x + .34f, .95f, z, .05f, .1f, .32f, 6, 0xd8553f);
    }
}
static void lightRail(void) {
    const Site *s = sites + WATER_WALL;
    box3(13.85f, .9f, s->z, .1f, 4.3f, 2.1f, 0x9a8f8d);
    for (int i = 0; i < 9; i++)
        box3(13.73f, 1.2f + .42f * i, s->z, .02f, .06f, 1.5f - .1f * (i * 5 % 4), 0x5f5963);
    limb((V){9.4f, 4.7f, s->z + 1.6f}, (V){13.6f, 4.7f, s->z + 1.6f}, .06f, .06f, 5, BRASS);
    box3(12.4f, 0, s->z - 1.7f, .5f, .8f, .34f, BEAM);
    wheel((V){12.4f, 1.1f, s->z - 1.7f}, .36f, .06f, 9, BRASS);
}
static void apse(void) {
    dais(0, .012f, 15.2f, 4.6f, .5f, 16, RIB);
    // The pipe from the palace ends in a horn wide enough to sleep in.
    const Site *s = sites + PALACE_PIPE;
    limb((V){12.6f, 9, 15.8f}, (V){12.2f, 2.6f, 15.4f}, .32f, .34f, 9, BRASS);
    limb((V){12.2f, 2.6f, 15.4f}, (V){10.6f, 1.55f, 13.9f}, .34f, .42f, 9, BRASS);
    limb((V){10.6f, 1.55f, 13.9f}, (V){10.1f, 1.5f, 13.4f}, .42f, .86f, 9, 0xdba65a);
    for (int i = 0; i < 3; i++)
        limb((V){12.52f - .1f * i, 7.6f - 1.7f * i, 15.7f}, (V){12.5f - .1f * i, 7.4f - 1.7f * i, 15.69f},
             .4f, .4f, 9, 0x8a5a36);
    (void)s;
    s = sites + BREATH_GRATE;
    dais(s->x - .9f, .012f, s->z + .9f, 1.35f, .16f, 12, DAMP);
    for (int i = -3; i <= 3; i++)
        box3(s->x - .9f + .3f * i, .17f, s->z + .9f, .05f, .07f, sqrtf(1.4f - .09f * i * i), 0x34384c);
}
void choirHall(void) {
    paving();
    shell();
    balconies();
    steps();
    for (int i = LOW_LOCK; i <= HIGH_LOCK; i++)
        lockPost(i);
    ropeRack();
    lightRail();
    oarStand();
    cryptDoor();
    apse();
}
// One slow breath. The whole room keeps time with it.
static float breath(float t) {
    return .5f - .5f * cosf(t * 2 * PI / 9);
}
static void water(const Game *g, float t) {
    float level = -.52f + .2f * breath(t);
    for (int c = 0; c < CHANNELS; c++) {
        float z = channels[c];
#if defined(__APPLE__)
        int sheet = nv;
#endif
        for (int i = 0; i < 14; i++)
            for (int j = 0; j < 2; j++) {
                float x = -14 + 2 * i, a = z - 1.3f + 1.3f * j;
                float lift = .03f * sinf(t * 1.3f + i * .9f + j * 2 + c);
                quad((V){x, level + lift, a}, (V){x + 2, level + lift, a},
                     (V){x + 2, level - lift, a + 1.3f}, (V){x, level - lift, a + 1.3f},
                     shade(0x2c8a86, .84f + .06f * ((i + 2 * j + c) % 4)));
            }
#if defined(__APPLE__)
        appleWater(sheet);
#endif
        int first = nv;
        for (int i = 0; i < 7; i++) {
            float x = -12.6f + 4.1f * i + .5f * sinf(t * .35f + i + c);
            box3(x, level + .045f, z + .7f * sinf(i * 2.1f + c + t * .2f), .5f, .008f, .035f,
                 i % 2 ? 0xa8f0dc : 0xf5d98a);
        }
        aglow(first);
        if (!(g->p.choir & (FIRST_LOCK << c)))
            continue;
        // A raft, exactly as wide as the channel, level with both sides.
        for (int i = 0; i < 6; i++)
            box3(-1.75f + .7f * i, -.16f, z, .33f, .17f, 1.34f, i % 2 ? 0x9a6546 : 0xb07a52);
        for (int k = -1; k <= 1; k += 2) {
            box3(0, .012f, z + .8f * k, 2.1f, .045f, .09f, 0x6d4336);
            limb((V){2.2f * k, -.3f, z - 1.1f}, (V){2.2f * k, .74f, z - 1.1f}, .07f, .06f, 5, 0x6d4336);
            limb((V){2.2f * k, -.3f, z + 1.1f}, (V){2.2f * k, .74f, z + 1.1f}, .07f, .06f, 5, 0x6d4336);
            limb((V){2.2f * k, .68f, z - 1.1f}, (V){2.2f * k, .68f, z + 1.1f}, .035f, .035f, 4, 0xe3cfa2);
        }
    }
}
// Something between a river bank and a grandfather. Seated, it still has to
// bend to see who came in. It holds a very small cup very carefully.
// Slow at both ends, like anything that large.
static float ease(float u) {
    u = clamp(u, 0, 1);
    return u * u * (3 - 2 * u);
}
static V blend(V a, V b, float u) {
    return (V){a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u, a.z + (b.z - a.z) * u};
}
static void oar(V hand, V tip) {
    V d = blend(hand, tip, -.28f), pad = blend(hand, tip, .74f), end = blend(hand, tip, 1.06f);
    limb(d, tip, .075f, .075f, 6, 0xb87b46);
    limb(pad, end, .2f, .27f, 7, 0xe5d5b0); // An old pillow, tied on with wool.
    limb(blend(hand, tip, .8f), blend(hand, tip, .83f), .25f, .25f, 7, 0xd8553f);
}
// One arm for the oar. The other never puts down the cup.
static void oarPose(const Game *g, V *elbow, V *hand) {
    static const V rest = {-1.5f, 1.9f, -1.5f}, restTip = {-2.1f, 4.9f, -1.7f};
    static const V lift[] = {{-2.5f, 3, -1}, {-.6f, 4.3f, -1.5f}, {.1f, 3.2f, -1.9f}};
    static const V liftTip[] = {{-5.1f, 4.4f, -2}, {-.2f, 7.1f, -.7f}, {2.9f, 4.7f, -2.1f}};
    static const V land[] = {{-1.6f, 2.1f, -1.9f}, {-.7f, 2.9f, -2}, {.3f, 2.2f, -2}};
    static const V landTip[] = {{-.8f, 1.7f, -4.5f}, {0, 2.35f, -4.6f}, {.8f, 1.7f, -4.5f}};
    const OarBout *b = &g->oars;
    int k = oarSide(b->turn) + 1;
    float up = ease(b->swing), o[] = {0, .5f, 15.4f};
    V h = blend(rest, lift[k], up), tip = blend(restTip, liftTip[k], up);
    if (b->land) {
        float down = ease((OAR_LAND - b->land) / 9.f);
        float back = b->blocked ? .16f * sinf(clamp((OAR_LAND - b->land - 9) / 14.f, 0, 1) * PI) : 0;
        h = blend(h, land[k], down - back);
        tip = blend(tip, landTip[k], down - back);
    }
    h = (V){h.x + o[0], h.y + o[1], h.z + o[2]};
    tip = (V){tip.x + o[0], tip.y + o[1], tip.z + o[2]};
    oar(h, tip);
    *hand = h;
    *elbow = (V){(h.x - 2.4f) * .5f - .35f, (h.y + 2.5f) * .5f - .2f, (h.z + 15.3f) * .5f - .1f};
    // The traveler's own, lent for the afternoon.
    float side = b->land ? b->guard : 0, y = .02f * sinf(g->poseTime * DT * 2);
    if (b->land && side)
        oar((V){.62f * side, .75f, 10.85f}, (V){.74f * side, 2.35f, 10.95f});
    else if (b->land)
        oar((V){-.7f, 1.98f, 10.8f}, (V){.85f, 2.05f, 10.8f});
    else
        oar((V){-.45f, .8f + y, 10.85f}, (V){.55f, 1.72f + y, 10.95f});
}
static void riverWarden(const Game *g, float t) {
    float b = breath(t), x = 0, z = 15.4f, y = .5f;
    float turn = clamp(atan2f(g->p.x - x, z - g->p.z), -.5f, .5f);
    float hx = x + .34f * sinf(turn), hz = z - .62f, hy = y + 3.02f + .07f * b;
    // Coat of overlapping slates and river weed.
    taper(x, y, z, 1.92f, 1.62f + .05f * b, 1.5f, 11, RIVERCOAT);
    taper(x, y + 1.5f, z, 1.62f + .05f * b, 1.05f, 1.25f, 11, shade(RIVERCOAT, 1.12f));
    taper(x, y + 1.2f, z - .42f, 1.28f, .9f, 1.35f, 9, BELLY);
    for (int r = 0; r < 3; r++)
        for (int i = 0; i < 7; i++) {
            float a = -1.9f + i * .63f + r * .2f, w = 1.66f - .22f * r;
            float px = x + w * sinf(a), pz = z + .1f + w * cosf(a);
            taper(px, y + .55f + .62f * r, pz, .32f, .1f, .5f, 5, r % 2 ? 0x4d7187 : 0x5f8a80);
        }
    // Knees, and boots mended more often than they have been cleaned.
    for (int k = -1; k <= 1; k += 2) {
        limb((V){x + .9f * k, y + .62f, z - .5f}, (V){x + 1.02f * k, y + .72f, z - 1.75f}, .5f, .44f, 8,
             shade(RIVERCOAT, .84f));
        limb((V){x + 1.02f * k, y + .72f, z - 1.75f}, (V){x + 1.02f * k, .12f, z - 1.95f}, .42f, .36f, 8,
             shade(RIVERCOAT, .76f));
        box3(x + 1.02f * k, .0f, z - 2.2f, .42f, .4f, .58f, 0x5b3f3a);
        box3(x + 1.02f * k, .22f, z - 2.79f, .16f, .12f, .02f, k > 0 ? WICKLIGHT : 0x7fc9b8);
    }
    // Arms. The left rests on a knee and the right minds the cup.
    V ls = {x - 1.3f, y + 2.25f, z - .1f}, le = {x - 1.75f, y + 1.4f, z - .8f};
    V lh = {x - 1.12f, y + 1.2f, z - 1.55f};
    V rs = {x + 1.3f, y + 2.25f, z - .1f}, re = {x + 1.82f, y + 1.36f, z - .85f};
    V rh = {x + .84f, y + 1.72f + .05f * b, z - 1.42f};
    bool bout = g->page == OAR_BOUT;
    if (bout)
        oarPose(g, &le, &lh);
    limb(ls, le, .42f, .34f, 8, shade(RIVERCOAT, 1.08f));
    limb(le, lh, .33f, .25f, 8, RIVERSKIN);
    limb(rs, re, .42f, .34f, 8, shade(RIVERCOAT, 1.08f));
    limb(re, rh, .33f, .22f, 8, RIVERSKIN);
    taper(lh.x, lh.y - .2f, lh.z, .27f, .32f, .4f, 8, RIVERSKIN);
    for (int i = 0; i < 4 && !bout; i++)
        limb((V){lh.x - .24f + .16f * i, lh.y, lh.z - .14f}, (V){lh.x - .26f + .17f * i, lh.y - .24f, lh.z - .42f},
             .085f, .07f, 5, BELLY);
    // Finger and thumb.
    limb(rh, (V){rh.x - .3f, rh.y + .12f, rh.z - .22f}, .12f, .08f, 6, BELLY);
    limb(rh, (V){rh.x - .3f, rh.y - .08f, rh.z - .16f}, .12f, .08f, 6, BELLY);
    taper(rh.x - .38f, rh.y - .03f, rh.z - .22f, .06f, .09f, .14f, 8, 0x6fc4ff);
    taper(rh.x - .38f, rh.y + .11f, rh.z - .22f, .075f, .075f, .012f, 8, 0x8a5a36);
    // A broad kind head, whiskers like a catfish and a beard of reeds.
    taper(x, y + 2.6f, z - .25f, .72f, .62f, .45f, 9, RIVERSKIN);
    taper(hx, hy, hz, .82f, .98f, .52f, 10, RIVERSKIN);
    taper(hx, hy + .52f, hz, .98f, .62f, .62f, 10, RIVERSKIN);
    taper(hx, hy + 1.14f, hz, .62f, .12f, .2f, 10, shade(RIVERSKIN, .9f));
    float s = sinf(turn), c = cosf(turn);
    for (int i = 0; i < 9; i++) {
        float a = -1.15f + .29f * i, fx = hx + .86f * sinf(a + turn), fz = hz - .8f * cosf(a + turn);
        limb((V){fx, hy + .16f, fz}, (V){fx + .06f * sinf(t * .8f + i), hy - .75f - .22f * cosf(a * 1.3f), fz - .1f},
             .1f, .02f, 4, i % 2 ? SEDGEGRASS : 0x8fa65d);
    }
    for (int k = -1; k <= 1; k += 2) {
        float fx = hx + .42f * k * c + .86f * s, fz = hz - .86f * c + .42f * k * s;
        bool blink = fmodf(t, 5.3f) < .14f;
        taper(fx, hy + .5f, fz, .17f, .17f, .28f, 8, shade(RIVERSKIN, .82f));
        int first = nv;
        box3(fx + .1f * s, hy + (blink ? .62f : .54f), fz - .14f * c, .11f, blink ? .03f : .2f, .05f, WICKLIGHT);
        aglow(first);
        if (!blink)
            box3(fx + .14f * s, hy + .58f, fz - .2f * c, .045f, .12f, .02f, 0x2a2438);
        limb((V){fx - .08f * k, hy + .86f, fz - .02f}, (V){fx + .22f * k, hy + .8f, fz + .03f}, .07f, .04f, 4, SEDGEGRASS);
        V lip = {hx + .5f * k, hy + .24f, hz - .74f};
        limb(lip, (V){lip.x + .62f * k, lip.y - .12f + .05f * sinf(t + k), lip.z - .2f}, .05f, .015f, 4, BELLY);
    }
    // A smile, and the smallest hat in the building.
    for (int i = -2; i <= 2; i++)
        box3(hx + .13f * i + .95f * s, hy + .2f + .022f * i * i, hz - .93f * c, .07f, .035f, .03f, 0x3d5551);
    taper(hx + .1f, hy + 1.3f, hz, .36f, .36f, .04f, 9, 0xd8a94f);
    taper(hx + .1f, hy + 1.34f, hz, .21f, .18f, .2f, 9, 0xe5bd66);
    box3(hx + .1f, hy + 1.35f, hz, .215f, .05f, .215f, 0xd8553f);
}
void choirScene(const Game *g) {
    float t = g->poseTime * DT;
    water(g, t);
    int first = nv;
    for (int i = 0; i < COUNT(columns); i++)
        for (int k = -1; k <= 1; k += 2)
            for (int n = 0; n < 3; n++) {
                float a = n * 2.094f + .5f, x = 6.1f * k + .78f * sinf(a), z = columns[i] + .78f * cosf(a);
                taper(x, 3.2f, z, .1f, .08f, .2f, 6, 0xf4ead0);
                taper(x, 3.4f, z, .055f, .005f, .19f + .02f * sinf(t * 7 + n + i), 5, WICKLIGHT);
            }
    // A big lamp above each platform, clear of the camera.
    for (int i = 0; i < 4; i++) {
        float z = -12.4f + 8.2f * i, sway = .04f * sinf(t * .7f + i);
        limb((V){0, 12.4f, z}, (V){sway, 7.5f, z}, .025f, .025f, 4, BRASS);
        taper(sway, 6.8f, z, .32f, .38f, .62f, 8, WICKLIGHT);
#if defined(__APPLE__)
        dfFXLight(sway,6.73f,z,10.8f,WICKLIGHT,1.38f);
        dfFXFlare(sway,6.73f,z,1.16f,WICKLIGHT,.43f);
#endif
        taper(sway, 7.42f, z, .46f, .1f, .26f, 8, 0xb87b46);
    }
    aglow(first);
#if defined(DF_IOS_PORT)
    if (dfDrawWarden(g,renderPose(g)*DT)) return;
#endif
    riverWarden(g, t);
}
