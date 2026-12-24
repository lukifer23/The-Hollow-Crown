#include "shoal.h"

enum { PLAIN, STRIPED, SPOTTED, KNITTED, TOASTED, SCALED };
typedef struct {
    float high, wide, belly; // Beside how long it is. Belly's how low it hangs
    Color back, side, under, fin, mark;
    int coat;
    float tail, crest;       // How big a tail, and how tall a fin on top
} Look;
static const Look looks[FISH_KINDS] = {
    [A_TROUT] = {.19f, .12f, .17f, 0x2f7f86, 0x86d1c2, 0xffe2b4, 0xffa050, 0x245a68, SPOTTED, 1, .16f},
    [A_HUSHFIN] = {.21f, .16f, .2f, 0xa4c0dc, 0xf6feff, 0xffffff, 0xb4d2ea, 0xc4dcea, SCALED, .95f, .17f},
    [AN_EEL] = {.105f, .09f, .1f, 0x4c5a33, 0x7c8a48, 0xf0dc9c, 0xc79a48, 0xe0b154, STRIPED, .3f, .05f},
    [RAINDROP] = {.2f, .15f, .22f, 0x3f8fe0, 0x8fd2ff, 0xeafaff, 0xbfe9ff, 0xffffff, PLAIN, .8f, .1f},
    [MOON_CARP] = {.27f, .19f, .27f, 0x31407e, 0x5a6ec0, 0xf6e7ae, 0xf4d783, 0xfff3c4, PLAIN, 1.15f, .24f},
    [WHEEL_PERCH] = {.27f, .12f, .25f, 0x7a5a34, 0xd9a24e, 0xffe6b0, 0xe0603c, 0x5b3d26, STRIPED, .9f, .22f},
    [UMBRELLA_BREAM] = {.22f, .13f, .22f, 0x8a4fb8, 0xc58ae6, 0xfbe6ff, 0xffd25a, 0x7038a0, SCALED, 1, 0},
    [PANCAKE] = {.05f, .33f, .035f, 0xc98a3e, 0xe9b762, 0xfff0cc, 0xb87430, 0xa3642a, SPOTTED, .6f, 0},
    [FLYING_PLAICE] = {.07f, .2f, .06f, 0x7d8a4a, 0xb4bd6c, 0xfff6dc, 0xff9a4e, 0xff8a3c, SPOTTED, .8f, .06f},
    [FOGHORN] = {.22f, .2f, .2f, 0x5b6675, 0xa9b4bd, 0xf1f2ea, 0xd9483b, 0xd9483b, PLAIN, .8f, .14f},
    [MITTEN_FISH] = {.22f, .16f, .22f, 0xc23b4b, 0xe4606a, 0xfff1df, 0xfff1df, 0xfff6ec, KNITTED, 0, 0},
    [SNOW_PUFFER] = {.34f, .34f, .34f, 0x9fd8f4, 0xc8ecfb, 0xffffff, 0x4f9ed2, 0xffffff, PLAIN, .6f, .08f},
    [TOAST_FISH] = {.24f, .085f, .24f, 0x8f5423, 0xe8b468, 0xf6d694, 0xb4702f, 0x8f5423, TOASTED, .85f, .1f},
    [KETTLE_COD] = {.24f, .2f, .24f, 0x9c4a2a, 0xd9834a, 0xf6c48c, 0x3f4a58, 0xffe0b0, PLAIN, .8f, 0},
    [LANTERN_GUPPY] = {.2f, .13f, .22f, 0x2c2a5c, 0x4d54a4, 0x9ee9ec, 0x6fd8e0, 0x9ff5ee, SPOTTED, 1.1f, .16f},
    [NOBODY_FISH] = {.2f, .13f, .2f, 0xd8eef2, 0xe6f7f8, 0xf4ffff, 0xcfe8ee, 0xffffff, PLAIN, .9f, .14f},
    [MIRROR_MULLET] = {.17f, .12f, .17f, 0x8fa4b8, 0xf2f8ff, 0xffffff, 0xc4d4e4, 0xffffff, SCALED, 1, .13f},
    [TOMORROW_TROUT] = {.2f, .13f, .18f, 0xe88a4a, 0xffd08a, 0xfff2d0, 0xff6f8e, 0xffffff, PLAIN, 1.1f, .17f},
    [SLIPPER_EEL] = {.105f, .092f, .1f, 0x5e3f74, 0x9a72b4, 0xf5dff2, 0xe0b154, 0xc79ae0, STRIPED, .3f, .05f},
    [GOT_AWAY] = {.27f, .19f, .28f, 0x23424e, 0x3f7f7c, 0xd7efc2, 0xe8a03c, 0x16303a, SPOTTED, 1.2f, .26f}};
static const Look *now;
static float scale_(int i, int k) {
    unsigned h = (unsigned)i * 374761393u ^ (unsigned)k * 668265263u;
    return ((h ^ h >> 13) & 255) / 255.f;
}
static Color scales(V at, V out, float u) {
    float up = out.y, side = fabsf(out.x);
    Color c = up > 0 ? blend(now->side, now->back, easy(.15f, .85f, up)) : blend(now->side, now->under, easy(0, .7f, -up));
    switch (now->coat) {
    case STRIPED: {
        float s = .5f + .5f * sinf(at.z * 34 + 1.2f * fabsf(at.y) * 8);
        return blend(c, now->mark, .75f * easy(.62f, .85f, s) * easy(-.75f, .1f, up));
    }
    case SPOTTED: {
        int i = (int)floorf(at.z * 15 + 40), k = (int)floorf(atan2f(at.x, at.y + .001f) * 2.6f + 20);
        return blend(c, now->mark, (scale_(i, k) > .7f ? .7f : 0) * easy(-.35f, .1f, up));
    }
    case SCALED:
        return blend(c, now->mark, .38f * fabsf(sinf(at.z * 46)) * fabsf(sinf(at.y * 40)) * side);
    case KNITTED: { // Rows of stitches, and a band of white ones
        float row = sinf(at.z * 60);
        c = blend(c, shade(c, .8f), .5f * easy(-.2f, .7f, row));
        return fabsf(at.z + .02f) < .055f ? now->mark : c;
    }
    case TOASTED: { // Paler in the middle, and a crust
        float rim = fmaxf(fabsf(at.y) / .24f, fabsf(at.z) / .47f);
        return blend(blend(now->under, now->side, easy(.2f, .7f, rim)), now->back, easy(.78f, .97f, rim));
    }
    default:
        return c;
    }
    (void)u;
}
static void finned(const Frame *f, V a, V b, V c, Color in, Color tip) {
    V n = outward(f, unit(cross3(add(b, a, -1), add(c, a, -1))));
    if (n.y < 0)
        n = (V){-n.x, -n.y, -n.z};
    tri3(to(f, a), to(f, b), to(f, c), lit(in, n), lit(in, n), lit(tip, n));
}
// Three rays with web between, so that it folds the way that a fin does
static void crestFan(const Frame *f, V root, V along, V tip, float curl, Color c) {
    V last = add(root, along, -.5f), top = add(last, tip, .72f);
    int n = detail > .8f ? 4 : 2;
    for (int i = 1; i <= n; i++) {
        float u = i / (float)n, tall = 1 - .55f * u * u;
        V next = add(root, along, u - .5f), end = add(next, tip, tall);
        end.z -= .35f * fabsf(tip.y) * u;
        end.x += curl * u;
        V nn = outward(f, unit(cross3(along, tip)));
        Color low = lit(c, nn), high = lit(shade(c, 1.22f), nn);
        quad3(to(f, last), to(f, next), to(f, end), to(f, top), low, low, high, high);
        last = next, top = end;
    }
}
static void fishEyes(const Frame *f, float z, float y, float x, float r, Color iris) {
    for (int s = -1; s <= 1; s += 2) {
        if (detail > .8f)
            eyeball(f, &(Eye){.at = {x * s, y, z}, .gaze = {s, .12f, .32f}, .r = r, .pupil = .62f, .iris = .98f, .white = 0xfffdf4, .light = iris, .dark = shade(iris, .55f), .lid = now->back});
        else {
            bead(f, (V){x * s, y, z}, (V){r, r, r}, 6, 0xfffdf4);
            bead(f, (V){(x + .5f * r) * s, y, z + .25f * r}, (V){.62f * r, .62f * r, .62f * r}, 5, 0x141824);
        }
    }
}
static void fishSmile(const Frame *f, float z, float y, float wide, float lift, Color c) {
    V last = {-wide, y + lift, z - .06f};
    for (int i = 1; i <= 6; i++) {
        float u = i / 3.f - 1;
        V next = {wide * u, y + lift * u * u, z - .06f * u * u};
        rod(f, last, next, .011f, .011f, 4, c);
        last = next;
    }
}
static void eel(int kind, const Frame *f, float t) {
    Hoop h[11];
    for (int i = 0; i < 11; i++) {
        float u = i / 10.f, r = .105f * sinf(PI * (.12f + .8f * u)) + .014f;
        h[i] = (Hoop){{.11f * sinf(u * 7 - t * 3) * (1 - .6f * u), .06f * cosf(u * 6 - t * 2.1f) * (1 - .5f * u), -.75f + 1.45f * u}, r, r, r};
    }
    pelt(f, h, 11, detail > .8f ? 2 : 1, 9, (V){0, 1, 0}, scales);
    for (int i = 2; i < 10; i++) // One long frill
        finned(f, add(h[i - 1].at, (V){0, 1, 0}, .8f * h[i - 1].t), add(h[i].at, (V){0, 1, 0}, .8f * h[i].t), add(between3(h[i - 1].at, h[i].at, .3f), (V){0, 1, 0}, h[i].t + .055f), now->fin, shade(now->fin, 1.25f));
    V n = h[10].at;
    Frame head = *f;
    head.o = to(f, (V){n.x, n.y, n.z - .06f});
    fishEyes(&head, 0, .045f, .055f, .036f, 0xffd25a);
    fishSmile(&head, .085f, -.012f, .035f, .012f, shade(now->back, .6f));
    if (kind == SLIPPER_EEL) { // On its tail, where it does the most good
        Frame s = *f;
        s.o = to(f, h[0].at);
        bead(&s, (V){0, 0, -.02f}, (V){.1f, .065f, .19f}, 10, 0xb83c3c);
        for (int i = -1; i <= 1; i++) {
            rod(&s, (V){-.085f, .035f, .07f * i - .05f}, (V){.085f, .035f, .07f * i - .05f}, .014f, .014f, 4, i ? 0x2f6b4a : 0xf6d25a);
        }
        bead(&s, (V){0, .07f, -.14f}, (V){.045f, .045f, .045f}, 7, 0xfff1df);
        rod(&s, (V){-.07f, .05f, .1f}, (V){.07f, .05f, .1f}, .03f, .03f, 6, 0xfff1df);
    }
}
// A wag starts small at the front and it's all there by the end
static V swung(V a, float wag) {
    float k = clamp(.25f - a.z, 0, 1.2f);
    a.x += wag * k * k;
    return a;
}
static void tailFin(const Frame *f, float size, float wag, float high, Color c) {
    V root = swung((V){0, 0, -.47f}, wag);
    for (int s = -1; s <= 1; s += 2) {
        V a = swung((V){0, s * .27f * size * (.7f + high), -.5f - .3f * size}, wag * 1.35f), b = swung((V){0, s * .1f * size, -.5f - .25f * size}, wag * 1.2f), m = swung((V){0, 0, -.5f - .14f * size}, wag);
        V up = {root.x, s * .045f, root.z};
        finned(f, root, up, a, c, shade(c, 1.25f));
        finned(f, root, a, b, shade(c, .92f), shade(c, 1.1f));
        finned(f, root, b, m, shade(c, .85f), c);
    }
}
static void flatFish(int kind, const Frame *f, float t, float wag) {
    bool flying = kind == FLYING_PLAICE;
    const Look *l = now;
    Hoop h[7];
    for (int i = 0; i < 7; i++) {
        float u = i / 6.f, r = sinf(PI * (.06f + .88f * u));
        h[i] = (Hoop){swung((V){0, flying ? 0 : .025f * sinf(t * 2.4f + 3 * u), -.46f + .92f * u}, wag), l->wide * r + .01f, l->high * sqrtf(r) + .004f, l->belly * sqrtf(r) + .004f};
    }
    pelt(f, h, 7, detail > .8f ? 3 : 1, 14, (V){0, 1, 0}, scales);
    tailFin(f, l->tail, wag, 0, l->fin);
    float flap = flying ? .5f * sinf(t * 7) : 0;
    for (int s = -1; s <= 1; s += 2) {
        if (flying) { // Proper wings
            V hub = {s * .13f, .02f, .06f}, last = {s * .6f, .06f + .5f * flap, .16f};
            for (int k = 1; k <= 6; k++) { // Six feathers, more or less
                float a = .2f + .27f * k, out = .56f - .035f * k;
                V next = {s * (.13f + out * cosf(a) * .95f), .06f + out * cosf(a) * flap, .16f - out * sinf(a) * .85f}, mid = between3(last, next, .5f);
                mid = add(mid, add(mid, hub, -1), .1f);
                Color c = k & 1 ? 0xffb35e : 0xffe2a0;
                finned(f, hub, last, mid, c, shade(c, 1.12f));
                finned(f, hub, mid, next, c, shade(c, 1.12f));
                rod(f, hub, between3(hub, next, .96f), .012f, .005f, 4, 0xe0803a);
                last = next;
            }
        } else
            for (int k = 0; k < 7; k++) { // A frill, all the way round
                float a = -.36f + .11f * k, w0 = l->wide * sinf(PI * (.06f + .88f * (a + .46f) / .92f)), w1 = l->wide * sinf(PI * (.06f + .88f * (a + .57f) / .92f)), y = .02f * sinf(t * 5 + k);
                finned(f, (V){s * w0 * .97f, 0, a}, (V){s * w1 * .97f, 0, a + .11f}, (V){s * (fmaxf(w0, w1) + .055f), y, a + .05f}, l->fin, shade(l->fin, 1.3f));
            }
        // Both eyes on top, and not quite level
        Frame e = joint(f, (V){s * .055f, .062f, .3f + .025f * s}, 0, .9f, 0);
        bead(&e, (V){0, 0, 0}, (V){.045f, .045f, .045f}, 7, 0xfffdf4);
        bead(&e, (V){0, .012f, .03f}, (V){.025f, .028f, .022f}, 6, 0x141824);
    }
    fishSmile(f, .47f, .02f, .05f, .014f, shade(l->back, .55f));
    if (kind == PANCAKE) { // Butter, and syrup
        Frame b = joint(f, (V){.03f, .055f, -.02f}, .5f, 0, 0);
        bead(&b, (V){0, -.004f, 0}, (V){.15f, .012f, .13f}, 11, 0xa8561c);
        bead(&b, (V){.12f, -.012f, .1f}, (V){.05f, .01f, .07f}, 7, 0xa8561c);
        V c[8];
        for (int i = 0; i < 8; i++)
            c[i] = to(&b, (V){i & 1 ? .055f : -.055f, i & 2 ? .05f : 0, i & 4 ? .055f : -.055f});
        Color y = 0xffe98a, d = 0xf2cc54;
        quad3(c[2], c[3], c[7], c[6], y, y, y, y);
        quad3(c[0], c[1], c[3], c[2], d, d, y, y);
        quad3(c[4], c[5], c[7], c[6], d, d, y, y);
        quad3(c[0], c[2], c[6], c[4], d, y, y, d);
        quad3(c[1], c[3], c[7], c[5], d, y, y, d);
    }
}
// A slice, standing up, with a proper crust
static void toastBody(const Frame *f, float wag) {
    static const float edge[][2] = {{.4f, -.24f}, {.45f, -.18f}, {.45f, .02f}, {.47f, .1f}, {.44f, .2f}, {.34f, .26f}, {.16f, .28f}, {0, .27f}, {-.16f, .28f}, {-.34f, .26f},
                                    {-.44f, .2f}, {-.47f, .1f}, {-.44f, .02f}, {-.44f, -.18f}, {-.39f, -.24f}, {0, -.25f}};
    enum { N = COUNT(edge) };
    const float half = .062f;
    for (int i = 0; i < N; i++) {
        const float *a = edge[i], *b = edge[(i + 1) % N];
        V out = outward(f, unit((V){0, a[0] - b[0] > 0 ? 1 : a[0] - b[0] < 0 ? -1 : 0, (b[1] - a[1]) * 2}));
        Color c = lit(0xa86228, out);
        quad3(to(f, swung((V){-half, a[1], a[0]}, wag)), to(f, swung((V){half, a[1], a[0]}, wag)), to(f, swung((V){half, b[1], b[0]}, wag)), to(f, swung((V){-half, b[1], b[0]}, wag)), c, c, c, c);
        for (int s = -1; s <= 1; s += 2) {
            Color rim = lit(0xb87334, outward(f, (V){s, 0, 0})), crumb = lit(0xe6ac5a, outward(f, (V){s, .1f, 0})), mid = lit(0xf6d592, outward(f, (V){s, .2f, 0}));
            V p[6];
            for (int k = 0; k < 3; k++) {
                float in = k == 0 ? 1 : k == 1 ? .88f : .5f, w = half + (k ? .012f : 0);
                p[2 * k] = to(f, swung((V){s * w, a[1] * in, a[0] * in}, wag));
                p[2 * k + 1] = to(f, swung((V){s * w, b[1] * in, b[0] * in}, wag));
            }
            quad3(p[0], p[1], p[3], p[2], rim, rim, crumb, crumb);
            quad3(p[2], p[3], p[5], p[4], crumb, crumb, mid, mid);
            tri3(p[4], p[5], to(f, swung((V){s * (half + .014f), 0, 0}, wag)), mid, mid, mid);
        }
    }
}
static void extras(int kind, const Frame *f, float t, float wag) {
    const Look *l = now;
    switch (kind) {
    case MOON_CARP: // Both sides, and three stars that it's keeping an eye on
        for (int s = -1; s <= 1; s += 2) {
            for (int i = 0; i < 7; i++) {
                float a = -1.95f + 3.9f * i / 7, b = -1.95f + 3.9f * (i + 1) / 7;
                V p[4];
                for (int k = 0; k < 4; k++) {
                    float q = k & 1 ? b : a, r = k & 2 ? .125f : .125f * (1 - .62f * cosf(q * .8f)), y = r * sinf(q) + .015f, z = -.1f - r * cosf(q);
                    p[k] = to(f, (V){s * (.196f * sqrtf(fmaxf(.05f, 1 - y * y / .075f - .35f * z * z / .22f)) + .006f), y, z});
                }
                quad3(p[0], p[1], p[3], p[2], 0xffe9a0, 0xffe9a0, 0xfff8d8, 0xfff8d8);
            }
            for (int i = 0; i < 3; i++)
                bead(f, (V){s * (.17f - .03f * i), .1f - .035f * i, -.02f - .09f * i}, (V){.012f, .016f, .016f}, 5, 0xfff3c4);
        }
        break;
    case UMBRELLA_BREAM: { // It opens and closes, a little
        float open = .8f + .2f * sinf(t * 1.3f);
        V hub = {0, .52f, -.02f};
        rod(f, (V){0, .17f, -.02f}, hub, .012f, .01f, 5, 0x6b4630);
        bead(f, (V){0, .54f, -.02f}, (V){.02f, .035f, .02f}, 5, 0xffd25a);
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4, b = a + PI / 4, m = a + PI / 8, r = .34f * open, y = .36f + .1f * (1 - open);
            V p = {r * sinf(a), y, r * cosf(a) - .02f}, q = {r * sinf(b), y, r * cosf(b) - .02f}, d = {.86f * r * sinf(m), y + .03f, .86f * r * cosf(m) - .02f};
            Color c = i & 1 ? 0xffd25a : 0x9a5fd0;
            finned(f, p, d, hub, c, shade(c, 1.15f));
            finned(f, d, q, hub, shade(c, .92f), shade(c, 1.15f));
        }
        break;
    }
    case FOGHORN: { // The mouth's most of it
        rod(f, (V){0, .01f, .42f}, (V){0, .03f, .62f}, .07f, .15f, 10, 0xd9a03c);
        rod(f, (V){0, .03f, .615f}, (V){0, .031f, .63f}, .16f, .16f, 10, 0xffd986);
        bead(f, (V){0, .031f, .628f}, (V){.125f, .125f, .012f}, 10, 0x3a2430);
        break;
    }
    case MITTEN_FISH: { // A cuff for a tail, and one thumb
        Frame c = joint(f, swung((V){0, 0, -.5f}, wag), wag, 0, 0);
        rod(&c, (V){0, 0, .06f}, (V){0, 0, -.13f}, .13f, .17f, 11, 0xfff1df);
        for (int i = 0; i < 11 && detail > .8f; i++) {
            float a = i * 2 * PI / 11;
            rod(&c, (V){.135f * sinf(a), .135f * cosf(a), .05f}, (V){.172f * sinf(a), .172f * cosf(a), -.125f}, .012f, .014f, 4, 0xe9d3bb);
        }
        const Hoop thumb[] = {{{0, .15f, -.14f}, .07f, .07f, .07f}, {{0, .25f, -.02f}, .07f, .07f, .06f}, {{0, .3f, .1f}, .035f, .035f, .035f}};
        plainPelt(f, thumb, 3, 2, 8, (V){0, 1, 0}, 0xd84f5c);
        V last = {0, .02f, -.6f};
        for (int i = 1; i < 6; i++) { // The string that ought to go through somebody's sleeves
            V next = {.05f * sinf(t * 2 + i), .02f - .035f * i, -.6f - .06f * i};
            rod(f, last, next, .012f, .012f, 4, 0xc23b4b);
            last = next;
        }
        break;
    }
    case SNOW_PUFFER: // A house, a tree and weather
        for (int i = 0; i < 16; i++) {
            float a = i * 2.4f, y = -.8f + 1.6f * fmodf(i * .618f - t * .06f + 4, 1), r = sqrtf(1 - y * y) * .352f;
            bead(f, (V){r * sinf(a), -.352f * y, r * cosf(a) * .9f}, (V){.014f, .014f, .014f}, 4, 0xffffff);
        }
        for (int s = -1; s <= 1; s += 2) {
            Frame h = joint(f, (V){.332f * s, -.09f, -.02f}, s * PI / 2, 0, 0);
            h = (Frame){h.o, {h.x.x * 1.6f, h.x.y * 1.6f, h.x.z * 1.6f}, {h.y.x * 1.6f, h.y.y * 1.6f, h.y.z * 1.6f}, {h.z.x * 1.6f, h.z.y * 1.6f, h.z.z * 1.6f}};
            finned(&h, (V){-.06f, .02f, .01f}, (V){.06f, .02f, .01f}, (V){0, .09f, 0}, 0xd9584a, 0xff8f78);
            quad3(to(&h, (V){-.045f, -.05f, .02f}), to(&h, (V){.045f, -.05f, .02f}), to(&h, (V){.045f, .025f, .018f}), to(&h, (V){-.045f, .025f, .018f}), 0xb98a60, 0xb98a60, 0xe0b48a, 0xe0b48a);
            quad3(to(&h, (V){-.014f, -.05f, .026f}), to(&h, (V){.014f, -.05f, .026f}), to(&h, (V){.014f, -.01f, .025f}), to(&h, (V){-.014f, -.01f, .025f}), 0xffd25a, 0xffd25a, 0xffe9a0, 0xffe9a0);
            for (int k = 0; k < 2; k++)
                finned(&h, (V){.08f, -.05f + .045f * k, .012f}, (V){.15f, -.05f + .045f * k, .012f}, (V){.115f, .03f + .05f * k, -.01f}, 0x2f7f5c, 0x5fb884);
        }
        break;
    case TOAST_FISH: // Butter side
        for (int s = -1; s <= 1; s += 2)
            bead(f, (V){.076f * s, -.03f, -.14f}, (V){.022f, .075f, .085f}, 9, 0xfff08a),
            bead(f, (V){.078f * s, -.12f, -.1f}, (V){.012f, .05f, .03f}, 7, 0xffe26e);
        break;
    case KETTLE_COD: {
        rod(f, (V){0, .02f, .3f}, (V){0, .22f, .56f}, .06f, .03f, 8, 0xc06a3a); // The spout is a nose
        V last = {0, .19f, -.22f};
        for (int i = 1; i <= 7; i++) {
            float a = PI * i / 7;
            V next = {0, .19f + .2f * sinf(a), -.22f + .2f * (1 - cosf(a))};
            rod(f, last, next, .022f, .022f, 6, 0x2f3844);
            last = next;
        }
        rod(f, (V){0, .22f, -.02f}, (V){0, .25f, -.02f}, .1f, .08f, 10, 0x9c4a2a);
        bead(f, (V){0, .275f, -.02f}, (V){.03f, .03f, .03f}, 7, 0x2f3844);
        for (int i = 0; i < 4; i++) {
            float u = fmodf(t * .8f + i * .25f, 1);
            bead(f, (V){.03f * sinf(9 * u + i), .26f + .3f * u, .6f + .12f * u}, (V){.02f + .04f * u, .02f + .04f * u, .02f + .04f * u}, 5, 0xf2f6f4);
        }
        break;
    }
    case LANTERN_GUPPY: { // And the reading glasses
        V top = {.03f * sinf(t * 2), .42f, .5f};
        rod(f, (V){0, .17f, .2f}, (V){0, .38f, .3f}, .013f, .011f, 5, 0x3a3870);
        rod(f, (V){0, .38f, .3f}, top, .011f, .009f, 5, 0x3a3870);
        int first = nv;
        bead(f, (V){top.x, top.y - .055f, top.z}, (V){.055f, .065f, .055f}, 9, 0xfff0a0);
        aglow(first);
        rod(f, (V){top.x, top.y + .005f, top.z}, (V){top.x, top.y + .025f, top.z}, .045f, .03f, 7, 0xc79a48);
        break;
    }
    case TOMORROW_TROUT: // What time is it? No idea
        for (int s = -1; s <= 1; s += 2) {
            Frame c = joint(f, (V){.124f * s, .02f, -.12f}, s * PI / 2, 0, 0);
            bead(&c, (V){0, 0, 0}, (V){.09f, .09f, .018f}, 12, 0xffffff);
            float a = t * 1.6f;
            rod(&c, (V){0, 0, .02f}, (V){-.065f * sinf(a), .065f * cosf(a), .02f}, .008f, .006f, 4, 0x33304a);
            rod(&c, (V){0, 0, .02f}, (V){-.042f * sinf(a * .3f), .042f * cosf(a * .3f), .02f}, .01f, .007f, 4, 0xe0504a);
        }
        break;
    case GOT_AWAY: // Every hook that anybody ever nearly caught it with
        for (int i = 0; i < 3; i++) {
            V a = {.06f * (i - 1), -.1f - .02f * (i == 1), .46f - .03f * (i != 1)};
            rod(f, a, (V){a.x, a.y - .1f, a.z + .03f}, .008f, .008f, 4, 0xe8c060);
            rod(f, (V){a.x, a.y - .1f, a.z + .03f}, (V){a.x, a.y - .08f, a.z + .08f}, .008f, .004f, 4, 0xe8c060);
        }
        for (int s = -1; s <= 1; s += 2) { // Whiskers. It's very old
            V last = {.07f * s, -.03f, .47f};
            for (int i = 1; i < 6; i++) {
                V next = {(.07f + .045f * i) * s, -.03f - .012f * i * i + .02f * sinf(t * 2 + i), .47f + .02f * i};
                rod(f, last, next, .013f - .002f * i, .011f - .002f * i, 4, 0xd7efc2);
                last = next;
            }
        }
        break;
    }
    (void)l;
}
void drawFish(int kind, const Frame *f, float t, float wag) {
    now = looks + kind;
    const Look *l = now;
    if (kind == AN_EEL || kind == SLIPPER_EEL) {
        eel(kind, f, t);
        return;
    }
    if (kind == PANCAKE || kind == FLYING_PLAICE) {
        flatFish(kind, f, t, wag);
        return;
    }
    if (kind == NOBODY_FISH) { // Two eyes, one smile, and the edges if you catch the light
        fishEyes(f, .3f, .06f, .09f, .05f, 0x9fdce4);
        fishSmile(f, .47f, -.03f, .06f, .022f, 0xb9dbe4);
        for (int s = -1; s <= 1; s += 2) {
            V last = {0, 0, .5f};
            for (int i = 1; i <= 9; i++) {
                float u = i / 9.f;
                V next = swung((V){0, s * l->high * sinf(PI * (.08f + .86f * u)), .5f - .97f * u}, wag);
                if (i % 3 != (int)(t * 1.2f) % 3)
                    rod(f, last, next, .007f, .007f, 4, 0xe6f7f8);
                last = next;
            }
        }
        for (int i = 0; i < 5; i++) {
            float u = fmodf(t * .35f + i * .21f, 1);
            bead(f, (V){.05f * sinf(4 * u + i), .1f + .5f * u, .5f}, (V){.022f, .022f, .022f}, 6, 0xdaf6fa);
        }
        return;
    }
    static const float plump[] = {.2f, .52f, .82f, .98f, 1, .9f, .62f, .24f};
    bool puffed = kind == SNOW_PUFFER, square = kind == TOAST_FISH;
    if (square)
        toastBody(f, wag);
    else if (puffed) {
        float r = l->high * (1 + .03f * sinf(t * 1.7f));
        globe(f, (V){0, 0, 0}, (V){r, r, r * .96f}, 9, 14, scales);
    } else {
        Hoop h[8];
        for (int i = 0; i < 8; i++) {
            float u = i / 7.f, k = plump[i];
            h[i] = (Hoop){swung((V){0, 0, -.47f + .95f * u}, wag), l->wide * k, l->high * k, l->belly * k};
        }
        pelt(f, h, 8, detail > .8f ? 3 : 1, 12, (V){0, 1, 0}, scales);
    }
    if (l->tail > 0)
        tailFin(f, l->tail * (puffed ? .8f : 1), wag, l->high, l->fin);
    if (l->crest > 0)
        crestFan(f, (V){swung((V){0, 0, -.05f}, wag).x, l->high * .9f, .0f}, (V){0, 0, -.42f}, (V){0, l->crest, -.05f}, wag * .1f, l->fin);
    crestFan(f, (V){0, -l->belly * .86f, -.12f}, (V){0, 0, -.18f}, (V){0, -.12f, -.05f}, 0, l->fin);
    for (int s = -1; s <= 1; s += 2) { // Paddles
        float beat = .1f * sinf(t * 4 + s);
        V a = {s * l->wide * .9f, -.03f, .16f}, b = {s * l->wide * .92f, -.1f, .1f};
        finned(f, a, b, (V){s * (l->wide + .15f + beat), -.13f - beat, -.02f}, l->fin, shade(l->fin, 1.3f));
        finned(f, a, (V){s * l->wide * .92f, .0f, .1f}, (V){s * (l->wide + .15f + beat), -.13f - beat, -.02f}, shade(l->fin, .9f), shade(l->fin, 1.2f));
    }
    float r = kind == RAINDROP || kind == LANTERN_GUPPY ? .062f : kind == GOT_AWAY ? .042f : .05f, ez = puffed ? .24f : .29f;
    fishEyes(f, ez, puffed ? .1f : .3f * l->high, puffed ? .19f : square ? .072f : l->wide * .72f, r, kind == GOT_AWAY ? 0xffc04e : kind == MIRROR_MULLET ? 0x5fb4ff : 0xf6c860);
    if (kind != FOGHORN)
        fishSmile(f, puffed ? .325f : square ? .47f : .485f, -.05f, .3f * l->wide + .02f, .02f, shade(l->back, .55f));
    extras(kind, f, t, wag);
}
