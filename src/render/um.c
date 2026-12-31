#if defined(__APPLE__)
#include "DFInterior.h"
#endif
#include "callroom.h"
#include "dungeon.h"
#include "expression.h"
#include "manners.h"
#include "rig.h"
#include "thicket.h"
#include <string.h>

// An island that's been forgotten, and the back of a cupboard. Everything on
// Um is built in color. Then wash() takes the color out again, until somebody
// remembers it. The rules are in src/game/um.c.
enum {
    PAPERY = 0xfbf3e2, INKLINE = 0x4a4658, CARDBACK = 0x5b6fb8, CARDDARK = 0x46589c, CARDGOLD = 0xffcf5a, LAWN = 0x7cc47a, LAWNLIT = 0x97d68a, SANDY = 0xe9d6a0, SANDYLIT = 0xf3e4b8,
    TRACKLAWN = 0xa8c86a, TRACKLIT = 0xbcd67e, ICINGLAWN = 0xe6a8c0, ICINGLIT = 0xf2bfd2, WATERY = 0x4fa9d8, WATERLIT = 0x86d0f0, REDPAINT = 0xd9483f, BLUEPAINT = 0x3f78c8, YOLK = 0xffc53d, LEAFY = 0x4f9f62,
    WOODY = 0xa8703f, WOODLIT = 0xc98d55, WOODDIM = 0x7a4f30, STEELY = 0x8c95a8, SPONGE = 0xe8b878, FROSTED = 0xffe3ee, JAMMY = 0xc8375a, CARDBOARD = 0xc79a62, CARDLIT = 0xdcb27a, TAPE = 0xf0e0b8,
    PLANK = 0x5e4030, PLANKLIT = 0x6e4c38, PANELING = 0x4a3228, DUSTY = 0xa59db0, DUSTLIT = 0xbdb6c6, DUSTDIM = 0x857d92, PLUSHY = 0xf4e2c6, PLUSHDIM = 0xe0c49c, EARPINK = 0xf0a0ac
};
static const Guest listLook = {2, 3, 1, 4, 2, NIGHTCOAT}, mendLook = {3, 0, 4, 1, 5, SMITH_APRON | SITTING_DOWN}, metLook = {0, 5, 3, 2, 4, MOSSCLOAK | SITTING_DOWN};
static const float heart[UM_KINDS][2] = {{-9.6f, 8}, {9.6f, 8}, {9.4f, -6.6f}, {-9.4f, -6.6f}}; // Where each quarter's color starts from
static int covered; // The rug with ears under it, this frame

static void block(float x, float y, float z, float wide, float high, float deep, Color c) { // By its middle, and its whole size
    box3(x, y - high / 2, z, wide / 2, high, deep / 2, c);
}
static float speck(int i) {
    float v = sinf(i * 37.719f + 1.3f) * 43758.547f;
    return v - floorf(v);
}
static void fade(Vertex *v, float c) { // To pencil, and as far back as it's got
    float gray = 62 + .66f * (.3f * v->r + .59f * v->g + .11f * v->b);
    v->r = (unsigned char)(gray + c * (v->r - gray));
    v->g = (unsigned char)(gray + c * (v->g - gray));
    v->b = (unsigned char)(gray + 3 + c * (v->b - gray - 3));
}
static void wash(int first, float c) {
    if (c < 1)
        for (int i = first; i < nv; i++)
            fade(verts + i, c);
}
static void ripple(int first, int kind, float u) { // It comes in from the middle, like something spilled
    for (int i = first; i < nv; i++)
        fade(verts + i, clamp((21 * u - dist(verts[i].x - heart[kind][0], verts[i].z - heart[kind][1])) / 2.5f + .5f, 0, 1));
}
static float backBy(const Game *g, int kind) {
    return g->p.um >> (3 + kind) & 1 ? 1 - g->um.bloom[kind] / (float)BLOOM_TICKS : 0;
}
float umColor(const Game *g) {
    return (backBy(g, KITE_PAIR) + backBy(g, BOAT_PAIR) + backBy(g, TRAIN_PAIR) + backBy(g, CAKE_PAIR)) / 4;
}
// A flat bit of something, corners in order from the bottom left. You see it from in front
static void cut(const Stand *q, const float (*p)[2], int n, float ahead, Color c) {
    V a = in(q, p[0][0], p[0][1], ahead);
    for (int i = 1; i + 1 < n; i++)
        tri(a, in(q, p[i][0], p[i][1], ahead), in(q, p[i + 1][0], p[i + 1][1], ahead), c);
}
static void tab(const Stand *q, float u, float y, float wide, float high, float ahead, Color c) {
    const float a = u - wide / 2, b = u + wide / 2, lo = y - high / 2, hi = y + high / 2;
    cut(q, (float[][2]){{a, lo}, {a, hi}, {b, hi}, {b, lo}}, 4, ahead, c);
}
static void spot(const Stand *q, float u, float y, float r, float ahead, Color c) {
    float p[10][2];
    for (int k = 0; k < 10; k++)
        p[k][0] = u - r * cosf(k * PI / 5), p[k][1] = y + r * sinf(k * PI / 5);
    cut(q, p, 10, ahead, c);
}
static void board(const Stand *q, float y, float wide, float high, float deep, Color c, Color edge) { // Both sides and all the way round
    const float w = wide / 2, lo = y - high / 2, hi = y + high / 2, d = deep / 2;
    V v[8];
    for (int k = 0; k < 8; k++)
        v[k] = in(q, k & 1 ? w : -w, k & 2 ? hi : lo, k & 4 ? d : -d);
    quad(v[4], v[6], v[7], v[5], c);
    quad(v[1], v[3], v[2], v[0], c);
    quad(v[5], v[7], v[3], v[1], edge);
    quad(v[0], v[2], v[6], v[4], edge);
    quad(v[6], v[2], v[3], v[7], edge);
}

// ---- The four things they'd forgotten
static void kiteShape(const Stand *q, float x, float y, float size, float ahead, Color a, Color b) {
    const float w = .62f * size, up = .7f * size, down = .95f * size;
    cut(q, (float[][2]){{x - w, y}, {x, y + up}, {x, y - down}}, 3, ahead, a);
    cut(q, (float[][2]){{x, y - down}, {x, y + up}, {x + w, y}}, 3, ahead, b);
}
static void picture(const Stand *q, int kind, float d) { // As they're drawn on the cards
    if (kind == KITE_PAIR) {
        kiteShape(q, 0, 1.42f, .62f, d, REDPAINT, YOLK);
        for (int k = 0; k < 3; k++)
            tab(q, k % 2 ? .1f : -.08f, .7f - .13f * k, .18f, .07f, d, k % 2 ? BLUEPAINT : REDPAINT);
    } else if (kind == BOAT_PAIR) {
        tab(q, 0, .72f, 1.02f, .16f, d, WATERY);
        cut(q, (float[][2]){{-.3f, .8f}, {-.44f, 1.02f}, {.44f, 1.02f}, {.3f, .8f}}, 4, d + .004f, REDPAINT);
        tab(q, 0, 1.32f, .04f, .62f, d, WOODDIM);
        cut(q, (float[][2]){{.05f, 1.08f}, {.05f, 1.64f}, {.42f, 1.1f}}, 3, d, CARDGOLD);
        cut(q, (float[][2]){{-.34f, 1.1f}, {-.05f, 1.52f}, {-.05f, 1.08f}}, 3, d, BLUEPAINT);
    } else if (kind == TRAIN_PAIR) {
        tab(q, 0, .72f, 1.04f, .05f, d, STEELY);
        tab(q, .1f, 1.05f, .66f, .34f, d, BLUEPAINT);
        tab(q, -.28f, 1.2f, .32f, .62f, d + .004f, REDPAINT);
        tab(q, -.28f, 1.32f, .18f, .2f, d + .008f, WATERLIT);
        tab(q, .3f, 1.34f, .12f, .28f, d, INKLINE);
        spot(q, .36f, 1.6f, .09f, d, STEELY), spot(q, .22f, 1.7f, .06f, d, STEELY);
        for (int k = -1; k <= 1; k++)
            spot(q, .3f * k, .84f, .12f, d + .012f, INKLINE), spot(q, .3f * k, .84f, .05f, d + .016f, CARDGOLD);
    } else {
        tab(q, 0, .82f, .9f, .36f, d, SPONGE);
        tab(q, 0, .84f, .9f, .07f, d + .004f, JAMMY);
        tab(q, 0, 1.12f, .62f, .26f, d, FROSTED);
        for (int k = -1; k <= 1; k++) {
            tab(q, .19f * k, 1.36f, .06f, .24f, d, k ? WATERY : REDPAINT);
            cut(q, (float[][2]){{.19f * k - .045f, 1.53f}, {.19f * k, 1.66f}, {.19f * k + .045f, 1.53f}, {.19f * k, 1.48f}}, 4, d, YOLK);
        }
    }
}
static void bigCard(const Game *g, int i, float t) {
    const UmTrip *s = &g->um;
    const bool kept = g->p.um >> (3 + umCards[i]) & 1, up = kept || s->up[0] == i + 1 || s->up[1] == i + 1;
    float turn = s->turning[i] / (float)CARD_TURN, flip = up ? 1 - turn : turn, a = atan2f(sites[UM_CARD + i].x, sites[UM_CARD + i].z - .4f);
    flip = flip * flip * (3 - 2 * flip);
    V at = {6.1f * sinf(a), .1f + .5f * sinf(flip * PI) + (kept ? .03f * sinf(t * 1.6f + i) : 0), .4f + 6.1f * cosf(a)};
    float face = a + PI + PI * flip;
    Stand q = {at, sinf(face), cosf(face), 1, 1}, r = {at, -sinf(face), -cosf(face), 1, 1};
    if (!inView(at.x, at.z, 1.4f))
        return;
    int first = nv;
    board(&q, 1.12f, 1.34f, 2, .1f, PAPERY, 0xe0d4ba);
    for (int side = 0; side < 2; side++) { // The same on both sides. You can't go round the back and look
        const Stand *f = side ? &r : &q;
        if (flip >= .5f) {
            picture(f, umCards[i], .056f);
            continue;
        }
        tab(f, 0, 1.12f, 1.16f, 1.82f, .056f, CARDBACK);
        tab(f, 0, 1.12f, 1.02f, 1.68f, .06f, CARDDARK);
        for (int k = 0; k < 4; k++)
            spot(f, k % 2 ? .38f : -.38f, k / 2 ? 1.82f : .42f, .07f, .064f, CARDGOLD);
        for (int k = 0; k < 9; k++) { // What was I going to say?
            float u = -2.1f + .5f * k;
            spot(f, -.21f * sinf(u), 1.4f + .21f * cosf(u), .065f, .064f, CARDGOLD);
        }
        tab(f, 0, 1.08f, .12f, .24f, .064f, CARDGOLD);
        spot(f, 0, .8f, .08f, .064f, CARDGOLD);
    }
    aglow(first);
    contact(UM, at.x, at.z, .8f, .5f, 90);
    if (up)
        glowPool(UM, at.x, at.z, 2.2f, 90, 0xffe9b0);
    stats.actors++;
}
static void lollyTree(float x, float z, float h, Color c) {
    taper(x, 0, z, .16f, .1f, h, 6, WOODDIM);
    taper(x, h - .45f, z, .45f, .92f, .55f, 9, shade(c, .85f));
    taper(x, h + .1f, z, .92f, .8f, .5f, 9, c);
    taper(x, h + .6f, z, .8f, .16f, .55f, 9, shade(c, 1.12f));
}
static void lawn(int kind, Color c, Color lit) { // A quarter of it
    static const float from[UM_KINDS] = {-PI / 2, 0, PI / 2, PI};
    static const float ring[] = {0, 5.4f, 8.8f, 12.2f, 16};
    for (int j = 0; j < 4; j++)
        for (int k = 0; k < 8; k++) {
            float a = from[kind] + k * PI / 16, b = a + PI / 16, r0 = ring[j], r1 = ring[j + 1];
            quad((V){r0 * sinf(a), .02f, r0 * cosf(a)}, (V){r0 * sinf(b), .02f, r0 * cosf(b)}, (V){r1 * sinf(b), .02f, r1 * cosf(b)}, (V){r1 * sinf(a), .02f, r1 * cosf(a)}, (j + k) % 2 ? blend(c, lit, .3f) : blend(c, lit, .7f));
        }
    for (int k = 0; k < 26; k++) { // Grass, and whatever's in it
        float a = from[kind] + PI / 2 * speck(k + 40 * kind), r = 3 + 12.4f * sqrtf(speck(k * 3 + 7 + 40 * kind)), x = r * sinf(a), z = r * cosf(a), h = .18f + .16f * speck(k + 9);
        if (umSolid(x, z, .5f, 0) || fabsf(x) < 1.3f)
            continue;
        for (int j = -1; j <= 1; j++)
            tri((V){x - .04f + .06f * j, 0, z}, (V){x + .11f * j, h * (j ? .75f : 1), z + .03f * j}, (V){x + .04f + .06f * j, 0, z}, shade(c, .8f)), tri((V){x + .04f + .06f * j, 0, z}, (V){x + .11f * j, h * (j ? .75f : 1), z + .03f * j}, (V){x - .04f + .06f * j, 0, z}, shade(c, .8f));
        if (k % 3 == 0)
            taper(x + .16f, 0, z, .02f, .02f, .2f, 3, LEAFY), taper(x + .16f, .18f, z, .05f, .1f, .07f, 6, (Color[]){YOLK, 0xffffff, REDPAINT, JAMMY}[kind]);
    }
}
static void quarter(int kind) { // What stands still
    if (kind == KITE_PAIR) {
        lawn(kind, LAWN, LAWNLIT);
        taper(-9.6f, 0, 8, 3, 2.5f, .8f, 16, shade(LAWN, .92f));
        taper(-9.6f, .8f, 8, 2.5f, 1.5f, .8f, 16, LAWN);
        taper(-9.6f, 1.6f, 8, 1.5f, .3f, .4f, 14, LAWNLIT);
        for (int k = 0; k < 3; k++) { // Something for the strings to be tied to
            float a = 1.1f + k * 2.1f;
            taper(-9.6f + 1.2f * sinf(a), 1.4f, 8 + 1.2f * cosf(a), .09f, .07f, .8f, 6, WOODY);
            ball((V){-9.6f + 1.2f * sinf(a), 2.24f, 8 + 1.2f * cosf(a)}, .13f, (Color[]){REDPAINT, YOLK, BLUEPAINT}[k]);
        }
        for (int k = 0; k < 5; k++) { // Steps, for running down
            float u = k / 4.f;
            taper(-7 - .32f * k, .16f + .28f * k, 6 + .26f * k, .4f, .36f, .1f, 7, u > .5f ? SANDYLIT : SANDY);
        }
        lollyTree(-13.6f, 4.4f, 1.7f, LEAFY), lollyTree(-4.6f, 13.4f, 1.9f, 0x6cb86a), lollyTree(-6.2f, 14.2f, 1.4f, LEAFY);
    } else if (kind == BOAT_PAIR) {
        lawn(kind, SANDY, SANDYLIT);
        taper(9.6f, .02f, 8, 3, 2.9f, .06f, 22, 0xcdb67c);
        for (int k = 0; k < 20; k++) {
            float a = k * PI / 10;
            taper(9.6f + 2.75f * sinf(a), 0, 8 + 2.75f * cosf(a), .42f, .3f, .34f + .1f * speck(k), 7, k % 2 ? STEELY : 0xa9b2c2);
        }
        taper(9.6f, .05f, 8, 2.6f, 2.6f, .1f, 22, WATERY);
        for (int k = 0; k < 5; k++)
            block(6.6f + .42f * k, .5f, 7.2f, .38f, .1f, 1, k % 2 ? WOODY : WOODLIT);
        for (int k = 0; k < 4; k++)
            taper(6.6f + 1.6f * (k / 2), 0, 6.8f + .8f * (k % 2), .07f, .07f, .5f, 6, WOODDIM);
        for (int k = 0; k < 7; k++) { // Reeds
            float a = .4f + .17f * k;
            taper(9.6f + 2.35f * sinf(a), .1f, 8 + 2.35f * cosf(a), .025f, .02f, .8f + .3f * speck(k), 4, LEAFY);
            taper(9.6f + 2.35f * sinf(a), .8f + .2f * speck(k), 8 + 2.35f * cosf(a), .06f, .06f, .26f, 6, WOODDIM);
        }
        taper(13.6f, 0, 5, .1f, .08f, 2.2f, 6, WOODLIT); // Who's fourth
        block(13.6f, 1.9f, 4.94f, 1, .6f, .08f, PAPERY);
        lollyTree(4.8f, 13.6f, 1.7f, 0x5cb0a0), lollyTree(12.8f, 3.4f, 1.3f, 0x74c0a8);
    } else if (kind == TRAIN_PAIR) {
        lawn(kind, TRACKLAWN, TRACKLIT);
        taper(9.4f, .02f, -6.6f, 2.85f, 2.8f, .08f, 24, 0xb7a58c);
        taper(9.4f, .08f, -6.6f, 1.55f, 1.5f, .04f, 20, LEAFY);
        for (int k = 0; k < 24; k++) { // Sleepers. That's what they're called
            float a = k * PI / 12, s = sinf(a), c = cosf(a);
            limb((V){9.4f + 1.72f * s, .13f, -6.6f + 1.72f * c}, (V){9.4f + 2.62f * s, .13f, -6.6f + 2.62f * c}, .06f, .06f, 4, WOODDIM);
            for (int j = 0; j < 2; j++) {
                float r = 1.95f + .44f * j, b = a + PI / 12;
                limb((V){9.4f + r * s, .2f, -6.6f + r * c}, (V){9.4f + r * sinf(b), .2f, -6.6f + r * cosf(b)}, .035f, .035f, 4, STEELY);
            }
        }
        block(9.4f, .5f, -6.6f, 1.3f, .8f, 1, SANDYLIT); // A station, in the middle, for nobody bigger than a mouse
        for (int k = 0; k < 6; k++)
            block(9.4f, .96f + .07f * k, -6.6f, 1.7f - .16f * k, .08f, 1.3f - .2f * k, k % 2 ? REDPAINT : shade(REDPAINT, 1.12f));
        block(9.4f, .38f, -6.08f, .3f, .5f, .05f, BLUEPAINT), block(9, .62f, -6.08f, .24f, .24f, .05f, YOLK), block(9.8f, .62f, -6.08f, .24f, .24f, .05f, YOLK);
        taper(6.2f, 0, -9.2f, .08f, .07f, 1.9f, 6, PAPERY);
        block(6.4f, 1.76f, -9.2f, .62f, .16f, .06f, REDPAINT);
        ball((V){6.2f, 1.98f, -9.2f}, .1f, YOLK);
        lollyTree(13.6f, -4, 1.6f, 0xe0a24a), lollyTree(7.4f, -12.6f, 1.8f, 0xd88a3c), lollyTree(12.6f, -9, 1.3f, 0xe8b85a);
    } else {
        lawn(kind, ICINGLAWN, ICINGLIT);
        static const float tier[3][3] = {{2.15f, 0, 1.1f}, {1.55f, 1.1f, .9f}, {.95f, 2, .75f}};
        taper(-9.4f, .02f, -6.6f, 2.7f, 2.6f, .12f, 22, 0xffffff);
        for (int j = 0; j < 3; j++) {
            float r = tier[j][0], y = tier[j][1] + .1f, h = tier[j][2];
            taper(-9.4f, y, -6.6f, r, r, h, 20, SPONGE);
            taper(-9.4f, y + h * .4f, -6.6f, r * 1.012f, r * 1.012f, .13f, 20, JAMMY);
            taper(-9.4f, y + h - .16f, -6.6f, r * 1.04f, r * 1.03f, .2f, 20, FROSTED);
            for (int k = 0; k < 10 - 2 * j; k++) { // It's run down the side a bit
                float a = k * 2 * PI / (10 - 2 * j) + j;
                limb((V){-9.4f + r * 1.02f * sinf(a), y + h - .1f, -6.6f + r * 1.02f * cosf(a)}, (V){-9.4f + r * 1.02f * sinf(a), y + h - .3f - .2f * speck(k + 11 * j), -6.6f + r * 1.02f * cosf(a)}, .11f, .08f, 6, FROSTED);
                ball((V){-9.4f + r * .88f * sinf(a + .3f), y + h + .1f, -6.6f + r * .88f * cosf(a + .3f)}, .12f, k % 2 ? REDPAINT : YOLK);
            }
        }
        for (int k = 0; k < 5; k++) {
            float a = k * 2 * PI / 5;
            taper(-9.4f + .55f * sinf(a), 2.85f, -6.6f + .55f * cosf(a), .06f, .06f, .5f, 6, k % 2 ? WATERY : PAPERY);
        }
        for (int k = 0; k < 4; k++) { // One each
            float x = -6.4f - .3f * k + 1.1f * speck(k), z = -10.4f - .7f * (k % 2) - .5f * k, s = .42f + .16f * speck(k + 5);
            Color c = (Color[]){BLUEPAINT, YOLK, LEAFY, REDPAINT}[k];
            block(x, s / 2, z, s, s, s, c), block(x, s / 2, z, s * 1.03f, s * 1.02f, s * .2f, PAPERY), block(x, s / 2, z, s * .2f, s * 1.02f, s * 1.03f, PAPERY);
            ball((V){x - .07f, s + .06f, z}, .08f, PAPERY), ball((V){x + .07f, s + .06f, z}, .08f, PAPERY);
        }
        lollyTree(-13.8f, -3.6f, 1.6f, 0xf0a0c0), lollyTree(-4.8f, -13.4f, 1.8f, 0xe88ab0), lollyTree(-12.6f, -9.6f, 1.3f, 0xf6b8d0);
    }
}
static void moving(int kind, float c, float t) { // And what doesn't. If nobody remembers it, it isn't there
    if (c <= 0)
        return;
    float size = c * c * (3 - 2 * c);
    if (kind == KITE_PAIR)
        for (int k = 0; k < 3; k++) {
            float a = 1.1f + k * 2.1f, sway = sinf(t * .8f + 2 * k);
            V peg = {-9.6f + 1.2f * sinf(a), 2.3f, 8 + 1.2f * cosf(a)}, m = {peg.x + (2.2f * (k - 1) + .7f * sway) * size, 2.3f + (3.4f + .7f * k + .4f * sinf(t * 1.1f + k)) * size, peg.z + (1.6f + .3f * k) * size};
            Color one = (Color[]){REDPAINT, YOLK, BLUEPAINT}[k], two = (Color[]){YOLK, BLUEPAINT, PAPERY}[k];
            limb(peg, m, .012f, .012f, 3, PAPERY);
            for (int side = 0; side < 2; side++) {
                Stand q = {m, 0, side ? 1 : -1, 1, 1};
                kiteShape(&q, 0, 0, 1.15f * size, .02f, side ? one : two, side ? two : one);
            }
            V last = {m.x, m.y - 1.05f * size, m.z};
            for (int j = 1; j <= 4; j++) { // The tail does most of the work
                V n = {m.x + .22f * sinf(t * 2.4f + j + k) * j * .5f * size, m.y - (1.05f + .3f * j) * size, m.z};
                limb(last, n, .014f, .014f, 3, PAPERY);
                limb((V){n.x - .13f * size, n.y + .04f, n.z}, (V){n.x + .13f * size, n.y - .04f, n.z}, .05f * size, .05f * size, 4, j % 2 ? one : two);
                last = n;
            }
        }
    else if (kind == BOAT_PAIR)
        for (int k = 0; k < 4; k++) { // One of them's always fourth
            float a = t * .34f - .82f * k - .2f * sinf(t * .4f + k), r = 1.55f + .2f * sinf(k * 2.f);
            Stand q = {{9.6f + r * sinf(a), .17f + .025f * sinf(t * 2.2f + k), 8 + r * cosf(a)}, cosf(a), -sinf(a), .62f * size, 1};
            Color hull = (Color[]){REDPAINT, BLUEPAINT, YOLK, LEAFY}[k];
            part(&q, (V){0, .1f, -.42f}, (V){0, .12f, .1f}, .2f, .24f, 7, hull);
            part(&q, (V){0, .12f, .1f}, (V){0, .2f, .6f}, .24f, .03f, 7, hull);
            part(&q, (V){0, .2f, .05f}, (V){0, 1.35f, .05f}, .03f, .025f, 4, WOODDIM);
            V top = in(&q, 0, 1.3f, .04f), low = in(&q, 0, .42f, .04f), out = in(&q, .1f, .42f, -.55f), fore = in(&q, .06f, .42f, .56f);
            tri(top, low, out, PAPERY), tri(top, out, low, PAPERY), tri(top, low, fore, hull), tri(top, fore, low, hull);
        }
    else if (kind == TRAIN_PAIR) {
        for (int k = 0; k < 4; k++) {
            float a = t * .55f - .52f * k;
            Stand q = {{9.4f + 2.17f * sinf(a), .24f, -6.6f + 2.17f * cosf(a)}, cosf(a), -sinf(a), .78f * size, 1};
            Color c1 = (Color[]){BLUEPAINT, REDPAINT, YOLK, LEAFY}[k];
            for (int j = -1; j <= 1; j += 2)
                for (int w = -1; w <= 1; w += 2)
                    part(&q, (V){.2f * w, .13f, .26f * j}, (V){.28f * w, .13f, .26f * j}, .14f, .14f, 8, INKLINE);
            if (!k) {
                part(&q, (V){0, .42f, -.3f}, (V){0, .42f, .46f}, .24f, .24f, 9, c1);
                part(&q, (V){0, .42f, .44f}, (V){0, .42f, .52f}, .27f, .22f, 9, CARDGOLD);
                part(&q, (V){0, .3f, -.36f}, (V){0, .98f, -.36f}, .27f, .25f, 6, REDPAINT);
                part(&q, (V){0, .96f, -.36f}, (V){0, 1.05f, -.36f}, .36f, .28f, 6, INKLINE);
                part(&q, (V){0, .6f, .28f}, (V){0, .96f, .28f}, .07f, .12f, 7, INKLINE);
            } else {
                part(&q, (V){0, .34f, -.36f}, (V){0, .34f, .36f}, .26f, .26f, 6, c1);
                ball(in(&q, 0, .62f, -.14f), .15f * size, (Color[]){PAPERY, WATERLIT, SPONGE}[k - 1]);
                ball(in(&q, .02f, .62f, .16f), .15f * size, (Color[]){YOLK, FROSTED, REDPAINT}[k - 1]);
            }
        }
        for (int k = 0; k < 4; k++) { // Puffs. They stay where they were puffed
            float u = fmodf(t * .8f + k * .25f, 1), a = (t - u * 1.2f) * .55f;
            ball((V){9.4f + 2.3f * sinf(a), .95f + 1.1f * u, -6.6f + 2.3f * cosf(a)}, (.08f + .14f * u) * (1 - u * u) * size, 0xf6f2ee);
        }
    } else {
        int first = nv;
        for (int k = 0; k < 5; k++) { // It's still somebody's birthday
            float a = k * 2 * PI / 5, x = -9.4f + .55f * sinf(a), z = -6.6f + .55f * cosf(a), lean = .03f * sinf(t * 9 + k * 2);
            limb((V){x, 3.33f, z}, (V){x + lean * .5f, 3.33f + .12f * size, z}, .02f, .09f * size, 6, 0xffa03a);
            limb((V){x + lean * .5f, 3.33f + .12f * size, z}, (V){x + lean, 3.33f + (.36f + .03f * sinf(t * 12 + k)) * size, z}, .09f * size, .006f, 6, 0xffe08a);
        }
        aglow(first);
        glowPool(UM, -9.4f, -6.6f, 4, (int)(90 * size), 0xffd9a0);
    }
}

// ---- Um
static bool everywhere(float x, float z, float r, float height) { // No grass from the rock. The lawns have their own
    (void)x, (void)z, (void)r, (void)height;
    return true;
}
void umGround(void) {
    static const Islet stone = {0, 0, UM_ROUND};
    int first = nv;
    skyStone(&stone, 37, everywhere);
    wash(first, .12f);
    first = nv;
    for (int i = 0; i < 24; i++) { // Up from the teapot, round the cards and on to the cupboard. Stones are gray already
        float z = -11.6f + 1 * i;
        taper(.22f * sinf(i * 2.1f), .045f, z, .52f, .46f, .025f, 7, i % 2 ? 0xb8b6bd : 0xc6c4ca);
    }
    for (int i = 0; i < 22; i++) {
        float a = i * PI / 11 + .14f;
        taper(4.6f * sinf(a), .05f, .4f + 4.6f * cosf(a), .4f, .35f, .025f, 7, i % 2 ? 0xc0bec5 : 0xccc9cf);
    }
    for (int i = 0; i < 16; i++) { // A fence, or somebody's idea of one
        float a = i * PI / 8 + .1f, x = 15.9f * sinf(a), z = 15.9f * cosf(a);
        taper(x, 0, z, .1f, .07f, .95f, 6, 0xb0adb6);
        ball((V){x, 1, z}, .1f, 0xcac7ce);
    }
    wash(first, .5f);
}
static void lostCupboard(const Game *g, float t) { // Nobody remembers putting it there
    const bool open = umBack(&g->p);
    const float x = 0, z = 13.4f;
    int first = nv;
    block(x, .1f, z, 2.7f, .2f, 1.7f, WOODDIM);
    block(x, 1.7f, z + .06f, 2.4f, 3, 1.3f, WOODY);
    block(x, 3.26f, z, 2.8f, .16f, 1.7f, WOODDIM);
    block(x, 3.42f, z, 2, .18f, 1.3f, WOODLIT);
    for (int s = -1; s <= 1; s += 2) {
        block(x + .57f * s, 1.68f, z - .63f, 1.08f, 2.76f, .1f, WOODLIT);
        block(x + .57f * s, 2.34f, z - .7f, .74f, 1, .05f, WOODY);
        block(x + .57f * s, .98f, z - .7f, .74f, 1, .05f, WOODY);
        ball((V){x + .13f * s, 1.66f, z - .74f}, .08f, CARDGOLD);
    }
    wash(first, umColor(g));
    contact(UM, x, z, 1.7f, 1.2f, 110);
    if (open) {
        first = nv;
        block(x, 1.68f, z - .69f, .05f + .015f * sinf(t * 3), 2.7f, .04f, 0xffe9a0); // There's a light on
        aglow(first);
        glowPool(UM, x, z - 1.6f, 2.8f, 130, 0xffe0a0);
    }
}
void umScene(const Game *g) {
    if (potFlying(g)) {
        halfwayScene(g);
        return;
    }
    static Still still[UM_KINDS];
    const Save *p = &g->p;
    float t = g->poseTime * DT, all = umColor(g);
    for (int k = 0; k < UM_KINDS; k++) {
        float c = backBy(g, k);
        if (c > 0 && c < 1) {
            int first = nv;
            quarter(k);
            ripple(first, k, c);
        } else if (!stillAgain(still + k, c > 0)) {
            int first = nv;
            quarter(k);
            wash(first, c);
            stillKeep(still + k);
        }
        moving(k, c, t);
    }
    flyingTeapot((V){umThings[0].x, .16f + .05f * sinf(t * 1.1f), umThings[0].z}, .86f, PI, .02f * sinf(t * .7f), t, 1);
    contact(UM, umThings[0].x, umThings[0].z, 1.3f, 1.3f, 120);
    glowPool(UM, 0, -12.2f, 3, 80, 0xffe0a0);
    if ((p->um & FOUND_NINTH) && !(p->um & NINTH_UP)) // In front
        fifthStar((V){umThings[0].x, 3.05f + .06f * sinf(t * 3), umThings[0].z}, .42f, atan2f(p->x, p->z - umThings[0].z), .15f * sinf(t * 3), 1, t);
    for (int i = 0; i < UM_CARDS; i++)
        bigCard(g, i, t);
    for (int k = 0; k < 3; k++) { // They go gray with the rest of it
        static const Guest *const who[] = {&listLook, &mendLook, &metLook};
        const UmThing *a = umThings + 6 + k;
        int first = nv, print = printCount;
        if (k) { // A bench
            float s = k == 1 ? -1 : 1;
            block(a->x + .1f * -s, .42f, a->z, .6f, .1f, 1.9f, WOODLIT);
            block(a->x - .36f * s, .8f, a->z, .08f, .5f, 1.9f, WOODY);
            for (int j = -1; j <= 1; j += 2)
                block(a->x - .1f * s, .2f, a->z + .75f * j, .5f, .4f, .12f, WOODDIM);
        }
        figure(g, *who[k], (V){a->x, k ? .1f : 0, a->z}, k == 0 ? .8f : k == 1 ? -PI / 2 : PI / 2, k ? 3.4f : 5, 211 + k);
        if (!k) { // The list. It's got everything on it
            Stand q = {{a->x + .42f, 1, a->z + .34f}, sinf(.8f), cosf(.8f), 1, 1};
            board(&q, 0, .42f, .58f, .02f, PAPERY, PAPERY);
            for (int j = 0; j < 4; j++)
                tab(&q, 0, .18f - .11f * j, .3f, .03f, .014f, all > .9f ? INKLINE : 0xd8d2c4);
        } else if (k == 1)
            for (int j = 0; j < 4; j++) // Bits. They're off something
                cogwheel((V){a->x - .5f + .1f * j, .08f + .07f * j, a->z - 1.3f + .24f * (j % 2)}, .16f + .04f * j, 7, t * .1f * (all > .9f) + j, j % 2 ? CARDGOLD : STEELY);
        wash(first, .1f + .9f * all);
        for (int i = print; i < printCount; i++) { // Faces are printed, so they're washed by hand
            PrintVertex *v = prints + i;
            Vertex skin = {.r = v->r, .g = v->g, .b = v->b};
            fade(&skin, .1f + .9f * all);
            v->r = skin.r, v->g = skin.g, v->b = skin.b;
        }
    }
    lostCupboard(g, t);
    if (all > .99f)
        for (int k = 0; k < 14; k++) { // Somebody's thrown something. They'd been saving it up
            float u = fmodf(t * .12f + speck(k), 1), a = k * 2.39996f, r = 2 + 9 * speck(k + 20);
            Stand q = {{r * sinf(a) + .5f * sinf(t + k), 6 - 6 * u, r * cosf(a)}, sinf(t * 2 + k), cosf(t * 2 + k), 1, 1}, w = q;
            w.s = -w.s, w.c = -w.c;
            Color c = (Color[]){REDPAINT, YOLK, BLUEPAINT, JAMMY, LEAFY}[k % 5];
            tab(&q, 0, 0, .13f, .09f, 0, c), tab(&w, 0, 0, .13f, .09f, 0, c);
        }
}

// ---- The back of the cupboard. You're about as big as a sock
static void lostBoxAt(int i) {
    const UmThing *b = cupThings + i;
    Color c = i % 2 ? CARDLIT : CARDBOARD;
    block(b->x, .56f, b->z, 1.66f, 1.12f, 1.5f, c);
    block(b->x, .56f, b->z, .26f, 1.14f, 1.52f, TAPE);
    block(b->x, .5f, b->z - .76f, .9f, .4f, .03f, PAPERY);
    block(b->x, .5f, b->z + .76f, .9f, .4f, .03f, PAPERY);
    Color mark = (Color[]){REDPAINT, BLUEPAINT, JAMMY, YOLK, LEAFY}[i];
    block(b->x, .5f, b->z - .785f, .5f, .14f, .02f, mark), block(b->x, .5f, b->z + .785f, .5f, .14f, .02f, mark);
}
static void bigButton(float x, float z, float r, Color c, int seed) { // They roll a long way
    taper(x, .02f, z, r, r, .12f, 16, c);
    taper(x, .13f, z, r * .8f, r * .76f, .03f, 16, shade(c, .84f));
    for (int k = 0; k < 4; k++) {
        float a = k * PI / 2 + seed;
        taper(x + r * .3f * sinf(a), .15f, z + r * .3f * cosf(a), r * .13f, r * .13f, .02f, 8, PANELING);
    }
}
static void hangingCoat(float x, float z, Color c, float t) { // From a long way up
    limb((V){x, 8.8f, z}, (V){x, 7.4f, z}, .05f, .05f, 5, STEELY);
    limb((V){x, 7.4f, z}, (V){x, 6.6f, z}, .25f, 1.3f, 9, c);
    limb((V){x, 6.6f, z}, (V){x, 2.6f, z}, 1.3f, 1.65f, 9, shade(c, .92f));
    limb((V){x, 2.6f, z}, (V){x, 2.45f, z}, 1.68f, 1.68f, 9, shade(c, 1.15f));
    for (int k = 0; k < 3; k++)
        ball((V){x, 3.4f + 1.1f * k, z - 1.5f + .12f * k}, .17f, CARDGOLD);
    (void)t;
}
void cupboardRoom(void) {
    const float w = CUP_WIDE, d = CUP_DEEP;
    for (int j = 0; j < 11; j++)
        for (int i = 0; i < 7; i++) {
            float x = -w + 2 * w * i / 7, z = -d + 4.f * j, x1 = -w + 2 * w * (i + 1) / 7;
            quad((V){x, 0, z}, (V){x1, 0, z}, (V){x1, 0, z + 4}, (V){x, 0, z + 4}, shade((i + j) % 2 ? PLANK : PLANKLIT, .9f + .2f * speck(i + 7 * j)));
        }
    for (int i = 1; i < 7; i++) // Between the floorboards
        block(-w + 2 * w * i / 7, .012f, 0, .07f, .02f, 2 * d, 0x3a261c);
    for (int s = -1; s <= 1; s += 2) {
        for (int j = 0; j < 8; j++)
            block(s * (w + .1f), 4.4f, -d + 2.75f + 5.5f * j, .5f, 8.8f, 5.3f, shade(j % 2 ? PANELING : 0x543a2e, .92f + .16f * speck(j + 20 * (s > 0))));
        block(s * (w - .25f), .3f, 0, .3f, .6f, 2 * d, WOODDIM);
    }
    for (int i = 0; i < 5; i++)
        block(-w + 2.6f + 5.2f * i, 4.4f, d + .1f, 5, 8.8f, .5f, i % 2 ? PANELING : 0x543a2e);
    for (int s = -1; s <= 1; s += 2) // Two doors, and a crack between them
        block(s * (w / 2 + .5f), 4.4f, -d - .1f, w - 1, 8.8f, .5f, WOODDIM), block(s * (w / 2 + .5f), 4.4f, -d + .2f, w - 4, 6.6f, .15f, WOODY);
    block(0, 8.9f, 6, 2 * w, .3f, .3f, STEELY); // The rail
    int first = nv;
    block(0, 4.4f, -d + .05f, .9f, 8.8f, .1f, 0xffedb8);
#if defined(__APPLE__)
    dfInteriorWindow(0,.31f,-d+.13f,0,1,.45f,8.49f,DFRectangular,0xffedb8);
#endif
    quad((V){-.45f, .03f, -d + .2f}, (V){.45f, .03f, -d + .2f}, (V){1.9f, .03f, -9.6f}, (V){-1.9f, .03f, -9.6f}, 0x9a7a52);
    aglow(first);
    static const Color coat[] = {0x4a6a9a, 0x8a4a5c, 0x5a7a5a, 0xa8804a, 0x6a5a8a};
    for (int i = 0; i < 5; i++)
        hangingCoat(-10 + 5.f * i, 20.6f, coat[i], 0);
    for (int i = 0; i < LOST_BOXES; i++)
        lostBoxAt(i);
    for (int k = 0; k < 2; k++) { // Two cotton reels
        const UmThing *r = cupThings + (k ? 7 : 5);
        Color c = k ? JAMMY : BLUEPAINT;
        taper(r->x, 0, r->z, 1.05f, 1.05f, .25f, 14, WOODLIT), taper(r->x, .25f, r->z, .7f, .7f, 1.9f, 14, c), taper(r->x, 2.15f, r->z, 1.05f, 1.05f, .25f, 14, WOODLIT);
        for (int j = 0; j < 7; j++)
            taper(r->x, .36f + .26f * j, r->z, .74f, .74f, .1f, 14, shade(c, j % 2 ? 1.15f : .88f));
    }
    { // Somebody's thimble
        const UmThing *r = cupThings + 6;
        taper(r->x, 0, r->z, 1.02f, 1, .16f, 14, 0xc2cadb), taper(r->x, .16f, r->z, .92f, .7f, 1.1f, 14, 0xa4aec4), taper(r->x, 1.26f, r->z, .7f, .3f, .24f, 14, 0xc2cadb);
        for (int j = 0; j < 12; j++)
            ball((V){r->x + (.87f - .1f * (j % 2)) * sinf(j * PI / 6), .5f + .42f * (j % 2), r->z + (.87f - .1f * (j % 2)) * cosf(j * PI / 6)}, .06f, 0x7f889c);
    }
    { // Wool, with two needles in it
        const UmThing *r = cupThings + 8;
        ball((V){r->x, 1.05f, r->z}, 1.15f, 0xd9785a);
        for (int j = 0; j < 7; j++) {
            float a = j * .45f;
            for (int k = 0; k < 10; k++) {
                float u = k * PI / 5, v = u + PI / 5, rr = 1.17f;
                V p = {rr * cosf(u), rr * sinf(u) * cosf(a), rr * sinf(u) * sinf(a)}, q = {rr * cosf(v), rr * sinf(v) * cosf(a), rr * sinf(v) * sinf(a)};
                limb((V){r->x + p.x, 1.05f + p.y, r->z + p.z}, (V){r->x + q.x, 1.05f + q.y, r->z + q.z}, .045f, .045f, 4, j % 2 ? 0xe89470 : 0xc4634a);
            }
        }
        limb((V){r->x - 1.6f, .4f, r->z - .6f}, (V){r->x + 1, 3, r->z + .3f}, .07f, .05f, 6, STEELY), limb((V){r->x + 1.2f, .4f, r->z - .8f}, (V){r->x - .9f, 3, r->z + .3f}, .07f, .05f, 6, STEELY);
    }
    bigButton(-3.2f, -16.8f, .8f, REDPAINT, 1), bigButton(8.8f, -17.4f, 1, BLUEPAINT, 2), bigButton(-9.4f, -2.6f, .9f, LEAFY, 3), bigButton(3.4f, -5.4f, .6f, YOLK, 1), bigButton(-3.4f, -1.4f, .7f, JAMMY, 2), bigButton(9.6f, .6f, .8f, 0xf0e6d0, 4);
    for (int s = -1; s <= 1; s += 2) { // Pencils, end to end
        Color c = s > 0 ? YOLK : REDPAINT;
        limb((V){s * 4.6f, .42f, DUST_LINE}, (V){s * 12.4f, .42f, DUST_LINE}, .36f, .36f, 6, c);
        limb((V){s * 4.6f, .42f, DUST_LINE}, (V){s * 3.9f, .42f, DUST_LINE}, .35f, .12f, 6, 0xecc890);
        limb((V){s * 3.92f, .42f, DUST_LINE}, (V){s * 3.65f, .42f, DUST_LINE}, .125f, .01f, 6, INKLINE);
    }
    first = nv;
    block(0, .03f, DUST_LINE, 7.2f, .05f, .18f, CARDGOLD);
    aglow(first);
    { // The sign
        limb((V){-2.6f, 0, 2.9f}, (V){-2.6f, 1.5f, 2.9f}, .06f, .05f, 6, WOODLIT);
        block(-2.6f, 1.45f, 2.88f, 1.25f, .72f, .08f, PAPERY);
        block(-2.6f, 1.63f, 2.82f, 1, .1f, .03f, REDPAINT);
        for (int k = 0; k < 2; k++)
            block(-2.6f, 1.42f - .14f * k, 2.82f, .8f, .05f, .03f, INKLINE);
    }
    for (int i = 0; i < RUGS; i++) { // Three rugs. They're odd socks, if you ask me
        const UmThing *r = dustRugs + i;
        Color c = (Color[]){0xa84a5a, 0x4a7a9a, 0x7a9a5a}[i];
        taper(r->x, .012f, r->z, 1.95f, 1.95f, .025f, 20, shade(c, .8f)), taper(r->x, .03f, r->z, 1.7f, 1.7f, .02f, 20, c), taper(r->x, .045f, r->z, 1.1f, 1.1f, .015f, 18, PAPERY), taper(r->x, .055f, r->z, .85f, .85f, .015f, 16, shade(c, 1.15f));
        for (int k = 0; k < 18; k++)
            limb((V){r->x + 1.92f * sinf(k * PI / 9), .03f, r->z + 1.92f * cosf(k * PI / 9)}, (V){r->x + 2.16f * sinf(k * PI / 9 + .04f), .03f, r->z + 2.16f * cosf(k * PI / 9 + .04f)}, .035f, .03f, 4, PAPERY);
    }
    taper(3.4f, 0, 19.9f, .75f, .75f, .72f, 16, BLUEPAINT), taper(3.4f, .72f, 19.9f, .8f, .78f, .16f, 16, CARDGOLD); // The tin
    for (int k = 0; k < 6; k++)
        ball((V){3.4f + .77f * sinf(k * PI / 3), .38f, 19.9f + .77f * cosf(k * PI / 3)}, .1f, (Color[]){REDPAINT, YOLK, PAPERY}[k % 3]);
}
static void tuft(const Stand *q, V m, float r, Color c) { // A lump of it
    part(q, (V){m.x, m.y - r * .8f, m.z}, m, r * .45f, r, 6, shade(c, .9f)), part(q, m, (V){m.x, m.y + r * .8f, m.z}, r, r * .4f, 6, c);
}
static void rabbitEar(const Stand *q, int s, float flop, Color c, Color inside, float t) { // One up, one down
    float sway = .05f * sinf(t * 2.1f + s);
    V root = {.3f * s, 2.16f, -.05f}, bend = {.4f * s + sway, 2.85f, -.1f}, tip = flop > .5f ? (V){.95f * s + sway, 2.5f, .05f} : (V){.5f * s + 2 * sway, 3.6f, -.12f};
    part(q, root, bend, .17f, .23f, 8, c), part(q, bend, tip, .23f, .09f, 8, c);
    part(q, (V){root.x, root.y + .12f, root.z + .12f}, (V){bend.x, bend.y, bend.z + .15f}, .07f, .12f, 6, inside);
    part(q, (V){bend.x, bend.y, bend.z + .15f}, (V){tip.x - .05f * s, tip.y - (flop > .5f ? -.02f : .16f), tip.z + .12f}, .12f, .04f, 6, inside);
}
static void theBunny(const Enemy *e, V pos, float face, float calm, float t) {
    const bool clean = calm > .5f;
    float w = windUp(e), hop = clean ? .1f * fabsf(sinf(t * 1.7f)) : .16f * fabsf(sinf(e->walk * 1.6f + t * 2.4f)) * !e->stun, size = 1 - .22f * calm;
    Stand q = {{pos.x, pos.y + hop, pos.z}, sinf(face), cosf(face), size * 1.05f, 1 - .12f * w};
    if (e->stun && !clean)
        q.o.x += .05f * sinf(t * 7), q.o.z += .05f * cosf(t * 7);
    Color fur = e->flash ? 0xffffff : e->chill ? ICEBLUE : clean ? PLUSHY : DUSTY, dim = e->flash ? 0xffffff : clean ? PLUSHDIM : DUSTDIM, lit = e->flash ? 0xffffff : clean ? 0xfff2dc : DUSTLIT;
    part(&q, (V){0, .12f, 0}, (V){0, .62f, 0}, .62f, .86f, 13, dim);
    part(&q, (V){0, .62f, 0}, (V){0, 1.2f, 0}, .86f, .62f, 13, fur);
    part(&q, (V){0, 1.18f, .04f}, (V){0, 1.68f, .06f}, .5f, .7f, 13, fur); // Mostly cheeks
    part(&q, (V){0, 1.68f, .06f}, (V){0, 2.2f, .02f}, .7f, .34f, 13, lit);
    ball(in(&q, 0, .55f, -.85f), .32f * size, lit);
    part(&q, (V){0, .4f, .62f}, (V){0, 1.02f, .56f}, .4f, .3f, 9, lit);
    for (int s = -1; s <= 1; s += 2) {
        rabbitEar(&q, s, s > 0, fur, clean ? EARPINK : 0x9c8694, t);
        part(&q, (V){.42f * s, .16f, .1f}, (V){.46f * s, .13f, .82f}, .22f, .2f, 8, fur);
        part(&q, (V){.62f * s, 1.02f, .3f}, (V){.42f * s, .72f + .3f * w, .74f}, .16f, .15f, 7, fur);
        if (e->stun && !clean) { // Two crosses. It can't tell which of you is you
            for (int k = -1; k <= 1; k += 2)
                part(&q, (V){.25f * s - .09f, 1.72f - .09f * k, .7f}, (V){.25f * s + .09f, 1.72f + .09f * k, .7f}, .025f, .025f, 4, INKLINE);
        } else if (clean) { // Buttons, sewn on by somebody who meant it
            part(&q, (V){.25f * s, 1.72f, .6f}, (V){.255f * s, 1.72f, .74f}, .13f, .13f, 10, INKLINE);
            part(&q, (V){.22f * s, 1.76f, .74f}, (V){.22f * s, 1.76f, .76f}, .035f, .03f, 6, 0xffffff);
        } else {
            part(&q, (V){.26f * s, 1.72f, .6f}, (V){.265f * s, 1.72f, .72f}, .16f, .15f, 10, 0xffffff);
            part(&q, (V){.25f * s, 1.7f, .72f}, (V){.25f * s, 1.7f, .76f}, .08f, .075f, 8, INKLINE);
            part(&q, (V){.09f * s, 1.84f, .74f}, (V){.42f * s, 1.98f - .05f * w, .6f}, .045f, .03f, 5, INKLINE);
        }
        for (int k = 0; k < 2; k++)
            part(&q, (V){.18f * s, 1.5f - .05f * k, .74f}, (V){.62f * s, 1.54f - .13f * k, .72f}, .012f, .008f, 3, INKLINE);
        part(&q, (V){0, 1.43f, .76f}, (V){.12f * s, clean ? 1.47f : 1.39f, .74f}, .022f, .02f, 4, INKLINE);
    }
    part(&q, (V){0, 1.56f, .7f}, (V){0, 1.52f, .8f}, .1f, .04f, 7, clean ? EARPINK : 0x8a5a68);
    if (clean) { // A patch, and its name
        part(&q, (V){-.4f, .86f, .58f}, (V){-.42f, .86f, .68f}, .17f, .16f, 4, BLUEPAINT);
        limb(in(&q, .56f, .2f, .84f), in(&q, .72f, .34f, .98f), .012f, .012f, 3, REDPAINT);
        Stand r = {in(&q, .78f, .34f, 1), q.s, q.c, 1, 1};
        board(&r, 0, .34f, .2f, .02f, 0xffffff, 0xffffff);
        for (int k = 0; k < 5; k++)
            tab(&r, -.11f + .055f * k, 0, .03f, .09f, .013f, REDPAINT);
    } else // Years and years of it
        for (int k = 0; k < 14; k++) {
            float a = k * 2.39996f, y = .3f + 1.7f * speck(k), r = y < 1.2f ? .8f : .62f;
            tuft(&q, (V){r * sinf(a), y, r * cosf(a) * .9f}, .15f + .1f * speck(k + 5), k % 3 ? DUSTDIM : DUSTLIT);
        }
}
void dustBody(const Enemy *e, int kind, V pos, float t) {
    float u = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, face = e->yaw;
    if (kind == DUST_FLUFF) {
        if (e->fading == 1)
            return;
        float w = windUp(e), hop = .24f * fabsf(sinf(e->walk * 2.4f + t * 2.6f)) * (1 - u), size = fminf(1, 2.2f * (1 - u));
        Stand q = {{pos.x, pos.y + hop, pos.z}, sinf(face), cosf(face), size, 1};
        Color fur = e->flash ? 0xffffff : e->chill ? ICEBLUE : DUSTY;
        part(&q, (V){0, .04f, 0}, (V){0, .34f, 0}, .2f, .36f + .06f * w, 11, shade(fur, .86f));
        part(&q, (V){0, .34f, 0}, (V){0, .68f, 0}, .36f + .06f * w, .16f, 11, fur);
        for (int k = 0; k < 11; k++) { // It never could keep its edges in
            float a = k * 2.39996f + .2f * sinf(t + k), y = .14f + .5f * speck(k + 3), r = .36f - .16f * fabsf(y - .36f);
            if (u > 0)
                r += 1.2f * u, y += .8f * u * speck(k);
            part(&q, (V){r * .7f * sinf(a), y, r * .7f * cosf(a)}, (V){(r + .16f) * sinf(a), y + .07f, (r + .16f) * cosf(a)}, .1f, .015f, 5, k % 2 ? DUSTLIT : fur);
        }
        for (int s = -1; s <= 1; s += 2) {
            part(&q, (V){.1f * s, .6f, 0}, (V){.17f * s, .92f + .03f * sinf(t * 5 + s), -.03f}, .06f, .03f, 5, fur);
            part(&q, (V){.12f * s, .42f, .3f}, (V){.125f * s, .42f, .37f}, .07f, .065f, 8, 0xffffff);
            part(&q, (V){.115f * s, .41f, .37f}, (V){.115f * s, .41f, .395f}, .035f, .032f, 6, INKLINE);
            part(&q, (V){.05f * s, .5f, .37f}, (V){.18f * s, .56f, .33f}, .016f, .012f, 4, INKLINE);
        }
        part(&q, (V){-.04f, .28f, .35f}, (V){.04f, .28f, .35f}, .017f, .017f, 4, INKLINE);
        return;
    }
    if (covered && !e->fading)
        return; // You can't see it. Shh
    const Encounter *home = encounters + BUNNY_FOE;
    if (u > 0) {
        u = u * u * (3 - 2 * u);
        pos.x += (home->x - pos.x) * u, pos.z += (home->z - pos.z) * u;
        face += remainderf(PI - face, 2 * PI) * u;
        const Stand air = {pos, 0, 1, 1, 1};
        for (int k = 0; k < 14; k++) { // Off it comes
            float a = k * 2.39996f, r = .7f + 2.4f * u;
            tuft(&air, (V){r * sinf(a), .3f + 2 * speck(k) + .7f * u, r * cosf(a)}, .24f * (1 - u) + .001f, k % 2 ? DUSTY : DUSTLIT);
        }
    }
    theBunny(e, pos, face, u, t);
}
void cupboardScene(const Game *g) {
    const Save *p = &g->p;
    const UmTrip *s = &g->um;
    const bool telling = g->page == TALK && g->dialog == LOST_BOX + STAR_BOX && strstr(g->msg, "You came!");
    float t = g->poseTime * DT;
    covered = s->under;
    for (int i = 0; i < LOST_BOXES; i++) { // Lids. One of them's trying so hard
        const UmThing *b = cupThings + i;
        const bool open = s->opened >> i & 1 || (i == STAR_BOX && p->um & FOUND_NINTH), hiding = i == STAR_BOX && !open;
        float shake = hiding ? .035f * sinf(t * 31) * (sinf(t * 1.3f) > .35f) : 0;
        if (open)
            block(b->x + .95f, .5f, b->z + .1f, .1f, 1, 1.5f, CARDLIT), block(b->x, 1.125f, b->z, 1.44f, .02f, 1.28f, 0x5a4430);
        else
            block(b->x + shake, 1.2f + .5f * fabsf(shake), b->z, 1.78f, .2f, 1.62f, i % 2 ? CARDBOARD : CARDLIT);
        contact(BACK_CUPBOARD, b->x, b->z, 1.2f, 1.1f, 110);
        if (hiding)
            glowPool(BACK_CUPBOARD, b->x, b->z, 2.6f, 110, 0xffe27a);
    }
    if (telling) // Up it comes, to see who it is
        fifthStar((V){cupThings[STAR_BOX].x, 1.62f + .04f * sinf(t * 4), cupThings[STAR_BOX].z}, .44f, atan2f(p->x - cupThings[STAR_BOX].x, p->z - cupThings[STAR_BOX].z), .1f * sinf(t * 3), 1, t);
    else if ((p->um & FOUND_NINTH) && !(p->um & NINTH_UP)) // It goes first. It's best at that
        fifthStar((V){p->x + 1.3f * sinf(p->yaw + .5f * sinf(t * .7f)), 1.5f + .08f * sinf(t * 3), p->z + 1.3f * cosf(p->yaw + .5f * sinf(t * .7f))}, .3f, p->yaw + PI, .1f * sinf(t * 3), 1, t);
    glowPool(BACK_CUPBOARD, 0, -18.6f, 5, 130, 0xffe0a0);
    for (int k = 0; k < 22; k++) { // Dust, in the light
        float a = k * 2.39996f, u = fmodf(speck(k) + t * .02f, 1);
        ball((V){2.6f * sinf(a + t * .1f), .4f + 4.4f * u, -20 + 11 * speck(k + 40)}, .022f + .018f * speck(k + 9), 0xffe9b8);
    }
    const Enemy *e = g->enemy + BUNNY_FOE;
    if (bunnySettled(p) && !e->fading) {
        const Enemy still = {.yaw = PI};
        V at = {encounters[BUNNY_FOE].x, 0, encounters[BUNNY_FOE].z};
        theBunny(&still, at, PI, 1, t);
        contact(BACK_CUPBOARD, at.x, at.z, 1.1f, 1, 110);
        glowPool(BACK_CUPBOARD, at.x, at.z, 4, 110, 0xffdf9a);
        stats.actors++;
        return;
    }
    if (e->hp <= 0)
        return;
    for (int i = 0; i < RUGS; i++) { // Three lumps. Only one of them's holding its breath
        const UmThing *r = dustRugs + i;
        const bool here = covered == i + 1;
        if (!here && s->under == 0)
            continue;
        Color c = (Color[]){0xa84a5a, 0x4a7a9a, 0x7a9a5a}[i];
        float breath = .03f * sinf(t * (here ? 2.4f : 1.5f) + i), high = (here ? .95f : .7f) + breath;
        taper(r->x, .05f, r->z, 1.3f, 1.05f, high * .55f, 14, c), taper(r->x, .05f + high * .55f, r->z, 1.05f, .3f, high * .45f, 14, shade(c, 1.14f));
        if (here)
            for (int k = -1; k <= 1; k += 2) { // It thinks nobody can see those
                float tip = .1f * sinf(t * 3.3f + k);
                limb((V){r->x + .24f * k, .8f, r->z}, (V){r->x + .3f * k, 1.4f, r->z}, .13f, .17f, 7, DUSTY);
                limb((V){r->x + .3f * k, 1.4f, r->z}, (V){r->x + .36f * k + tip, 1.95f, r->z}, .17f, .05f, 7, DUSTLIT);
            }
    }
}
bool umCamera(const Game *g) {
    if (g->page != TALK || potFlying(g) || (g->p.area != UM && g->p.area != BACK_CUPBOARD))
        return false;
    static const struct {
        int site;
        float x, z, high, r;
    } close[] = {{WHATSERNAME, -3.4f, -9.4f, 1.62f, 2.1f}, {DOOHICKEY, 12.6f, .8f, 1.5f, 2.3f}, {SOANDSO, -12.6f, .8f, 1.5f, 2.3f}, {LOST_BOX + STAR_BOX, 7.4f, -4, 1.95f, 2.4f}, {BUNNY_FRIEND, 0, 13.4f, 1.9f, 3.8f}};
    if (g->dialog >= UM_CARD && g->dialog < UM_CARD + UM_CARDS && !strncmp(g->msg, "Two ", 4)) { // Look! LOOK!
        const float *h = heart[umCards[g->dialog - UM_CARD]], a = atan2f(h[0], h[1]);
        eye = (V){-4.4f * sinf(a), 5.6f, -4.4f * cosf(a)};
        yaw = a;
        pitch = .44f;
        return true;
    }
    for (int k = 0; k < COUNT(close); k++) {
        if (g->dialog != close[k].site)
            continue;
        float viewing = atan2f(close[k].x - g->p.x, close[k].z - g->p.z);
        for (int i = 0; i < 6; i++) {
            float a = viewing + (i % 2 ? -1 : 1) * (.5f + .3f * (i / 2)), x = close[k].x - close[k].r * sinf(a), z = close[k].z - close[k].r * cosf(a);
            bool shut = false; // Is there something between you?
            for (int n = 0; n < 5; n++)
                shut |= (g->p.area == UM ? umSolid : cupboardSolid)(x + n * .16f * (close[k].x - x), z + n * .16f * (close[k].z - z), .25f, 1);
            if (shut && i < 5)
                continue;
            eye = (V){x, close[k].high, z};
            yaw = a;
            pitch = .28f;
            return true;
        }
    }
    return false;
}
