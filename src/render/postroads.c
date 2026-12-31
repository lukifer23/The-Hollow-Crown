#if defined(__APPLE__)
#include "DFInterior.h"
#endif
#include "callroom.h"
#include "dungeon.h"
#include "expression.h"
#include "interface.h"
#include "joinery.h"
#include "rig.h"
#include "thicket.h"

// The Sorting Office, and a road that's only there as far as the light goes.
// The rules are in src/game/postroads.c.
enum {
    PLASTER = 0xf1dfba, PLASTERDIM = 0xdcc598, WAINSCOT = 0x8a5a3c, TIMBER = 0x6b4430, TIMBERLIT = 0xb07a4c, BOARDS = 0xc08e5c, BOARDSDIM = 0xad7c4e, POSTBLUE = 0x3f6fa8, BRASSLIT = 0xf0b84a, PAPERY = 0xfbf3dc, WAXRED = 0xd9443a, WAXBLUE = 0x3f86d8, WAXGOLD = 0xf0b030,
    SHELLY = 0xe08a5a, SHELLIT = 0xf6b87c, SNAILY = 0xf2d9a8, INKDARK = 0x241f38, FLAGGY = 0xb9b3c9, SLABLIT = 0xd3cddd, SLABDIM = 0x8d86a6, IRONY = 0x4f5a74, MOTHY = 0xf4e6c4, MOTHDIM = 0xd9c69a, CLOUDY = 0x8f8fc0, CLOUDLIT = 0xc3b6dc
};
static const Color waxes[POST_COLORS] = {WAXRED, WAXBLUE, WAXGOLD};
static const int stamps[OLD_LETTERS] = {I_SPARK, I_LEAF, I_TEA, I_BELL, I_LAMP, I_PAW};

static float speck(int i) {
    const float v = sinf(i * 41.17f + 3.3f) * 43758.547f;
    return v - floorf(v);
}
static V toward(V a, V b, float t) {
    return (V){a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}
static void both(V a, V b, V c, V d, Color col) { // Seen from either side
    quad(a, b, c, d, col);
    quad(d, c, b, a, col);
}

// ---- The office
void officeRoom(void) {
    const float w = OFFICE_WIDE, d = OFFICE_DEEP, high = 3.3f;
    for (int i = 0; i < 12; i++) { // Boards
        const float x = -w + i * w / 6;
        quad((V){x, 0, -d}, (V){x + w / 6, 0, -d}, (V){x + w / 6, 0, d}, (V){x, 0, d}, shade(i % 2 ? BOARDS : BOARDSDIM, .94f + .12f * speck(i)));
    }
    for (int k = 0; k < 4; k++) { // Four walls, seen from the inside
        const float a = k * PI / 2, s = sinf(a), c = cosf(a);
#define WALL(u, y, in) ((V){s * (w - (in)) + c * (u), y, c * (d - (in)) - s * (u)})
        quad(WALL(-w, 0, 0), WALL(w, 0, 0), WALL(w, high, 0), WALL(-w, high, 0), k % 2 ? PLASTER : PLASTERDIM);
        quad(WALL(-w, 0, .04f), WALL(w, 0, .04f), WALL(w, .95f, .04f), WALL(-w, .95f, .04f), WAINSCOT);
        quad(WALL(-w, .95f, .08f), WALL(w, .95f, .08f), WALL(w, 1.05f, .08f), WALL(-w, 1.05f, .08f), TIMBERLIT);
#undef WALL
    }
    for (int k = 0; k < 4; k++) {
        const float x = k & 1 ? w : -w, z = k & 2 ? d : -d;
        box3(x * .975f, 0, z * .975f, .17f, high, .17f, TIMBER);
    }
    for (int i = 0; i < 16; i++) { // Boards overhead, and somebody has pasted old envelopes over the draughts
        const float z = -d + (i + .5f) * d / 8;
        box3(0, high, z, w, .06f, d / 16 - .012f, shade(TIMBERLIT, .62f + .1f * speck(i + 40)));
    }
    box3(0, high + .07f, 0, w, .04f, d, TIMBER);
    for (int i = 0; i < 9; i++) {
        const float x = -4.8f + 1.2f * i, z = -4.4f + 8.4f * speck(i + 70), turn = .8f * speck(i + 80) - .4f, c = .3f * cosf(turn), s = .3f * sinf(turn);
        quad((V){x - c - .6f * s, high - .004f, z - s + .6f * c}, (V){x + c - .6f * s, high - .004f, z + s + .6f * c}, (V){x + c + .6f * s, high - .004f, z + s - .6f * c}, (V){x - c + .6f * s, high - .004f, z - s - .6f * c}, i % 3 ? PLASTERDIM : 0xc9b2d0);
        ball((V){x, high - .01f, z}, .05f, waxes[i % POST_COLORS]);
    }
    for (int i = -1; i <= 1; i++)
        box3(3.6f * i, high - .24f, 0, .13f, .24f, d, TIMBER);
    doorway2(w, d, SORTING_ROOM);
    // The front door, and a mat
    box3(0, 0, -d + .07f, .75f, 1.95f, .07f, TIMBER);
    box3(0, 0, -d + .13f, .6f, 1.8f, .07f, POSTBLUE);
    ball((V){.42f, .9f, -d + .25f}, .07f, BRASSLIT);
    box3(0, .006f, -d + 1, .9f, .02f, .45f, 0x9a4a4a);
    // The round door, with a rim of brass studs
    limb((V){0, 1.35f, d + .02f}, (V){0, 1.35f, d - .12f}, 1.38f, 1.38f, 22, TIMBER);
    limb((V){0, 1.35f, d - .06f}, (V){0, 1.35f, d - .18f}, 1.18f, 1.18f, 22, POSTBLUE);
    for (int i = 0; i < 12; i++)
        ball((V){1.28f * sinf(i * PI / 6), 1.35f + 1.28f * cosf(i * PI / 6), d - .15f}, .05f, BRASSLIT);
    ball((V){.75f, 1.3f, d - .26f}, .1f, BRASSLIT);
    // The counter
    box3(-2.6f, 0, .75f, 1.5f, .92f, .4f, TIMBERLIT);
    box3(-2.6f, .92f, .75f, 1.62f, .08f, .5f, TIMBER);
    for (int i = -1; i <= 1; i++)
        box3(-2.6f + .95f * i, .14f, .34f, .4f, .62f, .012f, WAINSCOT);
    // The sorting table, and a lamp to do it by
    table(2.7f, .75f, 1.2f, .6f, .84f, TIMBERLIT);
    // A round one, for a map
    taper(-3, 0, 3.9f, .22f, .16f, .74f, 9, TIMBER);
    taper(-3, .74f, 3.9f, .98f, 1, .09f, 20, TIMBERLIT);
    // The pigeonholes
    box3(5.6f, .72f, 2.4f, .3f, 1.9f, 1.35f, TIMBER);
    for (int i = 0; i < OLD_LETTERS; i++) {
        const float z = 1.56f + .84f * (i % 3), y = 1.72f - .82f * (i / 3);
        box3(5.29f, y, z, .02f, .66f, .36f, INKDARK);
        box3(5.27f, y - .055f, z, .035f, .055f, .38f, BRASSLIT);
    }
    // Sacks, a set of scales and somewhere to boil a kettle
    for (int i = 0; i < 3; i++) {
        const float x = 4.9f - .75f * i, z = -5.1f + .12f * i;
        ball((V){x, .36f, z}, .42f, i % 2 ? 0xcdb283 : 0xbfa272);
        taper(x, .62f, z, .2f, .27f, .22f, 8, 0xcdb283);
    }
    taper(-4.9f, 0, -4.7f, .5f, .46f, .8f, 12, IRONY);
    limb((V){-4.9f, .8f, -5}, (V){-4.9f, high, -5.2f}, .12f, .12f, 8, IRONY);
    box3(-4.9f, .24f, -4.21f, .2f, .26f, .03f, 0xff9a3c);
#if defined(__APPLE__)
    dfInteriorFixture(-4.9f,.38f,-4.11f,3.78f,0xff9a3c,1.03f,.42f);
#endif
    // Everywhere the post ever went, in frames
    for (int i = 0; i < 4; i++) {
        const float x = -4.4f + 1.5f * i + (i > 1 ? 1.6f : 0);
        box3(x, 1.62f, d - .06f, .4f, .62f, .05f, BRASSLIT);
        box3(x, 1.68f, d - .12f, .34f, .5f, .02f, i % 2 ? 0x9ccbe0 : 0xf4c98a);
        taper(x, 1.7f, d - .16f, .22f, .02f, .3f, 4, i % 2 ? 0x5f8fae : 0x8aa85c);
    }
}
static void snail(V m, float t, bool talking) { // I do the fast ones
    const float creep = .02f * sinf(t * 1.1f), nod = talking ? .025f * sinf(t * 9) : 0;
    ball((V){m.x - .24f, m.y + .05f, m.z}, .05f, SNAILY);
    limb((V){m.x - .24f, m.y + .05f, m.z}, (V){m.x + .17f + creep, m.y + .06f, m.z}, .05f, .07f, 9, SNAILY);
    limb((V){m.x + .15f + creep, m.y + .06f, m.z}, (V){m.x + .24f + creep, m.y + .24f + nod, m.z}, .065f, .07f, 9, SNAILY);
    ball((V){m.x + .25f + creep, m.y + .27f + nod, m.z}, .082f, SNAILY);
    for (int k = 0; k < 5; k++) { // The shell goes round, and then it stops
        const float r = .19f - .036f * k;
        for (int s = -1; s <= 1; s += 2) // Outward, each way, or there'd be a side you could see into
            limb((V){m.x - .05f, m.y + .23f, m.z}, (V){m.x - .05f, m.y + .23f, m.z + (.1f + .012f * k) * s}, r, r, 16, k % 2 ? SHELLIT : SHELLY);
    }
    for (int s = -1; s <= 1; s += 2) {
        const V eye_ = {m.x + .31f + creep, m.y + .45f + nod + .008f * sinf(t * 2 + s), m.z + .07f * s};
        limb((V){m.x + .27f + creep, m.y + .31f + nod, m.z + .035f * s}, eye_, .014f, .012f, 5, SNAILY);
        ball(eye_, .036f, 0xffffff);
        ball((V){eye_.x + .024f, eye_.y, eye_.z - .012f}, .018f, INKDARK);
    }
    limb((V){m.x + .325f + creep, m.y + .235f + nod, m.z - .03f}, (V){m.x + .325f + creep, m.y + .235f + nod, m.z + .03f}, .008f, .008f, 4, 0xa86a4a);
    taper(m.x + .23f + creep, m.y + .335f + nod, m.z, .1f, .085f, .06f, 11, POSTBLUE); // The hat they went back for
    box3(m.x + .32f + creep, m.y + .335f + nod, m.z, .05f, .012f, .07f, INKDARK);
    ball((V){m.x + .315f + creep, m.y + .37f + nod, m.z}, .02f, BRASSLIT);
}
static void envelope(V m, float lean, int i, float size) {
    const float w = .2f * size, h = .13f * size, s = .1f * sinf(lean);
    box3(m.x + s, m.y, m.z, w, .014f, h, PAPERY);
    ball((V){m.x + s, m.y + .016f, m.z}, .035f * size, waxes[oldLetters[i].wax]);
}
void officeScene(const Game *g) {
    const Save *p = &g->p;
    const float t = g->poseTime * DT;
    const unsigned k = p->post;
    snail((V){-2.55f, 1, .7f}, t, g->page == TALK && g->dialog == EXPRESS);
    // The kettle. It's item one on the list
    taper(-4.9f, .8f, -4.7f, .2f, .17f, .22f, 11, 0xd9a05a);
    ball((V){-4.9f, 1.05f, -4.7f}, .05f, TIMBER);
    limb((V){-4.74f, .9f, -4.7f}, (V){-4.55f, 1.05f, -4.7f}, .035f, .025f, 6, 0xd9a05a);
    for (int i = 0; i < 4; i++) {
        const float u = fmodf(t * .3f + i * .25f, 1);
        ball((V){-4.5f + .1f * sinf(5 * u + i), 1.1f + .8f * u, -4.7f}, .02f + .07f * u * (1 - u) * 3, 0xf4f0f8);
    }
    for (int i = 0; i < OLD_LETTERS; i++) {
        if (!(k & SORTED_POST))
            envelope((V){2.1f + .24f * i, .86f + .004f * i, .72f + .1f * (i % 2)}, i * 1.7f, i, 1);
        else if (!(k & (unsigned)LETTER_GIVEN << i))
            for (int n = 0; n < OLD_LETTERS; n++)
                if (holeOrder[n] == i) { // Standing up in its own hole
                    const float z = 1.56f + .84f * (n % 3), y = 1.72f - .82f * (n / 3);
                    box3(5.24f, y + .02f, z, .015f, .3f, .22f, PAPERY);
                    ball((V){5.22f, y + .17f, z}, .045f, waxes[oldLetters[i].wax]);
                }
    }
    // Express puts a copy beside the original. A bright seal for
    // an escort, two blue folds for the lamps on the relay.
    for (int i = 0; i < mailCount(p); ++i) {
        for (int n = 0; n < OLD_LETTERS; ++n) {
            if (holeOrder[n] != mailLegs[i].letter)
                continue;
            const float z = 1.56f + .84f*(n%3), y = 1.72f - .82f*(n/3);
            box3(5.24f,y+.02f,z,.015f,.316f,.238f,PAPERY);
            ball((V){5.21f,y+.18f,z},.045f,p->night & (MAIL_ESCORT<<i) ? BRASSLIT : 0xb33c36);
            if (!(p->night & (MAIL_FLOWN<<i)))
                for (int j = -1; j <= 1; j+=2)
                    limb((V){5.214f,y+.16f,z+j*.053f},(V){5.214f,y+.066f,z+j*.21f},
                         .016f,.014f,4,0x458f9e);
        }
    }
    // Six dents, and what goes in them
    const float show = k & MAP_JOINED ? 1 - g->post.joining / 240.f : 0;
    const int first = nv;
    for (int i = 0; i < OLD_LETTERS; i++) {
        static const Color kept[OLD_LETTERS] = {0x7fc4ec, 0xd9543f, 0xd9dde8, 0xc9ecf6, 0x2f2b38, 0xf0b84a};
        const float a = i * PI / 3 + .3f, x = -3 + .72f * sinf(a), z = 3.9f + .72f * cosf(a);
        taper(x, .832f, z, .13f, .13f, .006f, 11, WAINSCOT);
        if (k & (unsigned)LETTER_GIVEN << i && k & MAP_JOINED)
            taper(x, .84f, z, .1f, .05f, .05f, 9, kept[i]);
        if (show > 0)
            limb((V){x, .85f, z}, (V){x + (-3 - x) * show, .85f, z + (3.9f - z) * show}, .014f, .014f, 4, BRASSLIT);
    }
    if (show >= 1)
        ball((V){-3, .88f, 3.9f}, .055f + .008f * sinf(t * 2.4f), 0xffc86a);
    aglow(first);
    glowPool(SORTING_ROOM, -4.9f, -3.9f, 1.9f, 90, 0xff9a4a);
    glowPool(SORTING_ROOM, 2.7f, .75f, 2.4f, 70, 0xffd890);
    stats.actors++;
}

// ---- The road
static void cobbles(float z0, float z1, float up) { // One lamp's worth
    const int rows = (int)ceilf((z1 - z0) / .9f);
    for (int j = 0; j < rows; j++) {
        const float a = z0 + (z1 - z0) * j / rows, b = z0 + (z1 - z0) * (j + 1) / rows, p = roadMiddle(a), q = roadMiddle(b);
        for (int i = 0; i < 4; i++) {
            const float u = -2.4f + 1.2f * i, v = u + 1.2f;
            quad((V){p + u, up, a}, (V){p + v, up, a}, (V){q + v, up, b}, (V){q + u, up, b}, shade((i + j) % 2 ? FLAGGY : SLABLIT, .93f + .13f * speck(i + 7 * j + (int)(z0 * 3))));
        }
        for (int s = -1; s <= 1; s += 2) { // A curb, and how thick it is
            const float u = 2.4f * s;
            both((V){p + u, up + .12f, a}, (V){q + u, up + .12f, b}, (V){q + u, up - .7f, b}, (V){p + u, up - .7f, a}, SLABDIM);
            quad((V){p + u - .14f, up + .12f, a}, (V){p + u + .14f, up + .12f, a}, (V){q + u + .14f, up + .12f, b}, (V){q + u - .14f, up + .12f, b}, SLABLIT);
        }
    }
}
static void cloudSea(void) {
    for (int k = 0; k < 90; k++) {
        const float a = k * 2.39996f, r = 9 + 62 * sqrtf(speck(k)), x = r * sinf(a), z = 1.3f * r * cosf(a), s = 2.6f + 3.4f * speck(k + 100);
        taper(x, -8.4f - 2 * speck(k + 30), z, s, .35f * s, 1.7f, 9, k % 3 ? CLOUDY : CLOUDLIT);
    }
    for (int k = 0; k < 30; k++) { // And hills, a long way off
        const float a = k * 2 * PI / 30, r = 74, high = 3 + 6 * speck(k + 200);
        taper(r * sinf(a), -10, r * cosf(a), 10, .4f, 10 + high, 5, k % 2 ? 0x4a4a7e : 0x565690);
    }
}
void oldRoadGround(void) {
    cloudSea();
    // The door you came by is in the end of a wall, and there's nothing behind it
    box3(0, -.7f, -34.4f, 2.6f, 4.2f, .4f, PLASTERDIM);
    taper(0, 3.5f, -34.4f, 3.4f, .2f, 1.3f, 4, POSTBLUE);
    limb((V){0, 1.35f, -34}, (V){0, 1.35f, -33.86f}, 1.38f, 1.38f, 22, TIMBER);
    limb((V){0, 1.35f, -33.9f}, (V){0, 1.35f, -33.8f}, 1.18f, 1.18f, 22, 0xffc97a);
    for (int i = 0; i < 12; i++)
        ball((V){1.28f * sinf(i * PI / 6), 1.35f + 1.28f * cosf(i * PI / 6), -33.84f}, .05f, BRASSLIT);
}
static void roadLamp(int i, bool lit, float t) {
    const float x = postLamps[i].x + 1.9f, z = postLamps[i].z;
    limb((V){x, 0, z}, (V){x, 1.95f, z}, .08f, .06f, 6, IRONY);
    taper(x, 0, z, .22f, .14f, .16f, 8, IRONY);
    taper(x, 1.93f, z, .12f, .26f, .08f, 8, IRONY);
    for (int c = 0; c < 4; c++) {
        const float a = PI / 4 + c * PI / 2;
        limb((V){x + .22f * sinf(a), 2, z + .22f * cosf(a)}, (V){x + .2f * sinf(a), 2.55f, z + .2f * cosf(a)}, .02f, .02f, 4, IRONY);
    }
    taper(x, 2.55f, z, .32f, .05f, .24f, 8, POSTBLUE);
    if (!lit) {
        limb((V){x, 2.02f, z}, (V){x, 2.2f, z}, .05f, .045f, 6, PAPERY);
        return;
    }
    const int first = nv;
    ball((V){x, 2.22f, z}, .13f, 0xffe08a);
    limb((V){x, 2.24f, z}, (V){x + .02f * sinf(t * 13 + i), 2.54f, z}, .1f, .01f, 6, 0xffb23c);
    aglow(first);
    glowPool(OLD_ROAD, x - .9f, z, 3.1f, 120, 0xffd27a);
}
static void crinkle(V m, float t, float flap) { // It ate the corners off, and it feels dreadful
    const float beat = flap > 0 ? .9f * sinf(t * 24) : .2f + .12f * sinf(t * 1.6f);
    limb((V){m.x, m.y, m.z - .14f}, (V){m.x, m.y + .02f, m.z + .14f}, .05f, .06f, 7, MOTHDIM);
    ball((V){m.x, m.y + .04f, m.z - .19f}, .065f, MOTHY);
    for (int s = -1; s <= 1; s += 2) {
        const V tip = {m.x + .42f * s * cosf(beat), m.y + .42f * sinf(beat), m.z - .2f}, low = {m.x + .34f * s * cosf(beat), m.y + .34f * sinf(beat), m.z + .24f};
        both((V){m.x, m.y + .03f, m.z - .12f}, tip, low, (V){m.x, m.y + .03f, m.z + .12f}, MOTHY);
        both(toward((V){m.x, m.y + .03f, m.z}, tip, .45f), toward((V){m.x, m.y + .03f, m.z}, tip, .72f), toward((V){m.x, m.y + .03f, m.z}, low, .72f), toward((V){m.x, m.y + .03f, m.z}, low, .45f), WAXRED); // It's got a stamp on
        limb((V){m.x + .02f * s, m.y + .09f, m.z - .22f}, (V){m.x + .1f * s, m.y + .2f, m.z - .32f}, .008f, .006f, 3, TIMBER);
        ball((V){m.x + .035f * s, m.y + .06f, m.z - .245f}, .018f, INKDARK);
    }
}
void oldRoadScene(const Game *g) {
    const Save *p = &g->p;
    const float t = g->poseTime * DT;
    const int lit = postLit(p);
    cobbles(-34, lit == POST_LAMPS ? 33.4f : postLamps[lit].z + 1.9f, 0);
    if (lit < POST_LAMPS) // A few bits that haven't made up their minds
        for (int i = 0; i < 7; i++) {
            const float z = postLamps[lit].z + 2.6f + 1.1f * i, x = roadMiddle(z) + 1.8f * sinf(i * 2.4f), s = .34f - .035f * i;
            box3(x, -.25f - .1f * i + .12f * sinf(t + i), z, s, .1f, s, SLABDIM);
        }
    for (int i = 0; i <= lit && i < POST_LAMPS; i++) {
        roadLamp(i, i < lit, t);
        if (i == lit && crinkled[i] && !(g->post.shooed & 1u << i))
            crinkle((V){postLamps[i].x + 1.9f, 2.86f, postLamps[i].z}, t, 0);
    }
    if (g->post.shoo && lit < POST_LAMPS) {
        const float u = 1 - g->post.shoo / 90.f;
        crinkle((V){postLamps[lit].x + 1.9f + 5 * u, 2.86f + 2.4f * u + .3f * sinf(9 * u), postLamps[lit].z + 3 * u}, t, 1);
    }
    if (p->post & LAMP_ANSWERED) { // A whole row of them, a long way off
        const int first = nv, on = g->post.answer ? 1 + (420 - g->post.answer) / 32 : 13;
        for (int i = 0; i < on && i < 13; i++) {
            const float x = -12.6f + 2.1f * i, y = 3.1f + 1.5f * sinf(i * .5f), new = g->post.answer && i == on - 1 ? 1.5f : 1; // Each one's a bit pleased with itself
            const float r = (.46f + .05f * sinf(t * 3 + i)) * new;
            ball((V){x, y, 58}, r, i % 3 ? 0xffc95e : 0xffa94a);
            ball((V){x, y + .1f * r, 58 - .8f * r}, .62f * r, 0xfff3c4);
        }
        aglow(first);
    }
    if (mailCount(p) == MAIL_STOPS) {
        // Beside the last lamp, away from the walking line.
        float x = .54f, z = 34.13f;
        box3(x,-.51f,z-.3f,.82f,.51f,.72f,SLABDIM);
        taper(x,0,z,.46f,.27f,.88f,7,TIMBER);
        box3(x,.88f,z,.57f,.086f,.38f,TIMBER);
        for (int j = -1; j <= 1; j+=2) {
            box3(x+j*.245f,.966f,z,.243f,.071f,.326f,PAPERY);
            for (int i = 0; i < 5; ++i)
                box3(x+j*.245f,1.037f,z+.224f-.082f*i,.17f,.006f,.01f,TIMBER);
        }
        if (p->night & MAIL_WROTE)
            box3(x+.245f,1.037f,z-.206f,.15f,.006f,.012f,0x127467);
        glowPool(OLD_ROAD,x,z,1.45f,84,0xffce89);
    }
    hillCinder(g, t);
    warmFerry(g);
}

// ---- Wax and stamp
void sortPanel(const Game *g) {
    const PostTrip *s = &g->post;
    const int i = s->letter < OLD_LETTERS ? s->letter : OLD_LETTERS - 1;
    panel(16, 12, 440, 54);
    label(32, 22, 1, GOLD, "Six letters, slightly late");
    label(-540, 28, 0, MUTED, "%d of %d", s->letter + 1, OLD_LETTERS);
    for (int n = 0; n < OLD_LETTERS; n++) {
        const int x = 24 + 100 * n, own = holeOrder[n];
        const bool here = n == s->hole;
        panel(x, 86, 92, 132);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            static const char *const motifs[OLD_LETTERS]={"spark","leaf","tea","bell","lamp","paw"};
            static const char *const colors[POST_COLORS]={"red","blue","gold"};
            char name[96];
            snprintf(name,sizeof name,"%s wax, %s%s%s",colors[oldLetters[own].wax],motifs[own],
                     s->sorted>>own&1 ? ", delivered":"",here?", selected":"");
            touchCell(x,86,92,132,TOUCH_HOLE,n,0);
            touchName(name);
        }
#endif
        if (here)
            rect(x + 4, 90, 84, 124, 0x3f5f90, 255);
        rect(x + 14, 100, 64, 12, waxes[oldLetters[own].wax], 255);
        icon(x + 22, 124, 48, stamps[own], here ? GOLD : CREAM);
        if (s->sorted >> own & 1)
            rect(x + 18, 186, 56, 18, PAPERY, 255);
    }
    const int dx = s->back ? (int)(7 * sinf(s->back * .9f)) : 0;
    rect(196 + dx, 238, 248, 124, 0x2a2440, 255);
    rect(200 + dx, 242, 240, 116, PAPERY, 255);
    rect(214 + dx, 320, 92, 22, waxes[oldLetters[i].wax], 255);
    icon(366 + dx, 254, 56, stamps[i], 0x5a4030);
    for (int k = 0; k < 3; k++)
        rect(214 + dx, 262 + 14 * k, 120 - 26 * k, 4, 0xb9a888, 255);
    if (TOUCH_UI) {
        touchBox(16,368,608,42,9,INK,239);
        label(-320,377,0,GOLD,"%s",oldLetters[i].to);
        touchBox(16,416,332,60,9,INK,239);
        drawText(-182,434,0,CREAM,s->back ? "Try a different pigeonhole." : "Match the wax and stamp.",314);
        touchButton(354,416,144,60,"Post it",A);
        touchButton(504,416,120,60,"Later",B);
        return;
    }
    panel(16, 380, 608, 88);
    label(-320, 392, 0, GOLD, "%s", oldLetters[i].to);
    label(-320, 418, 0, CREAM, "%s", s->back ? "Pop! Out it comes again. That one isn't it." : "Which pigeonhole? Match the color AND the picture.");
    label(-320, 446, 0, MUTED, "Left / Right   Look       A   Post it       B   Later");
}

bool postCamera(const Game *g) {
    static const struct {
        short site;
        V from, at;
        float up; // How far above the words it sits
    } shots[] = {{EXPRESS, {-1.55f, 1.55f, -.5f}, {-2.5f, 1.12f, .7f}, .13f}, {ROUND_MAP, {-1.45f, 2.05f, 2.1f}, {-3, .85f, 3.9f}, .14f}, {ROAD_END, {1.5f, 2.3f, 29.4f}, {0, 2.3f, 60}, .1f}};
    for (int i = 0; i < COUNT(shots); i++)
        if (g->page == TALK && g->dialog == shots[i].site) {
            const V a = shots[i].from, b = shots[i].at;
            eye = a;
            yaw = atan2f(b.x - a.x, b.z - a.z);
            pitch = atan2f(a.y - b.y, dist(b.x - a.x, b.z - a.z)) + shots[i].up;
            return true;
        }
    return false;
}
