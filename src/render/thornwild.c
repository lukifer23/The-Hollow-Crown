#include "dungeon.h"
#include "render.h"
#include "thicket.h"
#include "rig.h"
#include <stdlib.h>

// The Thornwild and the court at the end of it. Three colors of ground, so that
// anybody can tell where they are. Rust in the west, water in the east, straw
// in the north.
enum {
    MOSS = 0x3d5a4a,
    BRACKEN = 0x7a5138,
    MERE = 0x2c5f6c,
    STUBBLE = 0x9a8247,
    OLDBARK = 0x3a2c3c,
    DEEPLEAF = 0x25424a,
    PALE = 0xf4ead0,
    STONE = 0x7d8796
};
static float track(float x, float z) {
    float a = clamp(1.7f - fabsf(x - .6f * sinf(z * .3f)), 0, 1);
    a = fmaxf(a, clamp(1.5f - fabsf(z + 7.6f - .1f * fabsf(x)) * 1.1f, 0, 1) * clamp(2 - fabsf(x) * .14f, 0, 1));
    a = fmaxf(a, clamp((3.4f - dist(x + 4, z + 24)) * .6f, 0, 1));
    return a;
}
static Color wildGround(float x, float z) {
    float mottle = .92f + .06f * sinf(x * 1.1f + z * .8f) + .05f * sinf(z * 1.7f - x * .5f);
    Color c = blend(0x4a6b50, MOSS, clamp((z - WILD_LINE + 2) * .4f, 0, 1));
    c = blend(c, BRACKEN, clamp((9.4f - dist(x + 18, z - 1)) * .22f, 0, 1));
    c = blend(c, MERE, clamp((8.6f - dist(x - 18, z - 4)) * .24f, 0, 1));
    c = blend(c, STUBBLE, clamp((z - 13.4f) * .3f, 0, 1) * clamp((15.5f - fabsf(x)) * .4f, 0, 1));
    return shade(blend(c, PATHSOIL, .8f * track(x, z)), mottle);
}
static void wildFloor(void) {
    const float s = 2;
    int first = nv;
    for (int j = 0; j < 31; j++)
        for (int i = 0; i < 28; i++) {
            float x = -28 + s * i, z = -31 + s * j;
            quad((V){x, 0, z}, (V){x + s, 0, z}, (V){x + s, 0, z + s}, (V){x, 0, z + s}, MOSS);
        }
    for (int i = first; i < nv; i++) {
        Color c = wildGround(verts[i].x, verts[i].z);
        verts[i].r = c >> 16;
        verts[i].g = c >> 8;
        verts[i].b = c;
    }
}
static void undergrowth(void) {
    for (int i = 0; i < 118; i++) {
        float x = -25 + 50 * fmodf(i * .618034f, 1), z = -27 + 54 * fmodf(i * .754877f, 1);
        if (wildSolid(x, z, .3f, 0) || track(x, z) > .3f)
            continue;
        bool west = dist(x + 18, z - 1) < 8.6f, east = dist(x - 18, z - 4) < 7.6f, north = z > 14.5f && fabsf(x) < 14;
        if (west) // Bracken that has gone the color of old spoons
            for (int k = -1; k <= 1; k++)
                tri((V){x, 0, z}, (V){x + .1f, 0, z + .1f}, (V){x + .34f * k, .5f - .1f * abs(k), z + .2f}, i % 2 ? 0xb5773f : 0x99603a);
        else if (east) {
            limb((V){x, 0, z}, (V){x + .08f, .9f + .1f * (i % 4), z}, .03f, .02f, 3, 0x7fa06a);
            if (i % 2)
                limb((V){x + .08f, .8f, z}, (V){x + .08f, 1.14f, z}, .055f, .05f, 5, 0x8a5a36);
        } else if (north) {
            for (int k = 0; k < 3; k++)
                limb((V){x + .16f * k, 0, z}, (V){x + .16f * k + .03f, .34f, z + .02f * k}, .03f, .012f, 3, 0xd9b75e);
        } else
            for (int k = 0; k < 3; k++)
                tri((V){x + .12f * k - .16f, 0, z}, (V){x + .12f * k - .05f, 0, z + .05f},
                    (V){x + .16f * k - .18f, .26f + .06f * (k % 2), z + .06f}, i % 2 ? LEAFLIT : LEAFGREEN);
    }
}
static void bigStone(float x, float z, int i, int scratched) {
    taper(x, 0, z, .95f, .8f, 1.5f, 7, 0x6f7a8a);
    taper(x, 1.5f, z, .8f, .3f, .8f, 7, 0x909bab);
    taper(x, 1.7f, z, .74f, .28f, .66f, 7, i % 2 ? 0x6d8a5e : 0x7f9a62);
    if (scratched)
        for (int k = 0; k < 4; k++)
            limb((V){x + .22f * k - .2f, .5f + .1f * k, z - .92f}, (V){x + .22f * k - .46f, 1 + .1f * k, z - .84f}, .022f, .022f, 3, PALE);
}
static void stack(float x, float z) { // Straw, put up neatly by somebody.
    taper(x, 0, z, .8f, .7f, .8f, 9, 0xd9b75e);
    taper(x, .8f, z, .7f, .05f, .9f, 9, 0xe8cb7a);
    taper(x, .72f, z, .75f, .72f, .1f, 9, 0x9a6a3c);
}
// Round shouldered, thorny, and wide enough to walk under.
void thornArch(float x, float y, float z, bool crown) {
    Color a = crown ? OLDBARK : LEAFDARK, b = crown ? 0x59404e : LEAFGREEN;
    for (int k = -1; k <= 1; k += 2) {
        for (int i = 0; i < 5; i++)
            taper(x + 1.42f * k + .1f * sinf(i * 2.f), y + .55f * i, z + .1f * (i % 2), .52f - .03f * i, .4f, .75f, 6, i % 2 ? b : a);
        limb((V){x + 1.42f * k, y + 2.7f, z}, (V){x, y + 3.5f, z}, .4f, .34f, 6, b);
        for (int i = 0; i < 4; i++)
            limb((V){x + 1.34f * k, y + .6f + .6f * i, z - .3f}, (V){x + 1.1f * k, y + .75f + .6f * i, z - .8f}, .07f, .005f, 4, THORN);
    }
    box3(x, y, z + .3f, 1.2f, 3, .06f, crown ? 0x1c0f18 : 0x101a1c);
    int first = nv;
    if (crown) {
        for (int i = -1; i <= 1; i++)
            tri((V){x + .42f * i - .22f, y + 2.7f, z - .46f}, (V){x + .42f * i + .22f, y + 2.7f, z - .46f},
                (V){x + .42f * i, y + 3.3f - .08f * abs(i), z - .46f}, 0xffc64a);
        box3(x, y + 2.56f, z - .46f, .64f, .16f, .03f, 0xffc64a);
    } else {
        aglow(first);
        box3(x, y + 2.35f, z - .5f, 1, .62f, .06f, 0xc4473a);
        first = nv;
        tri((V){x - .34f, y + 2.45f, z - .58f}, (V){x + .34f, y + 2.45f, z - .58f}, (V){x, y + 2.9f, z - .58f}, 0xffe3a3);
    }
    aglow(first);
}
static void edges(float w, float d, int seed) {
    for (int k = -1; k <= 1; k += 2) {
        CryptWall side = {(w + .9f) * k, 0, .85f, d + 1}, a = {-(w + 2.4f) * .5f, (d + .9f) * k, (w - 1.6f) * .5f, .85f}, b = a;
        b.x = -a.x;
        hedgerow(&side, seed + k, -k, 1.6f);
        hedgerow(&a, seed + 2, -k, 1.6f);
        hedgerow(&b, seed + 5, -k, 1.6f);
    }
}
// A pond that somebody once asked to hold still, and never told to stop.
static void politePond(void) {
    const float x = 15.4f, z = -23.4f;
    taper(x, 0, z, 1.75f, 1.7f, .05f, 14, 0x5c6a58);
    taper(x, .05f, z, 1.5f, 1.5f, .02f, 14, 0x9fd6e0);
    taper(x + .3f, .07f, z - .2f, .8f, .8f, .008f, 11, 0xc9eef0);
    for (int i = 0; i < 9; i++) { // Pebbles, and rushes at the back
        float a = i * .7f;
        taper(x + 1.72f * sinf(a), 0, z + 1.72f * cosf(a), .2f, .13f, .16f, 6, i % 2 ? 0x8d9a92 : 0x74827d);
    }
    for (int i = 0; i < 7; i++) {
        float a = 1.7f + .22f * i;
        limb((V){x + 1.6f * sinf(a), 0, z + 1.6f * cosf(a)}, (V){x + 1.7f * sinf(a), 1 + .16f * (i % 3), z + 1.66f * cosf(a)}, .03f, .015f, 4, 0x6f9a5a);
        if (i % 2)
            taper(x + 1.7f * sinf(a), .95f + .16f * (i % 3), z + 1.66f * cosf(a), .05f, .05f, .22f, 6, 0x7a4f3a);
    }
    taper(sites[DADS_HAT].x, 0, -23.4f, .42f, .34f, .5f, 9, 0x7a5a48); // A stump, for putting hats on
    taper(sites[DADS_HAT].x, .5f, -23.4f, .33f, .33f, .02f, 9, 0xd9b483);
}
void thornWood(void) {
    wildFloor();
    undergrowth();
    politePond();
    for (int i = 0; i < wildHedgeCount; i++)
        hedgerow(wildHedges + i, i, 0, .9f);
    edges(26, 28, 3);
    for (int i = 0; i < 24; i++) { // Very old trees, standing back.
        float a = i * 2 * PI / 24, x = 30.5f * sinf(a), z = 32.5f * cosf(a);
        if (fabsf(x) < 28 && fabsf(z) < 30)
            x = x > 0 ? 29.5f : -29.5f;
        if (fabsf(x) > 2.8f)
            woodBeyond(x, z, .7f + .14f * (i % 3), 6.6f + 1.1f * (i % 4), i);
    }
    for (int i = 0; i < wildTrunkCount; i++)
        woodTrunk(wildTrunks[i].x, wildTrunks[i].z, .52f, 6.4f + .6f * (i % 3), i + 2);
    for (int i = 0; i < wildStoneCount; i++)
        bigStone(wildStones[i].x, wildStones[i].z, i, i < 3);
    box3(0, 0, WILD_LINE - .9f, 2.6f, .045f, .13f, 0xc98d43);
    int first = nv;
    box3(0, .045f, WILD_LINE - .9f, 2.56f, .015f, .05f, LAMPGOLD);
    aglow(first);
    woodLamp(-3.3f, -20.6f, 2.9f);
    woodLamp(2.8f, -20.6f, 2.9f);
    // The camp. A tent, three logs and a kettle.
    float x = -14, z = -24;
    for (int k = -1; k <= 1; k += 2)
        quad((V){x + 1.5f * k, 0, z - 1.7f}, (V){x, 1.9f, z - 1.7f}, (V){x, 1.9f, z + 1.7f}, (V){x + 1.5f * k, 0, z + 1.7f}, k > 0 ? 0xc4603f : 0xa84e38);
    for (int k = -1; k <= 1; k += 2) {
        quad((V){x, 1.86f, z - 1.68f}, (V){x + 1.46f * k, 0, z - 1.68f}, (V){x + 1.46f * k, 0, z + 1.68f}, (V){x, 1.86f, z + 1.68f}, 0x6b3a30);
        limb((V){x, 0, z + 1.7f * k}, (V){x, 2.05f, z + 1.7f * k}, .05f, .05f, 5, 0x7a4c3a);
        tri((V){x - 1.45f, 0, z + 1.6f * k}, (V){x + 1.45f, 0, z + 1.6f * k}, (V){x, 1.84f, z + 1.6f * k}, 0x3b2430);
        tri((V){x + 1.45f, 0, z + 1.6f * k}, (V){x - 1.45f, 0, z + 1.6f * k}, (V){x, 1.84f, z + 1.6f * k}, 0x3b2430);
    }
    const Site *c = sites + CAMP_KETTLE;
    float fx = c->x - .8f, fz = c->z - .6f;
    for (int i = 0; i < 7; i++)
        taper(fx + .55f * sinf(i * .9f), 0, fz + .55f * cosf(i * .9f), .16f, .1f, .16f, 5, STONE);
    for (int i = 0; i < 3; i++) {
        float a = i * 2.094f, b = a + .5f, r = 1.9f;
        limb((V){fx + .5f * sinf(a), 0, fz + .5f * cosf(a)}, (V){fx, 1.35f, fz}, .035f, .03f, 4, 0x59606e);
        if (i) // Leave the side by the path open.
            limb((V){fx - r * fabsf(sinf(b)) - .3f, .2f, fz + r * cosf(b) - .6f}, (V){fx - r * fabsf(sinf(b)) - .3f, .2f, fz + r * cosf(b) + .6f}, .22f, .22f, 8, 0x6b4636);
    }
    taper(fx, .5f, fz, .26f, .3f, .24f, 9, 0x4c7a86);
    taper(fx, .74f, fz, .3f, .08f, .13f, 9, 0x5f93a0);
    first = nv;
    taper(fx, .1f, fz, .22f, .02f, .38f, 6, 0xff9a4a);
    aglow(first);
    // Ankle deep, and full of sky.
    for (int i = 0; i < 24; i++) {
        float a = i * PI / 12, b = a + PI / 12;
        tri((V){20.4f, .02f, 1}, (V){20.4f + 4.2f * sinf(a), .02f, 1 + 3.4f * cosf(a)}, (V){20.4f + 4.2f * sinf(b), .02f, 1 + 3.4f * cosf(b)},
            i % 2 ? 0x3f8496 : 0x458b9c);
    }
    for (int i = 0; i < 5; i++) {
        float a = i * 1.9f, r = 1.3f + .4f * i;
        taper(20.4f + r * sinf(a), .02f, 1 + .8f * r * cosf(a), .34f, .34f, .03f, 9, 0x6fa86a);
        if (i % 2)
            taper(20.4f + r * sinf(a), .05f, 1 + .8f * r * cosf(a), .05f, .13f, .13f, 6, 0xffd9e4);
    }
    stack(-10.6f, 23);
    stack(10.4f, 24.4f);
    stack(-11.8f, 25.2f);
    // Signs, in the order they are met. First, the grass that has been run over.
    for (int i = 0; i < 44; i++) { // Every blade leans the way it went.
        float u = .21f * i, v = .85f * sinf(i * 2.4f), gx = -4.8f - u, gz = -8.7f + .45f * u + v;
        tri((V){gx, .02f, gz - .09f}, (V){gx, .02f, gz + .09f}, (V){gx - .72f, .06f, gz + .3f}, i % 3 ? 0x8fa05c : 0xb3b46c);
    }
    x = -12.6f, z = -4.6f; // A bush with a round hole through it, and spoons
    for (int i = 0; i < 9; i++) {
        float a = i * 2 * PI / 9 - .3f;
        limb((V){x + .85f * sinf(a), 1 + .85f * cosf(a), z}, (V){x + .85f * sinf(a + .8f), 1 + .85f * cosf(a + .8f), z}, .4f, .36f, 6, i % 2 ? LEAFGREEN : LEAFLIT);
    }
    for (int i = 0; i < 3; i++) {
        V r = {x - .4f + .5f * i, 1.7f + .1f * (i % 2), z - .36f};
        limb(r, (V){r.x + .1f, r.y + .3f, r.z - .16f}, .02f, .02f, 4, 0xaab6c0);
        limb((V){r.x + .1f, r.y + .3f, r.z - .16f}, (V){r.x + .13f, r.y + .42f, r.z - .2f}, .07f, .04f, 6, 0xdde6ea);
    }
    bigStone(-13.6f, 2.5f, 1, 1);
    x = 7.8f, z = -7.6f; // No lamp on this one.
    limb((V){x, 0, z}, (V){x, 2.6f, z}, .07f, .06f, 6, 0x59606e);
    limb((V){x, 2.6f, z}, (V){x + .4f, 2.8f, z}, .05f, .04f, 5, 0x59606e);
    limb((V){x + .4f, 2.8f, z}, (V){x + .52f, 2.62f, z}, .05f, .02f, 5, 0x9ad7c0);
    for (int i = 0; i < 9; i++) { // Watching a parade that isn't there
        float a = i * 2 * PI / 9, u = 11.6f + .8f * sinf(a), v = -2 + .8f * cosf(a);
        limb((V){u, 0, v}, (V){u + .09f, .22f, v + .06f}, .045f, .04f, 5, THORN);
        taper(u + .1f, .2f, v + .07f, .12f, .02f, .1f, 6, i % 2 ? 0xe8765a : 0xffc85e);
    }
    for (int i = 0; i < 6; i++) { // Two holes, and two more, a very long way off.
        float u = 1.1f + .9f * (i % 2), v = .5f + 2.4f * (i / 2);
        taper(u, .02f, v, .19f, .17f, .02f, 9, 0x1d1a22);
        taper(u, .015f, v, .26f, .22f, .012f, 9, 0x5a4a40);
    }
    x = 2.6f, z = 9.4f; // A nest, put back
    limb((V){3.8f, 2.2f, 9.6f}, (V){x - .5f, 1.5f, z}, .13f, .06f, 5, BARK);
    taper(x, 1.5f, z, .2f, .32f, .2f, 9, 0x8a5a36);
    for (int i = 0; i < 3; i++)
        taper(x + .1f * sinf(i * 2.1f), 1.64f, z + .1f * cosf(i * 2.1f), .07f, .03f, .11f, 6, 0xbfe2ea);
    for (int i = 0; i < 12; i++) { // Straw, dropped by somebody in a hurry
        float a = i * 2.3f, r = .2f + .07f * i;
        limb((V){-1.4f + r * sinf(a), .03f, 15.7f + r * cosf(a)}, (V){-1.4f + r * sinf(a) + .3f * cosf(a), .05f, 15.7f + r * cosf(a) + .3f * sinf(a)}, .025f, .02f, 3, 0xe8cb7a);
    }
    // The sled, packed for a picnic a long time ago.
    x = 22.8f, z = 9.6f;
    for (int k = -1; k <= 1; k += 2) {
        limb((V){x - .9f, .1f, z + .45f * k}, (V){x + .8f, .1f, z + .45f * k}, .05f, .05f, 5, 0xc4473a);
        limb((V){x - .9f, .1f, z + .45f * k}, (V){x - 1.15f, .45f, z + .45f * k}, .05f, .04f, 5, 0xc4473a);
    }
    box3(x, .24f, z, .85f, .08f, .5f, 0xb9824c);
    box3(x + .1f, .32f, z, .4f, .36f, .34f, 0x9a6a3c);
    box3(x + .1f, .68f, z, .42f, .05f, .36f, 0xf0e2c0);
}

// Two lengths of the same branch. Nobody sees the face where they meet.
static void joint(const Stand *q, V a, V b, float r, float s, int n, Color c) {
    linkBeam(in(q, a.x, a.y, a.z), in(q, b.x, b.y, b.z), r * q->k, s * q->k, n, c);
}
// An oak that got up. Three trunks wound round something warm, with a crown
// that never fitted. The cords cross his chest, one ring for each that still
// holds him, and every ring that goes lets a little more of him flower.
static int kingRopes = 3;
static void king(const Enemy *e, V pos, float t, int ropes, bool rest) {
    float w = windUp(e), gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    bool run = e->drive || (e->wind && e->move == CLOCK_RUSH), stamp = e->pulse && e->wind, toss = e->wind && e->move == KING_TOSS;
    bool cross = !rest && (e->wind || e->drive), weary = e->stun || rest || gone;
    int pause = species[BRIAR_KING].rest, free = 3 - ropes;
    float down = e->state == RECOVER && !e->stun && !e->pulse && e->wait > pause - 26 ? 1 : 0;
    float up = e->wind && !run ? clamp(w * 1.6f, 0, 1) : 0;
    float lean = (run ? .5f * (e->drive ? 1 : w) : .16f) + .2f * gone, sag = rest ? .3f : e->stun ? .34f : .3f * gone;
    float sway = e->stun && !rest ? .2f * sinf(t * 7) : .06f * sinf(t * 1.2f), pace = clamp(e->speed / 2, 0, 1);
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), 1.06f, 1 - .26f * gone - (rest ? .2f : 0)};
    Color dark = e->flash ? 0xf5f1dc : 0x5d4348, bark = e->flash ? 0xf5f1dc : 0x80604f, pale = e->flash ? 0xffffff : 0xa98a68;
    Color robe = e->flash ? 0xf5f1dc : 0x7c4a78, moss = e->flash ? 0xffffff : 0x6f9c58;
    // Roots for feet. They feel their way along and are never quite still.
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4 + .2f, lift = .16f * pace * fmaxf(0, sinf(e->walk + i * 2.4f)), curl = a + .3f * sinf(t * .9f + i * 2.1f);
        V knee = {.92f * sinf(a), .34f + .07f * sinf(t * 1.4f + i) + lift, .92f * cosf(a)};
        joint(&q, (V){.3f * sinf(a), .62f, .3f * cosf(a)}, knee, .24f, .15f, 5, i % 2 ? bark : dark);
        part(&q, knee, (V){1.52f * sinf(curl), .03f + lift, 1.52f * cosf(curl)}, .15f, .02f, 5, i % 2 ? bark : dark);
    }
    // Whatever keeps him going, seen between the trunks.
    int first = nv;
    part(&q, (V){0, .55f, 0}, (V){sway * .6f, 1.9f, lean * .5f}, .2f + .02f * sinf(t * 2.1f), .26f, 7,
         e->flash ? 0xffffff : blend(0x9a3a3a, 0xffc45a, rest ? 1 : free / 3.f));
    aglow(first);
    for (int j = 0; j < 3; j++) {
        V from = {0};
        for (int i = 0; i <= 4; i++) {
            float u = i / 4.f, a = j * 2 * PI / 3 + 2.3f * u + .4f, r = .5f - .5f * u * (1 - u);
            V to = {r * sinf(a) + sway * u, .28f + 1.86f * u - sag * .4f * u, r * cosf(a) + lean * .6f * u};
            if (i)
                joint(&q, from, to, .29f - .015f * i, .275f - .015f * i, 6, j == 1 ? pale : j ? bark : dark);
            from = to;
        }
    }
    first = nv;
    for (int k = 0; k < ropes; k++) { // Round and round, and knotted
        float y = 1.02f + .34f * k, u = (y - .28f) / 1.86f, cx = sway * u, cz = lean * .6f * u;
        for (int i = 0; i < 10; i++) {
            float a = i * PI / 5, b = a + PI / 5, r = .72f;
            joint(&q, (V){cx + r * sinf(a), y + .07f * sinf(a + k), cz + r * cosf(a)}, (V){cx + r * sinf(b), y + .07f * sinf(b + k), cz + r * cosf(b)},
                 .055f, .055f, 4, i % 2 ? 0xd0465a : 0xffc64a);
        }
    }
    aglow(first);
    // What's left of a king's cloak. It only ever hung from the shoulders.
    for (int i = 0; i < 6; i++) {
        float a = PI + (i - 2.5f) * .42f, b = a + .42f, wave = .1f * sinf(t * 1.7f + i) + .25f * pace, hem = .3f + .26f * (i * 5 % 3);
        V p[4] = {{.62f * sinf(a) + sway, 2.22f - sag * .4f, .5f * cosf(a) + lean * .6f}, {.62f * sinf(b) + sway, 2.22f - sag * .4f, .5f * cosf(b) + lean * .6f},
                  {(1.16f + wave) * sinf(b - .04f), hem, (1.16f + wave) * cosf(b - .04f)}, {(1.16f + wave) * sinf(a + .04f), hem + .2f, (1.16f + wave) * cosf(a + .04f)}};
        for (int k = 0; k < 4; k++)
            p[k] = in(&q, p[k].x, p[k].y, p[k].z);
        quad(p[0], p[1], p[2], p[3], i % 2 ? robe : shade(robe, .82f));
    }
    for (int k = -1; k <= 1; k += 2) {
        float high = stamp || toss ? up : k > 0 ? up : .1f, low = k > 0 ? down : 0;
        V root = {.58f * k + sway, 2.14f - sag * .4f, lean * .6f}, elbow = {1.18f * k, 1.72f + .95f * high - .3f * low, lean + .22f + .3f * low};
        V hand = {1.24f * k - .7f * low * k, .92f + 2.1f * high - .4f * low, lean + .56f - .3f * high + 1.2f * low};
        if (rest) {
            elbow = (V){.98f * k, 1.42f, .5f};
            hand = (V){.36f * k, 1.12f, .98f};
        }
        part(&q, (V){root.x - .1f * k, root.y - .2f, root.z}, (V){root.x + .1f * k, root.y + .24f, root.z}, .42f, .22f, 7, bark);
        part(&q, (V){root.x + .1f * k, root.y + .16f, root.z}, (V){root.x + .12f * k, root.y + .32f, root.z}, .33f, .12f, 7, moss);
        joint(&q, root, elbow, .22f, .15f, 6, dark);
        part(&q, elbow, hand, .19f, .13f, 6, bark);
        part(&q, elbow, (V){elbow.x + .3f * k, elbow.y + .2f, elbow.z - .2f}, .08f, .01f, 4, THORN);
        for (int i = -1; i <= 2; i++)
            part(&q, hand, (V){hand.x + .15f * i * k, hand.y - .3f + .56f * high + (rest ? .2f : 0), hand.z + .26f}, .06f, .008f, 4, THORN);
    }
    // A long wooden face, a good deal kinder than its eyebrows.
    V f = {sway * 1.3f, 2.72f - sag * 1.1f, lean + .3f};
    part(&q, (V){sway, 2.1f - sag * .4f, lean * .6f}, (V){f.x, f.y - .1f, f.z - .1f}, .34f, .3f, 7, dark);
    part(&q, (V){f.x, f.y - .4f, f.z + .1f}, (V){f.x, f.y + .1f, f.z}, .2f, .4f, 8, pale);
    part(&q, (V){f.x, f.y + .1f, f.z}, (V){f.x, f.y + .44f, f.z - .04f}, .4f, .3f, 8, pale);
    part(&q, (V){f.x, f.y + .16f, f.z + .34f}, (V){f.x, f.y - .08f, f.z + .52f}, .06f, .1f, 5, bark);
    for (int k = -1; k <= 1; k += 2) {
        V eye = {f.x + .19f * k, f.y + .16f, f.z + .345f};
        part(&q, (V){eye.x, eye.y - .13f, eye.z - .02f}, (V){eye.x, eye.y + .13f, eye.z}, .125f, .125f, 7, 0x2c1d2a);
        float open = weary ? .035f : .095f;
        first = nv;
        part(&q, (V){eye.x, eye.y - open - (weary ? .04f : 0), eye.z + .07f}, (V){eye.x, eye.y + open - (weary ? .04f : 0), eye.z + .08f}, .082f, .07f, 6,
             cross ? 0xff7a3c : 0xffe08a);
        aglow(first);
        // One branch each side does for an eyebrow and an antler. Crossness is all in the inner end.
        V brow = {f.x + .05f * k, f.y + (cross ? .24f : .42f), f.z + .42f}, bend = {f.x + .42f * k, f.y + (cross ? .46f : .34f), f.z + .26f};
        V fork = {f.x + .74f * k, f.y + .76f + .03f * sinf(t * 1.3f + k), f.z - .04f};
        part(&q, brow, bend, .05f, .085f, 5, dark);
        joint(&q, bend, fork, .085f, .055f, 5, dark);
        part(&q, fork, (V){fork.x + .1f * k, fork.y + .46f, fork.z - .08f}, .05f, .008f, 4, bark);
        part(&q, fork, (V){fork.x + .4f * k, fork.y + .2f, fork.z + .04f}, .05f, .008f, 4, bark);
        // Buds for as long as he's tied. A rose here for each cord that's cut.
        const V twig[3] = {{fork.x + .1f * k, fork.y + .46f, fork.z - .08f}, {fork.x + .4f * k, fork.y + .2f, fork.z + .04f}, {.66f * k + sway, 2.46f - sag * .4f, lean * .6f + .16f}};
        for (int i = 0; i < 3; i++) {
            bool out = rest || i < free;
            float r = out ? .15f : .06f;
            part(&q, (V){twig[i].x, twig[i].y - .05f, twig[i].z}, (V){twig[i].x, twig[i].y + .1f, twig[i].z + .02f}, r * .5f, r, 6, out ? ROSE : moss);
            if (out)
                part(&q, (V){twig[i].x, twig[i].y + .1f, twig[i].z + .02f}, (V){twig[i].x, twig[i].y + .17f, twig[i].z + .03f}, r * .55f, .02f, 5, 0xffd9c0);
        }
    }
    float grin = rest ? .05f : cross ? -.07f : -.03f; // The corners
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){f.x, f.y - .19f, f.z + .37f}, (V){f.x + .15f * k, f.y - .19f + grin, f.z + .33f}, .035f, .02f, 4, 0x2c1d2a);
    for (int i = -2; i <= 2; i++) // A beard of roots
        part(&q, (V){f.x + .1f * i, f.y - .28f + .02f * abs(i), f.z + .24f},
             (V){f.x + .13f * i + .04f * sinf(t * 1.6f + i), f.y - .92f + .12f * abs(i), f.z + .3f - .05f * abs(i)}, .085f, .012f, 5, PALE);
    // Too big for him. It always was. It slips a bit further with every cord.
    float tip = rest ? 0 : .13f * free + (e->stun ? .1f : 0);
    V c = rest ? (V){0, 1.24f, .86f} : (V){f.x + .5f * tip, f.y + .42f, f.z - .02f};
    first = nv;
    for (int i = 0; i < 10; i++) {
        float a = i * PI / 5, b = a + PI / 5, r = .42f, tall = i == 7 ? .16f : i % 2 ? .38f : .66f; // One's broken
        V p = {c.x + r * sinf(a), c.y - tip * r * sinf(a), c.z + r * cosf(a)}, n = {c.x + r * sinf(b), c.y - tip * r * sinf(b), c.z + r * cosf(b)};
        joint(&q, p, n, .06f, .06f, 4, 0xd99a3c);
        part(&q, p, (V){p.x + .14f * sinf(a) + tip * tall, p.y + tall, p.z + .14f * cosf(a)}, .08f, .006f, 4, i % 2 ? 0xe0a63e : 0xffd05a);
    }
    aglow(first);
}
static void cordPost(const Enemy *e, V pos, float t) {
    float gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, h = 1.5f * (1 - gone);
    Color c = e->flash ? 0xffffff : e->chill ? 0xbfe6f2 : 0xd0465a;
    for (int i = 0; i < 5; i++) {
        float a = i * 2 * PI / 5;
        limb((V){pos.x + .7f * sinf(a), pos.y, pos.z + .7f * cosf(a)}, (V){pos.x + .16f * sinf(a + .8f), pos.y + h, pos.z + .16f * cosf(a + .8f)}, .16f, .09f, 5, i % 2 ? 0x59404e : OLDBARK);
    }
    int first = nv;
    for (int i = 0; i < 3; i++)
        taper(pos.x, pos.y + h * (.5f + .13f * i), pos.z, .3f, .3f, .1f, 9, c);
    taper(pos.x, pos.y + h, pos.z, .2f + .02f * sinf(t * 4), .05f, .3f, 7, 0xffc64a);
    aglow(first);
}
void wildBody(const Enemy *e, int kind, V pos, float t) {
    if (kind == RATTLER)
        hedgeback(e, pos, t, true);
    else if (kind == BIG_CAP)
        gloamcap(e, pos, t, true);
    else if (kind == STILTS)
        strawWarden(e, pos, t, true);
    else if (kind == BRIAR_KING)
        king(e, pos, t, kingRopes, false);
    else if (kind == OLD_CORD)
        cordPost(e, pos, t);
}

// Another traveler, on the same bones as you. A copy of the game that nobody
// plays holds the hair, the coat and the pose.
static void rival(const Game *g) {
    const Site *s = sites + THISTLE;
    if (!inView(s->x, s->z, 2))
        return;
    figure(g, (Guest){3, 1, 5, 2, 1, 0}, (V){s->x, 0, s->z}, -2.5f, 5, 98);
    // A tent for one, and a net that has never caught anything.
    float x = s->x + 3.6f, z = s->z - .7f;
    for (int k = -1; k <= 1; k += 2) {
        quad((V){x + 1.05f * k, 0, z - 1.1f}, (V){x, 1.35f, z - 1.1f}, (V){x, 1.35f, z + 1.1f}, (V){x + 1.05f * k, 0, z + 1.1f}, k > 0 ? 0xe8c04a : 0xc99a34);
        quad((V){x, 1.31f, z - 1.08f}, (V){x + 1.02f * k, 0, z - 1.08f}, (V){x + 1.02f * k, 0, z + 1.08f}, (V){x, 1.31f, z + 1.08f}, 0x8a6a2c);
    }
    tri((V){x - 1, 0, z + 1.04f}, (V){x + 1, 0, z + 1.04f}, (V){x, 1.3f, z + 1.04f}, 0x3b2430);
    tri((V){x + 1, 0, z - 1.04f}, (V){x - 1, 0, z - 1.04f}, (V){x, 1.3f, z - 1.04f}, 0x3b2430);
    x = s->x + 1, z = s->z - .4f;
    taper(x, 0, z, .34f, .3f, .42f, 8, 0x8a5a36);
    limb((V){x + .2f, .3f, z}, (V){x + .5f, 1.9f, z - .2f}, .03f, .03f, 5, 0xb9824c);
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4, b = a + PI / 4;
        limb((V){x + .56f + .3f * sinf(a), 2.16f + .3f * cosf(a), z - .23f}, (V){x + .56f + .3f * sinf(b), 2.16f + .3f * cosf(b), z - .23f}, .025f, .025f, 3, 0x59606e);
        limb((V){x + .56f + .3f * sinf(a), 2.16f + .3f * cosf(a), z - .23f}, (V){x + .56f, 1.95f, z - .7f}, .009f, .006f, 3, PALE);
    }
}
static void goodHat(const Game *g) {
    if (threadGot(&g->p, GOOD_HAT) && !takingThread(g, GOOD_HAT))
        return;
    const float x = sites[DADS_HAT].x, z = -23.4f;
    taper(x, .52f, z, .36f, .34f, .04f, 11, 0x35566e);
    taper(x, .56f, z, .21f, .18f, .24f, 10, 0x35566e);
    taper(x, .57f, z, .22f, .215f, .06f, 10, 0xffc64a);
    for (int i = 0; i < 6; i++) { // The wren's
        float a = i * 1.05f;
        limb((V){x + .15f * sinf(a), .81f, z + .15f * cosf(a)}, (V){x + .15f * sinf(a + 1.3f), .84f, z + .15f * cosf(a + 1.3f)}, .025f, .02f, 4, i % 2 ? 0xc99a55 : 0xa87a44);
    }
}
void thornScene(const Game *g) {
    float t = g->poseTime * DT;
    goodHat(g);
    rival(g);
    for (int i = 0; i < 3; i++) {
        float u = fmodf(t * .4f + i / 3.f, 1);
        taper(sites[CAMP_KETTLE].x - .5f + .1f * sinf(t + i), .84f + .7f * u, sites[CAMP_KETTLE].z - .6f, .05f + .05f * u, .02f, .1f, 5, 0xc9d3d6);
    }
    int first = nv;
    for (int i = 0; i < 22; i++) { // Fireflies. More of them over the mere.
        float a = i * 2.4f, r = 3 + (i * 7 % 11), cx = i % 3 ? 18 : -2, cz = i % 3 ? 3 : 4;
        float x = cx + r * .7f * sinf(a + .13f * t), z = cz + r * cosf(a + .11f * t), y = 1.1f + .6f * sinf(t * .8f + i);
        if (fabsf(x) > 25 || !inView(x, z, .3f) || sinf(t * 1.7f + i * 2) < -.2f)
            continue;
        taper(x, y, z, .035f, .02f, .06f, 4, i % 2 ? 0xffe37a : 0xc7f58a);
    }
    aglow(first);
    // Whoever has been settled hasn't gone far.
    if (g->p.wild & (BEAT_QUARRY << RATTLEBRIAR)) {
        const Encounter *n = encounters + QUARRY_FOES;
        taper(n->x, 0, n->z, .9f, .7f, .7f, 9, 0x7a4f3a);
        taper(n->x, .7f, n->z, .7f, .2f, .4f, 9, 0xb5773f);
        for (int i = 0; i < 7; i++)
            taper(n->x + .7f * sinf(i * .9f), .5f + .08f * (i % 3), n->z + .7f * cosf(i * .9f), .11f, .04f, .12f, 6, i % 2 ? ROSE : 0xffd9c0);
    }
    if (g->p.wild & (BEAT_QUARRY << LONG_TOM)) {
        const Encounter *n = encounters + QUARRY_FOES + LONG_TOM;
        stack(n->x, n->z);
        for (int k = -1; k <= 1; k += 2)
            limb((V){n->x + .5f * k, 0, n->z - .7f}, (V){n->x + .2f * k, 1.5f, n->z - .5f}, .05f, .05f, 5, 0xb9824c);
    }
    if (g->p.wild & (BEAT_QUARRY << LAMPWICK)) {
        const Encounter *n = encounters + QUARRY_FOES + LAMPWICK;
        for (int i = 0; i < 6; i++) {
            float x = n->x + .7f * sinf(i * 1.05f), z = n->z + .7f * cosf(i * 1.05f);
            taper(x, 0, z, .06f, .05f, .2f, 5, THORN);
            taper(x, .18f, z, .16f, .02f, .13f, 7, 0x356e8c);
        }
    }
    thornArch(sites[WILD_OUT].x, 0, sites[WILD_OUT].z - 1.6f, false);
    if (!huntsPaid(&g->p) || huntsPaid(&g->p) < QUARRIES) {
        for (int i = 0; i < 5; i++) // Shut, by the look of it for a very long time.
            limb((V){-1.2f + .6f * i, 0, 26.7f}, (V){1.2f - .6f * i, 2.7f, 26.7f}, .12f, .1f, 5, i % 2 ? OLDBARK : 0x59404e);
    }
    thornArch(0, 0, 27.3f, true);
}

// A second set of boughs grows across the ribs. Their pointed leaves
// pick out the broken edge against a blue gap in the upper canopy.
static void courtSprig(V p, float yaw, float scale, int seed) {
    float dx = cosf(yaw) * scale, dz = sinf(yaw) * scale;
    for (int i = 0; i < 5; i++) {
        float s = i % 2 ? 1 : -1, along = i * .19f, width = (.71f - .072f * i) * s;
        V a = {p.x + along * dx, p.y + .24f * along, p.z + along * dz},
          b = {a.x + dx * .48f - dz * width, a.y - .24f * scale + .094f * s,
               a.z + dz * .48f + dx * width};
        V c = {(a.x + b.x) * .5f, (a.y + b.y) * .5f, (a.z + b.z) * .5f};
        V l = {c.x + .183f * dx * s, c.y + .183f * scale, c.z + .183f * dz * s};
        V r = {c.x - .193f * dx * s, c.y - .096f * scale, c.z - .193f * dz * s};
        Color leaf = (seed + i) % 5 ? 0x375061 : 0x66736c;
        tri(a, l, b, leaf);
        tri(a, r, b, shade(leaf, .67f));
    }
    limb(p, (V){p.x + .83f * dx, p.y + .218f, p.z + .83f * dz}, .067f, .019f, 4, 0x594354);
}
static void midnightCourt(void) {
    for (int i = 0; i < 36; i++) {
        float a = i * PI / 18, b = (i + 1) * PI / 18;
        V l = {21 * sinf(a), .18f, 23 * cosf(a)}, r = {21 * sinf(b), .18f, 23 * cosf(b)};
        // A fading band of evening, well behind the roots.
        int first = nv;
        quad(l, r, (V){r.x, 9.1f, r.z}, (V){l.x, 9.1f, l.z}, 0x403958);
        for (int n = first; n < nv; n++)
            if (verts[n].y > 8) {
                verts[n].r = 27;
                verts[n].g = 25;
                verts[n].b = 47;
            }
        for (int k = 0; k < 3; k++) {
            float t = (k + .312f) * .296f;
            V base = {l.x * (1 - t) + r.x * t, .34f, l.z * (1 - t) + r.z * t};
            float h = 2.37f + 1.87f * sinf(9 * i + 4 * k);
            V end = {.901f * base.x, h + 1.32f, .9f * base.z};
            V v = {1.13f * cosf(a), 0, -1.13f * sinf(a)};
            tri((V){base.x - v.x, base.y, base.z - v.z}, end,
                (V){base.x + v.x, base.y, base.z + v.z}, k ? 0x24253d : 0x1f2939);
        }
        float h = 5.307f + .725f * sinf(7 * a);
        V p = {13.75f * sinf(a), h, 15.8f * cosf(a)};
        V q = {13.75f * sinf(b), 5.307f + .725f * sinf(7 * b), 15.8f * cosf(b)};
        limb(p, q, .207f, .176f, 5, 0x503747);
        courtSprig(p, -a, 1.14f, i);
        V tip = {p.x * .919f, p.y - .969f, p.z * .915f};
        limb(p, tip, .172f, .009f, 4, i % 5 ? 0x93716b : 0xe5a967);
        if (i % 3 == 0) {
            V far = {p.x * .969f, p.y - 1.217f, p.z * .974f};
            limb(p, far, .041f, .019f, 4, 0x594354);
            courtSprig(far, PI - a, .74f, i);
        }
    }
    // Seven living points behind the seat. Keep a gap round the King's
    // face and his own little crown, even when he sits down.
    for (int i = -3; i <= 3; i++) {
        V base = {.62f * i, 3.6f - .3f * abs(i), 16.4f};
        V elbow = {i * .97f, 4.47f - .45f * abs(i), 16.72f};
        V end = {i * 1.119f, elbow.y + .891f + (i % 2 ? 0 : .378f), 16.347f};
        limb(base, elbow, .13f, .179f, 6, 0x794659);
        limb(elbow, end, .187f, .009f, 5, 0xd8a15d);
        courtSprig(elbow, i < 0 ? PI : 0, .672f, i + 4);
        if (i > -3) {
            V prev = {.97f * (i - 1), 4.47f - .45f * abs(i - 1), 16.72f};
            limb(elbow, prev, .107f, .124f, 5, 0x825558);
        }
    }
}
void thornHall(void) {
    midnightCourt();
    int first = nv;
    for (int j = 0; j < 22; j++)
        for (int i = 0; i < 18; i++) {
            float x = -18 + 2.f * i, z = -22 + 2.f * j;
            quad((V){x, 0, z}, (V){x + 2, 0, z}, (V){x + 2, 0, z + 2}, (V){x, 0, z + 2}, 0x4b3f52);
        }
    for (int i = first; i < nv; i++) {
        float x = verts[i].x, z = verts[i].z, m = .9f + .07f * sinf(x * 1.7f + z) + .06f * sinf(z * 2.3f - x);
        Color c = shade(blend(0x5e4a62, 0x3d3348, clamp((dist(x, z - 4) - 5) * .12f, 0, 1)), m);
        verts[i].r = c >> 16;
        verts[i].g = c >> 8;
        verts[i].b = c;
    }
    first = nv; // A gold sun let into the floor, worn away in the middle by pacing
    for (int i = 0; i < 40; i++) {
        float a = i * PI / 20, b = a + PI / 25;
        for (int k = 0; k < 2; k++) {
            float r = k ? 7.6f : 4.2f;
            quad((V){r * sinf(a), .02f, 4 + r * cosf(a)}, (V){(r + .16f) * sinf(a), .02f, 4 + (r + .16f) * cosf(a)},
                 (V){(r + .16f) * sinf(b), .02f, 4 + (r + .16f) * cosf(b)}, (V){r * sinf(b), .02f, 4 + r * cosf(b)}, 0xb98a48);
        }
    }
    for (int i = 0; i < courtHedgeCount - 1; i++)
        hedgerow(courtHedges + i, i, 0, .9f);
    edges(15, 18, 1);
    for (int i = 0; i < 18; i++) { // Roots as thick as houses, meeting overhead
        float a = i * 2 * PI / 18, x = 18.6f * sinf(a), z = 21.4f * cosf(a);
        if (fabsf(x) < 2.6f && z < 0)
            continue;
        V p = {x, 0, z};
        for (int k = 1; k <= 4; k++) {
            float u = k / 4.f;
            V n = {x * (1 - .72f * u * u), 7.8f * sinf(u * 1.45f), z * (1 - .72f * u * u)};
            limb(p, n, .85f - .15f * k, .7f - .15f * k, 6, i % 2 ? OLDBARK : 0x4a3646);
            if (k < 4)
                limb(n, (V){n.x * .93f, n.y - .7f, n.z * .93f}, .13f, .008f, 4, THORN);
            p = n;
        }
    }
    for (int i = 0; i < courtStoneCount; i++) {
        float x = courtStones[i].x, z = courtStones[i].z;
        taper(x, 0, z, .95f, .8f, .4f, 8, 0x6f6378);
        taper(x, .4f, z, .72f, .66f, 2.5f, 8, 0x83768c);
        taper(x, 2.9f, z, .9f, .8f, .35f, 8, 0x6f6378);
        for (int k = 0; k < 5; k++) // Every scratch is one night.
            for (int s = -1; s <= 1; s += 2)
                limb((V){x + .13f * k - .26f, .9f + .5f * (k % 2), z + .7f * s}, (V){x + .13f * k - .24f, 1.3f + .5f * (k % 2), z + .69f * s}, .016f, .016f, 3, PALE);
        limb((V){x, 3.2f, z}, (V){x * 1.3f, 6, z * 1.2f}, .3f, .16f, 6, 0x4a3646);
    }
    box3(0, 0, COURT_LINE - .9f, 3, .045f, .13f, 0xc98d43);
    first = nv;
    box3(0, .045f, COURT_LINE - .9f, 2.96f, .015f, .05f, LAMPGOLD);
    aglow(first);
    const Site *l = sites + COURT_LAMP;
    woodLamp(l->x, l->z - 1.1f, 2.1f);
    taper(l->x + .7f, 0, l->z - .8f, .13f, .11f, .34f, 8, 0x4c7a86);
    const Site *o = sites + KEEP_ORDER;
    box3(o->x, 0, o->z - 1.25f, 1, 2, .3f, 0x59404e);
    box3(o->x, .5f, o->z - .94f, .8f, 1.2f, .02f, 0xd8c39a);
    for (int i = 0; i < 4; i++)
        box3(o->x - .06f * (i == 3) * 3, 1.5f - .22f * i, o->z - .91f, i == 3 ? .36f : .6f, .06f, .01f, 0x402f39);
    rune(RUNE_SUN, (V){o->x, .74f, o->z - .9f}, .13f, true, 0xc4473a);
    first = nv; // Old lanterns in the roots, still lit for somebody
    for (int i = 0; i < 6; i++) {
        float a = i * PI / 3 + .52f, x = 12.4f * sinf(a), z = 2 + 13 * cosf(a);
        limb((V){x, 6, z}, (V){x, 4.1f, z}, .02f, .02f, 3, 0x59404e);
        taper(x, 3.7f, z, .2f, .26f, .4f, 7, i % 2 ? 0xffa8b8 : LAMPGOLD);
    }
    aglow(first);
    thornArch(0, 0, -19.4f, false);
    // A throne that grew.
    box3(0, 0, 15.6f, 1.4f, .7f, .6f, 0x59404e);
    for (int i = -3; i <= 3; i++)
        limb((V){.4f * i, .3f, 16}, (V){.62f * i, 3.6f - .3f * abs(i), 16.4f}, .22f, .04f, 5, i % 2 ? OLDBARK : 0x59404e);
}
// Sitting down, with the crown on his knees.
static void resting(float t) {
    Enemy still = {.yaw = PI, .state = RECOVER};
    king(&still, (V){0, 0, 15.5f}, t * .5f, 0, true);
}
void courtScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    const Enemy *k = g->enemy + KING_FOE;
    kingRopes = k->hp > 0 ? cordsLeft(g) : 0;
    for (int n = CORD_FOES; n < COURT_GANG; n++) { // What's holding him up
        const Enemy *c = g->enemy + n;
        if (c->hp <= 0 || k->hp <= 0)
            continue;
        V a = {c->x, 1.5f, c->z}, b = {k->x, 1.9f, k->z};
        int first = nv;
        for (int i = 0; i < 9; i++) {
            float u = i / 9.f, v = (i + 1) / 9.f, dip = c->flash ? .3f : .08f * sinf(t * 3 + n);
            V from = {a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u - (1.1f + dip) * sinf(u * PI) * .7f, a.z + (b.z - a.z) * u};
            V to = {a.x + (b.x - a.x) * v, a.y + (b.y - a.y) * v - (1.1f + dip) * sinf(v * PI) * .7f, a.z + (b.z - a.z) * v};
            limb(from, to, .05f, .05f, 4, i % 2 ? 0xd0465a : 0xffc64a);
        }
        aglow(first);
    }
    if (p->court & SENT_WORD) {
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 6; i++) {
                float a = i * .27f, b = a + .27f;
                limb((V){2.2f * s * cosf(a), 3.4f * sinf(a), 14.6f}, (V){2.2f * s * cosf(b), 3.4f * sinf(b), 14.6f}, .4f - .02f * i, .38f - .02f * i, 7, i % 2 ? LEAFGREEN : LEAFLIT);
                for (int k = 0; k < 3; k++)
                    taper(2.2f * s * cosf(a) + .3f * sinf(k * 2.1f + i), 3.4f * sinf(a) + .16f * k, 14.24f + .08f * k, .17f, .06f, .16f, 6, k ? ROSE : 0xffd9c0);
            }
        float z = fmodf(t * .3f, 1);
        int first = nv; // Zzz
        for (int i = 0; i < 3; i++) {
            float u = fmodf(z + i / 3.f, 1), x = .9f + .5f * u, y = 1.8f + 1.5f * u, s = .07f + .08f * u;
            limb((V){x - s, y + s, 14}, (V){x + s, y + s, 14}, .02f, .02f, 3, PALE);
            limb((V){x + s, y + s, 14}, (V){x - s, y - s, 14}, .02f, .02f, 3, PALE);
            limb((V){x - s, y - s, 14}, (V){x + s, y - s, 14}, .02f, .02f, 3, PALE);
        }
        aglow(first);
    } else if ((p->court & BEAT_KING) && !k->fading)
        resting(t);
    int first = nv;
    for (int i = 0; i < 14; i++) { // Petals, or what will be
        float u = fmodf(t * .06f + i * .37f, 1), x = 11 * sinf(i * 2.4f + u), z = 3 + 12 * cosf(i * 1.7f);
        taper(x, 5 * (1 - u), z, .05f, .02f, .03f, 4, p->court & SENT_WORD ? ROSE : 0x9a6f8c);
    }
    aglow(first);
}

// At Owlhold. A book on a stand, and a board behind it with four pegs.
void huntStand(const Game *g) {
    const Save *p = &g->p;
    float x = sites[HUNT_BOOK].x, z = sites[HUNT_BOOK].z - .9f, t = g->poseTime * DT;
    limb((V){x, 0, z}, (V){x, .95f, z}, .11f, .08f, 6, 0x7a4c3a);
    taper(x, 0, z, .34f, .2f, .1f, 8, 0x6b4030);
    for (int k = -1; k <= 1; k += 2) {
        quad((V){x, 1, z + .26f}, (V){x + .44f * k, 1.04f, z + .24f}, (V){x + .44f * k, 1.32f, z - .22f}, (V){x, 1.28f, z - .2f}, 0xf2e2b8);
        quad((V){x, 1.28f, z - .2f}, (V){x + .44f * k, 1.32f, z - .22f}, (V){x + .44f * k, 1.04f, z + .24f}, (V){x, 1, z + .26f}, 0xf2e2b8);
        for (int i = 0; i < 4; i++) {
            float u = .16f + .17f * i, y = 1.03f + .29f * u, v = z + .26f - .48f * u;
            bool tick = k > 0 && (i < QUARRIES ? keepsake(p, QUARRIES - 1 - i) : p->court & PAID_KING);
            box3(x + .21f * k, y, v, .14f, .012f, .012f, tick ? 0xc4473a : 0x7a6a5a);
        }
    }
    box3(x, .94f, z, .5f, .05f, .24f, 0x7a4c3a);
    float w = z - .75f; // The board
    box3(x, 1.62f, w, 1.5f, 1, .05f, 0x8a5a3e);
    box3(x, 2.62f, w, 1.58f, .08f, .08f, 0xc98d43);
    box3(x, 1.56f, w, 1.58f, .08f, .08f, 0xc98d43);
    for (int i = 0; i < 4; i++)
        limb((V){x - 1.08f + .72f * i, 2.4f, w}, (V){x - 1.08f + .72f * i, 2.44f, w + .16f}, .035f, .03f, 5, 0xffc64a);
    float y = 2.32f, f = w + .14f;
    if (keepsake(p, RATTLEBRIAR)) { // Spoons on a string
        float u = x - 1.08f;
        for (int i = -1; i <= 1; i++) {
            limb((V){u, y + .08f, f}, (V){u + .12f * i, y - .28f, f}, .014f, .014f, 4, 0xaab6c0);
            limb((V){u + .12f * i, y - .28f, f}, (V){u + .13f * i, y - .42f, f}, .06f, .04f, 6, 0xdde6ea);
        }
    }
    if (keepsake(p, LAMPWICK)) {
        float u = x - .36f;
        int first = nv;
        taper(u, y - .36f, f, .12f, .16f, .3f, 7, 0x9fe0f2);
        aglow(first);
        taper(u, y - .06f, f, .19f, .04f, .16f, 7, 0x59606e);
    }
    if (keepsake(p, LONG_TOM)) {
        float u = x + .36f;
        taper(u, y - .34f, f + .04f, .3f, .28f, .05f, 10, 0x2d2836);
        taper(u, y - .3f, f + .04f, .17f, .2f, .38f, 10, 0x2d2836);
        taper(u, y - .28f, f + .04f, .18f, .18f, .07f, 10, 0xd8553f);
    }
    if (p->court & PAID_KING) {
        float u = x + 1.08f;
        for (int i = 0; i < 10; i++) {
            float a = i * PI / 5, b = a + PI / 5, r = .21f;
            limb((V){u + r * sinf(a), y - .14f + r * cosf(a), f}, (V){u + r * sinf(b), y - .14f + r * cosf(b), f}, .035f, .035f, 4, LEAFLIT);
            if (i % 2)
                taper(u + r * sinf(a), y - .19f + r * cosf(a), f + .03f, .06f, .025f, .08f, 5, i % 4 == 1 ? ROSE : 0xffd9c0);
        }
    } else if (huntsPaid(p) == QUARRIES) {
        int first = nv; // One peg left
        limb((V){x + 1.08f, 2.4f, w + .1f}, (V){x + 1.08f, 2.44f, w + .2f}, .05f + .012f * sinf(t * 3), .05f, 5, 0xffe08a);
        aglow(first);
    }
}
