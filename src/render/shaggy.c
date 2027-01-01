#include <stdlib.h>
#include <string.h>
#include "petlook.h"
#if defined(DF_IOS_PORT)
#include "DFGroom.h"
#endif

// Claude and Sasha. One of them's a cat and the other's more of a bear, but
// they've got the same bones, and they sit down in the same order.
float blink(float t, float every, float slow) { // 0 open, 1 shut
    float u = fmodf(t, every);
    return u < slow ? sinf(u / slow * PI) : 0;
}
const Bones *settle(Kept *k, const Bones *want, int mood, float t, float over) {
    if (!k->ready || t < k->last || t - k->last > .5f) { // Nobody was looking
        k->ready = true;
        k->mood = mood;
        k->since = t - over;
    } else if (mood != k->mood) {
        k->from = k->now;
        k->mood = mood;
        k->since = t;
    }
    k->last = t;
    float u = easy(0, 1, (t - k->since) / over);
    if (u >= 1)
        k->now = *want;
    else {
        const float *a = (const float *)&k->from, *b = (const float *)want;
        float *c = (float *)&k->now;
        for (unsigned i = 0; i < sizeof(Bones) / sizeof(float); i++)
            c[i] = a[i] + (b[i] - a[i]) * u;
    }
    return &k->now;
}
float easeLook(float *kept, float want, float t, float *last) {
    float dt = t - *last;
    *last = t;
    if (dt < 0 || dt > .5f)
        *kept = want;
    else
        *kept += (want - *kept) * (1 - expf(-dt * 5));
    return *kept;
}
// A shoulder here and a paw there, and the elbow wherever it has to be.
static void limbs(Bones *b, int i, V top, V paw, float upper, float lower, float bend, float splay, float heel) {
    V wrist = {paw.x, paw.y + heel, paw.z - (i < 2 ? .1f : .5f) * heel}, d = add(wrist, top, -1);
    float l = sqrtf(dot3(d, d)), k = clamp((l * l + upper * upper - lower * lower) / (2 * l + 1e-5f), 0, upper), out = sqrtf(fmaxf(0, upper * upper - k * k));
    V along = unit(d), side = unit(cross3((V){1, 0, 0}, along)); // Ahead of the leg
    V e = add(add(top, along, k), side, out * bend);
    e.x += splay;
    b->leg[i][0] = top, b->leg[i][1] = e, b->leg[i][2] = wrist, b->leg[i][3] = paw;
}
static void stride(float ph, float down, float reach, float lift, float *z, float *y) {
    ph = fmodf(ph / (2 * PI) + 4, 1);
    if (ph < down)
        *z = reach * (1 - 2 * ph / down), *y = 0;
    else {
        float u = (ph - down) / (1 - down);
        *z = reach * (2 * easy(0, 1, u) - 1), *y = lift * sinf(u * PI);
    }
}
static void spineOf(Bones *b, const float (*r)[5]) { // Ahead, up, half as wide, top and bottom
    for (int i = 0; i < BACKBONE; i++)
        b->back[i] = (Hoop){{0, r[i][1], r[i][0]}, r[i][2], r[i][3], r[i][4]};
}
static void trail(Bones *b, V root, V mid, V far, V end) {
    for (int i = 0; i < TAIL; i++) {
        float u = i / (TAIL - 1.f), v = 1 - u, p = v * v * v, q = 3 * u * v * v, r = 3 * u * u * v, s = u * u * u;
        b->tail[i] = (V){p * root.x + q * mid.x + r * far.x + s * end.x, p * root.y + q * mid.y + r * far.y + s * end.y, p * root.z + q * mid.z + r * far.z + s * end.z};
    }
}
static Frame whole(const Sitter *s, const Bones *b) {
    Frame f = stood(s->at, s->turn, s->size);
    Frame over = joint(&f, (V){0, b->pivot + b->rise, 0}, 0, b->lean, b->tip);
    over.o = to(&over, (V){0, -b->pivot, 0});
    return over;
}

// Claude. Flame point, long haired, and as flat in the face as a plate. The
// nose is up between the eyes. He's seen everything, and he's not surprised.
enum { CREAMFUR = 0xfdeedb, CREAMLIT = 0xfffaf0, CREAMSHADE = 0xf0d6b4, FLAME = 0xe58a4a, FLAMELIT = 0xf2b27c, FLAMEDEEP = 0xb9602e, CATBLUE = 0x8fd4ff, CATDEEP = 0x2468bc, PINKNOSE = 0xea8f8c };
static Color catCoat(V at, V out, float u) { // Warm down the middle of his back, and pale underneath
    (void)at;
    Color c = blend(CREAMFUR, 0xf6d2a2, clamp(out.y, 0, 1) * easy(1, .2f, u) * .75f);
    return blend(c, CREAMLIT, easy(.7f, 1, u) * .8f);
}
static Color catFace(V at, V out, float u) {
    (void)u;
    float d = dist(at.x * .92f, at.y + .004f), front = easy(-.01f, .06f, at.z);
    Color c = blend(CREAMFUR, FLAMELIT, front * easy(.125f, .06f, d));
    c = blend(c, FLAME, front * easy(.085f, .03f, dist(at.x * 1.1f, at.y - .035f)) * .85f);
    if (at.y > .05f) // Three soft stripes, up from the eyes
        c = blend(c, FLAMEDEEP, front * .35f * easy(.4f, .95f, cosf(at.x * 95)) * easy(.09f, .04f, fabsf(at.x)));
    return blend(c, CREAMLIT, easy(-.2f, -.8f, out.y) * .7f);
}
static Color catMuzzle(V at, V out, float u) {
    (void)u, (void)out;
    return blend(0xfff1de, FLAMELIT, easy(-.045f, -.012f, at.y) * .7f);
}
static Color catLeg(V at, V out, float u) {
    (void)at, (void)out;
    return blend(CREAMFUR, FLAME, easy(.35f, 1, u));
}
static Color catTail(V at, V out, float u) {
    (void)at;
    Color c = blend(blend(CREAMFUR, FLAMELIT, easy(0, .22f, u)), FLAME, easy(.2f, .55f, u));
    c = blend(c, FLAMEDEEP, .3f * easy(.3f, .9f, sinf(u * 26)));
    return blend(c, FLAMELIT, clamp(-out.y, 0, 1) * .4f);
}
static void catEar(const Frame *h, int k, float prick) {
    // Small, and a long way apart, and mostly hair
    float turn = prick * .02f;
    V in = {.062f * k, .1f, .02f}, out = {.136f * k, .058f, .008f}, tip = {(.134f + turn) * k, .158f - fabsf(turn), .016f}, back = {.105f * k, .085f, -.045f}, deep = {.103f * k, .092f, -.006f};
    Color a = lit(FLAME, outward(h, (V){0, .3f, 1})), b = lit(FLAMEDEEP, outward(h, (V){0, .3f, 1})), pink = 0xf6bfae;
    V I = to(h, in), O = to(h, out), T = to(h, tip), B = to(h, back), D = to(h, deep);
    tri3(I, B, T, a, a, b);
    tri3(B, O, T, a, a, b);
    tri3(I, D, T, a, pink, a);
    tri3(D, O, T, pink, a, a);
    for (int i = 0; i < (detail > .6f ? 4 : 2); i++)
        tuft(h, (V){(.07f + .017f * i) * k, .092f - .008f * i, .022f}, (V){(.35f - .25f * i) * k, 1, .35f}, (V){0, .2f, 1}, .012f, .062f + .012f * (i % 2), 0xffe9d2, CREAMLIT);
}
// The back of a head, which is the side you see of anybody you're following.
static void nape(const Frame *h, V r, Dye dye, float width, float len, Color tip) {
    for (int row = 0; row < 3; row++)
        for (int i = 0, n = max(3, sides(9 - 2 * row)); i < n; i++) {
            float a = (i + .5f * (row % 2) - (n - 1) * .5f) * 4.4f / n, w = .92f - .3f * row, b = sqrtf(1 - w * w);
            V u = {w * sinf(a), w * cosf(a), -b}, at = {u.x * r.x, u.y * r.y + .005f, u.z * r.z}, out = unit((V){u.x / r.x, u.y / r.y, u.z / r.z});
            Color c = lit(dye(at, out, 0), outward(h, out));
            tuft(h, add(at, out, -.006f), (V){.35f * out.x, -.75f - .3f * row, -.55f + .12f * row}, out, width, len * (1 + .12f * (i % 3)), c, blend(c, tip, .4f));
        }
}
static void catHead(const Frame *body, const Bones *b, float t) {
    Frame h = joint(body, b->head, b->yaw, b->nod, b->cock);
    // The ruff goes on first, because it's behind everything.
    for (int row = 0; row < 3; row++)
        for (int i = 0, n = sides(16); i < n; i++) {
            float a = 2 * PI * (i + .5f * (row % 2)) / n, s = sinf(a), c = cosf(a), r = .085f + .012f * row, odd = (i * 5 + row * 3) % 4 * .012f;
            V root = {r * 1.14f * s, -.03f + r * .94f * c, -.05f + .034f * row}, way = {s, .66f * c - .36f, -.75f + .3f * row + .06f * sinf(t * 1.3f + i)};
            Color base = lit(blend(CREAMSHADE, CREAMFUR, .35f * row), outward(&h, (V){s, c, .3f}));
            tuft(&h, root, way, (V){s, c, .25f + .4f * row}, .045f, (.16f - .026f * row) * (1 - .26f * fmaxf(0, c)) + odd, base, CREAMLIT);
        }
    globe(&h, (V){0, 0, 0}, (V){.158f, .134f, .112f}, 9, 16, catFace);
    nape(&h, (V){.158f, .134f, .112f}, catFace, .042f, .13f, CREAMLIT);
    for (int k = -1; k <= 1; k += 2) { // Cheeks like two buns
        globe(&h, (V){.093f * k, -.04f, .022f}, (V){.075f, .07f, .076f}, 6, 11, catFace);
        catEar(&h, k, b->prick * (k > 0 ? 1 : .4f));
        for (int i = 0; i < (detail > .6f ? 4 : 2); i++) // Fluff at the corners of his face
            tuft(&h, (V){(.145f - .008f * i) * k, .0f - .032f * i, .03f}, (V){1 * k, -.35f - .3f * i, .1f}, (V){.3f * k, 0, 1}, .025f, .068f, lit(CREAMFUR, outward(&h, (V){.6f * k, 0, .8f})), CREAMLIT);
    }
    float shut = clamp(b->shut, 0, 1);
    for (int k = -1; k <= 1; k += 2) {
        eyeball(&h, &(Eye){.at = {.058f * k, .012f, .083f}, .gaze = {.2f * k - .12f * b->yaw, .02f, 1}, .r = .039f, .pupil = .46f, .iris = 1.12f, .upper = .1f + .9f * shut, .lower = .04f + .5f * shut, .white = 0xf4f0ea, .light = CATBLUE, .dark = CATDEEP, .lid = FLAME, .slit = .25f});
        globe(&h, (V){.027f * k, -.044f - .008f * b->gape, .101f}, (V){.034f, .026f, .025f}, 5, 9, catMuzzle);
        if (detail > .6f)
            for (int i = 0; i < 4; i++) { // Whiskers, going a little gray at the ends
                V a = {.046f * k, -.04f - .007f * i, .118f}, e = {(.2f - .012f * i) * k, -.028f - .034f * i + .004f * sinf(t * 2 + i), .1f}, m = add(between3(a, e, .5f), (V){0, .013f, .008f}, 1);
                quad3(to(&h, a), to(&h, m), to(&h, add(m, (V){0, .0022f, 0}, 1)), to(&h, add(a, (V){0, .003f, 0}, 1)), 0xffffff, 0xffffff, 0xffffff, 0xffffff);
                tri3(to(&h, m), to(&h, e), to(&h, add(m, (V){0, .0022f, 0}, 1)), 0xffffff, 0xf3e6da, 0xffffff);
            }
        rod(&h, (V){.001f * k, -.052f, .1255f}, (V){.021f * k, -.0635f - .006f * b->gape, .1205f}, .0032f, .0026f, 4, 0x8d4a3c); // Not cross. It just goes that way
        rod(&h, (V){.021f * k, -.0635f - .006f * b->gape, .1205f}, (V){.043f * k, -.061f, .108f}, .0026f, .0012f, 4, 0x8d4a3c);
    }
    bead(&h, (V){0, -.082f - .03f * b->gape, .078f}, (V){.034f, .022f, .034f}, 9, 0xfff3e2); // There's the chin
    if (b->gape > .15f) {
        bead(&h, (V){0, -.064f - .014f * b->gape, .105f}, (V){.02f, .015f * b->gape + .003f, .014f}, 8, 0x7a2f3a);
        bead(&h, (V){0, -.068f - .016f * b->gape, .118f}, (V){.012f, .006f, .016f + .01f * b->pant}, 7, 0xf28f98);
    }
    // Nose: a small pink heart, with the crease above it that makes him him
    bead(&h, (V){0, .003f, .119f}, (V){.0155f, .0095f, .0095f}, 9, PINKNOSE);
    bead(&h, (V){0, -.005f, .121f}, (V){.008f, .0075f, .0075f}, 7, 0xdd7a7a);
    rod(&h, (V){0, -.01f, .126f}, (V){0, -.05f, .126f}, .0022f, .0026f, 4, 0xa8604c);
    for (int k = -1; k <= 1; k += 2) {
        rod(&h, (V){.0065f * k, .0025f, .127f}, (V){.0095f * k, .005f, .1255f}, .0024f, .0016f, 4, 0x8d3f44);
    }
}
static void catBody(const Frame *f, const Bones *b, float t) {
    const V hint = {0, 1, -b->rear};
    pelt(f, b->back, BACKBONE, 2, 14, hint, catCoat);
    // Three coats, one on top of the other. The bottom one brushes the floor.
    float stir = .05f * sinf(t * 1.5f);
    for (int k = -1; k <= 1; k += 2)
        furry(f, b->back, BACKBONE, hint, catCoat, &(Fur){.04f, .76f, k * 1.2f, k * 2.35f, 12, 4, .16f, .03f, .2f, {.1f * k, -1, -.3f}, .4f, stir});
    furry(f, b->back, BACKBONE, hint, catCoat, &(Fur){.05f, .9f, -1.45f, 1.45f, 9, 10, .13f, .03f, .1f, {0, -.08f, -1}, .25f, .03f});
    furry(f, b->back, BACKBONE, hint, catCoat, &(Fur){.015f, .13f, -2.5f, 2.5f, 3, 11, .13f, .032f, .22f, {0, -1, -.12f}, .3f, .03f}); // The back of him, too
    furry(f, b->back, BACKBONE, hint, catCoat, &(Fur){.7f, .97f, 2.1f, 4.2f, 4, 9, .13f, .029f, .3f, {0, -1, .2f}, .8f, .03f}); // His bib
}
static void legHoops(const V *p, const float (*r)[2], Hoop *h) {
    for (int i = 0; i < 4; i++)
        h[i] = (Hoop){p[i], r[i][0], r[i][1], r[i][1]};
}
static void catLegs(const Frame *f, const Bones *b) {
    static const float fore[4][2] = {{.055f, .062f}, {.05f, .052f}, {.036f, .037f}, {.034f, .03f}}, hind[4][2] = {{.07f, .085f}, {.062f, .07f}, {.036f, .037f}, {.034f, .03f}};
    for (int i = 0; i < 4; i++) {
        Hoop h[4];
        legHoops(b->leg[i], i < 2 ? fore : hind, h);
        pelt(f, h, 4, 2, 8, (V){0, .3f, 1}, catLeg);
        V paw = b->leg[i][3];
        bead(f, add(paw, (V){0, 0, .012f}, 1), (V){.042f, .029f, .05f}, 9, FLAME);
        if (detail > .9f)
            for (int j = -1; j <= 1; j++) // Toes
                bead(f, add(paw, (V){.021f * j, -.006f, .045f - .006f * abs(j)}, 1), (V){.0145f, .017f, .017f}, 6, FLAMELIT);
        tuft(f, add(b->leg[i][1], (V){0, 0, -.03f}, 1), (V){0, -1, -.35f}, (V){0, 0, -1}, .036f, .1f, lit(CREAMFUR, outward(f, (V){0, 0, -1})), CREAMLIT); // Trousers
    }
}
static void catBrush(const Frame *f, const Bones *b, float t) {
    static const float fat[TAIL] = {.04f, .056f, .07f, .075f, .06f, .018f};
    Hoop h[TAIL];
    for (int i = 0; i < TAIL; i++) {
        V p = b->tail[i];
        p.x += .02f * i * .2f * sinf(t * 1.2f - i * .7f);
        h[i] = (Hoop){p, fat[i], fat[i], fat[i]};
    }
    V d = add(h[4].at, h[1].at, -1), hint = fabsf(d.y) > dist(d.x, d.z) ? (V){0, 0, -1} : (V){0, 1, 0};
    pelt(f, h, TAIL, 2, 9, hint, catTail);
    furry(f, h, TAIL, hint, catTail, &(Fur){.1f, .98f, 0, 2 * PI, 12, 9, .12f, .026f, .16f, {0, 0, 1}, .28f, .03f * sinf(t)});
}
static void catWalk(Bones *b, const Sitter *s, float t) {
    float ph = s->step, dip = .008f * sinf(ph * 2), roll = .012f * sinf(ph);
    static const float r[BACKBONE][5] = {{-.27f, .27f, .05f, .05f, .06f}, {-.215f, .27f, .125f, .11f, .12f}, {-.1f, .26f, .15f, .12f, .14f}, {.03f, .255f, .148f, .115f, .14f}, {.14f, .275f, .135f, .11f, .14f}, {.21f, .315f, .115f, .1f, .125f}, {.25f, .36f, .085f, .085f, .1f}};
    spineOf(b, r);
    for (int i = 0; i < BACKBONE; i++)
        b->back[i].at.x += roll * (1 - i * .3f), b->back[i].at.y += dip * (i < 3 ? 1 : -1);
    static const float beat[4] = {.25f, .75f, 0, .5f}; // Left behind, left in front, right behind, right in front
    for (int i = 0; i < 4; i++) {
        float k = i % 2 ? 1 : -1, z, y;
        stride(ph + 2 * PI * (1 - beat[i]), .64f, .095f, .05f, &z, &y);
        limbs(b, i, (V){.08f * k + roll, i < 2 ? .25f : .24f, i < 2 ? .15f : -.17f}, (V){.07f * k, .026f + y, (i < 2 ? .165f : -.165f) + z}, .13f, .13f, i < 2 ? -1 : 1, .012f * k, .045f);
    }
    b->head = (V){roll * .5f, .405f - dip, .285f};
    b->nod = -.04f + .03f * sinf(ph * 2);
    trail(b, (V){0, .3f, -.25f}, (V){0, .36f, -.42f}, (V){.03f * sinf(ph), .62f, -.36f}, (V){.07f * sinf(ph + .6f), .72f, -.52f + .02f * sinf(t)}); // Up. He's pleased, whatever his face says
}
static void catSit(Bones *b, float t) {
    static const float r[BACKBONE][5] = {{-.2f, .1f, .09f, .06f, .08f}, {-.16f, .15f, .165f, .13f, .13f}, {-.09f, .21f, .172f, .13f, .16f}, {-.02f, .29f, .15f, .12f, .14f}, {.025f, .365f, .13f, .1f, .115f}, {.05f, .43f, .108f, .09f, .1f}, {.06f, .48f, .085f, .08f, .09f}};
    spineOf(b, r);
    b->rear = .8f;
    b->head = (V){0, .55f + .004f * sinf(t * 1.6f), .1f};
    for (int k = -1; k <= 1; k += 2) {
        limbs(b, k > 0, (V){.07f * k, .31f, .07f}, (V){.052f * k, .026f, .15f}, .14f, .14f, -1, .008f * k, .045f);
        limbs(b, 2 + (k > 0), (V){.125f * k, .15f, -.09f}, (V){.13f * k, .026f, .075f}, .15f, .12f, 1, .02f * k, .03f);
    }
    trail(b, (V){-.03f, .1f, -.12f}, (V){-.26f, .05f, -.32f}, (V){-.36f, .05f, .02f}, (V){-.12f, .055f, .17f + .012f * sinf(t * 2.3f)}); // Round his toes
}
static void catLoaf(Bones *b, float breath) {
    static const float r[BACKBONE][5] = {{-.3f, .13f, .09f, .08f, .1f}, {-.25f, .15f, .175f, .125f, .13f}, {-.14f, .16f, .2f, .15f, .15f}, {0, .16f, .195f, .145f, .15f}, {.11f, .17f, .175f, .13f, .155f}, {.18f, .2f, .14f, .12f, .15f}, {.21f, .24f, .1f, .09f, .11f}};
    spineOf(b, r);
    for (int i = 1; i < 6; i++)
        b->back[i].t += breath, b->back[i].w += breath * .7f;
    b->head = (V){0, .315f + breath, .225f};
    for (int k = -1; k <= 1; k += 2) {
        limbs(b, k > 0, (V){.095f * k, .13f, .13f}, (V){.06f * k, .03f, .29f}, .1f, .1f, -1, .02f * k, .02f);
        limbs(b, 2 + (k > 0), (V){.13f * k, .12f, -.17f}, (V){.155f * k, .028f, -.03f}, .12f, .1f, 1, .02f * k, .02f);
    }
    trail(b, (V){.04f, .1f, -.2f}, (V){.29f, .06f, -.42f}, (V){.42f, .06f, -.12f}, (V){.3f, .06f, .14f});
}
static void catPose(Bones *b, const Sitter *s, float look) {
    float t = s->t, breath = .007f * sinf(t * 1.7f);
    memset(b, 0, sizeof *b);
    b->pivot = .26f;
    b->shut = blink(t, 6.3f, 1.4f); // Slowly. That's how you can tell
    b->prick = fmodf(t, 5) < .35f ? sinf(t * 36) : 0;
    b->yaw = look;
    b->cock = .06f * sinf(t * .5f);
    float glance = .3f * sinf(floorf(t * .22f) * 2.1f);
    switch (s->mood) {
    case WALKING_CAT:
        catWalk(b, s, t);
        b->cock = 0, b->yaw *= .4f;
        if (s->leap > 0) { // Down behind, and then gone, and then both front feet
            float u = 1 - s->leap / 26.f;
            b->lean = u < .2f ? .15f : .75f * cosf(u * 2.7f);
            for (int i = 0; i < 4; i++)
                b->leg[i][3] = add(b->leg[i][3], (V){0, .03f, i < 2 ? .08f : -.1f}, 1), b->leg[i][2] = add(b->leg[i][2], (V){0, .02f, i < 2 ? .06f : -.07f}, 1);
        }
        return;
    case SIT_CAT:
        catSit(b, t);
        b->yaw += look ? 0 : glance;
        return;
    case WASH: { // Lick, lick, lick, and then all the way over one ear
        catSit(b, t);
        float u = fmodf(t, 4.4f), wipe = easy(2, 2.3f, u) * easy(4.3f, 3.9f, u), lick = (1 - wipe) * sinf(t * 9);
        float over = sinf((u - 2) * 5);
        limbs(b, 1, (V){.07f, .31f, .07f}, (V){.085f + .05f * wipe, .435f + .012f * lick + wipe * (.075f + .07f * over), .225f - wipe * .035f}, .14f, .13f, -1, .05f, .02f);
        b->yaw = .16f - .3f * wipe, b->nod = -.28f + .09f * lick - .15f * wipe, b->cock = -.1f - .3f * wipe;
        b->shut = .85f, b->gape = .5f * (1 - wipe), b->pant = fmaxf(0, lick) * 1.6f;
        return;
    }
    case HIGH_PAW: { // Up it comes. Pat, pat.
        catSit(b, t);
        float pat = fmaxf(0, sinf(t * 5.2f)) * easy(-.5f, 0, sinf(t * 1.3f));
        limbs(b, 1, (V){.07f, .31f, .09f}, (V){.13f, .44f - .06f * pat, .3f + .05f * pat}, .15f, .14f, -1, .03f, .02f);
        b->yaw = look * .5f, b->nod = .06f - .05f * pat, b->cock = -.12f, b->shut = .18f + .2f * pat;
        return;
    }
    case FLOP: { // Over on one side, with everything pointing the same way
        static const float r[BACKBONE][5] = {{-.32f, .26f, .05f, .05f, .06f}, {-.26f, .26f, .12f, .11f, .12f}, {-.14f, .25f, .145f, .125f, .15f}, {0, .245f, .145f, .12f, .15f}, {.13f, .255f, .13f, .11f, .14f}, {.21f, .27f, .11f, .1f, .12f}, {.26f, .29f, .085f, .085f, .095f}};
        spineOf(b, r);
        float roll = .22f * sinf(t * .6f);
        b->tip = -PI / 2 - .3f + roll, b->rise = -.12f;
        for (int i = 1; i < 5; i++)
            b->back[i].b += breath * 2;
        for (int i = 0; i < 4; i++) {
            float k = i % 2 ? 1 : -1, paddle = .03f * sinf(t * 2.2f + i * 1.9f);
            limbs(b, i, (V){.07f * k, .22f, i < 2 ? .15f : -.18f}, (V){(.07f + .02f * (i < 2)) * k, .03f + paddle + (i < 2 ? .05f : 0), (i < 2 ? .25f : -.25f) + paddle}, .13f, .13f, i < 2 ? -1 : 1, 0, .04f);
        }
        b->head = (V){.01f, .31f, .34f};
        b->yaw = 0, b->cock = .75f - roll, b->nod = .12f * sinf(t * .9f);
        b->shut = .62f + .38f * sinf(t * .8f);
        trail(b, (V){0, .28f, -.31f}, (V){.06f, .3f, -.5f}, (V){.1f, .12f + .08f * sinf(t * 1.7f), -.62f}, (V){.1f, -.02f + .1f * sinf(t * 1.7f), -.5f});
        return;
    }
    case NAP: { // Round, like a bun, with his tail over his nose
        for (int i = 0; i < BACKBONE; i++) {
            float a = -2.5f + .72f * i, R = .15f;
            static const float w[BACKBONE] = {.06f, .11f, .125f, .125f, .115f, .1f, .08f};
            b->back[i] = (Hoop){{R * cosf(a), .11f, R * 1.1f * sinf(a) + .02f}, w[i], .1f + 1.8f * breath, .1f};
        }
        b->head = (V){-.05f, .13f + breath, .235f};
        b->yaw = -.75f, b->nod = -.14f, b->cock = -.24f, b->shut = 1;
        for (int i = 0; i < 4; i++)
            limbs(b, i, (V){.08f - .05f * (i % 2), .09f, i < 2 ? .1f : -.08f}, (V){i < 2 ? .0f : .05f, .03f, i < 2 ? .13f - .06f * (i % 2) : .02f}, .08f, .08f, -1, 0, .02f);
        trail(b, (V){-.11f, .1f, -.07f}, (V){-.36f, .06f, -.02f}, (V){-.36f, .06f, .26f}, (V){-.14f, .06f, .4f});
        return;
    }
    case LONG_STRETCH: { // First the front half, and then the back half can catch up
        static const float r[BACKBONE][5] = {{-.25f, .32f, .05f, .05f, .06f}, {-.2f, .32f, .125f, .11f, .12f}, {-.1f, .27f, .145f, .115f, .135f}, {.02f, .21f, .145f, .11f, .13f}, {.13f, .165f, .135f, .105f, .12f}, {.21f, .15f, .115f, .1f, .105f}, {.26f, .165f, .085f, .085f, .09f}};
        spineOf(b, r);
        b->head = (V){0, .215f, .32f};
        b->nod = .22f, b->yaw = 0, b->shut = .9f, b->gape = 1.1f, b->pant = .5f;
        for (int i = 0; i < 4; i++) {
            float k = i % 2 ? 1 : -1;
            limbs(b, i, i < 2 ? (V){.085f * k, .14f, .14f} : (V){.08f * k, .28f, -.17f}, i < 2 ? (V){.075f * k, .027f, .44f} : (V){.08f * k, .026f, -.19f}, .15f, .15f, i < 2 ? -1 : 1, 0, .03f);
        }
        trail(b, (V){0, .36f, -.24f}, (V){0, .5f, -.36f}, (V){.05f, .72f, -.3f}, (V){.02f, .78f, -.12f});
        return;
    }
    }
    catLoaf(b, breath);
    if (s->mood == SLOW_BLINK) { // "I love you"
        b->shut = easy(-.5f, .5f, sinf(t * 1.35f)), b->nod = -.05f + .05f * b->shut, b->cock = .1f;
        return;
    }
    if (s->mood == SNEEZE) { // Ah... ah... tss
        float u = fmodf(t, 3.2f), in = easy(.3f, 1.1f, u) * easy(1.32f, 1.24f, u), out = easy(1.24f, 1.32f, u) * easy(1.9f, 1.4f, u);
        b->nod = .28f * in - .42f * out, b->shut = fmaxf(.9f * in, out), b->gape = .55f * in + .3f * out, b->prick = 1.4f * out * sinf(t * 40);
        b->head.z += .035f * out, b->head.y += .02f * in - .025f * out;
        b->yaw = u > 2.1f ? .8f * sinf((u - 2.1f) * 5.7f) : 0; // Who was that?
        return;
    }
    if (s->mood == KNEAD) { // Left, right, left, right. He's making something
        float press = sinf(t * 4.2f);
        for (int k = 0; k < 2; k++) {
            float up = fmaxf(0, k ? press : -press);
            b->leg[k][3] = add(b->leg[k][3], (V){0, .05f * up, .035f - .03f * up}, 1), b->leg[k][2] = add(b->leg[k][2], (V){0, .05f * up, .03f - .03f * up}, 1);
        }
        b->head.y += .008f * fabsf(press), b->head.x = .01f * press;
        b->cock = .07f * press, b->yaw = look * .5f, b->nod = .1f, b->shut = .72f + .28f * sinf(t * 1.1f);
    } else {
        b->yaw += look ? 0 : glance;
        b->tail[TAIL - 1].y += .04f * fmaxf(0, sinf(t * 1.9f)) * (fmodf(t, 9) < 3); // Only the end of it is awake
    }
}
void flatCat(const Sitter *s) {
    static Kept kept[SITTINGS];
    static float looks[SITTINGS], when[SITTINGS];
    lookedAt(s->at, s->size);
#if defined(DF_IOS_PORT)
    dfGroomBegin(s,CLAUDE_PET);
#endif
    Bones want;
    catPose(&want, s, easeLook(looks + s->who, s->look > 3 ? 0 : clamp(s->look, -1.15f, 1.15f), s->t, when + s->who));
    const Bones *b = settle(kept + s->who, &want, s->mood, s->t, .7f);
    Frame f = whole(s, b);
    catBody(&f, b, s->t);
    catLegs(&f, b);
    catBrush(&f, b, s->t);
    catHead(&f, b, s->t);
#if defined(DF_IOS_PORT)
    dfGroomEnd();
#endif
}

// Sasha. A Caucasian Shepherd, which is a sort of bear that likes you.
enum { FAWN = 0xd9b583, SAND = 0xf0dcb8, GRIZZLE = 0x7d6a62, OATMEAL = 0xfbf0da, MASKBLACK = 0x342a30, COLLAR = 0xd2453a, TONGUE = 0xf0848e };
static Color dogCoat(V at, V out, float u) { // A gray saddle, going gold, going cream
    (void)at;
    Color c = blend(FAWN, GRIZZLE, easy(.1f, .8f, out.y) * easy(1.02f, .75f, u) * .9f);
    c = blend(c, OATMEAL, easy(0, -.75f, out.y));
    return blend(c, OATMEAL, easy(.72f, 1, u) * easy(.7f, -.1f, out.y) * .8f);
}
static Color dogFace(V at, V out, float u) {
    (void)u;
    Color c = blend(FAWN, GRIZZLE, easy(.1f, .9f, out.y) * easy(.06f, -.06f, at.z) * .7f);
    c = blend(c, OATMEAL, easy(-.01f, -.08f, at.y) * .7f);
    c = blend(c, OATMEAL, easy(.035f, .0f, fabsf(at.x)) * easy(.03f, .09f, at.y) * easy(0, .08f, at.z) * .8f); // A blaze
    for (int k = -1; k <= 1; k += 2) { // Dark round the eyes, and two pale thumbprints over them
        c = blend(c, MASKBLACK, .8f * easy(.062f, .02f, dist(at.x - .066f * k, at.y - .028f)) * easy(.04f, .09f, at.z));
        c = blend(c, SAND, .9f * easy(.034f, .012f, dist(at.x - .06f * k, at.y - .078f)) * easy(.04f, .09f, at.z));
    }
    return c;
}
static Color dogMuzzle(V at, V out, float u) {
    (void)at;
    return blend(blend(FAWN, MASKBLACK, easy(.0f, .5f, u)), 0x55464a, easy(.4f, 1, out.y) * .5f);
}
static Color dogLeg(V at, V out, float u) {
    (void)at, (void)out;
    return blend(FAWN, OATMEAL, easy(.25f, .85f, u));
}
static Color dogPlume(V at, V out, float u) {
    (void)at, (void)u;
    return blend(blend(FAWN, GRIZZLE, easy(.3f, 1, out.y) * .5f), OATMEAL, easy(.2f, -.6f, out.y));
}
static Color dogEar(V at, V out, float u) {
    (void)at, (void)out;
    return blend(GRIZZLE, MASKBLACK, easy(0, .7f, u));
}
static void dogHead(const Frame *body, const Bones *b, float t, bool ball) {
    Frame h = joint(body, b->head, b->yaw, b->nod, b->cock);
    h.x = (V){1.1f * h.x.x, 1.1f * h.x.y, 1.1f * h.x.z}, h.y = (V){1.1f * h.y.x, 1.1f * h.y.y, 1.1f * h.y.z}, h.z = (V){1.1f * h.z.x, 1.1f * h.z.y, 1.1f * h.z.z}; // It's a lot of head
    for (int row = 0; row < 3; row++) // A mane. A lion once asked her where she got it
        for (int i = 0, n = sides(15); i < n; i++) {
            float a = 2 * PI * (i + .5f * (row % 2)) / n, s = sinf(a), c = cosf(a), r = .098f + .012f * row, odd = (i * 5 + row * 3) % 4 * .014f;
            V root = {r * 1.12f * s, -.03f + r * c, -.09f + .036f * row}, way = {s, .6f * c - .4f, -.85f + .3f * row + .05f * sinf(t * 1.7f + i)};
            Color base = lit(blend(c > .3f ? GRIZZLE : FAWN, SAND, .3f * row), outward(&h, (V){s, c, .3f}));
            tuft(&h, root, way, (V){s, c, .25f + .35f * row}, .062f, .2f - .03f * row + odd, base, blend(base, OATMEAL, .7f));
        }
    globe(&h, (V){0, .01f, 0}, (V){.158f, .142f, .15f}, 9, 16, dogFace);
    nape(&h, (V){.158f, .142f, .15f}, dogFace, .048f, .16f, OATMEAL);
    for (int k = -1; k <= 1; k += 2) {
        globe(&h, (V){.085f * k, -.045f, .045f}, (V){.082f, .074f, .09f}, 6, 10, dogFace);
        for (int i = 0; i < (detail > .6f ? 4 : 2); i++)
            tuft(&h, (V){(.148f - .008f * i) * k, .0f - .034f * i, .02f - .01f * i}, (V){.8f * k, -.6f - .25f * i, -.35f}, (V){.8f * k, 0, .6f}, .034f, .095f, lit(FAWN, outward(&h, (V){.8f * k, 0, .5f})), OATMEAL);
        // Ears like two folded gloves
        float up = b->prick * .02f, swing = b->prick * .012f;
        Hoop ear[4] = {{{.098f * k, .112f, -.02f}, .034f, .018f, .018f}, {{(.152f + swing) * k, .118f + up, -.01f}, .04f, .015f, .015f}, {{(.186f + swing) * k, .06f + up, .012f}, .036f, .012f, .012f}, {{(.186f + swing * 2) * k, -.022f + up, .034f}, .013f, .007f, .007f}};
        pelt(&h, ear, 4, 2, 7, (V){.3f * k, .2f, 1}, dogEar);
        float shut = clamp(b->shut, 0, 1);
        eyeball(&h, &(Eye){.at = {.063f * k, .033f, .121f}, .gaze = {.22f * k - .2f * b->yaw, .02f, 1}, .r = .0265f, .pupil = .5f, .iris = 1.1f, .upper = .14f + .86f * shut, .lower = .08f + .5f * shut, .white = 0xe8ddd2, .light = 0xc98238, .dark = 0x5a3018, .lid = 0x4a3a3c});
    }
    float open = clamp(ball ? .75f : b->gape, 0, 1.3f);
    // From under her chin upward, so that the tongue's between the two halves
    Frame jaw = joint(&h, (V){0, -.058f, .06f}, 0, -.42f * open, 0);
    Hoop low[4] = {{{0, -.012f, 0}, .055f, .016f, .024f}, {{0, -.014f, .07f}, .05f, .012f, .022f}, {{0, -.012f, .13f}, .038f, .01f, .018f}, {{0, -.008f, .16f}, .02f, .007f, .01f}};
    pelt(&jaw, low, 4, 1, 9, (V){0, 1, 0}, dogMuzzle);
    if (open > .12f && !ball) {
        float hang = b->pant, puff = .012f * sinf(t * 11) * hang;
        Hoop lick[5] = {{{0, .004f, .02f}, .028f, .006f, .006f}, {{0, .008f, .09f}, .031f, .007f, .007f}, {{0, .002f, .15f}, .031f, .007f, .007f}, {{.004f, -.03f * hang + puff, .178f}, .029f, .007f, .007f}, {{.009f, -.085f * hang + puff, .178f}, .016f, .005f, .005f}};
        plainPelt(&jaw, lick, hang > .3f ? 5 : 3, 2, 7, (V){0, .7f, .7f}, TONGUE);
    }
    Hoop snout[5] = {{{0, -.022f, .08f}, .09f, .065f, .045f}, {{0, -.026f, .14f}, .076f, .05f, .042f}, {{0, -.03f, .19f}, .066f, .044f, .04f}, {{0, -.03f, .232f}, .054f, .038f, .036f}, {{0, -.026f, .256f}, .03f, .024f, .024f}};
    pelt(&h, snout, 5, 1, 12, (V){0, 1, 0}, dogMuzzle);
    bead(&h, (V){0, .001f, .254f}, (V){.034f, .024f, .02f}, 10, 0x1d181f);
    bead(&h, (V){-.008f, .015f, .266f}, (V){.011f, .005f, .006f}, 6, 0x8d8794); // Wet
    for (int k = -1; k <= 1; k += 2)
        bead(&h, (V){.016f * k, -.004f, .27f}, (V){.007f, .006f, .006f}, 6, 0x060508);
    if (ball)
        bead(&h, (V){0, -.075f, .215f}, (V){.075f, .075f, .075f}, 11, 0xe8483a);
}
static void dogBody(const Frame *f, const Bones *b, float t) {
    const V hint = {0, 1, -b->rear};
    pelt(f, b->back, BACKBONE, 2, 14, hint, dogCoat);
    float stir = .06f * sinf(t * 1.7f);
    for (int k = -1; k <= 1; k += 2)
        furry(f, b->back, BACKBONE, hint, dogCoat, &(Fur){.03f, .78f, k * 1.15f, k * 2.4f, 12, 4, .21f, .046f, .2f, {.08f * k, -1, -.45f}, .26f, stir});
    furry(f, b->back, BACKBONE, hint, dogCoat, &(Fur){.04f, .95f, -1.3f, 1.3f, 10, 8, .19f, .046f, .11f, {0, -.08f, -1}, .12f, .04f});
    furry(f, b->back, BACKBONE, hint, dogCoat, &(Fur){.76f, .98f, 2.1f, 4.2f, 3, 6, .19f, .058f, .4f, {0, -1, .15f}, .8f, .04f});
}
static void dogLegs(const Frame *f, const Bones *b) {
    static const float fore[4][2] = {{.1f, .12f}, {.088f, .09f}, {.066f, .066f}, {.054f, .046f}}, hind[4][2] = {{.115f, .16f}, {.1f, .115f}, {.062f, .064f}, {.054f, .046f}};
    for (int i = 0; i < 4; i++) {
        Hoop h[4];
        legHoops(b->leg[i], i < 2 ? fore : hind, h);
        pelt(f, h, 4, 2, 9, (V){0, .3f, 1}, dogLeg);
        V paw = b->leg[i][3];
        bead(f, add(paw, (V){0, 0, .02f}, 1), (V){.066f, .045f, .08f}, 9, 0xfff6e6);
        if (detail > .9f)
            for (int j = -1; j <= 1; j++) {
                bead(f, add(paw, (V){.034f * j, -.01f, .078f - .008f * abs(j)}, 1), (V){.023f, .027f, .026f}, 6, OATMEAL);
                bead(f, add(paw, (V){.034f * j, -.016f, .101f - .008f * abs(j)}, 1), (V){.007f, .008f, .01f}, 4, MASKBLACK);
            }
        for (int j = 0; j < 3; j++) { // Feathers down the backs of them
            V at = between3(b->leg[i][j < 2 ? 0 : 1], b->leg[i][j < 2 ? 1 : 2], j == 1 ? .85f : .45f);
            tuft(f, add(at, (V){0, 0, -.05f}, 1), (V){0, -1, -.45f}, (V){0, .2f, -1}, .055f, .16f, lit(j ? OATMEAL : FAWN, outward(f, (V){0, 0, -1})), OATMEAL);
        }
    }
}
static void dogBrush(const Frame *f, const Bones *b, float t) {
    static const float fat[TAIL] = {.062f, .07f, .075f, .07f, .055f, .02f};
    Hoop h[TAIL];
    for (int i = 0; i < TAIL; i++)
        h[i] = (Hoop){b->tail[i], fat[i], fat[i], fat[i]};
    V hint = {1, .01f, 0}; // It goes right over the top, so sideways is the only way that never changes
    pelt(f, h, TAIL, 2, 9, hint, dogPlume);
    for (int i = 0; i < sides(12); i++) { // And a plume under it
        float u = (i + 1.f) / (sides(12) + 1);
        int j = min((int)(u * (TAIL - 1)), TAIL - 2);
        V at = between3(b->tail[j], b->tail[j + 1], u * (TAIL - 1) - j), way = unit(add(b->tail[j + 1], b->tail[j], -1));
        for (int k = -1; k <= 1; k += 2)
            tuft(f, at, add((V){.35f * k + .05f * sinf(t * 2 + i), -.9f, 0}, way, .9f), (V){k, .3f, 0}, .06f, .2f, lit(FAWN, outward(f, (V){k, -.2f, 0})), OATMEAL);
    }
}
static void dogStand(Bones *b, const Sitter *s, float t) {
    DogGait gait = dogGait(s->pace);
    float go = clamp(s->pace, 0, 1.3f), ph = s->step, run = gait.run, amble = gait.amble, breath = .008f * sinf(t * 1.9f);
    float dip = .014f * amble * sinf(ph * 2) + .05f * run * sinf(ph), roll = .02f * amble * (1 - run) * sinf(ph);
    static const float r[BACKBONE][5] = {{-.45f, .52f, .07f, .06f, .09f}, {-.37f, .52f, .175f, .13f, .17f}, {-.18f, .5f, .2f, .15f, .185f}, {.03f, .5f, .215f, .165f, .2f}, {.2f, .53f, .21f, .17f, .215f}, {.32f, .6f, .175f, .15f, .19f}, {.4f, .68f, .13f, .125f, .15f}};
    spineOf(b, r);
    for (int i = 0; i < BACKBONE; i++) {
        float flex = (i - 3) / 3.f;
        b->back[i].at.y += dip * (1 + .8f * flex * run * cosf(ph)) + (i == 3 ? .035f * run * sinf(ph + 1) : 0);
        b->back[i].at.x += roll * (1 - .25f * i);
        b->back[i].w += i > 1 && i < 5 ? breath : 0;
    }
    static const float walk[4] = {.25f, .75f, 0, .5f}, trot[4] = {.5f, 0, 0, .5f}, dash[4] = {.42f, .52f, 0, .1f};
    float hurry = easy(.35f, .6f, go);
    for (int i = 0; i < 4; i++) {
        float k = i % 2 ? 1 : -1, beat = walk[i] + (trot[i] - walk[i]) * hurry, z, y;
        beat += (dash[i] - beat) * run;
        stride(ph + 2 * PI * (1 - beat), gait.down, gait.reach, (.085f + .06f * run) * amble, &z, &y);
        limbs(b, i, (V){.13f * k + roll, (i < 2 ? .45f : .47f) + dip, i < 2 ? .25f : -.31f}, (V){.115f * k, .045f + y, (i < 2 ? .27f : -.34f) + z}, i < 2 ? .175f : .22f, i < 2 ? .175f : .2f, i < 2 ? -1 : 1, .012f * k, .1f);
    }
    b->head = (V){roll * .6f, .81f + dip * .6f - .07f * run, .45f + .04f * run};
    b->nod = -.06f + .05f * amble * sinf(ph * 2 + .8f);
    b->lean = .06f * run * cosf(ph);
}
static void dogSit(Bones *b, float breath) {
    static const float r[BACKBONE][5] = {{-.4f, .12f, .1f, .07f, .1f}, {-.32f, .19f, .22f, .15f, .17f}, {-.2f, .28f, .235f, .165f, .19f}, {-.06f, .41f, .215f, .165f, .19f}, {.06f, .54f, .2f, .16f, .195f}, {.14f, .65f, .168f, .145f, .175f}, {.19f, .73f, .13f, .125f, .14f}};
    spineOf(b, r);
    b->back[3].w += breath, b->back[4].w += breath;
    b->rear = .75f;
    b->head = (V){0, .87f + breath * .5f, .25f};
    for (int k = -1; k <= 1; k += 2) {
        limbs(b, k > 0, (V){.13f * k, .47f, .14f}, (V){.11f * k, .045f, .2f}, .19f, .18f, -1, .01f * k, .1f);
        limbs(b, 2 + (k > 0), (V){.18f * k, .24f, -.2f}, (V){.21f * k, .045f, .08f}, .24f, .2f, 1, .03f * k, .05f);
    }
}
static void dogDown(Bones *b, float breath) { // Like a lion outside a library
    static const float r[BACKBONE][5] = {{-.5f, .17f, .09f, .08f, .1f}, {-.42f, .2f, .22f, .16f, .17f}, {-.24f, .23f, .255f, .18f, .21f}, {-.03f, .24f, .25f, .185f, .22f}, {.15f, .28f, .23f, .18f, .23f}, {.26f, .38f, .185f, .155f, .2f}, {.33f, .47f, .135f, .125f, .15f}};
    spineOf(b, r);
    for (int i = 1; i < 5; i++)
        b->back[i].t += breath, b->back[i].w += breath * .6f;
    b->head = (V){0, .61f + breath, .38f};
    for (int k = -1; k <= 1; k += 2) {
        limbs(b, k > 0, (V){.15f * k, .24f, .16f}, (V){.13f * k, .047f, .56f}, .22f, .24f, -1, .03f * k, .03f);
        limbs(b, 2 + (k > 0), (V){.18f * k, .2f, -.3f}, (V){.27f * k, .046f, -.08f}, .22f, .18f, 1, .04f * k, .03f);
    }
}
static void dogPose(Bones *b, const Sitter *s, float look, int mood) {
    float t = s->t, breath = .009f * sinf(t * 1.9f), glad = clamp(s->happy / 45.f, 0, 1), wag = (1 - glad) * .3f * sinf(t * 2.6f) + glad * sinf(t * 12);
    memset(b, 0, sizeof *b);
    b->pivot = .5f;
    b->shut = blink(t + .5f, 4.4f, .2f);
    b->prick = .4f * sinf(floorf(t * .7f) * 2.3f);
    b->yaw = look;
    b->gape = b->pant = glad || s->pace > .5f ? .6f + .2f * sinf(t * 11) : 0;
    b->cock = glad * .16f * sinf(t * 1.1f);
    float low = 0;
    switch (mood) {
    case TUMMY: { // Four feet in the air, and no shame at all
        dogStand(b, &(Sitter){.t = t}, t);
        b->tip = PI + .16f * sinf(t * 3.1f) * (.4f + .6f * glad), b->rise = -.3f;
        for (int i = 0; i < 4; i++) {
            float k = i % 2 ? 1 : -1, w = .05f * sinf(t * 5 + i * 1.7f) * (.4f + .6f * glad), kick = i == 3 ? glad * .06f * sinf(t * 24) : 0; // That one goes by itself
            limbs(b, i, (V){.13f * k, .42f, i < 2 ? .24f : -.3f}, (V){.17f * k + w, .14f + kick, i < 2 ? .4f : -.4f + kick}, .2f, .2f, i < 2 ? -1 : 1, .03f * k, .08f);
        }
        b->head = (V){.02f * wag, .68f, .5f};
        b->nod = .1f, b->yaw = .25f * sinf(t * 1.1f), b->cock = .12f * sinf(t * 2.2f);
        b->gape = .8f, b->pant = -.5f; // Down is up
        trail(b, (V){0, .54f, -.44f}, (V){.05f * wag, .64f, -.6f}, (V){.2f * wag, .72f, -.75f}, (V){.32f * wag, .7f, -.88f});
        return;
    }
    case DOG_NAP: {
        dogDown(b, breath * 1.5f);
        b->back[4].at.y -= .03f, b->back[5].at.y -= .12f, b->back[6].at.y -= .2f, b->back[6].at.z += .03f;
        b->head = (V){0, .215f + .5f * breath, .52f};
        b->yaw = 0, b->nod = -.05f, b->cock = 0, b->shut = 1;
        for (int k = 0; k < 2; k++)
            b->leg[k][3].x *= 1.5f, b->leg[k][2].x *= 1.5f;
        if (fmodf(t, 11) < 1.6f) // Rabbits
            b->leg[0][3].y += .015f * fabsf(sinf(t * 13)), b->prick = sinf(t * 20) * .6f;
        low = 1;
        break;
    }
    case LIE:
        dogDown(b, breath);
        b->yaw += look ? 0 : .5f * sinf(floorf(t * .27f) * 1.9f);
        low = .8f;
        break;
    case SIT_DOG:
        dogSit(b, breath);
        low = .9f;
        break;
    case GIVE_PAW:
        dogSit(b, breath);
        b->leg[1][3] = (V){.13f, .44f + .02f * sinf(t * 3), .5f}, b->leg[1][2] = (V){.13f, .39f + .02f * sinf(t * 3), .44f}, b->leg[1][1] = (V){.15f, .36f, .28f};
        b->cock = -.18f, b->gape = .4f, b->pant = .4f;
        low = .9f;
        break;
    case THUMP: { // That leg's nothing to do with her
        dogSit(b, breath);
        float go = sinf(t * 27) * easy(-.9f, -.4f, sinf(t * .9f));
        b->leg[3][3] = (V){.25f, .13f + .045f * go, .04f + .05f * go}, b->leg[3][2] = (V){.23f, .16f + .04f * go, -.03f + .03f * go};
        b->cock = .42f, b->nod = .14f, b->yaw = -.2f, b->shut = .7f, b->gape = .5f, b->pant = .7f, b->back[4].at.x = .02f, b->back[5].at.x = .035f;
        low = .9f;
        break;
    }
    case PLAY_BOW: { // This means "again"
        static const float r[BACKBONE][5] = {{-.42f, .56f, .07f, .06f, .09f}, {-.34f, .55f, .175f, .13f, .17f}, {-.18f, .47f, .2f, .15f, .185f}, {.02f, .36f, .215f, .165f, .2f}, {.18f, .27f, .21f, .17f, .2f}, {.3f, .27f, .175f, .15f, .17f}, {.38f, .33f, .13f, .125f, .14f}};
        spineOf(b, r);
        float hop = .02f * fabsf(sinf(t * 7));
        for (int i = 0; i < 4; i++) {
            float k = i % 2 ? 1 : -1;
            limbs(b, i, i < 2 ? (V){.14f * k, .25f, .2f} : (V){.13f * k, .5f + hop, -.29f}, i < 2 ? (V){.17f * k, .046f, .56f} : (V){.14f * k, .045f, -.31f}, .22f, .22f, i < 2 ? -1 : 1, .02f * k, i < 2 ? .04f : .1f);
        }
        b->head = (V){0, .44f + hop, .46f};
        b->nod = .22f, b->cock = .22f * sinf(t * 2.1f), b->gape = .7f, b->pant = .7f;
        wag = sinf(t * 13);
        break;
    }
    default:
        dogStand(b, s, t);
        if (s->pace < .06f && !glad)
            b->yaw += look ? 0 : .3f * sinf(floorf(t * .4f) * 1.7f);
        if (mood == EATING_DOG && s->pace < .06f) {
            b->back[5].at.y -= .08f, b->back[6].at = (V){0, .46f, .5f};
            b->head = (V){0, .3f + .016f * sinf(t * 10), .6f};
            b->nod = -.55f, b->yaw = .05f * sinf(t * 2), b->gape = .3f + .3f * sinf(t * 10), b->pant = 0;
        }
        if (mood == SHAKE_DOG) { // Stand back
            float w = sinf(t * 34);
            for (int i = 0; i < BACKBONE; i++)
                b->back[i].at.x += .028f * sinf(t * 34 - i * .7f);
            b->cock = .5f * w, b->prick = 3 * w, b->shut = 1, b->gape = .2f, b->yaw = 0;
        }
    }
    // Up, over, and down one side, like a big feathery question mark. Lying
    // down, it's more of a comma. Gladness starts at the tail and goes forward.
    V root = add(b->back[0].at, (V){0, .03f, .02f}, 1), swing = {.2f * wag, 0, 0};
    float up = 1 - low, sweep = .05f * wag * (.2f + .8f * glad);
    b->back[0].at.x += sweep, b->back[1].at.x += .6f * sweep;
    root.x += sweep;
    trail(b, root, add(root, (V){.4f * swing.x, .3f * up + .01f, -.14f - .12f * low}, 1), add(root, (V){swing.x + .24f * low, .42f * up - .06f * low, .02f - .3f * low}, 1), add(root, (V){1.3f * swing.x + .1f + .3f * low, .2f * up - .07f * low, .2f - .12f * low}, 1));
}
void bigDog(const Sitter *s) {
    static Kept kept[SITTINGS];
    static float looks[SITTINGS], when[SITTINGS];
    lookedAt(s->at, s->size);
#if defined(DF_IOS_PORT)
    dfGroomBegin(s,SASHA_PET);
#endif
    int mood = s->mood;
    if (s->pace > .06f)
        mood = mood == SHAKE_DOG ? SHAKE_DOG : STROLL; // Up on all fours, whatever she was doing
    else if (mood == STROLL || mood == AT_HEEL || mood == FETCHING || mood == BRINGING || mood == GREETING)
        mood = s->happy > 0 ? SIT_DOG : AT_HEEL;
    Bones want;
    dogPose(&want, s, easeLook(looks + s->who, s->look > 3 ? 0 : clamp(s->look, -.9f, .9f), s->t, when + s->who), mood);
    const Bones *b = settle(kept + s->who, &want, mood, s->t, mood == TUMMY ? .9f : mood == STROLL ? .16f : .45f); // Up and off before she's gone anywhere
    Frame f = whole(s, b);
    dogBody(&f, b, s->t);
    dogLegs(&f, b);
    dogBrush(&f, b, s->t);
    // Her collar goes round the neck, wherever that's got to
    V n = between3(b->back[5].at, b->back[6].at, .8f), up = unit(add(b->back[6].at, b->back[5].at, -1));
#if defined(DF_IOS_PORT)
    if (!dfSashaTag(&f,n,up))
#endif
    {
        rod(&f, add(n, up, -.022f), add(n, up, .022f), .172f, .162f, sides(14), COLLAR);
        V tag = add(add(n, up, .0f), (V){0, -.075f - .13f * up.z, .232f - .17f * up.z}, 1);
        bead(&f, tag, (V){.036f, .038f, .014f}, 9, 0xffcf55);
    }
    dogHead(&f, b, s->t, s->ball);
#if defined(DF_IOS_PORT)
    dfGroomEnd();
#endif
}
