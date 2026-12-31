#include "callroom.h"
#include "conversations.h"
#include <stdlib.h>

// Seven rooms in two other towns. The same carpenter, or the same carpenter's
// cousin, and then whoever lives there.
static const Decor callDecor[CALLS] = {
    {0xbfe0d2, 0x267276, 0xf6e6c4, 0xa8785a}, // The Tangle
    {0xffd9a0, 0xc85a42, 0xfff0d2, 0x9a6448}, // The Second Bowl
    {0xffd3c4, 0x59b6a6, 0xfff4e0, 0xc79a6c}, // The Right Shell
    {0xa9cfe2, 0x3f6f96, 0xe8f2ee, 0x7f8f92}, // The Dry Room
    {0xf6dfa8, 0xa8683c, 0xfff2d4, 0x8f5c3c}, // The Upside-Down Bakery
    {0xcbb8e0, 0x6b4f8c, 0xe8b86a, 0x74506a}, // The Echo Office
    {0xc4dca0, 0x5f7f4a, 0xe9cf98, 0x8a5a3e}  // Twill's Ropes
};
static const Color sprig[CALLS] = {0xe4f4ea, 0xfff0cc, 0xfff0e6, 0xd6ecf4, 0xfff4d6, 0xe8dcf4, 0xe2f0c8};
const Color gay[] = {0xe85a42, 0xffc55e, 0x6fc06a, 0x5f93d8, 0xd99cf0, 0xff9fb4};

void table(float x, float z, float w, float d, float h, Color top) {
    legs(x, z, w - .1f, d - .1f, h, OAKDARK);
    box3(x, h, z, w, .07f, d, top);
}
void bowl(float x, float y, float z, float r, Color c, Color soup) {
    taper(x, y, z, r * .55f, r, r * .7f, 9, c);
    taper(x, y + r * .6f, z, r * .88f, r * .88f, .02f, 9, soup);
}
// Loops of rope, flat on something or hung on a hook.
void coil(V c, float r, int turns, Color col) {
    for (int k = 0; k < turns; k++)
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4, b = a + PI / 4, y = c.y + .09f * k;
            linkBeam((V){c.x + r * sinf(a), y, c.z + r * cosf(a)}, (V){c.x + r * sinf(b), y, c.z + r * cosf(b)}, .05f, .05f, 4, shade(col, k % 2 ? .9f : 1.05f));
        }
}
static void hung(const Face *f, float u, float y, float r, Color col) {
    limb(upon(f, u, y + r, .02f), upon(f, u, y + r, .22f), .03f, .03f, 5, BRASSY);
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4, b = a + PI / 4, q = r * (1 - .16f * k);
            linkBeam(upon(f, u + q * .7f * sinf(a), y + q * cosf(a), .1f + .07f * k), upon(f, u + q * .7f * sinf(b), y + q * cosf(b), .1f + .07f * k), .045f, .045f, 4, shade(col, 1 - .12f * k));
        }
}
static void netting(const Face *f, float u, float y, float half, float high, Color c) {
    for (int k = -3; k <= 3; k++)
        for (int s = -1; s <= 1; s += 2) {
            float a = u + half * k / 3, b = a + s * high * .5f;
            if (b < u - half || b > u + half)
                b = a;
            limb(upon(f, a, y + high, .09f), upon(f, b, y, .16f), .012f, .012f, 3, c);
        }
    for (int k = 0; k < 7; k++) // Corks
        limb(upon(f, u - half + half * k / 3 - .06f, y + high, .1f), upon(f, u - half + half * k / 3 + .06f, y + high, .1f), .06f, .06f, 6, k % 2 ? 0xe85a42 : 0xfff0d2);
}
void crab(V at, float s, Color c, float t) {
    taper(at.x, at.y + .05f * s, at.z, .16f * s, .2f * s, .07f * s, 8, c);
    taper(at.x, at.y + .12f * s, at.z, .2f * s, .1f * s, .08f * s, 8, shade(c, 1.1f));
    for (int k = -1; k <= 1; k += 2) {
        float wave = .06f * sinf(t * 3 + k);
        limb((V){at.x + .06f * k * s, at.y + .18f * s, at.z - .08f * s}, (V){at.x + .07f * k * s, at.y + .3f * s, at.z - .1f * s}, .014f * s, .014f * s, 4, c);
        ball((V){at.x + .07f * k * s, at.y + .32f * s, at.z - .1f * s}, .035f * s, INKY);
        V claw = {at.x + .3f * k * s, at.y + (.2f + wave) * s, at.z - .16f * s};
        limb((V){at.x + .17f * k * s, at.y + .1f * s, at.z}, claw, .035f * s, .03f * s, 5, c);
        ball(claw, .075f * s, shade(c, 1.12f));
        for (int i = 0; i < 3; i++)
            limb((V){at.x + .15f * k * s, at.y + .08f * s, at.z + (.1f * i - .06f) * s}, (V){at.x + .28f * k * s, at.y, at.z + (.13f * i - .06f) * s}, .02f * s, .014f * s, 4, shade(c, .85f));
    }
}
static void fish(const Face *f, float u, float y, float s, Color c) {
    quad(upon(f, u - .3f * s, y, .05f), upon(f, u, y - .15f * s, .05f), upon(f, u + .3f * s, y, .05f), upon(f, u, y + .15f * s, .05f), c);
    tri(upon(f, u + .22f * s, y, .05f), upon(f, u + .46f * s, y - .15f * s, .05f), upon(f, u + .46f * s, y + .15f * s, .05f), shade(c, .85f));
    facing(f, u - .16f * s, y + .01f, .056f, .025f * s, .04f * s, INKY);
}

// The Tangle
static const Color ropeColor[NET_ROPES] = {0xe85a42, 0x5f93d8, 0x6fc06a};
static void tangleRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    box3(0, 0, 3.4f, 2.6f, .7f, .5f, 0x8d5a3c);
    box3(0, .7f, 3.4f, 2.7f, .08f, .56f, HONEYPINE);
    for (int i = 0; i < 6; i++)
        facing(&(Face){0, 2.9f, 0, -1}, -2.15f + .86f * i, .1f, .012f, .34f, .5f, i % 2 ? 0x267276 : 0x2f8488);
    netting(&north, -3.4f, 1.6f, 1.9f, 1.9f, 0xc9b48a);
    netting(&north, 3.4f, 1.6f, 1.9f, 1.9f, 0xa89272);
    fish(&north, -3.2f, 2.3f, 1.3f, 0xff9f6a);
    fish(&north, 3.7f, 2.5f, 1.1f, 0x7fc8d8);
    // The frame with a net on it, half done
    for (int k = -1; k <= 1; k += 2)
        limb((V){-5.1f, 0, 1.6f + 1.15f * k}, (V){-5.4f, 2.2f, 1.6f + 1.15f * k}, .06f, .06f, 6, OAK);
    limb((V){-5.4f, 2.15f, .4f}, (V){-5.4f, 2.15f, 2.8f}, .055f, .055f, 6, OAK);
    for (int i = 0; i < 8; i++) {
        float z = .6f + .27f * i;
        limb((V){-5.38f, 2.1f, z}, (V){-5.1f, i < 5 ? .5f : 1.3f, z + (i % 2 ? .2f : -.2f)}, .014f, .014f, 3, LINEN);
        limb((V){-5.38f, 2.1f, z}, (V){-5.1f, i < 5 ? .5f : 1.3f, z - (i % 2 ? .2f : -.2f)}, .014f, .014f, 3, LINEN);
    }
    // Floats in a cupboard, by color, except for one
    box3(5.4f, 0, 2.8f, .5f, .55f, 1.35f, 0x267276);
    for (int s = 0; s < 3; s++) {
        box3(5.5f, .55f + .62f * s, 2.8f, .42f, .05f, 1.35f, HONEYPINE);
        for (int i = 0; i < 5; i++)
            ball((V){5.42f, .77f + .62f * s, 1.75f + .52f * i}, .17f, gay[s == 1 && i == 3 ? 4 : s]);
    }
    coil((V){5, 0.05f, -3}, .55f, 6, 0xd9b67a);
    coil((V){5, .59f, -3}, .4f, 3, 0xe85a42);
    // An armchair that used to be a rowing boat
    quad((V){-5.2f, .1f, -3}, (V){-4, .1f, -3}, (V){-3.8f, .6f, -3.15f}, (V){-5.4f, .6f, -3.15f}, 0xe85a42);
    box3(-4.6f, .1f, -2.4f, .62f, .32f, .6f, 0xc84a38);
    box3(-4.6f, .42f, -2.4f, .5f, .14f, .5f, 0x59b6a6);
    for (int k = -1; k <= 1; k += 2)
        limb((V){-4.6f + .62f * k, .1f, -1.8f}, (V){-4.6f + .5f * k, 1.4f, -3.1f}, .09f, .07f, 5, 0xe85a42);
    quad((V){-5.1f, .4f, -2.95f}, (V){-4.1f, .4f, -2.95f}, (V){-4.3f, 1.4f, -3.12f}, (V){-4.9f, 1.4f, -3.12f}, LINEN);
    pane(&east, -.5f, 0xe85a42);
    painting(&west, -2.6f, 1.9f, .6f, .75f, 2, OAK);
    hung(&west, -4.1f, 2.4f, .4f, 0x5f93d8);
    rug(0, -.9f, 1.5f, 0x267276, 0xf6e6c4);
    box3(4.1f, 0, .9f, .22f, .3f, .3f, OAK); // Nettle's box of needles
    for (int i = 0; i < 4; i++)
        limb((V){4 + .06f * i, .3f, .75f + .1f * i}, (V){4.02f + .07f * i, .58f, .72f + .12f * i}, .015f, .008f, 4, i % 2 ? BRASSY : LINEN);
}
static void tangleScene(const Game *g, float t) {
    if (sleeveOpen(&g->p)) {
        // The tin rests on the small red coil, beside the door.
        taper(5, .84f, -3, .319f, .342f, .298f, 9, 0x346c91);
        taper(5, 1.132f, -3, .368f, .369f, .089f, 9, BRASSY);
        box3(5, 1.217f, -3, .18f, .048f, .132f, LINEN);
        for (int i = 0; i < 4; ++i)
            if (g->p.sleeve & (PINDA_BUTTON << i))
                taper(5 + (i & 1 ? .109f : -.109f), 1.263f, -3 + (i & 2 ? .072f : -.072f),
                      .057f, .055f, .03f, 6, i & 1 ? 0xbf4449 : 0x268277);
    }
    bool done = g->p.calls & KNOT_DONE;
    int step = done ? NET_ROPES : g->call.step;
    figure(g, (Guest){3, 2, 3, 2, 1, 4}, (V){4.1f, 0, 1.6f}, -2.4f, 5, 91);
    static const int order[NET_ROPES] = {1, 2, 0};
    int left = NET_ROPES - step;
    for (int k = 0; k < NET_ROPES; k++) {
        float x = -1.7f + 1.7f * k;
        if (order[k] < step) {
            coil((V){x, .83f, 3.4f}, .28f, 3, ropeColor[k]);
            continue;
        }
        // Green on top of red on top of blue, in one big heap, with an end out for each
        float lie = 1 + .16f * (2 - order[k]), wide = .95f - .12f * (2 - order[k]);
        for (int i = 0; i < 14; i++) {
            float a = i * 1.37f + k * 2.1f, b = a + 1.37f;
            limb((V){wide * sinf(a), lie + .12f * sinf(a * 2.3f), 3.35f + .4f * cosf(a * 1.7f)}, (V){wide * sinf(b), lie + .12f * sinf(b * 2.3f), 3.35f + .4f * cosf(b * 1.7f)}, .065f, .065f, 5, ropeColor[k]);
        }
        limb((V){.6f * (k - 1), lie, 3.1f}, (V){x, .86f, 2.9f}, .06f, .06f, 5, ropeColor[k]);
        limb((V){x, .86f, 2.86f}, (V){x + .04f * sinf(t + k), .4f, 2.76f}, .06f, .08f, 5, ropeColor[k]);
    }
    if (left == 0)
        crab((V){.95f, .8f, 3.1f}, 1.2f, 0xff8a5a, t);
    else if (left < NET_ROPES)
        crab((V){0, .86f + .16f * left, 3.05f}, 1, 0xff8a5a, t);
    else // Something waves
        limb((V){.3f, 1.35f, 3.1f}, (V){.36f + .07f * sinf(t * 4), 1.6f, 3.05f}, .035f, .07f, 5, 0xff8a5a);
}

// The Second Bowl
// A loaf with a sail. The captain is a pea.
static void breadBoat(V m, float turn, Color sail) {
    Stand q = {m, sinf(turn), cosf(turn), 1, 1};
    part(&q, (V){0, .07f, -.2f}, (V){0, .07f, .2f}, .1f, .1f, 8, 0xd0935a);
    part(&q, (V){0, .07f, .19f}, (V){0, .1f, .33f}, .1f, .015f, 8, 0xc07f48);
    part(&q, (V){0, .07f, -.19f}, (V){0, .08f, -.27f}, .1f, .04f, 8, 0xc07f48);
    part(&q, (V){0, .14f, -.15f}, (V){0, .14f, .17f}, .055f, .055f, 6, 0xf2dcb0); // The soft part
    part(&q, (V){0, .14f, .02f}, (V){0, .6f, .02f}, .012f, .01f, 4, OAK);
    V top = in(&q, 0, .58f, .02f), low = in(&q, 0, .22f, .02f), out = in(&q, .05f, .24f, -.22f);
    tri(top, low, out, sail);
    tri(low, top, out, shade(sail, .84f));
    ball(in(&q, 0, .21f, .1f), .035f, 0x6fc06a);
}
static void bowlRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    box3(0, 0, 1.9f, 2.2f, .95f, .42f, 0xc85a42);
    box3(0, .95f, 1.9f, 2.3f, .08f, .5f, HONEYPINE);
    for (int i = 0; i < 9; i++)
        facing(&(Face){0, 1.48f, 0, -1}, -1.92f + .48f * i, .12f, .012f, .2f, .7f, i % 2 ? 0xffd9a0 : 0xe07a58);
    for (int s = 0; s < 2; s++) { // First bowls below, second bowls above
        ledge(&north, 0, 1.6f + .8f * s, 3.6f, OAK);
        for (int i = 0; i < 12; i++) {
            V m = upon(&north, -3.3f + .6f * i, 1.65f + .8f * s, .16f);
            for (int k = 0; k < 2 + (i * 5 + s) % 3; k++)
                taper(m.x, m.y + .09f * k, m.z, .1f, .2f, .12f, 9, s ? gay[(i + k) % 6] : k % 2 ? LINEN : 0x9fd0d8);
        }
    }
    // What there is. The first bowl, and the second, which is the same
    slab(&north, 4.85f, 1.55f, .03f, .72f, 1.35f, .06f, OAK);
    facing(&north, 4.85f, 1.63f, .095f, .64f, 1.19f, 0x3a4a56);
    for (int s = 0; s < 2; s++) {
        const float u = 4.72f, y = 2.38f - .55f * s;
        for (int i = 0; i < 5; i++) // A chalk bowl
            facing(&north, u, y - .03f * i, .1f, .24f - .03f * i, .032f, i ? 0xc9d6d8 : 0xffe2a4);
        for (int i = 0; i <= s; i++)
            facing(&north, u + .44f + .1f * i, y - .1f, .1f, .025f, .16f, LINEN);
        for (int i = 0; s && i < 5; i++) { // Just better
            const float a = -1 + .5f * i;
            limb(upon(&north, u + .17f * sinf(a), y + .08f + .06f * cosf(a), .1f), upon(&north, u + .32f * sinf(a), y + .1f + .16f * cosf(a), .1f), .013f, .008f, 4, 0xffd25a);
        }
    }
    // The great pot
    for (int k = 0; k < 4; k++) {
        float a = k * PI / 2 + .78f;
        limb((V){4.7f + .5f * sinf(a), 0, 1 + .5f * cosf(a)}, (V){4.7f + .4f * sinf(a), .4f, 1 + .4f * cosf(a)}, .06f, .06f, 5, INKY);
    }
    taper(4.7f, .32f, 1, .42f, .72f, .4f, 13, 0x4a4660);
    taper(4.7f, .72f, 1, .72f, .66f, .42f, 13, 0x565270);
    taper(4.7f, 1.12f, 1, .7f, .7f, .06f, 13, BRASSY);
    taper(4.7f, 1.16f, 1, .6f, .6f, .03f, 13, 0xffe2a4);
    limb((V){4.7f, 3.4f, 1}, (V){4.7f, CEILING_AT, 1}, .3f, .3f, 9, 0x565270);
    taper(4.7f, 2.7f, 1, .95f, .3f, .75f, 9, 0xb76a3d);
    // Tables with everybody's place laid
    for (int k = 0; k < 2; k++) {
        float x = k ? 3.8f : -3.9f, z = k ? -3 : -2;
        table(x, z, .75f, .55f, .74f, HONEYPINE);
        for (int s = -1; s <= 1; s += 2) {
            stool(x + .1f * s, z + .92f * s, .46f, s > 0 ? 0xe85a42 : 0x59b6a6);
            bowl(x + .3f * s, .81f, z + .14f * s, .17f, s > 0 ? 0xffc55e : 0x9fd0d8, 0xffe2a4);
            limb((V){x + .3f * s + .1f, .9f, z + .14f * s}, (V){x + .3f * s + .26f, 1.04f, z + .1f * s}, .015f, .02f, 4, BRASSY);
        }
        taper(x, .81f, z, .07f, .05f, .2f, 7, 0x59b6a6);
        for (int i = 0; i < 3; i++)
            ball((V){x + .06f * (i - 1), 1.08f + .04f * (i % 2), z}, .055f, gay[(i + k) % 6]);
    }
    // Potatoes. A great many potatoes.
    box3(-5.4f, 0, 2.4f, .45f, .8f, 1.25f, OAK);
    for (int i = 0; i < 18; i++)
        ball((V){-5.65f + .22f * (i % 3), .84f + .09f * (i / 9), 1.35f + .38f * (i / 3)}, .13f, i % 4 ? 0xc99a62 : 0xb8845a);
    for (int i = 0; i < 6; i++) { // Onions, on strings
        V m = upon(&west, -.7f + .3f * i, 3.4f, .2f);
        limb((V){m.x, 4.2f, m.z}, m, .012f, .012f, 3, LINEN);
        for (int k = 0; k < 3; k++)
            ball((V){m.x, m.y - .2f * k, m.z}, .1f, i % 2 ? 0xe8b06a : 0xb76a90);
    }
    fish(&west, -2.6f, 2.6f, 2.2f, 0x7fc8d8);
    slab(&west, -2.6f, 2.05f, .03f, .9f, .22f, .04f, OAK);
    pane(&east, -2.4f, 0xe85a42);
    slab(&east, 3.3f, 1.6f, .03f, .62f, 1.1f, .05f, INKY); // Today: chowder. Tomorrow: chowder.
    for (int i = 0; i < 5; i++)
        facing(&east, 3.3f - .06f * (i % 2), 2.5f - .17f * i, .09f, .34f + .08f * (i % 2), .035f, LINEN);
    rug(0, -1, 1.45f, 0xc85a42, 0xffd9a0);
}
void till(float x, float y, float z, int coins) {
    taper(x, y, z, .17f, .17f, .05f, 9, 0x9fd4e0);
    for (int i = 0; i < (coins > 12 ? 12 : coins); i++)
        taper(x + .07f * sinf(i * 2.4f), y + .05f + .028f * i, z + .07f * cosf(i * 2.4f), .08f, .08f, .025f, 7, 0xffc64a);
}
static void bowlScene(const Game *g, float t) {
    int share = tradeShare(&g->p, BOWL_TRADE);
    figure(g, (Guest){0, 3, 1, 1, 3, SMITH_APRON}, (V){0, 0, 2.9f}, PI, 5, 92);
    float a = t * .9f; // It stirs itself, very nearly
    limb((V){4.7f + .3f * sinf(a), 1.18f, 1 + .3f * cosf(a)}, (V){4.7f + .5f * sinf(a), 2.05f, 1 + .5f * cosf(a)}, .06f, .035f, 5, HONEYPINE);
    steam(4.7f, 1.3f, 1, t, .4f);
    for (int i = 0; i < 4; i++) {
        float b = a * .6f + i * 1.6f;
        ball((V){4.7f + .38f * sinf(b), 1.19f, 1 + .38f * cosf(b)}, .07f, i % 2 ? 0xffc55e : 0xf2dcb0);
    }
    int first = nv;
    for (int i = 0; i < 5; i++)
        taper(4.4f + .15f * i, .03f, 1 + .1f * (i % 2), .09f, .01f, .24f + .06f * sinf(t * (5 + i) + i), 5, i % 2 ? 0xffc04a : 0xff8a3a);
    aglow(first);
    glowPool(CHOWDER_HOUSE, 4.2f, -.1f, 1.9f, 120, 0xffa04a);
    // The fleet's in at breakfast. By supper there's one left
    const float minute = localMinute(&g->p);
    const int fleet = minute < 360 ? 1 : (int)clamp(6 - (minute - 360) / 170, 1, 5);
    static const float berth[] = {-1.15f, .95f, -.7f, .5f, -.2f};
    for (int i = 0; i < fleet; i++)
        breadBoat((V){berth[i], 1.03f, 1.86f + .08f * (i % 2)}, .5f + .35f * (i % 3), gay[(i * 2 + 1) % 6]);
    if (share >= 1)
        till(-1.7f, 1.03f, 1.8f, g->p.bowlTill / DAY_TICKS);
    if (share >= 2) { // The second pot, for second bowls
        taper(1.5f, 1.03f, 1.95f, .26f, .34f, .34f, 11, 0xb76a3d);
        taper(1.5f, 1.35f, 1.95f, .3f, .3f, .02f, 11, 0xffe2a4);
        steam(1.5f, 1.45f, 1.95f, t + 2, .2f);
    }
    if (share >= 3) { // Three gulls, looking in from the bench
        Face south = inside(SOUTH_WALL, W, D);
        pane(&south, -3.6f, 0xe85a42);
        for (int i = 0; i < 3; i++) {
            V m = upon(&south, -3.95f + .35f * i, 1.78f, .16f);
            ball((V){m.x, m.y + .12f, m.z}, .13f, 0xffffff);
            ball((V){m.x, m.y + .32f + .02f * sinf(t * 2 + i), m.z}, .08f, 0xffffff);
            limb((V){m.x, m.y + .32f, m.z + .06f}, (V){m.x, m.y + .3f, m.z + .18f}, .03f, .006f, 4, 0xffa65a);
        }
    }
}

// The Right Shell
void teapot(V m, float s, Color c, bool lid) {
    taper(m.x, m.y, m.z, .17f * s, .3f * s, .2f * s, 10, c);
    taper(m.x, m.y + .2f * s, m.z, .3f * s, .16f * s, .2f * s, 10, shade(c, 1.08f));
    limb((V){m.x + .26f * s, m.y + .2f * s, m.z}, (V){m.x + .5f * s, m.y + .4f * s, m.z}, .06f * s, .035f * s, 6, c);
    limb((V){m.x - .26f * s, m.y + .1f * s, m.z}, (V){m.x - .46f * s, m.y + .22f * s, m.z}, .03f * s, .03f * s, 5, c);
    limb((V){m.x - .46f * s, m.y + .22f * s, m.z}, (V){m.x - .22f * s, m.y + .36f * s, m.z}, .03f * s, .03f * s, 5, c);
    if (lid) {
        taper(m.x, m.y + .4f * s, m.z, .17f * s, .08f * s, .06f * s, 9, c);
        ball((V){m.x, m.y + .5f * s, m.z}, .045f * s, BRASSY);
    }
}
static void shellRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    box3(0, 0, 1.9f, 2, .85f, .42f, 0x59b6a6);
    box3(0, .85f, 1.9f, 2.1f, .08f, .5f, LINEN);
    for (int i = 0; i < 7; i++) // Scallops along the front
        taper(-1.8f + .6f * i, .3f, 1.47f, .02f, .24f, .3f, 7, i % 2 ? 0xff9fb4 : 0xfff4e0);
    box3(-5.35f, 0, .4f, .5f, .8f, 2.9f, HONEYPINE); // The good houses, on a long shelf
    box3(-5.35f, .8f, .4f, .56f, .06f, 2.95f, LINEN);
    // Everything else on the books. A pigeonhole each, with a door number.
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 8; c++) {
            float u = -3.15f + .9f * c, y = 1.45f + .78f * r;
            facing(&north, u, y, .03f, .4f, .68f, (r + c) % 2 ? 0x8a6a52 : 0x7a5c48);
            slab(&north, u, y - .06f, 0, .44f, .06f, .34f, HONEYPINE);
            V m = upon(&north, u, y, .2f);
            Color k = gay[(r * 3 + c) % 6];
            switch ((r * 5 + c) % 5) {
            case 0: // A cone
                taper(m.x, m.y, m.z, .2f, .02f, .42f, 8, k);
                break;
            case 1:
                taper(m.x, m.y, m.z, .12f, .19f, .24f, 8, 0xc87a5a);
                break;
            case 2: // A round one
                ball((V){m.x, m.y + .18f, m.z}, .18f, k);
                ball((V){m.x + .1f, m.y + .12f, m.z - .1f}, .1f, LINEN);
                break;
            case 3: // A boot
                taper(m.x, m.y, m.z, .1f, .11f, .36f, 7, k);
                box3(m.x + .1f, m.y, m.z, .12f, .1f, .09f, shade(k, .85f));
                break;
            default:
                teapot(m, .55f, k, false);
            }
        }
    // The smallest house, on its own table, with a garden
    table(5.1f, -2.6f, .6f, 1.05f, .8f, HONEYPINE);
    box3(5.1f, .87f, -2.6f, .55f, .04f, 1, 0x8fc06a);
    box3(5.2f, .91f, -2.6f, .24f, .34f, .3f, 0xfff0d2);
    for (int k = -1; k <= 1; k += 2)
        quad((V){4.9f, 1.23f, -2.6f + .36f * k}, (V){5.5f, 1.23f, -2.6f + .36f * k}, (V){5.5f, 1.52f, -2.6f}, (V){4.9f, 1.52f, -2.6f}, k > 0 ? 0xe85a42 : 0xc84a38);
    facing(&(Face){4.96f, -2.6f, -1, 0}, 0, .92f, .012f, .07f, .2f, 0x267276);
    for (int i = 0; i < 8; i++)
        ball((V){4.72f, .96f, -3.45f + .24f * i}, .05f, gay[i % 6]);
    // A sofa for customers, who are very small, and one for the people who carry them
    box3(4.8f, 0, 2.6f, .85f, .36f, .75f, 0xe07a98);
    box3(4.8f, .36f, 2.55f, .8f, .14f, .6f, 0xffb4c4);
    box3(4.8f, .36f, 3.28f, .9f, .75f, .12f, 0xe07a98);
    for (int k = -1; k <= 1; k += 2)
        box3(4.8f + .85f * k, .1f, 2.6f, .13f, .62f, .72f, 0xd06a88);
    ball((V){4.4f, .66f, 2.95f}, .19f, 0x59b6a6);
    pane(&east, -.1f, 0x59b6a6);
    for (int i = 0; i < 5; i++) { // Floor plans
        slab(&west, -3.9f + .02f * i, 1.4f + .64f * (i % 3), .02f, .36f, .5f, .03f, i % 2 ? LINEN : 0xd6ecf4);
        archBand(&west, -3.9f + .02f * i, 1.6f + .64f * (i % 3), .06f, .12f, .03f, false, 0x3f6f96);
    }
    rug(.4f, -1.1f, 1.45f, 0xff9fb4, 0xfff4e0);
}
static void shellScene(const Game *g, float t) {
    bool done = g->p.calls & CRABS_DONE;
    int step = done ? CRABS : g->call.step;
    static const Color coat[CRABS + 1] = {0xb87a5a, 0xd96a98, 0xff8a5a, 0xffa65a};
    figure(g, (Guest){5, 0, 5, 5, 2, BEACH_COAT}, (V){0, 0, 2.9f}, PI, 5, 93);
    float x = -5.2f, y = .87f;
    teapot((V){x, y, -1.6f}, 1.1f, 0x8a5a3c, true);
    taper(x, y, .4f, .27f, .27f, .06f, 11, 0xbfe4ea); // The jam jar: a base, a rim and nothing in between
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4;
        limb((V){x + .27f * sinf(a), y, .4f + .27f * cosf(a)}, (V){x + .27f * sinf(a), y + .55f, .4f + .27f * cosf(a)}, .013f, .013f, 3, 0xd6f0f4);
    }
    taper(x, y + .52f, .4f, .28f, .28f, .07f, 11, 0xe8f8fa);
    box3(x, y, 2.4f, .26f, .15f, .34f, 0xc4574a); // The mitten
    ball((V){x, y + .1f, 2.72f}, .22f, 0xc4574a);
    ball((V){x + .22f, y + .1f, 2.12f}, .13f, 0xd96a5a);
    box3(x, y, 2.02f, .28f, .19f, .07f, LINEN);
    if (step > 1)
        crab((V){x, y + .08f, .4f}, .9f, coat[1], t);
    if (step > 2) {
        crab((V){x + .4f, y, 2.62f}, .6f, coat[2], t);
        crab((V){x + .38f, y, 2.2f}, .6f, coat[3], t + 2);
    }
    // Whoever's next, on the counter, with a suitcase
    if (step < CRABS) {
        crab((V){-.9f, .93f, 1.65f}, step == 2 ? .85f : 1.15f, coat[step], t);
        if (step == 2)
            crab((V){-.35f, .93f, 1.65f}, .85f, coat[3], t + 1);
        box3(-1.4f, .93f, 1.7f, .13f, .16f, .08f, OAK);
        limb((V){-1.45f, 1.1f, 1.7f}, (V){-1.35f, 1.1f, 1.7f}, .02f, .02f, 4, BRASSY);
    }
    for (int i = 0; i < 4; i++) { // The queue
        float shuffle = .03f * sinf(t * 2 + i);
        crab((V){.5f + .4f * i, .93f, 1.95f + shuffle}, .6f, gay[(i + 1) % 6], t + i);
    }
}

// The Dry Room, which isn't
static void dryRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    table(2.6f, -.6f, .85f, .65f, .78f, HONEYPINE); // Everything goes up on this
    box3(2.6f, 0, -3.75f, .36f, .14f, .36f, OAK); // Things wait on boxes in here
    box3(0, 0, 3.75f, .42f, .16f, .34f, 0x3f6f96);
    // A dresser on legs, and the legs are on bricks
    for (int k = 0; k < 4; k++)
        box3(-5.1f + (k & 1 ? .5f : -.5f), 0, 3.3f + (k & 2 ? .95f : -.95f), .16f, .42f, .16f, 0xb8604a);
    box3(-5.2f, .42f, 3.3f, .6f, .8f, 1.15f, 0x3f6f96);
    for (int s = 0; s < 2; s++) {
        box3(-5.4f, 1.62f + .55f * s, 3.3f, .4f, .05f, 1.15f, 0x5f8fb6);
        for (int i = 0; i < 5; i++) {
            V m = {-5.42f, 1.67f + .55f * s, 2.4f + .45f * i};
            limb((V){m.x - .06f, m.y + .2f, m.z}, (V){m.x + .02f, m.y + .19f, m.z}, .19f, .19f, 10, i % 2 ? LINEN : 0x9fc8e0);
        }
    }
    for (int k = -1; k <= 1; k += 2)
        box3(-5.4f, 1.22f, 3.3f + 1.12f * k, .38f, 1.55f, .05f, 0x3f6f96);
    // The tide has been here
    for (int side = 0; side < 3; side++) {
        const Face *f = side == 0 ? &north : side == 1 ? &west : &east;
        float half = side ? D : W;
        for (int i = 0; i < 9; i++)
            facing(f, -half + (2 * i + 1) * half / 9, .5f + .05f * (i % 3), .13f, half / 9, .05f, 0xe4f4f2);
    }
    for (int i = 0; i < 7; i++) { // The marks: knees, knees, hat
        float y = i == 4 ? 2.5f : 1.3f + .13f * (i % 4);
        slab(&east, -2.4f + .4f * i, y, .02f, .15f, .035f, .03f, i == 4 ? 0xe85a42 : 0x3f6f96);
        facing(&east, -2.4f + .4f * i, y + .07f, .03f, .1f, .08f, LINEN);
    }
    fish(&east, 1.4f, 3.1f, 1.5f, 0xffa65a);
    // A bed that has given up and become a raft
    for (int i = 0; i < 4; i++)
        limb((V){4 + .4f * i, .16f, .95f}, (V){4 + .4f * i, .16f, 2.25f}, .16f, .16f, 7, OAK);
    box3(4.6f, .3f, 1.6f, .78f, .14f, .62f, LINEN);
    limb((V){5.3f, .3f, 2.1f}, (V){5.3f, 2.1f, 2.1f}, .04f, .035f, 5, OAK);
    tri((V){5.3f, 2.05f, 2.1f}, (V){5.3f, 1, 2.1f}, (V){4.5f, 1.1f, 2.1f}, 0xffc55e);
    tri((V){5.3f, 2.05f, 2.09f}, (V){4.5f, 1.1f, 2.09f}, (V){5.3f, 1, 2.09f}, 0xe8ae4a);
    // Umbrella stand, with one umbrella and four snorkels
    taper(-4.8f, 0, -2.2f, .3f, .36f, .6f, 9, 0x5f8fb6);
    for (int i = 0; i < 5; i++) {
        float a = i * 1.25f;
        V top = {-4.8f + .34f * sinf(a), 1.05f + .1f * (i % 2), -2.2f + .34f * cosf(a)};
        limb((V){-4.8f, .3f, -2.2f}, top, .035f, .035f, 5, gay[i]);
        limb(top, (V){top.x + .14f, top.y - .04f, top.z}, .035f, .045f, 5, i ? INKY : BRASSY);
    }
    pane(&north, -2.4f, 0x3f6f96);
    painting(&north, 3.6f, 2.2f, .7f, .85f, 3, OAK);
    for (int i = 0; i < 5; i++) // Socks, drying
        slab(&west, -1.7f + .5f * i, 2.6f, .12f, .1f, .42f, .05f, gay[i]);
    slab(&west, -.7f, 3.02f, .12f, 1.35f, .02f, .02f, LINEN);
}
void chair(V m, Color c) {
    legs(m.x, m.z, .24f, .24f, .001f, c);
    for (int k = 0; k < 4; k++)
        box3(m.x + (k & 1 ? .24f : -.24f), m.y, m.z + (k & 2 ? .24f : -.24f), .035f, .42f, .035f, c);
    box3(m.x, m.y + .42f, m.z, .28f, .05f, .28f, c);
    for (int k = -1; k <= 1; k++)
        box3(m.x + .22f * k, m.y + .47f, m.z + .25f, .035f, .55f, .025f, c);
    box3(m.x, m.y + .92f, m.z + .25f, .28f, .12f, .035f, shade(c, 1.1f));
}
static void dryScene(const Game *g, float t) {
    bool done = g->p.calls & TIDE_DONE;
    int step = drySteps(g);
    figure(g, (Guest){7, 1, 2, 4, 4, FERRY_COAT}, (V){-3.4f, 0, 2.1f}, PI - .4f, 5, 94);
    V up = {2.6f, .85f, -.6f};
    chair(step > 0 ? up : (V){2.6f, .14f, -3.75f}, 0xe85a42);
    V soft = step > 1 ? (V){up.x, up.y + .47f, up.z} : (V){4.6f, .44f, 1.6f};
    taper(soft.x, soft.y, soft.z, .24f, .293f, .054f, 10, 0xec8945);
    taper(soft.x, soft.y + .054f, soft.z, .296f, .296f, .018f, 10, 0x247686);
    taper(soft.x, soft.y + .072f, soft.z, .292f, .24f, .048f, 10, 0xffbd67);
    taper(soft.x, soft.y + .12f, soft.z, .047f, .04f, .01f, 7, 0x247686);
    V cat = step > 2 ? (V){soft.x, soft.y + .12f, soft.z} : (V){0, .17f, 3.75f};
    kitten(cat, step > 2 ? -1.8f : step == 2 ? 2.65f : PI, 5, t, step > 2);
    // Little dry squares where the legs used to stand, and the last
    // two paw prints on the box Ebb no longer needs to move.
    if (step)
        for (int i = 0; i < 4; i++)
            box3(2.6f + (i & 1 ? .24f : -.24f), .14f, -3.75f + (i & 2 ? .24f : -.24f), .05f, .005f, .05f, HONEYPINE);
    if (done)
        for (int i = -1; i <= 1; i += 2) {
            float x = .125f * i, z = 3.75f - .07f * i;
            taper(x, .161f, z, .073f, .073f, .004f, 6, 0xa3dbe6);
            for (int k = -1; k <= 1; k++)
                taper(x + .068f * k, .161f, z - .10f + .025f * k * k, .029f, .029f, .004f, 5, 0xa3dbe6);
        }
    // The tide. Before four it's only a puddle with plans.
    float w = done || step > 2 ? 5.6f : 1.1f, d = done || step > 2 ? 4.2f : .8f;
    for (int i = 0; i < 5; i++) {
        float r = (1 - .19f * i), y = .02f + .006f * i + .004f * sinf(t * 1.4f + i);
        if (!done && step < LIFTS && i > 2)
            break;
        V was = {0, y, .3f + d * r}, mid = {0, y, .3f};
        for (int k = 1; k <= 16; k++) { // A wobbly edge, the way water has
            float a = k * PI / 8, wob = 1 + .07f * sinf(a * 3 + i + t * .6f);
            V to = {fmaxf(-5.8f, fminf(5.8f, w * r * wob * sinf(a) * 1.12f)), y, .3f + fmaxf(-4.9f, fminf(4.3f, d * r * wob * cosf(a) * 1.12f))};
            tri(mid, was, to, i % 2 ? 0x8fd4e0 : 0x6fbcd2);
            was = to;
        }
    }
    if (done)
        for (int i = 0; i < 3; i++) { // He was very polite about it
            float a = t * .35f + i * 2.1f;
            V m = {2.9f * sinf(a) * (i == 1 ? 1 : .6f) - .8f, .06f, -.6f + 1.9f * cosf(a)};
            limb(m, (V){m.x + .3f * cosf(a), .06f, m.z - .3f * sinf(a)}, .02f, .09f, 5, gay[i]);
        }
}

// The Upside-Down Bakery
static void bakeryRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    float top = CEILING_AT - .32f;
    box3(0, 0, 1.9f, 2.4f, .95f, .42f, 0xa8683c);
    box3(0, .95f, 1.9f, 2.5f, .08f, .5f, HONEYPINE);
    for (int i = 0; i < 8; i++) { // Buns that agreed to come down
        float x = -.2f + .3f * i;
        ball((V){x, 1.14f, 1.75f + .16f * (i % 2)}, .12f, i % 3 ? 0xe0a458 : 0xc98646);
        ball((V){x, 1.05f, 1.75f + .16f * (i % 2)}, .06f, 0xfff0d2);
    }
    // Shelves the wrong way up. The bread is quite happy.
    for (int s = 0; s < 2; s++) {
        slab(&north, 0, 3.75f - 1.15f * s, 0, 4.2f, .06f, .42f, OAK);
        for (int i = 0; i < 11; i++) {
            V m = upon(&north, -3.8f + .76f * i, 3.74f - 1.15f * s, .22f);
            if ((i + s) % 3 == 0) {
                limb((V){m.x - .24f, m.y - .13f, m.z}, (V){m.x + .24f, m.y - .13f, m.z}, .1f, .1f, 7, 0xd99a52);
            } else if ((i + s) % 3 == 1) {
                taper(m.x, m.y - .24f, m.z, .06f, .17f, .24f, 9, 0xc98646);
                ball((V){m.x, m.y - .28f, m.z}, .07f, 0xff7f9a);
            } else
                box3(m.x, m.y - .22f, m.z, .16f, .22f, .13f, 0xb87a3e);
        }
    }
    // A table and two chairs, properly set, on the ceiling
    box3(-2.5f, top - .82f, 1.2f, .8f, .07f, .6f, HONEYPINE);
    for (int k = 0; k < 4; k++)
        box3(-2.5f + (k & 1 ? .7f : -.7f), top - .76f, 1.2f + (k & 2 ? .5f : -.5f), .05f, .78f, .05f, OAKDARK);
    taper(-2.8f, top - .98f, 1.2f, .1f, .07f, .16f, 8, 0x59b6a6);
    taper(-2.2f, top - .9f, 1.3f, .08f, .2f, .08f, 9, LINEN);
    for (int k = -1; k <= 1; k += 2) {
        float x = -2.5f + 1.2f * k;
        box3(x, top - .5f, 1.2f, .25f, .05f, .25f, 0xe85a42);
        for (int i = 0; i < 4; i++)
            box3(x + (i & 1 ? .2f : -.2f), top - .45f, 1.2f + (i & 2 ? .2f : -.2f), .03f, .46f, .03f, 0xe85a42);
        box3(x + .22f * k, top - 1, 1.2f, .03f, .5f, .24f, 0xe85a42);
    }
    taper(-2.5f, top - .02f, 1.2f, 1, 1, .02f, 14, 0x5f7f4a); // And its rug
    taper(-2.5f, top - .03f, 1.2f, .7f, .7f, .02f, 14, 0xffd25a);
    // The dough table
    table(-5.1f, 1.4f, .65f, 1.25f, .85f, LINEN);
    ball((V){-5, 1.08f, 1.2f}, .3f, 0xfff0d2);
    limb((V){-5.3f, 1, 2.1f}, (V){-4.8f, 1, 2.3f}, .07f, .07f, 7, HONEYPINE);
    for (int i = 0; i < 5; i++)
        taper(-5.2f + .14f * (i % 2), .92f, .4f + .1f * i, .05f, .05f, .02f, 6, 0xffffff);
    // Flour sacks, for landing on
    for (int i = 0; i < 5; i++) {
        float x = 4 + .62f * (i % 3), z = -3.1f + .62f * (i / 3), y = i == 4 ? .5f : 0;
        taper(x, y, z, .27f, .33f, .25f, 8, 0xf2e2c4);
        taper(x, y + .25f, z, .33f, .16f, .27f, 8, 0xe6d2ae);
        taper(x, y + .5f, z, .08f, .15f, .1f, 6, 0xf2e2c4);
    }
    // The oven, up a wall, with its door at the top
    box3(5.35f, 0, 2.6f, .6f, 2.6f, 1.05f, 0xb8604a);
    for (int i = 0; i < 10; i++)
        facing(&(Face){4.75f, 2.6f, -1, 0}, -.78f + .52f * (i % 4) + .13f * (i / 4 % 2), .2f + .28f * (i / 4), .012f, .2f, .16f, i % 2 ? 0xc8705a : 0xa85440);
    box3(5.35f, 2.6f, 2.6f, .66f, .1f, 1.12f, BRASSY);
    limb((V){5.35f, 2.7f, 2.6f}, (V){5.35f, CEILING_AT, 2.6f}, .3f, .26f, 9, 0x4a4660);
    pane(&west, -2.6f, 0xffc55e);
    painting(&east, -1.2f, 2, .62f, .8f, 4, OAK); // Hung the way she likes it
    ledge(&east, -3.6f, 2.1f, 1.1f, OAK);
    for (int i = 0; i < 4; i++)
        jar(upon(&east, -4.4f + .5f * i, 2.15f, .15f), .14f, .26f, gay[i]);
    rug(0, -1.2f, 1.4f, 0xa8683c, 0xfff2d4);
}
static void bakeryScene(const Game *g, float t) {
    int share = tradeShare(&g->p, BAKERY_TRADE);
    figure(g, (Guest){4, 2, 6, 3, 1, SMITH_APRON}, (V){0, 0, 2.9f}, PI, 5, 95);
    int first = nv;
    facing(&(Face){4.75f, 2.6f, -1, 0}, 0, 1.55f, .05f, .5f, .62f, shade(0xff9a3c, .95f + .08f * sinf(t * 6)));
    aglow(first);
    glowPool(TOP_BAKERY, 3.9f, 2.6f, 1.8f, 120, 0xffa04a);
    float high = share >= 2 ? 3.1f : 1.7f; // The ladder
    for (int k = -1; k <= 1; k += 2)
        limb((V){3.85f, 0, 2.6f + .24f * k}, (V){4.68f, high, 2.6f + .2f * k}, .04f, .04f, 5, HONEYPINE);
    for (int i = 1; i < (int)(high / .34f); i++) {
        float s = i * .34f / high;
        limb((V){3.85f + .83f * s, i * .34f, 2.36f + .04f * s}, (V){3.85f + .83f * s, i * .34f, 2.84f - .04f * s}, .03f, .03f, 4, OAK);
    }
    if (share >= 1)
        till(-1.9f, 1.03f, 1.8f, g->p.bakeryTill / DAY_TICKS);
    if (share >= 3) { // Down go the buns
        float y = 2 + .7f * sinf(t * .7f);
        limb((V){-4, CEILING_AT, -.9f}, (V){-4, y + .5f, -.9f}, .02f, .02f, 4, LINEN);
        taper(-4, y, -.9f, .2f, .32f, .28f, 9, 0xd9b67a);
        for (int i = 0; i < 4; i++)
            ball((V){-4 + .12f * sinf(i * 1.6f), y + .3f, -.9f + .12f * cosf(i * 1.6f)}, .1f, 0xe0a458);
    }
    // Whose idea the acorn loaf was
    float hop = fmaxf(0, sinf(t * 1.7f)) * .1f;
    Stand q = {{-2.1f, 1.03f + hop, 2.05f}, sinf(PI), cosf(PI), .55f, 1};
    part(&q, (V){0, .1f, 0}, (V){0, .36f, .04f}, .14f, .1f, 7, 0xc8703a);
    part(&q, (V){0, .4f, .06f}, (V){0, .55f, .1f}, .12f, .09f, 7, 0xd8814a);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.07f * k, .52f, .06f}, (V){.09f * k, .66f, .05f}, .035f, .005f, 4, 0xc8703a);
        part(&q, (V){.055f * k, .47f, .16f}, (V){.055f * k, .47f, .18f}, .02f, .018f, 4, INKY);
    }
    V was = {0, .1f, -.14f};
    for (int i = 1; i < 5; i++) {
        V to = {.02f * sinf(t * 2 + i), .1f + .14f * i, -.16f - .05f * (i < 3 ? i : 5 - i)};
        part(&q, was, to, .08f + .02f * i, .1f + .02f * i, 6, i % 2 ? 0xd8814a : 0xc8703a);
        was = to;
    }
}

// The Echo Office
static const Color hole[ECHOES] = {0xe0a458, 0x5f93d8, 0xb8a4c8};
static void trumpet(V mouth, V back, float r, Color c) {
    V mid = {(mouth.x + back.x) * .5f, (mouth.y + back.y) * .5f, (mouth.z + back.z) * .5f};
    limb(back, mid, r * .22f, r * .34f, 9, c);
    limb(mid, mouth, r * .34f, r, 11, shade(c, 1.08f));
    V lip = {mouth.x + (mouth.x - back.x) * .02f, mouth.y + (mouth.y - back.y) * .02f, mouth.z + (mouth.z - back.z) * .02f};
    limb(mouth, lip, r * .82f, r * .82f, 11, shade(c, .45f));
}
static void echoRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    box3(0, 0, 1.45f, 1.5f, .95f, .38f, 0x6b4f8c);
    box3(0, .95f, 1.45f, 1.6f, .07f, .45f, HONEYPINE);
    for (int i = 0; i < 5; i++)
        facing(&(Face){0, 1.07f, 0, -1}, -1.16f + .58f * i, .14f, .012f, .23f, .66f, i % 2 ? 0x8468a6 : 0x7a5e9c);
    // Three holes, and the pipes that go with them
    for (int k = 0; k < ECHOES; k++) {
        float x = -2.2f + 2.2f * k;
        for (int i = 0; i < 12; i++) {
            float a = i * PI / 6, b = a + PI / 6;
            limb((V){x + .46f * sinf(a), 1.5f + .46f * cosf(a), 4.72f}, (V){x + .46f * sinf(b), 1.5f + .46f * cosf(b), 4.72f}, .09f, .09f, 5, BRASSY);
        }
        limb((V){x, 1.5f, 4.9f}, (V){x, 1.5f, 4.82f}, .42f, .42f, 12, INKY);
        limb((V){x, 1.96f, 4.8f}, (V){x, 3.3f + .3f * k, 4.8f}, .13f, .13f, 8, hole[k]);
        limb((V){x, 3.3f + .3f * k, 4.8f}, (V){x + (k == 1 ? 1.4f : 2.4f * (k - 1) + 1), 3.3f + .3f * k, 4.8f}, .13f, .13f, 8, hole[k]);
        slab(&north, -x, .72f, .1f, .6f, .24f, .05f, hole[k]);
    }
    // What's painted under each: a cow, a bucket and a mountain
    box3(-2.2f, .8f, 4.7f, .2f, .1f, .03f, LINEN);
    box3(-2.02f, .86f, 4.7f, .06f, .08f, .035f, LINEN);
    taper(0, .77f, 4.68f, .07f, .11f, .15f, 7, 0x9fc8e0);
    taper(2.2f, .77f, 4.68f, .2f, .01f, .17f, 4, LINEN);
    // Shelf for the jars
    box3(-5.45f, 0, 0, .45f, .8f, 2.75f, 0x6b4f8c);
    box3(-5.42f, .8f, 0, .5f, .06f, 2.8f, HONEYPINE);
    for (int s = 0; s < 2; s++) {
        ledge(&west, 0, 2.1f + .8f * s, 2.8f, OAK);
        for (int i = 0; i < 10; i++) {
            V m = upon(&west, -2.5f + .55f * i, 2.15f + .8f * s, .16f);
            jar(m, .15f, .3f + .08f * ((i + s) % 3), i % 4 == 1 ? 0xcfe8ee : gay[(i * 2 + s) % 6]);
        }
    }
    // The big horn
    table(5.2f, .4f, .6f, .6f, .75f, HONEYPINE);
    limb((V){5.2f, .82f, .4f}, (V){5.2f, 1.1f, .4f}, .1f, .08f, 7, OAK);
    trumpet((V){4.55f, 1.55f, .1f}, (V){5.6f, 1.15f, .65f}, .55f, BRASSY);
    // An armchair with very big ears
    box3(4.8f, .1f, -3.2f, .55f, .34f, .5f, 0xb76a90);
    box3(4.8f, .44f, -3.2f, .45f, .13f, .42f, 0xd99cb8);
    box3(4.8f, .3f, -3.72f, .58f, 1.15f, .12f, 0xb76a90);
    for (int k = -1; k <= 1; k += 2) {
        box3(4.8f + .55f * k, .1f, -3.2f, .1f, .55f, .5f, 0xa85a80);
        trumpet((V){4.8f + .95f * k, 1.7f, -3.35f}, (V){4.8f + .4f * k, 1.3f, -3.68f}, .3f, 0xe8b86a);
    }
    pane(&east, 2.9f, 0xd99cf0);
    for (int i = 0; i < 7; i++) { // Notes, going round
        float u = -3.8f + .5f * i, y = 2.6f + .3f * sinf(i * 1.1f);
        facing(&east, u, y, .02f, .1f, .13f, INKY);
        facing(&east, u + .08f, y + .13f, .02f, .018f, .4f, INKY);
    }
    rug(0, -1.6f, 1.5f, 0x6b4f8c, 0xe8b86a);
}
static void echoScene(const Game *g, float t) {
    bool done = g->p.calls & ECHOES_DONE;
    figure(g, (Guest){2, 3, 0, 0, 2, NIGHTCOAT}, (V){0, 0, 2.35f}, PI, 5, 96);
    for (int k = 0; k < ECHOES; k++) {
        bool filed = done || g->call.filed >> k & 1, held = g->call.jar == k + 1;
        V m = {-5.35f, .87f, -1.8f + 1.8f * k};
        taper(m.x, m.y, m.z, .24f, .24f, .06f, 10, 0xcfe8ee);
        for (int i = 0; i < 6; i++) {
            float a = i * PI / 3;
            limb((V){m.x + .24f * sinf(a), m.y, m.z + .24f * cosf(a)}, (V){m.x + .24f * sinf(a), m.y + .55f, m.z + .24f * cosf(a)}, .014f, .014f, 3, 0xe4f6f8);
        }
        taper(m.x, m.y + .55f, m.z, .2f, .22f, .08f, 10, BRASSY);
        if (!filed && !held) // It goes round and round in there
            for (int i = 0; i < 3; i++) {
                float a = t * (2.2f - .4f * i) + i * 2 + k;
                ball((V){m.x + .1f * sinf(a), m.y + .14f + .13f * i, m.z + .1f * cosf(a)}, .06f, shade(gay[(k * 2 + i) % 6], 1.05f));
            }
        if (filed) {
            int first = nv;
            limb((V){-2.2f + 2.2f * k, 1.5f, 4.81f}, (V){-2.2f + 2.2f * k, 1.5f, 4.8f}, .3f + .05f * sinf(t * 2 + k), .3f + .05f * sinf(t * 2 + k), 12, 0xffe2a0);
            aglow(first);
        }
        if (held) // Under your arm, more or less: on the end of the desk
            for (int i = 0; i < 3; i++)
                ball((V){-1.2f + .1f * sinf(t * 3 + i * 2), 1.16f + .12f * i, 1.4f}, .06f, gay[(k * 2 + i) % 6]);
    }
}

// Twill's Ropes
static const Color bellRope[SMALL_BELLS] = {0xe85a42, 0xffc55e, 0x6fc06a, 0x5f93d8};
static void ropeRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    // A beam with four bells on it
    limb((V){-2.9f, 3.9f, 4.6f}, (V){2.9f, 3.9f, 4.6f}, .12f, .12f, 7, OAK);
    for (int k = -1; k <= 1; k += 2)
        limb((V){2.9f * k, 0, 4.7f}, (V){2.9f * k, 3.95f, 4.6f}, .12f, .1f, 7, OAK);
    for (int k = 0; k < SUPPER_NOTES; k++) { // The tune, painted up for people who forget
        static const int tune[SUPPER_NOTES] = {0, 1, 2, 1, 3};
        ball((V){-1.2f + .6f * k, 1.45f + .16f * tune[k], 4.86f}, .13f, bellRope[tune[k]]);
    }
    for (int i = 0; i < 4; i++)
        facing(&north, 0, 1.4f + .2f * i, .02f, 1.75f, .02f, OAKDARK);
    // Rope of every thickness
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < 4; i++)
            hung(&west, -.1f + .95f * i, 1.7f + 1.25f * s, .38f + .06f * (i % 2), gay[(i * 2 + s) % 6]);
    for (int i = 0; i < 3; i++) { // Drums of it
        float z = 1.2f + i;
        limb((V){4.75f, .55f, z}, (V){5.75f, .55f, z}, .36f, .36f, 11, gay[(i + 1) % 6]);
        for (int k = 0; k < 2; k++)
            limb((V){4.7f + k, .55f, z}, (V){4.78f + k, .55f, z}, .52f, .52f, 12, HONEYPINE);
    }
    ledge(&east, 2.2f, 1.9f, 1.6f, OAK);
    for (int i = 0; i < 6; i++) {
        V m = upon(&east, .9f + .52f * i, 1.95f, .15f);
        limb((V){m.x, m.y + .3f, m.z}, (V){m.x, m.y + .02f, m.z}, .05f, .14f, 8, i % 2 ? BRASSY : 0xb76a3d);
    }
    // The bench where they're twisted
    box3(-5.2f, 0, -2, .5f, .75f, 1.35f, 0x5f7f4a);
    box3(-5.2f, .75f, -2, .58f, .07f, 1.42f, HONEYPINE);
    cogwheel((V){-5.1f, 1.35f, -3.1f}, .42f, 12, .2f, BRASSY);
    for (int i = 0; i < 3; i++)
        limb((V){-5.1f, 1.35f + .12f * (i - 1), -3}, (V){-5.1f, .95f, -.8f}, .035f, .035f, 4, gay[i]);
    coil((V){-5, .05f, 3.4f}, .6f, 7, 0xd9b67a);
    coil((V){-5, .68f, 3.4f}, .42f, 4, 0x6fc06a);
    // The knot board. The last one has no name.
    slab(&east, -2.6f, 1.5f, .02f, 1.2f, 1.5f, .06f, OAK);
    for (int i = 0; i < 6; i++) {
        float u = -3.4f + .8f * (i % 3), y = 1.95f + .68f * (i / 3);
        for (int k = 0; k < 6; k++) {
            float a = k * 1.05f + i, b = a + 1.6f + .3f * i;
            limb(upon(&east, u + .2f * sinf(a), y + .2f * cosf(a), .13f), upon(&east, u + .2f * sinf(b), y + .2f * cosf(b), .13f), .03f, .03f, 4, gay[i]);
        }
    }
    pane(&north, -4.4f, 0x6fc06a);
    pane(&north, 4.4f, 0x6fc06a);
    rug(.6f, -1.2f, 1.5f, 0x5f7f4a, 0xffd25a);
}
static void ropeScene(const Game *g, float t) {
    figure(g, (Guest){0, 1, 4, 2, 0, LAMP_CAPE}, (V){-3.6f, 0, 1.1f}, PI - .5f, 5, 97);
    for (int k = 0; k < SMALL_BELLS; k++) {
        bool now = g->call.played == k + 1;
        float x = -2.1f + 1.4f * k, sway = now ? .16f * sinf(t * 9) : .015f * sinf(t + k), r = .3f - .035f * k;
        limb((V){x, 3.85f, 4.6f}, (V){x + sway, 3.45f - .02f * k, 4.6f}, .05f, r * .6f, 9, BRASSY);
        limb((V){x + sway, 3.45f, 4.6f}, (V){x + sway * 1.5f, 3.15f, 4.6f}, r * .6f, r, 10, 0xffd66e);
        limb((V){x + sway, 3.2f, 4.6f}, (V){x + sway * .4f, 1.25f, 4.5f}, .035f, .035f, 5, bellRope[k]);
        limb((V){x + sway * .4f, 1.45f, 4.5f}, (V){x + sway * .4f, 1.05f, 4.5f}, .07f, .1f, 7, shade(bellRope[k], .9f));
    }
    // The longest one, which is for swinging on
    float s = .25f * sinf(t * .9f);
    limb((V){4, CEILING_AT, -2.4f}, (V){4 + s, .9f, -2.4f}, .05f, .05f, 5, 0xd9b67a);
    ball((V){4 + s, .8f, -2.4f}, .15f, 0xd9b67a);
}

// Outside. A mat to wipe your feet on, a lamp that's always lit, and a sign
// with a picture, for people who are still learning to read.
V off(const Wall *w, float u, float y, float d) {
    return (V){w->at.x + u * w->c + d * w->s, w->at.y + y, w->at.z - u * w->s + d * w->c};
}
void panel4(const Wall *w, float u, float y, float d, float wide, float high, Color c) {
    quad(off(w, u - wide, y, d), off(w, u + wide, y, d), off(w, u + wide, y + high, d), off(w, u - wide, y + high, d), c);
}
static void signPicture(const Wall *w, int call, float u, float y, float d) {
#define P(a, b) off(w, u + 1.3f * (a), y + 1.3f * (b), d)
    switch (call) {
    case TANGLE:
        for (int k = 0; k < 3; k++)
            for (int i = 0; i < 6; i++)
                limb(P(.14f * (k - 1) + .13f * sinf(i * 1.05f), .13f * cosf(i * 1.05f)), P(.14f * (k - 1) + .13f * sinf(i * 1.05f + 1.05f), .13f * cosf(i * 1.05f + 1.05f)), .026f, .026f, 4, ropeColor[k]);
        break;
    case SECOND_BOWL: // Two of them
        for (int k = 0; k < 2; k++) {
            quad(P(-.1f, -.2f + .22f * k), P(.1f, -.2f + .22f * k), P(.2f, -.02f + .22f * k), P(-.2f, -.02f + .22f * k), k ? 0xffc55e : 0x9fd0d8);
            limb(P(-.22f, -.02f + .22f * k), P(.22f, -.02f + .22f * k), .018f, .018f, 4, LINEN);
        }
        break;
    case RIGHT_SHELL:
        for (int k = 0; k < 5; k++) {
            float a = -.9f + .45f * k, b = a + .45f;
            tri(P(0, -.18f), P(.3f * sinf(a - .2f), -.18f + .38f * cosf(a - .2f)), P(.3f * sinf(b - .2f), -.18f + .38f * cosf(b - .2f)), k % 2 ? 0xfff4e0 : 0xff9fb4);
        }
        break;
    case DRY_ROOM: // An umbrella
        for (int k = 0; k < 4; k++)
            tri(P(0, .2f), P(-.26f + .13f * k, 0), P(-.13f + .13f * k, 0), k % 2 ? 0xffc55e : 0x9fc8e0);
        limb(P(0, 0), P(0, -.2f), .018f, .018f, 4, LINEN);
        limb(P(0, -.2f), P(.09f, -.16f), .018f, .018f, 4, LINEN);
        break;
    case UPSIDE_BAKERY: // A bun, the wrong way up
        quad(P(-.13f, -.18f), P(.13f, -.18f), P(.24f, .02f), P(-.24f, .02f), 0xe0a458);
        panel4(w, u, y + .026f, d, .31f, .12f, 0xfff0d2);
        break;
    case ECHO_OFFICE:
        for (int k = 0; k < 3; k++)
            for (int i = 0; i < 4; i++) {
                float r = .1f + .09f * k, a = .5f + .52f * i;
                limb(P(-.16f + r * sinf(a), -.02f + r * cosf(a)), P(-.16f + r * sinf(a + .52f), -.02f + r * cosf(a + .52f)), .02f, .02f, 4, 0xffd66e);
            }
        break;
    default: // A bell on a rope
        limb(P(0, .24f), P(0, .06f), .025f, .025f, 4, 0xe85a42);
        quad(P(-.2f, -.16f), P(.2f, -.16f), P(.08f, .1f), P(-.08f, .1f), 0xffd66e);
    }
#undef P
}
static Wall shopFace(int call) {
    const Site *site = sites + CALL_DOOR + call;
    float turn = callFacing(call), back = .7f;
    bool tree = call >= SALT_CALLS;
    if (!tree)
        for (int i = 0; i < nTideHouses; i++)
            if (dist(tideHouses[i].x - site->x, tideHouses[i].z - site->z) < tideHouses[i].w + 2.5f)
                back = fabsf(tideHouses[i].x - site->x) - tideHouses[i].w;
    Wall w = {{site->x - back * sinf(turn), 0, site->z - back * cosf(turn)}, sinf(turn), cosf(turn)};
    w.at.y = tree ? countryGround(BELLBOUGH, site->x, site->z) : ground(site->x, site->z);
    return w;
}

// On the other side of the window. Keep these off the walking surface
// and out of the cached streets. Use the same shares as the indoor counter.
static void chowderBench(const Wall *w, float t, const ShopWork *work) {
    const float u = 2, y = .86f;
    V seat = off(w, u, y, .25f);
    box3(seat.x, seat.y, seat.z, .23f, .12f, 1.03f, 0xb45736);
    box3(seat.x - .21f, seat.y + .09f, seat.z, .04f, .05f, 1.06f, 0xffd261);
    if (work) {
        // Nettle's net sags under the middle plank. Knot keeps one
        // polished spoon after the others are taken in at dusk.
        limb(off(w, u - .74f, y - .43f, .45f), off(w, u + .74f, y - .43f, .45f), .018f, .019f, 4, 0x357f7e);
        for (int i = -3; i <= 3; i++) {
            float b = u + i * .246f;
            V a = off(w, b, y - .12f, .47f);
            for (int side = -1; side <= 1; side += 2) {
                V knot = off(w, b + side * .123f, y - .29f, .56f);
                limb(a, knot, .018f, .018f, 3, 0x69cdb9);
                if (abs(i + side) <= 3)
                    limb(knot, off(w, b, y - .43f, .45f), .016f, .019f, 3, 0x4eb5ac);
            }
            if (!i || (!work->night && abs(i) == 2)) {
                V handle = off(w, b, y + .05f, .483f);
                V scoop = off(w, b + .084f, y - .19f, .61f);
                int polished = nv;
                limb(handle, scoop, .022f, .013f, 4, 0xffe4a4);
                limb(scoop, off(w, b + .117f, y - .295f, .62f), .047f, .069f, 6, 0xfff2ca);
                if (work->night)
                    aglow(polished);
            }
        }
    }
    for (int i = -1; i <= 1; i++) {
        float b = u + i * .64f;
        limb(off(w, b, y - .37f, .05f), off(w, b, y, .43f), .065f, .065f, 5, 0x613539);
        // The one on the end looks round for their friend.
        float turn = i == 1 ? -.74f + .52f * sinf(t * .83f) : i ? 1.74f : .3f;
        coastGull(off(w, b, y + .13f, .31f), turn, t + i * 1.8f, .76f, true);
    }
}

static void bunsForTheSquare(const Wall *w, int tick, const ShopWork *work) {
    float theta = (tick % BASKET_TICKS) * (2 * PI / BASKET_TICKS);
    float u = -1.62f, y = 1.39f + .64f * sinf(theta);
    V wheel = off(w, u, 3.17f, .98f);
    limb(off(w, u, 3.14f, -.71f), wheel, .1f, .08f, 6, HONEYPINE);
    limb(off(w, u, 2.76f, -.38f), off(w, u, 3.17f, .74f), .06f, .06f, 5, HONEYPINE);
    limb(off(w, u - .11f, 3.17f, .92f), off(w, u + .11f, 3.17f, .92f), .17f, .17f, 8, BRASSY);
    V loop = off(w, u, y + .72f, .83f);
    limb(wheel, loop, .025f, .025f, 5, LINEN);
    if (work) {
        // A bell rides the basket. Twill muffles the clapper at dusk.
        V top = off(w, u + .762f, y + .46f, .942f);
        V tip = off(w, u + .762f + .045f * cosf(theta), y + .18f, .95f);
        limb(loop, top, .034f, .031f, 5, 0xd85142);
        limb(off(w, u + .36f, y + .31f, .83f), top, .02f, .017f, 4, 0x9f5042);
        // The basket passes right under the lamp on this side of the door.
        int brass = nv;
        limb(top, tip, .046f, .147f, 8, 0xffbb32);
        limb(tip, off(w, u + .762f, y + .14f, .95f), .15f, .16f, 8, 0xffe676);
        float sway = work->night ? 0 : .068f * sinf(3 * theta);
        limb(tip, off(w, u + .762f + sway, y + .021f, .95f), .041f, work->night ? .104f : .057f, 6,
             work->night ? 0xbd9df2 : 0x80303a);
        if (work->night)
            aglow(brass);
    }
    V at = off(w, u, y, .83f);
    taper(at.x, at.y, at.z, .23f, .4f, .32f, 9, 0xb8623d);
    taper(at.x, at.y + .27f, at.z, .4f, .41f, .08f, 9, 0xf7bd69);
    for (int s = -1; s <= 1; s += 2) {
        limb(loop, off(w, u + .36f * s, y + .31f, .83f), .025f, .03f, 5, LINEN);
        for (int i = -1; i <= 1; i += 2) {
            // Leave both front rolls above the lip even at the high turn.
            V bun = off(w, u + .15f * s, y + (i > 0 ? .387f : .35f), .83f + .15f * i);
            taper(bun.x, bun.y, bun.z, .15f, .11f, .19f, 6, i > 0 ? 0xffc864 : 0xe28b3d);
            taper(bun.x, bun.y + .19f, bun.z, .11f, .046f, .04f, 6, 0xfff2b6);
            limb((V){bun.x - .049f, bun.y + .219f, bun.z - .072f},
                 (V){bun.x + .049f, bun.y + .219f, bun.z + .072f}, .021f, .022f, 4, 0xcc761f);
        }
    }
}

// Nibble's little window has to follow the curve of the quilt.
static void kitchenQueue(float t, const ShopWork *work) {
    const CryptWall *nest = deepWalls + KITCHEN_NEST;
    float a = callFacing(QUIET_KITCHEN) - .66f;
    float s = sinf(a), c = cosf(a);
    Wall w = {{nest->x + 1.2f * nest->wide * s, 0, nest->z + 1.2f * nest->deep * c}, s, c};
    panel4(&w, 0, .24f, .03f, .73f, .77f, 0xca99e2);
    quad(off(&w, -.73f, 1.01f, .03f), off(&w, .73f, 1.01f, .03f),
         off(&w, .73f, 1.01f, -.48f), off(&w, -.73f, 1.01f, -.48f), 0xecc6ef);
    for (int j = -1; j <= 1; j += 2) {
        float u = j * .73f;
        quad(off(&w, u, .24f, .03f), off(&w, u, 1.01f, .03f),
             off(&w, u, 1.01f, -.48f), off(&w, u, .24f, -.48f), 0x925c87);
    }
    panel4(&w, 0, .3f, .04f, .62f, .62f, 0x342456);
    if (work) {
        panel4(&w, 0, .135f, .205f, .69f, .113f, 0xffdf9d);
        for (int i = -6; i <= 6; i++)
            panel4(&w, i * .1f, .112f, .208f, .026f, .113f, i % 2 ? 0xdc556b : 0x9c4776);
    }
    limb(off(&w, -.8f, .33f, .15f), off(&w, .8f, .33f, .15f), .115f, .115f, 5, 0xffbf68);
    for (int i = -1; i <= 1; i++) {
        V p = off(&w, .42f * i, .44f + .034f * sinf(t * 2 + i + 1), .15f);
        Color skin = i ? 0x9adfd0 : 0xe8906a;
        taper(p.x, p.y, p.z, .11f, .17f, .16f, 6, skin);
        taper(p.x, p.y + .16f, p.z, .17f, .12f, .1f, 6, skin);
        if (work && work->night) {
            Color wool = i ? 0xf45c6e : 0x6de4b8;
            taper(p.x, p.y + .075f, p.z, .159f, .177f, .069f, 7, wool);
            panel4(&w, .42f * i + .068f, p.y - .043f, .326f, .031f, .17f, wool);
        }
        // Tiny versions of the frilled heads in the nursery. Paws on
        // the sill, all three watching the very same pan.
        float u = .42f * i;
        panel4(&w, u, p.y + .131f, .315f, .04f, .013f, 0x703947);
        for (int j = -1; j <= 1; j += 2) {
            V paw = off(&w, u + .085f * j, .423f, .25f);
            taper(paw.x, paw.y, paw.z, .049f, .026f, .048f, 5, shade(skin, 1.18f));
            for (int k = 0; k < 2; k++) {
                float y = p.y + .12f + k * .073f;
                tri(off(&w, u + .12f * j, y, .16f), off(&w, u + .207f * j, y + .034f + k * .06f, .17f),
                    off(&w, u + .116f * j, y + .081f, .16f), 0xe8788a);
            }
            V eyeAt = off(&w, u + .082f * j, p.y + .19f, .287f);
            taper(eyeAt.x, eyeAt.y, eyeAt.z, .039f, .035f, .076f, 5, 0x302144);
            panel4(&w, u + .082f * j + .008f, p.y + .228f, .326f, .011f, .022f, 0xfff5e9);
        }
    }
}

void partnerWindows(const Game *g) {
    const Save *p = &g->p;
    bool coast = p->area == FIELD, tree = p->area == BELLBOUGH;
    int trade = coast ? BOWL_TRADE : tree ? BAKERY_TRADE : QUIET_TRADE;
    if (tradeShare(p, trade) != SHOP_PARTS)
        return;
    int call = shopCall[trade];
    const Site *door = sites + callDoor(call);
    if (p->area != door->area || fabsf(eye.x - door->x) > 31 || fabsf(eye.z - door->z) > 31 || !inView(door->x, door->z, 4))
        return;
    const ShopWork *work = shopWork(p, trade);
    float t = g->poseTime * DT;
    if (!tree && !coast) {
        kitchenQueue(t, work);
        return;
    }
    Wall w = shopFace(call);
    if (tree)
        bunsForTheSquare(&w, g->poseTime, work);
    else
        chowderBench(&w, t, work);
}

void callFront(int call) {
    if (call >= FIRST_PARLOR) {
        parlorFront(call);
        return;
    }
    if (call >= FIRST_VISIT) {
        visitFront(call);
        return;
    }
    bool tree = call >= SALT_CALLS;
    Wall w = shopFace(call);
    Color c = callDecor[call].panel;
    if (tree) { // A round door, cut by somebody patient
        V was = {0};
        for (int i = 0; i <= 14; i++) {
            float a = i * PI / 7;
            V p = off(&w, 1.02f * sinf(a), 1.12f + 1.02f * cosf(a), .1f);
            if (i) {
                limb(was, p, .13f, .13f, 5, HONEYPINE);
                tri(off(&w, 0, 1.12f, .08f), was, p, i % 2 ? c : shade(c, 1.12f));
            }
            was = p;
        }
        for (int k = -1; k <= 1; k += 2)
            limb(off(&w, -.86f, 1.12f + .46f * k, .12f), off(&w, .1f, 1.12f + .3f * k, .12f), .035f, .02f, 4, BRASSY);
        limb(off(&w, .56f, 1.1f, .1f), off(&w, .56f, 1.1f, .24f), .07f, .09f, 7, BRASSY);
        for (int i = 0; i < 6; i++) { // A little window
            float a = i * PI / 3, b = a + PI / 3;
            tri(off(&w, 0, 1.5f, .12f), off(&w, .24f * sinf(a), 1.5f + .24f * cosf(a), .12f), off(&w, .24f * sinf(b), 1.5f + .24f * cosf(b), .12f), 0xffe8a8);
        }
    }
    float side = 0, high = tree ? 2.92f : 3.3f;
    for (int k = 0; k < 2; k++) { // The mat
        float r = 1 - .3f * k, y = .05f + .012f * k, m = .75f;
        quad(off(&w, -.62f * r, y, m - .36f * r), off(&w, .62f * r, y, m - .36f * r), off(&w, .62f * r, y, m + .36f * r), off(&w, -.62f * r, y, m + .36f * r), k ? callDecor[call].trim : c);
    }
    // A board on two chains, over the door
    limb(off(&w, side - .42f, high + .42f, .16f), off(&w, side + .42f, high + .42f, .16f), .035f, .035f, 5, INKY);
    for (int k = -1; k <= 1; k += 2) {
        limb(off(&w, side + .36f * k, high + .42f, 0), off(&w, side + .36f * k, high + .42f, .18f), .03f, .03f, 4, INKY);
        limb(off(&w, side + .3f * k, high + .4f, .16f), off(&w, side + .3f * k, high + .34f, .16f), .015f, .015f, 3, BRASSY);
    }
    panel4(&w, side, high - .4f, .15f, .56f, .76f, HONEYPINE);
    panel4(&w, side, high - .35f, .165f, .5f, .66f, shade(c, .72f));
    signPicture(&w, call, side, high - .02f, .19f);
    if (!tree) // The houses have lanterns already
        return;
    for (int k = -1; k <= 1; k += 2) { // Somebody's always in
        V lamp = off(&w, .98f * k, 2.3f, .24f);
        limb(off(&w, .98f * k, 2.54f, 0), (V){lamp.x, lamp.y + .24f, lamp.z}, .025f, .025f, 4, INKY);
        taper(lamp.x, lamp.y + .1f, lamp.z, .15f, .03f, .13f, 6, INKY);
        int first = nv;
        taper(lamp.x, lamp.y - .13f, lamp.z, .08f, .11f, .23f, 6, 0xffd98a);
        aglow(first);
    }
}

void callRoom(int area) {
    static void (*const furnish[CALLS])(void) = {tangleRoom, bowlRoom, shellRoom, dryRoom, bakeryRoom, echoRoom, ropeRoom};
    int call = callOf(area);
    if (call >= FIRST_LAKE) {
        lakeRoom(call);
        return;
    }
    if (call >= FIRST_PARLOR) {
        parlorRoom(call);
        return;
    }
    if (call >= FIRST_VISIT) {
        visitRoom(call);
        return;
    }
    roomShell(callDecor + call, W, D);
    papered(W, D, callDecor[call].wall, sprig[call]);
    doorway2(W, D, NET_LOFT + call);
    furnish[call]();
}
void callScene(const Game *g) {
    static void (*const live[CALLS])(const Game *, float) = {tangleScene, bowlScene, shellScene, dryScene, bakeryScene, echoScene, ropeScene};
    int call = callOf(g->p.area);
    if (call >= FIRST_LAKE) {
        lakeScene(g, call);
        return;
    }
    if (call >= FIRST_PARLOR) {
        parlorScene(g, call);
        return;
    }
    if (call >= FIRST_VISIT) {
        visitScene(g, call);
        return;
    }
    live[call](g, g->poseTime * DT);
    roomLamps(g->p.area, callDecor[call].panel);
}
