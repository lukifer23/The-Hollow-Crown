#include "dungeon.h"
#include "interface.h"
#include "joinery.h"
#include "thicket.h"
#include <stdlib.h>

// Everything that has been carried into six houses since somebody first moved
// in. No corner is empty for long in Brindlewick.
static const Color bright[] = {0xff7f9a, 0xffd25a, 0x7fd8b0, 0x9fb8ff, 0xffa65a, 0xd99cf0};
static const Color cloth[] = {0xc4574a, 0x5fa8b8, 0x7fa85a, 0xffd25a, 0xb87a4e, 0xd99cf0, 0x8fa0ac};

static void ball(V c, float r, Color col) {
    taper(c.x, c.y - r, c.z, r * .5f, r, r * .7f, 7, col);
    taper(c.x, c.y - r * .3f, c.z, r, r * .92f, r * .6f, 7, col);
    taper(c.x, c.y + r * .3f, c.z, r * .92f, r * .3f, r * .7f, 7, shade(col, 1.08f));
}
static void stool(float x, float z, float h, Color seat) {
    for (int k = 0; k < 3; k++) {
        float a = k * 2.09f + .4f;
        limb((V){x + .25f * sinf(a), 0, z + .25f * cosf(a)}, (V){x + .1f * sinf(a), h, z + .1f * cosf(a)}, .035f, .035f, 5, OAKDARK);
    }
    taper(x, h, z, .24f, .27f, .07f, 10, seat);
}
static void pot(float x, float z, float s, int plant) { // Something green by the door
    taper(x, 0, z, .2f * s, .28f * s, .36f * s, 9, plant ? 0xb8674a : 0x6f8fb0);
    taper(x, .36f * s, z, .3f * s, .3f * s, .06f, 9, plant ? 0xd08058 : 0x88a8c8);
    for (int i = 0; i < 9; i++) {
        float a = i * 2.4f, r = (.2f + .05f * (i % 3)) * s, h = (.75f + .11f * (i % 4)) * s;
        V tip = {x + r * 1.7f * sinf(a), h, z + r * 1.7f * cosf(a)};
        limb((V){x, .36f * s, z}, tip, .015f, .015f, 3, 0x4f7a4a);
        tri((V){tip.x - .12f * cosf(a), h - .02f, tip.z + .12f * sinf(a)}, (V){tip.x + .12f * cosf(a), h - .02f, tip.z - .12f * sinf(a)},
            (V){tip.x + .14f * sinf(a), h + .22f, tip.z + .14f * cosf(a)}, i % 3 ? 0x6fa85a : 0x8fc06a);
        if (plant && i % 3 == 0)
            taper(tip.x, h + .04f, tip.z, .05f, .07f, .07f, 6, i % 2 ? 0xffd25a : 0xf7a0b0);
    }
}
// Coats, boots and somebody's hat. Every house has the same corner.
static void doorway2(float w, float d, int house) {
    Face south = inside(SOUTH_WALL, w, d);
    slab(&south, 2.05f, 1.86f, 0, .82f, .1f, .07f, OAK);
    for (int i = 0; i < 4; i++) {
        float u = 1.45f + .4f * i;
        limb(upon(&south, u, 1.91f, .07f), upon(&south, u, 1.97f, .2f), .025f, .03f, 5, BRASSY);
        if (i == 3) { // The hat
            limb(upon(&south, u, 1.82f, .1f), upon(&south, u, 1.84f, .15f), .26f, .26f, 9, cloth[(house + 4) % 7]);
            limb(upon(&south, u, 1.84f, .15f), upon(&south, u, 1.86f, .34f), .15f, .12f, 9, cloth[(house + 4) % 7]);
            continue;
        }
        Color c = cloth[(house + 2 * i) % 7];
        float drop = .8f + .16f * ((i + house) % 3);
        quad(upon(&south, u - .07f, 1.9f, .17f), upon(&south, u + .07f, 1.9f, .17f), upon(&south, u + .19f, 1.9f - drop, .13f), upon(&south, u - .19f, 1.9f - drop, .13f), c);
        quad(upon(&south, u - .07f, 1.9f, .17f), upon(&south, u - .19f, 1.9f - drop, .13f), upon(&south, u - .2f, 1.9f - drop, .04f), upon(&south, u - .08f, 1.9f, .04f), shade(c, .8f));
        quad(upon(&south, u + .07f, 1.9f, .17f), upon(&south, u + .19f, 1.9f - drop, .13f), upon(&south, u + .2f, 1.9f - drop, .04f), upon(&south, u + .08f, 1.9f, .04f), shade(c, .8f));
        facing(&south, u, 1.9f - drop + .02f, .15f, .17f, .05f, shade(c, 1.15f));
    }
    for (int i = 0; i < 3; i++) // Boots, in order of size
        for (int k = -1; k <= 1; k += 2) {
            V m = upon(&south, 1.45f + .5f * i + .1f * k, 0, .3f);
            float s = 1 - .2f * i;
            taper(m.x, 0, m.z, .075f * s, .085f * s, .36f * s, 7, cloth[(house + i + 3) % 7]);
            box3(m.x, .005f, m.z + .09f * s, .07f * s, .11f * s, .13f * s, shade(cloth[(house + i + 3) % 7], .8f));
        }
    pot(-1.55f, -d + .5f, 1.05f, house % 2);
}
// Paper from the good end of the market, hung by somebody patient.
static void papered(float w, float d, Color wall, Color sprig) {
    for (int side = 0; side < 4; side++) {
        Face f = inside(side, w, d);
        float half = side < 2 ? d : w, lit = side == EAST_WALL ? 1 : side == WEST_WALL ? .92f : side == NORTH_WALL ? 1.03f : .86f;
        int n = (int)(half / .62f);
        for (int i = 0; i < n; i++) {
            float u = -half + (2 * i + 1) * half / n;
            if (i % 2) {
                facing(&f, u, 1.15f, .012f, half / n * .92f, CEILING_AT - 1.36f, shade(wall, lit * .945f));
                continue;
            }
            for (int k = 0; k < 4; k++) { // A flower and two leaves
                float y = 1.55f + .92f * k;
                quad(upon(&f, u - .075f, y, .014f), upon(&f, u, y - .1f, .014f), upon(&f, u + .075f, y, .014f), upon(&f, u, y + .1f, .014f), shade(sprig, lit));
                for (int s = -1; s <= 1; s += 2)
                    tri(upon(&f, u, y - .1f, .014f), upon(&f, u + .16f * s, y - .1f, .014f), upon(&f, u + .08f * s, y - .2f, .014f), shade(sprig, lit * .88f));
            }
        }
    }
}
static void lolly(V c, float r, Color a, Color b, bool stick) {
    if (stick)
        limb((V){c.x, c.y - r * 3, c.z}, c, .025f, .025f, 5, LINEN);
    limb((V){c.x, c.y, c.z + .05f}, (V){c.x, c.y, c.z - .05f}, r, r, 12, a);
    for (int k = 0; k < 6; k++) { // The swirl, both sides of it
        float t = k * PI / 3;
        for (int s = -1; s <= 1; s += 2)
            tri((V){c.x, c.y, c.z + .056f * s}, (V){c.x + r * .95f * sinf(t), c.y + r * .95f * cosf(t), c.z + .056f * s},
                (V){c.x + r * .95f * sinf(t + .55f), c.y + r * .95f * cosf(t + .55f), c.z + .056f * s}, b);
    }
}

// The Sugar Mouse: gingerbread, barrels, and a wall you can help yourself from.
static void sweetMore(void) {
    Face west = inside(WEST_WALL, 6, 5), east = inside(EAST_WALL, 6, 5);
    // Mix yourself a bag. Two rows of trays, tipped so that you can see in.
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < 4; i++) {
            float z = -4 + .84f * i, x = -5.62f + .52f * s, y = .92f - .36f * s;
            box3(x, 0, z, .25f, y, .39f, s ? 0xe58fa6 : 0xd97f98);
            box3(x + .02f, y, z, .27f, .09f, .41f, LINEN);
            for (int j = 0; j < 7; j++)
                ball((V){x - .12f + .13f * (j % 3), y + .13f + .015f * (j % 2), z - .24f + .08f * j}, .075f, bright[(i * 2 + s + j % 2) % 6]);
        }
    slab(&west, -2.74f, 1.3f, .05f, 1.2f, .34f, .05f, 0xb8434f);
    for (int i = 0; i < 7; i++) // MIX A BAG, more or less
        facing(&west, -3.6f + .28f * i, 1.4f, .11f, .08f, .06f + .06f * (i % 3), LINEN);
    // Gingerbread houses under the window
    box3(5.52f, 0, -2.4f, .4f, .62f, 1.45f, 0xe58fa6);
    box3(5.5f, .62f, -2.4f, .46f, .06f, 1.5f, LINEN);
    for (int i = 0; i < 3; i++) {
        float z = -3.45f + 1.05f * i, h = .34f + .1f * (i == 1);
        box3(5.5f, .68f, z, .24f, h, .28f, 0xb87a4e);
        for (int k = -1; k <= 1; k += 2) {
            quad((V){5.2f, .68f + h - .03f, z + .36f * k}, (V){5.8f, .68f + h - .03f, z + .36f * k}, (V){5.8f, 1.02f + h, z}, (V){5.2f, 1.02f + h, z}, LINEN);
            facing(&(Face){5.26f, z, -1, 0}, .15f * k, .68f + h * .5f, .012f, .055f, .11f, 0xfff0a8);
        }
        for (int k = 0; k < 2; k++)
            tri((V){5.24f + .52f * k, .68f + h, z - .28f}, (V){5.24f + .52f * k, .68f + h, z + .28f}, (V){5.24f + .52f * k, .98f + h, z}, 0xc98a5c);
        facing(&(Face){5.26f, z, -1, 0}, 0, .685f, .012f, .06f, .18f, 0x7a4a3a);
        for (int j = 0; j < 5; j++)
            ball((V){5.2f, .69f + h + .07f * (2 - abs(j - 2)), z - .28f + .14f * j}, .045f, bright[(i + j) % 6]);
    }
    // Lollipops as big as your head, in barrels
    for (int b = 0; b < 2; b++) {
        float x = 4.5f + .95f * b, z = -4.45f + .25f * b;
        taper(x, 0, z, .3f, .38f, .36f, 11, OAK);
        taper(x, .36f, z, .38f, .3f, .36f, 11, OAK);
        for (int k = 0; k < 2; k++)
            taper(x, .16f + .36f * k, z, .375f, .375f, .05f, 11, INKY);
        for (int i = 0; i < 4; i++) {
            float a = i * 1.57f + b;
            lolly((V){x + .24f * sinf(a), 1.3f + .16f * (i % 3), z + .2f * cosf(a)}, .21f, bright[(i + 3 * b) % 6], LINEN, true);
        }
    }
    // And six more that got away
    for (int i = 0; i < 6; i++) {
        float x = -4.5f + 1.8f * i, z = .5f + .55f * (i % 2), y = 3.55f + .22f * (i * 2 % 3);
        limb((V){x, 4.8f, z}, (V){x, y + .3f, z}, .012f, .012f, 3, LINEN);
        lolly((V){x, y, z}, .32f, bright[i], i % 2 ? LINEN : bright[(i + 2) % 6], false);
    }
    for (int i = 0; i < 10; i++) // The counter is a sweet too
        box3(-2.7f + .6f * i, .06f, 1.474f, .15f, .66f, .012f, i % 2 ? 0xfff0dc : 0xff9fb4);
    // Scales, and a till that goes ding
    taper(-.5f, 1.04f, 1.75f, .16f, .1f, .08f, 8, BRASSY);
    limb((V){-.5f, 1.1f, 1.75f}, (V){-.5f, 1.5f, 1.75f}, .025f, .025f, 5, BRASSY);
    limb((V){-.76f, 1.47f, 1.75f}, (V){-.24f, 1.43f, 1.75f}, .02f, .02f, 4, BRASSY);
    for (int k = -1; k <= 1; k += 2) {
        limb((V){-.5f + .26f * k, 1.45f, 1.75f}, (V){-.5f + .26f * k, 1.25f, 1.75f}, .008f, .008f, 3, INKY);
        taper(-.5f + .26f * k, 1.2f, 1.75f, .05f, .13f, .05f, 8, BRASSY);
    }
    box3(2.85f, 1.04f, 1.95f, .19f, .24f, .2f, 0x8a5a7a);
    box3(2.85f, 1.28f, 2.03f, .19f, .2f, .1f, 0x9f6f90);
    box3(2.85f, 1.34f, 1.92f, .13f, .09f, .012f, LINEN);
    // A small table, for people who can't wait until they're outside
    taper(3.2f, 0, -2.2f, .3f, .08f, .08f, 9, 0xb8434f);
    taper(3.2f, .08f, -2.2f, .06f, .06f, .66f, 7, LINEN);
    taper(3.2f, .74f, -2.2f, .52f, .52f, .06f, 14, 0xff9fb4);
    taper(3.2f, .8f, -2.2f, .4f, .4f, .008f, 14, LINEN);
    stool(2.45f, -2.6f, .48f, 0x7fd8b0);
    stool(3.7f, -3.05f, .48f, 0xffd25a);
    for (int k = 0; k < 2; k++) { // Two milkshakes, one enormous
        taper(3.05f + .32f * k, .81f, -2.3f + .16f * k, .07f, .1f + .03f * k, .24f + .14f * k, 9, k ? 0xff9fb4 : 0xfff0a8);
        ball((V){3.05f + .32f * k, 1.09f + .14f * k, -2.3f + .16f * k}, .09f, LINEN);
        limb((V){3.08f + .32f * k, 1.05f + .1f * k, -2.3f + .16f * k}, (V){3.14f + .32f * k, 1.4f + .14f * k, -2.3f + .16f * k}, .014f, .014f, 4, 0xc4574a);
    }
    for (int i = 0; i < 3; i++) { // Dragons, along the east wall. Toffee.
        ledge(&east, 3.6f, 1.6f + .72f * i, 1.1f, OAK);
        for (int k = 0; k < 3; k++) {
            V m = upon(&east, 2.85f + .72f * k, 1.65f + .72f * i, .17f);
            Color c = i == 1 ? 0xc87a3a : bright[(i + k * 2) % 6];
            taper(m.x, m.y, m.z, .16f, .1f, .16f, 7, c);
            limb((V){m.x, m.y + .1f, m.z - .06f}, (V){m.x - .02f, m.y + .33f, m.z - .12f}, .06f, .05f, 6, c);
            limb((V){m.x - .02f, m.y + .33f, m.z - .12f}, (V){m.x - .04f, m.y + .33f, m.z - .25f}, .055f, .03f, 6, c);
            for (int s = -1; s <= 1; s += 2)
                tri((V){m.x + .04f * s, m.y + .15f, m.z}, (V){m.x + .04f * s, m.y + .15f, m.z + .14f}, (V){m.x + .19f * s, m.y + .4f, m.z + .1f}, shade(c, 1.2f));
        }
    }
}
// Talla's kitchen: one big table, and dinner always nearly ready.
static void kitchenMore(void) {
    Face north = inside(NORTH_WALL, 6, 5), east = inside(EAST_WALL, 6, 5), south = inside(SOUTH_WALL, 6, 5);
    for (int j = 0; j < 2; j++) // Tiles. Pip did the ones that aren't straight.
        for (int i = 0; i < 16; i++)
            facing(&north, -3.1f + .413f * i, 1.18f + .37f * j, .125f, .19f, .34f, (i + j) % 2 ? 0x7fb0c0 : (i * 3 + j) % 5 ? LINEN : 0xe8a24a);
    box3(3.7f, .72f, -3.4f, 1.15f, .09f, .72f, HONEYPINE); // The table
    legs(3.7f, -3.4f, 1, .58f, .72f, OAKDARK);
    box3(3.7f, .812f, -3.4f, .28f, .008f, .7f, 0xc4574a);
    taper(3.7f, .824f, -3.4f, .24f, .32f, .26f, 11, 0x3f3a50); // Stew
    taper(3.7f, 1.06f, -3.4f, .28f, .28f, .035f, 11, 0xc8743a);
    limb((V){3.7f, 1.06f, -3.4f}, (V){3.96f, 1.42f, -3.52f}, .03f, .035f, 5, HONEYPINE);
    for (int i = 0; i < 3; i++) { // Three bowls, three sizes
        float x = 2.9f + .8f * i, z = i == 1 ? -2.92f : -3.2f - .1f * i, r = .2f - .035f * i;
        taper(x, .812f, z, r * .6f, r, .09f, 9, cloth[i]);
        limb((V){x + r + .05f, .83f, z - .12f}, (V){x + r + .05f, .83f, z + .12f}, .018f, .018f, 4, BRASSY);
    }
    stool(2.75f, -2.4f, .5f, 0x7fa85a);
    stool(3.7f, -2.3f, .42f, 0xffd25a);
    stool(4.7f, -2.45f, .62f, 0xc4574a);
    // Pans, over the bench, biggest first
    for (int k = -1; k <= 1; k += 2)
        limb((V){2.6f * k, CEILING_AT - .3f, 3.3f}, (V){2.6f * k, 3.7f, 3.3f}, .02f, .02f, 4, INKY);
    limb((V){-2.8f, 3.7f, 3.3f}, (V){2.8f, 3.7f, 3.3f}, .04f, .04f, 6, OAKDARK);
    for (int i = 0; i < 6; i++) {
        float x = -2.3f + .92f * i, r = .32f - .032f * i;
        limb((V){x, 3.72f, 3.3f}, (V){x, 3.4f, 3.3f}, .025f, .03f, 4, INKY);
        limb((V){x, 3.4f - r, 3.24f}, (V){x, 3.4f - r, 3.36f}, r, r * .9f, 11, i % 2 ? 0xb76a3d : 0x5a5670);
        limb((V){x, 3.4f - r, 3.232f}, (V){x, 3.4f - r, 3.24f}, r * .8f, r * .8f, 11, i % 2 ? 0xd88a54 : 0x74708c);
    }
    for (int s = 0; s < 2; s++) // Onions, and something Pip says is garlic
        for (int i = 0; i < 6; i++)
            ball((V){-4.2f + .06f * (i % 2) + 8.3f * s, 4.4f - .19f * i, .1f + .05f * (i % 3)}, .11f, s ? 0xf2e6d0 : 0xc87a4a);
    for (int i = 0; i < 9; i++) { // Firewood
        int row = i < 4 ? 0 : i < 7 ? 1 : 2, at = i < 4 ? i : i < 7 ? i - 4 : i - 7;
        float z = 2.05f + .25f * at + .125f * row, y = .13f + .21f * row;
        limb((V){-5.85f, y, z}, (V){-5.2f, y, z}, .12f, .12f, 7, i % 2 ? 0x7d5439 : 0x8a6142);
        limb((V){-5.2f, y, z}, (V){-5.19f, y, z}, .1f, .1f, 7, 0xe0b684);
    }
    // The sink, and what's in it
    box3(5.45f, 0, 2.2f, .5f, .84f, 1, 0xa8553c);
    box3(5.45f, .84f, 2.2f, .54f, .08f, 1.04f, 0xe8dcc8);
    box3(5.42f, .922f, 2.2f, .36f, .012f, .6f, 0x8fc4d4);
    limb((V){5.85f, .9f, 2.2f}, (V){5.85f, 1.42f, 2.2f}, .04f, .04f, 6, BRASSY);
    limb((V){5.85f, 1.42f, 2.2f}, (V){5.5f, 1.36f, 2.2f}, .04f, .04f, 6, BRASSY);
    for (int i = 0; i < 6; i++)
        taper(5.42f + .02f * (i % 3 - 1), .93f + .05f * i, 2.95f + .02f * (i % 2), .2f - .01f * (i % 3), .23f - .01f * (i % 3), .045f, 10, i % 2 ? LINEN : cloth[i % 4]);
    for (int i = 0; i < 5; i++)
        ball((V){5.3f + .07f * (i % 3), .97f, 1.95f + .11f * i}, .07f, 0xf4fbff);
    // Things that are going to be mended
    ledge(&south, -3.9f, 1.5f, 1.4f, OAK);
    V m = upon(&south, -4.9f, 1.55f, .17f);
    taper(m.x, m.y, m.z, .17f, .1f, .24f, 9, 0x8fa0ac);
    limb((V){m.x + .1f, m.y + .1f, m.z}, (V){m.x + .32f, m.y + .24f, m.z}, .04f, .03f, 5, 0x8fa0ac);
    m = upon(&south, -4.1f, 1.8f, .14f);
    for (int j = 0; j < 7; j++)
        limb(m, (V){m.x + .24f * cosf(j * .9f), m.y + .24f * sinf(j * .9f), m.z}, .025f, .04f, 4, j ? OAK : 0xc4574a);
    m = upon(&south, -3.3f, 1.55f, .16f);
    box3(m.x, m.y, m.z, .2f, .26f, .13f, 0x7fa85a);
    for (int j = 0; j < 4; j++)
        limb((V){m.x - .1f + .07f * j, m.y + .26f, m.z}, (V){m.x - .16f + .12f * j, m.y + .42f + .05f * (j % 2), m.z}, .012f, .02f, 4, BRASSY);
    // How tall Pip is, every birthday
    slab(&east, .5f, 0, .05f, .16f, 2.5f, .03f, LINEN);
    for (int i = 0; i < 7; i++)
        facing(&east, .5f, .9f + .15f * i, .09f, .13f - .05f * (i % 2), .02f, i == 6 ? 0xc4574a : INKY);
}
// Tor's room: since the world can't be visited, a small one has been sent for.
static void torMore(void) {
    Face west = inside(WEST_WALL, 6, 5), south = inside(SOUTH_WALL, 6, 5);
    static const Color roofs[] = {0xc4574a, 0x4f7a9a, 0x7fa85a, 0xe8a24a, 0x9f6fb0};
    // Brindlewick, in paper, one hand high
    box3(-4.35f, 0, 1.15f, .95f, .4f, 1.05f, OAK);
    box3(-4.35f, .4f, 1.15f, 1, .05f, 1.1f, 0x8fbf6a);
    quad((V){-5.3f, .456f, 1}, (V){-5.3f, .456f, 1.24f}, (V){-3.4f, .456f, 1.42f}, (V){-3.4f, .456f, 1.12f}, 0xe0c48a);
    quad((V){-4.5f, .458f, .1f}, (V){-4.24f, .458f, .1f}, (V){-4.1f, .458f, 2.2f}, (V){-4.36f, .458f, 2.2f}, 0xe0c48a);
    for (int i = 0; i < 9; i++) {
        float x = (float[]){-5.05f, -4.75f, -3.95f, -3.62f, -5, -4.72f, -3.8f, -3.55f, -4.9f}[i], z = (float[]){.42f, .74f, .5f, .84f, 1.62f, 1.95f, 1.72f, 2.02f, 2.08f}[i];
        float h = .13f + .035f * (i % 3);
        box3(x, .452f, z, .1f, h, .1f, i % 2 ? LINEN : 0xf0d9b0);
        for (int k = -1; k <= 1; k += 2)
            quad((V){x - .13f, .44f + h, z + .14f * k}, (V){x + .13f, .44f + h, z + .14f * k}, (V){x + .13f, .58f + h, z}, (V){x - .13f, .58f + h, z}, roofs[(i + (k > 0)) % 5]);
        facing(&(Face){x + .1f, z, 1, 0}, 0, .46f, .01f, .025f, .08f, OAKDARK);
    }
    for (int k = 0; k < 4; k++) // The bell tower, and a bell made out of a button
        limb((V){-4.36f + .16f * (k & 1), .45f, 1.3f + .16f * (k >> 1)}, (V){-4.36f + .16f * (k & 1), .8f, 1.3f + .16f * (k >> 1)}, .015f, .015f, 4, OAKDARK);
    taper(-4.28f, .8f, 1.38f, .17f, .01f, .16f, 4, 0xc4574a);
    taper(-4.28f, .64f, 1.38f, .06f, .03f, .08f, 7, BRASSY);
    for (int i = 0; i < 9; i++)
        taper(-5.24f + .23f * i, .45f, i % 2 ? .18f : 2.13f, .07f, .005f, .2f, 5, i % 3 ? 0x4f8a5a : 0x6fa85a);
    // Books, a globe, and a goose who isn't allowed on the bed
    box3(-4, 0, -4.62f, 1.3f, 1.9f, .3f, 0x5f93a8);
    for (int s = 0; s < 3; s++) {
        box3(-4, .14f + .58f * s, -4.3f, 1.2f, .48f, .014f, 0x3f6478);
        for (int i = 0; i < 13; i++)
            if ((i * 5 + s) % 9)
                box3(-5.06f + .175f * i, .15f + .58f * s, -4.27f, .07f, .28f + .05f * ((i * 3 + s) % 4), .02f, cloth[(i * 3 + s * 2) % 7]);
    }
    taper(-4.75f, 1.9f, -4.6f, .16f, .05f, .1f, 9, OAK);
    ball((V){-4.75f, 2.24f, -4.6f}, .24f, 0x6fa8d8);
    for (int i = 0; i < 5; i++)
        limb((V){-4.75f + .15f * sinf(i * 1.3f), 2.2f + .06f * (i % 3), -4.6f + .15f * cosf(i * 1.3f)}, (V){-4.75f + .23f * sinf(i * 1.3f), 2.2f + .07f * (i % 3), -4.6f + .23f * cosf(i * 1.3f)}, .08f, .07f, 5, 0x7fa85a);
    Stand goose = {{-3.4f, 1.9f, -4.55f}, 0, 1, .7f, 1};
    part(&goose, (V){0, .16f, -.16f}, (V){0, .2f, .14f}, .19f, .14f, 8, 0xffffff);
    part(&goose, (V){0, .24f, .14f}, (V){0, .56f, .2f}, .07f, .06f, 6, 0xffffff);
    part(&goose, (V){0, .56f, .16f}, (V){0, .58f, .28f}, .09f, .07f, 7, 0xffffff);
    part(&goose, (V){0, .55f, .28f}, (V){0, .54f, .42f}, .045f, .01f, 5, 0xffa03c);
    // A telescope, pointing at the pear tree
    for (int k = 0; k < 3; k++)
        limb((V){-4.75f + .4f * sinf(k * 2.09f), 0, 3.75f + .4f * cosf(k * 2.09f)}, (V){-4.75f, 1.2f, 3.75f}, .035f, .03f, 5, OAKDARK);
    limb((V){-5.05f, 1.1f, 3.35f}, (V){-4.6f, 1.36f, 3.95f}, .07f, .1f, 9, BRASSY);
    limb((V){-4.6f, 1.36f, 3.95f}, (V){-4.36f, 1.5f, 4.27f}, .13f, .14f, 9, 0x5f93a8);
    // The toy box, which has lost an argument
    box3(3.6f, 0, -4.45f, .8f, .46f, .42f, 0xe8a24a);
    box3(3.6f, .46f, -4.8f, .84f, .5f, .05f, 0xc4574a);
    for (int i = 0; i < 6; i++)
        ball((V){3.05f + .22f * i, .55f + .05f * (i % 2), -4.45f + .12f * (i % 3 - 1)}, .13f + .02f * (i % 2), cloth[i]);
    ball((V){2.45f, .2f, -4.1f}, .2f, 0xc4574a);
    for (int i = 0; i < 4; i++) // Blocks
        box3(4.75f + .26f * (i % 3) - (i == 3 ? .39f : 0), i == 3 ? .245f : .005f, -4.15f + .04f * i, .115f, .23f, .115f, cloth[(i + 1) % 6]);
    // A kite, waiting on the ceiling for a windy day
    V k0 = {-2.9f, 3.95f, -1.9f};
    quad((V){k0.x - .55f, k0.y, k0.z}, (V){k0.x, k0.y - .25f, k0.z - .85f}, (V){k0.x + .55f, k0.y, k0.z}, (V){k0.x, k0.y + .3f, k0.z + .55f}, 0xc4574a);
    quad((V){k0.x - .28f, k0.y - .015f, k0.z}, (V){k0.x, k0.y - .14f, k0.z - .42f}, (V){k0.x + .28f, k0.y - .015f, k0.z}, (V){k0.x, k0.y + .13f, k0.z + .27f}, 0xffd25a);
    V was = {k0.x, k0.y - .25f, k0.z - .85f};
    for (int i = 1; i < 7; i++) {
        V to = {k0.x + .14f * (i % 2 ? 1 : -1), k0.y - .25f - .12f * i, k0.z - .85f - .16f * i};
        limb(was, to, .012f, .012f, 3, LINEN);
        tri((V){to.x - .12f, to.y - .05f, to.z}, (V){to.x + .12f, to.y + .05f, to.z}, (V){to.x, to.y + .1f, to.z + .06f}, cloth[i % 6]);
        was = to;
    }
    // The night sky, from inside. It's in the right order. He checked.
    static const float bear[7][2] = {{.6f, 1.2f}, {1.1f, 1.5f}, {1.7f, 1.45f}, {2.3f, 1.2f}, {2.35f, .7f}, {3.1f, .7f}, {3.1f, 1.25f}};
    for (int i = 0; i < 22; i++) {
        float x = i < 7 ? bear[i][0] : -5.2f + 1.13f * (i * 5 % 10), z = i < 7 ? bear[i][1] : -4 + .57f * (i * 7 % 15), r = i < 7 ? .13f : .07f;
        for (int k = 0; k < 2; k++)
            tri((V){x + r * sinf(k * PI), 4.96f, z + r * cosf(k * PI)}, (V){x + r * sinf(k * PI + 2.09f), 4.96f, z + r * cosf(k * PI + 2.09f)},
                (V){x + r * sinf(k * PI + 4.19f), 4.955f - .003f * k, z + r * cosf(k * PI + 4.19f)}, 0xffe9a8);
    }
    box3(1.75f, 0, 4.55f, .3f, .55f, .3f, HONEYPINE); // The other side of the bed: soup
    taper(1.75f, .55f, 4.5f, .12f, .19f, .12f, 9, LINEN);
    taper(1.75f, .64f, 4.5f, .16f, .16f, .035f, 9, 0xe8843a);
    for (int k = -1; k <= 1; k += 2) // Slippers, brand new
        limb((V){-.9f + .14f * k, .06f, 2.7f}, (V){-.9f + .14f * k, .07f, 2.42f}, .08f, .09f, 7, 0xc4574a);
    painting(&south, 4.2f, 2.1f, .62f, .46f, 2, 0xffd25a);
    banner(&west, 4.35f, 3.7f, .36f, 1.4f, 0xffd25a, 0xc4574a);
}
// The Sleepy Paw: five stars, all of them for cushions.
static const Point armchairs[] = {{-5.1f, -2.6f}, {-3.3f, -2.6f}};
static void catMore(void) {
    Face north = inside(NORTH_WALL, 7, 5), south = inside(SOUTH_WALL, 7, 5), east = inside(EAST_WALL, 7, 5);
    // Reception
    box3(0, 0, 3, 1.35f, .92f, .34f, 0xa8553c);
    box3(0, .92f, 3, 1.45f, .08f, .42f, HONEYPINE);
    for (int i = -1; i <= 1; i++) { // A paw on every panel
        ball((V){.9f * i, .42f, 2.65f}, .11f, 0xffd98a);
        for (int k = -1; k <= 1; k++)
            ball((V){.9f * i + .11f * k, .6f - .03f * abs(k), 2.65f}, .045f, 0xffd98a);
    }
    taper(1.05f, 1, 2.85f, .12f, .1f, .03f, 9, OAKDARK); // Ring for service
    taper(1.05f, 1.03f, 2.85f, .1f, .03f, .08f, 9, BRASSY);
    box3(-1.05f, 1, 2.95f, .2f, .06f, .15f, 0x5f93a8);
    box3(-1.03f, 1.06f, 2.93f, .18f, .05f, .14f, 0xc4574a);
    // Keys. Nobody has thumbs, but it isn't a hotel without them.
    slab(&north, 0, 1.45f, .04f, 1.25f, 1.24f, .08f, OAK);
    for (int j = 0; j < 2; j++)
        for (int i = 0; i < 5; i++) {
            float u = -.96f + .48f * i, y = 2.4f - .56f * j;
            facing(&north, u, y - .38f, .125f, .19f, .46f, 0x7a4a3a);
            limb(upon(&north, u, y, .12f), upon(&north, u, y, .2f), .02f, .025f, 4, BRASSY);
            Color c = cloth[(i + 2 * j) % 7];
            V a = upon(&north, u, y - .06f, .18f);
            limb((V){a.x, a.y, a.z}, (V){a.x, a.y - .15f, a.z}, .03f, .055f, 5, c); // The tags are fish
            tri((V){a.x - .06f, a.y - .25f, a.z}, (V){a.x + .06f, a.y - .25f, a.z}, (V){a.x, a.y - .13f, a.z}, c);
        }
    for (int i = 0; i < 3; i++) { // Rooms one to three, all with a view of the skirting board
        float u = -2.6f + .7f * i;
        Color c = cloth[i + 1];
        lancet(&north, u, 0, .105f, .26f, .52f, false, OAKDARK);
        lancet(&north, u, .01f, .12f, .2f, .46f, false, c);
        ball(upon(&north, u + .1f, .27f, .13f), .03f, BRASSY);
        for (int k = 0; k <= i; k++) // Cats count in dots
            facing(&north, u - .05f * i + .1f * k, .86f, .1f, .03f, .06f, BRASSY);
    }
    for (int i = 0; i < 4; i++) { // Luggage
        float w = .34f - .05f * i, y = i ? .3f + .21f * (i - 1) : 0;
        box3(2.15f + .04f * (i % 2), y + .003f * i, 3.1f, w, i ? .2f : .29f, w * .6f, cloth[(i * 2 + 1) % 7]);
        box3(2.15f + .04f * (i % 2), y + .08f, 3.1f - w * .6f, .05f, .07f, .014f, BRASSY);
    }
    // The climbing tree. It took Tor's father a week, and them eleven minutes.
    static const struct {
        float x, z, y, r;
    } deck[] = {{3.6f, 3.4f, .95f, .62f}, {4.5f, 4.1f, 1.7f, .55f}, {3.3f, 4.2f, 2.45f, .58f}, {4.3f, 3.6f, 3.2f, .6f}};
    taper(4.5f, 0, 4.1f, .5f, .5f, .05f, 11, OAK);
    for (int p = 0; p < 2; p++) {
        float x = p ? 4.5f : 3.6f, z = p ? 4.1f : 3.4f;
        int n = p ? 12 : 9;
        for (int i = 0; i < n; i++)
            taper(x, (p ? 0 : 1.55f) + .14f + .26f * i * (p ? .97f : .22f), z, .11f, .11f, p ? .24f : .055f, 8, i % 2 ? 0xd9c08a : 0xb99a64);
    }
    limb((V){3.3f, 0, 4.45f}, (V){3.3f, 2.45f, 4.2f}, .1f, .09f, 7, 0x8a6142);
    for (int i = 0; i < 4; i++) {
        taper(deck[i].x, deck[i].y, deck[i].z, deck[i].r, deck[i].r, .07f, 13, HONEYPINE);
        taper(deck[i].x, deck[i].y + .07f, deck[i].z, deck[i].r * .86f, deck[i].r * .8f, .05f, 13, cloth[(i * 2) % 7]);
        if (i < 3) { // A mouse on a string, under each
            V m = {deck[i].x - deck[i].r * .7f, deck[i].y - .42f, deck[i].z - deck[i].r * .5f};
            limb((V){m.x, deck[i].y, m.z}, m, .008f, .008f, 3, LINEN);
            ball(m, .08f, 0xb0a8b8);
            limb((V){m.x, m.y - .06f, m.z}, (V){m.x + .05f, m.y - .26f, m.z}, .012f, .006f, 3, 0xf7a0b0);
        }
    }
    box3(4.5f, 1.82f, 4.2f, .38f, .62f, .32f, 0xc98a4a); // A small flat, with a front door
    for (int k = -1; k <= 1; k += 2)
        quad((V){4.5f + .5f * k, 2.36f, 3.8f}, (V){4.5f + .5f * k, 2.36f, 4.6f}, (V){4.5f, 2.74f, 4.6f}, (V){4.5f, 2.74f, 3.8f}, k > 0 ? 0xa8553c : 0xc4674a);
    limb((V){4.5f, 2.08f, 3.88f}, (V){4.5f, 2.08f, 3.865f}, .2f, .2f, 12, INKY);
    // The fire, and two very good chairs
    box3(-4.2f, 0, -4.66f, 1.15f, 1.5f, .3f, 0xb9a08c);
    box3(-4.2f, 0, -4.37f, .72f, 1, .02f, INKY);
    box3(-4.2f, 1.5f, -4.6f, 1.3f, .11f, .4f, OAK);
    box3(-4.2f, 1.61f, -4.7f, .8f, CEILING_AT - 1.94f, .24f, 0xa8907c);
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 4; i++)
            box3(-4.2f + .94f * k, .06f + .36f * i, -4.352f, .17f, .32f, .012f, shade(0xcbb29c, .92f + .06f * ((i + k + 4) % 3)));
    box3(-4.2f, 0, -4.1f, 1.2f, .05f, .3f, 0x8a8294);
    for (int k = -1; k <= 1; k++) // Two trophies, for sleeping. And a fish.
        if (k)
            taper(-4.2f + .8f * k, 1.61f, -4.4f, .06f, .14f, .28f, 9, BRASSY);
        else {
            limb((V){-4.45f, 1.84f, -4.4f}, (V){-3.98f, 1.84f, -4.4f}, .05f, .13f, 7, 0x6fa8d8);
            tri((V){-4.42f, 1.84f, -4.4f}, (V){-4.66f, 2, -4.4f}, (V){-4.66f, 1.68f, -4.4f}, 0x5f93c0);
            limb((V){-3.98f, 1.84f, -4.4f}, (V){-3.84f, 1.84f, -4.4f}, .13f, .03f, 7, 0x7fb8e0);
        }
    for (int i = 0; i < 2; i++) {
        float x = armchairs[i].x, z = armchairs[i].z;
        Color c = i ? 0x5fa8b8 : 0xc4574a;
        box3(x, .06f, z, .4f, .24f, .36f, c);
        box3(x, .3f, z + .28f, .38f, .52f, .1f, shade(c, .9f));
        for (int k = -1; k <= 1; k += 2)
            limb((V){x + .4f * k, .38f, z - .34f}, (V){x + .4f * k, .38f, z + .34f}, .1f, .1f, 8, shade(c, 1.1f));
        taper(x, .3f, z - .06f, .3f, .26f, .08f, 10, LINEN);
    }
    taper(-4.2f, .005f, -3.1f, .95f, .95f, .012f, 16, 0xe8d9b4);
    // A rope bridge, between the last step and the next
    for (int i = 0; i < 9; i++) {
        float s = i / 8.f, x = .95f + .8f * s, y = 2.98f + .22f * s - .2f * sinf(PI * s);
        box3(x, y, 4.8f, .04f, .03f, .16f, i % 2 ? OAK : HONEYPINE);
    }
    for (int s = 0; s < 3; s++) { // Carpet on the stairs
        V a = upon(&north, -3 + 1.7f * s, 1.55f + .7f * s, .16f), b = upon(&north, 2.2f + 1.5f * s, 3.25f - .6f * s, .16f);
        box3(a.x, a.y, a.z, .5f, .035f, .13f, cloth[s]);
        box3(b.x, b.y, b.z, .4f, .035f, .13f, cloth[s + 3]);
    }
    // Fish, going round and round over the rug
    for (int i = 0; i < 7; i++) {
        float a = i * .9f, x = .4f + 1.1f * sinf(a), z = -.9f + 1.1f * cosf(a), y = 3.3f + .16f * (i % 3);
        limb((V){x * .7f + .12f, 4.7f, z * .7f - .27f}, (V){x, y + .1f, z}, .008f, .008f, 3, LINEN);
        limb((V){x - .2f * cosf(a), y, z + .2f * sinf(a)}, (V){x + .12f * cosf(a), y, z - .12f * sinf(a)}, .03f, .1f, 6, cloth[i]);
        tri((V){x - .16f * cosf(a), y, z + .16f * sinf(a)}, (V){x - .34f * cosf(a), y + .11f, z + .34f * sinf(a)}, (V){x - .34f * cosf(a), y - .11f, z + .34f * sinf(a)}, cloth[i]);
    }
    // The pantry. All fish, except one jar, which is a mistake.
    for (int s = 0; s < 3; s++) {
        ledge(&east, .85f, 1.3f + .62f * s, .85f, OAK);
        for (int i = 0; i < 5; i++) {
            V m = upon(&east, .21f + .32f * i, 1.35f + .62f * s, .16f);
            taper(m.x, m.y, m.z, .12f, .12f, .19f + .06f * ((i + s) % 2), 9, (i + s * 2) % 4 ? 0x8fa8bc : 0xc4574a);
            box3(m.x - .115f, m.y + .05f, m.z, .014f, .09f, .06f, LINEN);
        }
    }
    taper(6.35f, 0, .5f, .34f, .42f, .4f, 11, OAK); // Milk, on tap
    taper(6.35f, .4f, .5f, .42f, .34f, .4f, 11, OAK);
    taper(6.35f, .8f, .5f, .3f, .3f, .03f, 11, LINEN);
    limb((V){5.98f, .4f, .5f}, (V){5.8f, .4f, .5f}, .035f, .04f, 5, BRASSY);
    taper(5.75f, 0, .5f, .2f, .27f, .1f, 10, 0x5fa8b8);
    taper(5.75f, .07f, .5f, .22f, .22f, .04f, 10, 0xffffff);
    // The feather, in the pot it lives in
    taper(-2.2f, 0, -3.9f, .17f, .22f, .42f, 9, 0x5f93a8);
    // Do not disturb
    slab(&south, 4.6f, 1.7f, .04f, 1.1f, 1.1f, .06f, OAK);
    facing(&south, 4.6f, 1.78f, .11f, 1, .94f, 0x3f4a44);
    for (int i = 0; i < 4; i++) {
        facing(&south, 4.2f, 2.52f - .2f * i, .12f, .34f - .05f * (i % 2), .04f, LINEN);
        facing(&south, 5.1f, 2.52f - .2f * i, .12f, .2f, .04f, bright[i]);
    }
}
// Lost Property: somebody has just left an entire boat.
static void lostMore(void) {
    Face south = inside(SOUTH_WALL, 7, 5);
#define TAG(px, py, pz)                                                                                                                             \
    do {                                                                                                                                         \
        limb((V){px, py, pz}, (V){(px) + .03f, (py) - .13f, pz}, .008f, .008f, 3, INKY);                                                         \
        quad((V){(px) - .06f, (py) - .13f, pz}, (V){(px) + .12f, (py) - .13f, pz}, (V){(px) + .12f, (py) - .36f, pz}, (V){(px) - .06f, (py) - .36f, pz}, LINEN); \
    } while (0)
    // The boat, on ropes, with the oars still in it
    V keel[7], side[2][7];
    for (int i = 0; i < 7; i++) {
        float s = i / 3.f - 1, w = .72f * (1 - .92f * s * s), lift = .34f * s * s;
        keel[i] = (V){.3f + 2.3f * s, 3.45f + lift, -1.5f};
        for (int k = 0; k < 2; k++)
            side[k][i] = (V){.3f + 2.5f * s, 4.02f + lift * .7f, -1.5f + (k ? w : -w)};
    }
    for (int i = 0; i < 6; i++)
        for (int k = 0; k < 2; k++) {
            V a = keel[i], b = keel[i + 1], c = side[k][i + 1], d = side[k][i];
            V m = {(a.x + d.x) / 2, (a.y + d.y) / 2 - .06f, a.z + (d.z - a.z) * .68f}, n = {(b.x + c.x) / 2, (b.y + c.y) / 2 - .06f, b.z + (c.z - b.z) * .68f};
            quad(a, b, n, m, i % 2 ? 0x4f8a9a : 0x5796a6);
            quad(m, n, c, d, i % 2 ? 0xe8dcc0 : 0xf2e8d0);
            limb(d, c, .045f, .045f, 5, 0xc4574a);
        }
    for (int k = -1; k <= 1; k += 2) {
        limb((V){.3f + 1.4f * k, 4.05f, -1.5f}, (V){.3f + 1.4f * k, 4.75f, -1.5f}, .025f, .025f, 4, 0xd9c08a);
        limb((V){-1.6f, 4.12f, -1.5f + .3f * k}, (V){2.6f, 4.3f, -1.5f + .22f * k}, .035f, .035f, 5, HONEYPINE);
    }
    TAG(-1.2f, 3.8f, -2.1f);
    // The heap. It was a chair to begin with.
    box3(-5.5f, 0, -3.9f, .62f, .42f, .56f, 0x7fa85a);
    box3(-5.5f, .42f, -4.44f, .6f, .75f, .16f, 0x6f9650);
    for (int k = -1; k <= 1; k += 2)
        limb((V){-5.5f + .62f * k, .56f, -4.42f}, (V){-5.5f + .62f * k, .56f, -3.36f}, .13f, .13f, 8, 0x8fb868);
    box3(-5.45f, .43f, -3.85f, .4f, .26f, .32f, 0xb87a4e); // A trunk, on the chair
    box3(-5.45f, .69f, -3.85f, .42f, .08f, .34f, 0x8d5a3c);
    limb((V){-5.75f, .77f, -3.75f}, (V){-5.1f, .95f, -4}, .05f, .2f, 9, BRASSY); // A horn, on the trunk
    limb((V){-5.1f, .95f, -4}, (V){-5, .98f, -4.04f}, .22f, .3f, 11, 0xf0c468);
    TAG(-5.02f, .74f, -3.49f);
    for (int i = 0; i < 3; i++) // Carpets, rolled up. One is asleep, or possibly not a carpet.
        limb((V){-6.5f + .2f * i, .02f, -2.7f + .28f * i}, (V){-6.72f + .06f * i, 1.7f - .2f * i, -2.75f + .28f * i}, .14f, .13f, 9, cloth[(i * 2) % 7]);
    // Armor, standing very straight in case somebody comes back for it
    float ax = 3.4f, az = -4.4f;
    taper(ax, 0, az, .34f, .34f, .1f, 9, OAKDARK);
    for (int k = -1; k <= 1; k += 2) {
        limb((V){ax + .12f * k, .1f, az + .04f}, (V){ax + .11f * k, .82f, az}, .08f, .11f, 7, 0x9fb0c0);
        box3(ax + .12f * k, .1f, az + .1f, .07f, .08f, .13f, 0x7f90a4);
        ball((V){ax + .32f * k, 1.4f, az}, .14f, 0xb9c7d6);
        limb((V){ax + .34f * k, 1.36f, az}, (V){ax + .38f * k, .94f, az + .08f}, .08f, .07f, 7, 0x9fb0c0);
    }
    taper(ax, .8f, az, .2f, .27f, .6f, 9, 0xaebccb);
    taper(ax, .84f, az, .23f, .21f, .07f, 9, BRASSY);
    taper(ax, 1.46f, az, .15f, .17f, .2f, 9, 0xb9c7d6);
    taper(ax, 1.66f, az, .17f, .05f, .15f, 9, 0xb9c7d6);
    box3(ax, 1.54f, az + .155f, .12f, .05f, .018f, INKY);
    for (int i = 0; i < 4; i++)
        limb((V){ax, 1.8f, az}, (V){ax - .05f * i, 2.16f - .07f * i, az - .1f - .09f * i}, .03f, .06f, 5, 0xc4574a);
    TAG(ax + .1f, 1.24f, az + .29f);
    // A mirror that belongs to somebody tall. For trying on hats.
    for (int k = -1; k <= 1; k += 2)
        limb((V){-3.2f + .48f * k, 0, -4.3f}, (V){-3.2f + .44f * k, 1.9f, -4.6f}, .05f, .045f, 6, BRASSY);
    quad((V){-3.62f, .24f, -4.35f}, (V){-2.78f, .24f, -4.35f}, (V){-2.8f, 1.86f, -4.58f}, (V){-3.6f, 1.86f, -4.58f}, 0xbfe0ea);
    tri((V){-3.55f, .7f, -4.405f}, (V){-3.1f, 1.8f, -4.56f}, (V){-3.4f, 1.8f, -4.56f}, 0xe8f6fa);
    tri((V){-3.62f, 1.86f, -4.58f}, (V){-2.78f, 1.86f, -4.58f}, (V){-3.2f, 2.12f, -4.62f}, BRASSY);
    // The hat stand next to it
    taper(-2.15f, 0, -4.5f, .3f, .08f, .07f, 8, OAKDARK);
    limb((V){-2.15f, .06f, -4.5f}, (V){-2.15f, 1.9f, -4.5f}, .04f, .035f, 6, OAKDARK);
    for (int i = 0; i < 5; i++) {
        float a = i * 1.26f, y = 1.76f - .3f * (i % 3);
        V m = {-2.15f + .27f * sinf(a), y, -4.5f + .22f * cosf(a)};
        limb((V){-2.15f, y - .12f, -4.5f}, m, .02f, .02f, 4, OAKDARK);
        taper(m.x, m.y, m.z, .19f, .19f, .025f, 9, cloth[(i * 2 + 1) % 7]);
        taper(m.x, m.y + .025f, m.z, .12f, i % 2 ? .1f : .02f, i % 2 ? .16f : .3f, 8, cloth[(i * 2 + 1) % 7]);
    }
    // One of every sock
    limb((V){-6.9f, 3.65f, 2.9f}, (V){6.9f, 3.65f, 2.9f}, .015f, .015f, 3, LINEN);
    for (int i = 0; i < 15; i++) {
        float x = -6.2f + .88f * i, l = .34f + .08f * (i % 3);
        Color c = cloth[(i * 3) % 7];
        box3(x, 3.62f - l, 2.9f, .08f, l, .025f, c);
        box3(x + .09f, 3.62f - l, 2.9f, .15f, .13f, .028f, shade(c, .9f));
        box3(x, 3.52f, 2.9f, .084f, .06f, .03f, LINEN);
    }
    for (int i = 0; i < 4; i++) // Pictures nobody has come back for. You can see why.
        painting(&south, -5.6f + .9f * i, 2.45f + .4f * (i % 2), .34f, .3f, i, i % 2 ? BRASSY : OAK);
    for (int k = 0; k < 2; k++) // A ladder, for the top shelf
        limb((V){4.75f + .5f * k, 0, 3.6f}, (V){4.75f + .5f * k, 3.5f, 4.62f}, .04f, .04f, 5, HONEYPINE);
    for (int i = 0; i < 8; i++)
        limb((V){4.75f, .4f + .4f * i, 3.72f + .117f * i}, (V){5.25f, .4f + .4f * i, 3.72f + .117f * i}, .03f, .03f, 5, OAK);
    box3(-1.2f, .87f, .2f, .28f, .05f, .2f, LINEN); // The system. This is all of it.
    box3(-1.2f, .92f, .2f, .26f, .05f, .18f, 0xe9d9b4);
    taper(1.2f, .87f, .3f, .07f, .09f, .13f, 7, INKY);
    limb((V){1.2f, .95f, .3f}, (V){1.36f, 1.36f, .3f}, .012f, .05f, 4, LINEN);
#undef TAG
}
// The clock house: where a second goes when it has been used.
static void clockMore(void) {
    Face south = inside(SOUTH_WALL, 6, 5), west = inside(WEST_WALL, 6, 5);
    // Tea things. Somebody in here is always very nearly ready for tea.
    taper(3.5f, 0, -3, .36f, .1f, .1f, 9, OAKDARK);
    taper(3.5f, .1f, -3, .07f, .07f, .56f, 7, OAKDARK);
    taper(3.5f, .66f, -3, .62f, .62f, .06f, 15, HONEYPINE);
    taper(3.5f, .722f, -3, .5f, .5f, .008f, 15, LINEN);
    taper(3.45f, .73f, -2.95f, .15f, .19f, .13f, 10, 0x5f7f98); // The pot
    taper(3.45f, .86f, -2.95f, .19f, .08f, .11f, 10, 0x6f90aa);
    ball((V){3.45f, 1, -2.95f}, .035f, BRASSY);
    limb((V){3.28f, .84f, -2.95f}, (V){3.1f, .98f, -2.95f}, .04f, .025f, 5, 0x5f7f98);
    for (int i = 0; i < 3; i++) {
        float a = 2.1f * i + .5f;
        taper(3.5f + .4f * sinf(a), .73f, -3 + .4f * cosf(a), .1f, .11f, .02f, 9, LINEN);
        taper(3.5f + .4f * sinf(a), .75f, -3 + .4f * cosf(a), .05f, .075f, .09f, 8, cloth[i]);
    }
    taper(3.72f, .73f, -3.22f, .17f, .17f, .13f, 11, 0xf0d9b0); // Cake, with twelve numbers on
    taper(3.72f, .86f, -3.22f, .175f, .16f, .03f, 11, 0xffa0b0);
    for (int k = 0; k < 2; k++) { // Chairs that don't match, on purpose
        float x = 4.75f - .1f * k, z = k ? -3.95f : -2.45f;
        Color c = k ? 0x5f7f98 : 0xb76a3d;
        box3(x, .1f, z, .42f, .34f, .4f, c);
        box3(x + .36f, .44f, z, .1f, .62f, .4f, shade(c, .88f));
        for (int s = -1; s <= 1; s += 2)
            limb((V){x - .38f, .56f, z + .4f * s}, (V){x + .4f, .56f, z + .4f * s}, .09f, .09f, 7, shade(c, 1.12f));
    }
    // A bench that has been thought about: vise, lamp, lens and a clock with its middle out
    box3(-2.55f, .87f, -.3f, .13f, .17f, .12f, 0x5a5670);
    limb((V){-2.72f, .97f, -.3f}, (V){-2.38f, .97f, -.3f}, .03f, .03f, 5, 0xb9c7d6);
    taper(-1.25f, .87f, -.32f, .12f, .1f, .04f, 8, BRASSY);
    limb((V){-1.25f, .9f, -.32f}, (V){-1.15f, 1.34f, -.38f}, .02f, .02f, 4, BRASSY);
    limb((V){-1.15f, 1.34f, -.38f}, (V){-1.42f, 1.5f, -.52f}, .02f, .02f, 4, BRASSY);
    taper(-1.45f, 1.36f, -.54f, .17f, .05f, .16f, 8, 0x5f8a6a);
    box3(-1.9f, .872f, -.36f, .2f, .34f, .1f, OAK);
    limb((V){-1.9f, 1.06f, -.465f}, (V){-1.9f, 1.06f, -.475f}, .15f, .15f, 11, INKY);
    for (int i = 0; i < 4; i++)
        limb((V){-1.98f + .06f * i, 1.02f + .05f * (i % 2), -.48f}, (V){-1.96f + .07f * i, 1.02f + .05f * (i % 2), -.52f}, .045f, .045f, 7, i % 2 ? BRASSY : 0xb76a3d);
    stool(-1.9f, .35f, .5f, 0xb76a3d);
    // Tools, in the order of how small the thing they're for is
    slab(&west, .2f, 1.3f, .03f, 1, .06f, .06f, OAKDARK);
    for (int i = 0; i < 8; i++) {
        V m = upon(&west, -.64f + .24f * i, 1.33f, .12f);
        float l = .5f - .045f * i;
        limb(m, (V){m.x, m.y - l * .55f, m.z}, .016f, .016f, 4, 0xb9c7d6);
        limb((V){m.x, m.y - l * .5f, m.z}, (V){m.x, m.y - l, m.z}, .035f, .03f, 5, cloth[i % 7]);
    }
    // Hourglasses and small clocks, south wall
    for (int s = 0; s < 2; s++) {
        ledge(&south, -3.9f, 1.4f + .85f * s, 1.5f, OAK);
        for (int i = 0; i < 5; i++) {
            V m = upon(&south, -5.1f + .6f * i, 1.45f + .85f * s, .17f);
            if ((i + s) % 2) {
                taper(m.x, m.y, m.z, .13f, .13f, .03f, 8, OAKDARK);
                taper(m.x, m.y + .03f, m.z, .11f, .02f, .19f, 8, 0xd8ecf2);
                taper(m.x, m.y + .04f, m.z, .09f, .03f, .08f, 7, 0xe8c078);
                taper(m.x, m.y + .22f, m.z, .02f, .11f, .19f, 8, 0xd8ecf2);
                taper(m.x, m.y + .41f, m.z, .13f, .13f, .03f, 8, OAKDARK);
            } else {
                box3(m.x, m.y, m.z, .19f, .3f, .1f, cloth[(i + s * 3) % 7]);
                taper(m.x, m.y + .3f, m.z, .19f, .03f, .12f, 4, OAKDARK);
                limb((V){m.x, m.y + .17f, m.z + .1f}, (V){m.x, m.y + .17f, m.z + .115f}, .11f, .11f, 10, LINEN);
                limb((V){m.x, m.y + .17f, m.z + .12f}, (V){m.x + .06f, m.y + .21f, m.z + .12f}, .012f, .01f, 3, INKY);
            }
        }
    }
    // Weights on chains, going up as slowly as they came down
    for (int i = 0; i < 5; i++) {
        float x = 4.35f + .3f * i, y = 2.5f + .3f * (i * 2 % 5);
        limb((V){x, 4.8f, 4.5f}, (V){x, y + .3f, 4.5f}, .015f, .015f, 3, BRASSY);
        taper(x, y, 4.5f, .08f, .08f, .3f, 8, i % 2 ? BRASSY : 0xb76a3d);
    }
    taper(4.95f, 0, 4.2f, .34f, .36f, .8f, 9, OAK); // Pendulums. Take one.
    for (int i = 0; i < 4; i++) {
        V m = {4.8f + .11f * i, 1.35f + .13f * (i % 3), 4.15f + .06f * (i % 2)};
        limb((V){4.9f + .04f * i, .5f, 4.2f}, m, .015f, .015f, 4, BRASSY);
        limb((V){m.x, m.y, m.z - .02f}, (V){m.x, m.y, m.z + .02f}, .12f, .12f, 10, i % 2 ? 0xb76a3d : BRASSY);
    }
}

void furnishRoom(int house) {
    static void (*const more[HOUSEHOLDS])(void) = {sweetMore, kitchenMore, torMore, catMore, lostMore, clockMore};
    static const Color wall[HOUSEHOLDS] = {0xf9c9cf, 0xe9b27a, 0xa9d0dc, 0xf0d59a, 0xc9b8dc, 0x8fa6b4};
    static const Color sprig[HOUSEHOLDS] = {0xfff0f0, 0xf6cf9c, 0xd8eef4, 0xfdeec4, 0xe6dcf2, 0xb4c8d2};
    float w = places[SWEET_SHOP + house].width, d = places[SWEET_SHOP + house].depth;
    papered(w, d, wall[house], sprig[house]);
    doorway2(w, d, house);
    more[house]();
}
static void cogwheel(V c, float r, int teeth, float turn, Color col) {
    limb((V){c.x, c.y, c.z + .05f}, (V){c.x, c.y, c.z - .05f}, r * .86f, r * .86f, 14, col);
    limb((V){c.x, c.y, c.z - .05f}, (V){c.x, c.y, c.z - .06f}, r * .62f, r * .62f, 14, shade(col, .72f));
    for (int i = 0; i < teeth; i++) {
        float a = turn + i * 2 * PI / teeth, s = sinf(a), k = cosf(a);
        limb((V){c.x + r * .8f * s, c.y + r * .8f * k, c.z}, (V){c.x + r * s, c.y + r * k, c.z}, .055f, .04f, 4, col);
        if (i % 3 == 0)
            limb((V){c.x, c.y, c.z - .07f}, (V){c.x + r * .7f * s, c.y + r * .7f * k, c.z - .07f}, .04f, .035f, 4, col);
    }
    limb((V){c.x, c.y, c.z - .05f}, (V){c.x, c.y, c.z - .12f}, r * .16f, r * .12f, 8, 0x5a5670);
}
void furnishScene(const Game *g, int house, float t) {
    const Save *p = &g->p;
    int area = SWEET_SHOP + house;
    if (house == TALLA_HOUSE) {
        steam(3.7f, 1.12f, -3.4f, t, .22f);
        float fall = fmodf(t * .7f, 1); // The tap. It's on Talla's list.
        taper(5.5f, 1.3f - .36f * fall * fall, 2.2f, .02f, .008f, .05f, 5, 0xbfe8f4);
    } else if (house == TOR_HOUSE) { // Smoke, from one paper chimney. Cotton wool, on a wire.
        for (int i = 0; i < 3; i++)
            taper(-4.75f + .02f * sinf(t + i), .72f + .07f * i, .74f, .02f + .012f * i, .03f + .012f * i, .05f, 6, 0xffffff);
    } else if (house == CAT_HOUSE) {
        int first = nv;
        for (int i = 0; i < 5; i++) {
            float h = .3f + .16f * (i % 3) + .07f * sinf(t * (5 + i) + i);
            taper(-4.56f + .18f * i, .1f, -4.26f, .1f, .01f, h, 5, i % 2 ? 0xffc04a : 0xff8a3a);
        }
        aglow(first);
        for (int k = -1; k <= 1; k += 2)
            limb((V){-4.2f - .4f * k, .08f, -4.3f}, (V){-4.2f + .4f * k, .16f, -4.18f}, .07f, .06f, 6, 0x5f3a34);
        glowPool(area, -4.2f, -3.2f, 2.3f + .06f * sinf(t * 7), 130, 0xffa04a);
        // Everyone is asleep until there's a feather in it.
        bool play = g->household.feather > 0;
        float s = play ? t * 5 : 0;
        V tip = play ? (V){-1.5f + .5f * sinf(s), .55f + .25f * sinf(s * 2), -2.7f + .35f * cosf(s * 1.3f)} : (V){-1.95f, 1.35f, -3.75f};
        V hand = play ? (V){-2, 1.1f, -3.4f} : (V){-2.2f, .4f, -3.9f};
        limb(hand, tip, .022f, .012f, 4, OAK);
        for (int i = 0; i < 3; i++)
            tri(tip, (V){tip.x + .1f * (i - 1), tip.y - .3f, tip.z + .04f}, (V){tip.x + .1f * (i - 1) + .07f, tip.y - .22f, tip.z}, bright[i * 2]);
        if (play && (p->homes & CATS_HOME))
            for (int i = 0; i < 4; i++) {
                float a = s * .3f + i * 1.57f, hop = fmaxf(0, sinf(s * .8f + i * 1.9f));
                int who = (i + 1) % KITTENS;
                if (who == houseCat(p))
                    who = 0;
                kitten((V){-1.5f + 1.05f * sinf(a), .5f * hop, -2.6f + .75f * cosf(a)}, atan2f(tip.x + 1.5f - 1.05f * sinf(a) - 1.5f, -.75f * cosf(a)), who, t * 3, false);
            }
        else if ((p->homes & CATS_HOME) && houseCat(p) != 5)
            kitten((V){armchairs[0].x, .37f, armchairs[0].z - .04f}, PI + .3f, 5, t, true); // The best chair
    } else if (house == CLOCK_HOUSE) {
        // They turn whether or not anybody agrees about the time.
        float a = t * .5f;
        cogwheel((V){-1.5f, 3.75f, 4.86f}, .62f, 14, a, 0xb76a3d);
        cogwheel((V){-1.5f + .95f, 4.2f, 4.86f}, .36f, 8, -a * 14 / 8 + .2f, BRASSY);
        cogwheel((V){1.55f, 3.72f, 4.86f}, .5f, 12, -a, BRASSY);
        cogwheel((V){1.55f + .72f, 4.2f, 4.86f}, .32f, 8, a * 12 / 8 + .2f, 0x8fa0ac);
        steam(3.1f, .98f, -2.95f, t, .1f);
    } else if (house == SWEET_HOUSE) {
        for (int i = 0; i < 3; i++) { // A mobile of wrapped ones, over the small table
            float a = t * .5f + i * 2.09f;
            V m = {3.2f + .4f * sinf(a), 2.35f + .06f * sinf(t + i), -2.2f + .4f * cosf(a)};
            limb((V){3.2f, 4.7f, -2.2f}, m, .008f, .008f, 3, LINEN);
            ball(m, .12f, bright[i * 2]);
            for (int k = -1; k <= 1; k += 2)
                tri((V){m.x + .1f * k, m.y, m.z}, (V){m.x + .27f * k, m.y + .1f, m.z}, (V){m.x + .27f * k, m.y - .1f, m.z}, bright[i * 2 + 1]);
        }
    }
}
