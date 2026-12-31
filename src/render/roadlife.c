#include "rig.h"
#include "printshape.h"

// Who lives along the wardens' road. Each animal is drawn where the journal's
// study looks for it, so what a traveler sees is what goes in the book.
enum { TOAST = 0xb9743c, CRUMB = 0xffe3a3, OWL_TAN = 0xc58d57, OWL_CREAM = 0xffe8b8, OTTER_COAT = 0x7d4a37,
       OTTER_PALE = 0xe7c89a, BIRD_GREY = 0x66718c, BIRD_DARK = 0x404a66, BIRD_LEG = 0xf2927c,
       FIN = 0x9fb8c6, FIN_LIGHT = 0xd5e6e6, DARKEST = 0x241f30, WARM = 0xffdc82, OILED = 0xb87b46 };
static V up(V p, float h) {
    return (V){p.x, p.y + h, p.z};
}
static void aglow(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
// A tiny frame of reference, forward along the yaw.
typedef struct {
    V o;
    float s, c, k;
    bool cling; // Head up against a wall, with its back to the room.
} Spot;
static Spot spot(V o, float turn, float size) {
    return (Spot){o, sinf(turn), cosf(turn), size, false};
}
static V in(const Spot *q, float side, float height, float ahead) {
    if (q->cling) {
        float h = height;
        height = ahead;
        ahead = h;
    }
    side *= q->k;
    ahead *= q->k;
    return (V){q->o.x + side * q->c + ahead * q->s, q->o.y + height * q->k, q->o.z - side * q->s + ahead * q->c};
}
static float far(V p) {
    return dist(eye.x - p.x, eye.z - p.z);
}

static void toastMoth(V at, float turn, float t, float size, bool resting) {
    Spot q = spot(at, turn, size);
    q.cling = resting;
    // Slow open and shut while it warms one side, quick when it moves.
    float beat = resting ? .3f + .3f * sinf(t * 1.6f) : .35f + .75f * sinf(t * 17);
    for (int s = -1; s <= 1; s += 2) {
        float w = cosf(beat), h = sinf(beat);
        V root = in(&q, .03f * s, 0, .05f), tail = in(&q, .03f * s, 0, -.13f);
        V lead = in(&q, .5f * w * s, .5f * h, .32f), tip = in(&q, .66f * w * s, .66f * h, .1f);
        V mid = in(&q, .42f * w * s, .42f * h, -.05f), low = in(&q, .33f * w * s, .33f * h, -.37f);
        // Crust round the outside, butter in the middle. Both sides are the same.
        tri(root, lead, tip, TOAST);
        tri(root, tip, mid, TOAST);
        tri(tail, mid, low, TOAST);
        V a = in(&q, .1f * w * s, .1f * h + .012f, .06f), b = in(&q, .43f * w * s, .43f * h + .012f, .23f);
        V c = in(&q, .5f * w * s, .5f * h + .012f, .1f), d = in(&q, .28f * w * s, .28f * h + .012f, -.22f);
        tri(a, b, c, CRUMB);
        tri(a, c, d, CRUMB);
        V under = in(&q, .1f * w * s, .1f * h - .012f, .06f), v = in(&q, .43f * w * s, .43f * h - .012f, .23f);
        V x = in(&q, .5f * w * s, .5f * h - .012f, .1f), y = in(&q, .28f * w * s, .28f * h - .012f, -.22f);
        tri(under, x, v, CRUMB);
        tri(under, y, x, CRUMB);
        linkBeam(in(&q, .02f * s, .03f, .17f), in(&q, .15f * s, .13f, .37f), .012f * size, .02f * size, 3, TOAST);
    }
    limb(in(&q, 0, 0, -.2f), in(&q, 0, .01f, .12f), .035f * size, .055f * size, 6, OWL_TAN);
    limb(in(&q, 0, .01f, .12f), in(&q, 0, .02f, .21f), .06f * size, .045f * size, 6, 0xfff5da);
}
static void toastMoths(const Game *g, float t) {
    if (!roadHome(&g->p, TOAST_MOTH))
        return;
    Roost h = roadPerch(g, TOAST_MOTH);
    V lamp = {h.at.x, surface(BELLBOUGH, h.at.x, h.at.z) + h.height, h.at.z};
    if (far(lamp) > 24 || !inView(lamp.x, lamp.z, 1.4f))
        return;
    float away = atan2f(eye.x - lamp.x, eye.z - lamp.z);
    // One rests on the glass on the traveler's side. Two more take turns round it.
    V rest = {lamp.x + .3f * sinf(away), lamp.y + .02f, lamp.z + .3f * cosf(away)};
    toastMoth(rest, away, t, .72f, true);
    for (int i = 0; i < 2; i++) {
        float a = t * (1.1f - .25f * i) + i * 2.6f, r = .62f + .16f * sinf(t * .7f + i);
        V at = {lamp.x + r * sinf(a), lamp.y + .12f + .2f * sinf(t * 1.3f + 2 * i), lamp.z + r * cosf(a)};
        toastMoth(at, a + PI * .5f, t + i, .46f, false);
    }
    stats.actors++;
}

static void lanternOwl(const Game *g, float t) {
    if (!roadHome(&g->p, LANTERN_OWL))
        return;
    Roost h = roadPerch(g, LANTERN_OWL);
    V at = {h.at.x, h.height, h.at.z};
    if (!inView(at.x, at.z, 1))
        return;
    // Very still while anybody moves about. A blink and a slow turn of the head
    // reward whoever stands quietly.
    float calm = clamp(g->wild.spray == -1 - LANTERN_OWL ? g->wild.still / 26.f : 0, 0, 1);
    float turn = clamp(remainderf(atan2f(g->p.x - at.x, g->p.z - at.z) - h.yaw, 2 * PI), -1.1f, 1.1f) * calm;
    float beat = fmodf(t + 1, calm > 0 ? 2.9f : 9);
    bool shut = beat < .17f || (beat > .34f && beat < .45f);
    Spot q = spot(at, h.yaw, .82f), head = spot(up(at, .62f * .82f), h.yaw + turn, .82f);
    taper(at.x, at.y, at.z, .24f, .3f, .24f, 8, OWL_TAN);
    taper(at.x, at.y + .24f, at.z, .3f, .24f, .3f, 8, OWL_TAN);
    limb(in(&q, 0, .3f, .12f), in(&q, 0, .31f, .32f), .27f, .2f, 11, OWL_CREAM);
    for (int i = 0; i < 6; i++) {
        float x = .1f * (i % 3 - 1), y = .4f - .11f * (i / 3);
        tri(in(&q, x - .05f, y, .335f), in(&q, x + .05f, y, .335f), in(&q, x, y - .07f, .335f), 0xd99a4e);
    }
    taper(head.o.x, head.o.y - .03f, head.o.z, .25f, .3f, .22f, 9, OWL_TAN);
    taper(head.o.x, head.o.y + .19f, head.o.z, .3f, .16f, .16f, 9, OWL_TAN);
    for (int s = -1; s <= 1; s += 2) {
        limb(in(&q, .3f * s, .55f, 0), in(&q, .27f * s, .1f, -.05f), .12f, .05f, 6, 0x9b6440);
        tri(in(&head, .1f * s, .4f, .08f), in(&head, .33f * s, .34f, 0), in(&head, .3f * s, .62f, .02f), 0x9b6440);
        tri(in(&head, .1f * s, .4f, .08f), in(&head, .3f * s, .62f, .02f), in(&head, .16f * s, .36f, -.12f), 0x9b6440);
        V o = in(&head, .14f * s, .17f, .28f), f = in(&head, .15f * s, .17f, .355f);
        limb(o, f, .15f, .14f, 9, OWL_CREAM);
        if (shut)
            linkBeam(in(&head, .06f * s, .15f, .37f), in(&head, .23f * s, .15f, .36f), .018f, .018f, 4, DARKEST);
        else {
            limb(f, in(&head, .15f * s, .17f, .37f), .1f, .1f, 9, 0xffc84a);
            limb(in(&head, .15f * s, .17f, .37f), in(&head, .15f * s, .17f, .382f), .062f, .062f, 8, DARKEST);
            box3(in(&head, .17f * s, .2f, .39f).x, in(&head, .17f * s, .2f, .39f).y,
                 in(&head, .17f * s, .2f, .39f).z, .016f, .032f, .016f, 0xffffff);
        }
        for (int k = -1; k <= 1; k++)
            linkBeam(in(&q, .1f * s, .02f, .16f), in(&q, .1f * s + .04f * k, .01f, .32f), .025f, .016f, 4, 0xe9a04a);
    }
    tri(in(&head, -.05f, .15f, .35f), in(&head, .05f, .15f, .35f), in(&head, 0, .02f, .43f), 0xf0a94e);
    stats.actors++;
}

typedef struct {
    float turn, size, sit, look, breath;
    Color coat;
    bool asleep, reach;
} OtterPose;
static void otter(V at, OtterPose p) {
    Spot q = spot(at, p.turn, p.size);
    float h = p.sit, b = .012f * p.breath;
    V hips = in(&q, 0, .2f, -.12f), chest = in(&q, 0, .24f + .5f * h + b, .42f - .42f * h);
    V neck = in(&q, 0, .34f + .67f * h + b, .56f - .5f * h);
    limb(hips, chest, .2f * p.size, .17f * p.size, 8, p.coat);
    limb(chest, neck, .17f * p.size, .13f * p.size, 8, p.coat);
    // The tail is a rudder. It lies flat behind and bends round when asleep.
    float curl = p.asleep ? .42f : .1f * sinf(p.breath);
    V t1 = in(&q, curl * .5f, .1f, -.5f), t2 = in(&q, curl * 1.6f, .05f, -.92f);
    limb(hips, t1, .16f * p.size, .1f * p.size, 7, p.coat);
    limb(t1, t2, .1f * p.size, .03f * p.size, 6, p.coat);
    if (h > .4f)
        limb(in(&q, 0, .2f, .06f), in(&q, 0, .25f + .55f * h, .15f), .12f * p.size, .12f * p.size, 7, OTTER_PALE);
    Spot head = spot(neck, p.turn + p.look, p.size);
    float drop = p.asleep ? -.18f : 0;
    V crown = in(&head, 0, .1f + drop, .04f), face = in(&head, 0, .06f + drop, .2f);
    limb(in(&head, 0, .08f + drop, -.08f), crown, .11f * p.size, .15f * p.size, 8, p.coat);
    limb(crown, face, .15f * p.size, .1f * p.size, 8, p.coat);
    limb(face, in(&head, 0, .035f + drop, .27f), .095f * p.size, .07f * p.size, 8, OTTER_PALE);
    limb(in(&head, 0, .065f + drop, .265f), in(&head, 0, .065f + drop, .295f), .035f * p.size, .028f * p.size, 6, DARKEST);
    for (int s = -1; s <= 1; s += 2) {
        limb(in(&head, .11f * s, .19f + drop, -.01f), in(&head, .14f * s, .22f + drop, .01f), .045f * p.size, .035f * p.size, 6, p.coat);
        V e = in(&head, .085f * s, .12f + drop, .165f);
        if (p.asleep)
            linkBeam(in(&head, .05f * s, .11f + drop, .19f), in(&head, .12f * s, .11f + drop, .15f), .01f, .01f, 3, DARKEST);
        else
            limb(e, in(&head, .1f * s, .125f + drop, .19f), .03f * p.size, .028f * p.size, 6, DARKEST);
        for (int k = 0; k < 2; k++)
            linkBeam(in(&head, .05f * s, .04f + drop, .26f), in(&head, .2f * s, .05f - .05f * k + drop, .25f), .004f, .003f, 3, 0xfff4dc);
        // Hind feet are broad and webbed. Front paws rest or reach.
        limb(in(&q, .15f * s, .12f, -.1f), in(&q, .19f * s, .03f, .1f), .09f * p.size, .06f * p.size, 6, p.coat);
        tri(in(&q, .11f * s, .04f, .06f), in(&q, .29f * s, .04f, .2f), in(&q, .13f * s, .04f, .27f), DARKEST);
        V hand = p.reach && s > 0 ? in(&q, .2f, .62f, .42f)
                 : h > .4f        ? in(&q, .08f * s, .5f * h + .1f, .24f)
                                  : in(&q, .14f * s, .03f, .56f);
        limb(in(&q, .13f * s, .22f + .45f * h, .38f - .36f * h), hand, .065f * p.size, .04f * p.size, 6, p.coat);
    }
}
// Button, out for a walk. An otter runs by arching its whole back.
void otterCub(V at, float turn, float t, float phase, float pace) {
    float hop = .07f * pace * fabsf(sinf(phase));
    otter(up(at, hop), (OtterPose){turn, .62f, pace > .05f ? .04f + .1f * fabsf(cosf(phase)) : .72f,
                                   pace > .05f ? 0 : .5f * sinf(t * .8f), sinf(t * 2), 0xa56b48, false, false});
}
static void smallLamp(V at, float glow) {
    taper(at.x, at.y, at.z, .14f, .13f, .05f, 7, OILED);
    int first = nv;
    taper(at.x, at.y + .05f, at.z, .1f * glow, .12f * glow, .2f, 7, WARM);
    aglow(first);
    taper(at.x, at.y + .25f, at.z, .15f, .04f, .09f, 7, OILED);
    linkBeam(up(at, .33f), up(at, .41f), .012f, .012f, 3, DARKEST);

}
static void holt(const Game *g, float t) {
    const Save *p = &g->p;
    V o = {-11.5f, surface(MARCH, -11.5f, -18.7f), -18.7f};
    if (far(o) > 34 || !inView(o.x, o.z, 3))
        return;
    if (!(p->tracks & READ_STAIR))
        return;
    float flicker = 1 + .05f * sinf(t * 7);
    bool own = p->tracks & HUNG_LOW;
    glowPool(MARCH, o.x + .5f, o.z + .5f, 1.9f * flicker, 90 + (int)(80 * (1 - day)), 0xffcf7a);
    if (own) {
        // One low post with a hook at the height of a small paw.
        V q = {-10.75f, o.y, -18.35f};
        taper(q.x, q.y, q.z, .07f, .05f, 1.05f, 6, 0x6b4a3f);
        linkBeam(up(q, .98f), (V){q.x - .3f, q.y + .98f, q.z}, .035f, .03f, 5, 0x6b4a3f);
        smallLamp((V){q.x - .27f, q.y + .5f, q.z}, flicker);
        linkBeam((V){q.x - .27f, q.y + .98f, q.z}, (V){q.x - .27f, q.y + .9f, q.z}, .012f, .012f, 3, DARKEST);
    } else
        for (int i = 0; i < 3; i++)
            smallLamp((V){-11.95f + .52f * i, o.y, -17.85f - .13f * (i % 2)}, flicker);
    // The mother sits up when somebody comes near. The cubs trust her to look.
    float d = dist(p->x - o.x, p->z - o.z), side = atan2f(p->x - o.x, p->z - o.z), breath = sinf(t * 1.5f);
    float sit = clamp((7.5f - d) * .5f, .12f, .78f);
    OtterPose mother = {1.1f, 1.25f, sit, clamp(remainderf(side - 1.1f, 2 * PI), -1, 1) * clamp(sit * 1.4f, 0, 1), breath,
                        OTTER_COAT, false, false};
    contact(MARCH, o.x, o.z, .6f, .9f, 130);
    otter(o, mother);
    static const struct {
        Point at;
        float turn;
        Color coat;
    } cub[] = {{{-10.95f, -18.95f}, 2.3f, 0x9a6244}, {{-11.75f, -18.02f}, .5f, 0x86523c}, {{-10.7f, -18.2f}, -.35f, 0xa56b48}};
    for (int i = 0; i < 3; i++) {
        V at = {cub[i].at.x, surface(MARCH, cub[i].at.x, cub[i].at.z), cub[i].at.z};
        // Two sleep and one is still holding on to the light.
        bool up_ = i == 2;
        contact(MARCH, at.x, at.z, .26f, .4f, 110);
        otter(at, (OtterPose){cub[i].turn, .56f, up_ ? .7f : .02f,
                              up_ ? clamp(remainderf(side - cub[i].turn, 2 * PI), -.9f, .9f) * (d < 5) : 0,
                              sinf(t * 1.9f + i), cub[i].coat, !up_, up_});
    }
    stats.actors += 4;
}

static void curtseyBird(V at, float turn, float bow) {
    Spot q = spot(at, turn, 1);
    float body = .74f - .24f * bow;
    for (int s = -1; s <= 1; s += 2) {
        V hip = in(&q, .08f * s, body, 0), knee = in(&q, .1f * s, body * .52f, -.16f * bow - .05f);
        V foot = in(&q, .1f * s, .02f, .04f * s);
        limb(hip, knee, .025f, .02f, 5, BIRD_LEG);
        limb(knee, foot, .02f, .018f, 5, BIRD_LEG);
        for (int k = -1; k <= 1; k++)
            linkBeam(foot, in(&q, .1f * s + .09f * k, .015f, .04f * s + .15f), .014f, .008f, 3, BIRD_LEG);
    }
    float tip = -.1f * bow;
    V rump = in(&q, 0, body + .1f - tip, -.24f), breast = in(&q, 0, body + .13f + tip, .22f);
    limb(rump, in(&q, 0, body + .12f, 0), .08f, .18f, 8, BIRD_GREY);
    limb(in(&q, 0, body + .12f, 0), breast, .18f, .11f, 8, BIRD_GREY);
    limb(in(&q, 0, body + .07f, .07f), in(&q, 0, body + .1f + tip, .25f), .13f, .09f, 7, 0xfff6e6);
    // Two long points, like the back of a good coat.
    for (int s = -1; s <= 1; s += 2) {
        tri(in(&q, .05f * s, body + .24f, -.05f), in(&q, .19f * s, body + .12f, -.08f), in(&q, .11f * s, body + .02f - 2 * tip, -.62f), BIRD_DARK);
        limb(in(&q, .16f * s, body + .19f, .13f), in(&q, .13f * s, body + .1f, -.36f), .06f, .02f, 5, BIRD_DARK);
    }
    float lean = .15f + .36f * bow, rise = .46f - .36f * bow;
    V bend = in(&q, 0, body + .2f + rise * .62f, .3f + lean * .2f), top = in(&q, 0, body + .13f + rise, .24f + lean);
    limb(breast, bend, .065f, .045f, 6, 0xfff6e6);
    limb(bend, top, .045f, .05f, 6, 0xfff6e6);
    V beak = in(&q, 0, body + .06f + rise - .22f * bow, .53f + lean * 1.1f);
    limb(in(&q, 0, body + .13f + rise, .19f + lean), in(&q, 0, body + .125f + rise, .3f + lean), .065f, .05f, 7, 0xfff6e6);
    limb(in(&q, 0, body + .125f + rise, .29f + lean), beak, .024f, .008f, 5, 0xe59a3f);
    limb(in(&q, 0, body + .19f + rise, .23f + lean), in(&q, 0, body + .22f + rise, .04f + lean), .035f, .008f, 4, BIRD_DARK);
    for (int s = -1; s <= 1; s += 2)
        limb(in(&q, .045f * s, body + .145f + rise, .25f + lean), in(&q, .062f * s, body + .145f + rise, .255f + lean), .016f, .014f, 5, DARKEST);
}
static void wadingBirds(const Game *g, float t) {
    static const Point quay[] = {{-12.3f, 19.2f}, {-20.3f, 53.2f}, {-11.4f, -12.6f}};
    if (!roadHome(&g->p, CURTSEY_BIRD))
        return;
    for (int i = 0; i < COUNT(quay); i++) {
        V at = {quay[i].x, surface(MARCH, quay[i].x, quay[i].z), quay[i].z};
        if (far(at) > 34 || !inView(at.x, at.z, 1))
            continue;
        // A small bob now and then. A deep one a breath before the bell.
        float soon = marchBell(g->tick + 110) > 0 && !(marchBell(g->tick) > 0 && marchBell(g->tick) < .5f) ? 1 : 0;
        float bob = fmaxf(0, sinf(t * 1.9f + i * 2) - .72f) * 3.2f;
        contact(MARCH, at.x, at.z, .22f, .3f, 110);
        curtseyBird(at, .4f + i * 1.7f + .25f * sinf(t * .33f + i), clamp(fmaxf(soon, bob), 0, 1));
        stats.actors++;
    }
}

static void hushfins(const Game *g, float t) {
    static const Point pool[] = {{-24.3f, 51.3f}, {-12.8f, 8.2f}};
    if (!roadHome(&g->p, HUSHFIN))
        return;
    float strike = marchBell(g->tick), quiet = marchBell(g->tick + STRIKE_TICKS / 3);
    // Down in a flash when the bell sounds, and back one by one.
    float sunk = strike > 0 ? 1 : quiet > 0 ? .3f : 0;
    if (sunk >= 1)
        return;
    for (int j = 0; j < 2; j++) {
        // Just clear of the highest swell, so a wave never hides them.
        V o = {pool[j].x, marchTide(g->tick) + .135f, pool[j].z};
        if (far(o) > 26 || !inView(o.x, o.z, 2))
            continue;
        float lead = .5f * t + j;
        for (int i = 0; i < 15; i++) {
            // Everybody turns with the one in front, a moment later.
            float a = lead - .62f * (i / 3) - .14f * (i % 3), r = .56f + .19f * (i % 3 - 1) + .05f * sinf(i * 2.3f + t);
            V at = {o.x + r * sinf(a) * 1.2f, o.y + .012f * sinf(t * 2 + i), o.z + r * cosf(a)};
            Spot q = spot(at, a + PI * .5f, .9f);
            float wag = .05f * sinf(t * 9 + i * 1.3f);
            tri(in(&q, 0, 0, .19f), in(&q, .065f, 0, .02f), in(&q, -.065f, 0, .02f), FIN_LIGHT);
            tri(in(&q, .065f, 0, .02f), in(&q, wag * .4f, 0, -.17f), in(&q, -.065f, 0, .02f), i % 4 ? FIN : FIN_LIGHT);
            tri(in(&q, wag * .4f, 0, -.14f), in(&q, .06f + wag, 0, -.27f), in(&q, -.06f + wag, 0, -.27f), 0x7d98ab);
        }
    }
}

typedef struct {
    V o;
    int area;
    float size, sin, cos;
    Color ink[3];
    float paving2;
} Tread;
static void groundPrint(Point a, Point b, Point c, int tone, void *to) {
    const Tread *q = to;
    Point p[3] = {a, b, c};
    V v[3];
    for (int i = 0; i < 3; i++) {
        float x = p[i].x * q->size, z = p[i].z * q->size;
        v[i] = (V){q->o.x + x * q->cos + z * q->sin, 0, q->o.z - x * q->sin + z * q->cos};
        float floor = x * x + z * z < q->paving2 ? marchFloor(v[i].x, v[i].z)
                                                : surface(q->area, v[i].x, v[i].z);
        v[i].y = floor + .03f + .004f * tone;
    }
    // The shapes are listed for paper, where y runs down. Turn them over here.
    tri(v[0], v[1], v[2], q->ink[tone]);
    tri(v[0], v[2], v[1], q->ink[tone]);
}
static void tread(int area, Point at, float turn, float size, int kind, int side, int age) {
    static const Color ink[3][3] = {{0x2f5872, 0x4d8099, 0x274b63}, {0x3e2b33, 0x573f43, 0x352530}, {0x65493f, 0x7a5a4a, 0x5b4239}};
    float light = .5f + .5f * day;
    // The whole disk up to the nearest edge of this street is dry. A webbed
    // print used to search every street 168 times. Keep sampling each actual
    // vertex for slopes and steps, and use the full test outside the disk.
    float paving = area == MARCH ? fmaxf(0, marchStreet(at.x, at.z)) : 0;
    Tread q = {{at.x, 0, at.z}, area, size, sinf(turn), cosf(turn),
               {shade(ink[age][0], light), shade(ink[age][1], light), shade(ink[age][2], light)},
               paving * paving};
    int first = nv;
    printShape(kind, side, groundPrint, &q);
    aglow(first);
}
// Tracks a traveler has a reason to notice. They run ahead to the next page.
static void footprints(const Game *g) {
    const Save *p = &g->p;
    int age[] = {DAYS_AGO, DAYS_AGO, LAST_NIGHT, JUST_NOW, LAST_NIGHT, JUST_NOW};
    for (int i = 0; i < PRINT_LINES; i++) {
        const PrintLine *q = printLines + i;
        if (q->area != p->area || !(p->tracks & q->after))
            continue;
        float carry = .3f;
        int step = 0;
        for (int k = 0; k + 1 < q->count; k++) {
            float x = q->at[k + 1].x - q->at[k].x, z = q->at[k + 1].z - q->at[k].z, d = hypotf(x, z), turn = atan2f(x, z);
            for (; carry < d; carry += .82f, step++) {
                Point at = {q->at[k].x + x * carry / d, q->at[k].z + z * carry / d};
                float e = dist(eye.x - at.x, eye.z - at.z);
                if (e > 15 || !inView(at.x, at.z, .5f))
                    continue;
                int s = step % 2 ? 1 : -1;
                tread(q->area, (Point){at.x + .17f * s * cosf(turn), at.z - .17f * s * sinf(turn)}, turn, .17f, WEB_FOOT, s, age[i]);
                if (i && e < 10) // Small feet alongside.
                    tread(q->area, (Point){at.x + (.52f + .1f * s) * cosf(turn), at.z - (.52f + .1f * s) * sinf(turn)}, turn, .085f, WEB_FOOT, -s, age[i]);
            }
            carry -= d;
        }
    }
    for (int i = 0; i < PRINTS_READ; i++) {
        const TrackPage *q = trackPages + i;
        Site s = sites[q->site];
        if (s.area != p->area || !trackSiteOpen(p, q->site) || dist(eye.x - s.x, eye.z - s.z) > 24 || !inView(s.x, s.z, 1))
            continue;
        float turn = q->heading == WAY_EAST ? PI * .5f : q->heading == WAY_SOUTH ? PI : 0;
        for (int k = 0; k < 2; k++)
            tread(s.area, (Point){s.x + .24f * (k ? 1 : -1) * cosf(turn) + .2f * k * sinf(turn), s.z - .24f * (k ? 1 : -1) * sinf(turn) + .2f * k * cosf(turn)},
                  turn, .27f, WEB_FOOT, k ? 1 : -1, q->age);
        if (q->site == TRACK_ROW)
            for (int k = 0; k < 3; k++)
                tread(s.area, (Point){s.x - .5f + .45f * k, s.z - .4f + .36f * k}, .85f, .15f, BIRD_TOES, k % 2 ? 1 : -1, JUST_NOW);
        if (nextPrint(p) == i && g->page == PLAY)
            sparkle((V){s.x, surface(s.area, s.x, s.z) + .3f, s.z}, renderPose(g) * DT, .55f, 0xffe08a);
    }
}

// A forked stick, a short line and a tin, where a rod is left for anybody.
static void rodRest(int site, float turn) {
    Site s = sites[site];
    V o = {s.x, surface(MARCH, s.x, s.z), s.z};
    if (far(o) > 30 || !inView(o.x, o.z, 2))
        return;
    Spot q = spot(o, turn, 1);
    limb(in(&q, .5f, 0, .15f), in(&q, .5f, .74f, .15f), .04f, .03f, 5, 0x6b4a3f);
    linkBeam(in(&q, .5f, .7f, .15f), in(&q, .41f, .84f, .15f), .025f, .02f, 4, 0x6b4a3f);
    linkBeam(in(&q, .5f, .7f, .15f), in(&q, .59f, .84f, .15f), .025f, .02f, 4, 0x6b4a3f);
    limb(in(&q, .5f, .2f, -.65f), in(&q, .5f, 1.5f, 1.5f), .035f, .012f, 5, 0xc98a4a);
    linkBeam(in(&q, .5f, 1.5f, 1.5f), in(&q, .5f, .35f, 1.75f), .006f, .006f, 3, 0xe9efde);
    taper(in(&q, .8f, 0, -.2f).x, o.y, in(&q, .8f, 0, -.2f).z, .13f, .13f, .16f, 8, 0x7fa6b5);
}

// Up a column by a finger's width an hour, with the lamp it was born with.
static void wickSnail(V o, float side, float t) {
    Spot q = spot(o, side > 0 ? 0 : PI, 1);
    q.cling = true;
    float reach = .035f * sinf(t * .7f + o.x);
    limb(in(&q, 0, .03f, -.24f), in(&q, 0, .05f, .02f), .03f, .075f, 6, 0xcdb58c);
    limb(in(&q, 0, .05f, .02f), in(&q, 0, .07f, .25f + reach), .075f, .055f, 6, 0xe2cda3);
    for (int s = -1; s <= 1; s += 2) {
        V eye_ = in(&q, .07f * s, .15f, .36f + reach + .02f * sinf(t * 1.3f + s));
        linkBeam(in(&q, .03f * s, .09f, .25f + reach), eye_, .012f, .01f, 3, 0xe2cda3);
        limb(eye_, in(&q, .07f * s, .17f, .375f + reach), .022f, .018f, 4, DARKEST);
    }
    // The shell is a small round lantern with a brass rim.
    limb(in(&q, 0, .07f, -.05f), in(&q, 0, .13f, -.05f), .2f, .19f, 9, OILED);
    int first = nv;
    limb(in(&q, 0, .13f, -.05f), in(&q, 0, .25f, -.05f), .17f, .07f, 9, 0xffefab);
    limb(in(&q, 0, .25f, -.05f), in(&q, 0, .28f, -.05f), .06f, .02f, 7, 0xfff3c4);
    for (int i = 0; i < 7; i++) // The trail stays lit for a while.
        linkBeam(in(&q, .02f * sinf(i * 1.7f), .012f, -.27f - .13f * i), in(&q, .02f * sinf(i * 1.7f + 1.7f), .012f, -.37f - .13f * i),
                 .028f - .003f * i, .025f - .003f * i, 4, shade(WARM, 1 - .09f * i));
    aglow(first);
    stats.actors++;
}
static void paneFish(V o, float t, int shoal) {
    static const Color glass[] = {0x9be0e6, 0xffc979, 0xf59a86, 0xb9a5ec, 0xa2e3b4};
    for (int i = 0; i < 5; i++) {
        float a = .32f * t + i * 1.257f + shoal, r = .62f + .1f * sinf(t * .6f + i);
        V at = {o.x + 1.35f * r * sinf(a), o.y + .02f * sinf(t * 1.7f + i), o.z + r * cosf(a)};
        Spot q = spot(at, a + PI * .5f, 1);
        float wag = .05f * sinf(t * 4 + i * 1.9f);
        V nose = in(&q, 0, 0, .27f), tail = in(&q, wag * .5f, 0, -.16f), l = in(&q, -.17f, 0, .05f), r_ = in(&q, .17f, 0, .05f), mid = in(&q, 0, .012f, .06f);
        // Four panes and a dark lead line, like a window that swam away.
        limb(nose, tail, .03f, .02f, 4, 0x24424c);
        int first = nv;
        tri(nose, r_, mid, glass[i]);
        tri(nose, mid, l, glass[(i + 1) % 5]);
        tri(mid, r_, tail, glass[(i + 2) % 5]);
        tri(mid, tail, l, glass[(i + 3) % 5]);
        tri(tail, in(&q, .11f + wag, 0, -.33f), in(&q, -.11f + wag, 0, -.33f), glass[i]);
        aglow(first);
    }
    stats.actors++;
}
static void choirLife(float t) {
    static const Point column[] = {{-6.1f, -8.42f}, {6.1f, .62f}, {-6.1f, 7.18f}};
    static const Point channel[] = {{3.6f, -7.8f}, {-3.6f, 0}, {3.6f, 7.8f}};
    for (int i = 0; i < 3; i++) {
        V a = {column[i].x, 2.05f, column[i].z}, b = {channel[i].x, -.26f, channel[i].z};
        if (inView(a.x, a.z, 1))
            wickSnail(a, i == 1 ? 1 : -1, t);
        if (inView(b.x, b.z, 2))
            paneFish(b, t, i);
    }
}

void roadLife(const Game *g) {
    float t = renderPose(g) * DT;
    int area = g->p.area;
    if (area == BELLBOUGH)
        toastMoths(g, t);
    else if (area == OWLHOLD)
        lanternOwl(g, t);
    else if (area == MARCH) {
        holt(g, t);
        wadingBirds(g, t);
        hushfins(g, t);
        if (trackSiteOpen(&g->p, QUAY_LINE))
            rodRest(QUAY_LINE, -PI * .5f);
        rodRest(STEP_LINE, PI * .5f);
    } else if (area == CHOIR)
        choirLife(t);
    else
        return;
    if (g->p.tracks)
        footprints(g);
}

// The closer look. Same distance rules as the small wings use.
void roadLens(const Game *g) {
    static const float back[ROAD_KINDS] = {2.3f, 2.9f, 3.9f, 2.8f, 1.3f, 1.5f, 1.7f}, over[ROAD_KINDS] = {-.5f, -.35f, .8f, .45f, 2.2f, .25f, 1.7f},
                       middle[ROAD_KINDS] = {.05f, .32f, .3f, .15f, 0, 0, 0};
    int k = g->wild.road - 1, area = g->p.area;
    Roost h = roadPerch(g, k);
    float x = h.at.x - g->p.x, z = h.at.z - g->p.z, d = fmaxf(dist(x, z), .4f), r = fminf(d, back[k]);
    float base = k == LANTERN_OWL || area == CHOIR ? 0 : k == HUSHFIN ? marchTide(g->tick) : surface(area, h.at.x, h.at.z);
    float focus = base + h.height + middle[k];
    eye.x = h.at.x - x * r / d;
    eye.z = h.at.z - z * r / d;
    eye.y = fmaxf(focus + over[k], surface(area, eye.x, eye.z) + .7f);
    yaw = atan2f(x, z);
    pitch = atan2f(eye.y - focus, r);
    lensScale = clamp(.36f * r, .5f, 1);
}
