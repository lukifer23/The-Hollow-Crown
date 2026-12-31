#include <stdlib.h>
#include "callroom.h"
#include "manners.h"
#include "rig.h"
#include "room.h"

// The Midwinter Fair, and the shed where things are made by hand. The rules
// are in src/game/snowfair.c.
enum { SNOWLIT = 0xf2f7ff, SNOWDIM = 0xd2def2, SNOWBLUE = 0xb8cae8, FIRGREEN = 0x3f7a5c, FIRDARK = 0x2f5f4c, RIBBON = 0xd8433f, STRAWY = 0xe6c274, FAIRWOOD = 0xa8714a, TINNY = 0xc9d6dc };
static const Color lanternInk[TREE_LANTERNS] = {0xffe27a, 0xfff6d0, 0xf4fbff, 0x7fd8ff, 0xffb27a, 0x9ff0a0};
static const Guest nutmegLook = {2, 3, 1, 0, 2, FERRY_COAT}, bobbinLook = {5, 1, 4, 2, 1, PATCHWORK}, quoitsLook = {6, 4, 2, 3, 3, POST_RIDER}, bodgeLook = {3, 0, 3, 5, 0, SMITH_APRON};
static const float HOOP_X = 10, ALLEY_X = -10, POLE_X = 10.4f, POLE_Z = 3.6f, BELL_AT = 4.5f;

static float speck(int i) {
    float v = sinf(i * 78.233f) * 43758.547f;
    return v - floorf(v);
}
// ---- The hill, which never changes
static void fir(float x, float z, float s, int seed) {
    limb((V){x, -.2f, z}, (V){x, .9f * s, z}, .2f * s, .16f * s, 6, BARK);
    for (int k = 0; k < 4; k++) {
        float y = (.55f + .72f * k) * s, r = (1.35f - .3f * k) * s;
        taper(x, y, z, r, .22f * s, .95f * s, 8, k % 2 ? FIRGREEN : shade(FIRDARK, 1 + .1f * (seed % 3)));
        taper(x, y + .5f * s, z, r * .62f, .16f * s, .5f * s, 8, SNOWLIT);
    }
}
static void lampPost(float x, float z) {
    limb((V){x, 0, z}, (V){x, 2.2f, z}, .07f, .05f, 6, INKY);
    box3(x, 2.18f, z, .17f, .05f, .17f, INKY);
    taper(x, 2.6f, z, .22f, .02f, .18f, 4, INKY);
    taper(x, 2.74f, z, .13f, .03f, .06f, 5, SNOWLIT);
}
static void bunting(V a, V b, int flags, int seed) {
    V last = a;
    for (int i = 1; i <= flags; i++) {
        float u = i / (float)flags, sag = .55f * 4 * u * (1 - u);
        V p = {a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u - sag, a.z + (b.z - a.z) * u};
        limb(last, p, .014f, .014f, 3, 0xf6ecd2);
        V m = {(last.x + p.x) / 2, (last.y + p.y) / 2, (last.z + p.z) / 2}, d = {(p.x - last.x) * .32f, 0, (p.z - last.z) * .32f};
        Color c = gay[(i + seed) % 6];
        tri((V){m.x - d.x, m.y, m.z - d.z}, (V){m.x + d.x, m.y, m.z + d.z}, (V){m.x, m.y - .34f, m.z}, c);
        tri((V){m.x + d.x, m.y, m.z + d.z}, (V){m.x - d.x, m.y, m.z - d.z}, (V){m.x, m.y - .34f, m.z}, c);
        last = p;
    }
}
static void stallRoof(float x, float z, float w, float d, Color a, Color b) {
    for (int k = -1; k <= 1; k += 2)
        for (int j = -1; j <= 1; j += 2)
            limb((V){x + w * k, 0, z + d * j}, (V){x + w * k, 2.75f, z + d * j}, .07f, .06f, 6, FAIRWOOD);
    int n = 8;
    for (int i = 0; i < n; i++) {
        float u = x - w - .25f + (2 * w + .5f) * i / n, v = u + (2 * w + .5f) / n;
        Color c = i % 2 ? a : b;
        for (int k = -1; k <= 1; k += 2) {
            float edge = z + (d + .35f) * k;
            quad((V){u, 3.35f, z}, (V){v, 3.35f, z}, (V){v, 2.72f, edge}, (V){u, 2.72f, edge}, k < 0 ? c : shade(c, .86f));
            tri((V){u, 2.72f, edge}, (V){v, 2.72f, edge}, (V){(u + v) / 2, 2.45f, edge}, c);
            tri((V){v, 2.72f, edge}, (V){u, 2.72f, edge}, (V){(u + v) / 2, 2.45f, edge}, c);
        }
    }
    limb((V){x - w - .25f, 3.37f, z}, (V){x + w + .25f, 3.37f, z}, .1f, .1f, 6, SNOWLIT);
}
static float hoopZ(float power) { // Where on the board that would be
    return -8.4f + 5 * power;
}
static float hoopY(float power) {
    return .52f + .62f * power;
}
static void makingShed(void) {
    const float x = 11.5f, z = 14, h = 2.9f, front = z - h;
    box3(x, 0, z, h, .4f, h, 0x8d92a4);
    box3(x, .4f, z, h - .06f, 2.3f, h - .06f, 0xc97a5a);
    for (int i = 0; i < 7; i++)
        box3(x, .62f + .31f * i, z, h - .03f, .025f, h - .03f, 0xa85f48);
    for (int k = -1; k <= 1; k += 2) {
        box3(x + h * k, .3f, front, .12f, 2.5f, .12f, 0xf6ecd2);
        quad((V){x, 4.6f, front - .4f}, (V){x, 4.6f, z + h + .4f}, (V){x + (h + .45f) * k, 2.5f, z + h + .4f}, (V){x + (h + .45f) * k, 2.5f, front - .4f}, k > 0 ? SNOWDIM : SNOWLIT);
        quad((V){x + (h + .45f) * k, 2.38f, front - .4f}, (V){x + (h + .45f) * k, 2.38f, z + h + .4f}, (V){x, 4.48f, z + h + .4f}, (V){x, 4.48f, front - .4f}, 0x8a5a44);
        limb((V){x, 4.55f, front - .42f}, (V){x + (h + .47f) * k, 2.42f, front - .42f}, .09f, .09f, 5, 0xf6ecd2);
    }
    for (int s = -1; s <= 1; s += 2)
        for (int k = -1; k <= 1; k += 2)
            tri((V){x - h * k, 2.66f, z + (h - .05f) * s}, (V){x + h * k, 2.66f, z + (h - .05f) * s}, (V){x, 4.5f, z + (h - .05f) * s}, 0xc97a5a);
    box3(x - 1.6f, 3.2f, z + 1, .3f, 1.9f, .3f, 0x9a8f98);
    box3(x - 1.6f, 5.08f, z + 1, .36f, .1f, .36f, SNOWLIT);
    Face face = {x, front + .02f, 0, -1};
    doorway(&face, 0, .78f, 2.05f, 0xf6ecd2, 0x2f8a7c, BRASSY);
    static const Glazing warm = {0xf6ecd2, 0xf6ecd2, 0xffe2a0, OAKDARK, true};
    for (int k = -1; k <= 1; k += 2) {
        window(&face, 1.85f * k, 1.05f, .5f, 1.05f, false, &warm);
        wallLantern(&face, 1.12f * k, 2, 0xffd98a);
    }
    // A pair of very big scissors, over the door
    for (int k = -1; k <= 1; k += 2) {
        limb((V){x, 3.15f, front - .1f}, (V){x + .42f * k, 3.75f, front - .1f}, .06f, .02f, 4, TINNY);
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4, b = a + PI / 4;
            limb((V){x - .3f * k + .16f * cosf(a), 2.84f + .16f * sinf(a), front - .1f}, (V){x - .3f * k + .16f * cosf(b), 2.84f + .16f * sinf(b), front - .1f}, .035f, .035f, 4, RIBBON);
        }
    }
}
void snowfairGround(void) {
    int first = nv;
    for (int j = 0; j < 14; j++)
        for (int i = 0; i < 14; i++) {
            float x = -35 + 5.f * i, z = -35 + 5.f * j;
            quad((V){x, 0, z}, (V){x + 5, 0, z}, (V){x + 5, 0, z + 5}, (V){x, 0, z + 5}, SNOWLIT);
        }
    for (int i = first; i < nv; i++) { // Trodden, where people go
        float x = verts[i].x, z = verts[i].z, lane = z < 0 ? clamp(1.8f - fabsf(x) * .6f, 0, 1) : 0, middle = clamp(1.7f - hypotf(x, z + 2) * .16f, 0, 1);
        Color c = blend(blend(SNOWLIT, SNOWDIM, .5f + .5f * sinf(x * .33f + z * .51f)), 0xc6cfe4, .8f * fmaxf(lane, middle));
        verts[i].r = c >> 16, verts[i].g = c >> 8, verts[i].b = c;
    }
    for (int i = 0; i < 20; i++) // Footprints, up the lane. Nearly all one way
        taper(.34f * (i % 2 ? 1 : -1) + .2f * sinf(i), .004f, -20 + .78f * i, .12f, .1f, .012f, 6, 0xaebbd8);
    for (int i = 0; i < 30; i++) { // Banks, and firs all the way round
        float a = i * 2 * PI / 30, b = a + 2 * PI / 30 + .01f;
        if (cosf(a + .1f) < -.985f)
            continue;
        V p = {23 * sinf(a), -.05f, 24 * cosf(a)}, q = {23 * sinf(b), -.05f, 24 * cosf(b)}, u = {34 * sinf(b), 3.2f, 35 * cosf(b)}, v = {34 * sinf(a), 3.2f, 35 * cosf(a)};
        quad(p, q, u, v, i % 2 ? SNOWDIM : 0xdce6f6);
    }
    for (int i = 0; i < 46; i++) {
        float a = i * 2 * PI / 46 + .05f, r = 24.5f + 7 * speck(i), x = r * sinf(a), z = 1.04f * r * cosf(a);
        if (z < -17 && fabsf(x) < 4.5f)
            continue;
        fir(x, z, 1.1f + .8f * speck(i + 50), i);
    }
    for (int k = -1; k <= 1; k += 2) { // The top of the lane
        lampPost(2.6f * k, -19.4f);
        lampPost(4.6f * k, -8.2f);
        lampPost(5.4f * k, 9.4f);
        limb((V){1.9f * k, 0, -17}, (V){1.9f * k, 3.4f, -17}, .1f, .08f, 7, FAIRWOOD);
        taper(1.9f * k, 3.38f, -17, .13f, .03f, .1f, 6, SNOWLIT);
        for (int i = 0; i < 4; i++)
            limb((V){1.9f * k + .1f * sinf(i * 3.1f), .4f + .75f * i, -17.09f}, (V){1.9f * k - .1f * sinf(i * 3.1f), .85f + .75f * i, -17.09f}, .03f, .03f, 4, RIBBON);
    }
    box3(0, 2.75f, -17, 1.95f, .62f, .06f, 0x2f6a5c);
    box3(0, 2.7f, -17, 2, .05f, .08f, BRASSY);
    box3(0, 3.37f, -17, 2, .05f, .08f, BRASSY);
    quad((V){-2.05f, 3.43f, -17.1f}, (V){2.05f, 3.43f, -17.1f}, (V){2.05f, 3.43f, -16.9f}, (V){-2.05f, 3.43f, -16.9f}, SNOWLIT);
    for (int k = 0; k < 3; k++) { // A star, a moon and a snowman: it's a fair, whatever you can read
        float x = -1.2f + 1.2f * k;
        for (int s = -1; s <= 1; s += 2) {
            float z = -17 + .075f * s;
            if (k == 0)
                for (int i = 0; i < 5; i++)
                    limb((V){x, 3.05f, z}, (V){x + .22f * sinf(i * 2 * PI / 5), 3.05f + .22f * cosf(i * 2 * PI / 5), z}, .07f, .005f, 4, 0xffe27a);
            else if (k == 1)
                for (int i = 0; i < 7; i++)
                    ball((V){x + .17f * cosf(.9f + i * .62f), 3.05f + .17f * sinf(.9f + i * .62f), z}, .035f + .018f * (3 - abs(i - 3)), 0xfff3bd);
            else {
                ball((V){x, 2.94f, z}, .14f, SNOWLIT);
                ball((V){x, 3.15f, z}, .1f, SNOWLIT);
                limb((V){x, 3.15f, z + .08f * s}, (V){x, 3.14f, z + .2f * s}, .02f, .004f, 4, 0xff8f3a);
            }
        }
    }
    bunting((V){1.9f, 3.3f, -17}, (V){4.6f, 2.4f, -8.2f}, 11, 0);
    bunting((V){-1.9f, 3.3f, -17}, (V){-4.6f, 2.4f, -8.2f}, 11, 3);
    bunting((V){4.6f, 2.4f, -8.2f}, (V){5.4f, 2.4f, 9.4f}, 16, 1);
    bunting((V){-4.6f, 2.4f, -8.2f}, (V){-5.4f, 2.4f, 9.4f}, 16, 4);
    // Hoops: a sloping board with five pegs on it
    stallRoof(HOOP_X, -5.7f, 2.35f, 3.2f, 0x4a8fd0, 0xfaf4e4);
    quad((V){HOOP_X - 2.1f, hoopY(-.1f), hoopZ(-.1f)}, (V){HOOP_X + 2.1f, hoopY(-.1f), hoopZ(-.1f)}, (V){HOOP_X + 2.1f, hoopY(1.05f), hoopZ(1.05f)}, (V){HOOP_X - 2.1f, hoopY(1.05f), hoopZ(1.05f)}, 0x2f6a8a);
    for (int i = 1; i < 5; i++)
        limb((V){HOOP_X - 2.1f, hoopY(.2f * i) + .01f, hoopZ(.2f * i)}, (V){HOOP_X + 2.1f, hoopY(.2f * i) + .01f, hoopZ(.2f * i)}, .014f, .014f, 3, 0x9fd0e8);
    box3(HOOP_X, 0, -8.95f, 2.3f, .72f, .1f, FAIRWOOD);
    box3(HOOP_X, .7f, -9, 2.4f, .07f, .2f, HONEYPINE);
    for (int k = -1; k <= 1; k += 2)
        box3(HOOP_X + 2.2f * k, 0, -5.8f, .06f, 1.15f, 2.9f, 0x3f7fc0);
    box3(HOOP_X, 0, -2.6f, 2.3f, 2.1f, .07f, 0x3f7fc0);
    for (int i = 0; i < HOOP_PEGS; i++) {
        V m = {HOOP_X + 1.6f * hoopPegs[i].x, hoopY(hoopPegs[i].z), hoopZ(hoopPegs[i].z)};
        taper(m.x, m.y, m.z, .16f, .13f, .05f, 8, 0xfaf4e4);
        limb(m, (V){m.x, m.y + .5f, m.z}, .055f, .045f, 7, gay[i]);
        ball((V){m.x, m.y + .53f, m.z}, .075f, 0xffe27a);
    }
    // Tin snowmen, and a wall for missing at
    stallRoof(ALLEY_X, -5.7f, 2.45f, 3.2f, RIBBON, 0xfaf4e4);
    box3(ALLEY_X, 0, -8.95f, 2.4f, .72f, .1f, FAIRWOOD);
    box3(ALLEY_X, .7f, -9, 2.5f, .07f, .2f, HONEYPINE);
    box3(ALLEY_X, 0, -2.6f, 2.45f, 2.4f, .07f, 0x35507a);
    for (int i = 0; i < 9; i++)
        ball((V){ALLEY_X - 2 + .5f * i, 1.5f + .6f * speck(i), -2.68f}, .04f + .03f * speck(i + 7), SNOWLIT);
    for (int k = 0; k < 3; k++) {
        float z = -6 + 1.4f * k, y = .55f + .3f * k;
        box3(ALLEY_X, 0, z + .1f, 2.4f, y - .06f, .06f, k % 2 ? 0x8fb8dc : 0x6f9cc8);
        limb((V){ALLEY_X - 2.4f, y - .05f, z}, (V){ALLEY_X + 2.4f, y - .05f, z}, .03f, .03f, 5, INKY);
    }
    for (int i = 0; i < 11; i++) // Plenty more snow
        ball((V){ALLEY_X - 1.4f + .19f * (i % 6) + .1f * (i / 6), .84f + .13f * (i / 6), -9}, .1f, i % 2 ? SNOWLIT : 0xe6f0ff);
    // The pole, with numbers up it that don't mean anything
    box3(POLE_X, 0, POLE_Z, .72f, .16f, .72f, FAIRWOOD);
    box3(POLE_X, .1f, POLE_Z + .1f, .24f, 4.35f, .06f, 0xfaf4e4);
    for (int i = 0; i < 9; i++)
        box3(POLE_X, .75f + .42f * i, POLE_Z + .05f, .16f + .012f * i, .07f, .03f, gay[i % 6]);
    for (int k = -1; k <= 1; k += 2)
        limb((V){POLE_X + .24f * k, .1f, POLE_Z}, (V){POLE_X + .24f * k, 4.5f, POLE_Z}, .04f, .04f, 5, RIBBON);
    taper(POLE_X, .16f, POLE_Z - .45f, .22f, .22f, .1f, 9, INKY);
    // The table, one bench, and stools for people who come late
    box3(-9.4f, .74f, 4, .85f, .07f, 3.4f, 0xfaf4e4);
    for (int i = 0; i < 17; i++)
        for (int k = -1; k <= 1; k += 2)
            tri((V){-9.4f + .86f * k, .75f, .6f + .4f * i}, (V){-9.4f + .86f * k, .75f, 1 + .4f * i}, (V){-9.4f + .87f * k, .5f, .8f + .4f * i}, i % 2 ? RIBBON : 0xfaf4e4),
            tri((V){-9.4f + .86f * k, .75f, 1 + .4f * i}, (V){-9.4f + .86f * k, .75f, .6f + .4f * i}, (V){-9.4f + .87f * k, .5f, .8f + .4f * i}, i % 2 ? RIBBON : 0xfaf4e4);
    for (int k = -1; k <= 1; k += 2)
        for (int j = -1; j <= 1; j++)
            limb((V){-9.4f + .6f * k, 0, 4 + 2.9f * j}, (V){-9.4f + .5f * k, .75f, 4 + 2.9f * j}, .07f, .06f, 6, FAIRWOOD);
    box3(-11.2f, .4f, 4, .26f, .08f, 3.1f, FAIRWOOD);
    for (int j = -1; j <= 1; j += 2)
        box3(-11.2f, 0, 4 + 2.4f * j, .2f, .42f, .12f, FAIRWOOD);
    limb((V){-9.4f, .8f, 7.1f}, (V){-9.4f, 1.6f, 7.1f}, .04f, .04f, 5, BRASSY); // A bell for supper
    // The great tree, right in the middle of everything
    limb((V){0, -.2f, 10.4f}, (V){0, 2.2f, 10.4f}, .85f, .6f, 9, BARK);
    for (int k = 0; k < 6; k++) {
        float y = 1.6f + 1.25f * k, r = 3.7f - .58f * k;
        taper(0, y, 10.4f, r, r * .3f, 1.75f, 12, k % 2 ? FIRGREEN : 0x35694f);
        for (int i = 0; i < 9; i++) { // Snow, on whatever sticks out
            float a = i * 2 * PI / 9 + k;
            taper(r * .8f * sinf(a), y + .2f, 10.4f + r * .8f * cosf(a), .34f, .12f, .16f, 6, SNOWLIT);
        }
    }
    for (int k = 0; k < 5; k++) // Strings of beads, hung from one sticking-out bit to the next
        for (int i = 0; i < 12; i++) {
            float y = 1.72f + 1.25f * k, r = 3.72f - .58f * k, a = i * PI / 6 + .3f * k, b = a + PI / 6, m = a + PI / 12;
            V p = {r * sinf(a), y, 10.4f + r * cosf(a)}, q = {r * sinf(b), y, 10.4f + r * cosf(b)}, low = {1.02f * r * sinf(m), y - .22f, 10.4f + 1.02f * r * cosf(m)};
            limb(p, low, .035f, .035f, 4, i % 2 ? RIBBON : BRASSY);
            limb(low, q, .035f, .035f, 4, i % 2 ? RIBBON : BRASSY);
        }
    makingShed();
    // Four sledges, all asleep, and a castle
    for (int i = 0; i < 3; i++) {
        float x = 6.2f + .72f * i;
        for (int k = -1; k <= 1; k += 2) {
            limb((V){x + .2f * k, .04f, -16.8f}, (V){x + .2f * k, .04f, -15.8f}, .03f, .03f, 4, TINNY);
            limb((V){x + .2f * k, .04f, -15.8f}, (V){x + .2f * k, .34f, -15.6f}, .03f, .03f, 4, TINNY);
        }
        box3(x, .2f, -16.3f, .26f, .06f, .48f, gay[i]);
    }
    box3(7, .3f, -16.95f, .9f, .07f, .24f, gay[4]);
    for (int i = 0; i < 4; i++) {
        float x = -6.6f + 1.1f * (i % 2 ? 1 : -1), z = 14.6f + 1.1f * (i / 2 ? 1 : -1);
        taper(x, 0, z, .5f, .42f, 1.35f, 9, 0xe6f0ff);
        taper(x, 1.33f, z, .5f, .04f, .5f, 9, SNOWLIT);
    }
    for (int k = -1; k <= 1; k += 2) {
        box3(-6.6f, 0, 14.6f + 1.1f * k, 1.1f, 1, .2f, SNOWLIT);
        box3(-6.6f + 1.1f * k, 0, 14.6f, .2f, 1, 1.1f, SNOWLIT);
    }
    box3(-6.6f, 0, 13.27f, .3f, .7f, .04f, 0x5f7098);
    limb((V){-7.7f, 1.8f, 13.5f}, (V){-7.7f, 2.4f, 13.5f}, .02f, .02f, 4, OAKDARK);
    tri((V){-7.7f, 2.4f, 13.5f}, (V){-7.7f, 2.15f, 13.5f}, (V){-7.3f, 2.28f, 13.5f}, RIBBON);
    tri((V){-7.7f, 2.15f, 13.5f}, (V){-7.7f, 2.4f, 13.5f}, (V){-7.3f, 2.28f, 13.5f}, RIBBON);
    for (int i = 0; i < 7; i++) { // Logs, round the fire
        float a = i * 2 * PI / 7;
        limb((V){1.1f * sinf(a), .06f, -2 + 1.1f * cosf(a)}, (V){.15f * sinf(a), .62f, -2 + .15f * cosf(a)}, .12f, .09f, 6, BARK);
        ball((V){1.32f * sinf(a + .4f), .08f, -2 + 1.32f * cosf(a + .4f)}, .17f, 0x8d92a4);
    }
}

// ---- Lanterns. The same six on the bench, in a hand and on the tree.
void paperLantern(int kind, V m, float s, float t, bool lit) {
    Color c = lit ? lanternInk[kind] : shade(lanternInk[kind], .8f);
    float turn = .5f * sinf(t * .6f + kind);
    Stand q = {m, sinf(turn), cosf(turn), s, 1};
    limb((V){m.x, m.y + .42f * s, m.z}, (V){m.x, m.y + .75f * s, m.z}, .012f * s, .012f * s, 3, 0xf6ecd2);
    int first = nv;
    if (kind == STAR_LANTERN)
        for (int i = 0; i < 5; i++) {
            float a = i * 2 * PI / 5;
            part(&q, (V){0}, (V){.42f * sinf(a), .42f * cosf(a), 0}, .16f, .012f, 5, i % 2 ? c : shade(c, .93f));
        }
    if (kind == MOON_LANTERN)
        for (int i = 0; i < 8; i++) {
            float a = .8f + i * .6f, b = a + .6f, w = .13f - .028f * fabsf(i - 3.5f), v = .13f - .028f * fabsf(i - 2.5f);
            part(&q, (V){.28f * cosf(a), .28f * sinf(a), 0}, (V){.28f * cosf(b), .28f * sinf(b), 0}, fmaxf(w, .02f), fmaxf(v, .02f), 6, c);
        }
    if (kind == SNOW_LANTERN) {
        part(&q, (V){0, -.4f, 0}, (V){0, -.02f, 0}, .2f, .2f, 8, c);
        part(&q, (V){0, -.02f, 0}, (V){0, .26f, 0}, .15f, .13f, 8, c);
    }
    if (kind == FISH_LANTERN) {
        part(&q, (V){-.34f, 0, 0}, (V){0, 0, 0}, .04f, .22f, 8, c);
        part(&q, (V){0, 0, 0}, (V){.32f, 0, 0}, .22f, .07f, 8, shade(c, .94f));
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){.28f, 0, 0}, (V){.52f, .2f * k, 0}, .06f, .02f, 5, 0xff9fc4);
    }
    if (kind == OWL_LANTERN) {
        part(&q, (V){0, -.32f, 0}, (V){0, .02f, 0}, .16f, .25f, 9, c);
        part(&q, (V){0, .02f, 0}, (V){0, .3f, 0}, .25f, .17f, 9, shade(c, .95f));
        for (int k = -1; k <= 1; k += 2) {
            part(&q, (V){.12f * k, .27f, 0}, (V){.2f * k, .46f, 0}, .07f, .01f, 4, c);
            part(&q, (V){.1f * k, .12f, .19f}, (V){.1f * k, .12f, .25f}, .085f, .085f, 9, 0xfffbe0);
        }
    }
    if (kind == DRAGON_LANTERN) {
        part(&q, (V){-.42f, -.02f, 0}, (V){-.12f, -.06f, 0}, .02f, .15f, 6, c);
        part(&q, (V){-.12f, -.06f, 0}, (V){.16f, 0, 0}, .15f, .17f, 8, shade(c, 1.04f));
        part(&q, (V){.16f, 0, 0}, (V){.3f, .26f, 0}, .13f, .09f, 6, c);
        part(&q, (V){.24f, .28f, 0}, (V){.5f, .24f, 0}, .11f, .05f, 6, c);
        for (int k = -1; k <= 1; k += 2) {
            V root = in(&q, 0, .1f, .06f * k), tip = in(&q, -.22f, .46f, .3f * k), back = in(&q, -.3f, .1f, .22f * k);
            tri(root, tip, back, 0xffd98a);
            tri(root, back, tip, 0xffd98a);
        }
    }
    if (lit)
        aglow(first);
    // What the light doesn't come through
    if (kind == SNOW_LANTERN) {
        part(&q, (V){0, .27f, 0}, (V){0, .4f, 0}, .1f, .09f, 7, INKY);
        part(&q, (V){0, .25f, 0}, (V){0, .275f, 0}, .17f, .17f, 7, INKY);
        part(&q, (V){0, .12f, .12f}, (V){0, .11f, .26f}, .025f, .004f, 4, 0xff8f3a);
    }
    if (kind == OWL_LANTERN)
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){.1f * k, .12f, .245f}, (V){.1f * k, .12f, .262f}, .04f, .04f, 7, INKY);
    if (kind == FISH_LANTERN || kind == DRAGON_LANTERN)
        for (int k = -1; k <= 1; k += 2)
            part(&q, kind == FISH_LANTERN ? (V){-.2f, .05f, .1f * k} : (V){.36f, .31f, .08f * k}, kind == FISH_LANTERN ? (V){-.2f, .05f, .14f * k} : (V){.36f, .31f, .105f * k}, .03f, .025f, 6, INKY);
}
static const V hooks[TREE_LANTERNS] = {{0, 9.95f, 10.4f}, {-1.9f, 4.7f, 8.6f}, {1.7f, 2.3f, 7.5f}, {-2.3f, 2.5f, 7.9f}, {1.85f, 4.6f, 8.6f}, {-.1f, 3.7f, 7.7f}};
static void theTree(const Game *g, float t) {
    const Save *p = &g->p;
    bool dark = feastOn(g) && g->fair.page < 5, all = lanternsUp(p) == TREE_LANTERNS && !dark;
    float sway = .05f * sinf(t * .9f);
    if (!inView(0, 10.4f, 5))
        return;
    for (int k = 0; k < TREE_LANTERNS; k++) {
        V m = hooks[k];
        if (!lanternUp(p, k)) {
            limb((V){m.x, m.y + .5f, m.z}, (V){m.x, m.y + .3f, m.z}, .02f, .02f, 4, BRASSY);
            limb((V){m.x, m.y + .3f, m.z}, (V){m.x + .1f, m.y + .34f, m.z}, .02f, .02f, 4, BRASSY);
            continue;
        }
        m.x += sway * (k % 2 ? 1 : -1);
        paperLantern(k, m, k == STAR_LANTERN ? 1.7f : 1.15f, t, !dark);
        if (!dark)
            glowPool(SNOW_FAIR, m.x, m.z - 1.4f, 1.6f, all ? 110 : 70, lanternInk[k]);
    }
    int first = nv;
    for (int k = 0; all && k < 5; k++) // And then every little light on it
        for (int i = 0; i < 12; i++) {
            float r = 3.8f - .58f * k, a = i * PI / 6 + .3f * k;
            if (cosf(a) < .5f) // Nobody goes round the back
                ball((V){r * sinf(a), 1.72f + 1.25f * k, 10.4f + r * cosf(a)}, .085f + .025f * sinf(t * 2.2f + i * 1.9f + k), gay[(i + k) % 6]);
        }
    aglow(first);
}
static void theFire(const Game *g, float t) {
    if (!inView(0, -2, 2))
        return;
    int first = nv;
    float up = g->fair.warm ? 1.2f : 1;
    for (int i = 0; i < 5; i++) {
        float a = i * 1.256f, h = up * (1.05f + .22f * sinf(t * 7 + i * 2.1f)) * (i ? .72f : 1.15f), r = i ? .3f : 0;
        limb((V){r * sinf(a), .16f, -2 + r * cosf(a)}, (V){(r + .05f * sinf(t * 5 + i)) * sinf(a), .16f + h, -2 + r * cosf(a) * .6f}, i ? .26f : .34f, .01f, 6, i % 2 ? 0xffa02e : 0xff7a2a);
    }
    limb((V){0, .16f, -2}, (V){.03f * sinf(t * 9), .8f, -2}, .2f, .01f, 6, 0xffe27a);
    for (int i = 0; i < 7; i++) { // Sparks
        float k = fmodf(t * (.5f + .1f * i) + i * .37f, 1);
        ball((V){.4f * sinf(i * 2.3f + 3 * k), 1 + 2.3f * k, -2 + .4f * cosf(i * 2.3f + 2 * k)}, .035f * (1 - k) + .004f, 0xffc45c);
    }
    aglow(first);
    glowPool(SNOW_FAIR, 0, -2, 4.4f, 130, 0xffa24a);
}
static void fairLights(float t) {
    static const float at[][2] = {{2.6f, -19.4f}, {-2.6f, -19.4f}, {4.6f, -8.2f}, {-4.6f, -8.2f}, {5.4f, 9.4f}, {-5.4f, 9.4f}};
    for (int i = 0; i < COUNT(at); i++) {
        if (!inView(at[i][0], at[i][1], 2))
            continue;
        int first = nv;
        taper(at[i][0], 2.23f, at[i][1], .12f, .15f, .37f, 6, shade(0xffdf9a, 1 + .04f * sinf(t * 3 + i)));
        aglow(first);
        glowPool(SNOW_FAIR, at[i][0], at[i][1], 2.6f, 100, 0xffc86a);
    }
}
static void hoop(V m, float tilt, Color c) {
    for (int i = 0; i < 10; i++) {
        float a = i * PI / 5, b = a + PI / 5, r = .21f;
        limb((V){m.x + r * sinf(a), m.y + r * cosf(a) * sinf(tilt), m.z + r * cosf(a) * cosf(tilt)}, (V){m.x + r * sinf(b), m.y + r * cosf(b) * sinf(tilt), m.z + r * cosf(b) * cosf(tilt)}, .035f, .035f, 5, c);
    }
}
static void hoops(const Game *g, float t) {
    const Snowfair *f = &g->fair;
    bool mine = g->page == FAIR_GAME && f->game - 1 == HOOP_GAME;
    if (!inView(HOOP_X, -5.7f, 4))
        return;
    for (int i = 0; i < (mine ? HOOPS - f->shots : HOOPS); i++)
        hoop((V){HOOP_X - 1.6f + .3f * i, .8f + .03f * i, -9}, 0, gay[i]);
    if (!mine)
        return;
    int stacked[HOOP_PEGS] = {0};
    for (int i = 0; i < f->shots; i++) {
        float x = HOOP_X + 1.6f * f->hoops[i][0], pw = f->hoops[i][1];
        V to = {x, hoopY(pw) + .05f, hoopZ(pw)};
        if (i == f->shots - 1 && f->flying) {
            float u = 1 - renderRecovery(f->flying) / (float)HOOP_FLIES;
            V from = {HOOP_X + .4f * f->hoops[i][0], 1.35f, -9.7f};
            hoop((V){from.x + (to.x - from.x) * u, from.y + (to.y - from.y) * u + 1.9f * u * (1 - u), from.z + (to.z - from.z) * u}, .5f * sinf(u * 9), gay[i]);
            continue;
        }
        for (int k = 0; k < HOOP_PEGS; k++)
            if (f->hoops[i][0] == hoopPegs[k].x && pw == hoopPegs[k].z)
                to.y += .09f * stacked[k]++;
        hoop(to, .12f, gay[i]);
    }
    if (f->flying || f->shots >= HOOPS)
        return;
    int first = nv; // Where it would come down if you let go now
    V m = {HOOP_X + 1.6f * f->aim, hoopY(f->power) + .03f, hoopZ(f->power)};
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6;
        limb((V){m.x + .27f * sinf(a), m.y + .034f * cosf(a), m.z + .27f * cosf(a)}, (V){m.x + .27f * sinf(b), m.y + .034f * cosf(b), m.z + .27f * cosf(b)}, .022f, .022f, 4, 0xfff6a0);
    }
    tri((V){m.x - .1f, m.y + .85f + .05f * sinf(t * 5), m.z}, (V){m.x + .1f, m.y + .85f + .05f * sinf(t * 5), m.z}, (V){m.x, m.y + .66f + .05f * sinf(t * 5), m.z}, 0xfff6a0);
    aglow(first);
}
static void tinSnowman(V m, float down, int k) {
    float lean = down * 1.35f, c = cosf(lean), s = sinf(lean);
#define UP(h) (V){m.x, m.y + (h) * c, m.z + (h) * s}
    limb(UP(0), UP(.34f), .2f, .25f, 9, TINNY);
    limb(UP(.34f), UP(.46f), .25f, .13f, 9, shade(TINNY, 1.05f));
    limb(UP(.46f), UP(.72f), .15f, .16f, 9, 0xe2ecf2);
    limb(UP(.44f), UP(.5f), .17f, .17f, 9, gay[k]);
    limb(UP(.72f), UP(.75f), .23f, .23f, 9, INKY);
    limb(UP(.75f), UP(.95f), .14f, .13f, 9, INKY);
    if (down < .5f) {
        for (int i = -1; i <= 1; i += 2)
            ball((V){m.x + .06f * i, m.y + .63f, m.z - .15f}, .022f, INKY);
        limb((V){m.x, m.y + .58f, m.z - .14f}, (V){m.x, m.y + .57f, m.z - .29f}, .026f, .005f, 4, 0xff8f3a);
        for (int i = 0; i < 2; i++)
            ball((V){m.x, m.y + .16f + .14f * i, m.z - .23f}, .025f, INKY);
    }
#undef UP
}
static void alley(const Game *g, float t) {
    const Snowfair *f = &g->fair;
    bool mine = g->page == FAIR_GAME && f->game - 1 == BALL_GAME;
    if (!inView(ALLEY_X, -5.7f, 4))
        return;
    for (int k = 0; k < TIN_MEN; k++) {
        Point m = tinMan(g, k);
        tinSnowman((V){ALLEY_X + m.x, k < 2 ? .52f : k < 4 ? .82f : 1.12f, m.z}, mine && f->hit >> k & 1 ? 1 : 0, k);
    }
    if (!mine)
        return;
    float x = ALLEY_X + 2.4f * f->aim;
    if (f->flying) {
        float u = 1 - renderRecovery(f->flying) / (float)BALL_FLIES, to = ALLEY_X + 2.4f * f->from;
        ball((V){ALLEY_X + (to - ALLEY_X) * u, 1.35f + .7f * u * (1 - u), -9.8f + 5.4f * u}, .11f, SNOWLIT);
    }
    int first = nv;
    for (int i = 0; i < 10; i++) {
        float a = i * PI / 5, b = a + PI / 5;
        limb((V){x + .2f * sinf(a), 1.24f + .2f * cosf(a), -6.7f}, (V){x + .2f * sinf(b), 1.24f + .2f * cosf(b), -6.7f}, .018f, .018f, 4, 0xfff6a0);
    }
    ball((V){x, 1.24f, -6.7f}, .035f + .008f * sinf(t * 5), 0xfff6a0);
    aglow(first);
}
static void thePole(const Game *g, float t) {
    const Snowfair *f = &g->fair;
    bool mine = g->page == FAIR_GAME && f->game - 1 == BELL_GAME;
    if (!inView(POLE_X, POLE_Z, 2.5f))
        return;
    float up = 0, ring = 0;
    if (mine && f->flying) { // Up it goes, and a look round, and down again
        float u = 1 - renderRecovery(f->flying) / (float)PUCK_FLIES, high = f->hoops[0][0] >= .9f ? 1 : f->hoops[0][0];
        up = high * (u < .45f ? 1 - (1 - u / .45f) * (1 - u / .45f) : 1 - (u - .45f) * (u - .45f) / .3025f);
        ring = high >= 1 && u > .4f ? 1 - (u - .4f) / .6f : 0;
    } else if (mine && f->over && f->best >= .9f)
        ring = fmaxf(0, 1 - f->over / 60.f) * .6f;
    box3(POLE_X, .26f + 4.05f * up, POLE_Z - .02f, .17f, .1f, .05f, INKY);
    float swing = .35f * ring * sinf(t * 21);
    limb((V){POLE_X, BELL_AT + .75f, POLE_Z}, (V){POLE_X + swing * .5f, BELL_AT + .55f, POLE_Z}, .05f, .14f, 9, BRASSY);
    limb((V){POLE_X + swing * .5f, BELL_AT + .55f, POLE_Z}, (V){POLE_X + swing, BELL_AT, POLE_Z}, .2f, .36f, 10, 0xffc94c);
    ball((V){POLE_X + 1.3f * swing, BELL_AT - .03f, POLE_Z}, .08f, OAKDARK);
    if (ring > 0) {
        int first = nv;
        for (int i = 0; i < 9; i++) {
            float a = i * 2 * PI / 9, r = .6f + .6f * (1 - ring);
            limb((V){POLE_X + r * sinf(a), BELL_AT + .3f + r * cosf(a), POLE_Z - .1f}, (V){POLE_X + (r + .3f * ring) * sinf(a), BELL_AT + .3f + (r + .3f * ring) * cosf(a), POLE_Z - .1f}, .03f, .005f, 4, 0xffe27a);
        }
        aglow(first);
    }
    if (mine && !f->flying && f->shots < SWINGS) { // The marker
        int first = nv;
        float y = .4f + 3.95f * f->power;
        for (int k = -1; k <= 1; k += 2)
            tri((V){POLE_X + .62f * k, y + .14f, POLE_Z - .08f}, (V){POLE_X + .62f * k, y - .14f, POLE_Z - .08f}, (V){POLE_X + .32f * k, y, POLE_Z - .08f}, f->power >= .9f ? 0x9ff0a0 : 0xfff6a0),
            tri((V){POLE_X + .62f * k, y - .14f, POLE_Z - .08f}, (V){POLE_X + .62f * k, y + .14f, POLE_Z - .08f}, (V){POLE_X + .32f * k, y, POLE_Z - .08f}, f->power >= .9f ? 0x9ff0a0 : 0xfff6a0);
        aglow(first);
    }
    float back = mine && f->flying > PUCK_FLIES - 12 ? 1 : 0; // Somebody else's hammer. It's nearly as big as they are
    V head = back ? (V){POLE_X, .42f, POLE_Z - .45f} : (V){POLE_X - .95f, .3f, POLE_Z - .4f}, hand = back ? (V){POLE_X - .4f, .75f, POLE_Z - 1.4f} : (V){POLE_X - .8f, 1.35f, POLE_Z - .2f};
    limb(head, hand, .035f, .035f, 5, OAK);
    limb((V){head.x - .2f, head.y, head.z}, (V){head.x + .2f, head.y, head.z}, .15f, .15f, 9, RIBBON);
}
static void parsnip(const Game *g, V at, float home, float t) {
    noteFace(g, GOAT_FACE, (V){at.x, at.y + .2f, at.z}, true);
    if (!inView(at.x, at.z, 1.5f))
        return;
    bool near = dist(g->p.x - at.x, g->p.z - at.z) < 4;
    float turn = near ? home + clamp(remainderf(atan2f(g->p.x - at.x, g->p.z - at.z) - home, 2 * PI), -.5f, .5f) : home + .1f * sinf(t * .4f), chew = .02f * sinf(t * 6), kick = g->fair.bite ? .1f * fabsf(sinf(t * 14)) : 0;
    if (g->page == TALK && g->dialog == PARSNIP)
        turn = home - .21f;
    Stand q = {at, sinf(home), cosf(home), 1.05f, 1}, h = {in(&q, 0, 1.02f, .52f), sinf(turn), cosf(turn), 1.05f, 1};
    const Color wool = 0xf6f0e2, dim = 0xdccfb8;
    contact(SNOW_FAIR, at.x, at.z, .5f, .7f, 140);
    part(&q, (V){0, .72f, -.42f}, (V){0, .76f, .34f}, .29f, .27f, 9, wool);
    part(&q, (V){0, .72f, -.55f}, (V){0, .72f, -.42f}, .12f, .29f, 9, wool);
    part(&q, (V){0, .76f, .34f}, (V){0, .8f, .44f}, .27f, .14f, 9, wool);
    part(&q, (V){0, .8f, .3f}, (V){0, 1.06f, .56f}, .17f, .13f, 7, wool);
    for (int s = -1; s <= 1; s += 2) {
        part(&q, (V){.17f * s, .6f, .26f}, (V){.17f * s, .02f, .28f}, .075f, .05f, 6, dim);
        part(&q, (V){.17f * s, .6f, -.36f}, (V){.17f * s, .02f + (s > 0 ? kick : 0), -.38f}, .085f, .05f, 6, dim);
        part(&q, (V){.17f * s, .06f, .28f}, (V){.17f * s, 0, .3f}, .055f, .06f, 6, INKY);
        part(&q, (V){.17f * s, .06f + (s > 0 ? kick : 0), -.38f}, (V){.17f * s, s > 0 ? kick : 0, -.36f}, .055f, .06f, 6, INKY);
    }
    part(&q, (V){0, .86f, -.52f}, (V){0, 1.04f + .03f * sinf(t * 9), -.66f}, .07f, .02f, 5, wool);
    part(&h, (V){0, .06f, -.04f}, (V){0, .03f, .2f}, .14f, .1f, 8, wool);
    part(&h, (V){0, .03f, .2f}, (V){0, -.03f, .32f}, .1f, .07f, 8, 0xf2d8c4);
    part(&h, (V){chew, -.08f, .18f}, (V){chew, -.1f, .28f}, .055f, .045f, 6, 0xf2d8c4);
    part(&h, (V){0, -.1f, .22f}, (V){0, -.3f, .2f}, .05f, .01f, 5, wool); // A beard, for wisdom
    for (int s = -1; s <= 1; s += 2) {
        part(&h, (V){.06f * s, .16f, -.02f}, (V){.1f * s, .34f, -.1f}, .035f, .026f, 5, 0xb89a78);
        part(&h, (V){.1f * s, .34f, -.1f}, (V){.13f * s, .4f, -.22f}, .026f, .006f, 5, 0xb89a78);
        part(&h, (V){.12f * s, .09f, -.04f}, (V){.31f * s, .04f, -.06f}, .055f, .02f, 5, wool);
        part(&h, (V){.115f * s, .08f, .1f}, (V){.135f * s, .08f, .11f}, .035f, .03f, 6, 0xf0c04e);
        part(&h, (V){.133f * s, .08f, .1f}, (V){.143f * s, .08f, .11f}, .016f, .014f, 4, INKY);
    }
    part(&q, (V){0, .86f, .38f}, (V){0, .97f, .48f}, .2f, .17f, 9, RIBBON); // What's left of a scarf
    part(&q, (V){.12f, .84f, .5f}, (V){.17f, .5f + .02f * sinf(t * 2), .53f}, .05f, .055f, 4, RIBBON);
    if (near || g->fair.bite) // Not a peg
        hoop(in(&h, .115f, .32f, -.15f), .6f, gay[3]);
}
static void supper(const Game *g, float t) {
    const Save *p = &g->p;
    int n = dishesOut(p);
    if (!inView(-9.4f, 4, 4))
        return;
    for (int i = 0; i < FEAST_DISHES; i++) {
        V m = {-9.4f, .81f, 1.3f + 1.35f * i};
        taper(m.x, m.y, m.z, .24f, .3f, .035f, 11, 0xe8f0ff);
        if (i >= n)
            continue;
        if (i == 0)
            for (int k = 0; k < 4; k++)
                ball((V){m.x + .12f * sinf(k * 1.6f), m.y + .12f, m.z + .12f * cosf(k * 1.6f)}, .1f, k % 2 ? 0xd9964a : 0xe8b46a);
        if (i == 1) {
            taper(m.x, m.y + .03f, m.z, .24f, .27f, .1f, 11, 0xc48a4a);
            taper(m.x, m.y + .13f, m.z, .25f, .04f, .08f, 11, 0xe8b46a);
        }
        if (i == 2) { // Taller than it ought to be
            for (int k = 0; k < 3; k++)
                taper(m.x, m.y + .03f + .16f * k, m.z, .24f - .06f * k, .22f - .06f * k, .16f, 11, k % 2 ? 0xf6d0dc : 0xfaf0e0);
            ball((V){m.x, m.y + .56f, m.z}, .06f, RIBBON);
        }
        if (i == 3)
            bowl(m.x, m.y + .02f, m.z, .24f, 0x4a82c4, 0xf0a040);
        if (i == 4) {
            taper(m.x, m.y + .03f, m.z, .16f, .26f, .13f, 9, 0x7a4632);
            taper(m.x, m.y + .16f, m.z, .26f, .1f, .14f, 9, 0x7a4632);
            taper(m.x, m.y + .24f, m.z, .17f, .03f, .08f, 9, 0xfff6e8);
        }
        if (i != 2)
            for (int k = 0; k < 2; k++) { // Steam
                float u = fmodf(t * .35f + .5f * k + i * .2f, 1);
                ball((V){m.x + .06f * sinf(5 * u + i), m.y + .3f + .5f * u, m.z}, .035f * (1 - u) + .003f, 0xffffff);
            }
    }
    int first = nv;
    for (int i = 0; i < 4; i++) {
        V m = {-9.4f + .4f * (i % 2 ? 1 : -1), .81f, 1.95f + 1.35f * i};
        taper(m.x, m.y, m.z, .035f, .03f, .2f, 5, 0xfff6e0);
        limb((V){m.x, m.y + .21f, m.z}, (V){m.x + .008f * sinf(t * 8 + i), m.y + .33f, m.z}, .028f, .004f, 4, 0xffb84a);
    }
    aglow(first);
    float swing = feastOn(g) && g->fair.page == 1 ? .4f * sinf(t * 12) * fmaxf(0, 1 - g->fair.turning / 150.f) : 0;
    limb((V){-9.4f, 1.62f, 7.1f}, (V){-9.4f + .2f * swing, 1.42f, 7.1f - .02f}, .05f, .14f, 8, 0xffc94c);
}
static void guests(const Game *g, float t) {
    int page = g->fair.page;
    float walk = page == 1 ? clamp(g->fair.turning / 240.f, 0, 1) : 1, ease = walk * walk * (3 - 2 * walk);
    static const struct {
        int who;
        float x, z, face;
        bool seated;
    } seat[] = {{PIP, -11.15f, 2, PI / 2, true}, {BESS, -11.15f, 3.4f, PI / 2, true}, {SMITH, -11.15f, 4.8f, PI / 2, true}, {SHEPHERD, -11.15f, 6.2f, PI / 2, true}};
    for (int i = 0; i < COUNT(seat); i++) {
        V to = {seat[i].x, seat[i].seated ? -.02f : 0, seat[i].z}, from = {-1.7f + 1.25f * i, 0, -12.5f - 1.1f * (i % 2)};
        bool there = page > 1; // However long it takes to read, they wait where you can see them
        visitor(g, seat[i].who, there ? to : (V){from.x, 0, from.z + 8 * ease}, there ? seat[i].face : 0, 0, there);
        if (!there) { // A lamp each, all the way up the lane
            int first = nv;
            ball((V){from.x + .45f, .95f + .03f * sinf(t * 5 + i), from.z + 8 * ease + .2f}, .16f, lanternInk[i]);
            aglow(first);
        }
    }
    if (page >= 5) { // Everybody looks up
        int first = nv;
        for (int i = 0; i < 9; i++) {
            float u = fmodf(g->fair.turning / 900.f + i * .11f, 1);
            paperLantern(i % TREE_LANTERNS, (V){-7 + 1.8f * i + .4f * sinf(t * .5f + i), 6 + 9 * u, 15 + 2 * (i % 3)}, .8f, t, true);
        }
        aglow(first);
    }
}
void snowfairScene(const Game *g) {
    float t = renderPose(g) * DT;
    bool feast = feastOn(g);
    theFire(g, t);
    fairLights(t);
    theTree(g, t);
    hoops(g, t);
    alley(g, t);
    thePole(g, t);
    supper(g, t);
    parsnip(g, feast && g->fair.page >= 3 ? (V){-7.6f, 0, 7.6f} : (V){4.3f, 0, -12.6f}, feast && g->fair.page >= 3 ? -1.9f : PI + .5f, t);
    if (feast) {
        guests(g, t);
        figure(g, nutmegLook, (V){-9.4f, 0, 8.2f}, PI, 0, 171);
        figure(g, bobbinLook, (V){-6.6f, 0, 2.2f}, -1.2f, 0, 172);
        figure(g, quoitsLook, (V){-6.7f, 0, 3.8f}, -1.5f, 0, 173);
        figure(g, bodgeLook, (V){-6.6f, 0, 5.4f}, -1.8f, 0, 174);
        return;
    }
    figure(g, nutmegLook, (V){-3.6f, 0, -14}, 2.6f, 5, 171);
    figure(g, quoitsLook, (V){13.2f, 0, -9.9f}, -2.4f, 5, 173);
    figure(g, bodgeLook, (V){12.3f, 0, 2.4f}, -2.5f, 5, 174);
}
bool snowfairCamera(const Game *g) {
    if (g->page == TALK && g->dialog == PARSNIP) {
        eye = (V){3.18f, 1.312f, -14.46f};
        yaw = .536f;
        pitch = .336f;
        return true;
    }
    static const float shot[FEAST_PAGES][6] = {{-2.9f, 2, -1.8f, .4f, .2f, -9}, {-6.4f, 2.7f, -.8f, -10, .8f, 4.4f}, {-6.1f, 1.7f, 10.2f, -8.4f, .8f, 6.6f}, {-4.4f, 2.6f, -2.2f, -5.4f, 1.9f, 8}, {-3.4f, 2.6f, -6.6f, -.4f, 1.6f, 10.4f}, {-5.4f, 3.6f, -8.4f, -2.6f, 1.4f, 8}};
    const float *s;
    if (g->page == FAIR_GAME && g->fair.game) {
        static const float stall[FAIR_GAMES][6] = {{10, 2.55f, -11.3f, 10, .8f, -6}, {10.2f, 2.3f, -1.9f, 10.4f, 2.75f, 3.6f}, {-10, 2.05f, -11.2f, -10, 1, -5}};
        s = stall[g->fair.game - 1];
    } else if (feastOn(g))
        s = shot[(int)clamp(g->fair.page - 1, 0, FEAST_PAGES - 1)];
    else
        return false;
    eye = (V){s[0], s[1], s[2]};
    yaw = atan2f(s[3] - s[0], s[5] - s[2]);
    pitch = atan2f(s[1] - s[4], dist(s[3] - s[0], s[5] - s[2]));
    return true;
}

// ---- The shed
void shedRoom(void) {
    static const Decor decor = {0xf0dcc0, 0x7fae9a, 0xf6ecd2, 0xb07a50};
    roomShell(&decor, W, D);
    papered(W, D, 0xf0dcc0, 0xe0a890);
    doorway2(W, D, SHED_ROOM);
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D);
    table(0, 2.2f, 1.7f, .65f, .84f, HONEYPINE);
    for (int i = 0; i < 6; i++) // Cotton reels, along the back of the bench
        taper(-1.45f + .24f * i, .86f, 2.7f, .07f, .07f, .16f, 8, gay[i]);
    limb((V){1.2f, .87f, 2.1f}, (V){1.5f, .87f, 2.45f}, .03f, .01f, 4, TINNY);
    limb((V){1.45f, .87f, 2.1f}, (V){1.2f, .87f, 2.45f}, .03f, .01f, 4, TINNY);
    for (int s = 0; s < 2; s++) { // Wool, all the way up
        ledge(&north, 1.5f, 1.75f + .85f * s, 3, OAK);
        for (int i = 0; i < 11; i++) {
            V m = upon(&north, -1.2f + .54f * i, 1.94f + .85f * s, .2f);
            ball(m, .19f, gay[(i * 5 + 2 * s) % 6]);
            limb((V){m.x - .12f, m.y + .1f, m.z - .12f}, (V){m.x + .12f, m.y - .06f, m.z - .15f}, .02f, .02f, 3, shade(gay[(i * 5 + 2 * s) % 6], .75f));
        }
    }
    // Three people made of wicker, with half a coat on each
    static const Color cloth[HAND_SETS] = {0xc9403f, 0xe8b03a, 0xb9a4dc};
    for (int k = 0; k < HAND_SETS; k++) {
        float x = -5.2f + .8f * k, z = 4.2f;
        limb((V){x, 0, z}, (V){x, .75f, z}, .04f, .04f, 5, OAKDARK);
        taper(x, .7f, z, .3f, .2f, .45f, 9, cloth[k]);
        taper(x, 1.15f, z, .2f, .27f, .3f, 9, shade(cloth[k], 1.08f));
        taper(x, 1.45f, z, .1f, .07f, .12f, 7, STRAWY);
    }
    // A long mirror, by the west wall
    box3(-5.62f, .1f, 1.6f, .06f, 2.1f, .68f, BRASSY);
    box3(-5.55f, .2f, 1.6f, .04f, 1.9f, .58f, 0xcfe8f6);
    for (int k = 0; k < 3; k++)
        quad((V){-5.5f, .5f + .4f * k, 1.2f + .15f * k}, (V){-5.5f, .6f + .4f * k, 1.2f + .15f * k}, (V){-5.5f, 1.1f + .4f * k, 1.7f + .15f * k}, (V){-5.5f, 1 + .4f * k, 1.7f + .15f * k}, 0xffffff);
    box3(5.1f, 0, 3.5f, .7f, 1, .8f, 0x4a4456); // A stove, with a kettle
    box3(4.38f, .3f, 3.5f, .03f, .32f, .36f, 0xffa04a);
    limb((V){5.2f, 1, 3.9f}, (V){5.2f, 4.7f, 3.9f}, .12f, .12f, 7, 0x5a5468);
    teapot((V){4.9f, 1.02f, 3.2f}, 1, 0xf08a9a, true);
    box3(5.2f, 0, -3.6f, .45f, .34f, .65f, OAK); // Planks, for the chairs that aren't yet
    for (int i = 0; i < 4; i++)
        limb((V){5 + .12f * i, .3f, -3.2f - .2f * i}, (V){5.45f + .05f * i, 1.95f + .15f * i, -3.2f - .2f * i}, .05f, .05f, 4, i % 2 ? HONEYPINE : 0xd9a45a);
    taper(-5, 0, -3.6f, .5f, .56f, .62f, 11, OAK); // Scraps
    for (int i = 0; i < 9; i++)
        ball((V){-5 + .3f * sinf(i * 2.4f), .66f + .05f * (i % 3), -3.6f + .3f * cosf(i * 2.4f)}, .14f, gay[i % 6]);
    pane(&east, -.6f, 0xd9705a);
    rug(0, -1.2f, 1.7f, 0x2f8a7c, 0xf6e4b0);
    for (int i = 0; i < 5; i++) { // Patterns, hung up like washing
        float x = -4 + 2 * i;
        limb((V){x - 1, 3.72f, -.4f}, (V){x + 1, 3.72f, -.4f}, .012f, .012f, 3, 0xf6ecd2);
        quad((V){x - .3f, 3.7f, -.4f}, (V){x + .3f, 3.7f, -.4f}, (V){x + .22f, 3.1f, -.38f}, (V){x - .22f, 3.1f, -.38f}, 0xfaf4e4);
        quad((V){x + .3f, 3.7f, -.4f}, (V){x - .3f, 3.7f, -.4f}, (V){x - .22f, 3.1f, -.38f}, (V){x + .22f, 3.1f, -.38f}, 0xfaf4e4);
    }
}
void shedScene(const Game *g) {
    const Save *p = &g->p;
    float t = renderPose(g) * DT;
    figure(g, bobbinLook, (V){3.4f, 0, 1.6f}, -2.2f, 5, 172);
    for (int k = FISH_LANTERN; k < TREE_LANTERNS; k++) // In the window until they're wanted
        if (hasLantern(p, k) && !lanternUp(p, k))
            paperLantern(k, (V){-2.6f + 1.1f * (k - FISH_LANTERN), 2.6f, 1.2f}, .8f, t, true);
    if (g->page != MAKING_PAGE || !g->fair.stroke)
        return;
    int job = benchJob(g);
    static const Color cloth[HAND_SETS] = {0xc9403f, 0xe8b03a, 0xb9a4dc};
    if (job >= HAND_MADE)
        paperLantern(FISH_LANTERN + job - HAND_MADE, (V){0, 1.35f, 2.1f}, .8f, t, g->fair.stroke == STROKES);
    else
        for (int i = 0; i < g->fair.stroke; i++)
            box3(0, .86f + .05f * i, 2.05f, .5f - .06f * i, .05f, .34f - .04f * i, shade(cloth[job / SET_PARTS], .86f + .09f * i));
}

// ---- For the cottage. Each at the origin.
void berryRocker(float t) {
    float rock = .05f * sinf(t * 1.4f), c = cosf(rock), s = sinf(rock);
#define AT(x, y, z) (V){(x), (y) * c - (z) * s, (z) * c + (y) * s}
    for (int k = -1; k <= 1; k += 2) {
        for (int i = 0; i < 6; i++) {
            float u = -.6f + .2f * i, v = u + .2f;
            limb(AT(.3f * k, .05f + .22f * u * u, u), AT(.3f * k, .05f + .22f * v * v, v), .035f, .035f, 5, OAK);
        }
        limb(AT(.3f * k, .07f, .3f), AT(.3f * k, .7f, .32f), .035f, .035f, 5, HONEYPINE);
        limb(AT(.3f * k, .07f, -.3f), AT(.27f * k, 1.3f, -.44f), .04f, .035f, 5, HONEYPINE);
        limb(AT(.32f * k, .7f, .36f), AT(.3f * k, .72f, -.34f), .045f, .04f, 5, HONEYPINE);
        ball(AT(.27f * k, 1.34f, -.445f), .06f, RIBBON);
    }
    for (int i = 0; i < 4; i++)
        limb(AT(-.27f, .72f + .17f * i, -.375f - .02f * i), AT(.27f, .72f + .17f * i, -.375f - .02f * i), .05f, .05f, 4, i % 2 ? 0x4f9a5a : 0xf6ecd2);
    limb(AT(0, .43f, -.33f), AT(0, .43f, .34f), .3f, .31f, 8, 0xc9403f);
    for (int i = 0; i < 3; i++) // Berries
        ball(AT(-.09f + .09f * i, 1.16f + (i == 1 ? .05f : 0), -.38f), .04f, RIBBON);
#undef AT
}
void hiveLamp(float t) {
    taper(0, 0, 0, .19f, .17f, .05f, 10, OAKDARK);
    int first = nv;
    for (int i = 0; i < 5; i++)
        taper(0, .05f + .072f * i, 0, .175f - .008f * i * i, .182f - .008f * (i + 1) * (i + 1), .075f, 10, i % 2 ? 0xffc64a : 0xffd978);
    aglow(first);
    limb((V){0, .14f, -.165f}, (V){0, .14f, -.19f}, .045f, .045f, 7, OAKDARK);
    for (int i = 0; i < 2; i++) {
        float a = t * (i ? .8f : -.6f) + 2 * i;
        V m = {.27f * sinf(a), .26f + .05f * sinf(t * 2 + i), .27f * cosf(a)};
        ball(m, .026f, 0xffc62e);
        ball((V){m.x, m.y + .03f, m.z}, .02f, 0xffffff);
    }
}
void wingScreen(void) {
    static const Color wing[] = {0xb9a4dc, 0x8fb8ec, 0xd8c4f0};
    for (int k = 0; k < 3; k++) {
        float x = -.55f + .37f * k, z = k % 2 ? .12f : -.12f, x1 = x + .37f, z1 = -z;
        for (int s = -1; s <= 1; s += 2) {
            float o = .014f * s;
            V a = {x, .08f, z + o}, b = {x1, .08f, z1 + o}, c = {x1, 1.35f, z1 + o}, d = {x, 1.35f, z + o}, top = {(x + x1) / 2, 1.62f, o};
            if (s > 0)
                quad(a, b, c, d, wing[k]), tri(d, c, top, wing[k]);
            else
                quad(b, a, d, c, wing[k]), tri(c, d, top, wing[k]);
            limb((V){(x + x1) / 2, 1.02f, 2.2f * o}, (V){(x + x1) / 2, 1.02f, 2.9f * o}, .12f, .12f, 9, 0xfff6e0);
            limb((V){(x + x1) / 2, 1.02f, 2.9f * o}, (V){(x + x1) / 2, 1.02f, 3.4f * o}, .06f, .06f, 9, 0x4a3f94);
        }
        limb((V){x, 0, z}, (V){x, 1.42f, z}, .025f, .025f, 5, OAKDARK);
        limb((V){x1, 0, z1}, (V){x1, 1.42f, z1}, .025f, .025f, 5, OAKDARK);
    }
}
// The gate at the back of the yard. There's snow on the other side of it.
void laneGate(void) {
    const float x = 3.1f, z = YARD_DEEP - .2f;
    box3(x, 0, z + .04f, .82f, 2.02f, .16f, 0x5f7098);
    quad((V){x - .72f, .02f, z - .14f}, (V){x + .72f, .02f, z - .14f}, (V){x + .72f, 1.9f, z - .14f}, (V){x - .72f, 1.9f, z - .14f}, 0x8fa8d4);
    quad((V){x - .72f, .02f, z - .15f}, (V){x + .72f, .02f, z - .15f}, (V){x + .3f, .8f, z - .15f}, (V){x - .24f, .8f, z - .15f}, SNOWLIT);
    for (int k = -1; k <= 1; k += 2) {
        limb((V){x + .5f * k, .55f, z - .16f}, (V){x + .5f * k, 1.55f, z - .16f}, .24f, .02f, 4, FIRGREEN);
        limb((V){x + .8f * k, 0, z - .1f}, (V){x + .8f * k, 2.35f, z - .1f}, .09f, .08f, 6, FAIRWOOD);
        limb((V){x + .8f * k, 1.9f, z - .15f}, (V){x, 2.42f, z - .15f}, .07f, .08f, 6, FIRDARK);
        ball((V){x + .4f * k, 2.2f, z - .24f}, .07f, RIBBON);
        box3(x + 1.02f * k, 0, z - .3f, .2f, .09f, .2f, SNOWLIT);
    }
    ball((V){x, 2.42f, z - .24f}, .1f, BRASSY);
    for (int i = 0; i < 5; i++)
        taper(x - .7f + .35f * i, .003f, z - .5f - .1f * (i % 2), .3f, .22f, .03f, 7, SNOWLIT);
}

// Wear the whole lot, from the hat to the handle, and you've got company.
void setAlong(const Game *g, V feet, float face) {
    int k = wholeSet(&g->p);
    float t = renderPose(g) * DT;
    if (k < 0 || g->p.riding || !inView(feet.x, feet.z, 3))
        return;
    if (k == BERRY_SET) { // A robin, who's never quite where you left him
        float hop = fabsf(sinf(t * 5)) * (g->moving ? 1 : fmaxf(0, sinf(t * .8f)));
        Stand q = {{feet.x - .75f * sinf(face - .7f), feet.y + .12f * hop, feet.z - .75f * cosf(face - .7f)}, sinf(face + .3f), cosf(face + .3f), 1.15f, 1};
        contact(g->p.area, q.o.x, q.o.z, .12f, .14f, 110);
        part(&q, (V){0, .15f, -.06f}, (V){0, .2f, .07f}, .07f, .085f, 8, 0x8a6a4c);
        part(&q, (V){0, .16f, .05f}, (V){0, .2f, .1f}, .07f, .05f, 8, 0xe8542e);
        part(&q, (V){0, .26f, .05f}, (V){0, .3f, .07f}, .065f, .05f, 8, 0x8a6a4c);
        part(&q, (V){0, .26f, .11f}, (V){0, .255f, .16f}, .018f, .003f, 4, 0xf0b04a);
        part(&q, (V){0, .16f, -.1f}, (V){0, .2f, -.24f}, .035f, .02f, 4, 0x6a4a3a);
        for (int s = -1; s <= 1; s += 2) {
            part(&q, (V){.045f * s, .275f, .1f}, (V){.05f * s, .275f, .107f}, .012f, .01f, 4, INKY);
            part(&q, (V){.03f * s, .1f, 0}, (V){.03f * s, 0, .01f}, .008f, .008f, 3, 0x6a4a3a);
        }
        return;
    }
    for (int i = 0; i < 3; i++) {
        float a = t * (k == BEE_SET ? 1.5f : .8f) + i * 2.1f, r = .72f + .12f * sinf(t * 1.3f + 2 * i), flap = sinf(t * (k == BEE_SET ? 40 : 11) + i);
        Stand q = {{feet.x + r * sinf(a), feet.y + 1.5f + .25f * sinf(t * 1.7f + 2.6f * i), feet.z + r * cosf(a)}, sinf(a + PI / 2), cosf(a + PI / 2), k == BEE_SET ? .9f : 1.15f, 1};
        int first = nv;
        if (k == BEE_SET)
            for (int j = 0; j < 4; j++)
                part(&q, (V){0, 0, -.08f + .04f * j}, (V){0, 0, -.04f + .04f * j}, j == 0 ? .02f : .05f, j == 3 ? .03f : .05f, 7, j % 2 ? 0xffc62e : 0x4a3028);
        else
            part(&q, (V){0, 0, -.08f}, (V){0, 0, .08f}, .015f, .028f, 5, 0xf6f0ff);
        for (int s = -1; s <= 1; s += 2) {
            float w = k == BEE_SET ? .09f : .17f;
            V root = in(&q, .01f * s, .03f, 0), ahead = in(&q, w * s, .03f + w * .7f * flap, .08f), behind = in(&q, w * .8f * s, .03f + w * .5f * flap, -.1f);
            Color c = k == BEE_SET ? 0xf4fbff : 0xd8c8ff;
            tri(root, ahead, behind, c);
            tri(root, behind, ahead, c);
        }
        if (k == MOTH_SET)
            aglow(first);
    }
}

// ---- Two pages
void stallPanel(const Game *g) {
    static const char *const names[FAIR_GAMES] = {"Hoops", "The bell on the pole", "Tin snowmen"};
    static const char *const how[FAIR_GAMES] = {"Left / Right   Aim       A   Throw when the ring's on a peg", "A   Hit it when the marker's at the top", "Left / Right   Aim       A   Throw"};
    const Snowfair *f = &g->fair;
    if (!f->game)
        return;
    int k = f->game - 1, most = k == HOOP_GAME ? HOOPS : k == BELL_GAME ? SWINGS : SNOWBALLS, best = fairBest(&g->p, k);
    panel(16, 12, 300, 78);
    label(32, 20, 1, GOLD, "%s", names[k]);
    for (int i = 0; i < most; i++) { // What's left
        int x = 34 + 30 * i;
        icon(x, 58, 22, k == BELL_GAME ? I_HAMMER : k == BALL_GAME ? I_FAR : I_SUN, i < most - f->shots ? k == BALL_GAME ? 0xffffff : GOLD : 0x4a4460);
    }
    if (k != BELL_GAME) {
        panel(500, 12, 124, 78);
        label(-562, 18, 1, TEAL, "%d", f->score);
        label(-562, 60, 0, best ? CREAM : MUTED, best ? "Best  %d" : "So far", best);
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        const char *hint=k==HOOP_GAME ? "Throw when the ring lines up with a peg." :
                         k==BELL_GAME ? "Strike as the marker reaches the top." :
                         "Aim for the tin snowmen.";
        touchBox(16,358,608,46,9,INK,237);
        drawText(-320,369,0,g->notice ? GOLD : CREAM,g->notice ? g->msg : hint,584);
        int x=TOUCH_MOVE_RIGHT ? 16 : 338, stick=TOUCH_MOVE_RIGHT ? 308 : 16;
        if (k!=BELL_GAME) {
            touchBox(stick,410,316,60,9,INK,235);
            label(-stick-158,428,0,CREAM,"%s",TOUCH_MOVE_RIGHT ? "Drag on the right to aim" : "Drag on the left to aim");
        }
        if (!f->over && !f->flying && f->shots<most)
            touchButton(x,410,152,60,k==BELL_GAME ? "Strike" : "Throw",A);
        touchButton(x+158,410,128,60,"Leave",B);
        return;
    }
#endif
    panel(16, 414, 608, 54);
    if (g->notice)
        label(-320, 420, 0, GOLD, "%s", g->msg);
    else
        label(-320, 420, 0, CREAM, "%s", how[k]);
    label(-320, 443, 0, MUTED, "B   Leave it for now");
}
void benchPanel(const Game *g) {
    static const char *const heads[BENCH_COLUMNS] = {"Berries", "Bees", "Moths", "Lanterns"}, *const rows[BENCH_ROWS] = {"Coat", "Hat", "Handle", "Cottage"}, *const lights[3] = {"Fish", "Owl", "Dragon"};
    static const Color ink[BENCH_COLUMNS] = {0xff7a70, 0xffc94c, 0xc9b4f0, 0x9fe0f0};
    static const char *const beats[4][STROKES] = {{"Snip", "Pin", "Stitch", "Press"}, {"Bend", "Tie", "Stitch", "Fluff"}, {"Wrap", "Wrap", "Pull", "Knot"}, {"Saw", "Sand", "Knock", "Polish"}};
    static const char *const paper[STROKES] = {"Bend", "Fold", "Paste", "Light"};
    const Save *p = &g->p;
    const Snowfair *f = &g->fair;
    int job = benchJob(g);
    const BenchJob *b = benchJobs + job;
    panel(16, 12, 608, 456);
    label(34, 20, 1, GOLD, "Made by hand");
    label(420, 27, 0, TEAL, "%d of %d", madeCount(p), HAND_MADE);
    icon(520, 26, 22, I_COIN, GOLD);
    label(550, 27, 0, CREAM, "%d", p->gold);
    for (int c = 0; c < BENCH_COLUMNS; c++) {
        int x = 34 + 146 * c;
        label(x + 8, 62, 0, ink[c], "%s", heads[c]);
        for (int r = 0; r < (c == HAND_SETS ? 3 : BENCH_ROWS); r++) {
            int k = c * BENCH_ROWS + r, y = 86 + 36 * r;
            bool mine = handMade(p, k), hot = c == f->col && r == f->row, on = false;
            if (c < HAND_SETS)
                on = r == MADE_COAT ? p->outfit == setCoats[c] : r == MADE_HAT ? finerOn(p, HAT_PLACE) == setHats[c] : r == MADE_GRIPS ? gripsOn(p) == c + 1 : placedAt(p, setPieces[c]) > 0;
            else
                on = lanternUp(p, FISH_LANTERN + r);
            rect(x, y, 138, 32, hot ? SELECTED : 0x2c2748, 255);
            if (hot)
                rect(x, y + 29, 138, 3, ink[c], 255);
            label(x + 10, y + 6, 0, mine ? CREAM : MUTED, "%s", c == HAND_SETS ? lights[r] : rows[r]);
            if (mine)
                icon(x + 110, y + 6, 20, I_CHECK, on ? TEAL : GOLD);
        }
    }
    rect(34, 240, 572, 1, GOLD, 130);
    label(34, 250, 1, ink[f->col], "%s", b->name);
    paragraph(b->words, 34, 290, 570, CREAM);
    if (f->stroke) {
        const char *const *beat = job >= HAND_MADE ? paper : beats[job % SET_PARTS];
        rect(120, 366, 400, 20, 0x1c1834, 255);
        rect(320 - 60, 366, 120, 20, 0x3f8a6a, 255);
        rect(320 - 60, 366, 2, 20, TEAL, 255);
        rect(320 + 58, 366, 2, 20, TEAL, 255);
        rect(320 + (int)(194 * f->needle) - 4, 360, 8, 32, f->rest ? MUTED : fabsf(f->needle) < .3f ? TEAL : GOLD, 255);
        for (int i = 0; i < STROKES; i++)
            label(-(170 + 100 * i), TOUCH_UI ? 390 : 400, 0, i + 1 < f->stroke ? TEAL : i + 1 == f->stroke ? GOLD : MUTED, "%s", beat[i]);
        label(-320, 436, 0, CREAM, "A   When it's over the green       B   Put it back");
        return;
    }
    if (handMade(p, job))
        label(34, 366, 0, TEAL, job >= HAND_MADE ? "You made this one." : job % SET_PARTS == MADE_PIECE ? "You made this. Look for it when you arrange the cottage." : "You made this. A puts it on, and takes it off.");
    else {
        label(34, 366, 0, MUTED, "You'll need");
        icon(160, 365, 22, I_COIN, GOLD);
        label(188, 366, 0, p->gold >= b->coins ? CREAM : MUTED, "%d", b->coins);
        if (b->needs.count) {
            icon(250, 365, 22, goodsIcon(b->needs.item), goodsTint(b->needs.item));
            label(280, 366, 0, stock(p, b->needs.item) >= b->needs.count ? CREAM : MUTED, "%d %s  (you've got %d)", b->needs.count, item(b->needs.item)->name, stock(p, b->needs.item));
        }
    }
    if (g->notice)
        label(-320, TOUCH_UI ? 391 : 404, 0, GOLD, "%s", g->msg);
    label(-320, 436, 0, CREAM, handMade(p, job) ? "Arrows   Look round       B   Leave" : "Arrows   Look round       A   Make it       B   Leave");
}
