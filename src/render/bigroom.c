#include "shoal.h"
#include <stdlib.h>
#include "petlook.h"
#include "joinery.h"

// Two new places at home. The big room is a cat's idea of a room at one end
// and a bird's idea at the other. The yard belongs to Sasha.
void macawPortrait(void);
void dogName(float x, float y, float z);
void yardDog(const Game *g);
enum { PLASTER = 0xf3e2c2, SAGEGREEN = 0x7fa990, CREAMTRIM = 0xfff4dc, BIRDBLUE = 0x3f8fd0, FLAMEY = 0xe8955a, PLUMRED = 0xb8505a, PERCHWOOD = 0xb98a5e, ROPE = 0xe2c48e, LEAFY = 0x5fa85a, LEAFYLIT = 0x86c86a };
static const Color toys[] = {0xe0705a, 0xffd25a, 0x5fb4e0, 0x8fce78, 0xd99cf0, 0xffa65a};

static void leafFan(V at, int n, float r, float rise, Color a, Color b) {
    for (int i = 0; i < n; i++) {
        float u = i * 2.4f, l = r * (.75f + .25f * (i % 3) / 2);
        V mid = {at.x + .55f * l * sinf(u), at.y + rise * (.7f + .3f * (i % 2)), at.z + .55f * l * cosf(u)}, tip = {at.x + l * sinf(u), at.y + rise * .35f, at.z + l * cosf(u)};
        limb(at, mid, .025f, .1f * r, 4, i % 2 ? a : b);
        limb(mid, tip, .1f * r, .008f, 4, i % 2 ? a : b);
    }
}
static void paw(const Face *f, float u, float y, float s, Color c) {
    V m = upon(f, u, y, .13f), out = upon(f, u, y, .15f);
    limb(m, out, .1f * s, .1f * s, 9, c);
    for (int i = 0; i < 4; i++) {
        float a = -.75f + .5f * i;
        limb(upon(f, u + .17f * s * sinf(a), y + .16f * s * cosf(a), .13f), upon(f, u + .17f * s * sinf(a), y + .16f * s * cosf(a), .15f), .045f * s, .045f * s, 6, c);
    }
}
static void oval(const Face *f, float u, float y, float w, float h, Color frame, Color back) { // A portrait to go in
    for (int i = 0; i < 16; i++) {
        float a = i * PI / 8, b = a + PI / 8;
        limb(upon(f, u + w * sinf(a), y + h * cosf(a), .14f), upon(f, u + w * sinf(b), y + h * cosf(b), .14f), .06f, .06f, 5, frame);
        tri(upon(f, u, y, .12f), upon(f, u + w * sinf(b), y + h * cosf(b), .12f), upon(f, u + w * sinf(a), y + h * cosf(a), .12f), back);
        tri(upon(f, u, y, .12f), upon(f, u + w * sinf(a), y + h * cosf(a), .12f), upon(f, u + w * sinf(b), y + h * cosf(b), .12f), back);
    }
}
static void wayThrough(const Face *f, float u, Color wood) { // The same door as everybody's, but wherever you like
    doorway(f, u, .8f, 2.1f, CREAMTRIM, wood, BRASSY);
}
static void perchTree(float x, float z) {
    // A real branch in a real pot, with everything a macaw could want hung from it
    taper(x, 0, z, .52f, .62f, .36f, 12, BIRDBLUE);
    taper(x, .36f, z, .66f, .66f, .07f, 12, 0xffd25a);
    taper(x, .42f, z, .58f, .5f, .03f, 12, 0x6a4a38);
    V fork = {x + .04f, 1.25f, z - .02f}, top = {x + .1f, 2.35f, z - .15f};
    limb((V){x, .4f, z}, fork, .15f, .12f, 8, PERCHWOOD);
    limb(fork, top, .12f, .06f, 7, 0xc99a6c);
    // Each of these ends where somebody sits
    limb(fork, (V){-2.4f, 1.36f, 2.65f}, .09f, .055f, 7, PERCHWOOD);
    limb((V){x + .07f, 1.55f, z - .06f}, (V){-4.95f, 1.56f, 2.42f}, .085f, .05f, 7, 0xc99a6c);
    limb((V){x + .09f, 1.95f, z - .1f}, (V){x + .85f, 2.5f, z + .3f}, .06f, .035f, 6, PERCHWOOD);
    const V tips[] = {{x + .88f, 2.5f, z + .32f}, top, {-5, 1.62f, 2.38f}};
    for (int i = 0; i < 3; i++)
        leafFan(tips[i], 6, .36f, .22f, LEAFY, LEAFYLIT);
    // Bells, blocks and a bit of rope to pull about
    V hook = {-2.05f, 1.33f, 2.6f};
    limb((V){-2.42f, 1.36f, 2.65f}, hook, .035f, .03f, 5, PERCHWOOD);
    limb(hook, (V){hook.x, .62f, hook.z}, .018f, .018f, 4, ROPE);
    for (int i = 0; i < 4; i++)
        box3(hook.x, .68f + .14f * i, hook.z, .055f + .012f * (i % 2), .11f, .055f, toys[i]);
    taper(hook.x, .55f, hook.z, .075f, .03f, .09f, 8, BRASSY);
    for (int k = 0; k < 2; k++) { // Water and seed, one each side
        float px = x + (k ? .56f : -.5f), pz = z - .5f + .2f * k;
        limb((V){x, 1 + .1f * k, z}, (V){px, .98f, pz}, .035f, .03f, 5, BRASSY);
        taper(px, .96f, pz, .1f, .16f, .1f, 9, k ? 0xc8d6dc : 0xe0705a);
        taper(px, 1.05f, pz, .14f, .14f, .012f, 9, k ? 0x8fd4ee : 0xd8a85e);
    }
}
void showOff(const Game *g); // Ribbons and cups
static void shelfOfBooks(const Face *f, float u, float half, float y, int seed) {
    float at = -half + .08f;
    for (int i = 0; at < half - .16f; i++) {
        int r = abs((i * 7 + seed * 5) % 11);
        float w = .05f + .012f * (r % 4), h = .3f + .035f * (r % 5);
        if (r == 3) { // Something round instead
            V m = upon(f, u + at + .1f, y, .2f);
            taper(m.x, m.y, m.z, .07f, .1f, .16f, 7, toys[(i + seed) % 6]);
            at += .24f;
            continue;
        }
        slab(f, u + at + w, y, .07f, w, h, .18f, shade(toys[(r + seed) % 6], r % 2 ? .82f : .95f));
        at += 2 * w + .008f;
    }
}
// A copper range, and all that goes with one. The fire next door does the work.
static void copperRange(void) {
    const float x = -7.4f, z = 1.9f;
    static const Color spice[] = {0xe0705a, 0xf0cf6a, 0x7fae62, 0x6cb0d6, 0xc98ad0, 0xf09a4a};
    box3(x, 0, z, .52f, .1f, .92f, 0x5a4a52);
    box3(x, .1f, z, .55f, .78f, .95f, 0x35586a);
    box3(x, .88f, z, .6f, .07f, 1, 0xd9a55e);
    box3(x - .5f, .95f, z, .08f, .42f, .95f, 0xe9dcc4); // Tiles behind
    for (int i = 0; i < 5; i++)
        box3(x - .415f, 1.03f + .16f * (i % 2), z - .76f + .38f * i, .012f, .055f, .11f, i % 2 ? 0x6cb0d6 : 0xd9705a);
    for (int k = -1; k <= 1; k += 2) { // Two doors, two brass rails, one warm window
        box3(x + .555f, .2f, z + .47f * k, .02f, .56f, .4f, 0x4a7688);
        limb((V){x + .63f, .7f, z + .47f * k - .3f}, (V){x + .63f, .7f, z + .47f * k + .3f}, .022f, .022f, 6, BRASSY);
    }
    box3(x + .58f, .3f, z - .47f, .012f, .26f, .26f, 0xffa04a);
    for (int i = 0; i < 4; i++)
        ball((V){x + .62f, .83f, z - .6f + .4f * i}, .038f, BRASSY);
    // The pot. It's as wide as Claude, which is how anybody knows he's tried it
    taper(x + .06f, .95f, z - .3f, .3f, .44f, .3f, 14, 0xb8622f);
    taper(x + .06f, 1.25f, z - .3f, .44f, .42f, .18f, 14, 0xd0803f);
    taper(x + .06f, 1.43f, z - .3f, .47f, .47f, .045f, 14, 0xf0a468);
    taper(x + .06f, 1.476f, z - .3f, .4f, .4f, .006f, 14, 0xd9b45a);
    for (int k = -1; k <= 1; k += 2)
        limb((V){x + .06f, 1.36f, z - .3f + .43f * k}, (V){x + .06f, 1.4f, z - .3f + .6f * k}, .035f, .035f, 6, 0x8a4524);
    limb((V){x + .2f, 1.45f, z - .2f}, (V){x + .42f, 2.05f, z + .06f}, .025f, .03f, 6, HONEYPINE);
    // A small one with a lid, for beans
    taper(x + .1f, .95f, z + .55f, .2f, .22f, .24f, 12, 0x6cb0d6);
    taper(x + .1f, 1.19f, z + .55f, .23f, .05f, .07f, 12, 0x4d8fb4);
    ball((V){x + .1f, 1.29f, z + .55f}, .035f, BRASSY);
    // Spices on a shelf, and pans on hooks, the big one first
    box3(x - .4f, 1.62f, z, .16f, .045f, 1, HONEYPINE);
    for (int i = 0; i < 6; i++) {
        float at = z - .78f + .31f * i;
        taper(x - .38f, 1.665f, at, .07f, .07f, .15f, 8, spice[i]);
        taper(x - .38f, 1.815f, at, .055f, .055f, .04f, 8, OAK);
    }
}
void bigRoom(void) {
    const float w = BIG_WIDE, d = BIG_DEEP;
    static const Decor look = {PLASTER, SAGEGREEN, CREAMTRIM, 0xc08a58};
    roomShell(&look, w, d);
    papered(w, d, PLASTER, 0xe6c79a);
    Face north = inside(NORTH_WALL, w, d), south = inside(SOUTH_WALL, w, d), east = inside(EAST_WALL, w, d), west = inside(WEST_WALL, w, d);
    // Somebody's bricked up the old way in at the south, and put a bookcase over it
    plate(&south, 0, 0, .2f, 1.15f, 3.1f, OAK);
    for (int s = 0; s < 6; s++) {
        plate(&south, 0, .1f + .5f * s, .34f, 1.12f, .05f, HONEYPINE);
        if (s < 5)
            shelfOfBooks(&south, 0, 1.05f, .15f + .5f * s, s);
    }
    for (int k = -1; k <= 1; k += 2)
        slab(&south, 1.16f * k, 0, 0, .06f, 3.2f, .4f, HONEYPINE);
    // One red book that's never dusty, and a curved scratch where the whole thing swings
    slab(&south, .3f, 1.15f, .3f, .075f, .5f, .2f, 0xe03a34);
    for (int k = 0; k < 2; k++)
        plate(&south, .3f, 1.23f + .27f * k, .52f, .078f, .035f, BRASSY);
    for (int i = 0; i < 9; i++) {
        float a = .12f + i * .15f, b = a + .13f;
        quad((V){-1.1f + 2.1f * cosf(a), .008f, -6.55f + 2.1f * sinf(a)}, (V){-1.1f + 2.1f * cosf(b), .008f, -6.55f + 2.1f * sinf(b)}, (V){-1.1f + 2.2f * cosf(b), .008f, -6.55f + 2.2f * sinf(b)},
             (V){-1.1f + 2.2f * cosf(a), .008f, -6.55f + 2.2f * sinf(a)}, 0xe6bd8c);
    }
    // Ways out: west to the cottage, east to the yard
    wayThrough(&west, -4.2f, 0x4d8a9c);
    wayThrough(&east, 2.3f, 0x5f9a5a);
    // The whole north end is glass, for watching birds, whichever sort you are
    static const Glazing glass = {CREAMTRIM, CREAMTRIM, 0xcdeefa, CREAMTRIM, true};
    for (int k = -1; k <= 1; k++) {
        window(&north, 3.9f * k, 1.05f, 1.25f, 2.1f, true, &glass);
        for (int j = -1; j <= 1; j += 2)
            slab(&north, 3.9f * k + 1.55f * j, .35f, .1f, .2f, 3.5f, .09f, j > 0 ? 0x5fa0c8 : 0x6cb0d6);
        slab(&north, 3.9f * k, 3.95f, .1f, 1.95f, .06f, .09f, BRASSY);
    }
    // The window seat, with cushions in it and usually something on it
    box3(4.4f, 0, 6.3f, 1.7f, .42f, .62f, HONEYPINE);
    for (int i = 0; i < 4; i++)
        box3(3.15f + .84f * i, .06f, 5.67f, .37f, .3f, .015f, OAK);
    box3(4.4f, .42f, 6.28f, 1.66f, .14f, .6f, 0x6f9fc0);
    for (int i = 0; i < 3; i++)
        box3(4.75f + .48f * i, .56f, 6.72f, .22f, .36f, .1f, toys[(i * 2 + 1) % 6]);
    // A chair that has given up being anybody else's
    box3(5.15f, 0, 1.1f, .62f, .2f, .62f, OAKDARK);
    box3(5.1f, .16f, 1.1f, .6f, .26f, .6f, PLUMRED);
    box3(4.95f, .42f, 1.1f, .5f, .13f, .46f, 0xd46a70);
    box3(5.62f, .3f, 1.1f, .17f, .98f, .62f, PLUMRED);
    for (int k = -1; k <= 1; k += 2) {
        box3(5.15f, .3f, 1.1f + .58f * k, .6f, .44f, .13f, 0xa84652);
        limb((V){4.56f, .74f, 1.1f + .58f * k}, (V){5.74f, .74f, 1.1f + .58f * k}, .13f, .13f, 8, 0xc25a62);
    }
    for (int i = 0; i < 5; i++) // He's been sharpening things on it. Everybody pretends that he hasn't
        box3(4.535f, .24f + .02f * (i % 2), .42f + .035f * i, .006f, .28f, .007f, 0xf0c0b0);
    // The fire
    box3(-7.55f, 0, -1.35f, .45f, 2.1f, 1.45f, 0xb08a78);
    for (int i = 0; i < 6; i++)
        for (int j = 0; j < 5; j++)
            if (i > 3 || j == 0 || j == 4)
                box3(-7.09f, .04f + .345f * i, -2.5f + .575f * j, .012f, .155f, .265f, shade(0xc49a84, .88f + .06f * ((i * 3 + j * 2) % 5)));
    box3(-7.08f, .03f, -1.35f, .02f, 1.33f, .85f, 0x2a1c24);
    box3(-7.45f, 2.1f, -1.35f, .62f, .13f, 1.65f, OAK);
    box3(-7.7f, 2.2f, -1.35f, .28f, 2.8f, 1.1f, 0xb8937f);
    box3(-6.7f, 0, -1.35f, .4f, .07f, 1.3f, 0x8d8290);
    for (int k = 0; k < 3; k++)
        limb((V){-7, .14f + .1f * (k == 2), -1.75f + .27f * k}, (V){-6.98f, .14f + .1f * (k == 2), -1.15f + .27f * k * .6f}, .075f, .07f, 7, OAKDARK);
    for (int i = 0; i < 5; i++) // Along the top: a clock, candles, and a very small crown
        taper(-7.25f, 2.23f, -2.55f + .6f * i, i == 2 ? .19f : .05f, i == 2 ? .19f : .045f, i == 2 ? .34f : .24f + .06f * (i % 2), 8, i == 2 ? BRASSY : LINEN);
    taper(-7.05f, 2.33f, -1.35f, .13f, .13f, .14f, 10, CREAMTRIM);
    // Steps, shelves and a tower: a road round the wall for anybody with four paws
    box3(6.1f, 0, -5.1f, .55f, .1f, .55f, 0x9a7a5c);
    for (int k = 0; k < 2; k++)
        for (int i = 0; i < 10; i++)
            limb((V){5.85f + .5f * k, .1f + .12f * i, -5.35f + .5f * k}, (V){5.85f + .5f * k, .22f + .12f * i, -5.35f + .5f * k}, .11f, .11f, 7, i % 2 ? ROPE : 0xcfae76);
    box3(5.95f, .66f, -5.2f, .5f, .07f, .5f, FLAMEY);
    box3(5.98f, 1.28f, -5, .52f, .08f, .52f, 0xfbeeda);
    for (int k = -1; k <= 1; k += 2)
        box3(5.98f + .48f * k, 1.36f, -5, .06f, .1f, .52f, 0xf4d9b8);
    limb((V){5.55f, 1.28f, -5.4f}, (V){5.55f, .96f, -5.4f}, .008f, .008f, 3, ROPE);
    ball((V){5.55f, .9f, -5.4f}, .075f, 0xe0705a);
    for (int i = 0; i < 4; i++) // Up it goes. The last one is a hammock
        slab(&east, -(i < 2 ? -.35f + 1.25f * i : 1.2f + 1.05f * (i - 1)), i ? 2.75f + .22f * (i % 2) : 2.35f, 0, .4f, .07f, .42f, i % 2 ? HONEYPINE : OAK);
    // Books, up to where anybody can reach
    box3(7.45f, 0, 3.6f, .4f, 2.4f, 1.3f, OAK);
    for (int s = 0; s < 4; s++) {
        box3(7.32f, .12f + .57f * s, 3.6f, .4f, .035f, 1.22f, HONEYPINE);
        float z = 2.46f;
        for (int i = 0; z < 4.66f; i++) {
            int r = (i * 7 + s * 5) % 11;
            float half = .05f + .014f * (r % 4);
            box3(7.12f, .155f + .57f * s, z + half, .13f, .3f + .03f * (r % 5), half, shade(toys[(r + s) % 6], .9f));
            z += 2 * half + .01f;
        }
    }
    copperRange();
    // Plants, some with teeth marks
    static const Point pots[] = {{-6.6f, 5.5f}, {-7.2f, 4.6f}, {-5.7f, 6.4f}};
    for (int i = 0; i < 3; i++) {
        float r = i ? .26f : .42f;
        taper(pots[i].x, 0, pots[i].z, r * .8f, r, .55f - .1f * i, 10, i == 1 ? FLAMEY : i ? 0xf0cf6a : 0xc4685a);
        leafFan((V){pots[i].x, .5f - .1f * i, pots[i].z}, i ? 8 : 13, i ? .62f : 1.05f, i ? .85f : 1.65f, LEAFY, LEAFYLIT);
    }
    // The other perch: a stand with a tray, by the nuts
    taper(1.05f, 0, 4.55f, .32f, .22f, .1f, 10, OAKDARK);
    limb((V){1.05f, .08f, 4.5f}, (V){1.05f, 1.1f, 4.4f}, .05f, .05f, 7, BRASSY);
    limb((V){.62f, 1.15f, 4.3f}, (V){1.48f, 1.15f, 4.3f}, .045f, .045f, 7, PERCHWOOD);
    for (int k = -1; k <= 1; k += 2)
        limb((V){1.05f + .43f * k, 1.15f, 4.3f}, (V){1.05f + .47f * k, 1.15f, 4.3f}, .07f, .06f, 7, BIRDBLUE);
    perchTree(-3.7f, 3.7f);
    // Nuts, in a big glass jar, on a small table with a cloth
    legs(2.35f, 5.1f, .4f, .32f, .7f, OAK);
    box3(2.35f, .7f, 5.1f, .52f, .06f, .42f, HONEYPINE);
    box3(2.35f, .765f, 5.1f, .36f, .012f, .43f, 0x6cb0d6);
    taper(2.25f, .78f, 5.05f, .2f, .22f, .34f, 11, 0xb87a48);
    for (int i = 0; i < 9; i++)
        ball((V){2.25f + .13f * sinf(i * 2.4f), 1.13f + .02f * (i % 3), 5.05f + .13f * cosf(i * 2.4f)}, .055f, i % 2 ? 0xa8683a : 0xd09a5e);
    taper(2.66f, .77f, 5.2f, .09f, .09f, .2f, 8, 0xe0705a);
    for (int i = 0; i < 4; i++) // Shells. They go a long way
        box3(1.7f + .37f * i, .012f, 4.25f + .21f * (i * 3 % 4), .035f, .012f, .025f, 0x9a6238);
    // The south wall: bowls, brushes and a hook for everything
    box3(3, 0, -6.15f, 1.05f, .78f, .5f, SAGEGREEN);
    box3(3, .78f, -6.12f, 1.1f, .07f, .55f, HONEYPINE);
    for (int k = -1; k <= 1; k += 2) {
        box3(3 + .5f * k, .12f, -5.64f, .44f, .54f, .012f, 0x93bba2);
        ball((V){3 + .12f * k, .42f, -5.6f}, .035f, BRASSY);
    }
    box3(2.55f, .88f, -5.95f, .1f, .06f, .22f, OAK); // The brush
    box3(2.55f, .85f, -5.95f, .08f, .04f, .18f, 0xfff4e6);
    ball((V){2.88f, .92f, -5.98f}, .085f, 0xfbeeda); // and what's come off it
    ball((V){2.99f, .9f, -5.9f}, .065f, 0xf4d9b8);
    taper(3.55f, .85f, -5.98f, .19f, .24f, .1f, 10, 0x4fa5ee);
    taper(3.55f, .94f, -5.98f, .2f, .16f, .06f, 9, 0xc98a5a);
    for (int i = 0; i < 4; i++) {
        V peg = upon(&south, (south.nz > 0 ? 1 : -1) * (2.3f + .5f * i), 2.05f, .15f);
        ball(peg, .045f, BRASSY);
        box3(peg.x, peg.y - .62f + .1f * (i % 2), peg.z + .03f, .1f + .02f * (i % 2), .56f - .1f * (i % 2), .03f, toys[(i + 2) % 6]);
    }
    // Everybody's portrait
    Face walls_[] = {west, west, south};
    float along[] = {1.9f, 3.9f, -3.2f};
    static const Color behind[] = {0xffe2a0, 0xa9d4e6, 0xbfe0b0};
    for (int i = 0; i < 3; i++) {
        float u = i < 2 ? along[i] : along[i] * (south.nz > 0 ? 1 : -1);
        oval(walls_ + i, u, i < 2 ? 2.75f : 3.13f, .52f, .66f, BRASSY, behind[i]);
        paw(walls_ + i, i < 2 ? u : u * 1.72f, 1.62f, .8f, i ? i == 1 ? FLAMEY : 0x8b7a70 : BIRDBLUE);
    }
    // For visits. It's the biggest cushion that anybody sells, and she hangs over the edge. By the fire, naturally
    taper(-4.75f, .005f, -1.35f, 1.15f, 1.25f, .16f, 14, 0x5f86a4);
    taper(-4.75f, .165f, -1.35f, 1.25f, .95f, .08f, 14, 0x7fa6c0);
    taper(-4.75f, .246f, -1.35f, .8f, .74f, .02f, 14, 0xf2dcb4);
    macawPortrait();
    // The rug in the middle of everything
    static const Color bands[] = {0x2f6f8c, 0xf2d9a4, 0x3f88a4, 0xf7e6c4, 0xd9705a, 0xf7e6c4, 0xe9a05c};
    for (int i = 0; i < 7; i++)
        taper(0, .004f + .004f * i, .2f, 2.55f - .33f * i, 2.55f - .33f * i, .004f, 20, bands[i]);
    for (int i = 0; i < 16; i++) {
        float a = i * PI / 8;
        box3(2.62f * sinf(a), .008f, .2f + 2.62f * cosf(a), .05f, .006f, .05f, 0xfff0d0);
    }
    static const Point lost[] = {{-1.9f, -2.2f}, {1.7f, -3.1f}, {3.1f, 2.6f}, {-3.4f, -4.9f}};
    for (int i = 0; i < 4; i++)
        ball((V){lost[i].x, .1f, lost[i].z}, .1f, toys[i]);
    limb((V){-1.9f, .05f, -2.1f}, (V){-1.1f, .012f, -2.7f}, .012f, .012f, 3, toys[0]); // Wool
    limb((V){-1.1f, .012f, -2.7f}, (V){-.4f, .012f, -2.35f}, .012f, .012f, 3, toys[0]);
}
void bigRoomScene(const Game *g) {
    fishTank(g);
    showOff(g);
    const PetsNow *n = &g->pets;
    float t = g->poseTime * DT;
    int first = nv;
    for (int i = 0; i < 5; i++) { // The fire's for Claude. You may share it
        float a = t * (5 + i) + i * 1.7f, h = .3f + .16f * sinf(a);
        limb((V){-7 + .03f * sinf(a), .2f, -1.7f + .17f * i}, (V){-6.98f, .22f + h, -1.68f + .17f * i + .04f * sinf(a * .7f)}, .09f, .006f, 5, i % 2 ? 0xffc04e : 0xff8a3c);
    }
    aglow(first);
    for (int i = 0; i < 4; i++) { // There's always something on
        float u = fmodf(t * .2f + .25f * i, 1);
        ball((V){-7.3f + .08f * sinf(t * .9f + 2 * i), 1.5f + .85f * u, 1.6f + .1f * sinf(t * .7f + i)}, .1f * sinf(u * PI) + .01f, 0xf4eee4);
    }
    glowPool(BIG_ROOM, -5.6f, -1.35f, 2.1f + .06f * sinf(t * 7), 120, 0xffb860);
    glowPool(BIG_ROOM, 0, 4.4f, 3.4f, 70, 0xe4f4ff);
    float x = n->cat.x, z = n->cat.z;
    contact(BIG_ROOM, x, z, .4f, .46f, n->cat.y > .2f ? 0 : 120);
    bool fluttering = n->bird.flying > 0 && !(g->p.pets & ON_SHOULDER); // That, he'll always look at
    const PetSpot *there = stellumPerches + n->bird.perch;
    float notice = fluttering ? clamp(remainderf(atan2f(there->x - x, there->z - z) - n->cat.yaw, 2 * PI), -1.1f, 1.1f) : towards(g, x, z, n->cat.yaw, 3.4f);
    flatCat(&(Sitter){.at = {x, n->cat.y, z}, .turn = n->cat.yaw, .t = t, .size = 1.15f, .mood = n->cat.mood, .look = notice, .step = n->cat.step, .leap = n->cat.leap});
    if (g->p.pets & ON_SHOULDER)
        return;
    const PetSpot *to = stellumPerches + n->bird.perch;
    V at = {to->x, to->y, to->z};
    float face = to->yaw, flying = n->bird.flying;
    if (flying > 0) {
        const PetSpot *from = stellumPerches + n->bird.was;
        float u = 1 - flying / FLIGHT_TICKS;
        u = u * u * (3 - 2 * u);
        at = (V){from->x + (to->x - from->x) * u, from->y + (to->y - from->y) * u + 1.3f * sinf(u * PI), from->z + (to->z - from->z) * u};
        face = atan2f(to->x - from->x, to->z - from->z);
    }
    macaw(&(Sitter){.at = at, .turn = face, .t = t, .size = 1.35f, .mood = n->bird.mood, .look = towards(g, at.x, at.z, face, 6), .flying = flying});
}
static void board(float x, float z, bool along, float half, float h, Color c) { // Nobody sees the back of the fence, or the bottom
    float ux = along ? half : 0, uz = along ? 0 : x > 0 ? -half : half; // Along it, and then out of the yard
    float ox = along ? 0 : x > 0 ? .035f : -.035f, oz = along ? .035f : 0;
    V low[4] = {{x - ux - ox, 0, z - uz - oz}, {x + ux - ox, 0, z + uz - oz}, {x + ux + ox, 0, z + uz + oz}, {x - ux + ox, 0, z - uz + oz}}, top[4];
    for (int i = 0; i < 4; i++)
        top[i] = low[i], top[i].y = h;
    const float *lit = (const float[3][3]){{1, 1.15f, .68f}, {.68f, 1, .84f}, {1.15f, .84f, 1}}[along ? 0 : x > 0 ? 1 : 2]; // As box3 has it
    quad(low[0], low[1], top[1], top[0], shade(c, lit[0]));
    quad(low[1], low[2], top[2], top[1], shade(c, lit[1]));
    quad(low[3], low[0], top[0], top[3], shade(c, lit[2]));
    quad(top[0], top[1], top[2], top[3], shade(c, 1.25f));
    float u = .11f / half;
    tri((V){x - ux * u, h, z - uz * u}, (V){x + ux * u, h, z + uz * u}, (V){x, h + .13f, z}, shade(c, lit[0]));
}
static void panel(float x, float z, bool along, float half, int seed) { // One length of fence
    for (int i = 0; i < 6; i++) {
        float u = -half + (2 * i + 1) * half / 6, h = 1.72f + .05f * ((i * 3 + seed) % 3);
        Color c = shade(0xc99a66, .86f + .05f * ((i * 5 + seed) % 5));
        float px = along ? x + u : x, pz = along ? z : z + u;
        board(px, pz, along, half / 6 - .014f, h, c);
    }
    for (int k = 0; k < 2; k++)
        box3(x, .42f + .85f * k, z, along ? half : .075f, .1f, along ? .075f : half, 0x9a6c44);
}
void backYard(void) {
    const float w = YARD_WIDE, d = YARD_DEEP;
    box3(0, -.4f, 0, w + 14, .38f, d + 14, 0x5f9a50);
    for (int i = 0; i < 11; i++) // Mown in stripes. Sasha helped
        for (int j = 0; j < 5; j++) {
            float x0 = -w + 2 * i, z0 = -d + 4 * j;
            quad((V){x0, 0, z0}, (V){x0 + 2, 0, z0}, (V){x0 + 2, 0, z0 + 4}, (V){x0, 0, z0 + 4}, shade(i % 2 ? 0x79b85c : 0x6cab54, .97f + .025f * ((i * 3 + j * 2) % 3)));
        }
    for (int k = -1; k <= 1; k += 2) {
        for (int i = 0; i < 6; i++)
            panel((w - .15f) * k, -d + (2 * i + 1) * d / 6, false, d / 6 - .06f, i);
        for (int i = 0; i <= 6; i++) {
            box3((w - .15f) * k, 0, -d + i * d / 3, .11f, 2, .11f, 0x8a5e3c);
            ball((V){(w - .15f) * k, 2.08f, -d + i * d / 3}, .13f, 0xe2ae4c);
        }
    }
    for (int i = 0; i < 7; i++) {
        if (i != 4) // That one's a gate
            panel(-w + (2 * i + 1) * w / 7, d - .15f, true, w / 7 - .06f, i + 3);
        box3(-w + 2 * i * w / 7, 0, d - .15f, .1f, 2, .1f, 0x8a5e3c);
    }
    laneGate();
    hillStile();
    // Outside: other people's trees, and the roofs of the village
    for (int i = 0; i < 26; i++) {
        float a = i * 2 * PI / 26, r = 16 + 3 * (i * 7 % 3), x = r * sinf(a), z = r * cosf(a) * .95f;
        if (z < -9 && fabsf(x) < 9)
            continue;
        limb((V){x, -.2f, z}, (V){x, 2.2f, z}, .3f, .22f, 6, 0x7a5540);
        for (int k = 0; k < 3; k++)
            taper(x + .7f * sinf(k * 2.1f + i), 1.7f + .85f * k, z + .7f * cosf(k * 2.1f + i), 1.7f - .35f * k, .5f - .1f * k, 1.7f, 7, shade(i % 3 ? 0x5a9a52 : 0x7fb85c, .9f + .07f * k));
    }
    // The back of your own cottage, with the lights on
    box3(0, 0, -d - 1.6f, 7.2f, 3.5f, 1.6f, 0xf3e2c2);
    box3(0, 0, -d - 1.55f, 7.3f, .5f, 1.65f, 0x9a8c92);
    for (int i = 0; i < 6; i++) {
        float y = 3.4f + .42f * i, z = -d + .35f - .42f * i;
        for (int j = 0; j < 14; j++) { // Tiles, one row tucked under the next
            float x0 = -7.6f + 15.2f * j / 14, x1 = x0 + 15.2f / 14;
            quad((V){x1, y - .04f, z + .1f}, (V){x0, y - .04f, z + .1f}, (V){x0, y + .42f, z - .42f}, (V){x1, y + .42f, z - .42f}, shade(0xa85a4a, .88f + .05f * ((i * 3 + j * 5) % 4)));
        }
        box3(0, y - .07f, z + .08f, 7.62f, .06f, .03f, 0x7f4238);
    }
    Face back = {0, -d, 0, 1};
    doorway(&back, 0, .8f, 2.1f, CREAMTRIM, 0x5f9a5a, BRASSY);
    static const Glazing warm = {CREAMTRIM, CREAMTRIM, 0xffe2a0, OAKDARK, true};
    for (int k = -1; k <= 1; k += 2) {
        window(&back, 3.5f * k, 1.15f, .8f, 1.2f, false, &warm);
        flowerBox(&back, 3.5f * k, .85f, .8f, 4 + k);
        climber(&back, 6.2f * k, 3.2f, -k, 7 + k);
        wallLantern(&back, 1.45f * k, 2.05f, 0xffd98a);
    }
    paw(&back, 0, 2.72f, 1.1f, 0x8b7a70);
    // Stepping stones to the important places
    for (int i = 0; i < 9; i++) {
        float u = i / 8.f, x = 4.4f * u * u + .25f * sinf(i * 2.f), z = -8 + 11.2f * u;
        taper(x, .002f, z, .42f + .05f * (i % 3), .38f + .05f * (i % 3), .035f, 8, shade(0xb8aeb0, .92f + .05f * (i % 3)));
    }
    // Sasha's house. It has a chimney, because she asked nicely
    const float hx = 6.8f, hz = 6.4f, hw = 1.5f, hd = 1.3f, front = hz - hd;
    box3(hx, 0, hz, hw + .06f, .16f, hd + .06f, 0x8d8290);
    box3(hx, .1f, hz + .06f, hw, 1.42f, hd - .06f, 0xd2604e);
    for (int i = 0; i < 5; i++) { // Boards, except where the door is
        box3(hx, .16f + .28f * i, hz + .06f, hw + .02f, .02f, hd - .04f, 0xb04a3e);
        for (int k = -1; k <= 1; k += 2)
            box3(hx + 1.12f * k, .16f + .28f * i, front + .02f, .38f, .26f, .035f, shade(0xd2604e, .96f + .05f * (i % 2)));
    }
    Face porch = {hx, front + .02f, 0, -1};
    lancet(&porch, 0, .15f, .05f, .86f, .72f, false, CREAMTRIM);
    lancet(&porch, 0, .15f, .07f, .72f, .68f, false, 0x33222c);
    for (int k = -1; k <= 1; k += 2) {
        quad((V){hx, 2.62f, front - .32f}, (V){hx, 2.62f, hz + hd + .25f}, (V){hx + (hw + .34f) * k, 1.42f, hz + hd + .25f}, (V){hx + (hw + .34f) * k, 1.42f, front - .32f}, k > 0 ? 0x4f86a8 : 0x5c96b8);
        for (int i = 1; i < 5; i++) // Shingles
            limb((V){hx + (hw + .34f) * k * i / 5.f, 2.65f - .24f * i, front - .33f}, (V){hx + (hw + .34f) * k * i / 5.f, 2.65f - .24f * i, hz + hd + .26f}, .022f, .022f, 4, 0x3f7090);
        limb((V){hx, 2.64f, front - .34f}, (V){hx + (hw + .36f) * k, 1.4f, front - .34f}, .06f, .06f, 5, CREAMTRIM);
    }
    tri((V){hx - hw, 1.5f, front + .02f}, (V){hx + hw, 1.5f, front + .02f}, (V){hx, 2.55f, front + .02f}, 0xd2604e);
    tri((V){hx + hw, 1.5f, front + .02f}, (V){hx - hw, 1.5f, front + .02f}, (V){hx, 2.55f, front + .02f}, 0xd2604e);
    limb((V){hx, 2.66f, front - .36f}, (V){hx, 2.66f, hz + hd + .28f}, .07f, .07f, 6, CREAMTRIM);
    box3(hx + .9f, 1.9f, hz + .4f, .17f, .85f, .17f, 0xb08a78);
    box3(hx, 1.72f, front - .07f, .66f, .3f, .03f, CREAMTRIM);
    dogName(hx, 1.87f, front - .11f);
    box3(hx, .16f, front - .2f, .7f, .02f, .3f, 0x9f6a4a); // A mat, chewed at one corner
    // Dinner
    taper(3.8f, 0, -5.2f, .42f, .34f, .2f, 14, 0x4f86c8);
    taper(3.8f, .19f, -5.2f, .36f, .3f, .015f, 14, 0x9a6238);
    for (int i = 0; i < 9; i++)
        ball((V){3.8f + .2f * sinf(i * 2.4f), .22f, -5.2f + .2f * cosf(i * 2.4f)}, .05f, i % 2 ? 0xc08450 : 0x8a5434);
    taper(4.75f, 0, -5.5f, .36f, .3f, .18f, 14, 0xd8d2c8);
    taper(4.75f, .165f, -5.5f, .32f, .3f, .012f, 14, 0x8fd4ee);
    // The ball's basket, and things that were in it
    taper(-3, 0, -5.2f, .36f, .46f, .42f, 12, 0xd2a868);
    for (int i = 0; i < 12; i++)
        limb((V){-3 + .47f * sinf(i * PI / 6), .43f, -5.2f + .47f * cosf(i * PI / 6)}, (V){-3 + .47f * sinf((i + 1) * PI / 6), .43f, -5.2f + .47f * cosf((i + 1) * PI / 6)}, .035f, .035f, 5, 0xb88848);
    ball((V){-2.85f, .5f, -5.3f}, .15f, 0x5fb4e0);
    ball((V){-3.18f, .47f, -5.1f}, .13f, 0xffd25a);
    limb((V){-3.02f, .4f, -4.95f}, (V){-2.7f, .74f, -4.8f}, .05f, .05f, 5, 0xfbf0dc); // That's a bone
    for (int k = 0; k < 2; k++)
        ball((V){-2.73f + .08f * k, .76f, -4.84f + .06f * k}, .065f, 0xfbf0dc);
    for (int k = 0; k < 3; k++) // Three small holes. Nobody knows anything about them
        taper((float[]){-7.2f, 1.2f, 8.6f}[k], .003f, (float[]){1.3f, 7.6f, .6f}[k], .36f, .28f, .012f, 9, 0x7a5540);
    for (int k = 0; k < 3; k++)
        taper((float[]){-6.75f, 1.6f, 8.2f}[k], 0, (float[]){1.55f, 7.9f, .95f}[k], .24f, .06f, .14f, 7, 0x8f6648);
    // The apple tree, with a tire... no: with a rope and a plank. Sasha's too big for it. She's checked
    limb((V){-6.9f, 0, 5.9f}, (V){-6.75f, 2.1f, 5.85f}, .34f, .24f, 9, 0x8a6248);
    for (int i = 0; i < 4; i++)
        limb((V){-6.75f, 1.9f, 5.85f}, (V){-6.75f + 1.5f * sinf(i * 1.57f + .8f), 3.1f, 5.85f + 1.5f * cosf(i * 1.57f + .8f)}, .16f, .08f, 6, 0x8a6248);
    for (int i = 0; i < 7; i++) {
        float a = i * 2.4f, r = i ? 1.35f : 0;
        taper(-6.75f + r * sinf(a), 2.7f + .22f * (i % 3), 5.85f + r * cosf(a), 1.2f, .5f, 1.35f, 8, shade(0x6cae52, .9f + .06f * (i % 4)));
    }
    for (int i = 0; i < 12; i++) {
        float a = i * 2.4f, r = 1.5f + .55f * (i % 3) / 2;
        ball((V){-6.75f + r * sinf(a), 2.75f + .28f * (i % 4), 5.85f + r * cosf(a)}, .11f, i % 3 ? 0xe04a3e : 0xf0c04e);
    }
    for (int k = 0; k < 2; k++)
        limb((V){-5.1f, .58f, 5.2f + .7f * k}, (V){-5.6f, 3, 5.35f + .4f * k}, .022f, .022f, 4, ROPE);
    box3(-5.1f, .55f, 5.55f, .17f, .05f, .5f, OAK);
    // Sunflowers, all looking the same way
    box3(-8.6f, 0, -3.6f, .85f, .22f, 2.2f, 0x9a6c44);
    box3(-8.6f, .2f, -3.6f, .75f, .03f, 2.1f, 0x5f4234);
    for (int i = 0; i < 9; i++) {
        float x = -8.6f + .42f * (i % 2 ? 1 : -1), z = -5.35f + .44f * i, h = 1.5f + .28f * (i * 5 % 4);
        limb((V){x, .2f, z}, (V){x + .05f, h, z}, .035f, .03f, 5, 0x5a9a4a);
        for (int k = 0; k < 2; k++)
            limb((V){x, .55f + .35f * k, z}, (V){x + .3f * (k ? 1 : -1), .75f + .35f * k, z + .12f}, .09f, .02f, 4, LEAFYLIT);
        for (int j = 0; j < 9; j++) {
            float a = j * 2 * PI / 9;
            limb((V){x + .08f, h + .1f * cosf(a), z + .1f * sinf(a)}, (V){x + .12f, h + .27f * cosf(a), z + .27f * sinf(a)}, .06f, .015f, 4, j % 2 ? 0xffc62e : 0xffd85e);
        }
        limb((V){x + .06f, h, z}, (V){x + .15f, h, z}, .14f, .11f, 9, 0x6a4030);
    }
    // Rain barrel, and a bench for watching a dog from
    taper(8.4f, 0, -4.4f, .6f, .72f, .55f, 12, 0x9a6c44);
    taper(8.4f, .55f, -4.4f, .72f, .6f, .5f, 12, 0xa87a50);
    taper(8.4f, 1, -4.4f, .55f, .55f, .02f, 12, 0x6fb8dc);
    for (int k = 0; k < 2; k++)
        taper(8.4f, .22f + .55f * k, -4.4f, .7f + .01f * k, .72f, .07f, 12, 0x6f7a88);
    box3(-3.2f, .42f, 8.4f, 1.25f, .07f, .36f, HONEYPINE);
    box3(-3.2f, .75f, 8.72f, 1.25f, .42f, .05f, HONEYPINE);
    for (int k = -1; k <= 1; k += 2)
        box3(-3.2f + 1.05f * k, 0, 8.45f, .06f, .9f, .32f, OAK);
    // Somebody's lead, on its own post, by the door
    box3(-5.6f, 0, -9, .08f, 1.5f, .08f, 0x8a5e3c);
    box3(-5.6f, 1.3f, -8.92f, .3f, .2f, .03f, CREAMTRIM);
    ball((V){-5.6f, 1.1f, -8.86f}, .05f, BRASSY);
    for (int i = 0; i < 10; i++) {
        float a = i * PI / 5, b = a + PI / 5;
        limb((V){-5.6f + .17f * sinf(a), .82f + .28f * cosf(a), -8.85f}, (V){-5.6f + .17f * sinf(b), .82f + .28f * cosf(b), -8.85f}, .022f, .022f, 4, 0xd2453a);
    }
    for (int i = 0; i < 44; i++) { // Flowers wherever nobody's lying down
        float a = i * 2.4f, r = .58f + .4f * ((i * 13) % 10) / 10.f, x = clamp(w * 1.25f * r * sinf(a), -w + .5f, w - .5f), z = clamp(d * 1.25f * r * cosf(a), -d + 1.6f, d - .5f);
        if (petsSolid(BACK_YARD, x, z, .4f, 0) || (fabsf(x) < 6.5f && fabsf(z) < 6.5f))
            continue;
        taper(x, 0, z, .02f, .02f, .2f, 4, 0x5a9a4a);
        taper(x, .18f, z, .035f, .1f, .07f, 6, i % 3 ? i % 2 ? 0xffffff : 0xffd25a : 0xf08aa8);
    }
}
void backYardScene(const Game *g) {
    yardDog(g);
    const PetsNow *n = &g->pets;
    float t = g->poseTime * DT;
    if (n->dog.ball && !n->dog.carrying) {
        contact(BACK_YARD, n->dog.ballX, n->dog.ballZ, .16f, .16f, 120);
        ball((V){n->dog.ballX, n->dog.ballY, n->dog.ballZ}, .16f, 0xe8483a);
    } else if (!n->dog.carrying)
        ball((V){-3.02f, .56f, -5.18f}, .16f, 0xe8483a);
    for (int i = 0; i < 2; i++) { // Butterflies. She lets them
        float a = t * .6f + i * 2.6f, flap = .1f * fabsf(sinf(t * 11 + i));
        V m = {-6.2f + 2.2f * sinf(a) + 8 * i, 1.2f + .4f * sinf(t * 1.3f + i), -2.6f + 2 * cosf(a)};
        for (int k = -1; k <= 1; k += 2)
            tri(m, (V){m.x + .13f * k, m.y + flap, m.z + .09f}, (V){m.x + .12f * k, m.y + flap, m.z - .09f}, i ? 0xffb45c : 0x9ad0ff);
    }
}
