#include "humanoid.h"

// Two sheets of leaf silk, gathered at brass grips. The leading rib
// stretches from the shoulder to the hand. The free edge trails behind
// its motion and folds up in segments when the rider lets go.
enum {
    HEM = 0xffce58,
    OCHRE = 0xc1712c,
    VEIN = 0xfff5a6,
    LIME = 0x98df5b,
    JADE = 0x24c5a0,
    AZURE = 0x188a99,
    TEAL = 0x075a77,
    NIGHT = 0x253864
};
static V mixV(V a, V b, float f) {
    return addV(scaleV(a, 1 - f), scaleV(b, f));
}
static V local(const Joint *chest, V origin, float x, float y, float z) {
    return addV(origin, vector(chest, (V){x, y, z}));
}
static void sail(const Rig *r, const Pose *p, int index, bool starred, int ink) {
    const Joint *chest = r->pose + RIBS;
    int sign = index ? 1 : -1;
    float w = p->wing, t = p->elapsed;
    V palm = grip(r, index);
    V at = transform(chest, (V){sign * .163f, 1.212f, -.194f});
    V hinge = local(chest, palm, sign * .051f, .129f, -.071f);
    limb(at, hinge, .051f, .037f, 5, OCHRE);
    limb(palm, hinge, .03f, .049f, 5, HEM);
    limb(local(chest, palm, 0, -.119f, 0), palm, .029f, .031f, 4, TEAL);
    // Coordinates on the arcing leading edge and on the scalloped
    // train of a swallowtail. Rear pigment is carried by each batten.
    static const struct {
        float x, y, z, tail, drop, wake;
        Color col;
    } fan[] = {
        {-.09f, .015f, .05f, -.51f, -.63f, -.783f, TEAL},
        {.204f, .126f, .056f, -.24f, -.968f, -1.291f, AZURE},
        {.481f, .167f, .003f, .177f, -.636f, -.994f, JADE},
        {.827f, .213f, -.119f, .548f, -.621f, -1.157f, AZURE},
        {1.183f, .264f, -.326f, .765f, -.389f, -.876f, JADE},
        {1.431f, .292f, -.621f, 1.17f, -.227f, -1.042f, LIME},
        {1.688f, .316f, -1.048f, 1.339f, .092f, -.905f, JADE},
    };
    float breath = .107f * sinf(t * 6.16f) + .043f * sinf(t * 14);
    float fold = (1 - w) * .693f;
    V a = {0}, b = {0}, c = {0}, d = {0};
    for (int i = 0; i < COUNT(fan); i++) {
        float u = i / (float)(COUNT(fan) - 1);
        float flutter = breath * u * u;
        float flick = flutter + .083f * sinf(t * 10 - 3 * u + sign * .309f);
        V edge = local(chest, hinge, sign * fan[i].x * w, (fan[i].y + flutter) * w - u * fold,
                       fan[i].z * w);
        V tail = local(chest, hinge, sign * fan[i].tail * w, (fan[i].drop + flick) * w - u * fold,
                       fan[i].wake * w);
        V middle = local(chest, mixV(edge, tail, .366f), 0, .094f * w, -.103f * w);
        V margin = mixV(tail, middle, .14f);
        if (i) {
            Color dawn = ink == 1 ? 0xff8182 : ink == 2 ? 0x82ed80 : LIME;
            Color shade = ink == 1 ? 0xb63767 : ink == 2 ? 0x29a365 : JADE;
            Color lining = ink == 1 ? 0x833975 : 0x157479;
            quad(a, edge, middle, b, i % 2 ? dawn : shade);
            quad(b, middle, margin, c, ink ? (i % 2 ? shade : lining) : fan[i].col);
            quad(c, margin, tail, d, HEM);
            limb(a, edge, .041f * w, .032f * w, 4, HEM);
            V heart = local(chest, mixV(b, middle, .5f), 0, 0, -.028f);
            V bottom = mixV(c, margin, .5f);
            V iris = mixV(heart, bottom, .612f);
            V left = mixV(iris, mixV(b, c, .562f), .61f),
              right = mixV(iris, mixV(middle, margin, .562f), .61f);
            quad(heart, left, bottom, right, ink == 1 ? 0x561e5a : NIGHT);
            if (ink && i % 2) {
                V p = local(chest, iris, 0, .031f, -.051f);
                V tip = local(chest, p, .088f * sign * w, 0, .041f);
                V step = local(chest, p, 0, .083f * w, .041f);
                V lower = local(chest, p, 0, -.083f * w, .041f);
                V back = local(chest, p, -.088f * sign * w, 0, .041f);
                quad(step, tip, lower, back, ink == 1 ? 0xffb7ae : 0xbef68c);
            }
            V fleck = local(chest, iris, 0, .011f, -.022f);
            quad(mixV(fleck, heart, .56f), mixV(fleck, left, .557f), mixV(fleck, bottom, .681f),
                 mixV(fleck, right, .59f), starred ? VEIN : 0x80ffff);
        } else {
            quad(at, edge, middle, tail, AZURE);
        }
        limb(edge, middle, .018f * w, .015f * w, 3, VEIN);
        limb(middle, tail, .015f * w, .009f * w, 3, HEM);
        a = edge;
        b = middle;
        c = margin;
        d = tail;
    }
    // Wind ribbon, split into short facets so the tip thins to nothing.
    for (int i = 0; i < 7; i++) {
        float f = (i + 1) / 7.f;
        float ripple = .11f * sinf(t * 14 - i * .55f);
        V next = local(chest, a, w * sign * (.03f - f * .087f), w * (ripple - .119f), -w * .208f);
        V feather = local(chest, a, .04f * sign * w * (1 - f), .084f * w * (1 - f), .011f);
        tri(a, feather, next, i % 2 ? HEM : 0x94ffe4);
        a = next;
    }
}

void leafMantle(const Rig *r, const Pose *p, const Save *s) {
    for (int i = 0; i < 2; i++)
        sail(r, p, i, s->lanterns == EVERY_DOOR, wingInk(s));
}
