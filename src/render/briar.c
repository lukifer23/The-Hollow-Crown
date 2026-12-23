#include "dungeon.h"
#include "render.h"
#include <stdlib.h>

// Briar Edge, and everything Frost does. The hedges come from the same table
// that a traveler bumps into.
enum {
    LEAFDARK = 0x24443a,
    LEAFGREEN = 0x34604a,
    LEAFLIT = 0x5a8a4e,
    THORN = 0xe6d3a8,
    BARK = 0x4b3238,
    TURFDARK = 0x2f4a3e,
    PATHSOIL = 0x6b5848,
    ROSE = 0xe86a7c,
    LAMPGOLD = 0xffd06a,
    ICEWHITE = 0xe4f9ff,
    ICEBLUE = 0x9bdcf0
};
static void aglow(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
static void crystal(float x, float y, float z, float r, float h, Color c) {
    taper(x, y, z, r, .02f, h, 4, c);
}

// The ground is painted by where people have walked. Everybody walks to the lamp.
static float worn(float x, float z) {
    float a = clamp(1.9f - fabsf(x + .5f * sinf(z * .4f)), 0, 1);
    if (z > 7)
        a = fmaxf(a, clamp((6.2f - dist(x, z - 15.4f)) * .5f, 0, 1));
    if (z < -12)
        a = fmaxf(a, clamp((3.6f - dist(x + 5, z + 17.6f)) * .6f, 0, 1));
    return a;
}
static Color blend(Color a, Color b, float u) {
    Color c = 0;
    for (int k = 0; k < 24; k += 8) {
        float x = a >> k & 255, y = b >> k & 255;
        c |= (Color)(x + (y - x) * u) << k;
    }
    return c;
}
// Every corner takes its own color, so a path has a soft edge.
static Color turfAt(float x, float z) {
    float mottle = .92f + .05f * sinf(x * 1.3f + z * .7f) + .05f * sinf(z * 1.9f - x * .6f);
    float in = clamp((z - BRIAR_LINE + 2) * .4f, 0, 1);
    Color c = blend(0x46684a, TURFDARK, in);
    c = blend(c, 0x36504a, clamp((6.6f - dist((x - 11.6f) * .84f, z + 18)) * .7f, 0, 1));
    return shade(blend(c, PATHSOIL, .85f * clamp(worn(x, z) * 1.3f, 0, 1)), mottle);
}
static void woodFloor(void) {
    const int nx = 36, nz = 46;
    int first = nv;
    for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++) {
            float x0 = -27 + 1.5f * i, z0 = -34.5f + 1.5f * j, x1 = x0 + 1.5f, z1 = z0 + 1.5f;
            quad((V){x0, 0, z0}, (V){x1, 0, z0}, (V){x1, 0, z1}, (V){x0, 0, z1}, TURFDARK);
        }
    for (int i = first; i < nv; i++) {
        Color c = turfAt(verts[i].x, verts[i].z);
        verts[i].r = c >> 16;
        verts[i].g = c >> 8;
        verts[i].b = c;
    }
    for (int i = 0; i < 70; i++) { // Tufts, and a few mushrooms that are only mushrooms.
        float x = -17 + 34 * fmodf(i * .618034f, 1), z = -23 + 46 * fmodf(i * .754877f, 1);
        if (briarSolid(x, z, .2f, 0) || worn(x, z) > .3f)
            continue;
        if (i % 9 == 0) {
            taper(x, 0, z, .05f, .04f, .16f, 5, THORN);
            taper(x, .14f, z, .13f, .02f, .1f, 6, 0xc98d5f);
        } else
            for (int k = 0; k < 3; k++)
                tri((V){x + .12f * k - .16f, 0, z}, (V){x + .12f * k - .05f, 0, z + .05f},
                    (V){x + .16f * k - .18f, .24f + .06f * (k % 2), z + .06f}, i % 2 ? LEAFLIT : LEAFGREEN);
    }
}
// A hedge at the edge of the wood is only ever seen from inside.
static void hedge(const CryptWall *w, int seed, int seen) {
    const float h = 2.7f;
    box3(w->x, 0, w->z, w->wide - .1f, h - .3f, w->deep - .1f, LEAFDARK);
    float length = w->wide > w->deep ? w->wide : w->deep, across = w->wide > w->deep ? w->deep : w->wide;
    bool east = w->wide > w->deep;
    int n = (int)(length / .9f) + 1;
    for (int i = 0; i < n; i++) {
        float u = n > 1 ? -length + .45f + (2 * length - .9f) * i / (n - 1) : 0;
        float bump = .18f * sinf(i * 2.3f + seed);
        Color c = i % 3 == 0 ? LEAFLIT : i % 3 == 1 ? LEAFGREEN : 0x2c5543;
        float x = w->x + (east ? u : 0), z = w->z + (east ? 0 : u), r = across < .9f ? across + .1f : .9f;
        if (across < .9f)
            taper(x, h - .75f + bump, z, r, r * .4f, .95f, 6, c);
        for (int s = -1; s <= 1; s += 2) {
            if (seen && s != seen)
                continue;
            float ox = east ? 0 : s * across, oz = east ? s * across : 0;
            if (across >= .9f)
                taper(x + ox * .9f, h - .75f + bump, z + oz * .9f, .94f, .36f, .95f, 5, c);
            taper(x + ox * .92f, .5f + bump, z + oz * .92f, .46f, .16f, 1.35f, 4, shade(c, .82f));
            if ((i + seed) % 2 == 0) {
                V root = {x + ox * .95f, 1.1f + .5f * ((i + seed) % 3) * .6f, z + oz * .95f};
                limb(root, (V){root.x + (east ? .1f : s * .42f), root.y + .22f, root.z + (east ? s * .42f : .1f)},
                     .06f, .005f, 3, THORN);
            }
        }
    }
}
static void trunk(float x, float z, float r, float h, int i) {
    taper(x, 0, z, r * 1.7f, r, .7f, 6, shade(BARK, .85f));
    taper(x, .7f, z, r, r * .72f, h - .7f, 6, shade(BARK, .94f + .05f * (i % 3)));
    for (int k = 0; k < 2; k++) {
        float a = i * 1.3f + k * 2.6f;
        limb((V){x, h * .7f + .4f * k, z}, (V){x + 1.9f * sinf(a), h + .5f * k, z + 1.9f * cosf(a)}, r * .4f, .07f, 4, BARK);
    }
    taper(x, h - .4f, z, 2.4f, 1.6f, 1.2f, 7, LEAFDARK);
    taper(x, h + .8f, z, 1.8f, .2f, 1.7f, 7, LEAFGREEN);
}
static void lampPost(float x, float z, float h) {
    taper(x, 0, z, .24f, .15f, .2f, 8, 0x59606e);
    limb((V){x, .1f, z}, (V){x, h, z}, .07f, .06f, 6, 0x59606e);
    limb((V){x, h, z}, (V){x + .5f, h + .2f, z}, .05f, .04f, 5, 0x59606e);
    taper(x + .5f, h - .12f, z, .22f, .05f, .22f, 8, 0x7d4432);
    int first = nv;
    taper(x + .5f, h - .5f, z, .13f, .18f, .38f, 7, LAMPGOLD);
    aglow(first);
}
void briarWood(void) {
    woodFloor();
    for (int i = 0; i < briarHedgeCount; i++)
        hedge(briarHedges + i, i, 0);
    // Outer briars, with the wood standing behind them.
    for (int k = -1; k <= 1; k += 2) {
        CryptWall side = {18.7f * k, 0, .8f, 24}, end = {0, 24.7f * k, 18, .8f};
        hedge(&side, k + 3, -k);
        if (k > 0)
            hedge(&end, 7, -1);
        else { // An arch at the south end is the way home.
            CryptWall a = {-10, -24.7f, 8, .8f}, b = {10, -24.7f, 8, .8f};
            hedge(&a, 1, 1);
            hedge(&b, 2, 1);
        }
    }
    for (int i = 0; i < 26; i++) {
        float a = i * 2 * PI / 26, r = 1 + .08f * sinf(i * 5.1f);
        float x = 22.5f * r * sinf(a), z = 28.5f * r * cosf(a);
        if (fabsf(x) < 19.8f && fabsf(z) < 25.6f)
            x = x > 0 ? 21.4f : -21.4f;
        trunk(x, z, .5f + .1f * (i % 3), 5 + 1.4f * (i % 4) * .7f, i);
    }
    for (int i = 0; i < briarTrunkCount; i++)
        trunk(briarTrunks[i].x, briarTrunks[i].z, .46f, 5.6f + .5f * (i % 3), i + 3);
    for (int i = 0; i < briarStoneCount; i++) {
        float x = briarStones[i].x, z = briarStones[i].z;
        taper(x, 0, z, .92f, .78f, 1.7f, 7, 0x7d8796);
        taper(x, 1.7f, z, .78f, .36f, .8f, 7, 0x949eac);
        rune(RUNE_SUN, (V){x, 1.35f, z - .84f}, .3f, true, 0xd9c890);
    }
    // The gold line, and the lamps that go with it.
    box3(0, 0, BRIAR_LINE - .8f, 2.1f, .045f, .13f, 0xc98d43);
    int first = nv;
    box3(0, .045f, BRIAR_LINE - .8f, 2.06f, .015f, .05f, LAMPGOLD);
    aglow(first);
    lampPost(-2.7f, -13.4f, 2.7f);
    lampPost(2.2f, -13.4f, 2.7f);
    lampPost(-6.9f, -19.4f, 3.1f);
    // Brock's corner. A bench, a book on a stand and a kettle on its own small fire.
    box3(-7, 0, -14.6f, 1, .42f, .32f, 0x7a4c3a);
    box3(-7, .42f, -14.6f, .92f, .09f, .28f, 0xd8553f);
    limb((V){-5.2f, 0, -21}, (V){-5.2f, .9f, -21}, .09f, .07f, 6, 0x7a4c3a);
    quad((V){-5.6f, .86f, -20.75f}, (V){-4.8f, .86f, -20.75f}, (V){-4.8f, 1.1f, -21.25f}, (V){-5.6f, 1.1f, -21.25f}, 0xf2e2b8);
    quad((V){-5.6f, 1.1f, -21.25f}, (V){-4.8f, 1.1f, -21.25f}, (V){-4.8f, .86f, -20.75f}, (V){-5.6f, .86f, -20.75f}, 0x7a4c3a);
    for (int i = 0; i < 7; i++) {
        float a = i * 2 * PI / 7;
        taper(-9.4f + .5f * sinf(a), 0, -17.8f + .5f * cosf(a), .15f, .1f, .16f, 5, 0x7d8796);
    }
    for (int i = 0; i < 3; i++) {
        float a = i * 2.094f;
        limb((V){-9.4f + .5f * sinf(a), 0, -17.8f + .5f * cosf(a)}, (V){-9.4f, 1.35f, -17.8f}, .035f, .03f, 4, 0x59606e);
    }
    taper(-9.4f, .5f, -17.8f, .24f, .28f, .22f, 9, 0x4c7a86);
    taper(-9.4f, .72f, -17.8f, .28f, .08f, .13f, 9, 0x5f93a0);
    limb((V){-9.16f, .58f, -17.8f}, (V){-8.94f, .8f, -17.8f}, .05f, .03f, 5, 0x4c7a86);
    first = nv;
    taper(-9.4f, .1f, -17.8f, .2f, .02f, .36f, 6, 0xff9a4a);
    aglow(first);
    // The pond, black and very still, with an island in it.
    for (int i = 0; i < 28; i++) {
        float a = i * 2 * PI / 28, b = (i + 1) * 2 * PI / 28;
        V m = {11.6f, .02f, -18}, u = {11.6f + 5.4f * sinf(a), .02f, -18 + 4.55f * cosf(a)},
          v = {11.6f + 5.4f * sinf(b), .02f, -18 + 4.55f * cosf(b)};
        tri(m, u, v, 0x1f4152);
        taper(u.x, 0, u.z, .34f, .2f, .14f + .06f * (i % 3), 5, i % 4 ? 0x7d8796 : 0x66707e);
    }
    taper(13.2f, 0, -18, 2.02f, 1.86f, .06f, 14, 0x46684a);
    for (int i = 0; i < 9; i++) {
        float a = i * .73f, x = 11.2f + 4.4f * sinf(a * 2 + 1), z = -18 + 3.7f * cosf(a * 2 + 1);
        limb((V){x, 0, z}, (V){x + .1f, 1.1f + .1f * (i % 3), z}, .03f, .02f, 4, LEAFLIT);
        limb((V){x + .1f, 1.0f, z}, (V){x + .1f, 1.3f, z}, .06f, .05f, 5, 0x8a5a36);
    }
    // The hollow stump, and a cart that should have gone round.
    taper(-16.4f, 0, 4.6f, 1.05f, .82f, 1.2f, 9, BARK);
    taper(-16.4f, 1.2f, 4.6f, .82f, .7f, .05f, 9, 0x8a6a50);
    taper(-16.4f, 1.22f, 4.6f, .5f, .5f, .04f, 8, 0x1c1420);
    box3(16.2f, .5f, 4.4f, .7f, .5f, 1.2f, 0x7a4c3a);
    box3(16.2f, 1, 4.4f, .76f, .1f, 1.26f, 0xa3584a);
    for (int s = -1; s <= 1; s += 2)
        limb((V){15.44f, .46f, 4.4f + .7f * s}, (V){15.34f, .46f, 4.4f + .7f * s}, .46f, .46f, 10, 0x5b3f3a);
    for (int i = 0; i < 6; i++)
        taper(15.8f + .22f * (i % 3), .9f + .1f * (i % 2), 3.4f + .4f * i, .3f, .08f, .4f, 5, i % 2 ? LEAFGREEN : LEAFLIT);
}

// A tiny frame of reference, forward along the yaw. Height can squash.
typedef struct {
    V o;
    float s, c, k, h;
} Stand;
static V in(const Stand *q, float side, float up, float ahead) {
    side *= q->k;
    ahead *= q->k;
    return (V){q->o.x + side * q->c + ahead * q->s, q->o.y + up * q->k * q->h,
               q->o.z - side * q->s + ahead * q->c};
}
static void part(const Stand *q, V a, V b, float r, float s, int n, Color c) {
    limb(in(q, a.x, a.y, a.z), in(q, b.x, b.y, b.z), r * q->k, s * q->k, n, c);
}
static void eyes(const Stand *q, float w, float y, float z, float r, Color c) {
    int first = nv;
    for (int k = -1; k <= 1; k += 2)
        part(q, (V){w * k, y - r, z}, (V){w * k, y + r, z + .02f}, r, r * .8f, 5, c);
    aglow(first);
}
static float windUp(const Enemy *e) {
    return e->wind ? 1 - e->wind / (float)(e->windLength ? e->windLength : 48) : 0;
}
static void hedgeback(const Enemy *e, V pos, float t) {
    float w = windUp(e), gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), 1 - .85f * gone, 1};
    bool stuck = e->stun && !e->fading;
    float run = clamp(e->speed / 3, 0, 1), step = .26f * run * sinf(e->walk * 1.4f);
    float dip = e->drive ? .16f : .2f * w, paw = e->wind ? .18f * fabsf(sinf(t * 11)) : 0;
    float wag = stuck ? .16f * sinf(t * 16) : .05f * sinf(t * 2.2f);
    Color leaf = e->flash ? 0xf5f1dc : LEAFGREEN, lit = e->flash ? 0xffffff : LEAFLIT;
    for (int k = -1; k <= 1; k += 2)
        for (int f = -1; f <= 1; f += 2) {
            float swing = k * f * step, lift = f > 0 && k > 0 ? paw : 0;
            part(&q, (V){.3f * k, .5f, .42f * f}, (V){.32f * k, .04f + lift, .44f * f + swing}, .1f, .07f, 5, BARK);
        }
    // Clipped into a neat barrel, once.
    part(&q, (V){wag, .72f, -.72f}, (V){0, .82f - dip * .5f, .1f}, .4f, .6f, 9, leaf);
    part(&q, (V){0, .82f - dip * .5f, .1f}, (V){0, .7f - dip, .74f}, .6f, .36f, 9, leaf);
    for (int i = 0; i < 9; i++) {
        float a = i * .7f - 2.8f, z = -.6f + .17f * i;
        part(&q, (V){.42f * sinf(a), .92f + .22f * cosf(a), z}, (V){.56f * sinf(a), 1.18f + .2f * cosf(a), z - .1f}, .22f, .07f, 5, i % 2 ? lit : leaf);
    }
    for (int i = 0; i < 9; i++) { // All the thorns go in front.
        float a = i * 2 * PI / 9, r = .27f;
        V root = {r * sinf(a), .7f - dip + r * cosf(a), .72f};
        part(&q, root, (V){root.x * 1.9f, root.y + .1f * cosf(a), 1.18f + .1f * w}, .075f, .006f, 4, THORN);
    }
    part(&q, (V){wag * 2, .8f, -.95f}, (V){wag * 3, 1.05f, -1.15f}, .09f, .05f, 5, lit);
    part(&q, (V){wag * 3, 1.02f, -1.15f}, (V){wag * 3, 1.14f, -1.2f}, .13f, .04f, 6, ROSE);
    if (e->fading)
        return;
    eyes(&q, .17f, .86f - dip, .82f, .055f, e->wind || e->drive ? 0xff8a4a : 0xffe08a);
    for (int k = -1; k <= 1; k += 2) // Extremely cross eyebrows.
        part(&q, (V){.06f * k, .9f - dip, .88f}, (V){.29f * k, 1.03f - dip, .8f}, .04f, .03f, 4, 0x1f2f2a);
}
static void gloamcap(const Enemy *e, V pos, float t) {
    float w = windUp(e), gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    float tired = !e->wind && e->wait ? clamp(e->wait / 30.f, 0, 1) : 0, rise = e->wind ? clamp(w * 5, 0, 1) : 1;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), 1 + .5f * gone, (1 - gone) * (.2f + .8f * rise) * (1 - .22f * tired)};
    float puff = 1 + .24f * w + .03f * sinf(t * 3 + pos.x), sway = .05f * q.h * sinf(t * 1.6f + pos.z);
    Color hat = e->flash ? 0xffffff : 0x7a5aa8, under = 0xcbb6e4;
    part(&q, (V){0, 0, 0}, (V){sway, .62f, 0}, .26f, .2f, 8, THORN);
    part(&q, (V){sway, .56f, 0}, (V){sway, .7f, 0}, .3f * puff, .58f * puff, 10, under);
    part(&q, (V){sway, .7f, 0}, (V){sway, 1 + .1f * w, 0}, .62f * puff, .44f * puff, 10, hat);
    part(&q, (V){sway, 1 + .1f * w, 0}, (V){sway, 1.24f + .12f * w, 0}, .44f * puff, .07f, 10, shade(hat, 1.12f));
    int first = nv;
    for (int i = 0; i < 6; i++) {
        float a = i * 1.05f + .4f;
        part(&q, (V){sway + .52f * puff * sinf(a), .84f, .52f * puff * cosf(a)},
             (V){sway + .58f * puff * sinf(a), .9f, .58f * puff * cosf(a)}, .07f + .015f * (i % 2), .05f, 5, e->wind ? 0xffd6a0 : 0xe8d4ff);
    }
    aglow(first);
    if (e->fading)
        return;
    eyes(&q, .1f, .42f, .22f, .045f, e->wind ? 0xffa05c : 0x4b2f5c);
    part(&q, (V){-.07f, .27f - .02f * tired, .235f}, (V){.07f, .27f - .02f * tired, .235f}, .022f + .03f * tired, .022f + .03f * tired, 4, 0x4b2f5c);
}
static void strawWarden(const Enemy *e, V pos, float t) {
    float w = windUp(e), gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    int rest = species[STRAW].rest;
    float down = e->state == RECOVER && !e->stun && e->wait > rest - 24 ? 1 : 0;
    float up = e->wind ? clamp(w * 1.7f, 0, 1) : 0, hop = fabsf(sinf(e->walk)) * .12f * clamp(e->speed, 0, 1);
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), 1 - .88f * gone, 1};
    q.o.y += hop * (1 - gone);
    float sway = e->stun ? .16f * sinf(t * 9) : .05f * sinf(t * 1.7f + pos.x);
    Color coat = e->flash ? 0xf5f1dc : 0x3f6b62, straw = 0xe2bd62;
    for (int k = -1; k <= 1; k += 2) { // Broom handles, mostly.
        part(&q, (V){.13f * k, .74f, 0}, (V){.15f * k, .06f, .1f * sinf(e->walk + k)}, .05f, .05f, 5, 0x7a4c3a);
        for (int i = 0; i < 3; i++)
            part(&q, (V){.15f * k, .16f, 0}, (V){.15f * k + .1f * (i - 1), .01f, .1f}, .035f, .01f, 4, straw);
    }
    part(&q, (V){0, .66f, 0}, (V){sway, 1.3f, -.04f}, .38f, .26f, 8, coat);
    part(&q, (V){sway * .5f, .92f, 0}, (V){sway * .5f, 1, 0}, .35f, .34f, 8, 0xd9a441);
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4;
        part(&q, (V){.3f * sinf(a), .72f, .3f * cosf(a)}, (V){.42f * sinf(a), .52f, .42f * cosf(a)}, .05f, .01f, 4, straw);
    }
    // A flour sack for a face. Somebody stitched it a smile.
    part(&q, (V){sway, 1.28f, 0}, (V){sway, 1.5f, .02f}, .16f, .25f, 8, 0xd8c39a);
    part(&q, (V){sway, 1.5f, .02f}, (V){sway, 1.74f, 0}, .25f, .14f, 8, 0xd8c39a);
    part(&q, (V){sway, 1.7f, 0}, (V){sway, 1.75f, 0}, .5f, .46f, 10, 0x5b3f3a);
    part(&q, (V){sway, 1.75f, 0}, (V){sway + .08f, 2.12f, -.05f}, .26f, .1f, 8, 0x5b3f3a);
    part(&q, (V){sway, 1.76f, 0}, (V){sway, 1.83f, 0}, .27f, .26f, 8, 0xd8553f);
    if (!e->fading) {
        eyes(&q, .1f, 1.55f, .22f, .04f, e->wind ? 0xffa05c : 0xffe08a);
        for (int i = 0; i < 4; i++)
            part(&q, (V){sway - .11f + .07f * i, 1.41f + .02f * (i == 0 || i == 3), .235f},
                 (V){sway - .1f + .07f * i, 1.46f + .02f * (i == 0 || i == 3), .24f}, .012f, .012f, 4, 0x402f39);
    }
    // One arm just sticks out. The other has a rake in it.
    part(&q, (V){-.2f, 1.2f, 0}, (V){-.72f, 1.16f + sway, .12f}, .11f, .08f, 6, coat);
    part(&q, (V){-.72f, 1.16f + sway, .12f}, (V){-.9f, 1.12f + sway, .16f}, .07f, .02f, 4, straw);
    V hand = {.5f - .16f * down, 1.05f + .75f * up - .2f * down, .3f - .3f * up + .42f * down};
    V tip = {hand.x - .1f * down, hand.y + .9f - 1.6f * down, hand.z + .35f - .8f * up + .82f * down};
    part(&q, (V){.2f, 1.2f, 0}, hand, .11f, .08f, 6, coat);
    part(&q, (V){hand.x, hand.y - .4f, hand.z - .2f}, tip, .035f, .035f, 5, 0x8a5a36);
    for (int i = -2; i <= 2; i++)
        part(&q, (V){tip.x + .1f * i, tip.y, tip.z}, (V){tip.x + .11f * i, tip.y - .08f, tip.z + .2f}, .03f, .015f, 4, 0xb9c6cc);
}
static void oldHedge(const Enemy *e, V pos, float t) {
    float w = windUp(e), gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), 1, 1 - .5f * gone};
    bool stamp = e->pulse && e->wind, run = e->drive || (e->wind && e->move == CLOCK_RUSH);
    int rest = species[OLD_HEDGE].rest;
    float down = e->state == RECOVER && !e->stun && !e->pulse && e->wait > rest - 26 ? 1 : 0;
    float up = e->wind && !run ? clamp(w * 1.6f, 0, 1) : 0, lean = run ? .34f * (e->drive ? 1 : w) : 0;
    float sway = e->stun ? .14f * sinf(t * 8) : .05f * sinf(t * 1.1f), breath = 1 + .02f * sinf(t * 1.6f);
    float step = .34f * clamp(e->speed / 2, 0, 1) * sinf(e->walk);
    Color leaf = e->flash ? 0xf5f1dc : LEAFGREEN, dark = e->flash ? 0xe8e4c8 : LEAFDARK, lit = e->flash ? 0xffffff : LEAFLIT;
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 3; i++)
            part(&q, (V){.5f * k, .8f, 0}, (V){.62f * k + .26f * (i - 1), .05f, step * k + .3f * (i - 1)}, .24f, .08f, 5, BARK);
    part(&q, (V){0, .5f, 0}, (V){sway * .5f, 1.2f, lean * .4f}, .9f, 1.24f * breath, 11, dark);
    part(&q, (V){sway * .5f, 1.2f, lean * .4f}, (V){sway, 2.1f, lean}, 1.24f * breath, 1.05f, 11, leaf);
    part(&q, (V){sway, 2.1f, lean}, (V){sway * 1.4f, 3, lean * 1.5f}, 1.05f, .5f, 10, leaf);
    for (int i = 0; i < 18; i++) {
        float a = i * 2.4f, y = .9f + .11f * i, r = 1.22f - .032f * i;
        part(&q, (V){r * sinf(a) + sway * .6f, y, r * cosf(a) + lean * .6f},
             (V){1.24f * r * sinf(a) + sway * .6f, y + .3f, 1.24f * r * cosf(a) + lean * .6f}, .3f, .07f, 5, i % 3 ? lit : leaf);
        if (i % 3 == 0)
            part(&q, (V){1.1f * r * sinf(a + .5f), y, 1.1f * r * cosf(a + .5f)},
                 (V){1.5f * r * sinf(a + .5f), y + .12f, 1.5f * r * cosf(a + .5f)}, .08f, .006f, 4, THORN);
    }
    // Ivy for a moustache. A nest, and in the nest a bird who has seen it all before.
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 4; i++)
            part(&q, (V){.12f * k + sway, 1.98f, lean + 1.02f}, (V){(.34f + .16f * i) * k + sway, 1.78f - .1f * i + .03f * sinf(t * 2 + i), lean + .98f - .06f * i},
                 .1f, .03f, 4, 0xa9c08a);
    part(&q, (V){sway * 1.4f, 2.96f, lean * 1.5f}, (V){sway * 1.4f, 3.12f, lean * 1.5f}, .3f, .4f, 8, 0x8a5a36);
    part(&q, (V){sway * 1.4f, 3.08f, lean * 1.5f}, (V){sway * 1.4f, 3.3f, lean * 1.5f + .05f}, .16f, .12f, 6, 0x5f8fc4);
    part(&q, (V){sway * 1.4f, 3.24f, lean * 1.5f + .1f}, (V){sway * 1.4f, 3.23f, lean * 1.5f + .26f}, .04f, .01f, 4, LAMPGOLD);
    if (!e->fading) {
        eyes(&q, .34f, 2.24f, lean + .92f, .11f, e->wind || e->drive ? 0xff8a4a : LAMPGOLD);
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){.12f * k + sway, 2.38f, lean + 1}, (V){.62f * k + sway, 2.54f, lean + .82f}, .1f, .06f, 5, dark);
        // The one odd thorn, cut like a crown.
        int first = nv;
        for (int i = -1; i <= 1; i++)
            part(&q, (V){.62f + .07f * i, 1.52f, lean + .9f}, (V){.62f + .09f * i, 1.74f - .04f * abs(i), lean + .96f}, .04f, .005f, 4, 0xffe08a);
        aglow(first);
    }
    for (int k = -1; k <= 1; k += 2) {
        float high = stamp ? .9f * up : k > 0 ? up : .1f, low = k > 0 ? down : 0;
        V root = {1 * k + sway, 1.9f, lean}, elbow = {1.55f * k, 1.7f + .8f * high - .3f * low, lean + .2f + .3f * low};
        V hand = {1.7f * k - .9f * low * k, .9f + 2.1f * high - .5f * low, lean + .5f - .3f * high + 1.1f * low};
        part(&q, root, elbow, .3f, .22f, 6, BARK);
        part(&q, elbow, hand, .22f, .26f, 6, BARK);
        for (int i = -1; i <= 1; i++)
            part(&q, hand, (V){hand.x + .22f * i, hand.y - .3f + .3f * high, hand.z + .3f}, .1f, .02f, 4, shade(BARK, 1.25f));
    }
}
void briarBody(const Enemy *e, int kind, V pos, float t) {
    if (e->fading == 1)
        return;
    if (kind == HEDGEBACK)
        hedgeback(e, pos, t);
    else if (kind == GLOAMCAP)
        gloamcap(e, pos, t);
    else if (kind == STRAW)
        strawWarden(e, pos, t);
    else
        oldHedge(e, pos, t);
}

// Six points of ice that shrink as the cold wears off.
void chillMark(const Enemy *e, float radius, V pos) {
    float k = clamp(e->chill / 60.f, .35f, 1);
    int first = nv;
    for (int i = 0; i < 6; i++) {
        float a = i * PI / 3 + pos.x, r = radius + .16f;
        V root = {pos.x + r * sinf(a), pos.y, pos.z + r * cosf(a)};
        limb(root, (V){root.x + .12f * sinf(a), pos.y + (.34f + .2f * (i % 2)) * k, root.z + .12f * cosf(a)}, .1f * k, .005f, 4,
             i % 2 ? ICEWHITE : ICEBLUE);
    }
    aglow(first);
}
// Frost runs out along the ground in a fan and stands up in points.
void frostFan(int area, V feet, float bearing, int age) {
    int t = age - FROST_CONTACT;
    if (t < 0 || t > 21)
        return;
    float front = fminf(1, (t + 2) / 9.f), melt = clamp((21 - t) / 7.f, 0, 1);
    int first = nv;
    for (int ray = -3; ray <= 3; ray++)
        for (int k = 1; k <= 8; k++) {
            float d = .7f + k * .98f, a = bearing + ray * .165f;
            if (d > front * FROST_REACH + .5f || (abs(ray) == 3 && k < 3))
                continue;
            if (area == TRAINING) // The move guide has a very small stage.
                d *= .3f;
            float x = feet.x + d * sinf(a), z = feet.z + d * cosf(a);
            if (area != TRAINING && !clear(area, feet.x, feet.z, x, z))
                break;
            float y = area == TRAINING ? feet.y : surface(area, x, z);
            float tall = (.2f + .24f * ((k * 3 + ray + 9) % 3) * .5f) * melt * (1.2f - .06f * k);
            crystal(x, y, z, .1f + .02f * (k % 2), tall, (k + ray) & 1 ? ICEWHITE : ICEBLUE);
        }
    aglow(first);
}

static void jar(float x, float y, float z, bool open) {
    taper(x, y, z, .26f, .3f, .4f, 9, 0xe2bd62);
    taper(x, y + .4f, z, .3f, .2f, .12f, 9, open ? 0x3a2a2c : 0xc98d43);
    if (!open)
        box3(x, y + .3f, z, .31f, .06f, .31f, 0xd8553f);
}
// Stones of ice, each a little crooked. Rings on the water before that.
static void iceRows(const Game *g, float t) {
    for (int i = 0; i < ICE_LANES; i++) {
        const IceLane *w = iceLanes + i;
        if (w->area != g->p.area || !inView(w->x, w->z, 7))
            continue;
        bool cold = g->p.frost & w->bit;
        float water = w->area == MARCH ? marchTide(g->poseTime) : .02f;
        for (int k = 0; k < w->stones; k++) {
            float u = -1 + (2 * k + 1.f) / w->stones, side = .16f * sinf(k * 2.1f);
            float x = w->x + (w->east ? u * w->wide : side), z = w->z + (w->east ? side : u * w->deep);
            if (cold) {
                float low = w->area == MARCH ? -1.2f : 0;
                taper(x, low, z, .95f, .78f, w->top - low, 8, k % 2 ? 0xa9deec : 0xbdeaf4);
                taper(x, w->top, z, .72f, .7f, .025f, 8, ICEWHITE);
                crystal(x + .6f, w->top - .05f, z + .3f, .1f, .3f, ICEWHITE);
            } else {
                int first = nv;
                float r = .32f + .3f * fmodf(t * .4f + k * .21f, 1);
                for (int s = 0; s < 10; s++) {
                    float a = s * PI / 5, b = (s + .7f) * PI / 5;
                    limb((V){x + r * sinf(a), water + .05f, z + r * cosf(a)}, (V){x + r * sinf(b), water + .05f, z + r * cosf(b)}, .025f, .025f, 3, 0xbfeaf2);
                }
                aglow(first);
            }
        }
    }
}
void frostScene(const Game *g) {
    const Save *p = &g->p;
    int area = p->area;
    float t = g->poseTime * DT;
    if (g->attack && g->fight.action.form == FROST_FAN)
        frostFan(area, (V){p->x, surface(area, p->x, p->z), p->z}, g->face, forms[FROST_FAN].duration - g->attack);
    iceRows(g, t);
    if (area == BELLBOUGH && inView(-11.6f, -9.4f, 2)) {
        float x = -11.6f, z = -9.4f, y = surface(area, x, z) - .05f;
        bool cold = p->frost & FROST_KNOWN;
        taper(x, y, z, .56f, .66f, .56f, 12, 0x8a5a36);
        for (int i = 0; i < 2; i++)
            taper(x, y + .12f + .28f * i, z, .6f + .05f * i, .62f + .05f * i, .06f, 12, 0x59606e);
        taper(x, y + .5f, z, .6f, .6f, .02f, 12, cold ? 0xc9f0f8 : 0x2f6f86);
        float a = cold ? .8f : t * .35f, bx = x + .28f * sinf(a), bz = z + .28f * cosf(a);
        limb((V){bx - .14f, y + .57f, bz}, (V){bx + .14f, y + .57f, bz}, .07f, .05f, 4, 0xfff4d8);
        tri((V){bx - .02f, y + .6f, bz}, (V){bx + .12f, y + .6f, bz}, (V){bx - .02f, y + .84f, bz}, 0xd8553f);
        tri((V){bx + .12f, y + .6f, bz}, (V){bx - .02f, y + .6f, bz}, (V){bx - .02f, y + .84f, bz}, 0xd8553f);
    }
    if (area == MARCH && inView(-43.4f, 1.4f, 3)) {
        float y = .7f;
        box3(-43.4f, y, .5f, .8f, .4f, .28f, 0x7a4c3a);
        box3(-43.4f, y + .4f, .32f, .8f, .5f, .07f, 0x8a5a3e);
        if (p->frost & MARCH_ICE)
            box3(-43.1f, y, .95f, .22f, .16f, .15f, p->frost & COURT_FIND ? 0x59606e : 0xc98d43);
        taper(-44.6f, y, 1.6f, .26f, .34f, .4f, 8, 0xb9673e);
        taper(-44.6f, y + .4f, 1.6f, .42f, .1f, .5f, 7, LEAFLIT);
        for (int i = 0; i < 4; i++)
            taper(-44.6f + .3f * sinf(i * 1.6f), y + .62f, 1.6f + .3f * cosf(i * 1.6f), .08f, .03f, .1f, 5, ROSE);
    }
    if (area == BLACKROOT) {
        const Site *s = sites + BRIAR_GATE;
        if (!inView(s->x, s->z, 5))
            return;
        // An arch of briars, and a board nobody could miss.
        float x = s->x - BRIAR_GATE_X, z = s->z, y = surface(area, s->x, z) - .1f;
        for (int k = -1; k <= 1; k += 2) {
            for (int i = 0; i < 5; i++)
                taper(x + .1f * (i % 2), y + .55f * i, z + 1.35f * k + .1f * sinf(i * 2.f), .52f - .03f * i, .4f, .75f, 6, i % 2 ? LEAFGREEN : LEAFDARK);
            limb((V){x, y + 2.7f, z + 1.35f * k}, (V){x, y + 3.5f, z}, .4f, .34f, 6, LEAFGREEN);
            for (int i = 0; i < 4; i++)
                limb((V){x + .3f, y + .6f + .6f * i, z + 1.3f * k}, (V){x + .75f, y + .75f + .6f * i, z + 1.1f * k}, .07f, .005f, 4, THORN);
        }
        box3(x - .3f, y, z, .06f, 3, 1.2f, 0x101a1c);
        box3(x + .5f, y + 2.35f, z, .06f, .62f, 1, 0xc4473a);
        tri((V){x + .58f, y + 2.45f, z - .34f}, (V){x + .58f, y + 2.45f, z + .34f}, (V){x + .58f, y + 2.9f, z}, 0xffe3a3);
        box3(x + .6f, y + 2.6f, z, .02f, .16f, .045f, 0xc4473a);
        int first = nv;
        taper(x + .5f, y + 1.9f, z + 1.25f, .1f, .14f, .3f, 6, LAMPGOLD);
        aglow(first);
    }
}
void briarScene(const Game *g) {
    const Save *p = &g->p;
    jar(14.2f, .06f, -18, p->frost & ISLET_FIND);
    // Steam from the kettle, and one frog.
    float t = g->poseTime * DT;
    for (int i = 0; i < 3; i++) {
        float u = fmodf(t * .4f + i / 3.f, 1);
        taper(-8.92f + .1f * sinf(t + i), .82f + .7f * u, -17.8f, .05f + .05f * u, .02f, .1f, 5, 0xc9d3d6);
    }
    V f = p->frost & POND_ICE ? (V){8.4f, .05f, -18.1f} : (V){6.9f, .1f, -13.9f};
    taper(f.x, f.y, f.z, .14f, .1f, .1f, 7, 0x6fae5a);
    taper(f.x + .03f, f.y + .08f, f.z + .06f, .1f, .06f, .07f + .02f * sinf(t * 4), 6, 0x86c46a);
    for (int k = -1; k <= 1; k += 2)
        taper(f.x + .05f * k, f.y + .14f, f.z + .1f, .03f, .025f, .05f, 5, 0xffe08a);
    if (!(p->briar & BEAT_OLD_HEDGE))
        return;
    // He makes a very good hedge. He was only looking for somewhere to sit.
    taper(0, 0, 22.7f, 1.7f, 1.5f, 1.2f, 11, LEAFGREEN);
    taper(0, 1.2f, 22.7f, 1.5f, .5f, .8f, 11, LEAFLIT);
    for (int i = 0; i < 12; i++) {
        float a = i * 2.4f, y = .5f + .12f * i, r = 1.62f - .05f * i;
        taper(r * sinf(a), y, 22.7f + r * cosf(a), .14f, .05f, .14f, 6, i % 3 ? ROSE : 0xffd9c0);
    }
    for (int k = -1; k <= 1; k += 2)
        limb((V){.42f * k - .12f, 1.34f, 21.32f}, (V){.42f * k + .12f, 1.34f, 21.32f}, .035f, .035f, 4, 0x1f2f2a);
    if (!(p->briar & BRAMBLE_STEP)) {
        int first = nv;
        limb((V){-.2f, .5f + .04f * sinf(t * 2), 21.1f}, (V){.2f, .62f + .04f * sinf(t * 2), 21.1f}, .06f, .04f, 5, 0xb8e07a);
        aglow(first);
    }
}
