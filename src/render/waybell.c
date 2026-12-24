#include "dungeon.h"
#include "humanoid.h"
#include "thicket.h"

// A crooked post, a bell about as big as a cabbage, and a rope with a knot in
// it that has been held by a great many hands. The same one everywhere, so
// that it always looks like an old friend.
static void crook(float x, float y, float z) {
    taper(x, y + .008f, z, .92f, .88f, .03f, 14, 0x6d6880);
    taper(x, y + .042f, z, .74f, .74f, .012f, 14, 0xb98f4a);
    taper(x, y + .058f, z, .62f, .62f, .012f, 14, 0x565273);
    V foot = {x - .98f, y - .1f, z - .5f}, knee = {x - 1.04f, y + 1.25f, z - .52f}, top = {x - .84f, y + 2.22f, z - .5f}, arm = {x - .1f, y + 2.3f, z - .46f};
    limb(foot, knee, .1f, .085f, 6, 0x6b4632);
    limb(knee, top, .085f, .075f, 6, 0x7d5439);
    limb(top, arm, .07f, .05f, 6, 0x8a6142);
    limb((V){x - 1, y + 1.62f, z - .52f}, (V){x - .5f, y + 2.24f, z - .49f}, .045f, .04f, 5, 0x6b4632);
    taper(x - .98f, y - .05f, z - .5f, .24f, .18f, .2f, 7, 0x807a90);
}
void waybell(const Game *g) {
    int area = g->p.area, stop = farStopOf(area);
    const Site *s = sites + bellSite(stop);
    if (s->area != area || !inView(s->x, s->z, 2.4f) || dist(eye.x - s->x, eye.z - s->z) > 42)
        return;
    float x = s->x, z = s->z, y = surface(area, x, z), t = g->poseTime * DT;
    if (behindHouse(area, (V){x, y, z}, 1.1f, 2.5f))
        return;
    bool rung = g->p.bells >> stop & 1, near = dist(g->p.x - x, g->p.z - z) < 2.2f;
    float eager = clamp((3.2f - dist(g->p.x - x, g->p.z - z)) * .8f, 0, 1);
    // It nods to anybody who comes close. It can't help it.
    float swing = (.05f + .15f * eager) * twoSpeeds(t, 1.3f, 4.4f, eager, 0);
    if (g->far.peal > 0 && g->far.bell == stop) // Somebody has just this minute arrived
        swing += .55f * g->far.peal / 30.f * sinf(g->far.peal * .42f);
    static Still still[FAR_STOPS];
    if (!stillAgain(still + stop, 0)) {
        crook(x, y, z);
        stillKeep(still + stop);
    }
    int first = nv;
    for (int k = 0; k < 8; k++) { // A little sun with one ray for each way you might go
        float a = k * PI / 4, w = .13f;
        tri((V){x + .2f * sinf(a - w * 3), y + .076f, z + .2f * cosf(a - w * 3)}, (V){x + .54f * sinf(a), y + .076f, z + .54f * cosf(a)},
            (V){x + .2f * sinf(a + w * 3), y + .076f, z + .2f * cosf(a + w * 3)}, rung ? 0xffd86a : 0xc09a58);
    }
    if (rung)
        aglow(first);
    V arm = {x - .1f, y + 2.3f, z - .46f};
    if (dist(eye.x - x, eye.z - z) > 12 && !near) { // Far off, a gold dot on a hook
        taper(arm.x, y + 1.82f, arm.z, .23f, .08f, .36f, 6, 0xe8b64c);
        return;
    }
    if (dist(eye.x - arm.x, eye.z - arm.z) < 1.2f) // Nobody wants a rope up their nose
        return;
    // The bell leans about its own hook.
    float s0 = sinf(swing), c0 = cosf(swing);
#define HANG(down, r) ((V){arm.x + (down) * s0 + (r) * c0, arm.y - (down) * c0 + (r) * s0, arm.z})
    limb(HANG(.02f, 0), HANG(.13f, 0), .035f, .035f, 5, 0x565273);
    limb(HANG(.12f, 0), HANG(.2f, 0), .06f, .13f, 9, 0xffd884);
    limb(HANG(.2f, 0), HANG(.42f, 0), .13f, .18f, 9, 0xf0bd52);
    limb(HANG(.42f, 0), HANG(.53f, 0), .18f, .26f, 9, 0xd99c3c);
    limb(HANG(.53f, 0), HANG(.56f, 0), .265f, .255f, 9, 0xffe09a);
    limb(HANG(.5f, 0), HANG(.66f, .04f * sinf(t * 4.4f + 1)), .03f, .055f, 6, 0x6b4632);
    V knot = HANG(1.02f, .05f * sinf(t * 1.7f));
    limb(HANG(.6f, 0), knot, .014f, .014f, 4, 0xe9d9b4);
    taper(knot.x, knot.y - .07f, knot.z, .04f, .045f, .08f, 6, 0xd2503c);
    for (int k = -1; k <= 1; k++)
        tri((V){knot.x + .02f * k, knot.y - .07f, knot.z}, (V){knot.x + .02f * k + .02f, knot.y - .07f, knot.z}, (V){knot.x + .05f * k, knot.y - .2f, knot.z}, 0xd2503c);
#undef HANG
    if (rung && near)
        glowPool(area, x, z, 1.3f + .06f * sinf(t * 2), 70, 0xffd98a);
}
