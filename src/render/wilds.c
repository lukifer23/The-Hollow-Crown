#include <stdlib.h>
#include "thicket.h"
#include "joinery.h"

// The eight neighbors in wilds.h. Each one is drawn where the study looks for
// it, so what a traveler sees is what goes in the book.
enum { SOOTBLACK = 0x241f30, GREYFUR = 0x7c8291, CLEAN = 0xfff6e6, FROGGY = 0x82b14f, FROGBELLY = 0xe6efb0, SNOWFUR = 0xf1f6f8, SNOWSHADE = 0xd4e0e8,
       BRISTLE = 0x7c5243, PIGLET = 0xb0743f, STRAWSTRIPE = 0xf0cf98, SNOUT = 0xf0a08c, RUSSET = 0xc4602f, CREAMY = 0xfbe6c2,
       SOOT = 0x6d6673, PINKISH = 0xe59a90, SANDY = 0xcdb491, SANDPALE = 0xf4e6c8, PIGEONY = 0x98a1bd, PIGEONWING = 0x7f88a6, THROAT = 0x5fa79b, GILT = 0xffc84a };
static Stand stand(V at, float yaw_, float size) {
    return (Stand){at, sinf(yaw_), cosf(yaw_), size, 1};
}
static void dotEyes(const Stand *q, float w, float y, float z, float r) {
    for (int k = -1; k <= 1; k += 2) {
        part(q, (V){w * k, y, z}, (V){w * 1.1f * k, y, z + r}, r, r * .9f, 6, SOOTBLACK);
        part(q, (V){w * 1.05f * k, y + r * .45f, z + r * .8f}, (V){w * 1.05f * k, y + r * .45f, z + r * 1.25f}, r * .34f, r * .3f, 4, 0xffffff);
    }
}
static void fourLegs(const Stand *q, float wide, float fore, float hind, float high, float r, float phase, float pace, Color top, Color foot) {
    for (int i = 0; i < 4; i++) {
        float k = i % 2 ? 1 : -1, z = i < 2 ? fore : -hind, swing = sinf(phase + (i == 0 || i == 3 ? 0 : PI)) * pace, lift = fmaxf(0, cosf(phase + (i == 0 || i == 3 ? 0 : PI))) * pace;
        V knee = {wide * k, high * .5f + .05f * lift, z + .05f * swing}, toe = {wide * k, .02f + .07f * lift, z + .13f * swing * high * 3};
        part(q, (V){wide * k, high, z}, knee, r * 1.2f, r, 5, top);
        part(q, knee, toe, r, r * .9f, 5, foot);
    }
}

// A round door in a bank, a step, and somebody who's proud of both.
static void badgerDoor(V o, float yaw_, float open) {
    Stand q = stand(o, yaw_, 1);
    static const Color turf[] = {0x56713f, 0x63804a, 0x4c6638};
    for (int i = 0; i < 9; i++) {
        float a = (i - 4) * .36f, b = a + .37f;
        V l = {1.5f * sinf(a), -.2f, -.55f - .75f * cosf(a)}, r = {1.5f * sinf(b), -.2f, -.55f - .75f * cosf(b)}, top = {0, 1.16f, -.75f};
        tri(in(&q, l.x, l.y, l.z), in(&q, top.x, top.y, top.z), in(&q, r.x, r.y, r.z), turf[i % 3]);
    }
    // The front is one flat turf face with a hole in it the size of a badger
    for (int i = 0; i < 10; i++) {
        float a = i * PI / 10, b = a + PI / 10;
        V p = {.42f * cosf(a), .1f + .5f * sinf(a), -.44f}, r = {.42f * cosf(b), .1f + .5f * sinf(b), -.44f};
        V u = {1.52f * cosf(a), -.2f + 1.36f * sinf(a), -.56f}, v = {1.52f * cosf(b), -.2f + 1.36f * sinf(b), -.56f};
        quad(in(&q, p.x, p.y, p.z), in(&q, u.x, u.y, u.z), in(&q, v.x, v.y, v.z), in(&q, r.x, r.y, r.z), turf[i % 3]);
        part(&q, (V){p.x, p.y, p.z + .02f}, (V){r.x, r.y, r.z + .02f}, .05f, .05f, 5, 0x9a6a45);
        tri(in(&q, p.x, p.y, -.47f), in(&q, r.x, r.y, -.47f), in(&q, 0, .1f, -.47f), 0x2a1d24);
    }
    float s = sinf(open * 1.9f), c = cosf(open * 1.9f); // Hinge on the left
    V hinge = {-.42f, 0, -.41f};
    for (int i = 0; i < 10; i++) {
        float a = i * PI / 10, b = a + PI / 10, xa = .42f + .38f * cosf(a), xb = .42f + .38f * cosf(b);
        V m = in(&q, hinge.x + .42f * c, .1f, hinge.z + .42f * s), p = in(&q, hinge.x + xa * c, .1f + .46f * sinf(a), hinge.z + xa * s), r = in(&q, hinge.x + xb * c, .1f + .46f * sinf(b), hinge.z + xb * s);
        tri(m, p, r, i % 3 ? 0xc4553c : 0xb14a34);
        tri(m, r, p, 0x8f3a2c);
    }
    V step[4] = {in(&q, -.5f, .07f, -.42f), in(&q, .5f, .07f, -.42f), in(&q, .56f, .07f, .1f), in(&q, -.56f, .07f, .1f)};
    quad(step[1], step[0], step[3], step[2], 0xb7a894);
    quad(step[2], step[3], in(&q, -.56f, -.15f, .1f), in(&q, .56f, -.15f, .1f), 0x8f8070);
    // Boots by the door. Nobody knows whose.
    for (int k = 0; k < 2; k++)
        part(&q, (V){.68f + .16f * k, .02f, -.32f}, (V){.68f + .16f * k, .24f, -.34f}, .07f, .06f, 6, 0x6b4a3f);
}
static void badger(const Stand *q, float t, float act, bool asleep) {
    if (asleep) { // A nose, and a snore
        float puff = .5f + .5f * sinf(t * 1.4f);
        part(q, (V){0, .2f, -.5f}, (V){0, .19f, -.34f}, .19f, .1f, 8, CLEAN);
        for (int k = -1; k <= 1; k += 2)
            part(q, (V){.09f * k, .25f, -.5f}, (V){.07f * k, .23f, -.33f}, .07f, .045f, 5, SOOTBLACK);
        part(q, (V){0, .2f, -.36f}, (V){0, .2f, -.31f}, .045f, .035f, 6, SOOTBLACK);
        int first = nv;
        part(q, (V){.1f, .24f, -.3f}, (V){.1f + .1f * puff, .24f + .16f * puff, -.24f}, .012f, .02f + .08f * puff, 7, 0xcfeaf2);
        aglow(first);
        return;
    }
    float swing = sinf(t * 3.4f) * (1 - act), proud = act;
    part(q, (V){0, .1f, 0}, (V){0, .34f, .02f}, .2f, .23f, 9, GREYFUR);
    part(q, (V){0, .34f, .02f}, (V){0, .56f, .03f}, .23f, .14f, 9, GREYFUR);
    part(q, (V){0, .1f, .13f}, (V){0, .34f, .15f}, .12f, .14f, 9, CLEAN);
    part(q, (V){0, .34f, .15f}, (V){0, .52f, .1f}, .14f, .08f, 9, CLEAN);
    part(q, (V){0, .1f, -.16f}, (V){0, .2f, -.34f}, .08f, .03f, 6, CLEAN);
    for (int k = -1; k <= 1; k += 2)
        part(q, (V){.12f * k, .08f, .04f}, (V){.13f * k, .03f, .17f}, .08f, .06f, 6, SOOTBLACK);
    Stand head = *q;
    head.o = in(q, 0, .6f + .03f * proud, .05f);
    float turn = .25f * swing;
    head.s = q->s * cosf(turn) + q->c * sinf(turn), head.c = q->c * cosf(turn) - q->s * sinf(turn);
    part(&head, (V){0, .06f, -.07f}, (V){0, .06f, .1f}, .15f, .13f, 9, CLEAN);
    part(&head, (V){0, .06f, -.12f}, (V){0, .06f, -.06f}, .1f, .155f, 9, GREYFUR);
    part(&head, (V){0, .05f, .1f}, (V){0, .01f, .27f}, .125f, .05f, 8, CLEAN);
    part(&head, (V){0, .02f, .25f}, (V){0, .02f, .31f}, .042f, .032f, 6, SOOTBLACK);
    for (int k = -1; k <= 1; k += 2) {
        // Two stripes, from the back of the head right down to the nose
        part(&head, (V){.075f * k, .15f, -.08f}, (V){.08f * k, .125f, .09f}, .055f, .055f, 6, SOOTBLACK);
        part(&head, (V){.08f * k, .125f, .09f}, (V){.03f * k, .045f, .265f}, .055f, .02f, 6, SOOTBLACK);
        part(&head, (V){.1f * k, .125f, .125f}, (V){.107f * k, .127f, .143f}, .021f, .018f, 6, CLEAN);
        part(&head, (V){.15f * k, .13f, -.07f}, (V){.175f * k, .17f, -.07f}, .042f, .035f, 6, 0x5f6472);
        part(&head, (V){.177f * k, .172f, -.07f}, (V){.186f * k, .186f, -.07f}, .034f, .02f, 6, CLEAN);
    }
    // The broom goes from side to side until there's something to admire.
    V hold = {.17f, .42f, .22f}, tip = {.26f * swing + .3f * proud, .09f, .5f - .1f * proud};
    V high = {hold.x + (hold.x - tip.x) * .9f, hold.y + (hold.y - tip.y) * .9f, hold.z + (hold.z - tip.z) * .9f};
    part(q, high, tip, .018f, .018f, 5, 0xd79960);
    part(q, tip, (V){tip.x + .05f * swing, .01f, tip.z + .06f}, .05f, .13f, 7, 0xe8b64a);
    part(q, (V){.17f, .44f, .05f}, hold, .06f, .045f, 6, 0x5f6472);
    part(q, (V){-.17f, .44f, .05f}, proud > .5f ? (V){-.24f, .3f, .1f} : (V){(hold.x + tip.x) * .5f, .28f, .33f}, .06f, .045f, 6, 0x5f6472);
}
static void frog(const Stand *q, Beast b, int i) {
    static const Color green[] = {FROGGY, 0x6d9c45, 0x97c255, 0x5c8c50, 0xb0b84a};
    Color c = green[i % 5];
    float air = clamp(b.up * 5, 0, 1), sing = b.throat * (1 - air);
    if (b.splash > .01f) {
        float u = 1-b.splash;
        for (int k = 0; k < 5; ++k) {
            float a = k * (2 * PI / 5), d = .19f + .24f * u;
            V p = {d * sinf(a), .024f + .208f * sinf(PI*u), d * cosf(a)};
            part(q, p, (V){p.x,p.y+.05f,p.z}, .025f*b.splash, .014f, 5, 0xb7f7ff);
        }
    }
    part(q, (V){0, .1f, -.13f}, (V){0, .14f, .04f}, .09f, .14f, 8, c);
    part(q, (V){0, .14f, .04f}, (V){0, .16f, .15f}, .14f, .08f, 8, c);
    part(q, (V){0, .09f, .06f}, (V){0, .11f, .16f}, .1f + .05f * sing, .06f + .06f * sing, 7, FROGBELLY);
    for (int k = -1; k <= 1; k += 2) {
        V knee = {.19f * k, .13f - .05f * air, -.04f - .15f * air}, foot = {.17f * k, .02f - .04f * air, .06f - .4f * air};
        part(q, (V){.08f * k, .1f, -.09f}, knee, .06f, .045f, 5, c);
        part(q, knee, foot, .04f, .03f, 5, c);
        tri(in(q, foot.x - .04f, foot.y, foot.z), in(q, foot.x + .06f * k, foot.y + .005f, foot.z + .11f), in(q, foot.x + .05f, foot.y, foot.z), 0xc9b64c);
        part(q, (V){.1f * k, .1f, .1f}, (V){.12f * k, .02f + .05f * air, .17f + .06f * air}, .035f, .028f, 5, c);
        part(q, (V){.075f * k, .22f, .06f}, (V){.08f * k, .25f, .11f}, .052f, .045f, 7, c);
        part(q, (V){.08f * k, .25f, .1f}, (V){.082f * k, .252f, .135f}, .04f, .034f, 7, GILT);
        part(q, (V){.08f * k, .25f, .13f}, (V){.082f * k, .252f, .148f}, .02f, .016f, 5, SOOTBLACK);
    }
}
static void powder(const Stand *q, Beast b) {
    V hole = in(q, 0, 0, .34f);
    // Keep the drift on the ground. Loose snow fans out from the two
    // front paws, then drops back long before the fox looks up again.
    float y = q->o.y - b.up;
    float r = (b.dive - .55f) * .645f;
    taper(hole.x, y - .025f, hole.z, r, r * .7f, .115f * b.dive, 9, 0xffffff);
    if (b.splash <= 0)
        return;
    for (int j = 0; j < 6; j++) {
        float arc = b.splash * (1 - b.splash);
        float side = (j & 1 ? 1 : -1) * (.11f + (1 - b.splash) * (.35f + .041f * j));
        V v = in(q, side, 0, .36f + (j - 2) * .12f * (1 - b.splash));
        float size = .033f + .009f * (j % 3);
        taper(v.x, y - size + (.11f + .4f * arc) * b.splash + arc * (.91f + .13f * j),
              v.z, size, .007f, size * 1.7f, 4, SNOWFUR);
    }
}
static void fox(const Stand *q, Beast b, float act, float t) {
    float air = b.up / .59f, dive = b.dive, crouch = b.crouch;
    float haunch = .2f * dive - .11f * crouch;
    float bow = .12f * air - .29f * dive - .15f * crouch;
    float ear = .024f * sinf(t * 9) * act;
    V hips = {0, .36f + haunch, -.24f + .145f * dive};
    V chest = {0, .38f + bow, .18f + .044f * dive};
    part(q, hips, chest, .125f, .15f, 9, SNOWFUR);
    V rump = {0, hips.y + .013f, hips.z - .085f};
    part(q, rump, hips, .07f, .13f, 9, SNOWFUR);
    if (dive > .55f)
        powder(q, b);
    for (int i = 0; i < 4; i++) {
        bool fore = i < 2;
        float k = i % 2 ? 1 : -1;
        float swing = sinf(b.phase + (i == 0 || i == 3 ? 0 : PI)) * b.pace;
        float z = fore ? chest.z : hips.z;
        V top = {.08f * k, (fore ? chest.y : hips.y) - .04f, z};
        V knee = {.085f * k, .19f + (fore ? bow : haunch) * .65f,
                  z + .06f * swing + (fore ? .1f : -.12f) * (air + crouch) - (fore ? 0 : (.06f + k * .048f) * dive)};
        V toe = {.085f * k, .02f - (fore ? .24f * dive : 0),
                 z + .15f * swing + (fore ? .2f : -.26f) * air - (fore ? 0 : (.13f + k * .094f) * dive)};
        part(q, top, knee, .05f, .038f, 5, SNOWFUR);
        part(q, knee, toe, .042f, .046f, 6, SOOTBLACK); // Four mittens
    }
    float wave = sinf(t * 2) + dive * .37f * sinf(t * 13);
    V t1 = {.06f * wave, .46f + haunch * 1.3f, hips.z - .22f};
    V t2 = {.12f * wave, .52f + haunch * 1.8f, hips.z - .48f};
    V mid = {(t1.x + t2.x) * .5f, (t1.y + t2.y) * .5f + .02f, (t1.z + t2.z) * .5f};
    part(q, hips, t1, .05f, .1f, 8, SNOWSHADE);
    part(q, t1, mid, .1f, .12f, 8, SNOWFUR);
    part(q, mid, t2, .12f, .025f, 8, SNOWFUR);
    if (dive >= .995f)
        return; // Both ears below the surface.
    Stand head = *q;
    float y = .53f + .17f * air - .91f * dive - .18f * crouch;
    head.o = in(q, 0, y, .29f);
    part(q, chest, (V){0, y, .26f}, .12f, .09f, 7, SNOWFUR);
    part(&head, (V){0, .02f, -.05f}, (V){0, .02f, .08f}, .11f, .105f, 8, SNOWFUR);
    part(&head, (V){0, 0, .08f}, (V){0, -.03f, .23f}, .08f, .03f, 7, SNOWFUR);
    part(&head, (V){0, -.028f, .22f}, (V){0, -.028f, .25f}, .026f, .02f, 5, SOOTBLACK);
    dotEyes(&head, .062f, .035f, .1f, .018f);
    for (int k = -1; k <= 1; k += 2) {
        V l = in(&head, .02f * k, .09f, 0), r = in(&head, .12f * k, .07f, -.02f), top = in(&head, .1f * k + ear, .25f, 0), back = in(&head, .07f * k, .08f, -.08f);
        tri(l, r, top, PINKISH);
        tri(r, l, top, PINKISH);
        tri(l, top, back, SNOWSHADE);
        tri(back, top, l, SNOWSHADE);
        tri(r, back, top, SNOWSHADE);
        tri(top, back, r, SNOWSHADE);
    }
}
static void pig(const Stand *q, float phase, float pace, bool baby, float sitting, float t) {
    Color c = baby ? PIGLET : BRISTLE;
    float drop = -.1f * sitting, sniff = .02f * sinf(t * 7);
    fourLegs(q, .11f, .2f, .2f, .24f, .042f, phase, pace, c, 0x4f3630);
    part(q, (V){0, .36f + drop * 1.4f, -.3f}, (V){0, .4f + drop * .4f, -.02f}, .13f, .2f, 9, c);
    part(q, (V){0, .4f + drop * .4f, -.02f}, (V){0, .4f, .24f}, .2f, .16f, 9, c);
    if (baby)
        for (int k = -1; k <= 1; k++)
            part(q, (V){.09f * k, .55f - .04f * abs(k) + drop, -.24f}, (V){.1f * k, .58f - .05f * abs(k), .14f}, .022f, .022f, 4, STRAWSTRIPE);
    else
        for (int i = 0; i < 5; i++) // A crest of bristles
            tri(in(q, -.03f, .56f, -.2f + .1f * i), in(q, .03f, .56f, -.16f + .1f * i), in(q, 0, .7f - .02f * abs(i - 3), -.24f + .1f * i), 0x5b3a30);
    part(q, (V){0, .4f, .24f}, (V){0, .33f + sniff, .42f}, .15f, .085f, 8, c);
    part(q, (V){0, .33f + sniff, .41f}, (V){0, .325f + sniff, .46f}, .078f, .074f, 8, SNOUT);
    for (int k = -1; k <= 1; k += 2) {
        part(q, (V){.026f * k, .33f + sniff, .455f}, (V){.026f * k, .33f + sniff, .468f}, .014f, .013f, 4, SOOTBLACK);
        tri(in(q, .05f * k, .51f, .24f), in(q, .17f * k, .49f, .22f), in(q, .15f * k, .6f, .3f), k > 0 ? c : 0x8d6250);
        tri(in(q, .17f * k, .49f, .22f), in(q, .05f * k, .51f, .24f), in(q, .15f * k, .6f, .3f), k > 0 ? 0x8d6250 : c);
    }
    dotEyes(q, .095f, .42f, .34f, .02f);
    part(q, (V){0, .4f + drop, -.4f}, (V){.05f, .47f + drop, -.47f}, .018f, .012f, 4, c);
    part(q, (V){.05f, .47f + drop, -.47f}, (V){-.02f, .5f + drop, -.5f}, .012f, .01f, 4, c);
}
static void button(V m, float r, Color c, float yaw_) {
    float s = sinf(yaw_), k = cosf(yaw_);
    V a = {m.x - .012f * s, m.y, m.z - .012f * k}, b = {m.x + .012f * s, m.y, m.z + .012f * k};
    limb(a, b, r, r, 10, c);
    for (int i = 0; i < 4; i++) {
        float u = (i % 2 ? .3f : -.3f) * r, v = (i / 2 ? .3f : -.3f) * r;
        V o = {b.x + u * k, b.y + v, b.z - u * s};
        limb(o, (V){o.x + .006f * s, o.y, o.z + .006f * k}, r * .13f, r * .13f, 4, SOOTBLACK);
    }
}
static void squirrel(const Stand *q, float pace, float act, float t, int i) {
    static const Color buttons[] = {0x4aa3a8, 0xe0584a, 0xffd15c};
    float dig = pace < .1f ? (1 - act) * fabsf(sinf(t * 11)) : 0, tall = pace > .1f ? 0 : .3f + .7f * act;
    V hips = {0, .11f, -.05f}, chest = {0, .14f + .12f * tall, .1f - .07f * tall}, head = {0, .22f + .16f * tall, .17f - .06f * tall};
    part(q, hips, chest, .095f, .075f, 8, RUSSET);
    part(q, (V){0, .1f, .03f}, (V){0, .15f + .1f * tall, .13f - .06f * tall}, .06f, .05f, 6, CREAMY);
    part(q, chest, head, .06f, .06f, 6, RUSSET);
    part(q, (V){head.x, head.y, head.z - .03f}, (V){head.x, head.y, head.z + .05f}, .075f, .065f, 8, RUSSET);
    part(q, (V){head.x, head.y - .012f, head.z + .05f}, (V){head.x, head.y - .025f, head.z + .11f}, .05f, .022f, 6, CREAMY);
    part(q, (V){head.x, head.y - .02f, head.z + .105f}, (V){head.x, head.y - .02f, head.z + .122f}, .014f, .01f, 4, SOOTBLACK);
    for (int k = -1; k <= 1; k += 2) {
        part(q, (V){.045f * k, head.y + .05f, head.z - .01f}, (V){.06f * k, head.y + .15f, head.z - .02f}, .025f, .008f, 4, RUSSET);
        part(q, (V){.056f * k, head.y + .012f, head.z + .05f}, (V){.062f * k, head.y + .014f, head.z + .062f}, .016f, .013f, 5, SOOTBLACK);
        part(q, (V){.07f * k, .08f, -.03f}, (V){.08f * k, .02f, .07f}, .05f, .026f, 5, RUSSET);
        V hand = {.035f * k, act > .4f ? .27f : .06f + .05f * dig, act > .4f ? .19f : .2f};
        part(q, (V){.05f * k, chest.y, chest.z + .02f}, hand, .026f, .02f, 5, RUSSET);
    }
    // More tail than squirrel
    float sway = .04f * sinf(t * 2.3f + i);
    V a = {sway * .4f, .2f, -.2f}, b = {sway, .42f, -.23f}, c = {sway * 1.4f, .55f, -.12f};
    part(q, hips, a, .05f, .085f, 7, RUSSET);
    part(q, a, b, .085f, .1f, 7, 0xd4703a);
    part(q, b, c, .1f, .03f, 7, 0xe58a4a);
    if (act > .4f)
        button(in(q, 0, .28f, .215f), .06f, buttons[i % 3], atan2f(q->s, q->c));
    else if (pace < .1f) { // Half in and half out of the ground
        V m = in(q, 0, .02f, .25f);
        taper(m.x, m.y - .02f, m.z, .1f, .05f, .05f, 7, 0x6b4a36);
        button((V){m.x, m.y + .06f, m.z}, .04f, buttons[i % 3], atan2f(q->s, q->c));
    }
}
static void mouse(const Stand *q, float phase, float pace, float turn, float t, int i) {
    static const Color fur[] = {SOOT, 0x7f7683, 0x5d5763, 0x8d8490};
    Color c = fur[i % 4];
    Stand b = *q;
    b.s = q->s * cosf(turn) + q->c * sinf(turn), b.c = q->c * cosf(turn) - q->s * sinf(turn);
    float bob = .01f * fabsf(sinf(phase)) * pace;
    part(&b, (V){0, .08f + bob, -.08f}, (V){0, .1f + bob, .03f}, .055f, .08f, 7, c);
    part(&b, (V){0, .1f + bob, .03f}, (V){0, .1f + bob, .12f}, .08f, .035f, 7, c);
    part(&b, (V){0, .1f + bob, .115f}, (V){0, .1f + bob, .135f}, .016f, .012f, 4, PINKISH);
    for (int k = -1; k <= 1; k += 2) {
        part(&b, (V){.055f * k, .16f + bob, .02f}, (V){.06f * k, .165f + bob, .035f}, .05f, .048f, 7, c);
        part(&b, (V){.06f * k, .165f + bob, .034f}, (V){.061f * k, .166f + bob, .04f}, .034f, .032f, 6, PINKISH);
        part(&b, (V){.036f * k, .12f + bob, .085f}, (V){.04f * k, .122f + bob, .097f}, .013f, .011f, 5, SOOTBLACK);
        part(&b, (V){.04f * k, .04f, .05f}, (V){.045f * k, .01f, .07f + .02f * sinf(phase + k) * pace}, .018f, .016f, 4, PINKISH);
    }
    V tail = {.03f * sinf(t * 2 + i), .05f, -.2f};
    part(&b, (V){0, .06f, -.12f}, tail, .012f, .01f, 4, PINKISH);
    part(&b, tail, (V){.07f * sinf(t * 2 + i + .6f), .07f, -.31f}, .01f, .006f, 4, PINKISH);
}
static void warmBrick(V o, float yaw_, float t) {
    Stand q = stand(o, yaw_, 1);
    V m = in(&q, 0, 0, 1);
    glowPool(EMBERFALL, m.x, m.z, .75f, 90 + (int)(12 * sinf(t * 3)), 0xff9a4c);
    box3(m.x, o.y, m.z, .24f, .07f, .17f, 0x8f4431);
    int first = nv;
    box3(m.x, o.y + .07f, m.z, .21f, .015f, .14f, 0xff9a52);
    for (int i = 0; i < 3; i++) { // The warm goes up
        float f = fmodf(t * .3f + i / 3.f, 1), x = m.x - .12f + .12f * i + .03f * sinf(t * 3 + i * 2);
        limb((V){x, o.y + .1f + .4f * f, m.z}, (V){x + .02f * sinf(t * 4 + i), o.y + .18f + .4f * f, m.z}, .012f * (1 - f), .004f, 4, 0xffd9a0);
    }
    aglow(first);
    V sign = in(&q, .42f, 0, 1.05f); // PLEASE QUEUE, in mouse
    limb(sign, (V){sign.x, sign.y + .28f, sign.z}, .012f, .012f, 4, 0x6b4a3f);
    box3(sign.x, sign.y + .27f, sign.z, .09f, .1f, .01f, 0xf4ead2);
}
static void seal(const Stand *q, float t, float act, int i) {
    static const Color coat[] = {SANDY, 0xbfa583, 0xd9c4a4};
    Color c = coat[i % 3];
    float breath = .012f * sinf(t * 1.1f + i), wave = i ? 0 : act, scratch = i ? fmaxf(0, sinf(t * .6f + i * 2)) : 0, clap = i ? act : 0;
    // Head and tail in the air, middle on the sand
    V head = {0, .4f + .06f * act + breath, .56f}, chest = {0, .2f + breath, .32f}, middle = {0, .17f, -.12f}, tail = {0, .12f, -.62f}, fin = {0, .3f + .05f * sinf(t * .8f + i), -.84f};
    part(q, middle, chest, .23f + breath, .2f, 10, c);
    part(q, chest, head, .2f, .13f, 9, c);
    part(q, middle, tail, .23f + breath, .1f, 9, c);
    part(q, tail, fin, .1f, .05f, 7, c);
    for (int k = -1; k <= 1; k += 2) {
        tri(in(q, 0, fin.y, fin.z + .03f), in(q, .17f * k, fin.y + .1f, fin.z - .15f), in(q, .03f * k, fin.y + .05f, fin.z - .17f), k > 0 ? 0xa88f6e : 0xb79c7a);
        tri(in(q, .17f * k, fin.y + .1f, fin.z - .15f), in(q, 0, fin.y, fin.z + .03f), in(q, .03f * k, fin.y + .05f, fin.z - .17f), k > 0 ? 0xb79c7a : 0xa88f6e);
    }
    part(q, (V){0, head.y, head.z - .04f}, (V){0, head.y + .02f, head.z + .09f}, .15f, .135f, 9, c);
    for (int k = -1; k <= 1; k += 2) {
        part(q, (V){.045f * k, head.y - .03f, head.z + .17f}, (V){.05f * k, head.y - .035f, head.z + .23f}, .065f, .045f, 7, SANDPALE);
        for (int j = 0; j < 3; j++)
            part(q, (V){.08f * k, head.y - .03f, head.z + .22f}, (V){.23f * k, head.y - .06f + .035f * j, head.z + .23f}, .005f, .003f, 3, CLEAN);
    }
    part(q, (V){0, head.y + .01f, head.z + .2f}, (V){0, head.y + .012f, head.z + .24f}, .032f, .026f, 6, SOOTBLACK);
    dotEyes(q, .075f, head.y + .06f, head.z + .16f, .03f);
    float up = wave * (.85f + .15f * sinf(t * 7));
    V paw = {.3f + .06f * sinf(t * 7) * wave, .1f + .58f * up + .12f * scratch, .36f + .08f * up};
    part(q, (V){.17f, .2f, .26f}, paw, .075f, .05f, 6, 0xb79c7a);
    part(q, (V){-.17f, .2f, .26f}, (V){-.3f + .14f * clap, .04f + .12f * clap * fabsf(sinf(t * 8)), .42f}, .075f, .05f, 6, 0xb79c7a);
    for (int j = 0; j < 4; j++)
        part(q, (V){.09f * sinf(j * 2.1f + i), .37f, -.3f + .15f * j}, (V){.09f * sinf(j * 2.1f + i), .4f, -.3f + .15f * j}, .028f, .012f, 5, 0xa88f6e);
}
static void pigeon(const Stand *q, float phase, float pace, float air, float bow, bool king, float t) {
    float bob = air > .1f ? 0 : .045f * sinf(phase * 1.3f) * pace, down = bow * .16f;
    part(q, (V){0, .19f, -.13f}, (V){0, .21f, .02f}, .07f, .115f, 8, PIGEONY);
    part(q, (V){0, .21f, .02f}, (V){0, .23f - down * .5f, .12f}, .115f, .08f, 8, PIGEONY);
    part(q, (V){0, .23f - down * .5f, .11f}, (V){0, .36f - down, .13f + bob + down * .5f}, .078f, .05f, 7, THROAT);
    V head = {0, .38f - down, .14f + bob + down * .6f};
    part(q, (V){0, head.y, head.z - .02f}, (V){0, head.y, head.z + .03f}, .056f, .05f, 8, PIGEONY);
    part(q, (V){0, head.y - .008f, head.z + .035f}, (V){0, head.y - .02f, head.z + .09f}, .02f, .007f, 5, 0xd79960);
    for (int k = -1; k <= 1; k++) // The crown. They were born with it.
        part(q, (V){.018f * k, head.y + .035f, head.z}, (V){.045f * k, head.y + .11f - .012f * abs(k), head.z - .012f}, .012f, .014f, 4, GILT);
    if (king)
        part(q, (V){-.03f, head.y - .025f, head.z + .1f}, (V){.03f, head.y - .025f, head.z + .1f}, .028f, .022f, 5, 0xe0b06a);
    part(q, (V){0, .19f, -.12f}, (V){0, .16f, -.33f}, .05f, .035f, 5, PIGEONWING);
    for (int k = -1; k <= 1; k += 2) {
        part(q, (V){.036f * k, head.y + .008f, head.z + .034f}, (V){.042f * k, head.y + .008f, head.z + .046f}, .014f, .012f, 5, SOOTBLACK);
        if (air > .1f) {
            float beat = sinf(t * 22) * .8f + .25f, w = cosf(beat), h = sinf(beat);
            V r = {.07f * k, .26f, .08f}, e = {(.08f + .42f * w) * k, .26f + .42f * h, .05f}, b = {(.08f + .28f * w) * k, .26f + .28f * h, -.17f}, s = {.07f * k, .24f, -.12f};
            quad(in(q, r.x, r.y, r.z), in(q, e.x, e.y, e.z), in(q, b.x, b.y, b.z), in(q, s.x, s.y, s.z), PIGEONWING);
            quad(in(q, s.x, s.y, s.z), in(q, b.x, b.y, b.z), in(q, e.x, e.y, e.z), in(q, r.x, r.y, r.z), 0xb4bcd4);
        } else {
            part(q, (V){.085f * k, .24f, .06f}, (V){.06f * k, .19f, -.21f}, .062f, .02f, 6, PIGEONWING);
            float s = sinf(phase + (k > 0 ? 0 : PI)) * pace;
            part(q, (V){.04f * k, .12f, 0}, (V){.045f * k, .01f + .03f * fmaxf(0, s), .05f * s}, .014f, .011f, 4, 0xf2927c);
            part(q, (V){.045f * k, .01f, .05f * s}, (V){.045f * k, .008f, .05f * s + .06f}, .012f, .008f, 4, 0xf2927c);
        }
    }
}

static float size(int kind, int i) {
    switch (kind) {
    case BROOM_BADGER:
        return 1.12f;
    case PUDDLE_FROG:
        return 1 - .07f * (i % 3);
    case TRUFFLE_PIG:
        return i ? .46f - .03f * (i % 2) : 1.28f;
    case BUTTON_SQUIRREL:
        return 1.35f;
    case CINDER_MOUSE:
        return 1.2f - .08f * (i % 3);
    case SAND_SEAL:
        return 1.15f - .18f * (i % 3);
    case CROWN_PIGEON:
        return 1.2f - .05f * (i % 3);
    default:
        return 1.15f;
    }
}
static void one(int kind, V at, float yaw_, float k, int i, Beast b, float act, float shy, float t, bool asleep, int count) {
    Stand q = stand(at, yaw_, k);
    switch (kind) {
    case BROOM_BADGER:
        badger(&q, t, act, asleep);
        break;
    case PUDDLE_FROG:
        frog(&q, b, i);
        break;
    case MITTEN_FOX:
        fox(&q, b, shy > 0 ? 0 : act, t);
        break;
    case TRUFFLE_PIG:
        pig(&q, b.phase, b.pace, i > 0, i == count - 1 && i ? clamp(1 - b.pace * 4, 0, 1) : 0, t + i);
        break;
    case BUTTON_SQUIRREL:
        squirrel(&q, b.pace, act, t, i);
        break;
    case CINDER_MOUSE: {
        bool first = fmodf(i + count * 100 - fmodf(floorf(t * .2f), count), count) == 0 && fmodf(t * .2f, 1) < .8f;
        mouse(&q, b.phase, b.pace, first ? PI * clamp(sinf(t * .9f) * 2 + .5f, 0, 1) : 0, t, i);
        break;
    }
    case SAND_SEAL:
        seal(&q, t, act, i);
        break;
    default: {
        // A ripple of bows goes round the audience, one beak at a time.
        float curtsy = count > 1 ? fmodf(t * .34f + 1.f - (float)(i - 1) / (count - 1), 1) : 0;
        float bend = i && curtsy < .38f ? sinf(PI * curtsy / .38f) : 0;
        pigeon(&q, b.phase, b.pace, shy, act * bend, !i && act > .3f, t);
    }
    }
}
void neighborScene(const Game *g) {
    int area = g->p.area;
    for (int s = 0; s < HAUNTS; s++) {
        const Haunt *h = haunts + s;
        if (h->area != area)
            continue;
        float d = dist(eye.x - h->at.x, eye.z - h->at.z);
        if (d > 27 || !inView(h->at.x, h->at.z, 2.6f))
            continue;
        float t = g->tick * DT + s * 7.3f, shy = g->neighbors.shy[s], act = g->neighbors.looking == s + 1 ? g->neighbors.act : 0;
        bool asleep = !upAndAbout(&g->p, h->kind);
        if (h->kind == BROOM_BADGER) {
            badgerDoor((V){h->at.x, surface(area, h->at.x, h->at.z), h->at.z}, h->yaw, 1 - clamp(shy * 1.4f, 0, 1));
            if (shy > .7f) // In, and the door shut
                continue;
        }
        if (h->kind == CINDER_MOUSE)
            warmBrick((V){h->at.x, surface(area, h->at.x, h->at.z), h->at.z}, h->yaw, t);
        for (int i = 0; i < h->count; i++) {
            Beast b = beastAt(g, s, i);
            float k = size(h->kind, i);
            V at = {b.at.x, surface(area, b.at.x, b.at.z) + b.up, b.at.z};
            if (asleep)
                at = (V){h->at.x, surface(area, h->at.x, h->at.z), h->at.z};
            contact(area, at.x, at.z, .26f * k, (h->kind == SAND_SEAL ? .8f : .3f) * k, b.up > .2f ? 60 : 118);
            one(h->kind, at, asleep ? h->yaw : b.yaw, k, i, b, act, shy, t, asleep, h->count);
            stats.actors++;
        }
    }
}
// Down to the height of whoever it is.
void neighborLens(const Game *g) {
    static const float back[WILD_KINDS] = {2.5f, 2.6f, 2.8f, 3.6f, 1.9f, 1.9f, 3.4f, 2.4f}, middle[WILD_KINDS] = {.42f, .22f, .38f, .3f, .24f, .14f, .3f, .24f},
                       over[WILD_KINDS] = {.35f, .75f, .45f, 1.1f, .42f, .7f, .7f, .7f};
    int spot = g->neighbors.looking - 1, area = g->p.area;
    const Haunt *h = haunts + spot;
    int k = h->kind;
    float x = h->at.x - g->p.x, z = h->at.z - g->p.z, d = fmaxf(dist(x, z), .4f), r = fminf(d, back[k]), focus = surface(area, h->at.x, h->at.z) + middle[k];
    eye.x = h->at.x - x * r / d;
    eye.z = h->at.z - z * r / d;
    eye.y = fmaxf(focus + over[k], surface(area, eye.x, eye.z) + .5f);
    yaw = atan2f(x, z);
    pitch = atan2f(eye.y - focus, r);
    lensScale = clamp(.36f * r, .5f, 1);
}

// Eight frames on a stand beside Ivi's house, two rows of four under a little
// roof. A small likeness stands in each as soon as its page is finished.
void ivisFrames(const Game *g) {
    const Site *s = sites + IVI_FRAMES;
    float x = s->x, z = s->z + 1.1f;
    if (g->p.area != FIELD || !framesOpen(&g->p) || dist(x - eye.x, z - eye.z) > 40 || !inView(x, z, 1.8f))
        return;
    float y = ground(x, z), t = g->poseTime * DT;
    bool close = eye.z < z && dist(x - eye.x, z - eye.z) < 13;
    contact(FIELD, x, z, 1.2f, .4f, 120);
    for (int k = -1; k <= 1; k += 2)
        limb((V){x + 1.0f * k, y - .3f, z}, (V){x + 1.0f * k, y + 1.98f, z}, .06f, .05f, 6, 0x6b4a3f);
    box3(x, y + .56f, z + .06f, .97f, 1.3f, .03f, 0x7fae86);
    V a = {x - 1.2f, y + 1.86f, z - .42f}, b = {x + 1.2f, y + 1.86f, z - .42f}, c = {x + 1.2f, y + 2.2f, z}, d = {x - 1.2f, y + 2.2f, z};
    V e = {x - 1.2f, y + 1.86f, z + .42f}, f = {x + 1.2f, y + 1.86f, z + .42f};
    quad(b, a, d, c, 0xc4553c); // For the rain
    quad(e, f, c, d, 0xb14a34);
    for (int k = 0; k < WILD_KINDS; k++) {
        float u = x - .72f + .48f * (k % 4), v = y + (k < 4 ? 1.24f : .64f);
        bool full = wildNoted(&g->p, k);
        Color rim = full ? 0xffc84a : 0xd79960;
        box3(u, v, z - .04f, .225f, .035f, .08f, rim);
        box3(u, v + .49f, z - .03f, .225f, .035f, .06f, rim);
        for (int j = -1; j <= 1; j += 2)
            box3(u + .21f * j, v + .035f, z - .03f, .02f, .46f, .06f, rim);
        box3(u, v + .035f, z + .01f, .19f, .455f, .012f, full ? 0xfff3d6 : 0xe6dcc4);
        if (!close)
            continue;
        if (full) {
            static const float fit[WILD_KINDS] = {.44f, .95f, .42f, .42f, .62f, 1.1f, .3f, .78f};
            one(k, (V){u, v + .035f, z - .1f}, PI + .7f * sinf(t * .4f + k), fit[k], 0, (Beast){0}, 0, 0, t, false, 1);
        } else // A question mark, in Ivi's best paint
            for (int i = 0; i < 4; i++) {
                static const Point mark[] = {{-.06f, .3f}, {0, .36f}, {.06f, .29f}, {0, .2f}, {0, .15f}};
                limb((V){u + mark[i].x, v + mark[i].z, z - .02f}, (V){u + mark[i + 1].x, v + mark[i + 1].z, z - .02f}, .014f, .014f, 4, 0xb7a37c);
            }
    }
}
