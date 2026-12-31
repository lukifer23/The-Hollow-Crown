#include "rig.h"

enum { POST, BREAST, FACE_PLATE, EYE_A, EYE_B, BEAK, CREST, WING_A, WING_B, MITT_A, MITT_B };
enum {
    NAVY,
    COPPER,
    OAK,
    GOLD_RIM,
    SHADE,
    WALNUT,
    PEARL,
    SCARLET,
    INK_FEATHER,
    SUN_EYE,
    PUPIL,
    LUMEN,
    HONEY,
    JADE,
    PLUME_RED,
    PAINTS
};
#include "captain.h"

// A round navy cap with a gold band. The feathers fan across the front,
// so you can count how many she's still got from anywhere in the ring.
void bestCap(V at, V up, V side, V front, float size, int feathers) {
    V top = addV(at, scaleV(up, .2f * size));
    limb(at, addV(at, scaleV(up, .075f * size)), .47f * size, .45f * size, 12, 0xe0a83c);
    limb(addV(at, scaleV(up, .07f * size)), top, .43f * size, .27f * size, 12, 0x28436f);
    limb(top, addV(top, scaleV(up, .07f * size)), .27f * size, .06f * size, 12, 0x34568a);
    for (int i = 0; i < feathers; ++i) {
        float a = (i - (CAP_FEATHERS - 1) * .5f) * .34f;
        V foot = addV(at, addV(scaleV(side, .4f * size * sinf(a)), scaleV(front, .4f * size * cosf(a))));
        V lean = addV(scaleV(up, .96f), addV(scaleV(side, .62f * sinf(a)), scaleV(front, .13f)));
        V middle = addV(foot, scaleV(lean, .27f * size)), tip = addV(foot, scaleV(lean, .56f * size));
        limb(foot, middle, .017f * size, .075f * size, 5, 0xffc23d);
        limb(middle, tip, .075f * size, .006f * size, 5, 0xffe39a);
    }
}

void coach(const Enemy *e, V pos, float time) {
    owl(e, pos, time, 1, -1);
}
// The same brass owl at two sizes. A negative cap is a bare head.
void owl(const Enemy *e, V pos, float time, float scale, int cap) {
    Rig r;
    Color colors[] = {0x275075, 0xce742e, 0x90432e, 0xffc652, 0x2d2433,
                      0x563142, 0xffedbe, 0xd83434, 0x162b4e, e->wind ? 0xff8642 : 0xffc72d,
                      0x191a31, 0xfffeed, 0xff8b28, 0x62ecec, 0x952143};
    _Static_assert(COUNT(colors) == PAINTS, "owl palette");
    if (e->flash > 4) {
        colors[SCARLET] = 0xffefa7;
        colors[PEARL] = 0x8dfcef;
        colors[NAVY] = 0x4f819a;
    }
    paintRig(&r, colors, PAINTS);
    Joint *j = r.pose;
    rootJoint(j + POST, pos, e->yaw, scale);
    float ready = e->wind ? clamp(((e->windLength ? e->windLength : 64) - e->wind) * .065f, 0, 1) : 0;
    float strike = e->wind ? clamp((9 - e->wind) / 8.f, 0, 1)
                   : e->state == RECOVER
                       ? clamp(1 - (species[BRASS_OWL].rest - e->wait) * .063f, 0, 1)
                       : 0;
    float hurt = e->flash * .106f;
    float side = e->attacks % 2 ? -1 : 1;
    if (e->state == RECOVER)
        side = -side;
    float breath = sinf(time * 2.73f);
    rotateJoint(j + BREAST, j + POST, (V){0, .258f, 0},
                .034f * breath - .132f * ready + .381f * strike - .214f * hurt,
                side * (.415f * ready - .628f * strike), .044f * breath + .083f * hurt);
    float nod = e->stun ? .42f : .074f * sinf(time * 4);
    rotateJoint(j + FACE_PLATE, j + BREAST, (V){0, 1.433f, 0}, nod,
                .587f * side * (strike - ready * .6f), .127f * sinf(time * 1.779f) + .292f * hurt);
    rotateJoint(j + CREST, j + FACE_PLATE, (V){-.11f, 2.35f, -.197f},
                .32f * breath + .538f * strike, 0, 0);
    rotateJoint(j + BEAK, j + FACE_PLATE, (V){0, 1.718f, .439f},
                .186f * sinf(time * 5) + .56f * strike, 0, 0);
    for (int k = 0; k < 2; k++) {
        int s = k ? 1 : -1;
        V center = {s * .298f, 1.909f, .501f};
        Joint *eye = j + EYE_A + k;
        *eye = j[FACE_PLATE];
        V pivot = transform(eye, center);
        float blink = e->stun ? .16f : clamp((.992f - sinf(time * 1.651f)) * 29, .067f, 1);
        eye->y = scaleV(eye->y, blink);
        eye->pos = addV(pivot, scaleV(vector(eye, center), -1));
        Joint *w = j + WING_A + k, *hand = j + MITT_A + k;
        float wind = (s == side ? ready : 0), thrust = (s == side ? strike : 0);
        rotateJoint(w, j + BREAST, (V){s * .421f, 1.287f, 0}, .193f - .721f * wind + .17f * thrust,
                    s * (-.261f + .64f * wind), s * (.176f * breath - .16f + .446f * wind));
        rotateJoint(hand, w, (V){s * .87f, 1.335f, .353f}, .114f * breath, -.071f * s, 0);
        V socket = transform(w, (V){s * .87f, 1.335f, .26f});
        V push = vector(j + POST, (V){-s * .635f * thrust, .154f * thrust, 1.22f * thrust});
        hand->pos = addV(hand->pos, push);
        if (thrust > .03f)
            limb(socket, transform(hand, (V){s * .87f, 1.335f, .408f}), .106f * scale, .094f * scale, 6, 0xe4ad57);
    }
    drawModel(&r, &captain);
    drawModel(&r, &captainWings);
    if (cap >= 0) {
        Joint *h = j + FACE_PLATE;
        bestCap(transform(h, (V){0, 2.42f, -.03f}), vector(h, (V){0, 1, 0}), vector(h, (V){1, 0, 0}),
                vector(h, (V){0, 0, 1}), 1, cap);
    }
}
