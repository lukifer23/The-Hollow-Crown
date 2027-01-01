#include "petlook.h"
#if defined(DF_IOS_PORT)
#include "DFGroom.h"
#endif

// Andarna. All of a hand high, and she's had to look up at everybody her whole
// life, so she's had time to think about them.
enum { SUNYELLOW = 0xf9cf3e, SUNPALE = 0xfff0b8, SUNDEEP = 0xe0952a, DRAGONBLUE = 0x2f86d6, DRAGONSKY = 0x86d0f4, SEABLUE = 0x1f5aa6, SPECTACLE = 0x4a2f56 };
enum { LONG = 11 };
static Color sageHide(V at, V out, float u) { // Blue, right across, like somebody signed her
    Color c = blend(SUNYELLOW, SUNDEEP, easy(.3f, 1, out.y) * .35f);
    float bar = easy(.35f, .95f, cosf(u * 62 + 2.6f * fabsf(at.x) * (u > .45f ? 9 : 0)));
    c = blend(c, DRAGONBLUE, bar * easy(.05f, .4f, out.y) * .95f);
    if (u > .5f) // A row of pale windows down each side
        c = blend(c, DRAGONSKY, easy(.45f, .75f, fabsf(out.x)) * easy(.1f, .3f, out.y) * easy(.2f, .9f, -cosf(u * 62)) * .9f);
    return blend(c, SUNPALE, easy(-.05f, -.5f, out.y));
}
static Color sageHead(V at, V out, float u) {
    Color c = blend(SUNYELLOW, SUNDEEP, easy(.5f, 1, out.y) * .3f);
    c = blend(c, DRAGONBLUE, easy(.012f, .0f, fabsf(fabsf(at.x) - .03f - .1f * (1 - u) * .3f)) * easy(.3f, .7f, out.y) * easy(.75f, .5f, u) * .9f);
    return blend(c, SUNPALE, easy(.1f, -.4f, out.y));
}
static Color sageLimb(V at, V out, float u) {
    (void)at;
    Color c = blend(SUNYELLOW, DRAGONBLUE, easy(.4f, .9f, cosf(u * 17 - 1.2f)) * easy(-.2f, .3f, out.y) * .85f);
    return blend(c, SUNPALE, easy(-.1f, -.7f, out.y));
}
static void spike(const Frame *f, V root, V way, float w, float len, Color a, Color b) {
#if defined(DF_IOS_PORT)
    if (dfBeard(f,root,way,w,len,a,b)) return;
#endif
    way = unit(way);
    V side = unit(cross3(way, (V){0, 1, .01f})), up = cross3(side, way), tip = to(f, add(root, way, len));
    V l = to(f, add(root, side, -w)), r = to(f, add(root, side, w)), m = to(f, add(root, up, up.y < 0 ? -w : w));
    Color c = lit(a, outward(f, (V){0, .8f, 0})), d = lit(b, outward(f, (V){0, .8f, 0}));
    tri3(l, m, tip, c, shade(c, 1.05f), d);
    tri3(m, r, tip, shade(c, 1.05f), shade(c, .86f), shade(d, .9f));
}
void beardedSage(const Sitter *s) {
    static float looks[SITTINGS], when[SITTINGS], beards[SITTINGS], arms[SITTINGS];
    lookedAt(s->at, s->size);
#if defined(DF_IOS_PORT)
    dfGroomBegin(s,ANDARNA_PET);
#endif
    float t = s->t, dt = t - when[s->who], ease = dt < 0 || dt > .5f ? 1 : 1 - expf(-dt * 6);
    float look = easeLook(looks + s->who, s->look > 3 ? .35f * sinf(floorf(t * .3f) * 2.2f) : clamp(s->look, -.8f, .8f), t, when + s->who);
    float full = beards[s->who] += (.3f + .7f * clamp(s->puff / 40, 0, 1) - beards[s->who]) * ease;
    float hello = arms[s->who] += ((s->wave > 0) - arms[s->who]) * ease;
    Frame f = stood(s->at, s->turn, s->size);
    float breath = .005f * sinf(t * 1.2f), u = fmodf(t, 11);
    float press = (u < 2.1f ? sinf(u / 2.1f * PI) * fabsf(sinf(u * 4.5f)) : 0) * (1 - hello); // Three push-ups. She does them every day
    float up = .034f * press + .02f * clamp(s->puff / 40, 0, 1), curl = .1f * sinf(t * .8f);
    // From the end of her tail to the back of her neck
    Hoop h[LONG];
    for (int i = 0; i < 6; i++) {
        float k = 1 - i / 5.f, a = 2.5f * k + curl * k * 3;
        h[i] = (Hoop){{.17f * k * sinf(a), .02f + .055f * (1 - k), -.25f - .34f * k * cosf(a * .55f)}, .007f + .05f * (1 - k), .007f + .036f * (1 - k), .006f + .036f * (1 - k)};
    }
    h[6] = (Hoop){{0, .08f + .3f * up, -.18f}, .105f, .055f + breath, .055f};
    h[7] = (Hoop){{0, .087f + .6f * up, -.07f}, .142f + breath, .062f + breath, .062f};
    h[8] = (Hoop){{0, .098f + up, .045f}, .118f, .058f, .06f};
    h[9] = (Hoop){{0, .135f + up, .13f}, .08f, .052f, .056f};
    h[10] = (Hoop){{0, .18f + up, .185f}, .062f, .048f, .05f};
    const V hint = {0, 1, 0};
    pelt(&f, h, LONG, 3, 13, hint, sageHide);
    for (int row = 0; row < 2; row++) // A fringe of soft little spikes down each side. They tickle
        for (int i = 0, n = sides(13); i < n; i++) {
            float along = .5f + .43f * (i + .5f * row) / n;
            for (int k = -1; k <= 1; k += 2) {
                V out, p = skin(h, LONG, along, k * (1.62f - .24f * row), hint, &out);
                spike(&f, add(p, out, -.004f), (V){k, .12f + .3f * row, -.55f}, .0085f, .036f - .008f * row, SUNYELLOW, i % 3 == 1 ? DRAGONSKY : SUNPALE);
            }
        }
    for (int i = 0; i < sides(9); i++) { // And smaller ones over her shoulders
        V out, p = skin(h, LONG, .86f + .05f * (i % 3), (i - 4) * .3f, hint, &out);
        spike(&f, p, (V){out.x, .7f, -.7f}, .0075f, .022f, SUNYELLOW, SUNPALE);
    }
    for (int i = 0; i < 4; i++) { // Elbows out, and very small hands
        float k = i % 2 ? 1 : -1, rise = i < 2 ? up : .3f * up;
        V top = {.082f * k, .085f + rise, i < 2 ? .085f : -.17f}, elbow = {.175f * k, .088f + rise * .8f, i < 2 ? .055f : -.115f}, hand = {(i < 2 ? .185f : .205f) * k, .014f, i < 2 ? .135f : -.17f};
        float w = i == 1 ? hello : 0;
        if (w > 0) { // Hello. Round, and round, with no hurry in it
            float a = t * 2.6f;
            elbow = between3(elbow, (V){.17f, .13f, .1f}, w);
            hand = between3(hand, (V){.2f + .035f * cosf(a), .225f + .035f * sinf(a), .15f}, w);
        }
        Hoop l[4] = {{top, .034f, .034f, .034f}, {elbow, .029f, .029f, .029f}, {between3(elbow, hand, .8f), .018f, .018f, .018f}, {hand, .019f, .013f, .012f}};
        pelt(&f, l, 4, 2, 7, (V){.0f, .3f, 1}, sageLimb);
        for (int j = -2; j <= 2; j++) {
            if (detail < .9f && j % 2)
                continue;
            V way = w > .5f ? (V){.45f * j, 1, .2f} : (V){.42f * j + .25f * k, -.12f, i < 2 ? 1 : .75f}, mid = add(hand, unit(way), .026f), end = add(mid, unit(add(way, (V){0, -.6f, 0}, 1 - w)), .014f);
            rod(&f, hand, mid, .0078f, .006f, 4, SUNYELLOW);
            rod(&f, mid, end, .0052f, .0012f, 3, 0x6b4a34);
        }
    }

    float nod = .06f * fmaxf(0, sinf(t * 3.2f)) * (fmodf(t, 7) < 2), wise = .14f * sinf(t * .37f);
    Frame q = joint(&f, (V){0, .208f + up + breath, .215f}, look, .06f + nod + .12f * press, wise);
    Hoop head[6] = {{{0, .004f, -.07f}, .06f, .042f, .04f}, {{0, .008f, -.03f}, .098f, .05f, .044f}, {{0, .008f, .02f}, .09f, .051f, .042f}, {{0, .001f, .07f}, .06f, .038f, .034f}, {{0, -.006f, .11f}, .036f, .024f, .024f}, {{0, -.008f, .128f}, .018f, .013f, .014f}};
    // The beard. When she means it, it's twice the size and very blue
    for (int row = 0; row < 3; row++)
        for (int i = 0, n = sides(12); i < n; i++) {
            float a = (i + .5f * (row % 2) - (n - 1) * .5f) * 3.3f / n, r = .088f - .014f * row;
            V root = {r * sinf(a), -.026f - .013f * row, .74f * r * cosf(a) - .012f - .01f * row};
            Color tip = blend((i + row) % 3 ? SUNPALE : DRAGONSKY, (i + row) % 2 ? DRAGONBLUE : SEABLUE, easy(.45f, .85f, full));
            spike(&q, root, (V){sinf(a) * (.35f + .75f * full), -1, cosf(a) * (.1f + .7f * full)}, .0115f, .032f + .06f * full * (1 - .22f * fabsf(a)), blend(SUNYELLOW, DRAGONBLUE, easy(.5f, 1, full) * .8f), tip);
        }
    pelt(&q, head, 6, 3, 15, hint, sageHead);
    for (int row = 0; row < 2; row++) // A crown, of a sort, at the back
        for (int i = 0; i < 9; i++) {
            float a = PI + (i - 4) * .36f;
            spike(&q, (V){.08f * sinf(a), .024f + .016f * row, .06f * cosf(a) - .008f + .022f * row}, (V){sinf(a), .35f + .3f * row, cosf(a)}, .011f, .042f - .012f * row, i % 2 ? DRAGONBLUE : SUNYELLOW, i % 2 ? DRAGONSKY : SUNPALE);
        }
    float doze = fmaxf(blink(t + 2, 5.1f, .9f), .55f * easy(.6f, 1, sinf(t * .21f)));
    for (int k = -1; k <= 1; k += 2) {
        eyeball(&q, &(Eye){.at = {.063f * k, .026f, .038f}, .gaze = {.85f * k, .16f, .62f}, .r = .0265f, .pupil = .55f, .iris = 1.12f, .upper = .16f + .84f * doze, .lower = .1f + .6f * doze, .white = SUNDEEP, .light = 0xffb43c, .dark = 0xb4561c, .lid = 0xf1bd38});
        for (int i = 0; i < 4; i++) // Eyebrows. They've been places
            spike(&q, (V){(.05f + .008f * i) * k, .052f, .052f - .022f * i}, (V){.55f * k, 1, -.4f}, .007f, .016f + .003f * (i % 2), DRAGONBLUE, DRAGONSKY);
        bead(&q, (V){.0145f * k, .004f, .124f}, (V){.004f, .003f, .004f}, 5, 0x8a5a1c);
        // Always just about to smile
        V smile[4] = {{.001f * k, -.013f, .1345f}, {.03f * k, -.0125f, .1185f}, {.061f * k, -.012f, .077f}, {.0885f * k, .001f, .038f}};
        for (int i = 0; i < 3; i++)
            rod(&q, smile[i], smile[i + 1], .0024f, .0022f, 4, 0xa8762a);
        // Half-moon spectacles. She found them in a rock pool, and they were just right.
        int n = detail > .6f ? 12 : 8;
        for (int i = 0; i < n; i++) {
            float a = i * 2 * PI / n, b = a + 2 * PI / n, r = .0225f;
            rod(&q, (V){(.045f + r * cosf(a)) * k, .014f + r * .74f * sinf(a), .108f - .016f * cosf(a)}, (V){(.045f + r * cosf(b)) * k, .014f + r * .74f * sinf(b), .108f - .016f * cosf(b)}, .0026f, .0026f, 4, SPECTACLE);
        }
        rod(&q, (V){.067f * k, .016f, .094f}, (V){.1f * k, .024f, -.01f}, .003f, .003f, 4, SPECTACLE);
    }
    rod(&q, (V){-.023f, .018f, .124f}, (V){.023f, .018f, .124f}, .0024f, .0024f, 4, SPECTACLE);
    float lick = fmodf(t, 13);
    if (lick < .5f) { // Blep
        float out = .05f * sinf(lick * 2 * PI);
        Hoop tongue[3] = {{{0, -.014f, .13f}, .011f, .004f, .004f}, {{0, -.016f, .138f + out * .6f}, .012f, .004f, .004f}, {{0, -.02f, .142f + out}, .006f, .003f, .003f}};
        plainPelt(&q, tongue, 3, 1, 6, hint, 0xf28a94);
    }
#if defined(DF_IOS_PORT)
    dfGroomEnd();
#endif
}
