#include <stdlib.h>
#include "dungeon.h"
#include "thicket.h"

// Three sorts of leftover dark. In the light each has an edge and a color. Out
// of it there's only a shape, and two eyes that would rather you hadn't come.
enum { DUSK = 0x17132c, DUSKEDGE = 0x2a2350, PLUM = 0x5d4a94, PLUMLIT = 0x8a74c8, EYEPALE = 0xd8f2ff, PEWTER = 0x8a8fa6, WAXY = 0xf2e2c0 };
static float dimNoise(int i) {
    float v = sinf(i * 91.7f + 3.1f) * 15731.3f;
    return v - floorf(v);
}
static void puffs(const Stand *q, float r, float h, int n, float t, Color c, Color edge, float low) {
    for (int i = 0; i < n; i++) { // Soft round the bottom, and never quite still
        float a = i * 2 * PI / n + .2f * sinf(t * 1.1f + i), s = r * (.8f + .16f * sinf(t * 2 + i * 1.7f));
        part(q, (V){s * sinf(a), low, s * cosf(a)}, (V){.7f * s * sinf(a + .2f), low + h * (.5f + .2f * dimNoise(i)), .7f * s * cosf(a + .2f)}, .34f * r, .03f, 5, i % 2 ? c : edge);
    }
}
static void dimling(const Enemy *e, V pos, float t, bool lit) {
    float gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, w = windUp(e), hop = fabsf(sinf(e->walk * .5f));
    Stand q = {{pos.x, pos.y + .3f * hop * (1 - w) + 1.4f * gone, pos.z}, sinf(e->yaw), cosf(e->yaw), 1 - .7f * gone, 1 - .34f * w + .12f * hop};
    Color skin = e->flash ? 0xffffff : lit ? PLUM : DUSK, top = e->flash ? 0xffffff : lit ? PLUMLIT : DUSKEDGE;
    if (e->stun)
        q.o.x += .03f * sinf(t * 28);
    puffs(&q, .4f, .3f, 7, t + pos.x, skin, top, .06f);
    part(&q, (V){0, .08f, 0}, (V){0, .46f, 0}, .42f, .5f, 9, skin);
    part(&q, (V){0, .46f, 0}, (V){0, .84f, -.03f}, .5f, .24f, 9, top);
    for (int k = -1; k <= 1; k += 2) // Something like ears
        part(&q, (V){.2f * k, .74f, 0}, (V){.32f * k, 1.02f + .05f * sinf(t * 3 + k), -.06f}, .11f, .01f, 5, skin);
    if (gone < .7f) { // Paws, a tail with a curl in it, and a few stars that came along
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){.18f * k, .05f, .34f}, (V){.2f * k, .05f, .5f + .05f * sinf(e->walk + k)}, .1f, .06f, 5, top);
        float wag = .14f * sinf(t * 3.3f + pos.x);
        V a = {0, .24f, -.38f}, b = {wag * .6f, .34f, -.66f}, c = {wag, .6f, -.72f}, d = {wag * 1.2f, .7f, -.56f};
        part(&q, a, b, .13f, .1f, 5, skin);
        part(&q, b, c, .1f, .07f, 5, top);
        part(&q, c, d, .07f, .02f, 5, top);
        part(&q, (V){-.03f, .82f, 0}, (V){.05f, 1.0f, .1f}, .07f, .01f, 4, top); // One tuft
        if (lit) {
            part(&q, (V){-.07f, .41f, .475f}, (V){.07f, .41f - .03f * (e->wind != 0), .475f}, .02f + .02f * w, .02f + .02f * w, 5, DUSK);
            int first = nv;
            for (int i = 0; i < 6; i++) {
                float h = .4f + .07f * i, r = .52f - .12f * (h > .5f ? (h - .5f) * 3 : 0), u = 1.5f + .7f * i, z = .035f + .01f * sinf(t * 2.3f + i);
                part(&q, (V){r * sinf(u), h, r * cosf(u)}, (V){r * sinf(u), h + z, r * cosf(u)}, z * .7f, .004f, 4, i % 2 ? 0xfff0c8 : 0xcfc0ff);
            }
            aglow(first);
        }
    }
    if (gone < .6f)
        eyes(&q, .17f, .54f, .42f, e->wind ? .1f : .08f, e->wind ? 0xffd08a : EYEPALE);
}
static void snuffer(const Enemy *e, V pos, float t, bool lit) {
    float gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, w = windUp(e), back = e->wind ? -.3f * w : .05f * sinf(t * 1.6f);
    float hop = fabsf(sinf(e->walk * .5f)), tip = 1.5f * gone;
    Stand q = {{pos.x, pos.y + .2f * hop, pos.z}, sinf(e->yaw), cosf(e->yaw), 1, 1 - .7f * gone};
    Color tin = e->flash ? 0xffffff : lit ? PEWTER : 0x34344c, dark = e->flash ? 0xffffff : lit ? 0x5d6078 : 0x22203a, brass = lit ? 0xd9a03f : 0x5a4a50;
    part(&q, (V){0, 0, 0}, (V){0, .1f, 0}, .24f, .16f, 8, dark);
    part(&q, (V){0, .1f, 0}, (V){tip, .92f, .3f * back}, .05f, .05f, 6, brass); // One leg, a long time ago a handle
    for (int i = 0; i < 3; i++)
        part(&q, (V){tip * .4f, .3f + .2f * i, .1f * back}, (V){tip * .4f, .36f + .2f * i, .1f * back}, .09f, .09f, 6, brass);
    V a = {tip, .86f, .3f * back}, b = {tip * 1.3f, 1.64f, back};
    part(&q, a, b, .44f, .12f, 10, tin);
    part(&q, (V){a.x, a.y - .06f, a.z}, (V){a.x, a.y + .04f, a.z}, .48f, .46f, 10, dark);
    part(&q, b, (V){b.x, b.y + .16f, b.z - .02f}, .1f, .02f, 6, brass);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){a.x + .4f * k, 1.02f, .3f * back}, (V){a.x + .62f * k, .92f + .3f * w, .22f}, .05f, .035f, 5, dark);
    if (!e->fading) { // Old wax, a brass band, a mended dent and a ring to hang it by
        for (int i = 0; i < 7; i++) {
            float u = .5f + i * .9f, d = .12f + .07f * (i * 3 % 4);
            part(&q, (V){a.x + .455f * sinf(u), a.y + .04f, a.z + .455f * cosf(u)}, (V){a.x + .47f * sinf(u), a.y - d, a.z + .47f * cosf(u)}, .045f, .03f, 4, lit ? WAXY : dark);
        }
        V m = {(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2};
        part(&q, (V){m.x, m.y - .02f, m.z}, (V){m.x, m.y + .05f, m.z}, .3f, .28f, 10, brass);
        for (int i = 0; i < 6; i++) {
            float u = i * PI / 3, v = u + PI / 3;
            part(&q, (V){b.x + .11f * sinf(u), b.y + .23f + .11f * cosf(u), b.z}, (V){b.x + .11f * sinf(v), b.y + .23f + .11f * cosf(v), b.z}, .022f, .022f, 4, brass);
        }
        part(&q, (V){a.x - .1f, 1.0f, a.z + .43f}, (V){a.x + .1f, 1.0f, a.z + .43f}, .03f + .05f * w, .03f + .05f * w, 6, 0x22203a);
        part(&q, (V){-.2f, 1.1f, a.z - .3f}, (V){-.22f, 1.1f, a.z - .36f}, .1f, .09f, 5, lit ? 0xa9705a : dark);
    }
    if (!e->fading)
        eyes(&q, .13f, 1.14f, .3f + .7f * back, .06f, e->wind ? 0xffd08a : EYEPALE);
    if (e->wind) { // Drawing in
        int first = nv;
        for (int i = 0; i < 6; i++) {
            float u = fmodf(t * 1.6f + i / 6.f, 1), r = 1.3f * (1 - u);
            part(&q, (V){r * .7f * sinf(i * 2.4f), 1 + r * .5f * cosf(i * 2.4f), .5f + r}, (V){r * .6f * sinf(i * 2.4f), 1 + r * .44f * cosf(i * 2.4f), .46f + .84f * r}, .03f, .01f, 3, 0xb7a8e8);
        }
        aglow(first);
    }
}
static void bigDim(const Enemy *e, V pos, float t, bool lit) {
    float gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, w = windUp(e), size = 1 - .8f * gone;
    bool slam = e->wind && !e->pulse && !e->move, gather = e->wind && e->pulse, toss = e->wind && e->move == BLOTS;
    float sway = .08f * sinf(t * 1.3f + pos.x), low = gather ? .3f * w : 0;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), 1.06f * size, 1 - .22f * (gather ? w : 0) + .02f * sinf(t * 1.7f)};
    Color skin = e->flash ? 0xffffff : lit ? PLUM : DUSK, top = e->flash ? 0xffffff : lit ? PLUMLIT : DUSKEDGE;
    if (e->stun)
        q.o.x += .04f * sinf(t * 24);
    puffs(&q, 1.2f, .8f, 11, t, skin, top, .24f);
    part(&q, (V){0, .06f, 0}, (V){sway * .4f, 1, 0}, 1.14f, 1.02f, 12, skin);
    part(&q, (V){sway * .4f, 1, 0}, (V){sway, 2, .06f + .2f * (slam ? w : 0)}, 1.02f, .8f, 12, top);
    part(&q, (V){sway, 2, .06f}, (V){sway * 1.4f, 2.56f, .02f}, .8f, .2f, 12, skin);
    for (int k = -1; k <= 1; k += 2) // Horns, or a hat. It's hard to tell.
        part(&q, (V){sway * 1.3f + .42f * k, 2.3f, 0}, (V){sway * 1.5f + .8f * k, 2.92f + .08f * sinf(t * 2 + k), -.12f}, .24f, .02f, 7, top);
    // A piece of one particular night, and it brought its stars.
    int far = nv;
    for (int i = 0; i < 16 && gone < .7f; i++) {
        float a = 1.1f + i * 2.4f, h = .7f + .1f * i, r = (h < 1 ? 1.14f - .12f * h : h < 2 ? 1.24f - .22f * h : 1.98f - .59f * h) + .03f, s = (.05f + .03f * dimNoise(i)) * (.8f + .2f * sinf(t * 2 + i * 1.9f));
        if (cosf(a) > .55f || h > 2.4f)
            continue;
        V m = {r * sinf(a) + sway * h * .5f, h, r * cosf(a)};
        part(&q, (V){m.x, m.y - s * 1.7f, m.z}, m, .004f, s * .55f, 4, 0xe8dcff);
        part(&q, m, (V){m.x, m.y + s * 1.7f, m.z}, s * .55f, .004f, 4, 0xfff6d8);
    }
    if (gone < .7f) { // A thin moon on the back of it
        for (int i = 0; i < 6; i++) {
            float a = -.9f + .5f * i, b = a + .5f;
            part(&q, (V){.3f - .34f * cosf(a), 1.5f + .34f * sinf(a), -.94f}, (V){.3f - .34f * cosf(b), 1.5f + .34f * sinf(b), -.94f}, .015f + .06f * sinf(PI * i / 6.f), .015f + .06f * sinf(PI * (i + 1) / 6.f), 5, 0xfff0c8);
        }
    }
    aglow(far);
    for (int i = 0; i < 9; i++) { // A hem of long rags, moving when nothing else is
        float a = i * 2 * PI / 9 + .2f, d = .14f * sinf(t * 1.2f + i * 1.7f);
        part(&q, (V){1.04f * sinf(a), .95f, 1.04f * cosf(a)}, (V){1.34f * sinf(a + d), .1f, 1.34f * cosf(a + d)}, .26f, .06f, 5, i % 2 ? skin : top);
    }
    for (int k = -1; k <= 1; k += 2) { // Two mended places. Someone was kind to it once
        V m = {.62f * k, k > 0 ? 1.22f : 1.62f, k > 0 ? .8f : .7f};
        part(&q, m, (V){m.x * 1.06f, m.y, m.z * 1.08f}, .17f, .15f, 4, k > 0 ? 0x4f7fb0 : 0xb0648a);
        for (int i = 0; i < 4; i++) {
            float a = i * PI / 2;
            part(&q, (V){m.x * 1.08f + .13f * sinf(a), m.y + .13f * cosf(a), m.z * 1.09f}, (V){m.x * 1.08f + .21f * sinf(a), m.y + .21f * cosf(a), m.z * 1.07f}, .014f, .014f, 3, 0xf2e2c0);
        }
    }
    // Lamps it has swallowed, still alight in its middle.
    int first = nv;
    for (int i = 0; i < 6 && gone < .7f; i++) {
        float a = i * 1.05f - 2.6f + .2f * sinf(t * .6f + i), h = .6f + .26f * (i % 3) + .06f * sinf(t * 1.4f + i), r = 1.02f;
        part(&q, (V){r * sinf(a), h - .07f, r * cosf(a)}, (V){r * sinf(a), h + .09f, r * cosf(a)}, .07f, .03f, 5, i % 2 ? 0xffd06a : 0xffb45c);
    }
    aglow(first);
    // Two arms like curtains.
    for (int k = -1; k <= 1; k += 2) {
        float up = slam && k > 0 ? 1.5f * w : toss ? .9f * w : gather ? .5f * w : .1f * sinf(t * 1.5f + k);
        bool rest = e->state == RECOVER && !e->pulse && !e->move && k > 0 && e->wait > species[BIG_DIM].rest - 20;
        V sh = {.84f * k, 1.7f - low, .1f}, el = {1.3f * k, 1.2f + up * .8f, .4f}, ha = {(rest ? .5f : 1.34f) * k, fmaxf(.52f, .66f + 1.3f * up), rest ? 1.6f : .8f};
        part(&q, sh, el, .34f, .3f, 8, skin);
        part(&q, el, ha, .3f, .4f, 8, top);
        for (int i = -1; i <= 1; i++)
            part(&q, ha, (V){ha.x + .2f * i, ha.y - .26f, ha.z + .2f}, .16f, .02f, 5, skin);
    }
    if (gone > .8f)
        return;
    float wide = e->stun ? .1f : .16f;
    eyes(&q, .34f, 1.86f, .8f + .2f * (slam ? w : 0), wide, e->wind ? 0xffd08a : EYEPALE);
    for (int k = -1; k <= 1; k += 2) // Worried eyebrows. It really is.
        part(&q, (V){.18f * k, 2.16f, .84f}, (V){.52f * k, 2.02f, .78f}, .045f, .03f, 4, lit ? DUSK : PLUM);
    part(&q, (V){-.16f, 1.5f, .96f}, (V){.16f, 1.5f, .96f}, .05f + .06f * w, .05f + .06f * w, 6, lit ? DUSK : PLUM);
}
// About the size of a cushion. It keeps very close to its lamp.
void smallDim(V pos, float t) {
    contact(UNLIT_ROOMS, pos.x, pos.z, .5f, .5f, 170);
    Stand q = {pos, 0, -1, .8f, 1 + .04f * sinf(t * 1.4f)};
    puffs(&q, .44f, .22f, 9, t, PLUM, PLUMLIT, .04f);
    part(&q, (V){0, .04f, 0}, (V){0, .34f, 0}, .46f, .5f, 10, PLUM);
    part(&q, (V){0, .34f, 0}, (V){0, .68f, 0}, .5f, .16f, 10, PLUMLIT);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.2f * k, .6f, 0}, (V){.32f * k, .86f, -.04f}, .1f, .01f, 5, PLUM);
        part(&q, (V){.08f * k, .4f, .5f}, (V){.24f * k, .42f, .46f}, .022f, .022f, 4, DUSK); // Shut
    }
    taper(pos.x - .7f, pos.y, pos.z - .3f, .16f, .14f, .1f, 7, 0x454254);
    int first = nv;
    taper(pos.x - .7f, pos.y + .1f, pos.z - .3f, .1f, .13f, .24f, 7, LAMPGOLD);
    aglow(first);
    taper(pos.x - .7f, pos.y + .34f, pos.z - .3f, .16f, .03f, .13f, 7, 0x454254);
    lampPool(UNLIT_ROOMS, pos.x - .5f, pos.z - .5f, 3.2f, 150);
}
void dimBody(const Enemy *e, int kind, V pos, float t, bool lit) {
    if (e->fading == 1)
        return;
    if (kind == DIMLING)
        dimling(e, pos, t, lit);
    else if (kind == SNUFFER)
        snuffer(e, pos, t, lit);
    else
        bigDim(e, pos, t, lit);
}
// A round of light that goes where you go, and a small sun that keeps you company.
void glowRound(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT, k = clamp(g->fight.glow / 50.f, 0, 1), y = surface(p->area, p->x, p->z);
    if (g->fight.glow < 90 && (g->poseTime / 8) % 2) // Going out. It says so.
        k *= .6f;
    glowPool(p->area, p->x, p->z, GLOW_REACH * (.86f + .14f * k), (int)(150 * k), 0xffdf9a);
    int first = nv;
    for (int i = 0; i < 30; i++) {
        float a = i * PI / 15 + t * .24f, r = GLOW_REACH * (.96f + .02f * sinf(t * 3 + i)), x = p->x + r * sinf(a), z = p->z + r * cosf(a);
        if (inView(x, z, .2f) && clear(p->area, p->x, p->z, x, z))
            taper(x, surface(p->area, x, z) + .05f + .1f * (i % 3), z, .035f * k + .005f, .005f, .16f, 4, i % 2 ? 0xffdf9a : 0xfff6d8);
    }
    V o = {p->x + .62f * sinf(t * 1.1f), y + g->y + 2.2f + .1f * sinf(t * 2.3f), p->z + .62f * cosf(t * 1.1f)};
    taper(o.x, o.y - .1f, o.z, .03f, .11f * k + .02f, .1f, 8, 0xfff6d8);
    taper(o.x, o.y, o.z, .11f * k + .02f, .02f, .13f, 8, 0xffe6a0);
    for (int i = 0; i < 6; i++) {
        float a = t * 1.6f + i * PI / 3;
        limb((V){o.x + .16f * sinf(a), o.y + .02f, o.z + .16f * cosf(a)}, (V){o.x + .27f * sinf(a), o.y + .02f, o.z + .27f * cosf(a)}, .016f * k + .002f, .004f, 3, 0xffd06a);
    }
    aglow(first);
}
