#include "joinery.h"
#include "thicket.h"

// Who was here, and what they were doing when they stopped. Every piece stands
// against a wall and comes out less than a stride, so nobody walks through it.
// Where each one goes is at the bottom. Add a room there, not here.
enum { SPEARS, OLD_WAITING, RANGE, OLD_LARDER, ROLLS, DESK, OLD_ARMS, NAMES, BARRICADE, DAMP, CAMP, NARROW_BED, LOCKWORK, TOOLS };
enum { OLD_STEEL = 0x9fb0c4, CLAY = 0xb8674a, MOSSY = 0x4f7a5c, SLATY = 0x5a6078, CHALKY = 0xe8e2d0, OLD_STRAW = 0xd9b46a };

// Four faces. The back is against something and nobody lies on the floor
static void block(const Face *f, float u, float y, float d, float half, float high, float deep, Color c) {
    const float o = d + 2 * deep;
    facing(f, u, y, o, half, high, c);
    quad(upon(f, u - half, y + high, o), upon(f, u + half, y + high, o), upon(f, u + half, y + high, d), upon(f, u - half, y + high, d), shade(c, 1.2f));
    for (int k = -1; k <= 1; k += 2)
        quad(upon(f, u + half * k, y, o), upon(f, u + half * k, y + high, o), upon(f, u + half * k, y + high, d), upon(f, u + half * k, y, d), shade(c, k > 0 ? .86f : .72f));
}
static void rod(const Face *f, float u, float y, float d, float v, float z, float e, float r, float t, Color c) {
    linkBeam(upon(f, u, y, d), upon(f, v, z, e), r, t, 4, c);
}
static void lump(V m, float r, Color c) {
    linkBeam((V){m.x, m.y - r * .7f, m.z}, (V){m.x, m.y + r * .1f, m.z}, r * .7f, r, 5, c);
    linkBeam((V){m.x, m.y + r * .1f, m.z}, (V){m.x, m.y + r, m.z}, r, 0, 5, shade(c, 1.1f));
}
static void tub(V m, float r, float top, float h, int n, Color c) { // The lid is a cap, the bottom is on something
    limb(m, (V){m.x, m.y + h, m.z}, r, top, n, c);
}
static void candle(const Face *f, float u, float y, float d, float high) {
    V m = upon(f, u, y, d);
    linkBeam((V){m.x, y, m.z}, (V){m.x, y + .03f + high, m.z}, .05f, .036f, 4, LINEN);
    linkBeam((V){m.x, y + .03f + high, m.z}, (V){m.x, y + .16f + high, m.z}, .04f, 0, 4, 0xffe9a0);
}
static void bootsAt(const Face *f, float u, float d, Color c) {
    for (int k = -1; k <= 1; k += 2) {
        rod(f, u + .1f * k, .02f, d, u + .1f * k, .3f, d, .07f, .075f, c);
        rod(f, u + .1f * k, .06f, d, u + .1f * k, .05f, d + .16f, .065f, .05f, c);
    }
}
static void helmet(const Face *f, float u, float y, float d, Color c) {
    V m = upon(f, u, y, d);
    tub((V){m.x, y, m.z}, .19f, .17f, .16f, 7, c);
    tub((V){m.x, y + .16f, m.z}, .17f, .03f, .13f, 7, shade(c, 1.12f));
    facing(f, u, y + .04f, d + .19f, .1f, .03f, INKY);
}
static void spears(const Face *f, float u, Color c) { // A guard room is a rack, a list and somewhere to sit
    for (int k = -1; k <= 1; k += 2)
        block(f, u + .95f * k, 0, .05f, .06f, 1.9f, .1f, OAKDARK);
    block(f, u, .28f, .06f, .95f, .07f, .16f, OAK);
    block(f, u, 1.25f, .06f, .95f, .06f, .1f, OAK);
    for (int i = 0; i < 5; i++) {
        float x = u - .72f + .36f * i;
        if (i == 3) // Somebody took theirs
            continue;
        rod(f, x, .36f, .24f, x + .03f, 1.72f, .16f, .025f, .022f, HONEYPINE);
        rod(f, x + .03f, 1.72f, .16f, x + .035f, 2.02f, .15f, .06f, .004f, OLD_STEEL);
    }
    block(f, u, 1.82f, .04f, 1.02f, .05f, .2f, OAKDARK);
    helmet(f, u - .55f, 1.87f, .23f, OLD_STEEL);
    helmet(f, u + .6f, 1.87f, .23f, c);
}
static void waiting(const Face *f, float u, Color c) { // A bench. A cloak, boots and a mug nobody came back for
    block(f, u, .42f, .08f, .95f, .07f, .19f, OAK);
    for (int k = -1; k <= 1; k += 2)
        block(f, u + .78f * k, 0, .12f, .06f, .42f, .14f, OAKDARK);
    block(f, u - .5f, .49f, .14f, .27f, .09f, .13f, c);
    block(f, u - .47f, .58f, .15f, .24f, .07f, .12f, shade(c, .82f));
    V m = upon(f, u + .42f, .49f, .28f);
    tub((V){m.x, m.y, m.z}, .075f, .085f, .17f, 7, CLAY);
    bootsAt(f, u + .05f, .3f, 0x5a4038);
    for (int i = 0; i < 3; i++) { // Pegs
        rod(f, u - .6f + .6f * i, 1.6f, .04f, u - .6f + .6f * i, 1.64f, .18f, .025f, .03f, BRASSY);
        if (i != 1)
            continue;
        rod(f, u, 1.6f, .14f, u, .95f, .14f, .1f, .2f, shade(c, .92f));
        rod(f, u, .95f, .14f, u, .9f, .14f, .21f, .2f, OLD_STRAW);
    }
}
static void range(const Face *f, float u, Color c) { // Enough soup for whoever was on shift
    block(f, u, 0, .04f, .95f, .62f, .24f, 0x6e5a5a);
    block(f, u, .62f, .02f, 1.03f, .09f, .27f, 0x8a7470);
    facing(f, u, .1f, .53f, .36f, .36f, INKY);
    for (int i = -1; i <= 1; i++)
        rod(f, u + .16f * i, .14f, .52f, u + .16f * i + .05f, .2f, .56f, .06f, .05f, i ? 0x54403c : 0xc4633a);
    V m = upon(f, u - .4f, .71f, .3f);
    tub((V){m.x, m.y, m.z}, .2f, .25f, .27f, 7, 0x4a4456);
    tub((V){m.x, m.y + .27f, m.z}, .27f, .25f, .04f, 7, OLD_STEEL);
    m = upon(f, u + .42f, .71f, .3f);
    tub((V){m.x, m.y, m.z}, .17f, .2f, .16f, 7, c);
    rod(f, u + .62f, .8f, .3f, u + .95f, .84f, .3f, .025f, .025f, OAKDARK);
    rod(f, u - .9f, 1.62f, .12f, u + .9f, 1.62f, .12f, .022f, .022f, BRASSY);
    for (int i = 0; i < 5; i++) { // Ladle, pan, ladle, pan
        float x = u - .7f + .35f * i;
        rod(f, x, 1.62f, .12f, x, 1.3f, .12f, .016f, .016f, OLD_STEEL);
        if (i % 2)
            limb(upon(f, x, 1.2f, .07f), upon(f, x, 1.2f, .16f), .14f, .16f, 9, i == 1 ? 0xc48a48 : OLD_STEEL);
        else
            lump(upon(f, x, 1.26f, .13f), .06f, BRASSY);
    }
}
static void larder(const Face *f, float u, Color c) {
    for (int k = -1; k <= 1; k += 2)
        block(f, u + .9f * k, 0, .04f, .05f, 1.95f, .18f, OAKDARK);
    for (int s = 0; s < 3; s++) {
        block(f, u, .32f + .6f * s, .04f, .88f, .045f, .18f, OAK);
        for (int i = 0; i < 4; i++) {
            int n = (i * 3 + s * 2) % 5;
            float x = u - .63f + .4f * i;
            V m = upon(f, x, .365f + .6f * s, .22f);
            if (n == 0)
                continue; // Eaten
            if (n == 1) {
                tub((V){m.x, m.y, m.z}, .13f, .15f, .2f, 7, OLD_STRAW);
                lump((V){m.x, m.y + .22f, m.z}, .11f, 0xc9885a);
            } else
                tub(m, .13f, .11f, .24f + .06f * (n % 3), 6, n == 2 ? c : n == 3 ? 0xd98a5a : 0x7fae72);
        }
    }
    for (int i = 0; i < 3; i++) // Onions
        lump(upon(f, u + .74f + .03f * (i % 2), 1.45f - .13f * i, .42f), .075f, i % 2 ? 0xd9a45a : 0xc98048);
}
static void rolls(const Face *f, float u, Color c) { // Pigeonholes, most of them full
    block(f, u, .1f, .03f, 1.02f, 1.86f, .03f, OAKDARK);
    for (int i = 0; i <= 3; i++) {
        block(f, u - 1 + .667f * i, .1f, .05f, .03f, 1.86f, .16f, OAK);
        block(f, u, .1f + .6f * i, .05f, 1.02f, .04f, .17f, OAK);
    }
    for (int i = 0; i < 9; i++)
        for (int k = 0; k < 2 + (i % 4 == 1); k++) {
            if (i == 5)
                continue;
            float x = u - .85f + .667f * (i % 3) + .19f * k, y = .23f + .6f * (i / 3) + (k == 1 ? .1f : 0);
            limb(upon(f, x, y, .1f), upon(f, x, y, .34f + .04f * ((i + k) % 3)), .09f, .09f, 5, k == 1 ? c : i % 2 ? 0xead7ac : 0xd6bf8c);
        }
    rod(f, u + .12f, .07f, .5f, u + .52f, .07f, .44f, .06f, .06f, 0xead7ac); // One got out
}
static void desk(const Face *f, float u, Color c) {
    block(f, u, .78f, .04f, .8f, .06f, .24f, HONEYPINE);
    for (int k = -1; k <= 1; k += 2)
        block(f, u + .7f * k, 0, .1f, .05f, .78f, .16f, OAKDARK);
    block(f, u - .1f, .84f, .12f, .3f, .05f, .15f, c); // An open ledger
    for (int k = -1; k <= 1; k += 2)
        block(f, u - .1f + .14f * k, .89f, .14f, .13f, .02f, .13f, LINEN);
    for (int i = 0; i < 4; i++)
        quad(upon(f, u - .33f, .915f, .17f + .055f * i), upon(f, u - .16f, .915f, .17f + .055f * i), upon(f, u - .16f, .915f, .19f + .055f * i), upon(f, u - .33f, .915f, .19f + .055f * i), INKY);
    V m = upon(f, u + .4f, .84f, .3f);
    tub((V){m.x, m.y, m.z}, .06f, .045f, .09f, 7, INKY);
    rod(f, u + .4f, .9f, .3f, u + .52f, 1.2f, .24f, .012f, .03f, LINEN);
    candle(f, u - .62f, .84f, .24f, .13f);
    block(f, u, 1.35f, .03f, .52f, .42f, .02f, OAK); // Notes pinned over it
    for (int i = 0; i < 3; i++) {
        facing(f, u - .32f + .32f * i, 1.41f + .04f * (i % 2), .085f, .12f, .26f, i == 1 ? 0xf6ecd2 : 0xe0cda0);
        lump(upon(f, u - .32f + .32f * i, 1.64f + .04f * (i % 2), .1f), .022f, 0xc4574a);
    }
}
static void arms(const Face *f, float u, Color c) { // Whoever kept this place, they were proud of it
    for (int k = -1; k <= 1; k += 2)
        rod(f, u - .62f * k, .75f, .08f, u + .62f * k, 2.02f, .1f, .03f, .03f, OLD_STEEL);
    for (int i = 0; i < 2; i++) { // A shield, bulging in the middle
        float s = 1 - .13f * i;
        V p[6] = {upon(f, u - .5f * s, 1.85f - .05f * i, .14f + .04f * i), upon(f, u + .5f * s, 1.85f - .05f * i, .14f + .04f * i),
                  upon(f, u + .47f * s, 1.38f, .14f + .04f * i), upon(f, u, .92f + .09f * i, .14f + .04f * i),
                  upon(f, u - .47f * s, 1.38f, .14f + .04f * i), upon(f, u, 1.42f, .2f + .04f * i)};
        Color t = i ? c : BRASSY;
        for (int k = 0; k < 5; k++)
            tri(p[(k + 1) % 5], p[k], p[5], shade(t, .9f + .07f * (k % 3)));
    }
    for (int i = 0; i < 3; i++)
        lump(upon(f, u + .17f * (i - 1), 1.42f + .15f * (i == 1), .3f), .055f, 0xffe9a0);
    block(f, u, .5f, .04f, .55f, .07f, .1f, OAKDARK);
    for (int k = -1; k <= 1; k += 2)
        candle(f, u + .36f * k, .57f, .14f, .13f);
}
static void names(const Face *f, float u, Color c) { // Everybody who worked here, and flowers
    block(f, u, 0, .03f, .85f, .22f, .22f, SLATY);
    block(f, u, .22f, .03f, .68f, 1.45f, .09f, 0x7a8098);
    limb(upon(f, u, 1.67f, .03f), upon(f, u, 1.67f, .185f), .68f, .68f, 12, 0x7a8098);
    lump(upon(f, u, 1.95f, .22f), .07f, BRASSY);
    for (int i = 0; i < 7; i++)
        for (int k = 0; k < 2; k++) {
            float w = .15f + .035f * ((i * 5 + k * 3) % 4);
            facing(f, u - .52f + .58f * k + w, 1.62f - .19f * i, .222f, w, .035f, 0x434860);
        }
    candle(f, u - .62f, .22f, .32f, .16f);
    candle(f, u + .6f, .22f, .32f, .09f);
    rod(f, u - .3f, .25f, .36f, u + .28f, .27f, .36f, .05f, .03f, MOSSY);
    for (int i = 0; i < 4; i++)
        lump(upon(f, u - .22f + .13f * i, .33f + .03f * (i % 2), .38f), .075f, i % 3 ? c : LINEN);
}
static void barricade(const Face *f, float u, Color c) { // Everything heavy they could find, in a hurry
    block(f, u - .45f, 0, .06f, .42f, .55f, .24f, OAK);
    block(f, u - .45f, .22f, .54f, .44f, .07f, .015f, OAKDARK);
    block(f, u + .5f, 0, .06f, .38f, .42f, .2f, 0x7a5a48);
    block(f, u + .42f, .42f, .08f, .3f, .4f, .17f, c);
    block(f, u - .5f, .55f, .1f, .28f, .3f, .16f, HONEYPINE);
    rod(f, u - 1, .3f, .54f, u + .95f, 1.42f, .3f, .07f, .06f, HONEYPINE);
    rod(f, u + 1, .25f, .56f, u - .8f, 1.6f, .3f, .06f, .07f, OAK);
    for (int i = 0; i < 6; i++) { // A cartwheel
        float a = i * PI / 3, b = a + PI / 3;
        rod(f, u + .05f + .46f * sinf(a), 1.36f + .46f * cosf(a), .22f, u + .05f + .46f * sinf(b), 1.36f + .46f * cosf(b), .22f, .045f, .045f, OAKDARK);
        rod(f, u + .05f, 1.36f, .22f, u + .05f + .44f * sinf(a), 1.36f + .44f * cosf(a), .22f, .025f, .025f, OAK);
    }
    limb(upon(f, u + .05f, 1.36f, .16f), upon(f, u + .05f, 1.36f, .32f), .09f, .08f, 6, OLD_STEEL);
}
static void damp(const Face *f, float u, Color c) { // It came up this far, and then this far
    static const float line[] = {.12f, .5f, .62f, .94f, .78f, .9f, .52f, .16f};
    const Color wet = blend(0x2c3c50, c, .12f);
    for (int i = 0; i < 7; i++) { // One stain, higher in the middle, with a crust where it dried
        float x = u - 1.15f + .33f * i, y = x + .33f;
        quad(upon(f, x, .02f, .1f), upon(f, y, .02f, .1f), upon(f, y, line[i + 1], .1f), upon(f, x, line[i], .1f), i % 2 ? wet : shade(wet, 1.1f));
        quad(upon(f, x, line[i], .1f), upon(f, y, line[i + 1], .1f), upon(f, y, line[i + 1] + .045f, .02f), upon(f, x, line[i] + .045f, .02f), 0xa8b4a8);
    }
    for (int i = 0; i < 5; i++) // Moss, where it stayed wet
        lump(upon(f, u - .95f + .2f * i * (1 + .2f * (i % 2)), .05f, .14f), .11f + .03f * (i % 3), i % 2 ? 0x6fa06a : MOSSY);
    rod(f, u + .3f, 1.95f, .12f, u + .34f, 1.1f, .13f, .02f, .035f, 0x6fa8c0);
    V m = upon(f, u + .36f, 0, .32f);
    tub((V){m.x, 0, m.z}, .15f, .2f, .3f, 7, OLD_STEEL);
    tub((V){m.x, .24f, m.z}, .18f, .185f, .02f, 7, 0x7fc4d8);
    limb(upon(f, u + .16f, .3f, .32f), upon(f, u + .36f, .5f, .32f), .014f, .014f, 4, 0x5a6478);
    limb(upon(f, u + .56f, .3f, .32f), upon(f, u + .36f, .5f, .32f), .014f, .014f, 4, 0x5a6478);
    rod(f, u - .55f, .02f, .3f, u - .4f, 1.45f, .1f, .025f, .025f, HONEYPINE); // The mop lost
    rod(f, u - .55f, .2f, .29f, u - .56f, .01f, .32f, .04f, .14f, 0xc8c4b8);
}
static void camp(const Face *f, float u, Color c) { // Somebody slept here once, and tidied up
    limb(upon(f, u - .85f, .12f, .24f), upon(f, u - .25f, .12f, .24f), .13f, .13f, 7, c);
    limb(upon(f, u - .84f, .12f, .24f), upon(f, u - .85f, .12f, .24f), .12f, .12f, 6, LINEN);
    for (int k = -1; k <= 1; k += 2)
        rod(f, u - .55f + .16f * k, .12f, .24f, u - .55f + .16f * k + .04f, .12f, .24f, .145f, .145f, OAKDARK);
    V m = upon(f, u + .75f, 0, .26f);
    tub((V){m.x, 0, m.z}, .2f, .17f, .42f, 7, 0x7a6a48);
    tub((V){m.x, .42f, m.z}, .19f, .08f, .09f, 7, 0x5f5238);
    block(f, u + .75f, .12f, .44f, .1f, .16f, .03f, 0x93805a);
    for (int i = 0; i < 6; i++) { // A ring of stones, and it's quite cold
        float a = i * PI / 3;
        lump(upon(f, u + .15f + .21f * sinf(a), .04f, .3f + .19f * cosf(a)), .075f, i % 2 ? 0x8a8a96 : 0x6e6e7c);
    }
    for (int i = 0; i < 3; i++)
        rod(f, u + .03f + .06f * i, .05f, .22f + .05f * i, u + .22f - .05f * i, .08f, .38f, .025f, .02f, 0x3a3238);
    for (int i = 0; i < 6; i++) // Nights, in chalk
        if (i < 5)
            facing(f, u - .2f + .09f * i, .95f, .11f, .013f, .2f, CHALKY);
        else
            rod(f, u - .3f, .98f, .11f, u + .26f, 1.14f, .11f, .012f, .012f, CHALKY);
}
static void cot(const Face *f, float u, Color c) { // Not everybody who lived in a palace had a big room
    block(f, u, .28f, .05f, .98f, .07f, .25f, OAK);
    for (int k = -1; k <= 1; k += 2) {
        block(f, u + .95f * k, 0, .05f, .05f, k < 0 ? .85f : .6f, .25f, OAKDARK);
    }
    block(f, u, .35f, .07f, .9f, .1f, .22f, LINEN);
    block(f, u + .2f, .4f, .06f, .7f, .09f, .245f, c);
    for (int i = 0; i < 5; i++)
        block(f, u - .4f + .3f * i, .49f, .08f, .06f, .014f, .22f, i % 2 ? LINEN : shade(c, 1.2f));
    block(f, u - .7f, .45f, .1f, .16f, .09f, .17f, 0xffffff);
    lump(upon(f, u - .34f, .57f, .3f), .09f, OLD_STRAW); // A duck
    lump(upon(f, u - .34f, .69f, .33f), .06f, OLD_STRAW);
    rod(f, u - .34f, .69f, .37f, u - .34f, .68f, .43f, .025f, .012f, 0xe8783c);
    for (int i = 0; i < 6; i++) // How tall, every birthday. It stops at six
        facing(f, u + .6f, .82f + .13f * i, .11f, .09f - .03f * (i % 2), .016f, CHALKY);
    facing(f, u + .5f, .78f, .11f, .013f, .75f, CHALKY);
    block(f, u - .5f, 1.15f, .075f, .24f, .32f, .015f, 0xf6ecd2); // Clear of the paneling
    limb(upon(f, u - .5f, 1.33f, .1f), upon(f, u - .5f, 1.33f, .117f), .09f, .09f, 7, 0xffb84a);
    for (int i = 0; i < 6; i++)
        tri(upon(f, u - .5f + .1f * sinf(i * PI / 3 - .2f), 1.33f + .1f * cosf(i * PI / 3 - .2f), .113f), upon(f, u - .5f + .1f * sinf(i * PI / 3 + .2f), 1.33f + .1f * cosf(i * PI / 3 + .2f), .113f), upon(f, u - .5f + .16f * sinf(i * PI / 3), 1.33f + .16f * cosf(i * PI / 3), .113f), 0xe8783c);
}
static void lockwork(const Face *f, float u, Color c) { // Two of three. Whoever it was went to look for the last
    block(f, u, .7f, .03f, .92f, .72f, .06f, 0x5a4a5c);
    block(f, u, .66f, .03f, .98f, .05f, .09f, BRASSY);
    block(f, u, 1.42f, .03f, .98f, .05f, .09f, BRASSY);
    for (int i = 0; i < 3; i++) {
        float x = u - .58f + .58f * i;
        limb(upon(f, x, 1.06f, .14f), upon(f, x, 1.06f, .17f), .24f, .24f, 12, INKY);
        if (i < 2) {
            limb(upon(f, x, 1.06f, .17f), upon(f, x, 1.06f, .24f), .2f, .18f, 12, i ? c : BRASSY);
            rod(f, x, 1.06f, .26f, x + (i ? .13f : 0), 1.06f + (i ? .05f : .15f), .26f, .03f, .015f, LINEN);
        } else
            limb(upon(f, x, 1.06f, .17f), upon(f, x, 1.06f, .22f), .035f, .035f, 6, OLD_STEEL);
    }
    limb(upon(f, u + .74f, .05f, .34f), upon(f, u + .7f, .12f, .36f), .2f, .18f, 12, 0x9a7a5a); // It rolled off. It doesn't fit
    for (int i = 0; i < 4; i++) // What they'd tried
        facing(f, u - .62f + .2f * i, 1.6f, .11f, .07f, .02f + .04f * (i % 2), CHALKY);
    rod(f, u + .3f, 1.55f, .11f, u + .5f, 1.72f, .11f, .012f, .012f, CHALKY);
    rod(f, u + .3f, 1.72f, .11f, u + .5f, 1.55f, .11f, .012f, .012f, CHALKY);
}
static void tools(const Face *f, float u, Color c) {
    block(f, u, .95f, .03f, .95f, .95f, .025f, OAKDARK);
    for (int i = 0; i < 5; i++) {
        float x = u - .72f + .36f * i;
        rod(f, x, 1.72f, .07f, x, 1.74f, .17f, .018f, .02f, BRASSY);
        if (i == 3) { // The outline of the one that's missing
            for (int k = -1; k <= 1; k += 2)
                facing(f, x + .05f * k, 1.2f, .092f, .009f, .46f, CHALKY);
            continue;
        }
        rod(f, x, 1.68f, .13f, x, 1.2f, .13f, .024f, .03f, HONEYPINE);
        if (i % 2)
            rod(f, x - .12f, 1.18f, .13f, x + .12f, 1.18f, .13f, .055f, .05f, OLD_STEEL);
        else {
            rod(f, x, 1.2f, .13f, x - .07f, 1.08f, .13f, .035f, .025f, OLD_STEEL);
            rod(f, x, 1.2f, .13f, x + .07f, 1.08f, .13f, .035f, .025f, OLD_STEEL);
        }
    }
    block(f, u - .25f, 0, .08f, .5f, .3f, .2f, c); // The box they came in
    block(f, u - .25f, .3f, .06f, .53f, .05f, .22f, shade(c, .8f));
    rod(f, u - .45f, .42f, .28f, u - .05f, .42f, .28f, .025f, .025f, BRASSY);
    V m = upon(f, u + .62f, 0, .28f);
    tub((V){m.x, 0, m.z}, .14f, .17f, .26f, 7, OLD_STEEL);
}

static void (*const makes[])(const Face *, float, Color) = {
    [SPEARS] = spears, [OLD_WAITING] = waiting, [RANGE] = range, [OLD_LARDER] = larder, [ROLLS] = rolls, [DESK] = desk, [OLD_ARMS] = arms,
    [NAMES] = names, [BARRICADE] = barricade, [DAMP] = damp, [CAMP] = camp, [NARROW_BED] = cot, [LOCKWORK] = lockwork, [TOOLS] = tools};
static const struct {
    unsigned char area, wall, kind;
    float along; // East or north of the middle
    Color c;
} left[] = {
#include "leftbehind.inc"
};
int leftCount(void) {
    return COUNT(left);
}
int leftAt(int i, int *wall, float *along) {
    *wall = left[i].wall;
    *along = left[i].along;
    return left[i].area;
}

void leftBehind(int area) {
    const Place *p = places + area;
    for (int i = 0; i < COUNT(left); i++)
        if (left[i].area == area) {
            const Face f = inside(left[i].wall, p->width, p->depth);
            const int first = nv;
            const V one = upon(&f, 1, 0, 0);
            makes[left[i].kind](&f, left[i].along * (f.nx ? one.z - f.z : one.x - f.x), left[i].c);
            const V foot = upon(&f, left[i].along * (f.nx ? one.z - f.z : one.x - f.x), 0, .5f);
            const float floor = surface(area, foot.x, foot.z); // The Rain Stair goes up
            for (int k = first; k < nv; k++)
                verts[k].y += floor;
        }
}
void leftKind(int k) { // One by itself, for weighing. See tests/lens.c
    makes[k](&(Face){0, 0, 0, 1}, 0, 0x5f8f6a);
}
