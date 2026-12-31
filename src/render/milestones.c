#include "dungeon.h"
#include "joinery.h"
#include "roadtime.h"
#include <string.h>

// What's by the long empty stretches of road. See src/game/milestones.c for
// where, and for what there is to read. Nothing here is saved.
enum { POST_WOOD = 0x6d4637, RAIL_WOOD = 0xa8734a, PALE_WOOD = 0xdba76b, STRAW_GOLD = 0xe5b04a, STRAW_DARK = 0xb77f35, FIELD_STONE = 0x9a939c,
       STONE_DARK = 0x746c7d, SLATE_ROOF = 0x4f6076, CLOTH_CREAM = 0xf4ead0, CLOTH_RED = 0xc4493e, CLOTH_BLUE = 0x3f7897, TAR = 0x35303c, IRON_GREY = 0x565766,
       TURF = 0x58713f, CORK = 0xd8944f, FLAX = 0xd9c79c, SEA_PALE = 0x9cc7cd, SALT_WHITE = 0xf5f2ea, ROAD_LIGHT = 0xffdc82 };
static V foot;
static float across, along; // Which way is right, and which way is the road
static V o(float u, float y, float f) {
    return (V){foot.x + u * along + f * across, foot.y + y, foot.z - u * across + f * along};
}
// A box that can face any way, standing on y
static void crate4(float u, float y, float f, float half, float high, float deep, Color c) {
    V p[8];
    for (int i = 0; i < 8; i++)
        p[i] = o(u + (i & 1 ? half : -half), y + (i & 4 ? high : 0), f + (i & 2 ? deep : -deep));
    quad(p[2], p[3], p[7], p[6], c);
    quad(p[1], p[0], p[4], p[5], shade(c, .8f));
    quad(p[3], p[1], p[5], p[7], shade(c, .9f));
    quad(p[0], p[2], p[6], p[4], shade(c, .72f));
    quad(p[6], p[7], p[5], p[4], shade(c, 1.17f));
}
static void pole(float u, float f, float y, float high, float r, Color c) {
    V a = o(u, y, f);
    taper(a.x, a.y, a.z, r, r * .84f, high, 5, c);
}
static void bar(float u, float y, float f, float u2, float y2, float f2, float r, Color c) {
    limb(o(u, y, f), o(u2, y2, f2), r, r, 5, c);
}
static void round4(float u, float y, float f, float r, float top, float high, int n, Color c) {
    V a = o(u, y, f);
    taper(a.x, a.y, a.z, r, top, high, n, c);
}
static void roadLamp(float u, float y, float f, bool lit) {
    round4(u, y - .06f, f, .16f, .16f, .06f, 6, IRON_GREY);
    int first = nv;
    round4(u, y, f, .12f, .13f, .24f, 6, lit ? ROAD_LIGHT : SEA_PALE);
    if (lit)
        for (int i = first; i < nv; i++)
            verts[i].a = 0;
    round4(u, y + .24f, f, .19f, .03f, .15f, 6, IRON_GREY);
}
static void hayrick(bool done) {
    round4(0, -.3f, 0, 1.08f, 1.2f, 1.7f, 9, STRAW_GOLD);
    round4(0, 1.4f, 0, 1.28f, done ? .1f : .72f, done ? 1.25f : .6f, 9, done ? STRAW_DARK : STRAW_GOLD);
    for (int i = 0; i < 2; i++)
        round4(0, .42f + .55f * i, 0, 1.15f + .05f * i, 1.17f + .05f * i, .07f, 9, STRAW_DARK);
    if (done) {
        round4(0, 2.55f, 0, .34f, .32f, .05f, 8, PALE_WOOD);
        round4(0, 2.6f, 0, .18f, .15f, .2f, 8, PALE_WOOD);
        return;
    }
    for (int s = -1; s <= 1; s += 2)
        bar(.75f + .2f * s, -.05f, 1.45f, .75f + .2f * s, 2.35f, .85f, .045f, RAIL_WOOD);
    for (int i = 0; i < 6; i++)
        bar(.55f, .3f + .34f * i, 1.36f - .085f * i, .95f, .3f + .34f * i, 1.36f - .085f * i, .03f, PALE_WOOD);
    bar(-.95f, -.1f, 1.35f, -.7f, 1.75f, 1, .035f, POST_WOOD); // The fork, and the hat on it
    round4(-.7f, 1.7f, 1, .3f, .28f, .05f, 8, PALE_WOOD);
    round4(-.7f, 1.75f, 1, .16f, .13f, .18f, 8, PALE_WOOD);
    round4(1.5f, -.05f, .6f, .5f, .1f, .35f, 7, STRAW_GOLD);
}
static void woodpile(int k, bool night, bool done) {
    for (int s = -1; s <= 1; s += 2)
        for (int d = -1; d <= 1; d += 2)
            pole(1.3f * s, .32f * d - .25f, -.2f, 1.5f, .07f, POST_WOOD);
    int rows = night && !done && mileposts[k].z < 100 ? 3 : 4;
    for (int r = 0; r < rows; r++)
        for (int i = 0; i < 8 - r % 2; i++) {
            float u = -1.05f + .3f * i + .15f * (r % 2), y = .14f + .26f * r;
            bool ash = u > 0;
            limb(o(u, y, -.65f), o(u, y, .2f), .15f, .145f, 6, ash ? 0xb9a38c : 0x7a5140);
            V e = o(u, y, .205f);
            limb(e, o(u, y, .225f), .115f, .1f, 6, ash ? 0xf0dcb4 : 0xe0ac6e);
        }
    crate4(0, 1.3f, -.22f, 1.5f, .07f, .62f, SLATE_ROOF);
    round4(.85f, -.1f, .95f, .32f, .29f, .5f, 8, 0x7a5140); // Block and axe
    round4(.85f, .4f, .95f, .27f, .27f, .02f, 8, 0xe0ac6e);
    bar(.8f, .42f, .95f, 1.35f, .95f, 1.05f, .035f, PALE_WOOD);
    crate4(.8f, .4f, .95f, .05f, .2f, .13f, IRON_GREY);
    crate4(-.95f, .62f, .3f, .3f, .4f, .025f, INKY);
    for (int i = 0; i < 3; i++)
        crate4(-.95f, .72f + .1f * i, .33f, .22f - .04f * i, .025f, .006f, CLOTH_CREAM);
}
static void cloth(float u, float top, float half, float drop, float t, int seed, Color c) {
    V last[2], back[2];
    for (int j = 0; j <= 3; j++) {
        float swing = .055f * j * sinf(t * 1.7f + seed * 1.3f - .7f * j) + .05f * j;
        V a = o(u - half, top - drop * j / 3, swing), b = o(u + half, top - drop * j / 3, swing);
        V p = o(u - half, top - drop * j / 3, swing - .014f), q = o(u + half, top - drop * j / 3, swing - .014f);
        if (j) {
            quad(last[0], last[1], b, a, shade(c, 1.05f - .06f * j));
            // The far side hangs a finger behind, or the two of them shimmer.
            quad(back[1], back[0], p, q, shade(c, .8f));
        }
        last[0] = a, last[1] = b, back[0] = p, back[1] = q;
    }
}
static void washing(int k, bool night, float t) {
    const bool sea = mileposts[k].z < -400;
    for (int s = -1; s <= 1; s += 2) {
        pole(1.95f * s, 0, -.3f, 2.35f, .075f, POST_WOOD);
        bar(1.95f * s - .3f, 1.9f, 0, 1.95f * s + .3f, 1.9f, 0, .045f, RAIL_WOOD);
    }
    bar(-1.95f, 1.88f, 0, 0, 1.8f, 0, .016f, FLAX);
    bar(0, 1.8f, 0, 1.95f, 1.88f, 0, .016f, FLAX);
    crate4(1.2f, -.02f, .75f, .36f, .3f, .25f, STRAW_DARK);
    crate4(1.2f, .27f, .75f, .3f, .06f, .2f, night && !sea ? CLOTH_CREAM : POST_WOOD);
    if (sea) {
        for (int i = 0; i < 4; i++) {
            float u = -1.35f + .9f * i;
            Color c = i % 2 ? 0xe9b53b : 0xd9853a;
            cloth(u, 1.82f, .27f, .95f, t, i, c);
            for (int s = -1; s <= 1; s += 2)
                bar(u + .26f * s, 1.72f, .02f, u + .3f * s + .22f, 1.2f, .12f, .07f, c);
        }
        if (night)
            roadLamp(0, 1.42f, .05f, true);
        return;
    }
    if (night) {
        cloth(-.6f, 1.82f, .08f, .5f, t, 1, CLOTH_RED);
        return;
    }
    static const Color shirt[] = {0xe5e9ea, 0x7fb0c0, 0xe7c06d};
    for (int i = 0; i < 3; i++) {
        float u = -1.5f + .52f * i;
        cloth(u, 1.82f, .18f, .6f, t, i, shirt[i]);
        for (int s = -1; s <= 1; s += 2)
            bar(u + .17f * s, 1.76f, .01f, u + .26f * s, 1.42f, .06f, .05f, shirt[i]);
    }
    cloth(.42f, 1.8f, .46f, .8f, t, 5, CLOTH_CREAM);
    cloth(.42f, 1.32f, .465f, .12f, t, 5, CLOTH_RED);
    for (int s = 0; s < 2; s++) {
        cloth(1.2f + .3f * s, 1.84f, .1f, 1.02f, t, 7 + s, s ? 0x9d5a86 : 0xa8648f);
        bar(1.2f + .3f * s, .86f, .15f, 1.2f + .3f * s, .84f, .42f, .09f, 0xf2cf6a);
    }
}
static void skeps(float t, bool night) {
    crate4(0, .5f, 0, 1.5f, .08f, .42f, RAIL_WOOD);
    for (int s = -1; s <= 1; s += 2)
        crate4(1.2f * s, -.2f, 0, .09f, .7f, .32f, POST_WOOD);
    for (int i = -1; i <= 1; i++) {
        float u = i * .95f;
        for (int j = 0; j < 5; j++)
            round4(u, .58f + .15f * j, 0, .39f - .014f * j * j, .38f - .014f * (j + 1) * (j + 1), .15f, 9, j % 2 ? STRAW_DARK : STRAW_GOLD);
        round4(u, 1.33f, 0, .1f, .04f, .12f, 6, STRAW_DARK);
        crate4(u, .6f, .37f, .1f, .1f, .03f, TAR);
    }
    crate4(1.5f, .6f, .35f, .2f, .28f, .02f, CLOTH_CREAM);
    for (int i = 0; i < 6 && !night; i++) {
        float a = t * (1.1f + .13f * i) + i * 2.1f, u = -.95f + .95f * (i % 3) + .5f * sinf(a);
        V b = o(u, 1.05f + .3f * sinf(a * 1.7f), .7f + .35f * cosf(a * 1.3f));
        limb(b, (V){b.x + .06f, b.y, b.z}, .035f, .03f, 5, 0xf2b933);
    }
}
static void dryWall(int k, bool done, bool night) {
    static const float jig[] = {.02f, -.05f, .06f, -.02f, .04f, -.06f, .03f};
    for (int r = 0; r < 4; r++)
        for (int i = 0; i < 7; i++) {
            float u = -1.95f + .62f * i + .3f * (r % 2);
            if (!r && i == 4)
                continue; // For the hedgehog
            if (!done && u > 1.6f - .55f * r)
                continue;
            int j = (i * 3 + r * 5) % 7;
            crate4(u, r * .29f - (r ? 0 : .15f), jig[j], .29f + jig[j] * .3f, .28f + (r ? 0 : .15f), .3f - .025f * r, j % 3 ? FIELD_STONE : STONE_DARK);
        }
    crate4(-.1f, 1.16f, 0, done ? 1.95f : 1.1f, .1f, .26f, STONE_DARK);
    if (!done)
        for (int i = 0; i < 6; i++)
            crate4(1.45f + .3f * (i % 3), -.1f + .2f * (i / 3), .75f - .25f * (i / 3), .16f, .26f, .15f, i % 2 ? FIELD_STONE : STONE_DARK);
    if (mileposts[k].z > 100) { // The guard's old post, with its hook
        pole(-2.05f, 0, -.3f, 2.4f, .1f, POST_WOOD);
        bar(-2.05f, 1.95f, 0, -1.6f, 1.95f, 0, .035f, IRON_GREY);
        if (done)
            roadLamp(-1.62f, 1.6f, 0, night);
    }
}
static void viewBench(void) {
    crate4(0, .44f, 0, .95f, .07f, .27f, RAIL_WOOD);
    crate4(-.42f, .512f, .02f, .27f, .006f, .2f, PALE_WOOD); // Worn, in one place
    for (int i = 0; i < 2; i++)
        crate4(0, .68f + .22f * i, -.3f - .03f * i, .95f, .15f, .03f, RAIL_WOOD);
    for (int s = -1; s <= 1; s += 2) {
        crate4(.82f * s, -.2f, 0, .055f, .65f, .22f, POST_WOOD);
        crate4(.92f * s, .5f, -.3f, .05f, .62f, .045f, POST_WOOD);
        crate4(.92f * s, .74f, -.02f, .06f, .05f, .3f, PALE_WOOD);
    }
    crate4(.92f, .795f, .02f, .035f, .008f, .16f, BRASSY);
}
static void netRack(int k, bool done, bool night, float t) {
    const bool gull = mileposts[k].z < -400;
    for (int s = -1; s <= 1; s += 2) {
        bar(1.7f * s, -.2f, .45f, 1.7f * s, 1.85f, 0, .065f, POST_WOOD);
        bar(1.7f * s, -.2f, -.45f, 1.7f * s, 1.85f, 0, .065f, POST_WOOD);
    }
    bar(-1.95f, 1.8f, 0, 1.95f, 1.8f, 0, .06f, RAIL_WOOD);
    float sway = .03f * sinf(t * 1.3f);
    for (int i = 0; i <= 10; i++) { // Crossed both ways
        float u = -1.5f + .3f * i, v = fminf(1.5f, u + .75f), w = fmaxf(-1.5f, u - .75f);
        linkBeam(o(u, 1.78f, .03f), o(v, 1.78f - 1.6f * (v - u), .3f + sway), .014f, .014f, 4, night ? CLOTH_BLUE : FLAX);
        linkBeam(o(u, 1.78f, .03f), o(w, 1.78f - 1.6f * (u - w), .3f + sway), .014f, .014f, 4, night ? CLOTH_BLUE : FLAX);
    }
    for (int i = 0; i < 6; i++)
        round4(-1.4f + .56f * i, .47f, .3f + sway, .08f, .08f, .13f, 6, i % 2 ? CORK : CLOTH_RED);
    static const Color patch[] = {CLOTH_RED, CLOTH_BLUE, 0x7ca257, 0xffc94d};
    for (int i = 0; i < 3 + done && !gull; i++)
        crate4(.55f + .13f * (i % 2), 1.02f + .11f * (i / 2), .2f, .065f, .1f, .012f, patch[i]);
    round4(-1.25f, -.05f, .95f, .25f, .3f, .42f, 8, CLOTH_BLUE);
    round4(-1.25f, .37f, .95f, .31f, .31f, .03f, 8, IRON_GREY);
    if (!gull)
        return;
    const float nod = night ? 0 : .03f * sinf(t * 2.3f); // On duty
    limb(o(.55f, 2.06f, 0), o(1.05f, 2.02f, 0), .14f, .05f, 7, 0xb9c3cc);
    limb(o(.5f, 2.02f, 0), o(.78f, 1.98f, 0), .12f, .12f, 7, SALT_WHITE);
    ball(o(.47f + (night ? .12f : 0), 2.23f + nod - (night ? .06f : 0), night ? .05f : 0), .1f, SALT_WHITE);
    limb(o(night ? .55f : .39f, 2.22f + nod, night ? .1f : 0), o(night ? .6f : .22f, 2.19f + nod, night ? .2f : 0), .035f, .01f, 5, 0xf0a83c);
    for (int s = -1; s <= 1 - 2 * night; s += 2)
        bar(.66f, 1.92f, .045f * s, .66f, 1.84f, .045f * s, .016f, 0xf0a83c);
}
static void tarredBoat(bool done) {
    enum { RIBS = 8 };
    V last[5];
    for (int i = 0; i <= RIBS; i++) {
        float k = 2.f * i / RIBS - 1, wide = .72f * (1 - .82f * k * k), high = .84f - .46f * k * k * k * k - .08f * k * k;
        V r[5] = {o(1.85f * k, .22f, wide), o(1.85f * k, .22f + high * .55f, wide * .86f), o(1.85f * k, .22f + high, 0), o(1.85f * k, .22f + high * .55f, -wide * .86f), o(1.85f * k, .22f, -wide)};
        for (int j = 0; i && j < 4; j++) {
            Color c = done || i <= RIBS / 2 ? TAR : j % 2 ? 0x9b6646 : 0xb3764e;
            quad(last[j], r[j], r[j + 1], last[j + 1], shade(c, j < 2 ? 1.05f - .12f * j : .8f));
        }
        memcpy(last, r, sizeof r);
    }
    for (int i = 0; i < RIBS; i++) { // The keel follows her
        float a = 2.f * i / RIBS - 1, b = 2.f * (i + 1) / RIBS - 1;
        bar(1.85f * a, 1.07f - .46f * a * a * a * a - .08f * a * a, 0, 1.85f * b, 1.07f - .46f * b * b * b * b - .08f * b * b, 0, .045f, done ? BRASSY : POST_WOOD);
    }
    for (int s = -1; s <= 1; s += 2) {
        crate4(1.05f * s, -.2f, 0, .1f, .55f, .62f, POST_WOOD);
        crate4(1.05f * s, .3f, 0, .12f, .06f, .7f, RAIL_WOOD);
    }
    if (done) {
        crate4(.95f, .56f, .62f, .5f, .16f, .02f, CLOTH_CREAM);
        for (int i = 0; i < 5; i++)
            crate4(.62f + .16f * i, .6f, .645f, .045f, .08f, .004f, CLOTH_BLUE);
        return;
    }
    round4(1.55f, -.05f, .95f, .2f, .22f, .36f, 8, IRON_GREY);
    round4(1.55f, .31f, .95f, .18f, .18f, .02f, 8, TAR);
    bar(1.5f, .3f, .95f, 1.75f, .75f, 1, .025f, PALE_WOOD);
}
static void clamp4(float t, bool night) {
    round4(0, -.3f, 0, 1.45f, 1.05f, .85f, 10, TURF);
    round4(0, .55f, 0, 1.05f, .4f, .65f, 10, shade(TURF, .86f));
    round4(0, 1.18f, 0, .22f, .2f, .16f, 7, TAR);
    for (int i = 0; i < 6; i++) {
        float a = i * PI / 3 + .3f;
        int first = nv;
        crate4(1.27f * sinf(a), .2f, 1.27f * cosf(a), .09f, .1f, .09f, night ? 0xff8d3a : TAR);
        if (night)
            for (int j = first; j < nv; j++)
                verts[j].a = 0;
    }
    V top = o(0, 1.35f, 0);
    steam(top.x, top.y, top.z, t, .42f);
    if (night) // It didn't work
        limb(o(1.7f, .1f, .85f), o(2.05f, .1f, .95f), .2f, .2f, 8, RAIL_WOOD);
    else {
        pole(1.75f, .85f, -.05f, .48f, .05f, POST_WOOD);
        round4(1.75f, .43f, .85f, .21f, .21f, .07f, 8, RAIL_WOOD);
    }
    bar(-1.75f, -.1f, .7f, -1.45f, 1.45f, .3f, .035f, PALE_WOOD);
    crate4(-1.78f, -.1f, .75f, .17f, .3f, .03f, IRON_GREY);
}
static void saltPans(bool done, bool night) {
    for (int i = 0; i < 4 + done; i++) {
        bool big = i == 4;
        float u = big ? 0 : -.62f + 1.24f * (i % 2), f = big ? 1.55f : -.55f + 1.1f * (i / 2), w = big ? 1.15f : .56f, d = big ? .42f : .48f;
        crate4(u, -.1f, f, w, .26f, d, RAIL_WOOD);
        crate4(u, .161f, f, w - .07f, .006f, d - .07f, i == 3 ? SALT_WHITE : night ? 0x36506f : SEA_PALE);
        if (night)
            round4(u + .1f, .168f, f, .1f, .1f, .003f, 9, 0xfff3c7);
        else if (i == 3 || i == 1)
            round4(u - .12f, .167f, f, .22f, .02f, i == 3 ? .25f : .1f, 7, SALT_WHITE);
    }
    bar(1.35f, 0, .5f, 1.6f, 1.45f, .1f, .032f, PALE_WOOD);
    crate4(1.33f, -.02f, .52f, .3f, .07f, .05f, POST_WOOD);
    for (int i = 0; i < 2 + done; i++) {
        round4(-1.5f - .1f * i, -.05f, -.3f + .55f * i, .26f, .17f, .5f, 7, CLOTH_CREAM);
        round4(-1.5f - .1f * i, .45f, -.3f + .55f * i, .1f, .16f, .12f, 7, FLAX);
    }
}
static void spokes(float u, float y, float f, bool upright, float turn, Color rim) {
    V c = o(u, y, f);
    for (int i = 0; i < 10; i++) {
        float a = turn + i * PI / 5, b = a + PI / 5;
        V p = upright ? o(u + .52f * cosf(a), y + .52f * sinf(a), f) : o(u + .3f * cosf(a) - .1f, y + .5f * sinf(a), f + .3f * cosf(a));
        V q = upright ? o(u + .52f * cosf(b), y + .52f * sinf(b), f) : o(u + .3f * cosf(b) - .1f, y + .5f * sinf(b), f + .3f * cosf(b));
        limb(p, q, .05f, .05f, 4, rim);
        if (i % 2)
            limb(c, p, .032f, .032f, 4, PALE_WOOD);
    }
    limb(o(u, y, f - .07f), o(u, y, f + .07f), .09f, .09f, 7, IRON_GREY);
}
static void looseWheel(bool done, bool night) {
    const float tip = done ? 0 : .05f;
    crate4(0, .62f - tip, 0, 1.25f, .1f, .62f, RAIL_WOOD);
    for (int s = -1; s <= 1; s += 2)
        crate4(0, .72f - tip, .6f * s, 1.25f, .34f, .035f, done ? CLOTH_RED : CLOTH_BLUE);
    crate4(-1.22f, .72f - tip, 0, .035f, .34f, .6f, done ? CLOTH_RED : CLOTH_BLUE);
    for (int i = 0; i < 4; i++)
        if (done || i != 3)
            spokes(i % 2 ? .75f : -.75f, .5f, i < 2 ? -.74f : .74f, true, .2f * i, done ? BRASSY : POST_WOOD);
    for (int s = -1; s <= 1; s += 2)
        bar(1.2f, .66f, .4f * s, 2.15f, .1f, .34f * s, .045f, RAIL_WOOD);
    if (done) {
        for (int i = 0; i < 6; i++)
            ball(o(-.85f + .42f * (i % 4), .98f + .1f * (i / 4), -.22f + .4f * (i % 2)), .2f, i % 2 ? 0xd99a4e : 0xc17f3c);
        return;
    }
    round4(.1f, .7f, 0, .8f, .45f, .5f, 7, CLOTH_CREAM); // Under a cloth
    round4(.75f, -.05f, .72f, .2f, .1f, .62f, 6, IRON_GREY);
    spokes(1.65f, .45f, 1.05f, false, .1f, POST_WOOD);
    round4(1.95f, -.2f, .85f, .42f, .22f, .72f, 6, FIELD_STONE);
    round4(.2f, -.03f, 1.15f, .13f, .13f, .16f, 7, 0x7ca257);
    if (night)
        roadLamp(-1.2f, 1.12f, .55f, true);
}
static V under(V p) {
    return (V){p.x, p.y - .12f, p.z};
}
static void refuge(int k, bool night) {
    const bool cold = mileposts[k].x > 300 || (mileposts[k].z < -225 && mileposts[k].x > 25);
    const Color roof = cold ? SLATE_ROOF : mileposts[k].z > 90 ? TURF : STRAW_DARK;
    for (int s = -1; s <= 1; s += 2) {
        pole(1.25f * s, .62f, -.3f, 2.25f, .085f, POST_WOOD);
        pole(1.25f * s, -.62f, -.3f, 2.6f, .085f, POST_WOOD);
        crate4(1.25f * s, -.1f, -.1f, .04f, 1.35f, .5f, cold ? FIELD_STONE : RAIL_WOOD);
        bar(1.25f * s, 1.4f, .6f, .85f * s, 1.95f, .6f, .045f, RAIL_WOOD);
    }
    for (int i = 0; i < 5; i++)
        crate4(0, -.1f + .42f * i, -.66f, 1.27f, .4f, .035f, cold ? i % 2 ? FIELD_STONE : STONE_DARK : i % 2 ? RAIL_WOOD : 0x9a6844);
    crate4(0, .42f, -.32f, 1.1f, .07f, .24f, PALE_WOOD);
    for (int s = -1; s <= 1; s += 2)
        crate4(.85f * s, -.15f, -.32f, .06f, .58f, .19f, POST_WOOD);
    V a = o(-1.55f, 1.92f, 1), b = o(1.55f, 1.92f, 1), c = o(1.55f, 2.42f, -.95f), d = o(-1.55f, 2.42f, -.95f);
    quad(a, b, c, d, roof);
    quad(under(d), under(c), under(b), under(a), shade(roof, .55f));
    quad(under(a), under(b), b, a, shade(roof, .82f));
    quad(under(b), under(c), c, b, shade(roof, .72f));
    quad(under(d), under(a), a, d, shade(roof, .72f));
    quad(under(c), under(d), d, c, shade(roof, .6f));
    for (int i = 1; i < 4; i++) // Courses
        bar(-1.55f, 1.95f + .125f * i, 1 - .49f * i, 1.55f, 1.95f + .125f * i, 1 - .49f * i, .035f, shade(roof, .8f));
    crate4(-.7f, .49f, -.3f, .28f, .1f, .18f, CLOTH_RED); // A folded blanket
    crate4(.8f, 1.05f, -.6f, .11f, .16f, .04f, CLOTH_BLUE);
    roadLamp(0, 1.68f, .68f, night);
    bar(0, 2.03f, .68f, 0, 2.08f, .68f, .02f, IRON_GREY);
}
void milestoneScene(const Game *g) {
    if (g->p.area != FIELD)
        return;
    const bool night = roadNight(localMinute(&g->p));
    const float t = g->poseTime * DT;
    for (int k = 0; k < milestoneCount(); k++) {
        const Milestone *s = mileposts + k;
        if (dist(eye.x - s->x, eye.z - s->z) > 95 || !inView(s->x, s->z, 3))
            continue;
        const bool done = milestoneDone(&g->p, k);
        foot = (V){s->x, surface(FIELD, s->x, s->z), s->z};
        across = sinf(s->yaw), along = cosf(s->yaw);
        switch (s->kind) {
        case HAYRICK: hayrick(done); break;
        case WOODPILE: woodpile(k, night, done); break;
        case LAUNDRY: washing(k, night || wetOut(&g->p), t); break;
        case SKEPS: skeps(t, night); break;
        case DRY_WALL: dryWall(k, done, night); break;
        case VIEW_BENCH: viewBench(); break;
        case NET_RACK: netRack(k, done, night, t); break;
        case TARRED_BOAT: tarredBoat(done); break;
        case CLAMP: clamp4(t, night); break;
        case SALT_PANS: saltPans(done, night); break;
        case LOOSE_WHEEL: looseWheel(done, night); break;
        default:
            refuge(k, night || wetOut(&g->p));
            if (night)
                glowPool(FIELD, foot.x + .9f * across, foot.z + .9f * along, 3.2f, 90, ROAD_LIGHT);
        }
        stats.actors++;
    }
}
