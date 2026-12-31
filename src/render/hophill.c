#include "animal.h"
#include "callroom.h"
#include "dungeon.h"
#include "expression.h"
#include "manners.h"
#include "rig.h"
#include "thicket.h"
#include "interface.h"

// Hop Hill, where dragons learn to fly. It's the highest bit of the valley, so
// there's nothing round it but air. The rules are in src/game/hophill.c.
enum {
    GRASSY = 0x86c766, GRASSLIT = 0xa3da78, GRASSDIM = 0x6fb05c, TRODDEN = 0xc9cf86, FARGREEN = 0x79b87c, FARGOLD = 0xd9cf7e, FARBLUE = 0x7fb0b8, PLANKY = 0xb98452, PLANKLIT = 0xd3a067, PLANKDIM = 0x8a5e3e,
    POSTRED = 0xd9503f, CREAMY = 0xfaf0d8, HUTROOF = 0x3f9a94, HUTDIM = 0x2f7c7a, CLOCKY = 0xfbfdff, STALKY = 0x9cc47c, SOCKY = 0xff8a3c, POND = 0x5fb4d8, PONDLIT = 0x93d8ee, LEAFY = 0x5fa850, LEAFGLOW = 0x7cc263, BARKY = 0x8a6248, STRAWS = 0xeac878
};
static const Guest billowLook = {4, 2, 1, 5, 3, POST_RIDER};

static float speck(int i) {
    float v = sinf(i * 51.37f + 2.1f) * 43758.547f;
    return v - floorf(v);
}
static void disc(float x, float y, float z, float wide, float deep, int n, Color c) {
    for (int i = 0; i < n; i++) {
        const float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
        tri((V){x, y, z}, (V){x + wide * sinf(a), y, z + deep * cosf(a)}, (V){x + wide * sinf(b), y, z + deep * cosf(b)}, c);
    }
}
static void clump(float x, float y, float z, float r, int seed) {
    for (int k = 0; k < 5; k++) {
        const float a = k * 1.257f + seed;
        ball((V){x + .55f * r * sinf(a), y + .25f * r * (k % 2), z + .55f * r * cosf(a)}, .62f * r, k % 2 ? LEAFGLOW : LEAFY);
    }
    ball((V){x, y + .5f * r, z}, .66f * r, LEAFGLOW);
}

// ---- What never changes
static void hilltop(void) {
    enum { ROUND = 40, RINGS = 9 };
    const int first = nv;
    for (int j = 0; j < RINGS; j++)
        for (int i = 0; i < ROUND; i++) {
            const float a = 2 * PI * i / ROUND, b = 2 * PI * (i + 1) / ROUND, r = (j + 1.f) / RINGS, q = (float)j / RINGS, w = HILL_WIDE + 1.6f, d = HILL_DEEP + 1.6f;
            V p = {q * w * sinf(a), 0, q * d * cosf(a)}, s = {r * w * sinf(a), 0, r * d * cosf(a)}, t = {r * w * sinf(b), 0, r * d * cosf(b)}, u = {q * w * sinf(b), 0, q * d * cosf(b)};
            if (j)
                quad(p, s, t, u, GRASSY);
            else
                tri(p, s, t, GRASSY);
        }
    for (int i = first; i < nv; i++) { // A path up the middle, where everybody's run at it
        const float x = verts[i].x, z = verts[i].z, path = clamp(1.7f - fabsf(x - .9f * sinf(z * .22f)) * .8f, 0, 1) * clamp((z + 22) * .5f, 0, 1);
        const float patch = speck((int)floorf(x * 1.3f + 50) * 31 + (int)floorf(z * 1.3f + 50) * 17); // Longer here, nibbled there
        const Color turf = blend(blend(GRASSY, GRASSLIT, .5f + .5f * sinf(x * .41f + z * .37f)), patch > .5f ? GRASSDIM : 0xb4e283, .55f * fabsf(patch - .5f) * 2);
        const Color c = blend(turf, TRODDEN, .75f * path);
        verts[i].r = c >> 16, verts[i].g = c >> 8, verts[i].b = c;
    }
    for (int i = 0; i < ROUND; i++) { // Over the edge, and a long way down
        const float a = 2 * PI * i / ROUND, b = 2 * PI * (i + 1) / ROUND + .002f, w = HILL_WIDE + 1.6f, d = HILL_DEEP + 1.6f;
        const Color c = i % 2 ? GRASSDIM : 0x68a856;
        quad((V){w * sinf(a), 0, d * cosf(a)}, (V){w * 1.5f * sinf(a), -7, d * 1.5f * cosf(a)}, (V){w * 1.5f * sinf(b), -7, d * 1.5f * cosf(b)}, (V){w * sinf(b), 0, d * cosf(b)}, c);
    }
}
static void valley(void) { // Somebody else's fields, all the way to the hills
    static const Color crops[] = {FARGREEN, FARGOLD, 0x8fc487, 0xb7c97c, 0x6fae84, 0xe0b978};
    for (int j = 0; j < 9; j++)
        for (int i = 0; i < 9; i++) {
            const float x = -63 + 14.f * i, z = -63 + 14.f * j;
            if (dist(x + 7, z + 7) > 68)
                continue;
            quad((V){x, -9, z}, (V){x, -9, z + 14}, (V){x + 14, -9, z + 14}, (V){x + 14, -9, z}, crops[(i * 5 + j * 3 + i * j) % COUNT(crops)]);
        }
    for (int k = 0; k < 2; k++) // Hills, and some more hills behind them
        for (int i = 0; i < 40; i++) {
            const float a = i * 2 * PI / 40 + .07f * k, b = a + 2 * PI / 40, r = 56 + 9 * k, base = -7.4f + 2.6f * k;
#define RIDGE_UP(n) (base + 1.7f * sinf(((n) % 40) * (k ? 1.1f : .79f) * 2 * PI / 6.2832f + k) + 1.1f * speck((n) % 40 + 50 * k))
            quad((V){(r - 6) * sinf(a), -10, (r - 6) * cosf(a)}, (V){r * sinf(a), RIDGE_UP(i), r * cosf(a)}, (V){r * sinf(b), RIDGE_UP(i + 1), r * cosf(b)}, (V){(r - 6) * sinf(b), -10, (r - 6) * cosf(b)}, k ? i % 2 ? FARBLUE : 0x86b9bf : i % 2 ? 0x6fae84 : 0x7ab98a);
#undef RIDGE_UP
        }
    // Home, from the back. It looks as though you could pick it up
    for (int i = 0; i < 9; i++) {
        const float x = -9 + 4.6f * (i % 5) + 2 * speck(i), z = -42 - 5 * (i / 5) - 3 * speck(i + 9);
        box3(x, -9, z, .9f, 1.3f, .8f, CREAMY);
        taper(x, -7.7f, z, 1.5f, .1f, 1.2f, 4, i % 3 == 0 ? 0x4f86c0 : i % 3 == 1 ? 0xd9705a : 0x8a9f5a);
    }
    box3(6, -9, -39, .8f, 5, .8f, 0xe8d8bc); // And the bell
    taper(6, -4, -39, 1.3f, .1f, 1.5f, 4, 0x4f86c0);
    for (int i = 0; i < 22; i++) {
        const float a = i * .83f, r = 34 + 20 * speck(i + 40);
        taper(r * sinf(a), -9, r * cosf(a), .9f, .2f, 2.6f, 5, i % 2 ? 0x5a9a68 : 0x6cab6c);
    }
}
static void topStep(void) { // Four steps and a plank. Everybody's first go was off here
    const HillPoint at = {0, 0, 17.6f, 2.5f};
    for (int k = 0; k < 4; k++) {
        const float r = 2.5f - .42f * k;
        taper(at.x, 1.05f * k, at.z, r, r - .06f, 1.05f, 12, k % 2 ? PLANKLIT : PLANKY);
        taper(at.x, 1.05f * k + .97f, at.z, r + .1f, r + .1f, .1f, 12, k % 2 ? POSTRED : CREAMY);
    }
    box3(at.x, 4.2f, at.z - 1.2f, .5f, .12f, 1.9f, PLANKLIT);
    for (int s = -1; s <= 1; s += 2) {
        limb((V){at.x + 1.05f * s, 4.2f, at.z + .5f}, (V){at.x + 1.05f * s, 6.6f, at.z + .5f}, .07f, .06f, 6, PLANKDIM);
        ball((V){at.x + 1.05f * s, 6.66f, at.z + .5f}, .13f, 0xffd25a);
    }
    for (int i = 0; i < 6; i++) { // UP, on a banner
        const float u = -1.05f + .35f * i;
        quad((V){at.x + u + .35f, 6.4f, at.z + .5f}, (V){at.x + u + .35f, 5.6f, at.z + .5f}, (V){at.x + u, 5.6f, at.z + .5f}, (V){at.x + u, 6.4f, at.z + .5f}, i % 2 ? 0xffcf5a : POSTRED);
        quad((V){at.x + u, 6.4f, at.z + .5f}, (V){at.x + u, 5.6f, at.z + .5f}, (V){at.x + u + .35f, 5.6f, at.z + .5f}, (V){at.x + u + .35f, 6.4f, at.z + .5f}, i % 2 ? 0xffcf5a : POSTRED);
    }
    // Somebody's put a very small door in the bottom step
    box3(at.x - 2.44f, 0, at.z, .14f, .94f, .42f, PLANKDIM);
    box3(at.x - 2.5f, 0, at.z, .12f, .84f, .32f, 0x3f7fc2);
    box3(at.x - 2.63f, .42f, at.z, .012f, .06f, .14f, 0xffd25a); // For letters
    ball((V){at.x - 2.65f, .32f, at.z - .22f}, .035f, 0xffd25a);
    box3(at.x - 2.9f, 0, at.z, .22f, .03f, .34f, POSTRED); // And a mat
    box3(at.x - 2.62f, 1.12f, at.z, .03f, .26f, .2f, CREAMY); // An envelope, so you know what it is
    ball((V){at.x - 2.66f, 1.26f, at.z}, .05f, POSTRED);
    limb((V){at.x - 2.45f, .96f, at.z + .52f}, (V){at.x - 2.72f, 1.02f, at.z + .52f}, .025f, .025f, 4, PLANKDIM);
    ball((V){at.x - 2.72f, .93f, at.z + .52f}, .07f, 0xffc86a);
    for (int s = -1; s <= 1; s += 2) // A ladder, for people
        limb((V){at.x + 2.62f, 0, at.z + .28f * s}, (V){at.x + 1.35f, 4.4f, at.z + .28f * s}, .05f, .05f, 5, PLANKDIM);
    for (int k = 1; k < 9; k++)
        limb((V){at.x + 2.62f - .141f * k, .49f * k, at.z - .28f}, (V){at.x + 2.62f - .141f * k, .49f * k, at.z + .28f}, .035f, .035f, 4, PLANKLIT);
}
static void hut(void) { // Round, so that nobody can fly into a corner
    const float x = -6.8f, z = -14.6f, to = atan2f(6.8f, 5);
    taper(x, 0, z, 1.95f, 1.85f, 2.3f, 14, CREAMY);
    taper(x, 0, z, 2, 1.98f, .3f, 14, 0x9aa0b0);
    taper(x, 2.2f, z, 2.5f, .25f, 1.7f, 14, HUTROOF);
    taper(x, 2.75f, z, 1.85f, 1.76f, .09f, 14, HUTDIM);
    ball((V){x, 3.95f, z}, .2f, 0xffd25a);
    const float s = sinf(to), c = cosf(to);
#define AT(u, y, out) ((V){x + (out) * s + (u) * c, y, z + (out) * c - (u) * s})
    quad(AT(.45f, 0, 1.97f), AT(.45f, 1.75f, 1.92f), AT(-.45f, 1.75f, 1.92f), AT(-.45f, 0, 1.97f), POSTRED);
    quad(AT(-.45f, 0, 1.97f), AT(-.45f, 1.75f, 1.92f), AT(.45f, 1.75f, 1.92f), AT(.45f, 0, 1.97f), POSTRED);
    ball(AT(.3f, .9f, 2.0f), .06f, 0xffd25a);
    for (int k = -1; k <= 1; k += 2) { // Two round windows
        const float a = to + .75f * k;
        const V m = {x + 1.88f * sinf(a), 1.35f, z + 1.88f * cosf(a)}, out = {x + 1.98f * sinf(a), 1.35f, z + 1.98f * cosf(a)};
        limb(m, out, .36f, .36f, 10, PLANKY);
        limb(m, (V){x + 2 * sinf(a), 1.35f, z + 2 * cosf(a)}, .28f, .28f, 10, 0x9fdcf0);
    }
#undef AT
    // A dragon on the roof, for the wind. It's pointing at lunch
    limb((V){x, 3.9f, z}, (V){x, 4.9f, z}, .03f, .03f, 4, 0x4a4456);
    limb((V){x - .5f, 4.75f, z}, (V){x + .4f, 4.75f, z}, .05f, .12f, 5, 0xffb23c);
    limb((V){x + .4f, 4.78f, z}, (V){x + .65f, 4.86f, z}, .1f, .05f, 5, 0xffb23c);
    tri((V){x - .2f, 4.8f, z}, (V){x + .1f, 4.8f, z}, (V){x - .15f, 5.25f, z}, 0xff8a3c);
    tri((V){x + .1f, 4.8f, z}, (V){x - .2f, 4.8f, z}, (V){x - .15f, 5.25f, z}, 0xff8a3c);
}
static void bench(void) { // A deck chair, and tea on a crate
    const float x = -5, z = -11.2f;
    box3(-2.3f, 0, -14.2f, .32f, .55f, .32f, PLANKY);
    taper(-2.3f, .56f, -14.2f, .11f, .14f, .16f, 8, 0x5fa9d0);
    for (int s = -1; s <= 1; s += 2) {
        limb((V){x + .4f * s, 0, z - .45f}, (V){x + .4f * s, 1.05f, z + .5f}, .035f, .035f, 5, PLANKDIM);
        limb((V){x + .4f * s, 0, z + .4f}, (V){x + .4f * s, .55f, z - .4f}, .035f, .035f, 5, PLANKDIM);
    }
    for (int i = 0; i < 5; i++) {
        const float u = i / 5.f, v = (i + 1) / 5.f;
#define SEAT(k) ((V){x, .5f + .55f * (k) - .5f * sinf(PI * (k)) * .55f, z - .4f + .9f * (k)})
        const V p = SEAT(u), q = SEAT(v);
#undef SEAT
        const Color c = i % 2 ? CREAMY : 0x5fa9d0;
        quad((V){p.x - .38f, p.y, p.z}, (V){q.x - .38f, q.y, q.z}, (V){q.x + .38f, q.y, q.z}, (V){p.x + .38f, p.y, p.z}, c);
        quad((V){p.x + .38f, p.y, p.z}, (V){q.x + .38f, q.y, q.z}, (V){q.x - .38f, q.y, q.z}, (V){p.x - .38f, p.y, p.z}, c);
    }
}
static void tallPost(void) { // Marks all the way up. They nearly all say the same thing
    const float x = 4.2f, z = -13.4f;
    box3(x, 0, z, .3f, 3.4f, .1f, CREAMY);
    box3(x, 0, z, .5f, .16f, .3f, PLANKDIM);
    taper(x, 3.4f, z, .3f, .02f, .35f, 4, POSTRED);
    for (int i = 0; i < 16; i++)
        box3(x - .16f + (i % 4 ? .06f : 0), .3f + .19f * i, z + .1f, i % 4 ? .07f : .13f, .025f, .012f, 0x4a4456);
    static const float marks[] = {.72f, .86f, 1.02f, 1.13f, 1.3f, 1.62f, 2.02f, 2.61f};
    for (int i = 0; i < COUNT(marks); i++)
        box3(x + .15f, marks[i], z + .105f, .1f, .035f, .012f, i == 7 ? 0xffc53d : i % 3 ? POSTRED : 0x3f78c8);
}
static void things(void) { // Whatever's holding on to them
    // One: a very good tree
    limb((V){13.6f, -.1f, -9.8f}, (V){13.9f, 3.2f, -10.1f}, .42f, .26f, 8, BARKY);
    limb((V){13.8f, 2.4f, -10}, (V){12.7f, 3.8f, -9.2f}, .16f, .1f, 6, BARKY);
    clump(13.9f, 4, -10.4f, 1.7f, 1);
    clump(12.4f, 4, -9.2f, 1.05f, 3);
    // Two: somebody made of straw
    const float x = 13.4f, z = -2;
    limb((V){x, 0, z}, (V){x, 1.9f, z}, .06f, .06f, 5, PLANKDIM);
    limb((V){x, 1.35f, z - .85f}, (V){x, 1.35f, z + .85f}, .05f, .05f, 5, PLANKDIM);
    taper(x, .6f, z, .4f, .24f, .85f, 9, 0x5f7fb8);
    ball((V){x, 1.85f, z}, .29f, STRAWS);
    taper(x, 2.03f, z, .46f, .44f, .05f, 11, BARKY);
    taper(x, 2.07f, z, .28f, .2f, .3f, 9, BARKY);
    for (int s = -1; s <= 1; s += 2) {
        limb((V){x, 1.35f, z + .25f * s}, (V){x, 1.3f, z + .8f * s}, .15f, .12f, 7, 0x5f7fb8);
        for (int k = -1; k <= 1; k++)
            limb((V){x, 1.3f, z + .78f * s}, (V){x + .1f * k, 1.2f, z + 1.02f * s}, .025f, .01f, 3, STRAWS);
    }
    // Three: a pond, with reeds
    disc(13.6f, .02f, 5.4f, 2.45f, 2.45f, 18, 0xcdbf8e);
    disc(13.6f, .035f, 5.4f, 2.2f, 2.2f, 18, POND);
    disc(13.1f, .045f, 5.9f, 1.1f, .9f, 14, PONDLIT);
    for (int i = 0; i < 9; i++) {
        const float a = .5f + i * .33f, px = 13.6f + 2.2f * sinf(a), pz = 5.4f + 2.2f * cosf(a), h = .8f + .5f * speck(i);
        limb((V){px, 0, pz}, (V){px + .1f, h, pz}, .03f, .02f, 3, STALKY);
        limb((V){px + .1f, h - .05f, pz}, (V){px + .11f, h + .2f, pz}, .05f, .045f, 5, BARKY);
    }
    // Four: a flagpole
    limb((V){12.6f, 0, 13}, (V){12.6f, 6.6f, 13}, .09f, .06f, 7, CREAMY);
    ball((V){12.6f, 6.7f, 13}, .14f, 0xffd25a);
    taper(12.6f, 0, 13, .4f, .3f, .22f, 9, 0x9aa0b0);
    // Five: a house for birds, with a chimney
    limb((V){6.9f, 0, -16.4f}, (V){6.9f, 2, -16.4f}, .07f, .07f, 5, PLANKDIM);
    box3(6.9f, 2, -16.4f, .34f, .5f, .3f, 0x5fa9d0);
    ball((V){6.75f, 2.26f, -16.08f}, .1f, 0x2a2438);
    taper(6.9f, 2.5f, -16.4f, .56f, .05f, .4f, 4, POSTRED);
}
static void lampBase(int i) {
    const HillPoint *k = hillLamps + i;
    limb((V){k->x, 0, k->z}, (V){k->x, 1.95f, k->z}, .08f, .06f, 6, 0x4f5a74);
    taper(k->x, 0, k->z, .24f, .14f, .16f, 8, 0x4f5a74);
    taper(k->x, 1.93f, k->z, .12f, .26f, .08f, 8, 0x4f5a74);
    for (int c = 0; c < 4; c++) {
        const float a = PI / 4 + c * PI / 2;
        limb((V){k->x + .22f * sinf(a), 2, k->z + .22f * cosf(a)}, (V){k->x + .2f * sinf(a), 2.55f, k->z + .2f * cosf(a)}, .02f, .02f, 4, 0x4f5a74);
    }
    taper(k->x, 2.55f, k->z, .32f, .05f, .24f, 8, HUTROOF);
}
// Where there's room for something to grow: off the path, and not under anything
static bool roomToGrow(float x, float z, float r) {
    return fabsf(x - .9f * sinf(z * .22f)) > 1.9f + r && !hillSolid(x, z, r, 0) && dist(x - 13.6f, z - 5.4f) > 2.9f;
}
static void tuft(float x, float z, float h, int seed) { // Five blades, all leaning their own way
    for (int k = 0; k < 5; k++) {
        const float a = k * 1.27f + seed, r = .05f + .09f * speck(seed + k), up = h * (.7f + .5f * speck(seed + 3 * k)), c = .045f * cosf(a), s = .045f * sinf(a);
        const V tip = {x + (r + .55f * up) * sinf(a), up, z + (r + .55f * up) * cosf(a)};
        const Color ink = k % 3 == 0 ? GRASSLIT : k % 3 == 1 ? GRASSDIM : 0x5fa24e;
        tri((V){x + r * sinf(a) - c, 0, z + r * cosf(a) + s}, (V){x + r * sinf(a) + c, 0, z + r * cosf(a) - s}, tip, ink);
    }
}
static void bloom(float x, float z, float h, float size, Color c, int seed) { // Petals in a cup, on a stalk with a leaf
    const V top = {x + .06f * sinf(seed), h, z + .06f * cosf(seed)};
    limb((V){x, 0, z}, top, .013f, .011f, 3, STALKY);
    tri((V){x, .3f * h, z}, (V){x + .1f * cosf(seed), .62f * h, z + .1f * sinf(seed)}, (V){x + .03f * sinf(seed), .5f * h, z}, LEAFY);
    for (int k = 0; k < 6; k++) {
        const float a = k * PI / 3 + seed, l = a - .46f, r = a + .46f;
        tri((V){top.x, top.y - .02f, top.z}, (V){top.x + size * sinf(l), top.y + .4f * size, top.z + size * cosf(l)}, (V){top.x + size * sinf(r), top.y + .4f * size, top.z + size * cosf(r)}, shade(c, .8f + .22f * (k % 2) - .05f * (k % 3)));
    }
    ball((V){top.x, top.y + .02f, top.z}, .3f * size, c == 0xffd84a ? 0xe08a2a : 0xffd84a);
}
static void flowers(void) {
    static const Color petal[] = {0xffffff, 0xffd84a, 0xff9ac0, 0xb9a4f0};
    for (int i = 0; i < 32; i++) { // In drifts, the way they grow, with their own grass
        const float a = i * 2.4f, r = .28f + .66f * sqrtf(speck(i)), x = HILL_WIDE * r * sinf(a), z = HILL_DEEP * r * cosf(a);
        for (int k = 0; k < 4; k++) {
            const float b = k * 1.9f + i, u = x + (.18f + .24f * k) * sinf(b), v = z + (.18f + .24f * k) * cosf(b);
            if (roomToGrow(u, v, .3f))
                bloom(u, v, .24f + .18f * speck(5 * i + k), .1f + .035f * speck(i + 9 * k), petal[(i + (k == 3)) % 4], i + 3 * k);
        }
        if (roomToGrow(x, z, .3f))
            tuft(x, z, .3f, 7 * i);
    }
    for (int i = 0; i < 150; i++) {
        const float a = i * 2.4f + 1.1f, r = .2f + .8f * sqrtf(speck(i + 200)), x = HILL_WIDE * r * sinf(a), z = HILL_DEEP * r * cosf(a);
        if (roomToGrow(x, z, .2f))
            tuft(x, z, .2f + .24f * speck(i + 230), i + 60);
    }
}
static void knolls(void) { // It isn't only flat grass with an edge
    for (int i = 0; i < 26; i++) { // Humps of turf, all round where it drops away
        const float a = i * 2 * PI / 26 + .1f * speck(i + 300), r = 1.045f + .03f * speck(i + 320), x = HILL_WIDE * r * sinf(a), z = HILL_DEEP * r * cosf(a), w = 1.1f + .8f * speck(i + 340);
        if (fabsf(x) < 6 && z < 0) // Not over the way in
            continue;
        taper(x, -.12f, z, w, .72f * w, .26f + .16f * speck(i + 360), 9, i % 2 ? GRASSY : 0x7bbd60);
        taper(x, .12f + .16f * speck(i + 360), z, .72f * w, .22f * w, .2f, 9, i % 2 ? GRASSLIT : GRASSY);
        tuft(x + .3f * w, z, .5f, i + 11);
    }
    for (int i = 0; i < 9; i++) { // Old gray stones, mostly underneath
        const float a = i * .698f + .35f, x = .985f * HILL_WIDE * sinf(a), z = .985f * HILL_DEEP * cosf(a), w = .3f + .34f * speck(i + 400);
        if (fabsf(x) < 5.6f && z < 0)
            continue;
        taper(x, -.1f, z, w, .74f * w, .34f + .3f * speck(i + 410), 6, 0x9aa3a8);
        taper(x, .24f + .3f * speck(i + 410), z, .74f * w, .3f * w, .15f, 6, 0xb9c2c4);
        ball((V){x + .6f * w, .05f, z + .5f * w}, .17f, 0x8b949c);
    }
    for (int i = 0; i < 34; i++) { // Small stones down both sides of the path
        const float z = -19 + 1.02f * (i / 2) + .3f * speck(i + 440), x = .9f * sinf(z * .22f) + (i % 2 ? 1 : -1) * (1.62f + .2f * speck(i + 460)), w = .1f + .08f * speck(i + 480);
        if (!hillSolid(x, z, .1f, 0))
            taper(x, -.03f, z, w, .6f * w, .1f + .05f * speck(i + 470), 6, i % 3 ? 0xcfcbb8 : 0xaab0ac);
    }
    static const HillPoint moles[] = {{-3.4f, 0, 5.6f, .42f}, {-4.3f, 0, 6.2f, .3f}, {-3.7f, 0, 6.9f, .22f}}; // Somebody's got the right idea
    for (int i = 0; i < COUNT(moles); i++) {
        const float r = moles[i].r;
        taper(moles[i].x, -.02f, moles[i].z, r, .62f * r, .3f * r, 9, 0x8a6248);
        taper(moles[i].x, .28f * r, moles[i].z, .62f * r, .12f * r, .32f * r, 9, 0xa87a58);
        for (int k = 0; k < 4; k++)
            ball((V){moles[i].x + 1.05f * r * sinf(k * 1.7f + i), .02f, moles[i].z + 1.05f * r * cosf(k * 1.7f + i)}, .05f, 0x9a6e50);
    }
    for (int i = 0; i < 17; i++) { // Round the pond, and what floats on it
        const float a = i * 2 * PI / 17, r = 2.36f + .12f * speck(i + 500);
        ball((V){13.6f + r * sinf(a), .02f, 5.4f + r * cosf(a)}, .15f + .1f * speck(i + 520), i % 3 ? 0xb9c2c4 : 0x9aa3a8);
    }
    static const float pads[][3] = {{12.5f, 4.6f, .3f}, {13, 4.2f, .22f}, {14.7f, 6.3f, .32f}, {14.3f, 6.8f, .2f}};
    for (int i = 0; i < COUNT(pads); i++) {
        taper(pads[i][0], .04f, pads[i][1], pads[i][2], 1.08f * pads[i][2], .035f, 9, i % 2 ? LEAFGLOW : LEAFY);
        if (i % 2 == 0) // A lily, wide open
            for (int k = 0; k < 7; k++) {
                const float a = k * 2 * PI / 7;
                limb((V){pads[i][0], .08f, pads[i][1]}, (V){pads[i][0] + .15f * sinf(a), .17f, pads[i][1] + .15f * cosf(a)}, .045f, .01f, 4, k % 2 ? 0xfff0f6 : 0xffc2da);
            }
    }
}
void hillGround(void) {
    hilltop();
    valley();
    topStep();
    hut();
    bench();
    tallPost();
    things();
    for (int i = 0; i < HILL_LAMPS; i++)
        lampBase(i);
    knolls();
    flowers();
    limb((V){-8.4f, 0, 16.6f}, (V){-8.4f, 4.9f, 16.6f}, .08f, .05f, 6, CREAMY);
    limb((V){1.9f, 0, -17.6f}, (V){1.9f, 1.05f, -17.6f}, .06f, .06f, 5, PLANKDIM); // An old board
    box3(1.9f, .75f, -17.6f, .7f, .72f, .05f, PLANKLIT);
    for (int i = 0; i < 4; i++)
        box3(1.9f, .87f + .14f * i, -17.66f, .5f - .1f * (i % 2), .03f, .012f, PLANKDIM);
    for (int s = -1; s <= 1; s += 2) { // Two steps and a rail
        limb((V){.95f * s, 0, -21}, (V){.95f * s, 1.5f, -21}, .1f, .08f, 6, PLANKY);
        for (int k = 0; k < 3; k++)
            limb((V){.95f * s, .4f + .4f * k, -21}, (V){5.2f * s, .4f + .4f * k, -20.4f}, .045f, .045f, 5, PLANKLIT);
        limb((V){5.2f * s, 0, -20.4f}, (V){5.2f * s, 1.45f, -20.4f}, .08f, .07f, 6, PLANKY);
    }
    box3(0, 0, -21, .85f, .3f, .55f, PLANKLIT);
}
// In the back yard, over by the west wall
void hillStile(void) {
    const float x = -YARD_WIDE + .5f, z = 1.5f;
    box3(x + .25f, 0, z, .3f, .32f, .7f, PLANKLIT);
    box3(x - .02f, .32f, z, .24f, .36f, .7f, PLANKY);
    for (int s = -1; s <= 1; s += 2) {
        limb((V){x + .1f, 0, z + .8f * s}, (V){x + .1f, 1.75f, z + .8f * s}, .08f, .07f, 6, PLANKDIM);
        ball((V){x + .1f, 1.82f, z + .8f * s}, .11f, 0xffd25a);
    }
    limb((V){x + .1f, 1.5f, z - .8f}, (V){x + .1f, 1.5f, z + .8f}, .035f, .035f, 5, PLANKLIT);
    for (int i = 0; i < 4; i++) { // A row of very small flags
        const float u = z - .55f + .37f * i;
        tri((V){x + .12f, 1.48f, u - .15f}, (V){x + .12f, 1.48f, u + .15f}, (V){x + .14f, 1.14f, u}, i % 2 ? POSTRED : HUTROOF);
        tri((V){x + .12f, 1.48f, u + .15f}, (V){x + .12f, 1.48f, u - .15f}, (V){x + .14f, 1.14f, u}, i % 2 ? POSTRED : HUTROOF);
    }
}

// ---- What moves
static void clockHead(const HillPoint *k, float t, int i, bool gone) { // The size of an armchair
    const float y = k->y + .16f * sinf(t * .9f + i * 1.7f), x = k->x + .14f * sinf(t * .6f + i);
    if (gone)
        return;
    limb((V){x + .1f, y - 1.5f, k->z}, (V){x, y - .1f, k->z}, .02f, .035f, 4, STALKY);
    ball((V){x, y, k->z}, .16f, 0xe8dcb0);
    for (int j = 0; j < 22; j++) {
        const float v = 1 - 2 * (j + .5f) / 22, a = j * 2.4f + .15f * t, r = sqrtf(1 - v * v);
        const V out = {r * sinf(a), v, r * cosf(a)}, tip = {x + .74f * out.x, y + .74f * out.y, k->z + .74f * out.z};
        limb((V){x, y, k->z}, tip, .008f, .006f, 3, CLOCKY);
        taper(tip.x, tip.y, tip.z, .02f, .12f, .07f, 5, CLOCKY);
    }
}
static void warmAir(const HillPoint *w, float t, bool flying) {
    const int first = nv;
    for (int i = 0; i < (flying ? 14 : 5); i++) {
        const float u = fmodf(t * .24f + speck(i + (int)(w->x * 3)), 1), a = i * 2.4f + 5 * u, r = w->r * (.35f + .5f * speck(i + 7));
        ball((V){w->x + r * sinf(a), .2f + 6.4f * u, w->z + r * cosf(a)}, .07f * sinf(PI * u) + .008f, i % 2 ? 0xffe9a0 : 0xffc98a);
    }
    aglow(first);
}
static void found(int k, V at, float t) { // The thing itself
    if (k == 0) {
        const V a = {at.x, at.y + .62f, at.z}, b = {at.x + .1f, at.y, at.z + .42f}, c = {at.x, at.y - .55f, at.z}, d = {at.x - .1f, at.y, at.z - .42f};
        tri(a, b, d, 0xff6f5a), tri(d, b, a, 0xff6f5a), tri(d, b, c, 0xffcf5a), tri(c, b, d, 0xffcf5a);
        for (int i = 0; i < 4; i++)
            limb((V){at.x + .06f * sinf(i + t), c.y - .22f * i, at.z}, (V){at.x + .06f * sinf(i + 1 + t), c.y - .22f * (i + 1), at.z}, .015f, .05f, 4, i % 2 ? 0x5fa9d0 : 0xff9ac0);
    } else if (k == 1) {
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 8; i++) {
                const float a = i * PI / 4, b = a + PI / 4;
                limb((V){at.x - .3f, at.y + .1f * sinf(a), at.z + .13f * s + .1f * cosf(a)}, (V){at.x - .3f, at.y + .1f * sinf(b), at.z + .13f * s + .1f * cosf(b)}, .02f, .02f, 4, 0xffc53d);
            }
    } else if (k == 2) {
        limb((V){at.x, at.y - .1f, at.z}, (V){at.x, at.y + .45f, at.z}, .15f, .17f, 8, 0xe0503f);
        limb((V){at.x, at.y - .05f, at.z}, (V){at.x - .3f, at.y - .08f, at.z}, .13f, .1f, 8, 0xe0503f);
        ball((V){at.x, at.y + .5f, at.z}, .13f, 0x6fc05a); // The frog
        for (int s = -1; s <= 1; s += 2)
            ball((V){at.x - .06f, at.y + .61f, at.z + .07f * s}, .045f, 0xf6f6d8), ball((V){at.x - .1f, at.y + .62f, at.z + .07f * s}, .02f, 0x1c1838);
    } else if (k == 3) {
        for (int s = -1; s <= 1; s += 2) {
            const float w = .06f * sinf(t * 3);
            quad((V){at.x, at.y, at.z}, (V){at.x + w, at.y - .75f, at.z + .1f * s}, (V){at.x + w, at.y - .75f, at.z + .5f * s}, (V){at.x, at.y, at.z + .42f * s}, 0xfff0f4);
            quad((V){at.x, at.y, at.z + .42f * s}, (V){at.x + w, at.y - .75f, at.z + .5f * s}, (V){at.x + w, at.y - .75f, at.z + .1f * s}, (V){at.x, at.y, at.z}, 0xffdfe8);
            limb((V){at.x + w, at.y - .75f, at.z + .08f * s}, (V){at.x + w, at.y - .75f, at.z + .52f * s}, .04f, .04f, 5, 0xff9ac0);
        }
        limb((V){at.x, at.y, at.z - .42f}, (V){at.x, at.y, at.z + .42f}, .03f, .03f, 5, 0xff9ac0);
    } else {
        taper(at.x, at.y, at.z, .3f, .12f, .12f, 11, 0xf08a9a);
        ball((V){at.x, at.y + .17f, at.z}, .07f, 0xffd25a);
    }
}
static void turnip(V at) {
    ball(at, .2f, 0xf4ecf4);
    ball((V){at.x, at.y + .08f, at.z}, .19f, 0xb868a8);
    for (int i = -1; i <= 1; i++)
        limb((V){at.x, at.y + .2f, at.z}, (V){at.x + .12f * i, at.y + .52f, at.z + .04f}, .02f, .045f, 4, LEAFGLOW);
}
static void windsock(const Game *g, float t) {
    const int phase = g->hill.wind % WIND_EVERY;
    const float wind = clamp((phase - (WIND_EVERY - WIND_BLOWS - 50)) / 40.f, 0, 1) * clamp((WIND_EVERY - phase) / 20.f, 0, 1);
    V from = {-8.4f, 4.75f, 16.6f};
    float r = .3f;
    for (int i = 0; i < 5; i++) {
        const float fall = (1 - wind) * 1.35f + (.1f + .1f * wind) * sinf(t * (3 + 7 * wind) - i);
        const V to = {from.x + .1f * sinf(t + i), from.y - .5f * sinf(fall), from.z - .5f * cosf(fall)};
        limb(from, to, r, r - .035f, 9, i % 2 ? CREAMY : SOCKY);
        from = to, r -= .035f;
    }
    if (wind <= 0)
        return;
    for (int i = 0; i < 16; i++) { // You can see it coming
        const float u = fmodf(t * .8f + speck(i + 60), 1), x = -4.5f - 11 * speck(i + 20), y = .7f + 2.4f * speck(i + 80), z = 18 - 34 * u;
        limb((V){x, y, z}, (V){x + .1f, y, z - 1.6f}, .004f, .016f * wind * sinf(PI * u) + .003f, 3, 0xf4fbff);
    }
}
static void lamps(const Game *g, float t) {
    const Save *p = &g->p;
    const int first = nv;
    for (int i = 0; i < HILL_LAMPS; i++) {
        const HillPoint *k = hillLamps + i;
        const bool lit = p->hop & (unsigned)LAMP_LIT << i;
        const float take = g->hill.taking[i] / (float)LAMP_TAKES, s = lit ? 1 : take > 0 ? 1 - .7f * take : 0;
        if (s <= 0) {
            limb((V){k->x, 2.02f, k->z}, (V){k->x, 2.2f, k->z}, .05f, .045f, 6, CREAMY);
            continue;
        }
        const float jump = .02f * sinf(t * 13 + i) + (lit ? 0 : .05f * sinf(t * 31));
        ball((V){k->x, 2.22f, k->z}, .13f * s, 0xffe08a);
        limb((V){k->x, 2.24f, k->z}, (V){k->x + jump, 2.24f + .3f * s, k->z}, .1f * s, .01f, 6, 0xffb23c);
    }
    aglow(first);
    for (int i = 0; i < HILL_LAMPS; i++)
        if (p->hop & (unsigned)LAMP_LIT << i)
            glowPool(HOP_HILL, hillLamps[i].x, hillLamps[i].z, 2.3f, 90, 0xffd27a);
}
void lampBreath(V from, V to, float u) { // Hardly a flame at all
    const int first = nv;
    for (int i = 0; i < 6; i++) {
        const float v = clamp(u * 1.4f - .08f * i, 0, 1);
        if (v > 0 && v < 1)
            ball(addV(scaleV(from, 1 - v), scaleV(to, v)), .035f + .07f * sinf(PI * v), i % 2 ? 0xffd25a : 0xff8a3c);
    }
    aglow(first);
}
void hillCinder(const Game *g, float t) {
    const Save *p = &g->p;
    const int area = p->area;
    const HillTrip *h = &g->hill;
    const int worn = finerOn(p, BELLWING_PLACE);
    if (g->page == HILL_TALL || (g->page == TALK && g->dialog == TALL_POST && p->hop & STOOD_TALL)) { // Heels against the post
        const bool grown = g->page == HILL_TALL ? !h->little : cinderGrown(p);
        const float pop = h->growing ? 1 + .12f * sinf(h->growing * .35f) * h->growing / (float)GROW_TICKS : 1;
        const Buddy b = {.active = true, .x = 4.2f, .z = -12.7f + (grown ? .25f : 0), .yaw = .12f * sinf(t * .8f), .settled = 1};
        bellwingGrown(grown);
        contact(area, b.x, b.z, grown ? .95f : .6f, grown ? .85f : .5f, 130);
        trailDrake(&b, area, 0, t, pop * (grown ? .93f + .024f * p->drakeBond : .516f + .027f * p->drakeBond), false, worn);
        bellwingGrown(cinderGrown(p));
        return;
    }
    const float size = cinderSize(p);
    contact(area, h->x, h->z, size, .85f * size, (int)(120 / (1 + .35f * h->y)));
    if (h->air) {
        drakeAloft((V){h->x, h->y, h->z}, h->yaw, t, size, renderRecovery(h->flap) / 30.f, h->bank, clamp(-h->vy * .22f, -.5f, .4f), worn);
        return;
    }
    const Buddy b = {.active = true, .x = h->x, .z = h->z, .yaw = h->yaw, .bank = .4f * h->bank, .settled = h->settled};
    trailDrake(&b, area, h->y - 1.05f * (1 - h->settled), t, size, false, worn);
    if (h->carrying) {
        const V paws = {h->x + .3f * sinf(h->yaw), h->y - .12f, h->z + .3f * cosf(h->yaw)};
        if (h->fetch == 2 && !h->turnip)
            turnip(paws);
        else
            found(h->fetch - 1, paws, t);
    }
    if (h->puff && h->puff < BREATH_TICKS - 8) {
        const HillPoint far = roadLampTop(h->target), *k = area == OLD_ROAD ? &far : hillLamps + h->target;
        lampBreath((V){h->x + .6f * size * sinf(h->yaw), h->y + 1.35f * size, h->z + .6f * size * cosf(h->yaw)}, (V){k->x, 2.3f, k->z}, 1 - h->puff / (float)(BREATH_TICKS - 8));
    }
    stats.actors++;
}
void hillScene(const Game *g) {
    const Save *p = &g->p;
    const float t = renderPose(g) * DT;
    const bool flying = g->page == HILL_GLIDE;
    if (flying || (p->hop & MET_BILLOW && !canGlide(p)))
        for (int i = 0; i < HILL_CLOCKS; i++)
            clockHead(hillClocks + i, t, i, flying ? g->hill.caught >> i & 1 : p->hop >> i & CLOCK_CAUGHT);
    for (int i = 0; i < WARM_SPOTS; i++)
        warmAir(warmSpots + i, t, flying);
    windsock(g, t);
    lamps(g, t);
    for (int i = 0; i < HILL_FINDS; i++) { // Not once she's got hold of it
        if (p->hop & (unsigned)FIND_FETCHED << i || (g->hill.carrying && g->hill.fetch == i + 1 && !(i == 1 && !g->hill.turnip)))
            continue;
        const HillPoint *k = hillFinds + i;
        static const float lift[HILL_FINDS][2] = {{-1.5f, 0}, {0, -.36f}, {0, -.42f}, {0, .1f}, {0, -.12f}};
        found(i, (V){k->x + lift[i][0], k->y + lift[i][1], k->z}, t);
    }
    figure(g, billowLook, (V){-3.6f, 0, -13.3f}, .5f, 6, 181);
    if (g->page != TALK || (g->dialog != PICNICKERS && g->dialog != WOBBLE && g->dialog != MUTTER_FOLK)) // She's behind you, looking over your shoulder
        hillCinder(g, t);
    kindRowScene(g, t);
    windHillScene(g, t);
}
bool hillCamera(const Game *g) {
    const HillTrip *h = &g->hill;
    if (g->p.area != HOP_HILL)
        return false;
    if (g->page == HILL_GLIDE) { // Just behind, and a bit above
        const float r = 3.7f + 1.1f * cinderSize(&g->p), a = h->yaw - .22f * h->bank;
        eye = (V){h->x - r * sinf(a), fmaxf(.9f, h->y + 1.75f), h->z - r * cosf(a)};
        yaw = a;
        pitch = .24f;
        return true;
    }
    if (g->page == HILL_TALL || (g->page == TALK && g->dialog == TALL_POST)) {
        eye = (V){5.7f, 1.75f, -8.5f};
        yaw = atan2f(4.2f - eye.x, -13.2f - eye.z);
        pitch = g->page == TALK ? .36f : .1f; // There's a page along the bottom
        return true;
    }
    if (g->page == TALK && g->dialog == BILLOW) {
        const float a = atan2f(-3.6f - g->p.x, -13.3f - g->p.z) + .42f;
        eye = (V){-3.6f - 2.1f * sinf(a), 1.62f, -13.3f - 2.1f * cosf(a)};
        yaw = a;
        pitch = .28f;
        return true;
    }
    return false;
}

// ---- Two pages
void hillPanel(const Game *g) {
    const HillTrip *h = &g->hill;
    if (g->page == HILL_TALL) {
        const bool now = cinderGrown(&g->p);
        char name[7];
        nameText(petName(&g->p, BELLWING), name);
        panel(16, 12, 440, 54);
        label(32, 22, 1, GOLD, "How big is %s?", *name ? name : "Cinder");
#if defined(__APPLE__)
        if (TOUCH_UI) {
            touchBox(16,356,608,48,9,INK,236);
            drawText(-320,368,0,CREAM,h->little ? "Just the size for a nest by the fire." :
                     "Taller than the door! And there's still room by the fire.",584);
            for (int i=0;i<2;++i) {
                bool on=(i==h->little);
                int x=i?16:126;
                touchBox(x,410,104,60,9,on?GOLD:0x486780,250);
                touchBox(x+2,412,100,56,8,on?SELECTED:INK,245);
                label(-x-52,428,0,on?GOLD:CREAM,"%s",i?"Little":"Big");
                touchCell(x,410,104,60,TOUCH_GROWTH,i,on?0:RIGHT);
                touchName(i ? (on?"Little, selected":"Little") : (on?"Big, selected":"Big"));
            }
            touchButton(236,410,218,60,g->p.hop & STOOD_TALL && now!=h->little ?
                        "Stay like that":"That's the one",A);
            touchButton(460,410,164,60,"Not today",B);
            return;
        }
#endif
        panel(16, 380, 608, 88);
        label(-320, 392, 1, h->little ? TEAL : GOLD, h->little ? "<   Little   >" : "<   Big   >");
        label(-320, 422, 0, CREAM, "%s", h->little ? "Just the size for a nest by the fire." : "Taller than the door! And there's still room by the fire.");
        label(-320, 446, 0, MUTED, "Left / Right   Look     A   %s     B   Not today", g->p.hop & STOOD_TALL && now != h->little ? "Stay like that" : "That's the one");
        return;
    }
    panel(16, 12, 236, 54);
    for (int k = 0; k < HILL_CLOCKS; k++)
        icon(30 + 42 * k, 25, 28, I_SUN, h->caught >> k & 1 ? GOLD : MUTED);
    panel(456, 12, 168, 54);
    for (int k = 0; k < HOP_FLAPS; k++)
        icon(470 + 37 * k, 25, 28, I_SPARK, k < h->flaps ? TEAL : 0x3f3a5c);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        const char *hint=h->air<240 ? "Catch the dandelion clocks. Warm air lifts you up, and it's free." :
                        "The ones you've caught stay caught, however you land.";
        touchBox(16,358,608,46,9,INK,237);
        drawText(-320,369,0,g->notice?GOLD:CREAM,g->notice?g->msg:hint,584);
        int x=TOUCH_MOVE_RIGHT ? 16 : 338, stick=TOUCH_MOVE_RIGHT?308:16;
        touchBox(stick,410,316,60,9,INK,235);
        label(-stick-158,428,0,CREAM,"%s",TOUCH_MOVE_RIGHT ? "Drag on the right to steer" : "Drag on the left to steer");
        touchButton(x,410,152,60,"Flap",A);
        touchButton(x+158,410,128,60,"Land",B);
        return;
    }
#endif
    panel(16, 414, 608, 54);
    if (g->notice)
        label(-320, 420, 0, GOLD, "%s", g->msg);
    else
        label(-320, 420, 0, CREAM, "%s", h->air < 240 ? "Catch the dandelion clocks. Warm air lifts you up, and it's free." : "The ones you've caught stay caught, however you land.");
    label(-320, 443, 0, MUTED, "Left / Right   Steer       A   Flap       B   Down");
}
