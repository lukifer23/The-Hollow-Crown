#include "callroom.h"

// Nine rooms in the three far towns. Warm ones under the mountain, soft ones
// under that, and tall ones in the city, where nobody has knocked in years.
static const Decor visitDecor[FAR_CALLS] = {
    {0xffd79a, 0xb5573f, 0xfff0cc, 0x8a5644}, // The Toast Works
    {0xf0c4cc, 0x8a5a86, 0xfff0e2, 0x94604c}, // Hats for Chimneys
    {0xb8e6ea, 0x3f8f9c, 0xffffff, 0x9fb4b8}, // The Bubble House
    {0xd8c4e4, 0x5a5490, 0xf0e4c8, 0x6e5878}, // The Midnight Kitchen
    {0xbfd9c0, 0x4f7f70, 0xf6f0d6, 0x7f7060}, // The Newt Nursery
    {0xc0c4ee, 0x474a86, 0xe8c878, 0x655070}, // The Whispering Library
    {0xf6ead2, 0x5f769f, 0xd98a7a, 0xa88468}, // Dab's Studio
    {0xf0d890, 0x3c7a80, 0xc4574a, 0x97704e}, // The Toy Mender
    {0xe6bfa0, 0x6b4038, 0xf6dfc0, 0x7a4a3c}  // The Chocolate Tap
};
static const Color sprigs[FAR_CALLS] = {0xfff0c8, 0xfadfe2, 0xe2f8f8, 0xece0f2, 0xdcecd8, 0xdcdef8, 0xfff8ea, 0xfbeab8, 0xf4d8c2};
enum { TOASTY = 0xe0a04c, BUTTER = 0xffe07a, CHOCOLATE = 0x6b3a2c, COPPERY = 0xc8784a };

static void counterTop(Color front, Color top, Color a, Color b) {
    box3(0, 0, 1.9f, 2.2f, .95f, .42f, front);
    box3(0, .95f, 1.9f, 2.3f, .08f, .5f, top);
    for (int i = 0; i < 9; i++)
        facing(&(Face){0, 1.48f, 0, -1}, -1.92f + .48f * i, .12f, .012f, .2f, .7f, i % 2 ? a : b);
}
static void oval(const Face *f, float u, float y, float d, float rx, float ry, Color c) {
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6;
        tri(upon(f, u, y, d), upon(f, u + rx * sinf(a), y + ry * cosf(a), d), upon(f, u + rx * sinf(b), y + ry * cosf(b), d), c);
    }
}
static void slice(V m, float s, Color crumb) { // Standing up, facing the door
    box3(m.x, m.y, m.z, .15f * s, .22f * s, .035f * s, shade(TOASTY, .8f));
    box3(m.x, m.y + .2f * s, m.z, .18f * s, .1f * s, .035f * s, shade(TOASTY, .8f));
    box3(m.x, m.y + .03f * s, m.z - .01f, .12f * s, .22f * s, .035f * s, crumb);
}

// The Toast Works
static void toastRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    counterTop(0xb5573f, HONEYPINE, 0xffd79a, 0xcc6a4c);
    for (int s = 0; s < 2; s++) {
        ledge(&north, 0, 1.6f + .8f * s, 3.9f, OAK);
        for (int i = 0; i < 12; i++) {
            V m = upon(&north, -3.6f + .65f * i, 1.65f + .8f * s, .17f);
            if ((i + s) % 4 == 3)
                jar(m, .13f, .3f, gay[(i + s) % 6]);
            else { // A loaf, uncut and hopeful
                box3(m.x, m.y, m.z, .24f, .2f, .13f, i % 3 ? 0xc98646 : 0xb8743c);
                limb((V){m.x - .23f, m.y + .22f, m.z}, (V){m.x + .23f, m.y + .22f, m.z}, .13f, .13f, 7, i % 3 ? 0xe0a458 : 0xcf9048);
            }
        }
    }
    // The toaster. It has a chimney, a gauge and a name, and the name is Gladys.
    box3(4.95f, 0, .6f, .75f, .3f, 1.1f, 0x4a4660);
    box3(4.95f, .3f, .6f, .7f, .95f, 1, 0xd8dce4);
    box3(4.95f, 1.25f, .6f, .62f, .12f, .92f, 0xb8bece);
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 5; i++)
            facing(&(Face){4.25f, .6f, -1, 0}, .62f * k, .45f + .14f * i, .012f, .24f, .05f, 0x8f96aa);
    limb((V){5.4f, 1.3f, 1.2f}, (V){5.4f, CEILING_AT, 1.2f}, .22f, .18f, 9, COPPERY);
    taper(5.4f, 2.6f, 1.2f, .26f, .26f, .1f, 9, BRASSY);
    for (int i = 0; i < 6; i++)
        ball((V){4.24f, .36f, -.3f + .36f * i}, .035f, BRASSY);
    // Racks of it, on the west side
    box3(-5.4f, 0, 1.4f, .5f, .75f, 1.45f, 0xb5573f);
    box3(-5.4f, .75f, 1.4f, .55f, .06f, 1.5f, HONEYPINE);
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < 8; i++) {
            float z = .2f + .34f * i, y = .81f + .42f * s;
            limb((V){-5.65f + .1f * s, y, z}, (V){-5.65f + .1f * s, y + .34f, z}, .012f, .012f, 3, BRASSY);
            box3(-5.4f + .1f * s, y, z + .12f, .17f, .27f, .035f, (i * 3 + s) % 5 ? TOASTY : 0xc4803a);
            box3(-5.4f + .1f * s, y + .03f, z + .1f, .12f, .2f, .035f, 0xf2c070);
        }
    // Pop's hats. All of them were toast, once.
    slab(&east, -3.1f, 1.7f, .02f, 1.3f, .06f, .3f, OAK);
    for (int i = 0; i < 4; i++) {
        V m = upon(&east, -4 + .62f * i, 1.76f, .2f);
        taper(m.x, m.y, m.z, .2f, .2f, .03f, 9, 0x2e2830);
        taper(m.x, m.y + .03f, m.z, .13f, .12f, .2f, 9, 0x3a3038);
        taper(m.x, m.y + .07f, m.z, .135f, .133f, .05f, 9, gay[i]);
    }
    // Breakfast for two, with nine kinds of jam
    table(-3.9f, -2.4f, .8f, .6f, .74f, HONEYPINE);
    for (int k = -1; k <= 1; k += 2) {
        stool(-3.9f + .15f * k, -2.4f + 1 * k, .46f, k > 0 ? 0xffc55e : 0xe85a42);
        taper(-3.9f + .35f * k, .81f, -2.4f, .1f, .2f, .04f, 10, LINEN);
        slice((V){-3.9f + .35f * k, .85f, -2.38f}, .9f, 0xf6cf80);
    }
    box3(-3.9f, .81f, -2.1f, .12f, .09f, .08f, BUTTER);
    for (int i = 0; i < 5; i++)
        jar((V){-4.45f + .27f * i, .81f, -2.75f + .05f * (i % 2)}, .08f, .17f, gay[i]);
    // Crates of bread. Every one says BREAD.
    for (int i = 0; i < 3; i++) {
        float x = i == 2 ? 4.5f : 4.05f + .9f * i, y = i == 2 ? .56f : 0;
        box3(x, y, -3, .42f, .52f, .6f, i % 2 ? 0xc48a54 : 0xb87a48);
        for (int k = 0; k < 2; k++)
            box3(x, y + .1f + .24f * k, -3, .43f, .05f, .61f, OAK);
    }
    pane(&west, -2.9f, 0xe85a42);
    pane(&east, 3.6f, 0xe85a42);
    painting(&north, 5.1f, 2, .5f, .8f, 1, OAK);
    rug(0, -1.1f, 1.45f, 0xb5573f, BUTTER);
}
static void toastScene(const Game *g, float t) {
    int share = tradeShare(&g->p, TOAST_TRADE), is = toastStage(g->call.clock);
    figure(g, (Guest){1, 4, 3, 4, 2, SMITH_APRON}, (V){0, 0, 2.9f}, PI, 5, 101);
    static const Color crumb[] = {0xfff0d0, 0xffeccc, 0xf2b24c, 0x8f5a34, 0x3a2c30};
    int first = nv;
    for (int k = -1; k <= 1; k += 2) { // The slots glow when it's thinking
        float z = .6f + .42f * k;
        if (k > 0 && share < 2)
            continue;
        box3(4.95f, 1.375f, z, .42f, .012f, .13f, is ? shade(0xff8a3a, .9f + .1f * sinf(t * 7)) : 0x3a3448);
    }
    if (is)
        aglow(first);
    float up = is ? .12f + .02f * sinf(t * 20) : .3f;
    for (int k = -1; k <= 1; k += 2) {
        if (k > 0 && share < 2)
            continue;
        float z = .6f + .42f * k;
        box3(4.95f, 1.39f, z, .26f, up, .06f, shade(crumb[is], .86f));
        box3(4.95f, 1.39f, z, .21f, up - .05f, .065f, crumb[is]);
    }
    float at = is ? .5f : 1; // The lever
    limb((V){4.2f, at, -.2f}, (V){3.98f, at, -.2f}, .04f, .04f, 6, INKY);
    ball((V){3.94f, at, -.2f}, .1f, 0xe85a42);
    // And a gauge as big as a plate, for people who'd rather look at that
    static const Color dial[] = {0xf6ecd2, 0xfff6d8, 0xffc23c, 0x9a6238, 0x3a2c30};
    Face front = {4.25f, .6f, -1, 0};
    oval(&front, 0, .95f, .03f, .23f, .23f, BRASSY);
    oval(&front, 0, .95f, .045f, .18f, .18f, dial[is]);
    if (is) {
        glowPool(TOAST_ROOM, 3.6f, .6f, 1.7f, 130, 0xffa04a);
        steam(5.4f, 4.2f, 1.2f, t, .25f);
        if (is >= TOO_BROWN)
            for (int i = 0; i < 4; i++) {
                float u = fmodf(t * .5f + i * .25f, 1);
                ball((V){4.95f + .1f * sinf(t + i), 1.8f + 1.3f * u, .3f}, .08f + .14f * u, is == CHARCOAL ? 0x55505e : 0x9a92a0);
            }
    }
    if (share >= 1)
        till(-1.7f, 1.03f, 1.8f, g->p.toastTill / DAY_TICKS);
    if (share >= 3) { // It butters both sides
        box3(1.5f, 1.03f, 1.95f, .32f, .34f, .2f, 0x59b6a6);
        cogwheel((V){1.5f, 1.55f, 1.8f}, .22f, 10, t * 1.4f, BRASSY);
        box3(1.5f, 1.37f, 1.95f, .14f, .1f, .1f, BUTTER);
        slice((V){1.5f + .5f * sinf(t * .8f), 1.03f, 1.62f}, .8f, BUTTER);
    }
}

// Hats for Chimneys
static const Color wool = 0xe85a72;
static void bobble(V m, float s, Color c, int seed) { // One hat, with a bobble on
    taper(m.x, m.y, m.z, .27f * s, .26f * s, .14f * s, 10, shade(c, .85f));
    taper(m.x, m.y + .14f * s, m.z, .24f * s, .17f * s, .22f * s, 10, c);
    taper(m.x, m.y + .36f * s, m.z, .17f * s, .05f * s, .16f * s, 10, shade(c, 1.1f));
    taper(m.x, m.y + .2f * s, m.z, .235f * s, .215f * s, .06f * s, 10, gay[(seed + 2) % 6]);
    ball((V){m.x, m.y + .56f * s, m.z}, .09f * s, gay[(seed + 4) % 6]);
}
// A piece of roof to try them on, up where you'd see it from the door.
static void rooftop(const Face *f, float from, float to, int pots, int first) {
    const float low = 2.05f, mid = (from + to) / 2, half = (to - from) / 2;
    for (int row = 0; row < 4; row++) { // Slates
        const float y = low + .13f * row, out = .62f - .13f * row;
        const int n = (int)(half * 2 / .34f);
        for (int i = 0; i < n; i++) {
            const float u = from + (i + .5f) * half * 2 / n, w = half / n - .012f;
            // Each row's lower edge sits proud of the one it covers.
            V a = upon(f, u - w, y + .018f, out + .018f), b = upon(f, u + w, y + .018f, out + .018f), c = upon(f, u + w, y + .17f, out - .17f), d = upon(f, u - w, y + .17f, out - .17f);
            quad(a, b, c, d, shade(0x6a6f98, .84f + .07f * ((i * 3 + row * 2) % 5)));
            slab(f, u, y - .02f, out - .06f, w, .03f, .06f, 0x4a4660);
        }
    }
    slab(f, mid, low - .1f, 0, half + .06f, .09f, .56f, OAK);
    for (int k = -1; k <= 1; k += 2)
        limb(upon(f, mid + (half - .2f) * k, low - .5f, .03f), upon(f, mid + (half - .2f) * k, low - .08f, .5f), .04f, .04f, 5, OAKDARK);
    for (int i = 0; i < pots; i++) {
        const float u = from + (i + .5f) * half * 2 / pots, tall = .3f + .13f * ((i + first) % 3), r = .15f + .03f * ((i + first) % 2);
        V m = upon(f, u, low + .3f, .3f);
        box3(m.x, m.y, m.z, r + .07f, .2f, r + .07f, 0xb0604a);
        taper(m.x, m.y + .2f, m.z, r, r * .86f, tall, 9, 0xd08058);
        taper(m.x, m.y + .2f + tall, m.z, r * 1.06f, r * 1.06f, .06f, 9, 0xb0604a);
        bobble((V){m.x, m.y + .24f + tall, m.z}, r * 5.2f, gay[(i * 2 + first) % 6], i + first);
    }
}
static void hatRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    // The armchair, in its jumper
    box3(-4.9f, .08f, -1.7f, .6f, .36f, .55f, 0x6f8fd0);
    box3(-4.9f, .44f, -1.7f, .5f, .14f, .48f, 0x9ab4e6);
    box3(-5.42f, .3f, -1.7f, .14f, 1.05f, .58f, 0x6f8fd0);
    for (int k = -1; k <= 1; k += 2) {
        box3(-4.9f, .1f, -1.7f + .58f * k, .58f, .62f, .13f, 0x5f7fc0);
        for (int i = 0; i < 4; i++)
            box3(-5.2f + .25f * i, .73f, -1.7f + .58f * k, .1f, .03f, .14f, i % 2 ? LINEN : 0xffc55e);
    }
    // The tall clock, in its scarf
    box3(0, 0, 4.4f, .42f, .4f, .34f, OAK);
    box3(0, .4f, 4.4f, .32f, 1.2f, .27f, 0xa06a44);
    box3(0, 1.6f, 4.4f, .44f, .72f, .34f, OAK);
    gable(&(Face){0, 4.06f, 0, -1}, 0, 2.32f, .46f, .3f, .7f, OAK, 0x7a4a34, HONEYPINE);
    Face face = {0, 4.06f, 0, -1};
    oval(&face, 0, 1.95f, .02f, .3f, .3f, LINEN);
    limb(upon(&face, 0, 1.95f, .04f), upon(&face, .1f, 2.13f, .04f), .02f, .012f, 4, INKY);
    limb(upon(&face, 0, 1.95f, .04f), upon(&face, -.16f, 2.06f, .04f), .02f, .012f, 4, INKY);
    box3(0, 1.46f, 4.4f, .37f, .15f, .32f, 0x6fc06a);
    for (int i = 0; i < 5; i++)
        box3(.28f, .82f + .13f * i, 4.02f, .1f, .13f, .04f, i % 2 ? 0x6fc06a : 0xffc55e);
    rooftop(&north, .75f, 4.9f, 4, 0);
    rooftop(&north, -2.5f, -.75f, 2, 3);
    // Who's next. Three chimneys, with their measurements
    slab(&north, -4.8f, 1.5f, .03f, .78f, 1.3f, .06f, OAK);
    facing(&north, -4.8f, 1.58f, .095f, .7f, 1.14f, 0x3a4a56);
    for (int i = 0; i < 3; i++) {
        const float u = -5.24f + .44f * i, tall = .3f + .1f * (i * 2 % 3);
        facing(&north, u, 1.76f, .1f, .1f, tall, 0xd08058);
        facing(&north, u, 1.76f + tall, .1f, .125f, .05f, LINEN);
        facing(&north, u + .165f, 1.76f, .1f, .008f, tall, LINEN); // As tall as this
        tri(upon(&north, u - .1f, 2.24f, .115f), upon(&north, u + .1f, 2.24f, .115f), upon(&north, u, 2.45f, .115f), gay[i * 2]);
        ball(upon(&north, u, 2.47f, .125f), .035f, LINEN);
    }
    // Tea
    table(4.4f, -2.6f, .8f, .6f, .76f, HONEYPINE);
    teapot((V){4.4f, .83f, -2.6f}, 1.25f, 0x5f93d8, true);
    taper(4.4f, 1.28f, -2.6f, .3f, .14f, .22f, 10, 0xffc55e);
    ball((V){4.4f, 1.55f, -2.6f}, .08f, LINEN);
    for (int k = -1; k <= 1; k += 2) {
        taper(4.4f + .55f * k, .83f, -2.3f, .07f, .1f, .13f, 8, k > 0 ? 0xe85a42 : 0x6fc06a);
        stool(4.4f + 1.05f * k, -3.1f, .44f, k > 0 ? 0xd99cf0 : 0xff9fb4);
    }
    // The stove
    for (int k = 0; k < 4; k++)
        box3(3.2f + (k & 1 ? .5f : -.5f), 0, 4 + (k & 2 ? .4f : -.4f), .07f, .22f, .07f, INKY);
    taper(3.2f, .2f, 4, .62f, .66f, .75f, 12, 0x4a4660);
    taper(3.2f, .95f, 4, .7f, .7f, .07f, 12, 0x5f5a78);
    limb((V){3.2f, 1, 4}, (V){3.2f, CEILING_AT, 4}, .19f, .17f, 9, 0x4a4660);
    // Hats on every peg, waiting for their chimneys
    for (int s = 0; s < 2; s++) {
        slab(&west, -.5f, 1.5f + 1.05f * s, .02f, 1.9f, .06f, .36f, OAK);
        for (int i = 0; i < 6; i++)
            bobble(upon(&west, -2.2f + .68f * i, 1.56f + 1.05f * s, .22f), .85f + .15f * ((i + s) % 3), gay[(i * 2 + s) % 6], i + s);
    }
    // One for the big chimney by the forge. It isn't finished.
    taper(-4.4f, 0, 3.4f, .78f, .76f, .3f, 14, 0xa84a5c);
    taper(-4.4f, .3f, 3.4f, .74f, .62f, .4f, 14, wool);
    taper(-4.4f, .46f, 3.4f, .73f, .69f, .1f, 14, LINEN);
    for (int k = 0; k < 2; k++)
        limb((V){-4.8f + .5f * k, .6f, 3.1f}, (V){-4.3f - .2f * k, 1.25f, 3.6f}, .03f, .02f, 5, HONEYPINE);
    pane(&east, -.9f, 0xd99cf0);
    for (int i = 0; i < 3; i++) { // The chimneys of Emberfall, and which has what
        slab(&north, 2.6f + .85f * i, 1.6f + .2f * (i % 2), .02f, .36f, .55f, .03f, LINEN);
        facing(&north, 2.6f + .85f * i, 1.66f + .2f * (i % 2), .06f, .08f, .3f, 0x8d6a62);
        facing(&north, 2.6f + .85f * i, 1.96f + .2f * (i % 2), .065f, .11f, .1f, gay[i]);
    }
    for (int i = 0; i < 7; i++) // Wool, in a basket
        ball((V){-1.5f + .22f * (i % 3), .2f + .2f * (i / 3), 3.9f + .2f * (i % 2)}, .16f, gay[i % 6]);
    rug(.4f, -1, 1.5f, 0x8a5a86, 0xffc55e);
}
static void hatScene(const Game *g, float t) {
    bool all = g->p.visits & WOOL_WOUND;
    int step = all ? 0 : g->call.step;
    figure(g, (Guest){6, 2, 2, 4, 5, LAMP_CAPE}, (V){-2.9f, 0, 2.3f}, PI - .6f, 5, 102);
    // Which way it went. A bit more of it shows each time.
    static const V path[] = {{-3.2f, .04f, 2}, {-3.4f, .04f, .2f}, {-4.4f, .06f, -1}, // The armchair
                             {-2.4f, .04f, .7f}, {-.9f, .04f, 2.6f}, {0, .3f, 3.95f}, // The clock
                             {.9f, .04f, 2.6f}, {2.4f, .04f, .2f}, {4, .5f, -1.9f}, {4.9f, 1.25f, -2.6f}, // The teapot
                             {5.4f, .5f, -1.6f}, {5.7f, 1.55f, .5f}, // The window
                             {5, .1f, 2}, {3.8f, .1f, 3}, {3.2f, 1.2f, 3.8f}};
    static const int far[] = {2, 5, 9, 11, 14};
    if (!all)
        for (int i = 0; i < far[step]; i++) {
            V a = path[i], b = path[i + 1], was = a;
            for (int k = 1; k <= 5; k++) {
                float u = k / 5.f, wob = .1f * sinf(u * PI * 2 + i) * (k < 5);
                V to = {a.x + (b.x - a.x) * u + wob, a.y + (b.y - a.y) * u, a.z + (b.z - a.z) * u + wob};
                limb(was, to, .035f, .035f, 4, wool);
                was = to;
            }
        }
    int first = nv;
    for (int i = 0; i < 4; i++)
        taper(2.98f + .15f * i, .42f, 3.37f, .07f, .01f, .2f + .05f * sinf(t * (5 + i) + i), 5, i % 2 ? 0xffc04a : 0xff8a3a);
    aglow(first);
    glowPool(HAT_ROOM, 3.2f, 2.9f, 1.8f, 120, 0xffa04a);
    float puff = 1 + .04f * sinf(t * 2);
    bobble((V){3.2f, 2.5f, 4}, 1.15f * puff, all ? wool : 0x6fc06a, 1); // On the pipe
    if (all) { // The end of it, in a neat ball, with the needles in
        ball((V){-2.1f, .22f, 1.9f}, .22f, wool);
        for (int k = -1; k <= 1; k += 2)
            limb((V){-2.1f - .1f * k, .25f, 1.9f}, (V){-2.1f + .3f * k, .75f, 1.85f}, .02f, .014f, 4, BRASSY);
    } else { // Purl's, going
        float tick = .05f * sinf(t * 11);
        for (int k = -1; k <= 1; k += 2)
            limb((V){-3.05f + .18f * k, 1 + tick * k, 1.96f}, (V){-3.05f - .12f * k, 1.2f, 1.86f}, .018f, .012f, 4, BRASSY);
    }
}

// The Bubble House
static void duck(V m, float s, float turn, Color c) {
    Stand q = {m, sinf(turn), cosf(turn), s, 1};
    part(&q, (V){0, .12f, -.2f}, (V){0, .14f, .14f}, .14f, .17f, 8, c);
    part(&q, (V){0, .14f, -.18f}, (V){0, .27f, -.34f}, .1f, .02f, 6, c);
    part(&q, (V){0, .3f, .12f}, (V){0, .42f, .16f}, .11f, .1f, 8, shade(c, 1.05f));
    part(&q, (V){0, .34f, .22f}, (V){0, .33f, .36f}, .055f, .03f, 5, 0xff8a3a);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){.085f * k, .39f, .2f}, (V){.09f * k, .39f, .23f}, .02f, .018f, 4, INKY);
}
static void sphere(V c, float r, Color col) { // Round enough to be a bubble
    enum { ROUND = 9, RINGS = 5 };
    for (int j = 0; j < RINGS; j++)
        for (int i = 0; i < ROUND; i++) {
            V p[4];
            for (int k = 0; k < 4; k++) {
                float a = (i + (k == 1 || k == 2)) * 2 * PI / ROUND, b = (j + (k > 1)) * PI / RINGS;
                p[k] = (V){c.x + r * sinf(b) * sinf(a), c.y - r * cosf(b), c.z + r * sinf(b) * cosf(a)};
            }
            quad(p[0], p[1], p[2], p[3], shade(col, .86f + .06f * j));
        }
}
static void bubbleRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    for (int s = 0; s < 3; s++) // Tiles, because of the splashing
        for (int i = 0; i < 12; i++) {
            facing(&north, -5.5f + i, 1.35f + .5f * s, .015f, .46f, .45f, (i + s) % 2 ? 0xd8f4f4 : 0x9fd8de);
            if (i < 10)
                facing(&east, -4.5f + i, 1.35f + .5f * s, .015f, .46f, .45f, (i + s) % 2 ? 0xd8f4f4 : 0x9fd8de);
        }
    // The tub, on feet
    for (int k = 0; k < 4; k++)
        ball((V){4 + (k & 1 ? .75f : -.75f), .1f, 3 + (k & 2 ? .55f : -.55f)}, .13f, BRASSY);
    taper(4, .14f, 3, .85f, 1.12f, .5f, 16, 0xf4f4f0);
    taper(4, .64f, 3, 1.12f, 1.12f, .08f, 16, 0xffc55e);
    taper(4, .7f, 3, 1.02f, 1.02f, .03f, 16, 0xe4fafa);
    for (int i = 0; i < 14; i++)
        sphere((V){4 + (.35f + .1f * (i % 6)) * sinf(i * 2.4f), .8f + .06f * (i % 3), 3 + (.35f + .1f * (i % 6)) * cosf(i * 2.4f)}, .15f + .05f * (i % 3), i % 4 ? 0xffffff : 0xffdce8);
    limb((V){5.3f, 0, 3.5f}, (V){5.3f, 1.5f, 3.5f}, .06f, .06f, 6, BRASSY);
    limb((V){5.3f, 1.5f, 3.5f}, (V){4.7f, 1.5f, 3.3f}, .06f, .06f, 6, BRASSY);
    limb((V){4.7f, 1.52f, 3.3f}, (V){4.7f, 1.3f, 3.3f}, .06f, .08f, 6, BRASSY);
    // Soap, by color and by smell
    box3(-5.45f, 0, -.8f, .4f, .7f, 1.35f, 0x3f8f9c);
    for (int s = 0; s < 3; s++) {
        slab(&west, .8f, .7f + .6f * s, 0, 1.4f, .05f, .5f, LINEN);
        for (int i = 0; i < 6; i++) {
            V m = upon(&west, -.3f + .44f * i, .75f + .6f * s, .24f);
            if (s == 1)
                jar(m, .1f, .28f, gay[i]);
            else {
                box3(m.x, m.y, m.z, .12f, .1f, .16f, gay[(i + s) % 6]);
                box3(m.x, m.y + .1f, m.z, .1f, .08f, .13f, shade(gay[(i + s + 3) % 6], 1.05f));
            }
        }
    }
    // Towels on a bench, folded by somebody fussy
    box3(-1.2f, .4f, 4.4f, 1.45f, .08f, .4f, HONEYPINE);
    for (int k = -1; k <= 1; k += 2)
        box3(-1.2f + 1.2f * k, 0, 4.4f, .08f, .4f, .34f, OAK);
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 3 - i % 2; k++)
            box3(-2.25f + .7f * i, .48f + .13f * k, 4.4f, .28f, .12f, .3f, shade(gay[(i + k) % 6], 1.12f));
    // A basin, a mirror and a toothbrush for something with a big mouth
    box3(5.2f, 0, -2.7f, .22f, .7f, .22f, 0xe4eef0);
    taper(5.1f, .68f, -2.7f, .3f, .55f, .2f, 12, 0xf4f4f0);
    taper(5.1f, .87f, -2.7f, .47f, .47f, .015f, 12, 0x9fdbe8);
    oval(&east, -2.7f, 2.1f, .05f, .5f, .62f, BRASSY);
    oval(&east, -2.7f, 2.1f, .065f, .42f, .54f, 0xd8eef4);
    limb((V){5.45f, .9f, -3.3f}, (V){5.6f, 1.7f, -3.35f}, .05f, .05f, 5, 0xe85a42);
    box3(5.6f, 1.6f, -3.42f, .07f, .24f, .07f, 0xffffff);
    pane(&north, -4.2f, 0x59b6a6);
    for (int i = 0; i < 4; i++) // Footprints. Somebody left without a towel.
        for (int k = 0; k < 2; k++)
            taper(-.9f + .2f * k, .012f, -3.6f + .8f * i + .4f * k, .1f, .1f, .006f, 8, 0x8fd4e0);
    taper(1.2f, .01f, .4f, 1.5f, 1.5f, .012f, 18, 0x8fd4e0); // A bath mat, more or less round
    taper(1.2f, .025f, .4f, 1.2f, 1.2f, .012f, 18, 0xffffff);
    taper(1.2f, .04f, .4f, .6f, .6f, .012f, 14, 0xffc55e);
    for (int i = 0; i < 3; i++)
        duck((V){-3.9f + .42f * i, 0, 3.9f + .12f * i}, 1 - .2f * i, 2.2f, 0xffd25a);
}
static void bubbleScene(const Game *g, float t) {
    const Call *c = &g->call;
    figure(g, (Guest){4, 5, 4, 3, 0, BEACH_COAT}, (V){-3.9f, 0, 2.5f}, PI - .7f, 5, 103);
    if (g->p.visits & BUBBLES_DONE) // She's still cross
        duck((V){2.9f + .05f * sinf(t), .74f, 2.75f}, .55f, PI + .5f * sinf(t * .6f), 0xf4b8d0);
    // The big pipe. It's a horn, really, but don't tell it.
    limb((V){3.3f, .7f, 2.3f}, (V){2.85f, 1.05f, 2.05f}, .05f, .07f, 7, COPPERY);
    limb((V){2.85f, 1.05f, 2.05f}, (V){2.6f, 1.35f, 1.95f}, .07f, .26f, 10, BRASSY);
    static const Color film[BUBBLES] = {0xc8f0fa, 0xf6d2ee, 0xd8f6d4, 0xfff0c0, 0xd2dcff, 0xffd8d0, 0xe2fbf6};
    for (int k = 0; k < BUBBLES && c->clock; k++) {
        if (c->filed >> k & 1)
            continue;
        float y, r = (.3f + .035f * (k % 3)) * fminf(1, c->clock / 40.f), wob = .02f * sinf(t * 5 + k);
        Point at = bubbleAt(k, c->clock, &y);
        sphere((V){at.x, y, at.z}, r + wob, film[k]);
        int first = nv; // A window in every one, the way there always is
        ball((V){at.x - r * .45f, y + r * .5f, at.z - r * .75f}, r * .2f, 0xffffff);
        ball((V){at.x + r * .4f, y - r * .3f, at.z - r * .86f}, r * .1f, 0xffffff);
        aglow(first);
        contact(BUBBLE_ROOM, at.x, at.z, .3f, .3f, 70);
    }
    for (int i = 0; i < 9; i++) { // And small ones, that nobody has to do anything about
        float u = fmodf(t * .11f + i * .111f, 1), a = i * 2.4f;
        ball((V){4 + .8f * sinf(a) + .15f * sinf(t + i), .9f + 3.6f * u, 3 + .6f * cosf(a)}, .035f + .03f * (i % 3), film[i % BUBBLES]);
    }
}

// The Midnight Kitchen
static void slipper(V m, float s, float turn, Color c) {
    Stand q = {m, sinf(turn), cosf(turn), s, 1};
    part(&q, (V){0, .05f, -.13f}, (V){0, .06f, .1f}, .07f, .085f, 7, c);
    ball(in(&q, 0, .13f, .12f), .045f * s, LINEN);
}
static void quietRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    counterTop(0x5a5490, 0xb8a4d8, 0x8a80c0, 0x746cac);
    for (int i = 0; i < 9; i++) // Padded, along the edge, in case of elbows
        limb((V){-2.25f + .5f * i, .99f, 1.4f}, (V){-1.77f + .5f * i, .99f, 1.4f}, .07f, .07f, 6, i % 2 ? 0xe8d8c4 : 0xc97a8a);
    ledge(&north, 0, 1.65f, 3.7f, OAKDARK);
    for (int i = 0; i < 11; i++) { // Jars, in socks
        V m = upon(&north, -3.4f + .68f * i, 1.7f, .17f);
        taper(m.x, m.y, m.z, .15f, .16f, .26f, 9, gay[i % 6]);
        taper(m.x, m.y + .1f, m.z, .163f, .163f, .05f, 9, LINEN);
        taper(m.x, m.y + .26f, m.z, .13f, .1f, .1f, 9, shade(gay[(i + 2) % 6], 1.1f));
    }
    for (int i = 0; i < 6; i++) { // Pans with slippers on
        float u = -3 + 1.2f * i;
        V m = upon(&north, u, 2.75f, .16f);
        limb((V){m.x, m.y + .5f, m.z}, (V){m.x, m.y + .2f, m.z}, .025f, .025f, 4, 0x8a8fa8);
        limb((V){m.x, m.y, m.z + .06f}, (V){m.x, m.y, m.z - .06f}, .25f + .03f * (i % 3), .25f + .03f * (i % 3), 11, i % 2 ? 0xc07a4a : 0x8a8fa8);
        slipper((V){m.x, m.y - .36f, m.z}, 1.1f, PI, gay[(i + 1) % 6]);
    }
    // The carrot table
    table(4.6f, -.4f, .8f, .8f, .76f, 0xb8a4d8);
    for (int i = 0; i < 7; i++) {
        float a = i * .9f;
        V m = {4.6f + .25f * sinf(a), .92f, -.4f + .25f * cosf(a)};
        limb(m, (V){m.x + .3f * sinf(a + .4f), .9f, m.z + .3f * cosf(a + .4f)}, .075f, .02f, 6, 0xff8a3a);
        ball((V){m.x - .06f * sinf(a), .96f, m.z - .06f * cosf(a)}, .05f, 0x6fc06a);
    }
    // Two tables, with tablecloths made of quilts
    table(-3.9f, -2, .75f, .55f, .74f, 0xe8d8c4);
    for (int i = 0; i < 6; i++)
        for (int k = 0; k < 3; k++)
            box3(-4.5f + .24f * i, .812f, -2.36f + .36f * k, .115f, .014f, .17f, shade(gay[(i * 2 + k) % 6], 1.08f));
    for (int k = -1; k <= 1; k += 2) {
        taper(-3.9f + .1f * k, 0, -2 + .95f * k, .32f, .36f, .3f, 11, k > 0 ? 0xc97a8a : 0x6f8fd0); // Cushions. No chairs. Chairs scrape.
        bowl(-3.9f + .32f * k, .83f, -2, .16f, 0x9fd0d8, 0xf0c890);
    }
    // The oven has a quilt too
    box3(5.3f, 0, 2.9f, .5f, 1.25f, .85f, 0x746cac);
    box3(5.3f, 1.25f, 2.9f, .55f, .08f, .9f, LINEN);
    for (int i = 0; i < 12; i++)
        facing(&(Face){4.8f, 2.9f, -1, 0}, -.64f + .43f * (i % 4), .1f + .38f * (i / 4), .012f, .2f, .35f, shade(gay[(i * 5 + i / 4) % 6], .92f));
    limb((V){5.4f, 1.3f, 3.2f}, (V){5.4f, CEILING_AT, 3.2f}, .2f, .2f, 9, 0x5a5490);
    // The cupboard where the noise is kept
    box3(-5.45f, 0, 2.2f, .42f, 1.35f, 1.2f, OAKDARK);
    for (int k = -1; k <= 1; k += 2)
        facing(&(Face){-5.03f, 2.2f, 1, 0}, .58f * k, .12f, .015f, .5f, 1.1f, 0x8a5a86);
    for (int i = 0; i < 5; i++)
        limb((V){-5, 1.2f - .2f * i, 1.4f}, (V){-5, 1.1f - .2f * i, 3}, .02f, .02f, 4, BRASSY);
    taper(-5.4f, 1.35f, 1.8f, .16f, .3f, .3f, 9, BRASSY);
    ball((V){-5.4f, 1.7f, 2.6f}, .22f, 0xc97a8a);
    pane(&west, -1.4f, 0x8a5a86);
    painting(&east, -3, 1.9f, .6f, .8f, 4, OAKDARK);
    rug(0, -1, 1.5f, 0x5a5490, 0xe8d8c4);
}
static void quietScene(const Game *g, float t) {
    int share = tradeShare(&g->p, QUIET_TRADE);
    figure(g, (Guest){5, 6, 1, 5, 4, NIGHTCOAT}, (V){0, 0, 2.9f}, PI, 5, 104);
    int first = nv;
    for (int i = 0; i < 3; i++) // A low light in the oven door
        box3(4.785f, .3f, 2.5f + .4f * i, .012f, .3f, .12f, shade(0xffb45a, .92f + .08f * sinf(t * 2 + i)));
    aglow(first);
    glowPool(QUIET_ROOM, 4, 2.9f, 1.7f, 110, 0xffb45a);
    steam(5.3f, 1.4f, 2.6f, t * .5f, .2f);
    float push = .015f * sinf(t * 9) * (sinf(t * .8f) > .6f); // Something in the noise cupboard would like a word
    facing(&(Face){-5.03f + .03f + push, 2.2f, 1, 0}, 0, .55f, .02f, .16f, .2f, LINEN);
    if (share >= 1) {
        till(-1.7f, 1.03f, 1.8f, g->p.quietTill / DAY_TICKS);
        taper(-1.7f, 1.03f, 1.8f, .2f, .2f, .035f, 9, 0xc97a8a);
    }
    if (share >= 2)
        for (int i = 0; i < 4; i++)
            slipper((V){1 + .3f * i, 1.03f, 1.85f}, .9f, PI + .2f * sinf(t + i), gay[i]);
    if (share >= 3) { // The hatch, and the queue
        Face south = inside(SOUTH_WALL, W, D);
        slab(&south, -3.4f, .3f, .02f, .62f, .55f, .06f, 0xb8a4d8);
        facing(&south, -3.4f, .36f, .09f, .5f, .42f, 0x2c3560);
        for (int i = 0; i < 3; i++) {
            V m = upon(&south, -3.75f + .35f * i, .42f + .03f * sinf(t * 2 + i), .2f);
            ball(m, .1f, i % 2 ? 0xe8906a : 0x9adfd0);
            for (int k = -1; k <= 1; k += 2)
                ball((V){m.x + .045f * k, m.y + .07f, m.z + .06f}, .025f, INKY);
        }
    }
}

// The Newt Nursery
static const Color newtSkin[COTS + 1] = {0xe8906a, 0x9adfd0, 0xd8c05a, 0x6f8f7a};
static void longNewt(V at, float turn, float s, Color c, float t, int eyesOpen) { // Lying down. Nose at the front.
    Stand q = {at, sinf(turn), cosf(turn), s, 1};
    float breathe = 1 + .05f * sinf(t * 1.6f);
    part(&q, (V){0, .3f, -.5f}, (V){0, .34f, .1f}, .26f, .34f * breathe, 10, c);
    part(&q, (V){0, .34f, .1f}, (V){0, .32f, .55f}, .34f * breathe, .26f, 10, shade(c, 1.04f));
    part(&q, (V){0, .3f, .5f}, (V){0, .26f, .92f}, .3f, .17f, 10, shade(c, 1.1f));
    float w = .1f * sinf(t * .9f);
    part(&q, (V){0, .3f, -.45f}, (V){w, .2f, -1}, .24f, .13f, 8, c);
    part(&q, (V){w, .2f, -1}, (V){w * 2.4f + .25f, .1f, -1.45f}, .13f, .03f, 7, shade(c, .92f));
    for (int k = -1; k <= 1; k += 2) {
        for (int i = 0; i < 2; i++) {
            part(&q, (V){.28f * k, .2f, -.3f + .6f * i}, (V){.46f * k, .05f, -.22f + .6f * i}, .08f, .07f, 6, c);
            for (int n = -1; n <= 1; n++)
                part(&q, (V){.46f * k, .05f, -.22f + .6f * i}, (V){(.54f + .02f * n) * k, .03f, -.18f + .6f * i + .08f * n}, .03f, .02f, 4, c);
        }
        for (int i = 0; i < 3; i++) // Frills
            part(&q, (V){.24f * k, .4f + .05f * i, .5f}, (V){.42f * k, .46f + .13f * i, .42f}, .035f, .012f, 4, 0xe8788a);
        bool open = eyesOpen == 2 || (eyesOpen == 1 && k == 1);
        V e = {.17f * k, .5f, .68f};
        if (open) {
            int first = nv;
            ball(in(&q, e.x, e.y + .02f, e.z), .12f * s, 0xfff2b0);
            aglow(first);
            ball(in(&q, e.x * 1.05f, e.y + .04f, e.z + .08f), .06f * s, INKY);
        } else {
            ball(in(&q, e.x, e.y, e.z), .1f * s, shade(c, 1.16f));
            part(&q, (V){e.x - .08f, e.y - .01f, e.z + .095f}, (V){e.x + .08f, e.y - .01f, e.z + .095f}, .014f, .014f, 4, INKY);
        }
    }
    for (int i = 0; i < 4; i++)
        ball(in(&q, .12f * (i % 2 ? 1 : -1), .62f - .03f * i, .1f - .2f * i), .06f * s, shade(c, .8f));
}
static void newtRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    for (int k = 0; k < COTS; k++) {
        float x = -3.2f + 2.3f * k;
        for (int i = 0; i < 4; i++) {
            float a = (i & 1 ? .66f : -.66f), b = (i & 2 ? .4f : -.4f);
            limb((V){x + a, 0, 3.6f + b}, (V){x + a, 1, 3.6f + b}, .05f, .045f, 6, HONEYPINE);
            ball((V){x + a, 1.04f, 3.6f + b}, .07f, gay[k]);
        }
        box3(x, .32f, 3.6f, .66f, .08f, .42f, HONEYPINE);
        box3(x, .4f, 3.6f, .6f, .12f, .38f, LINEN);
        box3(x - .42f, .52f, 3.6f, .16f, .1f, .28f, 0xffffff);
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 5; i++)
                limb((V){x - .44f + .22f * i, .4f, 3.6f + .4f * s}, (V){x - .44f + .22f * i, .8f, 3.6f + .4f * s}, .018f, .018f, 4, LINEN);
        for (int s = -1; s <= 1; s += 2)
            limb((V){x - .66f, .8f, 3.6f + .4f * s}, (V){x + .66f, .8f, 3.6f + .4f * s}, .03f, .03f, 5, HONEYPINE);
        slab(&north, -x, 2, .02f, .4f, .3f, .04f, gay[k]); // Names, in toes
        for (int i = 0; i <= k; i++)
            facing(&north, -x - .1f * k + .2f * i, 2.08f, .07f, .06f, .14f, LINEN);
    }
    // Somebody's great grandmother, along the wall, keeping an eye on them
    const Color skin = 0x4f9a86, belly = 0xffa65a;
    V was = upon(&north, 4.9f, 2.95f, .1f);
    for (int i = 1; i <= 14; i++) {
        const float t = i / 14.f, r = .05f + .21f * sinf(fminf(t * 1.25f, 1.15f) * PI / 2);
        V to = upon(&north, 4.9f - 6.6f * t, 3 + .24f * sinf(t * 9), .1f);
        limb(was, to, i > 1 ? .05f + .21f * sinf(fminf((t - 1 / 14.f) * 1.25f, 1.15f) * PI / 2) : .03f, r, 9, skin);
        if (i > 3 && i % 2)
            ball((V){to.x, to.y + r * .5f, to.z - r * .8f}, .06f, belly); // Spots
        if (i == 6 || i == 12)
            for (int k = -1; k <= 1; k += 2) {
                V knee = upon(&north, 4.9f - 6.6f * t + .16f * k, to.y - .4f, .16f), foot = upon(&north, 4.9f - 6.6f * t + .3f * k, to.y - .5f, .16f);
                limb(to, knee, .1f, .06f, 6, skin);
                for (int j = -1; j <= 1; j++)
                    limb(knee, (V){foot.x, foot.y + .07f * j, foot.z}, .035f, .02f, 4, skin);
            }
        was = to;
    }
    V head = upon(&north, -2.05f, was.y + .05f, .14f);
    limb(was, head, .25f, .3f, 9, skin);
    ball(head, .33f, skin);
    for (int k = 0; k < 2; k++) // Nearly asleep
        limb((V){head.x - .16f + .2f * k, head.y + .06f, head.z - .3f}, (V){head.x - .04f + .2f * k, head.y + .06f, head.z - .31f}, .018f, .018f, 4, INKY);
    limb((V){head.x + .02f, head.y + .24f, head.z}, (V){head.x + .3f, head.y + .62f, head.z - .02f}, .27f, .05f, 9, 0x8f7fc0);
    ball((V){head.x + .33f, head.y + .62f, head.z - .02f}, .09f, LINEN);
    ledge(&north, -4.2f, 1.75f, .85f, OAK); // Warm milk, in order of who shouts
    for (int i = 0; i < 5; i++) {
        V m = upon(&north, -4.85f + .32f * i, 1.8f, .17f);
        taper(m.x, m.y, m.z, .085f, .085f, .22f, 8, LINEN);
        taper(m.x, m.y + .22f, m.z, .085f, .04f, .06f, 8, 0xe8dcc0);
        taper(m.x, m.y + .28f, m.z, .04f, .02f, .07f, 6, gay[i]);
    }
    // The basket
    taper(-4.6f, 0, -2.6f, .45f, .58f, .42f, 13, 0xd9b67a);
    taper(-4.6f, .16f, -2.6f, .53f, .555f, .07f, 13, 0xb8905a);
    // Mobile stars, and a moon with a nightcap
    for (int i = 0; i < 3; i++)
        painting(&west, -.6f + 1.5f * i, 1.8f + .3f * (i % 2), .4f, .5f, i + 2, OAK);
    box3(-5.3f, 0, 2, .5f, .6f, .9f, 0x4f7f70); // Toys, tidied
    for (int i = 0; i < 6; i++)
        ball((V){-5.5f + .3f * (i % 2), .72f + .16f * (i / 4), 1.4f + .4f * (i % 4)}, .17f, gay[i]);
    // Where Old Moss sleeps. It was a sofa.
    box3(5.3f, 0, -1, .65f, .2f, 1.7f, 0x8a5a86);
    box3(5.85f, .2f, -1, .12f, .75f, 1.7f, 0x8a5a86);
    for (int i = 0; i < 3; i++)
        box3(5.2f, .2f, -2.1f + 1.1f * i, .55f, .08f, .52f, i % 2 ? 0xd99cb8 : 0xc97a8a);
    pane(&east, 2.6f, 0x59b6a6);
    pot(4.9f, 4.1f, 1.2f, 1);
    for (int i = 0; i < 9; i++) // Small wet footprints, going everywhere
        for (int k = -1; k <= 1; k += 2)
            taper(-2.6f + .62f * i, .023f, -.6f + 1.1f * sinf(i * .8f) + .13f * k, .06f, .06f, .005f, 5, 0x9fc8c0);
    rug(.6f, -1.6f, 1.4f, 0x4f7f70, 0xffd66e);
}
static void newtScene(const Game *g, float t) {
    const Call *c = &g->call;
    bool all = g->p.visits & NEWTS_TUCKED;
    int watch = all ? MOSS_ASLEEP : mossWatch(c);
    figure(g, (Guest){3, 1, 5, 2, 3, NIGHTCOAT}, (V){3.9f, 0, 2.4f}, PI + .6f, 5, 105);
    longNewt((V){5.05f, watch == MOSS_STIRS ? .3f + .02f * sinf(t * 24) : .28f, -1}, PI + .9f, 1.35f, newtSkin[COTS], t, watch == MOSS_LOOKS);
    if (watch == MOSS_ASLEEP) // Zzz, going up
        for (int i = 0; i < 3; i++) {
            float u = fmodf(t * .3f + i / 3.f, 1), s = .07f + .1f * u, x = 4.2f + .25f * sinf(u * 4 + i), y = 1.3f + 1.3f * u, z = -1.5f;
            limb((V){x - s, y + s, z}, (V){x + s, y + s, z}, .022f, .022f, 4, LINEN);
            limb((V){x + s, y + s, z}, (V){x - s, y - s, z}, .022f, .022f, 4, LINEN);
            limb((V){x - s, y - s, z}, (V){x + s, y - s, z}, .022f, .022f, 4, LINEN);
        }
    else
        glowPool(NEWT_ROOM, 4, -1.4f, 1.5f, watch == MOSS_LOOKS ? 150 : 70, 0xfff2b0);
    int left = 0;
    for (int k = 0; k < COTS; k++) {
        bool in_ = all || c->filed >> k & 1;
        float x = -3.2f + 2.3f * k, peep = in_ ? 0 : .05f * fmaxf(0, sinf(t * 3 + k * 2));
        left += !in_;
        V head = {x - .36f, .7f + peep, 3.6f};
        ball(head, .16f, newtSkin[k]);
        for (int s = -1; s <= 1; s += 2) {
            if (in_)
                limb((V){head.x + .06f, head.y + .06f, 3.6f - .09f * s - .03f}, (V){head.x + .06f, head.y + .06f, 3.6f - .09f * s + .03f}, .014f, .014f, 4, INKY);
            else {
                ball((V){head.x + .07f, head.y + .1f, 3.6f + .08f * s}, .055f, 0xfff2b0);
                ball((V){head.x + .09f, head.y + .1f, 3.6f + .09f * s - .03f}, .028f, INKY);
            }
        }
        if (in_) {
            box3(x + .16f, .52f, 3.6f, .42f, .16f + .012f * sinf(t * 1.6f + k), .37f, gay[k + 2]);
            box3(x - .2f, .56f, 3.6f, .07f, .14f, .38f, LINEN);
        } else { // Cold toes
            limb((V){x - .2f, .58f, 3.6f}, (V){x + .3f, .58f, 3.6f}, .1f, .06f, 7, newtSkin[k]);
            limb((V){x + .3f, .58f, 3.6f}, (V){x + .54f, .6f + .06f * sinf(t * 4 + k), 3.6f}, .05f, .02f, 5, newtSkin[k]);
        }
        // A star over each, turning
        float a = t * .4f + k;
        limb((V){x, CEILING_AT, 3.4f}, (V){x, 3.1f, 3.4f}, .01f, .01f, 3, LINEN);
        for (int i = 0; i < 5; i++) {
            float b = i * 2 * PI / 5;
            tri((V){x + .07f * cosf(b - .6f) * cosf(a), 3 + .07f * sinf(b - .6f), 3.4f + .07f * cosf(b - .6f) * sinf(a)},
                (V){x + .2f * cosf(b) * cosf(a), 3 + .2f * sinf(b), 3.4f + .2f * cosf(b) * sinf(a)},
                (V){x + .07f * cosf(b + .6f) * cosf(a), 3 + .07f * sinf(b + .6f), 3.4f + .07f * cosf(b + .6f) * sinf(a)}, 0xffd66e);
        }
    }
    left -= c->jar;
    for (int i = 0; i < left; i++)
        box3(-4.6f + .05f * i, .4f + .13f * i, -2.6f, .4f - .04f * i, .13f, .34f, gay[COTS + 1 - i]);
    if (c->jar && !all) { // The one you've got, over your arm
        float y = g->p.yaw, sx = sinf(y), cz = cosf(y);
        V m = {g->p.x + .3f * sx + .24f * cz, 1, g->p.z + .3f * cz - .24f * sx};
        ball(m, .22f, gay[2 + (left < 2) + (left < 1)]);
        ball((V){m.x, m.y - .18f, m.z}, .17f, shade(gay[2 + (left < 2) + (left < 1)], .9f));
    }
}

// The Whispering Library
static void moon(const Face *f, float u, float y, float d, float r, int fat) { // From a sliver to all of it
    oval(f, u, y, d, r, r, 0x2c3560);
    float edge = 1 - .5f * (fat + .4f); // How far across the dark comes
    for (int i = 0; i < 10; i++) {
        float a = -PI / 2 + i * PI / 10, b = a + PI / 10;
        V p = upon(f, u + r * .94f * cosf(a), y + r * .94f * sinf(a), d + .015f), q = upon(f, u + r * .94f * cosf(b), y + r * .94f * sinf(b), d + .015f);
        V s = upon(f, u + r * .94f * edge * cosf(a), y + r * .94f * sinf(a), d + .015f), v = upon(f, u + r * .94f * edge * cosf(b), y + r * .94f * sinf(b), d + .015f);
        quad(s, p, q, v, 0xfff0b8);
    }
}
static void bookRow(const Face *f, float u, float y, float half, int seed) {
    float at = u - half;
    for (int i = 0; at < u + half - .12f && i < 24; i++) {
        float w = .05f + .018f * ((i * 7 + seed) % 4), h = .32f + .05f * ((i * 5 + seed) % 4);
        slab(f, at + w, y, .06f, w * .92f, h, .22f, shade(gay[(i * 5 + seed) % 6], .78f + .08f * (i % 3)));
        at += 2 * w;
    }
}
static void bookRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    box3(0, 0, 4.1f, 3.4f, .8f, .5f, 0x474a86);
    box3(0, .8f, 4.1f, 3.5f, .08f, .58f, HONEYPINE);
    for (int i = 0; i < 8; i++)
        facing(&(Face){0, 3.6f, 0, -1}, -2.98f + .85f * i, .1f, .012f, .36f, .6f, i % 2 ? 0x5a5ea0 : 0x51559a);
    for (int s = 0; s < 2; s++) { // Higher up, the ones that only mutter
        slab(&north, 0, 2.55f + .62f * s, 0, 4.4f, .05f, .34f, OAK);
        bookRow(&north, 0, 2.6f + .62f * s, 4.1f, s * 3);
    }
    for (int k = 0; k < 2; k++) {
        const Face *f = k ? &east : &west;
        float u = k ? 2.2f : 1.8f, half = k ? 1.5f : 1.3f; // West counts the other way
        slab(f, u, 0, 0, half, .1f, .45f, OAKDARK);
        for (int s = -1; s <= 1; s += 2)
            slab(f, u + half * s, 0, 0, .06f, 2.35f, .45f, OAKDARK);
        for (int s = 0; s < 4; s++) {
            slab(f, u, .1f + .56f * s, 0, half, .05f, .43f, OAK);
            if (s < 4)
                bookRow(f, u, .15f + .56f * s, half - .1f, s * 5 + k);
        }
    }
    // A chair with a blanket, a lamp and a stack of seven
    box3(4.7f, .08f, -1.6f, .6f, .34f, .6f, 0x8468a6);
    box3(4.65f, .42f, -1.6f, .52f, .14f, .52f, 0xb8a4d8);
    box3(5.2f, .3f, -1.6f, .14f, 1.1f, .62f, 0x8468a6);
    for (int k = -1; k <= 1; k += 2)
        box3(4.7f, .1f, -1.6f + .66f * k, .58f, .58f, .13f, 0x74589a);
    box3(4.35f, .57f, -1.6f, .3f, .05f, .5f, 0xffc55e);
    for (int i = 0; i < 7; i++)
        box3(4.8f + .03f * (i % 2), .11f * i, -3.2f, .28f - .015f * i, .1f, .2f + .02f * (i % 3), shade(gay[i % 6], .85f));
    // The ladder goes along on wheels, and squeaks, so nobody uses it
    for (int k = -1; k <= 1; k += 2)
        limb((V){-4.5f + .25f * k, 0, 3.4f}, (V){-4.5f + .25f * k, 3.4f, 4.6f}, .045f, .045f, 5, HONEYPINE);
    for (int i = 1; i < 9; i++)
        limb((V){-4.75f, .38f * i, 3.4f + .134f * i}, (V){-4.25f, .38f * i, 3.4f + .134f * i}, .03f, .03f, 4, OAK);
    pane(&west, -2.1f, 0x5f5a9c);
    pane(&east, -3.7f, 0x5f5a9c);
    rug(0, -.6f, 1.6f, 0x474a86, 0xe8c878);
}
static void bookScene(const Game *g, float t) {
    bool all = g->p.visits & BOOKS_SORTED;
    figure(g, (Guest){7, 0, 0, 1, 5, NIGHTCOAT}, (V){-4, 0, 1.1f}, PI - .8f, 5, 106);
    static const Color cover[MOON_BOOKS] = {0x3f5a9c, 0x5f4a94, 0x2f7f86, 0x8a4a78, 0x9c6a3a};
    for (int i = 0; i < MOON_BOOKS; i++) {
        int b = all ? i : g->call.book[i];
        float x = -2.6f + 1.3f * i, talk = all ? .01f * sinf(t * 2) : .02f * sinf(t * (3 + b) + b * 2), y = .88f + fabsf(talk);
        box3(x, y, 4, .46f, 1.12f, .2f, cover[b]);
        box3(x, y + .04f, 3.97f, .4f, 1.04f, .2f, shade(cover[b], 1.16f));
        for (int s = 0; s < 2; s++)
            box3(x, y + .1f + .82f * s, 3.96f, .42f, .05f, .2f, BRASSY);
        Face front = {x, 3.76f, 0, -1};
        moon(&front, 0, y + .57f, .015f, .27f, b);
    }
    if (!all)
        for (int i = 0; i < 6; i++) { // Bits of five stories, all at once
            float u = fmodf(t * .17f + i / 6.f, 1), x = -2.6f + 1.3f * (i % 5) + .3f * sinf(u * 5 + i);
            facing(&(Face){x, 3.7f, 0, -1}, 0, 2.05f + .9f * u, .02f, .05f + .05f * (i % 3), .025f, 0xfff0b8);
        }
    int first = nv;
    ball((V){5.3f, 1.75f, -2.6f}, .2f, 0xffe2a0);
    aglow(first);
    limb((V){5.3f, 0, -2.6f}, (V){5.3f, 1.55f, -2.6f}, .03f, .03f, 5, BRASSY);
    glowPool(BOOK_ROOM, 4.6f, -2, 1.6f, 110, 0xffd98a);
}

// Dab's Studio
static void pear(const Face *f, float u, float y, float d, float s, Color c) {
    oval(f, u, y, d, .17f * s, .15f * s, c);
    oval(f, u, y + .16f * s, d + .012f, .1f * s, .12f * s, shade(c, 1.06f));
    facing(f, u, y + .26f * s, d + .02f, .012f * s, .08f * s, OAKDARK);
}
static void framed(const Face *f, float u, float y, float half, float high, Color frame, Color back) {
    slab(f, u, y, .02f, half + .08f, high + .16f, .06f, frame);
    facing(f, u, y + .08f, .09f, half, high, back);
}
static void portrait(const Save *p, const Face *f, float u, float y, float s, int again) {
    static const Color sky[] = {0x8fc8e0, 0xffc88a, 0xd8b8f0, 0xa8dca0};
    Color skin = complexions[p->skin], hair = hairDyes[p->hair], coat = coats[p->coat];
    framed(f, u, y, .5f * s, 1.1f * s, BRASSY, sky[again % 4]);
    y += .08f;
    quad(upon(f, u - .42f * s, y, .1f), upon(f, u + .42f * s, y, .1f), upon(f, u + .2f * s, y + .34f * s, .1f), upon(f, u - .2f * s, y + .34f * s, .1f), coat);
    oval(f, u, y + .34f * s, .112f, .12f * s, .05f * s, 0xffd66e);
    oval(f, u, y + .66f * s, .124f, .27f * s, .29f * s, hair);
    if (p->style % 2)
        for (int k = -1; k <= 1; k += 2)
            oval(f, u + .22f * k * s, y + .48f * s, .118f, .1f * s, .2f * s, hair);
    oval(f, u, y + .6f * s, .136f, .2f * s, .23f * s, skin);
    for (int k = -2; k <= 2; k++) // A fringe
        tri(upon(f, u + (.1f * k - .07f) * s, y + .8f * s, .148f), upon(f, u + (.1f * k + .07f) * s, y + .8f * s, .148f), upon(f, u + .1f * k * s, y + (.68f + .02f * (k & 1)) * s, .148f), hair);
    for (int k = -1; k <= 1; k += 2) {
        oval(f, u + .08f * k * s, y + .6f * s, .15f, .032f * s, .045f * s, INKY);
        oval(f, u + .13f * k * s, y + .52f * s, .147f, .035f * s, .022f * s, 0xff9f90);
    }
    for (int i = 0; i < 4; i++) { // Trying not to laugh
        float a = -.09f + .06f * i, b = a + .06f;
        limb(upon(f, u + a * s, y + (.47f - .02f * cosf(a * 14)) * s, .152f), upon(f, u + b * s, y + (.47f - .02f * cosf(b * 14)) * s, .152f), .009f, .009f, 4, 0x9a4a4a);
    }
}
static void paintRoom(void) {
    Face west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    // The easel, with its back to you, so you can't peek
    for (int k = -1; k <= 1; k += 2)
        limb((V){-1.1f + .5f * k, 0, 2.2f}, (V){-1.1f + .1f * k, 2, 2.4f}, .045f, .035f, 5, HONEYPINE);
    limb((V){-1.1f, 0, 2.8f}, (V){-1.1f, 1.9f, 2.42f}, .045f, .035f, 5, HONEYPINE);
    box3(-1.1f, .85f, 2.32f, .55f, .06f, .12f, OAK);
    box3(-1.1f, .91f, 2.36f, .5f, 1, .035f, LINEN);
    for (int k = 0; k < 2; k++)
        box3(-1.1f, 1 + .78f * k, 2.31f, .5f, .05f, .03f, OAK);
    box3(-1.1f, .95f, 2.31f, .04f, .92f, .03f, OAK);
    // Paint. A good deal of blue.
    box3(-5.2f, 0, -1.4f, .5f, .74f, 1.1f, 0x5f769f);
    box3(-5.2f, .74f, -1.4f, .58f, .06f, 1.18f, LINEN);
    for (int i = 0; i < 9; i++) {
        float z = -2.3f + .5f * (i % 4), x = -5.45f + .35f * (i / 4);
        taper(x, .8f, z, .11f, .12f, .19f, 9, 0xd8dce4);
        taper(x, .98f, z, .1f, .1f, .015f, 9, i < 5 ? 0x4f7fd0 : gay[i % 6]);
        if (i % 3 == 0)
            limb((V){x, .95f, z}, (V){x + .06f, 1.4f, z + .05f}, .014f, .02f, 4, HONEYPINE);
    }
    for (int i = 0; i < 13; i++) // And a good deal of floor
        taper(-3.7f + .5f * (i % 6) + .1f * (i % 3), .012f + .0015f * i, -.4f + .55f * (i % 5) + .2f * (i % 2), .05f + .035f * (i % 3), .05f + .035f * (i % 3), .004f, 8, i % 3 ? 0x4f7fd0 : gay[i % 6]);
    // Pears, and more pears
    static const Color dusk[] = {0xf0c890, 0xd9908a, 0x8a7ab0, 0x4a5488};
    for (int i = 0; i < 4; i++) {
        float u = -1.8f + 1.15f * i;
        framed(&east, u, 1.75f, .42f, .6f, OAK, dusk[i]);
        for (int k = 0; k < 3 - (i > 1) - (i > 2); k++)
            pear(&east, u - .2f + .22f * k + .2f * (i > 2), 2 + .02f * (k % 2), .105f + .025f * (k % 2), .7f, 0xc8d05a);
        facing(&east, u, 1.84f, .1f, .41f, .12f, shade(dusk[i], .7f));
    }
    framed(&east, -3.6f, 1.6f, .55f, .8f, HONEYPINE, 0xf0e4c8);
    oval(&east, -3.6f, 2.15f, .105f, .26f, .26f, 0x4f7fd0); // The sun. People weren't sure.
    for (int i = 0; i < 8; i++)
        limb(upon(&east, -3.6f + .32f * sinf(i * PI / 4), 2.15f + .32f * cosf(i * PI / 4), .11f), upon(&east, -3.6f + .42f * sinf(i * PI / 4), 2.15f + .42f * cosf(i * PI / 4), .11f), .018f, .01f, 4, 0x4f7fd0);
    // One pear, four times. Drawn, blocked in, finished, and then it was lunch
    Face north = inside(NORTH_WALL, W, D);
    for (int i = 0; i < 4; i++) {
        const float u = -2 - 1.1f * i;
        framed(&north, u, 1.85f, .44f, .72f, i == 2 ? BRASSY : OAK, i ? dusk[i - 1] : 0xf6ecd2);
        if (i == 0) {
            for (int k = 0; k < 9; k++) {
                const float a = k * 2 * PI / 9, b = a + 2 * PI / 9;
#define SKETCH(a) upon(&north, u + (.13f + .05f * (cosf(a) < 0)) * sinf(a), 2.2f + .2f * cosf(a), .11f)
                limb(SKETCH(a), SKETCH(b), .012f, .012f, 3, 0x4a5488);
#undef SKETCH
            }
        } else if (i < 3) {
            if (i == 2)
                facing(&north, u, 1.94f, .1f, .43f, .16f, shade(dusk[1], .7f));
            pear(&north, u, 2.06f, .15f, .7f, i == 1 ? 0xa8b84a : 0xd8dc68);
        } else {
            facing(&north, u, 1.94f, .1f, .43f, .16f, shade(dusk[2], .7f));
            limb(upon(&north, u, 2.06f, .11f), upon(&north, u, 2.2f, .11f), .1f, .035f, 7, 0xf0e8b8);
            limb(upon(&north, u, 2.2f, .11f), upon(&north, u, 2.34f, .11f), .035f, .075f, 7, 0xf0e8b8);
            limb(upon(&north, u, 2.34f, .11f), upon(&north, u + .05f, 2.45f, .11f), .014f, .01f, 4, OAKDARK);
        }
    }
    for (int i = 0; i < 4; i++) { // Facing the wall. Dab says they know what they did
        const float u = -1.15f - .1f * i, z = .1f + .1f * i, high = 1.15f - .14f * i;
        quad(upon(&north, u - .42f, .01f, z + .22f), upon(&north, u + .42f, .01f, z + .22f), upon(&north, u + .42f, high, z), upon(&north, u - .42f, high, z), shade(0xe6d9b8, 1 - .05f * i));
        for (int k = -1; k <= 1; k += 2)
            limb(upon(&north, u + .4f * k, .02f, z + .24f), upon(&north, u + .4f * k, high, z + .02f), .025f, .025f, 4, HONEYPINE);
        limb(upon(&north, u - .4f, high, z + .02f), upon(&north, u + .4f, high, z + .02f), .025f, .025f, 4, HONEYPINE);
    }
    box3(3.4f, 0, 4.3f, 1.05f, .8f, .42f, OAK); // The pears themselves
    box3(3.4f, .8f, 4.3f, 1.1f, .06f, .48f, HONEYPINE);
    bowl(3.4f, .86f, 4.25f, .42f, 0x59b6a6, 0x3f8f8c);
    for (int i = 0; i < 5; i++) {
        V m = {3.4f + .2f * sinf(i * 1.3f), 1.15f + .04f * (i % 2), 4.25f + .18f * cosf(i * 1.3f)};
        taper(m.x, m.y, m.z, .11f, .05f, .22f, 7, i % 2 ? 0xc8d05a : 0xdcd878);
    }
    // A model's chair, with a swan on it. She's paper.
    box3(4.6f, 0, -3, .55f, .3f, .55f, 0xd98a7a);
    taper(4.6f, .3f, -3, .4f, .2f, .3f, 7, 0xffffff);
    limb((V){4.4f, .5f, -3}, (V){4.25f, 1, -3}, .08f, .05f, 6, 0xffffff);
    limb((V){4.25f, 1, -3}, (V){4.05f, .95f, -3}, .06f, .02f, 5, 0xff8a3a);
    pane(&west, 2.2f, 0xd98a7a);
    pane(&west, -3.6f, 0xd98a7a);
    for (int i = 0; i < 3; i++) // Canvases, faces to the wall
        limb((V){-5.6f + .1f * i, .02f, 3.2f + .3f * i}, (V){-5.8f + .1f * i, 1.1f, 3.2f + .3f * i}, .02f, .02f, 4, HONEYPINE);
    box3(-5.5f, 0, 3.7f, .07f, 1.05f, .55f, LINEN);
    // The cross
    taper(.8f, .012f, .2f, .85f, .85f, .01f, 16, 0x5f769f);
    taper(.8f, .026f, .2f, .74f, .74f, .01f, 16, 0xf6ead2);
    for (int k = -1; k <= 1; k += 2)
        quad((V){.8f - .4f * k - .07f, .045f, -.2f}, (V){.8f - .4f * k + .07f, .045f, -.2f}, (V){.8f + .4f * k + .07f, .045f + .002f * k, .6f}, (V){.8f + .4f * k - .07f, .045f + .002f * k, .6f}, 0xe85a42);
}
static void paintScene(const Game *g, float t) {
    const Call *c = &g->call;
    Face north = inside(NORTH_WALL, W, D);
    figure(g, (Guest){2, 5, 6, 1, 1, SMITH_APRON}, (V){-2.1f, 0, 2.9f}, PI - .5f, 5, 107);
    if (g->p.visits & PORTRAIT_DONE)
        portrait(&g->p, &north, -.8f, 1.55f, 1.35f, (int)g->p.sunrises + (c->played ? c->played - 1 : 0));
    else { // The best place on the wall, with a bowl of pears in it
        framed(&north, -.8f, 1.55f, .675f, 1.45f, BRASSY, 0xb8c8d8);
        for (int k = 0; k < 3; k++)
            pear(&north, -1.15f + .35f * k, 2.1f + .1f * (k % 2), .105f + .025f * (k % 2), 1.3f, k % 2 ? 0xdcd878 : 0xc8d05a);
        facing(&north, -.8f, 1.65f, .1f, .66f, .3f, 0x8a6a52);
    }
    // The brush goes when there's somebody to paint
    float dabbing = c->clock ? .12f * sinf(t * 13) : 0;
    limb((V){-1.75f, 1.25f + dabbing * .5f, 2.62f}, (V){-1.35f + dabbing, 1.35f + dabbing, 2.48f}, .015f, .02f, 4, HONEYPINE);
    ball((V){-1.33f + dabbing, 1.35f + dabbing, 2.47f}, .04f, 0x4f7fd0);
    if (c->clock) {
        int first = nv; // Nearly there
        for (int i = 0; i < 8; i++)
            ball((V){.8f + .95f * sinf(i * PI / 4), .06f, .2f + .95f * cosf(i * PI / 4)}, .06f, i * STANDING_STILL < c->clock * 8 ? 0xffd66e : 0x8a92a8);
        aglow(first);
    }
}

// The Toy Mender
static void toyBody(int toy, V at, float turn, float t, bool going) {
    Stand q = {at, sinf(turn), cosf(turn), 1, 1};
    float hop = going ? fabsf(sinf(t * (toy == 0 ? 3 : toy == 1 ? 9 : 18))) * (toy == 1 ? .05f : .02f) : 0;
    q.o.y += hop;
    if (toy == 0) { // Snail
        part(&q, (V){0, .07f, -.3f}, (V){0, .07f, .3f}, .04f, .1f, 7, 0xd8c05a);
        part(&q, (V){0, .1f, .26f}, (V){0, .3f, .36f}, .08f, .07f, 7, 0xe8d06a);
        for (int k = -1; k <= 1; k += 2) {
            part(&q, (V){.04f * k, .32f, .36f}, (V){.08f * k, .5f, .4f}, .015f, .012f, 4, 0xe8d06a);
            ball(in(&q, .08f * k, .52f, .4f), .035f, INKY);
        }
        for (int i = 0; i < 4; i++)
            part(&q, (V){-.13f - .01f * i, .3f, -.05f}, (V){.13f + .01f * i, .3f, -.05f}, .25f - .06f * i, .25f - .06f * i, 11, i % 2 ? 0xffc55e : 0xe85a42);
    } else if (toy == 1)
        duck(q.o, 1.15f, turn, 0xffd25a);
    else { // Mouse
        part(&q, (V){0, .11f, -.2f}, (V){0, .12f, .1f}, .11f, .12f, 8, 0x9a9ab8);
        part(&q, (V){0, .12f, .1f}, (V){0, .1f, .3f}, .12f, .025f, 8, 0xaaaac8);
        for (int k = -1; k <= 1; k += 2) {
            part(&q, (V){.09f * k, .24f, .08f}, (V){.09f * k, .24f, .06f}, .07f, .07f, 8, 0xff9fb4);
            ball(in(&q, .06f * k, .16f, .22f), .022f, INKY);
        }
        part(&q, (V){0, .1f, -.2f}, (V){.1f * sinf(t * 6), .16f, -.5f}, .02f, .01f, 4, 0xff9fb4);
        ball(in(&q, 0, .1f, .32f), .025f, 0xff7f9a);
    }
    // The key
    float a = going ? t * -5 : 0;
    V hub = in(&q, 0, toy == 0 ? .3f : .2f, toy == 0 ? -.34f : -.3f), back = in(&q, 0, toy == 0 ? .3f : .2f, toy == 0 ? -.46f : -.42f);
    limb(hub, back, .015f, .015f, 4, BRASSY);
    limb((V){back.x + .1f * q.c * cosf(a), back.y + .1f * sinf(a), back.z - .1f * q.s * cosf(a)}, (V){back.x - .1f * q.c * cosf(a), back.y - .1f * sinf(a), back.z + .1f * q.s * cosf(a)}, .045f, .045f, 5, BRASSY);
}
static const float lane[TOYS] = {-1.4f, .3f, 2};
static void toyRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    // Three little roads, and one bell
    for (int k = 0; k < TOYS; k++) {
        static const Color paint[TOYS] = {0xe85a42, 0xffc55e, 0x9a9ab8};
        float z1 = .3f + .45f * (k - 1);
        for (int i = 0; i < 9; i++) {
            float u = i / 9.f, v = (i + .62f) / 9.f, a = lane[k] + (z1 - lane[k]) * u, b = lane[k] + (z1 - lane[k]) * v;
            quad((V){-3.1f + 5.5f * u, .02f, a - .1f}, (V){-3.1f + 5.5f * v, .02f, b - .1f}, (V){-3.1f + 5.5f * v, .02f, b + .1f}, (V){-3.1f + 5.5f * u, .02f, a + .1f}, paint[k]);
        }
        taper(-3.3f, .01f, lane[k], .42f, .42f, .012f, 14, paint[k]);
        taper(-3.3f, .025f, lane[k], .32f, .32f, .012f, 14, 0xfff0d2);
    }
    taper(3, 0, .3f, .3f, .22f, .2f, 9, 0x3c7a80);
    limb((V){3, .2f, .3f}, (V){3, 1.5f, .3f}, .05f, .045f, 6, BRASSY);
    limb((V){3, 1.5f, .3f}, (V){2.6f, 1.5f, .3f}, .04f, .04f, 5, BRASSY);
    // The bench. Everything on it is halfway to being something.
    box3(-.6f, 0, 4.3f, 2.6f, .85f, .42f, OAK);
    box3(-.6f, .85f, 4.3f, 2.7f, .08f, .5f, HONEYPINE);
    for (int i = 0; i < 5; i++)
        cogwheel((V){-2.8f + .5f * i, 1.1f + .05f * (i % 2), 4.05f}, .14f + .04f * (i % 3), 9, i * .4f, i % 2 ? BRASSY : COPPERY);
    toyBody(2, (V){.3f, .93f, 4.2f}, -2, 0, false);
    ball((V){.95f, 1.08f, 4.2f}, .15f, 0xe85a42);
    limb((V){1.4f, .93f, 4.2f}, (V){1.4f, 1.45f, 4.2f}, .1f, .08f, 7, 0x59b6a6); // A soldier, minus a hat
    ball((V){1.4f, 1.55f, 4.2f}, .1f, 0xffdcb8);
    for (int s = 0; s < 2; s++) { // Shelves of finished ones, all looking at the door
        ledge(&north, 0, 1.9f + .85f * s, 4.4f, OAK);
        for (int i = 0; i < 10; i++) {
            V m = upon(&north, -4 + .88f * i, 1.95f + .85f * s, .18f);
            Color c = gay[(i * 2 + s) % 6];
            switch ((i + s * 2) % 5) {
            case 0:
                taper(m.x, m.y, m.z, .02f, .17f, .13f, 9, c); // A top
                taper(m.x, m.y + .13f, m.z, .17f, .03f, .14f, 9, shade(c, 1.1f));
                break;
            case 1:
                duck(m, .62f, PI, c);
                break;
            case 2: // A bear
                ball((V){m.x, m.y + .13f, m.z}, .13f, 0xb8804a);
                ball((V){m.x, m.y + .32f, m.z}, .1f, 0xc8905a);
                for (int k = -1; k <= 1; k += 2)
                    ball((V){m.x + .08f * k, m.y + .42f, m.z}, .04f, 0xb8804a);
                break;
            case 3: // An engine
                box3(m.x, m.y + .06f, m.z, .2f, .1f, .09f, c);
                box3(m.x + .12f, m.y + .16f, m.z, .07f, .12f, .09f, shade(c, .85f));
                taper(m.x - .12f, m.y + .16f, m.z, .03f, .045f, .12f, 6, INKY);
                break;
            default:
                for (int k = 0; k < 3; k++)
                    box3(m.x, m.y + .13f * k, m.z, .1f - .02f * k, .12f, .1f - .02f * k, gay[(i + k) % 6]);
            }
        }
    }
    // The box
    box3(4.6f, 0, -2.6f, .5f, .75f, .5f, 0x6b4f8c);
    for (int k = 0; k < 3; k++)
        ball((V){4.09f, .22f + .16f * k, -2.6f + .2f * (k - 1)}, .06f, gay[k]);
    limb((V){4.1f, .4f, -2.2f}, (V){3.95f, .4f, -2.2f}, .025f, .025f, 4, BRASSY);
    for (int i = 0; i < 6; i++) // Kites and a hoop
        tri(upon(&east, -.6f + .4f * (i % 3), 2 + .5f * (i / 3), .04f), upon(&east, -.4f + .4f * (i % 3), 2.4f + .5f * (i / 3), .04f), upon(&east, -.2f + .4f * (i % 3), 2 + .5f * (i / 3), .04f), gay[i]);
    pane(&east, 2.9f, 0xc4574a);
    pane(&west, -2.8f, 0xc4574a);
    painting(&west, 3.6f, 1.9f, .55f, .75f, 0, OAK);
    for (int i = 0; i < 5; i++)
        slab(&west, -1.2f + .55f * i, 2.4f + .1f * (i % 2), .04f, .05f, .5f, .04f, gay[i]);
}
static void toyScene(const Game *g, float t) {
    const Call *c = &g->call;
    figure(g, (Guest){0, 4, 5, 0, 2, SMITH_APRON}, (V){4.6f, 0, 2.6f}, PI + .5f, 5, 108);
    bool ringing = false;
    for (int k = 0; k < TOYS; k++) {
        float u = toyAt(k, c->toy[k]), z1 = .3f + .45f * (k - 1);
        bool out = c->toy[k] && u < 1 && c->toy[k] < toyRun(k), back = c->toy[k] > toyRun(k) + TOY_WAITS;
        float turn = atan2f(5.5f, z1 - lane[k]) + (back ? PI : 0);
        ringing |= u >= 1;
        toyBody(k, (V){-3.3f + 5.6f * u, .03f, lane[k] + (z1 - lane[k]) * u}, turn, t, out || back);
    }
    float sway = ringing ? .14f * sinf(t * 16) : 0;
    limb((V){2.6f, 1.48f, .3f}, (V){2.6f + sway * .5f, 1.3f, .3f}, .03f, .1f, 8, BRASSY);
    limb((V){2.6f + sway * .5f, 1.3f, .3f}, (V){2.6f + sway, 1.08f, .3f}, .1f, .2f, 10, 0xffd66e);
    ball((V){2.6f + sway * 1.4f, 1.05f, .3f}, .05f, COPPERY);
    float up = fmaxf(0, sinf(t * .5f + 1)) > .9f ? .1f : 0; // He likes to know who's about
    box3(4.6f, .75f + up, -2.6f, .52f, .06f, .52f, 0x8468a6);
    if (up > 0)
        for (int k = -1; k <= 1; k += 2)
            ball((V){4.08f, .82f, -2.6f + .12f * k}, .04f, 0xffffff);
}

// The Chocolate Tap
static void mug(V m, float s, Color c, bool full) {
    taper(m.x, m.y, m.z, .08f * s, .09f * s, .17f * s, 9, c);
    if (full)
        taper(m.x, m.y + .165f * s, m.z, .075f * s, .075f * s, .01f, 9, CHOCOLATE);
    limb((V){m.x + .09f * s, m.y + .13f * s, m.z}, (V){m.x + .15f * s, m.y + .08f * s, m.z}, .018f * s, .018f * s, 4, c);
    limb((V){m.x + .15f * s, m.y + .08f * s, m.z}, (V){m.x + .08f * s, m.y + .03f * s, m.z}, .018f * s, .018f * s, 4, c);
}
static void cocoaRoom(void) {
    Face west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    counterTop(0x6b4038, HONEYPINE, 0xa86a50, 0x8a5444);
    // The pipes come in from the street, and go round twice because they can
    static const float run[][4] = {{-5.6f, 3.9f, 5.6f, 3.9f}, {5.6f, 3.9f, 5.6f, 3.2f}, {5.6f, 3.2f, -3, 3.2f}, {-3, 3.2f, -3, 2.5f}, {-3, 2.5f, 4.8f, 2.5f}};
    for (int i = 0; i < 5; i++) {
        V a = {run[i][0], run[i][1], 4.72f}, b = {run[i][2], run[i][3], 4.72f};
        limb(a, b, .13f, .13f, 9, i % 2 ? COPPERY : 0xd98a58);
        ball(b, .19f, BRASSY);
    }
    for (int i = 0; i < 8; i++)
        limb((V){-4.6f + 1.25f * i, 3.9f, 4.72f}, (V){-4.5f + 1.25f * i, 3.9f, 4.72f}, .18f, .18f, 9, BRASSY);
    limb((V){4.8f, 2.5f, 4.72f}, (V){4.8f, 2.5f, .8f}, .13f, .13f, 9, 0xd98a58);
    // The tank, the tap and a gauge that only goes up to 'Ooh'
    box3(5, 0, .8f, .55f, .3f, .7f, INKY);
    taper(5, .3f, .8f, .56f, .6f, .5f, 14, COPPERY);
    taper(5, .8f, .8f, .6f, .6f, .7f, 14, 0xd98a58);
    taper(5, 1.5f, .8f, .6f, .2f, .35f, 14, COPPERY);
    for (int k = 0; k < 2; k++)
        taper(5, .55f + .7f * k, .8f, .63f, .63f, .07f, 14, BRASSY);
    limb((V){5, 1.8f, .8f}, (V){5, 2.5f, .8f}, .13f, .13f, 9, BRASSY);
    limb((V){4.45f, .9f, .8f}, (V){4.1f, .9f, .8f}, .06f, .06f, 6, BRASSY);
    limb((V){4.12f, .93f, .8f}, (V){4.12f, .74f, .8f}, .06f, .05f, 6, BRASSY);
    box3(4.2f, .97f, .8f, .03f, .04f, .16f, 0xe85a42);
    Face front = {4.4f, .8f, -1, 0};
    oval(&front, 0, 1.28f, .03f, .19f, .19f, BRASSY);
    oval(&front, 0, 1.28f, .045f, .15f, .15f, LINEN);
    box3(4.12f, 0, .8f, .24f, .44f, .24f, OAK);
    for (int k = 0; k < 2; k++) { // Tables, with somebody's game of draughts still out
        float x = k ? 3.8f : -3.9f, z = k ? -3 : -2;
        table(x, z, .75f, .55f, .74f, HONEYPINE);
        for (int s = -1; s <= 1; s += 2) {
            stool(x + .1f * s, z + .92f * s, .46f, s > 0 ? 0xc4574a : 0x5f769f);
            mug((V){x + .5f * s, .81f, z + .3f * s}, 1.05f, gay[k * 2 + (s > 0)], true);
        }
        for (int i = 0; i < 16; i++)
            box3(x - .21f + .14f * (i % 4), .812f, z - .21f + .14f * (i / 4), .068f, .012f, .068f, (i + i / 4) % 2 ? INKY : LINEN);
        for (int i = 0; i < 5; i++)
            taper(x - .21f + .14f * ((i * 3) % 4), .826f, z - .21f + .14f * (i % 4), .05f, .05f, .03f, 8, i % 2 ? 0xe85a42 : 0xffd66e);
    }
    // Marshmallows, by size
    box3(-5.45f, 0, 2.2f, .42f, .75f, 1.25f, 0x6b4038);
    for (int s = 0; s < 3; s++) {
        slab(&west, -2.2f, .75f + .58f * s, 0, 1.3f, .05f, .5f, HONEYPINE);
        for (int i = 0; i < 5; i++) {
            V m = upon(&west, -3.2f + .5f * i, .8f + .58f * s, .25f);
            jar(m, .15f, .34f, s == 1 ? 0xffc8d4 : s ? 0x8a5444 : 0xfff6ea);
        }
    }
    pane(&west, 1.6f, 0xc4574a);
    painting(&east, -2.2f, 1.9f, .6f, .8f, 5, OAK);
    pane(&east, 3.3f, 0xc4574a);
    rug(0, -1, 1.5f, 0x6b4038, 0xffc8a0);
}
static void cocoaScene(const Game *g, float t) {
    int share = tradeShare(&g->p, COCOA_TRADE);
    figure(g, (Guest){3, 6, 4, 0, 3, SMITH_APRON}, (V){0, 0, 2.9f}, PI, 5, 109);
    mug((V){4.12f, .44f, .8f}, 1.35f, 0x59b6a6, true);
    float drip = fmodf(t * .8f, 1);
    ball((V){4.12f, .74f - .13f * drip * drip, .8f}, .025f, CHOCOLATE);
    steam(4.12f, .75f, .8f, t, .14f);
    Face front = {4.4f, .8f, -1, 0};
    float a = .7f + .25f * sinf(t * 1.7f);
    limb(upon(&front, 0, 1.28f, .06f), upon(&front, .12f * sinf(a), 1.28f + .12f * cosf(a), .06f), .012f, .008f, 4, 0xe85a42);
    // Something goes along the pipe, now and then
    float u = fmodf(t * .12f, 1.6f);
    if (u < 1) {
        float x = -5 + 10 * u;
        limb((V){x - .2f, 3.9f, 4.72f}, (V){x + .2f, 3.9f, 4.72f}, .21f, .21f, 10, 0xe8a070);
    }
    for (int i = 0; i < 3; i++)
        mug((V){.5f + .5f * i, 1.03f, 1.9f}, 1, gay[(i * 2) % 6], true);
    if (share >= 1)
        till(-1.7f, 1.03f, 1.8f, g->p.cocoaTill / DAY_TICKS);
    if (share >= 2) { // The one that goes up the hill
        limb((V){-3, 3.2f, 4.72f}, (V){-4.6f, 3.2f, 4.72f}, .13f, .13f, 9, 0xffc55e);
        limb((V){-4.6f, 3.2f, 4.72f}, (V){-4.6f, CEILING_AT, 4.72f}, .13f, .13f, 9, 0xffc55e);
        ball((V){-4.6f, 3.2f, 4.72f}, .19f, BRASSY);
    }
    if (share >= 3)
        for (int i = 0; i < 12; i++) { // Forty, if you count the ones behind
            float x = -2.6f + .6f * i, sway = .02f * sinf(t * 1.3f + i);
            limb((V){x, 2.48f, 4.58f}, (V){x + sway, 2.25f, 4.55f}, .012f, .012f, 3, BRASSY);
            mug((V){x + sway, 2.06f, 4.52f}, 1.1f, gay[i % 6], false);
        }
    glowPool(COCOA_ROOM, 4, .8f, 1.5f, 110, 0xffa04a);
}

// Outside. These doors were always there. All they needed was a mat and a sign.
static void picture(const Wall *w, int call, float u, float y, float d) {
#define P(a, b) off(w, u + 1.3f * (a), y + 1.3f * (b), d)
    switch (call) {
    case TOAST_WORKS:
        quad(P(-.2f, -.2f), P(.2f, -.2f), P(.2f, .1f), P(-.2f, .1f), TOASTY);
        for (int k = -1; k <= 1; k += 2)
            limb(P(.1f * k, .1f), P(.1f * k, .12f), .13f, .13f, 9, TOASTY);
        panel4(w, u, y + .01f, d + .03f, .1f, .12f, BUTTER);
        break;
    case CHIMNEY_HATS:
        quad(P(-.12f, -.24f), P(.12f, -.24f), P(.12f, -.02f), P(-.12f, -.02f), 0xb8604a);
        quad(P(-.19f, -.04f), P(.19f, -.04f), P(.08f, .17f), P(-.08f, .17f), 0xffc55e);
        limb(off(w, u, y + .26f, d), off(w, u, y + .26f, d + .01f), .08f, .08f, 8, LINEN);
        break;
    case BUBBLE_HOUSE:
        for (int k = 0; k < 3; k++)
            for (int i = 0; i < 8; i++) {
                float r = .13f - .03f * k, a = i * PI / 4, cx = -.12f + .16f * k, cy = -.08f + .13f * (k % 2);
                limb(P(cx + r * sinf(a), cy + r * cosf(a)), P(cx + r * sinf(a + PI / 4), cy + r * cosf(a + PI / 4)), .018f, .018f, 4, 0xe4fafa);
            }
        break;
    case QUIET_KITCHEN: // A finger to somebody's lips
        limb(off(w, u, y, d), off(w, u, y, d + .005f), .25f, .25f, 12, 0xffdcb8);
        for (int k = -1; k <= 1; k += 2)
            limb(off(w, u + .1f * k - .04f, y + .1f, d + .02f), off(w, u + .1f * k + .04f, y + .1f, d + .02f), .015f, .015f, 4, INKY);
        limb(off(w, u, y - .24f, d + .04f), off(w, u, y - .02f, d + .04f), .035f, .03f, 5, 0xc98a6a);
        break;
    case NEWT_NURSERY:
        limb(P(-.22f, -.05f), P(.06f, .02f), .03f, .1f, 7, 0xe8906a);
        limb(P(.06f, .02f), P(.24f, .06f), .11f, .07f, 7, 0xf0a07a);
        for (int k = -1; k <= 1; k += 2)
            limb(P(-.02f + .1f * k, -.02f), P(-.04f + .12f * k, -.17f), .025f, .02f, 4, 0xe8906a);
        break;
    case BOOK_HOUSE:
        for (int k = -1; k <= 1; k += 2)
            quad(P(0, -.16f), P(.24f * k, -.1f), P(.24f * k, .16f), P(0, .1f), k > 0 ? LINEN : 0xe8d8b8);
        limb(P(0, -.16f), P(0, .1f), .014f, .014f, 4, INKY);
        break;
    case PAINT_HOUSE:
        quad(P(-.22f, -.18f), P(.22f, -.18f), P(.22f, .2f), P(-.22f, .2f), BRASSY);
        quad(off(w, u - .2f, y - .15f, d + .015f), off(w, u + .2f, y - .15f, d + .015f), off(w, u + .2f, y + .18f, d + .015f), off(w, u - .2f, y + .18f, d + .015f), 0x8fc8e0);
        limb(off(w, u, y - .02f, d + .02f), off(w, u, y - .02f, d + .025f), .1f, .1f, 9, 0xffdcb8);
        break;
    case TOY_HOUSE: // A duck with a key in it
        limb(P(-.12f, -.06f), P(.08f, -.04f), .12f, .14f, 8, 0xffd25a);
        limb(P(.12f, .1f), P(.13f, .11f), .09f, .09f, 8, 0xffd25a);
        limb(P(.2f, .1f), P(.28f, .08f), .03f, .012f, 4, 0xff8a3a);
        limb(P(-.26f, .02f), P(-.18f, -.02f), .05f, .015f, 5, LINEN);
        break;
    default: // Something hot
        quad(P(-.15f, -.2f), P(.13f, -.2f), P(.16f, .06f), P(-.18f, .06f), 0xe85a42);
        limb(P(.15f, .02f), P(.25f, -.05f), .02f, .02f, 4, 0xe85a42);
        limb(P(.25f, -.05f), P(.14f, -.13f), .02f, .02f, 4, 0xe85a42);
        for (int k = -1; k <= 1; k++)
            limb(P(.09f * k, .1f), P(.09f * k + .03f, .22f), .015f, .01f, 4, LINEN);
    }
#undef P
}
void visitFront(int call) {
    const Site *site = sites + callDoor(call);
    float turn = callFacing(call);
    bool wall = call < EMBER_END; // Everywhere else the walls lean, so the sign has a post
    Wall w = {{site->x - .9f * sinf(turn), 0, site->z - .9f * cosf(turn)}, sinf(turn), cosf(turn)};
    const Decor *c = visitDecor + call - FIRST_VISIT;
    for (int k = 0; k < 2; k++) {
        float r = 1 - .3f * k, y = .05f + .012f * k, m = .75f;
        quad(off(&w, -.62f * r, y, m - .36f * r), off(&w, .62f * r, y, m - .36f * r), off(&w, .62f * r, y, m + .36f * r), off(&w, -.62f * r, y, m + .36f * r), k ? c->trim : c->panel);
    }
    float side = wall ? 0 : 1.3f, high = wall ? 2.84f : 1.95f, d = wall ? .15f : .5f;
    if (wall) {
        limb(off(&w, -.42f, high + .42f, d + .01f), off(&w, .42f, high + .42f, d + .01f), .035f, .035f, 5, INKY);
        for (int k = -1; k <= 1; k += 2)
            limb(off(&w, .36f * k, high + .42f, 0), off(&w, .36f * k, high + .42f, d + .03f), .03f, .03f, 4, INKY);
    } else {
        limb(off(&w, side, 0, d - .06f), off(&w, side, high + .5f, d - .06f), .06f, .05f, 6, OAK);
        ball(off(&w, side, high + .55f, d - .06f), .08f, BRASSY);
        V lamp = off(&w, side, high + .98f, d - .06f); // And a light on top, because it's always evening
        int first = nv;
        taper(lamp.x, lamp.y - .3f, lamp.z, .08f, .12f, .24f, 6, 0xffd98a);
        aglow(first);
        taper(lamp.x, lamp.y - .06f, lamp.z, .16f, .03f, .14f, 6, INKY);
    }
    panel4(&w, side, high - .4f, d, .56f, .76f, HONEYPINE);
    panel4(&w, side, high - .35f, d + .015f, .5f, .66f, shade(c->panel, .8f));
    if (!wall)
        quad(off(&w, side + .56f, high - .4f, d - .012f), off(&w, side - .56f, high - .4f, d - .012f), off(&w, side - .56f, high + .36f, d - .012f), off(&w, side + .56f, high + .36f, d - .012f), OAK); // For whoever comes the other way
    picture(&w, call, side, high - .02f, d + .04f);
}
void visitRoom(int call) {
    static void (*const furnish[FAR_CALLS])(void) = {toastRoom, hatRoom, bubbleRoom, quietRoom, newtRoom, bookRoom, paintRoom, toyRoom, cocoaRoom};
    int k = call - FIRST_VISIT;
    roomShell(visitDecor + k, W, D);
    papered(W, D, visitDecor[k].wall, sprigs[k]);
    doorway2(W, D, TOAST_ROOM + k);
    furnish[k]();
}
void visitScene(const Game *g, int call) {
    static void (*const live[FAR_CALLS])(const Game *, float) = {toastScene, hatScene, bubbleScene, quietScene, newtScene, bookScene, paintScene, toyScene, cocoaScene};
    live[call - FIRST_VISIT](g, g->poseTime * DT);
    roomLamps(g->p.area, visitDecor[call - FIRST_VISIT].panel);
}
