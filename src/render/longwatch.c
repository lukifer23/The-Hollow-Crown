#include "rig.h"
#include "dungeon.h"
#include "thicket.h"
#include "humanoid.h"
#include "joinery.h"

static void lump(V m, float r, Color c) {
    limb((V){m.x, m.y - r, m.z}, m, .02f * r, r, 7, shade(c, .84f));
    limb(m, (V){m.x, m.y + r, m.z}, r, .02f * r, 7, c);
}
// Layers of dark steel over the coat, and a lamp on the chest that somebody
// has scratched by hand. Nothing covers your face.
void wardenArmor(const Rig *r, float t) {
    static const Color steel[] = {0x59627c, 0x6b7592, 0x7f8aa8};
    const Joint *chest = r->pose + RIBS, *waist = r->pose + WAIST;
    for (int side = -1; side <= 1; side += 2) {
        // Joints carry the whole body's measurements, so a shoulder is at its own height
        const Joint *arm = r->pose + (side < 0 ? ARM_L : ARM_R);
        const float w = sqrtf(chest->x.x * chest->x.x + chest->x.y * chest->x.y + chest->x.z * chest->x.z);
        for (int k = 0; k < 3; k++) { // Three plates to a shoulder, the biggest on top
            const float x = side * (.232f + .026f * k), y = 1.42f - .068f * k;
            limb(transform(arm, (V){x, y, .01f}), transform(arm, (V){x + .034f * side, y - .085f, .01f}), (.088f - .006f * k) * w,
                 (.118f - .01f * k) * w, 8, steel[2 - k]);
        }
        limb(transform(arm, (V){side * .232f, 1.42f, .01f}), transform(arm, (V){side * .222f, 1.458f, .01f}), .088f * w, .03f * w, 8, 0xe6b45c);
        for (int k = 0; k < 2; k++) { // And two hanging at the hip
            const float x = side * (.1f + .1f * k), h = .86f + .02f * k;
            const V q[4] = {transform(waist, (V){x - .055f, h, .155f - .04f * k}), transform(waist, (V){x + .055f, h, .135f - .05f * k}),
                            transform(waist, (V){x + .06f, h - .21f, .185f - .04f * k}), transform(waist, (V){x - .06f, h - .21f, .205f - .03f * k})};
            quad(q[0], q[1], q[2], q[3], steel[k]);
            quad(q[3], q[2], q[1], q[0], steel[0]);
        }
    }
    // The breastplate comes to a ridge down the middle
    const V a = transform(chest, (V){-.17f, 1.37f, .15f}), b = transform(chest, (V){0, 1.4f, .2f}), c = transform(chest, (V){.17f, 1.37f, .15f});
    const V d = transform(chest, (V){-.15f, 1.07f, .15f}), e = transform(chest, (V){0, 1.02f, .225f}), f = transform(chest, (V){.15f, 1.07f, .15f});
    quad(a, b, e, d, steel[1]), quad(b, c, f, e, steel[2]);
    quad(d, e, b, a, steel[1]), quad(e, f, c, b, steel[2]);
    const V lamp = transform(chest, (V){0, 1.22f, .216f});
    lump(lamp, .032f, blend(0xffb347, 0xffe6a0, .5f + .3f * sinf(t * 2)));
    for (int side = -1; side <= 1; side += 2)
        limb(transform(chest, (V){.03f * side, 1.26f, .21f}), transform(chest, (V){.062f * side, 1.315f, .195f}), .009f, .004f, 4, 0xe6b45c);
}

// Where it was left. One lamp on the hilt, and it's been out for a long time.
void standingBlade(const Game *g) {
    const Site *s = sites + STANDING_BLADE;
    if (!inView(s->x, s->z, 2))
        return;
    const V at = {s->x, surface(CRYPT, s->x, s->z), s->z};
    for (int i = 0; i < 7; i++) { // The stone it went into
        const float a = i * .9f + .3f, r = .17f + .05f * (i % 3);
        limb((V){at.x + .06f * sinf(a), at.y + .015f, at.z + .06f * cosf(a)}, (V){at.x + r * sinf(a), at.y + .012f, at.z + r * cosf(a)}, .018f, .004f, 4, 0x20243a);
    }
    contact(CRYPT, at.x, at.z, .4f, .4f, 130);
    if (ownsLongwatch(&g->p)) {
        const float t = g->poseTime * DT; // Somebody left a light. It might have been you.
        limb((V){at.x + .32f, at.y, at.z + .1f}, (V){at.x + .32f, at.y + .13f, at.z + .1f}, .05f, .045f, 7, 0xf2e6cc);
        const int first = nv;
        limb((V){at.x + .32f, at.y + .13f, at.z + .1f}, (V){at.x + .32f + .008f * sinf(t * 5), at.y + .23f, at.z + .1f}, .026f, .002f, 5, 0xffd98a);
        aglow(first);
        glowPool(CRYPT, at.x + .32f, at.z + .1f, 1.3f, 120, 0xffd98a);
        return;
    }
    longwatchStanding((V){at.x, at.y + 1.42f, at.z}, .35f);
    const V hook = {at.x + .36f, at.y + 1.26f, at.z + .13f};
    limb(hook, (V){hook.x, hook.y - .1f, hook.z}, .008f, .008f, 4, 0x6b7592);
    limb((V){hook.x, hook.y - .1f, hook.z}, (V){hook.x, hook.y - .13f, hook.z}, .02f, .07f, 6, 0x8d6a3c);
    limb((V){hook.x, hook.y - .13f, hook.z}, (V){hook.x, hook.y - .27f, hook.z}, .055f, .055f, 6, 0x3a4260);
    limb((V){hook.x, hook.y - .27f, hook.z}, (V){hook.x, hook.y - .3f, hook.z}, .075f, .07f, 6, 0x8d6a3c);
}

// The same lamp, at home, between the shelf they still count and the doors the
// carts used. Dot's owl is holding it. It's a good owl. The lamp is never put out.
void keptLamp(const Game *g) {
    if (lampTrail(&g->p) < OWL_CARVED)
        return;
    const float x = 9.6f, z = 4.72f, t = g->poseTime * DT;
    if (!inView(x, z, 2))
        return;
    enum { OAK = 0x9a6b43, PALE_OAK = 0xc99a62, CUT = 0xe3bd86, DARK = 0x3a2a24, OLD_BRASS = 0xd9a05c };
    contact(OWLHOLD, x - .1f, z, .42f, .36f, 130);
    taper(x, 0, z, .27f, .22f, .14f, 8, 0x5f4636);
    taper(x, .14f, z, .13f, .11f, .84f, 7, OAK);
    taper(x, .98f, z, .24f, .24f, .06f, 8, PALE_OAK); // Its perch, then a body, a head and two ears
    taper(x, 1.04f, z, .15f, .23f, .2f, 9, OAK);
    taper(x, 1.24f, z, .23f, .2f, .26f, 9, OAK);
    taper(x, 1.5f, z, .2f, .24f, .12f, 9, PALE_OAK);
    taper(x, 1.62f, z, .24f, .13f, .16f, 9, PALE_OAK);
    for (int side = -1; side <= 1; side += 2) {
        limb((V){x - .02f, 1.7f, z + .13f * side}, (V){x - .05f, 1.88f, z + .19f * side}, .07f, .008f, 5, OAK);
        limb((V){x + .02f, 1.44f, z + .2f * side}, (V){x + .05f, 1.08f, z + .17f * side}, .09f, .03f, 6, 0x7f5636); // Wings
        limb((V){x - .19f, 1.61f, z + .095f * side}, (V){x - .245f, 1.61f, z + .1f * side}, .095f, .085f, 9, CUT);
        limb((V){x - .245f, 1.61f, z + .1f * side}, (V){x - .262f, 1.61f, z + .1f * side}, .042f, .036f, 7, DARK);
        for (int i = 0; i < 2; i++) // Feet, holding on
            limb((V){x - .15f, 1.06f, z + (.07f + .05f * i) * side}, (V){x - .25f, 1.045f, z + (.07f + .06f * i) * side}, .02f, .012f, 4, CUT);
    }
    limb((V){x - .21f, 1.58f, z}, (V){x - .29f, 1.5f, z}, .035f, .006f, 5, 0xe6a040);
    for (int row = 0; row < 3; row++) // Every feather is one cut with a small knife
        for (int i = -2 + row % 2; i <= 2; i += 2) {
            const float a = .33f * i, r = .222f - .012f * row, y = 1.4f - .1f * row;
            limb((V){x - r * cosf(a), y, z + r * sinf(a)}, (V){x - (r + .012f) * cosf(a), y - .075f, z + (r + .012f) * sinf(a)}, .032f, .006f, 4, CUT);
        }
    // Two handles, for four hands
    const V hang = {x - .34f, .92f, z};
    limb((V){x - .22f, 1.02f, z}, (V){hang.x, 1.01f, z}, .022f, .018f, 5, DARK);
    limb((V){hang.x, 1.01f, z}, hang, .009f, .009f, 4, DARK);
    limb(hang, (V){hang.x, hang.y - .06f, z}, .03f, .12f, 7, OLD_BRASS);
    limb((V){hang.x, hang.y - .3f, z}, (V){hang.x, hang.y - .34f, z}, .115f, .12f, 7, OLD_BRASS);
    for (int side = -1; side <= 1; side += 2) {
        limb((V){hang.x, hang.y - .07f, z + .11f * side}, (V){hang.x, hang.y - .13f, z + .18f * side}, .014f, .014f, 4, OLD_BRASS);
        limb((V){hang.x, hang.y - .13f, z + .18f * side}, (V){hang.x, hang.y - .24f, z + .18f * side}, .014f, .014f, 4, OLD_BRASS);
        limb((V){hang.x, hang.y - .24f, z + .18f * side}, (V){hang.x, hang.y - .31f, z + .11f * side}, .014f, .014f, 4, OLD_BRASS);
    }
    const int first = nv;
    limb((V){hang.x, hang.y - .06f, z}, (V){hang.x, hang.y - .3f, z}, .078f + .004f * sinf(t * 7), .082f, 7, 0xffd98a);
    aglow(first);
    glowPool(OWLHOLD, hang.x - .2f, z, 2.2f, 150, 0xffd98a);
}
