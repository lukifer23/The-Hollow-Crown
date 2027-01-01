#include <stdlib.h>
#include "dungeon.h"
#include "thicket.h"
#ifdef DF_IOS_PORT
#include "DFOutcrops.h"
#endif

// Snaffle Gully. Snow, canvas, and an enormous amount of washing.
enum { GULLYSNOW = 0xeaf2fa, GULLYSHADE = 0xc3d5ea, CRAG = 0x7f8aa6, CRAGLIT = 0xa3aec6, TROD = 0xb9a78f, CANVAS = 0xe2cfa4, CANVASDIM = 0xb89a6c,
       FUR = 0x9a93a4, FURPALE = 0xd9d2da, FURDARK = 0x4a4458, NOSE = 0x2c2738, POLE = 0x8a5f42, PINNY = 0xf6ecd8, TUBWOOD = 0xa87048 };
static const Color jumper[] = {0xc9564c, 0x3f8a8c, 0xe0a63e, 0x7a62a6}, linen[] = {0xfbf6ea, 0xf0c7c0, 0xbfe0de, 0xf6dd9a, 0xcfc4e6};
static float speckle(int i) {
    return fmodf(fabsf(sinf(i * 12.9898f + 4.1f)) * 4375.85f, 1);
}
static float fadingOut(const Enemy *e) {
    return e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
}

// They all have the same face. The masks are their own.
enum { BOBBLE_HAT, FLAT_CAP, SAUCEPAN, HEADSCARF };
typedef struct {
    V left, right; // Hands
    float step, sway, blink, crouch;
    int hat;
    Color coat;
    bool white, cross;
} Raccoon;
static void raccoon(const Stand *q, const Raccoon *r, float t) {
    bool w = r->white, ma = r->hat == HEADSCARF;
    Color fur = w ? 0xffffff : FUR, pale = w ? 0xffffff : FURPALE, dark = w ? 0xffffff : FURDARK, coat = w ? 0xffffff : r->coat;
    float y = -r->crouch, belly = ma ? .4f : .27f, hy = 1.02f + y;
    for (int k = -1; k <= 1; k += 2) {
        float s = r->step * k;
        part(q, (V){.14f * k, .36f + y, 0}, (V){.15f * k, .07f, .17f * s}, .1f, .08f, 6, dark);
        part(q, (V){.15f * k, .06f, .17f * s - .04f}, (V){.16f * k, .05f, .17f * s + .15f}, .08f, .06f, 6, dark);
    }
    // A tail with rings, and a mind of its own
    V last = {0, .4f + y, -belly * .8f};
    for (int i = 0; i < 6; i++) {
        float a = .5f * sinf(t * 2.1f - i * .5f) + r->sway;
        V next = {last.x + .1f * sinf(a), last.y + .02f + .035f * i, last.z - .15f + .018f * i};
        part(q, last, next, .1f + .035f * (i < 4 ? i : 7 - i), .1f + .035f * (i < 3 ? i + 1 : 6 - i), 7, i % 2 ? pale : dark);
        last = next;
    }
    part(q, (V){0, .26f + y, 0}, (V){0, .54f + y, .02f}, belly * .85f, belly, 9, coat);
    part(q, (V){0, .54f + y, .02f}, (V){0, .84f + y, 0}, belly, .19f, 9, coat);
    for (int i = 0; i < 2 && !ma; i++) // Stripes
        part(q, (V){0, .4f + .2f * i + y, .015f}, (V){0, .47f + .2f * i + y, .015f}, belly * (i ? .99f : .98f) + .012f, belly * (i ? .9f : 1) + .012f, 9, w ? 0xffffff : 0xf4e6cc);
    for (int k = -1; k <= 1; k += 2) {
        V hand = k < 0 ? r->left : r->right, sh = {(belly - .07f) * k, .74f + y, .02f};
        hand.y += y;
        V el = {(sh.x + hand.x) * .5f + .08f * k, (sh.y + hand.y) * .5f - .07f, (sh.z + hand.z) * .5f - .03f};
        part(q, sh, el, .085f, .075f, 6, coat);
        part(q, el, hand, .07f, .055f, 6, ma ? fur : coat);
        part(q, hand, (V){hand.x, hand.y + .02f, hand.z + .08f}, .066f, .05f, 6, dark);
    }
    // Wide cheeks, a pointed nose and the mask
    part(q, (V){0, hy - .14f, .02f}, (V){0, hy + .04f, .03f}, .21f, .31f, 10, pale);
    part(q, (V){0, hy + .04f, .03f}, (V){0, hy + .26f, 0}, .31f, .19f, 10, fur);
    for (int k = -1; k <= 1; k += 2) {
        part(q, (V){.24f * k, hy - .03f, .1f}, (V){.37f * k, hy - .1f, .04f}, .1f, .02f, 5, pale); // Whiskery bits
        part(q, (V){.06f * k, hy + .06f, .27f}, (V){.25f * k, hy + .03f, .2f}, .085f, .07f, 6, dark);
        part(q, (V){.09f * k, hy + .15f, .24f}, (V){.23f * k, hy + (r->cross ? .2f : .16f), .17f}, .035f, .03f, 5, pale);
        part(q, (V){.2f * k, hy + .2f, 0}, (V){.26f * k, hy + .4f, -.01f}, .09f, .045f, 6, dark);
        part(q, (V){.21f * k, hy + .22f, .05f}, (V){.255f * k, hy + .36f, .035f}, .05f, .022f, 5, w ? 0xffffff : 0xe6a8a0);
        float open = .042f * (1 - r->blink);
        part(q, (V){.115f * k, hy + .065f - open, .335f}, (V){.115f * k, hy + .065f + open, .34f}, .044f, .044f, 7, 0xfff8e4);
        part(q, (V){.112f * k, hy + .065f - open * .6f, .368f}, (V){.112f * k, hy + .065f + open * .6f, .37f}, .025f, .025f, 6, NOSE);
    }
    part(q, (V){0, hy - .04f, .22f}, (V){0, hy - .06f, .42f}, .12f, .05f, 7, pale);
    part(q, (V){0, hy - .035f, .41f}, (V){0, hy - .035f, .46f}, .045f, .03f, 6, NOSE);
    if (r->hat == BOBBLE_HAT) {
        part(q, (V){0, hy + .19f, 0}, (V){0, hy + .27f, 0}, .24f, .23f, 9, 0xf4e6cc);
        part(q, (V){0, hy + .27f, 0}, (V){0, hy + .48f, -.05f}, .21f, .06f, 9, coat);
        part(q, (V){0, hy + .48f, -.05f}, (V){0, hy + .58f, -.06f}, .08f, .06f, 6, 0xf4e6cc);
    } else if (r->hat == FLAT_CAP) {
        part(q, (V){0, hy + .2f, 0}, (V){0, hy + .3f, .01f}, .25f, .2f, 9, 0x6a5b72);
        part(q, (V){0, hy + .22f, .14f}, (V){0, hy + .2f, .32f}, .13f, .1f, 6, 0x584a62);
    } else if (r->hat == SAUCEPAN) {
        part(q, (V){0, hy + .18f, 0}, (V){0, hy + .4f, 0}, .25f, .24f, 10, 0x8c97a8);
        part(q, (V){0, hy + .4f, 0}, (V){0, hy + .41f, 0}, .24f, .2f, 10, 0xb4bece);
        part(q, (V){.22f, hy + .34f, -.05f}, (V){.62f, hy + .4f, -.14f}, .03f, .035f, 5, 0x5b4a44);
    } else {
        Color spot = w ? 0xffffff : 0xd4483f;
        part(q, (V){0, hy + .14f, -.03f}, (V){0, hy + .3f, -.05f}, .285f, .17f, 9, spot);
        for (int k = -1; k <= 1; k += 2) // Tied in a bow, with great firmness
            part(q, (V){.02f * k, hy + .28f, .1f}, (V){.17f * k, hy + .4f, .1f}, .035f, .08f, 5, spot);
        for (int i = 0; i < 5; i++)
            part(q, (V){.27f * sinf((i - 2) * .5f), hy + .21f, .25f * cosf((i - 2) * .5f) - .03f}, (V){.28f * sinf((i - 2) * .5f), hy + .21f, .27f * cosf((i - 2) * .5f) - .03f}, .025f, .025f, 5, 0xfff3d8);
    }
}
static float blinking(float t, float seed) {
    float u = fmodf(t + seed * 1.7f, 3.9f);
    return u < .13f ? 1 : 0;
}
static Stand upright(const Enemy *e, V pos, float t, float size) {
    float gone = fadingOut(e);
    return (Stand){{pos.x + (e->stun ? .03f * sinf(t * 28) : 0), pos.y + .05f * fabsf(sinf(e->walk)), pos.z}, sinf(e->yaw), cosf(e->yaw), size * (1 - .6f * gone), 1 - .3f * gone};
}
// A wet sheet, with somebody very annoyed inside it
static void underSheet(const Stand *q, float t, float wide, float high) {
    part(q, (V){0, .02f, 0}, (V){.05f * sinf(t * 9), high * .6f, 0}, wide * 1.3f, wide, 10, linen[2]);
    part(q, (V){.05f * sinf(t * 9), high * .6f, 0}, (V){0, high, 0}, wide, wide * .45f, 10, linen[0]);
    for (int k = -1; k <= 1; k += 2)
        part(q, (V){wide * .6f * k, high * .66f, .1f}, (V){(wide + .22f) * k, high * (.72f + .1f * sinf(t * 13 + k)), .24f}, .14f, .07f, 6, linen[0]);
}
static void snaffler(const Enemy *e, V pos, float t) {
    float w = windUp(e);
    bool proud = !e->stun && e->state == RECOVER && e->wait > 0, struck = e->flash;
    Stand q = upright(e, pos, t, 1.02f);
    if (proud) { // Ta-daa
        q.o.y += .14f * fabsf(sinf(t * 8));
        q.s = sinf(e->yaw + .5f * sinf(t * 8)), q.c = cosf(e->yaw + .5f * sinf(t * 8));
    }
    if (e->stun > 20) {
        underSheet(&q, t, .42f, 1.36f);
        return;
    }
    Raccoon r = {.left = {-.3f, .5f, .22f}, .right = {.34f - .1f * w, .5f + .6f * w, .24f - .34f * w}, .step = sinf(e->walk), .blink = blinking(t, pos.x), .crouch = .07f * w, .hat = BOBBLE_HAT, .coat = jumper[0], .white = struck, .cross = e->wind};
    if (proud)
        r.left = (V){-.42f, 1.1f, .08f}, r.right = (V){.42f, 1.1f, .08f};
    raccoon(&q, &r, t);
    // Swag, and a rolling pin which isn't theirs
    part(&q, (V){-.1f, .5f, -.3f}, (V){-.12f, .82f, -.36f}, .27f, .23f, 8, struck ? 0xffffff : CANVAS);
    part(&q, (V){-.12f, .82f, -.36f}, (V){-.1f, .98f, -.3f}, .22f, .06f, 8, struck ? 0xffffff : CANVASDIM);
    V h = r.right, tip = proud ? (V){h.x + .1f, h.y + .4f, h.z} : (V){h.x + .04f, h.y + .32f, h.z + .22f - .5f * w};
    h.y -= r.crouch, tip.y -= r.crouch;
    part(&q, h, tip, .03f, .03f, 5, 0xc98a52);
    part(&q, (V){h.x + .25f * (tip.x - h.x), h.y + .25f * (tip.y - h.y), h.z + .25f * (tip.z - h.z)}, (V){h.x + .85f * (tip.x - h.x), h.y + .85f * (tip.y - h.y), h.z + .85f * (tip.z - h.z)}, .065f, .065f, 7, 0xe0b078);
}
static void slinger(const Enemy *e, V pos, float t) {
    float w = windUp(e), swing = t * 6 + 4 * PI * w * w; // Whole turns, so letting go doesn't show
    bool proud = !e->stun && e->state == RECOVER && e->wait > 0;
    Stand q = upright(e, pos, t, .96f);
    if (e->stun > 20) {
        underSheet(&q, t, .4f, 1.3f);
        return;
    }
    Raccoon r = {.left = {-.26f, .62f, .24f}, .right = {.36f, e->wind ? 1.14f : .6f, .1f}, .step = sinf(e->walk), .blink = blinking(t, pos.z), .hat = FLAT_CAP, .coat = jumper[1], .white = e->flash, .cross = e->wind};
    if (proud) // Hands on hips
        r.left = (V){-.27f, .46f, .1f}, r.right = (V){.27f, .46f, .1f}, q.o.y += .06f * fabsf(sinf(t * 7));
    raccoon(&q, &r, t);
    for (int i = 0; i < 3; i++) // A bucket's worth on one hip
        part(&q, (V){-.32f + .1f * i, .3f, .2f}, (V){-.32f + .1f * i, .4f, .21f}, .07f, .05f, 6, 0x7a5a40);
    if (e->wind) {
        V hand = {.36f, 1.18f, .1f}, ball = {.36f + .4f * sinf(swing), 1.36f, .1f + .4f * cosf(swing)};
        part(&q, hand, ball, .014f, .014f, 4, POLE);
        part(&q, (V){ball.x, ball.y - .08f, ball.z}, (V){ball.x, ball.y + .08f, ball.z}, .11f, .09f, 7, 0x6b4c36);
    }
}
// A boulder that sat down for a think and has been woken up
static void grumble(const Enemy *e, V pos, float t) {
    float gone = fadingOut(e), w = windUp(e), step = sinf(e->walk);
    bool rolling = e->drive, stuck = e->stun;
    float up = rolling ? .06f : .22f * (1 - gone);
    Stand q = {{pos.x + (stuck ? .03f * sinf(t * 22) : 0), pos.y + up + (rolling ? .05f * fabsf(step) : 0), pos.z}, sinf(e->yaw), cosf(e->yaw), 1, 1 - .22f * w};
    Color a = e->flash ? 0xffffff : CRAG, b = e->flash ? 0xffffff : CRAGLIT, moss = e->flash ? 0xffffff : 0x8fb07a;
    if (!rolling && gone < .7f)
        for (int k = -1; k <= 1; k += 2) { // Such little legs
            float lift = stuck ? .3f + .12f * sinf(t * 14 + k) : 0;
            part(&q, (V){.24f * k, .1f, 0}, (V){.27f * k, -up + .05f + lift, .16f * step * k + (stuck ? -.4f : 0)}, .11f, .1f, 6, a);
            part(&q, (V){.27f * k, -up + .05f + lift, .16f * step * k + (stuck ? -.4f : 0)}, (V){.28f * k, -up + .04f + lift, .16f * step * k + (stuck ? -.52f : .14f)}, .11f, .08f, 6, a);
        }
    float roll = rolling ? e->walk * 1.4f : stuck ? .5f : 0, cs = cosf(roll), sn = sinf(roll);
#define R(X, Y, Z) (V){X, .5f + (Y) * cs - (Z) * sn, (Y) * sn + (Z) * cs}
    part(&q, R(0, -.44f, 0), R(0, -.05f, 0), .42f, .62f, 8, a);
    part(&q, R(0, -.05f, 0), R(.03f, .28f, 0), .62f, .47f, 8, b);
    part(&q, R(.03f, .28f, 0), R(.05f, .47f, -.02f), .47f, .16f, 8, a);
    part(&q, R(-.1f, .33f, -.06f), R(-.08f, .5f, -.06f), .36f, .1f, 7, GULLYSNOW);
    part(&q, R(.34f, .04f, -.26f), R(.4f, .22f, -.28f), .22f, .1f, 6, moss);
    for (int k = -1; k <= 1; k += 2) { // Eyebrows with a good deal of weather in them
        part(&q, R(.05f * k, .13f - .03f * w, .59f), R(.32f * k, .23f + .03f * w, .48f), .09f, .075f, 5, a);
        if (gone < .4f) {
            part(&q, R(.17f * k, -.01f, .57f), R(.17f * k, .075f, .575f), .07f, .06f, 6, 0xffe9b0);
            part(&q, R(.165f * k, .01f, .625f), R(.165f * k, .06f, .63f), .032f, .03f, 5, NOSE);
        } else
            part(&q, R(.1f * k, .02f, .6f), R(.24f * k, .02f, .57f), .022f, .022f, 4, NOSE);
    }
    part(&q, R(-.15f, -.17f, .57f), R(.15f, -.17f, .57f), .032f, .032f, 5, NOSE);
#undef R
}
// The paddle: for the washing, the stew, and for making a point
static void paddle(const Stand *q, V hand, V tip, Color c) {
    part(q, hand, tip, .045f, .04f, 6, c);
    V m = {hand.x + .62f * (tip.x - hand.x), hand.y + .62f * (tip.y - hand.y), hand.z + .62f * (tip.z - hand.z)};
    for (int k = -1; k <= 1; k++)
        part(q, (V){m.x + .1f * k, m.y, m.z}, (V){tip.x + .1f * k, tip.y - (k ? .06f : 0), tip.z}, .065f, .065f, 5, c);
}
static void washerwoman(const Stand *q, const Raccoon *r, float t) {
    raccoon(q, r, t);
    Color apron = r->white ? 0xffffff : PINNY;
    float y = -r->crouch;
    part(q, (V){0, .2f + y, .05f}, (V){0, .56f + y, .08f}, .33f, .37f, 9, apron);
    part(q, (V){0, .56f + y, .09f}, (V){0, .78f + y, .06f}, .35f, .19f, 9, apron);
    part(q, (V){-.14f, .42f + y, .42f}, (V){.14f, .42f + y, .42f}, .05f, .05f, 5, r->white ? 0xffffff : 0x3f8a8c); // The pocket has everything in it
    for (int k = -1; k <= 1; k += 2) {
        part(q, (V){.04f * k, .6f + y, -.4f}, (V){.2f * k, .67f + y, -.46f}, .03f, .07f, 5, apron);
        part(q, (V){.07f * k, .36f + y, .45f}, (V){.07f * k, .56f + y, .44f}, .017f, .017f, 4, r->white ? 0xffffff : 0xd8a868); // Pegs
    }
}
static void ma(const Enemy *e, V pos, float t) {
    float w = windUp(e);
    bool cast = e->wind && e->move == BLOTS, slam = e->pulse && e->wind;
    Stand q = upright(e, pos, t, 1.72f);
    if (e->stun > 12) {
        underSheet(&q, t, .5f, 1.42f);
        paddle(&q, (V){.5f, .7f, .2f}, (V){.8f, 1.06f + .06f * sinf(t * 13), .5f}, 0xd29a62);
        return;
    }
    Raccoon r = {.left = {-.36f, .52f, .24f}, .right = {.42f, .52f, .24f}, .step = sinf(e->walk), .blink = blinking(t, 2), .crouch = .06f * w, .hat = HEADSCARF, .coat = 0x5f7fa8, .white = e->flash, .cross = true};
    V tip = {.5f, 1.3f, .4f};
    if (slam) { // Both paws, straight up
        r.left = (V){.06f, .6f + .75f * w, .3f}, r.right = (V){.2f, .7f + .75f * w, .26f};
        tip = (V){.14f, r.right.y + .85f, .2f};
    } else if (cast) {
        r.left = (V){-.3f, .5f + .8f * w, .2f - .3f * w};
        tip = (V){.56f, 1.24f, .1f};
    } else if (e->wind) {
        r.right = (V){.5f, .6f + .3f * w, .2f - .5f * w};
        tip = (V){.86f, 1.2f + .3f * w, -.1f - .7f * w};
    } else if (e->state == RECOVER)
        r.right = (V){.2f, .4f, .4f}, tip = (V){.1f, .16f, 1.1f};
    tip.y -= r.crouch;
    washerwoman(&q, &r, t);
    paddle(&q, (V){r.right.x, r.right.y - r.crouch, r.right.z + .04f}, tip, 0xd29a62);
    if (cast) // Three socks. They were in the tub until just now.
        for (int i = -1; i <= 1; i++) {
            V a = {r.left.x + .16f * i, r.left.y + .1f, r.left.z + .05f};
            part(&q, a, (V){a.x, a.y + .24f, a.z}, .05f, .055f, 5, linen[1 + (i + 1)]);
            part(&q, (V){a.x, a.y + .02f, a.z}, (V){a.x, a.y, a.z + .12f}, .055f, .04f, 5, linen[1 + (i + 1)]);
        }
}
void gullyBody(const Enemy *e, int kind, V pos, float t) {
    if (e->fading == 1)
        return;
    if (kind == SNAFFLER)
        snaffler(e, pos, t);
    else if (kind == SLINGER)
        slinger(e, pos, t);
    else if (kind == GRUMBLE)
        grumble(e, pos, t);
    else
        ma(e, pos, t);
}

static float trodden(float x, float z) {
    float a = clamp(2.2f - fabsf(x - .7f * sinf(z * .33f)), 0, 1);
    a = fmaxf(a, clamp((5.6f - dist(x, (z - 18) * 1.1f)) * .4f, 0, 1));
    a = fmaxf(a, clamp(1.6f - fabsf(z + 5.4f), 0, 1) * clamp((14 - fabsf(x)) * .3f, 0, 1));
    return fmaxf(a, clamp(1.5f - fabsf(z - 8), 0, 1) * clamp((13 - fabsf(x)) * .3f, 0, 1));
}
static void crag(float x, float z, float r, float h, int i) {
#ifdef DF_IOS_PORT
    dfCrag(x,z,r,h,i,true);
#else
    taper(x, -.15f, z, r, r * .82f, h * .55f, 7, shade(CRAG, .82f + .16f * speckle(i)));
    taper(x + .12f * r, h * .55f - .15f, z, r * .82f, r * .34f, h * .45f, 7, shade(CRAGLIT, .86f + .14f * speckle(i + 3)));
    taper(x + .1f * r, h * .84f - .15f, z, r * .56f, r * .12f, h * .24f, 7, GULLYSNOW);
#endif
}
static void tent(float x, float z, float turn, float size, int i) {
    Stand q = {{x, 0, z}, sinf(turn), cosf(turn), size, 1};
    Color a = i % 2 ? CANVAS : 0xcf9a78, b = i % 2 ? CANVASDIM : 0xa8705c;
    for (int k = -1; k <= 1; k += 2) {
        V p[] = {{1.2f * k, 0, 1.3f}, {0, 1.7f, 1.3f}, {0, 1.7f, -1.3f}, {1.2f * k, 0, -1.3f}};
        V o[4];
        for (int j = 0; j < 4; j++)
            o[j] = in(&q, p[j].x, p[j].y, p[j].z);
        quad(o[0], o[1], o[2], o[3], a);
        for (int j = 0; j < 4; j++) // The inside, a thickness of canvas away
            o[j] = in(&q, p[j].x - .035f * k, p[j].y ? p[j].y - .03f : 0, p[j].z);
        quad(o[3], o[2], o[1], o[0], b);
        tri(in(&q, 1.12f * k, 0, 1.24f), in(&q, 0, 1.6f, 1.24f), in(&q, .22f * k, 0, 1.24f), b); // The flaps, tied back
        tri(in(&q, 1.12f * k, 0, 1.24f), in(&q, .22f * k, 0, 1.24f), in(&q, 0, 1.6f, 1.24f), b);
        part(&q, (V){.12f * k, 1.55f, 1.34f}, (V){-.1f * k, 1.95f, 1.34f}, .04f, .035f, 5, POLE);
    }
    tri(in(&q, -1.14f, 0, -1.2f), in(&q, 0, 1.62f, -1.2f), in(&q, 1.14f, 0, -1.2f), 0x4b3a40);
    tri(in(&q, 1.14f, 0, -1.2f), in(&q, 0, 1.62f, -1.2f), in(&q, -1.14f, 0, -1.2f), 0x4b3a40);
    box3(in(&q, .3f, 0, .2f).x, 0, in(&q, .3f, 0, .2f).z, .34f * size, .16f, .4f * size, jumper[i % 4]); // Somebody's bed
    // A patch, made from what was probably a curtain
    for (int k = -1; k <= 1; k += 2)
        quad(in(&q, .82f * k, .56f, .3f), in(&q, .56f * k, .93f, .3f), in(&q, .56f * k, .93f, -.2f), in(&q, .82f * k, .56f, -.2f), jumper[(i + 2) % 4]);
}
static void bank(const CryptWall *w, int i) {
#ifdef DF_IOS_PORT
    dfSnowBank(w->x,w->z,w->wide,w->deep,2.6f,i);
#else
    box3(w->x, -.1f, w->z, w->wide - .1f, 1.15f, w->deep - .1f, 0x8fa3c4);
    box3(w->x, 1, w->z, w->wide - .04f, .24f, w->deep - .04f, GULLYSNOW);
    float span = fmaxf(w->wide, w->deep);
    int n = (int)(span / .85f) + 1;
    for (int k = 0; k <= n; k++) {
        float u = -1 + 2.f * k / n, x = w->x + (w->wide > w->deep ? u * w->wide : 0), z = w->z + (w->deep >= w->wide ? u * w->deep : 0);
        crag(x + .2f * (speckle(k + i) - .5f), z + .2f * (speckle(k + 9 * i) - .5f), .98f + .16f * speckle(k * 3 + i), 1.9f + .9f * speckle(k + 5 * i), k + 7 * i);
    }
#endif
}
void gullyRoom(void) {
    int first = nv;
    for (int j = 0; j < 30; j++)
        for (int i = 0; i < 26; i++) {
            float x = -26 + 2.f * i, z = -30 + 2.f * j;
            quad((V){x, 0, z}, (V){x + 2, 0, z}, (V){x + 2, 0, z + 2}, (V){x, 0, z + 2}, GULLYSNOW);
        }
    for (int i = first; i < nv; i++) {
        float x = verts[i].x, z = verts[i].z;
        Color c = blend(blend(GULLYSNOW, GULLYSHADE, .5f + .3f * sinf(x * .9f + z * .5f) + .2f * sinf(z * 1.3f)), TROD, .72f * trodden(x, z));
        verts[i].r = c >> 16, verts[i].g = c >> 8, verts[i].b = c;
    }
#ifdef DF_IOS_PORT
    dfGullySnow(first);
#endif
    for (int i = 0; i < 74; i++) { // The two sides of the gully, and a good deal of mountain behind
        float side = i % 2 ? 1 : -1, u = (i / 2) / 36.f;
        crag(side * (21.3f + 1.4f * speckle(i)), -25 + 50 * u, 1.7f + .8f * speckle(i + 2), 3.4f + 2.6f * speckle(i + 5), i);
    }
    for (int i = 0; i < 34; i++) {
        float side = i % 2 ? 1 : -1, x = -21 + 42 * (i / 2) / 16.f;
        if (side < 0 && fabsf(x) < 2.4f)
            continue;
        crag(x, side * (25.3f + speckle(i)), 1.8f + .7f * speckle(i + 40), 3 + 2.8f * speckle(i + 44), i + 80);
    }
    for (int i = 0; i < 20; i++) {
        float a = i * 2 * PI / 20 + .1f;
        crag(34 * sinf(a), 38 * cosf(a), 6 + 2 * speckle(i), 9 + 7 * speckle(i + 60), i + 120);
    }
    for (int i = 0; i < gullyWallCount; i++)
        bank(gullyWalls + i, i);
    for (int k = -1; k <= 1; k += 2) { // The way out, between two big stones
        crag(1.9f * k, -24.2f, 1.1f, 3.4f, 7 + k);
        limb((V){1.4f * k, 2.4f, -24.2f}, (V){0, 3, -24.2f}, .1f, .1f, 6, POLE);
    }
    box3(0, 0, -25, 1.3f, 2.5f, .08f, 0x2c3450);
    static const struct {
        float x, z, turn, size;
    } tents[] = {{-16.6f, 14, 1.2f, 1.15f}, {-16.8f, 20, 1.7f, 1.2f}, {17, 14.2f, -1.2f, 1.15f}, {17, 20, -1.7f, 1.2f}, {-17.4f, -14.6f, 1.4f, 1}, {17.4f, -15.4f, -1.4f, 1}};
    for (int i = 0; i < COUNT(tents); i++)
        tent(tents[i].x, tents[i].z, tents[i].turn, tents[i].size, i);
    for (int i = 0; i < 46; i++) { // Drifts, and one or two brave tufts
        float side = i % 2 ? 1 : -1, x = side * (8.4f + 10.6f * speckle(i)), z = -21 + 43 * speckle(i + 31);
        if (gullySolid(x, z, .5f, 0) || trodden(x, z) > .1f || dist(x - sites[GULLY_CHEST].x, z - sites[GULLY_CHEST].z) < 2.4f)
            continue;
        if (i % 3)
            taper(x, -.04f, z, .8f + .6f * speckle(i + 7), .2f, .14f + .1f * speckle(i + 9), 8, GULLYSNOW);
        else
            for (int k = 0; k < 4; k++)
                limb((V){x + .07f * k, 0, z}, (V){x + .14f * k - .1f, .3f + .05f * k, z + .05f}, .024f, .008f, 3, 0xb59a62);
    }
    // A lamp, a crate, a blanket. A very large nail.
    box3(5.8f, 0, -17, .36f, .52f, .36f, TUBWOOD);
    limb((V){5.8f, .5f, -17.3f}, (V){5.8f, .62f, -17.3f}, .05f, .09f, 6, 0x59606e);
    taper(3.9f, 0, -18.4f, .56f, .54f, .2f, 9, 0xc4574a);
    taper(3.9f, .2f, -18.4f, .5f, .3f, .16f, 9, 0xf2d06a);
    taper(-5.6f, 0, -16.2f, .42f, .46f, .3f, 9, TUBWOOD); // Pocket's barrel
    taper(-5.6f, .3f, -16.2f, .46f, .42f, .3f, 9, TUBWOOD);
    taper(-5.6f, .26f, -16.2f, .475f, .475f, .07f, 9, 0x59606e);
    // The sock box
    box3(17.4f, 0, -1.4f, .46f, .55f, .74f, 0x9a5f48);
    box3(17.4f, .55f, -1.4f, .5f, .14f, .78f, 0xc07a55);
    for (int i = 0; i < 3; i++)
        limb((V){16.93f, .52f, -1.9f + .5f * i}, (V){16.88f, .24f, -1.86f + .5f * i}, .07f, .06f, 5, linen[1 + i]);
    // The big tub, with the mangle beside it
    taper(6.4f, 0, 20, .74f, .86f, .72f, 12, TUBWOOD);
    taper(6.4f, .2f, 20, .8f, .82f, .07f, 12, 0x59606e);
    taper(6.4f, .7f, 20, .8f, .8f, .03f, 12, 0x9fd6e0);
    for (int i = 0; i < 9; i++)
        taper(6.4f + .55f * sinf(i * 2.4f) * speckle(i + 1), .7f, 20 + .55f * cosf(i * 2.4f) * speckle(i + 1), .16f, .1f, .14f, 6, 0xffffff);
    box3(0, 0, GULLY_LINE - .9f, 5.1f, .045f, .13f, 0xc98d43);
    first = nv;
    box3(0, .045f, GULLY_LINE - .9f, 5.06f, .015f, .05f, LAMPGOLD);
    aglow(first);
}
static void washLine(int i, bool down, bool hitched, float t) {
    float x = washLines[i].x, z = washLines[i].z;
    for (int k = -1; k <= 1; k += 2) {
        limb((V){x + 1.9f * k, 0, z}, (V){x + 1.9f * k, 2.5f, z}, .08f, .06f, 6, POLE);
        limb((V){x + 1.9f * k - .3f, 2.36f, z}, (V){x + 1.9f * k + .3f, 2.36f, z}, .035f, .035f, 5, POLE);
    }
    if (down) { // In a heap, being sorry for itself
        for (int k = 0; k < 5; k++)
            taper(x + .5f * sinf(k * 1.3f), 0, z + .4f * cosf(k * 1.3f), .7f, .2f, .2f + .05f * k, 8, linen[k % 2 ? 0 : i % 5]);
        limb((V){x - 1.9f, 2.36f, z}, (V){x - 1, .2f, z}, .016f, .016f, 3, 0xe8dcc0);
        return;
    }
    limb((V){x - 1.9f, 2.36f, z}, (V){x + 1.9f, 2.36f, z}, .016f, .016f, 3, 0xe8dcc0);
    V top[7], low[7];
    for (int k = 0; k < 7; k++) {
        float u = -1.5f + .5f * k, blow = .14f * sinf(t * 1.9f + k * .7f + i * 2);
        top[k] = (V){x + u, 2.35f, z};
        low[k] = (V){x + u + .04f * sinf(t + k), .98f + .06f * sinf(t * 1.3f + k), z + blow};
        if (hitched) // Over the line for a moment, so you can see who that is
            low[k].y = 2.18f, low[k].z = z + .3f * blow;
    }
    for (int k = 0; k < 6; k++) {
        Color c = shade(linen[k % 2 ? 0 : (i + 2) % 5], .94f + .05f * sinf(t * 1.9f + k * .7f + i * 2));
        quad(top[k], top[k + 1], low[k + 1], low[k], c);
        quad(top[k + 1], top[k], low[k], low[k + 1], c);
    }
    for (int k = 0; k < 7; k += 3)
        limb((V){top[k].x, 2.3f, z}, (V){top[k].x, 2.46f, z}, .03f, .025f, 4, 0xd8a868);
}
static void smallWash(float x0, float x1, float z, float y, int seed, float t) {
    limb((V){x0, 0, z}, (V){x0, y + .1f, z}, .06f, .05f, 5, POLE);
    limb((V){x1, 0, z}, (V){x1, y + .1f, z}, .06f, .05f, 5, POLE);
    limb((V){x0, y, z}, (V){x1, y, z}, .014f, .014f, 3, 0xe8dcc0);
    int n = (int)((x1 - x0) / .55f);
    for (int i = 1; i < n; i++) {
        float x = x0 + (x1 - x0) * i / n, s = .06f * sinf(t * 2.2f + i + seed);
        Color c = (i + seed) % 3 ? linen[(i + seed) % 5] : jumper[(i + seed) % 4];
        if ((i + seed) % 3) { // Socks. None of them match.
            limb((V){x, y, z}, (V){x + s, y - .36f, z}, .055f, .06f, 5, c);
            limb((V){x + s, y - .34f, z}, (V){x + s + .15f, y - .4f, z}, .06f, .045f, 5, c);
        } else {
            quad((V){x - .2f, y, z}, (V){x + .2f, y, z}, (V){x + .18f + s, y - .5f, z + s}, (V){x - .18f + s, y - .5f, z + s}, c);
            quad((V){x + .2f, y, z}, (V){x - .2f, y, z}, (V){x - .18f + s, y - .5f, z + s}, (V){x + .18f + s, y - .5f, z + s}, c);
        }
    }
}
// Whatever is left of it goes down by one each time
static void hoard(int gone, bool done) {
    float x = 0, z = 22.4f;
    if (done) {
        limb((V){x, 0, z}, (V){x, 1.1f, z}, .06f, .05f, 5, POLE);
        box3(x, .8f, z - .08f, .7f, .5f, .04f, 0x3b4a4a);
        for (int k = 0; k < 4; k++) // SORRY, more or less
            limb((V){x - .44f + .24f * k, .92f, z - .14f}, (V){x - .3f + .24f * k, 1.16f - .08f * (k % 2), z - .14f}, .018f, .018f, 3, 0xfff6e0);
        return;
    }
    for (int i = 0; i < 9 - gone; i++) {
        float a = i * 2.4f, r = .36f * sqrtf(i);
        taper(x + 1.3f * r * sinf(a), 0, z + r * cosf(a), .62f, .3f, .9f - .07f * i, 7, i % 2 ? CANVAS : jumper[i % 4]);
    }
    if (gone < 1) // Marn's rolling pin
        limb((V){x - .9f, .9f, z - .5f}, (V){x - .2f, 1.2f, z - .5f}, .08f, .08f, 7, 0xe0b078);
    if (gone < 2) { // Tansy's cup
        taper(x + .4f, .95f, z - .5f, .1f, .16f, .2f, 9, 0x4f86c0);
        taper(x + .4f, 1.13f, z - .5f, .13f, .13f, .03f, 9, 0x2c4a70);
    }
    if (gone < 3) // Nub's glove
        for (int k = 0; k < 4; k++)
            limb((V){x + 1, .62f, z - .5f}, (V){x + .85f + .1f * k, .92f - .04f * abs(k - 1), z - .55f}, .07f, .05f, 5, 0xc8873e);
    if (gone < 4) { // Posy's tea cozy
        taper(x - .3f, .3f, z - 1, .3f, .32f, .22f, 9, 0xd4586a);
        taper(x - .3f, .52f, z - 1, .32f, .08f, .22f, 9, 0xf2c86a);
        taper(x - .3f, .72f, z - 1, .08f, .06f, .1f, 6, 0xfbf6ea);
    }
    limb((V){x + .5f, .5f, z - 1}, (V){x + .52f, .2f, z - 1.06f}, .08f, .08f, 6, 0x7fc0d8); // Yara's odd sock
    limb((V){x + .52f, .2f, z - 1.04f}, (V){x + .7f, .13f, z - 1.1f}, .085f, .06f, 6, 0x7fc0d8);
}
static void folk(const Game *g, V at, float home, float size, Raccoon r, int seed) {
    if (!inView(at.x, at.z, 1.4f * size))
        return;
    float t = g->poseTime * DT + seed, x = g->p.x - at.x, z = g->p.z - at.z, yaw = dist(x, z) < 6 ? atan2f(x, z) : home;
    Stand q = {at, sinf(yaw), cosf(yaw), size, 1};
    r.blink = blinking(t, seed);
    if (r.hat == HEADSCARF) {
        washerwoman(&q, &r, t);
        paddle(&q, (V){r.right.x, r.right.y, r.right.z + .04f}, (V){r.right.x + .06f, r.right.y - .1f, r.right.z + .7f}, 0xd29a62);
    } else
        raccoon(&q, &r, t);
    contact(GULLY, at.x, at.z, .42f * size, .36f * size, 140);
    stats.actors++;
}
void gullyScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    bool settled = gullySettled(p);
    int first = nv;
    taper(5.8f, .52f, -17, .15f, .19f, .34f, 8, 0xffe6a0);
    aglow(first);
    taper(5.8f, .86f, -17, .24f, .03f, .2f, 8, 0xb9834a);
    lampPool(GULLY, 5.2f, -16, 4.2f, 150);
    noteFace(g, POCKET_FACE, (V){-5.6f, .3f, -16.2f}, true);
    float wave = p->gully & MET_POCKET ? 0 : .16f * sinf(t * 7);
    folk(g, (V){-5.6f, .6f, -16.2f}, .4f, .74f, (Raccoon){.left = {-.32f, .5f, .2f}, .right = {.4f, 1.05f + wave, .12f}, .hat = SAUCEPAN, .coat = jumper[2]}, 3);
    for (int i = 0; i < PEGS; i++)
        if (inView(washLines[i].x, washLines[i].z, 2.4f))
            washLine(i, g->sheets[i] > 60, fabsf(p->x - washLines[i].x) < 3.2f && (eye.z - washLines[i].z) * (p->z - washLines[i].z) < 0 && dist(eye.x - p->x, eye.z - p->z) < 7, t);
    static const float lines[][3] = {{-17, -12.6f, 3.4f}, {9.4f, 14, -13.8f}, {-14.6f, -9.4f, 21.8f}, {9.6f, 14.4f, 22}};
    for (int i = 0; i < COUNT(lines); i++)
        if (inView((lines[i][0] + lines[i][1]) * .5f, lines[i][2], 3))
            smallWash(lines[i][0], lines[i][1], lines[i][2], 1.9f, i * 2, t);
    if (inView(0, 22.4f, 2.4f))
        hoard(gaveBack(p), gullyDone(p));
    if (inView(-12.4f, 18.4f, 2)) { // Soup
        for (int i = 0; i < 6; i++)
            taper(-12.4f + .55f * sinf(i * 1.05f), 0, 18.4f + .55f * cosf(i * 1.05f), .16f, .1f, .16f, 6, CRAG);
        for (int k = 0; k < 3; k++)
            limb((V){-12.4f + .8f * sinf(k * 2.1f), 0, 18.4f + .8f * cosf(k * 2.1f)}, (V){-12.4f, 1.7f, 18.4f}, .04f, .035f, 5, POLE);
        taper(-12.4f, .5f, 18.4f, .3f, .42f, .4f, 10, 0x3b3a4c);
        taper(-12.4f, .88f, 18.4f, .38f, .38f, .02f, 10, 0xd98a4a);
        first = nv;
        for (int k = 0; k < 4; k++)
            taper(-12.4f + .16f * sinf(k * 1.6f), .08f, 18.4f + .16f * cosf(k * 1.6f), .12f, .01f, .34f + .07f * sinf(t * 9 + k * 2), 5, k % 2 ? 0xff9a3c : 0xffd45e);
        aglow(first);
        glowPool(GULLY, -12.4f, 18.4f, 3, 130, 0xffb45c);
    }
    if (settled) { // SNAFFLE AND CHILDREN, WASHING
        folk(g, (V){6.4f, 0, 21.3f}, PI, 1.62f, (Raccoon){.left = {-.34f, .6f, .3f}, .right = {.36f, .62f + .06f * sinf(t * 3), .3f}, .hat = HEADSCARF, .coat = 0x5f7fa8}, 7);
        static const V stand[] = {{-10.6f, 0, 17.2f}, {-14.2f, 0, 19.4f}, {9.4f, 0, 19.2f}, {-9.6f, 0, 20.6f}};
        for (int i = 0; i < COUNT(stand); i++)
            folk(g, stand[i], atan2f(-12.4f - stand[i].x, 18.4f - stand[i].z), i == 3 ? .8f : 1, (Raccoon){.left = {-.3f, .56f, .26f}, .right = {.3f, .56f + .08f * sinf(t * 2.4f + i), .26f}, .hat = i % 2 ? FLAT_CAP : BOBBLE_HAT, .coat = jumper[i]}, 11 + i);
    }
    first = nv;
    for (int i = 0; i < 26; i++) { // A little snow, in no hurry
        float v = fmodf(speckle(i) + t * (.05f + .03f * speckle(i + 60)), 1), x = p->x - 10 + 20 * fmodf(speckle(i + 20) + .02f * t, 1), z = p->z - 5 + 17 * speckle(i + 40);
        taper(x + .3f * sinf(t + i), 5.6f * (1 - v), z, .032f, .032f, .045f, 4, 0xffffff);
    }
    aglow(first);
}
// Up on the White Spine. Two stones, a dark gap and a board that nobody could miss.
void gullyGate(const Game *g) {
    const Site *s = sites + GULLY_GATE;
    if (g->p.area != SPINE || !inView(s->x, s->z + 1.4f, 4) || dist(s->x - eye.x, s->z - eye.z) > 58)
        return;
    float x = s->x, z = s->z + 1.5f, y = surface(SPINE, s->x, s->z) - .15f, t = g->poseTime * DT;
    for (int k = -1; k <= 1; k += 2) {
        boulder(x + 1.75f * k, y, z, 1.05f, 3.4f, CRAG, 3 + k);
        taper(x + 1.85f * k, y + 3, z, .62f, .1f, .5f, 7, GULLYSNOW);
        boulder(x + 2.8f * k, y, z + .5f, .9f, 2, CRAGLIT, 6 + k);
    }
    limb((V){x - 1.7f, y + 2.75f, z}, (V){x + 1.7f, y + 2.85f, z}, .13f, .12f, 6, POLE);
    box3(x, y, z + .4f, 1.1f, 2.7f, .06f, 0x2c3450);
    box3(x, y + 2.2f, z - .34f, .8f, .6f, .05f, 0xc4473a);
    tri((V){x + .3f, y + 2.3f, z - .41f}, (V){x - .3f, y + 2.3f, z - .41f}, (V){x, y + 2.72f, z - .41f}, 0xffe3a3);
    tri((V){x - .3f, y + 2.3f, z - .41f}, (V){x + .3f, y + 2.3f, z - .41f}, (V){x, y + 2.72f, z - .41f}, 0xffe3a3);
    box3(x, y + 2.42f, z - .43f, .035f, .15f, .02f, 0xc4473a);
    for (int i = 0; i < 4; i++) { // One sock on a string, and another, and another
        float u = x - 1.2f + .8f * i, sway = .06f * sinf(t * 2 + i);
        limb((V){u, y + 2.7f, z - .16f}, (V){u + sway, y + 2.34f, z - .16f}, .06f, .065f, 5, linen[1 + i]);
        limb((V){u + sway, y + 2.36f, z - .16f}, (V){u + sway + .15f, y + 2.3f, z - .18f}, .065f, .045f, 5, linen[1 + i]);
    }
    int first = nv;
    taper(x + 1.2f, y + 1.5f, z - .85f, .1f, .14f, .3f, 6, LAMPGOLD);
    aglow(first);
    limb((V){x + 1.2f, y, z - .85f}, (V){x + 1.2f, y + 1.5f, z - .85f}, .05f, .05f, 5, POLE);
    for (int i = 0; i < 7; i++) // Small muddy feet
        taper(x + .22f * (i % 2 ? 1 : -1) + .1f * i, surface(SPINE, x, s->z - .6f * i) + .01f, s->z - .5f - .5f * i, .09f, .08f, .02f, 6, 0x7a6048);
}
