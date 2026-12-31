#include "callroom.h"
#include "dungeon.h"
#include "manners.h"
#include "rig.h"
#include "thicket.h"

// A town with the sea on the ceiling, and the sea. The rules are in
// src/game/sea.c.
enum {
    SEADEEP = 0x1f6f9e, SEAMID = 0x3295b8, SEALIT = 0x7fd6dc, FOAMY = 0xe9fbff, BROLLY = 0xffd23f, BROLLYDIM = 0xe8a92c, SHOPRED = 0xe0614f, SHOPCREAM = 0xfff1d4, TIMBER = 0x8a6248, TIMBERDIM = 0x67493a,
    COPPERY = 0xd08a55, WETSTONE = 0x7d93a6, CORAL = 0xf08a7c, CORALPINK = 0xf3a8bd, KELPDARK = 0x2f7f62, KELPLIT = 0x62b77e, PUFFGOLD = 0xf6b84e, PUFFBELLY = 0xfff0cf
};
static const Guest dabbleLook = {3, 1, 3, 1, 2, PATCHWORK}, tiddleLook = {2, 4, 1, 3, 0, BEACH_COAT | STILL_SMALL}, spoutLook = {4, 3, 2, 4, 1, SMITH_APRON}, bilgeLook = {1, 5, 5, 0, 2, POST_RIDER};

static float drop(int i) {
    float v = sinf(i * 41.733f + 1.9f) * 43758.547f;
    return v - floorf(v);
}
// ---- An umbrella, any size, any way up
static void brolly(V m, float r, float tall, float lean, Color a, Color b) {
    enum { RIBS = 12 };
    V top = {m.x + lean, m.y + tall, m.z};
    for (int k = 0; k < RIBS; k++) {
        float p = 2 * PI * k / RIBS, q = 2 * PI * (k + 1) / RIBS;
        Color c = k % 2 ? a : b;
        V u = {top.x + .62f * r * sinf(p), top.y - .2f * r, top.z + .62f * r * cosf(p)}, v = {top.x + .62f * r * sinf(q), top.y - .2f * r, top.z + .62f * r * cosf(q)}, w = {top.x + r * sinf(p), top.y - .58f * r, top.z + r * cosf(p)}, x = {top.x + r * sinf(q), top.y - .58f * r, top.z + r * cosf(q)};
        tri(top, u, v, shade(c, 1.05f));
        quad(u, w, x, v, c);
        float d = .06f + .02f * r; // The inside of it
        u.y -= d, v.y -= d, w.y -= d, x.y -= d;
        V in = {top.x, top.y - d, top.z};
        tri(in, v, u, shade(c, .7f));
        quad(v, x, w, u, shade(c, .66f));
        ball((V){w.x, w.y + .02f, w.z}, .02f + .02f * r, SHOPCREAM);
    }
    limb((V){top.x, top.y - .02f, top.z}, (V){top.x, top.y + .16f * r, top.z}, .025f * r, .012f * r, 5, TIMBERDIM);
}
static void barrel(float x, float z, int i) {
    taper(x, 0, z, .46f, .56f, .45f, 12, TIMBER);
    taper(x, .45f, z, .56f, .47f, .42f, 12, TIMBER);
    taper(x, .2f, z, .535f, .555f, .07f, 12, WETSTONE);
    taper(x, .64f, z, .55f, .53f, .07f, 12, WETSTONE);
    int first = nv;
    taper(x, .86f, z, .42f, .42f, .015f, 12, i % 2 ? SEALIT : 0x92e0ea);
    aglow(first);
}
// Its underside is what you see. Nobody's ever seen the top.
static float swellAt(float x, float z, float t) {
    return 8.6f + .28f * sinf(x * .42f + t * .7f) + .24f * cosf(z * .5f - t * .55f) + .012f * (x * x + z * z) * .35f;
}
static void ceiling(float t) {
    enum { CELLS = 14 };
    const float w = 4;
    int first = nv;
    for (int j = 0; j < CELLS; j++)
        for (int i = 0; i < CELLS; i++) {
            float x = (i - CELLS / 2) * w, z = (j - CELLS / 2) * w;
            if (dist(x + w / 2, z + w / 2) > 27)
                continue;
            V a = {x, swellAt(x, z, t), z}, b = {x + w, swellAt(x + w, z, t), z}, c = {x + w, swellAt(x + w, z + w, t), z + w}, d = {x, swellAt(x, z + w, t), z + w};
            float lit = .5f + .5f * sinf(x * .7f + z * .45f + t * .8f);
            tri(d, c, b, blend(SEAMID, SEALIT, lit * .7f));
            tri(d, b, a, blend(SEADEEP, SEAMID, lit));
        }
    aglow(first);
    for (int i = 0; i < 3; i++) { // Boats, floating perfectly well
        float a = i * 2.1f + .6f, r = 9 + 2.5f * i, x = r * sinf(a), z = r * cosf(a), y = swellAt(x, z, t) - .05f, tip = .1f * sinf(t + i);
        limb((V){x - 1.1f, y - .3f, z + tip}, (V){x + 1.1f, y - .3f, z - tip}, .4f, .32f, 9, (Color[]){SHOPRED, BROLLY, 0x5f9ae0}[i]);
        limb((V){x, y - .6f, z}, (V){x + tip, y - 2.2f, z}, .05f, .035f, 5, TIMBER);
        for (int s = -1; s <= 1; s += 2) {
            V p = {x + .05f, y - .8f, z + .03f * s}, q = {x + 1 + .15f * sinf(t * 1.3f + i), y - .95f, z + .03f * s}, u = {x + .05f + tip, y - 2.1f, z + .03f * s};
            if (s > 0)
                tri(p, q, u, SHOPCREAM);
            else
                tri(u, q, p, 0xe4d6bd);
        }
    }
}
static void jellyfish(V m, float size, float t, int i, float squash, Color c) {
    float beat = .06f * sinf(t * 2.2f + i), w = 1 + beat + .25f * squash, h = (1 - beat - .45f * squash) * size;
    int first = nv;
    taper(m.x, m.y, m.z, .66f * size * w, .7f * size * w, .12f * h, 12, blend(c, FOAMY, .35f));
    taper(m.x, m.y + .12f * h, m.z, .7f * size * w, .5f * size * w, .28f * h, 12, c);
    taper(m.x, m.y + .4f * h, m.z, .5f * size * w, .12f * size, .16f * h, 12, blend(c, FOAMY, .25f));
    for (int k = 0; k < 7; k++) {
        float a = k * 2 * PI / 7 + .2f, sway = .1f * sinf(t * 1.8f + k + i), r = .46f * size;
        V p = {m.x + r * sinf(a), m.y + .03f, m.z + r * cosf(a)}, q = {p.x + sway, m.y - .34f * size, p.z + sway * .6f};
        limb(p, q, .035f * size, .012f * size, 4, blend(c, FOAMY, .5f));
    }
    aglow(first);
    for (int e = -1; e <= 1; e += 2)
        ball((V){m.x + .17f * size * e, m.y + .24f * h, m.z - .62f * size * w}, .05f * size, INKY);
}
static void column(int area, float x, float z, float t, float low, float high) { // A twirly bit of sea
    int first = nv;
    for (int k = 0; k < 16; k++) {
        float u = k / 16.f, v = (k + 1) / 16.f, ra = .42f + .8f * u * u, rb = .42f + .8f * v * v, wa = .16f * sinf(t * 2 + u * 7), wb = .16f * sinf(t * 2 + v * 7);
        limb((V){x + wa, low + (high - low) * u, z}, (V){x + wb, low + (high - low) * v, z}, ra, rb, 11, k % 2 ? SEALIT : 0x5fc3d8);
    }
    for (int k = 0; k < 18; k++) {
        float u = fmodf(drop(k) + t * .3f, 1), a = t * 3 + k * 2.4f, r = .6f + .8f * u * u;
        ball((V){x + r * sinf(a), low + (high - low) * u, z + r * cosf(a)}, .07f, FOAMY);
    }
    aglow(first);
    glowPool(area, x, z, 2.6f, 150, 0x8fe8ff);
}

// ---- Drip End
void dripGround(void) {
    static const Islet stone = {0, 0, DRIP_ROUND};
    skyStone(&stone, 17, dripSolid);
    taper(0, .012f, 1.6f, 2.5f, 2.5f, .012f, 22, WETSTONE); // Where it comes down, when it does
    taper(0, .024f, 1.6f, 1.9f, 1.9f, .012f, 22, 0x9fb4c4);
    for (int i = 0; i < 13; i++) { // Stepping stones between puddles, all through the town
        float z = -11 + 1.7f * i, x = .35f * sinf(i * 2.1f);
        if (fabsf(z - 1.6f) > 2.7f && fabsf(z + 3.6f) > 1)
            taper(x, .012f, z, .5f, .46f, .02f, 8, i % 2 ? 0x9fb4c4 : WETSTONE);
    }
    int first = nv;
    for (int i = 0; i < 12; i++) {
        float a = i * 2.4f, r = 4.6f + 9 * drop(i), x = r * sinf(a), z = r * cosf(a);
        if (!dripSolid(x, z, .8f, 0))
            taper(x, .03f + .001f * i, z, .5f + .35f * drop(i + 9), .48f + .3f * drop(i + 9), .008f, 12, i % 2 ? 0x6fc0d6 : 0x8fd4e0);
    }
    aglow(first);
    { // Dabble's. The roof's an umbrella and so is the chimney
        const SeaRock *r = seaRocks;
        taper(r->x, 0, r->z, 1.9f, 1.8f, 1.9f, 14, SHOPCREAM);
        taper(r->x, 0, r->z, 1.96f, 1.94f, .3f, 14, WETSTONE);
        brolly((V){r->x, 1.55f, r->z}, 2.9f, 2.3f, 0, BROLLY, SHOPRED);
        brolly((V){r->x + 1.1f, 2.9f, r->z + .7f}, .6f, 1.1f, .1f, 0x5f9ae0, SHOPCREAM);
        limb((V){r->x + 1.1f, 2.6f, r->z + .7f}, (V){r->x + 1.2f, 3.9f, r->z + .7f}, .05f, .04f, 5, TIMBERDIM);
        Face front = {r->x, r->z - 1.86f, 0, -1};
        lancet(&front, 0, 0, .06f, .48f, 1.2f, false, TIMBERDIM);
        lancet(&front, 0, 0, .1f, .4f, 1.12f, false, 0x4f9fb8);
        ball(upon(&front, .26f, .6f, .16f), .05f, 0xf4c04a);
        for (int k = 0; k < 6; k++) { // Nine hundred, and it's the same nine. Six of them are out
            float x = r->x + 2.5f + .32f * (k % 3), z = r->z - 1.2f + .4f * (k / 3);
            Color c = (Color[]){SHOPRED, BROLLY, 0x5f9ae0, 0x7cc46a, 0xb27adf, CORALPINK}[k];
            limb((V){x, .06f, z}, (V){x + .05f, .75f, z + .03f}, .02f, .1f, 7, c);
            limb((V){x + .05f, .75f, z + .03f}, (V){x + .08f, 1.05f, z + .03f}, .02f, .02f, 4, TIMBER);
        }
        taper(r->x + 2.82f, 0, r->z - 1, .5f, .56f, .42f, 10, TIMBER);
    }
    { // Mrs. Spout's, which is a very big pan with a lid on
        const SeaRock *r = seaRocks + 1;
        taper(r->x, 0, r->z, 1.55f, 1.8f, .35f, 18, 0xb8623a);
        taper(r->x, .35f, r->z, 1.8f, 1.8f, 1.35f, 18, 0xe08a54);
        taper(r->x, 1.0f, r->z, 1.815f, 1.815f, .09f, 18, 0xf6c08a);
        taper(r->x, 1.7f, r->z, 1.95f, 1.95f, .13f, 18, 0xf6c08a);
        taper(r->x, 1.83f, r->z, 1.88f, 1.62f, .34f, 18, 0x9fc4d4); // The lid
        taper(r->x, 2.17f, r->z, 1.62f, 1.05f, .28f, 18, 0xb4d6e2);
        taper(r->x, 2.45f, r->z, 1.05f, .2f, .16f, 18, 0xcfeaf2);
        limb((V){r->x, 2.55f, r->z}, (V){r->x, 2.8f, r->z}, .1f, .1f, 7, TIMBERDIM);
        ball((V){r->x, 2.96f, r->z}, .25f, SHOPRED);
        for (int s = -1; s <= 1; s += 2) // Handles
            for (int k = 0; k < 5; k++) {
                float a = -PI / 2 + k * PI / 5, b = a + PI / 5;
                limb((V){r->x + s * (1.76f + .5f * cosf(a)), 1.2f + .3f * sinf(a), r->z}, (V){r->x + s * (1.76f + .5f * cosf(b)), 1.2f + .3f * sinf(b), r->z}, .09f, .09f, 6, TIMBERDIM);
            }
        Face front = {r->x, r->z - 1.76f, 0, -1};
        slab(&front, 0, .85f, 1.05f, .1f, .5f, .1f, TIMBER); // A counter, and a hatch to pass it through
        slab(&front, 0, .95f, .06f, .78f, .06f, .62f, INKY);
        first = nv;
        slab(&front, 0, 1.02f, .1f, .66f, .05f, .48f, 0xffc56e);
        aglow(first);
        for (int k = -1; k <= 1; k++) {
            V m = upon(&front, .55f * k, .95f, .4f);
            taper(m.x, m.y, m.z, .1f, .13f, .16f, 9, k ? SHOPCREAM : BROLLY);
            taper(m.x, m.y + .16f, m.z, .14f, .05f, .05f, 9, COPPERY);
        }
    }
    { // The harbor office. It's got a flag, and a very long ladder
        const SeaRock *r = seaRocks + 2;
        taper(r->x, 0, r->z, 1.2f, 1.05f, 2.4f, 10, 0xdfeaf2);
        for (int k = 0; k < 3; k++)
            taper(r->x, .35f + .75f * k, r->z, 1.19f - .046f * k, 1.17f - .046f * k, .3f, 10, 0x4f7fc4);
        taper(r->x, 2.4f, r->z, 1.35f, 1.35f, .1f, 10, TIMBER);
        taper(r->x, 2.5f, r->z, 1.15f, .1f, .8f, 10, SHOPRED);
        Face front = {r->x, r->z - 1.18f, 0, -1};
        lancet(&front, 0, 0, .06f, .38f, 1.1f, false, TIMBERDIM);
        lancet(&front, 0, 0, .1f, .31f, 1.03f, false, 0x3f5f9a);
        limb((V){r->x + 1.8f, 0, r->z}, (V){r->x + 1.7f, 9.5f, r->z}, .05f, .05f, 5, TIMBER);
        limb((V){r->x + 2.4f, 0, r->z}, (V){r->x + 2.3f, 9.5f, r->z}, .05f, .05f, 5, TIMBER);
        for (int k = 0; k < 17; k++)
            limb((V){r->x + 1.79f, .4f + .53f * k, r->z}, (V){r->x + 2.39f, .4f + .53f * k, r->z}, .03f, .03f, 4, TIMBER);
    }
    for (int i = 0; i < 16; i++) { // They come up by themselves, after rain
        float a = i * 2.39996f + .5f, r = 5.5f + 9.4f * drop(i + 130), x = r * sinf(a), z = r * cosf(a);
        if (dripSolid(x, z, .7f, 0) || fabsf(x) < 1.6f || dist(x, z + 13) < 3)
            continue;
        bool near = false;
        for (int s = SEA_POT; s <= SEA_BOAT; s++)
            near |= dist(sites[s].x - x, sites[s].z - z) < 1.3f;
        if (near)
            continue;
        Color c = (Color[]){0xf28ab0, 0x7cc46a, BROLLY, 0x7fa8f0, 0xc79bea, SHOPRED}[i % 6];
        float h = .28f + .22f * drop(i + 160);
        limb((V){x, 0, z}, (V){x + .03f, h, z}, .025f, .018f, 4, 0x4f9a5c);
        taper(x + .03f, h - .06f, z, .3f, .2f, .09f, 8, c);
        taper(x + .03f, h + .03f, z, .2f, .02f, .09f, 8, shade(c, 1.12f));
    }
    for (int i = 0; i < GUTTERS; i++)
        barrel(dripBarrels[i].x, dripBarrels[i].z, i);
    { // A boat, resting
        const SeaRock *r = seaRocks + 7;
        limb((V){r->x - .1f, .3f, r->z - 1}, (V){r->x + .1f, .3f, r->z + 1}, .36f, .42f, 9, 0x5f9ae0);
        box3(r->x, .56f, r->z, .34f, .06f, .8f, TIMBER);
        for (int s = -1; s <= 1; s += 2)
            limb((V){r->x + .2f * s, .68f, r->z - .7f}, (V){r->x - .16f * s, .7f, r->z + .7f}, .03f, .05f, 5, SHOPCREAM);
    }
    for (int i = 0; i < 44; i++) { // The wall, for leaning on
        float a = 2 * PI * i / 44, r = DRIP_ROUND + .1f;
        taper(r * sinf(a), 0, r * cosf(a), .62f, .54f, .5f + .1f * drop(i), 6, shade(i % 4 ? WETSTONE : 0x9fb4c4, .9f + .2f * drop(i + 5)));
    }
}
void dripScene(const Game *g) {
    if (potFlying(g)) {
        halfwayScene(g);
        return;
    }
    const Save *p = &g->p;
    const SeaTrip *s = &g->sea;
    float t = g->poseTime * DT;
    ceiling(t);
    flyingTeapot((V){seaRocks[3].x, .16f + .05f * sinf(t * 1.1f), seaRocks[3].z}, .86f, PI, .02f * sinf(t * .7f), t, 1);
    contact(DRIP_END, seaRocks[3].x, seaRocks[3].z, 1.3f, 1.3f, 120);
    glowPool(DRIP_END, 0, -12.2f, 3, 110, 0xffd98a);
    if ((p->wave & FOUND_SIXTH) && !(p->wave & SIXTH_UP))
        fifthStar((V){seaRocks[3].x, 3 + .06f * sinf(t * 3), seaRocks[3].z}, .42f, atan2f(p->x, p->z - seaRocks[3].z), .15f * sinf(t * 3), 1, t);
    figure(g, dabbleLook, (V){-6.7f, 0, 3.1f}, 2.5f, 5, 181);
    brolly((V){-6.7f, 1.62f, 3.1f}, .34f, .32f, 0, SHOPRED, BROLLY); // Only a small one, for the small drips
    figure(g, tiddleLook, (V){2.4f, 0, -4.2f}, 3.6f, 5, 182);
    figure(g, spoutLook, (V){6.9f, 0, 3.4f}, 3.9f, 5, 183);
    figure(g, bilgeLook, (V){-2.8f, 0, 11}, 2.7f, 5, 184);
    // Three pipes from the ceiling, and a gutter on the end of each
    for (int i = 0; i < GUTTERS; i++) {
        float x = dripBarrels[i].x, z = dripBarrels[i].z;
        int way = p->wave & RAIN_TUNE ? rainNotes[i] : s->gutter[i];
        limb((V){x, 2.5f, z + .9f}, (V){x, 8.4f, z + 1.2f}, .11f, .13f, 7, COPPERY);
        limb((V){x, 0, z + .9f}, (V){x, 2.5f, z + .9f}, .07f, .07f, 6, TIMBER);
        float low = 1.45f + .32f * way; // The higher it is, the higher it sounds
        for (int k = -1; k <= 1; k += 2)
            limb((V){x + .13f * k, low + .22f, z + .95f}, (V){x + .13f * k, low, z - .05f}, .045f, .045f, 5, 0xe6a873);
        quad((V){x - .13f, low + .2f, z + .95f}, (V){x + .13f, low + .2f, z + .95f}, (V){x + .13f, low - .02f, z - .05f}, (V){x - .13f, low - .02f, z - .05f}, 0xb87443);
        for (int k = 0; k <= way; k++) // One spot for the lowest, and four for the highest
            ball((V){x + .22f, low + .24f - .045f * k * .9f, z + .75f - .2f * k}, .06f, (Color[]){0x5f9ae0, 0x7cc46a, BROLLY, SHOPRED}[way]);
        int first = nv;
        float u = fmodf(t * .8f + i * .33f, 1), fall = low - .1f - (low - .95f) * u * u;
        taper(x, fall, z, .015f, .055f, .12f, 6, FOAMY);
        if (u < .3f)
            taper(x, .89f, z, .1f + u, .1f + u, .006f, 12, FOAMY);
        aglow(first);
        if (s->drip)
            glowPool(DRIP_END, x, z, 1.6f, 150, 0x9ff0ff);
    }
    if (p->wave & RAIN_TUNE) {
        float down = s->drip ? s->drip / (float)TUNE_TICKS : 0;
        column(DRIP_END, 0, 1.6f, t, .05f + 7 * down * down, 8.5f);
    }
    int first = nv;
    for (int i = 0; i < 26; i++) { // It isn't rain. It's only the sea, being careless
        float u = fmodf(drop(i) + t * (.45f + .2f * drop(i + 30)), 1), a = drop(i + 60) * 2 * PI, r = 15 * sqrtf(drop(i + 90)), x = r * sinf(a), z = r * cosf(a);
        if (!inView(x, z, .5f))
            continue;
        taper(x, 8.2f - 8 * u * u, z, .01f, .035f, .13f, 5, FOAMY);
        if (u > .96f && !dripSolid(x, z, .2f, 0))
            taper(x, .05f, z, .2f, .2f, .006f, 9, FOAMY);
    }
    aglow(first);
}

// ---- High Tide
static Color seabed(float x, float z) {
    float n = .5f + .3f * sinf(x * .8f + z * .35f) + .2f * sinf(z * 1.2f - x * .5f), path = clamp(1.9f - fabsf(x - .6f * sinf(z * .3f)), 0, 1) * clamp((TIDE_LINE - z) * .5f, 0, 1), ring = clamp((7.6f - dist(x, z - 11)) * .5f, 0, 1);
    return blend(blend(blend(0xffedb4, 0xe6dca0, n), 0xfff6d6, path * .8f), 0xa9dbe2, ring * .8f);
}
static void coralBush(float x, float z, float h, int i, bool close) {
    static const Color tint[] = {CORAL, CORALPINK, 0xb58be0, 0xf5c15c, 0x69c6b8};
    Color c = tint[i % 5];
    if (i % 3 == 0) { // Like a brain, and probably cleverer
        taper(x, 0, z, .8f * h, 1.1f * h, .5f * h, close ? 10 : 7, shade(c, .85f));
        taper(x, .5f * h, z, 1.1f * h, .6f * h, .5f * h, close ? 10 : 7, c);
        return;
    }
    for (int k = 0; k < (close ? 5 : 4); k++) {
        float a = k * 1.257f + i, r = .45f * h;
        V m = {x + r * sinf(a), h * (.8f + .4f * drop(i + k)), z + r * cosf(a)};
        if (!close) {
            limb((V){x, 0, z}, m, .24f * h, .13f * h, 4, shade(c, .85f));
            limb(m, (V){m.x + .3f * r * sinf(a + 1), m.y + .55f * h, m.z + .3f * r * cosf(a + 1)}, .14f * h, .04f * h, 4, c);
            continue;
        }
        limb((V){x, 0, z}, m, .16f * h, .1f * h, 6, shade(c, .85f));
        limb(m, (V){m.x + .3f * r * sinf(a + 1), m.y + .5f * h, m.z + .3f * r * cosf(a + 1)}, .1f * h, .05f * h, 6, c);
        ball((V){m.x + .3f * r * sinf(a + 1), m.y + .5f * h, m.z + .3f * r * cosf(a + 1)}, .09f * h, blend(c, FOAMY, .3f));
    }
}
void reefGround(void) {
    int first = nv;
    for (int j = 0; j < 26; j++)
        for (int i = 0; i < 18; i++) {
            float x = -18 + 2.f * i, z = -26 + 2.f * j;
            quad((V){x, 0, z}, (V){x + 2, 0, z}, (V){x + 2, 0, z + 2}, (V){x, 0, z + 2}, 0xffffff);
        }
    for (int i = first; i < nv; i++) {
        Color c = seabed(verts[i].x, verts[i].z);
        verts[i].r = c >> 16, verts[i].g = c >> 8, verts[i].b = c;
    }
    for (int i = 0; i < 46; i++) // Reef, all the way round
        coralBush((i % 2 ? 1 : -1) * (REEF_WIDE + .3f + .7f * drop(i)), -21 + 42 * (i / 2) / 22.f, 1.2f + .7f * drop(i + 7), i, false);
    for (int i = 0; i < 32; i++)
        coralBush(-14.4f + 28.8f * (i / 2) / 15.f, (i % 2 ? 1 : -1) * (REEF_DEEP + .4f + .6f * drop(i + 50)), 1.2f + .7f * drop(i + 57), i + 2, false);
    for (int i = 0; i < 16; i++) { // What's beyond, which is more sea
        float a = i * 2 * PI / 16 + .2f;
        taper(26 * sinf(a), -.4f, 31 * cosf(a), 6.4f, 2.2f, 4 + 4 * drop(i + 70), 8, shade(0x4a9cb4, .9f + .2f * drop(i)));
    }
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 6; i++)
            coralBush(s * (5.3f + 1.8f * i), TIDE_LINE, .85f + .25f * drop(i + 20 + s), i + (s > 0 ? 3 : 0), true);
    for (int i = 0; i < 30; i++) { // Shells, and starfish. The ordinary sort
        float x = -13 + 26 * drop(i + 200), z = -19.5f + 39 * drop(i + 240), r = .16f + .12f * drop(i + 280);
        if (reefSolid(x, z, .4f, 0) || dist(x, z - 11) < 5 || dist(x, z + 20) < 1.5f)
            continue;
        Color c = (Color[]){CORAL, 0xffc95c, CORALPINK, 0xc79bea, FOAMY}[i % 5];
        if (i % 2) {
            for (int k = 0; k < 5; k++) {
                float a = i + k * 1.257f;
                limb((V){x, .05f, z}, (V){x + 1.7f * r * sinf(a), .03f, z + 1.7f * r * cosf(a)}, .42f * r, .12f * r, 4, c);
            }
        } else {
            taper(x, .01f, z, 1.1f * r, .7f * r, .5f * r, 7, c);
            taper(x, .01f + .5f * r, z, .7f * r, .1f * r, .45f * r, 7, shade(c, 1.1f));
        }
    }
    box3(0, .02f, TIDE_LINE - .9f, 4.5f, .045f, .13f, 0xc98d43);
    first = nv;
    box3(0, .065f, TIDE_LINE - .9f, 4.46f, .015f, .05f, LAMPGOLD);
    aglow(first);
    for (int i = 0; i < REEF_ROCKS - 1; i++) {
        const SeaRock *r = reefRocks + i;
        taper(r->x, -.1f, r->z, r->r, r->r * .8f, r->h * .6f, 9, shade(0x6f8fa6, .9f + .2f * drop(i)));
        taper(r->x, r->h * .6f - .1f, r->z, r->r * .8f, r->r * .3f, r->h * .3f, 9, shade(0x8fb0c0, .95f + .1f * drop(i)));
        coralBush(r->x + r->r * .7f, r->z - r->r * .7f, .5f, i, true);
    }
    { // The harbor light
        const SeaRock *r = reefRocks + REEF_ROCKS - 1;
        for (int k = 0; k < 5; k++)
            taper(r->x, .72f * k, r->z, 1 - .11f * k, .89f - .11f * k, .72f, 11, k % 2 ? SHOPRED : FOAMY);
        taper(r->x, 3.6f, r->z, .75f, .75f, .1f, 11, TIMBER);
    }
    limb((V){-3, 0, .3f}, (V){-3, 1.5f, .3f}, .08f, .06f, 6, TIMBER); // The sign
    box3(-3, .9f, .22f, .8f, .55f, .04f, SHOPCREAM);
    box3(-3, 1.22f, .17f, .62f, .14f, .02f, SHOPRED);
    for (int k = 0; k < 3; k++)
        box3(-3, .98f + .07f * k, .17f, .5f, .025f, .015f, INKY);
    taper(0, .012f, 11, 4.3f, 4.3f, .03f, 24, WETSTONE); // The plughole of the sea
    taper(0, .042f, 11, 3.5f, 3.5f, .02f, 24, 0xc4d4dc);
    for (int k = 0; k < 6; k++)
        limb((V){4 * sinf(k * PI / 3), .07f, 11 + 4 * cosf(k * PI / 3)}, (V){4.02f * sinf(k * PI / 3), .13f, 11 + 4.02f * cosf(k * PI / 3)}, .16f, .1f, 7, 0x5f7484);
    { // Everything that anybody's ever dropped down it
        const Site *s = sites + PLUG_CHEST;
        box3(s->x, 0, s->z + .7f, .6f, .42f, .4f, TIMBER);
        limb((V){s->x - .6f, .42f, s->z + .7f}, (V){s->x + .6f, .42f, s->z + .7f}, .38f, .38f, 9, 0xa87752);
        box3(s->x, .3f, s->z + .28f, .1f, .2f, .04f, 0xf4c04a);
    }
}
static void kelp(const Game *g, int i, float t) {
    float x = kelpBeds[i].x, z = kelpBeds[i].z, up = g->sea.kelp[i] ? clamp((SHEET_DOWN - g->sea.kelp[i]) / 14.f, 0, 1) * clamp(g->sea.kelp[i] / 60.f, 0, 1) : 0;
    for (int k = 0; k < 9; k++) {
        float a = k * 2.4f, r = .25f + .16f * k * (1 + up), h = (k % 3 ? .8f : 1.05f) + 1.9f * up;
        V m = {x + r * sinf(a), 0, z + r * cosf(a)};
        for (int j = 0; j < 4; j++) {
            float u = j / 4.f, v = (j + 1) / 4.f, wa = .18f * u * sinf(t * 1.4f + k + u * 3), wb = .18f * v * sinf(t * 1.4f + k + v * 3);
            limb((V){m.x + wa, h * u, m.z}, (V){m.x + wb, h * v, m.z}, .1f - .015f * j, .085f - .02f * j, 5, j % 2 ? KELPLIT : KELPDARK);
        }
    }
    limb((V){x, .5f, z - .6f}, (V){x, .8f, z - .75f}, .05f, .05f, 5, SHOPRED); // The bit you pull
    glowPool(HIGH_TIDE, x, z, KELP_REACH * (.5f + .5f * up), up > 0 ? 150 : 70, up > 0 ? 0xa8ffb8 : 0x8fe0a0);
}
// Settled is a pose as well. It's the same fish, breathing out.
static void plugFish(const Enemy *e, V pos, float face, float calm, float t) {
    float w = windUp(e), hic = calm > 0 ? 0 : e->pulse && e->wind ? w : .12f * fmaxf(0, sinf(t * 2.1f) * 8 - 7), puff = 1 + .16f * w + (e->drive ? .1f : 0) + .14f * hic - .05f * calm + .02f * sinf(t * 1.7f);
    if (e->state == RECOVER && e->wait && calm == 0)
        puff *= .84f;
    float hop = e->drive ? .5f * fabsf(sinf(e->walk * 1.3f)) : .16f * hic;
    Stand q = {{pos.x, pos.y + hop, pos.z}, sinf(face), cosf(face), 1.25f, 1};
    Color gold = e->flash ? 0xffffff : e->chill ? blend(PUFFGOLD, ICEBLUE, .55f) : PUFFGOLD, belly = e->flash ? 0xffffff : PUFFBELLY;
    part(&q, (V){0, .02f, 0}, (V){0, .55f, 0}, .75f * puff, 1.14f * puff, 14, belly);
    part(&q, (V){0, .55f, 0}, (V){0, 1.15f, 0}, 1.14f * puff, 1.16f * puff, 14, blend(gold, belly, .35f));
    part(&q, (V){0, 1.15f, 0}, (V){0, 1.8f, 0}, 1.16f * puff, .74f * puff, 14, gold);
    part(&q, (V){0, 1.8f, 0}, (V){0, 2.08f, 0}, .74f * puff, .1f, 14, shade(gold, 1.07f));
    for (int k = 0; k < 22; k++) { // Spikes. They're quite soft, it turns out
        float a = k * 2.4f, y = .75f + 1.05f * (k / 22.f), r = (y < 1.2f ? 1.13f : 1.13f - .55f * (y - 1.2f)) * puff, out = (.16f + .2f * (w + hic)) * (1 - .5f * calm);
        if (cosf(a) > .72f)
            continue;
        part(&q, (V){r * sinf(a), y, r * cosf(a)}, (V){(r + out) * sinf(a), y + .1f, (r + out) * cosf(a)}, .07f, .012f, 5, shade(gold, .78f));
    }
    for (int s = -1; s <= 1; s += 2) {
        float flap = .25f * sinf(t * (e->drive ? 18 : 4) + s);
        part(&q, (V){1.1f * s * puff, .95f, 0}, (V){1.6f * s * puff, 1 + flap, -.15f}, .1f, .26f, 7, CORAL);
        part(&q, (V){.4f * s, 1.42f, .92f * puff}, (V){.4f * s, 1.44f, 1.02f * puff}, .27f, .25f, 11, 0xffffff);
        if (calm > .5f && sinf(t * .9f) > .9f)
            part(&q, (V){.26f * s, 1.42f, 1.05f * puff}, (V){.54f * s, 1.42f, 1.05f * puff}, .035f, .035f, 4, INKY);
        else
            part(&q, (V){.38f * s, 1.42f, 1.0f * puff}, (V){.38f * s, 1.42f, 1.06f * puff}, .13f, .12f, 9, INKY);
        if (calm < .5f) // Two very cross eyebrows
            part(&q, (V){.16f * s, 1.62f, 1.0f * puff}, (V){.62f * s, 1.78f, .92f * puff}, .05f, .04f, 5, shade(gold, .55f));
        else
            ball(in(&q, .66f * s, 1.14f, 1.0f * puff), .13f, CORALPINK);
    }
    float mouth = .13f + .16f * hic + .1f * w;
    part(&q, (V){0, 1.03f, 1.08f * puff}, (V){0, 1.03f, 1.2f * puff}, mouth + .05f, mouth + .02f, 10, CORAL);
    part(&q, (V){0, 1.03f, 1.18f * puff}, (V){0, 1.03f, 1.22f * puff}, mouth, mouth * .9f, 10, INKY);
    part(&q, (V){0, 1.1f, -1.1f * puff}, (V){.3f * sinf(t * 3), 1.2f, -1.7f * puff}, .16f, .42f, 7, CORAL);
    if (e->stun) // Kelp, everywhere
        for (int i = 0; i < 7; i++) {
            float a = i * .9f + t * .4f, r = 1.25f * puff;
            part(&q, (V){r * sinf(a), .5f + .2f * i, r * cosf(a)}, (V){r * sinf(a + .8f), .62f + .2f * i, r * cosf(a + .8f)}, .08f, .08f, 5, i % 2 ? KELPLIT : KELPDARK);
        }
}
static void splot(const Enemy *e, V pos, float t) {
    float w = windUp(e), hop = e->wind ? 0 : fabsf(sinf(e->walk * 2 + t * .9f)) * .12f, flat = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, h = (1 + .5f * w) * (1 - .92f * flat), r = (1 - .15f * w) * (1 + .5f * flat) * fminf(1, 3 * (1 - flat)); // It soaks away
    if (e->fading == 1)
        return;
    Stand q = {{pos.x, pos.y + hop * (1 - flat), pos.z}, sinf(e->yaw), cosf(e->yaw), 1, 1};
    Color c = e->flash ? 0xffffff : e->chill ? ICEBLUE : 0x58b8dc;
    int first = nv;
    part(&q, (V){0, .02f, 0}, (V){0, .3f * h, 0}, .5f * r, .47f * r, 12, c);
    part(&q, (V){0, .3f * h, 0}, (V){0, .62f * h, 0}, .47f * r, .24f * r, 12, blend(c, FOAMY, .2f));
    part(&q, (V){0, .62f * h, 0}, (V){.05f * sinf(t * 4), .95f * h, 0}, .24f * r, .02f, 10, blend(c, FOAMY, .35f));
    aglow(first);
    for (int s = -1; s <= 1 && flat < .6f; s += 2) {
        ball(in(&q, .16f * s, .42f * h, .4f * r), .085f, 0xffffff);
        ball(in(&q, .15f * s, .41f * h, .46f * r), .045f, INKY);
        part(&q, (V){.07f * s, .5f * h, .46f * r}, (V){.25f * s, .59f * h, .4f * r}, .024f, .02f, 4, SEADEEP);
    }
}
void seaBody(const Enemy *e, int kind, V pos, float t) {
    if (kind == SPLOT) {
        splot(e, pos, t);
        return;
    }
    const Encounter *home = encounters + PLUG_FOE;
    float u = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, face = e->yaw;
    if (u > 0) {
        u = u * u * (3 - 2 * u);
        pos.x += (home->x - pos.x) * u, pos.z += (home->z - pos.z) * u;
        face += remainderf(PI - face, 2 * PI) * u;
    }
    plugFish(e, pos, face, u, t);
}
void tideScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    column(HIGH_TIDE, 0, -21.1f, t, .05f, 7);
    for (int i = 0; i < JELLIES; i++) {
        static const Color tint[] = {0xf3a8dc, 0xa8c8ff, 0xffd08a, 0xb8f0c8, 0xd8b0ff};
        float d = dist(p->x - jellies[i].x, p->z - jellies[i].z), squash = d < 1.2f && g->sea.bounce && g->vy > 4 ? clamp((g->vy - 4) / 6, 0, 1) : 0;
        jellyfish((V){jellies[i].x, .34f + .04f * sinf(t * 1.4f + i), jellies[i].z}, 1.15f, t, i, squash, tint[i]);
        contact(HIGH_TIDE, jellies[i].x, jellies[i].z, .7f, .7f, 90);
    }
    { // It's never gone out
        const SeaRock *r = reefRocks + REEF_ROCKS - 1;
        if (p->wave & FOUND_SIXTH) {
            taper(r->x, 3.7f, r->z, .2f, .24f, .4f, 9, 0xcfeaf2);
            int first = nv;
            taper(r->x, 3.95f, r->z, .06f, .01f, .24f + .03f * sinf(t * 9), 6, 0xffd06a);
            aglow(first);
        } else {
            fifthStar((V){r->x, 4.35f + .05f * sinf(t * 2), r->z}, .5f, atan2f(eye.x - r->x, eye.z - r->z), .1f * sinf(t * 2), 1, t);
            glowPool(HIGH_TIDE, r->x - .8f, r->z + .8f, 4.2f + .3f * sinf(t * 2), 160, 0xffe9a0);
        }
        taper(r->x, 5, r->z, .85f, .05f, .5f, 11, SHOPRED);
        for (int k = 0; k < 4; k++)
            limb((V){r->x + .66f * sinf(k * PI / 2 + .8f), 3.7f, r->z + .66f * cosf(k * PI / 2 + .8f)}, (V){r->x + .66f * sinf(k * PI / 2 + .8f), 5, r->z + .66f * cosf(k * PI / 2 + .8f)}, .035f, .035f, 4, TIMBER);
    }
    for (int i = 0; i < KELP_BEDS; i++)
        kelp(g, i, t);
    if (plugSettled(p) && !g->enemy[PLUG_FOE].fading) {
        const Enemy still = {.yaw = PI};
        plugFish(&still, (V){encounters[PLUG_FOE].x, 0, encounters[PLUG_FOE].z}, PI, 1, t);
        contact(HIGH_TIDE, encounters[PLUG_FOE].x, encounters[PLUG_FOE].z, 1.5f, 1.4f, 150);
        stats.actors++;
    }
    int first = nv;
    for (int i = 0; i < 24; i++) { // Bubbles. They go down, here
        float u = fmodf(drop(i) + t * (.06f + .05f * drop(i + 30)), 1), x = p->x - 9 + 18 * drop(i + 60) + .3f * sinf(t + i), z = p->z - 4 + 15 * drop(i + 90);
        ball((V){x, 6 * (1 - u), z}, .035f + .04f * drop(i + 3), FOAMY);
    }
    for (int i = 0; i < 9; i++) { // Light, wobbling about on the bottom
        float x = p->x - 7 + 14 * drop(i + 300) + .5f * sinf(t * .5f + i), z = p->z - 3 + 13 * drop(i + 320), r = .55f + .3f * sinf(t * .8f + i * 2);
        if (fabsf(x) < REEF_WIDE - 2 && fabsf(z) < REEF_DEEP - 2)
            glowPool(HIGH_TIDE, x, z, 1.2f + r, 60, 0xe9fbff);
    }
    for (int k = 0; k < 9; k++) { // A shoal, minding its own business
        float a = t * .35f + k * .16f, r = 8.5f + .5f * sinf(k * 2.f), x = r * sinf(a), z = -8 + .6f * r * cosf(a), y = 3 + .3f * sinf(t + k), fx = cosf(a), fz = -.6f * sinf(a);
        limb((V){x - .2f * fx, y, z - .2f * fz}, (V){x + .2f * fx, y, z + .2f * fz}, .03f, .09f, 6, k % 2 ? 0xffb45c : CORALPINK);
    }
    aglow(first);
}
bool seaCamera(const Game *g) {
    if (g->page != TALK || potFlying(g))
        return false;
    static const struct {
        int site;
        float x, z, high;
    } close[] = {{DABBLE, -6.7f, 3.1f, 1.55f}, {TIDDLE, 2.4f, -4.2f, 1.15f}, {MRS_SPOUT, 6.9f, 3.4f, 1.55f}, {BILGE, -2.8f, 11, 1.55f}, {PLUG_FRIEND, 0, 11, 2}};
    for (int k = 0; k < COUNT(close); k++) {
        if (g->dialog != close[k].site)
            continue;
        float x0 = close[k].x, z0 = close[k].z, r = close[k].site == PLUG_FRIEND ? 5 : 2.1f, viewing = atan2f(x0 - g->p.x, z0 - g->p.z);
        for (int i = 0; i < 6; i++) {
            float a = viewing + (i % 2 ? -1 : 1) * (.5f + .3f * (i / 2)), x = x0 - r * sinf(a), z = z0 - r * cosf(a);
            if ((g->p.area == DRIP_END ? dripSolid : reefSolid)(x, z, .25f, 1) && i < 5)
                continue;
            eye = (V){x, close[k].high, z};
            yaw = a;
            pitch = .28f;
            return true;
        }
    }
    return false;
}
void potChoicePanel(const Game *g) {
    int area[POT_PLACES], n = potPlaces(&g->p, area);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        int height=84+64*n, top=(480-height)/2;
        rect(0,0,640,480,INK,95);
        panel(78,top,484,height);
        label(100,top+22,1,GOLD,"Where to?");
        touchButton(424,top+9,122,60,"Cancel",B);
        for (int i=0;i<n;++i) {
            int y=top+74+64*i;
            bool on=i==g->row%n;
            int shape=area[i]==STARLESS ? I_HOME : area[i]==DRIP_END ? I_BLOOM :
                      area[i]==DAWDLE ? I_BELL : area[i]==TOPSY ? I_SPARK : area[i]==UM ? I_BOOK : I_PAW;
            touchBox(94,y,452,60,10,on?SELECTED:0x253852,250);
            icon(110,y+14,32,shape,on?GOLD:TEAL);
            drawText(158,y+18,0,on?GOLD:CREAM,potPlaceName(area[i]),344);
            icon(503,y+18,24,I_COMPASS,on?GOLD:MUTED);
            touchRegion(94,y,452,60,i,A,0);
            touchName(potPlaceName(area[i]));
        }
        return;
    }
#endif
    int top = 226 - 22 * n;
    panel(170, top, 300, 78 + 44 * n);
    label(-320, top + 14, 1, GOLD, "Where to?");
    touchButton(267,top+72+44*n,106,44,"Cancel",B);
    for (int i = 0; i < n; i++) {
        touchRegion(186, top+48+44*i,268,43,i,A,0);
        touchName(potPlaceName(area[i]));
        bool on = i == g->row % n;
        if (on)
            rect(186, top + 50 + 44 * i, 268, 38, 0x4a3f78, 235);
        icon(196, top + 57 + 44 * i, 24, area[i] == STARLESS ? I_HOME : area[i] == DRIP_END ? I_BLOOM : area[i] == DAWDLE ? I_BELL : area[i] == TOPSY ? I_SPARK : area[i] == UM ? I_BOOK : I_PAW, on ? GOLD : MUTED);
        label(232, top + 60 + 44 * i, 0, on ? CREAM : MUTED, "%s", potPlaceName(area[i]));
    }
}
