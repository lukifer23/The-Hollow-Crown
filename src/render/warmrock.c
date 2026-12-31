#include "animal.h"
#if defined(__APPLE__)
#include "DFNest.h"
#endif
#include "warmview.h"
#include "callroom.h"
#include "dungeon.h"
#include "expression.h"
#include "interface.h"
#include "rig.h"
#include "thicket.h"

// Warm Rock. A round valley that's as warm as toast, and everybody who only
// stopped for the evening. The rules are in src/game/warmrock.c.
enum {
    SANDY = 0xe9b27a, SANDLIT = 0xf6cc94, SANDDIM = 0xd09a68, ROCKY = 0xb4735a, ROCKLIT = 0xd08c68, ROCKDIM = 0x8c5650, MOSSY = 0x9dbb5e, MOSSLIT = 0xbdd273, WATERY = 0x58bfc4, WATERLIT = 0x9ae6df, STRAWY = 0xe8c26c,
    STRAWDIM = 0xc99a4c, BLUSHY = 0xff9d7a, EMBERY = 0xff8a3c, SLATEY = 0x3d4356, CHALKY = 0xf2f0e4, WOODY = 0x8a5a3c, WOODLIT = 0xb8804f, EVENING = 0x6a4f7e, EVENDIM = 0x574372, PAPERY = 0xfbf1d6, INKDARK = 0x2a2036
};
// HIDE, RIDGE, BELLY, CREST, SAFFRON, MEMBRANE. The same colors as the keepsakes
static const Color dragonCoats[POST_DRAGONS][6] = {
    {0xe0a53c, 0x9a6426, 0xfff0c0, 0xfff6de, 0xffd257, 0xc9683a},  // Parcel, and a small brass bell
    {0x4a4358, 0x2c2738, 0xd98a5e, 0xf3d9a8, 0xff8a3c, 0x8f3f3c},  // Nan Scorch. Coal, and a bit of ember
    {0x7fc4ec, 0x4b86b8, 0xf4f8ea, 0xfff3cf, 0xffc868, 0x5a9fd0},  // Eggshell blue
    {0xd9543f, 0x98342f, 0xffd9a8, 0xffe9c4, 0xffb23c, 0xe98a3a},  // A leaf in October
    {0xc3cad9, 0x7f889f, 0xf7f3ec, 0xffffff, 0xf2c662, 0x98a4c2},  // Silver buttons
    {0xbfe6f0, 0x79b3cc, 0xffffff, 0xf2fbff, 0xd6c4f2, 0x9fd0e6}}; // Frosted glass
static const Color littles[LITTLES][6] = {
    {0xf07a4a, 0xb04a36, 0xffe0a4, 0xfff0c8, 0xffd257, 0xd94f3f},  // Hiccup
    {0xf2cf58, 0x3f78b8, 0xfff6d2, 0xffffff, 0x5aa0dc, 0x4f8fd0},  // Smudge
    {0xa88bd0, 0x6e5a9e, 0xf3e4f7, 0xfff0d0, 0xffb8c8, 0x8a6cba}}; // Doze

const Color *postCoat(int i) {
    return dragonCoats[i];
}
#define CUSHIONED .21f // How far up a cushion you sit
static float speck(int i) {
    const float v = sinf(i * 37.91f + 5.7f) * 43758.547f;
    return v - floorf(v);
}
static void disc(float x, float y, float z, float wide, float deep, int n, Color c) {
    for (int i = 0; i < n; i++) {
        const float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
        tri((V){x, y, z}, (V){x + wide * sinf(a), y, z + deep * cosf(a)}, (V){x + wide * sinf(b), y, z + deep * cosf(b)}, c);
    }
}
// ---- What stands still
static void warmBowl(void) { // Sand in the middle, moss toward the edge, and then up
    enum { SIDES = 40 };
    static const float out[] = {0, .34f, .62f, .86f, 1.04f};
    static const Color ring[] = {SANDLIT, SANDY, SANDY, MOSSLIT};
    for (int k = 0; k < 4; k++)
        for (int i = 0; i < SIDES; i++) {
            const float a = 2 * PI * i / SIDES, b = 2 * PI * (i + 1) / SIDES;
            const V p[4] = {{WARM_WIDE * out[k] * sinf(a), 0, WARM_DEEP * out[k] * cosf(a)}, {WARM_WIDE * out[k + 1] * sinf(a), 0, WARM_DEEP * out[k + 1] * cosf(a)}, {WARM_WIDE * out[k + 1] * sinf(b), 0, WARM_DEEP * out[k + 1] * cosf(b)}, {WARM_WIDE * out[k] * sinf(b), 0, WARM_DEEP * out[k] * cosf(b)}};
            quad(p[0], p[1], p[2], p[3], shade(ring[k], .94f + .1f * speck(i + 50 * k)));
        }
    for (int i = 0; i < SIDES; i++) { // The rim, with a gap to the north and a gap to the south
        const float a = 2 * PI * i / SIDES, b = 2 * PI * (i + 1) / SIDES, open = fmaxf(fabsf(cosf((a + b) / 2)) - .93f, 0) / .07f;
        const float h = (3.4f + 2.2f * speck(i + 9)) * (1 - open), h2 = (3.4f + 2.2f * speck((i + 1) % SIDES + 9)) * (1 - fmaxf(fabsf(cosf(b + PI / SIDES)) - .93f, 0) / .07f);
        const float u = 1.03f, v = 1.2f;
        const V low = {WARM_WIDE * u * sinf(a), 0, WARM_DEEP * u * cosf(a)}, low2 = {WARM_WIDE * u * sinf(b), 0, WARM_DEEP * u * cosf(b)};
        const V top = {WARM_WIDE * v * sinf(a), h, WARM_DEEP * v * cosf(a)}, top2 = {WARM_WIDE * v * sinf(b), h2, WARM_DEEP * v * cosf(b)};
        const V mid = {(low.x + top.x) / 2, .56f * h, (low.z + top.z) / 2}, mid2 = {(low2.x + top2.x) / 2, .56f * h2, (low2.z + top2.z) / 2};
        quad(low2, low, mid, mid2, shade(ROCKDIM, .95f + .12f * speck(i + 77)));
        quad(mid2, mid, top, top2, shade(i % 3 ? ROCKY : ROCKLIT, .95f + .12f * speck(i + 99)));
        if (!open && i % 2)
            taper(top.x, h - .5f, top.z, 1.3f + speck(i), .5f, 1.5f + 1.4f * speck(i + 31), 6, i % 4 == 1 ? ROCKLIT : ROCKY);
    }
    disc(0, -.03f, 23, 4.4f, 3.4f, 14, SANDDIM); // The edge, where you can see out
    disc(0, -.03f, -23, 4.4f, 3.4f, 14, SANDDIM);
}
static void farAway(void) {
    for (int i = 0; i < 26; i++) {
        const float a = i * 2 * PI / 26, r = 82, high = 5 + 9 * speck(i + 300);
        taper(r * sinf(a), -8, r * cosf(a), 11, .5f, 8 + high, 5, i % 2 ? EVENING : EVENDIM);
    }
    for (int k = 0; k < 46; k++) { // Cloud, filling up the valleys
        const float a = k * 2.39996f, r = 34 + 36 * speck(k + 10), s = 4 + 4 * speck(k + 60);
        taper(r * sinf(a), -7 - 2 * speck(k + 90), r * cosf(a), s, .3f * s, 2, 8, k % 3 ? 0xd9a0a8 : 0xf0bfae);
    }
}
static void floorStones(void) { // Laid by somebody with a very big, very careful foot
    disc(0, .008f, 1.5f, 8.4f, 11.4f, 30, 0xe08a4e);
    static const float apart = 1.5f;
    for (int j = -8; j <= 8; j++)
        for (int i = -6; i <= 6; i++) {
            const float x = apart * (i + .5f * (j & 1)), z = 1.5f + .866f * apart * j;
            if (hypotf(x / 7.7f, (z - 1.5f) / 10.7f) > 1)
                continue;
            const int k = 13 * (j + 8) + i + 6;
            const Color c = shade(k % 5 == 0 ? 0xdca070 : k % 3 ? SANDLIT : 0xf0c08a, .94f + .12f * speck(k + 640));
            V p[6];
            for (int n = 0; n < 6; n++) { // Six corners, and none of them quite where you'd think
                const float a = n * PI / 3 + .16f * (speck(6 * k + n) - .5f), r = .866f * (.86f + .09f * speck(6 * k + n + 900));
                p[n] = (V){x + r * sinf(a), .01f, z + r * cosf(a)};
            }
            for (int n = 0; n < 6; n++) { // Worn round at the edges, and up a bit in the middle
                static const float light[] = {1.05f, 1.02f, .95f, .89f, .93f, 1};
                const int m = (n + 1) % 6;
                const V a = {x + .78f * (p[n].x - x), .042f, z + .78f * (p[n].z - z)}, b = {x + .78f * (p[m].x - x), .042f, z + .78f * (p[m].z - z)};
                tri((V){x, .046f, z}, a, b, c);
                quad(a, p[n], p[m], b, shade(c, light[n]));
            }
        }
}
static void cave(float x, float z, float face, Color glow) { // Somewhere to sleep, with a curtain
    const float s = sinf(face), c = cosf(face);
#define AT(u, y, in) ((V){x + c * (u) + s * (in), y, z - s * (u) + c * (in)})
    for (int i = 0; i < 9; i++) {
        const float a = PI * i / 9, b = PI * (i + 1) / 9;
        quad(AT(1.7f * cosf(a), 2.6f * sinf(a), .02f), AT(1.7f * cosf(b), 2.6f * sinf(b), .02f), AT(0, 0, .02f), AT(0, 0, .02f), 0x4a2c3e);
        limb(AT(1.75f * cosf(a), 2.65f * sinf(a), .05f), AT(1.75f * cosf(b), 2.65f * sinf(b), .05f), .24f, .24f, 6, i % 2 ? ROCKLIT : SANDDIM);
    }
    for (int k = -1; k <= 1; k += 2) // Mind them
        quad(AT(1.55f * k, 1.1f, .12f), AT(1.55f * k, .1f, .12f), AT(.75f * k, .1f, .12f), AT(.45f * k, 2.2f, .12f), glow), quad(AT(.45f * k, 2.2f, .12f), AT(.75f * k, .1f, .12f), AT(1.55f * k, .1f, .12f), AT(1.55f * k, 1.1f, .12f), glow);
    ball(AT(0, 2.05f, .3f), .16f, 0xffe08a);
    limb(AT(0, 2.2f, .3f), AT(0, 2.7f, .1f), .02f, .02f, 4, WOODY);
#undef AT
}
static void comforts(void) { // Three hundred years of only stopping for the evening
    cave(-14.7f, 11.8f, 2.27f, 0xd9606a);
    cave(15.1f, -11.2f, -.93f, 0x5a9fd0);
    cave(-14.8f, -11.4f, .92f, 0xe0a53c);
    // A VERY long towel
    for (int s = 0; s < 2; s++)
        limb((V){s ? -12.2f : -7.6f, 0, s ? -10.2f : -12.4f}, (V){s ? -12.2f : -7.6f, 2.3f, s ? -10.2f : -12.4f}, .07f, .05f, 6, WOODY);
    limb((V){-7.6f, 2.2f, -12.4f}, (V){-12.2f, 2.2f, -10.2f}, .02f, .02f, 4, CHALKY);
    for (int i = 0; i < 10; i++) {
        const float u = .07f + .086f * i, v = u + .086f;
        const V a = {-7.6f - 4.6f * u, 2.22f, -12.4f + 2.2f * u}, b = {-7.6f - 4.6f * v, 2.22f, -12.4f + 2.2f * v};
        const V c = {b.x, .75f + .1f * (i % 2), b.z}, d = {a.x, .75f + .1f * ((i + 1) % 2), a.z};
        const Color k = i % 2 ? 0xfff3dc : 0x6fbcd0;
        quad(a, b, c, d, k);
        quad(d, c, b, a, k);
    }
    // Tea. There's always tea
    taper(-5.2f, 0, -13.6f, .62f, .7f, .5f, 9, SANDDIM);
    disc(-5.2f, .51f, -13.6f, .68f, .68f, 9, SANDLIT);
    taper(-5.35f, .5f, -13.6f, .22f, .16f, .28f, 9, 0x3f9a94);
    limb((V){-5.15f, .6f, -13.6f}, (V){-4.95f, .76f, -13.6f}, .04f, .025f, 5, 0x3f9a94);
    for (int i = 0; i < 3; i++)
        taper(-5.3f + .22f * i, .5f, -13.15f + .05f * i, .07f, .09f, .11f, 7, i % 2 ? 0xffc868 : 0xd9606a);
    // Buns, signed for
    taper(7.6f, 0, -14.3f, .55f, .6f, .62f, 8, WOODLIT);
    for (int i = 0; i < 7; i++)
        ball((V){7.6f + .28f * sinf(i * 1.05f) * (i < 6), .7f + .16f * (i == 6), -14.3f + .28f * cosf(i * 1.05f) * (i < 6)}, .15f, i % 2 ? 0xd99a52 : 0xe8b46a);
    // Slates, mostly sat on
    for (int i = 0; i < 6; i++)
        box3(-7.6f + .05f * (i % 3), .07f * i, 12.6f, .62f, .05f, .46f, i % 2 ? SLATEY : 0x4f576e);
    for (int i = 0; i < 9; i++) { // Mushrooms, for whoever likes their feet warm and their hat big
        const float a = i * 2.39996f + 1, x = (WARM_WIDE - 1.6f) * sinf(a), z = (WARM_DEEP - 1.6f) * cosf(a), h = .3f + .5f * speck(i + 700);
        if (fabsf(x) < 4.4f)
            continue;
        limb((V){x, 0, z}, (V){x, h, z}, .09f, .07f, 6, PAPERY);
        taper(x, h - .04f, z, .34f, .06f, .24f, 9, i % 2 ? 0xe07a5a : 0xb58ad0);
    }
}
static void pool(int k) {
    const WarmSpot *w = warmPools + k;
    disc(w->x, .2f, w->z, w->r - .2f, w->r - .2f, 20, k == 1 ? WATERLIT : WATERY);
    for (int i = 0; i < 15; i++) { // Round stones, polished by three hundred years of elbows
        const float a = i * 2 * PI / 15 + k, r = .32f + .1f * speck(i + 20 * k);
        ball((V){w->x + w->r * sinf(a), .1f, w->z + w->r * cosf(a)}, r, i % 3 ? ROCKLIT : SANDDIM);
    }
}
static void nest(int k) {
#if defined(__APPLE__)
    dfNestBasket(k);
#else
    const WarmSpot *n = warmNests + k;
    for (int i = 0; i < 13; i++) {
        const float a = i * 2 * PI / 13, b = a + .75f, y = .16f + .17f * (i % 3);
        limb((V){n->x + .86f * sinf(a), y, n->z + .86f * cosf(a)}, (V){n->x + .86f * sinf(b), y + .06f, n->z + .86f * cosf(b)}, .13f, .1f, 5, i % 2 ? STRAWY : STRAWDIM);
    }
    disc(n->x, .3f, n->z, .8f, .8f, 12, 0xf3d68f);
#endif
}
// A big fat one each. They've all been sat on for years
static void cushion(float x, float z, int k) {
    static const Color cloth[] = {0xd9606a, 0x5aa0dc, 0xb79ad8}, piping[] = {0xffd98a, 0xfff3dc, 0xffe0f0};
    const Color c = cloth[k];
    for (int i = 0; i < 14; i++) {
        const float a = i * 2 * PI / 14, b = a + 2 * PI / 14, light = .97f + .12f * sinf((a + b) / 2 + .8f);
        static const float side[][2] = {{.44f, .01f}, {.56f, .08f}, {.56f, .16f}, {.42f, .245f}, {0, CUSHIONED}};
        const Color face = i % 2 ? c : blend(c, piping[k], .3f); // In slices, like a cake
        for (int j = 0; j < 4; j++) {
            const V p = {x + side[j][0] * sinf(a), side[j][1], z + side[j][0] * cosf(a)}, q = {x + side[j][0] * sinf(b), side[j][1], z + side[j][0] * cosf(b)};
            const V u = {x + side[j + 1][0] * sinf(a), side[j + 1][1], z + side[j + 1][0] * cosf(a)}, v = {x + side[j + 1][0] * sinf(b), side[j + 1][1], z + side[j + 1][0] * cosf(b)};
            const Color ink = shade(face, light * (.72f + .1f * j));
            if (j == 1)
                limb((V){(p.x + u.x) / 2, .12f, (p.z + u.z) / 2}, (V){(q.x + v.x) / 2, .12f, (q.z + v.z) / 2}, .026f, .026f, 4, piping[k]);
            if (j == 3)
                tri(p, q, u, shade(face, light * 1.06f));
            else
                quad(u, p, q, v, ink);
        }
    }
    ball((V){x, CUSHIONED + .01f, z}, .055f, piping[k]);
    for (int i = 0; i < 4; i++) { // A tassel on every corner, except that it's round
        const float a = PI / 4 + i * PI / 2;
        const V knot = {x + .6f * sinf(a), .12f, z + .6f * cosf(a)};
        ball(knot, .045f, piping[k]);
        limb(knot, (V){x + .72f * sinf(a), .02f, z + .72f * cosf(a)}, .025f, .055f, 5, shade(c, 1.1f));
    }
}
void warmGround(void) {
    warmBowl();
    farAway();
    for (int k = 0; k < WARM_POOLS; k++)
        pool(k);
    for (int k = 0; k < WARM_NESTS; k++)
        nest(k);
    floorStones();
    comforts();
    // A flat rock to teach from, and a slate somebody's been sitting on
    taper(3.6f, 0, 12, 1.15f, 1, .55f, 9, ROCKLIT);
    for (int s = -1; s <= 1; s += 2)
        limb((V){3.6f + .85f * s, .5f, 12.4f}, (V){3.6f + .7f * s, 2.5f, 12.4f}, .06f, .05f, 5, WOODY);
    box3(3.6f, 1.25f, 12.35f, .95f, 1.05f, .05f, WOODLIT);
    box3(3.6f, 1.32f, 12.29f, .86f, .91f, .03f, SLATEY);
    static const float chalk[][4] = {{-.6f, 1.62f, -.1f, 1.95f}, {-.1f, 1.95f, .5f, 1.6f}, {-.1f, 1.95f, -.1f, 1.5f}, {-.1f, 1.5f, .1f, 1.42f}, {-.1f, 1.95f, -.16f, 2.08f}, {-.1f, 1.95f, -.02f, 2.08f}, {-.6f, 1.62f, -.35f, 1.6f}, {.5f, 1.6f, .24f, 1.6f}}; // A very good drawing of a dragon
    for (int i = 0; i < COUNT(chalk); i++)
        limb((V){3.6f + chalk[i][0], chalk[i][1], 12.23f}, (V){3.6f + chalk[i][2], chalk[i][3], 12.23f}, .018f, .018f, 4, CHALKY);
    for (int i = 0; i < LITTLES; i++) // Somewhere warm to sit
        cushion(warmLittles[i].x, warmLittles[i].z, i);
    // Somewhere to hang a satchel
    limb((V){2, 0, -16.4f}, (V){2, 1.8f, -16.4f}, .08f, .06f, 6, WOODY);
    limb((V){2, 1.7f, -16.4f}, (V){2.5f, 1.8f, -16.4f}, .05f, .04f, 5, WOODY);
    box3(2.42f, 1.1f, -16.4f, .26f, .4f, .12f, 0x3f6fa8);
    box3(2.42f, 1.3f, -16.53f, .27f, .2f, .02f, 0x32598a);
    for (int i = 0; i < 44; i++) { // Whatever likes warm feet
        const float a = i * 2.39996f, r = .8f + .13f * speck(i + 500), x = WARM_WIDE * r * sinf(a), z = WARM_DEEP * r * cosf(a), h = .3f + .3f * speck(i + 520);
        if (warmSolid(x, z, .3f, 0) || fabsf(x) < 3)
            continue;
        limb((V){x, 0, z}, (V){x + .06f, h, z}, .025f, .015f, 3, MOSSY);
        taper(x + .06f, h - .03f, z, .03f, .13f, .1f, 6, i % 3 ? BLUSHY : 0xffd257);
    }
}

// ---- Everybody else
float batherFacing(int kind) {
    return 1.35f - .35f * (kind - KIND_RUSTY);
}
static void bather(const Game *g, int i, float t) {
    const WarmTrip *w = &g->warm;
    const int k = i - 3, warmth = g->p.warm & POOLS_RIGHT ? poolLikes[k] : poolWarmth(w, k), off = warmth - poolLikes[k];
    const float shiver = off < 0 ? .03f * sinf(t * 31) : 0, up = off > 0 ? .28f + .05f * sinf(t * 7) : 0; // On tiptoe
    drake((V){warmDragons[i].x + shiver, -.82f + up + .025f * sinf(t * 1.3f + i), warmDragons[i].z}, batherFacing(i), t * .8f + 3 * i, 1.24f, 0, off ? .5f + .5f * sinf(t * 5) : 0, -1);
}
static void alongEdge(int i, float t) { // Along the edge, looking out
    Point ledge = warmLedge(i);
    drake((V){ledge.x, 0, ledge.z}, .05f * sinf(t * .5f + i) - .04f * ledge.x, t * .9f + 2 * i, 1.14f + .05f * (i % 3), 0, 0, -1);
}
static void pupil(const Game *g, int i, float t) {
    const WarmTrip *w = &g->warm;
    const bool lesson = g->page == CLASS_PAGE && w->copy >= 0;
    const int late = i == (w->move + w->class_) % LITTLES, does = !lesson ? 3 : late ? (w->copy + 1 + w->class_) % WARM_MOVES : w->copy; // There's always one
    const float x = warmLittles[i].x, z = warmLittles[i].z, u = lesson ? sinf(PI * clamp((46 - w->wait - 3 * i) / 36.f, 0, 1)) : 0;
    const float nod = i == 2 && !lesson ? .5f : 0;
    const float spin = does == 2 ? 2 * PI * clamp((46 - w->wait - 3 * i) / 32.f, 0, 1) : 0;
    drake((V){x, CUSHIONED + (does == 1 ? .12f * u : does == 3 && lesson ? -.09f * u : 0), z}, spin + .16f * (1 - i) + .06f * sinf(t + i), i == 2 ? t * .4f : t * 1.2f + i, (.44f + .02f * i) * (does == 0 ? 1 + .17f * u : 1), does == 1 ? .85f * u : 0, does == 0 ? u : nod * .2f, -1);
    contact(WARM_ROCK, x, z, .4f, .34f, 120);
}
static void egg(const Game *g, int k, float t) {
    static const Color shells[WARM_NESTS] = {0x9fd6ee, 0xf4b8a2, 0xf6d77e, 0xc9b4e6, 0xaedba0};
    const WarmTrip *w = &g->warm;
    const WarmSpot *n = warmNests + k;
    const bool cozy = g->p.warm & (unsigned)NEST_COZY << k, here = g->page == NEST_PAGE && w->egg == k;
#if defined(__APPLE__)
    if (!dfNestDetail(g,k,t,shells[k]))
#endif
    {
        const float roll = here && w->rolled ? .5f * sinf(w->rolled * .32f) : cozy ? .03f * sinf(t * .9f + k) : .1f * sinf(t * 1.9f + 2 * k) * (k == 4 ? 1.8f : 1);
        const V low = {n->x - .16f * sinf(roll), .42f, n->z}, high = {n->x + .3f * sinf(roll), .42f + .52f * cosf(roll), n->z};
        ball(low, .33f, shells[k]);
        limb(low, high, .325f, .15f, 11, shells[k]);
        ball(high, .15f, shells[k]);
        for (int i = 0; i < 6; i++) { // Freckles
            const float a = i * 2.1f + k, y = .35f + .09f * i, r = .3f - .022f * i;
            ball((V){n->x + r * sinf(a), y, n->z + r * cosf(a)}, .055f, shade(shells[k], .78f));
        }
    }
    if (!cozy)
        return;
    if (k == 0) { // Ting
        taper(n->x - .62f, .5f, n->z - .3f, .15f, .05f, .2f, 9, 0xf0b84a);
        ball((V){n->x - .62f, .5f, n->z - .3f}, .045f, 0xb07a2c);
    } else if (k == 1) {
        limb((V){n->x, .32f, n->z}, (V){n->x, .56f, n->z}, .5f, .38f, 13, 0xd9606a);
        limb((V){n->x, .56f, n->z}, (V){n->x, .6f, n->z}, .39f, .37f, 13, 0xfff0d8);
    } else if (k == 2)
        ball((V){n->x + .5f, .42f, n->z + .1f}, .24f, 0xe07a48);
    else if (k == 3) { // The one about the snail and the hat
        box3(n->x - .6f, .46f, n->z, .2f, .06f, .26f, 0x3f6fa8);
        box3(n->x - .6f, .52f, n->z, .18f, .02f, .24f, PAPERY);
    }
}
static void warmSteam(float x, float y, float z, float t, int seed, bool portrait) {
    for (int i = 0; i < 4; i++) {
        const float u = fmodf(t * .22f + i * .25f + .13f * seed, 1), a = i * 2.4f + seed;
        V at = {x + 1.1f * sinf(a) + .3f * u, y + 1.7f * u, z + 1.1f * cosf(a)};
        if (portrait) {
            // The close camera can come round either side of the pool.
            // Keep the steam rising past the wings, clear of both eyes.
            float side = (i & 1 ? 1 : -1) * (1.13f + .35f * u + .45f * (i / 2));
            float depth = i < 2 ? -.35f : .5f;
            at.x = x + side * cosf(yaw) + depth * sinf(yaw);
            at.z = z - side * sinf(yaw) + depth * cosf(yaw);
        }
        ball(at, .06f + .55f * u * (1 - u), 0xfff1e6);
    }
}
static void lookOut(const Game *g, float t) { // Nine of ours, a long way off
    const int first = nv, on = g->warm.look ? 1 + (420 - g->warm.look) / 40 : POST_LAMPS;
    for (int i = 0; i < on && i < POST_LAMPS; i++) {
        const float x = -5.4f + 1.35f * i, y = 4.7f + .7f * sinf(i * .6f + 1), r = (.42f + .03f * sinf(t * 3 + i)) * (g->warm.look && i == on - 1 ? 1.5f : 1);
        ball((V){x, y, 38}, r, 0xffd97a);
        ball((V){x, y, 38 - .5f * r}, .8f * r, 0xfff3c4);
    }
    aglow(first);
}
void warmScene(const Game *g) {
    const Save *p = &g->p;
    const float t = renderPose(g) * DT;
    const bool away = warmAway(p) || g->warm.look;
    bellwingGrown(true);
    for (int i = 0; i < POST_DRAGONS; i++) {
        if (i && kindPlace(p, i) != WARM_ROCK) // Gone to see somebody
            continue;
        if (i == KIND_BLUEBELL && p->kinds) {
            kindMinder(g, t);
            bellwingGrown(true);
            continue;
        }
        if (dist(warmDragons[i].x - eye.x, warmDragons[i].z - eye.z) > 48)
            continue;
        drakeCoat(dragonCoats[i]);
        if (away && (i || g->warm.look))
            alongEdge(i, t);
        else if (i >= 3)
            bather(g, i, t);
        else {
            static const float facing[3] = {-.95f, 2.75f, -2.2f};
            const bool speaks = g->page == TALK && g->dialog == (i ? SCORCH : PARCEL) && i < 2;
            drake((V){warmDragons[i].x, 0, warmDragons[i].z}, speaks ? atan2f(eye.x - warmDragons[i].x, eye.z - warmDragons[i].z) + .22f : facing[i] + .05f * sinf(t * .4f), t * .8f + 4 * i, i == 1 ? 1.22f : 1.3f, 0, speaks ? .5f + .5f * sinf(t * 9) : 0, -1);
            contact(WARM_ROCK, warmDragons[i].x, warmDragons[i].z, 1.3f, 1.1f, 140);
        }
        stats.actors++;
    }
    bellwingGrown(false);
    for (int i = 0; i < LITTLES; i++) {
        drakeCoat(littles[i]);
        const WarmSpot *n = warmNests + 4;
        if (away)
            drake((V){-2.6f + 2.6f * i, 0, 18.7f}, .1f * (i - 1), t * 1.3f + i, .46f, 0, 0, -1);
        else if (i == 2 && g->page == TALK && g->dialog == NEST_EGG + 4) // Only for a minute
            restingFriend((V){n->x - .3f, .3f, n->z - .35f}, .6f, t, .42f, BELLWING, -1);
        else
            pupil(g, i, t);
    }
    drakeCoat(NULL);
    bellwingGrown(cinderGrown(p));
    for (int k = 0; k < WARM_NESTS; k++)
        egg(g, k, t);
    for (int k = 0; k < WARM_POOLS; k++) {
        const WarmSpot *w = warmPools + k;
        warmSteam(w->x, .4f, w->z, t, k, g->page == TALK && g->dialog == KIND_HOME + k);
        taper(w->x + w->r + .42f, 0, w->z, .07f, .06f, .72f, 6, 0xb07a2c); // The tap
        limb((V){w->x + w->r + .42f, .68f, w->z}, (V){w->x + w->r - .05f, .62f, w->z}, .055f, .05f, 6, 0xf0b84a);
        const float a = g->warm.tap[k] * 2 * PI / 3 + (p->warm & POOLS_RIGHT ? 1 : 0);
        for (int s = -1; s <= 1; s += 2)
            limb((V){w->x + w->r + .42f, .78f, w->z}, (V){w->x + w->r + .42f + .17f * s * sinf(a), .78f, w->z + .17f * s * cosf(a)}, .03f, .03f, 5, 0xd9503f);
    }
    if (p->warm & READ_REPLY)
        lookOut(g, t);
    for (int i = 0; i < 3; i++) // Where it's warmest
        glowPool(WARM_ROCK, -3.4f + 3.4f * i, -4 + 5.5f * (i % 2), 4.2f, 46, 0xffb070);
    // Same close-up rule as the traveler. Cinder still follows in the
    // world, but her wing needn't pass between the lens and the speaker.
    if (g->page != TALK || g->dialog < KIND_HOME || g->dialog >= KIND_PICTURE) {
        hillCinder(g, t);
        stats.actors++;
    }
}
// They've come to fetch it themselves, and they're being very careful of the paving
void warmFerry(const Game *g) {
    if (!(g->p.warm & GOT_REPLY))
        return;
    const float t = renderPose(g) * DT;
    bellwingGrown(true);
    drakeCoat(dragonCoats[0]);
    drake((V){.4f, 0, 34.9f}, PI + .1f * sinf(t * .5f), t * .8f, 1.3f, 0, 0, -1);
    drakeCoat(NULL);
    bellwingGrown(cinderGrown(&g->p));
    stats.actors++;
}

// ---- Two pages
void classPanel(const Game *g) {
    const WarmTrip *w = &g->warm;
    static const char *const keys[WARM_MOVES] = {"Up", "Left", "Right", "Down"};
    panel(16, 12, 440, 54);
    label(32, 22, 1, GOLD, "Lesson %d. %s", w->class_ + 1, classNames[w->class_]);
    int n = 0;
    while (n < LONGEST_CLASS && classMoves[w->class_][n] >= 0)
        n++;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        static const int move[]={UP,LEFT,RIGHT,DOWN};
        touchButton(472,10,152,60,"Later",B);
        for (int i=0;i<n;++i) {
            int x=320-60*n+120*i;
            bool done=i<w->move, next=i==w->move && !w->wait;
            touchBox(x+2,306,116,46,9,next?GOLD:INK,239);
            drawText(-x-60,317,0,done?TEAL:next?INK:MUTED,moveNames[classMoves[w->class_][i]],106);
        }
        touchBox(16,358,608,42,8,INK,234);
        label(-320,367,0,CREAM,"%s",w->wait ? "And now everybody else!" : "Tap the next move to show them how.");
        for (int i=0;i<WARM_MOVES;++i) {
            int x=16+i*154;
            if (w->wait) {
                touchBox(x,406,146,60,9,i==w->copy?SELECTED:INK,220);
                label(-x-73,424,0,i==w->copy?GOLD:MUTED,"%s",moveNames[i]);
            } else touchButton(x,406,146,60,moveNames[i],move[i]);
        }
        return;
    }
#endif
    for (int i = 0; i < n; i++) {
        const int x = 320 - 60 * n + 120 * i, m = classMoves[w->class_][i];
        const bool now = i == w->move && !w->wait, done = i < w->move;
        panel(x + 2, 352, 116, 58);
        if (now)
            rect(x + 6, 356, 108, 50, 0x3f5f90, 255);
        label(-(2 * x + 120) / 2, 360, 0, done ? TEAL : now ? GOLD : MUTED, "%s", moveNames[m]);
        label(-(2 * x + 120) / 2, 384, 0, done ? TEAL : now ? CREAM : MUTED, "%s", done ? "Done" : keys[m]);
    }
    panel(16, 420, 608, 48);
    label(-320, 434, 0, CREAM, "%s", w->wait ? "And now everybody else!" : "Do what's on the card, and they'll copy you.       B   Later");
}
void nestPanel(const Game *g) {
    static const int looks[WARM_NESTS] = {I_BELL, I_HEART, I_SPARK, I_BOOK, I_PEOPLE};
    const WarmTrip *w = &g->warm;
    const int dx = w->rolled ? (int)(6 * sinf(w->rolled * .9f)) : 0;
    panel(16, 12, 440, 54);
    label(32, 22, 1, GOLD, "What would it like?");
#if defined(__APPLE__)
    if (TOUCH_UI) {
        panel(16,273,608,68);
        paragraph(w->rolled ? "It rolls over. Not that one. It isn't cross, it's an egg." :
                  warmEggs[w->egg].listens,32,282,576,CREAM);
        for (int i=0;i<WARM_NESTS;++i) {
            int x=16+123*i;
            bool on=i==w->choice;
            touchBox(x,346,116,60,9,on?GOLD:0x486780,250);
            touchBox(x+2,348,112,56,8,on?SELECTED:INK,247);
            icon(x+39+(on?dx:0),357,38,looks[i],on?GOLD:CREAM);
            char name[80];
            snprintf(name,sizeof name,"%s%s",warmEggs[i].likes,on?", selected":"");
            touchCell(x,346,116,60,TOUCH_NEST,i,0);
            touchName(name);
        }
        touchBox(16,412,306,60,9,INK,240);
        drawText(-169,430,0,GOLD,warmEggs[w->choice].likes,286);
        touchButton(330,412,144,60,"Give",A);
        touchButton(480,412,144,60,"Later",B);
        return;
    }
#endif
    panel(16, 304, 608, 62);
    paragraph(w->rolled ? "It rolls over. Not that one. It isn't cross, it's an egg." : warmEggs[w->egg].listens, 32, 314, 576, CREAM);
    for (int i = 0; i < WARM_NESTS; i++) {
        const int x = 70 + 100 * i;
        panel(x + 4, 372, 92, 56);
        if (i == w->choice)
            rect(x + 8, 376, 84, 48, 0x3f5f90, 255);
        icon(x + 34 + (i == w->choice ? dx : 0), 384, 32, looks[i], i == w->choice ? GOLD : CREAM);
    }
    panel(16, 434, 608, 40);
    label(-320, 444, 0, GOLD, "%s       Left / Right   Look     A   Give     B   Later", warmEggs[w->choice].likes);
}

bool warmCamera(const Game *g) {
    if (g->p.area != WARM_ROCK)
        return false;
    static const struct {
        short site;
        V from, at;
        float up;
    } shots[] = {{PARCEL, {1.3f, 2.8f, -12.3f}, {4.3f, 2.25f, -14.2f}, .16f}, {SCORCH, {-4.2f, 2.7f, 7.5f}, {-3.4f, 2.1f, 10.8f}, .16f}, {LITTLE_ONES, {.7f, 1.6f, 10.3f}, {0, .45f, 6.8f}, .16f}, {WARM_EDGE, {0, 3.4f, 10.6f}, {0, 3.1f, 60}, .1f}};
    V a, b;
    float up = 0;
    if (g->page == CLASS_PAGE)
        a = (V){.2f, 1.75f, 10.4f}, b = (V){0, .3f, 6.6f};
    else if (g->page == NEST_PAGE || (g->page == TALK && g->dialog >= NEST_EGG && g->dialog < NEST_EGG + WARM_NESTS)) {
        const WarmSpot *n = warmNests + (g->page == TALK ? g->dialog - NEST_EGG : g->warm.egg);
        const float far = dist(n->x, n->z);
        a = (V){n->x - 2.3f * n->x / far, 1.7f, n->z - 2.3f * n->z / far}, b = (V){n->x, .42f, n->z};
        up = .16f;
    } else {
        int i = 0;
        while (i < COUNT(shots) && !(g->page == TALK && g->dialog == shots[i].site))
            i++;
        if (i == COUNT(shots))
            return false;
        a = shots[i].from, b = shots[i].at, up = shots[i].up;
    }
    eye = a;
    yaw = atan2f(b.x - a.x, b.z - a.z);
    pitch = atan2f(a.y - b.y, dist(b.x - a.x, b.z - a.z)) + up;
    return true;
}
