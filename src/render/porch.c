#include "joinery.h"
#include "thicket.h"
#if defined(DF_IOS_PORT)
#include "DFHearth.h"
#endif

// What's by the door tells you whose house it is. Four pegs, three things on
// the floor and something on the other side, all their own.
enum { BARE, COAT, SMOCK, APRON, HAT, SCARF, NET, COIL, BAG, HANDLAMP, TOWEL, SPOONS, BROLLY, TINY_HAT, HORN, SOCKS, KEYS };
enum { BOOTS = 1, SMALL_BOOTS, SLIPPERS, BASKET, PAIL, FLOUR, CRATE, BOOKS, POTS_OF_PAINT, WRAPPED, SHELLS, HAWSER };
enum { PLANT = 1, FLOWERS, BARREL, CHURN, STAND, RUSHES, LOGS, STACK, BROOM, LADDER, CHAIR };
typedef struct {
    unsigned char peg[4], floor[3], side;
    Color a, b, c; // Clothes, and what goes with them
} Porch;
static const Porch porches[] = {
    // Brindlewick
    [SWEET_SHOP] = {{APRON, APRON, BAG, HAT}, {SMALL_BOOTS, FLOUR, FLOUR}, FLOWERS, 0xff9fb4, 0xfff0dc, 0xe58fa6},
    [TALLA_KITCHEN] = {{COAT, APRON, KEYS, HANDLAMP}, {BOOTS, CRATE, BASKET}, LADDER, 0xc4574a, 0xb98a5c, 0x7a4a3a}, // She builds things
    [TOR_ROOM] = {{COAT, SCARF, BAG, HAT}, {SMALL_BOOTS, PAIL, WRAPPED}, PLANT, 0x5fa8b8, 0xffd25a, 0xc4574a},
    [CAT_HOTEL] = {{COAT, KEYS, TOWEL, TOWEL}, {SLIPPERS, BASKET, BASKET}, PLANT, 0xc98a4a, 0xfff0d8, 0x7a4a3a},
    [LOST_PROPERTY] = {{BROLLY, HORN, SCARF, TINY_HAT}, {SMALL_BOOTS, WRAPPED, BOOTS}, STAND, 0x7f6aa0, 0xffd25a, 0x5fa8b8}, // None of it hers
    [CLOCK_ROOM] = {{COAT, KEYS, KEYS, HAT}, {BOOTS, CRATE, 0}, STAND, 0x466074, 0xd9b46a, 0x2c3a4a},
    // Saltwake
    [NET_LOFT] = {{NET, COIL, NET, HAT}, {BOOTS, BASKET, SMALL_BOOTS}, LADDER, 0x5f93a8, 0xd9b46a, 0xc4574a},
    [CHOWDER_HOUSE] = {{NET, APRON, SPOONS, HAT}, {BOOTS, BASKET, SHELLS}, CHURN, 0xffd25a, 0xf6ecd2, 0x3f6a86},
    [CRAB_HOMES] = {{TOWEL, BAG, BARE, HAT}, {SHELLS, PAIL, SHELLS}, RUSHES, 0xf0a08a, 0xf6ecd2, 0x5fa8b8},
    [TIDE_ROOM] = {{COAT, COAT, TOWEL, BROLLY}, {PAIL, PAIL, BOOTS}, STAND, 0xffd25a, 0x8fc0d0, 0x3f6a86},
    // The Common Tree
    [TOP_BAKERY] = {{APRON, SPOONS, APRON, HAT}, {FLOUR, FLOUR, BASKET}, LADDER, 0xf6ecd2, 0xe9b27a, 0xb8674a},
    [ECHO_ROOM] = {{HORN, SCARF, HORN, HAT}, {SLIPPERS, SHELLS, CRATE}, RUSHES, 0x8f7fc0, 0xe8b04c, 0x466074},
    [ROPE_ROOM] = {{COIL, COIL, COIL, HAT}, {BOOTS, BASKET, HAWSER}, BARREL, 0x7fa85a, 0xd9b46a, 0x8d5a3c},
    // Emberfall
    [TOAST_ROOM] = {{APRON, SPOONS, SCARF, HAT}, {BOOTS, BASKET, FLOUR}, LOGS, 0xc98a4a, 0xf6ecd2, 0xa8553c},
    [HAT_ROOM] = {{TINY_HAT, TINY_HAT, TINY_HAT, HAT}, {BOOTS, BASKET, WRAPPED}, LADDER, 0xc4574a, 0x9fb8ff, 0xffd25a}, // One each for three chimneys
    [BUBBLE_ROOM] = {{TOWEL, TOWEL, APRON, TOWEL}, {PAIL, SLIPPERS, PAIL}, BROOM, 0x9fd8e8, 0xf6ecd2, 0xf7a0b0},
    // Hushwater
    [QUIET_ROOM] = {{SMOCK, SPOONS, HANDLAMP, SCARF}, {SLIPPERS, SLIPPERS, BASKET}, CHAIR, 0x5a5a8a, 0xd9b0f0, 0x8fa0ac}, // Felt, so nobody wakes
    [NEWT_ROOM] = {{SMOCK, SOCKS, SOCKS, HANDLAMP}, {SLIPPERS, PAIL, SMALL_BOOTS}, RUSHES, 0x7fd8b0, 0xffa65a, 0x5f93a8},
    [BOOK_ROOM] = {{COAT, SCARF, HANDLAMP, BARE}, {SLIPPERS, BOOKS, BOOKS}, STACK, 0x6a4a6a, 0xd99cf0, 0x466074},
    // King's Rest
    [PAINT_ROOM] = {{SMOCK, SMOCK, BAG, HAT}, {POTS_OF_PAINT, SMALL_BOOTS, POTS_OF_PAINT}, LADDER, 0xf6ecd2, 0xff7f9a, 0x5fa8b8},
    [TOY_ROOM] = {{APRON, KEYS, HAT, HORN}, {BOOTS, CRATE, WRAPPED}, CHAIR, 0x7fa85a, 0xffd25a, 0xc4574a},
    [COCOA_ROOM] = {{APRON, SPOONS, SCARF, HAT}, {FLOUR, FLOUR, BOOTS}, CHURN, 0x7a4a3a, 0xf6ecd2, 0xc98a4a},
    // Eight that had been shut
    [MILL_ROOM] = {{SMOCK, COIL, SMOCK, HAT}, {FLOUR, FLOUR, BOOTS}, BROOM, 0xf0e4c8, 0xc98a4a, 0x8d5a3c},
    [DRUM_ROOM] = {{SOCKS, SOCKS, SOCKS, SCARF}, {BASKET, SLIPPERS, BASKET}, BARREL, 0xc4574a, 0x7fd8b0, 0xffd25a},
    [CRUMB_ROOM] = {{APRON, APRON, SPOONS, HAT}, {FLOUR, BOOTS, BASKET}, CHURN, 0xf6ecd2, 0xc98a4a, 0xb8674a},
    [LUTE_ROOM] = {{COAT, COIL, BAG, HAT}, {BOOTS, CRATE, 0}, LOGS, 0x8d5a3c, 0xe8b04c, 0x7fa85a},
    [COAT_ROOM] = {{COAT, COAT, COAT, COAT}, {PAIL, BOOTS, SMALL_BOOTS}, STAND, 0xffd25a, 0xc4574a, 0x5fa8b8},
    [BINDING_ROOM] = {{APRON, COIL, SCARF, HANDLAMP}, {BOOKS, WRAPPED, BOOKS}, STACK, 0x5f6a4a, 0xd9b46a, 0x8f4a5a},
    [BUCKET_ROOM] = {{TOWEL, COAT, BARE, HAT}, {PAIL, PAIL, PAIL}, BROOM, 0x5fa8b8, 0xf6ecd2, 0xffa65a},
    [KNOCK_ROOM] = {{COAT, HAT, HORN, SCARF}, {SMALL_BOOTS, 0, WRAPPED}, PLANT, 0xd99cf0, 0xffd25a, 0x7fd8b0},
    // Osier, upstairs
    [TIN_ROOM] = {{NET, COAT, BAG, HAT}, {BASKET, BOOTS, PAIL}, RUSHES, 0x7fa85a, 0xd9b46a, 0x5f93a8},
    [BOAT_ROOM] = {{COIL, SMOCK, HANDLAMP, HAT}, {POTS_OF_PAINT, BOOTS, POTS_OF_PAINT}, BARREL, 0x3f6a86, 0xf6ecd2, 0xc4574a},
    [GLASS_ROOM] = {{SCARF, COAT, TOWEL, BROLLY}, {SLIPPERS, SHELLS, BASKET}, FLOWERS, 0xc98ae4, 0xf6ecd2, 0x5fa8b8},
    [SHED_ROOM] = {{COAT, SCARF, SCARF, HAT}, {BOOTS, WRAPPED, WRAPPED}, LOGS, 0xb8434f, 0xf6ecd2, 0x7fae9a},
    [TEAPOT_ROOM] = {{COAT, TOWEL, HANDLAMP, HAT}, {BOOTS, CRATE, BASKET}, FLOWERS, 0x5f7fc0, 0xe8b04c, 0xf6ecd2},
    [SORTING_ROOM] = {{COAT, BAG, BAG, HAT}, {BOOTS, WRAPPED, WRAPPED}, STAND, 0x3f6fa8, 0xf0b84a, 0x8a5a3c},
    [WEST_ROOM] = {{COAT, BAG, SCARF, HANDLAMP}, {BOOTS, BOOKS, SLIPPERS}, PLANT, 0xb83248, 0xf2c14e, 0x5a4a6a}, // Yours
    [WEIGH_HOUSE] = {{COIL, SMOCK, KEYS, HAT}, {BOOTS, FLOUR, CRATE}, BROOM, 0x3f8f86, 0xd79256, 0x5f4a44},
    [AIRING] = {{SMOCK, SOCKS, TOWEL, TOWEL}, {BASKET, SLIPPERS, BASKET}, BROOM, 0xd4e2f6, 0xffd25a, 0x9ab6e2},
    [REED_LOFT] = {{COAT, COIL, HORN, HAT}, {BOOTS, BASKET, FLOUR}, RUSHES, 0x569898, 0xe8b04c, 0x987253}};

static void open(float x, float y, float z, float r, float top, float h, int n, Color c) { // A taper with something on top of it
    linkBeam((V){x, y, z}, (V){x, y + h, z}, r, top, n, c);
}
// Small and round, or near enough from where anyone will be standing
static void lump(V c, float r, Color col) {
    linkBeam((V){c.x, c.y - r * .6f, c.z}, (V){c.x, c.y + r * .1f, c.z}, r * .7f, r, 7, col);
    linkBeam((V){c.x, c.y + r * .1f, c.z}, (V){c.x, c.y + r, c.z}, r, 0, 7, shade(col, 1.08f));
}
// One side of a cloth, with a front, two edges and a lighter hem
static void hang(const Face *f, float u, float y, float top, float hem, float drop, Color c) {
    V p = upon(f, u - top, y, .17f), q = upon(f, u + top, y, .17f), r = upon(f, u + hem, y - drop, .15f), s = upon(f, u - hem, y - drop, .15f);
    quad(p, q, r, s, c);
    quad(p, s, upon(f, u - hem, y - drop, .04f), upon(f, u - top, y, .04f), shade(c, .8f));
    quad(q, r, upon(f, u + hem, y - drop, .04f), upon(f, u + top, y, .04f), shade(c, .8f));
    quad(s, r, upon(f, u + hem, y - drop, .04f), upon(f, u - hem, y - drop, .04f), shade(c, .6f));
    facing(f, u, y - drop + .02f, .165f, hem * .9f, .05f, shade(c, 1.15f));
}
static void hoop(const Face *f, float u, float y, float d, float r, float thick, int n, Color c) {
    for (int i = 0; i < n; i++) {
        float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
        linkBeam(upon(f, u + r * sinf(a), y + r * cosf(a), d), upon(f, u + r * sinf(b), y + r * cosf(b), d), thick, thick, 4, c); // No ends to see
    }
}
static void onPeg(const Face *f, float u, int what, Color c, Color d) {
    const float y = 1.9f;
    switch (what) {
    case COAT:
        hang(f, u, y, .08f, .19f, .95f, c);
        for (int k = -1; k <= 1; k += 2) // Sleeves
            limb(upon(f, u + .11f * k, y - .08f, .12f), upon(f, u + .2f * k, y - .62f, .15f), .05f, .06f, 6, shade(c, .88f));
        for (int i = 0; i < 3; i++)
            facing(f, u, y - .3f - .2f * i, .178f, .018f, .036f, d);
        break;
    case SMOCK: // With the last job still on it
        hang(f, u, y, .1f, .2f, .75f, c);
        for (int i = 0; i < 5; i++)
            facing(f, u - .1f + .05f * ((i * 3) % 5), y - .3f - .08f * i, .178f, .024f, .04f, i % 2 ? d : shade(d, .7f));
        break;
    case APRON:
        hang(f, u, y - .06f, .09f, .17f, .7f, c);
        facing(f, u, y - .56f, .178f, .1f, .16f, d); // The pocket
        limb(upon(f, u - .08f, y - .06f, .15f), upon(f, u, y + .06f, .15f), .013f, .013f, 4, d);
        limb(upon(f, u + .08f, y - .06f, .15f), upon(f, u, y + .06f, .15f), .013f, .013f, 4, d);
        break;
    case HAT:
        limb(upon(f, u, y - .08f, .1f), upon(f, u, y - .06f, .15f), .26f, .26f, 9, c);
        limb(upon(f, u, y - .06f, .15f), upon(f, u, y - .04f, .34f), .15f, .12f, 9, c);
        linkBeam(upon(f, u, y - .06f, .155f), upon(f, u, y - .055f, .19f), .158f, .154f, 9, d);
        break;
    case SCARF:
        for (int k = -1; k <= 1; k += 2)
            for (int i = 0; i < 6; i++) {
                float high = y - .04f - (.12f + .02f * (k > 0)) * i;
                slab(f, u + .055f * k, high - .12f, .1f, .05f, .115f, .03f, i % 2 ? c : d);
            }
        break;
    case NET:
        for (int i = 0; i < 5; i++)
            for (int k = -1; k <= 1; k += 2)
                linkBeam(upon(f, u, y, .16f), upon(f, u + k * .05f * i, y - .95f + .03f * i * i, .13f), .009f, .009f, 3, c);
        for (int j = 1; j < 5; j++)
            linkBeam(upon(f, u - .052f * j, y - .21f * j, .15f), upon(f, u + .052f * j, y - .21f * j, .15f), .009f, .009f, 3, c);
        for (int k = -1; k <= 1; k++) // Floats
            limb(upon(f, u + .15f * k, y - .96f + .08f * (k != 0), .1f), upon(f, u + .15f * k, y - .96f + .08f * (k != 0), .19f), .045f, .045f, 7, d);
        break;
    case COIL:
        for (int i = 0; i < 3; i++)
            hoop(f, u, y - .24f - .02f * i, .1f + .035f * i, .2f - .01f * i, .024f, 8, i == 1 ? shade(d, .85f) : d);
        break;
    case BAG:
        limb(upon(f, u - .13f, y - .42f, .11f), upon(f, u, y + .03f, .12f), .018f, .018f, 4, shade(d, .7f));
        limb(upon(f, u + .13f, y - .42f, .11f), upon(f, u, y + .03f, .12f), .018f, .018f, 4, shade(d, .7f));
        slab(f, u, y - .72f, .1f, .17f, .32f, .07f, c);
        slab(f, u, y - .54f, .13f, .175f, .15f, .055f, shade(c, .82f));
        slab(f, u, y - .56f, .19f, .025f, .06f, .015f, BRASSY);
        break;
    case HANDLAMP: {
        limb(upon(f, u, y, .16f), upon(f, u, y - .12f, .16f), .012f, .012f, 4, INKY);
        V m = upon(f, u, y - .46f, .17f);
        taper(m.x, m.y, m.z, .1f, .1f, .04f, 7, INKY);
        int first = nv;
        taper(m.x, m.y + .04f, m.z, .07f, .08f, .2f, 7, 0xffd98a);
        aglow(first);
        taper(m.x, m.y + .24f, m.z, .11f, .03f, .1f, 7, INKY);
        break;
    }
    case TOWEL:
        hang(f, u, y - .02f, .13f, .14f, .62f, c);
        for (int i = 0; i < 2; i++)
            facing(f, u, y - .5f + .09f * i, .178f, .125f, .035f, d);
        break;
    case SPOONS:
        for (int i = -1; i <= 1; i++) {
            float len = .5f + .07f * i;
            limb(upon(f, u + .1f * i, y, .15f), upon(f, u + .1f * i, y - len, .15f), .014f, .014f, 5, HONEYPINE);
            limb(upon(f, u + .1f * i, y - len - .05f, .11f), upon(f, u + .1f * i, y - len - .05f, .19f), .05f, .065f, 7, i ? BRASSY : OAK);
        }
        break;
    case BROLLY:
        limb(upon(f, u, y - .12f, .15f), upon(f, u, y - .82f, .15f), .075f, .012f, 7, c);
        limb(upon(f, u, y - .82f, .15f), upon(f, u, y - .92f, .15f), .01f, .008f, 4, INKY);
        limb(upon(f, u, y + .02f, .15f), upon(f, u, y - .12f, .15f), .016f, .016f, 5, OAKDARK);
        limb(upon(f, u, y + .02f, .15f), upon(f, u + .08f, y + .02f, .15f), .016f, .016f, 5, OAKDARK);
        break;
    case TINY_HAT: // A chimney's, or something's that lost it
        limb(upon(f, u, y - .1f, .12f), upon(f, u, y - .09f, .15f), .17f, .17f, 9, c);
        limb(upon(f, u, y - .09f, .15f), upon(f, u, y - .05f, .37f), .1f, .02f, 8, c);
        limb(upon(f, u, y - .05f, .36f), upon(f, u, y - .05f, .42f), .035f, .035f, 6, d);
        break;
    case HORN:
        limb(upon(f, u - .13f, y - .4f, .14f), upon(f, u + .02f, y - .2f, .14f), .015f, .03f, 6, d);
        limb(upon(f, u + .02f, y - .2f, .14f), upon(f, u + .1f, y - .1f, .2f), .03f, .13f, 9, shade(d, 1.1f));
        limb(upon(f, u, y, .15f), upon(f, u, y - .23f, .15f), .01f, .01f, 4, c);
        break;
    case SOCKS: // Not a pair
        for (int k = -1; k <= 1; k += 2) {
            Color s = k < 0 ? c : d;
            float v = u + .1f * k, low = y - .42f - .05f * k;
            linkBeam(upon(f, v, y - .02f, .13f), upon(f, v, low, .13f), .055f, .05f, 7, s);
            limb(upon(f, v, low, .13f), upon(f, v + .1f, low - .04f, .14f), .052f, .045f, 7, s);
            limb(upon(f, v, y - .02f, .13f), upon(f, v, y - .1f, .13f), .06f, .06f, 7, shade(s, 1.25f));
        }
        break;
    case KEYS:
        hoop(f, u, y - .1f, .15f, .09f, .012f, 9, BRASSY);
        for (int i = -1; i <= 1; i++) {
            V top = upon(f, u + .05f * i, y - .19f, .15f), end = upon(f, u + .11f * i, y - .42f - .03f * !i, .15f);
            limb(top, end, .014f, .014f, 5, i ? BRASSY : 0x9aa0b0);
            slab(f, u + .11f * i + .02f, end.y, .14f, .025f, .04f, .02f, i ? BRASSY : 0x9aa0b0);
        }
    }
}
static void pair(const Face *f, float u, float s, float tall, Color c) {
    for (int k = -1; k <= 1; k += 2) {
        V m = upon(f, u + .1f * s * k, 0, .3f);
        if (tall)
            taper(m.x, 0, m.z, .075f * s, .085f * s, tall * s, 7, c);
        else // Slippers. There's a bobble on each
            ball((V){m.x, .1f * s, m.z + .17f * s}, .035f * s, LINEN);
        box3(m.x, .005f, m.z + .09f * s, .07f * s, (tall ? .11f : .08f) * s, .13f * s, shade(c, .8f));
    }
}
static void onFloor(const Face *f, float u, int what, const Porch *p) {
    V m = upon(f, u, 0, .3f);
    switch (what) {
    case BOOTS:
        pair(f, u, 1, .36f, p->c);
        break;
    case SMALL_BOOTS:
        pair(f, u, .66f, .34f, p->b);
        break;
    case SLIPPERS:
        pair(f, u, .85f, 0, p->a);
        break;
    case BASKET:
        taper(m.x, .005f, m.z, .14f, .2f, .22f, 10, 0xb98a5c);
        taper(m.x, .2f, m.z, .212f, .212f, .04f, 10, 0xd9b07a);
        for (int i = 0; i < 4; i++)
            lump((V){m.x + .09f * sinf(i * 1.7f), .24f, m.z + .08f * cosf(i * 1.7f)}, .075f, i % 2 ? p->a : p->b);
        break;
    case PAIL:
        taper(m.x, .005f, m.z, .12f, .17f, .28f, 10, 0x8fa0ac);
        taper(m.x, .11f, m.z, .149f, .153f, .03f, 10, p->a);
        for (int i = 0; i < 6; i++) {
            float a = PI * i / 6 - PI / 2, b = a + PI / 6;
            linkBeam((V){m.x + .17f * sinf(a), .28f + .15f * cosf(a), m.z}, (V){m.x + .17f * sinf(b), .28f + .15f * cosf(b), m.z}, .01f, .01f, 4, INKY);
        }
        break;
    case FLOUR:
        open(m.x, .005f, m.z, .18f, .2f, .2f, 8, 0xd9c49a);
        open(m.x, .205f, m.z, .2f, .07f, .16f, 8, 0xd9c49a);
        taper(m.x, .355f, m.z, .06f, .1f, .07f, 8, 0xe8d8b0);
        facing(f, u, .1f, .505f, .06f, .1f, p->c);
        break;
    case CRATE:
        box3(m.x, .005f, m.z, .19f, .28f, .15f, HONEYPINE);
        for (int i = 0; i < 2; i++)
            slab(f, u, .06f + .13f * i, .44f, .2f, .06f, .02f, shade(HONEYPINE, 1.18f));
        for (int i = -1; i <= 1; i++) // Handles sticking out
            limb((V){m.x + .1f * i, .24f, m.z}, (V){m.x + .15f * i, .46f + .04f * i, m.z - .04f}, .02f, .024f, 5, i ? p->b : p->a);
        break;
    case BOOKS:
        for (int i = 0; i < 4; i++) {
            Color c = i == 1 ? p->b : i == 2 ? p->c : shade(p->a, 1 - .1f * i);
            float x = m.x + .025f * ((i * 2) % 3);
            box3(x, .005f + .08f * i, m.z, .17f - .015f * i, .075f, .12f, c);
            box3(x + .012f, .02f + .08f * i, m.z + .008f, .165f - .015f * i, .045f, .12f, LINEN);
        }
        break;
    case POTS_OF_PAINT:
        for (int i = 0; i < 3; i++) {
            V n = upon(f, u - .13f + .13f * i, 0, i == 1 ? .42f : .24f);
            Color c = i == 0 ? p->b : i == 1 ? p->c : BRASSY;
            taper(n.x, .005f, n.z, .085f, .085f, .17f, 9, 0x9aa0b0);
            taper(n.x, .172f, n.z, .08f, .08f, .012f, 9, c);
            slab(f, u - .13f + .13f * i, .05f, (i == 1 ? .42f : .24f) + .08f, .03f, .1f, .012f, c); // A drip
        }
        break;
    case WRAPPED:
        box3(m.x, .005f, m.z, .18f, .2f, .13f, 0xc9a070);
        box3(m.x, .004f, m.z, .025f, .204f, .133f, p->a);
        box3(m.x, .004f, m.z, .183f, .204f, .022f, p->a);
        for (int k = -1; k <= 1; k += 2)
            limb((V){m.x, .21f, m.z}, (V){m.x + .08f * k, .27f, m.z}, .012f, .035f, 5, p->a);
        break;
    case SHELLS:
        for (int i = 0; i < 4; i++) {
            float x = m.x - .15f + .1f * i, z = m.z + .06f * (i % 2 ? 1 : -1);
            taper(x, .005f, z, .075f, .05f, .05f, 7, i % 2 ? p->a : LINEN);
            taper(x, .055f, z, .05f, .008f, .08f, 7, i % 2 ? shade(p->a, 1.1f) : 0xf0a08a);
        }
        break;
    case HAWSER:
        for (int i = 0; i < 4; i++)
            for (int j = 0; j < 10; j++) {
                float a = j * PI / 5, b = a + PI / 5, r = .19f - .015f * (i % 2);
                linkBeam((V){m.x + r * sinf(a), .03f + .05f * i, m.z + r * cosf(a)}, (V){m.x + r * sinf(b), .03f + .05f * i, m.z + r * cosf(b)}, .026f, .026f, 4, i % 2 ? p->b : shade(p->b, .84f));
            }
    }
}
static void beside(float x, float z, int what, const Porch *p) {
    switch (what) {
    case PLANT:
    case FLOWERS:
#if defined(DF_IOS_PORT)
        dfHousePlant(x, z, 1.05f, p == porches + TOR_ROOM ? DFIndoorFern : what == FLOWERS ? DFPrimroses : DFIndoorLeaves,
                     p == porches + CAT_HOTEL ? 0x6385ae : p->a);
#else
        pot(x, z, 1.05f, what == FLOWERS);
#endif
        break;
    case BARREL:
        open(x, .005f, z, .25f, .31f, .34f, 11, OAK);
        taper(x, .345f, z, .31f, .25f, .34f, 11, OAK);
        for (int i = 0; i < 3; i++)
            open(x, .06f + .27f * i, z, i == 1 ? .32f : .276f, i == 1 ? .32f : .286f, .05f, 11, 0x6a7080);
        taper(x, .686f, z, .23f, .23f, .015f, 11, shade(OAK, 1.2f));
        lump((V){x + .06f, .75f, z}, .09f, p->b);
        break;
    case CHURN:
        taper(x, .005f, z, .24f, .24f, .5f, 11, 0xb4c0cc);
        taper(x, .505f, z, .24f, .13f, .16f, 11, 0xa4b0bc);
        taper(x, .665f, z, .13f, .16f, .1f, 11, 0xb4c0cc);
        taper(x, .765f, z, .17f, .1f, .05f, 11, p->a);
        for (int k = -1; k <= 1; k += 2)
            limb((V){x + .23f * k, .46f, z}, (V){x + .17f * k, .7f, z}, .02f, .02f, 5, 0x8a96a2);
        break;
    case STAND:
        taper(x, .005f, z, .17f, .2f, .52f, 9, p->c);
        taper(x, .5f, z, .21f, .21f, .04f, 9, BRASSY);
        for (int i = 0; i < 3; i++) {
            float a = i * 2.1f;
            V low = {x + .06f * sinf(a), .3f, z + .06f * cosf(a)}, high = {x + .15f * sinf(a), .94f, z + .15f * cosf(a)};
            limb(low, high, .05f, .035f, 6, i == 0 ? p->a : i == 1 ? p->b : 0xc4574a);
            limb(high, (V){high.x, 1.08f, high.z}, .015f, .015f, 5, OAKDARK);
            limb((V){high.x, 1.08f, high.z}, (V){high.x + .08f, 1.06f, high.z}, .015f, .015f, 5, OAKDARK);
        }
        break;
    case RUSHES:
        taper(x, .005f, z, .15f, .22f, .3f, 9, p->c);
        taper(x, .305f, z, .22f, .13f, .14f, 9, shade(p->c, 1.12f));
        for (int i = 0; i < 9; i++) {
            float a = i * 2.4f, r = .08f + .025f * (i % 4), h = 1 + .12f * (i % 3);
            V tip = {x + 2 * r * sinf(a), h, z + 2 * r * cosf(a)};
            limb((V){x, .4f, z}, tip, .014f, .01f, 4, 0x8a9a5a);
            if (i % 2)
                limb(tip, (V){tip.x + .02f * sinf(a), h + .2f, tip.z + .02f * cosf(a)}, .035f, .03f, 6, 0x8a5a3a);
        }
        break;
    case LOGS:
        for (int row = 0; row < 3; row++)
            for (int i = 0; i < 3 - row; i++) {
                float u = x + .21f * (i - (2 - row) * .5f), y = .11f + .18f * row;
                limb((V){u, y, z - .24f}, (V){u, y, z + .24f}, .1f, .1f, 8, (row + i) % 2 ? OAK : 0x7a4a34);
                limb((V){u, y, z + .24f}, (V){u, y, z + .245f}, .08f, .08f, 8, 0xe0b880);
            }
        break;
    case STACK: // Read, reading and will read
        for (int i = 0; i < 9; i++) {
            Color c = i % 3 == 0 ? p->a : i % 3 == 1 ? p->b : p->c;
            float lean = .03f * sinf(i * 1.9f);
            box3(x + lean, .005f + .1f * i, z, .23f - .02f * (i % 3), .094f, .17f, c);
            box3(x + lean + .01f, .023f + .1f * i, z + .01f, .225f - .02f * (i % 3), .058f, .17f, LINEN);
        }
        break;
    case BROOM:
        limb((V){x, .3f, z}, (V){x + .1f, 1.62f, z - .34f}, .024f, .022f, 6, HONEYPINE);
        limb((V){x - .012f, .02f, z + .03f}, (V){x, .34f, z}, .17f, .05f, 8, 0xd9b46a);
        limb((V){x - .001f, .3f, z}, (V){x + .003f, .35f, z - .012f}, .062f, .055f, 8, p->a);
        break;
    case LADDER:
        for (int k = -1; k <= 1; k += 2)
            limb((V){x + .19f * k, .01f, z + .12f}, (V){x + .15f * k, 1.7f, z - .35f}, .032f, .028f, 6, HONEYPINE);
        for (int i = 0; i < 5; i++) {
            float t = .14f + .17f * i, wide = .19f - .04f * t;
            limb((V){x - wide, .01f + 1.69f * t, z + .12f - .47f * t}, (V){x + wide, .01f + 1.69f * t, z + .12f - .47f * t}, .022f, .022f, 6, i == 3 ? p->a : HONEYPINE);
        }
        break;
    case CHAIR:
        legs(x, z, .17f, .16f, .42f, OAKDARK);
        box3(x, .42f, z, .21f, .05f, .2f, OAK);
        box3(x, .47f, z, .18f, .06f, .17f, p->a);
        for (int k = -1; k <= 1; k += 2)
            box3(x + .17f * k, .47f, z - .17f, .025f, .56f, .025f, OAKDARK);
        for (int i = 0; i < 2; i++)
            box3(x, .68f + .2f * i, z - .17f, .17f, .08f, .02f, OAK);
    }
}
void doorway2(float w, float d, int area) {
    if (area >= COUNT(porches) || !porches[area].side)
        return;
    const Porch *p = porches + area;
    Face south = inside(SOUTH_WALL, w, d);
    slab(&south, 2.05f, 1.86f, 0, .82f, .1f, .07f, OAK);
    for (int i = 0; i < 4; i++) {
        float u = 1.45f + .4f * i;
        limb(upon(&south, u, 1.91f, .07f), upon(&south, u, 1.97f, .2f), .025f, .03f, 5, BRASSY);
        Color c = i % 3 == 0 ? p->a : i == 1 ? p->b : p->c, e = i % 3 == 0 ? p->b : i == 1 ? p->c : p->a;
        onPeg(&south, u, p->peg[i], c, e);
        if (i < 3)
            onFloor(&south, 1.45f + .52f * i, p->floor[i], p);
    }
    beside(-1.55f, -d + .5f, p->side, p);
}
