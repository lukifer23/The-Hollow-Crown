#include "city.h"
#include "dungeon.h"
#include "masonry.h"
#include "thicket.h"

// King's Rest, out of doors. It's always nearly night here. Everything that's
// lit is lit by somebody, and somebody still waters the window boxes.
enum {
    STONEPALE = 0x9d97b8,
    TIMBER = 0x46344a,
    SETT = 0x7c7492,
    LEADING = 0x2a2844
};
static const Glazing shuttered = {STONEPALE, STONEPALE, CRACKLIGHT, LEADING, true};
static const Glazing warm = {STONEPALE, STONEPALE, 0xffdf98, LEADING, true};
static const Glazing palaceDark = {PALACE, 0xaba8cc, 0x272546, 0x4a4774, false};

// Tall, narrow and leaning out over the street to see who's coming.
static void townHouse(const CryptWall *w, int seed, bool open) {
    static const Color paint[] = {0x7d6a9c, 0x5f769f, 0xa07086, 0x86789e, 0x5d8290, 0x9a7a70};
    static const Color doors[] = {0x3c7a80, 0x2472b3, 0x4f7a56, 0xb07a44, 0x5a5290, 0x8c3f58};
    static const int trades[] = {SIGN_KEY, SIGN_BOOK, SIGN_BOOT, SIGN_MUG, SIGN_FISH, SIGN_BOOK};
    Color c = paint[seed % 6], roof = seed % 2 ? 0x3b6078 : 0x45406e;
    int side = w->x < 0 ? 1 : -1;
    Face low = {w->x + side * w->wide, w->z, side, 0}, high = {low.x + side * .16f, w->z, side, 0};
    float floor = 2.62f, top = 4.7f + 1.1f * speck(seed), half = w->deep, bay = half * .62f;
    box3(w->x, -.1f, w->z, w->wide, .6f, half, PALACEDARK);
    box3(w->x, .5f, w->z, w->wide - .06f, floor - .5f, half - .06f, shade(c, .84f));
    box3(w->x + side * .08f, floor, w->z, w->wide + .02f, top - floor, half + .02f, c);
    // The upper floor sits on the ends of its own beams.
    for (int i = 0; i < 9; i++)
        plate(&low, half * (i / 4.f - 1) * .94f, floor - .2f, .24f, .08f, .2f, TIMBER);
    plate(&high, 0, floor, .06f, half + .04f, .16f, TIMBER);
    plate(&high, 0, top - .14f, .06f, half + .04f, .14f, TIMBER);
    for (int s = -1; s <= 1; s += 2) {
        quoins(&low, s * half, s, .5f, floor - .7f, STONEPALE);
        if (seed % 3 == 1)
            quoins(&high, s * half, s, floor + .16f, top - floor - .3f, STONEPALE);
        else { // Timber, with one good crooked brace in it
            facing(&high, s * (half - .1f), floor, .05f, .1f, top - floor, TIMBER);
            facing(&high, s * half * .3f, floor, .05f, .06f, top - floor, TIMBER);
            quad(upon(&high, s * half * .34f, floor + .16f, .045f), upon(&high, s * half * .34f, floor + .34f, .045f), upon(&high, s * (half - .2f), top - .16f, .045f),
                 upon(&high, s * (half - .2f), top - .36f, .045f), shade(TIMBER, 1.15f));
        }
    }
    for (int k = 0; k < 2; k++) {
        int s = 2 * k - 1;
        float at = s * half * .5f, rise = 2.2f + .7f * speck(seed + k);
        Face front = {high.x, w->z, side, 0};
        gable(&front, at, top, half * .5f, rise, w->wide * 2, shade(c, 1.1f), roof, seed % 2 ? 0xc9a27a : 0xb8b2cc);
        Glazing attic = k == seed % 2 ? warm : shuttered;
        window(&high, at, top + .34f, .2f, .3f, false, &attic);
        float x = w->x - side * (.4f + k);
        box3(x, top + rise * .4f, w->z + at + .5f, .26f, rise * .6f + .7f, .24f, shade(c, .66f));
        box3(x, top + rise + .64f, w->z + at + .5f, .32f, .12f, .3f, STONEPALE);
        for (int i = -1; i <= 1; i += 2)
            taper(x + .12f * i, top + rise + .76f, w->z + at + .5f, .08f, .07f, .24f, 4, 0xb06a52);
        // Down at street level, always closed. Upstairs, only nearly.
        window(&low, s * bay, .98f, .42f, .84f, true, &shuttered);
        shutterPair(&low, s * bay, .98f, .3f, .9f, shade(doors[seed % 6], .72f));
        window(&high, s * bay, floor + .56f, .34f, .72f, false, open && k ? &warm : &shuttered);
        if ((seed + k) % 2)
            flowerBox(&high, s * bay, floor + .32f, .46f, seed * 7 + k);
    }
    if (seed == 1) {
        // The west window. The lamp is drawn with the rest of the room's
        // changes in westSquare. Leave the middle clear for its light.
        window(&high, 0, floor + .5f, .53f, .85f, true, &shuttered);
        shutterPair(&high, 0, floor + .5f, .42f, .98f, doors[1]);
    } else if (seed % 3 != 1) {
        window(&high, 0, floor + .5f, .34f, .86f, false, open ? &warm : &shuttered);
        if (seed % 3 == 2)
            balcony(&high, 0, floor + .22f, .8f, STONEPALE, LEADING);
    } else
        sunCrest(&high, 0, floor + 1, .03f, .5f, 0xd9a648);
    doorway(&low, 0, .5f, 1.42f, STONEPALE, doors[seed % 6], PIPEGOLD);
    wallLantern(&low, .98f, 1.62f, 0xffd98a);
    if (seed != 3) // The baker has a blind instead
        hangingSign(&low, -half * .97f, 2, trades[seed % 6]);
    climber(&low, half * .93f, seed % 2 ? 2.5f : 3.9f, -1, seed * 3);
}
// Half a house, over an alley.
static void bridgeRoom(float x, float z, float half, int side, Color c) {
    Face f = {x, z, side, 0};
    box3(x - side * 1.1f, 3.9f, z, 1.1f, 1.7f, half, c);
    slab(&f, 0, 3.82f, .04f, half, .2f, .08f, TIMBER);
    for (int s = -1; s <= 1; s += 2) {
        limb(upon(&f, s * half, 2.5f, -.3f), upon(&f, s * half * .3f, 3.86f, -.3f), .14f, .12f, 5, TIMBER);
        window(&f, s * half * .46f, 4.3f, .32f, .6f, false, s > 0 ? &warm : &shuttered);
    }
    for (int i = 0; i < 3; i++) { // Eaves toward the street, in courses
        float a = i / 3.f, b = (i + 1) / 3.f;
        quad(upon(&f, -half, 5.5f + .9f * a + .06f, .4f - 1.5f * a), upon(&f, half, 5.5f + .9f * a + .06f, .4f - 1.5f * a), upon(&f, half, 5.5f + .9f * b, .4f - 1.5f * b),
             upon(&f, -half, 5.5f + .9f * b, .4f - 1.5f * b), shade(0x45406e, i % 2 ? 1.1f : .98f));
    }
}
static void archPipe(float x, float z0, float z1, float y, float r, int piers) {
    limb((V){x, y, z0}, (V){x, y, z1}, r, r, 9, PIPEGOLD);
    int n = (int)(fabsf(z1 - z0) / 3);
    for (int i = 0; i <= n; i++) {
        float z = z0 + (z1 - z0) * i / n;
        limb((V){x, y, z - .1f}, (V){x, y, z + .1f}, r + .07f, r + .07f, 9, PIPELIT);
    }
    for (int i = 0; i < piers; i++) {
        float z = z0 + (z1 - z0) * (i + .5f) / piers;
        taper(x, 0, z, .36f, .26f, .4f, 6, STONEPALE);
        taper(x, .4f, z, .2f, .16f, y - r - .7f, 6, PALACEDARK);
        taper(x, y - r - .3f, z, .16f, r + .06f, .4f, 6, STONEPALE);
    }
}
static void palaceTower(float x, float z, float r, float high) {
    taper(x, 0, z, r + .3f, r + .14f, 1, 9, PALACEDARK);
    taper(x, 1, z, r, r * .92f, high - 1, 9, PALACE);
    for (int i = 0; i < 2; i++)
        taper(x, 5.2f + 3.4f * i, z, r + .06f, r + .12f, .22f, 9, STONEPALE);
    taper(x, high, z, r * .94f, r + .36f, .5f, 9, shade(PALACE, 1.12f));
    taper(x, high + .5f, z, r + .36f, r + .36f, .3f, 9, STONEPALE);
    for (int i = 0; i < 9; i++) {
        float a = i * PI / 4.5f;
        box3(x + (r + .24f) * sinf(a), high + .8f, z + (r + .24f) * cosf(a), .19f, .34f, .19f, STONEPALE);
    }
    taper(x, high + .8f, z, r * .84f, r * .8f, .9f, 9, PALACE);
    taper(x, high + 1.6f, z, r + .3f, r * .56f, 1.5f, 9, 0x4a4478);
    taper(x, high + 3.1f, z, r * .56f, .05f, 2.4f, 9, ROOFINK);
    taper(x, high + 5.3f, z, .1f, .1f, .16f, 6, PIPELIT);
    limb((V){x, high + 5.4f, z}, (V){x, high + 6.7f, z}, .04f, .02f, 4, PIPEGOLD);
    tri((V){x, high + 6.6f, z}, (V){x, high + 6.1f, z}, (V){x + 1.1f, high + 6.3f, z - .1f}, CURTAIN);
    Face f = {x, z - r * .98f, 0, -1};
    for (int i = 0; i < 2; i++)
        window(&f, 0, 2.6f + 3.4f * i, .3f, 1.1f, true, &palaceDark);
}
static void palaceFront(void) {
    for (int k = -1; k <= 1; k += 2) {
        float x = 9.4f * k;
        Face f = {x, 19.54f, 0, -1};
        box3(x, -.1f, 21.6f, 7, 1, 2.2f, PALACEDARK);
        box3(x, .9f, 21.6f, 6.86f, 6.4f, 2.06f, PALACE);
        slab(&f, 0, .86f, .1f, 7, .16f, .14f, STONEPALE);
        slab(&f, 0, 4.36f, .05f, 6.9f, .14f, .1f, shade(PALACE, 1.16f));
        slab(&f, 0, 6.9f, .12f, 7.06f, .18f, .2f, STONEPALE);
        slab(&f, 0, 7.2f, .18f, 7.14f, .16f, .28f, PIPEGOLD);
        for (int i = 0; i < 22; i++)
            facing(&f, -6.7f + .638f * i, 7.06f, .42f, .12f, .14f, i % 2 ? STONEPALE : shade(PALACE, .7f));
        balustrade(&f, 0, 7.36f, .16f, 6.9f, STONEPALE);
        for (int i = 0; i < 6; i++) { // Buttresses, each with a point on
            float u = -6 + 2.4f * i;
            plate(&f, u, 0, .56f, .34f, 1.3f, shade(PALACE, .8f));
            plate(&f, u, 1.3f, .44f, .25f, 3.2f, shade(PALACE, 1.12f));
            plate(&f, u, 4.5f, .32f, .19f, 2.8f, shade(PALACE, 1.16f));
            V at = upon(&f, u, 0, .16f);
            box3(at.x, 7.3f, at.z, .22f, .9f, .22f, STONEPALE);
            taper(at.x, 8.2f, at.z, .26f, .02f, .9f, 4, PIPEGOLD);
        }
        for (int i = 0; i < 5; i++) { // Every window dark, right along
            float u = -4.8f + 2.4f * i;
            window(&f, u, 1.7f, .56f, 1.66f, true, &palaceDark);
            window(&f, u, 5, .3f, .8f, false, &palaceDark);
        }
        for (int i = 0; i < 2; i++)
            banner(&f, i ? 3.6f : -3.6f, 6.6f, .46f, 2.7f, CURTAIN, PIPEGOLD);
        // The next floor back, and a steep roof.
        Face up = {x, 21.4f, 0, -1};
        box3(x, 7.3f, 22.4f, 5.6f, 2.7f, 1, shade(PALACE, .94f));
        slab(&up, 0, 9.9f, .08f, 5.7f, .16f, .12f, STONEPALE);
        for (int i = 0; i < 4; i++)
            window(&up, -3.9f + 2.6f * i, 8, .34f, .9f, true, &palaceDark);
        for (int i = 0; i < 4; i++) {
            float a = i / 4.f, b = (i + 1) / 4.f;
            quad((V){x - 5.8f + 1.1f * a, 10 + 2.2f * a + .06f, 21.1f + 1.3f * a}, (V){x + 5.8f - 1.1f * a, 10 + 2.2f * a + .06f, 21.1f + 1.3f * a},
                 (V){x + 5.8f - 1.1f * b, 10 + 2.2f * b, 21.1f + 1.3f * b}, (V){x - 5.8f + 1.1f * b, 10 + 2.2f * b, 21.1f + 1.3f * b}, shade(0x4a4478, i % 2 ? 1.1f : .95f));
        }
        box3(x, 12.14f, 22.4f, 4.7f, .12f, .12f, PIPEGOLD);
        palaceTower(x + 5.6f * k, 21.7f, 1.8f, 11.4f);
        // The great arch in front of the door.
        box3(2.7f * k, 0, 19, .62f, 1.2f, .62f, PALACEDARK);
        box3(2.7f * k, 1.2f, 19, .5f, 4.6f, .5f, shade(PALACE, 1.1f));
        box3(2.7f * k, 5.8f, 19, .64f, .26f, .64f, PIPEGOLD);
        box3(2.7f * k, 6.06f, 19, .5f, 3, .5f, PALACE);
        box3(2.7f * k, 9.06f, 19, .62f, .24f, .62f, STONEPALE);
        taper(2.7f * k, 9.3f, 19, .72f, .04f, 2.1f, 4, PIPEGOLD);
        Face post = {2.7f * k, 18.5f, 0, -1};
        lancet(&post, 0, 2, .03f, .26f, 2.3f, true, shade(PALACE, .74f));
        wallLantern(&post, 0, 3, 0xffd98a);
    }
    Face arch = {0, 18.8f, 0, -1};
    archBand(&arch, 0, 5.4f, .24f, 2, .4f, true, STONEPALE);
    archBand(&arch, 0, 5.4f, .34f, 2.4f, .12f, true, PIPEGOLD);
    for (int s = -1; s <= 1; s += 2) // What the arch is cut out of
        quad(upon(&arch, s * 2.3f, 6.4f, .1f), upon(&arch, s * 1.5f, 8, .1f), upon(&arch, 0, 9.6f, .1f), upon(&arch, s * 2.3f, 8.6f, .1f), shade(PALACE, 1.04f));
    tri(upon(&arch, -2.4f, 8.5f, .12f), upon(&arch, 2.4f, 8.5f, .12f), upon(&arch, 0, 10.2f, .12f), PALACE);
    sunCrest(&arch, 0, 9.05f, .16f, .62f, PIPELIT);
    for (int i = 0; i < 4; i++)
        box3(0, -.02f, 19.6f + .5f * i, 2.5f, .05f + .012f * i, .3f, shade(STONEPALE, .74f + .1f * i));
    box3(0, 0, 23.7f, 2.4f, 8.2f, .3f, PALACE);
    Face door = {0, 23.46f, 0, -1};
    box3(0, 0, 23.36f, 1.5f, 4.2f, .1f, PIPEGOLD);
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 2; i++) {
            V at = upon(&door, s * (1.72f + .3f * i), 0, .2f - .1f * i);
            taper(at.x, 0, at.z, .2f, .16f, .3f, 7, PALACEDARK);
            taper(at.x, .3f, at.z, .12f, .1f, 3.9f, 7, STONEPALE);
            taper(at.x, 4.2f, at.z, .12f, .22f, .26f, 7, PIPEGOLD);
        }
    for (int k = -1; k <= 1; k += 2) {
        box3(.7f * k, .1f, 23.24f, .64f, 3.9f, .06f, CURTAIN);
        for (int i = 0; i < 3; i++) {
            box3(.7f * k, .5f + 1.2f * i, 23.16f, .42f, .8f, .04f, CURTAINDARK);
            taper(.7f * k, .8f + 1.2f * i, 23.12f, .12f, .12f, .2f, 4, PIPEGOLD);
        }
        taper(.16f * k, 1.8f, 23.1f, .07f, .07f, .16f, 6, PIPELIT);
    }
    // One seal over the door, where there used to be five.
    for (int i = 0; i < 5; i++)
        box3(-1.5f + .75f * i, 5, 23.36f, .26f, .52f, .05f, PALACEDARK);
    limb((V){0, 5.3f, 23.32f}, (V){0, 5.3f, 23.2f}, .8f, .8f, 12, PIPEGOLD);
    limb((V){0, 5.3f, 23.22f}, (V){0, 5.3f, 23.16f}, .46f, .46f, 12, LIDDARK);
    // The round room, from outside. Its roof has ribs like an umbrella.
    taper(0, 8.2f, 22.8f, 2.9f, 2.7f, .4f, 14, STONEPALE);
    taper(0, 8.6f, 22.8f, 2.5f, 2.4f, 3, 14, PALACE);
    taper(0, 11.5f, 22.8f, 2.8f, 2.8f, .24f, 14, PIPEGOLD);
    for (int i = 0; i < 9; i++) {
        float a = PI / 2 + PI * i / 8, s = sinf(a), c = cosf(a);
        taper(2.52f * s, 8.6f, 22.8f + 2.52f * c, .16f, .13f, 2.9f, 5, STONEPALE);
    }
    static const float dome[][2] = {{2.6f, 11.74f}, {2.35f, 12.9f}, {1.6f, 14}, {.6f, 14.7f}};
    for (int i = 0; i < 3; i++) {
        taper(0, dome[i][1], 22.8f, dome[i][0], dome[i + 1][0], dome[i + 1][1] - dome[i][1], 14, shade(0x4a4478, 1.06f - .06f * i));
        for (int k = 0; k < 7; k++) {
            float a = PI / 2 + PI * k / 6, s = sinf(a), c = cosf(a);
            linkBeam((V){dome[i][0] * s, dome[i][1], 22.8f + dome[i][0] * c}, (V){dome[i + 1][0] * s, dome[i + 1][1], 22.8f + dome[i + 1][0] * c}, .07f, .06f, 4, PIPEGOLD);
        }
    }
    taper(0, 14.6f, 22.8f, .62f, .5f, .8f, 8, STONEPALE);
    taper(0, 15.4f, 22.8f, .7f, .04f, 1.3f, 8, PIPEGOLD);
}
static void clockTower(void) {
    float x = 0, z = -1.6f;
    box3(x, -.1f, z, 1.3f, .55f, 1.3f, PALACEDARK);
    box3(x, .45f, z, 1.18f, .16f, 1.18f, STONEPALE);
    box3(x, .6f, z, 1, 5.2f, 1, PALACE);
    for (int i = 0; i < 4; i++) {
        float a = i & 1 ? 1 : -1, b = i & 2 ? 1 : -1;
        box3(x + .98f * a, .6f, z + .98f * b, .17f, 5.2f, .17f, shade(PALACE, 1.16f));
        for (int k = 0; k < 3; k++)
            box3(x + .98f * a, 1.5f + 1.3f * k, z + .98f * b, .2f, .14f, .2f, STONEPALE);
        // Somewhere for the bell to sing out of
        box3(x + .84f * a, 6.04f, z + .84f * b, .16f, 1.5f, .16f, STONEPALE);
        taper(x + 1.16f * a, 5.98f, z + 1.16f * b, .16f, .02f, .8f, 4, PIPEGOLD);
    }
    box3(x, 5.8f, z, 1.36f, .24f, 1.36f, PIPEGOLD);
    taper(x, 6.3f, z, .5f, .24f, .64f, 9, PIPELIT);
    taper(x, 6.24f, z, .56f, .5f, .1f, 9, PIPEGOLD);
    limb((V){x, 6.9f, z}, (V){x, 7.5f, z}, .05f, .05f, 4, LEADING);
    box3(x, 7.5f, z, 1.14f, .16f, 1.14f, PIPEGOLD);
    taper(x, 7.66f, z, 1.86f, 1, .9f, 4, 0x3b6078);
    taper(x, 8.56f, z, 1, .06f, 2, 4, ROOFTEAL);
    taper(x, 10.4f, z, .12f, .1f, .2f, 6, PIPELIT);
    taper(x, 10.6f, z, .08f, .01f, .8f, 5, PIPEGOLD);
    for (int s = -1; s <= 1; s += 2) {
        Face f = {x, z + s, 0, s}, g = {x + s, z, s, 0};
        flowerBox(&f, 0, .62f, .62f, 3 + s);
        flowerBox(&g, 0, .62f, .7f, 11 + s);
        archBand(&f, 0, 4.36f, .2f, .96f, .16f, false, STONEPALE);
        window(&g, 0, 3, .34f, 1.5f, true, &warm);
        for (int k = 0; k < 2; k++)
            archBand(k ? &g : &f, 0, 6.9f, -.1f, .56f, .16f, false, STONEPALE);
    }
    for (int s = -1; s <= 1; s += 2) { // Five to midnight, both sides
        float f = z + 1.08f * s;
        limb((V){x, 4.3f, f}, (V){x, 4.3f, f + .08f * s}, .92f, .92f, 18, PIPEGOLD);
        int first = nv;
        limb((V){x, 4.3f, f + .08f * s}, (V){x, 4.3f, f + .11f * s}, .78f, .78f, 18, 0xfff0c8);
        aglow(first);
        float a = 11 * PI / 6, way = -s;
        for (int i = 0; i < 12; i++) {
            float b = i * PI / 6;
            limb((V){x + .62f * sinf(b), 4.3f + .62f * cosf(b), f + .12f * s}, (V){x + .72f * sinf(b), 4.3f + .72f * cosf(b), f + .12f * s}, .025f, .025f, 4, ROOFINK);
        }
        limb((V){x, 4.3f, f + .14f * s}, (V){x + way * -.56f * sinf(a) * -1, 4.3f + .56f * cosf(a), f + .14f * s}, .04f, .03f, 4, ROOFINK);
        limb((V){x, 4.3f, f + .14f * s}, (V){x + way * -.05f, 4.72f, f + .14f * s}, .055f, .04f, 4, CURTAIN);
    }
    box3(x, 1.2f, z - 1.1f, .5f, .4f, .04f, 0xf2e6cc);
    for (int i = 0; i < 2; i++)
        box3(x, 1.32f + .14f * i, z - 1.15f, .36f - .1f * i, .03f, .02f, ROOFINK);
}
// Small stones down the middle, worn by everybody who ever went to see the king.
static void paving(float w, float d) {
    flagstones(w, d, 2.1f, COBBLE_BLUE, 191, 99, 99);
    float cx = 0, cz = -1.6f, round = 4.5f;
    for (int j = 0; j < 48; j++)
        for (int i = 0; i < 5; i++) {
            float z = -23.3f + .89f * j, x = -2.2f + 1.1f * i + (j % 2 ? .27f : -.27f), dx = x - cx, dz = z + .3f - cz;
            if (dx * dx + dz * dz < (round + .5f) * (round + .5f))
                continue;
            quad((V){x - .52f, .007f, z}, (V){x + .52f, .007f, z}, (V){x + .52f, .007f, z + .84f}, (V){x - .52f, .007f, z + .84f}, shade(SETT, .84f + .3f * speck(j * 5 + i)));
        }
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 28; i++) {
            float z = -22.6f + 1.52f * i;
            if (fabsf(z - cz) < round - .6f)
                continue;
            box3(3.12f * s, -.02f, z, .11f, .04f, .73f, shade(STONEPALE, .82f + .2f * speck(i + 9 * s + 20)));
        }
    // A sun in the square. The clock stands where the middle would be.
    dais(cx, .0105f, cz, round, .26f, 28, STONEPALE);
    for (int i = 0; i < 32; i++) {
        float a = i * PI / 16, b = a + PI / 16, tip = i % 2 ? round - .4f : 3, next = i % 2 ? 3 : round - .4f;
        quad((V){cx + 1.7f * sinf(a), .009f, cz + 1.7f * cosf(a)}, (V){cx + tip * sinf(a), .009f, cz + tip * cosf(a)}, (V){cx + next * sinf(b), .009f, cz + next * cosf(b)},
             (V){cx + 1.7f * sinf(b), .009f, cz + 1.7f * cosf(b)}, i % 4 < 2 ? 0xb89a76 : 0xa8886c);
        quad((V){cx + tip * sinf(a), .008f, cz + tip * cosf(a)}, (V){cx + (round - .26f) * sinf(a), .008f, cz + (round - .26f) * cosf(a)},
             (V){cx + (round - .26f) * sinf(b), .008f, cz + (round - .26f) * cosf(b)}, (V){cx + next * sinf(b), .008f, cz + next * cosf(b)}, 0x565a86);
    }
}
// Behind them, the rest of the town, going up the hill.
static void hillside(void) {
    static const Color wall[] = {WALLSLATE, WALLPLUM, WALLROSE};
    for (int k = -1; k <= 1; k += 2)
        for (int row = 0; row < 2; row++)
            for (int i = 0; i < 9 - 2 * row; i++) {
                int n = i * 3 + k + 40 * row;
                float x = k * (23.4f + 5.2f * row + 2.4f * speck(n)), z = -21 + 3 * row + 5.2f * i, h = 5.4f + 4.6f * row + 3.2f * speck(n + 5), r = 2.4f - .3f * row;
                Color c = shade(wall[(i + row) % 3], .76f - .14f * row), roof = i % 2 ? ROOFINK : ROOFTEAL;
                box3(x, -1, z, r, h, r - .1f, c);
                Face f = {x - k * r, z, -k, 0};
                if ((i + row) % 4 == 2) { // Something with a spire
                    taper(x, h - 1, z, r * .8f, r * .7f, 2.2f, 8, c);
                    taper(x, h + 1.2f, z, r, .05f, 4.2f, 8, roof);
                } else {
                    float top = h + 1.6f;
                    for (int s = -1; s <= 1; s += 2)
                        quad((V){x - k * (r + .2f), h - 1.1f, z + (r + .2f) * s}, (V){x - k * (r + .2f), top, z}, (V){x + k * r, top, z}, (V){x + k * r, h - 1.1f, z + (r + .2f) * s},
                             shade(roof, s > 0 ? 1.15f : .95f));
                    tri((V){x - k * r, h - 1, z - r}, (V){x - k * r, h - 1, z + r}, (V){x - k * r, top - .1f, z}, shade(c, 1.12f));
                    box3(x, h, z + .9f, .24f, 2, .24f, shade(c, .8f));
                }
                int first = nv;
                for (int j = 0; j < 4; j++)
                    if (speck(n * 7 + j) > .35f)
                        facing(&f, (j % 2 ? .9f : -.9f), h - 2.6f - 1.7f * (j / 2), .02f, .19f, .46f, j % 3 ? CRACKLIGHT : 0xffe0a0);
                aglow(first);
            }
}
void kingsRest(void) {
    float w = places[KINGS_REST].width, d = places[KINGS_REST].depth;
    box3(0, -.4f, 0, w + 3, .37f, d + .6f, 0x3b3f60);
    paving(w, d);
    int first = nv;
    quad((V){-90, -1.2f, -140}, (V){90, -1.2f, -140}, (V){90, -1.2f, -24.5f}, (V){-90, -1.2f, -24.5f}, 0x2c4468);
    for (int i = 0; i < 30; i++) { // The sea, a long way down in the dark
        float x = -40 + 80 * speck(i), z = -27 - 30 * speck(i + 31);
        box3(x, -1.18f, z, .9f + speck(i + 7), .02f, .05f, 0x5f86a8);
    }
    for (int i = 0; i < 6; i++)
        townHouse(cityWalls + i, i, i == 0);
    bridgeRoom(-13.6f, -5.3f, 2.14f, 1, 0x86789e);
    bridgeRoom(-14, 6, 2.04f, 1, 0x5f769f);
    bridgeRoom(14.4f, -3.8f, 1.66f, -1, 0xa07086);
    for (int i = HUSH_END; i < ALL_CALLS; i++)
        callFront(i);
    hillside();
    clockTower();
    palaceFront();
    // The warm pipes. Down where you can lean on them, then up and over.
    float px = -11.8f;
    limb((V){px, .56f, -7.6f}, (V){px, .56f, -3.2f}, .5f, .5f, 10, PIPEGOLD);
    for (int i = 0; i < 5; i++) {
        float z = -7 + .8f * i;
        limb((V){px, .56f, z - .07f}, (V){px, .56f, z + .07f}, .56f, .56f, 10, PIPELIT);
        first = nv;
        box3(px + .54f, .5f, z + .36f, .04f, .22f, .13f, cityFires[i]);
        aglow(first);
    }
    // Span the blue door. A pier on its own doorstep used to hide
    // both the latch and the plaque when coming from the square.
    limb((V){px, .56f, -3.2f}, (V){px - .3f, 5.38f, -2}, .5f, .4f, 9, PIPEGOLD);
    limb((V){px, .56f, -7.6f}, (V){px + .4f, 3.5f, -13.8f}, .5f, .4f, 9, PIPEGOLD);
    archPipe(px + .4f, -24.4f, -13.8f, 3.5f, .4f, 0);
    archPipe(px - .3f, -2, 2.14f, 5.38f, .4f, 0);
    limb((V){px - .3f, 5.38f, 2.14f}, (V){px - .3f, 3.5f, 3.4f}, .4f, .4f, 9, PIPEGOLD);
    archPipe(px - .3f, 3.4f, 19.6f, 3.5f, .4f, 3);
    archPipe(10.6f, 1.4f, 19.6f, 3.9f, .34f, 4); // Nobody wants a pillar in front of the door
    limb((V){10.6f, 3.9f, 1.4f}, (V){11.6f, 3.2f, -6.6f}, .34f, .3f, 8, PIPEGOLD);
    // The bakery has a striped blind and a tray of buns.
    float bx = 11.2f;
    for (int i = 0; i < 8; i++)
        quad((V){bx, 2.7f, -12 + .7f * i}, (V){bx, 2.7f, -11.3f + .7f * i}, (V){bx - 1.1f, 2.1f, -11.3f + .7f * i}, (V){bx - 1.1f, 2.1f, -12 + .7f * i}, i % 2 ? 0xf2e6cc : 0xd9705a);
    box3(bx - .4f, .8f, -9.2f, .4f, .08f, 1.7f, HONEYWOOD);
    for (int k = -1; k <= 1; k += 2)
        box3(bx - .4f, 0, -9.2f + 1.5f * k, .3f, .8f, .08f, HONEYWOOD);
    for (int i = 0; i < 10; i++)
        taper(bx - .56f + .32f * (i % 2), .88f, -10.6f + .32f * i, .15f, .05f, .14f, 7, i == 9 ? 0xf6d088 : 0xd99a52);
    // The notice, the red sign and the end of the quay.
    for (int k = -1; k <= 1; k += 2)
        limb((V){5.4f + .8f * k, 0, 8.2f}, (V){5.4f + .8f * k, 2.3f, 8.2f}, .07f, .06f, 5, HONEYWOOD);
    box3(5.4f, 1, 8.2f, .84f, 1.2f, .05f, 0xf2e6cc);
    for (int i = 0; i < 3; i++)
        box3(5.4f, 1.9f - .2f * i, 8.13f, .6f - .14f * i, .05f, .02f, ROOFINK);
    taper(5.7f, 1.16f, 8.12f, .12f, .12f, .24f, 7, 0xe0603c);
    limb((V){19.2f, 0, 16.4f}, (V){19.2f, 2, 16.4f}, .09f, .08f, 6, HONEYWOOD);
    box3(19.1f, 1, 16.4f, .05f, .9f, .66f, 0xd2503c);
    box3(19.03f, 1.3f, 16.4f, .02f, .3f, .08f, 0xfff0d8);
    box3(19.03f, 1.12f, 16.4f, .02f, .1f, .08f, 0xfff0d8);
    box3(20.6f, 0, 14.6f, .24f, 2.8f, 1.1f, PALACEDARK);
    box3(20.34f, 0, 14.6f, .05f, 2.4f, .8f, LIDDARK);
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 4; i++) {
            taper(4.4f * k + 4.4f * k * i, 0, -23.6f, .2f, .16f, .9f, 7, HONEYWOOD);
            if (i < 3)
                limb((V){4.4f * k * (i + 1), .7f, -23.6f}, (V){4.4f * k * (i + 2), .7f, -23.6f}, .04f, .04f, 4, 0xc9a86a);
        }
}
