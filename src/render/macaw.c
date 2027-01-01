#include <string.h>
#include "petlook.h"
#if defined(DF_IOS_PORT)
#include "DFGroom.h"
#endif

// Stellum. Blue on top, gold underneath, a white face with little black lines
// on it, and a beak that could open a tin. The whole bird's built sitting up,
// and leans forward to fly.
enum { MACAW = 0x1f8ee0, MACAWLIT = 0x4cc0f2, MACAWDEEP = 0x1a55b4, MACAWGOLD = 0xffb71c, MACAWSUN = 0xffd658, BROW = 0x6cc254, BIB = 0x1b2029, BEAK = 0x27252d, CHEEK = 0xfdf8f0, BIRDFOOT = 0x5b5861 };
typedef struct { // All of these go smoothly from one thing to the next
    float bob, sway, lean, tip, puff, yaw, nod, cock, gape, shut, left, right, fan, foot, foot2, air, out, blush;
} Bird;
static const V erect = {0, .75f, -1};

static Color birdCoat(V at, V out, float u) {
    (void)at;
    Color blue = blend(MACAWLIT, MACAW, easy(1, .55f, u)), gold = blend(MACAWGOLD, MACAWSUN, easy(.35f, .8f, u));
    blue = blend(blue, MACAWDEEP, easy(.35f, .05f, u) * .5f);
    return blend(blue, gold, easy(-.02f, .16f, out.z + .12f * fabsf(out.x)));
}
static Color birdHead(V at, V out, float u) {
    (void)u;
    Color c = blend(MACAWLIT, BROW, easy(.015f, .055f, at.z) * easy(.02f, .05f, at.y));
    c = blend(c, MACAWGOLD, easy(-.012f, -.045f, at.y) * easy(.05f, -.02f, at.z) * easy(-.95f, -.5f, out.z)); // The sides of the neck
    return blend(c, BIB, easy(-.03f, -.055f, at.y) * easy(.0f, .035f, at.z));
}
static Color birdWing(V at, V out, float u) {
    (void)at, (void)out;
    return blend(blend(MACAWLIT, MACAW, easy(.05f, .4f, u)), MACAWDEEP, easy(.45f, .95f, u));
}
static Color birdBeak(V at, V out, float u) {
    (void)at;
    return blend(BEAK, 0x6c6977, easy(.35f, 1, out.y) * easy(1, .3f, u));
}
// One feather. Blue if you're above it, and gold if you're not.
static void feather(const Frame *f, V root, V tip, V out, float width, Color a, Color b) {
#if defined(DF_IOS_PORT)
    if (dfPinion(f,root,tip,out,width,a,b,MACAWGOLD)) return;
#endif
    V way = add(tip, root, -1), side = unit(cross3(unit(way), out));
    for (int k = 0; k < 2; k++) {
        V o = add(root, out, k ? -.0025f : .0025f), n = {k ? -out.x : out.x, k ? -out.y : out.y, k ? -out.z : out.z};
        Color p = lit(k ? MACAWGOLD : a, outward(f, n)), q = lit(k ? 0xe39a1c : b, outward(f, n)), edge = shade(blend(p, q, .7f), .92f);
        V r0 = to(f, add(o, side, -.45f * width)), r1 = to(f, add(o, side, .45f * width)), m = add(o, way, .72f), e = to(f, add(o, way, 1));
        V m0 = to(f, add(m, side, -width)), m1 = to(f, add(m, side, width));
        quad3(r0, r1, m1, m0, p, p, q, edge);
        tri3(m0, m1, e, edge, q, q);
    }
}
static void openWing(const Frame *f, int k, float up, float hand, float open) {
    // Shoulder, elbow, wrist and fingertip. Ahead is up the bird, because of
    // how it's built, and up is out behind.
    V p[4] = {{.07f * k, .315f, -.02f}};
    float a[3] = {up, up * .85f + .12f, up * .6f - hand}, len[3] = {.13f, .15f, .19f}, fore[3] = {-.1f, .42f, -.1f};
    for (int i = 0; i < 3; i++) {
        V d = unit((V){k * cosf(a[i]) * (.25f + .75f * open), fore[i] * open - (1 - open), -sinf(a[i])});
        p[i + 1] = add(p[i], d, len[i]);
    }
    int n = detail > .6f ? 13 : 8;
    for (int layer = 0; layer < 2; layer++) // Long ones, and the short ones that cover their roots
        for (int i = layer; i < n; i += 1 + (layer && detail < .9f)) {
            float u = 3 * (i + .5f) / n;
            int j = min((int)u, 2);
            V at = between3(p[j], p[j + 1], u - j), along = unit(add(p[j + 1], p[j], -1)), back = {0, -1, .04f}, out = unit(cross3(along, back));
            if (out.z > 0)
                out = (V){-out.x, -out.y, -out.z};
            float turn = easy(1.4f, 3.1f, u) * 1.05f * open, reach = (layer ? .1f : .19f + .13f * easy(.8f, 2.6f, u) - .05f * easy(2.7f, 3, u));
            V way = unit(add((V){0, -cosf(turn), 0}, along, sinf(turn) + .12f * u * open));
            at = add(at, out, layer ? .012f : .002f * (i % 2));
            feather(f, at, add(at, way, reach), out, layer ? .028f : .031f, layer ? MACAWLIT : u > 1.7f ? MACAWDEEP : MACAW, layer ? MACAW : u > 1.7f ? 0x173f8c : MACAWDEEP);
        }
    for (int i = 0; i < 3; i++)
        rod(f, p[i], p[i + 1], .024f - .006f * i, .02f - .006f * i, sides(6), i ? MACAW : MACAWLIT);
}
static void shutWing(const Frame *f, int k, float puff, float out) {
    float w = .078f + .012f * puff + .035f * out;
    Hoop h[5] = {{{w * .7f * k, .345f, .0f}, .018f, .022f, .025f}, {{w * k, .3f, .0f}, .03f, .048f, .05f}, {{w * 1.06f * k, .21f, -.02f}, .026f, .05f, .052f}, {{w * .8f * k, .1f, -.055f}, .018f, .036f, .04f}, {{w * .5f * k, .02f, -.09f}, .008f, .016f, .018f}};
    const V ahead = {0, 0, 1};
    pelt(f, h, 5, 2, 8, ahead, birdWing);
    furry(f, h, 5, ahead, birdWing, &(Fur){.08f, .72f, k * .35f, k * 2.7f, 6, 4, .078f, .026f, .05f, {0, 0, 1}, .13f, 0});
    for (int i = 0; i < 5; i++) { // The long ones, crossed over the tail
        V root = {w * (.95f - .05f * i) * k, .17f - .02f * i, -.045f - .01f * i};
        feather(f, root, (V){w * (.45f - .12f * i) * k, -.055f - .022f * i, -.125f - .012f * i}, (V){.75f * k, .1f, -.65f}, .021f, i % 2 ? MACAWDEEP : 0x1f6ac8, 0x173f8c);
    }
}
static void birdFeet(const Frame *f, const Bird *b, float t, bool eating) {
    for (int k = -1; k <= 1; k += 2) {
        float up = k > 0 ? b->foot : b->foot2;
        bead(f, (V){.043f * k, .104f, .006f}, (V){.036f + .008f * b->puff, .05f, .044f}, 9, 0xf4ae1e);
        for (int i = 0; i < 3; i++) // Fluffy trousers
            tuft(f, (V){(.03f + .013f * i) * k, .1f, .046f - .006f * i}, (V){.1f * k, -1, .05f}, (V){.2f * k, 0, 1}, .02f, .062f, 0xf0ab1c, 0xffc84a);
        if (b->air > .5f) { // Tucked up
            rod(f, (V){.036f * k, .09f, .05f}, (V){.034f * k, .035f, .075f}, .016f, .013f, 5, BIRDFOOT);
            continue;
        }
        V knee = {.045f * k, .075f + .05f * up, .022f + .06f * up}, heel = {.042f * k, .026f + (eating ? .23f : .045f) * up, (eating ? .14f : .05f) * up};
        rod(f, knee, heel, .02f, .015f, 6, BIRDFOOT);
        for (int i = 0; i < 4; i++) { // Two toes in front and two behind, like the rest of the family
            float z = i < 2 ? .05f : -.036f, x = i % 2 ? .021f : -.019f, curl = .02f * up;
            V mid = add(heel, (V){x, -.004f, z * (1 - .3f * up)}, 1), end = add(heel, (V){x * 1.15f, -.034f + curl, z * 1.25f * (1 - .5f * up)}, 1);
            rod(f, heel, mid, .0125f, .011f, 5, i < 2 ? 0x6b6872 : BIRDFOOT);
            rod(f, mid, end, .0105f, .0028f, 4, 0x2d2b34);
        }
        if (eating && up > .5f)
            bead(f, add(heel, (V){-.012f, .026f + .006f * sinf(t * 9), .03f}, 1), (V){.026f, .032f, .026f}, 8, 0xa8683a);
    }
}
static void birdFace(const Frame *body, const Bird *b, float t) {
    Frame h = joint(body, (V){0, .408f, .03f}, b->yaw, b->nod, b->cock);
    globe(&h, (V){0, 0, 0}, (V){.072f + .006f * b->puff, .076f + .005f * b->puff, .082f}, 9, 15, birdHead);
    for (int i = 0; i < 7; i++) // Feathers on top, which go up when Stellum's pleased
        tuft(&h, (V){.022f * (i % 3 - 1), .066f - .006f * (i % 2), -.008f - .013f * (i / 2)}, (V){.15f * (i % 3 - 1), .1f + 1.1f * b->puff, -1}, (V){0, 1, .2f}, .016f, .055f, lit(MACAWLIT, outward(&h, (V){0, .9f, -.2f})), MACAW);
    float open = clamp(b->gape, 0, 1.2f);
    for (int k = -1; k <= 1; k += 2) {
        bead(&h, (V){.041f * k, -.008f, .036f}, (V){.037f, .046f, .046f}, 11, blend(CHEEK, 0xf7a5a0, b->blush));
        if (detail > .6f)
            for (int i = 0; i < 4; i++) { // Little black feathers in rows. No two macaws have the same ones
                V a = {.0775f * k, -.027f + .0035f * i, .014f + .0125f * i}, e = {.0765f * k, -.012f - .001f * i, .021f + .0135f * i};
                rod(&h, a, e, .0021f, .0014f, 3, BIB);
            }
        float shut = clamp(b->shut, 0, 1);
        eyeball(&h, &(Eye){.at = {.063f * k, .014f, .034f}, .gaze = {k, .06f, .42f}, .r = .0185f, .pupil = .42f + .16f * sinf(t * 2.7f) * sinf(t * .61f), .iris = 1.05f, .upper = .1f + .9f * shut, .lower = .06f + .6f * shut, .white = 0x3a3540, .light = 0xfff0a0, .dark = 0xe8c04a, .lid = 0xe9ded2});
    }
    const V over = {0, .5f, 1};
    Frame jaw = joint(&h, (V){0, -.022f, .05f}, 0, -.5f * open, 0);
    Hoop low[3] = {{{0, -.01f, 0}, .03f, .016f, .024f}, {{0, -.014f, .035f}, .024f, .01f, .024f}, {{0, -.004f, .056f}, .013f, .005f, .011f}};
    pelt(&jaw, low, 3, 2, 8, (V){0, 1, 0}, birdBeak);
    if (open > .15f)
        bead(&jaw, (V){0, .004f, .028f}, (V){.013f, .008f, .022f}, 7, 0x6a4a56);
    Hoop hook[5] = {{{0, .012f, .06f}, .032f, .031f, .032f}, {{0, .014f, .092f}, .029f, .031f, .029f}, {{0, -.003f, .119f}, .022f, .024f, .021f}, {{0, -.034f, .132f}, .013f, .014f, .013f}, {{0, -.062f, .123f}, .003f, .003f, .003f}};
    pelt(&h, hook, 5, 2, 10, over, birdBeak);
    for (int k = -1; k <= 1; k += 2)
        bead(&h, (V){.014f * k, .042f, .085f}, (V){.005f, .004f, .005f}, 5, 0x0d0c12);
}
static void glideTo(Bird *now, const Bird *want, float dt) {
    float k = dt < 0 || dt > .5f ? 1 : 1 - expf(-dt * 9);
    float *a = (float *)now;
    const float *b = (const float *)want;
    for (unsigned i = 0; i < sizeof(Bird) / sizeof(float); i++)
        a[i] += (b[i] - a[i]) * k;
}
void macaw(const Sitter *s) {
    static Bird kept[SITTINGS];
    static float when[SITTINGS];
    lookedAt(s->at, s->size);
#if defined(DF_IOS_PORT)
    dfGroomBegin(s,STELLUM_PET);
#endif
    float t = s->t, seen = s->look > 3 ? 0 : clamp(s->look, -1.5f, 1.5f), tick = floorf(t * .8f), bird = sinf(tick * 2.4f);
    Bird w = {.yaw = s->look > 3 ? .8f * bird : seen + .3f * bird, .cock = .32f * sinf(tick * 1.7f), .shut = blink(t + 1, 3.7f, .16f), .lean = -.05f};
    switch (s->mood) { // Birds don't look round slowly. They look, and then they look again
    case TALKING:
        w.gape = .5f + .5f * sinf(t * 16), w.bob = .5f * fabsf(sinf(t * 7)), w.cock = .3f * sinf(t * 3.1f), w.puff = .5f, w.nod = .15f * sinf(t * 7), w.yaw = seen;
        break;
    case PREEN: // Every feather, one at a time. There are a lot of them
        w.yaw = 2.35f + .1f * sinf(t * 1.3f), w.nod = -.55f + .16f * sinf(t * 10), w.cock = .3f, w.puff = .8f, w.gape = .25f + .2f * sinf(t * 20), w.shut = .45f, w.out = .5f;
        break;
    case DANCE:
        w.sway = sinf(t * 5.2f), w.bob = fabsf(sinf(t * 5.2f)), w.foot = fmaxf(0, -w.sway), w.foot2 = fmaxf(0, w.sway), w.cock = -.4f * w.sway, w.yaw = seen, w.nod = .25f * sinf(t * 10.4f), w.puff = .7f, w.out = .8f, w.fan = .5f;
        break;
    case STRETCH: { // One wing and the leg on the same side, and then a good shake
        float u = fmodf(t, 5);
        w.left = easy(0, .6f, u) * easy(3.2f, 2.7f, u), w.right = easy(3.3f, 3.7f, u) * easy(4.8f, 4.5f, u), w.fan = .8f * (w.left + w.right), w.lean = .12f * w.left, w.foot2 = 0;
        w.puff = w.right, w.left = fmaxf(w.left, w.right), w.gape = .4f * w.right;
        break;
    }
    case NIBBLING:
        w.foot = 1, w.nod = -.3f + .06f * sinf(t * 9), w.yaw = .12f, w.gape = .35f + .3f * sinf(t * 9), w.cock = .1f, w.puff = .3f;
        break;
    case UPSIDE_DOWN:
        w.tip = PI, w.yaw = .5f * sinf(t * 1.4f), w.nod = .35f, w.cock = .3f * sinf(t * .9f), w.gape = .2f, w.fan = .3f, w.lean = .12f * sinf(t * 2.2f);
        break;
    case RUFFLE: { // Up like a pine cone, a shake, and smooth again
        float u = fmodf(t, 4), big = easy(.2f, 1, u) * easy(2.9f, 2.3f, u), shake = big * easy(1.1f, 1.4f, u) * sinf(t * 38);
        w.puff = 2.2f * big, w.out = 1.2f * big, w.fan = .6f * big, w.cock = .35f * shake, w.sway = .35f * shake, w.yaw = 0, w.shut = big;
        break;
    }
    case BLUSHING:
        w.blush = 1, w.puff = .9f, w.nod = -.22f, w.cock = .34f, w.yaw = .4f * seen, w.shut = .35f + .3f * sinf(t * 1.2f), w.sway = .3f * sinf(t * 1.6f);
        break;
    case BOWING: // Just there. No, there
        w.lean = -.42f, w.nod = -.75f, w.yaw = .5f * seen, w.puff = 1.5f, w.shut = .8f, w.cock = .3f * sinf(t * 1.3f);
        break;
    case BIRD_NAP: // Backward, with one foot put away for later
        w.yaw = 2.75f, w.nod = -.42f, w.shut = 1, w.puff = 1, w.foot = .9f, w.cock = 0, w.lean = 0;
        break;
    }
    float air = s->flying;
    if (air > 0) {
        float land = easy(16, 0, air), away = easy(FLIGHT_TICKS - 10, FLIGHT_TICKS, air);
        w = (Bird){.air = 1, .lean = -1.2f + .95f * land + .5f * away, .nod = .95f - .8f * land - .4f * away, .fan = .35f + .65f * land, .left = 1, .right = 1};
    }
    Bird *b = kept + s->who;
    glideTo(b, &w, t - when[s->who]);
    when[s->who] = t;
    if (air > 0)
        b->air = b->left = b->right = 1;

    Frame f = stood(s->at, s->turn, s->size), q = joint(&f, (V){.03f * b->sway, -.065f * b->tip / PI, 0}, 0, 0, b->tip + .1f * b->sway * (1 - b->air));
    Frame feet = q;
    if (b->air > .5f)
        q = joint(&q, (V){0, .1f + .03f * sinf(t * 21 + 2), 0}, 0, b->lean, 0), q.o = to(&q, (V){0, -.15f, 0}), feet = q;
    else
        q = joint(&q, (V){0, .1f - .04f * b->bob, 0}, 0, b->lean, 0), q.o = to(&q, (V){0, -.1f, 0});
    float fat = .012f * b->puff + .002f * sinf(t * 2.1f);
    Hoop h[7] = {{{0, .055f, -.075f}, .024f, .02f, .02f}, {{0, .1f, -.05f}, .062f + fat, .045f, .055f}, {{0, .17f, -.022f}, .092f + fat, .068f + fat, .083f + fat}, {{0, .25f, -.004f}, .097f + fat, .072f + fat, .084f + fat}, {{0, .315f, .004f}, .084f + fat, .064f + fat, .072f + fat}, {{0, .365f, .014f}, .067f + fat, .056f + fat, .06f + fat}, {{0, .4f, .024f}, .056f, .05f, .05f}};
    pelt(&q, h, 7, 2, 14, erect, birdCoat);
    for (int i = 0, n = sides(14); i < n; i++) { // Breast feathers, just the edges of them
        float a = PI + (i % 5 - 2) * .42f, u = .84f - .16f * (i / 5) - .03f * (i % 2);
        V out, p = skin(h, 7, u, a, erect, &out);
        tuft(&q, p, (V){0, -1, .1f + .5f * b->puff}, out, .026f, .07f, lit(birdCoat(p, out, u), outward(&q, out)), blend(MACAWGOLD, MACAWSUN, .8f));
    }
    // A tail that's longer than the rest of the bird, and steers
    for (int i = 0; i < 7; i++) {
        float x = i - 3, len = .5f - .055f * fabsf(x), spread = x * (.05f + .13f * b->fan), swing = .05f * b->sway + .02f * sinf(t * 1.1f);
        V root = {.008f * x, .075f, -.07f - .003f * (3 - fabsf(x))}, way = unit((V){spread + swing, -1, -.4f + .32f * b->air});
        feather(&q, root, add(root, way, len), unit((V){.1f * x, .3f, -1}), .021f + .008f * b->fan, i == 3 ? 0x2a9cec : i % 2 ? MACAW : MACAWDEEP, MACAWDEEP);
    }
    float beat = t * 21;
    for (int k = -1; k <= 1; k += 2) {
        float open = k < 0 ? b->left : b->right;
        if (open < .06f)
            shutWing(&q, k, b->puff, b->out);
        else if (air > 0)
            openWing(&q, k, .15f + .75f * sinf(beat), .5f * cosf(beat), .82f + .18f * -cosf(beat)); // The hand follows the arm
        else
            openWing(&q, k, .12f + .05f * sinf(t * 2), .1f, open);
    }
    birdFeet(&feet, b, t, s->mood == NIBBLING);
    birdFace(&q, b, t);
#if defined(DF_IOS_PORT)
    dfGroomEnd();
#endif
}
