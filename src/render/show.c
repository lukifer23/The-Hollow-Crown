#include "interface.h"
#include "masonry.h"
#include "joinery.h"
#include "shoal.h"
#include "dungeon.h"
#include "animal.h"

// The Muddy Show: a tent that leans, three tables, one judge and a lot of bunting.
void ripeCrop(int crop, V foot, float t, int k);
enum { CANVAS = 0xfff3dc, STRIPE = 0xd9574a, MAST = 0x9a6a45, CLOTHWHITE = 0xf6efe0, REDRIB = 0xd8344a, BLUERIB = 0x3b7fd0, YELLOWRIB = 0xf4c23a, SILVERY = 0xdfe8f0 };
static const Color ribbonInk[] = {0, REDRIB, BLUERIB, YELLOWRIB};
static const Color clothInk[SHOW_TABLES] = {0x7fb867, 0x5fa9d0, 0xe59a55};
static const Guest looks[SHOW_JUDGES] = {{5, 4, 2, 2, 2, WARDEN_SASH}, {3, 2, 6, 3, 1, NIGHTCOAT}, {6, 1, 4, 5, 3, LAMP_CAPE}, {0}, {4, 3, 5, 1, 4, NIGHTCOAT}, {2, 4, 1, 4, 0, STILL_SMALL | PATCHWORK}};

static V above(V a, float y) {
    return (V){a.x, a.y + y, a.z};
}
// Along, up, and out: from a tablecloth that faces south, or a mantelpiece that faces east
static V pinned(V at, float along, float up, float out, bool east) {
    return east ? (V){at.x + out, at.y + up, at.z + along} : (V){at.x + along, at.y + up, at.z - out};
}
static void ribbon(V at, int kind, float size, bool east) { // Pinned on
    if (!kind)
        return;
    Color c = ribbonInk[kind];
    for (int i = -1; i <= 1; i += 2)
        limb(pinned(at, .03f * i * size, 0, -.01f, east), pinned(at, .11f * i * size, -.34f * size, -.01f, east), .035f * size, .05f * size, 4, shade(c, i > 0 ? .8f : .9f));
    V m = pinned(at, 0, 0, .035f * size, east);
    for (int i = 0; i < 10; i++) {
        float a = i * PI / 5, b = a + PI / 5, r = .17f * size;
        tri(m, pinned(at, r * sinf(b), r * cosf(b), 0, east), pinned(at, r * sinf(a), r * cosf(a), 0, east), i % 2 ? c : shade(c, 1.2f));
    }
    ball(m, .07f * size, 0xfff3d0);
}
static void supper(int dish, V at, float t) {
    static const Color food[DISHES + 1] = {0, 0xc13f6a, 0x5aa0d8, 0xe8c04a, 0xe08a3c, 0xbfe0ec, 0xf08a9a, 0x5fa04e, 0xf0dc9c, 0x9fb8a8, 0xd86ac0};
    Color c = food[dish];
    bool bowl = dish == STAR_JAM || dish == MOON_SOUP || dish == LONG_NOODLES || dish == RAINBOW_STEW;
    if (bowl) {
        taper(at.x, at.y, at.z, .13f, .25f, .17f, 12, 0x4d8fb4);
        taper(at.x, at.y + .17f, at.z, .26f, .26f, .02f, 12, 0xeef4f4);
        taper(at.x, at.y + .175f, at.z, .225f, .225f, .018f, 12, c);
    } else {
        taper(at.x, at.y, at.z, .2f, .3f, .035f, 14, 0xeef4f4);
        if (dish == GIGGLE_PIE || dish == HUSH_PIE || dish == BLUSHING_CAKE) {
            taper(at.x, at.y + .035f, at.z, .22f, .25f, .14f, 12, shade(c, .85f));
            taper(at.x, at.y + .175f, at.z, .26f, .12f, .07f, 12, dish == BLUSHING_CAKE ? 0xfff1e4 : 0xe9b56a);
            ball((V){at.x, at.y + .26f, at.z}, .045f, dish == BLUSHING_CAKE ? 0xe0405a : c);
        } else { // Something with a fish in it
            limb((V){at.x - .2f, at.y + .1f, at.z}, (V){at.x + .16f, at.y + .1f, at.z}, .08f, .03f, 8, c);
            tri((V){at.x + .13f, at.y + .1f, at.z}, (V){at.x + .26f, at.y + .2f, at.z}, (V){at.x + .26f, at.y + .02f, at.z}, shade(c, .85f));
            if (dish == MARROW_BOAT)
                tri((V){at.x, at.y + .12f, at.z}, (V){at.x + .2f, at.y + .2f, at.z}, (V){at.x, at.y + .5f, at.z}, CANVAS);
        }
    }
    if (dish == RAINBOW_STEW || dish == BEANS_ON_TROUT)
        for (int i = 0; i < 6; i++)
            ball((V){at.x + .13f * sinf(i * 1.05f), at.y + (bowl ? .19f : .14f), at.z + .13f * cosf(i * 1.05f)}, .035f, (Color[]){0xffd23e, 0xf0703a, 0x6fbf5a}[i % 3]);
    for (int i = 0; i < 2; i++) { // Still warm
        float u = fmodf(t * .3f + .5f * i, 1);
        ball((V){at.x + .08f * sinf(t + 3 * i), at.y + .3f + .35f * u, at.z}, .03f * (1 - u), 0xf4f4ee);
    }
}
// What everybody else brought. It's a different one every morning
static void rival(int table, int k, V at, float t) {
    if (table == GREW_IT)
        switch (k) {
        case 0: // A turnip in a hat
            ball(above(at, .17f), .17f, 0xf2e6ee);
            taper(at.x, at.y + .27f, at.z, .2f, .2f, .02f, 12, 0x2c2a44);
            taper(at.x, at.y + .28f, at.z, .12f, .13f, .18f, 12, 0x3a3658);
            taper(at.x, at.y + .3f, at.z, .125f, .127f, .04f, 12, REDRIB);
            for (int e = -1; e <= 1; e += 2)
                ball((V){at.x + .06f * e, at.y + .19f, at.z - .16f}, .02f, 0x2c2a44);
            break;
        case 1: // A very long bean
            limb((V){at.x - .5f, at.y + .05f, at.z}, (V){at.x + .5f, at.y + .05f, at.z + .05f}, .05f, .05f, 6, 0x76b84e);
            limb((V){at.x + .5f, at.y + .05f, at.z + .05f}, (V){at.x + .6f, at.y - .7f, at.z + .3f}, .05f, .04f, 6, 0x76b84e);
            break;
        case 2: // A nicer smile
            ball(above(at, .2f), .22f, 0x8fc46a);
            for (int i = 0; i < 6; i++)
                ball((V){at.x + .17f * sinf(i * 1.05f), at.y + .13f, at.z + .17f * cosf(i * 1.05f)}, .12f, i % 2 ? 0x7ab255 : 0xa6d47e);
            for (int e = -1; e <= 1; e += 2) {
                ball((V){at.x + .08f * e, at.y + .27f, at.z - .19f}, .026f, 0x2c2a44);
                limb((V){at.x, at.y + .14f, at.z - .25f}, (V){at.x + .1f * e, at.y + .19f, at.z - .23f}, .014f, .014f, 4, 0x8c3b34);
            }
            break;
        default: // The wasp's
            taper(at.x, at.y, at.z, .05f, .09f, .22f, 9, 0xf2c23a);
            {
                float a = t * 5;
                V w = {at.x + .25f * sinf(a), at.y + .45f + .05f * sinf(a * 3), at.z + .2f * cosf(a)};
                ball(w, .045f, 0xffc93c);
                ball((V){w.x + .04f, w.y, w.z}, .03f, 0x2c2a44);
            }
        }
    else if (table == CAUGHT_IT)
        switch (k) {
        case 0: // A boot
            taper(at.x + .06f, at.y, at.z, .1f, .11f, .36f, 9, 0x6b4a34);
            box3(at.x - .07f, at.y, at.z, .15f, .12f, .09f, 0x5c3e2c);
            taper(at.x + .06f, at.y + .34f, at.z, .12f, .12f, .04f, 9, 0x8a6446);
            break;
        case 1: // A duck, in the bowl
            taper(at.x, at.y, at.z, .16f, .27f, .18f, 12, 0x9fd4e6);
            ball(above(at, .24f), .15f, 0xffd95a);
            ball((V){at.x - .12f, at.y + .42f + .01f * sinf(t * 3), at.z}, .09f, 0xffd95a);
            limb((V){at.x - .19f, at.y + .41f, at.z}, (V){at.x - .28f, at.y + .4f, at.z}, .035f, .02f, 5, 0xf08a3c);
            ball((V){at.x - .16f, at.y + .45f, at.z - .06f}, .016f, 0x2c2a44);
            break;
        case 2: // A puddle. Something's in it
            taper(at.x, at.y, at.z, .3f, .33f, .02f, 13, 0x5a8fae);
            for (int e = -1; e <= 1; e += 2) {
                ball((V){at.x + .07f * e, at.y + .06f + .02f * sinf(t * 1.4f), at.z}, .04f, 0xf4f8f0);
                ball((V){at.x + .07f * e, at.y + .065f + .02f * sinf(t * 1.4f), at.z - .034f}, .018f, 0x2c2a44);
            }
            break;
        default: // What the wet dog left
            for (int i = 0; i < 4; i++)
                taper(at.x - .2f + .13f * i, at.y, at.z + (i % 2 ? .08f : -.08f), .05f, .04f, .012f, 8, 0x6b4a34);
        }
    else
        switch (k) {
        case 0: { // It hasn't stopped yet
            float w = .035f * sinf(t * 9);
            taper(at.x, at.y, at.z, .24f, .28f, .03f, 13, 0xeef4f4);
            for (int i = 0; i < 4; i++)
                taper(at.x + w * i, at.y + .03f + .085f * i, at.z, .2f - .035f * i, .18f - .035f * i, .085f, 10, i % 2 ? 0xe85a7a : 0xf47a94);
            break;
        }
        case 1: // One perfect pea
            taper(at.x, at.y, at.z, .24f, .3f, .03f, 14, 0xeef4f4);
            ball(above(at, .07f), .04f, 0x6fbf4a);
            break;
        case 2: // Its owner's still inside
            taper(at.x, at.y, at.z, .3f, .36f, .24f, 13, 0xc98a4a);
            taper(at.x, at.y + .24f, at.z, .38f, .2f, .1f, 13, 0xe9b56a);
            for (int i = -1; i <= 1; i += 2)
                limb((V){at.x + .08f * i, at.y + .3f, at.z}, (V){at.x + .1f * i, at.y + .55f, at.z + .03f * sinf(t * 4 + i)}, .03f, .03f, 5, i > 0 ? 0x3f6fae : 0x3a64a0);
            for (int i = -1; i <= 1; i += 2)
                box3(at.x + .12f * i, at.y + .54f, at.z - .04f, .05f, .05f, .08f, 0x5c3e2c);
            break;
        default: // Crumbs
            taper(at.x, at.y, at.z, .24f, .3f, .03f, 14, 0xeef4f4);
            for (int i = 0; i < 7; i++)
                box3(at.x + .16f * sinf(i * 2.4f), at.y + .033f, at.z + .16f * cosf(i * 1.7f), .016f, .014f, .014f, 0xe0b070);
        }
}
static void entry(const Save *p, int table, V at, float t) {
    int k = onTable(p, table);
    if (table == GREW_IT) {
        taper(at.x, at.y, at.z, .2f, .24f, .06f, 11, 0xb9824e);
        ripeCrop(k, above(at, .07f), t, 0);
    } else if (table == CAUGHT_IT) {
        bool big = k - 1 == GOT_AWAY || k - 1 == MOON_CARP, eel = k - 1 == AN_EEL || k - 1 == SLIPPER_EEL;
        box3(at.x, at.y, at.z, .4f, .05f, .22f, 0x7a5236);
        V low[4] = {{at.x - .37f, at.y + .05f, at.z - .19f}, {at.x + .37f, at.y + .05f, at.z - .19f}, {at.x + .37f, at.y + .05f, at.z + .19f}, {at.x - .37f, at.y + .05f, at.z + .19f}};
        for (int i = 1; i < 4; i++) { // The front's glass. You can tell, because you can't see it
            V a = low[i], b = low[(i + 1) % 4];
            quad(a, b, above(b, .46f), above(a, .46f), i == 2 ? 0x4a9cc4 : 0x3f8ab2);
        }
        for (int i = 0; i < 4; i++)
            box3(low[i].x, low[i].y, low[i].z, .015f, .48f, .015f, 0xe2b45a);
        Frame f = stood((V){at.x + .03f * sinf(t * .8f), at.y + .29f + .02f * sinf(t * 1.6f), at.z}, PI / 2 + .2f * sinf(t * .7f), big ? .62f : eel ? .5f : .54f);
        detail = .6f;
        drawFish(k - 1, &f, t, .25f * sinf(t * 4));
        detail = 1;
    } else
        supper(k, at, t);
}
static void silverCup(V at, float s, bool east) {
    taper(at.x, at.y, at.z, .13f * s, .1f * s, .05f * s, 12, 0x4a3a3a);
    taper(at.x, at.y + .05f * s, at.z, .035f * s, .03f * s, .12f * s, 9, SILVERY);
    taper(at.x, at.y + .16f * s, at.z, .05f * s, .15f * s, .1f * s, 12, 0xc4d2de);
    taper(at.x, at.y + .26f * s, at.z, .15f * s, .17f * s, .14f * s, 12, SILVERY);
    for (int i = -1; i <= 1; i += 2) {
        V b = pinned(at, .26f * s * i, .32f * s, 0, east);
        limb(pinned(at, .15f * s * i, .37f * s, 0, east), b, .016f * s, .016f * s, 5, SILVERY);
        limb(b, pinned(at, .11f * s * i, .2f * s, 0, east), .016f * s, .016f * s, 5, SILVERY);
    }
}
// Your best ribbon from each table, along the mantelpiece, and the first two cups
void showOff(const Game *g) {
    const Save *p = &g->p;
    for (int i = 0; i < SHOW_TABLES; i++)
        ribbon((V){-6.8f, 2.15f, -.55f - .8f * i}, bestRibbon(p, i), 1.05f, true);
    for (int i = 0; i < 2 && i < showCups(p); i++)
        silverCup((V){-7.05f, 2.23f, i ? -2.25f : -.45f}, 1, true);
}
enum { STRIPES = 12 };
static V bunting(int i) { // Where the string's tied, along the front
    float u = i / 12.f, sag = .42f * 4 * fmodf(u * 2, 1) * (1 - fmodf(u * 2, 1)), w = showPlan.wide;
    return (V){showPlan.x - w + 2 * w * u, ground(showPlan.x, showPlan.z) + 2.55f - .4f - .55f * sag, showPlan.z - showPlan.deep - .02f};
}
static void canvas(void) { // Everything about the tent that keeps still
    const float x = showPlan.x, z = showPlan.z, w = showPlan.wide, d = showPlan.deep, base = ground(x, z);
    float eaves = base + 2.55f, ridge = base + 3.75f;
    for (int k = 0; k < 4; k++) {
        float px = x + (k & 1 ? w : -w), pz = z + (k & 2 ? d : -d), y = ground(px, pz);
        taper(px, y - .1f, pz, .075f, .06f, eaves + .1f - y, 7, MAST);
        limb((V){px, eaves, pz}, (V){px + (k & 1 ? .95f : -.95f), ground(px, pz) - .05f, pz + (k & 2 ? .5f : -.5f)}, .014f, .014f, 3, 0xe9dcc0);
    }
    for (int s = -1; s <= 1; s += 2) { // Two poles and a ridge between them
        V top = {x + 1.7f * s, ridge, z};
        limb(top, above(top, .75f), .035f, .025f, 5, MAST);
        limb((V){top.x, base - .1f, z + 1.55f}, (V){top.x, eaves + .2f, z + 1.55f}, .06f, .05f, 6, MAST);
    }
    for (int i = 0; i < STRIPES; i++) { // Each side slopes up and in, one stripe at a time
        float u = -1 + 2.f * i / STRIPES, v = u + 2.f / STRIPES;
        Color c = i % 2 ? STRIPE : CANVAS;
        for (int s = -1; s <= 1; s += 2) {
            V a = {x + (w + .3f) * u, eaves, z + (d + .28f) * s}, b = {x + (w + .3f) * v, eaves, a.z}, m = {x + 1.72f * u, ridge, z}, n = {x + 1.72f * v, ridge, z};
            quad3(a, b, n, m, shade(c, s < 0 ? .94f : .86f), shade(c, s < 0 ? .94f : .86f), shade(c, 1.04f), shade(c, 1.04f));
            Color in = shade(c, .62f); // The underside, a finger lower
            a.y -= .04f, b.y -= .04f, m.y -= .04f, n.y -= .04f;
            quad3(b, a, m, n, in, in, shade(c, .74f), shade(c, .74f));
        }
    }
    for (int s = -1; s <= 1; s += 2) // And two ends
        for (int i = 0; i < 8; i++) {
            float u = -1 + .25f * i, v = u + .25f;
            V a = {x + (w + .3f) * s, eaves, z + (d + .28f) * u}, b = {a.x, eaves, z + (d + .28f) * v}, m = {x + 1.72f * s, ridge, z};
            Color c = i % 2 ? STRIPE : CANVAS;
            tri3(a, b, m, shade(c, .9f), shade(c, .9f), shade(c, 1.02f));
            a.y -= .04f, b.y -= .04f, m.y -= .04f;
            tri3(b, a, m, shade(c, .62f), shade(c, .62f), shade(c, .74f));
        }
    V last = {x - w, eaves - .4f, z - d}; // A string across the front, tied to whatever would hold still
    for (int i = 1; i <= 12; i++) {
        V now = bunting(i);
        limb(last, now, .01f, .01f, 3, 0xe9dcc0);
        last = now;
    }
}
static void tent(float t) {
    static Still still;
    if (!stillAgain(&still, 0)) {
        canvas();
        stillKeep(&still);
    }
    const float x = showPlan.x, z = showPlan.z, w = showPlan.wide, d = showPlan.deep, base = ground(x, z);
    float eaves = base + 2.55f, ridge = base + 3.75f;
    for (int s = -1; s <= 1; s += 2) { // Somebody's flag on each pole
        V top = {x + 1.7f * s, ridge, z};
        float f = .1f * sinf(t * 4 + s);
        V a = above(top, .73f), b = above(top, .43f), c = {top.x + .62f, top.y + .58f + .3f * f, z + f};
        tri(a, b, c, s > 0 ? 0xffd25a : 0x8fce78);
    }
    for (int i = 0; i < STRIPES; i++) {
        float u = -1 + 2.f * i / STRIPES, v = u + 2.f / STRIPES;
        Color c = i % 2 ? STRIPE : CANVAS;
        for (int s = -1; s <= 1; s += 2) {
            V a = {x + (w + .3f) * u, eaves, z + (d + .28f) * s}, b = {x + (w + .3f) * v, eaves, a.z};
            a.y -= .04f, b.y -= .04f;
            float sway = .03f * sinf(t * 2.2f + i + s);
            tri3((V){a.x, eaves, a.z}, (V){b.x, eaves, b.z}, (V){(a.x + b.x) / 2, eaves - .34f, a.z + sway}, c, c, shade(c, .85f));
        }
    }
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 8; i++) {
            float u = -1 + .25f * i, v = u + .25f;
            V a = {x + (w + .3f) * s, eaves, z + (d + .28f) * u}, b = {a.x, eaves, z + (d + .28f) * v};
            Color c = i % 2 ? STRIPE : CANVAS;
            V q = {(a.x + b.x) / 2 + .03f * sinf(t * 2 + i), eaves - .34f, (a.z + b.z) / 2};
            tri3(a, b, q, c, c, shade(c, .85f));
        }
    static const Color flags[] = {0xffd25a, 0x5fb4e0, 0xe0705a, 0x8fce78, 0xd99cf0};
    V last = {x - w, eaves - .4f, z - d};
    for (int i = 1; i <= 12; i++) {
        V now = bunting(i);
        V m = {(last.x + now.x) / 2, (last.y + now.y) / 2 - .24f, now.z - .03f + .05f * sinf(t * 3 + i)}, a = {last.x + .1f, last.y, now.z - .01f}, b = {now.x - .1f, now.y, now.z - .01f};
        tri(a, b, m, flags[i % 5]);
        last = now;
    }
}
static void tableTop(const Game *g, int i, float t) {
    const Save *p = &g->p;
    float x = showPlan.x - 2 + 2 * i, z = showPlan.z + .95f, y = ground(x, z), low = fminf(fminf(ground(x - .8f, z - .4f), ground(x + .8f, z - .4f)), ground(x - .8f, z + .4f)), top = y + .84f;
    static Still still[SHOW_TABLES];
    bool again = stillAgain(still + i, 0);
    for (int k = 0; k < 4 && !again; k++)
        taper(x + (k & 1 ? .68f : -.68f), low - .1f, z + (k & 2 ? .32f : -.32f), .04f, .045f, top - low + .1f, 5, MAST);
    if (!again) {
        box3(x, top, z, .84f, .05f, .46f, MAST);
        box3(x, top + .05f, z, .87f, .025f, .49f, CLOTHWHITE);
    }
    Color c = clothInk[i];
    for (int k = 0; k < 7 && !again; k++) { // A cloth with a wavy edge
        float a = x - .87f + 1.74f * k / 7, b = a + 1.74f / 7, f = z - .5f;
        quad((V){b, top + .06f, f}, (V){a, top + .06f, f}, (V){a, top - .2f, f - .02f}, (V){b, top - .2f, f - .02f}, k % 2 ? c : CLOTHWHITE);
        tri((V){b, top - .2f, f - .02f}, (V){a, top - .2f, f - .02f}, (V){(a + b) / 2, top - .3f, f - .02f}, k % 2 ? c : CLOTHWHITE);
    }
    if (!again)
        stillKeep(still + i);
    V theirs = {x + .48f, top + .076f, z + .08f}, yours = {x - .34f, top + .076f, z};
    int k = (p->sunrises + i) % RIVALS;
    static const unsigned char fidgets[SHOW_TABLES] = {[GREW_IT] = 1 << 3, [CAUGHT_IT] = 1 << 1 | 1 << 2, [COOKED_IT] = 1 << 0 | 1 << 2};
    static Still theirsStill[SHOW_TABLES];
    if (fidgets[i] >> k & 1)
        rival(i, k, theirs, t);
    else if (!stillAgain(theirsStill + i, k)) {
        rival(i, k, theirs, 0);
        stillKeep(theirsStill + i);
    }
    int won = ribbonToday(p, i);
    if (onTable(p, i))
        entry(p, i, yours, t);
    else
        box3(yours.x, yours.y, yours.z - .1f, .26f, .006f, .16f, 0xe9dcc0); // YOUR THING HERE
    ribbon((V){x - .34f, top - .02f, z - .56f}, won, 1, false);
    ribbon((V){x + .48f, top - .02f, z - .56f}, won ? won == RED_RIBBON ? BLUE_RIBBON : RED_RIBBON : 0, .7f, false);
}
void showScene(const Game *g) {
    float t = g->poseTime * DT, x = showPlan.x, z = showPlan.z, far = dist(eye.x - x, eye.z - z);
    if (g->p.area != FIELD || far > 62 || !inView(x, z, 5))
        return;
    contact(FIELD, x, z, 3.6f, 2.4f, 70);
    tent(t);
    if (far > 34)
        return;
    for (int i = 0; i < SHOW_TABLES; i++)
        tableTop(g, i, t);
    { // The cup, on a barrel, once somebody's been best at everything
        float bx = x - 2.5f, bz = z - 1.5f, by = ground(bx, bz);
        static Still still;
        if (!stillAgain(&still, showCups(&g->p) > 0)) {
            taper(bx, by - .1f, bz, .24f, .28f, .4f, 10, 0xb98a5e);
            taper(bx, by + .3f, bz, .28f, .24f, .34f, 10, 0xa9774a);
            taper(bx, by + .28f, bz, .29f, .29f, .05f, 10, 0x5c6270);
            if (showCups(&g->p))
                silverCup((V){bx, by + .64f, bz}, 1.15f, false);
            else
                box3(bx, by + .64f, bz, .12f, .012f, .08f, 0xf4ead2); // A note: BACK SOON
            stillKeep(&still);
        }
    }
    const Site *s = sites + SHOW_JUDGE;
    V at = {s->x, ground(s->x, s->z), s->z};
    int who = judgeToday(&g->p);
    if (who == 3) { // Up on a crate, so that she can see everybody's buttons
        box3(at.x, at.y - .1f, at.z, .36f, .42f, .3f, 0xb98a5e);
        for (int k = -1; k <= 1; k++)
            box3(at.x, at.y + .02f + .1f * k, at.z - .305f, .37f, .012f, .008f, 0x7a5236);
        valleyAnimal(BARLEY_GOOSE, above(at, .32f), PI + (g->page == TALK && g->dialog == SHOW_JUDGE ? -.48f : .3f * sinf(t * .5f)), t, 0, 0, 1, (Point){0, 0}, 0, 0);
        ribbon((V){at.x, at.y + .18f, at.z - .32f}, RED_RIBBON, .8f, false);
        return;
    }
    // The close view always looks past the tent pole. A judge who
    // turns towards a player behind the tent shows us the back of a hat.
    bool speaking = g->page == TALK && g->dialog == SHOW_JUDGE;
    figure(g, looks[who], at, speaking ? PI - .46f : PI, speaking ? 0 : 6, 111 + who);
    if (who == 0) { // His tuba, which he isn't allowed to play indoors
        limb((V){at.x + .55f, at.y + .1f, at.z + .2f}, (V){at.x + .55f, at.y + .75f, at.z + .2f}, .12f, .09f, 9, 0xe2b45a);
        taper(at.x + .55f, at.y + .72f, at.z + .2f, .1f, .36f, .4f, 12, 0xf2c86a);
        taper(at.x + .55f, at.y + 1.1f, at.z + .2f, .33f, .1f, .035f, 12, 0x7a5236);
    } else if (who == 1) { // A moth. It's fallen asleep again
        V m = {at.x + .1f, at.y + 1.86f, at.z};
        for (int e = -1; e <= 1; e += 2)
            tri(m, (V){m.x + .13f * e, m.y + .05f + .02f * sinf(t * 1.5f), m.z + .08f}, (V){m.x + .1f * e, m.y + .02f, m.z - .1f}, 0xd8c4a0);
    }
}
// Flat ones, for the page
static void rosette(float x, float y, float r, int kind, float turn) {
    Color c = ribbonInk[kind];
    for (int i = -1; i <= 1; i += 2) {
        Point a = {x + i * r * .1f, y}, b = {x + i * r * .75f, y + r * .1f}, d = {x + i * r * .95f, y + r * 2.1f}, e = {x + i * r * .3f, y + r * 2.2f};
        inkFace(a, b, d, shade(c, .8f), 255);
        inkFace(a, d, e, shade(c, .7f), 255);
    }
    for (int i = 0; i < 16; i++) {
        float a = i * PI / 8 + turn, b = a + PI / 8, m = a + PI / 16;
        Point p = {x + .8f * r * sinf(a), y + .8f * r * cosf(a)}, q = {x + .8f * r * sinf(b), y + .8f * r * cosf(b)};
        inkFace((Point){x, y}, p, q, i % 2 ? c : shade(c, 1.15f), 255);
        inkFace(p, (Point){x + 1.08f * r * sinf(m), y + 1.08f * r * cosf(m)}, q, i % 2 ? c : shade(c, 1.15f), 255);
    }
    for (int i = 0; i < 16; i++) {
        float a = i * PI / 8, b = a + PI / 8;
        inkFace((Point){x, y}, (Point){x + .52f * r * sinf(a), y + .52f * r * cosf(a)}, (Point){x + .52f * r * sinf(b), y + .52f * r * cosf(b)}, 0xfff3d0, 255);
    }
}
void showPanel(const Game *g) {
    const Save *p = &g->p;
    const ShowTent *s = &g->show;
    const Judge *j = judges + judgeToday(p);
    int table = s->table, won = ribbonToday(p, table), list[SHOW_ROWS], n = showEntries(p, table, list);
    rect(0, 0, 640, 480, INK, 124);
    panel(23, 14, 594, 452);
    icon(46, 28, 28, table == GREW_IT ? I_LEAF : table == CAUGHT_IT ? I_FISH : I_STOVE, clothInk[table]);
    label(86, 26, 1, GOLD, "%s", tableName(table));
    for (int i = 0; i < SHOW_TABLES; i++) { // How the day's going
        int r = ribbonToday(p, i);
        rect(490 + 38 * i, 26, 32, 32, i == table ? GOLD : 0x3b4454, 255);
        rect(492 + 38 * i, 28, 28, 28, 0x1f2e45, 255);
        if (r)
            rosette(506 + 38 * i, 38, 9, r, 0);
    }
    rect(48, 70, 545, 2, GOLD, 132);
    if (won) {
        float pop = s->from ? clamp(s->from / 18.f, .2f, 1) : 1;
        rosette(140, 172, 64 * (pop + (pop < 1 ? .2f * sinf(pop * PI) : 0)), won, .05f * sinf(g->poseTime * DT));
        label(-140, 160, 1, 0x3a2c3c, "%s", won == RED_RIBBON ? "1st" : won == BLUE_RIBBON ? "2nd" : "3rd");
        label(262, 92, 1, CREAM, "%s", entryName(table, onTable(p, table)));
        int y = paragraph(won == RED_RIBBON ? j->yes : j->no, 262, 132, 322, TEAL);
        label(262, y + 8, 0, MUTED, "- %s", j->name);
        if (won != RED_RIBBON)
            paragraph(rivals[table][(p->sunrises + table) % RIVALS], 262, y + 42, 322, CREAM);
    } else {
        int top = s->row > 6 ? s->row - 6 : 0;
        for (int i = top; i < n && i < top + 8; i++) {
            int y = 84 + 28 * (i - top);
            bool ready = table != COOKED_IT || dishReady(p, list[i]);
            if (i == s->row)
                rect(42, y - 1, 330, 27, SELECTED, 255);
            icon(50, y + 2, 21, table == GREW_IT ? I_LEAF : table == CAUGHT_IT ? I_FISH : I_STOVE, ready ? clothInk[table] : MUTED);
            label(80, y + 2, 0, !ready ? MUTED : i == s->row ? GOLD : CREAM, "%s", entryName(table, list[i]));
            if (table == GREW_IT)
                label(340, y + 2, 0, TEAL, "%d", cropsHeld(p, list[i]));
            else if (table == CAUGHT_IT)
                label(308, y + 2, 0, TEAL, "%d cm", fishBest(p, list[i] - 1));
        }
        if (!n)
            paragraph(table == GREW_IT ? "There's nothing in your wheelbarrow." : table == CAUGHT_IT ? "You haven't met any fish yet." : "Your cookbook's empty.", 56, 92, 300, MUTED);
        rect(392, 84, 200, 222, 0x1f2e45, 255);
        label(404, 94, 0, GOLD, "%s", j->name);
        paragraph(j->hint, 404, 120, 180, CREAM);
    }
    rect(48, 322, 545, 1, MUTED, 110);
    // Every judge you've ever pleased
    label(52, 334, 0, CREAM, "Judges");
    for (int i = 0; i < SHOW_JUDGES; i++)
        icon(130 + 28 * i, 332, 22, p->show >> (JUDGES_PLEASED + i) & 1 ? I_HEART : I_PEOPLE, p->show >> (JUDGES_PLEASED + i) & 1 ? REDRIB : 0x64708a);
    label(316, 334, 0, CREAM, "Red ribbons  %d", redRibbons(p));
    label(478, 334, 0, showCups(p) ? GOLD : MUTED, "Cups  %d", showCups(p));
    label(-320, 372, 0, g->notice ? GOLD : TEAL, "%s", g->notice ? g->msg : won ? "New judge tomorrow, and an empty table." : table == GREW_IT ? "It stays here, and gets eaten. Politely." : table == CAUGHT_IT ? "Your fish comes for the day, and goes home after." : "You'll need what goes in it. Somebody else gets to eat it.");
    label(-320, 432, 0, CREAM, won ? "L1 / R1  Next table      B  Back" : n ? "A  Put it on the table      L1 / R1  Next table      B  Back" : "L1 / R1  Next table      B  Back");
}
