#include "dungeon.h"
#include "interface.h"
#include "joinery.h"
#include "rig.h"
#include "thicket.h"

// The Treasure Cellar, everything in it, and the forty-eight places around the
// kingdom where all of that was until you came along.
enum {
    VAULTBLUE = 0x2c3a70,
    RIBGOLD = 0xe2b055,
    MARBLE = 0xf3e7d2,
    ROSEMARBLE = 0xd9a08c,
    PLUM = 0x6a2f5a,
    CRIMSON = 0xb03048,
    GILDED = 0xf2c050,
    DEEPGOLD = 0xb8833a,
    LAPIS = 0x3c5fa8,
    EMERALD = 0x3f9a7c,
    MOLEFUR = 0x5c5470,
    SNOUT = 0xf2a6a8
};
static const Color chalk[] = {0xfff6e4, 0xff8fb4, 0x7fd8e8, 0xffd05a};
static const Color sockInk[SET_SIZE][2] = {{0xffd25a, 0xf08a4a}, {0x7fb8e0, 0xfff6e4}, {0x4f9ab0, 0xbfe9f0}, {0xe05a5a, 0xffffff}, {0x6fae4f, 0xd8e87a}, {0xf07a3a, 0xffe08a}, {0x9a9ab8, 0xd8d8ea}, {0x7a3f8a, 0xffd25a}};
static const Color stoneInk[SET_SIZE][2] = {{0xffd98a, 0xe86a5a}, {0xf4a0a8, 0x8a4a6a}, {0x8fcf86, 0x3f7a4a}, {0xd8d0f0, 0x5a5490}, {0xe8a86a, 0x6a3f2f}, {0xff9a7a, 0xc43f3a}, {0x7fc4e8, 0x2f5f9a}, {0xfff0c0, 0xe0a030}};
static const Color bellInk[SET_SIZE] = {0xd8a040, 0xffd86a, 0x8fb0a0, 0xe8e8f4, 0xc87848, 0xffc890, 0xe0b850, 0xbfeaf4};

static float noise(int i) {
    float x = sinf(i * 12.99f + 4.1f) * 4375.5f;
    return x - floorf(x);
}
static void ellipsoid(V m, float rx, float ry, Color c, int n) { // Lathe-turned, flat on the bottom
    taper(m.x, m.y, m.z, rx * .72f, rx, ry * .5f, n, shade(c, .9f));
    taper(m.x, m.y + ry * .5f, m.z, rx, rx * .7f, ry * .4f, n, c);
    taper(m.x, m.y + ry * .9f, m.z, rx * .7f, rx * .2f, ry * .22f, n, shade(c, 1.1f));
}
static void smallBell(V top, float s, Color c, float swing) {
    float s0 = sinf(swing), c0 = cosf(swing);
#define DROP(d, r) ((V){top.x + ((d) * s0 + (r) * c0) * s, top.y - ((d) * c0 - (r) * s0) * s, top.z})
    limb(DROP(0, 0), DROP(.12f, 0), .025f * s, .025f * s, 4, shade(c, .6f));
    limb(DROP(.1f, 0), DROP(.2f, 0), .05f * s, .13f * s, 8, shade(c, 1.12f));
    limb(DROP(.2f, 0), DROP(.42f, 0), .13f * s, .17f * s, 8, c);
    limb(DROP(.42f, 0), DROP(.52f, 0), .17f * s, .25f * s, 8, shade(c, .88f));
    limb(DROP(.48f, 0), DROP(.62f, .03f), .03f * s, .055f * s, 5, shade(c, .5f));
#undef DROP
}
static void sock(V top, float s, int who, float sway) { // Hanging by its cuff
    Color a = sockInk[who][0], b = sockInk[who][1];
    V m = {top.x, top.y, top.z + sway * .1f}, heel = {top.x, top.y - .4f * s, top.z + sway * .3f};
    limb(m, (V){m.x, m.y - .08f * s, m.z + sway * .05f}, .085f * s, .085f * s, 7, b);
    for (int i = 0; i < 3; i++) {
        float u = .08f + .11f * i, v = u + .11f;
        limb((V){top.x, top.y - u * s, top.z + sway * (.1f + .5f * u)}, (V){top.x, top.y - v * s, top.z + sway * (.1f + .5f * v)}, .075f * s, .078f * s, 7, i % 2 ? b : a);
    }
    limb(heel, (V){heel.x + .13f * s, heel.y - .05f * s, heel.z}, .085f * s, .075f * s, 7, a);
    limb((V){heel.x + .13f * s, heel.y - .05f * s, heel.z}, (V){heel.x + .23f * s, heel.y - .06f * s, heel.z}, .075f * s, .045f * s, 7, b);
    if (who == 3)
        taper(heel.x + .27f * s, heel.y - .11f * s, heel.z, .05f * s, .04f * s, .1f * s, 6, 0xffffff);
}
static void paintedStone(V m, float s, int who, float turn, float t) {
    Color a = stoneInk[who][0], b = stoneInk[who][1];
    Stand q = {m, sinf(turn), cosf(turn), s, 1};
    part(&q, (V){0, 0, 0}, (V){0, .14f, 0}, .2f, .24f, 9, shade(a, .86f));
    part(&q, (V){0, .14f, 0}, (V){0, .32f, 0}, .24f, .15f, 9, a);
    part(&q, (V){0, .32f, 0}, (V){0, .37f, 0}, .15f, .04f, 9, shade(a, 1.1f));
    bool blink = fmodf(t + who * 1.7f, 5) < .12f;
    for (int k = -1; k <= 1; k += 2) {
        if (blink || (who == 2 && k > 0))
            part(&q, (V){.04f * k, .22f, .225f}, (V){.11f * k, .22f, .215f}, .012f, .012f, 4, INKY);
        else {
            part(&q, (V){.075f * k, .22f, .19f}, (V){.075f * k, .22f, .236f}, .042f, .038f, 6, 0xffffff);
            part(&q, (V){.075f * k, .218f, .236f}, (V){.075f * k, .218f, .246f}, .022f, .018f, 5, INKY);
        }
        if (who == 5 || who == 1)
            part(&q, (V){.13f * k, .14f, .19f}, (V){.13f * k, .14f, .216f}, .035f, .03f, 6, who == 1 ? 0xffc0c0 : 0xff6a5a);
        if (who == 3)
            for (int i = 0; i < 6; i++)
                part(&q, (V){.075f * k + .055f * sinf(i * 1.05f), .22f + .055f * cosf(i * 1.05f), .25f}, (V){.075f * k + .055f * sinf(i * 1.05f + 1.05f), .22f + .055f * cosf(i * 1.05f + 1.05f), .25f}, .009f, .009f, 3, b);
        if (who == 4)
            part(&q, (V){0, .155f, .25f}, (V){.12f * k, .15f, .23f}, .026f, .008f, 5, b);
    }
    if (who != 4)
        for (int i = 0; i < 3; i++) // A smile, in three strokes
            part(&q, (V){-.06f + .04f * i, .13f - .018f * (i == 1) - (i == 0 ? 0 : .012f * (i == 1)), .242f}, (V){-.02f + .04f * i, .13f - .018f * (i == 0) - .012f * (i == 1), .242f}, .011f, .011f, 4, b);
    if (who == 2)
        part(&q, (V){0, .35f, 0}, (V){.12f, .47f, 0}, .06f, .008f, 5, 0x5fae5a);
    if (who == 7)
        for (int i = 0; i < 5; i++)
            part(&q, (V){.1f * sinf(i * 1.257f), .35f, .1f * cosf(i * 1.257f)}, (V){.12f * sinf(i * 1.257f), .46f, .12f * cosf(i * 1.257f)}, .04f, .006f, 4, GILDED);
}
static void keepsakeOf(int piece, V at, float s, float turn, float t) {
    int set = piece / SET_SIZE, k = piece % SET_SIZE;
    if (set == LOST_BELLS)
        smallBell((V){at.x, at.y + .62f * s, at.z}, s, bellInk[k], .12f * sinf(t * 2.2f + k));
    else if (set == ODD_SOCKS)
        sock((V){at.x, at.y + .5f * s, at.z}, s, k, 0);
    else
        paintedStone(at, s, k, turn, t);
}

// The twelve. Each stands about as high as your knee.
static void oddThing(int k, V m, float s, float t) {
    float a = t * .5f;
    Stand q = {m, sinf(a), cosf(a), s, 1};
    int first = nv;
    switch (k) {
    case LEFT_BOOT:
        part(&q, (V){0, .06f, -.08f}, (V){0, .62f, -.1f}, .13f, .16f, 9, 0x7a2f38);
        part(&q, (V){0, .58f, -.1f}, (V){0, .7f, -.1f}, .18f, .19f, 9, GILDED);
        part(&q, (V){0, .1f, -.06f}, (V){0, .09f, .2f}, .13f, .11f, 8, 0x8a3a42);
        part(&q, (V){0, .09f, .2f}, (V){0, .13f, .3f}, .11f, .05f, 8, 0x9a4a50);
        part(&q, (V){0, .02f, -.17f}, (V){0, .02f, .26f}, .1f, .1f, 4, 0x33222c);
        for (int i = 0; i < 3; i++)
            part(&q, (V){-.1f, .24f + .12f * i, .02f}, (V){.1f, .24f + .12f * i, .02f}, .022f, .022f, 4, GILDED);
        break;
    case LAST_SUMMER:
        part(&q, (V){0, 0, 0}, (V){0, .46f, 0}, .21f, .21f, 12, 0xffd66e);
        part(&q, (V){0, .46f, 0}, (V){0, .54f, 0}, .21f, .14f, 12, 0xffe8a8);
        aglow(first);
        part(&q, (V){0, .54f, 0}, (V){0, .64f, 0}, .17f, .17f, 10, 0x8fc0a0);
        for (int i = 0; i < 6; i++) { // A meadow, as seen from outside
            float b = i * 1.047f;
            part(&q, (V){.18f * sinf(b), .02f, .18f * cosf(b)}, (V){.205f * sinf(b), .2f + .05f * (i % 3), .205f * cosf(b)}, .02f, .012f, 4, 0x5fae4f);
            part(&q, (V){.2f * sinf(b), .2f + .05f * (i % 3), .2f * cosf(b)}, (V){.225f * sinf(b), .23f + .05f * (i % 3), .225f * cosf(b)}, .045f, .02f, 5, chalk[1 + i % 3]);
        }
        break;
    case KNOWING_FISH:
        part(&q, (V){0, .34f, -.24f}, (V){0, .36f, 0}, .05f, .17f, 9, 0xd89a3c);
        part(&q, (V){0, .36f, 0}, (V){0, .36f, .26f}, .17f, .07f, 9, GILDED);
        for (int i = -1; i <= 1; i += 2) {
            tri(in(&q, 0, .34f, -.2f), in(&q, .02f, .34f + .2f * i, -.44f), in(&q, 0, .34f, -.36f), 0xf4b85a);
            tri(in(&q, 0, .34f, -.36f), in(&q, .02f, .34f + .2f * i, -.44f), in(&q, 0, .34f, -.2f), 0xf4b85a);
            part(&q, (V){.12f * i, .41f, .1f}, (V){.15f * i, .41f, .115f}, .05f, .042f, 7, 0xffffff);
            part(&q, (V){.15f * i, .4f, .115f}, (V){.158f * i, .4f, .12f}, .026f, .02f, 6, INKY);
            for (int j = 0; j < 3; j++)
                part(&q, (V){.15f * i, .34f, -.02f - .07f * j}, (V){.155f * i, .28f, -.05f - .07f * j}, .02f, .01f, 4, 0xfff0b0);
        }
        part(&q, (V){0, 0, 0}, (V){0, .2f, 0}, .13f, .03f, 8, 0x8a5a30);
        break;
    case PROUD_PEBBLE:
        part(&q, (V){0, 0, 0}, (V){0, .3f, 0}, .3f, .15f, 7, 0x8a8aa4);
        part(&q, (V){0, .3f, 0}, (V){0, .48f, 0}, .15f, .01f, 7, 0xffffff);
        part(&q, (V){0, .46f, 0}, (V){0, .68f, 0}, .012f, .012f, 4, 0x6a4a34);
        tri(in(&q, 0, .67f, 0), in(&q, .16f, .61f + .01f * sinf(t * 4), 0), in(&q, 0, .55f, 0), CRIMSON);
        tri(in(&q, 0, .55f, 0), in(&q, .16f, .61f + .01f * sinf(t * 4), 0), in(&q, 0, .67f, 0), CRIMSON);
        for (int i = 0; i < 4; i++) // Its small cloud
            part(&q, (V){-.18f + .07f * i, .4f + .02f * (i % 2), .16f}, (V){-.15f + .07f * i, .41f + .02f * (i % 2), .16f}, .055f, .05f, 6, 0xffffff);
        break;
    case SPARE_EAR:
        part(&q, (V){0, .5f, .2f}, (V){0, .36f, 0}, .24f, .1f, 12, GILDED);
        part(&q, (V){0, .36f, 0}, (V){0, .2f, -.16f}, .1f, .045f, 9, 0xd89a3c);
        part(&q, (V){0, .2f, -.16f}, (V){0, .24f, -.27f}, .045f, .03f, 7, 0xd89a3c);
        part(&q, (V){0, .505f, .207f}, (V){0, .47f, .157f}, .2f, .1f, 12, 0x5a3a2a);
        part(&q, (V){.14f, .02f, 0}, (V){.05f, .34f, 0}, .03f, .025f, 5, 0x8a5a30);
        part(&q, (V){-.14f, .02f, 0}, (V){-.05f, .34f, 0}, .03f, .025f, 5, 0x8a5a30);
        break;
    case ACORN_NO:
        part(&q, (V){0, .04f, 0}, (V){0, .14f, 0}, .02f, .15f, 9, 0xc8803a);
        part(&q, (V){0, .14f, 0}, (V){0, .36f, 0}, .2f, .21f, 9, 0xd8934a);
        part(&q, (V){0, .36f, 0}, (V){0, .5f, 0}, .25f, .13f, 9, 0x7a5236);
        part(&q, (V){0, .5f, 0}, (V){.03f, .6f, 0}, .03f, .025f, 5, 0x5a3a28);
        for (int i = -1; i <= 1; i += 2) { // Arms folded, more or less
            part(&q, (V){.075f * i, .31f, .19f}, (V){.02f * i, .285f, .205f}, .014f, .014f, 4, INKY);
            part(&q, (V){.07f * i, .25f, .195f}, (V){.07f * i, .25f, .21f}, .025f, .02f, 6, INKY);
        }
        part(&q, (V){-.05f, .16f, .185f}, (V){.05f, .16f, .185f}, .014f, .014f, 4, INKY);
        break;
    case OLD_BISCUIT:
        part(&q, (V){0, .3f, -.04f}, (V){0, .3f, .04f}, .27f, .27f, 14, 0xd8a058);
        part(&q, (V){0, .3f, .04f}, (V){0, .3f, .055f}, .22f, .21f, 14, 0xe8b870);
        for (int i = 0; i < 7; i++)
            part(&q, (V){.15f * sinf(i * .9f), .3f + .15f * cosf(i * .9f), .055f}, (V){.15f * sinf(i * .9f), .3f + .15f * cosf(i * .9f), .064f}, .02f, .016f, 5, 0x8a5a34);
        for (int i = 0; i < 3; i++) // One very old bite
            part(&q, (V){.2f + .03f * i, .5f - .07f * i, -.06f}, (V){.2f + .03f * i, .5f - .07f * i, .07f}, .055f, .055f, 6, 0xfff0d0);
        part(&q, (V){0, 0, 0}, (V){0, .06f, 0}, .2f, .16f, 10, LAPIS);
        break;
    case HALF_TICKET: {
        V c[4] = {in(&q, -.24f, .08f, 0), in(&q, .16f, .08f, 0), in(&q, .2f, .54f, 0), in(&q, -.24f, .54f, 0)};
        quad(c[0], c[1], c[2], c[3], 0xffe6b0);
        quad(c[1], c[0], c[3], c[2], 0xffe6b0);
        for (int i = 0; i < 5; i++) // Torn down one side
            part(&q, (V){.17f + .008f * i, .12f + .09f * i, 0}, (V){.21f + .01f * (i % 2), .16f + .09f * i, 0}, .02f, .004f, 4, 0xfff4d8);
        for (int e = -1; e <= 1; e += 2) {
            part(&q, (V){-.17f, .3f, .008f * e}, (V){.06f, .3f, .008f * e}, .02f, .02f, 4, 0x3c7a9a);
            tri(in(&q, -.1f, .33f, .012f * e), in(&q, e > 0 ? .03f : -.05f, e > 0 ? .33f : .47f, .012f * e), in(&q, e > 0 ? -.05f : .03f, e > 0 ? .47f : .33f, .012f * e), 0x3c7a9a);
        }
        break;
    }
    case BOTTLED_SNEEZE: {
        float shake = .012f * sinf(t * 23) * (fmodf(t, 6) > 5);
        q.o.x += shake;
        part(&q, (V){0, 0, 0}, (V){0, .3f, 0}, .2f, .2f, 10, 0x7fc89a);
        part(&q, (V){0, .3f, 0}, (V){0, .44f, 0}, .2f, .07f, 10, 0x9fdcb4);
        part(&q, (V){0, .44f, 0}, (V){0, .54f, 0}, .07f, .07f, 8, 0x9fdcb4);
        part(&q, (V){0, .52f, 0}, (V){0, .62f, 0}, .085f, .075f, 7, 0xb8814f);
        for (int i = 0; i < 7; i++) {
            float b = i * 2.4f + t * 3;
            part(&q, (V){.2f * sinf(b), .1f + .03f * (i % 5), .2f * cosf(b)}, (V){.212f * sinf(b), .13f + .03f * (i % 5), .212f * cosf(b)}, .025f, .015f, 5, i % 2 ? 0xffb45c : 0xfff0b0);
        }
        break;
    }
    case POCKET_DARK: // On black velvet
        part(&q, (V){0, 0, 0}, (V){0, .1f, 0}, .3f, .26f, 10, 0x2a2440);
        for (int i = 0; i < 6; i++) {
            float b = i * 1.047f + t * .3f;
            part(&q, (V){.1f * sinf(b), .2f + .03f * sinf(t + i), .1f * cosf(b)}, (V){.12f * sinf(b), .34f + .04f * sinf(t * .8f + i), .12f * cosf(b)}, .13f, .06f, 7, i % 2 ? 0x1c1838 : 0x262050);
        }
        first = nv;
        for (int i = 0; i < 5; i++)
            part(&q, (V){.2f * sinf(i * 1.3f), .22f + .06f * i, .2f * cosf(i * 1.3f)}, (V){.21f * sinf(i * 1.3f), .245f + .06f * i, .21f * cosf(i * 1.3f)}, .016f, .012f, 4, 0xe8dcff);
        aglow(first);
        break;
    case STAYED_WAVE: {
        float up = .05f * sinf(t * 1.8f);
        part(&q, (V){0, 0, 0}, (V){0, .1f, 0}, .3f, .25f, 12, 0x3f8fae);
        V was = {0, .1f, -.16f};
        for (int i = 1; i < 7; i++) {
            float b = i * .62f;
            V to = {0, .12f + (.4f + up) * sinf(b * .8f), -.16f + .3f * (1 - cosf(b * .8f)) * .7f};
            part(&q, was, to, .15f - .016f * i, .134f - .016f * i, 7, i < 3 ? 0x4fa8c8 : i < 5 ? 0x7fcfe0 : 0xf4ffff);
            was = to;
        }
        for (int i = 0; i < 4; i++)
            part(&q, (V){-.09f + .06f * i, was.y - .02f, was.z}, (V){-.09f + .06f * i, was.y - .06f, was.z + .05f}, .045f, .02f, 5, 0xffffff);
        break;
    }
    default: { // The king's list
        V c[4] = {in(&q, -.17f, .06f, .02f), in(&q, .17f, .06f, .02f), in(&q, .17f, .6f, -.04f), in(&q, -.17f, .6f, -.04f)};
        quad(c[0], c[1], c[2], c[3], 0xfff4dc);
        quad(c[1], c[0], c[3], c[2], 0xfff4dc);
        part(&q, (V){-.2f, .06f, .02f}, (V){.2f, .06f, .02f}, .045f, .045f, 7, 0xfff4dc);
        part(&q, (V){-.2f, .61f, -.04f}, (V){.2f, .61f, -.04f}, .035f, .035f, 7, 0xfff4dc);
        for (int i = 0; i < 4; i++)
            for (int e = -1; e <= 1; e += 2)
                part(&q, (V){-.12f, .5f - .1f * i, -.027f + .011f * i + .012f * e}, (V){.02f + .05f * ((i * 5) % 3), .5f - .1f * i, -.027f + .011f * i + .012f * e}, .009f, .009f, 3, i == 3 ? CRIMSON : INKY);
        part(&q, (V){.1f, .15f, .02f}, (V){.1f, .15f, .035f}, .045f, .04f, 7, CRIMSON);
        break;
    }
    }
}

// Out in the world. Drawn with whatever's happened to them.
// How far out the flat face of a stone is. A drawing goes just in front of it.
#define SLATE .3f
#define ON_SLATE (SLATE + .008f)
static void chalkLine(const Stand *q, float ax, float ay, float bx, float by, Color c) {
    part(q, (V){ax, ay, ON_SLATE}, (V){bx, by, ON_SLATE}, .04f, .04f, 4, c);
}
static void chalkPicture(const Stand *q, int prop, float glow) {
    static const float duck[][4] = {{-.3f, .5f, -.1f, .44f}, {-.1f, .44f, .1f, .5f}, {.1f, .5f, .06f, .66f}, {.06f, .66f, -.14f, .62f}, {-.14f, .62f, -.3f, .5f}, {.06f, .66f, .12f, .8f}, {.12f, .8f, .22f, .76f}, {.22f, .76f, .12f, .7f}};
    static const float archer[][4] = {{-.22f, .4f, -.14f, .72f}, {-.06f, .4f, -.14f, .72f}, {-.14f, .72f, -.14f, .96f}, {-.14f, .9f, .1f, .92f}, {.1f, 1.14f, .2f, .92f}, {.2f, .92f, .1f, .7f}, {.1f, .7f, .1f, 1.14f}, {-.05f, .92f, .34f, .92f}};
    static const float wizard[][4] = {{-.2f, .4f, 0, 1}, {.2f, .4f, 0, 1}, {-.2f, .4f, .2f, .4f}, {-.12f, 1.02f, .12f, 1.02f}, {-.12f, 1.02f, .02f, 1.36f}, {.12f, 1.02f, .02f, 1.36f}, {.1f, .7f, .32f, .56f}, {-.1f, .7f, -.3f, .58f}};
    static const float cupboard[][4] = {{-.24f, .44f, .24f, .44f}, {.24f, .44f, .24f, 1.16f}, {.24f, 1.16f, -.24f, 1.16f}, {-.24f, 1.16f, -.24f, .44f}, {0, .44f, 0, 1.16f}, {-.05f, .8f, -.05f, .86f}, {.05f, .8f, .05f, .86f}, {-.24f, 1.16f, 0, 1.3f}};
    const float(*lines)[4] = prop == 15 || prop == 16 ? archer : prop == 17 ? duck : prop == 22 ? wizard : prop == OLD_BISCUIT ? cupboard : NULL;
    const float up = lines == duck ? .22f : 0;
    int first = nv;
    if (lines)
        for (int i = 0; i < 8; i++)
            chalkLine(q, lines[i][0] * 1.15f, lines[i][1] + up, lines[i][2] * 1.15f, lines[i][3] + up, shade(chalk[i % 4], .8f + .2f * glow));
    else // Nothing at all, with a very nice border
        for (int i = 0; i < 12; i++) {
            float a = i * PI / 6, b = a + PI / 6;
            chalkLine(q, .3f * sinf(a), .84f + .36f * cosf(a), .3f * sinf(b), .84f + .36f * cosf(b), shade(chalk[i % 4], .8f + .2f * glow));
        }
    if (prop == 16) // A bucket for it to go off
        for (int i = 0; i < 4; i++)
            chalkLine(q, .28f + .1f * (i == 1 || i == 2), i < 2 ? .4f : .56f, .28f + .1f * (i == 0 || i == 1), i == 0 || i == 3 ? .4f : .56f, chalk[3]);
    // Heads, and an eye
    const float hx = lines == archer ? -.16f : lines == wizard ? 0 : .17f, hy = lines == archer ? 1.07f : lines == wizard ? .92f : .77f + up, hr = lines == archer ? .1f : lines == wizard ? .09f : .018f;
    for (int i = 0; i < 6 && (lines == archer || lines == wizard || lines == duck); i++) {
        float a = i * PI / 3, b = a + PI / 3;
        chalkLine(q, hx + hr * sinf(a), hy + hr * cosf(a), hx + hr * sinf(b), hy + hr * cosf(b), lines == duck ? 0xffffff : 0xfff0c8);
    }
    aglow(first);
}
// Midnight, with a gold rim, for a picture to stand out on
static void night(const Stand *q) {
    int first = nv;
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6;
        V mid = in(q, .03f, .86f, SLATE - .05f), u = in(q, .03f + .52f * sinf(a), .86f + .52f * cosf(a), SLATE - .05f), v = in(q, .03f + .52f * sinf(b), .86f + .52f * cosf(b), SLATE - .05f);
        V s = in(q, .03f + .57f * sinf(a), .86f + .57f * cosf(a), SLATE - .05f), t = in(q, .03f + .57f * sinf(b), .86f + .57f * cosf(b), SLATE - .05f);
        tri(mid, v, u, 0x232a55);
        tri(mid, u, v, 0x232a55);
        quad(u, v, t, s, GILDED);
        quad(v, u, s, t, GILDED);
    }
    aglow(first);
}
static void bareStone(const Stand *q, int seed) {
    Color c = seed % 2 ? 0xc9c4d4 : 0xe4dfe6;
    part(q, (V){0, 0, -.04f}, (V){0, .5f, -.02f}, .56f, .52f, 6, shade(c, .84f));
    part(q, (V){0, .5f, -.02f}, (V){0, 1.24f, 0}, .52f, .42f, 6, c);
    part(q, (V){0, 1.24f, 0}, (V){.03f, 1.5f, -.02f}, .42f, .14f, 6, shade(c, 1.07f));
    // A flat face, for drawing on
    static const float edge[4][2] = {{-.46f, .16f}, {.46f, .16f}, {.4f, 1.42f}, {-.4f, 1.42f}};
    V front[4], back[4];
    for (int i = 0; i < 4; i++) {
        front[i] = in(q, edge[i][0], edge[i][1], SLATE);
        back[i] = in(q, edge[i][0] * 1.06f, edge[i][1], .02f);
    }
    quad(front[0], front[1], front[2], front[3], shade(c, 1.1f));
    for (int i = 0; i < 4; i++)
        quad(back[i], back[(i + 1) & 3], front[(i + 1) & 3], front[i], shade(c, i == 2 ? 1.18f : .8f));
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 3; i++)
            part(q, (V){.5f * k + .08f * i, 0, .3f - .1f * i}, (V){.56f * k + .1f * i, .22f + .05f * i, .36f - .1f * i}, .024f, .006f, 3, 0x7fae5a);
}
static void crackedRock(const Stand *q, int prop, float open) {
    static const Color bulk[] = {0xa09890, 0xb8a89a, 0x9a8fa8};
    Color c = bulk[prop % 3];
    float gap = .05f + .42f * open;
    for (int k = -1; k <= 1; k += 2) {
        float lean = .22f * open * k;
        part(q, (V){(.16f + gap) * k, 0, 0}, (V){(.18f + gap) * k + lean, .5f, 0}, .36f, .33f, 7, shade(c, k > 0 ? .95f : 1.03f));
        part(q, (V){(.18f + gap) * k + lean, .5f, 0}, (V){(.14f + gap) * k + lean * 1.6f, .96f, .02f}, .33f, .13f, 7, shade(c, k > 0 ? 1.03f : 1.1f));
        part(q, (V){(.42f + gap) * k, 0, .24f}, (V){(.4f + gap) * k, .24f, .22f}, .2f, .1f, 6, shade(c, .86f));
    }
    if (open < .1f) { // The crack, with something shining in it
        int first = nv;
        static const float jag[] = {.03f, -.05f, .04f, -.03f, .02f, 0};
        for (int i = 0; i < 5; i++)
            part(q, (V){jag[i], .12f + .17f * i, .37f - .055f * i}, (V){jag[i + 1], .29f + .17f * i, .315f - .055f * i}, .022f, .022f, 4, prop >= 18 && prop <= 20 ? 0xffb45c : 0xfff0b8);
        aglow(first);
    }
    if (prop >= 18 && prop <= 20) { // COLD, WARMER, HOT. In paint, with a big brush
        static const Color ink[] = {0x7fc4f0, 0xffc24a, 0xff5a3a};
        for (int i = 0; i < 3 + (prop == 19) * 2 - 0; i++) {
            float u = -.3f + .6f * i / (prop == 19 ? 4 : 2);
            if (fabsf(u) < .1f)
                u += .11f;
            u += gap * (u > 0 ? 1 : -1);
            part(q, (V){u, .36f, .36f}, (V){u + .02f, .58f, .33f}, .026f, .026f, 4, ink[prop - 18]);
            part(q, (V){u - .02f, .5f, .35f}, (V){u + .08f, .48f, .33f}, .024f, .02f, 4, ink[prop - 18]);
        }
    }
}
static void coldPool(const Site *s, int area, bool frozen, bool taken, int prop, float t) {
    float y = surface(area, s->x, s->z);
    for (int i = 0; i < 12; i++) // On a slope, it's as high as the highest bit of floor inside it
        y = fmaxf(y, surface(area, s->x + .85f * sinf(i * PI / 6), s->z + .85f * cosf(i * PI / 6)));
    y += .035f;
    Color deep = frozen ? 0xa8dcf0 : 0x1f4a6a, light = frozen ? 0xe4f9ff : 0x2f6f8f;
    for (int i = 0; i < 18; i++) { // It sits on the ground, wherever the ground happens to be
        float a = i * PI / 9, b = a + PI / 9, w = POOL_WIDE - .1f;
        V p = {s->x + w * sinf(a), 0, s->z + w * cosf(a)}, q = {s->x + w * sinf(b), 0, s->z + w * cosf(b)};
        p.y = fmaxf(y, surface(area, p.x, p.z) + .03f), q.y = fmaxf(y, surface(area, q.x, q.z) + .03f);
        tri((V){s->x, y, s->z}, p, q, i % 2 ? deep : shade(deep, 1.06f));
        if (frozen && i % 3 == 0)
            limb((V){s->x + .5f * sinf(a), y + .012f, s->z + .5f * cosf(a)}, (V){s->x + 1.4f * sinf(a + .2f), y + .02f, s->z + 1.4f * cosf(a + .2f)}, .012f, .006f, 3, 0xffffff);
    }
    for (int i = 0; i < 15; i++) {
        float a = i * 2 * PI / 15, x = s->x + POOL_WIDE * sinf(a), z = s->z + POOL_WIDE * cosf(a);
        taper(x, surface(area, x, z) - .06f, z, .3f + .06f * noise(i + prop), .18f, .2f + .08f * noise(i * 3 + prop), 6, shade(frozen ? 0xc8d4e4 : 0x9a94a8, .88f + .2f * noise(i + 9)));
        if (i % 5 == 0 && !frozen)
            limb((V){x, y, z}, (V){x + .06f, y + .6f, z}, .022f, .008f, 4, 0x6fae5a);
    }
    if (!frozen)
        for (int i = 0; i < 3; i++) { // It won't keep still
            float r = fmodf(t * .28f + i / 3.f, 1), f = 1 - r;
            for (int k = 0; k < 12; k++) {
                float a = k * PI / 6 + i, b = a + PI / 8;
                limb((V){s->x + (.55f + r) * sinf(a), y + .02f, s->z + (.55f + r) * cosf(a)}, (V){s->x + (.55f + r) * sinf(b), y + .02f, s->z + (.55f + r) * cosf(b)}, .016f * f, .016f * f, 3, light);
            }
        }
    // A rock in the middle, and whatever's on it
    taper(s->x, y - .1f, s->z, .5f, .34f, .3f, 8, frozen ? 0xd8ecf8 : 0x7a7890);
    if (taken)
        return;
    if (prop < ODDITIES)
        oddThing(prop, (V){s->x, y + .2f, s->z}, .8f, t);
    else { // A corner of the story, sticking out
        int first = nv;
        taper(s->x, y + .2f, s->z, .16f, .1f, .24f, 6, frozen ? 0xd6f6ff : 0x8fc8e0);
        taper(s->x, y + .44f, s->z, .1f, .004f, .2f, 6, 0xffffff);
        aglow(first);
    }
}
static void hidingPlaces(const Game *g, float t) {
    const Save *p = &g->p;
    for (int i = 0; i < PROPS; i++) {
        const Site *s = sites + ODD_PLACE + i;
        if (s->area != p->area || !inView(s->x, s->z, 2.6f) || dist(s->x - eye.x, s->z - eye.z) > 46)
            continue;
        float y = surface(s->area, s->x, s->z), d = dist(s->x - eye.x, s->z - eye.z);
        if (behindHouse(s->area, (V){s->x, y, s->z}, 1, 1.6f))
            continue;
        bool done = propDone(p, i), open = propOpen(g, i);
        float anim = done ? 1 : open ? clamp(g->trove.openFor / 26.f, 0, 1) : 0;
        // Pictures and rocks look towards wherever most people come from.
        float turn = outside(s->area) ? atan2f(-s->x, 24 - s->z) : s->x > 0 ? -PI / 2 : PI / 2;
        Stand q = {{s->x, y - .05f, s->z}, sinf(turn), cosf(turn), 1, 1};
        if (propAsks(i) != ASKS_FROST)
            contact(s->area, s->x, s->z, .72f, .62f, 140);
        switch (propAsks(i)) {
        case ASKS_FROST:
            coldPool(s, s->area, open, done, i, t);
            break;
        case ASKS_GLOW:
            bareStone(&q, i);
            if (open) {
                chalkPicture(&q, i, done ? .5f : anim);
                // And off the stone it comes, big enough to see over anybody's head
                float rise = done ? clamp((7 - dist(p->x - s->x, p->z - s->z)) / 2, 0, 1) : anim;
                if (rise > .02f) {
                    float face = atan2f(eye.x - s->x, eye.z - s->z) + .12f * sinf(t * .8f);
                    Stand air = {{s->x, y + .5f + .72f * rise + .05f * sinf(t * 1.3f), s->z}, sinf(face), cosf(face), .2f + 1.1f * rise, 1};
                    night(&air);
                    chalkPicture(&air, i, 1);
                }
            }
            else if (d < 14) { // Only a hint. You'd have to be looking
                int first = nv;
                for (int k = 0; k < 3; k++) {
                    float w = fmaxf(0, sinf(t * 1.1f + k * 2.1f + i));
                    part(&q, (V){-.2f + .2f * k, .6f + .24f * (k % 2), ON_SLATE}, (V){-.17f + .2f * k, .63f + .24f * (k % 2), ON_SLATE}, .03f * w, .03f * w, 4, chalk[k + 1]);
                }
                aglow(first);
            }
            if (open && !done && i < ODDITIES)
                oddThing(i, in(&q, 0, .06f, .74f), .7f * anim, t);
            break;
        case ASKS_RING:
            crackedRock(&q, i, anim);
            if (open && !done && i < ODDITIES)
                oddThing(i, in(&q, 0, .06f, 0), .8f * anim, t);
            else if (open && !done) { // A corner of something very large, and very shiny
                part(&q, (V){0, 0, 0}, (V){.05f, .6f * anim, .05f}, .13f, .16f, 9, 0xb8bccc);
                part(&q, (V){.05f, .6f * anim, .05f}, (V){.06f, .7f * anim, .06f}, .16f, .1f, 9, 0xe4e8f4);
            }
            break;
        case ASKS_ROUND:
            for (int k = 0; k < 10; k++) { // Somebody has already started the path
                float a = k * PI / 5, x = s->x + 1.25f * sinf(a), z = s->z + 1.25f * cosf(a);
                bool trod = g->trove.watching == i + 1 && fabsf(g->trove.round) > k * PI / 5;
                taper(x, surface(s->area, x, z) - .02f, z, .17f, .13f, .06f, 7, trod || done ? GILDED : 0xc8b898);
            }
            if (i == LEFT_BOOT) {
                taper(s->x, y - .04f, s->z, .52f, .3f, .2f, 9, 0x8a6a4c);
                if (!done)
                    oddThing(i, (V){s->x, y + .02f + .3f * anim, s->z}, 1.15f, open ? t : 1.2f);
                else
                    taper(s->x, y + .155f, s->z, .16f, .16f, .01f, 9, 0x3a2a22);
            } else {
                part(&q, (V){0, 0, 0}, (V){.02f, 1.9f, 0}, .13f, .1f, 7, 0x7a5a40);
                part(&q, (V){-.5f, 1.5f, .13f}, (V){.52f, 1.52f, .13f}, .13f, .13f, 4, 0xe4cfa0);
                for (int k = 0; k < 4; k++)
                    part(&q, (V){-.36f + .22f * k, 1.45f, .23f}, (V){-.3f + .22f * k, 1.58f, .23f}, .016f, .016f, 3, 0x3f4a6a);
                part(&q, (V){0, 1.88f, 0}, (V){0, 2, 0}, .15f, .04f, 7, 0xd05a48);
                if (open && !done)
                    oddThing(i, in(&q, .5f, .05f, .3f), .8f * anim, t);
            }
            break;
        case ASKS_HOPS: {
            float squash = g->trove.watching == i + 1 && g->y > 0 ? .06f * sinf(t * 20) : 0;
            if (i == LAST_SUMMER) {
                taper(s->x, y - .05f, s->z, .72f, .4f, .3f + squash, 11, 0x6a4a38);
                taper(s->x, y + .24f + squash, s->z, .42f, .2f, .16f, 11, 0x7f5a44);
                taper(s->x, y + .39f + squash, s->z, .19f, .19f, .012f, 9, 0x2f2020);
                limb((V){s->x + .5f, y, s->z - .3f}, (V){s->x + .5f, y + .6f, s->z - .3f}, .03f, .03f, 5, 0x8a6a4a);
                box3(s->x + .5f, y + .5f, s->z - .34f, .26f, .18f, .02f, 0xfff0d0);
            } else {
                for (int k = 0; k < 7; k++) { // A root that comes up for air
                    float a = k / 7.f * PI, b = (k + 1) / 7.f * PI;
                    part(&q, (V){-.62f * cosf(a), (.5f + squash) * sinf(a), 0}, (V){-.62f * cosf(b), (.5f + squash) * sinf(b), 0}, .15f - .03f * sinf(a), .15f - .03f * sinf(b), 7, k % 2 ? 0x7a5540 : 0x8a6249);
                }
                if (!open) // Stuck
                    oddThing(i, (V){s->x, y, s->z}, .75f, .4f);
            }
            if (open && !done)
                oddThing(i, (V){s->x, y + (i == LAST_SUMMER ? .4f : .5f) * anim, s->z}, .85f, t);
            break;
        }
        default: { // Two that would rather you didn't move
            bool drain = i == ROYAL_LIST;
            float shy = g->moving && dist(p->x - s->x, p->z - s->z) < 5 ? 0 : 1;
            if (drain) {
                part(&q, (V){0, 0, 0}, (V){0, .95f, 0}, .36f, .34f, 9, 0xb03a48);
                part(&q, (V){0, .95f, 0}, (V){0, 1.12f, 0}, .4f, .3f, 9, 0xd05058);
                part(&q, (V){0, 1.12f, 0}, (V){0, 1.24f, 0}, .3f, .06f, 9, 0xe8686a);
                part(&q, (V){-.2f, .74f, .32f}, (V){.2f, .74f, .32f}, .045f * (1 + open), .045f * (1 + open), 5, INKY);
                part(&q, (V){0, 0, 0}, (V){0, .1f, 0}, .42f, .42f, 9, 0x3a2f48);
                q.o.x += (1 - shy) * .02f * sinf(t * 31);
            } else {
                part(&q, (V){-.62f, .34f, 0}, (V){.5f, .4f, .02f}, .36f, .32f, 9, 0x6f5140);
                part(&q, (V){.5f, .4f, .02f}, (V){.53f, .4f, .02f}, .27f, .25f, 9, 0xc89a6c);
                part(&q, (V){0, .36f, .3f}, (V){0, .37f, .365f}, .21f, .2f, 9, 0x241a20);
                part(&q, (V){-.3f, .62f, 0}, (V){-.36f, .84f, .04f}, .09f, .06f, 6, 0x7f5f4a);
            }
            int first = nv;
            float eyesOpen = done ? 0 : .3f + .7f * shy, up = drain ? .92f : .37f, out = drain ? .335f : .37f;
            for (int k = -1; k <= 1 && !done; k += 2) {
                part(&q, (V){.085f * k, up, out}, (V){.085f * k, up, out + .025f}, .062f * eyesOpen, .056f * eyesOpen, 8, 0xffe07a);
                part(&q, (V){.085f * k, up, out + .025f}, (V){.085f * k, up, out + .035f}, .03f * eyesOpen, .026f * eyesOpen, 6, INKY);
            }
            aglow(first);
            if (open && !done)
                oddThing(i, in(&q, 0, .05f, .75f), .8f * anim, t);
        }
        }
        if (open && !done) { // Something's waiting
            int first = nv;
            for (int k = 0; k < 5; k++) {
                float a = t * 1.4f + k * 1.257f, up = .9f + .3f * sinf(t * 1.7f + k);
                taper(s->x + .6f * sinf(a), y + up, s->z + .6f * cosf(a), .004f, .04f, .05f, 4, 0xffe9a0);
                taper(s->x + .6f * sinf(a), y + up + .05f, s->z + .6f * cosf(a), .04f, .004f, .05f, 4, 0xffffff);
            }
            aglow(first);
        }
    }
}
static void smallThings(const Game *g, float t) {
    const Save *p = &g->p;
    for (int i = 0; i < SETS * SET_SIZE; i++) {
        const Site *s = sites + KEEPING + i;
        if (s->area != p->area || p->keeping >> i & 1 || !inView(s->x, s->z, .8f) || dist(s->x - eye.x, s->z - eye.z) > 34)
            continue;
        float y = surface(s->area, s->x, s->z);
        contact(s->area, s->x, s->z, .3f, .26f, 120);
        if (i / SET_SIZE == ODD_SOCKS) { // On a twig, where the wind left it
            limb((V){s->x - .2f, y, s->z}, (V){s->x - .02f, y + .74f, s->z}, .03f, .016f, 5, 0x7a5a40);
            limb((V){s->x - .1f, y + .42f, s->z}, (V){s->x + .16f, y + .64f, s->z}, .018f, .01f, 4, 0x7a5a40);
            sock((V){s->x, y + .72f, s->z}, 1, i % SET_SIZE, .3f * sinf(t * 1.7f + i));
        } else if (i / SET_SIZE == LOST_BELLS) {
            limb((V){s->x - .24f, y, s->z}, (V){s->x - .16f, y + .72f, s->z}, .026f, .022f, 5, 0x7a5a40);
            limb((V){s->x - .16f, y + .72f, s->z}, (V){s->x + .02f, y + .72f, s->z}, .022f, .016f, 5, 0x7a5a40);
            keepsakeOf(i, (V){s->x, y + .08f, s->z}, 1, 0, t);
        } else
            keepsakeOf(i, (V){s->x, y - .01f, s->z}, 1.15f, atan2f(p->x - s->x, p->z - s->z), t);
        float beat = fmodf(t * .5f + i * .37f, 1);
        if (beat < .3f) { // One glint, now and then
            int first = nv;
            float r = .09f * sinf(beat / .3f * PI);
            taper(s->x + .1f, y + .62f, s->z, .003f, r * .4f, r, 4, 0xffffff);
            taper(s->x + .1f, y + .62f + r, s->z, r * .4f, .003f, r, 4, 0xffffff);
            aglow(first);
        }
    }
}
// Home again. The bells by the door, and eight small faces along the path.
static void atTheCottage(const Game *g, float t) {
    const Save *p = &g->p;
    if (!inView(10, -18, 9) || dist(eye.x - 10, eye.z + 18) > 40)
        return;
    if (setShown(p, LOST_BELLS)) {
        float x = DOOR_BELLS_X + .1f, z = -15.2f, y = ground(x, z), ring = clamp((g->trove.bell - 330) / 60.f, 0, 1);
        limb((V){x - .58f, y + 2.3f, z}, (V){x + .58f, y + 2.3f, z}, .035f, .035f, 5, 0x7a5236);
        for (int i = 0; i < SET_SIZE; i++)
            smallBell((V){x - .5f + .143f * i, y + 2.28f - .05f * (i % 2), z}, .42f, bellInk[i], (.1f + .4f * ring) * twoSpeeds(t, 1.6f, 6.6f, ring, i * .8f));
    }
    if (setShown(p, PAINTED_STONES))
        for (int i = 0; i < SET_SIZE; i++) {
            float x = 10 + (i % 2 ? 1.25f : -1.25f), z = -17.9f - .72f * (i / 2) - (i / 2 > 0 ? .1f : 0);
            paintedStone((V){x, ground(x, z) - .02f, z}, .7f, i, atan2f(p->x - x, p->z - z), t);
        }
}
void troveOutdoors(const Game *g) {
    float t = g->poseTime * DT;
    hidingPlaces(g, t);
    smallThings(g, t);
    if (g->p.area == FIELD)
        atTheCottage(g, t);
}

// The cellar. Gran dug it, and somebody with a great deal of gold paint finished it.
static void pillar(float x, float z) {
    taper(x, 0, z, .62f, .56f, .22f, 8, shade(ROSEMARBLE, .8f));
    taper(x, .22f, z, .5f, .4f, .16f, 12, DEEPGOLD);
    taper(x, .38f, z, .36f, .31f, 3.5f, 12, MARBLE);
    for (int i = 0; i < 6; i++) { // A ribbon of gold, all the way up
        float a = i * 1.047f, b = a + 1.047f;
        limb((V){x + .355f * sinf(a), .5f + .55f * i, z + .355f * cosf(a)}, (V){x + .345f * sinf(b), 1.05f + .55f * i, z + .345f * cosf(b)}, .035f, .035f, 4, GILDED);
    }
    taper(x, 3.88f, z, .33f, .42f, .12f, 12, GILDED);
    for (int i = 0; i < 8; i++) { // Leaves
        float a = i * PI / 4;
        tri((V){x + .34f * sinf(a - .3f), 3.98f, z + .34f * cosf(a - .3f)}, (V){x + .34f * sinf(a + .3f), 3.98f, z + .34f * cosf(a + .3f)}, (V){x + .66f * sinf(a), 4.42f, z + .66f * cosf(a)}, i % 2 ? GILDED : 0xffdc86);
    }
    taper(x, 4, z, .36f, .52f, .42f, 8, DEEPGOLD);
    taper(x, 4.42f, z, .68f, .68f, .16f, 4, MARBLE);
}
static void star(float x, float z, float y, float r, int points, Color a, Color b) {
    for (int i = 0; i < points; i++) {
        float m = i * 2 * PI / points, half = PI / points;
        for (int e = -1; e <= 1; e += 2) {
            V tip = {x + r * sinf(m), y, z + r * cosf(m)}, hip = {x + r * .42f * sinf(m + e * half), y, z + r * .42f * cosf(m + e * half)};
            tri((V){x, y, z}, e < 0 ? hip : tip, e < 0 ? tip : hip, e < 0 ? a : b);
        }
    }
}
static void ringBand(float x, float z, float y, float r, float R, int n, Color a, Color b) {
    for (int i = 0; i < n; i++) {
        float m = i * 2 * PI / n, w = m + 2 * PI / n;
        quad((V){x + r * sinf(m), y, z + r * cosf(m)}, (V){x + R * sinf(m), y, z + R * cosf(m)}, (V){x + R * sinf(w), y, z + R * cosf(w)}, (V){x + r * sinf(w), y, z + r * cosf(w)}, i % 2 ? a : b);
    }
}
static void goldHeap(float x, float z, int seed) { // It's mostly buttons. They're very good buttons.
    taper(x, 0, z, .8f, .5f, .22f, 10, DEEPGOLD);
    taper(x, .2f, z, .52f, .16f, .2f, 9, GILDED);
    for (int i = 0; i < 16; i++) {
        float a = i * 2.4f + seed, r = .22f + .05f * i;
        r = r > .8f ? .8f : r;
        taper(x + r * sinf(a), .34f - .36f * r, z + r * cosf(a), .075f, .07f, .03f, 7, i % 4 == 3 ? 0xe8ecf4 : i % 5 == 4 ? 0xe07a5a : 0xffd86a);
    }
}
static void chest(float x, float z, int face, Color wood) { // Standing open, full, and showing off
    box3(x, 0, z, .42f, .5f, .7f, wood);
    box3(x + .4f * face, .5f, z, .06f, .52f, .7f, shade(wood, 1.12f));
    for (int k = -1; k <= 1; k++) {
        box3(x, 0, z + .6f * k, .44f, .52f, .05f, GILDED);
        box3(x + .36f * face, .5f, z + .6f * k, .03f, .5f, .05f, GILDED);
    }
    box3(x, .46f, z, .36f, .1f, .62f, GILDED);
    for (int i = 0; i < 9; i++)
        taper(x - .24f + .06f * (i * 3 % 8), .54f, z - .5f + .125f * i, .08f, .05f, .09f + .04f * (i % 3), 6, i % 4 == 1 ? 0xe05a7a : i % 4 == 2 ? 0x5fd0c0 : i % 4 == 3 ? 0x8a9af0 : 0xffd86a);
}
void treasureHall(void) {
    const float w = places[TREASURE_HALL].width, d = places[TREASURE_HALL].depth, high = 5.4f;
    box3(0, -.4f, 0, w, .37f, d, 0x3a2a40);
    // The floor: cream and rose marble, laid by somebody very patient
    for (int i = 0; i < 13; i++)
        for (int k = 0; k < 12; k++) {
            float x = -w + 2 * i + 1, z = -d + 2 * k + 1;
            quad((V){x - 1, 0, z - 1}, (V){x + 1, 0, z - 1}, (V){x + 1, 0, z + 1}, (V){x - 1, 0, z + 1}, shade((i + k) % 2 ? 0xe8d6bc : 0xc99a88, .94f + .1f * noise(i * 13 + k)));
        }
    for (int k = -1; k <= 1; k += 2) { // A gold line right round the edge
        box3(k * (w - .75f), .002f, 0, .07f, .014f, d - .7f, GILDED);
        box3(0, .002f, k * (d - .75f), w - .7f, .014f, .07f, GILDED);
    }
    // The sun in the middle, with its sky
    ringBand(0, 0, .02f, 1.9f, 4.1f, 24, LAPIS, shade(LAPIS, .88f));
    ringBand(0, 0, .042f, 4, 4.24f, 32, GILDED, 0xffdc86);
    for (int i = 0; i < 16; i++) {
        float a = i * PI / 8, r = i % 2 ? 3.2f : 3.8f, h = .1f;
        tri((V){1.95f * sinf(a - h), .036f, 1.95f * cosf(a - h)}, (V){r * sinf(a), .036f, r * cosf(a)}, (V){1.95f * sinf(a + h), .036f, 1.95f * cosf(a + h)}, i % 2 ? 0xffe6a0 : GILDED);
    }
    for (int k = -1; k <= 1; k += 2) // A compass star under each half of the collection
        for (int j = -1; j <= 1; j += 2) {
            star(6.9f * k, 4.05f * j - .2f, .02f, .95f, 8, GILDED, DEEPGOLD);
            ringBand(6.9f * k, 4.05f * j - .2f, .019f, .98f, 1.1f, 20, LAPIS, GILDED);
        }
    // Red carpet, all the way from the stairs
    box3(0, .004f, -6.9f, 1.15f, .024f, 3.1f, CRIMSON);
    box3(0, .004f, 6.8f, 1.15f, .024f, 2.6f, CRIMSON);
    for (int k = -1; k <= 1; k += 2) {
        box3(1.05f * k, .006f, -6.9f, .045f, .028f, 3.1f, GILDED);
        box3(1.05f * k, .006f, 6.8f, .045f, .028f, 2.6f, GILDED);
    }
    box3(0, .005f, 9.1f, 9.4f, .022f, .75f, CRIMSON);
    box3(0, .007f, 8.42f, 9.4f, .024f, .045f, GILDED);
    static const Lining rich = {0x8a3f5f, 0x5a3048, 0xf0dcc0, GILDED};
    barrelVault(w, d, high - .1f, 3.6f, 5, VAULTBLUE, 0xf0d9b0, true);
    Face wall[4];
    for (int k = 0; k < 4; k++) {
        wall[k] = inside(k, w, d);
        linedWall(wall + k, k < 2 ? d : w, high, k == NORTH_WALL ? 1 : 5, k == NORTH_WALL ? 1 : 4, &rich);
    }
    for (int i = 0; i < trovePillarCount; i++)
        pillar(trovePillars[i].x, trovePillars[i].z);
    // Four arches in the north wall, in crimson and gold
    Face *north = wall + NORTH_WALL;
    plate(north, 0, 0, .1f, w, .36f, 0x5a3048);
    for (int i = 0; i < ARMS; i++) {
        float u = -sites[ARM_ARCH + i].x; // Seen from the middle of the room, left is right
        if (fabsf(upon(north, u, 0, 0).x - sites[ARM_ARCH + i].x) > .1f)
            u = -u;
        for (int k = -1; k <= 1; k += 2) {
            plate(north, u + 1.42f * k, 0, .34f, .24f, .5f, shade(MARBLE, .82f));
            plate(north, u + 1.42f * k, .5f, .26f, .17f, 2.3f, MARBLE);
            plate(north, u + 1.42f * k, 2.8f, .34f, .23f, .16f, GILDED);
        }
        lancet(north, u, .3f, .06f, 1.24f, 2.66f, false, 0x7a1f38);
        for (int k = 0; k < 7; k++) // The velvet hangs in folds
            facing(north, u - 1.02f + .34f * k, .34f, .075f, .06f, 2.58f, k % 2 ? 0x9a2c48 : 0x8c2540);
        archBand(north, u, 2.96f, .34f, 1.24f, .3f, false, GILDED);
        archBand(north, u, 2.96f, .37f, 1.54f, .07f, false, MARBLE);
        sunCrest(north, u, 4.38f, .4f, .24f, 0xffdc86);
        slab(north, u, 0, .1f, .8f, .34f, .7f, shade(ROSEMARBLE, .9f));
        slab(north, u, .34f, .1f, .86f, .07f, .78f, GILDED);
        for (int k = -1; k <= 1; k += 2) {
            V m = upon(north, u + 1.05f * k, 0, .8f);
            taper(m.x, 0, m.z, .15f, .05f, .12f, 8, GILDED);
            limb((V){m.x, .1f, m.z}, (V){m.x, .82f, m.z}, .035f, .035f, 6, GILDED);
            taper(m.x, .8f, m.z, .075f, .03f, .1f, 7, 0xffdc86);
        }
        V a = upon(north, u - 1.05f, .78f, .8f), b = upon(north, u, .56f, .86f), c = upon(north, u + 1.05f, .78f, .8f);
        limb(a, b, .035f, .035f, 5, CRIMSON);
        limb(b, c, .035f, .035f, 5, CRIMSON);
    }
    for (int k = -1; k <= 1; k++) // Between the arches, three people who'd have loved this
        painting(north, 5 * k, 1.5f, .34f, 1.05f, k == 0 ? 4 : 10 + k, GILDED);
    // Twelve stands: a foot, a drum with a gold belt, and a cushion
    for (int i = 0; i < ODDITIES; i++) {
        const Site *s = sites + PLINTH + i;
        static const Color cushion[] = {CRIMSON, LAPIS, EMERALD, PLUM};
        taper(s->x, 0, s->z, .6f, .52f, .14f, 8, shade(ROSEMARBLE, .84f));
        taper(s->x, .14f, s->z, .4f, .36f, .62f, 8, MARBLE);
        taper(s->x, .4f, s->z, .42f, .42f, .08f, 8, GILDED);
        taper(s->x, .74f, s->z, .37f, .52f, .12f, 8, DEEPGOLD);
        taper(s->x, .86f, s->z, .53f, .53f, .05f, 8, GILDED);
        taper(s->x, .91f, s->z, .4f, .44f, .06f, 10, cushion[i % 4]);
        taper(s->x, .97f, s->z, .44f, .34f, .05f, 10, shade(cushion[i % 4], 1.15f));
        box3(s->x, .56f, s->z - .39f, .22f, .13f, .025f, 0xfff4dc); // The label, and it's hopeful
        ringBand(s->x, s->z, .021f, .74f, .84f, 16, GILDED, 0xffdc86);
    }
    // The bell tree on the west wall. Each hook has its own gold leaf.
    Face *west = wall + WEST_WALL, *east = wall + EAST_WALL;
    lancet(west, 0, .2f, .06f, 2, 2.3f, false, 0x27435c);
    archBand(west, 0, 2.5f, .3f, 2, .26f, false, GILDED);
    for (int k = -1; k <= 1; k += 2)
        plate(west, 2.13f * k, 0, .3f, .16f, 2.5f, MARBLE);
    V root = upon(west, 0, .2f, .34f);
    limb((V){root.x, 0, root.z}, (V){root.x, 1.5f, root.z}, .17f, .1f, 8, DEEPGOLD);
    limb((V){root.x, 1.5f, root.z}, (V){root.x, 3.5f, root.z}, .1f, .05f, 7, GILDED);
    for (int i = 0; i < SET_SIZE; i++) {
        float side = i % 2 ? 1 : -1, y = 1.45f + .5f * (i / 2);
        V tip = upon(west, side * (1.35f - .22f * (i / 2)), y + .42f, .4f);
        limb((V){root.x, y, root.z}, tip, .05f, .026f, 5, GILDED);
        for (int j = 0; j < 2; j++)
            taper(tip.x, tip.y + .02f, tip.z + .1f * (j ? 1 : -1), .05f, .008f, .15f, 5, j ? 0x6fb87a : 0x8fd08a);
    }
    taper(root.x, 0, root.z, .62f, .5f, .3f, 10, EMERALD);
    taper(root.x, .26f, root.z, .54f, .54f, .07f, 10, GILDED);
    // The sock line, in the grandest laundry in the world
    lancet(east, 0, .2f, .06f, 2, 2.3f, false, 0x7fb8c8);
    facing(east, 0, .2f, .068f, 2, .62f, 0x8fbf7a);
    lancet(east, .9f, 2.9f, .07f, .3f, .001f, false, 0xffe08a);
    archBand(east, 0, 2.5f, .3f, 2, .26f, false, GILDED);
    for (int k = -1; k <= 1; k += 2) {
        plate(east, 2.13f * k, 0, .3f, .16f, 2.5f, MARBLE);
        V post = upon(east, 1.72f * k, 0, .5f);
        limb((V){post.x, 0, post.z}, (V){post.x, 2.8f, post.z}, .07f, .05f, 7, GILDED);
        taper(post.x, 2.78f, post.z, .1f, .02f, .16f, 7, 0xffdc86);
        taper(post.x, 0, post.z, .24f, .14f, .16f, 8, DEEPGOLD);
    }
    for (int r = 0; r < 2; r++) {
        V a = upon(east, -1.72f, 2.62f - 1.05f * r, .5f), b = upon(east, 1.72f, 2.62f - 1.05f * r, .5f);
        limb(a, (V){(a.x + b.x) / 2, a.y - .08f, (a.z + b.z) / 2}, .014f, .014f, 3, 0xfff4dc);
        limb((V){(a.x + b.x) / 2, a.y - .08f, (a.z + b.z) / 2}, b, .014f, .014f, 3, 0xfff4dc);
    }
    // The fountain. Two bowls, and eight round places on the rim
    taper(0, 0, 0, 2.05f, 1.95f, .3f, 24, MARBLE);
    taper(0, .3f, 0, 2.02f, 2.02f, .09f, 24, GILDED);
    ringBand(0, 0, .4f, 1.5f, 2, 24, 0xfff4e2, 0xe8d6bc);
    taper(0, .386f, 0, 1.52f, 1.52f, .02f, 24, 0x4f9ac4);
    taper(0, .3f, 0, .34f, .2f, .75f, 10, MARBLE);
    taper(0, .98f, 0, .2f, .74f, .22f, 14, GILDED);
    taper(0, 1.2f, 0, .76f, .76f, .05f, 14, 0xffdc86);
    taper(0, 1.2f, 0, .1f, .08f, .4f, 8, MARBLE);
    for (int i = 0; i < SET_SIZE; i++) {
        float a = (i + .5f) * PI / 4;
        taper(1.76f * sinf(a), .4f, 1.76f * cosf(a), .23f, .21f, .035f, 10, LAPIS);
    }
    // Paintings, banners and lamps. There isn't a bare bit of wall in the place.
    for (int k = 0; k < 2; k++)
        for (int i = -1; i <= 1; i += 2) {
            painting(wall + k, 4.8f * i, 2.25f, .95f, 1.3f, 3 * k + 6 + i, GILDED);
            for (int j = -1; j <= 1; j += 2)
                wallLantern(wall + k, 4.8f * i + 1.72f * j * i, 2.6f, 0xffe0a0);
            banner(wall + k, 9.6f * i, 4.6f, .72f, 2.7f, i > 0 ? LAPIS : PLUM, GILDED);
        }
    Face *south = wall + SOUTH_WALL;
    for (int k = -1; k <= 1; k += 2) {
        banner(south, 10.4f * k, 4.7f, .7f, 3, CRIMSON, GILDED);
        painting(south, 5.2f * k, 2.2f, 1.05f, 1.3f, 9 + k, GILDED);
        for (int i = 0; i < 2; i++) { // The corners: a chest, a heap and something growing
            float z = i ? 7.4f : -7.4f;
            chest(12 * k, z, k, i ? 0x7a3f38 : 0x3f5a80);
            goldHeap(11.35f * k, z + (i ? 1.05f : -1.05f) * .7f, k + 2 * i);
            float x = 11.9f * k, Z = i ? 10.7f : -10.7f;
            taper(x, 0, Z, .34f, .46f, .56f, 10, LAPIS);
            taper(x, .3f, Z, .455f, .47f, .07f, 10, GILDED);
            taper(x, .56f, Z, .5f, .46f, .08f, 10, GILDED);
            limb((V){x, .6f, Z}, (V){x, 1.4f, Z}, .06f, .05f, 5, 0x7a5a40);
            for (int j = 0; j < 3; j++)
                ellipsoid((V){x, 1.2f + .42f * j, Z}, .56f - .13f * j, .6f, j % 2 ? 0x4f9a5a : 0x5faa66, 9);
            for (int j = 0; j < 7; j++) {
                float a = j * 2.4f, r = .5f - .05f * j;
                taper(x + r * sinf(a), 1.38f + .13f * j, Z + r * cosf(a), .07f, .05f, .09f, 6, 0xffb03a);
            }
        }
    }
    // Up to the cottage: a grand front door, for a hole in the floor
    doorway(south, 0, 1.05f, 2.5f, 0xf0dcc0, PLUM, GILDED);
    sunCrest(south, 0, 4.4f, .1f, .56f, 0xffdc86);
    box3(0, 0, -11.35f, 1.7f, .16f, .65f, MARBLE);
    box3(0, .16f, -11.62f, 1.4f, .14f, .38f, MARBLE);
    box3(0, .012f, -10.62f, 1.72f, .16f, .07f, GILDED);
    // The keeper's desk: a ledger, a lamp and a rack of dusters
    box3(5, 0, -9.4f, .7f, .7f, .36f, 0x7a4636);
    box3(5, .7f, -9.4f, .78f, .07f, .42f, 0xa8644a);
    for (int k = -1; k <= 1; k++)
        box3(5 + .44f * k, .16f, -9.03f, .18f, .4f, .02f, 0x9a5a42), taper(5 + .44f * k, .36f, -8.99f, .025f, .025f, .04f, 5, GILDED);
    box3(4.8f, .78f, -9.4f, .26f, .04f, .19f, 0xfff4dc);
    box3(4.8f, .77f, -9.4f, .29f, .025f, .22f, CRIMSON);
    taper(5.5f, .77f, -9.5f, .12f, .05f, .06f, 8, GILDED);
    limb((V){5.5f, .8f, -9.5f}, (V){5.5f, 1.1f, -9.5f}, .02f, .02f, 5, GILDED);
    taper(5.5f, 1.06f, -9.5f, .19f, .1f, .2f, 9, EMERALD);
    for (int i = 0; i < 4; i++) { // Susan, Brenda, Little Pat and the good one
        static const Color fluff[] = {0xf08ab0, 0x8ad0f0, 0xffd66e, 0xc8a0f0};
        float x = 6.15f + .22f * i;
        limb((V){x, .2f, -11.6f}, (V){x, 1.1f, -11.72f}, .02f, .02f, 4, 0x8a5a3a);
        for (int j = 0; j < 3; j++)
            taper(x, 1.02f + .11f * j, -11.7f, .06f + .05f * (j == 1), .11f - .03f * j, .13f, 7, shade(fluff[i], .9f + .1f * j));
    }
    // Somewhere to sit and look
    for (int k = -1; k <= 1; k += 2) {
        box3(2.6f * k, .3f, 6.4f, .42f, .16f, 1, PLUM);
        box3(2.6f * k, .25f, 6.4f, .45f, .07f, 1.05f, GILDED);
        for (int i = 0; i < 4; i++)
            taper(2.6f * k + (i & 1 ? .34f : -.34f), 0, 6.4f + (i & 2 ? .88f : -.88f), .04f, .07f, .26f, 6, GILDED);
    }
    chandelier(0, 4.6f, 0, 1.7f, 8.9f, GILDED, 0xffe6a0);
    for (int k = -1; k <= 1; k += 2)
        for (int j = -1; j <= 1; j += 2)
            chandelier(6.9f * k, 4.5f, 4.05f * j - .2f, .8f, 8, GILDED, 0xffe6a0);
}
static void mole(V at, float yaw, float t, bool busy) {
    Stand q = {at, sinf(yaw), cosf(yaw), 1.12f, 1};
    float dust = busy ? sinf(t * 5) : sinf(t * 1.2f) * .2f;
    part(&q, (V){0, .05f, 0}, (V){0, .34f, 0}, .23f, .27f, 11, MOLEFUR);
    part(&q, (V){0, .34f, 0}, (V){0, .7f, .02f}, .27f, .17f, 11, MOLEFUR);
    part(&q, (V){0, .1f, .04f}, (V){0, .36f, .05f}, .235f, .27f, 11, CRIMSON); // The waistcoat
    part(&q, (V){0, .36f, .05f}, (V){0, .56f, .06f}, .27f, .205f, 11, 0xc43a54);
    part(&q, (V){0, .14f, .2f}, (V){0, .5f, .19f}, .1f, .08f, 8, 0xfff0dc);
    for (int i = 0; i < 3; i++)
        part(&q, (V){.1f, .2f + .12f * i, .27f - .02f * i}, (V){.1f, .2f + .12f * i, .3f - .02f * i}, .024f, .018f, 6, GILDED);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.1f * k, .02f, .06f}, (V){.12f * k, .03f, .24f}, .08f, .06f, 7, SNOUT);
        part(&q, (V){.05f * k, .58f, .21f}, (V){.13f * k, .55f + .02f * k, .2f}, .05f, .035f, 5, LAPIS); // A bow tie
    }
    part(&q, (V){0, .57f, .2f}, (V){0, .57f, .245f}, .028f, .028f, 5, GILDED);
    Stand head = q;
    head.o = in(&q, 0, .7f + .012f * sinf(t * 1.4f), .03f);
    part(&head, (V){0, .02f, -.05f}, (V){0, .1f, .04f}, .18f, .17f, 11, MOLEFUR);
    part(&head, (V){0, .1f, .04f}, (V){0, .06f, .24f}, .17f, .07f, 10, shade(MOLEFUR, 1.12f));
    part(&head, (V){0, .06f, .23f}, (V){0, .065f, .3f}, .06f, .035f, 7, SNOUT);
    for (int k = -1; k <= 1; k += 2) {
        for (int i = 0; i < 8; i++) // Very round spectacles
            part(&head, (V){.085f * k + .058f * sinf(i * .785f), .155f + .058f * cosf(i * .785f), .2f}, (V){.085f * k + .058f * sinf(i * .785f + .785f), .155f + .058f * cosf(i * .785f + .785f), .2f}, .011f, .011f, 4, GILDED);
        bool blink = fmodf(t, 4.6f) < .13f;
        part(&head, (V){.085f * k, .155f, .17f}, (V){.085f * k, .155f, .196f}, blink ? .006f : .026f, blink ? .006f : .024f, 6, INKY);
        for (int i = -1; i <= 1; i++)
            part(&head, (V){.04f * k, .05f, .24f}, (V){.17f * k, .05f + .035f * i, .22f}, .006f, .003f, 3, 0xe8e0f0);
    }
    part(&q, (V){-.22f, .48f, .06f}, (V){-.3f, .34f, .22f}, .07f, .055f, 7, MOLEFUR);
    part(&q, (V){-.3f, .34f, .22f}, (V){-.3f, .32f, .31f}, .075f, .06f, 7, SNOUT);
    V hand = {.32f + .05f * dust, .56f + .04f * dust, .26f};
    part(&q, (V){.22f, .48f, .06f}, hand, .07f, .055f, 7, MOLEFUR);
    part(&q, hand, (V){hand.x, hand.y + .02f, hand.z + .08f}, .075f, .06f, 7, SNOUT);
    V tip = {hand.x + .2f * dust, hand.y + .46f, hand.z + .1f}; // Susan
    part(&q, hand, tip, .018f, .018f, 5, 0x8a5a3a);
    for (int i = 0; i < 5; i++)
        part(&q, tip, (V){tip.x + .11f * sinf(i * 1.257f + dust), tip.y + .13f, tip.z + .11f * cosf(i * 1.257f)}, .06f, .035f, 6, i % 2 ? 0xf08ab0 : 0xf8a8c8);
    contact(TREASURE_HALL, at.x, at.z, .4f, .36f, 150);
    stats.actors++;
}
void treasureScene(const Game *g) {
    musicBox(g);
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    for (int i = 0; i < ODDITIES; i++) {
        const Site *s = sites + PLINTH + i;
        if (treasured(p, i) && inView(s->x, s->z, 1)) {
            oddThing(i, (V){s->x, 1.02f, s->z}, 1, t + i);
            int first = nv; // Its own small light, turning slowly
            for (int k = 0; k < 3; k++) {
                float a = t * .8f + k * 2.094f + i, up = 1.5f + .2f * sinf(t * 1.3f + k * 2 + i);
                taper(s->x + .42f * sinf(a), up, s->z + .42f * cosf(a), .003f, .022f, .035f, 4, 0xffe9a0);
                taper(s->x + .42f * sinf(a), up + .035f, s->z + .42f * cosf(a), .022f, .003f, .035f, 4, 0xffffff);
            }
            aglow(first);
        }
        if (inView(s->x, s->z, 1.4f))
            glowPool(TREASURE_HALL, s->x, s->z - .3f, treasured(p, i) ? 1.5f : 1.1f, treasured(p, i) ? 130 : 70, 0xffe6a8);
    }
    for (int k = 0; k < ARMS; k++) {
        const Site *s = sites + ARM_ARCH + k;
        if (!ownsArm(p, k) || !inView(s->x, 11.4f, 1.4f))
            continue;
        static const float lift[ARMS] = {.86f, 1.72f, 1.5f, 1.1f};
        armOnShow(k, (V){s->x, lift[k] + .03f * sinf(t * 1.1f + k), 11.3f}, k == NUMBER_NINE ? PI + .3f * sinf(t * .6f) : t * .5f);
        glowPool(TREASURE_HALL, s->x, 10.6f, 1.6f, 120, 0xffe6a8);
    }
    Face west = inside(WEST_WALL, places[TREASURE_HALL].width, 0), east = inside(EAST_WALL, places[TREASURE_HALL].width, 0);
    for (int i = 0; i < SET_SIZE; i++) {
        if (p->keeping >> i & 1) {
            float side = i % 2 ? 1 : -1, y = 1.45f + .5f * (i / 2);
            V tip = upon(&west, side * (1.35f - .22f * (i / 2)), y + .42f, .4f);
            bool rung = g->trove.tune && SET_SIZE - g->trove.tune == i;
            smallBell(tip, .72f, bellInk[i], (rung ? .5f : .06f) * sinf(t * (rung ? 14 : 1.4f) + i));
        }
        if (p->keeping >> (ODD_SOCKS * SET_SIZE + i) & 1) {
            V m = upon(&east, -1.35f + .9f * (i % 4), 2.58f - 1.05f * (i / 4), .5f);
            // They hang along the wall, so the toes point the same way as the wall does
            Stand q = {m, 1, 0, 1, 1};
            Color a = sockInk[i][0], b = sockInk[i][1];
            float sway = .04f * sinf(t * 1.1f + i);
            part(&q, (V){0, .02f, 0}, (V){0, -.08f, 0}, .1f, .1f, 7, b);
            for (int k = 0; k < 3; k++)
                part(&q, (V){sway * k * .3f, -.08f - .13f * k, 0}, (V){sway * (k + 1) * .3f, -.21f - .13f * k, 0}, .09f, .092f, 7, k % 2 ? b : a);
            part(&q, (V){sway, -.47f, 0}, (V){sway, -.53f, .16f}, .1f, .085f, 7, a);
            part(&q, (V){sway, -.53f, .16f}, (V){sway, -.54f, .28f}, .085f, .05f, 7, b);
            for (int k = -1; k <= 1; k += 2)
                part(&q, (V){0, .07f, .05f * k}, (V){0, -.05f, .06f * k}, .018f, .022f, 4, 0xd8a868);
        }
        if (p->keeping >> (PAINTED_STONES * SET_SIZE + i) & 1) {
            float a = (i + .5f) * PI / 4;
            paintedStone((V){1.76f * sinf(a), .43f, 1.76f * cosf(a)}, .82f, i, a, t);
        }
    }
    int first = nv;
    if (setShown(p, PAINTED_STONES)) { // Up it comes
        for (int i = 0; i < 10; i++) {
            float a = i * PI / 5 + .1f * sinf(t), b = 0;
            V was = {0, 1.6f, 0};
            for (int k = 1; k < 5; k++) {
                b = k * .25f;
                V to = {1.05f * b * sinf(a), 1.6f + 1.5f * b - 2.75f * b * b, 1.05f * b * cosf(a)};
                limb(was, to, .032f, .026f, 4, (k + i + (int)(t * 9)) % 3 ? 0x9fdcf4 : 0xf4ffff);
                was = to;
            }
        }
        for (int i = 0; i < 3; i++) {
            float r = .9f + .55f * fmodf(t * .4f + i / 3.f, 1);
            for (int k = 0; k < 14; k++) {
                float a = k * PI / 7, b = a + PI / 9;
                limb((V){r * sinf(a), .412f, r * cosf(a)}, (V){r * sinf(b), .412f, r * cosf(b)}, .012f, .012f, 3, 0xbfeaff);
            }
        }
        aglow(first);
    } else
        for (int i = 0; i < 4; i++) // Drip
            if (fmodf(t + i * .8f, 3.2f) < .5f)
                taper(.7f * sinf(i * 1.6f), 1.16f - 1.7f * fmodf(t + i * .8f, 3.2f), .7f * cosf(i * 1.6f), .02f, .01f, .05f, 5, 0xbfeaff);
    glowPool(TREASURE_HALL, 0, 0, 5, 90, 0xffe6a8);
    glowPool(TREASURE_HALL, 0, -8.4f, 2.6f, 80, 0xffd98a);
    float x = p->x - 3.6f, z = p->z + 7.6f;
    bool near = dist(x, z) < 4.5f;
    noteFace(g, MOLE_FACE, (V){3.6f, 0, -7.6f}, true);
    mole((V){3.6f, 0, -7.6f}, near ? atan2f(x, z) : -.7f, t, !near);
    if (cellarGuest(p)) {
        static const Guest who[GUESTS_SHOWN] = {{4, 2, 3, 5, 4, BEACH_COAT}, {1, 5, 1, 3, 2, NIGHTCOAT}, {6, 3, 2, 1, 5, STILL_SMALL}, {5, 1, 4, 2, 1, LAMP_CAPE}};
        figure(g, who[guestToday(p)], (V){-4, 0, -7.4f}, .5f, 4, 210 + guestToday(p));
    }
    first = nv;
    for (int i = 0; i < 26; i++) { // Gold dust. There's never any other sort in here now
        float a = noise(i) * 6.28f + t * .05f, r = 11 * noise(i + 40), y = 1 + 3.8f * fmodf(noise(i + 80) + t * .02f, 1);
        taper(r * sinf(a), y, .9f * r * cosf(a), .016f, .004f, .03f, 4, 0xffe6a0);
    }
    aglow(first);
}
// In your cottage: a corner of the rug turned back, and light coming up.
void cellarHatch(const Game *g) {
    if (!(g->p.flags & DEED))
        return;
    const float x = -2.7f, z = -3.9f;
    bool near = dist(g->p.x - x, g->p.z - z) < 2.4f;
    box3(x, .004f, z, .78f, .03f, .62f, 0x5f3a34);
    int first = nv;
    box3(x, .02f, z, .66f, .02f, .5f, near ? 0xffd98a : 0xd89a4a);
    aglow(first);
    for (int i = 0; i < 3; i++)
        box3(x, .03f, z - .34f + .3f * i, .6f, .02f, .09f, shade(MARBLE, .7f + .14f * i));
    float up = near ? .82f : .34f, s = sinf(up), c = cosf(up); // The lid
    V a = {x - .7f, .05f, z + .54f}, b = {x + .7f, .05f, z + .54f}, d = {x + .7f, .05f + 1.08f * s, z + .54f - 1.08f * c + .5f * s}, e = {x - .7f, d.y, d.z};
    quad(a, b, d, e, 0x9a6242);
    const float under = .03f / sqrtf(d.y * d.y + (d.z - a.z) * (d.z - a.z)); // It has a thickness, or the two sides argue
    const V down = {0, under * (d.z - a.z), -under * d.y};
    quad(addV(b, down), addV(a, down), addV(e, down), addV(d, down), 0x7a4a34);
    limb((V){x - .2f, d.y, d.z}, (V){x + .2f, d.y, d.z}, .035f, .035f, 5, GILDED);
    // Gilt round the edge, three planks, and a star, since it's the front door of a palace
    const float run = d.z - a.z, size = sqrtf(d.y * d.y + run * run), lift = .012f;
#define ON_LID(u, v) ((V){x + (u) * .7f, a.y + (v) * (d.y - a.y) - lift * run / size, a.z + (v) * run + lift * (d.y - a.y) / size})
#define STRIP(u0, v0, u1, v1, ink) quad(ON_LID(u0, v0), ON_LID(u1, v0), ON_LID(u1, v1), ON_LID(u0, v1), ink)
    STRIP(-.36f, .06f, -.32f, .94f, 0x7a4a34);
    STRIP(.32f, .06f, .36f, .94f, 0x7a4a34);
    STRIP(-1, 0, 1, .07f, GILDED);
    STRIP(-1, .93f, 1, 1, GILDED);
    STRIP(-1, .07f, -.91f, .93f, GILDED);
    STRIP(.91f, .07f, 1, .93f, GILDED);
    for (int i = 0; i < 8; i++) {
        float t = i * PI / 4, r = i & 1 ? .2f : .34f, w = .06f;
        quad(ON_LID(0, .5f), ON_LID(w * cosf(t + .6f) * 1.6f, .5f + w * sinf(t + .6f) * 1.6f), ON_LID(r * cosf(t), .5f + r * sinf(t)), ON_LID(w * cosf(t - .6f) * 1.6f, .5f + w * sinf(t - .6f) * 1.6f), 0xffd98a);
    }
#undef STRIP
#undef ON_LID
    if (near)
        glowPool(HOME, x, z, 1.5f, 120, 0xffd98a);
}
// Rowan's socks. None of them match, and nobody has ever looked prouder.
static const int hoofSock[] = {0, 3, 4, 7};
Color rowanSock(const Save *p, int leg, int band) {
    if (!setShown(p, ODD_SOCKS) || p->keeping & SOCKS_OFF)
        return 0;
    return sockInk[hoofSock[leg & 3]][band & 1];
}
void drawSocks(const Joint *feet) {
    for (int k = 0; k < 4; k++) {
        const float x = (k & 1 ? 1 : -1) * (k & 2 ? .248f : .227f), z = k & 2 ? -.559f : .491f;
        const Color *ink = sockInk[hoofSock[k]];
        for (int i = 0; i < 4; i++)
            limb(transform(feet + k, (V){x, .56f - .1f * i, z}), transform(feet + k, (V){x, .46f - .1f * i, z}), i ? .092f : .112f, i ? .09f : .1f, 6, ink[(i + 1) & 1]);
    }
}
