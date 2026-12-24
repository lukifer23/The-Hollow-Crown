#include <stdlib.h>
#include <string.h>
#include "thicket.h"
#include "joinery.h"

// Stellum, Claude, Sasha and Andarna. Nobody else in the game is made out of
// these pieces, because nobody else is anything like them.
enum { MACAW = 0x1f86d8, MACAWDEEP = 0x155fae, MACAWGOLD = 0xffb91f, MACAWLIT = 0xffd252, BROW = 0x67b84c, BIB = 0x1d2430, BEAK = 0x23222c, CHEEK = 0xfbf6ee,
       CREAMFUR = 0xfbeeda, CREAMSHADE = 0xeed6b8, FLAME = 0xe8955a, FLAMELIT = 0xf4b98a, FLAMEDEEP = 0xcf7840, CATBLUE = 0x4fa5ee, PINKNOSE = 0xee8f8a,
       FAWN = 0xd2b088, GRIZZLE = 0x8b7a70, OATMEAL = 0xf4e7d0, MASKBLACK = 0x3b3138, COLLAR = 0xd2453a, TONGUE = 0xf0848e,
       SUNYELLOW = 0xf6c93c, SUNPALE = 0xffe9a4, SUNDEEP = 0xdf9f2c, DRAGONBLUE = 0x3a8bd0, DRAGONSKY = 0x7cc4ee, JET = 0x17151f };

// Every whisker when you're close, and rather fewer from across the room.
static float detail = 1;
static void lookedAt(V at, float size) {
    float d = dist(at.x - eye.x, at.z - eye.z) / size;
    detail = d < 3.6f ? 1 : d < 6.5f ? .72f : .5f;
}
static int sides(int n) {
    int k = (int)(n * detail + .5f);
    return k < 3 ? 3 : k;
}
static void bit(const Stand *q, V a, V b, float r, float s, int n, Color c) {
    part(q, a, b, r, s, sides(n), c);
}
// A round thing that needn't be a ball. Two colors, and a line to change at.
typedef struct {
    V axis;
    float cut;
    Color a, b;
} Coat2;
static Coat2 plain(Color c) {
    return (Coat2){{0, 1, 0}, -2, c, c};
}
static void orb(const Stand *q, V c, V r, float pitch, Coat2 k, int n) {
    enum { MOST = 6 };
    const int RINGS = detail < .6f ? 4 : detail < 1 ? 5 : MOST;
    n = sides(n);
    const float sp = sinf(pitch), cp = cosf(pitch);
    V last[13], now[13], unitLast[13], unitNow[13];
    if (n > 12)
        n = 12;
    for (int i = 0; i <= RINGS; i++) {
        float a = -PI / 2 + PI * i / RINGS, y = sinf(a), w = cosf(a);
        for (int j = 0; j <= n; j++) {
            float b = 2 * PI * (j % n) / n;
            V u = {w * sinf(b), y, w * cosf(b)}, p = {u.x * r.x, u.y * r.y, u.z * r.z};
            unitNow[j] = u;
            now[j] = in(q, c.x + p.x, c.y + p.y * cp - p.z * sp, c.z + p.y * sp + p.z * cp);
        }
        for (int j = 0; i && j < n; j++) {
            V m = {(unitLast[j].x + unitNow[j].x + unitLast[j + 1].x + unitNow[j + 1].x) * .25f, (unitLast[j].y + unitNow[j].y) * .5f,
                   (unitLast[j].z + unitNow[j].z + unitLast[j + 1].z + unitNow[j + 1].z) * .25f};
            float side = m.x * k.axis.x + m.y * k.axis.y + m.z * k.axis.z;
            Color col = shade(side > k.cut ? k.a : k.b, .92f + .17f * m.y * q->h + .06f * m.x);
            if (i > 1)
                tri(last[j], last[j + 1], now[j + 1], col);
            if (i < RINGS)
                tri(last[j], now[j + 1], now[j], col);
        }
        memcpy(last, now, sizeof last);
        memcpy(unitLast, unitNow, sizeof last);
    }
}
static Stand turned(const Stand *q, V at, float yaw_) {
    Stand h = *q;
    h.o = in(q, at.x, at.y, at.z);
    float s = sinf(yaw_), c = cosf(yaw_);
    h.s = q->s * c + q->c * s, h.c = q->c * c - q->s * s;
    return h;
}
static void lock(const Stand *q, V a, V b, float r, Color c) { // Of hair
    bit(q, a, b, r, r * .12f, 4, c);
}
static float blink(float t, float every, float slow) { // 0 open, 1 shut
    float u = fmodf(t, every);
    return u < slow ? sinf(u / slow * PI) : 0;
}

// Stellum. Blue on top, gold underneath, a white face with little black lines
// on it, and a beak that could open a tin.
static void macawWing(const Stand *q, int k, float up, float fan) {
    // From the shoulder out: three bones, and feathers behind them. Blue on
    // top and gold below, a finger's width apart.
    V bone[4] = {{.07f * k, .27f, .0f}};
    for (int i = 1; i < 4; i++) {
        float a = up * (1.05f - .25f * i);
        bone[i] = (V){bone[i - 1].x + k * .17f * fan * cosf(a), bone[i - 1].y + .17f * sinf(a), bone[i - 1].z + (i == 1 ? .05f : -.045f) * fan};
    }
    for (int i = 0; i < 3; i++)
        bit(q, bone[i], bone[i + 1], .034f - .008f * i, .028f - .008f * i, 5, i ? MACAW : 0x3aa0ea);
    for (int i = 0; i < 9; i++) {
        float u = i / 3.f;
        int j = i / 3;
        float f = u - j;
        V root = {bone[j].x + (bone[j + 1].x - bone[j].x) * f, bone[j].y + (bone[j + 1].y - bone[j].y) * f, bone[j].z + (bone[j + 1].z - bone[j].z) * f};
        float g = (i + 1) / 3.f;
        int m = g >= 3 ? 2 : (int)g;
        f = g - m;
        V next = {bone[m].x + (bone[m + 1].x - bone[m].x) * f, bone[m].y + (bone[m + 1].y - bone[m].y) * f, bone[m].z + (bone[m + 1].z - bone[m].z) * f};
        float len = .19f + .013f * i, out = k * .02f * i;
        V tip = {(root.x + next.x) * .5f + out, (root.y + next.y) * .5f - .075f, root.z - len};
        Color top = i > 5 ? MACAWDEEP : i % 2 ? MACAW : 0x2a92e2;
        V a = in(q, root.x, root.y + .012f, root.z), b = in(q, next.x, next.y + .012f, next.z), c = in(q, tip.x + .035f * k, tip.y + .01f, tip.z), d = in(q, tip.x - .035f * k, tip.y + .01f, tip.z + .01f);
        quad(a, b, c, d, top);
        a = in(q, root.x, root.y - .012f, root.z), b = in(q, next.x, next.y - .012f, next.z), c = in(q, tip.x + .032f * k, tip.y - .008f, tip.z + .004f), d = in(q, tip.x - .032f * k, tip.y - .008f, tip.z + .014f);
        quad(a, b, c, d, i % 2 ? MACAWGOLD : 0xf0a71a);
    }
}
void macaw(V at, float turn, float t, int mood, float flying, float size, bool hang) {
    lookedAt(at, size);
    Stand q = {at, sinf(turn), cosf(turn), size, hang ? -1 : 1};
    float air = flying > 0 ? 1 : 0, beat = sinf(t * 21);
    float bob = mood == DANCE ? fabsf(sinf(t * 5.2f)) : mood == TALKING ? .35f * fabsf(sinf(t * 7)) : 0, sway = mood == DANCE ? sinf(t * 5.2f) : 0;
    float breath = .006f * sinf(t * 2.1f), lean = air ? .95f : -.13f;
    if (mood == DANCE)
        q.o.x += .035f * sway * q.c * size, q.o.z -= .035f * sway * q.s * size;
    float drop = -.035f * bob;
    // Feet. Two toes in front, two behind, like the rest of the family.
    for (int k = -1; k <= 1; k += 2) {
        float lift = !air && mood == DANCE ? .05f * fmaxf(0, k * sway) : 0;
        if (air) {
            bit(&q, (V){.035f * k, .12f, -.08f}, (V){.04f * k, .08f, -.17f}, .017f, .013f, 5, 0x5d5a63);
            continue;
        }
        if (mood == NIBBLING && k > 0) { // Everybody knows that food tastes better held in one foot
            bit(&q, (V){.05f, .1f, .05f}, (V){.045f, .22f, .15f}, .019f, .015f, 5, 0x5d5a63);
            float bite = .012f * sinf(t * 9);
            for (int i = 0; i < 3; i++)
                bit(&q, (V){.045f, .22f, .15f}, (V){.02f + .025f * i, .262f + bite, .175f}, .011f, .006f, 4, 0x5d5a63);
            orb(&q, (V){.03f, .275f + bite, .19f}, (V){.026f, .034f, .026f}, .2f, plain(0xa8683a), 7);
            continue;
        }
        if (mood == STRETCH && k < 0) {
            bit(&q, (V){-.05f, .09f, -.02f}, (V){-.11f, .02f, -.17f}, .02f, .013f, 5, 0x5d5a63);
            continue;
        }
        V heel = {.042f * k, .025f + lift, 0};
        bit(&q, (V){.045f * k, .11f + drop, .01f}, heel, .024f, .016f, 5, k > 0 ? 0x5d5a63 : 0x55525c);
        for (int i = 0; i < 4; i++) {
            float z = i < 2 ? .06f : -.045f, x = .042f * k + (i % 2 ? .02f : -.02f);
            bit(&q, heel, (V){x, .012f + lift, z * .7f}, .012f, .01f, 4, 0x5d5a63);
            bit(&q, (V){x, .012f + lift, z * .7f}, (V){x, -.018f + lift, z}, .009f, .002f, 4, 0x2f2d36);
        }
    }
    // Body: one line down each side, blue behind and gold in front
    V hip = {0, .17f + drop, air ? -.02f : 0};
    orb(&q, (V){hip.x, hip.y + breath, hip.z}, (V){.098f, .155f, .1f}, lean, (Coat2){{0, air ? -.35f : .1f, 1}, -.02f, MACAWGOLD, MACAW}, 11);
    orb(&q, (V){0, .285f + drop - (air ? .06f : 0), .03f + (air ? .1f : 0)}, (V){.082f, .1f, .084f}, lean * .6f, (Coat2){{0, air ? -.35f : 0, 1}, -.1f, MACAWLIT, MACAW}, 11);
    if (!air)
        for (int k = -1; k <= 1; k += 2) // Fluffy trousers
            orb(&q, (V){.045f * k, .1f + drop, .02f}, (V){.044f, .055f, .046f}, 0, plain(MACAWGOLD), 7);
    // Tail. It's longer than the rest of the bird, and it steers.
    float tilt = air ? .1f : mood == DANCE ? .08f * sway : .025f * sinf(t * 1.1f);
    for (int i = 0; i < 5; i++) {
        float side = (i - 2) * .021f, len = .5f - .05f * abs(i - 2);
        V root = {side * .6f, .09f + drop, -.07f}, tip = air ? (V){side * 2.4f, .1f + .03f * beat, -.1f - len} : (V){side * 1.7f + tilt, .06f - len * .86f, -.14f - .3f * len};
        bit(&q, root, tip, .026f, .009f, 4, i == 2 ? 0x2a92e2 : i % 2 ? MACAW : MACAWDEEP);
        root.z += air ? 0 : .017f, tip.z += air ? 0 : .014f, root.y -= air ? .017f : 0, tip.y -= air ? .012f : 0;
        bit(&q, root, (V){tip.x, tip.y + .03f, tip.z}, .02f, .006f, 4, 0xf0a71a);
    }
    // Wings
    for (int k = -1; k <= 1; k += 2) {
        if (air) {
            macawWing(&q, k, .75f * beat, 1);
            continue;
        }
        if (mood == STRETCH && k < 0) {
            macawWing(&q, k, .12f + .05f * sinf(t * 2), .95f);
            continue;
        }
        float ruffle = mood == PREEN && k > 0 ? .015f * sinf(t * 11) : 0;
        orb(&q, (V){.09f * k + ruffle, .245f + drop, -.012f}, (V){.032f, .085f, .072f}, -.2f, plain(0x3aa0ea), 8);
        for (int i = 0; i < 4; i++)
            bit(&q, (V){(.1f - .012f * i) * k + ruffle, .24f - .03f * i + drop, -.012f - .017f * i}, (V){(.066f - .012f * i) * k, .02f - .032f * i + drop, -.095f - .02f * i}, .036f, .01f, 5, i % 2 ? MACAWDEEP : MACAW);
    }
    // Head
    float look = mood == PREEN ? 2.3f + .1f * sinf(t * 11) : mood == TALKING ? .25f * sinf(t * 3.1f) : mood == SIT ? .75f * sinf(floorf(t * .6f) * 2.4f) : mood == NIBBLING ? .1f : .2f * sinf(t * 2);
    if (air)
        look = 0;
    Stand h = turned(&q, (V){0, .4f + drop - (air ? .115f : mood == PREEN ? .035f : 0), .04f + (air ? .17f : 0)}, look);
    float gape = mood == TALKING ? .5f + .5f * sinf(t * 16) : mood == NIBBLING ? .3f + .3f * sinf(t * 9) : 0;
    orb(&h, (V){0, 0, 0}, (V){.073f, .078f, .082f}, 0, (Coat2){{0, 1, -.55f}, -.32f, MACAW, MACAWGOLD}, 11);
    orb(&h, (V){0, .042f, .042f}, (V){.052f, .036f, .04f}, .5f, plain(BROW), 8);
    orb(&h, (V){0, -.066f, .038f}, (V){.046f, .03f, .036f}, .3f, plain(BIB), 8);
    for (int k = -1; k <= 1; k += 2) {
        orb(&h, (V){.046f * k, -.006f, .036f}, (V){.032f, .043f, .045f}, 0, plain(CHEEK), 9);
        for (int i = 0; i < 3; i++) // Whiskery little lines. Every macaw's are different
            bit(&h, (V){.0785f * k, -.024f + .003f * i, .012f + .018f * i}, (V){.0765f * k, -.008f - .004f * i, .02f + .02f * i}, .003f, .002f, 3, BIB);
        float lid = blink(t + 1, 3.7f, .16f);
        bit(&h, (V){.072f * k, .014f, .034f}, (V){.081f * k, .014f, .035f}, .017f, .015f, 9, lid > .5f ? 0xe8ddd2 : 0xf8e27a);
        if (lid < .5f)
            bit(&h, (V){.08f * k, .014f, .035f}, (V){.084f * k, .014f, .0355f}, .0085f + .002f * sinf(t * 4), .007f, 7, JET);
    }
    bit(&h, (V){0, .008f, .06f}, (V){0, .006f, .108f}, .037f, .032f, 8, BEAK);
    bit(&h, (V){0, .006f, .108f}, (V){0, -.03f, .135f}, .032f, .02f, 8, 0x2c2b37);
    bit(&h, (V){0, -.03f, .135f}, (V){0, -.068f, .127f}, .022f, .003f, 7, BEAK);
    bit(&h, (V){0, -.034f - .012f * gape, .058f}, (V){0, -.05f - .03f * gape, .1f}, .03f, .014f, 7, 0x1b1a23);
    if (gape > .2f)
        bit(&h, (V){0, -.03f, .07f}, (V){0, -.034f - .012f * gape, .105f}, .013f, .008f, 5, 0x4a3a42);
}

// Claude. Flame point, long haired, and as flat in the face as a plate. The
// nose is up between the eyes. He's seen everything, and he's not surprised.
static void catHead(const Stand *q, V at, float look, float t, float shut, float nod) {
    Stand h = turned(q, at, look);
    h.o.y += .012f * nod * q->k;
    float ear = .012f * sinf(t * 1.7f) * (fmodf(t, 5) < 1);
    // The ruff goes on first, because it's behind everything.
    for (int i = 0; i < 15; i++) {
        float a = i * 2 * PI / 15 + .1f;
        lock(&h, (V){.1f * sinf(a), -.045f + .085f * cosf(a), -.02f}, (V){.215f * sinf(a), -.07f + .19f * cosf(a) - .03f, -.035f + .02f * (i % 2)}, .062f, i % 3 ? CREAMFUR : 0xfff8ec);
    }
    orb(&h, (V){0, 0, 0}, (V){.158f, .132f, .108f}, 0, plain(CREAMFUR), 12);
    for (int k = -1; k <= 1; k += 2) { // Cheeks like two buns
        orb(&h, (V){.098f * k, -.038f, .028f}, (V){.074f, .07f, .072f}, 0, plain(CREAMFUR), 9);
        // Small ears, a long way apart, with a good deal of hair in them
        bit(&h, (V){.104f * k, .082f, -.012f}, (V){.136f * k + ear * k, .168f, -.006f}, .05f, .012f, 6, FLAME);
        bit(&h, (V){.107f * k, .09f, .014f}, (V){.132f * k + ear * k, .15f, .014f}, .028f, .007f, 5, 0xf7c9b4);
        lock(&h, (V){.09f * k, .09f, .022f}, (V){.112f * k, .15f, .032f}, .016f, 0xfff8ec);
    }
    // The mask: warm orange, and completely flat
    orb(&h, (V){0, .006f, .068f}, (V){.108f, .088f, .046f}, 0, plain(FLAMELIT), 12);
    orb(&h, (V){0, .056f, .07f}, (V){.05f, .036f, .036f}, 0, plain(FLAME), 8); // A smudge on the forehead
    for (int k = -1; k <= 1; k += 2) {
        orb(&h, (V){.03f * k, -.042f, .098f}, (V){.037f, .027f, .024f}, 0, plain(0xfbd9b8), 8); // Pads
        V e = {.056f * k, .009f, .1f};
        bit(&h, e, (V){e.x + .003f * k, e.y, e.z + .009f}, .0375f, .036f, 11, FLAMEDEEP);
        bit(&h, (V){e.x, e.y, e.z + .008f}, (V){e.x + .004f * k, e.y, e.z + .017f}, .033f, .029f, 11, CATBLUE);
        bit(&h, (V){e.x + .003f * k, e.y, e.z + .015f}, (V){e.x + .003f * k, e.y, e.z + .021f}, .015f, .0135f, 9, JET);
        bit(&h, (V){e.x - .01f, e.y + .013f, e.z + .02f}, (V){e.x - .01f, e.y + .013f, e.z + .024f}, .007f, .006f, 5, 0xffffff);
        // Lids. The top ones are always a little way down.
        float down = .32f + .68f * shut;
        orb(&h, (V){e.x, e.y + .036f * (1 - down) + .004f, e.z + .008f}, (V){.0395f, .0375f * down, .0185f + .017f * shut}, 0, plain(FLAME), 8);
        for (int i = 0; i < 3; i++)
            bit(&h, (V){.045f * k, -.045f + .008f * i, .112f}, (V){(.2f + .01f * i) * k, -.07f + .035f * i, .085f}, .0028f, .0012f, 3, 0xffffff);
        bit(&h, (V){0, -.056f, .121f}, (V){.027f * k, -.0635f, .114f}, .0042f, .003f, 4, 0x9a5a48); // Not cross. It just goes that way
    }
    bit(&h, (V){0, .003f, .11f}, (V){0, .001f, .126f}, .0155f, .0115f, 7, PINKNOSE);
    bit(&h, (V){0, -.01f, .121f}, (V){0, -.056f, .122f}, .0038f, .0038f, 4, 0xa9654e);
    bit(&h, (V){0, .02f, .108f}, (V){0, .035f, .103f}, .005f, .004f, 4, FLAMEDEEP);
    bit(&h, (V){0, -.082f, .076f}, (V){0, -.1f, .085f}, .034f, .014f, 7, CREAMFUR); // There's the chin
}
static void plume(const Stand *q, V root, V mid, V tip, float t) {
    V was = root;
    for (int i = 1; i <= 6; i++) {
        float u = i / 6.f, v = 1 - u;
        V to = {v * v * root.x + 2 * u * v * mid.x + u * u * tip.x, v * v * root.y + 2 * u * v * mid.y + u * u * tip.y, v * v * root.z + 2 * u * v * mid.z + u * u * tip.z};
        to.x += .03f * u * sinf(t * 1.2f - i * .5f);
        float r = .052f + .035f * sinf(u * PI);
        bit(q, was, to, i == 1 ? .045f : .052f + .035f * sinf((u - 1 / 6.f) * PI), r, 7, i < 2 ? FLAMELIT : i % 2 ? FLAME : 0xeea45f);
        was = to;
    }
    bit(q, was, (V){was.x + (tip.x - mid.x) * .25f, was.y + (tip.y - mid.y) * .25f, was.z + (tip.z - mid.z) * .25f}, .052f, .006f, 7, FLAMELIT);
}
void flatCat(V at, float turn, float t, int mood, float step, float size) {
    lookedAt(at, size);
    Stand q = {at, sinf(turn), cosf(turn), size, 1};
    float breath = .008f * sinf(t * 1.6f), slow = blink(t, 6.3f, 1.5f);
    if (mood == FLOP) { // On one side, with everything pointing the same way
        orb(&q, (V){0, .13f + breath, -.05f}, (V){.2f, .14f, .3f}, 0, (Coat2){{1, .4f, 0}, .5f, 0xfff8ec, CREAMFUR}, 12);
        for (int i = 0; i < 12; i++) {
            float z = -.3f + .05f * i, w = sqrtf(fmaxf(0, 1 - (z + .05f) * (z + .05f) / .09f));
            lock(&q, (V){.15f * w, .12f, z}, (V){.27f * w, .035f, z - .02f}, .05f, i % 2 ? 0xfff8ec : CREAMFUR);
            lock(&q, (V){-.15f * w, .1f, z}, (V){-.25f * w, .012f, z - .02f}, .05f, CREAMSHADE);
        }
        for (int i = 0; i < 4; i++) {
            float z = i < 2 ? .13f + .07f * (i % 2) : -.26f - .07f * (i % 2), paddle = .02f * sinf(t * 2.2f + i * 1.9f);
            bit(&q, (V){.12f, .1f + .05f * (i % 2), z}, (V){.29f, .08f + .06f * (i % 2) + paddle, z + (i < 2 ? .06f : -.03f)}, .055f, .04f, 7, CREAMFUR);
            orb(&q, (V){.315f, .08f + .06f * (i % 2) + paddle, z + (i < 2 ? .07f : -.035f)}, (V){.042f, .036f, .042f}, 0, plain(FLAME), 7);
        }
        catHead(&q, (V){.05f, .16f, .31f}, .5f + .1f * sinf(t * .7f), t, fmaxf(slow, .55f + .4f * sinf(t * .8f)), 0);
        plume(&q, (V){-.02f, .1f, -.32f}, (V){-.12f, .07f, -.58f}, (V){.2f + .06f * sinf(t * 1.7f), .07f, -.68f}, t);
        return;
    }
    if (mood == WALKING_CAT) {
        float high = .2f, roll = .012f * sinf(step * 2);
        for (int i = 0; i < 4; i++) {
            float k = i % 2 ? 1 : -1, z = i < 2 ? .15f : -.17f, ph = step + (i == 0 || i == 3 ? 0 : PI), sw = .085f * sinf(ph), up = .035f * fmaxf(0, cosf(ph));
            bit(&q, (V){.085f * k, high, z}, (V){.085f * k, .06f + up, z + sw * .7f}, .075f, .046f, 7, CREAMFUR); // Trousers
            bit(&q, (V){.085f * k, .08f + up, z + sw * .7f}, (V){.085f * k, .03f + up, z + sw}, .044f, .038f, 6, FLAMELIT);
            orb(&q, (V){.085f * k, .026f + up, z + sw + .02f}, (V){.043f, .028f, .052f}, 0, plain(FLAME), 7);
        }
        orb(&q, (V){roll, .275f, -.02f}, (V){.17f, .145f, .27f}, 0, (Coat2){{0, 1, 0}, -.45f, CREAMFUR, CREAMSHADE}, 12);
        for (int i = 0; i < 16; i++) { // A skirt. It swings
            float k = i % 2 ? 1 : -1, z = -.23f + .06f * (i / 2);
            lock(&q, (V){.12f * k + roll, .23f, z}, (V){(.17f + .012f * sinf(step * 2 + i)) * k + roll, .085f, z - .025f}, .06f, i / 2 % 2 ? 0xfff8ec : CREAMFUR);
        }
        catHead(&q, (V){roll, .39f, .27f}, .06f * sinf(step), t, slow, sinf(step * 2));
        plume(&q, (V){0, .3f, -.25f}, (V){0, .4f, -.46f}, (V){.03f * sinf(step), .74f, -.4f}, t);
        return;
    }
    if (mood == WASH) { // Sitting up, with one paw to see to
        float lick = sinf(t * 5);
        orb(&q, (V){0, .16f, -.07f}, (V){.2f, .17f, .21f}, 0, plain(CREAMFUR), 12);
        orb(&q, (V){0, .31f, .02f}, (V){.145f, .2f, .14f}, -.15f, (Coat2){{0, .1f, 1}, .3f, 0xfff8ec, CREAMFUR}, 11);
        for (int i = 0; i < 12; i++) {
            float a = i * 2 * PI / 12;
            lock(&q, (V){.15f * sinf(a), .12f, -.06f + .16f * cosf(a)}, (V){.24f * sinf(a), .01f, -.06f + .25f * cosf(a)}, .062f, i % 2 ? 0xfff8ec : CREAMFUR);
        }
        for (int i = 0; i < 6; i++)
            lock(&q, (V){-.075f + .03f * i, .36f - .02f * (i % 2), .12f}, (V){-.08f + .032f * i, .2f, .19f}, .045f, 0xfffaf0);
        bit(&q, (V){-.06f, .25f, .11f}, (V){-.065f, .05f, .16f}, .05f, .038f, 7, CREAMFUR);
        orb(&q, (V){-.065f, .03f, .18f}, (V){.043f, .03f, .052f}, 0, plain(FLAME), 7);
        bit(&q, (V){.07f, .28f, .11f}, (V){.1f, .33f + .02f * lick, .24f}, .048f, .036f, 7, CREAMFUR);
        orb(&q, (V){.09f, .37f + .022f * lick, .26f}, (V){.04f, .046f, .036f}, .4f, plain(FLAME), 7);
        catHead(&q, (V){0, .53f, .06f}, .22f, t, .75f, 1.5f * lick);
        plume(&q, (V){-.02f, .06f, -.24f}, (V){-.34f, .05f, -.25f}, (V){-.3f, .05f, .12f}, t);
        return;
    }
    // A loaf. The best shape there is.
    float press = mood == KNEAD ? sinf(t * 4.2f) : 0;
    orb(&q, (V){0, .15f + breath, -.04f}, (V){.21f, .155f + breath, .28f}, 0, (Coat2){{0, 1, 0}, .8f, 0xfff8ec, CREAMFUR}, 12);
    for (int i = 0; i < 20; i++) { // Fluff to the floor
        float a = i * 2 * PI / 20 + .15f;
        lock(&q, (V){.17f * sinf(a), .13f, -.04f + .23f * cosf(a)}, (V){.255f * sinf(a), .008f, -.04f + .33f * cosf(a)}, .068f, i % 3 == 0 ? 0xfff8ec : i % 3 == 1 ? CREAMFUR : CREAMSHADE);
    }
    for (int k = -1; k <= 1; k += 2) {
        float push = mood == KNEAD ? k * press : 0;
        bit(&q, (V){.07f * k, .09f, .2f}, (V){.07f * k, .05f + .012f * push, .275f + .035f * push}, .05f, .042f, 7, FLAMELIT);
        orb(&q, (V){.07f * k, .036f + .012f * fmaxf(0, push), .3f + .035f * push}, (V){.045f, .032f, .05f}, 0, plain(FLAME), 8);
    }
    catHead(&q, (V){0, .285f + breath, .2f}, mood == KNEAD ? .08f * press : .35f * sinf(floorf(t * .22f) * 2.1f), t, mood == KNEAD ? .43f + .42f * sinf(t * 1.3f) : slow, mood == KNEAD ? press : 0);
    plume(&q, (V){.05f, .08f, -.28f}, (V){.4f, .07f, -.36f}, (V){.33f, .07f, .1f}, t);
}

// Sasha. A Caucasian Shepherd, which is a sort of bear that likes you.
static void dogHead(const Stand *q, V at, float look, float nod, float pant, float t, bool ball) {
    Stand h = turned(q, at, look);
    h.o.y += nod * q->k;
    for (int i = 0; i < 14; i++) { // A mane. A lion once asked her where she got it
        float a = i * 2 * PI / 14 + .2f;
        lock(&h, (V){.12f * sinf(a), -.05f + .12f * cosf(a), -.07f}, (V){.25f * sinf(a), -.1f + .23f * cosf(a), -.13f + .02f * (i % 2)}, .09f, i % 3 ? FAWN : i % 2 ? GRIZZLE : OATMEAL);
    }
    orb(&h, (V){0, .01f, 0}, (V){.158f, .14f, .15f}, 0, (Coat2){{0, 1, .1f}, -.2f, FAWN, OATMEAL}, 12);
    for (int k = -1; k <= 1; k += 2) {
        orb(&h, (V){.09f * k, -.045f, .05f}, (V){.082f, .072f, .085f}, 0, plain(0xc7a47c), 9);
        // Ears like two folded gloves
        bit(&h, (V){.105f * k, .12f, -.02f}, (V){.16f * k, .115f, -.005f}, .042f, .036f, 6, GRIZZLE);
        bit(&h, (V){.16f * k, .115f, -.005f}, (V){.178f * k, .035f, .035f}, .038f, .016f, 6, MASKBLACK);
        bit(&h, (V){.062f * k, .035f, .128f}, (V){.064f * k, .035f, .144f}, .021f, .018f, 8, 0x6b3f22);
        bit(&h, (V){.064f * k, .035f, .142f}, (V){.064f * k, .035f, .149f}, .0125f, .011f, 7, JET);
        bit(&h, (V){.058f * k, .042f, .148f}, (V){.058f * k, .042f, .152f}, .005f, .004f, 4, 0xffffff);
        float lid = blink(t + .5f, 4.4f, .2f);
        orb(&h, (V){.063f * k, .058f - .02f * lid, .132f}, (V){.028f, .01f + .016f * lid, .018f}, 0, plain(0xb8946c), 6);
    }
    orb(&h, (V){0, .075f, .1f}, (V){.03f, .04f, .04f}, .4f, plain(OATMEAL), 6); // A blaze
    orb(&h, (V){0, -.03f, .16f}, (V){.078f, .062f, .098f}, 0, (Coat2){{0, 1, 0}, -.55f, MASKBLACK, 0x2c242b}, 10);
    orb(&h, (V){0, .002f, .246f}, (V){.034f, .026f, .02f}, 0, plain(JET), 8);
    bit(&h, (V){-.01f, .014f, .262f}, (V){-.01f, .014f, .266f}, .007f, .006f, 4, 0x8f8a99);
    float open = ball ? .5f : pant;
    orb(&h, (V){0, -.088f - .024f * open, .13f}, (V){.056f, .024f, .078f}, .12f * open, plain(0x2c242b), 8);
    if (open > .1f && !ball) {
        bit(&h, (V){0, -.078f - .014f * open, .16f}, (V){0, -.092f - .03f * open, .235f}, .03f, .028f, 7, TONGUE);
        bit(&h, (V){0, -.092f - .03f * open, .235f}, (V){.008f, -.138f - .04f * open, .238f}, .027f, .02f, 7, 0xe5747f);
    }
    if (ball)
        orb(&h, (V){0, -.07f, .225f}, (V){.075f, .075f, .075f}, 0, plain(0xe8483a), 9);
}
static void dogTail(const Stand *q, V root, float wag, float lift, float t) {
    // Up, over, and down one side, like a big feathery question mark
    V was = root;
    for (int i = 1; i <= 6; i++) {
        float a = .5f + i * .52f * lift;
        V to = {was.x + .1f * wag * sinf(i * .5f), was.y + .105f * cosf(a - .9f) * lift - .03f * (1 - lift), was.z - .1f * sinf(1.9f - a * .82f)};
        bit(q, was, to, .055f + .02f * sinf((i - 1) * .5f), .055f + .02f * sinf(i * .5f), 7, i % 2 ? FAWN : 0xdcc09a);
        lock(q, to, (V){to.x + .03f * (i % 2 ? 1 : -1), to.y - .13f, to.z - .03f}, .05f, OATMEAL);
        was = to;
    }
    lock(q, was, (V){was.x + .05f * wag, was.y - .02f, was.z - .13f}, .066f, OATMEAL);
    (void)t;
}
static void shaggy(const Stand *q, float y, float low, float roll) {
    for (int i = 0; i < 18; i++) {
        float k = i % 2 ? 1 : -1, z = -.38f + .09f * (i / 2);
        lock(q, (V){.17f * k + roll, y, z}, (V){(.235f + .01f * sinf(i * 2.3f)) * k + roll, low + .03f * (i / 2 % 2), z - .06f}, .085f, i / 2 % 3 == 0 ? OATMEAL : i / 2 % 3 == 1 ? FAWN : 0xc09c74);
    }
}
void bigDog(V at, float turn, float t, int mood, float step, float pace, float happy, bool ball, float size) {
    lookedAt(at, size);
    Stand q = {at, sinf(turn), cosf(turn), size, 1};
    float breath = .01f * sinf(t * 1.9f), wag = sinf(t * (happy > 0 ? 13 : 3)) * (happy > 0 ? 1 : .25f);
    float pant = happy > 0 || pace > .5f ? .6f + .4f * sinf(t * 11) : 0;
    bool moving = pace > .06f;
    if (!moving && mood == TUMMY) { // Four feet in the air, and no shame at all
        orb(&q, (V){0, .2f + breath, -.03f}, (V){.27f, .19f, .42f}, 0, (Coat2){{0, 1, 0}, .1f, OATMEAL, FAWN}, 12);
        for (int i = 0; i < 12; i++) {
            float a = i * 2 * PI / 12;
            lock(&q, (V){.2f * sinf(a), .12f, -.03f + .32f * cosf(a)}, (V){.34f * sinf(a), .015f, -.03f + .48f * cosf(a)}, .1f, i % 2 ? FAWN : GRIZZLE);
        }
        for (int i = 0; i < 4; i++) {
            float k = i % 2 ? 1 : -1, z = i < 2 ? .2f : -.26f, w = .05f * sinf(t * 5 + i * 1.7f) * (happy > 0 ? 1 : .4f);
            bit(&q, (V){.13f * k, .3f, z}, (V){.17f * k + w, .5f, z + (i < 2 ? .05f : -.05f)}, .085f, .062f, 7, OATMEAL);
            bit(&q, (V){.17f * k + w, .5f, z + (i < 2 ? .05f : -.05f)}, (V){.15f * k + w * 1.4f, .56f, z + (i < 2 ? .13f : .02f)}, .062f, .055f, 7, 0xfdf3e0);
        }
        Stand up = q; // The head's the wrong way up as well
        up.h = -1;
        up.o.y += .27f * q.k;
        dogHead(&up, (V){0, .06f, .47f}, .25f * sinf(t * 1.1f), 0, .8f + .2f * sinf(t * 9), t, false);
        dogTail(&q, (V){0, .1f, -.42f}, wag, .1f, t);
        return;
    }
    if (!moving && (mood == LIE || mood == AT_HEEL || mood == STROLL) && happy <= 0) { // Down, but watching
        orb(&q, (V){0, .23f + breath, -.12f}, (V){.255f, .2f + breath, .4f}, 0, (Coat2){{0, 1, 0}, .55f, GRIZZLE, FAWN}, 12);
        shaggy(&q, .22f, .01f, 0);
        orb(&q, (V){0, .3f, .22f}, (V){.2f, .2f, .18f}, 0, (Coat2){{0, .2f, 1}, .3f, OATMEAL, FAWN}, 11);
        for (int k = -1; k <= 1; k += 2) {
            bit(&q, (V){.13f * k, .13f, .25f}, (V){.13f * k, .06f, .5f}, .078f, .06f, 7, OATMEAL);
            orb(&q, (V){.13f * k, .05f, .54f}, (V){.066f, .046f, .075f}, 0, plain(0xfdf3e0), 8);
            orb(&q, (V){.22f * k, .13f, -.32f}, (V){.1f, .13f, .16f}, 0, plain(0xc7a47c), 8);
            orb(&q, (V){.25f * k, .045f, -.15f}, (V){.06f, .042f, .085f}, 0, plain(OATMEAL), 7);
        }
        bit(&q, (V){0, .41f, .28f}, (V){0, .36f, .34f}, .15f, .137f, 11, COLLAR);
        dogHead(&q, (V){0, .53f + breath, .36f}, .5f * sinf(floorf(t * .27f) * 1.9f), 0, 0, t, ball);
        bit(&q, (V){0, .3f, .46f}, (V){0, .295f, .475f}, .035f, .032f, 8, 0xffcf55);
        dogTail(&q, (V){0, .14f, -.48f}, wag, .12f, t);
        return;
    }
    // Up on all fours
    bool eats = mood == EATING_DOG && !moving;
    float roll = moving ? .02f * sinf(step) : 0, high = .42f;
    for (int i = 0; i < 4; i++) {
        float k = i % 2 ? 1 : -1, z = i < 2 ? .27f : -.31f, ph = step + (i == 0 || i == 3 ? 0 : PI), sw = .15f * sinf(ph) * fminf(1, pace * 1.6f), up = .08f * fmaxf(0, cosf(ph)) * fminf(1, pace * 1.6f);
        bit(&q, (V){.135f * k + roll, high, z}, (V){.135f * k, .2f + up, z + sw * .55f + (i < 2 ? .01f : -.05f)}, i < 2 ? .1f : .125f, .068f, 8, i < 2 ? FAWN : 0xc7a47c);
        bit(&q, (V){.135f * k, .21f + up, z + sw * .55f + (i < 2 ? .01f : -.05f)}, (V){.135f * k, .05f + up, z + sw}, .068f, .058f, 7, OATMEAL);
        orb(&q, (V){.135f * k, .045f + up, z + sw + .03f}, (V){.07f, .046f, .085f}, 0, plain(0xfdf3e0), 8);
        lock(&q, (V){.135f * k, .32f + up * .5f, z - .06f + sw * .4f}, (V){.135f * k, .14f + up, z - .13f + sw * .7f}, .06f, OATMEAL); // Feathers
    }
    orb(&q, (V){roll, .5f + breath, -.03f}, (V){.215f, .2f, .42f}, 0, (Coat2){{0, 1, 0}, .5f, GRIZZLE, FAWN}, 12);
    shaggy(&q, .47f, .27f, roll);
    orb(&q, (V){roll, .53f, .25f}, (V){.21f, .22f, .19f}, 0, (Coat2){{0, 0, 1}, .35f, OATMEAL, FAWN}, 11);
    for (int i = 0; i < 7; i++) // Bib
        lock(&q, (V){-.11f + .036f * i + roll, .5f, .38f}, (V){-.12f + .04f * i + roll, .3f - .03f * (i % 2), .42f}, .07f, i % 2 ? OATMEAL : 0xfdf3e0);
    float down = eats ? .4f : 0;
    bit(&q, (V){roll, .64f - down * .35f, .33f}, (V){roll, .61f - down * .5f, .41f}, .15f, .137f, 11, COLLAR);
    if (!eats)
        bit(&q, (V){roll, .5f, .5f}, (V){roll, .495f, .515f}, .036f, .033f, 8, 0xffcf55);
    dogHead(&q, (V){roll, .77f - down, .43f + (eats ? .1f : 0)}, moving || eats ? 0 : .12f * sinf(t * 1.3f), eats ? .025f * sinf(t * 10) : moving ? .02f * sinf(step * 2) : 0, pant, t, ball);
    dogTail(&q, (V){roll, .57f, -.42f}, wag, 1, t);
}

// Andarna. All of a hand high, and she's had to look up at everybody her whole
// life, so she's had time to think about them.
void beardedSage(V at, float turn, float t, float wave, float puff, float size) {
    lookedAt(at, size);
    Stand q = {at, sinf(turn), cosf(turn), size, 1};
    float breath = .005f * sinf(t * 1.2f);
    const Coat2 hide = {{0, 1, 0}, -.35f, SUNYELLOW, SUNPALE};
    orb(&q, (V){0, .085f + breath, -.06f}, (V){.135f, .062f + breath, .215f}, .06f, hide, 12);
    orb(&q, (V){0, .1f, .11f}, (V){.1f, .06f, .1f}, .2f, hide, 10);
    for (int i = 0; i < 5; i++) { // Blue, right across, like somebody signed her
        float z = -.2f + .07f * i, w = .135f * sqrtf(fmaxf(.05f, 1 - (z + .06f) * (z + .06f) / .046f));
        for (int k = -1; k <= 1; k += 2) {
            bit(&q, (V){.015f * k, .1465f + breath - .5f * (z + .06f) * (z + .06f), z}, (V){.62f * w * k, .127f + breath - .5f * (z + .06f) * (z + .06f), z - .022f}, .0125f, .009f, 5, DRAGONBLUE);
            orb(&q, (V){.8f * w * k, .105f + breath, z + .03f}, (V){.016f, .013f, .018f}, 0, plain(DRAGONSKY), 6);
        }
    }
    for (int i = 0; i < 11; i++) { // A fringe of soft little spikes down each side
        float z = -.25f + .036f * i, w = .135f * sqrtf(fmaxf(.08f, 1 - (z + .06f) * (z + .06f) / .046f));
        for (int k = -1; k <= 1; k += 2)
            bit(&q, (V){w * .93f * k, .078f, z}, (V){(w + .036f) * k, .07f, z - .016f}, .013f, .002f, 4, i % 3 == 1 ? DRAGONSKY : SUNPALE);
    }
    V was = {0, .075f, -.25f};
    for (int i = 1; i <= 9; i++) { // A tail as long as the rest of her
        V to = {.035f * i * sinf(.34f * i + .1f * sinf(t * .8f)), .07f - .006f * i, -.25f - .052f * i};
        bit(&q, was, to, .054f - .005f * (i - 1), .054f - .005f * i, 7, i % 3 == 0 ? DRAGONBLUE : i % 3 == 1 ? SUNYELLOW : 0xeab632);
        was = to;
    }
    for (int i = 0; i < 4; i++) { // Elbows out, and very small hands
        float k = i % 2 ? 1 : -1, z = i < 2 ? .1f : -.19f;
        V elbow = {.165f * k, .075f, z + (i < 2 ? -.02f : .03f)}, hand = {.2f * k, .012f, z + .05f};
        if (i == 1 && wave > 0) { // Hello. Round, and round, with no hurry in it
            float a = t * 2.6f, up = clamp(wave / 30, 0, 1);
            elbow = (V){.165f, .075f + .05f * up, z + .02f};
            hand = (V){.19f + .035f * up * cosf(a), .012f + (.17f + .035f * sinf(a)) * up, z + .07f};
        }
        bit(&q, (V){.09f * k, .085f, z}, elbow, .035f, .026f, 6, SUNYELLOW);
        bit(&q, elbow, hand, .025f, .018f, 6, 0xeab632);
        bit(&q, (V){elbow.x * .6f + hand.x * .4f, elbow.y * .6f + hand.y * .4f + .004f, elbow.z * .6f + hand.z * .4f}, (V){elbow.x * .4f + hand.x * .6f, elbow.y * .4f + hand.y * .6f + .004f, elbow.z * .4f + hand.z * .6f}, .0265f, .0235f, 6, DRAGONBLUE);
        for (int f = -2; f <= 2; f++)
            bit(&q, hand, (V){hand.x + .017f * f, hand.y + (i == 1 && wave > 0 ? .034f : -.004f), hand.z + (i == 1 && wave > 0 ? .008f : .035f)}, .0072f, .003f, 3, SUNPALE);
    }
    float nod = .012f * fmaxf(0, sinf(t * 3.2f)) * (fmodf(t, 7) < 2);
    bit(&q, (V){0, .1f, .13f}, (V){0, .175f + breath, .2f}, .085f, .07f, 9, SUNYELLOW);
    Stand h = turned(&q, (V){0, .205f + breath + nod, .225f}, .2f * sinf(t * .5f) * (wave <= 0));
    float full = .35f + .65f * clamp(puff / 40, 0, 1);
    for (int row = 0; row < 2; row++) // The beard. When she means it, it's twice the size and very blue
        for (int i = 0; i < 11; i++) {
            float a = (i - 5) * .3f, r = .078f + .02f * row;
            V root = {r * sinf(a), -.028f - .012f * row, r * .8f * cosf(a) - .01f - .022f * row};
            bit(&h, root, (V){root.x * (1 + .34f * full), root.y - (.03f + .062f * full) * (1 - .1f * abs(i - 5)), root.z * (1 + .2f * full)}, .0165f, .0025f, 4, full > .6f ? (i + row) % 2 ? DRAGONBLUE : 0x24548a : (i + row) % 3 ? SUNPALE : DRAGONSKY);
        }
    orb(&h, (V){0, .004f, 0}, (V){.092f, .052f, .092f}, .1f, hide, 11);
    orb(&h, (V){0, -.006f, .07f}, (V){.056f, .034f, .056f}, .12f, hide, 9);
    for (int i = 0; i < 7; i++) { // A crown, of a sort, at the back
        float a = PI + (i - 3) * .42f;
        bit(&h, (V){.08f * sinf(a), .024f, .08f * cosf(a)}, (V){.122f * sinf(a), .038f, .122f * cosf(a)}, .013f, .002f, 4, i % 2 ? DRAGONBLUE : SUNPALE);
    }
    float doze = blink(t + 2, 5.1f, .9f);
    for (int k = -1; k <= 1; k += 2) {
        bit(&h, (V){.03f * k, .046f, .03f}, (V){.052f * k, .044f, -.045f}, .01f, .006f, 5, DRAGONBLUE); // Eyebrows
        orb(&h, (V){.066f * k, .026f, .042f}, (V){.026f, .028f, .029f}, 0, plain(doze > .5f ? SUNDEEP : 0xf09a2c), 8);
        if (doze < .5f) {
            orb(&h, (V){.077f * k, .028f, .056f}, (V){.0145f, .0175f, .017f}, 0, plain(JET), 8);
            orb(&h, (V){.0855f * k, .036f, .067f}, (V){.0055f, .0055f, .0055f}, 0, plain(0xffffff), 4);
        }
        bit(&h, (V){.018f * k, -.001f, .117f}, (V){.02f * k, 0, .124f}, .005f, .003f, 4, SUNDEEP);
        // Half-moon spectacles. She found them in a rock pool, and they were just right.
        for (int i = 0; i < 8; i++) {
            float a = i * 2 * PI / 8, b = a + 2 * PI / 8, r = .026f;
            bit(&h, (V){(.047f + r * cosf(a)) * k, .012f + r * .72f * sinf(a), .099f - .012f * cosf(a)}, (V){(.047f + r * cosf(b)) * k, .012f + r * .72f * sinf(b), .099f - .012f * cosf(b)}, .0042f, .0042f, 4, 0x4a2f56);
        }
        bit(&h, (V){.073f * k, .014f, .086f}, (V){.094f * k, .02f, .01f}, .0036f, .0036f, 4, 0x4a2f56);
        bit(&h, (V){.006f * k, -.026f, .126f}, (V){.062f * k, -.016f, .078f}, .0035f, .003f, 4, 0xa87a28); // Always just about to smile
    }
    bit(&h, (V){-.021f, .016f, .111f}, (V){.021f, .016f, .111f}, .003f, .003f, 4, 0x4a2f56);
}

// SASHA, over the door, in five letters made out of sticks.
void dogName(float x, float y, float z) {
    static const signed char ink[][4] = {{8, 10, 0, 8}, {0, 8, 0, 6}, {0, 6, 8, 4}, {8, 4, 8, 1}, {8, 1, 0, 0},                      // S
                                         {0, 0, 4, 10}, {4, 10, 8, 0}, {2, 4, 6, 4},                                             // A
                                         {0, 0, 0, 10}, {8, 0, 8, 10}, {0, 5, 8, 5}};                                            // H
    static const signed char from[] = {0, 5, 0, 8, 5}, upTo[] = {5, 8, 5, 11, 8};
    for (int i = 0; i < 5; i++)
        for (int k = from[i]; k < upTo[i]; k++) { // Read from the south, so west is on the left
            float left = x - .5f + .21f * i, s = .018f;
            limb((V){left + s * ink[k][0], y - .1f + s * 1.15f * ink[k][1], z}, (V){left + s * ink[k][2], y - .1f + s * 1.15f * ink[k][3], z}, .017f, .017f, 4, 0x7a3a34);
        }
}
void macawPortrait(void) { // Everybody sat very nicely for theirs
    eye = (V){40, 0, 0}; // Painted small, and part of the wall
    macaw((V){-7.8f, 2.36f, 1.9f}, PI / 2, 1, SIT, 0, .95f, false);
    flatCat((V){-7.72f, 2.42f, 3.9f}, PI / 2, .5f, LOAF, 0, .95f);
    bigDog((V){-3.6f, 2.36f, -6.78f}, 0, 1.2f, LIE, 0, 0, 0, false, .62f);
}
// Sitting for the Friends page, on your own hearth rug.
void petSitting(const Game *g, int pet) {
    if (!metPet(&g->p, pet))
        return;
    float t = g->poseTime * DT, x = -.46f, z = 0, turn = PI - .37f + .19f * sinf(t * 1.7f);
    bool hello = g->respond;
    if (pet == STELLUM_PET) {
        taper(x, 0, z, .3f, .24f, .07f, 9, 0x3a6ea8);
        limb((V){x, .05f, z}, (V){x, .62f, z}, .045f, .04f, 6, 0xb98a60);
        limb((V){x - .36f, .64f, z}, (V){x + .36f, .64f, z}, .042f, .042f, 6, 0xb98a60);
        contact(HOME, x, z, .4f, .4f, 120);
        macaw((V){x, .69f, z}, turn, t, hello ? DANCE : PREEN, 0, 1.25f, false);
    } else if (pet == CLAUDE_PET) {
        // On a cushion. He's not an animal
        contact(HOME, x, z + .1f, .55f, .5f, 144);
        taper(x, .01f, z + .1f, .5f, .56f, .1f, 12, 0xc24f5c);
        taper(x, .11f, z + .1f, .56f, .42f, .07f, 12, 0xe0717a);
        flatCat((V){x, .17f, z + .1f}, turn, t, hello ? KNEAD : LOAF, 0, 1.45f);
    } else if (pet == SASHA_PET) {
        contact(HOME, x, z + .35f, .6f, .8f, 144);
        bigDog((V){x, .02f, z + .35f}, turn + .5f, t, LIE, 0, 0, hello ? 60 : 0, false, 1.15f);
    } else {
        taper(x, 0, z + .2f, .6f, .5f, .42f, 9, 0xc99a6a);
        taper(x, .41f, z + .2f, .49f, .42f, .05f, 9, 0xf4d29a);
        contact(HOME, x, z + .2f, .7f, .7f, 130);
        beardedSage((V){x, .47f, z + .2f}, turn, t, hello ? g->respond : 0, hello ? 0 : .3f, 1.5f);
    }
    stats.actors++;
}
// Wherever you are, if somebody's come too.
void petsAlong(const Game *g, V at, float face, bool riding) {
    const Save *p = &g->p;
    const PetsNow *n = &g->pets;
    float t = g->poseTime * DT, s = sinf(face), c = cosf(face);
    if (p->pets & ON_SHOULDER && !riding) {
        V left = {at.x + .27f * c - .03f * s, at.y + 1.36f, at.z - .27f * s - .03f * c};
        macaw(left, face + .25f, t, n->bird.mood == STRETCH ? DANCE : n->bird.mood == UPSIDE_DOWN ? SIT : n->bird.mood, 0, .72f, false);
    }
    if (p->pets & WALKIES) {
        contact(p->area, n->dog.x, n->dog.z, .56f, .8f, 130);
        bigDog((V){n->dog.x, surface(p->area, n->dog.x, n->dog.z), n->dog.z}, n->dog.yaw, t, n->dog.mood, n->dog.step, n->dog.pace, n->dog.happy, false, 1.4f);
    }
}
void yardDog(const Game *g) {
    const PetsNow *n = &g->pets;
    if (g->p.pets & WALKIES)
        return;
    contact(BACK_YARD, n->dog.x, n->dog.z, .6f, .85f, 135);
    bigDog((V){n->dog.x, 0, n->dog.z}, n->dog.yaw, g->poseTime * DT, n->dog.mood, n->dog.step, n->dog.pace, n->dog.happy, n->dog.carrying, 1.5f);
}
void warmRock(const Game *g) { // The best seat on the Glass Coast
    float t = g->poseTime * DT, x = sunnyRock.x, z = sunnyRock.z, y = surface(GLASS_COAST, x, z);
    taper(x, y - .2f, z, .92f, .8f, .5f, 9, 0xc99a6a);
    taper(x, y + .3f, z, .8f, .62f, .28f, 9, 0xe2b680);
    taper(x + .1f, y + .58f, z, .6f, .5f, .04f, 9, 0xf4d29a);
    taper(x - .85f, y - .2f, z + .55f, .42f, .26f, .46f, 7, 0xb98a60);
    static const Color shells[] = {0xffb8b0, 0xfff0d8, 0x9bdcf0};
    for (int i = 0; i < 5; i++)
        taper(x + 1.15f * sinf(i * .6f + 2.2f), y, z + 1.15f * cosf(i * .6f + 2.2f), .09f, .02f, .07f, 6, shells[i % 3]);
    // A hand's width of flag, so nobody sits down without looking
    limb((V){x + .72f, y + .2f, z + .5f}, (V){x + .72f, y + 1.5f, z + .5f}, .025f, .02f, 5, 0x9a6c44);
    float wave = .06f * sinf(t * 2.4f);
    quad((V){x + .72f, y + 1.46f, z + .5f}, (V){x + .72f, y + 1.14f, z + .5f}, (V){x + 1.14f, y + 1.2f, z + .5f + wave}, (V){x + 1.14f, y + 1.42f, z + .5f + wave}, 0x3a8bd0);
    float dx = g->p.x - x, dz = g->p.z - z, turn = dx * dx + dz * dz < 40 ? atan2f(dx, dz) : 2.6f;
    beardedSage((V){x + .05f, y + .62f, z}, turn, t, g->pets.sage.wave, g->pets.sage.puff, 2);
    glowPool(GLASS_COAST, x, z, 1.5f, 70, 0xffd98a);
}

// Down at their height, and close enough to count whiskers.
bool petCamera(const Game *g) {
    const PetsNow *n = &g->pets;
    int k = petTalk(g) - 1;
    V at;
    float far, high, turn = n->look + .42f;
    if (k == STELLUM_PET) {
        const PetSpot *to = stellumPerches + n->bird.perch, *from = stellumPerches + n->bird.was;
        float u = 1 - n->bird.flying / 48.f;
        u = u * u * (3 - 2 * u);
        if (!n->bird.flying)
            from = to;
        at = (V){from->x + (to->x - from->x) * u, from->y + (to->y - from->y) * u + .34f, from->z + (to->z - from->z) * u};
        far = 1.62f, high = .16f;
    } else if (k == CLAUDE_PET) {
        at = (V){n->cat.x, n->cat.y + .3f, n->cat.z};
        far = 1.5f, high = .24f;
    } else if (k == SASHA_PET) {
        at = (V){n->dog.x, .78f, n->dog.z};
        far = 3, high = .4f;
    } else {
        at = (V){sunnyRock.x, surface(GLASS_COAST, sunnyRock.x, sunnyRock.z) + .85f, sunnyRock.z};
        far = 1.95f, high = .34f;
        turn = atan2f(g->p.x - at.x, g->p.z - at.z) + .4f;
    }
    eye = (V){at.x + far * sinf(turn), at.y + high, at.z + far * cosf(turn)};
    yaw = atan2f(at.x - eye.x, at.z - eye.z);
    pitch = atan2f(high, far) + .2f;
    return true;
}
