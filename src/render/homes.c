#include "boards.h"
#include "interface.h"
#include "joinery.h"
#include "conversations.h"
#include "thicket.h"
#if defined(__APPLE__)
#include "DFHearth.h"
#endif
#if defined(DF_IOS_PORT)
#include "DFJoinery.h"
#include "DFSweetShop.h"
#include "DFKittens.h"
#include "DFKitchen.h"
#endif
#include <stdio.h>

// The insides of six houses in Brindlewick. One set of joinery, and then
// everything that people have carried in since.
static const Decor decor6[HOUSEHOLDS] = {
    {0xf9c9cf, 0xe58fa6, 0xfff0dc, 0xb9744e}, // The Sugar Mouse
    {0xe9b27a, 0xa8553c, 0x6b3a35, 0x97604a}, // Talla's kitchen
    {0xa9d0dc, 0x5f93a8, 0xf3e6c8, 0xb98a5c}, // Tor's room
    {0xf0d59a, 0xc98a4a, 0x7a4a3a, 0xa8704a}, // The Sleepy Paw
    {0xc9b8dc, 0x7f6aa0, 0xe8d8b0, 0x94694e}, // Lost Property
    {0x8fa6b4, 0x466074, 0xd9b46a, 0x875a48}  // The clock house
};
static const Color fur[KITTENS] = {0xf4efe6, 0xe89a4a, 0x4a4660, 0xf3ddb0, 0x9aa0b0, 0x9a6a44};
#if !defined(DF_IOS_PORT)
static const Color bib[KITTENS] = {0x2f2b3c, 0xfff0d8, 0x6a6684, 0xffffff, 0xffffff, 0x5f3a2a};
#endif
static const float CEILING = CEILING_AT;

// A room with its own exits must not inherit a second threshold below
// its door. In particular, the walk over the bellows has no south exit.
void paneledWalls(const Decor *c, float w, float d) {
    // The long seams and the staggered ends need the same support.
    // Looking along the boards in either direction used to expose a
    // second floor through the whole width of the room at once.
#if defined(__APPLE__)
    dfJoineryShell(w);
    int from=nv;
#endif
    const Color seam = shade(OAKDARK, 1.25f);
    const float gap = .014f; // As in the cottage, including the ends.
    int n = (int)(w * 2.2f);
    float edge = -w;
    for (int i = 0; i < n; i++) {
        float left = -w + 2 * i * w / n + gap * .5f;
        float right = -w + 2 * (i + 1) * w / n - gap * .5f;
        float cut = -d + d * (.5f + .3f * ((i * 5) % 4));
        // Only the seams between boards are exposed. Both outer
        // edges sit behind the skirting, .09 inside the wall.
        if (i)
            floorStrip(edge, left, -d, d, seam);
        floorStrip(left, right, -d, cut, shade(c->boards, .84f + .055f * (i * 3 % 5)));
        floorStrip(left, right, cut, cut + gap, seam);
        floorStrip(left, right, cut + gap, d, shade(c->boards, .84f + .055f * ((i * 3 + 2) % 5)));
        edge = right;
    }
#if defined(__APPLE__)
    appleMaterial(from,DFParquet);
#endif
    box3(0, CEILING - .01f, 0, w, .2f, d, shade(c->trim, .8f));
    for (int i = -2; i <= 2; i++) {
        box3(0, CEILING - .3f, i * d * .42f, w, .3f, .13f, OAKDARK);
        for (int k = -1; k <= 1; k += 2)
            limb((V){(w - .1f) * k, CEILING - 1.1f, i * d * .42f}, (V){(w - 1) * k, CEILING - .22f, i * d * .42f}, .09f, .08f, 5, OAKDARK);
    }
    for (int side = 0; side < 4; side++) {
        Face f = inside(side, w, d);
        float half = side < 2 ? d : w, lit = side == EAST_WALL ? 1 : side == WEST_WALL ? .92f : side == NORTH_WALL ? 1.03f : .86f;
#if defined(__APPLE__)
        from=nv;
#endif
        box3(side < 2 ? f.x - .2f * f.nx : 0, -.3f, side < 2 ? 0 : f.z - .2f * f.nz, side < 2 ? .2f : w, CEILING + .34f, side < 2 ? d : .2f, shade(c->wall, lit));
#if defined(__APPLE__)
        appleMaterial(from,DFPlaster);
        from=nv;
#endif
        int bays = (int)(half / .42f);
        for (int i = 0; i < bays; i++)
            facing(&f, -half + (2 * i + 1) * half / bays, .2f, .05f, half / bays - .04f, .84f, shade(c->panel, lit * (i % 2 ? 1.04f : .95f)));
#if defined(__APPLE__)
        appleMaterial(from,DFPost);
        from=nv;
#endif
        plate(&f, 0, 0, .09f, half, .2f, shade(c->panel, lit * .7f));
        plate(&f, 0, 1.06f, .12f, half, .09f, shade(c->trim, lit));
        plate(&f, 0, CEILING - .2f, .088f, half, .2f, OAKDARK);
#if defined(__APPLE__)
        appleMaterial(from,DFBeam);
#endif
    }
}
void roomShell(const Decor *c, float w, float d) {
    paneledWalls(c, w, d);
    Face south = inside(SOUTH_WALL, w, d);
    doorway(&south, 0, .8f, 2.1f, shade(c->trim, .92f), OAK, BRASSY);
    taper(0, .004f, -d + 1.1f, .95f, .95f, .012f, 14, shade(c->panel, .8f)); // A mat
}
void rug(float x, float z, float r, Color a, Color b) {
#if defined(__APPLE__)
    int start=nv;
#endif
    for (int i = 0; i < 4; i++)
        taper(x, .005f + .004f * i, z, r * (1 - .24f * i), r * (1 - .24f * i), .004f, 18, i % 2 ? b : a);
#if defined(__APPLE__)
    appleMaterial(start,DFRug);
#endif
}
void legs(float x, float z, float w, float d, float h, Color c) {
    for (int k = 0; k < 4; k++)
        box3(x + (k & 1 ? w : -w), 0, z + (k & 2 ? d : -d), .05f, h, .05f, c);
}
void ledge(const Face *f, float u, float y, float half, Color c) {
    slab(f, u, y, 0, half, .05f, .3f, c);
    for (int k = -1; k <= 1; k += 2)
        slab(f, u + (half - .1f) * k, y - .2f, 0, .04f, .2f, .22f, shade(c, .8f));
}
void jar(V m, float r, float h, Color c) {
    taper(m.x, m.y, m.z, r, r, h, 8, c);
    taper(m.x, m.y + h, m.z, r * .8f, r * .9f, .06f, 8, BRASSY);
}
#if defined(DF_IOS_PORT)
V dfKittenPerch(int house) {
#else
static V dfKittenPerch(int house) {
#endif
    static const V feet[KITTENS] = {
        { -5.55f, 1.52f, .1f }, {5.4f, 1.4f, -1.8f}, {-5.4f, .02f, -1.9f},
        {6.2f, 2.6f, 2.6f}, {5.8f, .6f, -1.6f}, {-5.4f, .9f, -1.9f}
    };
#if defined(DF_IOS_PORT)
    if (house == TALLA_HOUSE)
        return dfCrumbPlace;
    // Rest the forepaws near the lip, so the face clears it from below.
    if (house == CAT_HOUSE)
        return (V){6.015f, 2.6f, 2.6f};
    if (house == SWEET_HOUSE) {
        V nest = dfSweetJarPlace(2);
        nest.y += .68f;
        return nest;
    }
#endif
    return feet[house];
}

#if !defined(DF_IOS_PORT)
// Half the size of the quay's cat, and twice as busy.
void kitten(V at, float turn, int who, float t, bool asleep) {
    float breath = 1 + .04f * sinf(t * 2 + who);
    Stand q = {at, sinf(turn), cosf(turn), .78f, asleep ? breath : 1};
    Color c = fur[who], pale = bib[who];
    if (asleep) { // A bun with ears
        part(&q, (V){0, .02f, 0}, (V){0, .16f, 0}, .27f, .21f, 9, c);
        part(&q, (V){.1f, .1f, .15f}, (V){.02f, .13f, .22f}, .12f, .09f, 7, c);
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){.04f + .06f * k, .2f, .18f}, (V){.04f + .08f * k, .3f, .18f}, .035f, .006f, 4, c);
        for (int i = 0; i < 4; i++) // Tucked in
            part(&q, (V){-.2f + .1f * i, .05f, .2f + .03f * (i % 3)}, (V){-.1f + .1f * i, .05f, .2f + .03f * ((i + 1) % 3)}, .045f, .04f, 5, i == 3 ? pale : c);
        if (who == 0 || who == 5)
            for (int i = -1; i <= 1; i++)
                part(&q, (V){.1f * i, .15f, -.14f}, (V){.1f * i, .19f, .06f}, .022f, .022f, 4, pale);
        return;
    }
    part(&q, (V){0, .1f, -.12f}, (V){0, .3f, .02f}, .15f, .11f, 8, c);
    part(&q, (V){0, .14f, .06f}, (V){0, .28f, .1f}, .07f, .07f, 6, pale);
    float look = .05f * sinf(t * .9f + who);
    part(&q, (V){look, .32f, .02f}, (V){look, .47f, .05f}, .14f, .11f, 8, c);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){look + .075f * k, .44f, .03f}, (V){look + .1f * k, .58f, .02f}, .045f, .006f, 4, c);
        part(&q, (V){.06f * k, 0, .1f}, (V){.05f * k, .14f, .08f}, .04f, .045f, 5, pale);
        part(&q, (V){look + .05f * k, .4f, .145f}, (V){look + .05f * k, .4f, .16f}, .026f, .022f, 5, who == 2 ? 0xffd25a : INKY);
    }
    part(&q, (V){look, .36f, .14f}, (V){look, .36f, .18f}, .04f, .02f, 5, pale);
    part(&q, (V){look, .375f, .18f}, (V){look, .375f, .195f}, .014f, .01f, 4, 0xf08a9a);
    V was = {0, .08f, -.24f};
    for (int i = 1; i < 5; i++) {
        V to = {.06f * i * sinf(t * 1.3f + who), .08f + .09f * i, -.24f - .05f * i};
        part(&q, was, to, .035f, .032f, 5, i == 4 ? pale : c);
        was = to;
    }
    if (who == 0 || who == 5)
        for (int i = 0; i < 3; i++)
            part(&q, (V){-.1f, .16f + .06f * i, -.06f + .03f * i}, (V){.1f, .16f + .06f * i, -.06f + .03f * i}, .02f, .02f, 4, pale);
}
#endif
// Two warm lamps in every room, and somewhere for the light to land.
void roomLamps(int area, Color shadeColor) {
    for (int k = -1; k <= 1; k += 2) {
        float x = 2.7f * k;
#if defined(DF_IOS_PORT)
        dfPendant(x, shadeColor);
#else
        limb((V){x, CEILING, -.4f}, (V){x, 3.5f, -.4f}, .02f, .02f, 4, INKY);
        taper(x, 3.3f, -.4f, .34f, .1f, .26f, 9, shadeColor);
        int first = nv;
        taper(x, 3.18f, -.4f, .12f, .14f, .14f, 7, 0xffdf9a);
        aglow(first);
#endif
        lampPool(area, x, -.4f, 2.5f, 110);
    }
}
void pane(const Face *f, float u, Color curtain) {
    static const Glazing glass = {0xb98a5c, 0xfff0dc, 0xfff0c0, OAKDARK, true};
    window(f, u, 1.7f, .62f, 1.1f, false, &glass);
#if defined(__APPLE__)
    dfDrapes(f,u,curtain);
#else
    for (int k = -1; k <= 1; k += 2) {
        slab(f, u + .92f * k, 1.5f, .1f, .2f, 2.1f, .07f, curtain);
        slab(f, u + 1.02f * k, 1.5f, .12f, .05f, 2.1f, .08f, shade(curtain, .82f));
    }
    slab(f, u, 3.6f, .1f, 1.3f, .06f, .08f, BRASSY);
#endif
}

// The Sugar Mouse. Everything in it is a color that ought to be a taste.
static const Color sugar[] = {0xff7f9a, 0xffd25a, 0x7fd8b0, 0x9fb8ff, 0xffa65a, 0xd99cf0, 0xfff4f0};
static void sweetRoom(void) {
    Face north = inside(NORTH_WALL, 6, 5), west = inside(WEST_WALL, 6, 5), east = inside(EAST_WALL, 6, 5);
#if defined(DF_IOS_PORT)
    dfSweetShelves(&north, &west, sugar, COUNT(sugar));
    dfSugarMouse();
#else
    for (int s = 0; s < 3; s++) {
        ledge(&north, 0, 1.5f + .85f * s, 5, OAK);
        for (int i = 0; i < 17; i++) {
            V m = upon(&north, -4.7f + .585f * i, 1.55f + .85f * s, .16f);
            jar(m, .17f, .34f + .1f * ((i * 3 + s) % 3), sugar[(i + 2 * s) % COUNT(sugar)]);
        }
    }
#endif
    box3(0, 0, 1.9f, 3, .95f, .42f, 0xe58fa6);
    box3(0, .95f, 1.9f, 3.1f, .09f, .5f, LINEN);
    for (int i = 0; i < 12; i++) // A frill
        taper(-2.8f + .51f * i, .74f, 1.44f, .02f, .24f, .2f, 5, i % 2 ? LINEN : 0xff9fb4);
    for (int i = 0; i < 5; i++) {
#if defined(DF_IOS_PORT)
        float x = i < 2 ? -2.137f + .571f * i : .9f + .7f * (i - 2);
#else
        float x = i < 2 ? -2.5f + .7f * i : .9f + .7f * (i - 2);
#endif
        taper(x, 1.04f, 1.9f, .1f, .24f, .1f, 9, LINEN);
        for (int j = 0; j < 7; j++)
            taper(x + .13f * sinf(j * 1.05f) * (j > 0), 1.13f + (j ? 0 : .07f), 1.9f + .13f * cosf(j * 1.05f) * (j > 0), .07f, .04f, .09f, 6, sugar[(i + j) % COUNT(sugar)]);
    }
#if !defined(DF_IOS_PORT)
    // The big jars by the west wall. One of them is a different sort of stripy.
    ledge(&west, 1, .62f, 2.5f, OAK);
    for (int i = 0; i < 5; i++) {
        V m = upon(&west, -1 + .95f * i, .67f, .3f);
        taper(m.x, m.y, m.z, .34f, .3f, .8f, 10, i == 2 ? 0xfaf2ea : sugar[i]);
        taper(m.x, m.y + .8f, m.z, .24f, .28f, .08f, 10, BRASSY);
        for (int j = 0; j < 4; j++)
            limb((V){m.x + .32f, m.y + .1f + .17f * j, m.z - .16f}, (V){m.x + .32f, m.y + .2f + .17f * j, m.z + .16f}, .025f, .025f, 4, i == 2 ? INKY : LINEN);
    }
    // One sugar mouse, on a cushion, who is not for sale.
    box3(-3.6f, 1.04f, 1.9f, .22f, .06f, .18f, 0xb8434f);
    Stand q = {{-3.6f + .9f, 1.1f, 1.9f}, 0, -1, .5f, 1};
    part(&q, (V){0, .1f, -.2f}, (V){0, .14f, .2f}, .19f, .08f, 8, 0xffd9e0);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){.09f * k, .24f, .02f}, (V){.09f * k, .3f, .02f}, .07f, .06f, 7, 0xff9fb4);
    part(&q, (V){0, .06f, -.2f}, (V){.2f, .1f, -.5f}, .02f, .015f, 4, 0xe58fa6);
#endif
    pane(&east, -2.4f, 0xff9fb4);
    painting(&west, -2.8f, 1.9f, .6f, .8f, 1, OAK);
    rug(0, -1.3f, 1.5f, 0xff9fb4, LINEN);
    // Bunting, made of wrappers
    for (int i = 0; i < 16; i++) {
        float x = -5.6f + .75f * i, y = 4.3f - .3f * sinf(PI * (i % 8 + .5f) / 8);
        tri((V){x - .2f, y, -1.2f}, (V){x + .2f, y, -1.2f}, (V){x, y - .36f, -1.2f}, sugar[i % COUNT(sugar)]);
        tri((V){x + .2f, y, -1.18f}, (V){x - .2f, y, -1.18f}, (V){x, y - .36f, -1.18f}, shade(sugar[i % COUNT(sugar)], .85f));
    }
}
static void sweetScene(const Game *g, float t) {
    int share = shopShare(&g->p);
    figure(g, (Guest){1, 1, 4, 4, 2, SMITH_APRON}, (V){0, 0, 2.9f}, PI, 5, 61);
    limb((V){5.7f, 2.1f, 1.2f}, (V){5.4f, 2.1f, 1.2f}, .05f, .06f, 6, INKY);
    if (share >= 2) { // Stretch. Flop.
        float s = sinf(t * 2.2f);
        box3(5.45f, 0, 1.2f, .4f, .85f, .9f, 0x7fb8c8);
        box3(5.45f, .85f, 1.2f, .44f, .06f, .94f, BRASSY);
        for (int k = -1; k <= 1; k += 2) {
            float z = 1.2f + .5f * k, y = 1.5f + .3f * s * k;
            limb((V){5.45f, .9f, z}, (V){5.45f, y, z}, .05f, .05f, 6, BRASSY);
            taper(5.45f, y, z, .13f, .13f, .12f, 8, 0xb8434f);
        }
        limb((V){5.45f, 1.54f - .3f * s, .7f}, (V){5.45f, 1.34f, 1.2f}, .06f, .1f, 6, 0xd98a3a);
        limb((V){5.45f, 1.34f, 1.2f}, (V){5.45f, 1.54f + .3f * s, 1.7f}, .1f, .06f, 6, 0xe8a24a);
    } else {
        limb((V){5.42f, 2.1f, 1.2f}, (V){5.42f, 1.3f + .06f * sinf(t), 1.1f}, .08f, .05f, 6, 0xd98a3a);
        limb((V){5.42f, 2.1f, 1.2f}, (V){5.42f, 1.36f - .06f * sinf(t), 1.32f}, .08f, .05f, 6, 0xe8a24a);
    }
    if (share >= 1) { // Your jar, by the till
        int coins = g->p.sweetTill / DAY_TICKS, show = coins > 12 ? 12 : coins;
        taper(-1.1f, 1.04f, 1.75f, .17f, .17f, .05f, 9, 0x9fd4e0);
        for (int i = 0; i < show; i++)
            taper(-1.1f + .07f * sinf(i * 2.4f), 1.09f + .028f * i, 1.75f + .07f * cosf(i * 2.4f), .08f, .08f, .025f, 7, 0xffc64a);
    }
    if (share >= 3) {
        Face south = inside(SOUTH_WALL, 6, 5);
        pane(&south, 3.4f, 0xd99cf0);
        slab(&south, 3.4f, 1.4f, .1f, 1.2f, .06f, .4f, LINEN);
        for (int i = 0; i < 4; i++) {
            V m = upon(&south, 2.6f + .5f * i, 1.46f, .3f);
            taper(m.x, m.y, m.z, .05f, .2f, .2f, 7, sugar[i]);
            taper(m.x, m.y + .2f, m.z, .2f, .01f, .24f, 7, sugar[i + 2]);
        }
    }
    if (!hasKitten(&g->p, SWEET_HOUSE)) {
#if defined(DF_IOS_PORT)
        kitten(dfKittenPerch(SWEET_HOUSE), PI / 2 + .22f, SWEET_HOUSE, t, true);
#else
        kitten(dfKittenPerch(SWEET_HOUSE), PI / 2, 0, t, false);
#endif
    }
}

// Talla's kitchen. Everything is mended, and some of it is improved.
static void kitchenRoom(void) {
    Face north = inside(NORTH_WALL, 6, 5), west = inside(WEST_WALL, 6, 5), east = inside(EAST_WALL, 6, 5);
    box3(0, 0, 4.2f, 3.1f, .86f, .5f, 0x7a4a3a); // The bench it's all bolted to
    box3(0, .86f, 4.15f, 3.2f, .08f, .6f, HONEYPINE);
    for (int i = 0; i < 6; i++) // An egg's own staircase
        box3(-.7f + .22f * i, .94f, 4.3f, .11f, 1.06f - .17f * i, .2f, i % 2 ? HONEYPINE : OAK);
    limb((V){-.75f, 2.3f, 4.3f}, (V){-.75f, 1.9f, 4.3f}, .24f, .1f, 8, 0xb76a3d);
    box3(1.8f, .94f, 4.3f, .42f, .5f, .22f, 0x8fa0ac);
    box3(1.8f, 1.44f, 4.3f, .3f, .03f, .05f, INKY);
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 5; i++) // Springs from a mattress
            limb((V){1.8f + .55f * k - .06f, 1 + .09f * i, 4.3f}, (V){1.8f + .55f * k + .06f, 1.05f + .09f * i, 4.3f}, .03f, .03f, 4, 0xc9d3d9);
    taper(-2, .94f, 4.3f, .3f, .24f, .5f, 9, 0xfff0a8);
    limb((V){-2, 1.4f, 4.3f}, (V){-1.4f, 1.9f, 4.3f}, .05f, .05f, 5, INKY);
    for (int i = 0; i < 2; i++) { // Wheels. They may not do anything.
        V c = {i ? 2.7f : -2.8f, 2.5f, 4.7f};
        for (int j = 0; j < 8; j++) {
            float a = j * PI / 4;
            limb(c, (V){c.x + .42f * cosf(a), c.y + .42f * sinf(a), c.z}, .035f, .05f, 4, j % 2 ? BRASSY : 0xb76a3d);
        }
        limb((V){c.x, c.y, c.z + .1f}, (V){c.x, c.y, c.z - .1f}, .13f, .13f, 8, BRASSY);
    }
    limb((V){-2.8f, 2.92f, 4.7f}, (V){2.7f, 2.92f, 4.7f}, .02f, .02f, 4, INKY);
    // The stove, which used to be a bell
    taper(-5, 0, 3.9f, .7f, .6f, .9f, 11, 0x3f3a50);
    taper(-5, .9f, 3.9f, .62f, .4f, .3f, 11, 0x524c66);
    limb((V){-5, 1.2f, 3.9f}, (V){-5, CEILING, 3.9f}, .16f, .16f, 8, 0x3f3a50);
    taper(-3.4f, 0, -1.4f, .3f, .1f, .1f, 7, OAKDARK);
    taper(-3.4f, .1f, -1.4f, .09f, .09f, .62f, 6, OAKDARK);
    taper(-3.4f, .72f, -1.4f, .68f, .68f, .07f, 12, HONEYPINE);
    quad((V){-3.66f, .8f, -1.6f}, (V){-3.2f, .8f, -1.7f}, (V){-3.1f, .8f, -1.24f}, (V){-3.56f, .8f, -1.14f}, LINEN);
    for (int i = 0; i < 4; i++)
        limb((V){-3.55f + .02f * i, .81f, -1.5f + .09f * i}, (V){-3.22f + .02f * i, .81f, -1.57f + .09f * i}, .01f, .01f, 3, INKY);
    for (int i = 0; i < 6; i++) { // Six hooks
        V a = upon(&west, .3f + .5f * i, 2.3f, .05f), b = upon(&west, .3f + .5f * i, 2.24f, .2f);
        limb(a, b, .03f, .025f, 5, BRASSY);
        if (i < 5) {
            limb(b, (V){b.x, 1.55f, b.z}, .035f, .035f, 5, HONEYPINE);
            box3(b.x, 1.42f, b.z, .08f + .01f * i, .16f, .16f, 0x7f8c9c);
        } else {
            slab(&west, .3f + .5f * i, 1.4f, .12f, .22f, .5f, .04f, 0xff9fb4);
            slab(&west, .3f + .5f * i, 1.9f, .12f, .12f, .3f, .04f, 0xff9fb4);
        }
    }
#if defined(DF_IOS_PORT)
    dfBreadBin();
#else
    box3(5.45f, 0, -1.4f, .5f, .9f, 1.6f, 0xa8553c);
    box3(5.45f, .9f, -1.4f, .56f, .06f, 1.66f, HONEYPINE);
    box3(5.45f, .96f, -1.8f, .36f, .46f, .5f, 0xd9c08a); // The bread bin
    for (int i = 0; i < 3; i++)
        taper(5.4f, .96f, -.7f + .32f * i, .15f, .1f, .18f, 7, 0xd99a52);
#endif
    ledge(&east, 2.2f, 2, 1.5f, OAK);
    for (int i = 0; i < 6; i++) {
        V m = upon(&east, 1 + .46f * i, 2.05f, .15f);
#if defined(DF_IOS_PORT)
        dfSpiceJar(m, i);
#else
        jar(m, .13f, .22f, i % 2 ? 0xc87a5a : 0x7fa0b0);
#endif
    }
    ledge(&north, -4.7f, 2.2f, 1, OAK);
    for (int i = 0; i < 3; i++)
        taper(4.2f + .5f * i, 2.25f, 4.84f, .14f, .17f, .2f, 8, 0xb76a3d);
    pane(&west, -3.2f, 0xc4574a);
    rug(.4f, -.6f, 1.5f, 0xc4574a, 0xe0b46a);
}
static void lever(float x, bool down, Color c) {
    float y = down ? .75f : 1.35f;
    limb((V){x, 1, 3.5f}, (V){x, y, 3.1f}, .035f, .03f, 5, 0xc9d3d9);
    taper(x, y - .08f, 3.1f, .09f, .09f, .17f, 8, c);
}
static void kitchenScene(const Game *g, float t) {
    bool done = g->p.homes & TOAST_DONE;
    int n = done ? LEVERS : g->household.lever;
    lever(0, n > 0, 0xfff0d8);
    lever(2, n > 1, 0xe8a24a);
    lever(-2, n > 2, 0xffd66e);
    taper(.9f, .95f, 3.9f, .34f, .38f, .05f, 11, LINEN); // The plate
    if (n < 2) {
        box3(1.8f, 1.42f, 4.3f, .24f, .2f, .04f, 0xc98a4a); // Toast, waiting
        if (!n)
            taper(-.62f, 2.02f, 4.3f, .1f, .07f, .16f, 8, 0xfff0d8);
        else
            taper(.72f, 1, 3.9f, .1f, .07f, .16f, 8, 0xfff0d8);
    } else {
        box3(.9f, 1, 3.9f, .22f, .06f, .2f, 0xc98a4a);
        taper(.86f, 1.06f, 3.88f, .17f, .15f, .03f, 9, 0xffffff);
        taper(.86f, 1.09f, 3.88f, .07f, .04f, .05f, 7, 0xffb43c);
        if (n > 2)
            box3(1.06f, 1.06f, 3.8f, .05f, .05f, .05f, 0xffe27a);
        steam(.9f, 1.15f, 3.9f, t, .16f);
    }
    // Earlier breakfasts
    for (int i = 0; i < 5; i++)
        box3(.6f + .7f * i - .8f * (i % 2), CEILING - .06f, 2.4f + .5f * (i % 3), .2f, .05f, .18f, 0xb87a3e);
    int first = nv;
    box3(-5, .3f, 3.24f, .2f, .24f, .03f, 0xff9a3c);
    aglow(first);
    if (inView(-5, 3.9f, 2))
        glowPool(TALLA_KITCHEN, -4.6f, 2.8f, 1.7f, 120, 0xffa04a);
    if (!hasKitten(&g->p, TALLA_HOUSE))
        kitten(dfKittenPerch(TALLA_HOUSE), -PI / 2, 1, t, false);
}

// Tor's room. The world, as far as one person in bed can get it onto a wall.
static void paperBeast(int kind, V at, float s, Color c) {
    // Flat, facing west, with a stick to hold it by. A shadow is the same shape, bigger.
#define P(along, up) ((V){at.x, at.y + (up) * s, at.z + (along) * s})
    if (kind == 0) { // Goose
        quad(P(-.5f, .2f), P(.2f, .1f), P(.3f, .4f), P(-.4f, .5f), c);
        quad(P(.14f, .3f), P(.3f, .3f), P(.36f, .95f), P(.24f, .95f), c);
        tri(P(.24f, .84f), P(.36f, .98f), P(.62f, .82f), c);
        tri(P(-.5f, .2f), P(-.4f, .5f), P(-.75f, .6f), c);
    } else if (kind == 1) { // Hare
        quad(P(-.4f, .1f), P(.2f, .1f), P(.2f, .5f), P(-.3f, .55f), c);
        quad(P(.12f, .4f), P(.42f, .42f), P(.4f, .7f), P(.14f, .7f), c);
        tri(P(.14f, .66f), P(.24f, .68f), P(-.02f, 1.2f), c);
        tri(P(.24f, .68f), P(.34f, .7f), P(.16f, 1.26f), c);
        tri(P(-.4f, .1f), P(-.3f, .5f), P(-.55f, .4f), c);
        quad(P(-.4f, 0), P(-.1f, 0), P(-.1f, .14f), P(-.4f, .14f), c);
    } else { // Stag
        quad(P(-.5f, .36f), P(.24f, .36f), P(.3f, .7f), P(-.46f, .7f), c);
        for (int i = 0; i < 4; i++) {
            float u = (float[]){-.46f, -.32f, .08f, .2f}[i];
            quad(P(u, 0), P(u + .07f, 0), P(u + .08f, .4f), P(u - .01f, .4f), c);
        }
        quad(P(.14f, .6f), P(.32f, .6f), P(.46f, 1), P(.32f, 1), c);
        tri(P(.3f, .84f), P(.38f, 1.04f), P(.66f, .84f), c);
        for (int k = 0; k < 2; k++) { // Trees grow on its head
            float u = .34f + .08f * k, lean = k ? .24f : -.24f;
            tri(P(u, 1), P(u + .06f, 1), P(u + lean, 1.5f), c);
            tri(P(u + lean * .4f, 1.2f), P(u + lean * .5f, 1.16f), P(u + lean * 1.4f, 1.3f), c);
            tri(P(u + lean * .1f, 1.1f), P(u + lean * .3f, 1.12f), P(u - lean * .2f, 1.4f), c);
        }
    }
#undef P
}
static void torRoom(void) {
    Face north = inside(NORTH_WALL, 6, 5), west = inside(WEST_WALL, 6, 5), east = inside(EAST_WALL, 6, 5);
    pane(&north, 3.4f, 0xffd25a);
    // The pear tree, on its best side
    limb(upon(&north, 3.44f, 1.72f, .16f), upon(&north, 3.36f, 2.4f, .16f), .06f, .05f, 5, 0x6b4a3a);
    for (int i = 0; i < 9; i++) {
        V m = upon(&north, 3.06f + .085f * i, 2.3f + .13f * (i * 4 % 5), .15f);
        taper(m.x, m.y, m.z, .14f, .06f, .17f, 6, i % 3 ? 0x6fa85a : 0x8fbf5a);
        if (i % 4 == 1)
            taper(m.x, m.y - .04f, m.z - .06f, .04f, .02f, .07f, 5, 0xd9c25a);
    }
    // The bed
    box3(.4f, 0, 3.35f, 1.1f, .34f, 1.45f, OAK);
    box3(.4f, .34f, 3.35f, 1.04f, .2f, 1.4f, LINEN);
    box3(.4f, 0, 4.85f, 1.16f, 1.5f, .09f, HONEYPINE);
    for (int i = -1; i <= 1; i++)
        taper(.4f + .5f * i, 1.5f, 4.85f, .2f, .01f, .2f, 8, HONEYPINE);
    box3(.4f, .5f, 4.4f, .8f, .22f, .3f, 0xffffff);
    static const Color patches[] = {0xc4574a, 0xffd25a, 0x5fa8b8, 0x7fa85a, 0xd99cf0};
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 4; j++)
            box3(.4f + .42f * (i - 2), .53f, 2.12f + .42f * j, .205f, .06f, .205f, patches[(i * 2 + j * 3) % 5]);
    // Everything he has drawn since the spring
    for (int i = 0; i < 26; i++) {
        const Face *f = i < 11 ? &west : i < 18 ? &north : &east;
        float u = i < 11 ? -4.3f + .82f * i : i < 18 ? -5.3f + .56f * (i - 11) : -4.4f + .5f * (i - 18), y = 1.5f + .62f * (i * 5 % 4);
        if (i >= 18)
            y = 2.5f + .55f * (i % 3);
        facing(f, u, y, .03f, .22f, .5f, i % 4 ? LINEN : 0xe8f0e0);
        facing(f, u, y + .08f, .035f, .17f, .12f, i % 3 == 0 ? 0x7fa85a : i % 3 == 1 ? 0x6f9fc0 : 0xe8a24a);
        facing(f, u + .05f * (i % 3 - 1), y + .2f, .04f, .06f, .16f, patches[i % 5]);
        facing(f, u, y + .46f, .045f, .02f, .03f, 0xc4574a);
    }
    box3(5.5f, 0, -.2f, .4f, .8f, 2.7f, 0x5f93a8);
    box3(5.5f, .8f, -.2f, .46f, .05f, 2.76f, LINEN);
    // A string of paper birds
    for (int i = 0; i < 9; i++) {
        float x = -4.4f + 1.1f * i, y = 4.2f - .24f * (i % 3);
        limb((V){x, 4.7f, .5f}, (V){x, y, .5f}, .008f, .008f, 3, LINEN);
        tri((V){x - .2f, y + .1f, .5f}, (V){x, y, .5f}, (V){x + .04f, y, .3f}, LINEN);
        tri((V){x + .2f, y + .1f, .5f}, (V){x, y, .5f}, (V){x - .04f, y, .7f}, patches[i % 5]);
    }
    rug(-1.6f, -1, 1.4f, 0x5fa8b8, LINEN);
    box3(-.95f, 0, 3.9f, .26f, .62f, .26f, HONEYPINE); // Pencils, water, a pear
    taper(-.95f, .62f, 3.8f, .09f, .1f, .2f, 7, 0x9fd4e0);
    taper(-1.05f, .62f, 4.02f, .1f, .04f, .18f, 7, 0xc9c25a);
}
static void torScene(const Game *g, float t) {
    bool done = g->p.homes & SHADES_DONE;
    int next = g->household.shade;
    figure(g, (Guest){3, 2, 0, 5, 1, SITTING_DOWN | STILL_SMALL}, (V){.4f, .46f, 3.95f}, PI, 5, 67);
    box3(.4f, .56f, 3, .92f, .16f, .62f, 0x5fa8b8); // Blankets, up to here
    // A lamp on the floor, and one wall for a stage
    int first = nv;
    taper(1.9f, .1f, 1.6f, .1f, .12f, .2f, 7, 0xffe9a8);
    aglow(first);
    taper(1.9f, 0, 1.6f, .16f, .14f, .1f, 8, BRASSY);
    glowPool(TOR_ROOM, 1.7f, 1.5f, 1.9f, 130, 0xffd98a);
    for (int i = 0; i < SHADES; i++) {
        float z = 1.8f - 2 * i;
        limb((V){5.3f, .84f, z}, (V){5.3f, 1.06f, z}, .02f, .02f, 4, OAK);
        paperBeast(i, (V){5.28f, 1.05f, z}, .55f, i == next && !done ? 0xffffff : 0xe8dcc0);
    }
    int held = g->page == TALK ? g->dialog - PAPER_SHADE : -1; // The one being held up, right or wrong
    int shown = held >= 0 && held < SHADES ? held : done ? (int)(t * .2f) % SHADES : next - 1;
    if (shown >= 0) {
        float s = 1.5f + .05f * sinf(t * 1.4f);
        paperBeast(shown, (V){-5.9f, 1.72f, -.6f + .06f * sinf(t * 1.1f)}, s, 0x4f7488);
    }
    if (!hasKitten(&g->p, TOR_HOUSE)) {
        kitten(dfKittenPerch(TOR_HOUSE), PI / 2, 2, t, false);
    }
}

// The Sleepy Paw. A hotel. Nobody has ever paid.
static const Point beds[KITTENS] = {{-6, -1.4f}, {-6, -.4f}, {-6, .6f}, {-6, 1.6f}, {-6, 2.6f}, {-4.9f, 3.6f}};
#if defined(DF_IOS_PORT)
V dfKittenBed(int who) {
    return (V){beds[who].x, (who < 5 ? .26f : 0) + .23f, beds[who].z};
}
#endif
static void catRoom(void) {
    Face north = inside(NORTH_WALL, 7, 5), west = inside(WEST_WALL, 7, 5), east = inside(EAST_WALL, 7, 5);
    box3(-6, 0, .6f, .6f, .26f, 2.6f, OAK);
    static const Color cushion[] = {0xc4574a, 0x5fa8b8, 0x7fa85a, 0xd99cf0, 0xffa65a, 0xffd25a};
    for (int i = 0; i < KITTENS; i++) {
        float y = i < 5 ? .26f : 0;
        taper(beds[i].x, y, beds[i].z, .4f, .44f, .2f, 11, i % 2 ? HONEYPINE : 0xb98a5c);
        taper(beds[i].x, y + .1f, beds[i].z, .36f, .34f, .13f, 11, cushion[i]);
    }
    box3(6.45f, .01f, 2.8f, .5f, 2.49f, 1, OAK); // The wardrobe
    box3(6.4f, 2.5f, 2.8f, .58f, .1f, 1.08f, OAKDARK);
    for (int k = -1; k <= 1; k += 2) {
        box3(5.93f, .2f, 2.8f + .47f * k, .02f, 2.1f, .42f, HONEYPINE);
        taper(5.9f, 1.2f, 2.8f + .08f * k, .035f, .035f, .07f, 6, BRASSY);
    }
    legs(3.4f, -3, .4f, .3f, .9f, OAK);
    box3(3.4f, .9f, -3, .5f, .06f, .4f, HONEYPINE);
    for (int k = -1; k <= 1; k += 2)
        quad((V){3.4f, .99f, -3.2f}, (V){3.4f + .3f * k, .97f, -3.2f}, (V){3.4f + .3f * k, .97f, -2.8f}, (V){3.4f, .99f, -2.8f}, k > 0 ? LINEN : 0xe9d9b4);
    for (int i = 0; i < 5; i++) // Signed, and dated
        taper(3.24f + .07f * (i % 3), .985f, -3.12f + .07f * i, .02f, .02f, .006f, 5, INKY);
    for (int s = 0; s < 3; s++) { // Steps up the wall, to nowhere in particular
        ledge(&north, -3 + 1.7f * s, 1.5f + .7f * s, .62f, OAK);
        ledge(&north, 2.2f + 1.5f * s, 3.2f - .6f * s, .5f, OAK);
    }
    // Something to scratch. It was a table leg, and then they chose it. See catMore.
    taper(3.6f, 0, 3.4f, .4f, .4f, .06f, 9, OAK);
    for (int i = 0; i < 9; i++)
        taper(3.6f, .06f + .16f * i, 3.4f, .13f, .13f, .15f, 8, i % 2 ? 0xd9c08a : 0xc9ac74);
    for (int i = 0; i < 3; i++) { // Room service
        float x = -2.6f + .7f * i;
        taper(x, 0, 3.9f, .22f, .26f, .09f, 9, i == 1 ? 0x5fa8b8 : LINEN);
        taper(x, .06f, 3.9f, .2f, .2f, .04f, 9, i == 1 ? 0xd9ecf4 : 0xb87a4e);
    }
    for (int i = 0; i < 6; i++) { // A portrait of every guest
        facing(&west, -1.4f + .8f * i, 1.7f, .04f, .3f, .7f, OAK);
        facing(&west, -1.4f + .8f * i, 1.76f, .05f, .24f, .58f, LINEN);
        facing(&west, -1.4f + .8f * i, 1.84f, .06f, .13f, .26f, fur[i]);
        for (int k = -1; k <= 1; k += 2)
            tri(upon(&west, -1.4f + .8f * i + .07f * k - .05f, 2.1f, .06f), upon(&west, -1.4f + .8f * i + .07f * k + .05f, 2.1f, .06f),
                upon(&west, -1.4f + .8f * i + .1f * k, 2.24f, .06f), fur[i]);
    }
    pane(&east, -1.4f, 0xffa65a);
    rug(.4f, -.9f, 1.7f, 0xffa65a, LINEN);
    for (int i = 0; i < 3; i++) { // Wool, in various stages
        taper(1.5f + .7f * i, 0, -1.9f + .5f * (i % 2), .12f, .17f, .13f, 8, cushion[i]);
        taper(1.5f + .7f * i, .13f, -1.9f + .5f * (i % 2), .17f, .08f, .12f, 8, cushion[i]);
    }
    limb((V){1.5f, .02f, -1.9f}, (V){.4f, .02f, -2.6f}, .015f, .015f, 3, cushion[0]);
}
static void catScene(const Game *g, float t) {
    const Save *p = &g->p;
    figure(g, (Guest){5, 4, 2, 1, 3, 0}, (V){0, 0, 1.9f}, PI, 5, 71);
#if defined(DF_IOS_PORT)
    dfHotelGuests(g);
#else
    for (int i = 0; i < KITTENS; i++)
        if ((p->homes & CATS_HOME) && i != houseCat(p))
            kitten((V){beds[i].x, i < 5 ? .44f : .18f, beds[i].z}, PI / 2 + .3f * i, i, t, i != (int)(t * .1f) % KITTENS);
#endif
    if (!hasKitten(p, CAT_HOUSE)) // It has been there the whole time
        kitten(dfKittenPerch(CAT_HOUSE), -PI / 2 - .4f, CAT_HOUSE, t, false);
}

// A chest with four drawers. The bottom one's for things nobody ever found, so
// there's a label for each, and a ball of wool once it's gone home.
static void lostChest(void) {
    box3(-4.2f, 0, 4.6f, .72f, 1.18f, .38f, 0x7f6aa0);
    box3(-4.2f, 1.18f, 4.58f, .8f, .06f, .44f, HONEYPINE);
    for (int i = 1; i < 4; i++) {
        box3(-4.2f, .04f + .285f * i, 4.21f, .64f, .24f, .02f, i % 2 ? 0x9f86c4 : 0xb8a4e0);
        for (int k = -1; k <= 1; k += 2)
            limb((V){-4.2f + .32f * k, .16f + .285f * i, 4.19f}, (V){-4.2f + .32f * k, .16f + .285f * i, 4.13f}, .035f, .045f, 6, BRASSY);
    }
    for (int k = -1; k <= 1; k += 2) // On top: a very small globe, and a clock that somebody's sure to want
        taper(-4.2f + .45f * k, 1.24f, 4.6f, .12f, .09f, .05f, 8, OAKDARK);
    limb((V){-4.65f, 1.45f, 4.75f}, (V){-4.65f, 1.45f, 4.45f}, .17f, .17f, 10, 0x5fa8b8);
    limb((V){-3.75f, 1.43f, 4.66f}, (V){-3.75f, 1.43f, 4.5f}, .15f, .15f, 10, BRASSY);
    limb((V){-3.75f, 1.43f, 4.5f}, (V){-3.75f, 1.43f, 4.48f}, .12f, .12f, 10, LINEN);
}
static void bottomDrawer(const Save *p) {
    float out = p->threads & DRAWER_OPEN ? .5f : .06f, z = 4.21f - out;
    box3(-4.2f, .04f, z, .64f, .24f, .03f, 0xffd98a);
    for (int k = -1; k <= 1; k += 2)
        limb((V){-4.2f + .32f * k, .16f, z - .03f}, (V){-4.2f + .32f * k, .16f, z - .1f}, .035f, .045f, 6, BRASSY);
    if (!(p->threads & DRAWER_OPEN))
        return;
    box3(-4.2f, .05f, z + .26f, .6f, .03f, .24f, OAKDARK);
    for (int k = -1; k <= 1; k += 2)
        box3(-4.2f + .61f * k, .05f, z + .26f, .025f, .2f, .24f, OAK);
    if (threadsTied(p)) // Not a thing in it
        return;
    for (int k = 0; k < THREADS; k++) {
        float x = -4.68f + .32f * (k % 4), y = .08f, d = z + (k < 4 ? .36f : .15f);
        if (threadHome(p, k)) {
            taper(x, y, d, .06f, .1f, .08f, 8, threadWool[k]);
            taper(x, y + .08f, d, .1f, .05f, .08f, 8, shade(threadWool[k], 1.1f));
        } else { // A label on a loop of string
            box3(x, y + .05f, d, .1f, .2f, .012f, threadGot(p, k) ? 0xffe9b0 : LINEN);
            for (int i = 0; i < 2; i++)
                box3(x, y + .11f + .07f * i, d - .016f, .065f, .012f, .006f, 0x72505a);
            limb((V){x, y + .24f, d}, (V){x + .05f, y + .33f, d}, .012f, .012f, 3, threadWool[k]);
        }
    }
}
// Lost Property. There's a system. It was put down somewhere.
static void lostRoom(void) {
    Face north = inside(NORTH_WALL, 7, 5), west = inside(WEST_WALL, 7, 5), east = inside(EAST_WALL, 7, 5);
    static const Color odd[] = {0xc4574a, 0x5fa8b8, 0x7fa85a, 0xffd25a, 0xb87a4e, 0xd99cf0, 0x8fa0ac};
    for (int s = 0; s < 3; s++) {
        ledge(&west, 1.6f, .5f + .95f * s, 2.8f, OAK);
        ledge(&north, 0, 1.4f + .95f * s, 6, OAK);
        for (int i = 0; i < 9; i++) {
            V m = upon(&west, -.9f + .6f * i, .55f + .95f * s, .2f);
            Color c = odd[(i * 3 + s) % 7];
            if ((i + s) % 3 == 0) // Gloves. All left.
                for (int k = 0; k < 4; k++)
                    limb((V){m.x, m.y + .16f, m.z + .05f * (k - 1)}, (V){m.x, m.y + .36f + .03f * (k % 3), m.z + .07f * (k - 1)}, .035f, .03f, 4, c);
            else if ((i + s) % 3 == 1)
                box3(m.x, m.y, m.z, .16f, .2f + .07f * (i % 3), .2f, c);
            else
                taper(m.x, m.y, m.z, .15f, .1f, .3f, 8, c);
        }
        for (int i = 0; i < 15; i++) {
            V m = upon(&north, -5.6f + .8f * i, 1.45f + .95f * s, .17f);
            Color c = odd[(i * 2 + 3 * s) % 7];
            int kind = (i * 5 + s * 2) % 4;
            if (kind == 0) { // Hats
                taper(m.x, m.y, m.z, .24f, .24f, .03f, 9, c);
                taper(m.x, m.y + .03f, m.z, .15f, .13f, .2f + .1f * (i % 3), 9, c);
            } else if (kind == 1)
                for (int k = -1; k <= 1; k += 2) { // Boots, sometimes two
                    if (k > 0 && i % 2)
                        continue;
                    taper(m.x + .1f * k, m.y, m.z, .07f, .08f, .32f, 6, c);
                    box3(m.x + .1f * k, m.y, m.z - .08f, .06f, .09f, .12f, shade(c, .8f));
                }
            else if (kind == 2)
                box3(m.x, m.y, m.z, .2f, .28f, .12f, c);
            else {
                limb((V){m.x - .2f, m.y + .1f, m.z}, (V){m.x + .15f, m.y + .3f, m.z}, .03f, .14f, 8, BRASSY);
            }
        }
    }
    // Somebody's door
    box3(6.75f, 0, 2.6f, .08f, 2.7f, .7f, 0x5f8a6a);
    box3(6.64f, .3f, 2.6f, .03f, .9f, .5f, shade(0x5f8a6a, .82f));
    box3(6.64f, 1.4f, 2.6f, .03f, .9f, .5f, shade(0x5f8a6a, .82f));
    taper(6.6f, 1.24f, 3.1f, .05f, .05f, .09f, 7, BRASSY);
    box3(0, 0, .1f, 3.4f, .8f, .46f, 0x7f6aa0); // The table
    box3(0, .8f, .1f, 3.5f, .07f, .54f, HONEYPINE);
    for (int i = 0; i < 3; i++) // A lamp for each of the three
        slab(&north, -2.4f + 2.4f * i, 4.4f, .04f, .5f, .3f, .04f, LINEN);
    box3(6.4f, 0, -1, .5f, .5f, 2.2f, OAK); // Hat boxes
    for (int i = 0; i < 5; i++) {
        float z = -2.8f + .88f * i, y = .5f;
        for (int k = 0; k <= i % 2; k++, y += .36f) {
            taper(6.4f, y, z, .38f, .38f, .26f, 11, odd[(i + 2 * k) % 7]);
            taper(6.4f, y + .26f, z, .41f, .41f, .08f, 11, LINEN);
        }
    }
    for (int i = 0; i < 7; i++) // Umbrellas
        limb((V){4.6f + .14f * (i % 3), .05f, 4.2f + .12f * (i % 2)}, (V){4.4f + .2f * (i % 4), 1.15f, 4.3f}, .07f, .015f, 5, odd[i]);
    taper(4.7f, 0, 4.26f, .3f, .34f, .5f, 9, OAK);
    pane(&east, -3.6f, 0x9f86c4);
    rug(0, -2, 1.4f, 0x9f86c4, 0xe8d8b0);
    lostChest();
}
static void lostScene(const Game *g, float t) {
    const Save *p = &g->p;
    bottomDrawer(p);
    figure(g, (Guest){2, 0, 5, 3, 4, PATCHWORK}, (V){0, 0, 1.9f}, PI, 5, 73);
    if (homesOpen(p, LOST_THING)) { // One enormous sock
        limb((V){-2.5f, .93f, .2f}, (V){-2.2f, .93f, -.1f}, .13f, .14f, 8, 0x6fb06a);
        limb((V){-2.2f, .93f, -.1f}, (V){-2.65f, .93f, -.22f}, .14f, .1f, 8, 0x6fb06a);
        for (int i = 0; i < 6; i++)
            taper(-2.5f + .07f * i, 1, .16f - .06f * i, .05f, .03f, .06f, 5, LINEN);
    }
    if (homesOpen(p, LOST_THING + 1)) {
        limb((V){-.16f, .93f, 0}, (V){.2f, .93f, 0}, .06f, .05f, 7, 0xb9c7d6);
        taper(-.16f, .87f, 0, .1f, .1f, .12f, 8, 0xc9d3d9);
        limb((V){.2f, .92f, 0}, (V){.42f, .89f, -.2f}, .012f, .012f, 3, 0xc4574a);
    }
    if (homesOpen(p, LOST_THING + 2)) {
        box3(2.4f, .87f, 0, .14f, .07f, .18f, 0xc4574a);
        box3(2.41f, .88f, -.005f, .13f, .05f, .18f, LINEN);
    }
    if (!hasKitten(p, LOST_HOUSE)) {
        taper(5.8f, .5f, -1.6f, .3f, .32f, .2f, 11, 0xffd25a);
        kitten(dfKittenPerch(LOST_HOUSE), -PI / 2, 4, t, false);
    } else {
        taper(5.8f, .5f, -1.6f, .3f, .32f, .26f, 11, 0xffd25a);
    }
}

// The clock house. The three in the middle are the difficult ones.
static void dial(V c, float r, Color rim, bool roman) {
    limb((V){c.x, c.y, c.z + .06f}, (V){c.x, c.y, c.z}, r * 1.14f, r * 1.14f, 16, rim);
    limb((V){c.x, c.y, c.z}, (V){c.x, c.y, c.z - .02f}, r, r, 16, LINEN);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, l = i % 3 ? .1f : .2f;
        limb((V){c.x - r * .88f * sinf(a), c.y + r * .88f * cosf(a), c.z - .025f}, (V){c.x - r * (.88f - l) * sinf(a), c.y + r * (.88f - l) * cosf(a), c.z - .025f},
             r * (roman ? .035f : .05f), r * .03f, 4, INKY);
    }
}
// Seen from the south, looking north, so that clockwise is toward the west... which is the right.
static void hands(V c, float r, float hour, float minute) {
    float h = hour * PI / 6, m = minute * PI / 30;
    limb((V){c.x, c.y, c.z - .045f}, (V){c.x + r * .5f * sinf(h), c.y + r * .5f * cosf(h), c.z - .045f}, r * .06f, r * .03f, 5, INKY);
    limb((V){c.x, c.y, c.z - .06f}, (V){c.x + r * .78f * sinf(m), c.y + r * .78f * cosf(m), c.z - .06f}, r * .04f, r * .02f, 5, 0xc4574a);
    limb((V){c.x, c.y, c.z - .02f}, (V){c.x, c.y, c.z - .08f}, r * .09f, r * .07f, 8, BRASSY);
}
static void clockRoom(void) {
    Face west = inside(WEST_WALL, 6, 5), east = inside(EAST_WALL, 6, 5);
    box3(-3, 0, 4.5f, .55f, .3f, .4f, OAKDARK); // Tall
    box3(-3, .3f, 4.55f, .4f, 1.9f, .32f, OAK);
    box3(-3, 2.2f, 4.5f, .58f, 1.2f, .4f, OAK);
    tri((V){-3.6f, 3.4f, 4.1f}, (V){-2.4f, 3.4f, 4.1f}, (V){-3, 3.8f, 4.1f}, OAKDARK);
    box3(-3, .6f, 4.21f, .26f, 1.4f, .02f, INKY);
    dial((V){-3, 2.8f, 4.08f}, .44f, BRASSY, true);
    dial((V){0, 2.6f, 4.86f}, .85f, 0xb76a3d, false); // Round
    box3(3, 2, 4.7f, .55f, 1.05f, .24f, OAK); // Cuckoo
    for (int k = -1; k <= 1; k += 2)
        quad((V){3, 3.6f, 4.4f}, (V){3 + .75f * k, 2.95f, 4.4f}, (V){3 + .75f * k, 2.95f, 4.96f}, (V){3, 3.6f, 4.96f}, k > 0 ? 0x5f8a6a : 0x4f7a5a);
    dial((V){3, 2.44f, 4.44f}, .32f, 0x5f8a6a, true);
    for (int k = -1; k <= 1; k += 2) // Fir cones
        taper(3 + .3f * k, .9f + .1f * k, 4.7f, .06f, .1f, .24f, 7, OAKDARK);
    // Everyone else
    for (int i = 0; i < 9; i++) {
        const Face *f = i < 5 ? &west : &east;
        float u = i < 5 ? -3.6f + 1.8f * i : 1.6f + .95f * (i - 5), y = 2 + .75f * (i * 2 % 3), r = .24f + .06f * (i % 3);
        if (i == 0)
            continue;
        V a = upon(f, u, y, 0), b = upon(f, u, y, .1f), c = upon(f, u, y, .12f);
        limb(a, b, r * 1.15f, r * 1.15f, 12, i % 2 ? BRASSY : 0xb76a3d);
        limb(b, c, r, r, 12, LINEN);
        float s = i * 1.7f;
        limb(upon(f, u, y, .14f), upon(f, u + r * .5f * sinf(s), y + r * .5f * cosf(s), .14f), .02f, .015f, 4, INKY);
        limb(upon(f, u, y, .15f), upon(f, u + r * .75f * cosf(s), y + r * .75f * sinf(s), .15f), .015f, .012f, 4, INKY);
    }
    box3(5.5f, 0, -.6f, .4f, 2, 2, OAK); // Tiny drawers
    for (int i = 0; i < 9; i++)
        for (int j = 0; j < 8; j++) {
            float z = -2.35f + .44f * i, y = .12f + .23f * j;
            box3(5.08f, y, z, .02f, .19f, .19f, (i * 3 + j) % 4 ? HONEYPINE : 0xd9a86a);
            taper(5.05f, y + .08f, z, .022f, .022f, .04f, 5, BRASSY);
        }
    legs(-1.9f, -.6f, .7f, .4f, .8f, OAKDARK); // The bench, with half of something on it
    box3(-1.9f, .8f, -.6f, .85f, .07f, .5f, HONEYPINE);
    for (int i = 0; i < 6; i++) {
        float x = -2.5f + .24f * i, z = -.6f + .2f * (i % 3 - 1), r = .06f + .03f * (i % 3);
        taper(x, .87f, z, r, r, .03f, 9, i % 2 ? BRASSY : 0xb76a3d);
    }
    pane(&west, -2.9f, 0x5f7f98);
    rug(1.6f, -1.2f, 1.4f, 0x5f7f98, BRASSY);
}
static void clockScene(const Game *g, float t) {
    bool done = g->p.homes & CLOCKS_DONE;
    figure(g, (Guest){0, 1, 6, 2, 5, POST_RIDER}, (V){0, 0, 1.7f}, PI, 5, 79);
    float beat = done ? sinf(t * PI) : 0;
    // A room that agrees has one tick in it. Until then there are three.
    hands((V){-3, 2.8f, 4.06f}, .44f, clockHour(g, 0), 0);
    hands((V){0, 2.6f, 4.84f}, .85f, clockHour(g, 1), 0);
    hands((V){3, 2.44f, 4.42f}, .32f, clockHour(g, 2), 0);
    float a = .3f * (done ? beat : sinf(t * 2.1f)), b = .3f * (done ? beat : sinf(t * 4.3f + 1));
    limb((V){-3, 2, 4.18f}, (V){-3 + sinf(a), 2 - 1.1f * cosf(a), 4.18f}, .02f, .02f, 4, BRASSY);
    limb((V){-3 + sinf(a), 2 - 1.1f * cosf(a), 4.2f}, (V){-3 + sinf(a), 2 - 1.1f * cosf(a), 4.14f}, .14f, .14f, 10, BRASSY);
    limb((V){3, 2, 4.6f}, (V){3 + .5f * sinf(b), 2 - .5f * cosf(b), 4.6f}, .015f, .015f, 4, BRASSY);
    taper(3 + .5f * sinf(b), 1.94f - .5f * cosf(b), 4.6f, .07f, .05f, .1f, 7, 0xc4574a);
    if (done && fmodf(t, 12) < 2) { // It never gets tired of this
        float out = .3f * sinf(PI * fmodf(t, 12) / 2);
        limb((V){3, 3.12f, 4.5f}, (V){3, 3.14f, 4.42f - out}, .08f, .07f, 7, 0x6fa8d8);
        limb((V){3, 3.14f, 4.42f - out}, (V){3, 3.13f, 4.32f - out}, .035f, .005f, 5, BRASSY);
    }
    if (!hasKitten(&g->p, CLOCK_HOUSE)) { // In the case of one that stopped
        box3(-5.5f, 0, -1.9f, .4f, .9f, .5f, OAK);
        kitten(dfKittenPerch(CLOCK_HOUSE), PI / 2, 5, t, false);
    } else
        box3(-5.5f, 0, -1.9f, .4f, .9f, .5f, OAK);
}

void homeRoom(int area) {
    static void (*const furnish[HOUSEHOLDS])(void) = {sweetRoom, kitchenRoom, torRoom, catRoom, lostRoom, clockRoom};
    int house = houseOf(area);
#if defined(DF_IOS_PORT)
    paneledWalls(decor6 + house, places[area].width, places[area].depth);
    dfInsideDoor(house, places[area].depth, decor6[house].trim, decor6[house].panel);
#else
    roomShell(decor6 + house, places[area].width, places[area].depth);
#endif
    furnish[house]();
    furnishRoom(house);
}
void homeScene(const Game *g) {
    static void (*const live[HOUSEHOLDS])(const Game *, float) = {sweetScene, kitchenScene, torScene, catScene, lostScene, clockScene};
    int house = houseOf(g->p.area);
    float t = renderPose(g) * DT;
    live[house](g, t);
    furnishScene(g, house, t);
    roomLamps(g->p.area, decor6[house].panel);
}
// Whoever followed you back to the cottage, on the rug.
void cottageCat(const Game *g) {
    int who = houseCat(&g->p);
    if (who < 0 || g->p.area != HOME)
        return;
    float t = g->poseTime * DT;
    V at = {1.55f, .05f, .2f};
    contact(HOME, at.x, at.z, .34f, .3f, 130);
    bool near = dist(g->p.x - at.x, g->p.z - at.z) < 2.6f;
    kitten(at, near ? atan2f(g->p.x - at.x, g->p.z - at.z) : -2.2f, who, t, !near);
}

// The counter at the Sugar Mouse, and at two more shops since.
void sweetPanel(const Game *g) {
    const Save *p = &g->p;
    Save copy = *p;
    int trade = g->household.trade, share = tradeShare(p, trade), coins = *tradeTill(&copy, trade) / DAY_TICKS;
    const Counter *shop = counters + trade;
    const Sweet *goods = shop->goods;
    const ShopPart *parts = shop->parts;
    panel(40, 26, 560, 58);
    label(62, 40, 1, GOLD, "%s", shop->title);
    icon(478, 43, 25, I_COIN, GOLD);
    label(511, 46, 0, CREAM, "%d", p->gold);
    panel(40, 96, 560, 320);
    for (int i = 0; i < SWEET_ROWS; i++) {
        int y = 108 + 30 * i + (i >= SWEETS ? 12 : 0);
        bool hot = g->row == i;
        if (hot)
            rect(52, y, 536, 30, SELECTED, 255);
        if (i < SWEETS) {
            icon(62, y + 5, 21, I_HEART, hot ? GOLD : MUTED);
            label(96, y + 6, 0, hot ? GOLD : CREAM, "%s", goods[i].name);
            icon(512, y + 6, 20, I_COIN, GOLD);
            label(540, y + 6, 0, p->gold >= goods[i].price ? CREAM : MUTED, "%d", goods[i].price);
        } else if (i == SWEETS) {
            icon(62, y + 5, 21, I_HOME, hot ? GOLD : TEAL);
            label(96, y + 6, 0, hot ? GOLD : CREAM, "%s", share == SHOP_PARTS ? "Your shop too" : parts[share].name);
            if (share < SHOP_PARTS) {
                icon(512, y + 6, 20, I_COIN, GOLD);
                label(540, y + 6, 0, p->gold >= parts[share].price ? CREAM : MUTED, "%d", parts[share].price);
            }
        } else {
            icon(62, y + 5, 21, I_COIN, share ? GOLD : MUTED);
            label(96, y + 6, 0, hot ? GOLD : share ? CREAM : MUTED, "Your jar");
            label(540, y + 6, 0, coins ? GOLD : MUTED, "%d", coins);
        }
    }
    rect(62, 306, 516, 1, GOLD, 145);
    char text[160];
    if (g->household.sure)
        snprintf(text, sizeof text, "Pay %d coins? You'll get %d a day, for as long as people like %s. It's all paid back in %d days.", parts[share].price, parts[share].rate,
                 shop->like, (parts[share].price + parts[share].rate - tradeRate(p, trade) - 1) / (parts[share].rate - tradeRate(p, trade)));
    else if (g->row < SWEETS)
        snprintf(text, sizeof text, "%s", g->household.eaten == g->row + 1 ? goods[g->row].eaten : goods[g->row].words);
    else if (g->row == SWEETS) {
        const ShopWork *work = shopWork(p, trade);
        if (work)
            snprintf(text, sizeof text, "%s", work->counter);
        else
            snprintf(text, sizeof text, "%s %s", share ? parts[share - 1].done : "", share < SHOP_PARTS ? parts[share].words : "");
    } else if (share)
        snprintf(text, sizeof text, "%d coins a day go in. It fills up while you're out, and never goes down by itself.", tradeRate(p, trade));
    else
        snprintf(text, sizeof text, "%s", shop->empty);
    paragraph(text, 62, 316, 510, CREAM);
    if (g->notice)
        label(62, 390, 0, GOLD, "%s", g->msg);
    else if (!g->household.sure && !g->household.eaten &&
             (p->parcels & (TRADE_SENT << (FIRST_SHOP + trade)))) {
        static const char *const thanks[TRADES_OPEN] = {
            [SWEET_TRADE] = "Your petals gave the mice purple ears.",
            [BOWL_TRADE] = "The net crew drank your tea at sea.",
            [BAKERY_TRADE] = "Your honey kept the buns up there.",
            [TOAST_TRADE] = "To you! We've kept one drop to toast you.",
            [QUIET_TRADE] = "Shh. The night cooks loved your supper.",
            [COCOA_TRADE] = "Your glass stopped the chocolate leak."
        };
        label(62, 390, 0, TEAL, "%s", thanks[trade]);
    }
    rect(16, 428, 608, 38, INK, 241);
    label(-320, 435, 0, CREAM, "%s", counterPrompt(g, coins));
}
