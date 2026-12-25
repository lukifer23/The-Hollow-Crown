#include "callroom.h"
#include "dungeon.h"
#include "manners.h"
#include "rig.h"
#include "thicket.h"

// A school for small clouds, and the playground outside it. The rules are in
// src/game/dawdle.c.
enum {
    GRASSY = 0x8ecb7a, GRASSDEEP = 0x74b56a, TARMAC = 0x8d93a8, TARMACLIT = 0xa3a9bc, CHALKY = 0xfdfaf0, BRICKY = 0xd98a6a, BRICKDIM = 0xb96f55, ROOFBLUE = 0x5a7fb8, ROOFLIT = 0x7299cf, PAINTRED = 0xe2574c,
    PAINTGOLD = 0xffcb45, PAINTBLUE = 0x4f8fd8, PAINTGREEN = 0x58b368, PLANK = 0xc48a54, PLANKDIM = 0x9a6a40, FLOORWAX = 0xd9b27c, FLOORDIM = 0xc69c66, WALLMINT = 0xcfe3d2, WALLDEEP = 0x8fb8a4, LOCKER = 0x6f9fc0, PAPERY = 0xfffdf4
};
static const Guest thimbleLook = {5, 2, 3, 4, 1, NIGHTCOAT}, grubLook = {2, 3, 4, 1, 2, SMITH_APRON}, pocketsLook = {0, 5, 1, 2, 3, MOSSCLOAK};
static const Color cloudInk[SMALL_CLOUDS] = {0xffffff, 0xb9d8f4, 0xe3f1ff, 0xa99fce, 0xdfe6ea, 0xffdbe8};

static void block(float x, float y, float z, float wide, float high, float deep, Color c) { // By its middle, and its whole size
    box3(x, y - high / 2, z, wide / 2, high, deep / 2, c);
}
static float speck(int i) {
    float v = sinf(i * 37.719f + 4.1f) * 43758.547f;
    return v - floorf(v);
}
// ---- Six of them, and every one is about as big as a pillow
static void smallCloud(V m, float face, int i, float size, float t, float happy, bool badge) {
    float bob = .06f * sinf(t * 1.9f + i * 1.3f) + .16f * happy * fabsf(sinf(t * 9 + i));
    Stand q = {{m.x, m.y + .34f * size + bob, m.z}, sinf(face), cosf(face), size, 1};
    Color c = cloudInk[i], low = blend(cloudInk[i], 0xa9b8ec, .5f);
    int first = nv;
    static const float puff[][4] = {{0, .26f, 0, .42f}, {-.36f, .17f, -.03f, .3f}, {.36f, .18f, -.03f, .31f}, {-.2f, .5f, -.05f, .27f}, {.19f, .47f, -.06f, .26f}, {.01f, .6f, -.08f, .24f},
                                    {-.55f, .1f, -.05f, .18f}, {.56f, .1f, -.05f, .19f}, {-.2f, .05f, .16f, .24f}, {.2f, .05f, .16f, .24f}};
    for (int k = 0; k < COUNT(puff); k++) // Every bit of it breathes, but not together
        ball(in(&q, puff[k][0], puff[k][1] + .012f * sinf(t * 1.6f + k), puff[k][2]), puff[k][3] * size, c);
    for (int k = first; k < nv; k++) { // White on top and blue underneath. Without this they look like rocks
        float u = clamp((verts[k].y - q.o.y) / (.8f * size) + .25f, 0, 1);
        Color here = blend(low, blend(c, 0xffffff, .55f), u * u * (3 - 2 * u));
        verts[k].r = here >> 16, verts[k].g = here >> 8 & 255, verts[k].b = here & 255;
    }
    aglow(first);
    bool blink = sinf(t * 1.3f + i * 2.1f) > .985f;
    for (int s = -1; s <= 1; s += 2) {
        if (blink || happy > .4f)
            part(&q, (V){.09f * s, .31f, .41f}, (V){.21f * s, .31f, .39f}, .022f, .022f, 4, INKY);
        else
            ball(in(&q, .15f * s, .31f, .4f), .058f * size, INKY);
        ball(in(&q, .25f * s, .2f, .37f), .055f * size, 0xffa9b8);
        part(&q, (V){.13f * s, -.1f, .02f}, (V){.14f * s, -.27f, .06f + .06f * sinf(t * 5 + s)}, .05f, .06f, 5, low); // Small feet, for standing nicely
    }
    for (int k = -1; k <= 1; k += 2) // A smile. It gets bigger
        part(&q, (V){0, .165f - .02f * happy, .425f}, (V){.075f * k, .2f, .415f}, .018f + .015f * happy, .016f, 5, 0xc0566a);
    if (badge) { // It says FRONT
        part(&q, (V){.28f, .02f, .33f}, (V){.29f, .02f, .37f}, .09f, .085f, 10, PAINTGOLD);
        part(&q, (V){.29f, .02f, .37f}, (V){.293f, .02f, .385f}, .04f, .035f, 6, PAINTRED);
    }
    if (i == 1) // Not crying. Just like this
        for (int k = 0; k < 3; k++) {
            float u = fmodf(t * .9f + k * .33f, 1);
            taper(m.x - .2f + .2f * k, m.y + .3f * (1 - u), m.z, .01f, .032f, .09f, 5, 0x7fc4f0);
        }
    if (i == 2)
        for (int k = 0; k < 3; k++) {
            float u = fmodf(t * .35f + k * .33f, 1), x = m.x + .4f * sinf(k * 2.1f + t), z = m.z + .4f * cosf(k * 2.1f + t);
            block(x, m.y + .5f * (1 - u) + .03f, z, .06f, .06f, .06f, CHALKY);
        }
    if (i == 3 && sinf(t * .8f) > .93f) { // Pardon
        part(&q, (V){.04f, 0, .1f}, (V){-.08f, -.14f, .12f}, .035f, .03f, 4, PAINTGOLD);
        part(&q, (V){-.08f, -.14f, .12f}, (V){.06f, -.28f, .12f}, .03f, .008f, 4, PAINTGOLD);
    }
}
static void paperDart(V m, float face, float bank, float size, Color c) {
    float s = sinf(face), q = cosf(face);
#define DART(u, v, w) ((V){m.x + size * ((u) * q + (w) * s), m.y + size * (v), m.z + size * ((w) * q - (u) * s)})
    V nose = DART(0, 0, .62f), keel = DART(0, -.2f, -.42f), back = DART(0, .02f, -.42f), l = DART(-.44f, .12f + bank, -.42f), r = DART(.44f, .12f - bank, -.42f);
    tri(nose, back, l, c), tri(nose, r, back, shade(c, .95f));
    float d = -.05f; // And the other side of the paper
    V nose2 = DART(0, d, .6f), back2 = DART(0, .02f + d, -.42f), l2 = DART(-.42f, .12f + bank + d, -.42f), r2 = DART(.42f, .12f - bank + d, -.42f);
    tri(nose2, l2, back2, shade(c, .78f)), tri(nose2, back2, r2, shade(c, .74f));
    tri(DART(-.028f, d, .5f), DART(-.028f, -.2f, -.42f), DART(-.028f, d, -.42f), shade(c, .84f));
    tri(DART(.028f, d, .5f), DART(.028f, d, -.42f), DART(.028f, -.2f, -.42f), shade(c, .88f));
    (void)keel;
#undef DART
}
static void frame_(float x, float z, float wide, float high, Color c) { // Two A shapes and a bar
    for (int s = -1; s <= 1; s += 2)
        for (int k = -1; k <= 1; k += 2)
            limb((V){x + wide * s, 0, z + .6f * k}, (V){x + wide * s, high, z}, .07f, .06f, 6, c);
    limb((V){x - wide - .1f, high, z}, (V){x + wide + .1f, high, z}, .07f, .07f, 6, shade(c, 1.08f));
}

void dawdleGround(void) {
    static const Islet stone = {0, 0, DAWDLE_ROUND};
    skyStone(&stone, 23, dawdleSolid);
    taper(0, .012f, 0, DAWDLE_ROUND - .5f, DAWDLE_ROUND - .5f, .012f, 30, GRASSDEEP);
    taper(0, .026f, .6f, 11.6f, 11.6f, .012f, 28, GRASSY); // Not as far as the waybell, which is exactly as high
    taper(0, .04f, 4.2f, 5.6f, 5.6f, .012f, 24, TARMAC); // The playground, properly speaking
    taper(0, .054f, 4.2f, 5.1f, 5.1f, .01f, 24, TARMACLIT);
    for (int i = 0; i < 12; i++) { // The way up from the teapot
        float z = -11.4f + .98f * i;
        if (z < -1.6f)
            taper(.2f * sinf(i * 1.9f), .04f, z, .5f, .46f, .02f, 8, i % 2 ? TARMACLIT : 0xbcc1d0);
    }
    block(0, .07f, 5.1f, .06f, .012f, 7.4f, CHALKY); // A line, for standing on
    for (int i = 0; i < SMALL_CLOUDS; i++) {
        Point m = linePlace(i);
        taper(m.x, .07f, m.z, .42f, .42f, .016f, 14, blend(cloudInk[i], CHALKY, .3f));
        taper(m.x, .087f, m.z, .32f, .32f, .012f, 14, TARMACLIT);
    }
    for (int i = 0; i < 9; i++) { // One to nine hundred and twelve. These are the first few
        static const signed char two[9] = {0, 0, 1, 0, 1, 0, 0, 1, 0};
        for (int s = two[i] ? -1 : 0; s <= (two[i] ? 1 : 0); s += two[i] ? 2 : 1) {
            float x = -3.4f + .38f * s, z = -5 + .74f * i * .82f;
            block(x, .044f, z, .56f, .012f, .52f, (Color[]){0xffb5d0, 0xffe08a, 0xaee0ff, 0xc0f0b0}[(i + s + 4) % 4]);
            block(x, .058f, z, .42f, .012f, .38f, GRASSY);
        }
    }
    { // The school. It's got a clock, painted on. It says five to eleven
        for (int k = 0; k < 3; k++)
            block(-3.6f + 3.6f * k, 1.35f, 12.5f, k == 1 ? 3.8f : 4.4f, 2.7f, 4.2f, k == 1 ? shade(BRICKY, 1.06f) : BRICKY);
        for (int j = 0; j < 5; j++)
            for (int i = 0; i < 9; i++)
                if (speck(i + 11 * j) > .45f && (j == 0 || (fabsf(-5.2f + 1.3f * i + .4f * (j % 2) + 3.6f) > 1.05f && fabsf(-5.2f + 1.3f * i + .4f * (j % 2) + 1.1f) > 1.05f && fabsf(-5.2f + 1.3f * i + .4f * (j % 2) - 1.1f) > 1.05f && fabsf(-5.2f + 1.3f * i + .4f * (j % 2) - 3.9f) > 1.05f)))
                    block(-5.2f + 1.3f * i + .4f * (j % 2), .3f + .5f * j, 10.385f, .4f, .14f, .05f, speck(i * 3 + j) > .5f ? BRICKDIM : 0xe8a284);
        for (int s = -1; s <= 1; s += 2) {
            float x = 3.75f * s;
            Color up = s < 0 ? ROOFBLUE : ROOFLIT;
            for (int side = -1; side <= 1; side += 2) { // Both ways, so nobody finds an edge
                V a = {x - 2.4f, 2.62f, 12.5f + 2.35f * side}, b = {x + 2.4f, 2.62f, 12.5f + 2.35f * side}, c = {x + 2.4f, 4.2f, 12.5f}, d = {x - 2.4f, 4.2f, 12.5f};
                side < 0 ? quad(b, a, d, c, up) : quad(a, b, c, d, shade(up, .86f));
            }
            for (int end = -1; end <= 1; end += 2) {
                V a = {x + 2.2f * end, 2.7f, 10.4f}, b = {x + 2.2f * end, 2.7f, 14.6f}, c = {x + 2.2f * end, 4.1f, 12.5f};
                end < 0 ? tri(a, b, c, shade(BRICKY, .92f)) : tri(b, a, c, shade(BRICKY, .92f));
            }
        }
        block(0, 3.3f, 12.4f, 2.9f, 1.5f, 3.6f, shade(BRICKY, 1.06f));
        taper(0, 4.05f, 12.4f, 2.5f, .1f, 1.3f, 4, PAINTRED);
        Face front = {0, 10.4f, 0, -1}, high = {0, 10.6f, 0, -1};
        lancet(&front, 1.1f, 0, .1f, .62f, 1.75f, false, CHALKY);
        lancet(&front, 1.1f, 0, .16f, .5f, 1.62f, false, PAINTRED);
        slab(&front, 1.1f, .8f, .2f, .08f, .5f, .04f, PAINTGOLD);
        for (int s = -1; s <= 1; s++) {
            if (s == 1)
                continue;
            static const Glazing pane = {.stone = CHALKY, .trim = CHALKY, .glass = 0xbfe6f5, .frame = CHALKY};
            window(&front, s < 0 ? -3.6f : -1.1f, .9f, .62f, 1.05f, false, &pane);
        }
        static const Glazing far = {.stone = CHALKY, .trim = CHALKY, .glass = 0xbfe6f5, .frame = CHALKY};
        window(&front, 3.9f, .9f, .62f, 1.05f, false, &far);
        V c = upon(&high, 0, 3.3f, .12f);
        limb((V){c.x, c.y, c.z + .06f}, (V){c.x, c.y, c.z - .04f}, .56f, .56f, 18, PLANKDIM);
        limb((V){c.x, c.y, c.z - .04f}, (V){c.x, c.y, c.z - .1f}, .47f, .47f, 18, CHALKY);
        limb((V){c.x, c.y, c.z - .14f}, (V){c.x + .19f, c.y + .3f, c.z - .14f}, .025f, .02f, 4, INKY);
        limb((V){c.x, c.y, c.z - .14f}, (V){c.x - .18f, c.y + .14f, c.z - .14f}, .03f, .025f, 4, INKY);
    }
    { // The bell tower. No stairs. They were going to add some
        const YardThing *r = yardThings + 3;
        taper(r->x, 0, r->z, 1.08f, .82f, 4, 12, 0xf6f2ea);
        for (int k = 0; k < 3; k++)
            taper(r->x, .5f + 1.15f * k, r->z, 1.06f - .075f * k, 1.04f - .075f * k, .2f, 12, k % 2 ? PAINTGOLD : PAINTBLUE);
        taper(r->x, 4, r->z, 1.15f, 1.15f, .12f, 12, PLANK);
        for (int k = 0; k < 4; k++)
            limb((V){r->x + .85f * sinf(k * PI / 2 + PI / 4), 4.1f, r->z + .85f * cosf(k * PI / 2 + PI / 4)}, (V){r->x + .85f * sinf(k * PI / 2 + PI / 4), 5.7f, r->z + .85f * cosf(k * PI / 2 + PI / 4)}, .07f, .07f, 6, PLANK);
        taper(r->x, 5.7f, r->z, 1.35f, .08f, 1.1f, 10, PAINTRED);
        ball((V){r->x, 6.9f, r->z}, .14f, PAINTGOLD);
    }
    { // Grub's. There's a hatch, and you stand well back
        const YardThing *r = yardThings + 5;
        taper(r->x, 0, r->z, 1.4f, 1.35f, 1.9f, 12, 0xfff0cf);
        taper(r->x, 0, r->z, 1.46f, 1.44f, .3f, 12, PAINTGREEN);
        for (int k = 0; k < 4; k++) // A pudding, for a roof
            taper(r->x, 1.9f + .32f * k, r->z, 1.75f - .4f * k, 1.62f - .42f * k, .34f, 14, k ? 0x8a5a3c : 0xfff6e2);
        taper(r->x, 2.94f, r->z, .9f, .2f, .3f, 14, 0xfff6e2);
        ball((V){r->x, 3.36f, r->z}, .2f, PAINTRED);
        Face hatch = {r->x, r->z - 1.34f, 0, -1};
        slab(&hatch, 0, .85f, .02f, .95f, .55f, .06f, INKY);
        slab(&hatch, 0, .8f, .1f, 1.15f, .08f, .32f, PLANK);
    }
    { // Mr. Pockets's shed, which is full
        const YardThing *r = yardThings + 6;
        block(r->x, .95f, r->z, 2.1f, 1.9f, 1.9f, PAINTGREEN);
        for (int s = -1; s <= 1; s += 2)
            if (s > 0)
                quad((V){r->x, 2.7f, r->z - 1.15f}, (V){r->x, 2.7f, r->z + 1.15f}, (V){r->x + 1.3f, 1.8f, r->z + 1.15f}, (V){r->x + 1.3f, 1.8f, r->z - 1.15f}, PLANK);
            else
                quad((V){r->x, 2.7f, r->z + 1.15f}, (V){r->x, 2.7f, r->z - 1.15f}, (V){r->x - 1.3f, 1.8f, r->z - 1.15f}, (V){r->x - 1.3f, 1.8f, r->z + 1.15f}, PLANKDIM);
        tri((V){r->x + 1.05f, 1.9f, r->z - .95f}, (V){r->x - 1.05f, 1.9f, r->z - .95f}, (V){r->x, 2.6f, r->z - .95f}, shade(PAINTGREEN, .9f));
        tri((V){r->x - 1.05f, 1.9f, r->z + .95f}, (V){r->x + 1.05f, 1.9f, r->z + .95f}, (V){r->x, 2.6f, r->z + .95f}, shade(PAINTGREEN, .9f));
        for (int k = 0; k < 7; k++) { // Mittens, all lefts, on a string
            float x = r->x - 1.35f - .02f * k, z = r->z - .85f + .28f * k, y = 1.35f - .1f * sinf(k * PI / 6);
            taper(x, y - .2f, z, .085f, .07f, .17f, 6, (Color[]){PAINTRED, PAINTGOLD, PAINTBLUE, 0xf28ab0, 0xb27adf, PAINTGREEN, CHALKY}[k]);
        }
    }
    { // The slide
        const YardThing *r = yardThings + 7;
        for (int s = -1; s <= 1; s += 2)
            limb((V){r->x + .3f * s, 0, r->z + 1.2f}, (V){r->x + .3f * s, 2.3f, r->z + .4f}, .06f, .06f, 5, PAINTBLUE);
        for (int k = 0; k < 6; k++)
            limb((V){r->x - .3f, .3f + .34f * k, r->z + 1.1f - .12f * k}, (V){r->x + .3f, .3f + .34f * k, r->z + 1.1f - .12f * k}, .035f, .035f, 4, CHALKY);
        block(r->x, 1.98f, r->z + .2f, .74f, .08f, .6f, PAINTBLUE);
        limb((V){r->x, 1.98f, r->z}, (V){r->x, .75f, r->z - 1}, .33f, .33f, 4, PAINTRED);
        limb((V){r->x, .75f, r->z - 1}, (V){r->x, .24f, r->z - 1.9f}, .33f, .33f, 4, shade(PAINTRED, 1.06f));
    }
    frame_(yardThings[8].x, yardThings[8].z, 1.1f, 2.5f, PAINTGOLD); // The swing. The seat's in the scene
    for (int s = -1; s <= 1; s += 2) // And what the seesaw sees over
        limb((V){6.9f + .22f * s, 0, 4.4f}, (V){6.9f, .58f, 4.4f}, .07f, .06f, 5, PAINTBLUE);
    for (int i = 0; i < 40; i++) { // Daisies
        float a = i * 2.39996f, d = 6.6f + 8.6f * speck(i), x = d * sinf(a), z = d * cosf(a);
        if (dawdleSolid(x, z, .5f, 0) || dist(x, z - 4.2f) < 6)
            continue;
        limb((V){x, 0, z}, (V){x, .16f, z}, .014f, .012f, 3, GRASSDEEP);
        taper(x, .15f, z, .085f, .06f, .025f, 7, i % 4 ? CHALKY : 0xffc3d8);
        taper(x, .175f, z, .032f, .02f, .03f, 5, PAINTGOLD);
    }
    for (int i = 0; i < 40; i++) { // The fence is made of pencils
        float a = 2 * PI * i / 40, r = DAWDLE_ROUND + .1f, x = r * sinf(a), z = r * cosf(a), h = .95f + .1f * speck(i + 70);
        Color c = (Color[]){PAINTRED, PAINTGOLD, PAINTBLUE, PAINTGREEN, 0xb27adf}[i % 5];
        taper(x, 0, z, .16f, .16f, h, 6, c);
        taper(x, h, z, .16f, .05f, .2f, 6, 0xf0d2a4);
        taper(x, h + .2f, z, .05f, .005f, .08f, 6, c);
        float b = 2 * PI * (i + 1) / 40;
        limb((V){x, .55f, z}, (V){r * sinf(b), .55f, r * cosf(b)}, .045f, .045f, 4, PLANK);
    }
}
void dawdleScene(const Game *g) {
    if (potFlying(g)) {
        halfwayScene(g);
        return;
    }
    const Save *p = &g->p;
    const PlayTrip *s = &g->play;
    float t = g->poseTime * DT;
    flyingTeapot((V){yardThings[4].x, .16f + .05f * sinf(t * 1.1f), yardThings[4].z}, .86f, PI, .02f * sinf(t * .7f), t, 1);
    contact(DAWDLE, yardThings[4].x, yardThings[4].z, 1.3f, 1.3f, 120);
    glowPool(DAWDLE, 0, -12.2f, 3, 80, 0xffe0a0);
    if ((p->playtime & FOUND_SEVENTH) && !(p->playtime & SEVENTH_UP))
        fifthStar((V){yardThings[4].x, 3 + .06f * sinf(t * 3), yardThings[4].z}, .42f, atan2f(p->x, p->z - yardThings[4].z), .15f * sinf(t * 3), 1, t);
    figure(g, thimbleLook, (V){-3.6f, 0, 7}, 2.6f, 5, 191);
    { // It's gone cold
        V cup = {-3.15f, 1.02f, 6.5f};
        taper(cup.x, cup.y - .02f, cup.z, .14f, .15f, .02f, 10, CHALKY);
        taper(cup.x, cup.y, cup.z, .06f, .09f, .11f, 9, 0xf28ab0);
        if (p->playtime & FOUND_SEVENTH)
            for (int k = 0; k < 3; k++) {
                float u = fmodf(t * .4f + k / 3.f, 1);
                ball((V){cup.x + .04f * sinf(t * 2 + k), cup.y + .16f + .4f * u, cup.z}, .035f * (1 - u) + .006f, CHALKY);
            }
    }
    figure(g, grubLook, (V){-9.7f, 0, 3.8f}, 2.2f, 5, 192);
    figure(g, pocketsLook, (V){9, 0, -2.7f}, 4, 5, 193);
    for (int i = 0; i < SMALL_CLOUDS; i++) {
        Point at = smallCloudAt(g, i);
        bool line = cloudInLine(g, i), going = i == s->line - 1 && s->trot;
        V m = {at.x, going ? .3f * fabsf(sinf(s->trot * .3f)) : 0, at.z};
        float face = line && !going ? 0 : going ? atan2f(linePlace(i).x - sites[SMALL_CLOUD + i].x, linePlace(i).z - sites[SMALL_CLOUD + i].z) : atan2f(p->x - at.x, p->z - at.z), size = i == 5 ? .82f : i == 3 ? 1.16f : 1;
        if (s->seesaw && line)
            m.y += .5f * sinf((SEESAW_TICKS - s->seesaw) * PI / SEESAW_TICKS);
        smallCloud(m, face, i, size, t, s->giggle && s->who == i ? s->giggle / 50.f : p->playtime & FOUND_SEVENTH ? .25f : 0, i == 0);
        contact(DAWDLE, at.x, at.z, .5f * size, .42f * size, 90);
        stats.actors++;
    }
    { // Seesaw. Your end's the one with nobody on it
        float tip = s->seesaw ? .24f - .62f * (1 - s->seesaw / (float)SEESAW_TICKS) : .24f + .02f * sinf(t);
        V a = {6.2f - .5f, .62f - tip, 4.4f + .45f}, b = {6.9f + 1.1f, .62f + tip, 4.4f - .75f};
        limb(a, b, .13f, .13f, 4, PAINTRED);
        for (int k = 0; k < 2; k++) {
            V m = k ? b : a;
            taper(m.x, m.y + .08f, m.z, .24f, .22f, .07f, 9, PAINTGOLD);
        }
    }
    { // The swing. Mist likes this one
        const YardThing *r = yardThings + 8;
        float a = .28f * sinf(t * 1.7f), y = 2.5f - 1.9f * cosf(a), z = r->z + 1.9f * sinf(a);
        for (int k = -1; k <= 1; k += 2)
            limb((V){r->x + .42f * k, 2.5f, r->z}, (V){r->x + .36f * k, y, z}, .022f, .022f, 4, PLANKDIM);
        block(r->x, y - .03f, z, .84f, .07f, .3f, PAINTBLUE);
    }
    { // The bell, and whoever's in it
        const YardThing *r = yardThings + 3;
        bool rung = p->playtime & FOUND_SEVENTH;
        float sway = rung ? .12f * sinf(t * 1.4f) : 0;
        V top = {r->x, 5.62f, r->z};
        limb(top, (V){top.x + .3f * sway, 5.36f, top.z}, .05f, .1f, 7, PLANKDIM);
        limb((V){top.x + .3f * sway, 5.36f, top.z}, (V){top.x + sway, 4.86f, top.z}, .16f, .4f, 14, PAINTGOLD);
        limb((V){top.x + sway, 4.86f, top.z}, (V){top.x + 1.05f * sway, 4.78f, top.z}, .44f, .46f, 14, shade(PAINTGOLD, .86f));
        if (rung) { // TONK
            limb((V){top.x + sway, 4.86f, top.z}, (V){top.x + 1.5f * sway, 4.5f, top.z}, .025f, .025f, 5, 0xc3ccd8);
            ball((V){top.x + 1.55f * sway, 4.44f, top.z}, .09f, 0xd7dee8);
        } else {
            float shake = .02f * sinf(t * 23) * (sinf(t * .9f) > .3f); // It's trying so hard
            fifthStar((V){top.x + shake, 4.52f, top.z}, .3f, atan2f(eye.x - r->x, eye.z - r->z), shake * 3, 0, t);
            glowPool(DAWDLE, r->x - 1, r->z - 1, 2.4f, 110, 0xffe9a0);
        }
    }
    for (int k = 0; k < 2; k++) { // Somebody's always throwing one
        float a = t * (.5f + .13f * k) + 3 * k, rr = 6 + 3.5f * k;
        paperDart((V){rr * sinf(a), 3.2f + .5f * sinf(t * 1.3f + k), 1 + rr * cosf(a)}, a + PI / 2, .1f, .6f, PAPERY);
    }
    for (int k = 0; k < 5; k++) { // Pudding, going past
        float u = fmodf(t * .22f + k * .2f, 1);
        if (k % 2 || p->playtime & FOUND_SEVENTH)
            continue;
        V m = {-9.4f + 13 * u, 1.3f + 3.4f * u * (1 - u) * 2, 3 - 5 * u};
        taper(m.x, m.y, m.z, .16f, .1f, .13f, 8, 0x8a5a3c);
        taper(m.x, m.y + .13f, m.z, .1f, .03f, .06f, 8, CHALKY);
    }
}

// ---- The Long Hallway
void hallRoom(void) {
    const float w = HALL_WIDE, d = HALL_DEEP, high = 4.6f;
    for (int j = 0; j < 23; j++)
        for (int i = 0; i < 6; i++) {
            float x = -w + 3.f * i, z = -d + 2.f * j;
            quad((V){x, 0, z}, (V){x + 3, 0, z}, (V){x + 3, 0, z + 2}, (V){x, 0, z + 2}, (i + j) % 2 ? FLOORWAX : FLOORDIM);
        }
    for (int s = -1; s <= 1; s += 2) {
        Face wall = {w * s, 0, -(float)s, 0};
        for (int j = 0; j < 12; j++) {
            float u = -d + 1.92f + 3.83f * j;
            slab(&wall, u, 0, 0, 3.83f, 1.1f, .12f, WALLDEEP);
            slab(&wall, u, 1.1f, 0, 3.83f, high - 1.1f, .06f, j % 2 ? WALLMINT : shade(WALLMINT, .97f));
            slab(&wall, u, 1.08f, .06f, 3.83f, .1f, .12f, CHALKY);
            if (j % 3 == 1) {
                static const Glazing pane = {.stone = CHALKY, .trim = CHALKY, .lit = true, .glass = 0xbfe9fb, .frame = CHALKY};
                {
                    Face glass = {(w - .08f) * s, 0, -(float)s, 0};
                    window(&glass, u, 1.7f, .8f, 1.9f, false, &pane);
                }
            } else // Pictures. Every one is of a puddle
                slab(&wall, u, 1.75f, .1f, 1, .75f, .05f, PAPERY), slab(&wall, u - .1f, 1.88f, .16f, .55f, .34f, .04f, (Color[]){PAINTBLUE, 0x7fc4f0, 0xb9d8f4}[j % 3]);
        }
    }
    for (int j = 0; j < 12; j++) { // A ceiling, and a lamp for every other bit of it
        float z = -d + 3.84f * j;
        quad((V){-w, high, z}, (V){-w, high, z + 3.84f}, (V){w, high, z + 3.84f}, (V){w, high, z}, j % 2 ? 0xf3efe2 : 0xeae5d4);
        block(0, high - .14f, z + 1.92f, 2 * w, .22f, .26f, PLANK);
        if (j % 2) {
            limb((V){0, high, z + 1.92f}, (V){0, high - .7f, z + 1.92f}, .03f, .03f, 4, INKY);
            taper(0, high - .95f, z + 1.92f, .46f, .1f, .28f, 10, PAINTGREEN);
            int first = nv;
            ball((V){0, high - .95f, z + 1.92f}, .17f, 0xfff0b0);
            aglow(first);
            glowPool(LONG_HALLWAY, 0, z + 1.92f, 3.2f, 60, 0xffe9b0);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        Face end = {0, d * s, 0, -(float)s};
        slab(&end, 0, 0, 0, 2 * w, 1.1f, .12f, WALLDEEP);
        slab(&end, 0, 1.1f, 0, 2 * w, high - 1.1f, .06f, WALLMINT);
        lancet(&end, 0, 0, .14f, 1.1f, 2.6f, false, CHALKY);
        lancet(&end, 0, 0, .2f, .95f, 2.42f, false, s < 0 ? PAINTRED : PAINTBLUE);
    }
    for (int s = -1; s <= 1; s += 2) // Lockers, and the gold line in between
        for (int k = 0; k < 5; k++) {
            float x = s * (4.1f + .92f * k);
            block(x, 1, HALL_LINE, .86f, 2, .74f, k % 2 ? LOCKER : shade(LOCKER, 1.1f));
            for (int side = -1; side <= 1; side += 2) {
                block(x, 1.55f, HALL_LINE + .4f * side, .5f, .06f, .03f, shade(LOCKER, .7f));
                block(x, 1.4f, HALL_LINE + .4f * side, .5f, .06f, .03f, shade(LOCKER, .7f));
                block(x + .28f, .95f, HALL_LINE + .41f * side, .06f, .2f, .05f, PAINTGOLD);
            }
        }
    block(0, .03f, HALL_LINE, 7.2f, .04f, .16f, PAINTGOLD);
    for (int i = 0; i < 6; i++) { // Pegs
        float z = -16.4f + .95f * i;
        block(-w + .24f, 1.75f, z, .16f, .1f, .1f, PLANK);
        taper(-w + .4f, .95f, z, .3f, .12f, .78f, 7, blend(cloudInk[i], (Color[]){PAINTRED, PAINTBLUE, CHALKY, 0xb27adf, PAINTGREEN, PAINTGOLD}[i], .7f));
        block(-w + .2f, 2.12f, z, .06f, .3f, .34f, PAPERY);
    }
    block(-w + .75f, .28f, -14, .5f, .1f, 5.6f, PLANK);
    for (int k = 0; k < 4; k++)
        block(-w + .75f, .12f, -16.4f + 1.6f * k, .4f, .24f, .1f, PLANKDIM);
    for (int i = 0; i < HALL_DESKS; i++) {
        const YardThing *r = hallDesks + i;
        block(r->x, .82f, r->z, 1.3f, .1f, .84f, PLANK);
        block(r->x, .5f, r->z - .36f, 1.2f, .56f, .06f, PLANKDIM);
        for (int k = 0; k < 4; k++)
            block(r->x + (k % 2 ? .56f : -.56f), .39f, r->z + (k / 2 ? .34f : -.3f), .09f, .78f, .09f, PLANKDIM);
        block(r->x - .25f, .9f, r->z, .4f, .05f, .3f, PAPERY);
        taper(r->x + .34f, .87f, r->z + .1f, .09f, .09f, .16f, 8, PAINTRED);
        for (int k = 0; k < 3; k++)
            limb((V){r->x + .34f, .95f, r->z + .1f}, (V){r->x + .3f + .05f * k, 1.24f, r->z + .06f + .04f * k}, .018f, .018f, 4, (Color[]){PAINTGOLD, PAINTGREEN, PAINTBLUE}[k]);
    }
    { // The sign
        limb((V){-2.5f, 0, -1.1f}, (V){-2.5f, 1.5f, -1.1f}, .06f, .05f, 6, PLANK);
        block(-2.5f, 1.45f, -1.12f, 1.25f, .72f, .08f, PAPERY);
        block(-2.5f, 1.63f, -1.18f, 1, .1f, .03f, PAINTRED);
        for (int k = 0; k < 2; k++)
            block(-2.5f, 1.42f - .14f * k, -1.18f, .8f, .05f, .03f, INKY);
    }
    block(3.2f, .32f, 20.4f, 1.3f, .64f, .8f, PLANK); // Things that blew away
    block(3.2f, .68f, 20.4f, 1.36f, .12f, .86f, PAINTGOLD);
}
// All wind, two eyebrows and a very small pair of glasses.
static void headWind(const Enemy *e, V pos, float face, float calm, float blow, float t) {
    float w = windUp(e), puff = 1 + .35f * blow + .14f * w - (e->stun ? .28f : 0) - .12f * calm + .03f * sinf(t * 2);
    Stand q = {{pos.x, pos.y + .25f + .1f * sinf(t * 1.6f) - (e->stun ? .2f : 0), pos.z}, sinf(face), cosf(face), 1.2f, 1};
    Color c = e->flash ? 0xffffff : e->chill ? ICEBLUE : 0xc3d6ee, low = e->flash ? 0xffffff : 0x9db7dc;
    int first = nv;
    for (int k = 0; k < 7; k++) { // It goes round and round, and it's cross all the way up
        float y = .12f + .27f * k, r = (.22f + .15f * k) * puff, a = t * (calm > 0 ? 1.4f : 4.5f) - k * .7f, off = .1f * (1 - k / 7.f);
        part(&q, (V){off * sinf(a), y, off * cosf(a)}, (V){off * sinf(a), y + .2f, off * cosf(a)}, r, r * 1.12f, 14, k % 2 ? low : c);
    }
    part(&q, (V){0, 2, 0}, (V){0, 2.42f, 0}, 1.22f * puff, .75f * puff, 14, c);
    part(&q, (V){0, 2.42f, 0}, (V){.15f * sinf(t * 3), 2.8f, 0}, .75f * puff, .06f, 14, blend(c, 0xffffff, .5f));
    aglow(first);
    float at = 1.14f * puff;
    for (int s = -1; s <= 1; s += 2) {
        part(&q, (V){.34f * s, 1.98f, at - .06f}, (V){.34f * s, 1.98f, at + .04f}, .25f, .25f, 12, PAINTGOLD); // Glasses
        part(&q, (V){.34f * s, 1.98f, at + .04f}, (V){.34f * s, 1.98f, at + .08f}, .2f, .2f, 12, 0xffffff);
        if (e->stun || (calm > .5f && sinf(t * .8f) > .92f))
            part(&q, (V){.24f * s, 1.98f, at + .12f}, (V){.44f * s, 1.98f, at + .12f}, .025f, .025f, 4, INKY);
        else
            part(&q, (V){.32f * s, 1.97f, at + .08f}, (V){.32f * s, 1.97f, at + .12f}, .09f, .085f, 8, INKY);
        if (calm > .5f)
            part(&q, (V){.18f * s, 2.32f, at - .04f}, (V){.52f * s, 2.3f, at - .1f}, .05f, .035f, 5, 0x5f7199);
        else
            part(&q, (V){.14f * s, 2.2f, at + .02f}, (V){.56f * s, 2.42f - .1f * w, at - .1f}, .07f, .045f, 5, 0x5f7199);
        float lift = blow > 0 ? .5f : .12f * sinf(t * 2 + s);
        part(&q, (V){1.1f * s * puff, 1.5f, .1f}, (V){1.7f * s * puff, 1.45f + lift, .3f}, .14f, .26f, 8, low);
    }
    part(&q, (V){-.13f, 1.98f, at + .02f}, (V){.13f, 1.98f, at + .02f}, .03f, .03f, 4, PAINTGOLD);
    float mouth = calm > .5f ? .1f : .16f + .24f * blow + .08f * w;
    part(&q, (V){0, 1.45f, at - .16f}, (V){0, 1.45f, at - .02f}, mouth + .05f, mouth + .03f, 12, 0x7f92bd);
    part(&q, (V){0, 1.45f, at - .02f}, (V){0, 1.45f, at + .02f}, mouth, mouth * .92f, 12, INKY);
    for (int k = 0; k < 2; k++) // A tie. It's a school day
        part(&q, (V){0, 1.12f - .26f * k, .98f * puff - .2f * k}, (V){.05f * sinf(t * 5), .88f - .26f * k, .84f * puff - .2f * k}, k ? .1f : .06f, k ? .14f : .1f, 5, k ? PAINTRED : shade(PAINTRED, .85f));
}
void hallBody(const Enemy *e, int kind, V pos, float t) {
    float u = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, face = e->yaw;
    if (kind == PAPER_DART) {
        float w = windUp(e), y = (1.15f + .16f * sinf(e->walk * 1.5f + t * 3) + .3f * w) * (1 - u) + .08f;
        float size = 1.05f * fminf(1, 3 * (1 - u)); // Folded up small, and then somebody's pocket
        if (e->fading == 1)
            return;
        paperDart((V){pos.x, pos.y + y, pos.z}, face, .1f * sinf(t * 4 + e->walk) * (1 - u), size, e->flash ? 0xffffff : e->chill ? ICEBLUE : PAPERY);
        Stand q = {{pos.x, pos.y + y, pos.z}, sinf(face), cosf(face), size, 1};
        for (int s = -1; s <= 1; s += 2) { // Eyes on top, and a frown. It got seven out of ten
            ball(in(&q, .12f * s, .1f * size, .02f), .085f * size, 0xffffff);
            ball(in(&q, .115f * s, .115f * size, .08f), .045f * size, INKY);
            part(&q, (V){.04f * s, .16f * size, .07f}, (V){.2f * s, .22f * size, .04f}, .018f, .014f, 4, PAINTBLUE);
            for (int k = 0; k < 3; k++) // The answers
                part(&q, (V){(.12f + .03f * k) * s, (.07f + .01f * k) * size, -.14f - .1f * k}, (V){(.24f + .04f * k) * s, (.1f + .012f * k) * size, -.14f - .1f * k}, .01f, .01f, 4, PAINTBLUE);
        }
        part(&q, (V){-.02f, .06f * size, -.3f}, (V){.02f, .03f * size, -.36f}, .012f, .012f, 4, PAINTRED);
        return;
    }
    const Encounter *home = encounters + HEADWIND_FOE;
    if (u > 0) {
        u = u * u * (3 - 2 * u);
        pos.x += (home->x - pos.x) * u, pos.z += (home->z - pos.z) * u;
        face += remainderf(PI - face, 2 * PI) * u;
    }
    headWind(e, pos, face, u, e->move == BIG_SHOUT ? .8f + .2f * sinf(t * 9) : 0, t);
}
void longHallScene(const Game *g) {
    const Save *p = &g->p;
    const PlayTrip *s = &g->play;
    float t = g->poseTime * DT;
    if (windSettled(p) && !g->enemy[HEADWIND_FOE].fading) {
        const Enemy still = {.yaw = PI};
        V at = {encounters[HEADWIND_FOE].x, 0, encounters[HEADWIND_FOE].z};
        headWind(&still, at, PI, 1, 0, t);
        contact(LONG_HALLWAY, at.x, at.z, 1.2f, 1.1f, 110);
        stats.actors++;
        if (p->playtime & SAID_SORRY) { // Where it can see it
            block(1.9f, 2.2f, HALL_DEEP - .3f, 1.1f, .8f, .06f, PAPERY);
            for (int i = 0; i < SMALL_CLOUDS; i++)
                block(1.55f + .35f * (i % 3), 2.05f + .28f * (i / 3), HALL_DEEP - .36f, .2f, .12f, .04f, blend(cloudInk[i], PAINTBLUE, .4f));
        }
    }
    const Enemy *e = g->enemy + HEADWIND_FOE;
    if (s->blowing) { // You can see it coming. It's got homework in it
        int first = nv;
        for (int i = 0; i < 26; i++) {
            float u = fmodf(speck(i) + (100 - s->blowing) * .022f, 1), x = -7 + 14 * speck(i + 40), z = e->z - (e->z - HALL_LINE) * u, y = .4f + 2 * speck(i + 80);
            if (behindDesk(x, z, e->x, e->z))
                continue;
            limb((V){x, y, z}, (V){x + .06f * sinf(i), y, z - 1.1f}, .02f, .035f, 4, 0xe9f4ff);
            if (i % 5 == 0)
                block(x, y, z - 1.5f, .3f, .02f, .24f, PAPERY);
        }
        aglow(first);
        for (int i = 0; i < HALL_DESKS; i++) {
            float dx = hallDesks[i].x - e->x, dz = hallDesks[i].z - e->z, far = dist(dx, dz);
            if (far > .1f && hallDesks[i].z < e->z)
                glowPool(LONG_HALLWAY, hallDesks[i].x + 1.5f * dx / far, hallDesks[i].z + 1.5f * dz / far, 1.15f, 170, 0x9ff0b0);
        }
    }
    int first = nv;
    for (int i = 0; i < 12; i++) { // Chalk dust, in the light from the windows
        float u = fmodf(speck(i) + t * .05f, 1);
        ball((V){-6 + 12 * speck(i + 20) + .3f * sinf(t + i), 3 * u + .3f, p->z - 5 + 14 * speck(i + 50)}, .018f, CHALKY);
    }
    aglow(first);
}
bool playCamera(const Game *g) {
    if (g->page != TALK || potFlying(g) || (g->p.area != DAWDLE && g->p.area != LONG_HALLWAY))
        return false;
    static const struct {
        int site;
        float x, z, high;
    } close[] = {{THIMBLE, -3.6f, 7, 1.55f}, {GRUB, -9.7f, 3.8f, 1.55f}, {POCKETS, 9, -2.7f, 1.55f}, {WIND_FRIEND, 0, 12.4f, 2.5f}};
    float x0 = 0, z0 = 0, high = 0, r = 2.1f;
    if (g->dialog >= SMALL_CLOUD && g->dialog < SMALL_CLOUD + SMALL_CLOUDS) {
        Point at = smallCloudAt(g, g->dialog - SMALL_CLOUD);
        x0 = at.x, z0 = at.z, high = 1.05f, r = 1.9f;
    }
    for (int k = 0; k < COUNT(close); k++)
        if (g->dialog == close[k].site)
            x0 = close[k].x, z0 = close[k].z, high = close[k].high, r = close[k].site == WIND_FRIEND ? 5 : 2.1f;
    if (high == 0)
        return false;
    float viewing = atan2f(x0 - g->p.x, z0 - g->p.z);
    for (int i = 0; i < 6; i++) {
        float a = viewing + (i % 2 ? -1 : 1) * (.5f + .3f * (i / 2)), x = x0 - r * sinf(a), z = z0 - r * cosf(a);
        if ((g->p.area == DAWDLE ? dawdleSolid : hallSolid)(x, z, .25f, 1) && i < 5)
            continue;
        eye = (V){x, high, z};
        yaw = a;
        pitch = high < 1.2f ? .42f : .28f; // Small ones sit further up, clear of what they're saying
        return true;
    }
    return false;
}
