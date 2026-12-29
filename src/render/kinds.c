#include <stdlib.h>
#include "animal.h"
#include "dungeon.h"
#include "interface.h"
#include "joinery.h"
#include "rig.h"
#include "thicket.h"

// Six kinds of dragon, getting on with things. The rules are in
// src/game/kinds.c, and which one's which color is in warmrock.c.
enum {
    LETTERY = 0xfbf1d6, WAXY = 0xd9503f, BRASSED = 0xf0b84a, BRASSDARK = 0xb07a2c, BUNNY = 0xd99a52, BUNLIT = 0xf2c988, IRONY = 0x3d4356, LAMPLIT = 0xffe39a, PEARY = 0x9fc23f, PEARLIT = 0xc3da5e, STEMMY = 0x6e4a34,
    BUBBLY = 0xc4ecf7, BUBBLIT = 0xffffff, TOWELLY = 0xfff6e6, TOWELSTRIPE = 0xe46a7a, FROSTED = 0xe9faff, FROSTDEEP = 0xa9dcf0, ROPEY = 0xc9a266, ROPEDARK = 0x9a7444, BAGGY = 0x9a6a3e, BAGDARK = 0x6e4a2e, EASELY = 0xa87446, PAGEY = 0xfffaec
};
typedef struct {
    V at;
    float s, c, size;
} Pitch; // Where they are, and which way they're looking
static V by(const Pitch *d, float side, float y, float ahead) {
    return (V){d->at.x + side * d->c + ahead * d->s, d->at.y + y, d->at.z - side * d->s + ahead * d->c};
}
static float bit(int i) {
    const float v = sinf(i * 41.37f + 2.9f) * 43758.547f;
    return v - floorf(v);
}
static void both(V a, V b, V c, V d, Color front, Color back) {
    quad(a, b, c, d, front);
    quad(d, c, b, a, back);
}
// Something with a front, a back and a bit of thickness. The long edges are hemmed
static void sheet(V a, V b, V c, V d, float thick, Color front, Color back) {
    const V u = {b.x - a.x, b.y - a.y, b.z - a.z}, v = {d.x - a.x, d.y - a.y, d.z - a.z};
    V n = {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
    const float far = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z), k = .5f * thick / fmaxf(far, .0001f);
    n = scaleV(n, k);
    const V away = scaleV(n, -1), p[] = {addV(a, n), addV(b, n), addV(c, n), addV(d, n)}, q[] = {addV(a, away), addV(b, away), addV(c, away), addV(d, away)};
    quad(p[0], p[1], p[2], p[3], front);
    quad(q[3], q[2], q[1], q[0], back);
    quad(p[1], q[1], q[2], p[2], back);
    quad(p[3], q[3], q[0], p[0], back);
}
static void leafOff(V m, float turn, float r, int k) { // Pointed at both ends and folded down the middle
    static const Color fallen[] = {0xe0612f, 0xf0a13a, 0xc9402f, 0xf2c24a};
    const float s = r * sinf(turn), c = r * cosf(turn), up = .5f * r * sinf(turn * 1.7f + k), lift = .3f * r;
    const V root = {m.x - s, m.y - up, m.z - c}, tip = {m.x + s, m.y + up, m.z + c};
    tri(root, (V){m.x + .62f * c, m.y + lift, m.z - .62f * s}, tip, fallen[k % 4]);
    tri(root, tip, (V){m.x - .62f * c, m.y + lift, m.z + .62f * s}, shade(fallen[k % 4], .8f));
    limb(root, (V){m.x - 1.35f * s, m.y - 1.35f * up, m.z - 1.35f * c}, .05f * r, .03f * r, 3, STEMMY);
}
static void leafPile(V m, float big) {
    limb(m, (V){m.x, m.y + .42f * big, m.z}, .8f * big, .16f * big, 9, 0xcf5a2e);
    for (int k = 0; k < 10; k++) { // Six round the outside, and four on top. None of them touch
        const bool top = k > 5;
        const float a = top ? k * 1.571f : k * 1.047f + .3f, r = big * (top ? .3f : .7f);
        leafOff((V){m.x + r * sinf(a), m.y + big * (top ? .42f : .24f), m.z + r * cosf(a)}, a, .15f * big, k);
    }
}
static void bakedBun(V m, float r) {
    ball(m, r, BUNNY);
    ball((V){m.x, m.y + .3f * r, m.z}, .82f * r, BUNLIT);
}
static void twinkle(V m, float r) {
    limb((V){m.x, m.y - r, m.z}, (V){m.x, m.y, m.z}, .001f, .2f * r, 4, BUBBLIT);
    limb((V){m.x, m.y, m.z}, (V){m.x, m.y + r, m.z}, .2f * r, .001f, 4, BUBBLIT);
}
// What each of them does. u goes from 0 to 1, and s eases in and out again
static void parcelDoes(const Pitch *d, int act, float u, float s) {
    const V bag = by(d, 1.15f, 0, .75f);
    box3(bag.x, bag.y, bag.z, .34f, .5f, .26f, BAGGY);
    box3(bag.x, bag.y + .5f, bag.z, .36f, .07f, .28f, BAGDARK);
    if (act == 0)
        for (int k = 0; k < 5; k++) { // One, two, three, four, five. One, two...
            const float v = clamp(u * 7 - k, 0, 1) * clamp((1 - u) * 6, 0, 1), x = .72f - .36f * k;
            const V m = by(d, 1.15f + (x - 1.15f) * v, .5f + 1.35f * v * (2 - v), .75f + .55f * v);
            const V r = {.15f * d->c, 0, -.15f * d->s};
            if (v < .05f)
                continue;
            both((V){m.x - r.x, m.y - .1f, m.z - r.z}, (V){m.x + r.x, m.y - .1f, m.z + r.z}, (V){m.x + r.x, m.y + .1f, m.z + r.z}, (V){m.x - r.x, m.y + .1f, m.z - r.z}, LETTERY, LETTERY);
            ball((V){m.x + .02f * d->s, m.y, m.z + .02f * d->c}, .035f, WAXY);
        }
    if (act == 1) {
        const V m = by(d, .1f + .05f * sinf(u * 40) * s, 1.72f, 1.25f);
        limb((V){m.x, m.y - .16f * s, m.z}, (V){m.x, m.y + .12f * s, m.z}, .25f * s, .1f * s, 10, BRASSED);
        ball((V){m.x, m.y - .17f * s, m.z}, .05f * s, BRASSDARK);
        if (u > .55f)
            twinkle(by(d, .26f, 1.88f, 1.32f), .2f * sinf(PI * clamp((u - .55f) * 3, 0, 1)));
    }
    if (act == 2) {
        const float v = clamp(u * 3, 0, 1) * clamp((1 - u) * 4, 0, 1);
        bakedBun(by(d, 1.15f - .95f * v, .5f + 1.35f * v, .75f + .5f * v), .25f);
    }
}
static void nanDoes(const Pitch *d, int act, float u, float s, float t) {
    const V post = by(d, -1.5f, 0, .5f), top = {post.x, post.y + 1.95f, post.z};
    const bool lit = act == 0 && u > .5f && u < .97f;
    limb(post, top, .055f, .045f, 6, IRONY);
    limb(top, (V){top.x, top.y + .32f, top.z}, .1f, .16f, 6, lit ? LAMPLIT : 0xaeb8c4);
    limb((V){top.x, top.y + .32f, top.z}, (V){top.x, top.y + .48f, top.z}, .2f, .02f, 6, IRONY);
    if (act == 0 && u > .3f && u < .55f)
        lampBreath(by(d, -.1f, 2.2f, .8f), (V){top.x, top.y + .16f, top.z}, (u - .3f) * 4);
    if (act == 2) {
        const V m = by(d, 0, 2.06f, 1.22f);
        limb(m, (V){m.x, m.y + .07f, m.z}, .24f * s, .24f * s, 11, u < .5f ? BUNLIT : BUNNY);
        for (int k = 0; k < 3; k++) {
            const float v = fmodf(t * .6f + k * .33f, 1);
            ball((V){m.x + .06f * sinf(5 * v + k), m.y + .12f + .4f * v, m.z}, .05f * s * (1 - v), 0xfff1e6);
        }
    }
}
static void bluebellDoes(const Pitch *d, int act, float u, float s, float t) {
    if (act == 1)
        for (int k = 0; k < 9; k++) {
            const float a = k * .7f + t * .3f, r = 1.5f + .35f * bit(k);
            ball((V){d->at.x + r * sinf(a), d->at.y + .5f + 1.5f * bit(k + 9) + .2f * sinf(t + k), d->at.z + r * cosf(a)}, .07f * s, FROSTED);
        }
    if (act == 0) { // Very, very slowly
        const float roll = 2 * PI * u;
        const V m = by(d, 0, 1.2f, 1.35f), stump = by(d, 0, 0, 1.35f);
        limb(stump, (V){stump.x, stump.y + .85f, stump.z}, .3f, .26f, 9, BAGDARK);
        limb((V){stump.x, stump.y + .82f, stump.z}, (V){stump.x, stump.y + 1.02f, stump.z}, .34f, .42f, 11, 0xe8c26c);
        ball(m, .29f * s, 0x9fd6ee);
        limb(m, (V){m.x + .3f * s * sinf(roll) * d->c, m.y + .4f * s * fabsf(cosf(roll)) + .02f, m.z - .3f * s * sinf(roll) * d->s}, .28f * s, .12f * s, 10, 0x9fd6ee);
        for (int k = 0; k < 4; k++)
            ball((V){m.x + .24f * s * sinf(roll + k * 1.6f), m.y + .1f * s, m.z + .24f * s * cosf(roll + k * 1.6f)}, .05f * s, 0x6fb2d2);
    }
    if (act == 2)
        for (int k = 0; k < 7; k++) {
            static const Color sung[] = {0xffd257, 0xf4b8a2, 0xc9b4e6, 0xaedba0};
            const float v = fmodf(u * 2.2f + k * .143f, 1), g = s * sinf(PI * v);
            const V m = by(d, -1.2f + .4f * k, 1.3f + 1.5f * v, 1.1f - .2f * (k % 3)), up = {m.x, m.y + .46f * g, m.z};
            ball(m, .13f * g, sung[k % 4]);
            limb((V){m.x + .1f * g, m.y, m.z}, (V){up.x + .1f * g, up.y, up.z}, .03f * g, .03f * g, 4, sung[k % 4]);
        }
}
static void rustyDoes(const Pitch *d, int act, float u, float s) {
    if (act != 2)
        leafPile(by(d, 1.5f, 0, .1f), .62f);
    if (act == 0) {
        const float v = u < .48f ? u / .48f : (u - .48f) / .52f; // And another pear
        if (v < .72f) {
            const V m = by(d, .1f, 1 + 1.15f * clamp(v * 1.8f, 0, 1), 1.25f - .25f * v);
            ball(m, .21f, PEARY);
            limb(m, (V){m.x, m.y + .24f, m.z}, .19f, .08f, 9, PEARLIT);
            limb((V){m.x, m.y + .24f, m.z}, (V){m.x + .03f, m.y + .34f, m.z}, .02f, .015f, 4, STEMMY);
        }
    }
    if (act == 1 && u > .42f)
        for (int k = 0; k < 26; k++) {
            const float v = (u - .42f) / .58f, a = (bit(k) - .5f) * 1.9f, far = (1.2f + 2.4f * bit(k + 40)) * (1 - (1 - v) * (1 - v));
            const float y = 2.15f + 1.1f * bit(k + 80) * v * 2 - 3.3f * v * v;
            leafOff(by(d, far * sinf(a), fmaxf(y, .05f), .8f + far * cosf(a)), 9 * v * (y > .05f) + k, .21f, k);
        }
    if (act == 2)
        leafPile((V){d->at.x, d->at.y - .02f, d->at.z}, 1.25f + .55f * s);
}
static void fizzDoes(const Pitch *d, int act, float u, float s, float t) {
    if (act == 0) {
        const float r = .85f * clamp(u * 1.6f, .02f, 1), y = 1.8f + .9f * clamp((u - .4f) * 1.4f, 0, 1);
        const V m = by(d, .25f, y, 1.15f + r);
        if (u < .9f) {
            for (int k = 0; k < 16; k++) { // Mostly nothing, with a shine on
                const float a = 2 * PI * k / 16, b = 2 * PI * (k + 1) / 16;
                for (int way = 0; way < 2; way++) {
                    const V p = way ? (V){r * sinf(a), r * cosf(a), 0} : (V){r * sinf(a) * .5f, r * cosf(a), r * sinf(a) * .87f}, q = way ? (V){r * sinf(b), r * cosf(b), 0} : (V){r * sinf(b) * .5f, r * cosf(b), r * sinf(b) * .87f};
                    limb((V){m.x + p.x, m.y + p.y, m.z + p.z}, (V){m.x + q.x, m.y + q.y, m.z + q.z}, .025f, .025f, 4, k % 5 ? BUBBLY : 0xf7c4e4);
                }
            }
            ball((V){m.x - .42f * r * d->c, m.y + .5f * r, m.z + .42f * r * d->s}, .1f * r + .01f, BUBBLIT);
        } else
            for (int k = 0; k < 10; k++)
                ball((V){m.x + r * (1 + 3 * (u - .9f)) * sinf(k * .63f), m.y + r * cosf(k * .63f), m.z + .3f * r * sinf(k * 2.1f)}, .05f, BUBBLY);
    }
    for (int k = 0; k < 6; k++) { // Six you can see, and thirty-four you can't
        const bool now = act == 1 && (int)(u * 7.5f) == k;
        const V m = by(d, 0, 1.72f - .16f * k, .9f + .06f * k - .012f * k * k);
        ball(m, now ? .09f : .05f, now ? 0xfff3c4 : 0xf2c662);
        if (now)
            twinkle((V){m.x + .1f * d->s, m.y, m.z + .1f * d->c}, .26f);
    }
    if (act == 2) {
        const float slide = .25f * sinf(u * 22) * s;
        V last[2] = {{0}};
        for (int k = 0; k < 15; k++) {
            const float a = -1.75f + .25f * k + slide, y = k < 9 ? 1.45f + .35f * cosf((a + .6f) * 1.5f) : fmaxf(.06f + .05f * sinf(k * 1.3f + t), 1.4f - .4f * (k - 8));
            const V in = by(d, a, y, .72f), out = by(d, a, y - (k > 11 ? .02f : .3f), k > 11 ? 1.06f : .8f);
            if (k)
                sheet(last[0], in, out, last[1], .05f, k % 3 ? TOWELLY : TOWELSTRIPE, k % 3 ? 0xe8dcc8 : 0xb84f60);
            last[0] = in, last[1] = out;
        }
    }
}
static void sleetDoes(const Pitch *d, int act, float u, float s) {
    if (act == 0)
        for (int f = 0; f < 3; f++) { // Three of them, growing
            const float lean = .5f * (f - 1), v = clamp(u * 2.4f - .25f * f, 0, 1) * clamp((1 - u) * 5, 0, 1), tall = (2.5f - .5f * abs(f - 1)) * v;
            const V foot = by(d, .95f * (f - 1), .02f, 1.35f);
            const V tip = by(d, .95f * (f - 1) + lean * tall * .5f, tall, 1.35f);
            if (v < .03f)
                continue;
            limb(foot, tip, .035f, .012f, 5, FROSTED);
            for (int k = 1; k < 7; k++)
                for (int w = -1; w <= 1; w += 2) {
                    const float h = k / 7.f, out = .6f * (1 - h) * v + .05f;
                    const V m = {foot.x + (tip.x - foot.x) * h, foot.y + (tip.y - foot.y) * h, foot.z + (tip.z - foot.z) * h};
                    limb(m, (V){m.x + w * out * d->c, m.y + .6f * out, m.z - w * out * d->s}, .024f, .006f, 4, k % 2 ? FROSTDEEP : FROSTED);
                }
        }
    if (act == 1) {
        V last = by(d, -1.25f, 1.55f, 1.2f);
        for (int k = 1; k <= 10; k++) {
            const float a = -1.25f + .25f * k;
            const V m = by(d, a, 1.3f + .16f * a * a + .02f * sinf(u * 30 + k) * s, 1.2f);
            limb(last, m, .035f, .035f, 5, ROPEY);
            if (k % 2)
                ball(m, (int)(u * 6) == k / 2 ? .13f : .08f, (int)(u * 6) == k / 2 ? 0xffe39a : ROPEDARK);
            last = m;
        }
    }
}
static float ease(float u) {
    return clamp(5 * (u < .5f ? u : 1 - u), 0, 1);
}
static void someKind(const Game *g, int i, const KindSpot *k, bool still, float t) {
    const Save *p = &g->p;
    const int clock = g->poseTime + 97 * i, act = still ? -1 : kindAct(clock);
    const float u = act < 0 ? 0 : (clock % KIND_TURN - KIND_REST) / (float)KIND_ACT, s = ease(u), y = surface(p->area, k->x, k->z);
    const bool speaks = g->page == TALK && g->dialog == KIND_SIT + i;
    float turn = k->yaw + .05f * sinf(t * .4f + i), size = i < 2 ? 1.3f : 1.2f, high = 0, flight = 0, call = speaks ? .5f + .5f * sinf(t * 9) : 0;
    if (speaks || (g->page == WATCH_PAGE && g->kinds.who == i))
        turn = atan2f(eye.x - k->x, eye.z - k->z) + .3f;
    const Pitch d = {{k->x, y, k->z}, sinf(turn), cosf(turn), size};
    if (i == KIND_PARCEL)
        call = act == 1 ? fmaxf(call, .6f * s) : call;
    if (i == KIND_NAN && act == 1) // Everybody's, and then her own
        turn += 2 * PI * u * u * (3 - 2 * u);
    if (i == KIND_NAN && act == 0)
        call = fmaxf(call, u > .3f && u < .55f);
    if (i == KIND_BLUEBELL && act == 1)
        size *= 1 + .3f * s;
    if (i == KIND_BLUEBELL && act == 2)
        call = fmaxf(call, .4f * s);
    if (i == KIND_RUSTY) {
        if (act == 1)
            size *= u < .42f ? 1 + .13f * u / .42f : 1 + .13f * clamp(1 - (u - .42f) * 9, 0, 1), call = u < .42f ? 0 : clamp(1.4f - 2 * (u - .42f), 0, 1);
        if (act == 0)
            call = fmaxf(call, s * (.5f + .5f * sinf(t * 11)));
        high = act == 2 ? .55f * s : 0;
    }
    if (i == KIND_FIZZ && act == 2)
        flight = .55f * s;
    if (i == KIND_SLEET && act == 2)
        flight = s * (.6f + .4f * sinf(t * 6));
    if (i == KIND_SLEET && act == 0)
        call = fmaxf(call, u < .3f);
    drakeCoat(postCoat(i));
    bellwingGrown(true);
    // Ivi has asked the front two to sit. Otherwise Fizz and
    // Bluebell spread their wings right across the back row.
    if (still && (i == KIND_BLUEBELL || i == KIND_FIZZ))
        restingDrake((V){k->x, y, k->z}, turn, t * .8f + 4 * i, size, call, 0);
    else
        drake((V){k->x, y + high, k->z}, turn, t * .8f + 4 * i, size, flight, call, -1);
    bellwingGrown(cinderGrown(p));
    drakeCoat(NULL);
    contact(p->area, k->x, k->z, 1.3f, 1.1f, 140);
    if (!still && dist(k->x - eye.x, k->z - eye.z) < 26) {
        if (i == KIND_PARCEL)
            parcelDoes(&d, act, u, s);
        else if (i == KIND_NAN)
            nanDoes(&d, act, u, s, t);
        else if (i == KIND_BLUEBELL)
            bluebellDoes(&d, act, u, s, t);
        else if (i == KIND_RUSTY)
            rustyDoes(&d, act, u, s);
        else if (i == KIND_FIZZ)
            fizzDoes(&d, act, u, s, t);
        else
            sleetDoes(&d, act, u, s);
    }
    stats.actors++;
}
void kindMinder(const Game *g, float t) { // Bluebell, who can't leave the eggs
    someKind(g, KIND_BLUEBELL, kindSpots + KIND_BLUEBELL, false, t);
}
void kindScene(const Game *g, float t) {
    const Save *p = &g->p;
    if (!(p->kinds & KINDS_ASKED) || p->area == WARM_ROCK || p->area == HOP_HILL)
        return;
    for (int i = 0; i < KIND_COUNT; i++) {
        const KindSpot *k = kindSpots + i;
        if (kindPlace(p, i) == p->area && dist(k->x - eye.x, k->z - eye.z) < 48 && inView(k->x, k->z, 3))
            someKind(g, i, k, false, t);
    }
}
static void inPaint(V m, const Color *coat) { // Ivi only had the six brushes
#define AT(dx, dy, dz) ((V){m.x + (dx), m.y + (dy), m.z - (dz)})
    for (int s = -1; s <= 1; s += 2) {
        both(AT(.03f * s, .15f, 0), AT(.15f * s, .2f, 0), AT(.13f * s, .07f, 0), AT(.04f * s, .06f, 0), coat[1], coat[1]); // A wing
        both(AT(.012f * s, .27f, .014f), AT(.05f * s, .33f, .014f), AT(.045f * s, .27f, .014f), AT(.03f * s, .24f, .014f), 0xe9dcb8, 0xe9dcb8); // And a horn
        box3(m.x + .03f * s, m.y - .02f, m.z - .014f, .018f, .06f, .006f, coat[0]);
        ball(AT(.022f * s, .235f, .05f), .009f, 0x2a2333);
    }
    limb(AT(0, .02f, .014f), AT(0, .2f, .014f), .055f, .03f, 6, coat[0]);
    ball(AT(0, .23f, .014f), .042f, coat[0]);
#undef AT
}
void kindRowScene(const Game *g, float t) { // Everybody only has to keep still
    const Save *p = &g->p;
    if (!kindSiteOpen(p, KIND_PICTURE))
        return;
    const V e = {0, 0, -5.4f};
    for (int s = -1; s <= 1; s += 2)
        limb((V){e.x + .5f * s, 0, e.z + .06f}, (V){e.x + .1f * s, 1.95f, e.z + .1f}, .04f, .035f, 5, EASELY);
    limb((V){e.x, 0, e.z + .62f}, (V){e.x, 1.85f, e.z}, .04f, .035f, 5, EASELY);
    box3(e.x, .72f, e.z - .06f, .62f, .06f, .08f, EASELY);
    box3(e.x, .78f, e.z - .02f, .56f, .86f, .03f, PAGEY);
    for (int i = 0; i < KIND_COUNT; i++) // So far
        inPaint((V){e.x + .35f - .35f * (i % 3), i < 3 ? 1.32f : .92f, e.z - .064f}, postCoat(i));
    if (kindsGather(p) || g->kinds.stay) { // You can only see a hat
        const float bob = .03f * sinf(t * 2.1f);
        limb((V){e.x + .1f, 1.6f + bob, e.z + .34f}, (V){e.x + .1f, 1.64f + bob, e.z + .34f}, .42f, .4f, 12, 0xe8c26c);
        limb((V){e.x + .1f, 1.64f + bob, e.z + .34f}, (V){e.x + .1f, 1.86f + bob, e.z + .34f}, .24f, .18f, 10, 0xe8c26c);
        for (int k = 0; k < 6; k++)
            ball((V){e.x + .1f + .25f * sinf(k * 1.05f), 1.69f + bob, e.z + .34f + .25f * cosf(k * 1.05f)}, .055f, k % 2 ? 0xf58aa4 : 0xffffff);
        for (int s = -1; s <= 1; s += 2)
            box3(e.x + .1f + .12f * s, 0, e.z + .4f, .07f, .16f, .13f, 0x6e4a34);
    }
    if (!kindRowUp(g))
        return;
    const int f = g->kinds.flash;
    for (int i = 0; i < KIND_COUNT; i++) {
        KindSpot k = kindRow[i];
        k.yaw = PI + .16f * k.x / 4;
        someKind(g, i, &k, true, t * (i == KIND_RUSTY ? 1.4f : 1));
    }
    if (f && f < PICTURE_TICKS - 40) { // Rusty
        const float v = clamp((PICTURE_TICKS - 40 - f) / 160.f, 0, 1);
        for (int k = 0; k < 30; k++) {
            const float a = (bit(k) - .5f) * 2.8f, far = (1 + 5 * bit(k + 40)) * (1 - (1 - v) * (1 - v)), y = 2 + 2.6f * bit(k + 80) * v - 4.2f * v * v;
            leafOff((V){1.6f + far * sinf(a), fmaxf(y, .05f), 2.8f - .6f * far * cosf(a)}, 9 * v * (y > .05f) + k, .17f, k);
        }
    }
    if (!f || f < PICTURE_TICKS - 200) // On the end of Nan's nose
        leafOff((V){-1.4f, 2.02f, 2.36f}, .8f, .16f, 2);
}
static int sitting(const Game *g) { // Who has your attention
    if (g->page == WATCH_PAGE)
        return g->kinds.who;
    return g->page == TALK && g->dialog >= KIND_SIT && g->dialog < KIND_HOME ? g->dialog - KIND_SIT : g->page == TALK && g->dialog >= KIND_HOME && g->dialog < KIND_PICTURE ? KIND_RUSTY + g->dialog - KIND_HOME : -1;
}
bool kindCamera(const Game *g) {
    if (g->page == TALK && g->dialog == KIND_PICTURE) {
        const bool row = kindRowUp(g);
        eye = row ? (V){.4f, 2.5f, -7.6f} : (V){-.6f, 1.9f, -8};
        yaw = row ? -.03f : .08f;
        pitch = row ? .27f : .3f;
        return true;
    }
    const int i = sitting(g);
    if (i < 0)
        return false;
    const bool bath = g->p.area == WARM_ROCK && i > KIND_BLUEBELL;
    const float x0 = bath ? warmDragons[i].x : kindSpots[i].x;
    const float z0 = bath ? warmDragons[i].z : kindSpots[i].z;
    const float ground = surface(g->p.area, x0, z0);
    const float viewing = bath ? PI + batherFacing(i) : atan2f(x0 - g->p.x, z0 - g->p.z);
    const float far = bath ? 4.3f : g->page == WATCH_PAGE ? 5.4f : 4.9f;
    for (int n = 0; n < 12; n++) {
        const float a = viewing + (n % 2 ? -1 : 1) * (.3f + .26f * (n / 2)), x = x0 - far * sinf(a), z = z0 - far * cosf(a);
        // During a bath portrait the walking companions stay out of
        // frame. Don't swing the camera round as Cinder catches up.
        bool shut = surface(g->p.area, x, z) > ground + .8f ||
                    (!bath && g->p.area == WARM_ROCK && dist(x - g->hill.x, z - g->hill.z) < 2.6f);
        for (int k = 0; k < 8 && !shut; k++) {
            const float u = x + k * .085f * (x0 - x), v = z + k * .085f * (z0 - z);
            // Boots cannot enter a pool. A line of sight clears the rim.
            shut = bath ? cameraBlocked(WARM_ROCK, u, v, 2.2f - .165f * k) : solid(g->p.area, u, v, .22f);
        }
        if (shut && n < 11)
            continue;
        eye = (V){x, ground + 2.2f, z};
        yaw = a;
        // In the bath they are up to their necks in water. Leave
        // space for two lines of conversation under the whole snout.
        pitch = bath ? .458f : .22f;
        return true;
    }
    return false;
}
void watchPanel(const Game *g) {
    const KindTrip *w = &g->kinds;
    const int i = w->who, noted = kindNoted(&g->p, i);
    panel(16, 12, 196, 46);
    label(32, 20, 1, GOLD, "%s", kindNames[i]);
    panel(16, 318, 608, 106);
    for (int k = 0; k < KIND_NOTES; k++) {
        const bool have = noted >> k & 1;
        icon(30, 326 + 31 * k, 22, have ? I_BOOK : I_SPARK, have ? TEAL : MUTED);
        label(64, 328 + 31 * k, 0, have ? CREAM : MUTED, "%s", have ? kindNotes[i][k].note : kindNotes[i][k].clue);
    }
    panel(16, 430, 608, 42);
    label(-320, 442, 0, w->wrote ? TEAL : GOLD, "%s", w->wrote ? "Got it! That's going in the book." : w->wrong ? kindAct(g->poseTime + 97 * i) < 0 ? "Only sitting. Nicely, though. Keep watching." : "You've got that one. It's good, though, isn't it?" : "Sit very still.       A   Write it down     B   Later");
}
