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

// The same lamp, at home. There's an owl cut in the post behind it, and it's
// a good owl. The lamp is never put out.
void keptLamp(const Game *g) {
    if (lampTrail(&g->p) < OWL_CARVED)
        return;
    const Site *log = sites + WATCH_LOG;
    const float x = log->x + 1.15f, z = log->z + .2f, y = surface(OWLHOLD, x, z), t = g->poseTime * DT;
    if (!inView(x, z, 2))
        return;
    contact(OWLHOLD, x, z, .28f, .28f, 120);
    taper(x, y, z, .2f, .17f, .1f, 8, 0x5f4636);
    limb((V){x, y + .1f, z}, (V){x, y + 1.75f, z}, .1f, .085f, 7, 0x8a6a4c);
    const V face = {x - .07f, y + 1.22f, z - .08f}; // Two round eyes, a beak and a lot of effort
    for (int side = -1; side <= 1; side += 2) {
        const V eye = {face.x + .035f * side, face.y + .04f, face.z - .035f * side};
        lump(eye, .035f, 0xf6e6c0);
        lump((V){eye.x - .02f, eye.y, eye.z - .02f}, .018f, 0x3a2a24);
        limb((V){eye.x, eye.y + .03f, eye.z}, (V){eye.x + .02f * side, eye.y + .08f, eye.z - .02f * side}, .015f, .003f, 4, 0xe0c090);
    }
    limb((V){face.x, face.y + .02f, face.z}, (V){face.x - .03f, face.y - .03f, face.z - .03f}, .014f, .002f, 4, 0xe6a040);
    limb((V){x, y + 1.7f, z}, (V){x - .3f, y + 1.78f, z - .3f}, .03f, .022f, 5, 0x3a4260);
    const V hang = {x - .3f, y + 1.62f, z - .3f};
    limb((V){hang.x, hang.y + .16f, hang.z}, hang, .008f, .008f, 4, 0x6b7592);
    limb(hang, (V){hang.x, hang.y - .04f, hang.z}, .02f, .09f, 6, 0xd9a05c);
    limb((V){hang.x, hang.y - .24f, hang.z}, (V){hang.x, hang.y - .27f, hang.z}, .09f, .085f, 6, 0xd9a05c);
    for (int side = -1; side <= 1; side += 2) // Two handles
        limb((V){hang.x + .1f * side, hang.y - .06f, hang.z}, (V){hang.x + .1f * side, hang.y - .22f, hang.z}, .012f, .012f, 4, 0xd9a05c);
    const int first = nv;
    limb((V){hang.x, hang.y - .04f, hang.z}, (V){hang.x, hang.y - .24f, hang.z}, .06f + .006f * sinf(t * 7), .062f, 6, 0xffd98a);
    aglow(first);
    glowPool(OWLHOLD, hang.x, hang.z, 2, 150, 0xffd98a);
}
