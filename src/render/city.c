#include "dungeon.h"
#include "thicket.h"

// King's Rest, the long hall, the sun loft and the armory. It's always nearly
// night here. Everything that's lit is lit by somebody.
enum {
    COBBLE_BLUE = 0x5a5f80,
    WALLPLUM = 0x6a5a82,
    WALLSLATE = 0x56648c,
    WALLROSE = 0x86627c,
    ROOFINK = 0x343258,
    ROOFTEAL = 0x2f4f66,
    SHUTTER = 0x3d3a5e,
    CRACKLIGHT = 0xffc873,
    PIPEGOLD = 0xd9a648,
    PIPELIT = 0xffdc8a,
    PALACE = 0x7d7ca4,
    PALACEDARK = 0x4a4a74,
    CURTAIN = 0x8c3350,
    CURTAINDARK = 0x5f2340,
    THRONEGOLD = 0xe2ad4a,
    HONEYWOOD = 0xb98452,
    LIDPLUM = 0x3a3358,
    LIDDARK = 0x241f40,
    TIN = 0xa9b6c8,
    TINDARK = 0x62708c,
    TINLIT = 0xe4eef6,
    SUNSTRIPE = 0xffe9a8
};
static const Color fires[] = {0x5fa8ff, 0xf4fbff, 0x6fd39a, 0xffd25a, 0xff6f5e}; // River, wing, glass, lamp, hammer
static float speck(int i) {
    float v = sinf(i * 53.7f + 4.1f) * 27183.3f;
    return v - floorf(v);
}
static void ringOf(V c, float r, float thick, int n, Color a, Color b) {
    for (int i = 0; i < n; i++) {
        float p = i * 2 * PI / n, q = (i + 1) * 2 * PI / n;
        limb((V){c.x + r * sinf(p), c.y, c.z + r * cosf(p)}, (V){c.x + r * sinf(q), c.y, c.z + r * cosf(q)}, thick, thick, 5, i % 3 ? a : b);
    }
}
// Sunlight, a few threads at a time, so you can see through it.
static void sunRays(V top, V foot, float narrow, float wide, float t) {
    enum { RAYS = 9 };
    int first = nv;
    for (int i = 0; i < RAYS; i++) {
        float u = (i - (RAYS - 1) * .5f) / (RAYS - 1) * 2, v = sinf(i * 2.4f + 1), thin = .012f + .012f * speck(i + 40) + .004f * sinf(t * .9f + i * 2);
        limb((V){top.x + narrow * u, top.y, top.z + narrow * v}, (V){foot.x + wide * u, foot.y, foot.z + wide * v}, thin, thin * 1.7f, 3, i % 3 ? SUNSTRIPE : 0xfff8e0);
    }
    aglow(first);
}
// Tall, narrow, and shut up tight, with the light leaking out round the edges.
static void townHouse(const CryptWall *w, int seed, bool open) {
    static const Color paint[] = {WALLPLUM, WALLSLATE, WALLROSE};
    Color c = paint[seed % 3], roof = seed % 2 ? ROOFTEAL : ROOFINK;
    float high = 4 + 1.4f * speck(seed), side = w->x < 0 ? 1 : -1, face = w->x + side * w->wide;
    box3(w->x, -.1f, w->z, w->wide, .6f, w->deep, PALACEDARK);
    box3(w->x, .5f, w->z, w->wide - .08f, high - .5f, w->deep - .08f, c);
    box3(w->x, high * .56f, w->z, w->wide + .06f, .16f, w->deep + .06f, shade(c, .7f));
    int gables = 2;
    for (int k = 0; k < gables; k++) {
        float z = w->z + (2 * k - 1) * w->deep * .5f, half = w->deep * .5f + .16f, top = high + 2.1f + .5f * speck(seed + k), far = w->x - side * (w->wide + .2f), near = face + side * .3f;
        for (int s = -1; s <= 1; s += 2)
            quad((V){near, high - .1f, z + half * s}, (V){near, top, z}, (V){far, top, z}, (V){far, high - .1f, z + half * s}, shade(roof, s > 0 ? 1.12f : .92f));
        tri((V){face, high - .02f, z - half}, (V){face, high - .02f, z + half}, (V){face, top - .08f, z}, shade(c, 1.1f));
        tri((V){far + side * .1f, high, z - half}, (V){far + side * .1f, high, z + half}, (V){far + side * .1f, top, z}, shade(c, .8f));
        taper(w->x - side * (.6f + k), top - 1.2f, z + .3f, .24f, .2f, 1.7f, 6, shade(c, .74f));
    }
    for (int row = 0; row < 2; row++)
        for (int k = 0; k < 3; k++) {
            float z = w->z + (k - 1) * w->deep * .62f, y = row ? high * .64f : 1;
            bool lit = open && row && k == 1;
            if (!row && k == 1) { // The door, and a step
                box3(face + side * .03f, 0, z, .06f, 2, .5f, shade(roof, 1.3f));
                box3(face + side * .3f, 0, z, .3f, .14f, .7f, PALACEDARK);
                continue;
            }
            int first = nv;
            box3(face + side * .015f, y - .05f, z, .03f, 1.02f, .43f, lit ? 0xffe9a8 : CRACKLIGHT);
            aglow(first);
            if (lit) {
                box3(face + side * .05f, y - .05f, z, .04f, 1.02f, .03f, ROOFINK);
                box3(face + side * .05f, y + .42f, z, .04f, .05f, .43f, ROOFINK);
                for (int s = -1; s <= 1; s += 2)
                    box3(face + side * .07f, y - .06f, z + .66f * s, .04f, 1.04f, .2f, SHUTTER);
            } else
                for (int s = -1; s <= 1; s += 2)
                    box3(face + side * .06f, y, z + .2f * s, .04f, .92f, .18f, SHUTTER);
        }
}
static void archPipe(float x, float z0, float z1, float y, float r, int piers) {
    limb((V){x, y, z0}, (V){x, y, z1}, r, r, 9, PIPEGOLD);
    int n = (int)(fabsf(z1 - z0) / 3);
    for (int i = 0; i <= n; i++) {
        float z = z0 + (z1 - z0) * i / n;
        limb((V){x, y, z - .1f}, (V){x, y, z + .1f}, r + .07f, r + .07f, 9, PIPELIT);
    }
    for (int i = 0; i < piers; i++) {
        float z = z0 + (z1 - z0) * (i + .5f) / piers;
        taper(x, 0, z, .24f, .16f, y - r, 6, PALACEDARK);
    }
}
static void palaceFront(void) {
    for (int k = -1; k <= 1; k += 2) {
        float x = 9.4f * k;
        box3(x, -.1f, 21.6f, 7, 1, 2.2f, PALACEDARK);
        box3(x, .9f, 21.6f, 6.86f, 6.4f, 2.06f, PALACE);
        box3(x, 7.2f, 21.6f, 7.1f, .4f, 2.3f, PIPEGOLD);
        for (int i = 0; i < 6; i++)
            taper(x - 6 + 2.4f * i, .9f, 19.44f, .28f, .22f, 6.2f, 7, shade(PALACE, 1.16f));
        for (int i = 0; i < 5; i++) { // Every window dark, right along
            box3(x - 4.8f + 2.4f * i, 2.4f, 19.52f, .5f, 3, .06f, LIDDARK);
            taper(x - 4.8f + 2.4f * i, 5.4f, 19.52f, .5f, .04f, .7f, 5, LIDDARK);
        }
        taper(x + 5.4f * k, 7.4f, 21.9f, 1.8f, 1.6f, 4, 9, PALACE);
        taper(x + 5.4f * k, 11.4f, 21.9f, 2, .06f, 3.6f, 9, ROOFINK);
        box3(2.7f * k, 0, 19, .5f, 8.6f, .5f, shade(PALACE, 1.1f));
        taper(2.7f * k, 8.6f, 19, .7f, .05f, 1.6f, 4, PIPEGOLD);
    }
    for (int i = 0; i < 3; i++)
        box3(0, -.02f, 20.6f + .5f * i, 2.3f, .05f + .012f * i, .3f, shade(PALACE, .8f + .12f * i));
    box3(0, 0, 23.7f, 2.4f, 8.2f, .3f, PALACE);
    box3(0, 0, 23.36f, 1.5f, 4.2f, .1f, PIPEGOLD);
    for (int k = -1; k <= 1; k += 2) {
        box3(.7f * k, .1f, 23.24f, .64f, 3.9f, .06f, CURTAIN);
        for (int i = 0; i < 3; i++)
            box3(.7f * k, .5f + 1.2f * i, 23.16f, .42f, .8f, .04f, CURTAINDARK);
        taper(.16f * k, 1.8f, 23.1f, .07f, .07f, .16f, 6, PIPELIT);
    }
    // One seal over the door, where there used to be five.
    for (int i = 0; i < 5; i++)
        box3(-1.5f + .75f * i, 5, 23.36f, .26f, .52f, .05f, PALACEDARK);
    limb((V){0, 5.3f, 23.32f}, (V){0, 5.3f, 23.2f}, .8f, .8f, 12, PIPEGOLD);
    limb((V){0, 5.3f, 23.22f}, (V){0, 5.3f, 23.16f}, .46f, .46f, 12, LIDDARK);
    taper(0, 8.2f, 22.6f, 2.6f, 2, 3.6f, 10, PALACE);
    taper(0, 11.8f, 22.6f, 2.5f, .06f, 4.4f, 10, ROOFINK);
}
static void clockTower(void) {
    float x = 0, z = -1.6f;
    box3(x, -.1f, z, 1.3f, .7f, 1.3f, PALACEDARK);
    box3(x, .6f, z, 1.06f, 5.2f, 1.06f, PALACE);
    box3(x, 5.8f, z, 1.3f, .24f, 1.3f, PIPEGOLD);
    taper(x, 6, z, 1.5f, .05f, 2.6f, 4, ROOFTEAL);
    for (int s = -1; s <= 1; s += 2) { // Five to midnight, both sides
        float f = z + 1.08f * s;
        limb((V){x, 4.3f, f}, (V){x, 4.3f, f + .08f * s}, .92f, .92f, 14, PIPEGOLD);
        int first = nv;
        limb((V){x, 4.3f, f + .08f * s}, (V){x, 4.3f, f + .11f * s}, .78f, .78f, 14, 0xfff0c8);
        aglow(first);
        float a = 11 * PI / 6, way = -s;
        for (int i = 0; i < 12; i++) {
            float b = i * PI / 6;
            limb((V){x + .62f * sinf(b), 4.3f + .62f * cosf(b), f + .12f * s}, (V){x + .72f * sinf(b), 4.3f + .72f * cosf(b), f + .12f * s}, .025f, .025f, 4, ROOFINK);
        }
        limb((V){x, 4.3f, f + .14f * s}, (V){x + way * -.56f * sinf(a) * -1, 4.3f + .56f * cosf(a), f + .14f * s}, .04f, .03f, 4, ROOFINK);
        limb((V){x, 4.3f, f + .14f * s}, (V){x + way * -.05f, 4.72f, f + .14f * s}, .055f, .04f, 4, CURTAIN);
    }
    box3(x, 1.2f, z - 1.1f, .5f, .4f, .04f, 0xf2e6cc);
    for (int i = 0; i < 2; i++)
        box3(x, 1.32f + .14f * i, z - 1.15f, .36f - .1f * i, .03f, .02f, ROOFINK);
}
// The lid, over all of it. Once it's off there are only the two gold hoops, and the sky.
static void roundLid(bool off) {
    int first = nv;
    for (int i = 0; i < 24 && !off; i++) {
        float a = i * PI / 12, b = a + PI / 12;
        for (int k = 0; k < 3; k++) {
            float r0 = 30 - 9 * k, r1 = 21.6f - 9 * k;
            if (r1 < 4)
                r1 = 3.4f;
            quad((V){r0 * sinf(a), 17.6f + 1.1f * k, 8 + r0 * cosf(a)}, (V){r0 * sinf(b), 17.6f + 1.1f * k, 8 + r0 * cosf(b)},
                 (V){r1 * sinf(b), 18 + 1.1f * k, 8 + r1 * cosf(b)}, (V){r1 * sinf(a), 18 + 1.1f * k, 8 + r1 * cosf(a)}, (i + k) % 2 ? LIDPLUM : 0x443a66);
        }
    }
    ringOf((V){0, 17.6f, 8}, 30, .3f, 24, 0xffc98a, 0xe89a62);
    ringOf((V){0, 18.5f, 8}, 21, .2f, 24, 0xc98a5a, 0xe89a62);
    aglow(first);
}
void kingsRest(void) {
    float w = places[KINGS_REST].width, d = places[KINGS_REST].depth;
    box3(0, -.4f, 0, w + 3, .37f, d + .6f, 0x3b3f60);
    flagstones(w, d, 2.1f, COBBLE_BLUE, 191, 99, 99);
    int first = nv;
    quad((V){-90, -1.2f, -140}, (V){90, -1.2f, -140}, (V){90, -1.2f, -24.5f}, (V){-90, -1.2f, -24.5f}, 0x2c4468);
    (void)first;
    for (int i = 0; i < 30; i++) { // The sea, a long way down in the dark
        float x = -40 + 80 * speck(i), z = -27 - 30 * speck(i + 31);
        box3(x, -1.18f, z, .9f + speck(i + 7), .02f, .05f, 0x5f86a8);
    }
    for (int i = 0; i < 6; i++)
        townHouse(cityWalls + i, i, i == 0);
    // Behind them, the rest of the town, going up the hill.
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 9; i++) {
            float x = k * (23.4f + 3 * speck(i * 3 + k)), z = -21 + 5.2f * i, h = 6 + 3.4f * speck(i * 5 + k), r = 2.4f;
            box3(x, -1, z, r, h, r - .1f, shade(i % 2 ? WALLSLATE : WALLPLUM, .74f));
            taper(x, h - 1, z, r * 1.34f, .06f, 2.8f, 4, i % 2 ? ROOFINK : ROOFTEAL);
            int f = nv;
            box3(x - k * (r + .02f), h * .5f, z, .02f, .8f, .05f, CRACKLIGHT);
            aglow(f);
        }
    clockTower();
    palaceFront();
    // The warm pipes. Down where you can lean on them, then up and over.
    float px = -11.8f;
    limb((V){px, .56f, -7.6f}, (V){px, .56f, -3.2f}, .5f, .5f, 10, PIPEGOLD);
    for (int i = 0; i < 5; i++) {
        float z = -7 + .8f * i;
        limb((V){px, .56f, z - .07f}, (V){px, .56f, z + .07f}, .56f, .56f, 10, PIPELIT);
        first = nv;
        box3(px + .54f, .5f, z + .36f, .04f, .22f, .13f, fires[i]);
        aglow(first);
    }
    limb((V){px, .56f, -3.2f}, (V){px - .3f, 3.5f, -2}, .5f, .4f, 9, PIPEGOLD);
    limb((V){px, .56f, -7.6f}, (V){px + .4f, 3.5f, -13.8f}, .5f, .4f, 9, PIPEGOLD);
    archPipe(px + .4f, -24.4f, -13.8f, 3.5f, .4f, 0);
    archPipe(px - .3f, -2, 19.6f, 3.5f, .4f, 4);
    archPipe(10.6f, 1.4f, 19.6f, 3.9f, .34f, 3);
    limb((V){10.6f, 3.9f, 1.4f}, (V){11.6f, 3.2f, -6.6f}, .34f, .3f, 8, PIPEGOLD);
    // The bakery has a striped blind and a tray of buns.
    float bx = 11.2f;
    for (int i = 0; i < 8; i++)
        quad((V){bx, 2.7f, -12 + .7f * i}, (V){bx, 2.7f, -11.3f + .7f * i}, (V){bx - 1.1f, 2.1f, -11.3f + .7f * i}, (V){bx - 1.1f, 2.1f, -12 + .7f * i}, i % 2 ? 0xf2e6cc : 0xd9705a);
    box3(bx - .4f, .8f, -9.2f, .4f, .08f, 1.7f, HONEYWOOD);
    for (int k = -1; k <= 1; k += 2)
        box3(bx - .4f, 0, -9.2f + 1.5f * k, .3f, .8f, .08f, HONEYWOOD);
    for (int i = 0; i < 10; i++)
        taper(bx - .56f + .32f * (i % 2), .88f, -10.6f + .32f * i, .15f, .05f, .14f, 7, i == 9 ? 0xf6d088 : 0xd99a52);
    // The notice, the red sign and the end of the quay.
    for (int k = -1; k <= 1; k += 2)
        limb((V){5.4f + .8f * k, 0, 8.2f}, (V){5.4f + .8f * k, 2.3f, 8.2f}, .07f, .06f, 5, HONEYWOOD);
    box3(5.4f, 1, 8.2f, .84f, 1.2f, .05f, 0xf2e6cc);
    for (int i = 0; i < 3; i++)
        box3(5.4f, 1.9f - .2f * i, 8.13f, .6f - .14f * i, .05f, .02f, ROOFINK);
    taper(5.7f, 1.16f, 8.12f, .12f, .12f, .24f, 7, 0xe0603c);
    limb((V){19.2f, 0, 16.4f}, (V){19.2f, 2, 16.4f}, .09f, .08f, 6, HONEYWOOD);
    box3(19.1f, 1, 16.4f, .05f, .9f, .66f, 0xd2503c);
    box3(19.03f, 1.3f, 16.4f, .02f, .3f, .08f, 0xfff0d8);
    box3(19.03f, 1.12f, 16.4f, .02f, .1f, .08f, 0xfff0d8);
    box3(20.6f, 0, 14.6f, .24f, 2.8f, 1.1f, PALACEDARK);
    box3(20.34f, 0, 14.6f, .05f, 2.4f, .8f, LIDDARK);
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 4; i++) {
            taper(4.4f * k + 4.4f * k * i, 0, -23.6f, .2f, .16f, .9f, 7, HONEYWOOD);
            if (i < 3)
                limb((V){4.4f * k * (i + 1), .7f, -23.6f}, (V){4.4f * k * (i + 2), .7f, -23.6f}, .04f, .04f, 4, 0xc9a86a);
        }
}
static void quayRaft(float x, float z, float t, bool big) {
    float y = -.34f + .07f * sinf(t * 1.1f), roll = .03f * sinf(t * .8f);
    static const Color doors[] = {0xd9705a, 0x4f949a, 0xf2c86a, 0x7a6aa4, 0xe8dcc8, 0x6f9a6a};
    for (int i = 0; i < 6; i++)
        box3(x - 1.5f + 1.5f * (i % 3), y + roll * (i % 3 - 1), z + 1.1f * (i / 3) - .55f, .7f, .14f, .52f, doors[i]);
    for (int k = -1; k <= 1; k += 2) { // Two bathtubs
        Stand q = {{x + 1.05f * k, y + .14f, z}, 1, 0, 1, 1};
        part(&q, (V){0, 0, 0}, (V){0, .42f, 0}, .36f, .5f, 10, 0xf6fbff);
        part(&q, (V){0, .4f, 0}, (V){0, .46f, 0}, .54f, .54f, 10, k > 0 ? 0xffd9c2 : 0xbfe0f0);
        part(&q, (V){0, .47f, 0}, (V){0, .48f, 0}, .42f, .42f, 10, k > 0 ? 0xc97a8a : 0x5f7fa8);
    }
    if (!big)
        return;
    limb((V){x, y, z}, (V){x, y + 2.4f, z}, .06f, .05f, 6, HONEYWOOD);
    float f = .16f * sinf(t * 3);
    quad((V){x, y + 2.3f, z}, (V){x, y + 1.5f, z}, (V){x + .6f, y + 1.55f + f * .5f, z + f}, (V){x + .6f, y + 2.25f + f * .5f, z + f}, 0xe98a72);
    quad((V){x + .6f, y + 2.25f + f * .5f, z + f}, (V){x + .6f, y + 1.55f + f * .5f, z + f}, (V){x + 1.2f, y + 1.6f, z - f}, (V){x + 1.2f, y + 2.2f, z - f}, 0xffd98a);
}
void bigRaft(const Game *g, float z) { // Waiting by the beach. The tide has to be in.
    quayRaft(6.2f, z, g->poseTime * DT, true);
}
static void cat(V at, float t) {
    Stand q = {at, sinf(-1.9f), cosf(-1.9f), 1, 1 + .03f * sinf(t * 1.6f)};
    Color c = 0x8d90a6, pale = 0xd8d8e4;
    part(&q, (V){0, .2f, -.34f}, (V){0, .22f, .06f}, .2f, .24f, 9, c);
    part(&q, (V){0, .22f, .06f}, (V){0, .22f, .34f}, .24f, .16f, 9, c);
    part(&q, (V){.05f, .28f, .4f}, (V){.05f, .32f, .56f}, .17f, .13f, 8, c);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.05f + .09f * k, .42f, .44f}, (V){.05f + .12f * k, .58f, .43f}, .06f, .01f, 4, c);
        part(&q, (V){.1f * k, .06f, .3f}, (V){.1f * k, .06f, .56f}, .06f, .05f, 5, pale);
        part(&q, (V){.05f + .07f * k, .34f, .64f}, (V){.05f + .11f * k, .35f, .63f}, .014f, .014f, 3, 0x2c2a44);
    }
    part(&q, (V){.05f, .29f, .6f}, (V){.05f, .28f, .67f}, .06f, .03f, 5, pale);
    V was = {-.1f, .1f, -.46f};
    for (int i = 1; i < 6; i++) { // Only the tip ever bothers to move
        V to = {-.1f - .12f * i, .1f + (i == 5 ? .1f * fabsf(sinf(t)) : 0), -.46f + .09f * i};
        part(&q, was, to, .07f, .06f, 5, i == 5 ? pale : c);
        was = to;
    }
}
static void gonePlate(float x, float z) {
    taper(x, 0, z, .34f, .3f, .7f, 9, HONEYWOOD);
    taper(x, .7f, z, .3f, .34f, .04f, 9, 0xf2e6cc);
    for (int i = 0; i < 4; i++)
        taper(x + .15f * sinf(i * 1.6f), .74f, z + .15f * cosf(i * 1.6f), .11f, .04f, .1f, 6, 0xd99a52);
}
void cityScene(const Game *g) {
    float t = g->poseTime * DT;
    unsigned k = g->p.city;
    bool sun = k & LID_OPEN;
    figure(g, (Guest){4, 1, 3, 5, 2, LAMP_CAPE}, (V){-6.4f, 0, -12.2f}, PI, 7, 51);
    if (!atTable(&g->p))
        figure(g, (Guest){1, 3, 2, 2, 3, SMITH_APRON}, (V){11.4f, 0, -5.2f}, PI, 5, 53);
    else
        gonePlate(11.4f, -5.2f); // Back soon. Help yourself.
    roundLid(g->p.table & DAWN_CAME);
    companyScene(g);
    if (inView(0, -24.8f, 4))
        quayRaft(0, -25.4f, t, true);
    if (inView(7.7f, -18.4f, 1)) {
        contact(KINGS_REST, 7.7f, -18.4f, .5f, .4f, 140);
        cat((V){7.7f, 0, -18.4f}, t);
    }
    static const Point lamps[] = {{-3.6f, -18}, {3.6f, -18}, {-5, -6}, {5, -6}, {-5, 5}, {8.6f, 6}, {-4, 16}, {4, 16}};
    for (int i = 0; i < COUNT(lamps); i++) {
        float x = lamps[i].x, z = lamps[i].z;
        if (!inView(x, z, 3))
            continue;
        limb((V){x, 0, z}, (V){x, 2.3f, z}, .07f, .05f, 6, ROOFINK);
        int first = nv;
        taper(x, 2.3f, z, .15f, .2f, .34f, 6, 0xffd98a);
        aglow(first);
        taper(x, 2.64f, z, .26f, .03f, .22f, 6, ROOFINK);
        lampPool(KINGS_REST, x, z, 3.6f, 120);
    }
    glowPool(KINGS_REST, -10, -10.4f, 2.6f, 120, 0xffd98a); // From the one lit window
    if (inView(-11.8f, -5.4f, 3))
        glowPool(KINGS_REST, -10.8f, -5.4f, 1.8f + .1f * sinf(t * 2), 100, PIPELIT);
    if (inView(11, -9, 3))
        steam(12.6f, 5.6f, -9, t, .4f);
    if (sun && !(g->p.table & DAWN_CAME)) { // One stripe, as wide as you are, all the way up the street
        for (int i = 0; i < 14; i++) {
            float z = -22 + 3.1f * i, x = 1.9f + .5f * sinf(i * .4f);
            if (inView(x, z, 2))
                glowPool(KINGS_REST, x, z, 1.9f, 150, SUNSTRIPE);
        }
        int first = nv;
        sunRays((V){2, 17.6f, 9}, (V){2.1f, 0, 0}, .5f, 1.1f, t);
        first = nv;
        for (int i = 0; i < 20; i++) {
            float z = -23 + 2.1f * i, x = 2 + .06f * sinf(i * 1.7f);
            if (inView(x, z + 1, 2))
                quad((V){x - .62f, .014f, z}, (V){x + .62f, .014f, z}, (V){x + .62f, .014f, z + 2.02f}, (V){x - .62f, .014f, z + 2.02f}, i % 2 ? 0xc9ad84 : 0xd6bb8e);
        }
        quad((V){-1.2f, 17.1f, 36}, (V){3.2f, 17.1f, 36}, (V){2.6f, 17.6f, -8}, (V){-.6f, 17.6f, -8}, 0xfff6d8);
        aglow(first);
        for (int i = 0; i < 9; i++) { // Dust, having a lovely time
            float a = t * .3f + i * 2.2f;
            taper(2 + sinf(a), .6f + 2.6f * fmodf(i * .37f + t * .04f, 1), g->p.z + 3 + 4 * cosf(a * .7f + i), .025f, .02f, .04f, 4, 0xffffff);
        }
    }
}

// The hall, and the longest queue of nobody in the world.
void longHall(void) {
    float w = places[LONG_HALL].width, d = places[LONG_HALL].depth, high = 7;
    box3(0, -.4f, 0, w, .37f, d, LIDDARK);
    flagstones(w, d, 1.9f, 0x77749c, 201, 99, 99);
    for (int k = -1; k <= 1; k += 2) {
        quad((V){k * w, -.1f, -d}, (V){k * w, -.1f, d}, (V){k * w, high, d}, (V){k * w, high, -d}, shade(PALACE, k > 0 ? .8f : .7f));
        quad((V){-w, -.1f, k * d}, (V){w, -.1f, k * d}, (V){w, high, k * d}, (V){-w, high, k * d}, shade(PALACE, k > 0 ? .62f : .72f));
        box3(k * (w - .1f), high - .5f, 0, .2f, .5f, d, PIPEGOLD);
        box3(k * (w - .1f), 0, 0, .14f, .7f, d, PALACEDARK);
        for (int i = 0; i < 6; i++)
            box3(k * (w - .14f), 0, -15 + 6 * i, .16f, high, .34f, PALACEDARK);
    }
    quad((V){-w, high, -d}, (V){-w, high, d}, (V){w, high, d}, (V){w, high, -d}, LIDDARK);
    for (int i = 0; i < 5; i++) {
        const CryptWall *c = hallWalls + i;
        taper(c->x, 0, c->z, .74f, .6f, .5f, 9, PALACEDARK);
        taper(c->x, .5f, c->z, .5f, .44f, high - 1.1f, 9, shade(PALACE, 1.12f));
        taper(c->x, high - .7f, c->z, .46f, .8f, .7f, 9, PIPEGOLD);
    }
    box3(0, .006f, -1, 1.5f, .02f, 15.4f, CURTAIN);
    for (int k = -1; k <= 1; k += 2) {
        box3(1.42f * k, .01f, -1, .06f, .025f, 15.4f, PIPEGOLD);
        for (int i = 0; i < 6; i++) { // Ropes, very well polished
            float z = -14.4f + 2 * i;
            taper(-2.6f + .8f * k, 0, z, .16f, .05f, .1f, 7, PIPEGOLD);
            limb((V){-2.6f + .8f * k, .1f, z}, (V){-2.6f + .8f * k, .9f, z}, .04f, .04f, 5, PIPEGOLD);
            taper(-2.6f + .8f * k, .9f, z, .08f, .03f, .1f, 6, PIPELIT);
            if (i < 5) {
                limb((V){-2.6f + .8f * k, .84f, z}, (V){-2.6f + .8f * k, .62f, z + 1}, .035f, .035f, 4, CURTAIN);
                limb((V){-2.6f + .8f * k, .62f, z + 1}, (V){-2.6f + .8f * k, .84f, z + 2}, .035f, .035f, 4, CURTAIN);
            }
        }
    }
    // Quill's desk, a chute, and a very tidy pile.
    const CryptWall *desk = hallWalls + 5;
    box3(desk->x, 0, desk->z, desk->wide, .92f, desk->deep, HONEYWOOD);
    box3(desk->x, .92f, desk->z, desk->wide + .1f, .1f, desk->deep + .1f, shade(HONEYWOOD, 1.2f));
    for (int i = 0; i < 7; i++)
        box3(desk->x - 1.2f + .015f * (i % 3), 1.02f + .05f * i, desk->z, .28f, .04f, .2f, i % 2 ? 0xf2e6cc : 0xe0d0b0);
    limb((V){-11.8f, 4.4f, -3.4f}, (V){-7.6f, 1.6f, -3.8f}, .36f, .3f, 8, PIPEGOLD);
    // Forty-one from Hushwater, and everybody else's.
    box3(-11.5f, 0, .6f, .36f, 3.5f, 3.4f, HONEYWOOD);
    for (int r = 0; r < 6; r++)
        for (int i = 0; i < 13; i++) {
            float y = .3f + .52f * r, z = -2.4f + .5f * i;
            box3(-11.12f, y, z, .03f, .4f, .2f, 0x4a3340);
            if (speck(r * 13 + i) > .12f) {
                box3(-11.06f, y + .04f, z, .05f, .24f + .1f * speck(i + r), .15f, i % 4 ? 0xf2e6cc : 0xe8d0b0);
                box3(-11, y + .14f, z, .02f, .06f, .06f, 0xc4574a);
            }
        }
    // Take a number.
    limb((V){3.6f, 0, -12}, (V){3.6f, 1.1f, -12}, .07f, .07f, 6, PIPEGOLD);
    box3(3.6f, 1.1f, -12, .24f, .34f, .16f, CURTAIN);
    box3(3.6f, 1.02f, -12.2f, .08f, .16f, .02f, 0xfff0d8);
    box3(3.6f, 3.4f, -11.2f, .9f, .7f, .06f, LIDDARK);
    limb((V){3.6f, 4.1f, -11.2f}, (V){3.6f, 6.8f, -11.2f}, .02f, .02f, 3, PIPEGOLD);
    int first = nv;
    box3(3.46f, 3.72f, -11.28f, .03f, .26f, .02f, 0xffb45c); // Four. It has always been four.
    box3(3.6f, 3.72f, -11.28f, .16f, .04f, .02f, 0xffb45c);
    box3(3.68f, 3.5f, -11.28f, .03f, .48f, .02f, 0xffb45c);
    aglow(first);
    // The horn.
    limb((V){-4, 0, 11.9f}, (V){-4, 1.2f, 11.9f}, .3f, .16f, 8, PALACEDARK);
    limb((V){-4, 1.2f, 12.3f}, (V){-4, 1.5f, 11.7f}, .12f, .2f, 9, PIPEGOLD);
    limb((V){-4, 1.5f, 11.7f}, (V){-4, 1.8f, 11.1f}, .2f, .66f, 11, PIPELIT);
    limb((V){-4, 1.806f, 11.088f}, (V){-4, 1.824f, 11.052f}, .58f, .58f, 11, LIDDARK);
    limb((V){-4, 1.2f, 12.3f}, (V){-2, .3f, 15}, .1f, .1f, 6, PIPEGOLD);
    // Round and round, up to the loft.
    for (int i = 0; i < 12; i++) {
        float a = i * .52f + 2.6f;
        box3(11 + .5f * sinf(a), .32f * i, 11 + .7f * cosf(a), .5f, .12f, .32f, i % 2 ? HONEYWOOD : shade(HONEYWOOD, .84f));
    }
    limb((V){11, 0, 11}, (V){11, high, 11}, .12f, .12f, 7, PIPEGOLD);
    skyDoor(PALACE_OUT, false);
}
static void drape(float x0, float x1, float top, float z, float t, int folds) {
    for (int i = 0; i < folds; i++) {
        float a = x0 + (x1 - x0) * i / folds, b = x0 + (x1 - x0) * (i + 1) / folds, m = (a + b) / 2, s = .16f + .03f * sinf(t * .8f + i);
        quad((V){a, 0, z}, (V){m, 0, z - s}, (V){m, top, z - .1f}, (V){a, top, z}, CURTAIN);
        quad((V){m, 0, z - s}, (V){b, 0, z}, (V){b, top, z}, (V){m, top, z - .1f}, CURTAINDARK);
    }
}
static void throne(bool bright, bool whole) {
    float z = 15.6f;
    Color gold = bright ? THRONEGOLD : shade(THRONEGOLD, .5f), lit = bright ? PIPELIT : shade(PIPELIT, .5f);
    for (int i = 0; i < 3; i++)
        box3(0, .12f * i, z, 2 - .24f * i, .12f, 1.2f - .12f * i, shade(PALACE, .8f + .1f * i));
    for (int k = -1; k <= 1; k += 2) {
        box3(1.05f * k, .36f, z, .26f, 1.1f, .74f, gold);
        limb((V){1.05f * k, 1.5f, z - .7f}, (V){1.05f * k, 1.5f, z + .7f}, .24f, .24f, 8, lit);
        box3(1.05f * k, .36f, z + .7f, .2f, 3.6f, .2f, gold);
        taper(1.05f * k, 3.96f, z + .7f, .34f, .04f, .8f, 6, lit);
    }
    box3(0, 1.9f, z + .82f, .86f, 2, .08f, gold);
    for (int i = 0; i < 9; i++) { // A sun with nothing in the middle
        float a = PI * i / 8;
        limb((V){.5f * cosf(a), 3.7f + .5f * sinf(a), z + .74f}, (V){1.24f * cosf(a), 3.7f + 1.24f * sinf(a), z + .74f}, .12f, .02f, 5, lit);
    }
    ringOf((V){0, 3.7f, z + .74f}, .01f, .02f, 3, gold, lit);
    if (!whole)
        return;
    // And under all that, somebody's ordinary chair.
    Color wood = bright ? 0xd39a5e : 0x5f4a4a;
    box3(0, .78f, z - .06f, .34f, .07f, .32f, wood);
    for (int k = -1; k <= 1; k += 2) {
        box3(.28f * k, .36f, z - .3f, .05f, .42f, .05f, wood);
        box3(.28f * k, .36f, z + .2f, .05f, 1.2f, .05f, wood);
    }
    for (int i = 0; i < 2; i++)
        box3(0, 1.12f + .24f * i, z + .2f, .3f, .1f, .04f, wood);
    if (!bright)
        return;
    box3(0, .85f, z - .08f, .26f, .1f, .22f, 0x5f6fa0); // One coat, folded
    box3(0, .95f, z - .08f, .22f, .05f, .18f, 0x7f8fc0);
    box3(.08f, 1, z - .16f, .09f, .015f, .07f, 0xfff6e0); // The note
    taper(1.05f, 1.72f, z - .46f, .07f, .09f, .15f, 8, 0xf6fbff); // And a cold cup
}
void hallScene(const Game *g) {
    float t = g->poseTime * DT;
    bool open = g->p.city & LID_OPEN;
    if (!atTable(&g->p))
        figure(g, (Guest){3, 2, 1, 1, 4, WARDEN_SASH}, (V){-5.4f, 0, -3.1f}, PI, 6, 57);
    static const Point lamps[] = {{-9, -13}, {9, -13}, {9, -7}, {-9, -7}};
    for (int i = 0; i < COUNT(lamps); i++)
        lampPool(LONG_HALL, lamps[i].x, lamps[i].z, 3.6f, 130);
    int first = nv;
    taper(-4.1f, 1.02f, -4.4f, .1f, .13f, .22f, 7, 0xffe6a0); // The desk lamp
    aglow(first);
    lampPool(LONG_HALL, -5, -5.4f, 3.4f, 170);
    if (!(g->p.city & TOLD_QUILL)) { // The stamp, until it goes in the drawer
        taper(-5.8f, 1.02f, -4.6f, .12f, .12f, .07f, 7, 0xc4574a);
        taper(-5.8f, 1.09f, -4.6f, .05f, .07f, .2f, 6, HONEYWOOD);
    }
    if (inView(0, 15, 4)) {
        throne(open, !(g->p.table & TOOK_CHAIR));
        if (open) { // It came down all by itself. It was only ever pinned up.
            for (int k = -1; k <= 1; k += 2) {
                drape(3.4f * k, 4.6f * k, 5.4f, 14, t, 2);
                for (int i = 0; i < 4; i++)
                    taper((2 + .5f * i) * k, 0, 13.9f + .16f * (i % 2), .46f, .2f, .22f + .05f * i, 7, i % 2 ? CURTAIN : CURTAINDARK);
            }
        } else
            drape(-4.6f, 4.6f, 5.4f, 14, t, 12);
        limb((V){-4.8f, 5.4f, 14}, (V){4.8f, 5.4f, 14}, .09f, .09f, 6, PIPEGOLD);
    }
    float hum = .5f + .5f * sinf(t * 1.3f);
    if (inView(-4, 11.4f, 2)) {
        glowPool(LONG_HALL, -4, 10.6f, 1.3f + .3f * hum, 70, PIPELIT);
        first = nv;
        for (int i = 0; i < 3; i++) { // Round, and round
            float u = fmodf(t * .3f + i / 3.f, 1);
            V c = {-4, 1.85f + .3f * u, 11 - 1.5f * u};
            for (int j = 0; j < 10; j++) {
                float a = j * PI / 5, r = .3f + .6f * u;
                taper(c.x + r * cosf(a), c.y + r * sinf(a), c.z, .025f * (1 - u) + .006f, .01f, .03f, 3, 0xffe9b0);
            }
        }
        aglow(first);
    }
    if (g->p.table & ASKED_CHAIRS) { // The little door, and the one with the red sign
        first = nv;
        box3(-8.6f, 0, 17.8f, .62f, 1.9f, .1f, 0x8a5a3c);
        for (int i = 0; i < 8; i++) { // A round top, like the one at the other end
            float u = i * PI / 8, v = u + PI / 8, z = 17.69f;
            V p = {-8.6f + .62f * cosf(u), 1.9f + .62f * sinf(u), z}, q = {-8.6f + .62f * cosf(v), 1.9f + .62f * sinf(v), z}, mid = {-8.6f, 1.88f, z};
            tri(mid, p, q, 0x8a5a3c);
            tri(mid, q, p, 0x8a5a3c);
            limb(p, q, .08f, .08f, 5, PIPEGOLD);
        }
        for (int k = -1; k <= 1; k += 2)
            limb((V){-8.6f + .62f * k, 0, 17.69f}, (V){-8.6f + .62f * k, 1.9f, 17.69f}, .08f, .08f, 5, PIPEGOLD);
        for (int k = -1; k <= 1; k++) // Planks, and one small star that somebody carved
            box3(-8.6f + .31f * k, .04f, 17.68f, .012f, 1.84f, .012f, 0x6a4430);
        taper(-8.6f, 2.02f, 17.66f, 0, .11f, .12f, 4, PIPELIT);
        taper(-8.6f, 2.14f, 17.66f, .11f, 0, .16f, 4, PIPELIT);
        taper(-8.2f, .9f, 17.62f, .06f, .06f, .1f, 6, PIPELIT);
        glowPool(LONG_HALL, -8.6f, 16.6f, 1.5f, 130, SUNSTRIPE);
        box3(11.8f, 0, 1, .1f, 2.3f, 1, 0x8fb4d8);
        box3(11.62f, 1, 1, .05f, .5f, .5f, 0xd2503c);
        box3(11.55f, 1.22f, 1, .02f, .2f, .06f, 0xfff0d8);
        box3(11.55f, 1.08f, 1, .02f, .07f, .06f, 0xfff0d8);
        for (int i = 0; i < 7; i++) // Icicles along the top, and snow blown out underneath
            limb((V){11.68f, 2.34f, .1f + .3f * i}, (V){11.68f, 2 - .16f * (i % 3), .1f + .3f * i}, .07f, .01f, 5, 0xdff2ff);
        box3(11.7f, 2.3f, 1, .16f, .14f, 1.1f, 0xf4fbff);
        for (int i = 0; i < 3; i++)
            taper(11.4f, 0, .3f + .7f * i, .42f, .1f, .16f + .05f * i, 7, 0xf4fbff);
        glowPool(LONG_HALL, 10.6f, 1, 1.4f, 90, 0xbfe0ff); // It's cold round the edges
    }
    if (open) {
        for (int i = 0; i < 4; i++)
            glowPool(LONG_HALL, .1f * i, 12 + 1.1f * i, 1.5f, 170, SUNSTRIPE);
        first = nv;
        if (g->page != TALK || g->dialog != GOLD_CHAIR)
            sunRays((V){1.7f, 7, 8.8f}, (V){0, .4f, 14.6f}, .36f, .9f, t);
        first = nv;
        box3(1.7f, 6.96f, 8.8f, .5f, .03f, .5f, 0xffffff);
        aglow(first);
        for (int i = 0; i < 8; i++) {
            float u = fmodf(i * .37f + t * .03f, 1);
            taper(1.6f - 1.5f * u + .3f * sinf(t + i * 2), 7 - 6.6f * u, 9 + 5.4f * u + .3f * cosf(t * .8f + i), .025f, .02f, .035f, 4, 0xffffff);
        }
    }
}

// The loft. Three rings in the floor, the same as the three in the sky.
void sunLoft(void) {
    float w = places[SUN_LOFT].width, d = places[SUN_LOFT].depth, high = 4.6f;
    box3(0, -.4f, 0, w, .37f, d, LIDDARK);
    flagstones(w, d, 1.7f, 0x66628c, 211, 99, 99);
    for (int k = -1; k <= 1; k += 2) {
        quad((V){k * w, -.1f, -d}, (V){k * w, -.1f, d}, (V){k * w, high, d}, (V){k * w, high, -d}, shade(WALLPLUM, k > 0 ? .9f : .76f));
        quad((V){-w, -.1f, k * d}, (V){w, -.1f, k * d}, (V){w, high, k * d}, (V){-w, high, k * d}, shade(WALLPLUM, k > 0 ? .84f : .7f));
        for (int i = 0; i < 5; i++) {
            float at = -8 + 4 * i;
            box3(k * (w - .12f), 0, at, .14f, high, .18f, HONEYWOOD);
            if (k > 0 || fabsf(at) > 1)
                box3(at, 0, k * (d - .12f), .18f, high, .14f, HONEYWOOD);
        }
        box3(k * (w - .1f), high - .3f, 0, .2f, .3f, d, PIPEGOLD);
        box3(0, high - .3f, k * (d - .1f), w, .3f, .2f, PIPEGOLD);
    }
    for (int k = 0; k < 3; k++)
        ringOf((V){0, .05f, 0}, 4.5f - 1.2f * k, .06f, 28, PIPEGOLD, PIPELIT);
    ringOf((V){0, .05f, 0}, .9f, .06f, 16, PIPEGOLD, PIPELIT);
    int first = nv; // Where the gaps have to be
    tri((V){0, .06f, 4.75f}, (V){-.4f, .06f, 5.45f}, (V){.4f, .06f, 5.45f}, 0xffe9a8);
    aglow(first);
    // A window with a cushion, on the way in.
    box3(5.4f, .5f, -9.7f, 1.3f, .14f, .3f, HONEYWOOD);
    box3(5.4f, .64f, -9.66f, 1.1f, .14f, .26f, CURTAIN);
    box3(5.4f, 1.3f, -9.9f, 1.1f, 2, .06f, HONEYWOOD);
    first = nv;
    box3(5.4f, 1.4f, -9.82f, .96f, 1.76f, .03f, 0x5f86a8);
    box3(5.4f, 1.4f, -9.78f, .96f, .5f, .02f, 0x2c4468);
    for (int i = 0; i < 5; i++)
        box3(5.2f + .1f * i, 1.94f, -9.74f, .05f, .08f, .02f, fires[i]);
    aglow(first);
    skyDoor(LOFT_DOWN, false);
}
static float ringAngle(const Game *g, int ring) {
    if (g->p.city & LID_OPEN && !g->ringTurn)
        return 0;
    float a = g->p.city & LID_OPEN ? 0 : lidStep(&g->lid, ring);
    if (g->ringTurn && (ring == g->ringLast || ring == g->ringLast + 1))
        a -= g->ringTurn / (float)RING_TICKS;
    return a * 2 * PI / RING_STEPS;
}
void loftScene(const Game *g) {
    float t = g->poseTime * DT;
    bool open = g->p.city & LID_OPEN;
    enum { SEGMENTS = 24, GAP = 2 };
    static const Color bronze[] = {0x8a6a5a, 0x6f5a72, 0x54607e};
    for (int k = 0; k < LID_RINGS; k++) {
        float r0 = 4.42f - 1.2f * k, r1 = r0 - 1.04f, turn = ringAngle(g, k);
        int first = nv;
        for (int i = 0; i < SEGMENTS; i++) {
            float a = turn + (i - 1) * 2 * PI / SEGMENTS, b = a + 2 * PI / SEGMENTS;
            Color c = i < GAP ? open ? 0xfffbe6 : 0xffd98a : shade(bronze[k], i % 2 ? 1 : .88f);
            quad((V){r0 * sinf(a), .045f, r0 * cosf(a)}, (V){r0 * sinf(b), .045f, r0 * cosf(b)}, (V){r1 * sinf(b), .045f, r1 * cosf(b)}, (V){r1 * sinf(a), .045f, r1 * cosf(a)}, c);
            if (i == GAP - 1) {
                aglow(first);
                first = nv;
            }
        }
        float s = sinf(turn), c = cosf(turn), m = (r0 + r1) / 2;
        glowPool(SUN_LOFT, m * s, m * c, open ? 1.6f : .9f, open ? 150 : 90, SUNSTRIPE);
    }
    static const Color grip[] = {0xd9705a, 0xf2c86a, 0x6fb0cc};
    for (int i = 0; i < LID_RINGS; i++) { // Big, middle and small, and so are the wheels
        const Site *s = sites + RING_HANDLE + i;
        float x = s->x * 1.18f, z = i == 1 ? 8 : 1, r = .62f - .12f * i, a = g->ringTurn && g->ringLast == i ? g->ringTurn * .13f : 0;
        if (!inView(x, z, 1))
            continue;
        contact(SUN_LOFT, x, z, .5f, .5f, 150);
        taper(x, 0, z, .42f, .3f, .24f, 9, PALACEDARK);
        taper(x, .24f, z, .1f, .08f, .8f, 7, PIPEGOLD);
        ringOf((V){x, 1.1f, z}, r, .07f, 14, grip[i], shade(grip[i], 1.2f));
        for (int k = 0; k < 3; k++) {
            float b = a + k * PI / 3;
            limb((V){x - r * sinf(b), 1.1f, z - r * cosf(b)}, (V){x + r * sinf(b), 1.1f, z + r * cosf(b)}, .035f, .035f, 5, PIPEGOLD);
        }
        taper(x + r * sinf(a), 1.14f, z + r * cosf(a), .07f, .09f, .24f, 7, 0xfff0d8);
    }
    if (open) {
        sunRays((V){0, 9, 6.6f}, (V){0, .1f, 2.4f}, .4f, 1.2f, t);
        for (int i = 0; i < 12; i++) {
            float u = fmodf(i * .31f + t * .05f, 1);
            taper(1.1f * sinf(t * .4f + i * 2), 4.6f * (1 - u) + .2f, 2 + 2.4f * (1 - u) + cosf(t * .3f + i), .03f, .02f, .04f, 4, 0xffffff);
        }
    } else
        lampPool(SUN_LOFT, 0, -6, 3.6f, 130);
    lampPool(SUN_LOFT, 5.4f, -8.4f, 2.6f, 100);
}

// The armory. Everybody still standing exactly where they were told to.
static void suit(float x, float z, float yaw, int i) {
    Stand q = {{x, .3f, z}, sinf(yaw), cosf(yaw), 1, 1};
    box3(x, 0, z, .46f, .3f, .46f, PALACEDARK);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.14f * k, 0, 0}, (V){.13f * k, .8f, 0}, .1f, .12f, 6, TINDARK);
        part(&q, (V){.34f * k, 1.36f, 0}, (V){.38f * k, .8f, .1f}, .12f, .09f, 6, TIN);
    }
    part(&q, (V){0, .78f, 0}, (V){0, 1.42f, 0}, .22f, .32f, 8, TIN);
    part(&q, (V){0, 1.48f, 0}, (V){0, 1.8f, 0}, .17f, .15f, 8, TINDARK);
    part(&q, (V){0, 1.8f, 0}, (V){0, 2, -.06f}, .06f, .16f, 6, i % 3 ? CURTAIN : 0x4f7fb0);
    part(&q, (V){.4f, .1f, .26f}, (V){.4f, 2.4f, .26f}, .03f, .03f, 5, HONEYWOOD);
    part(&q, (V){.4f, 2.4f, .26f}, (V){.4f, 2.8f, .26f}, .1f, .01f, 4, TINLIT);
}
void armoryRoom(void) {
    float w = places[ARMORY].width, d = places[ARMORY].depth;
    box3(0, -.4f, 0, w, .37f, d, LIDDARK);
    flagstones(w, d, 1.9f, 0x676a88, 221, 99, 99);
    cavern(w, d, 8, 0x50526e, 0x2f3050, 231);
    for (int i = 0; i < armoryWallCount; i++) {
        const CryptWall *r = armoryWalls + i;
        box3(r->x, 0, r->z, r->wide, .4f, r->deep, PALACEDARK);
        box3(r->x, .4f, r->z, r->wide - .12f, 2.4f, r->deep - .06f, HONEYWOOD);
        box3(r->x, 2.8f, r->z, r->wide + .06f, .18f, r->deep + .06f, PIPEGOLD);
        bool tall = r->deep > r->wide;
        int n = (int)((tall ? r->deep : r->wide) / .5f);
        for (int k = 0; k < n; k++) // Shields, all the way along, both sides
            for (int s = -1; s <= 1; s += 2) {
                float u = -((tall ? r->deep : r->wide)) + (2 * k + 1) * (tall ? r->deep : r->wide) / n;
                V a = tall ? (V){r->x + s * (r->wide - .1f), 1.7f, r->z + u} : (V){r->x + u, 1.7f, r->z + s * (r->deep - .04f)}, b = a;
                *(tall ? &b.x : &b.z) += .1f * s;
                limb(a, b, .36f, .3f, 8, k % 3 == 0 ? CURTAIN : k % 3 == 1 ? 0x4f7fb0 : TIN);
                limb(b, (V){b.x + (tall ? .06f * s : 0), b.y, b.z + (tall ? 0 : .06f * s)}, .1f, .06f, 6, PIPELIT);
            }
    }
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 5; i++)
            suit(k * (w - 1), -9.6f + 6 * i + (i == 1 ? 1.8f : 0), k > 0 ? -PI / 2 : PI / 2, i + (k > 0));
    box3(0, .006f, 2.6f, 1.5f, .02f, 14.6f, 0x4f5f94);
    for (int k = -1; k <= 1; k += 2)
        box3(1.42f * k, .01f, 2.6f, .06f, .025f, 14.6f, PIPEGOLD);
    box3(5.8f, 0, -16.2f, .34f, .5f, .34f, HONEYWOOD);
    taper(4.4f, 0, -17, .3f, .26f, .5f, 8, HONEYWOOD); // A stool and a tin of polish
    taper(4.4f, .5f, -17, .14f, .14f, .1f, 8, CURTAIN);
    box3(-14.2f, 0, -4, .46f, .5f, .44f, HONEYWOOD);
    for (int i = 0; i < 4; i++)
        box3(-14.1f + .1f * (i % 2), .5f + .05f * i, -4 + .1f * (i % 3), .34f - .04f * i, .05f, .3f, i % 2 ? 0xf2d06a : 0xe98a72);
    box3(14.3f, 0, -4, .4f, .6f, .5f, PALACEDARK);
    taper(14.2f, .6f, -4, .34f, .38f, .4f, 9, TIN);
    taper(14.2f, 1, -4, .38f, .1f, .3f, 9, TINLIT);
    box3(13.84f, .74f, -4, .04f, .06f, .24f, LIDDARK);
    skyDoor(ARMORY_OUT, false);
    int first = nv;
    for (int i = 0; i < 2; i++)
        box3(0, .034f, ARMORY_LINE - .9f - .16f * i, w - .1f, .02f, .05f, i ? 0xffe3a3 : 0xffc64a);
    aglow(first);
}
static float fadingOut(const Enemy *e) {
    return e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
}
static void tinGuard(const Enemy *e, V pos, float t) {
    float gone = fadingOut(e), w = windUp(e), step = sinf(e->walk);
    bool open = e->stun || e->state == RECOVER;
    Stand q = {{pos.x, pos.y + .04f * fabsf(step) + .12f * gone, pos.z}, sinf(e->yaw), cosf(e->yaw), 1, 1 - .75f * gone};
    Color tin = e->flash ? 0xffffff : TIN, dark = e->flash ? 0xffffff : TINDARK, lit = e->flash ? 0xffffff : TINLIT;
    if (e->stun)
        q.o.x += .03f * sinf(t * 28);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.13f * k, .5f, 0}, (V){.14f * k, .06f, .16f * step * k}, .09f, .08f, 6, dark);
        part(&q, (V){.14f * k, .07f, .16f * step * k - .04f}, (V){.14f * k, .07f, .16f * step * k + .16f}, .09f, .07f, 6, tin);
    }
    part(&q, (V){0, .42f, 0}, (V){0, 1.02f, 0}, .3f, .34f, 9, tin); // A tin with a person's job
    part(&q, (V){0, 1, 0}, (V){0, 1.08f, 0}, .37f, .3f, 9, lit);
    part(&q, (V){0, .64f, 0}, (V){0, .7f, 0}, .345f, .345f, 9, 0xc4574a);
    part(&q, (V){0, 1.1f, 0}, (V){0, 1.44f, 0}, .2f, .23f, 8, tin); // The bucket it wears
    part(&q, (V){0, 1.44f, 0}, (V){0, 1.5f, 0}, .25f, .05f, 8, dark);
    part(&q, (V){0, 1.5f, 0}, (V){0, 1.74f, -.1f}, .03f, .08f, 5, 0xd9705a);
    if (gone < .7f)
        eyes(&q, .08f, 1.3f, .2f, .035f, e->wind ? 0xffb45c : 0x9fe0ff);
    // The tray, in front unless it's busy.
    V l = open ? (V){-.62f, .74f, -.1f} : (V){-.12f, .86f, .5f};
    part(&q, (V){-.32f, .94f, 0}, l, .07f, .06f, 5, dark);
    part(&q, l, (V){l.x, l.y, l.z + .07f}, .44f, .44f, 11, lit);
    part(&q, (V){l.x, l.y, l.z + .07f}, (V){l.x, l.y, l.z + .1f}, .34f, .34f, 11, tin);
    V r = {.44f, .8f + .8f * w, .2f - .3f * w + (e->state == RECOVER ? .3f : 0)};
    part(&q, (V){.32f, .94f, 0}, r, .07f, .06f, 5, dark);
    part(&q, r, (V){r.x, r.y + .5f * w + .1f, r.z + .7f - .6f * w}, .035f, .035f, 5, HONEYWOOD);
    part(&q, (V){r.x, r.y + .5f * w + .1f, r.z + .7f - .6f * w}, (V){r.x, r.y + .5f * w + .1f, r.z + .94f - .6f * w}, .13f, .1f, 6, lit); // A very large spoon
}
static void mothlight(const Enemy *e, V pos, float t) {
    float gone = fadingOut(e), w = windUp(e), flap = sinf(t * 13 + pos.x);
    Stand q = {{pos.x + .1f * sinf(t * 1.7f), pos.y + 1.05f + .12f * sinf(t * 2.3f + pos.z) + 1.4f * gone, pos.z}, sinf(e->yaw), cosf(e->yaw), 1 - .7f * gone, 1};
    Color fur = e->flash ? 0xffffff : 0xe8d8c0, wing = e->flash ? 0xffffff : 0xb08aa0, edge = e->flash ? 0xffffff : 0xf2c0a0;
    part(&q, (V){0, 0, -.36f}, (V){0, .04f, .06f}, .1f, .17f, 8, fur);
    part(&q, (V){0, .04f, .06f}, (V){0, .1f, .26f}, .18f, .13f, 8, fur);
    int first = nv;
    float glow = .16f + .1f * w + .015f * sinf(t * 6);
    part(&q, (V){0, -.06f, -.62f}, (V){0, 0, -.34f}, glow * .5f, glow, 8, e->wind ? 0xfff6d0 : 0xffd06a);
    aglow(first);
    for (int k = -1; k <= 1; k += 2) {
        V root = in(&q, .08f * k, .1f, .04f), tip = in(&q, .86f * k, .34f + .4f * flap, .3f), low = in(&q, .6f * k, .08f + .26f * flap, -.44f), back = in(&q, .08f * k, .02f, -.22f);
        tri(root, tip, low, wing);
        tri(root, low, tip, wing);
        tri(root, low, back, edge);
        tri(root, back, low, edge);
        part(&q, (V){.06f * k, .2f, .3f}, (V){.2f * k, .42f, .46f}, .016f, .04f, 4, fur);
    }
    if (gone < .6f)
        eyes(&q, .08f, .14f, .34f, .05f, 0x2c2a44);
}
// Twice as tall as anybody, beautifully polished, and nobody in it at all.
void emptyArmor(const Enemy *e, V pos, float yaw, float t, bool sitting) {
    float gone = fadingOut(e), w = windUp(e), step = sinf(e->walk), sit = sitting ? 1 : gone;
    bool cast = e->wind && e->pulse, toss = e->wind && e->move == BLOTS, slam = e->wind && !cast && !toss, rest = e->stun || e->state == RECOVER;
    Stand q = {{pos.x, pos.y, pos.z}, sinf(yaw), cosf(yaw), 1.32f, 1};
    Color tin = e->flash ? 0xffffff : 0xb8c2d8, dark = e->flash ? 0xffffff : 0x5a6488, gold = e->flash ? 0xffffff : THRONEGOLD;
    float hip = .92f - .42f * sit, breath = .02f * sinf(t * 1.4f);
    if (sitting || gone > .5f)
        part(&q, (V){0, 0, -.1f}, (V){0, .4f, -.1f}, .34f, .28f, 9, TINDARK); // The bucket
    for (int k = -1; k <= 1; k += 2) {
        V knee = {.24f * k, .5f, .1f + .42f * sit + .14f * step * k}, foot = {.25f * k, .08f, .5f * sit + .3f * step * k * (1 - sit)};
        part(&q, (V){.18f * k, hip, -.06f * sit}, knee, .16f, .13f, 7, dark);
        part(&q, knee, foot, .14f, .12f, 7, tin);
        part(&q, (V){foot.x, .08f, foot.z - .08f}, (V){foot.x, .07f, foot.z + .26f}, .13f, .09f, 7, tin);
        part(&q, (V){knee.x, knee.y, knee.z + .06f}, (V){knee.x, knee.y, knee.z + .16f}, .11f, .04f, 6, gold);
    }
    part(&q, (V){0, hip - .06f, 0}, (V){0, hip + .2f, 0}, .32f, .25f, 9, dark);
    part(&q, (V){0, hip + .18f, 0}, (V){0, hip + .82f + breath, 0}, .27f, .47f, 10, tin);
    part(&q, (V){0, hip + .82f + breath, 0}, (V){0, hip + .92f + breath, 0}, .47f, .22f, 10, gold);
    part(&q, (V){0, hip + .52f, .36f}, (V){0, hip + .52f, .46f}, .17f, .15f, 9, gold);
    part(&q, (V){0, hip + .52f, .45f}, (V){0, hip + .52f, .48f}, .08f, .08f, 8, LIDDARK); // A sun with nothing in the middle
    float neck = hip + 1.02f + breath, nod = (rest && !sitting ? .1f : 0) + .14f * gone;
    part(&q, (V){0, neck - .1f, 0}, (V){0, neck, .02f}, .13f, .17f, 8, LIDDARK);
    part(&q, (V){0, neck, .02f + nod}, (V){0, neck + .38f, nod}, .24f, .25f, 10, tin);
    part(&q, (V){0, neck + .38f, nod}, (V){0, neck + .54f, nod}, .25f, .1f, 10, dark);
    part(&q, (V){-.2f, neck + .22f, .2f + nod}, (V){.2f, neck + .22f, .2f + nod}, .05f, .05f, 5, LIDDARK);
    for (int i = 0; i < 5; i++) { // Its best hat
        float a = (i - 2) * .52f;
        part(&q, (V){.24f * sinf(a), neck + .38f, nod + .24f * cosf(a)}, (V){.28f * sinf(a), neck + .62f, nod + .28f * cosf(a)}, .06f, .02f, 5, gold);
    }
    for (int k = -1; k <= 1; k += 2) {
        V sh = {.52f * k, hip + .8f, 0}, el, ha;
        if (sitting || gone > .5f)
            el = (V){.56f * k, hip + .36f, .2f}, ha = (V){.26f * k, .62f, .56f}; // Hands on knees
        else if (cast)
            el = (V){.78f * k, hip + .8f + .3f * w, .1f}, ha = (V){.6f * k, hip + 1.1f + .5f * w, .2f};
        else if (k > 0)
            el = (V){.74f, hip + .5f + .5f * w, .1f - .2f * w}, ha = (V){.7f, hip + .3f + 1.1f * w, .5f - .7f * w};
        else
            el = (V){-.72f, hip + .44f, .1f}, ha = (V){-.62f, hip + .16f + (toss ? .5f * w : 0), .4f};
        part(&q, sh, el, .19f, .13f, 7, dark);
        part(&q, sh, (V){sh.x + .06f * k, sh.y + .1f, sh.z}, .25f, .14f, 8, tin);
        part(&q, el, ha, .13f, .1f, 7, tin);
        part(&q, ha, (V){ha.x, ha.y, ha.z + .1f}, .13f, .1f, 7, gold);
        if (k < 0 || sitting || gone > .3f || cast)
            continue;
        if (toss) // Something round, politely borrowed
            part(&q, (V){ha.x, ha.y + .1f, ha.z}, (V){ha.x, ha.y + .36f, ha.z}, .12f, .16f, 8, 0xffd98a);
        else {
            V tip = {ha.x + .1f, ha.y + .5f + .6f * w, ha.z + 1.1f - 1.3f * (slam ? w : 0)};
            part(&q, ha, tip, .06f, .03f, 5, TINLIT);
            part(&q, (V){ha.x - .16f, ha.y + .1f, ha.z + .1f}, (V){ha.x + .22f, ha.y + .1f, ha.z + .1f}, .05f, .05f, 5, gold);
        }
    }
    if (cast) {
        int first = nv;
        for (int i = 0; i < 12; i++) {
            float a = i * PI / 6 + t * 2, r = .4f + .7f * w;
            V p = in(&q, r * sinf(a), hip + 1.7f + .2f * w, .2f + r * .4f * cosf(a));
            taper(p.x, p.y, p.z, .05f, .02f, .08f, 4, 0xffbc56);
        }
        aglow(first);
    }
}
void armoryScene(const Game *g) {
    float t = g->poseTime * DT;
    int first = nv;
    taper(5.8f, .5f, -16.2f, .15f, .19f, .34f, 8, 0xffe6a0);
    aglow(first);
    taper(5.8f, .84f, -16.2f, .24f, .03f, .2f, 8, PIPEGOLD);
    lampPool(ARMORY, 5.4f, -15.6f, 4.2f, 165);
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 3; i++) {
            float x = 7.6f * k, z = -9.4f + 9 * i;
            if (inView(x, z, 3))
                glowPool(ARMORY, x, z, 2.4f, 70, 0xffc873);
        }
    if (g->p.city & BEAT_ARMOR && g->enemy[EMPTY_FOE].fading < 2 && inView(0, 16.6f, 2)) {
        static const Enemy still = {0};
        emptyArmor(&still, (V){0, 0, 16.6f}, PI, t, true);
        glowPool(ARMORY, 0, 15.4f, 2.4f, 110, 0xffd98a);
    }
}
void armorBody(const Enemy *e, int kind, V pos, float t) {
    if (e->fading == 1)
        return;
    if (kind == TIN_GUARD)
        tinGuard(e, pos, t);
    else if (kind == MOTHLIGHT)
        mothlight(e, pos, t);
    else
        emptyArmor(e, pos, e->yaw, t, false);
}
