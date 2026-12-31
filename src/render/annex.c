#include "dungeon.h"
#include "interface.h"
#include "masonry.h"
#include "rig.h"
#include <stdio.h>

void tri3(V a, V b, V c, Color p, Color q, Color r);
void quad3(V a, V b, V c, V d, Color p, Color q, Color r, Color s);

// The cottage, once Talla has been at it. Everything she builds outside is one
// small piece of geometry that is only made again when something changes.
enum { OAK = 0x7a4a34, PALEWOOD = 0xc9955c, WHITEWASH = 0xf4ead2, COPPERY = 0xc87644, GREENERY = 0x5f9a52, DARKWOOD = 0x4d3230 };
static const Color walls[WALL_COLORS] = {0xffebbf, 0xa9d4e6, 0xf4b6bd, 0xb8dfc0, 0xf8d77a, 0xcdbbe4};
static const Color roofs[ROOF_COLORS] = {0x315769, 0xa8473a, 0x5b7a45, 0x6c4470, 0xc98a34, 0x59647c};
static const Color petals[] = {0xff7d6e, 0xffd25a, 0xf6ecff, 0xe978a8, 0x8fb4f0};

static void aglow(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
static void bars(V a, V b, float w, Color c) {
    limb(a, b, w, w, 4, c);
}
static void pathLamp(float x, float z) {
    float y = ground(x, z);
    taper(x, y - .2f, z, .1f, .07f, .3f, 6, 0x8a8094);
    limb((V){x, y, z}, (V){x, y + 1.02f, z}, .045f, .035f, 5, DARKWOOD);
    taper(x, y + 1, z, .13f, .15f, .05f, 6, COPPERY);
    int first = nv;
    taper(x, y + 1.05f, z, .1f, .12f, .2f, 6, 0xffdf8a);
    aglow(first);
    taper(x, y + 1.25f, z, .19f, .03f, .15f, 6, COPPERY);
}
static void weathervane(float x, float y, float z) {
    limb((V){x, y - .3f, z}, (V){x, y + .9f, z}, .035f, .02f, 5, DARKWOOD);
    bars((V){x - .34f, y + .34f, z}, (V){x + .34f, y + .34f, z}, .018f, COPPERY);
    bars((V){x, y + .34f, z - .34f}, (V){x, y + .34f, z + .34f}, .018f, COPPERY);
    // One hare, flat, going as fast as copper can.
    Color c = 0xe89a54;
#define H(u, v) ((V){x + (u), y + .72f + (v), z})
    quad(H(-.5f, .12f), H(.28f, .1f), H(.3f, .38f), H(-.42f, .42f), c);
    quad(H(.2f, .26f), H(.56f, .28f), H(.52f, .52f), H(.24f, .5f), c);
    tri(H(.26f, .46f), H(.4f, .5f), H(-.04f, .84f), c);
    tri(H(.36f, .5f), H(.48f, .5f), H(.16f, .92f), c);
    tri(H(-.5f, .14f), H(-.3f, .14f), H(-.76f, -.06f), c);
    tri(H(.12f, .14f), H(.3f, .14f), H(.6f, -.04f), c);
    tri(H(-.44f, .4f), H(-.44f, .24f), H(-.62f, .4f), WHITEWASH);
#undef H
}
static void porch(Color roof) {
    float y = ground(PORCH_X, -16.2f);
    const float back = -14.98f, front = PORCH_FRONT;
    // Boards, running away from the door. One block, with the boards as color
    // on top. Real gaps between them come and go as you walk.
    float mid = .5f * (back + front), half = .5f * (back - front) + .1f;
    box3(PORCH_X, y - .5f, mid, PORCH_WIDE, .5f, half, shade(PALEWOOD, .8f));
    for (int i = 0; i < 9; i++) {
        float l = PORCH_X - PORCH_WIDE + i * 2 * PORCH_WIDE / 9, r = l + 2 * PORCH_WIDE / 9;
        quad((V){l, y + .04f, mid - half}, (V){r, y + .04f, mid - half}, (V){r, y + .04f, mid + half}, (V){l, y + .04f, mid + half}, shade(PALEWOOD, 1.1f + .06f * (i * 3 % 5)));
        quad((V){l, y - .02f, mid - half - .02f}, (V){r, y - .02f, mid - half - .02f}, (V){r, y + .04f, mid - half}, (V){l, y + .04f, mid - half}, shade(PALEWOOD, .9f + .05f * (i * 3 % 5)));
    }
    box3(PORCH_X, y - .5f, front - .5f, 1.15f, .525f, .38f, 0x9a8c92); // A step, a little proud of the grass
    for (int k = -1; k <= 1; k += 2) {
        float x = PORCH_X + k * PORCH_WIDE;
        box3(x, y, front, .11f, 2.72f, .11f, OAK);
        box3(x, y, front, .17f, .24f, .17f, WHITEWASH);
        limb((V){x, y + 2.05f, front}, (V){x - .62f * k, y + 2.66f, front}, .05f, .05f, 5, OAK);
        box3(x, y, back - .07f, .08f, 3, .08f, OAK);
        // Rails, with a gap to come in by
        float mid = PORCH_X + k * 2.25f;
        box3(mid, y + .82f, front, 1.02f, .07f, .06f, WHITEWASH);
        box3(mid, y + .16f, front, 1.02f, .05f, .04f, WHITEWASH);
        box3(PORCH_X + k * 1.24f, y, front, .06f, .92f, .06f, WHITEWASH);
        for (int i = 0; i < 6; i++)
            box3(mid - .84f + .33f * i, y + .16f, front, .025f, .7f, .025f, WHITEWASH);
        box3(x, y + .82f, .5f * (back + front), .06f, .07f, 1.2f, WHITEWASH);
        box3(x, y + .16f, .5f * (back + front), .04f, .05f, 1.2f, WHITEWASH);
        for (int i = 0; i < 6; i++)
            box3(x, y + .16f, front + .4f + .36f * i, .025f, .7f, .025f, WHITEWASH);
    }
    box3(PORCH_X, y + 2.66f, front, PORCH_WIDE + .16f, .16f, .1f, OAK);
    // The roof comes off the wall just under the eaves, in four courses.
    for (int i = 0; i < 4; i++) {
        float a = back + (front - .4f - back) * i / 4, b = back + (front - .4f - back) * (i + 1) / 4;
        float u = 3.42f - .15f * i, v = 3.42f - .15f * (i + 1), w = PORCH_WIDE + .34f;
        for (int j = 0; j < 8; j++) {
            float l = PORCH_X - w + 2 * w * j / 8, r = l + 2 * w / 8;
            quad((V){l, y + v, b}, (V){r, y + v, b}, (V){r, y + u, a}, (V){l, y + u, a}, shade(roof, .9f + .06f * ((i * 5 + j * 3) % 4)));
        }
        if (i == 3) // The edge you see from the path
            quad((V){PORCH_X - w, y + v - .12f, b}, (V){PORCH_X + w, y + v - .12f, b}, (V){PORCH_X + w, y + v, b}, (V){PORCH_X - w, y + v, b}, shade(roof, .72f));
    }
    quad((V){PORCH_X - PORCH_WIDE - .3f, y + 3.28f, back}, (V){PORCH_X + PORCH_WIDE + .3f, y + 3.28f, back},
         (V){PORCH_X + PORCH_WIDE + .3f, y + 2.7f, front - .38f}, (V){PORCH_X - PORCH_WIDE - .3f, y + 2.7f, front - .38f}, shade(PALEWOOD, .74f));
    // The swing hangs from the roof. You sit on it and nothing happens.
    for (int k = -1; k <= 1; k += 2)
        for (int j = 0; j < 2; j++)
            limb((V){SWING_X + .7f * k, y + .5f, SWING_Z + (j ? .22f : -.22f)}, (V){SWING_X + .7f * k, y + 3.08f, SWING_Z}, .032f, .032f, 4, WHITEWASH);
    box3(SWING_X, y + .44f, SWING_Z, .8f, .07f, .28f, OAK);
    box3(SWING_X, y + .47f, SWING_Z + .26f, .78f, .58f, .035f, shade(OAK, 1.12f));
    box3(SWING_X, y + .49f, SWING_Z - .02f, .72f, .12f, .2f, 0xe0705a);
    for (int k = -1; k <= 1; k += 2)
        box3(SWING_X + .44f * k, y + .6f, SWING_Z + .17f, .2f, .3f, .07f, k > 0 ? 0xffd25a : 0x6fb0c0);
    // Boots by the door, and something in a pot
    taper(12.6f, y + .04f, -15.5f, .22f, .3f, .4f, 8, COPPERY);
    for (int i = 0; i < 7; i++)
        limb((V){12.6f, y + .42f, -15.5f}, (V){12.6f + .34f * sinf(i * .9f), y + .82f + .06f * (i % 3), -15.5f + .34f * cosf(i * .9f)}, .05f, .02f, 4, i % 2 ? GREENERY : 0x7fb860);
    for (int k = 0; k < 2; k++) {
        taper(11.72f + .26f * k, y + .03f, -15.35f, .09f, .1f, .36f, 6, 0x8f4a3c);
        box3(11.72f + .26f * k, y + .04f, -15.45f, .08f, .12f, .16f, 0x7a3c32);
    }
}
static void lattice(V a, V b, V c, V d, int across, int up, Color frame, Color glass) {
    // Four corners of a sheet of glass, counter-clockwise, and the bars that hold it.
    int first = nv;
    quad(a, b, c, d, glass);
    aglow(first);
    for (int i = 0; i <= across; i++) {
        float t = (float)i / across;
        bars(addV(a, scaleV(addV(b, scaleV(a, -1)), t)), addV(d, scaleV(addV(c, scaleV(d, -1)), t)), .035f, frame);
    }
    for (int i = 0; i <= up; i++) {
        float t = (float)i / up;
        bars(addV(a, scaleV(addV(d, scaleV(a, -1)), t)), addV(b, scaleV(addV(c, scaleV(b, -1)), t)), .035f, frame);
    }
}
static void glasshouse(Color wall) {
    float y = ground(SUNROOM_X, SUNROOM_Z), w = SUNROOM_WIDE, d = SUNROOM_DEEP;
    float x0 = SUNROOM_X - w, x1 = SUNROOM_X + w, z0 = SUNROOM_Z - d, z1 = SUNROOM_Z + d;
    Color frame = WHITEWASH, glass = 0xbfe9e4;
    // It leans on the cottage, so its last few inches are inside the wall.
    box3(SUNROOM_X - .04f, y - .78f, SUNROOM_Z, w + .04f, 1.5f, d, wall);
    box3(SUNROOM_X - .06f, y - .8f, SUNROOM_Z, w + .11f, 1.02f, d + .05f, 0x70606a);
    box3(SUNROOM_X, y + .68f, SUNROOM_Z, w + .08f, .08f, d + .08f, frame);
    // High where it leans on the cottage, low where the garden starts
    lattice((V){x0, y + .76f, z0}, (V){x1, y + .76f, z0}, (V){x1, y + 2.3f, z0}, (V){x0, y + 3, z0}, 3, 2, frame, glass);
    lattice((V){x1, y + .76f, z1}, (V){x0, y + .76f, z1}, (V){x0, y + 3, z1}, (V){x1, y + 2.3f, z1}, 3, 2, frame, glass);
    lattice((V){x1, y + .76f, z0}, (V){x1, y + .76f, z1}, (V){x1, y + 2.3f, z1}, (V){x1, y + 2.3f, z0}, 6, 2, frame, glass);
    lattice((V){x1 + .08f, y + 2.28f, z0 - .06f}, (V){x1 + .08f, y + 2.28f, z1 + .06f}, (V){x0, y + 3, z1 + .06f}, (V){x0, y + 3, z0 - .06f}, 6, 2, frame, shade(glass, 1.06f));
    // Leaves against the inside of the glass
    for (int i = 0; i < 9; i++) {
        float z = z0 + .3f + .34f * i, h = .3f + .16f * (i * 5 % 4);
        tri((V){x1 + .02f, y + .78f, z + .14f}, (V){x1 + .02f, y + .78f, z - .14f}, (V){x1 + .02f, y + .84f + h, z + .06f}, i % 2 ? GREENERY : 0x7fb860);
        if (i % 3 == 1)
            taper(x1 + .03f, y + .8f + h, z + .05f, .07f, .04f, .1f, 5, petals[i % 5]);
    }
    Face side = {SUNROOM_X, z0, 0, -1};
    V sill = upon(&side, 0, 0, 0);
    int from = nv;
    plate(&side, 0, 0, .11f, .52f, 2.06f, frame);
    facing(&side, 0, .06f, .145f, .42f, .74f, 0x4d9a8c);
    int first = nv;
    facing(&side, 0, .92f, .145f, .42f, 1.02f, 0xd8f4ee);
    aglow(first);
    facing(&side, 0, .92f, .17f, .02f, 1.02f, frame);
    facing(&side, 0, 1.4f, .17f, .42f, .04f, frame);
    V knob = upon(&side, .32f, .84f, .17f);
    taper(knob.x, knob.y, knob.z, .04f, .04f, .07f, 6, COPPERY);
    for (int i = from; i < nv; i++)
        verts[i].y += y - sill.y;
    box3(SUNROOM_X, y - .3f, z0 - .4f, .56f, .33f, .34f, 0x9a8c92);
}
// An oval of river stones, with the deep end toward the road. The water is
// still here. Whatever moves on it is drawn by pondLife.
static V onPond(float a, float out, float y) {
    return (V){POND_X + POND_WIDE * out * sinf(a), y, POND_Z + POND_DEEP * out * cosf(a)};
}
static void gardenPond(void) {
    enum { STONES = 22 };
    float y = ground(POND_X, POND_Z), top = y + POND_LEVEL;
    for (int i = 0; i < STONES; i++) {
        float a = 2 * PI * i / STONES, b = 2 * PI * (i + 1) / STONES;
        V mid = {POND_X, top, POND_Z}, u = onPond(a, .6f, top), v = onPond(b, .6f, top);
        V s = onPond(a, 1, top), t = onPond(b, 1, top);
        tri3(mid, u, v, 0x1f6f8c, 0x2a86a0, 0x2a86a0);
        quad3(u, s, t, v, 0x2a86a0, 0x63b9c6, 0x63b9c6, 0x2a86a0);
#if defined(__APPLE__)
        appleWater(nv - 9);
#endif
        quad(onPond(b, 1.2f, y - .1f), onPond(a, 1.2f, y - .1f), onPond(a, 1.08f, y + .17f), onPond(b, 1.08f, y + .17f), 0x7a7468);
        V at = onPond(a, 1.08f, y - .08f);
        taper(at.x, at.y, at.z, .29f + .05f * (i * 7 % 3), .2f + .04f * (i * 5 % 3), .3f + .06f * (i * 3 % 4), 7,
              shade(i % 3 ? 0x9c968c : 0x837f86, .94f + .05f * (i * 5 % 4)));
    }
    // Two flat stones to stand on, by the rod
    for (int k = 0; k < 2; k++)
        taper(POND_X - .35f + .75f * k, y - .1f, POND_Z + POND_DEEP + .85f + .1f * k, .42f, .38f, .13f, 9, k ? 0xb0a898 : 0xa39c92);
    // Reeds at both ends, never in front of the line
    for (int i = 0; i < 16; i++) {
        float side = i % 2 ? 1 : -1, a = side * PI / 2 + .1f * (i * 5 % 9 - 4), h = .75f + .11f * (i * 7 % 5);
        V at = onPond(a, .9f + .02f * (i % 4), top - .05f);
        V tip = {at.x + .12f * side, at.y + h, at.z + .05f * (i % 3 - 1)};
        limb(at, tip, .026f, .009f, 4, i % 3 ? GREENERY : 0x7fb860);
        if (i % 4 < 2)
            limb((V){tip.x, tip.y - .22f, tip.z}, tip, .045f, .04f, 6, 0x7a4a2c);
    }
    static const float pad[][3] = {{-.62f, .3f, .26f}, {-.5f, -.34f, .21f}, {.66f, -.26f, .25f}, {.6f, .3f, .19f}};
    for (int i = 0; i < (int)COUNT(pad); i++) {
        float x = POND_X + POND_WIDE * pad[i][0], z = POND_Z + POND_DEEP * pad[i][1], r = pad[i][2];
        taper(x, top + .005f, z, r, r * .94f, .025f, 9, i % 2 ? 0x5f9a52 : 0x74ad58);
        if (i % 2 == 0) {
            taper(x, top + .03f, z, .06f, .14f, .11f, 7, 0xf6d3e2);
            taper(x, top + .07f, z, .045f, .03f, .08f, 5, 0xffd25a);
        }
    }
    // The pipe, coming up for a look
    limb((V){POND_X + 2.05f, y - .1f, POND_Z - 1.75f}, (V){POND_X + 2.05f, y + .56f, POND_Z - 1.75f}, .09f, .09f, 8, COPPERY);
    limb((V){POND_X + 2.05f, y + .52f, POND_Z - 1.75f}, (V){POND_X + 1.62f, y + .46f, POND_Z - 1.36f}, .09f, .1f, 8, 0xd98a56);
}
void pondLife(const Game *g) {
    if (g->p.area != FIELD || !built(&g->p, WORK_POND) || dist(POND_X - eye.x, POND_Z - eye.z) > 44 || !inView(POND_X, POND_Z, 3.4f))
        return;
    float t = g->poseTime * DT, y = ground(POND_X, POND_Z) + POND_LEVEL;
    limb((V){POND_X + 1.6f, y + .3f, POND_Z - 1.34f}, (V){POND_X + 1.42f, y, POND_Z - 1.14f}, .035f, .05f, 5, 0xbfe6ee);
    bool line = g->page == ANGLING;
    // By day it goes round. At night, or if you're fishing, it sits on a
    // stone at the far side and has opinions.
    float hour = g->p.clock / (float)DAY_TICKS;
    bool sits = line || hour > .8f || hour < .2f;
    float a = sits ? PI + .62f : .22f * t;
    V at = onPond(a, sits ? 1.07f : .62f, sits ? y + .2f : y - .015f);
    int first = nv;
    duckling(at, sits ? .5f : atan2f(POND_WIDE * cosf(a), -POND_DEEP * sinf(a)), t, 0);
    for (int i = first; i < nv; i++) { // Grown up, on trout
        verts[i].x = at.x + 1.8f * (verts[i].x - at.x);
        verts[i].y = at.y + 1.8f * (verts[i].y - at.y);
        verts[i].z = at.z + 1.8f * (verts[i].z - at.z);
    }
    for (int i = 0; i < 2 && !sits; i++) {
        float s = fmodf(t * .5f + .5f * i, 1), r = .16f + .42f * s;
        for (int k = 0; k < 12; k++) {
            float u = k * PI / 6, v = u + PI / 6.3f, w = r + .02f * (1 - s);
            quad((V){at.x + r * sinf(u), y + .012f, at.z + r * cosf(u)}, (V){at.x + r * sinf(v), y + .012f, at.z + r * cosf(v)},
                 (V){at.x + w * sinf(v), y + .012f, at.z + w * cosf(v)}, (V){at.x + w * sinf(u), y + .012f, at.z + w * cosf(u)}, 0xa9e2ea);
        }
    }
}
void cottageOutside(const Save *p) {
    cottagePaint[0] = walls[wallColor(p)];
    cottagePaint[1] = roofs[roofColor(p)];
    cottagePaint[2] = doorInk(p);
    house(COTTAGE_HOUSE);
    if (roostOpen(p))
        roostOutside(p);
    towerOutside(p, cottagePaint[0], cottagePaint[1]);
    float y = ground(10, -12);
    Face front = {10, -15, 0, -1};
    if (built(p, WORK_BOXES)) {
        int from = nv;
        for (int k = -1; k <= 1; k += 2)
            flowerBox(&front, 2.16f * k, .92f, .66f, 3 + k);
        for (int i = from; i < nv; i++)
            verts[i].y += y;
    }
    if (built(p, WORK_LAMPS))
        for (int k = 0; k < 4; k++)
            pathLamp(k & 1 ? 11.5f : 8.5f, k & 2 ? -21.2f : -18.9f);
    if (built(p, WORK_VANE))
        weathervane(10, y + 7.1f, -13.6f);
    if (built(p, WORK_PORCH))
        porch(cottagePaint[1]);
    if (built(p, WORK_SUNROOM))
        glasshouse(cottagePaint[0]);
    if (built(p, WORK_POND))
        gardenPond();
}

static void planks(float w, float d, Color c) {
    for (int i = 0; i < 12; i++) {
        float x = -w + (2 * i + 1) * w / 12, half = w / 12 - .015f, cut = -d + d * (.5f + .3f * ((i * 5) % 4));
        for (int k = 0; k < 2; k++)
            quad((V){x - half, 0, k ? cut + .03f : -d}, (V){x + half, 0, k ? cut + .03f : -d}, (V){x + half, 0, k ? d : cut}, (V){x - half, 0, k ? d : cut},
                 shade(c, .84f + .055f * ((i * 3 + k * 2) % 5)));
    }
}
static void ring(float x, float z, float r, Color a, Color b) {
    for (int i = 0; i < 4; i++)
        taper(x, .005f + .004f * i, z, r * (1 - .24f * i), r * (1 - .24f * i), .004f, 18, i % 2 ? b : a);
}
// Under the roof. Two knee walls, two slopes and a round window.
static void loftRoom(void) {
    const float w = 5, d = 5, knee = 2.5f, top = 5.3f;
    box3(0, -.3f, 0, w, .28f, d, DARKWOOD);
    planks(w, d, 0xb98052);
    for (int k = -1; k <= 1; k += 2) {
        for (int i = 0; i < 12; i++) { // Boards along the slope
            float z = -d + (2 * i + 1) * d / 12, half = d / 12 - .01f;
            Color c = shade(k > 0 ? 0xe9c08a : 0xd9ab78, .92f + .05f * (i * 7 % 4));
            quad((V){w * k, 0, z - half}, (V){w * k, 0, z + half}, (V){w * k, knee, z + half}, (V){w * k, knee, z - half}, shade(c, .92f));
            quad((V){w * k, knee, z - half}, (V){w * k, knee, z + half}, (V){0, top, z + half}, (V){0, top, z - half}, shade(c, k > 0 ? .86f : .8f));
        }
        box3((w - .08f) * k, 0, 0, .08f, .22f, d, OAK);
        box3((w - .1f) * k, knee - .1f, 0, .12f, .2f, d, OAK);
        for (int i = -2; i <= 2; i++) {
            limb((V){(w - .1f) * k, knee, 2.1f * i}, (V){0, top - .1f, 2.1f * i}, .13f, .13f, 5, OAK);
            box3((w - .07f) * k, 0, 2.1f * i, .07f, knee, .1f, OAK);
        }
    }
    for (int i = -2; i <= 2; i++)
        box3(0, 3.7f, 2.1f * i, 2.95f, .16f, .1f, OAK);
    box3(0, top - .22f, 0, .13f, .2f, d, OAK);
    for (int k = -1; k <= 1; k += 2) { // The two ends
        float z = d * k;
        Color c = k > 0 ? 0xf0d3a0 : 0xc79a6c;
        quad((V){-w, 0, z}, (V){w, 0, z}, (V){w, knee, z}, (V){-w, knee, z}, c);
        tri((V){-w, knee, z}, (V){w, knee, z}, (V){0, top, z}, shade(c, .96f));
        box3(0, 0, z - .07f * k, w, .22f, .07f, OAK);
        for (int j = -1; j <= 1; j++)
            box3(3.1f * j, 0, z - .06f * k, .09f, j ? 3.4f : .1f, .06f, OAK);
    }
    V eyeglass = {0, 2.55f, 4.95f}; // The round window
    int first = nv;
    limb(eyeglass, (V){0, 2.55f, 4.9f}, 1.02f, 1.02f, 18, 0xbfe4f4);
    for (int i = 0; i < 3; i++)
        taper(-.5f + .5f * i, 1.86f + .1f * (i % 2), 4.86f, .46f, .2f, .5f, 8, i % 2 ? 0x8fc07a : 0x7ab07f);
    limb((V){.42f, 2.98f, 4.89f}, (V){.42f, 2.98f, 4.87f}, .17f, .17f, 12, 0xfff0b0);
    aglow(first);
    for (int i = 0; i < 18; i++) {
        float a = i * PI / 9, b = a + PI / 9;
        limb((V){1.06f * sinf(a), 2.55f + 1.06f * cosf(a), 4.84f}, (V){1.06f * sinf(b), 2.55f + 1.06f * cosf(b), 4.84f}, .1f, .1f, 5, OAK);
    }
    bars((V){-1, 2.55f, 4.82f}, (V){1, 2.55f, 4.82f}, .035f, OAK);
    bars((V){0, 1.55f, 4.82f}, (V){0, 3.55f, 4.82f}, .035f, OAK);
    // Aim across the round window. The brass tube and its finder should
    // still be visible over a shoulder on the approach from the hatch.
    V axle = {0, 1.44f, 3.9f};
    for (int i = 0; i < 3; i++)
        limb((V){0, 1.26f, 3.9f}, (V){.42f * sinf(i * 2.09f + .5f), 0,
                                     3.9f + .36f * cosf(i * 2.09f + .5f)}, .043f, .035f, 5, OAK);
    taper(0, 1.2f, 3.9f, .16f, .095f, .23f, 7, DARKWOOD);
    V eye = {-.44f, 1.12f, 3.5f}, lens = {.66f, 1.92f, 4.5f};
    limb(eye, axle, .08f, .11f, 8, COPPERY);
    limb((V){-.55f, 1.04f, 3.4f}, eye, .066f, .07f, 8, DARKWOOD);
    limb(axle, lens, .13f, .18f, 10, 0xffc455);
    limb(axle, (V){.11f, 1.52f, 4}, .16f, .17f, 8, 0x704549);
    limb(lens, (V){.77f, 2, 4.6f}, .22f, .22f, 10, 0x774238);
    limb((V){.77f, 2, 4.6f}, (V){.8f, 2.02f, 4.627f}, .2f, .2f, 10, 0x65c8cb);
    bars((V){.16f, 1.6f, 4}, (V){.06f, 1.8f, 4}, .035f, DARKWOOD);
    limb((V){-.05f, 1.72f, 3.9f}, (V){.28f, 1.96f, 4.2f}, .045f, .058f, 6, 0xd58034);
    // The hatch, the ladder's ears and a rail to stop you falling down it
    box3(0, .005f, -4.3f, .72f, .02f, .5f, 0x241a22);
    for (int k = -1; k <= 1; k += 2) {
        box3(.52f * k, 0, -4.3f, .06f, 1, .06f, PALEWOOD);
        limb((V){.78f * k, 0, -3.84f}, (V){.78f * k, .9f, -3.84f}, .05f, .05f, 5, WHITEWASH);
        limb((V){.78f * k, .88f, -3.84f}, (V){.78f * k, .88f, -4.9f}, .04f, .04f, 5, WHITEWASH);
    }
    box3(0, .5f, -4.3f, .5f, .05f, .05f, PALEWOOD);
    // A board of hooks
    box3(4.84f, 1.05f, .4f, .06f, 1.36f, 2.5f, 0x8a5a40);
    for (int i = 0; i < KEEPSAKES_UP; i++)
        limb((V){4.78f, 2 - .72f * (i / 5), -1.5f + .95f * (i % 5)}, (V){4.62f, 2.03f - .72f * (i / 5), -1.5f + .95f * (i % 5)}, .02f, .025f, 4, 0xe2ae4c);
    box3(4.6f, 0, .4f, .3f, .5f, 2.2f, 0xa8704a);
    box3(4.6f, .5f, .4f, .34f, .06f, 2.3f, PALEWOOD);
    // The mattress is for a visitor. There's a patch for everybody who'd fit on it.
    box3(-2.9f, .02f, 1, 1.3f, .12f, 1.75f, WHITEWASH);
    static const Color patch[] = {0xe0705a, 0xffd25a, 0x6fb0c0, 0x9f86c4, 0x8fce78, 0xf4b6bd};
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++)
            box3(-3.94f + .52f * i, .14f, -.46f + .55f * j, .25f, .02f, .265f, patch[(i * 2 + j * 3) % 6]);
    for (int k = -1; k <= 1; k += 2)
        box3(-2.9f + .62f * k, .14f, 2.5f, .5f, .17f, .24f, k > 0 ? 0xa9d4e6 : WHITEWASH);
    // A trunk, a stack of books and a kite that needs mending
    box3(3.4f, 0, 3.9f, .8f, .5f, .45f, 0x8a4a3a);
    box3(3.4f, .5f, 3.9f, .84f, .16f, .49f, 0xa8604a);
    for (int k = -1; k <= 1; k++)
        box3(3.4f + .55f * k, 0, 3.42f, .05f, .68f, .02f, 0xe2ae4c);
    for (int i = 0; i < 5; i++)
        box3(-1.75f + .03f * (i % 2), .14f * i, 4.3f, .28f - .02f * i, .13f, .2f, patch[i]);
    quad((V){-3.9f, 2.1f, 4.86f}, (V){-3.3f, 1.4f, 4.86f}, (V){-2.7f, 2.1f, 4.86f}, (V){-3.3f, 3, 4.86f}, 0xe0705a);
    quad((V){-3.9f, 2.1f, 4.85f}, (V){-3.3f, 1.4f, 4.85f}, (V){-3.3f, 2.1f, 4.85f}, (V){-3.6f, 2.5f, 4.85f}, 0xffd25a);
    // The corner that isn't yours
    for (int i = 0; i < 4; i++) {
        float r = .4f + .34f * i;
        for (int j = 0; j < 3; j++) {
            float a = j * PI / 6, b = a + PI / 6;
            limb((V){-4.95f + r * sinf(a), 2.4f - .5f * r, -4.95f + r * cosf(a)}, (V){-4.95f + r * sinf(b), 2.4f - .5f * r, -4.95f + r * cosf(b)}, .009f, .009f, 3, WHITEWASH);
        }
    }
    for (int j = 0; j < 4; j++)
        limb((V){-4.95f, 2.5f, -4.95f}, (V){-4.95f + 1.55f * sinf(j * PI / 6), 1.62f, -4.95f + 1.55f * cosf(j * PI / 6)}, .009f, .009f, 3, WHITEWASH);
    box3(-4.1f, 0, -4.1f, .02f, .34f, .02f, OAK);
    box3(-4.1f, .3f, -4.08f, .17f, .13f, .015f, WHITEWASH);
    ring(.7f, -.8f, 1.55f, 0x6fb0c0, WHITEWASH);
}
static void hooks(const Save *p, float t) {
    for (int i = 0; i < KEEPSAKES_UP; i++) {
        if (!onLoftShelf(p, i))
            continue;
        V m = {4.58f, 1.84f - .72f * (i / 5), -1.5f + .95f * (i % 5)};
        float x = m.x, y = m.y, z = m.z;
        switch (i) {
        case 0: // Cog
            for (int k = 0; k < 8; k++) {
                float a = k * PI / 4 + t * .2f;
                limb((V){x, y + .17f * cosf(a), z + .17f * sinf(a)}, (V){x, y + .25f * cosf(a), z + .25f * sinf(a)}, .045f, .04f, 4, 0xe2ae4c);
            }
            limb((V){x + .04f, y, z}, (V){x - .04f, y, z}, .18f, .18f, 10, 0xe2ae4c);
            limb((V){x - .04f, y, z}, (V){x - .06f, y, z}, .06f, .06f, 8, DARKWOOD);
            break;
        case 1: // Shackle
            for (int k = 0; k < 6; k++) {
                float a = -2.2f + k * .73f, b = a + .73f;
                limb((V){x, y + .18f * cosf(a), z + .18f * sinf(a)}, (V){x, y + .18f * cosf(b), z + .18f * sinf(b)}, .045f, .045f, 5, 0x6f8494);
            }
            limb((V){x, y - .14f, z - .2f}, (V){x, y - .14f, z + .2f}, .04f, .04f, 5, 0x94a8b4);
            break;
        case 2: // Twig in flower
            limb((V){x, y + .2f, z}, (V){x, y - .25f, z + .06f}, .03f, .02f, 4, OAK);
            for (int k = 0; k < 4; k++)
                taper(x - .03f, y - .22f + .12f * k, z + (k % 2 ? .12f : -.09f), .06f, .03f, .07f, 5, k % 2 ? 0xf4b6bd : 0xe978a8);
            break;
        case 3: // Thorn
            limb((V){x, y + .2f, z}, (V){x, y - .26f, z - .1f}, .07f, .006f, 5, 0x5a2f48);
            tri((V){x - .03f, y + .1f, z}, (V){x - .03f, y - .02f, z}, (V){x - .03f, y + .06f, z + .2f}, 0x5a2f48);
            break;
        case 4: // Lid
            limb((V){x + .03f, y, z}, (V){x - .05f, y, z}, .24f, .16f, 12, COPPERY);
            limb((V){x - .05f, y, z}, (V){x - .12f, y, z}, .04f, .06f, 7, 0xe89a54);
            break;
        case 5: // Rivet
            limb((V){x + .02f, y, z}, (V){x - .08f, y, z}, .15f, .1f, 8, 0x8a6a58);
            break;
        case 6: { // Evening, in a bead
            int first = nv;
            taper(x, y - .12f, z, .07f, .15f, .12f, 8, 0x3a4a9a);
            taper(x, y, z, .15f, .05f, .13f, 8, 0x5f74d0);
            if (.5f + .5f * sinf(t) > .1f)
                aglow(first);
            break;
        }
        case 7: // Mirror
            tri((V){x - .02f, y + .24f, z - .06f}, (V){x - .02f, y - .24f, z - .14f}, (V){x - .02f, y - .04f, z + .18f}, 0xd9f2f6);
            tri((V){x - .03f, y + .16f, z - .05f}, (V){x - .03f, y - .1f, z - .1f}, (V){x - .03f, y, z + .06f}, 0xffffff);
            break;
        case 8: // Strap
            limb((V){x, y + .2f, z}, (V){x, y - .24f, z + .03f}, .05f, .05f, 4, 0x9a4a3a);
            box3(x - .04f, y - .08f, z + .01f, .02f, .13f, .08f, 0xe2ae4c);
            break;
        default: // Icicle
            limb((V){x, y + .2f, z}, (V){x, y - .3f, z}, .08f, .005f, 6, 0xc9ecfa);
            break;
        }
    }
}

// Glass on three sides, and somebody's hedge on the other side of it.
static const Point stand[POTS] = {{-4.1f, .2f}, {-1.2f, 3.6f}, {1.2f, 3.6f}, {4.1f, .2f}};
// One to four cuts in each plant label, in prompt order.
// A bead of water stays on the label until the next morning.
static V potLabel(int i, bool draw) {
    Face f = {stand[i].x, stand[i].z, (i == 0) - (i == 3), i == 1 || i == 2 ? -1 : 0};
    float side = i < 2 ? 1 : -1, u = .7f * side;
    if (draw) {
        bars(upon(&f, .28f * side, .8f, 0), upon(&f, u, 1.29f, 0), .035f, OAK);
        slab(&f, u, 1.16f, 0, .25f, .32f, .04f, DARKWOOD);
        facing(&f, u, 1.19f, .045f, .22f, .26f, 0xffde97);
        for (int j = 0; j <= i; j++)
            facing(&f, u + .09f * (j - .5f * i), 1.235f, .055f, .024f, .17f, DARKWOOD);
    }
    return upon(&f, u, 1.48f, 0);
}
static void sunRoom(void) {
    const float w = 5, d = 5, sill = .9f, top = 3.4f;
    box3(0, -.3f, 0, w, .28f, d, 0x70606a);
    for (int i = 0; i < 10; i++)
        for (int j = 0; j < 10; j++)
            quad((V){i - 5 + .02f, 0, j - 5 + .02f}, (V){i - 4 - .02f, 0, j - 5 + .02f}, (V){i - 4 - .02f, 0, j - 4 - .02f}, (V){i - 5 + .02f, 0, j - 4 - .02f},
                 (i + j) % 2 ? shade(0xd98a5c, .94f + .03f * (i * 3 % 4)) : shade(0xf0cf9a, .94f + .03f * (j * 3 % 4)));
    // The sky, some way off, and what's under it
    int first = nv;
    for (int side = 0; side < 4; side++) {
        Face f = inside(side, 7.5f, 7.5f);
        facing(&f, 0, -.2f, .01f, 8, 1.8f, 0x639a60);
        facing(&f, 0, 2.4f, 0, 8, 5, 0xa9dcf0);
        facing(&f, 0, 1.4f, .02f, 8, 1.3f, 0xd3eef0);
        for (int i = 0; i < 9; i++) {
            V m = upon(&f, -6.8f + 1.7f * i, 0, .5f);
            taper(m.x, 0, m.z, 1.1f, .5f, 1.5f + .3f * (i * 5 % 3), 7, i % 2 ? 0x7fb36a : 0x6aa565);
        }
    }
    box3(0, 7.4f, 0, 8, .1f, 8, 0xa9dcf0);
    aglow(first);
    for (int side = 0; side < 4; side++) {
        Face f = inside(side, w, d);
        bool wall = side == SOUTH_WALL;
        Color c = shade(wall ? 0xf4e2b8 : 0xf4ead2, side == EAST_WALL ? .96f : 1);
        for (int i = 0; i < 10; i++)
            facing(&f, -4.5f + i, 0, .04f, .47f, sill, shade(0x86b8a0, .92f + .06f * (i % 2)));
        plate(&f, 0, sill, .16f, w, .08f, c);
        if (wall) {
            facing(&f, 0, sill, 0, w, 4.6f - sill, c);
            continue;
        }
        for (int i = 0; i <= 6; i++)
            plate(&f, -5 + 10 * i / 6.f, sill, .1f, .06f, top - sill, c);
        plate(&f, 0, 2.3f, .08f, w, .06f, c);
        plate(&f, 0, top, .14f, w, .14f, c);
    }
    for (int i = -2; i <= 2; i++) { // Rafters, up to a ridge
        limb((V){-w, top, 2 * i}, (V){0, 4.7f, 2 * i}, .07f, .07f, 4, WHITEWASH);
        limb((V){w, top, 2 * i}, (V){0, 4.7f, 2 * i}, .07f, .07f, 4, WHITEWASH);
    }
    for (int k = -1; k <= 1; k++)
        limb((V){2.5f * k, k ? 4.05f : 4.7f, -d}, (V){2.5f * k, k ? 4.05f : 4.7f, d}, .06f, .06f, 4, WHITEWASH);
    tri((V){-w, 3.4f, d}, (V){w, 3.4f, d}, (V){0, 4.7f, d}, 0xd8f2f4);
    Face south = inside(SOUTH_WALL, w, d);
    doorway(&south, 0, .8f, 2.1f, WHITEWASH, 0x4d9a8c, COPPERY);
    static const Color glaze[POTS] = {0xc4574a, 0x4d86a8, 0xe2ae4c, 0x7a5a94};
    for (int i = 0; i < POTS; i++) {
        taper(stand[i].x, 0, stand[i].z, .3f, .36f, .3f, 9, PALEWOOD);
        taper(stand[i].x, .3f, stand[i].z, .3f, .46f, .5f, 10, glaze[i]);
        taper(stand[i].x, .76f, stand[i].z, .5f, .5f, .08f, 10, shade(glaze[i], 1.16f));
        taper(stand[i].x, .84f, stand[i].z, .42f, .4f, .015f, 10, 0x4a3430);
        potLabel(i, true);
    }
    for (int k = -1; k <= 1; k++) { // Hanging baskets, high up, over by the glass
        float x = 2.7f * k, z = 4.35f, y = k ? 3.2f : 3.5f;
        limb((V){x, y + .8f, z}, (V){x, y + .26f, z}, .012f, .012f, 3, OAK);
        taper(x, y, z, .14f, .3f, .24f, 8, OAK);
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4, c = .42f * cosf(a);
            limb((V){x + .22f * sinf(a), y + .24f, z + .5f * c}, (V){x + .42f * sinf(a), y - .06f - .11f * (i % 3), z + c}, .065f, .03f, 4, i % 2 ? GREENERY : 0x7fb860);
            if (i % 2)
                taper(x + .38f * sinf(a), y + .04f, z + .9f * c, .07f, .04f, .08f, 5, petals[(i + 2 * k + 2) % 5]);
        }
    }
    // A wicker chair, a can and Tansy's note
    taper(-3.5f, 0, -2.9f, .5f, .56f, .42f, 10, 0xd9ab6a);
    taper(-3.5f, .42f, -2.9f, .46f, .46f, .1f, 10, 0x8fce78);
    for (int i = 0; i < 7; i++) {
        float a = 2.6f + i * .32f;
        limb((V){-3.5f + .54f * sinf(a), .4f, -2.9f + .54f * cosf(a)}, (V){-3.5f + .66f * sinf(a), 1.28f - .05f * fabsf(i - 3.f), -2.9f + .66f * cosf(a)}, .08f, .1f, 5, 0xe6bd80);
    }
    box3(3.7f, 0, -3.2f, .5f, .74f, .5f, PALEWOOD);
    box3(3.7f, .74f, -3.2f, .56f, .06f, .56f, WHITEWASH);
    box3(3.5f, .805f, -3.3f, .17f, .006f, .13f, 0xfff6dc);
    taper(3.95f, .8f, -3.05f, .15f, .13f, .26f, 9, COPPERY);
    limb((V){3.86f, .9f, -3.1f}, (V){3.56f, 1.08f, -3.02f}, .03f, .025f, 5, COPPERY);
    ring(0, -1, 1.5f, 0x86b8a0, 0xf0cf9a);
}
static void sprout(int k, int stage, Point at, float t, const Game *g) {
    float x = at.x, z = at.z, y = .85f;
    bool near = dist(g->p.x - x, g->p.z - z) < 2.4f;
    if (!stage)
        return;
    if (k == 0) { // It has a mouth, and it's tired
        float h = stage == 1 ? .22f : stage == 2 ? .5f : .86f, open = near ? .5f + .5f * sinf(t * 1.6f) : .12f;
        V head = {x + .06f * sinf(t * .8f), y + h, z - .04f};
        limb((V){x, y, z}, head, .05f, .045f, 6, GREENERY);
        for (int i = 0; i < 2 + stage; i++)
            limb((V){x, y + .03f, z}, (V){x + .34f * sinf(i * 1.9f), y + .18f, z + .34f * cosf(i * 1.9f)}, .07f, .015f, 4, 0x7fb860);
        if (stage > 1) {
            float r = stage == 2 ? .11f : .19f;
            limb(head, (V){head.x, head.y + .06f + .1f * open, head.z - 1.7f * r}, r, r * .55f, 7, 0xff8a5c);
            limb(head, (V){head.x, head.y - .08f - .16f * open, head.z - 1.5f * r}, r * .9f, r * .5f, 7, 0xffb45c);
            for (int j = -1; j <= 1; j += 2) {
                taper(head.x + r * .5f * j, head.y + r * .7f, head.z - r * .4f, r * .18f, r * .16f, r * .2f, 5, 0x2c2a44);
                limb(head, (V){head.x + r * 1.5f * j, head.y + r * 1.2f, head.z + r * .8f}, r * .4f, .01f, 4, 0xffd25a);
            }
        }
    } else if (k == 1) { // A fern, facing the other way
        int n = 3 + 3 * stage;
        for (int i = 0; i < n; i++) {
            float a = i * 2.4f + .06f * sinf(t + i), l = .14f + .2f * stage;
            V mid = {x + .5f * l * sinf(a), y + l * 1.1f, z + .5f * l * cosf(a)}, tip = {x + 1.35f * l * sinf(a), y + l * (stage < 3 ? 1.3f : .8f), z + 1.35f * l * cosf(a)};
            limb((V){x, y, z}, mid, .035f, .06f, 4, 0x4f9a5a);
            limb(mid, tip, .07f, stage < 3 ? .05f : .01f, 4, i % 2 ? 0x6fb868 : 0x5aa85e);
        }
    } else if (k == 2) { // Bells
        for (int i = 0; i < 2 * stage - 1 + (stage == 1); i++) {
            float a = i * 1.26f, h = .16f + .22f * stage + .06f * (i % 3), swing = near ? .05f * sinf(t * 7 + i) : 0;
            V top = {x + .22f * sinf(a), y + h, z + .22f * cosf(a)};
            limb((V){x + .08f * sinf(a), y, z + .08f * cosf(a)}, top, .02f, .018f, 4, GREENERY);
            if (stage > 1)
                limb(top, (V){top.x + .09f * sinf(a) + swing, top.y - .15f, top.z + .09f * cosf(a)}, .03f, stage == 2 ? .06f : .1f, 7, i % 2 ? 0x8fb4f0 : 0xb8a4f4);
        }
    } else { // As tall as a boot
        float h = stage == 1 ? .12f : stage == 2 ? .34f : .62f;
        limb((V){x, y, z}, (V){x, y + h, z}, .02f + .015f * stage, .02f * stage, 5, OAK);
        for (int i = 0; i < 2 * stage; i++) {
            float a = i * 2.4f;
            taper(x + .12f * stage * sinf(a), y + h - .05f, z + .12f * stage * cosf(a), .07f * stage, .02f * stage, .09f * stage, 6, i % 2 ? 0x67a13e : 0x8fc050);
        }
        if (stage == 3) { // Somebody has moved in
            taper(x + .22f, y + h - .06f, z - .2f, .06f, .1f, .06f, 7, 0xb98052);
            float hop = near ? .02f * fabsf(sinf(t * 5)) : 0;
            taper(x + .22f, y + h + hop, z - .2f, .05f, .03f, .08f, 6, 0x5fc0e8);
            taper(x + .22f, y + h + .08f + hop, z - .22f, .035f, .02f, .05f, 6, 0x5fc0e8);
            tri((V){x + .2f, y + h + .1f + hop, z - .25f}, (V){x + .24f, y + h + .1f + hop, z - .25f}, (V){x + .22f, y + h + .095f + hop, z - .31f}, 0xffb03c);
        }
    }
}
void annexRoom(int area) {
    if (area == COTTAGE_LOFT)
        loftRoom();
    else
        sunRoom();
}
void annexScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    if (p->area == COTTAGE_LOFT) {
        hooks(p, t);
        for (int i = 0; i < 9; i++) { // A string of little lamps along each side
            float z = -4 + i, sag = .16f * fabsf(sinf(i * 1.57f));
            for (int k = -1; k <= 1; k += 2) {
                int first = nv;
                taper(4.55f * k, 2.42f - sag, z, .05f, .07f, .1f, 5, petals[(i + (k > 0)) % 5]);
                aglow(first);
            }
        }
        glowPool(COTTAGE_LOFT, 0, 2.4f, 2.4f, 120, 0xffe6a8);
        glowPool(COTTAGE_LOFT, 3.6f, .4f, 1.9f, 90, 0xffd98a);
        return;
    }
    for (int i = 0; i < POTS; i++) {
        sprout(i, potStage(p, i), stand[i], t, g);
        if (p->cottage & (unsigned)TENDED << i) {
            V drop = potLabel(i, false);
            taper(drop.x, drop.y, drop.z, .055f, .115f, .1f, 7, 0x2968a2);
            taper(drop.x, drop.y + .1f, drop.z, .115f, .008f, .18f, 7, 0x59cde3);
            for (int k = 0; k < 3; k++)
                taper(stand[i].x + .24f * sinf(k * 2.1f + i), .855f, stand[i].z + .24f * cosf(k * 2.1f + i), .05f, .02f, .02f, 5, 0xa9dcf0);
        }
    }
    glowPool(SUNROOM, 0, 1, 3.4f, 90, 0xfff0b8);
    for (int i = 0; i < 2; i++) { // Butterflies, as soon as there's something to sit on
        if (potStage(p, i + 1) < 2)
            continue;
        float a = t * .7f + i * 3, flap = .1f * fabsf(sinf(t * 11 + i));
        V m = {1.9f * sinf(a), 1.7f + .3f * sinf(t * 1.3f + i), 1.4f + 1.4f * cosf(a)};
        for (int k = -1; k <= 1; k += 2)
            tri(m, (V){m.x + .13f * k, m.y + flap, m.z + .09f}, (V){m.x + .12f * k, m.y + flap, m.z - .09f}, i ? 0xffb45c : 0x9ad0ff);
    }
}
// One paw. Flat on the floor, or up on a sign that faces west.
static void printOf(V at, float turn, bool wall, float r, Color c) {
    float s = sinf(turn), k = cosf(turn);
    for (int i = 0; i < 5; i++) {
        float a = (i - 2.5f) * .62f, u = i ? r * .78f * sinf(a) : 0, v = i ? r * .78f * cosf(a) : -.12f * r, size = i ? .19f * r : .42f * r;
        V m = wall ? (V){at.x, at.y + v, at.z + u} : (V){at.x + u * k + v * s, at.y, at.z - u * s + v * k};
        if (wall)
            limb(m, (V){m.x - .02f, m.y, m.z}, size, size, 8, c);
        else
            taper(m.x, m.y, m.z, size, size, .003f, 8, c);
    }
}
// What stands inside the cottage itself: the plans, and the ladder.
void cottageFittings(const Save *p) {
    if (!(p->flags & DEED))
        return;
    // The new door. Talla measured it by asking a dog to stand in it.
    Face east = inside(EAST_WALL, places[HOME].width, places[HOME].depth);
    east.x -= .13f; // Clear of the paneling
    doorway(&east, -3.36f, .62f, 1.95f, WHITEWASH, 0x4d8a9c, COPPERY);
    // It's behind the pantry, so there's a sign that isn't
    for (int k = -1; k <= 1; k += 2)
        limb((V){4.1f, 3.9f, 3 + .55f * k}, (V){4.1f, 3.08f, 3 + .55f * k}, .018f, .018f, 4, COPPERY);
    box3(4.1f, 2.5f, 3, .045f, .6f, .74f, WHITEWASH);
    box3(4.045f, 2.54f, 3, .015f, .52f, .67f, 0x4d8a9c);
    printOf((V){4, 2.72f, 3}, 0, true, .3f, 0xffe2a0);
    // and three people have been this way with paint on their feet
    static const Point went[] = {{.35f, 2.35f}, {.8f, 2.72f}, {1.27f, 2.9f}, {1.78f, 2.82f}, {2.28f, 2.98f}, {2.8f, 3.04f}, {3.3f, 3.2f}, {3.8f, 3.28f}};
    for (int i = 0; i < (int)COUNT(went); i++) {
        float side = i % 2 ? .1f : -.1f;
        printOf((V){went[i].x, .024f, went[i].z + side}, i ? 1.3f : .8f, false, .13f, 0xffa65a);
        if (i % 2)
            printOf((V){went[i].x + .2f, .026f, went[i].z - 1.9f * side}, 1.4f, false, .2f, 0xc9d6dc);
        if (i % 3 == 1)
            for (int k = -1; k <= 1; k++) // That one's got claws
                limb((V){went[i].x - .16f, .028f, went[i].z + 2.1f * side}, (V){went[i].x - .03f, .028f, went[i].z + 2.1f * side + .06f * k}, .011f, .005f, 4, 0x5fb4e0);
    }
    for (int k = -1; k <= 1; k += 2)
        limb((V){2.55f + .4f * k, 0, -3.2f}, (V){2.55f + .1f * k, 1.6f, -3.42f}, .035f, .03f, 4, PALEWOOD);
    limb((V){2.55f, 0, -3.72f}, (V){2.55f, 1.55f, -3.44f}, .03f, .03f, 4, PALEWOOD);
    quad((V){3, .74f, -3.24f}, (V){2.1f, .74f, -3.24f}, (V){2.1f, 1.44f, -3.35f}, (V){3, 1.44f, -3.35f}, 0x3f6f9a);
    static const float line[][4] = {{-.24f, .1f, .24f, .1f}, {-.24f, .1f, -.24f, .36f}, {.24f, .1f, .24f, .36f}, {-.32f, .34f, 0, .6f}, {.32f, .34f, 0, .6f}, {-.06f, .1f, -.06f, .26f}, {.06f, .1f, .06f, .26f}, {-.06f, .26f, .06f, .26f}};
    for (int i = 0; i < (int)COUNT(line); i++) // White lines on blue
        limb((V){2.55f - line[i][0], .74f + line[i][1], -3.225f - .157f * line[i][1]}, (V){2.55f - line[i][2], .74f + line[i][3], -3.225f - .157f * line[i][3]}, .011f, .011f, 3, 0xffffff);
    if (!built(p, WORK_LOFT))
        return;
    for (int k = -1; k <= 1; k += 2)
        limb((V){1.75f + .32f * k, 0, 3.55f}, (V){1.75f + .32f * k, 5.4f, 4.15f}, .05f, .05f, 5, PALEWOOD);
    for (int i = 1; i < 12; i++)
        limb((V){1.43f, .44f * i, 3.55f + .049f * i}, (V){2.07f, .44f * i, 3.55f + .049f * i}, .035f, .035f, 5, shade(PALEWOOD, 1.1f));
    box3(1.75f, 5.02f, 4.1f, .55f, .02f, .5f, 0x2a1c24);
}

// A drawing of your own cottage, with whatever is really on it.
static void elevation(const Save *p, int hot, float pulse) {
    const int x = 482, y = 318; // The middle of the doorstep
    Color wall = walls[wallColor(p)], roof = roofs[roofColor(p)];
#define SHOW(work) (built(p, work) || hot == (work))
#define INKED(work) (built(p, work) ? 255 : (int)(110 + 90 * pulse))
#define FACE(ax, ay, bx, by, cx, cy, c, alpha) inkFace((Point){x + (ax), y - (ay)}, (Point){x + (bx), y - (by)}, (Point){x + (cx), y - (cy)}, c, alpha)
    rect(376, 132, 212, 200, 0x24405c, 255);
    for (int i = 1; i < 10; i++)
        rect(376 + 21 * i, 132, 1, 200, 0x2f5272, 255);
    for (int i = 1; i < 10; i++)
        rect(376, 132 + 20 * i, 212, 1, 0x2f5272, 255);
    rect(376, y, 212, 14, 0x4f7f4a, 255);
    if (SHOW(WORK_SUNROOM)) {
        int a = INKED(WORK_SUNROOM);
        rect(x - 92, y - 48, 34, 48, 0xbfe9e4, a);
        for (int i = 0; i < 4; i++)
            rect(x - 92 + 11 * i, y - 48, 2, 48, CREAM, a);
        rect(x - 92, y - 16, 34, 16, 0x86b8a0, a);
    }
    if (SHOW(WORK_POND)) {
        int a = INKED(WORK_POND);
        rect(x + 66, y + 3, 40, 8, 0x9c968c, a);
        rect(x + 69, y + 4, 34, 5, 0x63b9c6, a);
        rect(x + 80, y, 7, 5, 0xffd84a, a);
        rect(x + 85, y - 3, 5, 5, 0xffd84a, a);
    }
    rect(x - 58, y - 62, 116, 62, wall, 255);
    FACE(-70, 58, 70, 58, 0, 132, roof, 255);
    FACE(-46, 62, 46, 62, 0, 112, shade(wall, .94f), 255);
    { // The tower's round the back. You can see the top of it from here
        FACE(40, 74, 72, 74, 72, 104, shade(wall, .95f), 255);
        FACE(40, 74, 72, 104, 40, 104, shade(wall, .95f), 255);
        FACE(35, 102, 77, 102, 56, 146, roof, 255);
        rect(x + 51, y - 98, 10, 15, 0xffe08a, 255);
        rect(x + 55, y - 160, 2, 16, GOLD, 255);
        FACE(57, 160, 57, 150, 72, 155, choiceInk(TOWER_FLAG, snugColor(p, TOWER_FLAG)), 255);
    }
    rect(x - 13, y - 42, 26, 42, doorInk(p), 255);
    rect(x + 6, y - 20, 3, 3, GOLD, 255);
    for (int k = -1; k <= 1; k += 2) {
        rect(x + 37 * k - 12, y - 44, 24, 22, 0xffe08a, 255);
        rect(x + 37 * k - 1, y - 44, 2, 22, 0x7a4a34, 255);
        rect(x + 37 * k - 12, y - 34, 24, 2, 0x7a4a34, 255);
        if (SHOW(WORK_BOXES)) {
            rect(x + 37 * k - 15, y - 21, 30, 6, 0x9a5a3a, INKED(WORK_BOXES));
            for (int i = 0; i < 5; i++)
                rect(x + 37 * k - 13 + 6 * i, y - 26 - i % 2, 4, 5, petals[i], INKED(WORK_BOXES));
        }
    }
    if (SHOW(WORK_LOFT)) {
        int a = INKED(WORK_LOFT);
        rect(x - 9, y - 90, 18, 18, 0xffe08a, a);
        rect(x - 1, y - 90, 2, 18, 0x7a4a34, a);
        rect(x - 9, y - 82, 18, 2, 0x7a4a34, a);
    }
    if (SHOW(WORK_PORCH)) {
        int a = INKED(WORK_PORCH);
        FACE(-70, 50, 70, 50, -62, 62, shade(roof, 1.12f), a);
        FACE(70, 50, 62, 62, -62, 62, shade(roof, 1.12f), a);
        for (int k = -1; k <= 1; k += 2) {
            rect(x + 64 * k - 2, y - 50, 4, 50, CREAM, a);
            rect(x + (k > 0 ? 24 : -64), y - 14, 40, 3, CREAM, a);
        }
        rect(x - 68, y - 3, 136, 5, PALEWOOD, a);
    }
    if (SHOW(WORK_VANE)) {
        int a = INKED(WORK_VANE);
        rect(x - 1, y - 150, 2, 20, CREAM, a);
        rect(x - 9, y - 152, 15, 6, COPPERY, a);
        rect(x + 4, y - 158, 3, 8, COPPERY, a);
    }
    if (SHOW(WORK_LAMPS))
        for (int k = -1; k <= 1; k += 2) {
            int a = INKED(WORK_LAMPS);
            rect(x + 82 * k - 1, y - 18, 2, 24, DARKWOOD, a);
            rect(x + 82 * k - 4, y - 26, 8, 9, 0xffdf8a, a);
        }
#undef FACE
#undef INKED
#undef SHOW
}
#if defined(__APPLE__)
static void cottageChoices(const Game *g) {
    const Save *p = &g->p;
    const Drawing *d = &g->drawing;
    int count = cottageRows(p);
    int rows=appleDisplay.minTap<=46 ? 5 : 4, pitch=240/rows;
    int first=touchList(d->row,count,rows,d->row-rows/2);
    label(-482,103,0,MUTED,"%d to %d of %d",first+1,first+rows,count);
    rect(363,99,5,236,0x243646,245);
    touchBox(363,99+first*236/count,5,236*rows/count,2,TEAL,240);
    for (int i=first; i<first+rows; ++i) {
        int y = 97 + pitch*(i-first), top=y+(pitch-24)/2;
        bool hot = i == d->row;
        Color ink = hot ? GOLD : CREAM;
        touchBox(50,y+1,306,pitch-3,7,hot ? SELECTED : 0x193145,245);
        if (i < COTTAGE_WORKS) {
            const CottageWork *w = cottageWorks+i;
            icon(59,top,23,built(p,i) ? I_CHECK : I_HAMMER, hot ? GOLD : TEAL);
            label(92,top,0,ink,"%s",w->name);
            if (!built(p,i)) label(294,top,0,p->gold >= w->price ? CREAM : MUTED,"%d",w->price);
            if (!d->sure) {
                touchCell(50,y,306,pitch,TOUCH_COTTAGE,i,0);
                touchName(w->name);
            }
        } else {
            bool wall = i == COTTAGE_WORKS;
            const char *part = wall ? "Walls" : "Roof";
            const char *color = wall ? wallNames[wallColor(p)] : roofNames[roofColor(p)];
            label(59,top,0,ink,"%s",part);
            drawText(-239,top,0,hot ? GOLD : TEAL,color,102);
            if (!d->sure) {
                touchCell(50,y,70,pitch,TOUCH_COTTAGE,i,0);
                touchName(part);
                touchChoiceButton(121,y,62,pitch,"<",TOUCH_COTTAGE,i,LEFT);
                touchName(wall ? "Previous wall color" : "Previous roof color");
                touchChoiceButton(294,y,62,pitch,">",TOUCH_COTTAGE,i,RIGHT);
                touchName(wall ? "Next wall color" : "Next roof color");
            }
        }
    }
}
#endif
void plansPanel(const Game *g) {
    const Save *p = &g->p;
    const Drawing *d = &g->drawing;
    bool paint = d->row >= COTTAGE_WORKS;
    panel(40, 26, 560, 58);
    label(62, 40, 1, GOLD, "Room to grow");
    label(292, 46, 0, TEAL, worksDone(p) == COTTAGE_WORKS ? "All built" : "%d of %d built", worksDone(p), COTTAGE_WORKS);
    icon(478, 43, 25, I_COIN, GOLD);
    label(511, 46, 0, CREAM, "%d", p->gold);
    panel(40, 96, 560, 322);
#if defined(__APPLE__)
    if (TOUCH_UI)
        cottageChoices(g);
    else
#endif
    for (int i = 0; i < cottageRows(p); i++) {
        int y = 101 + 23 * i; // Ten lines, once there's paint
        bool hot = d->row == i;
        if (hot)
            rect(50, y, 314, 23, SELECTED, 255);
        if (i >= COTTAGE_WORKS) {
            bool wall = i == COTTAGE_WORKS;
            label(88, y + 2, 0, hot ? GOLD : CREAM, wall ? "Walls" : "Roof");
            label(178, y + 2, 0, hot ? GOLD : TEAL, "<  %s  >", wall ? wallNames[wallColor(p)] : roofNames[roofColor(p)]);
            continue;
        }
        icon(58, y + 1, 20, built(p, i) ? I_CHECK : I_HAMMER, built(p, i) ? TEAL : hot ? GOLD : MUTED);
        label(88, y + 2, 0, hot ? GOLD : CREAM, "%s", cottageWorks[i].name);
        if (!built(p, i))
            label(316, y + 2, 0, p->gold >= cottageWorks[i].price ? CREAM : MUTED, "%d", cottageWorks[i].price);
    }
    elevation(p, d->row, .5f + .5f * sinf(g->poseTime * DT * 4));
    rect(62, 340, 516, 1, GOLD, 145);
    char text[160];
    if (paint)
        snprintf(text, sizeof text, "%s", TOUCH_UI ? "Tap an arrow to change the color. The paint dries at once." :
                 "Left and Right to change it. It's dry before you've finished looking.");
    else if (d->sure)
        snprintf(text, sizeof text, "Pay %d coins for %s? Talla starts straight away. She doesn't like being watched, so look at the ceiling.",
                 cottageWorks[d->row].price, d->row == WORK_BOXES ? "the window boxes" : d->row == WORK_PAINT ? "the paint" : d->row == WORK_LAMPS ? "the path lamps" : d->row == WORK_VANE ? "the hare" : d->row == WORK_PORCH ? "the porch" : d->row == WORK_LOFT ? "the loft" : d->row == WORK_POND ? "the pond" : "the sunroom");
    else
        snprintf(text, sizeof text, "%s", built(p, d->row) ? cottageWorks[d->row].done : cottageWorks[d->row].words);
    if (g->notice)
        label(62, 350, 0, GOLD, "%s", g->msg);
    else
        paragraph(text, 62, 348, 516, CREAM);
    rect(16, 428, 608, 38, INK, 241);
    label(-320, 435, 0, CREAM, d->sure ? "A  Yes, pay     B  No, wait" : paint ? "Left / Right  Color     B  Back" : built(p, d->row) ? "Up / Down  Look     B  Back" : "A  Pay     B  Back");
}
