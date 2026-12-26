#include "dungeon.h"
#include "fieldmagic.h"
#include "render.h"
#include "thicket.h"
#include <stdlib.h>

// Briar Edge, and everything Frost does. The hedges come from the same table
// that a traveler bumps into.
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
static float sprig(int i) {
    float v = sinf(i * 83.1f + 4.7f) * 19273.7f;
    return v - floorf(v);
}
// A ball of leaves with a dark underside, a bright crown and ragged edges.
static void clump(float x, float y, float z, float r, float h, int seed, Color c) {
    enum { N = 5 };
    V low[N], mid[N], top = {x + .12f * r * sinf(seed), y + h, z + .12f * r * cosf(seed)};
    for (int k = 0; k < N; k++) {
        float a = seed * 1.7f + k * 2 * PI / N, o = r * (.88f + .26f * sprig(seed * 11 + k));
        low[k] = (V){x + .55f * r * sinf(a), y, z + .55f * r * cosf(a)};
        mid[k] = (V){x + o * sinf(a + .3f), y + h * (.36f + .16f * sprig(seed * 5 + k)), z + o * cosf(a + .3f)};
    }
    for (int k = 0; k < N; k++) {
        int n = (k + 1) % N;
        float t = .9f + .22f * sprig(seed * 3 + k);
        quad(low[k], low[n], mid[n], mid[k], shade(c, .72f * t));
        tri(mid[k], mid[n], top, shade(c, 1.06f * t));
        if (k % 2) { // A leaf, sticking out
            V m = mid[k];
            float a = seed * 1.7f + k * 2 * PI / N + .3f, s = sinf(a), e = cosf(a);
            tri((V){m.x - .24f * r * e, m.y + .08f, m.z + .24f * r * s}, (V){m.x + .24f * r * e, m.y + .12f, m.z - .24f * r * s}, (V){m.x + .3f * r * s, m.y - .16f * r, m.z + .3f * r * e}, shade(c, 1.24f));
        }
    }
}
static void wildRose(V at, float r, Color c) {
    for (int k = 0; k < 5; k++) {
        float a = k * 1.257f, b = a + .9f;
        tri(at, (V){at.x + r * sinf(a), at.y + r * cosf(a), at.z + .02f}, (V){at.x + r * sinf(b), at.y + r * cosf(b), at.z + .05f}, shade(c, k % 2 ? 1 : 1.16f));
        tri(at, (V){at.x + .03f, at.y + r * cosf(a), at.z + r * sinf(a)}, (V){at.x + .05f, at.y + r * cosf(b), at.z + r * sinf(b)}, shade(c, k % 2 ? .92f : 1.08f));
    }
    taper(at.x, at.y - r * .2f, at.z, r * .24f, r * .2f, r * .4f, 5, LAMPGOLD);
}
// A hedge at the edge of the wood is only ever seen from inside.
void hedgerow(const CryptWall *w, int seed, int seen, float gap) {
    const float h = 2.7f, wide = 1.3f * gap / .9f;
    gap *= 1.3f; // Fewer, bigger armfuls
    box3(w->x, 0, w->z, w->wide - .1f, h - .4f, w->deep - .1f, LEAFDARK);
    float length = w->wide > w->deep ? w->wide : w->deep, across = w->wide > w->deep ? w->deep : w->wide;
    bool east = w->wide > w->deep;
    int n = (int)(length / gap) + 1;
    for (int i = 0; i < n; i++) {
        float u = n > 1 ? -length + .45f + (2 * length - .9f) * i / (n - 1) : 0;
        int id = seed * 37 + i;
        float bump = .3f * (sprig(id) - .5f);
        Color c = i % 3 == 0 ? LEAFLIT : i % 3 == 1 ? LEAFGREEN : 0x2c5543;
        float x = w->x + (east ? u : 0), z = w->z + (east ? 0 : u), r = across < .9f ? across + .1f : .9f;
        if (across < .9f)
            clump(x, h - .95f + bump, z, r * 1.02f, 1.2f, id, c);
        for (int s = -1; s <= 1; s += 2) {
            if (seen && s != seen)
                continue;
            float ox = east ? 0 : s * across, oz = east ? s * across : 0;
            if (across >= .9f)
                clump(x + ox * .9f, h - .95f + bump, z + oz * .9f, .84f * wide, 1.2f, id + s, c);
            float side = (i % 2 ? .24f : -.24f) * wide;
            clump(x + ox * .92f + (east ? side : 0), .62f + bump, z + oz * .92f + (east ? 0 : side), .46f * wide, 1.35f, id + 5 * s, shade(c, .88f));
            for (int k = 0; k < 2; k++) { // And a ragged top, so nobody thinks it's been clipped
                float along = (.55f * k - .3f) * wide, up = h - .05f + .4f * sprig(id * 5 + k), in = s * (across - .12f);
                V l = {x + (east ? along - .34f : in), h - .75f, z + (east ? in : along - .34f)}, m = {x + (east ? along + .34f : in), h - .8f, z + (east ? in : along + .34f)};
                tri(l, m, (V){(l.x + m.x) / 2 + (east ? .1f : 0), up, (l.z + m.z) / 2 + (east ? 0 : .1f)}, shade(LEAFDARK, .9f + .16f * k));
            }
            for (int k = 0; k < 3; k++) { // Skirts, down in the shade
                float along = (.3f * k - .3f) * wide, out = across + .1f + .14f * sprig(id * 3 + k);
                V foot = {x + (east ? along : s * across * .9f), .7f, z + (east ? s * across * .9f : along)}, tip = {x + (east ? along : s * out), .02f, z + (east ? s * out : along)};
                tri(foot, (V){tip.x - (east ? .24f : 0), tip.y, tip.z - (east ? 0 : .24f)}, (V){tip.x + (east ? .24f : 0), tip.y, tip.z + (east ? 0 : .24f)}, shade(c, .54f + .1f * k));
            }
            V root = {x + ox * .95f, 1.1f + .3f * ((i + seed) % 3), z + oz * .95f};
            if ((i + seed) % 2 == 0)
                limb(root, (V){root.x + (east ? .1f : s * .42f), root.y + .22f, root.z + (east ? s * .42f : .1f)}, .06f, .005f, 3, THORN);
            else if (sprig(id + 11 * s) > .62f) // Roses, wherever a bee could get in
                wildRose((V){x + ox + (east ? 0 : s * .42f), 1 + .9f * sprig(id + 4), z + oz + (east ? s * .42f : 0)}, .17f, i % 4 ? ROSE : 0xf4d8c8);
        }
    }
}
// One of the trees beyond the hedge. Only its head shows.
void woodBeyond(float x, float z, float r, float h, int i) {
    float a = i * 1.3f;
    taper(x, 0, z, r * 1.2f, r * .7f, h, 5, shade(BARK, .84f + .07f * (i % 3)));
    limb((V){x, h * .6f, z}, (V){x + 1.2f * sinf(a), h, z + 1.2f * cosf(a)}, r * .4f, .08f, 4, BARK);
    clump(x + 1.2f * sinf(a), h - .7f, z + 1.2f * cosf(a), 1.5f, 1.8f, i, shade(LEAFDARK, 1.1f));
    clump(x - 1.1f * sinf(a), h - .3f, z - 1.1f * cosf(a), 1.45f, 1.7f, i + 3, LEAFGREEN);
    clump(x, h + .3f, z, 1.7f, 2.1f, i + 5, blend(LEAFGREEN, LEAFLIT, .3f * (i % 3)));
}
void woodTrunk(float x, float z, float r, float h, int i) {
    Color bark = shade(BARK, .94f + .07f * (i % 3));
    float lean = .5f * (sprig(i) - .5f), tilt = .5f * (sprig(i + 9) - .5f);
    V foot = {x, 0, z}, waist = {x + lean * .3f, h * .45f, z + tilt * .3f}, fork = {x + lean, h * .8f, z + tilt};
    for (int k = 0; k < 4; k++) { // Roots, holding on with their fingers
        float a = i + k * 1.571f, o = r * (2.1f + .5f * sprig(i + k));
        limb((V){x + r * .5f * sinf(a), .6f, z + r * .5f * cosf(a)}, (V){x + o * sinf(a), -.06f, z + o * cosf(a)}, r * .42f, r * .12f, 4, shade(bark, k % 2 ? .82f : .94f));
    }
    limb(foot, waist, r * 1.16f, r * .84f, 7, shade(bark, .92f));
    limb(waist, fork, r * .84f, r * .6f, 7, bark);
    for (int k = 0; k < 2; k++) { // Ridges in the bark, and moss on one side of them
        float a = i * 2.1f + k * 1.6f;
        limb((V){x + r * 1.02f * sinf(a), .3f, z + r * 1.02f * cosf(a)}, (V){waist.x + r * .8f * sinf(a + .3f), h * .45f, waist.z + r * .8f * cosf(a + .3f)}, r * .16f, r * .1f, 3, k ? shade(bark, 1.3f) : 0x5f7a4c);
    }
    if (i % 4 == 1) { // A hollow. Somebody's.
        float a = i * 1.1f;
        limb((V){x + r * .7f * sinf(a), h * .34f, z + r * .7f * cosf(a)}, (V){x + r * 1.04f * sinf(a), h * .34f, z + r * 1.04f * cosf(a)}, r * .4f, r * .34f, 7, 0x1c1420);
    }
    for (int k = 0; k < 4; k++) {
        float a = i * 1.3f + k * 1.6f, o = 1.3f + .5f * sprig(i * 5 + k), y = h - .3f + .7f * sprig(i * 3 + k);
        V end = {fork.x + o * sinf(a), y, fork.z + o * cosf(a)};
        limb((V){fork.x, h * (.62f + .05f * k), fork.z}, end, r * .34f, .07f, 4, shade(bark, 1.08f));
        clump(end.x, y - .5f, end.z, 1.25f + .3f * sprig(i + k * 7), 1.6f, i * 9 + k, k % 2 ? LEAFGREEN : shade(LEAFDARK, 1.1f));
    }
    clump(fork.x, h + .1f, fork.z, 1.75f, 2.2f, i, blend(LEAFGREEN, LEAFLIT, .3f * (i % 3)));
}
void woodLamp(float x, float z, float h) {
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
        hedgerow(briarHedges + i, i, 0, .9f);
    // Outer briars, with the wood standing behind them.
    for (int k = -1; k <= 1; k += 2) {
        CryptWall side = {18.7f * k, 0, .8f, 24}, end = {0, 24.7f * k, 18, .8f};
        hedgerow(&side, k + 3, -k, .9f);
        if (k > 0)
            hedgerow(&end, 7, -1, .9f);
        else { // An arch at the south end is the way home.
            CryptWall a = {-10, -24.7f, 8, .8f}, b = {10, -24.7f, 8, .8f};
            hedgerow(&a, 1, 1, .9f);
            hedgerow(&b, 2, 1, .9f);
        }
    }
    for (int i = 0; i < 26; i++) {
        float a = i * 2 * PI / 26, r = 1 + .08f * sinf(i * 5.1f);
        float x = 22.5f * r * sinf(a), z = 28.5f * r * cosf(a);
        if (fabsf(x) < 19.8f && fabsf(z) < 25.6f)
            x = x > 0 ? 21.4f : -21.4f;
        woodBeyond(x, z, .5f + .1f * (i % 3), 5 + 1.4f * (i % 4) * .7f, i);
    }
    for (int i = 0; i < briarTrunkCount; i++)
        woodTrunk(briarTrunks[i].x, briarTrunks[i].z, .46f, 5.6f + .5f * (i % 3), i + 3);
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
    woodLamp(-2.7f, -13.4f, 2.7f);
    woodLamp(2.2f, -13.4f, 2.7f);
    woodLamp(-6.9f, -19.4f, 3.1f);
    // Brock's corner. A bench, a book on a stand and a kettle on its own small fire.
    box3(-7, 0, -14.6f, 1, .42f, .32f, 0x7a4c3a);
    box3(-7, .42f, -14.6f, .92f, .09f, .28f, 0xd8553f);
    limb((V){-5.2f, 0, -21}, (V){-5.2f, .9f, -21}, .09f, .07f, 6, 0x7a4c3a);
    quad((V){-5.6f, .86f, -20.75f}, (V){-4.8f, .86f, -20.75f}, (V){-4.8f, 1.1f, -21.25f}, (V){-5.6f, 1.1f, -21.25f}, 0xf2e2b8);
    quad((V){-5.6f, 1.08f, -21.26f}, (V){-4.8f, 1.08f, -21.26f}, (V){-4.8f, .84f, -20.76f}, (V){-5.6f, .84f, -20.76f}, 0x7a4c3a);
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

void hedgeback(const Enemy *e, V pos, float t, bool rattle) {
    float w = windUp(e), gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), (rattle ? 1.55f : 1) * (1 - .85f * gone), 1};
    bool stuck = e->stun && !e->fading;
    float run = clamp(e->speed / 3, 0, 1), step = .26f * run * sinf(e->walk * 1.4f);
    float dip = e->drive ? .16f : .2f * w, paw = e->wind ? .18f * fabsf(sinf(t * 11)) : 0;
    float wag = stuck ? .16f * sinf(t * 16) : .05f * sinf(t * 2.2f);
    Color leaf = e->flash ? 0xf5f1dc : rattle ? 0x7a4f3a : LEAFGREEN, lit = e->flash ? 0xffffff : rattle ? 0xb5773f : LEAFLIT;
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
    if (rattle) // The noise. Seven spoons and a ladle.
        for (int i = 0; i < 7; i++) {
            float a = i * .9f - 2.7f, z = -.5f + .15f * i, shake = .05f * sinf(t * 23 + i * 2) * (.3f + run + w);
            V root = {.5f * sinf(a), 1 + .24f * cosf(a), z}, bowl = {.82f * sinf(a) + shake, 1.42f + .24f * cosf(a), z - .06f};
            part(&q, root, bowl, .022f, .022f, 4, 0xaab6c0);
            part(&q, bowl, (V){bowl.x * 1.08f, bowl.y + .13f, bowl.z}, .075f, .05f, 6, 0xdde6ea);
        }
    part(&q, (V){wag * 2, .8f, -.95f}, (V){wag * 3, 1.05f, -1.15f}, .09f, .05f, 5, lit);
    part(&q, (V){wag * 3, 1.02f, -1.15f}, (V){wag * 3, 1.14f, -1.2f}, .13f, .04f, 6, ROSE);
    if (e->fading)
        return;
    eyes(&q, .17f, .86f - dip, .82f, .055f, e->wind || e->drive ? 0xff8a4a : 0xffe08a);
    for (int k = -1; k <= 1; k += 2) // Extremely cross eyebrows.
        part(&q, (V){.06f * k, .9f - dip, .88f}, (V){.29f * k, 1.03f - dip, .8f}, .04f, .03f, 4, 0x1f2f2a);
}
// The big one. It ate a lamp once, and has been very pleased with itself since.
static void bigCap(const Enemy *e, V pos, float t) {
    float w = windUp(e), gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    float tired = !e->wind && e->wait ? clamp(e->wait / 30.f, 0, 1) : 0, rise = e->wind ? clamp(w * 5, 0, 1) : 1;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), 1.75f * (1 + .5f * gone), (1 - gone) * (.2f + .8f * rise) * (1 - .22f * tired)};
    float puff = 1 + .24f * w + .03f * sinf(t * 3 + pos.x), sway = .05f * q.h * sinf(t * 1.6f + pos.z), lift = .1f * w;
    bool flash = e->flash;
    Color hat = flash ? 0xffffff : 0x356e8c, dark = shade(hat, .74f), flesh = flash ? 0xffffff : 0xffe0a0, glow = e->wind ? 0xffa95c : 0xffc85e;
    for (int i = 0; i < 7; i++) { // Toes, or roots. It isn't sure either
        float a = i * 2 * PI / 7 + .3f;
        part(&q, (V){.16f * sinf(a), .12f, .16f * cosf(a)}, (V){.42f * sinf(a), .02f, .42f * cosf(a)}, .1f, .03f, 5, shade(0xc9a878, flash ? 1.3f : .9f + .1f * (i % 2)));
    }
    int first = nv;
    part(&q, (V){0, 0, 0}, (V){sway * .4f, .3f, 0}, .3f, .27f, 10, flesh);
    part(&q, (V){sway * .4f, .3f, 0}, (V){sway, .66f, 0}, .27f, .2f, 10, flesh);
    part(&q, (V){sway, .62f, 0}, (V){sway, .74f + lift, 0}, .2f, .6f * puff, 14, glow);
    aglow(first);
    for (int i = 0; i < 14; i++) { // Gills, with the light coming through between them
        float a = i * 2 * PI / 14, s = sinf(a), c = cosf(a);
        V p = in(&q, sway + .2f * s, .6f, .2f * c), r = in(&q, sway + .6f * puff * s, .7f + lift, .6f * puff * c), m = in(&q, sway + .4f * puff * s, .58f + .5f * lift, .4f * puff * c);
        tri(p, m, r, shade(0xc98a4a, i % 2 ? 1 : .84f));
    }
    for (int i = 0; i < 10; i++) { // A frill, like a collar for best
        float a = i * 2 * PI / 10, b = a + 2 * PI / 10, d = i % 2 ? .37f : .43f;
        V p = in(&q, sway * .8f + .22f * sinf(a), .52f, .22f * cosf(a)), r = in(&q, sway * .8f + .22f * sinf(b), .52f, .22f * cosf(b));
        tri(p, r, in(&q, sway * .8f + d * sinf((a + b) / 2), .4f, d * cosf((a + b) / 2)), shade(0xfff0d0, i % 2 ? .92f : 1));
    }
    // The hat comes in three storeys, and droops at the hem.
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6, m = (a + b) / 2, R = .74f * puff, r = .62f * puff, y = .84f + lift;
        V p = in(&q, sway + r * sinf(a), y, r * cosf(a)), z = in(&q, sway + r * sinf(b), y, r * cosf(b));
        V u = in(&q, sway + R * sinf(a), y - .12f, R * cosf(a)), v = in(&q, sway + R * sinf(b), y - .12f, R * cosf(b)), tip = in(&q, sway + (R + .02f) * sinf(m), y - .25f, (R + .02f) * cosf(m));
        quad(p, z, v, u, i % 2 ? hat : shade(hat, .9f));
        tri(u, v, tip, dark);
    }
    part(&q, (V){sway, .82f + lift, 0}, (V){sway, 1.02f + lift, 0}, .63f * puff, .52f * puff, 12, hat);
    part(&q, (V){sway, 1.02f + lift, 0}, (V){sway + .02f, 1.2f + lift, -.02f}, .56f * puff, .34f * puff, 12, shade(hat, 1.1f));
    part(&q, (V){sway + .02f, 1.2f + lift, -.02f}, (V){sway + .1f, 1.44f + lift, -.08f}, .37f * puff, .06f, 10, shade(hat, 1.2f));
    first = nv;
    for (int i = 0; i < 11; i++) { // Spots. No two the same size
        float a = i * 2.4f, h = i % 3, R = (h == 0 ? .61f : h == 1 ? .53f : .36f) * puff, y = (h == 0 ? .88f : h == 1 ? 1.06f : 1.22f) + lift, d = .05f + .02f * (i % 4);
        part(&q, (V){sway + (R - .03f) * sinf(a), y, (R - .03f) * cosf(a)}, (V){sway + (R + .04f) * sinf(a), y + .04f, (R + .04f) * cosf(a)}, d * 1.3f, d, 6, e->wind ? 0xffd6a0 : 0xe8f4ff);
    }
    for (int i = 0; i < 6; i++) { // Little lights on threads, off the brim
        float a = i * PI / 3 + .5f, R = .72f * puff, x = sway + R * sinf(a) + .03f * sinf(t * 2 + i), z = R * cosf(a), y = .52f + lift + .06f * (i % 2);
        part(&q, (V){x, .74f + lift, z}, (V){x, y, z}, .008f, .008f, 3, 0xfff0d0);
        part(&q, (V){x, y + .02f, z}, (V){x, y - .07f, z}, .02f, .045f, 5, glow);
    }
    aglow(first);
    // Three small ones have moved in upstairs.
    static const float lodger[3][3] = {{-.3f, 1.06f, .2f}, {-.38f, .98f, .02f}, {.26f, 1.08f, -.26f}};
    for (int i = 0; i < 3; i++) {
        float x = sway + lodger[i][0], y = lodger[i][1] + lift, z = lodger[i][2], k = i ? .7f : 1;
        part(&q, (V){x, y, z}, (V){x, y + .16f * k, z}, .035f * k, .03f * k, 5, flesh);
        part(&q, (V){x, y + .14f * k, z}, (V){x, y + .25f * k, z}, .1f * k, .01f, 7, flash ? 0xffffff : 0xd9705a);
    }
    // The end of the lamp it ate, still sticking out.
    part(&q, (V){sway + .3f, 1.12f + lift, .1f}, (V){sway + .46f, 1.4f + lift, .12f}, .03f, .03f, 5, 0x59606e);
    part(&q, (V){sway + .46f, 1.38f + lift, .12f}, (V){sway + .49f, 1.44f + lift, .12f}, .1f, .02f, 6, 0x59606e);
    for (int k = -1; k <= 1; k += 2) { // Short arms, folded when there's nothing to do
        V hand = {sway + (.36f + .12f * w) * k, .26f + .42f * w, .16f - .1f * w};
        part(&q, (V){sway * .7f + .2f * k, .4f, .04f}, hand, .06f, .05f, 5, flesh);
        part(&q, hand, (V){hand.x, hand.y - .03f, hand.z + .05f}, .06f, .05f, 5, flesh);
    }
    if (e->fading)
        return;
    eyes(&q, .1f, .4f, .245f, .05f, e->wind ? 0xffa05c : 0x4b2f5c);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.03f * k + sway * .5f, .475f - .02f * (e->wind > 0), .25f}, (V){.17f * k + sway * .5f, .5f + .03f * (e->wind > 0), .2f}, .028f, .018f, 4, 0x7a4c3a);
        part(&q, (V){.01f * k + sway * .4f, .3f, .28f}, (V){.17f * k + sway * .4f, .24f + .01f * sinf(t * 2), .25f}, .04f, .012f, 5, 0x6f9a5a); // Moss
    }
    part(&q, (V){-.05f, .2f - .02f * tired, .29f}, (V){.05f, .2f - .02f * tired, .29f}, .022f + .03f * tired, .022f + .03f * tired, 4, 0x4b2f5c);
}
void gloamcap(const Enemy *e, V pos, float t, bool lamp) {
    if (lamp) {
        int first = nv;
        bigCap(e, pos, t);
        for (int i = first; i < nv; i++) // As it settles it spreads out on the floor, not through it
            verts[i].y = fmaxf(verts[i].y, pos.y - .02f);
        return;
    }
    float w = windUp(e), gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    float tired = !e->wind && e->wait ? clamp(e->wait / 30.f, 0, 1) : 0, rise = e->wind ? clamp(w * 5, 0, 1) : 1;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), (lamp ? 1.75f : 1) * (1 + .5f * gone), (1 - gone) * (.2f + .8f * rise) * (1 - .22f * tired)};
    float puff = 1 + .24f * w + .03f * sinf(t * 3 + pos.x), sway = .05f * q.h * sinf(t * 1.6f + pos.z);
    Color hat = e->flash ? 0xffffff : lamp ? 0x356e8c : 0x7a5aa8, under = lamp ? 0xffc85e : 0xcbb6e4;
    int belly = nv;
    part(&q, (V){0, 0, 0}, (V){sway, .62f, 0}, .26f, .2f, 8, lamp ? 0xffe0a0 : THORN);
    part(&q, (V){sway, .56f, 0}, (V){sway, .7f, 0}, .3f * puff, .58f * puff, 10, under);
    if (lamp) { // You can see it in there. It's still lit.
        aglow(belly);
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){.12f * k, .06f, .22f}, (V){.1f * k + sway, .22f, .235f}, .02f, .02f, 4, 0x59606e);
        part(&q, (V){sway, 1.24f + .12f * w, 0}, (V){sway + .05f, 1.42f + .12f * w, 0}, .05f, .1f, 6, 0x59606e);
    }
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
void strawWarden(const Enemy *e, V pos, float t, bool tall) {
    float w = windUp(e), gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    int rest = species[tall ? STILTS : STRAW].rest;
    float down = e->state == RECOVER && !e->stun && e->wait > rest - 24 ? 1 : 0;
    float up = e->wind ? clamp(w * 1.7f, 0, 1) : 0, hop = fabsf(sinf(e->walk)) * .12f * clamp(e->speed, 0, 1);
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), 1 - .88f * gone, 1};
    q.o.y += hop * (1 - gone);
    if (tall) { // On stilts, in his best hat.
        q.k = 1.12f * (1 - .8f * gone);
        for (int k = -1; k <= 1; k += 2) {
            float swing = .42f * clamp(e->speed, 0, 1) * sinf(e->walk * .7f) * k;
            part(&q, (V){.16f * k, 1.32f * (1 - gone), 0}, (V){.24f * k, 0, swing}, .055f, .045f, 5, 0xb9824c);
            part(&q, (V){.1f * k, 1.02f * (1 - gone), .05f}, (V){.32f * k, 1.02f * (1 - gone), .05f}, .06f, .06f, 5, 0x7a4c3a);
        }
        q.o.y += 1.02f * (1 - gone);
    }
    float sway = e->stun ? .16f * sinf(t * 9) : .05f * sinf(t * 1.7f + pos.x);
    Color coat = e->flash ? 0xf5f1dc : tall ? 0x7c3f57 : 0x3f6b62, straw = 0xe2bd62;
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
    part(&q, (V){sway, 1.75f, 0}, tall ? (V){sway + .03f, 2.42f, -.03f} : (V){sway + .08f, 2.12f, -.05f}, .26f, tall ? .3f : .1f, 8, tall ? 0x2d2836 : 0x5b3f3a);
    part(&q, (V){sway, 1.76f, 0}, (V){sway, 1.83f, 0}, .27f, .26f, 8, 0xd8553f);
    if (!e->fading) {
        eyes(&q, .1f, 1.55f, .22f, .04f, e->wind ? 0xffa05c : 0xffe08a);
        for (int i = 0; i < 4; i++)
            part(&q, (V){sway - .11f + .07f * i, 1.41f + .02f * (i == 0 || i == 3), .235f},
                 (V){sway - .1f + .07f * i, 1.46f + .02f * (i == 0 || i == 3), .24f}, .012f, .012f, 4, 0x402f39);
    }
    if (tall) { // His best coat, his best patches, and a friend.
        for (int k = -1; k <= 1; k += 2) {
            float flap = .05f * sinf(t * 2 + k) + .12f * clamp(e->speed, 0, 1);
            V a = in(&q, .04f * k, .78f, -.3f), b = in(&q, .34f * k, .78f, -.2f), d = in(&q, .4f * k, -.02f, -.46f - flap), f = in(&q, .1f * k, -.12f, -.54f - flap);
            quad(a, b, d, f, k > 0 ? coat : shade(coat, .84f));
            quad(f, d, b, a, shade(coat, .7f));
            part(&q, (V){sway + .12f * k, 1.24f, .16f}, (V){sway + .32f * k, 1.3f, .02f}, .1f, .07f, 5, shade(coat, 1.25f));
        }
        for (int i = 0; i < 3; i++) // Three brass buttons and two patches
            part(&q, (V){sway * .7f, .8f + .15f * i, .36f - .035f * i}, (V){sway * .7f, .8f + .15f * i, .39f - .035f * i}, .035f, .03f, 6, 0xffd98a);
        part(&q, (V){sway * .6f - .2f, .86f, .29f}, (V){sway * .6f - .21f, .86f, .315f}, .09f, .09f, 4, 0x4f8fa8);
        part(&q, (V){sway * .8f + .19f, 1.08f, .23f}, (V){sway * .8f + .2f, 1.08f, .255f}, .075f, .075f, 4, 0xd9a441);
        V crow = {sway + .3f, 1.92f, -.02f};
        part(&q, (V){crow.x, crow.y - .12f, crow.z - .14f}, (V){crow.x, crow.y + .04f, crow.z + .04f}, .06f, .12f, 6, 0x3a3550);
        part(&q, (V){crow.x, crow.y + .06f, crow.z + .06f}, (V){crow.x, crow.y + .18f, crow.z + .08f}, .09f, .07f, 6, 0x3a3550);
        part(&q, (V){crow.x, crow.y + .12f, crow.z + .14f}, (V){crow.x, crow.y + .1f, crow.z + .27f}, .035f, .005f, 4, 0xffb45c);
        part(&q, (V){crow.x, crow.y - .1f, crow.z - .12f}, (V){crow.x, crow.y - .16f, crow.z - .34f}, .05f, .03f, 4, 0x2d2836);
        for (int i = 0; i < 5; i++)
            part(&q, (V){sway + .1f * (i - 2), 1.68f, .1f}, (V){sway + .16f * (i - 2), 1.52f - .03f * (i % 2), .22f}, .03f, .008f, 4, straw);
    }
    // One arm just sticks out. The other has a rake in it.
    part(&q, (V){-.2f, 1.2f, 0}, (V){-.72f, 1.16f + sway, .12f}, .11f, .08f, 6, coat);
    part(&q, (V){-.72f, 1.16f + sway, .12f}, (V){-.9f, 1.12f + sway, .16f}, .07f, .02f, 4, straw);
    if (tall) { // A lantern, for looking down at people with
        float x = -.86f, y = .86f + sway, swing = .06f * sinf(t * 2.2f);
        part(&q, (V){x, 1.12f + sway, .16f}, (V){x + swing, y, .16f}, .012f, .012f, 3, 0x2d2836);
        part(&q, (V){x + swing, y - .03f, .16f}, (V){x + swing, y + .05f, .16f}, .11f, .03f, 6, 0x2d2836);
        int first = nv;
        part(&q, (V){x + swing, y - .22f, .16f}, (V){x + swing, y - .03f, .16f}, .07f, .09f, 6, e->fading ? 0x6a6478 : 0xffc85e);
        aglow(first);
        part(&q, (V){x + swing, y - .26f, .16f}, (V){x + swing, y - .22f, .16f}, .09f, .09f, 6, 0x2d2836);
    }
    V hand = {.5f - .16f * down, 1.05f + .75f * up - .2f * down, .3f - .3f * up + .42f * down};
    V tip = {hand.x - .1f * down, hand.y + .9f - (tall ? 2.5f : 1.6f) * down, hand.z + .35f - .8f * up + (tall ? 1.3f : .82f) * down};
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
    // Three hundred years of things thrown over it, or hung on it and forgotten.
    for (int i = 0; i < 22; i++) {
        float a = i * 2.4f + 1.1f, y = .8f + .095f * i, r = 1.34f - .028f * i, s = .75f + .3f * (i % 3);
        if (cosf(a) > .8f && y > 1.6f)
            continue; // Not over his face
        V m = {r * sinf(a) + sway * .6f, y, r * cosf(a) + lean * .6f};
        part(&q, m, (V){1.1f * r * sinf(a) + sway * .6f, y + .05f, 1.1f * r * cosf(a) + lean * .6f}, .1f * s, .13f * s, 6, e->flash ? 0xffffff : i % 4 == 0 ? ROSE : i % 4 == 1 ? 0xffe3ec : i % 4 == 2 ? 0xf4b0c4 : lit);
        if (i % 4 != 3)
            part(&q, (V){1.1f * r * sinf(a) + sway * .6f, y + .05f, 1.1f * r * cosf(a) + lean * .6f}, (V){1.13f * r * sinf(a) + sway * .6f, y + .06f, 1.13f * r * cosf(a) + lean * .6f}, .05f * s, .03f * s, 5, LAMPGOLD);
    }
    // A garden gate, still on one hinge
    for (int i = 0; i < 5; i++)
        part(&q, (V){-.44f + .22f * i, .9f + .04f * i, -1.26f}, (V){-.4f + .22f * i, 2 + .06f * (i % 2) + .04f * i, -1.2f + .12f * lean}, .06f, .055f, 4, 0xf0e2c0);
    for (int i = 0; i < 2; i++)
        part(&q, (V){-.52f, 1.14f + .5f * i, -1.3f}, (V){.54f, 1.32f + .5f * i, -1.3f}, .05f, .05f, 4, 0xd8c39a);
    // One boot, a kite, and a pair of shears that somebody ought to have fetched
    part(&q, (V){1.16f, 1.34f, -.5f}, (V){1.36f, 1.2f, -.62f}, .13f, .12f, 6, 0x9a5a40);
    part(&q, (V){1.36f, 1.2f, -.62f}, (V){1.52f, 1.28f, -.52f}, .11f, .07f, 6, 0x9a5a40);
    V kite[4] = {{-1.06f, 2.9f, -.44f}, {-.72f, 2.5f, -.72f}, {-1.04f, 2, -.84f}, {-1.36f, 2.46f, -.5f}};
    tri(in(&q, kite[0].x, kite[0].y, kite[0].z), in(&q, kite[1].x, kite[1].y, kite[1].z), in(&q, kite[2].x, kite[2].y, kite[2].z), 0x4f8fc4);
    tri(in(&q, kite[2].x, kite[2].y, kite[2].z), in(&q, kite[3].x, kite[3].y, kite[3].z), in(&q, kite[0].x, kite[0].y, kite[0].z), 0xffd06a);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.7f, 2.4f, -.5f}, (V){.86f + .13f * k, 3.04f, -.7f}, .05f, .012f, 4, 0xc3cbd6);
        part(&q, (V){.7f, 2.4f, -.5f}, (V){.64f - .1f * k, 2.16f, -.46f}, .035f, .045f, 5, 0xd2503c);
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
        hedgeback(e, pos, t, false);
    else if (kind == GLOAMCAP)
        gloamcap(e, pos, t, false);
    else if (kind == STRAW)
        strawWarden(e, pos, t, false);
    else if (kind == OLD_HEDGE)
        oldHedge(e, pos, t);
    else
        wildBody(e, kind, pos, t);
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
                taper(x, low, z, .95f, .78f, w->top + .015f - low, 8, k % 2 ? 0xa9deec : 0xbdeaf4);
                taper(x, w->top, z, .72f, .7f, .033f, 8, ICEWHITE);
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
    if (area == BELLBOUGH && inView(RAIN_TUB_X, RAIN_TUB_Z, 2)) {
        float x = RAIN_TUB_X, z = RAIN_TUB_Z, y = surface(area, x, z) - .05f;
        bool cold = p->frost & FROST_KNOWN;
        // An open tub. A solid cap on the staves used to hide both
        // the water and the ice a few centimetres below the rim.
        linkBeam((V){x, y, z}, (V){x, y + .56f, z}, .56f, .66f, 12, 0x8a5a36);
        linkBeam((V){x, y + .56f, z}, (V){x, y + .557f, z}, .66f, .582f, 12, 0xca8954);
        linkBeam((V){x, y + .557f, z}, (V){x, y + .484f, z}, .582f, .574f, 12, 0x693929);
        for (int i = 0; i < 2; i++)
            taper(x, y + .12f + .28f * i, z, .6f + .05f * i, .62f + .05f * i, .06f, 12, 0x59606e);
        taper(x, y + .5f, z, .59f, .59f, .02f, 12, cold ? 0x92c8e7 : 0x2f6f86);
        float a = cold ? .8f : t * .35f;
        if (cold && g->magic.ice && nearRune(g, FROST_TUB, 2.7f)) {
            float u = (38 - g->magic.ice) / 38.f;
            a += PI * (1 - cosf(PI * u));
            for (int i = 0; i < 6; ++i) {
                float angle = i * PI / 3;
                float lift = (.085f + .035f * cosf(angle - a)) * sinf(PI * u);
                taper(x + .488f * sinf(angle), y + .515f, z + .488f * cosf(angle),
                      .055f, .009f, .016f + lift, 5, 0x64bcf2);
            }
        }
        float bx = x + .28f * sinf(a), bz = z + .28f * cosf(a);
        // Folded paper. The prow follows the tangent as it skates.
        float dx = cosf(a), dz = -sinf(a);
        V keel = {bx, y + .523f, bz}, mast = {bx, y + .842f, bz};
        V port = {bx - .083f * dz, y + .604f, bz + .083f * dx};
        V starboard = {bx + .083f * dz, y + .604f, bz - .083f * dx};
        for (int side = -1; side <= 1; side += 2) {
            V end = {bx + .189f * side * dx, y + .654f, bz + .189f * side * dz};
            tri(keel, port, end, 0xfff2bf);
            tri(keel, end, starboard, 0xf4d295);
            tri(port, starboard, end, 0xffedce);
            if (side > 0)
                tri(mast, end, keel, 0xf24d30);
        }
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
    thornArch(sites[WILD_GATE].x, 0, sites[WILD_GATE].z + 1.5f, false);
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
