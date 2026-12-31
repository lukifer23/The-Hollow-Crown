#if defined(__APPLE__)
#include "DFInterior.h"
#endif
#include "callroom.h"
#include "millfront.h"

// Eight rooms behind eight doors that had been there all along. The mills are
// all wood and wheels, and the shops in the trees still have the tree in them.
enum { COPPERY = 0xc8784a };
static const Decor parlorDecor[PARLORS] = {
    {0xf4e6c6, 0x9a6a44, 0xfff4dc, 0xb48a5c}, // The White Windmill
    {0xc2e2ea, 0x416775, 0xf4f0dc, 0x9c8468}, // The Sock Mill
    {0xffd9b0, 0xa8563a, 0xffecc4, 0x82503c}, // The Crumb Bakery
    {0xb8dcd6, 0x2f6a70, 0xf0c878, 0x7a4c3e}, // The Lute Maker's
    {0xe6c4e0, 0x7a4678, 0xfff0e4, 0x86604e}, // Raincoat Row
    {0xcfe0b4, 0x4f6f46, 0xf6e4b0, 0x80583c}, // The Bookbinder's
    {0xb4d4e6, 0x355a86, 0xf6ecd2, 0x94785c}, // The Three Buckets
    {0xffe09a, 0xc4574a, 0xfff6e0, 0xa06c48}  // The Knock-Knock House
};
static const Color flecks[PARLORS] = {0xfff6e2, 0xe0f4f8, 0xffeccc, 0xd8f0ea, 0xf6e2f2, 0xe6f2d2, 0xd4eaf6, 0xfff2cc};
static const Color sackColor[SACKS] = {0xe85a42, 0xffd23e, 0x6fbf6a, 0x5a9fe0};
static const Color dye[VATS] = {0xe04a3c, 0xffcf38, 0x3f82d8};

static void barrelAt(float x, float z, float s, Color c) {
    taper(x, 0, z, .3f * s, .36f * s, .36f * s, 10, c);
    taper(x, .36f * s, z, .36f * s, .3f * s, .36f * s, 10, c);
    for (int k = 0; k < 2; k++)
        taper(x, (.12f + .42f * k) * s, z, .345f * s, .355f * s, .05f * s, 10, BRASSY);
}
// The inside of a big tree: ribs up the walls that lean in at the top.
static void treeRibs(Color bark) {
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 2; i++) {
            float z = -3.2f + 7.4f * i;
            limb((V){(W - .05f) * k, 0, z}, (V){(W - .16f) * k, 2.6f, z}, .3f, .2f, 7, bark);
            limb((V){(W - .16f) * k, 2.6f, z}, (V){(W - 1.3f) * k, CEILING_AT, z * .8f}, .2f, .14f, 7, shade(bark, 1.1f));
        }
}
static void mouse(V m, float s, float turn, Color c, float t) {
    Stand q = {m, sinf(turn), cosf(turn), s, 1 + .04f * sinf(t * 2.4f)};
    part(&q, (V){0, .1f, -.1f}, (V){0, .11f, .1f}, .11f, .08f, 8, c);
    part(&q, (V){0, .14f, .14f}, (V){0, .13f, .25f}, .075f, .02f, 7, c);
    part(&q, (V){0, .06f, -.18f}, (V){.12f, .03f, -.4f}, .015f, .006f, 4, 0xffb4b4);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.055f * k, .2f, .12f}, (V){.06f * k, .21f, .1f}, .05f, .045f, 7, 0xffc4c4);
        part(&q, (V){.035f * k, .155f, .19f}, (V){.037f * k, .157f, .2f}, .012f, .012f, 4, INKY);
    }
}

// The White Windmill
static void sackAt(V m, Color band, float squash) {
    taper(m.x, m.y, m.z, .34f, .42f, .3f * squash, 9, 0xe2cfa4);
    taper(m.x, m.y + .3f * squash, m.z, .42f, .2f, .42f * squash, 9, 0xecdcb6);
    taper(m.x, m.y + .72f * squash, m.z, .14f, .14f, .07f, 8, band);
    taper(m.x, m.y + .79f * squash, m.z, .13f, .24f, .16f, 8, 0xe2cfa4);
}
static void millRoom(void) {
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
    // A hundred harvests, one jar from each. All of them are here, if you'd like to count.
    for (int s = 0; s < 4; s++) {
        ledge(&north, -1.4f, 1.15f + .72f * s, 4.2f, OAK);
        for (int i = 0; i < 25; i++) {
            static const Color grain[] = {0xf0c25a, 0xe0a63a, 0xffdf8a, 0xc98a3c, 0xf6e0a8};
            V m = upon(&north, -5.4f + .333f * i, 1.2f + .72f * s, .17f);
            taper(m.x, m.y, m.z, .115f, .115f, .26f, 6, grain[(i * 7 + s * 3) % 5]);
            taper(m.x, m.y + .26f, m.z, .12f, .1f, .06f, 6, (i + s) % 9 ? OAK : 0xe85a42);
        }
    }
    // The bedstone, and the post that comes down from the sails
    taper(3.7f, 0, 3.4f, 1.15f, 1.15f, .5f, 16, 0x8d8894);
    taper(3.7f, .5f, 3.4f, 1.2f, 1.2f, .06f, 16, OAK);
    limb((V){3.7f, .9f, 3.4f}, (V){3.7f, CEILING_AT, 3.4f}, .15f, .15f, 8, OAKDARK);
    for (int k = -1; k <= 1; k += 2)
        box3(3.7f + 1.35f * k, 0, 4.2f, .09f, 3.2f, .09f, OAKDARK);
    box3(3.7f, 3.2f, 4.2f, 1.5f, .16f, .12f, OAKDARK);
    box3(3.7f, 2.2f, 3.9f, .5f, .7f, .5f, HONEYPINE); // The hopper
    taper(3.7f, 1.65f, 3.9f, .12f, .6f, .55f, 4, HONEYPINE);
    // Beams, and a hoist
    for (int k = 0; k < 3; k++)
        box3(0, 4.6f, -3 + 3 * k, W, .24f, .13f, OAKDARK);
    limb((V){-2.2f, 4.6f, 0}, (V){-2.2f, 3.1f, 0}, .025f, .025f, 4, 0xd9b67a);
    ball((V){-2.2f, 3.05f, 0}, .09f, BRASSY);
    pane(&east, 2.9f, 0x5a9fe0);
    pane(&west, -3.4f, 0x5a9fe0);
    painting(&east, .2f, 2.4f, .5f, .75f, 1, OAK);
    table(-4.3f, 3.8f, .9f, .55f, .74f, HONEYPINE);
    for (int i = 0; i < 3; i++) { // The first loaf's for the birds
        V m = {-4.8f + .5f * i, .81f, 3.8f};
        limb((V){m.x - .14f, m.y + .1f, m.z}, (V){m.x + .14f, m.y + .1f, m.z}, .12f, .12f, 7, i % 2 ? 0xd9964a : 0xe6ab5c);
    }
    limb((V){5.4f, 0, -3.4f}, (V){5.5f, 1.7f, -3.8f}, .03f, .03f, 5, HONEYPINE); // A broom that has given up
    taper(5.4f, 0, -3.4f, .22f, .06f, .4f, 7, 0xe0b45c);
    pot(-5.2f, -4, .9f, 1);
    rug(.2f, -1.6f, 1.4f, 0x5a9fe0, 0xfff4dc);
}
static void millScene(const Game *g, float t) {
    const Call *c = &g->call;
    figure(g, (Guest){0, 2, 4, 1, 3, SMITH_APRON}, (V){0, 0, 1.6f}, PI, 5, 111);
    float turn = t * .5f;
    taper(3.7f, .58f, 3.4f, 1.05f, 1.05f, .32f, 16, 0xa9a4ae);
    for (int i = 0; i < 6; i++) {
        float a = turn + i * PI / 3;
        limb((V){3.7f + .2f * sinf(a), .91f, 3.4f + .2f * cosf(a)}, (V){3.7f + sinf(a), .91f, 3.4f + cosf(a)}, .03f, .03f, 3, 0x7d7884);
    }
    cogwheel((V){3.7f, 3.9f, 3.55f}, .62f, 14, t * .5f, HONEYPINE);
    // The scale. The beam only moves for a mouse.
    bool woke = g->p.parlors & MOUSE_WOKEN;
    float x = 3.9f, z = -.7f, tip = c->clock ? .3f * fminf(1, c->clock / 14.f) : .02f * sinf(t * 1.6f);
    int low = c->clock && (c->filed & ((1u << c->jar) - 1)) ? 1 : -1; // The lower number goes on the left
    tip *= low;
    box3(x, 0, z, .5f, .12f, .4f, OAK);
    limb((V){x, .1f, z}, (V){x, 1.72f, z}, .07f, .05f, 7, BRASSY);
    ball((V){x, 1.78f, z}, .09f, BRASSY);
    limb((V){x - .85f * cosf(tip), 1.65f + .85f * sinf(tip), z}, (V){x + .85f * cosf(tip), 1.65f - .85f * sinf(tip), z}, .04f, .04f, 6, BRASSY);
    int placed = 0;
    for (int s = -1; s <= 1; s += 2) {
        float px = x + .85f * s * cosf(tip), py = 1.65f - .85f * s * sinf(tip);
        for (int k = -1; k <= 1; k += 2)
            limb((V){px, py, z}, (V){px + .34f * k, py - 1.1f, z}, .012f, .012f, 3, BRASSY);
        taper(px, py - 1.14f, z, .3f, .42f, .06f, 12, BRASSY);
        for (int k = placed; k < SACKS; k++)
            if (c->filed >> k & 1) {
                sackAt((V){px, py - 1.08f, z}, sackColor[k], .8f);
                placed = k + 1;
                break;
            }
    }
    for (int k = 0; k < SACKS; k++) {
        if (c->filed >> k & 1)
            continue;
        V m = {-5.1f, 0, -2.4f + 1.4f * k};
        bool hers = c->ready && k == c->jar;
        sackAt(m, sackColor[k], 1 + (hers && !woke ? .025f * fmaxf(0, sinf(t * 2.2f)) : 0)); // Somebody's breathing
        if (hers && woke)
            mouse((V){m.x + .1f, .93f, m.z}, 1.1f, PI / 2 + .3f * sinf(t * .7f), 0xfffaf0, t);
    }
}

// The Sock Mill
static void sock(V m, float s, int kind, float swing) {
    static const Color wool[] = {0xe85a42, 0x6fbf6a, 0x5a5ec0}, mark[] = {0xffe2a0, 0xfff4e0, 0xffd23e};
    V heel = {m.x + swing, m.y - .42f * s, m.z}, toe = {heel.x + .24f * s, heel.y - .07f * s, m.z - .05f};
    limb(m, heel, .1f * s, .1f * s, 7, wool[kind]);
    limb(heel, toe, .105f * s, .08f * s, 7, wool[kind]);
    ball(toe, .085f * s, mark[kind]);
    taper(m.x, m.y - .02f, m.z, .115f * s, .115f * s, .09f * s, 7, mark[kind]);
    for (int i = 0; i < 3; i++) {
        V p = {m.x + swing * (.25f + .25f * i), m.y - (.12f + .11f * i) * s, m.z - .1f * s};
        if (kind == 0)
            limb((V){p.x - .1f * s, p.y, p.z + .03f}, (V){p.x + .1f * s, p.y, p.z + .03f}, .02f * s, .02f * s, 4, mark[0]);
        else
            ball((V){p.x + (i % 2 ? .04f : -.04f) * s, p.y, p.z}, (kind == 1 ? .035f : .026f) * s, mark[kind]);
    }
}
static float drumX(int k) {
    return -4 + 1.6f * k;
}
static void drumRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D), east = inside(EAST_WALL, W, D);
    box3(0, 0, 4.45f, 5.2f, 2.35f, .5f, 0x5f8c9c);
    box3(0, 2.35f, 4.45f, 5.3f, .12f, .58f, HONEYPINE);
    box3(0, 0, 3.94f, 5.2f, .22f, .03f, 0x3c5f6c);
    for (int k = 0; k < DRUMS; k++) {
        limb((V){drumX(k), 1.25f, 3.98f}, (V){drumX(k), 1.25f, 3.84f}, .62f, .6f, 16, BRASSY);
        limb((V){drumX(k), 1.25f, 3.85f}, (V){drumX(k), 1.25f, 3.83f}, .5f, .5f, 16, 0x2a4450);
        for (int i = 0; i < 6; i++)
            ball((V){drumX(k) + .56f * sinf(i * PI / 3), 1.25f + .56f * cosf(i * PI / 3), 3.83f}, .035f, 0xfff0c4);
        limb((V){drumX(k), 2.45f, 4.6f}, (V){drumX(k), 3.1f, 4.6f}, .07f, .07f, 6, COPPERY);
    }
    limb((V){-5.4f, 3.1f, 4.6f}, (V){5.4f, 3.1f, 4.6f}, .1f, .1f, 7, COPPERY);
    limb((V){5.4f, 3.1f, 4.6f}, (V){5.6f, 3.1f, 1.2f}, .1f, .1f, 7, COPPERY);
    // Two washing lines right across, and every sock on them is an odd one
    for (int s = 0; s < 2; s++) {
        float z = -.2f + 1.6f * s;
        for (int i = 0; i < 8; i++) {
            float a = -1 + i * .25f, b = a + .25f;
            limb((V){5.9f * a, 3.6f + .5f * a * a, z}, (V){5.9f * b, 3.6f + .5f * b * b, z}, .014f, .014f, 3, LINEN);
        }
    }
    taper(-4.4f, 0, -2.7f, .55f, .8f, .6f, 12, 0xc99a5c);
    taper(-4.4f, .54f, -2.7f, .84f, .84f, .09f, 12, 0xe0b878);
    for (int i = 0; i < 11; i++)
        ball((V){-4.4f + .5f * sinf(i * 2.4f) * (.4f + .055f * i), .68f + .07f * (i % 3), -2.7f + .5f * cosf(i * 2.4f) * (.4f + .055f * i)}, .17f, gay[i % 6]);
    pane(&west, 2.2f, 0x59b6a6);
    pane(&east, -2.6f, 0x59b6a6);
    painting(&west, -1.2f, 2.3f, .5f, .7f, 0, OAK);
    // Three whole pairs, on a line of their own, and a letter about it
    slab(&east, 1.3f, 2.5f, .02f, .95f, .07f, .06f, OAK);
    for (int i = 0; i < 6; i++) {
        const float u = .55f + .3f * i - .06f * (i % 2);
        const Color c = gay[(i / 2) * 2];
        limb(upon(&east, u, 2.5f, .1f), upon(&east, u, 2.14f, .1f), .06f, .055f, 7, c);
        limb(upon(&east, u, 2.14f, .1f), upon(&east, u + .11f, 2.1f, .11f), .057f, .045f, 7, c);
        limb(upon(&east, u, 2.5f, .1f), upon(&east, u, 2.42f, .1f), .066f, .066f, 7, LINEN);
    }
    slab(&east, 1.3f, 1.42f, .02f, .3f, .4f, .025f, 0xf6ecd2);
    for (int i = 0; i < 4; i++)
        slab(&east, 1.28f + .02f * (i % 2), 1.7f - .07f * i, .05f, .22f - .05f * (i == 3), .015f, .008f, 0x4a5488);
    ball(upon(&east, 1.3f, 1.8f, .05f), .03f, 0xc4574a);
    for (int i = 0; i < 4; i++) // Soap, in bricks
        box3(3.6f + .34f * i, (i % 2) * .16f, -3.9f, .16f, .15f, .22f, i % 2 ? 0xfff0c0 : 0xf6d8e6);
    slab(&north, 0, 4.1f, 0, 1.1f, .5f, .06f, HONEYPINE);
    rug(0, .4f, 1.8f, 0x59b6a6, 0xf4f0dc);
}
static void drumScene(const Game *g, float t) {
    const Call *c = &g->call;
    figure(g, (Guest){3, 4, 2, 3, 1, BEACH_COAT}, (V){-4.9f, 0, .4f}, PI / 2, 5, 112);
    for (int s = 0; s < 2; s++)
        for (int i = 0; i < 7; i++) {
            float a = -.84f + .28f * i;
            sock((V){5.9f * a, 3.52f + .5f * a * a, -.2f + 1.6f * s}, .75f, (i * 2 + s) % 3, .05f * sinf(t * 1.3f + i + s * 2));
        }
    for (int k = 0; k < DRUMS; k++) {
        float x = drumX(k);
        bool matched = c->filed >> k & 1, open = matched || c->open == k + 1 || c->pair == k + 1;
        if (!open) { // Round and round, with something in the suds
            limb((V){x, 1.25f, 3.82f}, (V){x, 1.25f, 3.8f}, .47f, .47f, 14, 0x9fdcf0);
            for (int i = 0; i < 5; i++) {
                float a = t * 1.8f + i * 1.256f + k;
                ball((V){x + .27f * sinf(a), 1.25f + .27f * cosf(a), 3.79f}, .07f + .02f * (i % 2), 0xf4fcff);
            }
            continue;
        }
        sock((V){x - .06f, 1.56f, 3.7f}, 1.25f, drumSock(c, k), .03f * sinf(t * 3 + k));
        if (matched) {
            int first = nv;
            ball((V){x, 2, 3.75f}, .07f, 0xffe08a);
            aglow(first);
        }
    }
    // The end of the river wheel, with a handle on
    Face e = {5.3f, 1.2f, -1, 0};
    box3(5.55f, 0, 1.2f, .35f, 1.2f, .95f, HONEYPINE);
    for (int i = 0; i < 8; i++) {
        float a = t * .7f + i * PI / 4, b = a + PI / 4;
        limb(upon(&e, 0, 1.5f, .1f), upon(&e, .8f * sinf(a), 1.5f + .8f * cosf(a), .1f), .04f, .04f, 4, OAK);
        limb(upon(&e, .8f * sinf(a), 1.5f + .8f * cosf(a), .1f), upon(&e, .8f * sinf(b), 1.5f + .8f * cosf(b), .1f), .06f, .06f, 5, OAKDARK);
    }
    ball(upon(&e, .55f * sinf(t * .7f), 1.5f + .55f * cosf(t * .7f), .22f), .09f, 0xe85a42);
}

// The Crumb Bakery
static void cake(V m, bool hers) {
    taper(m.x, m.y, m.z, .3f, .33f, .14f, 14, 0xd9964a);
    taper(m.x, m.y + .14f, m.z, .31f, .27f, .04f, 14, 0xf0bc66);
    for (int i = 0; i < 6; i++) {
        float a = i * PI / 3;
        limb((V){m.x + .06f * sinf(a), m.y + .185f, m.z + .06f * cosf(a)}, (V){m.x + .2f * sinf(a), m.y + .185f, m.z + .2f * cosf(a)}, .02f, .012f, 4, 0xb8743c);
    }
    // The bite, on the side that you're on
    if (!hers) {
        ball((V){m.x + .04f, m.y + .1f, m.z - .3f}, .17f, 0x6b3a2c);
        ball((V){m.x + .06f, m.y + .1f, m.z - .4f}, .1f, 0xffe9a8);
        box3(m.x - .05f, m.y + .1f, m.z - .43f, .025f, .1f, .03f, 0xd9964a); // The gap in his teeth
        return;
    }
    for (int i = -3; i <= 3; i++)
        ball((V){m.x + .07f * i, m.y + .13f, m.z - .3f + .012f * i * i}, .036f, 0xfff4cc);
    for (int i = 0; i < 9; i++) // Silver dust
        ball((V){m.x - .32f + .08f * i, m.y + .015f, m.z - .42f + .06f * ((i * 5) % 3)}, .016f, 0xe8f2ff);
}
static void crumbRoom(void) {
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D);
    treeRibs(0x8a5644);
    box3(0, 0, 2.2f, 3.7f, .95f, .42f, 0xb5573f);
    box3(0, .95f, 2.2f, 3.85f, .08f, .52f, HONEYPINE);
    for (int i = 0; i < 9; i++)
        box3(-3.2f + .8f * i, .12f, 1.77f, .3f, .7f, .02f, i % 2 ? 0xffd79a : 0xcc6a4c);
    for (int s = 0; s < 3; s++) { // Mooncakes, all the way up
        ledge(&north, .4f, 1.45f + .75f * s, 4.4f, OAK);
        for (int i = 0; i < 12; i++) {
            V m = upon(&north, -3.7f + .74f * i, 1.5f + .75f * s, .18f);
            if ((i + s) % 5 == 4)
                jar(m, .13f, .32f, gay[(i + s) % 6]);
            else if (s) { // The bottom shelf sells first. See crumbScene.
                taper(m.x, m.y, m.z, .22f, .24f, .12f, 10, 0xc98646);
                taper(m.x, m.y + .12f, m.z, .23f, .2f, .04f, 10, 0xe8b058);
            }
        }
    }
    // An oven with a smile
    box3(-5.3f, 0, .4f, .7f, 2.1f, 1.15f, 0xb8604a);
    for (int i = 0; i < 5; i++)
        for (int k = 0; k < 3; k++)
            box3(-4.6f, .2f + .38f * i, -.35f + .75f * k + .2f * (i % 2), .012f, .3f, .32f, (i + k) % 3 ? 0xc46c52 : 0xa9523e);
    limb((V){-5.4f, 2.1f, .4f}, (V){-5.4f, CEILING_AT, .4f}, .3f, .22f, 9, 0x9a4e3c);
    table(-4.4f, -3, .8f, .6f, .74f, HONEYPINE);
    for (int i = 0; i < 5; i++)
        ball((V){-4.9f + .25f * i, .87f, -3 + .15f * (i % 2)}, .11f, 0xfff0d0);
    limb((V){-4.9f, .9f, -3.4f}, (V){-4, .9f, -3.4f}, .07f, .07f, 7, HONEYPINE);
    pane(&east, 2.6f, 0xffb070);
    painting(&east, -2.7f, 2.2f, .55f, .55f, 2, BRASSY);
    pot(4.9f, -4, 1, 1);
    rug(0, -1, 1.7f, 0xa8563a, 0xffecc4);
}
static void crumbScene(const Game *g, float t) {
    const Call *c = &g->call;
    figure(g, (Guest){2, 3, 5, 4, 4, SMITH_APRON}, (V){5, 0, -.6f}, -PI / 2, 5, 113);
    for (int k = 0; k < CAKES; k++) {
        V m = {-2.8f + 1.4f * k, 1.07f, 2.1f};
        taper(m.x, 1.03f, m.z, .3f, .46f, .04f, 14, LINEN);
        cake(m, c->ready && k == c->jar);
    }
    // Fresh at six. By supper it's crumbs
    Face north = inside(NORTH_WALL, W, D);
    const int hour = localMinute(&g->p) / 60, left = hour < 6 ? 1 : (int)clamp(16 - hour, 1, 10);
    for (int i = 0, n = 0; i < 12 && n < left; i++) {
        V m = upon(&north, -3.7f + .74f * ((i * 7) % 12), 1.5f, .18f);
        if (((i * 7) % 12) % 5 == 4)
            continue;
        taper(m.x, m.y, m.z, .22f, .24f, .12f, 10, 0xc98646);
        taper(m.x, m.y + .12f, m.z, .23f, .2f, .04f, 10, 0xe8b058);
        n++;
    }
    int first = nv;
    for (int i = 0; i < 5; i++) { // The fire
        float a = .1f * sinf(t * 7 + i * 2);
        limb((V){-4.75f, .3f, -.1f + .25f * i}, (V){-4.72f, .75f + .15f * sinf(t * 9 + i * 1.7f), -.1f + .25f * i + a}, .11f, 0, 5, i % 2 ? 0xffb040 : 0xff7a3a);
    }
    aglow(first);
    archBand(&(Face){-4.6f, .4f, 1, 0}, 0, .25f, .02f, .72f, .16f, false, 0xe8b070);
    glowPool(CRUMB_ROOM, -3.6f, .4f, 1.7f, 130, 0xffa04a);
    // A lamp over the counter, and somebody round who's very fond of it
    limb((V){0, CEILING_AT, 2.2f}, (V){0, 3.5f, 2.2f}, .02f, .02f, 4, INKY);
    first = nv;
    ball((V){0, 3.25f, 2.2f}, .22f, 0xfff0b0);
    aglow(first);
    bool found = g->p.parlors & BITER_FOUND;
    float a = t * .8f, r = found ? .75f : .5f;
    V m = {r * sinf(a), 3.35f + .12f * sinf(t * 2.1f), 2.2f - r * fabsf(cosf(a)) - .1f};
    limb((V){m.x - .09f, m.y, m.z}, (V){m.x + .09f, m.y, m.z}, .12f, .1f, 8, 0xf4f0ff);
    for (int k = -1; k <= 1; k += 2) {
        float up = .25f + .16f * sinf(t * 16);
        tri((V){m.x - .06f, m.y + .05f, m.z}, (V){m.x + .1f, m.y + .05f, m.z}, (V){m.x + .02f, m.y + up, m.z + .34f * k}, k > 0 ? 0xd8d4f4 : 0xc4c0ec);
        limb((V){m.x + .1f, m.y + .08f, m.z}, (V){m.x + .22f, m.y + .2f, m.z + .06f * k}, .01f, .01f, 3, 0x8a86a8);
    }
}

// The Lute Maker's
static void lute(V m, float s, float lean, Color c, bool lit) {
    Stand q = {m, 0, 1, s, 1};
    V a = {lean * .2f, .28f, 0}, b = {lean, 1.05f, 0};
    part(&q, (V){0, .1f, 0}, a, .2f, .3f, 11, c);
    part(&q, a, (V){lean * .5f, .52f, 0}, .3f, .1f, 11, shade(c, 1.06f));
    part(&q, (V){lean * .5f, .52f, 0}, b, .05f, .04f, 6, OAKDARK);
    part(&q, b, (V){lean * 1.05f, 1.18f, .12f}, .05f, .04f, 5, OAKDARK);
    int first = nv;
    part(&q, (V){lean * .15f, .3f, -.29f}, (V){lean * .15f, .3f, -.305f}, .1f, .1f, 9, lit ? 0xfff2a8 : INKY);
    if (lit)
        aglow(first);
    for (int k = -1; k <= 1; k++)
        part(&q, (V){lean * .96f - .07f, .95f + .06f * k, 0}, (V){lean * .96f + .07f, .95f + .06f * k, 0}, .013f, .013f, 3, BRASSY);
}
static void luteRoom(void) {
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
    treeRibs(0x7a4c50);
    for (int k = -1; k <= 1; k += 2)
        ledge(&north, 3.1f * k, 1.5f, 2.2f, OAK);
    ledge(&north, 0, 2.9f, 5, OAK);
    box3(4.6f, .74f, 2.6f, .7f, .09f, 1.3f, HONEYPINE); // A bench, and one that isn't finished
    legs(4.6f, 2.6f, .6f, 1.2f, .74f, OAKDARK);
    for (int i = 0; i < 5; i++) // Curls of wood
        coil((V){4.2f + .3f * (i % 3), .02f, 1.1f - .3f * i}, .09f, 2, 0xf0c88a);
    for (int i = 0; i < 4; i++)
        limb((V){4.3f, .85f, 1.7f + .2f * i}, (V){4.7f, .85f, 1.75f + .2f * i}, .025f, .015f, 4, i % 2 ? BRASSY : OAKDARK);
    part(&(Stand){{4.6f, .84f, 3.1f}, 0, 1, 1, 1}, (V){0, .06f, 0}, (V){0, .1f, .4f}, .26f, .1f, 10, 0xf0cf98);
    slab(&east, -2.2f, 1.7f, .02f, 1.1f, .9f, .05f, 0x5f9c98); // Tools, all on their own hooks
    for (int i = 0; i < 5; i++)
        limb(upon(&east, -3 + .4f * i, 2.45f, .1f), upon(&east, -3 + .4f * i, 2 - .06f * (i % 3), .1f), .03f, .05f, 5, i % 2 ? BRASSY : 0xb8c4d0);
    pane(&west, -2.8f, 0x8fe8e0);
    painting(&west, 3, 2.3f, .5f, .7f, 1, BRASSY);
    pot(4.9f, -4, 1, 0);
    rug(0, -1.7f, 1.5f, 0x2f6a70, 0xf0c878);
}
static void luteScene(const Game *g, float t) {
    const Call *c = &g->call;
    static const Color wood[] = {0xd98a4a, 0xc46a3c, 0xe8b060, 0xb85a4a, 0xd9a050};
    int hum = c->jar ? lutesHum(g) : 0;
    bool happy = g->p.parlors & PEG_FOUND;
    figure(g, (Guest){4, 5, 1, 2, 2, NIGHTCOAT}, (V){.2f, 0, 2.3f}, PI, 5, 114);
    for (int i = 0; i < 6; i++) { // One more of them wakes up for every step you're nearer
        float shiver = hum ? .012f * hum * sinf(t * (12 + 4 * hum) + i) : 0;
        lute((V){(i < 3 ? -4.6f + 1.2f * i : 2.2f + 1.2f * (i - 3)) + shiver, 1.55f, 4.72f}, .95f, .1f * (i % 2 ? 1 : -1), wood[i % 5], hum > i / 2 || (happy && !c->jar));
    }
    for (int i = 0; i < 9; i++)
        lute((V){-4.4f + 1.1f * i, 2.95f, 4.74f}, .72f, .05f, wood[(i + 2) % 5], hum > 2 || (happy && !c->jar));
    lute((V){-5.25f, 0, .4f}, 2.1f, 0, 0xe09a50, hum > 0 || happy); // Taller than anybody
    for (int i = 0; i < hum || (happy && i < 3); i++) { // What it sounds like, for looking at
        float u = fmodf(t * .35f + i * .27f, 1);
        V m = {-3.4f + 2.3f * i, 2.3f + 1.1f * u, 3.9f + .2f * sinf(t + i)};
        Color ink = hum == 3 ? 0xff9a5a : hum == 2 ? 0xffd25a : 0x8fdcf0;
        int first = nv;
        ball(m, .08f, ink);
        limb((V){m.x + .07f, m.y, m.z}, (V){m.x + .07f, m.y + .32f, m.z}, .015f, .015f, 3, ink);
        limb((V){m.x + .07f, m.y + .32f, m.z}, (V){m.x + .2f, m.y + .22f, m.z}, .02f, .01f, 3, ink);
        aglow(first);
    }
}

// Raincoat Row
static void coat(V m, float s, float turn, Color c, float swing) { // On a hanger
    Stand q = {{m.x, m.y, m.z}, sinf(turn), cosf(turn), s, 1};
    part(&q, (V){swing, -.95f, 0}, (V){0, -.12f, 0}, .34f, .15f, 9, c);
    part(&q, (V){0, -.12f, 0}, (V){0, .03f, 0}, .16f, .07f, 9, shade(c, 1.12f));
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){.14f * k, -.13f, 0}, (V){.33f * k + swing * .6f, -.6f, .03f}, .075f, .09f, 7, shade(c, .92f));
    for (int i = 0; i < 3; i++) // Silver bells
        ball(in(&q, swing * .3f * i, -.25f - .22f * i, -.22f - .04f * i), .032f * s, 0xeef4ff);
}
static float vatX(int k) {
    return -2.6f + 2.2f * k;
}
static void coatRoom(void) {
    Face north = inside(NORTH_WALL, W, D), west = inside(WEST_WALL, W, D);
    treeRibs(0x7a4656);
    for (int k = 0; k < VATS; k++) {
        taper(vatX(k), 0, 3.4f, .7f, .85f, .95f, 14, HONEYPINE);
        for (int i = 0; i < 2; i++)
            taper(vatX(k), .15f + .5f * i, 3.4f, .75f + .08f * i, .765f + .08f * i, .08f, 14, 0x55505e);
        taper(vatX(k), .95f, 3.4f, .88f, .88f, .05f, 14, OAK);
        for (int i = 0; i < 4; i++) // Drips, going down the outside
            taper(vatX(k) + .72f * sinf(2.6f + .35f * i), .55f + .08f * (i % 3), 3.4f + .8f * cosf(2.6f + .35f * i), .02f, .05f, .4f, 5, dye[k]);
        slab(&north, vatX(k), 2.2f, 0, .42f, .55f, .05f, OAK);
        limb(upon(&north, vatX(k), 2.4f, .06f), upon(&north, vatX(k), 2.4f, .07f), .17f, .17f, 12, dye[k]);
        tri(upon(&north, vatX(k) - .13f, 2.48f, .075f), upon(&north, vatX(k) + .13f, 2.48f, .075f), upon(&north, vatX(k), 2.7f, .075f), dye[k]);
    }
    // The rack. One long, three short, and one no bigger than a glove
    for (int k = -1; k <= 1; k += 2)
        limb((V){4.2f + 1.1f * k, 0, 3.9f}, (V){4.2f + 1.1f * k, 2.15f, 3.9f}, .06f, .05f, 6, OAKDARK);
    limb((V){3, 2.15f, 3.9f}, (V){5.4f, 2.15f, 3.9f}, .05f, .05f, 6, OAKDARK);
    box3(5.1f, 0, -.6f, .42f, .42f, 1.85f, HONEYPINE); // Somewhere to wait
    box3(5.1f, .42f, -.6f, .48f, .06f, 1.9f, 0xd99cf0);
    for (int i = 0; i < 3; i++) // Umbrellas
        limb((V){-5.4f + .16f * i, .1f, -3.6f}, (V){-5.5f + .2f * i, 1.3f, -3.7f}, .07f, .03f, 6, gay[i * 2]);
    taper(-5.25f, 0, -3.6f, .3f, .34f, .6f, 10, BRASSY);
    pane(&west, 2.4f, 0xffa0d0);
    painting(&west, -2, 2.3f, .5f, .7f, 0, OAK);
    for (int i = 0; i < 5; i++) // It has been a busy week
        taper(-1.8f + 1.1f * i, .006f + .001f * i, 1.7f + .3f * sinf(i * 2.f), .22f + .05f * (i % 3), .2f, .004f, 11, dye[i % 3]);
    rug(0, -1.8f, 1.4f, 0x7a4678, 0xfff0e4);
}
static void customer(int who, V m, float t, Color worn) {
    float hop = worn ? .06f * fabsf(sinf(t * 4 + who)) : 0;
    Stand q = {{m.x, m.y + hop, m.z}, -1, 0, 1, 1};
    static const Color fur[] = {0x7fc46a, 0xf0803c, 0xb08a68};
    Color c = fur[who];
    part(&q, (V){0, .06f, 0}, (V){0, .34f, 0}, .2f, .15f, 9, worn ? worn : c);
    part(&q, (V){0, .4f, .02f}, (V){0, .5f, .05f}, .17f, .15f, 9, c);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.1f * k, .05f, .1f}, (V){.12f * k, .02f, .26f}, .06f, .05f, 6, c);
        if (who == 0) { // Eyes on top
            part(&q, (V){.1f * k, .6f, .06f}, (V){.1f * k, .62f, .1f}, .07f, .06f, 7, 0xf4ffe0);
            part(&q, (V){.1f * k, .62f, .15f}, (V){.1f * k, .62f, .165f}, .032f, .032f, 6, INKY);
        } else {
            part(&q, (V){.11f * k, .58f, 0}, (V){.14f * k, who == 1 ? .8f : .66f, 0}, .065f, .02f, 5, shade(c, .85f));
            part(&q, (V){.07f * k, .5f, .19f}, (V){.07f * k, .5f, .2f}, .022f, .022f, 5, INKY);
        }
    }
    if (who == 0)
        part(&q, (V){-.09f, .44f, .2f}, (V){.09f, .44f, .2f}, .012f, .012f, 3, 0x3f7a3a);
    else {
        part(&q, (V){0, .43f, .16f}, (V){0, .4f, .32f}, .08f, .03f, 7, who == 1 ? 0xfff0dc : 0xd8b890);
        ball(in(&q, 0, .41f, .34f), .03f, INKY);
    }
    if (who == 1)
        part(&q, (V){0, .12f, -.18f}, (V){.2f, .34f, -.42f}, .07f, .11f, 7, 0xfff0dc);
    if (who == 2)
        for (int i = 0; i < 16; i++) {
            float a = i * 2.4f, h = .16f + .028f * i;
            part(&q, (V){.12f * sinf(a), h, -.1f - .05f * fabsf(cosf(a))}, (V){.25f * sinf(a), h + .08f, -.22f - .1f * fabsf(cosf(a))}, .025f, 0, 3, 0x6b4c3c);
        }
}
static Color mixed(unsigned vats) {
    static const Color out[] = {0xf8f2e4, 0xe04a3c, 0xffcf38, 0xff9234, 0x3f82d8, 0x9a5ad0, 0x4fb454, 0x7a5a48};
    return out[vats & 7];
}
static void coatScene(const Game *g, float t) {
    const Call *c = &g->call;
    figure(g, (Guest){5, 1, 6, 0, 1, PATCHWORK}, (V){-4.8f, 0, -.5f}, PI / 2, 5, 115);
    for (int k = 0; k < VATS; k++) {
        taper(vatX(k), .96f + .008f * sinf(t * 2 + k), 3.4f, .78f, .78f, .02f, 14, dye[k]);
        for (int i = 0; i < 3; i++) {
            float u = fmodf(t * .6f + i * .33f + k * .2f, 1);
            ball((V){vatX(k) + .4f * sinf(i * 2.1f + k), .97f, 3.4f + .4f * cosf(i * 2.1f + k)}, .09f * sinf(PI * u), shade(dye[k], 1.2f));
        }
    }
    static const float size[] = {1.75f, .8f, .8f, .8f, .32f};
    float at = 3.35f;
    for (int i = 0; i < 5; i++) {
        coat((V){at, 2.1f, 3.9f}, size[i], 0, gay[(i * 2 + 1) % 6], .03f * sinf(t * 1.4f + i));
        at += i == 0 ? .7f : i == 3 ? .34f : .42f;
    }
    // The one that's being made, on a hook on a rope
    limb((V){0, CEILING_AT, 1.4f}, (V){0, 3.05f, 1.4f}, .015f, .015f, 3, LINEN);
    coat((V){0, 3, 1.4f}, 1, 0, mixed(c->filed), .05f * sinf(t * 1.2f));
    bool dressed = g->p.parlors & COATS_DYED && !c->step && !c->filed;
    static const unsigned wants[] = {6, 3, 5};
    for (int k = 0; k < 3; k++) {
        V m = {4.95f, .48f, .7f - 1.3f * k};
        bool done = dressed || k < c->step;
        customer(k, m, t, done ? mixed(wants[k]) : 0);
        if (!done && k == c->step) { // What they're thinking about
            V b = {m.x - .1f, 1.75f + .04f * sinf(t * 2), m.z};
            limb((V){b.x, b.y, b.z}, (V){b.x - .02f, b.y, b.z}, .3f, .3f, 14, LINEN);
            limb((V){b.x - .03f, b.y, b.z}, (V){b.x - .04f, b.y, b.z}, .2f, .2f, 12, mixed(wants[k]));
            ball((V){b.x, b.y - .4f, b.z + .1f}, .06f, LINEN);
        }
    }
}

// The Bookbinder's
static void spine(V m, float w, float h, Color c) {
    box3(m.x, m.y, m.z, w, h, .13f, c);
    box3(m.x, m.y + h * .72f, m.z, w + .004f, .035f, .134f, BRASSY);
}
static void bindingRoom(void) {
    Face north = inside(NORTH_WALL, W, D);
    treeRibs(0x7a5440);
#if defined(__APPLE__)
    // Two reading lamps above the end of the bookcases.
    for (int side=-1;side<=1;side+=2)
        dfInteriorSconce(side*(W-.13f),2.68f,.12f,side,0xffcf86);
#endif
    // Three shelves: who on the left, where at the back, the end on the right
    for (int k = -1; k <= 1; k += 2) {
        box3(5.55f * k, 0, 1.2f, .32f, 2.6f, 1.4f, OAK);
        for (int s = 0; s < 3; s++) {
            box3(5.2f * k, .34f + .78f * s, 1.2f, .05f, .66f, 1.28f, 0x3e2c30);
            for (int i = 0; i < 9; i++) {
                float h = .4f + .05f * ((i * 5 + s) % 4);
                box3(5.22f * k, .34f + .78f * s, .1f + .27f * i, .13f, h, .1f, gay[(i * 2 + s + (k > 0)) % 6]);
            }
        }
    }
    box3(0, 0, 4.62f, 1.6f, 2.6f, .28f, OAK);
    for (int s = 0; s < 3; s++) {
        box3(0, .34f + .78f * s, 4.33f, 1.48f, .66f, .02f, 0x3e2c30);
        for (int i = 0; i < 11; i++)
            spine((V){-1.3f + .26f * i, .34f + .78f * s, 4.3f}, .1f, .38f + .05f * ((i * 3 + s) % 5), gay[(i + s * 2) % 6]);
    }
    // The press
    box3(0, 0, .6f, .8f, .72f, .5f, OAKDARK);
    box3(0, .72f, .6f, .88f, .08f, .58f, HONEYPINE);
    for (int k = -1; k <= 1; k += 2)
        box3(.68f * k, .8f, .6f, .08f, 1.1f, .1f, OAKDARK);
    box3(0, 1.85f, .6f, .8f, .16f, .16f, OAKDARK);
    // Every story ends in a seed
    for (int i = 0; i < 4; i++) {
        V m = upon(&north, (i < 2 ? -4.9f : 2.9f) + 1.1f * (i % 2), 0, .5f);
        pot(m.x, m.z, .8f + .15f * (i % 2), i % 2);
    }
    ledge(&north, -4.1f, 2.2f, 1.2f, OAK);
    ledge(&north, 4.1f, 2.2f, 1.2f, OAK);
    for (int i = 0; i < 6; i++) {
        V m = upon(&north, (i < 3 ? -4.9f : 3.4f) + .7f * (i % 3), 2.25f, .16f);
        jar(m, .14f, .3f, gay[i]);
    }
    for (int i = 0; i < 6; i++) // Paper on the floor. All good beginnings.
        quad((V){-2.6f + i * .9f, .02f, -2.9f + .5f * (i % 2)}, (V){-2.3f + i * .9f, .02f, -2.85f + .5f * (i % 2)}, (V){-2.35f + i * .9f, .02f, -2.45f + .5f * (i % 2)}, (V){-2.65f + i * .9f, .02f, -2.5f + .5f * (i % 2)}, 0xfff8e4);
    rug(0, -1.6f, 1.2f, 0x4f6f46, 0xf6e4b0);
}
static void storyThing(int part, int pick, V m, float t) { // A small one of whatever it is
    float bob = .03f * sinf(t * 2.2f);
    m.y += bob;
    switch (part * PICKS + pick) {
    case 0: // Dragon
        limb(m, (V){m.x, m.y + .16f, m.z}, .12f, .08f, 8, 0x6fbf6a);
        limb((V){m.x, m.y + .2f, m.z}, (V){m.x, m.y + .2f, m.z - .14f}, .08f, .04f, 7, 0x7fcf7a);
        for (int k = -1; k <= 1; k += 2)
            tri((V){m.x + .06f * k, m.y + .12f, m.z}, (V){m.x + .3f * k, m.y + .28f, m.z}, (V){m.x + .22f * k, m.y + .06f, m.z}, 0xffd25a);
        break;
    case 1: // Potato
        limb((V){m.x - .06f, m.y + .1f, m.z}, (V){m.x + .06f, m.y + .14f, m.z}, .13f, .12f, 8, 0xc99a62);
        limb((V){m.x + .16f, m.y + .1f, m.z}, (V){m.x + .3f, m.y + .3f, m.z}, .012f, .006f, 4, 0xd8e4f0);
        break;
    case 2: // Two geese
        for (int k = -1; k <= 1; k += 2) {
            limb((V){m.x + .12f * k, m.y + .07f, m.z + .06f}, (V){m.x + .12f * k, m.y + .09f, m.z - .06f}, .08f, .06f, 7, 0xffffff);
            limb((V){m.x + .12f * k, m.y + .1f, m.z - .06f}, (V){m.x + .12f * k, m.y + .28f, m.z - .1f}, .03f, .035f, 5, 0xffffff);
            limb((V){m.x + .12f * k, m.y + .28f, m.z - .12f}, (V){m.x + .12f * k, m.y + .27f, m.z - .2f}, .02f, .005f, 4, 0xff9a3c);
        }
        break;
    case 3:
        ball((V){m.x, m.y + .15f, m.z}, .16f, 0xfff4c0);
        ball((V){m.x + .05f, m.y + .2f, m.z - .13f}, .04f, 0xe4d490);
        break;
    case 4:
        for (int k = 0; k < 3; k++)
            limb((V){m.x - .2f + .14f * k, m.y + .06f, m.z}, (V){m.x - .06f + .14f * k, m.y + .14f, m.z}, .07f, .01f, 6, k % 2 ? 0x5a9fe0 : 0x7fc8f0);
        break;
    case 5:
        sock((V){m.x - .06f, m.y + .38f, m.z}, .7f, 0, 0);
        break;
    case 6: // Supper
        bowl(m.x, m.y + .05f, m.z, .18f, 0xe85a42, 0xffd79a);
        break;
    case 7: // Asleep in it
        bowl(m.x, m.y + .05f, m.z, .18f, 0x5a9fe0, 0xffd79a);
        ball((V){m.x, m.y + .2f, m.z}, .09f, 0xffdcb8);
        break;
    default: // A door, and it's still open
        box3(m.x, m.y, m.z, .13f, .36f, .02f, 0xc4574a);
        box3(m.x + .02f, m.y + .02f, m.z - .025f, .09f, .3f, .005f, 0xfff2a8);
    }
}
static void bindingScene(const Game *g, float t) {
    const Call *c = &g->call;
    figure(g, (Guest){7, 0, 3, 5, 5, NIGHTCOAT}, (V){3.3f, 0, 3.7f}, PI + .5f, 5, 116);
    float down = c->clock ? .42f * sinf(PI * fminf(1, c->clock / 60.f)) : 0;
    limb((V){0, 1.55f - down, .6f}, (V){0, 2.5f - down, .6f}, .06f, .06f, 7, 0x8d8894);
    box3(0, 1.4f - down, .6f, .5f, .16f, .34f, 0x55505e);
    limb((V){-.5f, 2.45f - down, .6f}, (V){.5f, 2.45f - down, .6f}, .04f, .04f, 6, BRASSY);
    static const V stand[] = {{-4.75f, 2.75f, 1.2f}, {0, 2.75f, 4.35f}, {4.75f, 2.75f, 1.2f}};
    int any = 0;
    for (int k = 0; k < BOOK_PARTS; k++) {
        if (!c->book[k])
            continue;
        storyThing(k, c->book[k] - 1, stand[k], t + k);
        storyThing(k, c->book[k] - 1, (V){-.42f + .42f * k, .82f, .35f}, t + k); // And they wait at the press
        any++;
    }
    int own = ownBook(&g->p);
    if (own && !any) { // Yours. It has the best stand in the shop.
        own--;
        box3(0, .8f, .5f, .3f, .1f, .22f, gay[own % 6]);
        box3(0, .82f, .47f, .28f, .06f, .22f, 0xfff8e4);
        storyThing(0, own % PICKS, (V){0, .92f, .45f}, t);
        V m = {4.7f, 0, -2.9f}; // And this is what came up
        float grown = 1.3f + .1f * sinf(t * .8f);
        taper(m.x, 0, m.z, .24f, .32f, .4f, 10, 0xb8674a);
        limb((V){m.x, .4f, m.z}, (V){m.x + .06f, grown, m.z}, .03f, .02f, 5, 0x4f7a4a);
        for (int i = 0; i < 6; i++) {
            float a = i * PI / 3 + t * .1f;
            limb((V){m.x + .06f, grown, m.z}, (V){m.x + .06f + .24f * sinf(a), grown + .05f, m.z + .24f * cosf(a)}, .03f, .08f, 5, gay[(own / PICKS) % 6]);
        }
        ball((V){m.x + .06f, grown + .04f, m.z}, .1f, 0xffd25a);
    }
}

// The Three Buckets
static void bucketRoom(void) {
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
    table(0, 2.4f, 2.6f, .5f, .62f, HONEYPINE);
    // Half a ship. The other half's at the bottom of the harbor, and that's fine.
    for (int s = 0; s < 4; s++)
        slab(&north, 0, .35f + .62f * s, 0, 5.2f - .35f * s, .56f, .12f - .02f * s, s % 2 ? 0x8d5a3c : 0x9c6846);
    for (int k = -1; k <= 1; k += 2)
        limb((V){3.1f * k, 0, 4.7f}, (V){4 * k, 3.6f, 4.75f}, .13f, .1f, 6, OAKDARK);
    for (int k = -1; k <= 1; k++) { // Portholes
        limb(upon(&north, 1.9f * k, 2.05f, .1f), upon(&north, 1.9f * k, 2.05f, .2f), .46f, .44f, 16, BRASSY);
        limb(upon(&north, 1.9f * k, 2.05f, .2f), upon(&north, 1.9f * k, 2.05f, .21f), .34f, .34f, 16, 0x8fd0ea);
        limb(upon(&north, 1.9f * k - .12f, 1.98f, .22f), upon(&north, 1.9f * k + .1f, 2.02f, .22f), .05f, .02f, 5, gay[k + 2]);
    }
    box3(0, 3.3f, 4.6f, 1.2f, .5f, .06f, HONEYPINE);
    for (int i = 0; i < 9; i++) // Signal flags, and between them they say PAILS
        tri((V){-4.6f + 1.15f * i, 4.45f - .2f * sinf(i * .39f), 3}, (V){-3.9f + 1.15f * i, 4.45f - .2f * sinf(i * .39f + .24f), 3}, (V){-4.25f + 1.15f * i, 3.95f - .2f * sinf(i * .39f), 3}, gay[i % 6]);
    limb((V){-5.1f, 0, -.2f}, (V){-5.1f, 1.9f, -.2f}, .08f, .07f, 7, OAKDARK);
    limb((V){-5.1f, 1.9f, -.2f}, (V){-4.6f, 1.95f, -.2f}, .05f, .05f, 6, OAKDARK);
    barrelAt(-4.6f, 3.6f, 1.5f, 0x9c6846);
    barrelAt(-5.2f, 2.5f, 1, 0x8d5a3c);
    coil((V){5.2f, .05f, 3.4f}, .5f, 4, 0xd9b67a);
    for (int i = 0; i < 3; i++) // An anchor
        limb((V[]){{5.7f, .6f, -2.6f}, {5.7f, .75f, -3.1f}, {5.7f, .75f, -2.1f}}[i], (V[]){{5.7f, 2.2f, -2.6f}, {5.7f, .6f, -2.6f}, {5.7f, .6f, -2.6f}}[i], .07f, .07f, 6, 0x55606e);
    pane(&east, .9f, 0xc8a0e0);
    pane(&west, 2.6f, 0xc8a0e0);
    painting(&west, -2.6f, 2.3f, .6f, .7f, 0, BRASSY);
    rug(0, -1.4f, 1.7f, 0x355a86, 0xf6ecd2);
}
static void bucketAt(V m, Color c, float tilt) {
    V top = {m.x, m.y + .5f, m.z + tilt * .4f}, low = {m.x, m.y + tilt * .32f, m.z - tilt * .1f};
    limb(low, top, .33f, .23f, 13, c);
    limb((V){low.x, low.y + .03f, low.z}, (V){low.x, low.y + .1f, low.z + tilt * .05f}, .345f, .335f, 13, BRASSY);
    ball((V){top.x, top.y + .05f, top.z}, .06f, BRASSY);
}
static void bucketScene(const Game *g, float t) {
    const Call *c = &g->call;
    static const Color paint[PAILS] = {0xe85a42, 0xe85a42, 0xe85a42}; // All the same, or it'd be easy
    figure(g, (Guest){6, 3, 3, 2, 5, FERRY_COAT}, (V){4.6f, 0, .9f}, -PI / 2, 5, 117);
    for (int slot = 0; slot < PAILS; slot++) {
        float toward, place = bucketPlace(c, slot, &toward);
        V m = {1.6f * place, .69f, 2.4f - .34f * toward};
        bool his = c->ready && c->stage != NO_ROUND && c->peg[slot] == c->jar;
        float tilt = 0;
        if (c->stage == SHOWING && his) { // A good look, and then down it comes
            float u = c->clock / (float)BUCKET_PEEK;
            tilt = u < .75f ? 1 : fmaxf(0, 1 - (u - .75f) * 5);
        }
        if (tilt)
            m.y += .5f * tilt;
        bucketAt(m, paint[slot], tilt);
        if (his && tilt)
            crab((V){m.x, .69f, m.z}, 1, 0xff8a5a, t * 2);
    }
    if (c->stage == NO_ROUND)
        crab((V){2.3f, .69f, 2.5f}, 1, 0xff8a5a, t);
    float swing = .12f * sinf(t * 1.5f);
    taper(-4.6f + swing * .3f, 1.45f, -.2f, .26f, .1f, .36f, 11, BRASSY);
    ball((V){-4.6f + swing, 1.42f, -.2f}, .06f, INKY);
}

// The Knock-Knock House
static void knockRoom(void) {
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
    // A door, in the middle of a room, with nothing at all behind it. Go round and look.
    for (int k = -1; k <= 1; k += 2)
        box3(.82f * k, 0, 2.4f, .1f, 2.4f, .16f, HONEYPINE);
    box3(0, 2.4f, 2.4f, .95f, .18f, .2f, HONEYPINE);
    box3(0, 0, 2.4f, .95f, .05f, .3f, OAK);
    // Two big chairs that can't be trusted
    for (int k = 0; k < 2; k++) {
        float x = k ? -4.7f : -4.8f, z = k ? -2.3f : 2.2f;
        Color c = k ? 0x5a9fe0 : 0xe8709c;
        box3(x, .12f, z, .68f, .34f, .62f, c);
        box3(x - .5f, .46f, z, .2f, .85f, .62f, shade(c, .92f));
        for (int s = -1; s <= 1; s += 2)
            limb((V){x - .5f, .6f, z + .55f * s}, (V){x + .55f, .6f, z + .55f * s}, .16f, .16f, 8, shade(c, 1.08f));
        limb((V){x + .1f, .47f, z}, (V){x + .1f, .58f, z}, .4f, .34f, 12, 0xffd25a); // Pffft
    }
    // Eight frames, and every one's a picture of a door
    for (int i = 0; i < 8; i++) {
        float u = -4.8f + 1.37f * i, y = 2.3f + .5f * (i % 2);
        facing(&north, u, y, .03f, .42f, .85f, BRASSY);
        facing(&north, u, y + .06f, .045f, .36f, .73f, LINEN);
        facing(&north, u, y + .08f, .055f, .2f, .6f, gay[i % 6]);
        limb(upon(&north, u + .12f, y + .36f, .06f), upon(&north, u + .12f, y + .36f, .07f), .03f, .03f, 6, BRASSY);
    }
    table(4.3f, -2.7f, .8f, .6f, .7f, HONEYPINE);
    for (int i = 0; i < 3; i++) // False noses
        ball((V){3.8f + .5f * i, .87f, -2.7f}, .13f, i % 2 ? 0xffb090 : 0xe85a42);
    for (int i = 0; i < 5; i++) { // A garland of paper smiles
        float x = -2.6f + 1.3f * i;
        for (int k = 0; k < 4; k++) {
            float a = -1.1f + .55f * k, b = a + .55f;
            limb((V){x + .24f * sinf(a), 4.3f - .24f * cosf(a), 0}, (V){x + .24f * sinf(b), 4.3f - .24f * cosf(b), 0}, .035f, .035f, 4, gay[i]);
        }
    }
    pane(&east, 2.7f, 0xe8709c);
    pane(&west, -.1f, 0xe8709c);
    rug(0, -.6f, 1.9f, 0xc4574a, 0xffe09a);
    rug(0, 3.9f, .8f, 0x5a9fe0, 0xffe09a);
}
static void knockScene(const Game *g, float t) {
    const Call *c = &g->call;
    figure(g, (Guest){1, 6, 0, 3, 4, PATCHWORK | STILL_SMALL}, (V){4.2f, 0, 1.5f}, -PI / 2 - .3f, 5, 118);
    float shake = c->clock ? .035f * sinf(c->clock * 1.9f) : 0;
    box3(shake, .05f, 2.4f, .72f, 2.33f, .06f, 0xc4574a);
    for (int s = 0; s < 2; s++)
        for (int k = -1; k <= 1; k += 2)
            box3(shake + .34f * k, .25f + 1.05f * s, 2.4f, .24f, .85f, .075f, 0xd96a58);
    ball((V){shake + .56f, 1.15f, 2.27f}, .08f, BRASSY);
    ball((V){shake + .56f, 1.15f, 2.53f}, .08f, BRASSY);
    limb((V){shake - .1f, 1.62f, 2.28f}, (V){shake + .1f, 1.62f, 2.28f}, .035f, .035f, 6, BRASSY);
    int first = nv; // Somebody's got a light on in there
    box3(shake, .052f, 2.33f, .6f, .02f + .008f * sinf(t * 1.7f), .01f, 0xfff2a8);
    aglow(first);
}

// The sign out in front. The trees and the mills have a good door already.
static void picture(const Wall *w, int call, float u, float y, float d) {
#define P(a, b) off(w, u + 1.3f * (a), y + 1.3f * (b), d)
    switch (call) {
    case WIND_MILL:
        for (int k = 0; k < 4; k++) {
            float a = k * PI / 2 + .5f;
            limb(P(0, 0), P(.27f * sinf(a), .27f * cosf(a)), .03f, .06f, 4, LINEN);
        }
        limb(P(0, 0), off(w, u, y, d + .03f), .05f, .04f, 7, 0xe85a42);
        break;
    case SOCK_MILL:
        limb(P(-.08f, .2f), P(-.08f, -.08f), .1f, .1f, 7, 0xea6145);
        limb(P(-.08f, -.08f), P(.14f, -.15f), .1f, .08f, 7, 0xea6145);
        limb(P(-.08f, .16f), P(-.08f, .22f), .12f, .12f, 7, 0xffefae);
        break;
    case CRUMB_BAKERY: // One bite gone
        limb(off(w, u, y, d - .01f), off(w, u, y, d), .3f, .3f, 14, 0xf0bc66);
        limb(off(w, u + .22f, y + .18f, d), off(w, u + .22f, y + .18f, d + .01f), .13f, .13f, 9, shade(0xa8563a, .8f));
        break;
    case LUTE_SHOP:
        limb(P(-.08f, -.14f), P(-.02f, -.04f), .14f, .1f, 9, 0xd98a4a);
        limb(P(-.02f, -.04f), P(.15f, .22f), .03f, .025f, 4, LINEN);
        break;
    case COAT_SHOP:
        quad(P(-.2f, -.2f), P(.2f, -.2f), P(.1f, .18f), P(-.1f, .18f), 0xffd23e);
        for (int k = -1; k <= 1; k += 2)
            limb(P(.1f * k, .14f), P(.23f * k, -.06f), .04f, .04f, 5, 0xffc020);
        for (int k = 0; k < 3; k++)
            limb(off(w, u, y - .16f + .14f * k, d + .01f), off(w, u, y - .16f + .14f * k, d + .02f), .025f, .025f, 6, 0xffffff);
        break;
    case BOOK_BINDER: // A book with something growing out of it
        for (int k = -1; k <= 1; k += 2)
            quad(P(0, -.18f), P(.24f * k, -.12f), P(.24f * k, .06f), P(0, 0), k > 0 ? LINEN : 0xe8d8b8);
        limb(P(0, 0), P(0, .2f), .015f, .015f, 4, 0x4f7a4a);
        for (int k = -1; k <= 1; k += 2)
            tri(P(0, .1f), P(.12f * k, .22f), P(.02f * k, .2f), 0x8fce58);
        break;
    case THREE_BUCKETS:
        for (int k = -1; k <= 1; k++)
            quad(P(.17f * k - .075f, -.14f), P(.17f * k + .075f, -.14f), P(.17f * k + .05f, .1f), P(.17f * k - .05f, .1f), k ? 0xe85a42 : 0xffd23e);
        break;
    default: // A door, on a door
        quad(P(-.13f, -.22f), P(.13f, -.22f), P(.13f, .22f), P(-.13f, .22f), 0xc4574a);
        limb(off(w, u + .1f, y, d + .01f), off(w, u + .1f, y, d + .02f), .03f, .03f, 6, BRASSY);
    }
#undef P
}
void parlorFront(int call) {
    const Site *site = sites + callDoor(call);
    float turn = callFacing(call), y = site->area == FIELD ? ground(site->x, site->z) : countryGround(site->area, site->x, site->z);
    Wall w = {{site->x - .9f * sinf(turn), y, site->z - .9f * cosf(turn)}, sinf(turn), cosf(turn)};
    const Decor *c = parlorDecor + call - FIRST_PARLOR;
    for (int k = 0; k < 2; k++) { // The mat
        float r = 1 - .3f * k, h = .05f + .012f * k, m = .75f;
        quad(off(&w, -.62f * r, h, m - .36f * r), off(&w, .62f * r, h, m - .36f * r), off(&w, .62f * r, h, m + .36f * r), off(&w, -.62f * r, h, m + .36f * r), k ? c->trim : c->panel);
    }
    float side = site->area == FIELD ? 1.3f : site->area == BLACKROOT ? 2.3f : -2.1f;
    // Put the sock in front of the window box, clear of the step.
    float high = 1.95f, d = call == SOCK_MILL ? 1.44f : .5f;
    limb(off(&w, side, -.4f, d - .06f), off(&w, side, high + .5f, d - .06f), .06f, .05f, 6, OAK);
    ball(off(&w, side, high + .55f, d - .06f), .08f, BRASSY);
    panel4(&w, side, high - .4f, d, .56f, .76f, HONEYPINE);
    panel4(&w, side, high - .35f, d + .015f, .5f, .66f, shade(c->panel, .8f));
    quad(off(&w, side + .56f, high - .4f, d - .012f), off(&w, side - .56f, high - .4f, d - .012f), off(&w, side - .56f, high + .36f, d - .012f), off(&w, side + .56f, high + .36f, d - .012f), OAK);
    picture(&w, call, side, high - .02f, d + .04f);
}
// At the orchard the high gallery actually feeds the mill. The hitch
// and the sack move as one. Before Barley locates the mouse, keep the
// load at rest. There is no separate simulation behind a closed door.
void flourHoist(const Game *g, float h) {
    if (!inView(-18.5f, 15.8f, 4))
        return;
    float lift = g->p.parlors & MOUSE_WOKEN ? sackLift(g->poseTime) : 0;
    V peg = {-18.55f, h + 4.55f, 15.74f};
    limb((V){peg.x, peg.y, 17.59f}, peg, .081f, .081f, 5, OAK);
    limb((V){peg.x + .31f, h + 3.81f, 18.1f}, (V){peg.x, peg.y, 16.27f}, .056f, .055f, 4, OAK);
    V load = {peg.x + .11f * sinf(g->poseTime * DT * 1.3f), h + 1.28f + 1.96f * lift, peg.z};
    V knot = {load.x, load.y + .76f, load.z};
    limb(peg, knot, .025f, .025f, 4, 0xf4e6c6);
    sackAt(load, sackColor[0], 1);
}

// A pair of each color comes out with the washing after Tumble's game.
// Pegs stay on the line under the porch even in a downpour.
void washingLine(const Game *g) {
    if (!inView(9, 22, 4))
        return;
    bool pairs = g->p.parlors & SOCKS_PAIRED;
    float time = g->poseTime * DT;
    V start = {7.64f, 3.29f, 21.97f}, end = {10.36f, 3.29f, 21.97f};
    for (int k = 0; k < 2; ++k) {
        V a = k ? end : start;
        limb(a, (V){a.x, 3.44f, a.z}, .044f, .044f, 4, 0x725053);
    }
    limb(start, end, .023f, .023f, 4, 0xf4e6c6);
    for (int i = 0; i < 6; i++) {
        if ((i & 1) && !pairs)
            continue;
        float x = 7.77f + i * .455f;
        float swing = .054f * sinf(time * 2.17f + .9f * i);
        sock((V){x, 3.25f, start.z}, .69f, i / 2, swing);
    }
}

void parlorRoom(int call) {
    static void (*const furnish[PARLORS])(void) = {millRoom, drumRoom, crumbRoom, luteRoom, coatRoom, bindingRoom, bucketRoom, knockRoom};
    int k = call - FIRST_PARLOR;
    roomShell(parlorDecor + k, W, D);
    papered(W, D, parlorDecor[k].wall, flecks[k]);
    doorway2(W, D, MILL_ROOM + k);
    furnish[k]();
}
void parlorScene(const Game *g, int call) {
    static void (*const live[PARLORS])(const Game *, float) = {millScene, drumScene, crumbScene, luteScene, coatScene, bindingScene, bucketScene, knockScene};
    int k = call - FIRST_PARLOR;
    live[k](g, g->poseTime * DT);
    roomLamps(g->p.area, parlorDecor[k].panel);
}
