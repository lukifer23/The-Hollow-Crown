#include <stdlib.h>
#include "dungeon.h"
#include "thicket.h"
#ifdef DF_IOS_PORT
#include "DFOutcrops.h"
#include "DFHollows.h"
#include "DFHarrow.h"
#include "DFSpout.h"
#include "DFJoinery.h"
#endif

// The four hollows in Dot's second book, and what's making the fuss in each.
enum { IRONDARK = 0x3d4250, IRONLIT = 0x7c8798, RUST = 0xb0633f, OAK = 0x9a6a42, OAKDIM = 0x6f4a34, STRAWGOLD = 0xe3bd5c, STRAWDIM = 0xc0913c,
       WATER = 0x5fb4d6, WATERLIT = 0xc4ecf6, STONE = 0x8b93a2, STONELIT = 0xaab3bf, SNOW = 0xeaf2fa, SNOWDIM = 0xbfd0e6, REDSIGN = 0xc4473a, SIGNCREAM = 0xffe3a3 };
static const Color scarves[] = {0xd8483f, 0xe9b23c, 0x3f8f8a, 0xf0e4d0, 0x7a62a6, 0xe07a96, 0x4f86c0};

static float speckle(int i) {
    return fmodf(fabsf(sinf(i * 12.9898f + 4.1f)) * 4375.85f, 1);
}
static Color lit(const Enemy *e, Color c) {
    return e->flash ? 0xffffff : e->chill ? blend(c, ICEBLUE, .55f) : c;
}

// ---- What they look like. Asleep is a pose as well, and goes from 0 to 1.
static void harrow(const Enemy *e, V pos, float yaw, float asleep, float t) {
#ifdef DF_IOS_PORT
    dfHarrowDraw(NULL,e,pos,yaw,asleep,t);
#else
    float w = windUp(e), rush = e->drive ? 1 : 0;
    bool stuck = e->stun, stamp = e->pulse && e->wind;
    float rear = stamp ? .34f * w : 0, shake = e->wind && !stamp ? .03f * sinf(t * 34) : 0;
    Stand q = {{pos.x + shake, pos.y + (rush ? .04f * fabsf(sinf(e->walk * 2)) : 0), pos.z}, sinf(yaw), cosf(yaw), 1.18f, 1};
    Color oak = lit(e, OAK), dim = lit(e, OAKDIM), iron = lit(e, IRONLIT), dark = lit(e, IRONDARK), rust = lit(e, RUST);
#define H(X, Y, Z) (V){X, (Y) + rear * ((Z) + .8f) * .7f, Z}
    part(&q, H(0, .62f, .95f), H(0, .78f, -.8f), .11f, .1f, 6, oak); // The beam
    for (int k = -1; k <= 1; k += 2) {
        part(&q, H(.06f * k, .74f, -.6f), H(.36f * k, 1.24f, -1.25f), .05f, .042f, 5, dim);
        part(&q, H(.36f * k, 1.24f, -1.25f), H(.38f * k, 1.27f, -1.42f), .05f, .05f, 5, rust);
        float roll = e->walk * 1.6f; // Wheels
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4 + roll, b = a + PI / 4;
            part(&q, H(.52f * k, .34f + .32f * sinf(a), -.28f + .32f * cosf(a)), H(.52f * k, .34f + .32f * sinf(b), -.28f + .32f * cosf(b)), .045f, .045f, 4, dark);
            if (!(i & 1))
                part(&q, H(.52f * k, .34f, -.28f), H(.52f * k, .34f + .3f * sinf(a), -.28f + .3f * cosf(a)), .025f, .025f, 3, oak);
        }
    }
    part(&q, H(-.54f, .34f, -.28f), H(.54f, .34f, -.28f), .05f, .05f, 5, dark);
    part(&q, H(-.72f, .5f, .62f), H(.72f, .5f, .62f), .08f, .08f, 6, oak); // The rake of teeth
    for (int k = -2; k <= 2; k++) {
        float u = .32f * k, low = asleep > .5f ? .16f : .1f;
        part(&q, H(u, .52f, .64f), H(u, .24f, .92f), .075f, .06f, 5, iron);
        part(&q, H(u, .24f, .92f), H(u, low, 1.18f), .06f, .012f, 5, iron);
    }
    // A hat. It was on a scarecrow before.
    float tip = asleep * .35f;
    part(&q, H(0, .94f - tip * .3f, .36f + tip), H(0, .98f - tip * .3f, .36f + tip), .42f, .4f, 10, lit(e, STRAWGOLD));
    part(&q, H(0, .98f - tip * .3f, .36f + tip), H(0, 1.24f - tip * .3f, .32f + tip), .24f, .17f, 9, lit(e, STRAWGOLD));
    part(&q, H(0, .99f - tip * .3f, .36f + tip), H(0, 1.05f - tip * .3f, .35f + tip), .25f, .24f, 9, lit(e, 0xd8553f));
    if (asleep < .5f) {
        for (int k = -1; k <= 1; k += 2) { // Two lanterns for eyes
            part(&q, H(.17f * k, .7f, .8f), H(.17f * k, .86f, .82f), .1f, .09f, 6, dark);
            int first = nv;
            part(&q, H(.17f * k, .73f, .885f), H(.17f * k, .83f + .02f * w, .895f), .055f, .05f, 5, stuck ? 0x9fd6e0 : w > 0 ? 0xff8a3c : LAMPGOLD);
            aglow(first);
            part(&q, H(.06f * k, .87f, .9f), H(.29f * k, .93f, .86f), .03f, .026f, 4, dark);
        }
        if (stuck) // Hay everywhere
            for (int i = 0; i < 6; i++) {
                float a = i * 1.05f + t * 2;
                part(&q, (V){.6f * sinf(a), 1.35f + .1f * sinf(t * 5 + i), .4f + .5f * cosf(a)}, (V){.6f * sinf(a) + .16f, 1.45f + .1f * sinf(t * 5 + i), .4f + .5f * cosf(a)}, .02f, .02f, 3, STRAWGOLD);
            }
    } else // Daisies. They didn't waste any time.
        for (int i = 0; i < 7; i++) {
            float a = i * 2.4f, r = .5f + .5f * speckle(i);
            V f = {r * sinf(a), .16f + .1f * speckle(i + 4), .2f + r * cosf(a)};
            part(&q, (V){f.x, 0, f.z}, f, .015f, .015f, 3, 0x5a8a4e);
            part(&q, f, (V){f.x, f.y + .025f, f.z}, .085f, .08f, 7, 0xfffaf0);
            part(&q, (V){f.x, f.y + .025f, f.z}, (V){f.x, f.y + .05f, f.z}, .035f, .02f, 5, 0xffc64a);
        }
#undef H
#endif
}
static void spout(const Enemy *e, V pos, float yaw, float asleep, float t) {
#ifdef DF_IOS_PORT
    dfSpoutDraw(NULL,e,pos,yaw,asleep,t);
#else
    float w = windUp(e);
    bool dry = e->stun || asleep > .5f, cold = e->chill;
    float hop = dry || cold ? 0 : .26f * fabsf(sinf(e->walk)), lean = e->stun ? .1f * sinf(t * 5) : 0;
    float pump = dry ? -.5f : e->wind ? -.6f + 1.3f * w : .25f * sinf(t * 2.2f);
    Stand q = {{pos.x + lean * .3f, pos.y + hop, pos.z}, sinf(yaw), cosf(yaw), 1.24f, 1 - .08f * w};
    Color green = lit(e, 0x3f7f78), pale = lit(e, 0x6fb0a4), brass = lit(e, 0xd9a84c), dark = lit(e, IRONDARK);
    part(&q, (V){0, 0, 0}, (V){0, .12f, 0}, .42f, .36f, 10, dark); // One foot
    part(&q, (V){0, .12f, 0}, (V){lean, 1.25f, 0}, .2f, .17f, 9, green);
    part(&q, (V){0, .36f, 0}, (V){0, .46f, 0}, .25f, .25f, 9, pale);
    part(&q, (V){lean, 1.25f, 0}, (V){lean, 1.62f, 0}, .27f, .3f, 10, green);
    part(&q, (V){lean, 1.62f, 0}, (V){lean, 1.7f, 0}, .34f, .34f, 10, brass);
    part(&q, (V){lean, 1.7f, 0}, (V){lean, 1.98f, 0}, .27f, .05f, 9, pale);
    part(&q, (V){lean, 1.98f, 0}, (V){lean, 2.08f, 0}, .075f, .05f, 6, brass);
    part(&q, (V){lean, 1.34f, .2f}, (V){lean, 1.3f, .62f}, .12f, .1f, 7, green); // The nose
    part(&q, (V){lean, 1.32f, .6f}, (V){lean, 1.1f, .72f}, .11f, .13f, 7, green);
    part(&q, (V){lean, 1.12f, .71f}, (V){lean, 1.07f, .74f}, .15f, .15f, 7, brass);
    part(&q, (V){lean, 1.66f, -.2f}, (V){lean, 1.66f + .5f * pump, -.62f}, .055f, .05f, 5, dark); // The handle
    part(&q, (V){lean, 1.66f + .5f * pump, -.62f}, (V){lean, 1.1f + .9f * pump, -.95f}, .05f, .045f, 5, dark);
    part(&q, (V){lean - .1f, 1.1f + .9f * pump, -.95f}, (V){lean + .1f, 1.1f + .9f * pump, -.95f}, .055f, .055f, 5, brass);
    for (int k = -1; k <= 1; k += 2) {
        if (asleep > .5f)
            part(&q, (V){lean + .07f * k, 1.5f, .27f}, (V){lean + .2f * k, 1.48f, .23f}, .02f, .02f, 4, dark);
        else {
            part(&q, (V){lean + .13f * k, 1.44f, .24f}, (V){lean + .13f * k, 1.57f, .26f}, .075f, .07f, 6, 0xfff6e0);
            part(&q, (V){lean + .125f * k, 1.47f, .3f}, (V){lean + .125f * k, 1.54f, .31f}, .034f, .034f, 5, 0x26304a);
        }
    }
    if (dry)
        return;
    int first = nv;
    for (int i = 0; i < 9; i++) { // A skirt of water, always going round
        float a = i * 2 * PI / 9 + (cold ? 0 : t * 1.7f), b = a + .5f, r = .5f + .05f * sinf(t * 4 + i) + .16f * w, y = .16f + .3f * (i % 3) - hop / 1.3f;
        part(&q, (V){r * sinf(a), y + .1f, r * cosf(a)}, (V){r * sinf(b), y + .16f, r * cosf(b)}, .11f, .05f, 5, cold ? ICEWHITE : i % 2 ? WATER : WATERLIT);
    }
    for (int i = 0; i < 4; i++) { // A drip
        float u = fmodf(t * 1.1f + i * .25f, 1);
        if (!cold)
            part(&q, (V){0, 1.04f - .95f * u * u, .74f + .05f * i * w}, (V){0, 1.12f - .95f * u * u, .74f + .05f * i * w}, .045f, .012f, 4, WATERLIT);
    }
    aglow(first);
#endif
}
static void scarf(const Stand *q, float a, float y, float r, float t, int i, Color c) {
    V last = {r * sinf(a), y, r * cosf(a)};
    for (int k = 1; k <= 5; k++) {
        float b = a + .46f * k, s = r * (1 + .05f * k);
        V next = {s * sinf(b), fmaxf(y + .07f * sinf(t * 5 + k * .9f + i) - .012f * k * k, .17f), s * cosf(b)}; // The end trails along the floor, and not through it
        part(q, last, next, .125f, k == 5 ? .16f : .125f, 5, k == 4 ? blend(c, 0xffffff, .55f) : c);
        last = next;
    }
}
static void draught(const Enemy *e, V pos, float yaw, float asleep, float t) {
    float w = windUp(e);
    Stand q = {{pos.x, pos.y, pos.z}, sinf(yaw), cosf(yaw), 1.2f, 1};
    if (e->stun || asleep > .5f) { // A heap, with a small cold breath coming out of the top
        for (int i = 0; i < 7; i++) {
            float a = i * 2.4f, r = .16f + .05f * i, y = .5f - .065f * i;
            for (int k = 0; k < 3; k++)
                part(&q, (V){r * sinf(a + k * .7f), y, r * cosf(a + k * .7f)}, (V){r * sinf(a + k * .7f + .7f), y + .02f, r * cosf(a + k * .7f + .7f)}, .12f, .12f, 5, lit(e, scarves[i]));
        }
        int first = nv;
        for (int i = 0; i < 3; i++) {
            float u = fmodf(t * .3f + i / 3.f, 1);
            part(&q, (V){.12f * sinf(t + i * 2), .62f + .6f * u, 0}, (V){.12f * sinf(t + i * 2) + .05f, .7f + .6f * u, 0}, .06f * (1 - u), .02f * (1 - u), 4, 0xe4f4ff);
        }
        aglow(first);
        return;
    }
    // Nobody. You can tell where they are from what they've got on.
    float tight = e->pulse && e->wind ? 1 - .35f * w : 1, swell = e->wind && !e->pulse && !e->move ? 1 + .3f * w : 1;
    for (int i = 0; i < 7; i++) {
        float u = i / 6.f, r = (.24f + .46f * sinf(PI * (.12f + .8f * u))) * tight * swell;
        scarf(&q, t * (1.5f + .16f * i) + i * 2.1f, .34f + 1.5f * u + .06f * sinf(t * 1.9f + i), r, t, i, lit(e, scarves[i]));
    }
    int first = nv;
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){.15f * k, 1.62f, .42f}, (V){.15f * k, 1.74f + .03f * w, .43f}, .055f, .04f, 5, 0xf2fbff);
    for (int i = 0; i < 6; i++) { // A leaf or two that got caught up in it
        float a = -t * 2.6f + i * 1.05f;
        part(&q, (V){.78f * sinf(a), .3f + .28f * i, .78f * cosf(a)}, (V){.78f * sinf(a + .16f), .34f + .28f * i, .78f * cosf(a + .16f)}, .035f, .012f, 4, i % 2 ? 0xe4f4ff : 0xf0c86a);
    }
    aglow(first);
    if (e->wind && !e->pulse && !e->move) // A long breath in
        part(&q, (V){0, 1.36f, .42f}, (V){0, 1.36f, .5f}, .07f + .1f * w, .09f + .12f * w, 7, 0x5a6c92);
}
// The strings are the scene's business. It knows which ones are quiet.
static V neck(float u) { // Along the top, from the pillar to the shoulder
    return (V){-.78f + 1.5f * u, 2.6f - .5f * u + .22f * sinf(u * PI * 2), 0};
}
static V belly(float u) {
    return (V){-.62f + 1.3f * u, .34f + 1.36f * u, 0};
}
static void harp(const Enemy *e, V pos, float yaw, float asleep, float t) {
    float w = windUp(e), rock = e->stun ? .05f * sinf(t * 7) : e->wind ? .025f * sinf(t * 30) * w : 0;
    Stand q = {{pos.x, pos.y, pos.z}, sinf(yaw), cosf(yaw), 1.16f, 1};
    Color gold = lit(e, 0xe0ab4a), dim = lit(e, 0xa9763a), bark = lit(e, BARK), leaf = lit(e, LEAFLIT);
#define S(P) (V){(P).x + rock * (P).y, (P).y, (P).z}
    part(&q, (V){0, 0, 0}, (V){0, .2f, 0}, .86f, .6f, 10, bark);
    part(&q, S(((V){-.78f, .16f, 0})), S(((V){-.84f, 1.4f, 0})), .12f, .09f, 8, gold);
    part(&q, S(((V){-.84f, 1.4f, 0})), S(neck(0)), .09f, .12f, 8, gold);
    part(&q, S(((V){-.78f, .2f, 0})), S(belly(1)), .2f, .11f, 8, dim);
    for (int i = 0; i < 6; i++)
        part(&q, S(neck(i / 6.f)), S(neck((i + 1) / 6.f)), .1f, .1f, 7, gold);
    part(&q, S(neck(1)), S(belly(1)), .1f, .11f, 7, gold);
    part(&q, S(neck(0)), S(((V){-.98f, 2.78f, 0})), .12f, .05f, 7, gold); // A scroll
    for (int i = 0; i < 7; i++) { // Roots over everything
        float a = i * .9f + .3f, r = .82f + .3f * speckle(i);
        part(&q, (V){.3f * sinf(a), .3f, .3f * cosf(a)}, (V){r * sinf(a), .02f, r * cosf(a)}, .1f, .035f, 5, bark);
        float y = .3f + .3f * i;
        part(&q, S(((V){-.84f + .13f * sinf(i * 1.9f), y, .13f * cosf(i * 1.9f)})), S(((V){-.84f + .13f * sinf(i * 1.9f + 1.5f), y + .28f, .13f * cosf(i * 1.9f + 1.5f)})), .035f, .03f, 4, i % 3 ? bark : leaf);
    }
    for (int k = -1; k <= 1; k += 2) { // A face, on the thick end. It's concentrating.
        V at = {-.2f + .13f * k, .62f, .24f};
        if (asleep > .5f || e->stun)
            part(&q, S(((V){at.x - .06f, at.y, at.z})), S(((V){at.x + .06f, at.y + .01f, at.z})), .018f, .018f, 4, IRONDARK);
        else
            part(&q, S(((V){at.x, at.y - .05f, at.z})), S(((V){at.x, at.y + .05f, at.z})), .045f, .04f, 5, IRONDARK);
    }
    if (asleep > .5f)
        for (int i = 0; i < 5; i++) { // Something's flowering up the side
            V f = S(((V){-.84f + .15f * sinf(i * 2.f), .5f + .45f * i, .15f}));
            part(&q, f, (V){f.x, f.y + .03f, f.z + .05f}, .09f, .05f, 6, i % 2 ? ROSE : 0xffd9c0);
        }
#undef S
}
static void harpStrings(const Game *g, V pos, float yaw, bool asleep, float t) {
    const Enemy *e = g->enemy + HOLLOW_FOES + TANGLE_HARP;
    Stand q = {pos, sinf(yaw), cosf(yaw), 1.16f, 1};
    bool tangled = !asleep && e->stun;
    int first = nv, quiet = asleep ? 0 : g->hollow.quiet * 3;
    float w = windUp(e);
    if (tangled)
        for (int i = 0; i < 18; i++) {
            float a = i * 2.3f, b = a + 1.9f;
            part(&q, (V){-.05f + .42f * sinf(a), 1.25f + .36f * cosf(a * 1.3f), .14f + .1f * sinf(i)}, (V){-.05f + .42f * sinf(b), 1.25f + .36f * cosf(b * 1.3f), .14f + .1f * sinf(i + 1)}, .02f, .02f, 3, i % 3 ? 0xffe6a0 : 0x9be0e8);
        }
    else
        for (int i = 0; i < 9; i++) {
            float u = (i + .7f) / 9.6f, hum = asleep ? .006f : (.012f + .05f * w) * sinf(t * (22 + 3 * i));
            V a = neck(u), b = belly(u);
            bool slack = i < quiet;
            V m = {(a.x + b.x) * .5f + (slack ? .16f : hum), (a.y + b.y) * .5f - (slack ? .2f : 0), slack ? .12f : hum};
            Color c = slack ? 0x8a7a68 : w > .2f ? 0xffd0a0 : i % 3 ? 0xffeeb8 : 0x9be0e8;
            part(&q, a, m, .014f, .014f, 3, c);
            part(&q, m, b, .014f, .014f, 3, c);
        }
    aglow(first);
}
static void nuisance(int k, const Enemy *e, V pos, float yaw, float asleep, float t) {
    (k == OLD_HARROW ? harrow : k == THE_SPOUT ? spout : k == THE_DRAUGHT ? draught : harp)(e, pos, yaw, asleep, t);
}
// Settled, it goes back to the middle by itself and stays there.
void hollowBody(const Enemy *e, int kind, V pos, float t) {
    int k = kind - HARROW;
    const Encounter *home = encounters + HOLLOW_FOES + k;
    float u = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, yaw = e->yaw;
    if (u > 0) {
        u = u * u * (3 - 2 * u);
        pos.x += (home->x - pos.x) * u, pos.z += (home->z - pos.z) * u;
        float turn = remainderf(PI - yaw, 2 * PI);
        yaw += turn * u;
    }
    nuisance(k, e, pos, yaw, u, t);
}

// ---- The rooms
static Color hollowEarth(int k, float x, float z) {
    float n = .5f + .3f * sinf(x * .9f + z * .5f) + .2f * sinf(z * 1.3f - x * .4f), path = clamp(1.8f - fabsf(x - .5f * sinf(z * .4f)), 0, 1) * clamp((-4 - z) * .4f, 0, 1);
    float ring = clamp((9.4f - dist(x, z - 4)) * .6f, 0, 1);
    if (k == OLD_HARROW)
        return blend(blend(0x6f8f4a, 0x93a850, n), blend(0x7d5a40, 0x9a7350, .5f + .5f * sinf(x * 3.14159f)), fmaxf(path * .8f, ring));
    if (k == THE_SPOUT)
        return blend(blend(0x47765a, 0x5f9266, n), blend(0x8f989f, 0xb0b8ba, n), fmaxf(path * .9f, ring * .95f));
    if (k == THE_DRAUGHT)
        return blend(blend(SNOW, SNOWDIM, n), 0xa9b6cc, fmaxf(path * .7f, ring * .45f));
    return blend(blend(0x2f5a4c, 0x3f7358, n), blend(0x5b4a5e, 0x7a6272, n), fmaxf(path * .8f, ring * .8f));
}
static void toadstool(float x, float y, float z, float size, float lean, Color cap) {
    V top = {x + lean, y + size, z};
    limb((V){x, y, z}, top, .2f * size, .13f * size, 7, 0xeadcc4);
    limb((V){top.x - lean * .1f, top.y - .06f * size, z}, (V){top.x + lean * .12f, top.y + .16f * size, z}, .62f * size, .5f * size, 10, cap);
    limb((V){top.x + lean * .12f, top.y + .16f * size, z}, (V){top.x + lean * .3f, top.y + .42f * size, z}, .5f * size, .1f * size, 10, cap);
}
static void rim(int k, float x, float z, float r, float h, int i) {
#ifdef DF_IOS_PORT
    if (k==OLD_HARROW) {
        dfFieldHedge(x,z,r,h,i);
        return;
    }
    if (k==THE_DRAUGHT || k==THE_SPOUT) {
        dfCrag(x,z,r,h,i,k==THE_DRAUGHT);
        return;
    }
#endif
    if (k == OLD_HARROW) { // Hedge, with an elm behind it here and there
        taper(x, -.1f, z, r, r * .9f, h * .5f, 7, shade(LEAFGREEN, 1 + .2f * speckle(i)));
        taper(x, h * .5f - .1f, z, r * .9f, r * .35f, h * .3f, 7, shade(LEAFLIT, .9f + .2f * speckle(i + 3)));
    } else if (k == THE_SPOUT) { // Mossy old stone
        taper(x, -.15f, z, r, r * .84f, h * .6f, 7, shade(STONE, .8f + .2f * speckle(i)));
        taper(x, h * .6f - .15f, z, r * .84f, r * .5f, h * .22f, 7, shade(0x5f8f62, .9f + .2f * speckle(i + 3)));
    } else if (k == THE_DRAUGHT) {
        taper(x, -.15f, z, r, r * .8f, h * .6f, 7, shade(0x7f8aa6, .84f + .16f * speckle(i)));
        taper(x, h * .6f - .15f, z, r * .8f, r * .2f, h * .5f, 7, shade(SNOW, .94f + .06f * speckle(i + 3)));
    } else { // Old trees, close together, and something listening in the gaps
        taper(x, -.1f, z, r * .62f, r * .36f, h * 1.1f, 7, shade(BARK, 1 + .3f * speckle(i)));
        taper(x + .2f * r, h * .8f, z, r * 1.25f, r * .8f, h * .6f, 7, shade(LEAFGREEN, .9f + .3f * speckle(i + 3)));
        taper(x + .2f * r, h * 1.4f, z, r * .8f, r * .2f, h * .4f, 7, shade(LEAFLIT, .8f + .2f * speckle(i + 5)));
        if (i % 3 == 0)
            taper(x * .965f, h * .34f, z * .97f, .34f, .1f, .16f, 7, i % 2 ? 0xe9b23c : 0x9be0e8); // A shelf of fungus
    }
}
#ifndef DF_IOS_PORT
static void hay(float x, float z) {
    taper(x, 0, z, 1.12f, 1.2f, .7f, 12, STRAWDIM);
    taper(x, .7f, z, 1.2f, .95f, .5f, 12, STRAWGOLD);
    taper(x, 1.2f, z, .95f, .12f, .62f, 12, 0xf0d27c);
    taper(x, .5f, z, 1.215f, 1.225f, .07f, 12, 0x9a6a42);
}
#endif
static void drain(float x, float z) {
    taper(x, 0, z, 1.3f, 1.26f, .05f, 14, IRONLIT);
    taper(x, .05f, z, 1.08f, 1.08f, .012f, 14, 0x20262f);
    for (int i = -3; i <= 3; i++) {
        float half = sqrtf(1.17f - .09f * i * i);
        box3(x + .3f * i, .062f, z, .055f, .03f, half, IRONLIT);
    }
}
#ifndef DF_IOS_PORT
// Echo the clues outside. Keep the center open for the way back and
// the low compass diamond. These are part of the retained landscape.
static void wayBack(int k) {
    static const Color post[] = {OAKDIM, STONE, 0x7f8aa6, BARK};
    const float z = -17.7f;
    box3(0, 0, z - .6f, 1.2f, 2.24f, .06f, 0x2c3450);
    box3(0, 2.21f, z, 1.65f, .24f, .26f, post[k]);
    for (int side = -1; side <= 1; side += 2) {
        float x = 1.31f * side;
        box3(x, 0, z, .15f, 2.31f, .17f, post[k]);
        box3(x, 0, z, .21f, .44f, .24f, IRONDARK);
        if (k == OLD_HARROW) {
            limb((V){.8f * side, 2.2f, z}, (V){x, 1.73f, z}, .09f, .09f, 4, OAK);
            for (int j = 0; j < 3; j++)
                limb((V){.04f * side, 3.04f - .1f * j, z + .08f},
                     (V){side * (1.48f + .13f * j), 2.75f - .18f * j, z + .08f},
                     .16f, .19f, 5, j == 2 ? STRAWDIM : j ? STRAWGOLD : 0xffdd86);
        } else if (k == THE_SPOUT) {
            box3(x, 2.09f, z, .24f, .44f, .28f, STONELIT);
            box3(x, .4f, z + .19f, .075f, 1.69f, .035f, WATER);
        } else if (k == THE_DRAUGHT) {
            box3(.83f * side, 2.43f, z, .88f, .21f, .29f, SNOW);
            for (int j = 0; j < 3; j++)
                taper(side * (1.54f - .4f * j), 1.67f + .22f * j, z + .28f,
                      .012f, .13f, .87f - .22f * j, 5, j % 2 ? SNOW : 0x91d6f4);
        } else {
            limb((V){x, 1.15f, z}, (V){.8f * side, 2.31f, z}, .1f, .26f, 6, BARK);
            toadstool(x, 2.37f, z, side > 0 ? .75f : .48f, .16f * side, 0xc24f77);
            toadstool(.91f * side, 2.4f, z + .12f, .37f, -.12f * side, 0xffbd77);
        }
    }
    if (k == THE_SPOUT) {
        // A paddle wheel cut into the lintel, facing the pool.
        limb((V){0, 2.57f, z}, (V){0, 2.57f, z + .32f}, .6f, .57f, 10, IRONDARK);
        for (int j = 0; j < 8; j++) {
            float a = PI * .25f * j;
            limb((V){0, 2.57f, z + .34f}, (V){.58f * sinf(a), 2.57f + .58f * cosf(a), z + .34f},
                 .045f, .12f, 4, WATER);
        }
        limb((V){0, 2.57f, z + .31f}, (V){0, 2.57f, z + .51f}, .18f, .14f, 7, SIGNCREAM);
    }
}

// Put the lantern above the traveler's head, off the center of the
// resting place. Both the post and the light follow the actual site.
static void campLamp(int k) {
    const Site *rest = sites + HOLLOW_LAMP + k;
    float x = rest->x + 1.08f, z = rest->z - .8f;
    box3(x + .43f, 0, z, .08f, 2.95f, .08f, OAKDIM);
    box3(x + .2f, 2.78f, z, .45f, .12f, .075f, OAK);
    limb((V){x + .43f, 2.26f, z}, (V){x, 2.79f, z}, .05f, .05f, 5, OAKDIM);
    taper(x, 2.05f, z, .26f, .23f, .1f, 6, IRONDARK);
    int first = nv;
    taper(x, 2.15f, z, .21f, .26f, .42f, 6, 0xffe6a0);
    aglow(first);
    taper(x, 2.57f, z, .32f, .05f, .22f, 6, RUST);
}

#endif

void hollowRoom(int area) {
    int k = hollowOf(area), first = nv;
    for (int j = 0; j < 24; j++)
        for (int i = 0; i < 20; i++) {
            float x = -20 + 2.f * i, z = -24 + 2.f * j;
            quad((V){x, 0, z}, (V){x + 2, 0, z}, (V){x + 2, 0, z + 2}, (V){x, 0, z + 2}, 0xffffff);
        }
    for (int i = first; i < nv; i++) {
        Color c = hollowEarth(k, verts[i].x, verts[i].z);
        verts[i].r = c >> 16, verts[i].g = c >> 8, verts[i].b = c;
    }
#ifdef DF_IOS_PORT
    if (k==THE_DRAUGHT) dfCorrieFloor(first);
    if (k==OLD_HARROW) dfFieldFloor(first);
#endif
    for (int i = 0; i < 44; i++) {
        float side = i % 2 ? 1 : -1, z = -18.4f + 37 * (i / 2) / 21.f;
        rim(k, side * (15.3f + .8f * speckle(i)), z, 1.3f + .4f * speckle(i + 2), 2.8f + 1.6f * speckle(i + 5), i);
    }
    for (int i = 0; i < 30; i++) {
        float side = i % 2 ? 1 : -1, x = -14.6f + 29.2f * (i / 2) / 14.f;
        if (side < 0 && fabsf(x) < 1.6f)
            continue;
        rim(k, x, side * (19.3f + .7f * speckle(i)), 1.4f + .4f * speckle(i + 40), 2.8f + 1.7f * speckle(i + 44), i + 80);
    }
#ifdef DF_IOS_PORT
    if (k==OLD_HARROW) dfFieldHills();
    else
#endif
    for (int i = 0; i < 16; i++) { // What's beyond
        float a = i * 2 * PI / 16 + .1f, x = 25 * sinf(a), z = 28 * cosf(a);
        Color c = k == OLD_HARROW ? 0x6f9458 : k == THE_SPOUT ? 0x55806a : k == THE_DRAUGHT ? 0xa9bad6 : 0x2c4c46;
#ifdef DF_IOS_PORT
        if (k==THE_DRAUGHT) {
            dfCrag(x,z,6.6f,6.8f+4.9f*speckle(i+47),155+i,true);
            continue;
        }
#endif
        taper(x, -.4f, z, 6.6f, 2.4f, 5 + 3.4f * speckle(i + 60), 8, shade(c, .92f + .16f * speckle(i)));
    }
    for (int s = -1; s <= 1; s += 2) { // Two banks, and the gap between them
#ifdef DF_IOS_PORT
        if (k==OLD_HARROW) {
            dfFieldBank(s);
            continue;
        }
        if (k==THE_DRAUGHT) {
            dfSnowBank(9.2f*s,HOLLOW_LINE,4.8f,.60f,2.2f,21+s);
            continue;
        }
#endif
        for (int i = 0; i < 5; i++) {
            float x = s * (5.5f + 2.05f * i), h = 1.5f + .5f * speckle(i + 9);
            Color c = k == OLD_HARROW ? LEAFGREEN : k == THE_SPOUT ? STONE : k == THE_DRAUGHT ? SNOWDIM : 0x3a4a46;
            taper(x, -.1f, HOLLOW_LINE, 1.18f, 1, h * .7f, 8, shade(c, .92f + .16f * speckle(i + s)));
            taper(x, h * .7f - .1f, HOLLOW_LINE, 1, .42f, h * .34f, 8, shade(k == THE_DRAUGHT ? SNOW : k == OLD_HARROW ? LEAFLIT : 0x5f8f62, .94f + .1f * speckle(i)));
        }
    }
#ifndef DF_IOS_PORT
    wayBack(k);
#endif
    box3(0, .02f, HOLLOW_LINE - .9f, 4.1f, .045f, .13f, 0xc98d43);
    first = nv;
    box3(0, .065f, HOLLOW_LINE - .9f, 4.06f, .015f, .05f, LAMPGOLD);
    aglow(first);
    // Dot's camp. A blanket, a flask, and a sign that says it's been checked
    box3(-4.2f, .02f, -14.6f, 1.1f, .03f, .8f, 0xd8705a);
    for (int i = -1; i <= 1; i++)
        box3(-4.2f + .66f * i, .05f, -14.6f, .13f, .012f, .8f, 0xf6e2b0);
    taper(-4.7f, .06f, -14.4f, .11f, .11f, .34f, 8, 0x3f8f8a);
    taper(-4.7f, .4f, -14.4f, .08f, .08f, .09f, 8, 0xf0e4d0);
    taper(-3.7f, .06f, -14.8f, .2f, .22f, .05f, 9, 0xf6ecd8);
    taper(-3.7f, .11f, -14.8f, .1f, .06f, .1f, 7, 0xd8a04a);
    limb((V){-6.4f, 0, -13.4f}, (V){-6.4f, 1.1f, -13.4f}, .05f, .045f, 5, OAK);
    box3(-6.4f, .72f, -13.46f, .62f, .5f, .035f, 0xf2e2b8);
    for (int i = 0; i < 4; i++)
        limb((V){-6.8f + .22f * i, .86f + .06f * (i % 2), -13.52f}, (V){-6.68f + .22f * i, 1.08f - .06f * (i % 2), -13.52f}, .018f, .018f, 3, scarves[i]);
#ifndef DF_IOS_PORT
    campLamp(k);
#endif
    // Something to look at underfoot
    if (k == OLD_HARROW) {
#ifdef DF_IOS_PORT
        dfFurrows();
        dfHarvestMargin();
#else
        for (int i = -8; i <= 8; i++) { // Rows, all exactly the same distance apart
            float x = i * 1.05f, half = sqrtf(fmaxf(0, 81 - x * x)) * .98f;
            quad((V){x - .3f, .012f, 4 - half}, (V){x, .1f, 4 - half}, (V){x, .1f, 4 + half}, (V){x - .3f, .012f, 4 + half}, 0x6a4632);
            quad((V){x, .1f, 4 - half}, (V){x + .3f, .012f, 4 - half}, (V){x + .3f, .012f, 4 + half}, (V){x, .1f, 4 + half}, 0xa87c54);
        }
#endif
    } else if (k == THE_SPOUT)
        for (int ring = 1; ring <= 4; ring++)
            for (int i = 0; i < 4 + 5 * ring; i++) { // Paving, in rings
                float n = 4 + 5 * ring, a = i * 2 * PI / n, b = (i + .9f) * 2 * PI / n, in = 2.1f * ring - 1.06f, out = 2.1f * ring + .86f;
                quad((V){in * sinf(a), .02f, 4 + in * cosf(a)}, (V){out * sinf(a), .02f, 4 + out * cosf(a)}, (V){out * sinf(b), .02f, 4 + out * cosf(b)}, (V){in * sinf(b), .02f, 4 + in * cosf(b)}, shade((i + ring) % 5 ? STONELIT : 0x7fa98c, .86f + .2f * speckle(i * 3 + ring * 17)));
            }
    else if (k == THE_DRAUGHT) {
#ifdef DF_IOS_PORT
        dfSweptIce();
#else
        for (int i = 0; i < 7; i++) // Ice, polished by going round and round
            for (int s = 0; s < 14; s++) {
                float a = s * 2 * PI / 14 + i, b = a + .34f, r = 1.6f + 1.05f * i;
                quad((V){r * sinf(a), .02f, 4 + r * cosf(a)}, (V){(r + .16f) * sinf(a), .02f, 4 + (r + .16f) * cosf(a)}, (V){(r + .16f) * sinf(b), .02f, 4 + (r + .16f) * cosf(b)}, (V){r * sinf(b), .02f, 4 + r * cosf(b)}, i % 2 ? 0xf6fbff : 0x8fb2dc);
            }
#endif
    } else
        for (int line = 0; line < 5; line++) // Five lines, going round, and the tune on them
            for (int s = 0; s < 40; s++) {
                float a = s * 2 * PI / 40, b = a + 2 * PI / 40, r = 3 + .72f * line;
                quad((V){r * sinf(a), .02f, 4 + r * cosf(a)}, (V){(r + .08f) * sinf(a), .02f, 4 + (r + .08f) * cosf(a)}, (V){(r + .08f) * sinf(b), .02f, 4 + (r + .08f) * cosf(b)}, (V){r * sinf(b), .02f, 4 + r * cosf(b)}, 0xc9a86a);
                if (s % 5 == line && s != 37) // One's missing
                    taper((r + .36f) * sinf(a), .02f, 4 + (r + .36f) * cosf(a), .24f, .2f, .05f, 9, 0xe6c47c);
            }
    if (k == OLD_HARROW) {
#ifdef DF_IOS_PORT
        dfHayChaff();
#else
        for (int i = 0; i < LAIR_PROPS; i++)
            hay(hollowProps[k][i].x, hollowProps[k][i].z);
#endif
        for (int i = 0; i < 26; i++) { // Turnips, forty to a row if there had been room
            float x = (i % 2 ? 1 : -1) * (10.2f + 1.1f * (i / 2 % 3)), z = -5.6f + 3.5f * (i / 6) + .5f * (i / 2 % 3);
            if (dist(x + 11.6f, z + 3) < 1.7f)
                continue;
            taper(x, 0, z, .16f, .22f, .16f, 7, 0xf2e8dc);
            taper(x, .16f, z, .22f, .07f, .1f, 7, 0xb0608f);
            for (int n = -1; n <= 1; n++)
                limb((V){x, .24f, z}, (V){x + .14f * n, .5f, z + .05f * n}, .025f, .05f, 3, 0x6fa04a);
        }
        limb((V){9.6f, 0, 14.6f}, (V){9.6f, 2.1f, 14.6f}, .07f, .06f, 6, OAKDIM); // A scarecrow without a hat
        limb((V){8.7f, 1.5f, 14.6f}, (V){10.5f, 1.56f, 14.6f}, .06f, .06f, 5, OAKDIM);
        taper(9.6f, .9f, 14.6f, .36f, .28f, .74f, 8, 0x5f7fa8);
        taper(9.6f, 1.78f, 14.6f, .2f, .22f, .36f, 8, STRAWGOLD);
#ifndef DF_IOS_PORT
        taper(-11.6f, 0, -2.1f, .3f, .32f, .3f, 7, 0xa87048); // Somebody's lunch
        taper(-11.6f, .3f, -2.1f, .3f, .1f, .12f, 7, 0xd8483f);
#endif
    } else if (k == THE_SPOUT) {
        for (int i = 0; i < LAIR_PROPS; i++)
            drain(hollowProps[k][i].x, hollowProps[k][i].z);
#ifdef DF_IOS_PORT
        dfWishingPool();
#else
        taper(11.6f, 0, -2.6f, 1.6f, 1.56f, .22f, 14, STONELIT); // The wishing pool
#if defined(__APPLE__)
        int waterStart = nv;
#endif
        taper(11.6f, .22f, -2.6f, 1.34f, 1.34f, .012f, 14, WATER);
#if defined(__APPLE__)
        appleWaterLevel(waterStart, .232f);
#endif
        for (int i = 0; i < 9; i++)
            taper(11.6f + 1.1f * sinf(i * 2.4f) * speckle(i), .235f, -2.6f + 1.1f * cosf(i * 2.4f) * speckle(i), .06f, .06f, .012f, 6, LAMPGOLD);
#endif
        for (int i = 0; i < 12; i++) { // Buckets with holes in them. It did try.
            float x = (i % 2 ? 1 : -1) * (9.4f + 2.6f * speckle(i)), z = 3 + 12.6f * speckle(i + 20);
            taper(x, 0, z, .2f, .28f, .4f, 9, i % 3 ? IRONLIT : OAK);
            taper(x, .4f, z, .28f, .26f, .02f, 9, 0x20262f);
        }
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 6; i++) // Reeds
                limb((V){s * (12.2f + .3f * (i % 3)), 0, 11 + .42f * i}, (V){s * (12.2f + .3f * (i % 3)) + .1f, 1 + .2f * (i % 3), 11 + .42f * i}, .035f, .05f, 4, i % 2 ? 0x6fa04a : 0x8a5a36);
    } else if (k == THE_DRAUGHT) {
        for (int i = 0; i < 16; i++) { // Doors it's tried, stacked up tidily
            float x = (i % 2 ? 1 : -1) * (12.6f - .1f * (i / 2 % 2)), z = -5.2f + 2.6f * (i / 2);
#ifdef DF_IOS_PORT
            dfDiscardedDoor(x,z,i,scarves[i%7]);
#else
            box3(x, 0, z, .07f, 1.9f, .5f, shade(scarves[i % 7], .74f));
            limb((V){x - (x > 0 ? .1f : -.1f), .95f, z + .32f}, (V){x - (x > 0 ? .16f : -.16f), .95f, z + .32f}, .05f, .05f, 5, LAMPGOLD);
#endif
        }
#ifdef DF_IOS_PORT
        dfFrozenBasket();
#else
        box3(-11.4f, 0, 12.9f, .5f, .4f, .34f, 0xa87048); // A picnic basket, rather cold
        box3(-11.4f, .4f, 12.9f, .53f, .06f, .37f, 0xeaf6ff);
        for (int i = 0; i < 20; i++) {
            float x = (i % 2 ? 1 : -1) * (7.6f + 4 * speckle(i)), z = -7 + 23 * speckle(i + 31);
            taper(x, -.04f, z, .7f + .5f * speckle(i + 7), .2f, .16f, 8, SNOW);
        }
#endif
    } else {
        for (int i = 0; i < LAIR_PROPS; i++)
            toadstool(hollowProps[k][i].x, 0, hollowProps[k][i].z, 1.9f, i % 2 ? .3f : -.3f, i % 2 ? 0x7a62a6 : 0xd8553f);
        for (int i = 0; i < 24; i++) {
            float x = (i % 2 ? 1 : -1) * (8.6f + 4.2f * speckle(i)), z = -6.6f + 23 * speckle(i + 11);
            if (hollowSolid(area, x, z, .4f, 0) || dist(x - 11.6f, z - 13.5f) < 1.6f)
                continue;
            toadstool(x, 0, z, .3f + .3f * speckle(i + 5), i % 4 < 2 ? .1f : -.1f, i % 3 ? 0xe9b23c : 0x9be0e8);
        }
#ifdef DF_IOS_PORT
        dfHarpSeat();
#else
        taper(11.6f, 0, 13.6f, .42f, .4f, .5f, 9, OAKDIM); // The harpist's stool
        taper(11.6f, .5f, 13.6f, .48f, .44f, .12f, 9, 0x9a4a5a);
        limb((V){12.8f, 0, 12.6f}, (V){12.8f, 1.2f, 12.6f}, .05f, .04f, 5, OAK); // And the music, open at the wrong page
        quad((V){12.3f, 1.1f, 12.5f}, (V){13.3f, 1.1f, 12.5f}, (V){13.3f, 1.62f, 12.8f}, (V){12.3f, 1.62f, 12.8f}, 0xf2e2b8);
#endif
    }
}

// ---- Everything in there that moves
#ifndef DF_IOS_PORT
static void doorway(const Hollow *h, int i, float t) {
    const Point *d = hollowProps[THE_DRAUGHT] + i;
    static const Color paint[] = {0xb84a42, 0x3f7f8a, 0xd29a3c};
    for (int s = -1; s <= 1; s += 2)
        limb((V){d->x + .85f * s, 0, d->z}, (V){d->x + .85f * s, 2.3f, d->z}, .12f, .11f, 6, OAK);
    limb((V){d->x - 1.05f, 2.3f, d->z}, (V){d->x + 1.05f, 2.3f, d->z}, .12f, .12f, 6, OAK);
    // It swings by itself. It's that sort of a door.
    float left = h->door[i], open = left > 0 ? clamp(1 - left / 14.f, 0, 1) : 1, a = open * (1.35f + .12f * sinf(t * 1.6f + i * 2));
    V hinge = {d->x - .72f, .04f, d->z}, edge = {hinge.x + 1.42f * cosf(a), .04f, hinge.z + 1.42f * sinf(a)};
    V n = {-.045f * sinf(a), 0, .045f * cosf(a)};
    V p[4] = {{hinge.x + n.x, .04f, hinge.z + n.z}, {edge.x + n.x, .04f, edge.z + n.z}, {edge.x - n.x, .04f, edge.z - n.z}, {hinge.x - n.x, .04f, hinge.z - n.z}};
    for (int k = 0; k < 4; k++) {
        V b = p[k], c = p[(k + 1) % 4];
        quad(b, c, (V){c.x, 2.16f, c.z}, (V){b.x, 2.16f, b.z}, k % 2 ? OAKDIM : paint[i]);
    }
    quad((V){p[0].x, 2.16f, p[0].z}, (V){p[1].x, 2.16f, p[1].z}, (V){p[2].x, 2.16f, p[2].z}, (V){p[3].x, 2.16f, p[3].z}, OAKDIM);
    for (int k = -1; k <= 1; k += 2) {
        V at = {hinge.x + 1.2f * cosf(a) + 2 * k * n.x, 1.05f, hinge.z + 1.2f * sinf(a) + 2 * k * n.z};
        limb(at, (V){at.x + k * n.x, 1.05f, at.z + k * n.z}, .065f, .06f, 6, LAMPGOLD);
    }
}
#endif
static void peg(const Game *g, int i, float t) {
    const Point *d = harpPegs + i;
    bool on = g->hollow.peg == i && !g->enemy[HOLLOW_FOES + TANGLE_HARP].stun && !settledIt(&g->p, TANGLE_HARP);
    taper(d->x, 0, d->z, .3f, .2f, .16f, 8, BARK);
    taper(d->x, .16f, d->z, .1f, .13f, .72f, 7, OAK);
    int first = nv;
    float glow = on ? .02f * sinf(t * 6) : 0;
    box3(d->x, .88f, d->z, .3f + glow, .3f + glow, .1f + glow, on ? 0xffe08a : 0x8a6a4a);
    if (on)
        aglow(first);
    if (on)
        glowPool(HUMMING_HOLLOW, d->x, d->z, 1.9f, 130, 0xffe08a);
    // A string from each of them to the harp
    first = nv;
    limb((V){d->x, 1.05f, d->z}, (V){0, 1.9f, encounters[HOLLOW_FOES + TANGLE_HARP].z}, .012f, .012f, 3, on ? 0xffeeb8 : 0x7a7088);
    aglow(first);
}
void hollowScene(const Game *g) {
    const Save *p = &g->p;
    int k = hollowOf(p->area);
    float t = renderPose(g) * DT;
    int first = nv;
    const Site *rest = sites + HOLLOW_LAMP + k;
    lampPool(p->area, rest->x, rest->z, 3.8f, 150);
#ifdef DF_IOS_PORT
    dfWayBack(g,k);
    dfHollowFind(g,k);
#endif
    const Enemy *e = g->enemy + HOLLOW_FOES + k;
    const Encounter *home = encounters + HOLLOW_FOES + k;
    bool done = settledIt(p, k), resting = done && !e->fading;
    if (resting) {
        const Enemy still = {.yaw = PI};
#ifdef DF_IOS_PORT
        if (k==OLD_HARROW)
            dfHarrowDraw(g,&still,(V){home->x,0,home->z},PI,1,t);
        else if (k==THE_SPOUT) {
            V at=dfSpoutShoe(g);
            dfSpoutDraw(g,&still,at,PI,1,t);
#ifdef DF_REPLAY_AUDIT
            dfSpoutTrace.shadow=(Point){at.x,at.z};
#endif
        }
        else
#endif
            nuisance(k, &still, (V){home->x, 0, home->z}, PI, 1, t);
        contact(p->area, home->x, home->z, .9f, .8f, 150);
        stats.actors++;
    }
    if (k == OLD_HARROW) {
#ifdef DF_IOS_PORT
        dfHayricks(g);
#endif
        for (int i = 0; i < FURROWS; i++) {
            const Furrow *f = g->hollow.furrow + i;
            if (!f->left)
                continue;
            float up = f->left > SPROUT_UP ? 0 : clamp((SPROUT_UP - f->left) / 4.f, 0, 1) * clamp(f->left / 8.f, 0, 1), soon = clamp((SPROUT_TICKS - f->left) / (float)(SPROUT_TICKS - SPROUT_UP), 0, 1);
            taper(f->at.x, 0, f->at.z, .62f, .4f, .07f + .05f * soon, 8, blend(0x5a3e2c, 0xc98a4a, soon * (.5f + .5f * sinf(t * 20))));
            if (up > 0) {
                float y = -.5f + .7f * up;
                taper(f->at.x, y, f->at.z, .1f, .36f, .3f, 9, 0xf6ecdf);
                taper(f->at.x, y + .3f, f->at.z, .36f, .1f, .22f, 9, 0xb0608f);
                for (int n = -1; n <= 1; n++)
                    limb((V){f->at.x, y + .5f, f->at.z}, (V){f->at.x + .26f * n, y + 1, f->at.z + .08f * n}, .04f, .08f, 4, 0x6fa04a);
            }
        }
    } else if (k == THE_SPOUT) {
        first = nv;
        for (int i = 0; i < LAIR_PROPS; i++) { // Water, on its way down
            float a = t * 2 + i;
            for (int n = 0; n < 5; n++, a += 2 * PI / 5)
                taper(hollowProps[k][i].x + (1.5f - .16f * fmodf(t + n * .4f, 2)) * sinf(a), .02f, hollowProps[k][i].z + (1.5f - .16f * fmodf(t + n * .4f, 2)) * cosf(a), .09f, .05f, .02f, 5, WATERLIT);
        }
        aglow(first);
#ifndef DF_IOS_PORT
        if (done) { // Its own bucket
            float x = home->x, z = home->z - 1.5f, fill = fmodf(t * .12f, 1);
            taper(x, 0, z, .3f, .42f, .56f, 11, OAK);
            taper(x, .3f, z, .37f, .39f, .06f, 11, IRONLIT);
            taper(x, .565f, z, .39f, .39f, .012f, 11, IRONDARK);
            taper(x, .58f, z, .12f + .24f * fill, .12f + .24f * fill, .012f, 11, WATER);
            first = nv;
            for (int i = 0; i < 4; i++) {
                float u = fmodf(t * 1.3f + i * .25f, 1);
                taper(x, 1.25f - .8f * u, z + .55f - .5f * u, .05f, .03f, .1f, 5, WATERLIT);
            }
            aglow(first);
        }
#endif
    } else if (k == THE_DRAUGHT) {
        for (int i = 0; i < LAIR_PROPS; i++)
            if (inView(hollowProps[k][i].x, hollowProps[k][i].z, 2))
#ifdef DF_IOS_PORT
                dfCorrieDoor(g,i);
#else
                doorway(&g->hollow, i, t);
#endif
        first = nv;
        for (int i = 0; i < 26; i++) {
            float v = fmodf(speckle(i) + t * (.06f + .03f * speckle(i + 60)), 1), x = p->x - 10 + 20 * fmodf(speckle(i + 20) + (done ? .01f : .05f) * t, 1), z = p->z - 5 + 17 * speckle(i + 40);
            taper(x, 5.6f * (1 - v), z, .032f, .032f, .045f, 4, 0xffffff);
        }
        aglow(first);
    } else {
        for (int i = 0; i < PEGS_ROUND; i++)
            peg(g, i, t);
        if (e->hp > 0 || resting)
            harpStrings(g, (V){home->x, 0, home->z}, e->hp > 0 ? e->yaw : PI, resting, t);
        first = nv;
        for (int i = 0; i < 8; i++) { // Small lights, keeping time
            float a = t * .3f + i * .8f, r = 8 + 2 * speckle(i);
            taper(r * sinf(a), 1.2f + .4f * sinf(t * 2 + i), 4 + r * cosf(a), .05f, .02f, .09f, 5, i % 2 ? 0xffe6a0 : 0x9be0e8);
        }
        aglow(first);
    }
}
// Hmm, hmm, HMMM. It goes out in a ring, and up a bit.
void lullNotes(const Game *g) {
    if (g->hollow.song <= 0)
        return;
    const Save *p = &g->p;
    float u = 1 - g->hollow.song / 90.f, y = surface(p->area, p->x, p->z) + g->y;
    int first = nv;
    for (int i = 0; i < 9; i++) {
        float a = i * 2 * PI / 9 + u * 1.4f, r = .7f + (LULL_REACH - .9f) * sqrtf(u), h = .9f + .5f * sinf(u * 5 + i) + .5f * u, s = (1 - u) * 1.15f;
        V at = {p->x + r * sinf(a), y + h, p->z + r * cosf(a)};
        Color c = i % 3 == 0 ? 0xffd9f0 : i % 3 == 1 ? 0xffeeb8 : 0xbfe6ff;
        limb(at, (V){at.x + .02f, at.y + .1f * s, at.z}, .1f * s, .07f * s, 6, c);
        limb((V){at.x + .08f * s, at.y + .04f, at.z}, (V){at.x + .09f * s, at.y + .42f * s, at.z}, .02f * s, .02f * s, 3, c);
        limb((V){at.x + .09f * s, at.y + .42f * s, at.z}, (V){at.x + .24f * s, at.y + .32f * s, at.z}, .03f * s, .012f * s, 3, c);
    }
    aglow(first);
}

// ---- Outdoors. Three signs of it, and the way in
static void redBoard(float x, float y, float z) {
    limb((V){x, y, z + .06f}, (V){x, y + 1.7f, z + .06f}, .06f, .05f, 5, OAKDIM);
    box3(x, y + 1.05f, z, .5f, .6f, .04f, REDSIGN);
    quad((V){x - .26f, y + 1.14f, z - .06f}, (V){x + .26f, y + 1.14f, z - .06f}, (V){x + .02f, y + 1.56f, z - .06f}, (V){x - .02f, y + 1.56f, z - .06f}, SIGNCREAM);
    box3(x, y + 1.24f, z - .08f, .03f, .17f, .01f, REDSIGN);
}
static void clue(int k, int i, float x, float y, float z, float t) {
    if (k == OLD_HARROW && i < 2) {
        for (int n = 0; n < 3 + i; n++) { // Dead straight, uphill and down
            float u = x - .7f + .55f * n;
            V last = {u, surface(WINDMERE, u, z - 1.6f) + .03f, z - 1.6f};
            for (int m = 1; m <= 3; m++) {
                float v = z - 1.6f + 1.2f * m;
                V next = {u, surface(WINDMERE, u, v) + .03f, v};
                limb(last, next, .15f, .15f, 4, 0x6a4a34);
                last = next;
                if (i) {
                    taper(u, next.y + .1f, v - .3f, .13f, .05f, .12f, 5, 0xb0608f);
                    limb((V){u, next.y + .2f, v - .3f}, (V){u + .05f, next.y + .42f, v - .3f}, .02f, .05f, 3, 0x6fa04a);
                }
            }
        }
        for (int s = -1; !i && s <= 1; s += 2)
            taper(x + 1.75f * s, y - .1f, z + 1, .8f, .5f, 1.2f, 7, LEAFGREEN);
    } else if (k == OLD_HARROW) {
        for (int s = -1; s <= 1; s += 2) {
            limb((V){x + 1.4f * s, y, z}, (V){x + 1.4f * s, y + 1.3f, z}, .09f, .08f, 5, OAKDIM);
            for (int n = 0; n < 3; n++)
                limb((V){x + 1.4f * s, y + .3f + .38f * n, z}, (V){x + (.62f + .1f * (n % 2)) * s, y + .3f + .38f * n + .05f * s, z}, .05f, .03f, 4, OAK);
        }
        box3(x + 1.4f, y + 1.1f, z - .12f, .4f, .32f, .03f, 0xf2e2b8);
    } else if (k == THE_SPOUT && i != 1) {
        int first = nv;
        for (int n = 0; n < 4; n++) {
            float u = x - .9f + .62f * n, v = z - .5f + .5f * (n % 2) + .2f * n;
            taper(u, y + .015f, v, .3f, .28f, .02f, 9, WATER);
            taper(u, y + .035f, v, .12f + .12f * fmodf(t * .5f + n * .3f, 1), .1f, .008f, 8, WATERLIT);
        }
        aglow(first);
        for (int n = 0; i && n < 5; n++)
            limb((V){x - 1 + .5f * n, y, z + .7f}, (V){x - .9f + .5f * n, y + .6f, z + .7f}, .03f, .05f, 4, n % 2 ? 0x6fa04a : 0x8a5a36);
    } else if (k == THE_SPOUT)
        for (int n = 0; n < 6; n++) {
            float u = x - 1.5f + .6f * n;
            taper(u, y, z, .17f, .24f, .36f, 8, n % 2 ? IRONLIT : OAK);
            taper(u, y + .35f, z, .235f, .22f, .02f, 8, WATER);
        }
    else if (k == THE_DRAUGHT && !i) {
        for (int s = -1; s <= 1; s += 2)
            limb((V){x + .75f * s, y, z}, (V){x + .75f * s, y + 2.1f, z}, .09f, .08f, 5, OAK);
        limb((V){x - .95f, y + 2.1f, z}, (V){x + .95f, y + 2.1f, z}, .1f, .1f, 5, OAK);
        float a = 1.1f + .14f * sinf(t * 1.6f);
        V e = {x - .64f + 1.24f * cosf(a), y + .05f, z + 1.24f * sinf(a)};
        quad((V){x - .64f, y + .05f, z}, e, (V){e.x, y + 1.98f, e.z}, (V){x - .64f, y + 1.98f, z}, 0x3f7f8a);
        limb((V){e.x + .1f, y + 1, e.z - .16f}, (V){e.x - .06f, y + 1, e.z - .1f}, .06f, .06f, 5, LAMPGOLD);
    } else if (k == THE_DRAUGHT && i == 1) {
        taper(x, y - .1f, z, .95f, .8f, .55f, 8, STONE);
        for (int n = 0; n < 4; n++) {
            float u = x - .48f + .32f * n;
            taper(u, y + .45f, z, .075f, .07f, .3f, 6, 0xf6ecd8);
            limb((V){u, y + .75f, z}, (V){u + .07f, y + .82f, z}, .012f, .01f, 3, IRONDARK);
            limb((V){u + .08f, y + .84f, z}, (V){u + .2f + .04f * sinf(t * 2 + n), y + .98f, z}, .02f, .035f, 3, 0xc9d2de);
        }
    } else if (k == THE_DRAUGHT) {
        float drift = .8f * sinf(t * .7f);
        V last = {x + drift - .8f, y + 1.5f, z};
        for (int n = 1; n < 8; n++) {
            V next = {x + drift - .8f + .24f * n, y + 1.5f + .12f * sinf(t * 4 - n * .8f), z + .1f * sinf(t * 2 + n)};
            limb(last, next, .1f, .1f, 4, n == 1 || n == 6 ? 0xfbf0dc : scarves[0]);
            last = next;
        }
    } else if (!i) {
        for (int n = 0; n < 5; n++)
            toadstool(x - 1.1f + .55f * n, y, z + .3f * (n % 2), .42f + .1f * (n % 3), .2f * sinf(t * 2.1f), n % 2 ? 0xe9b23c : 0xd8553f);
    } else if (i == 1) {
        for (int s = -1; s <= 1; s += 2)
            limb((V){x + .95f * s, y, z}, (V){x + .8f * s, y + 2, z}, .08f, .05f, 5, BARK);
        int first = nv;
        for (int n = 0; n < 4; n++)
            limb((V){x - .86f, y + .8f + .24f * n, z}, (V){x + .86f, y + .8f + .24f * n, z}, .01f, .01f, 3, 0xf2f6ff);
        for (int n = 0; n < 6; n++) { // It's written down, if you can read it
            float u = x - .62f + .25f * n, v = y + .84f + .12f * (n * 5 % 7);
            limb((V){u, v, z - .03f}, (V){u, v + .07f, z - .03f}, .055f, .05f, 5, 0xffe6a0);
            limb((V){u + .045f, v + .05f, z - .03f}, (V){u + .045f, v + .3f, z - .03f}, .012f, .012f, 3, 0xffe6a0);
        }
        aglow(first);
    } else {
        for (int s = -1; s <= 1; s += 2)
            taper(x + .8f * s, y - .05f, z, .32f, .24f, .85f, 8, BARK);
        int first = nv;
        for (int n = 0; n < 3; n++) {
            float hum = .05f * sinf(t * (18 + 4 * n));
            limb((V){x - .7f, y + .72f, z - .14f + .14f * n}, (V){x, y + .76f + hum, z - .14f + .14f * n}, .013f, .013f, 3, 0xffeeb8);
            limb((V){x, y + .76f + hum, z - .14f + .14f * n}, (V){x + .7f, y + .72f, z - .14f + .14f * n}, .013f, .013f, 3, 0xffeeb8);
        }
        aglow(first);
    }
}
static void wayIn(int k, float x, float y, float z, float t) {
    static const Color post[] = {OAKDIM, STONE, 0x7f8aa6, BARK};
    for (int s = -1; s <= 1; s += 2)
        limb((V){x + 1.25f * s, y - .2f, z}, (V){x + 1.05f * s, y + 2.4f, z}, k == OLD_HARROW ? .16f : .34f, k == OLD_HARROW ? .14f : .22f, 6, post[k]);
    limb((V){x - 1.3f, y + 2.4f, z}, (V){x + 1.3f, y + 2.5f, z}, .17f, .16f, 6, post[k]);
    box3(x, y, z + .2f, 1.02f, 2.3f, .05f, 0x2c3450);
    redBoard(x + 2, y, z - .5f);
    if (k == OLD_HARROW) // A plow-shaped hole
        for (int s = -1; s <= 1; s += 2)
            for (int n = 0; n < 2; n++)
                limb((V){x + 1.1f * s, y + .5f + .7f * n, z}, (V){x + .7f * s, y + .55f + .7f * n, z}, .06f, .03f, 4, OAK);
    else if (k == THE_SPOUT) {
        int first = nv;
        for (int n = 0; n < 5; n++) {
            float u = fmodf(t * .8f + n * .2f, 1);
            taper(x - .8f + .4f * n, y + 2.2f - 2 * u, z - .1f, .04f, .02f, .1f, 4, WATERLIT);
        }
        aglow(first);
    } else if (k == THE_DRAUGHT)
        for (int n = 0; n < 3; n++)
            limb((V){x - .7f + .7f * n, y + 2.3f, z - .2f}, (V){x - .7f + .7f * n + .08f * sinf(t * 3 + n), y + 1.7f, z - .35f - .1f * sinf(t * 2 + n)}, .08f, .1f, 4, scarves[n]);
    else
        for (int s = -1; s <= 1; s += 2)
            toadstool(x + 1.75f * s, y, z - .3f, .7f, .1f * sinf(t * 2.1f), s > 0 ? 0xd8553f : 0x7a62a6);
}
static bool worthDrawing(const Site *s, float far) {
    return dist(s->x - eye.x, s->z - eye.z) < far && inView(s->x, s->z + 1, 3);
}
void hollowTrail(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    if (!knowsLull(p))
        return;
    for (int k = 0; k < HOLLOWS; k++) {
        if (nuisances[k].land != p->area)
            continue;
        for (int i = 0; i < TRAIL_CLUES; i++) {
            const Site *s = sites + FIRST_CLUE + k * TRAIL_CLUES + i;
            if (worthDrawing(s, 30))
                clue(k, i, s->x, surface(p->area, s->x, s->z + 1.2f), s->z + 1.2f, t);
        }
        const Site *s = sites + HOLLOW_GATE + k;
        if (hollowOpen(p, HOLLOW_GATE + k) && worthDrawing(s, 46))
            wayIn(k, s->x, surface(p->area, s->x, s->z + 1.4f), s->z + 1.4f, t);
    }
}
// At Owlhold, on a box, because she couldn't reach the proper stand
void dotsBook(const Game *g) {
    const Save *p = &g->p;
    float x = sites[SECOND_BOOK].x, z = sites[SECOND_BOOK].z - .9f;
    if (!secondOpen(p) || !inView(x, z, 2))
        return;
    box3(x, 0, z, .4f, .62f, .34f, OAK);
    box3(x, .2f, z, .415f, .06f, .355f, OAKDIM);
    for (int k = -1; k <= 1; k += 2) {
        quad((V){x, .68f, z + .28f}, (V){x + .38f * k, .72f, z + .26f}, (V){x + .38f * k, .92f, z - .2f}, (V){x, .88f, z - .18f}, 0xfff2d0);
        for (int i = 0; i < 2; i++) { // Four drawings. She pressed quite hard.
            int n = (k > 0 ? 2 : 0) + i;
            float u = .2f + .4f * i, y = .7f + .2f * u, v = z + .27f - .46f * u;
            box3(x + .19f * k, y + .02f, v, .1f, .012f, .06f, thanked(p, n) ? scarves[n] : 0xc9bda6);
            if (thanked(p, n))
                box3(x + .19f * k, y + .036f, v, .12f, .008f, .012f, 0x2c2738);
        }
    }
    for (int i = 0; i < 4; i++) // Crayons
        limb((V){x - .3f + .13f * i, .645f, z + .31f}, (V){x - .24f + .13f * i, .645f, z + .32f}, .018f, .012f, 4, scarves[i]);
}
