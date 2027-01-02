#include "dungeon.h"
#include "expression.h"
#include "interface.h"
#include "joinery.h"
#include "petlook.h"
#include "rig.h"
#include "thicket.h"
#if defined(__APPLE__)
#include "DFHearth.h"
#endif

// The Snug, and the tower that it's in. Five of its colors are up to you, so
// the whole room is made again when one of them changes, and not before.
enum { HEARTHSTONE = 0x8d8290, BRICKY = 0xb87860, BRICKLIT = 0xcf9076, GILDED = 0xe0a94a, TWIGS = 0x7a5238, W = SNUG_WIDE, D = SNUG_DEEP };
static const Color doors[SNUG_COLORS] = {0x3d7773, 0xb8434f, 0xe0ac3c, 0x74487c, 0x4a86b8, 0x5c8f4c};
static const Color flags[SNUG_COLORS] = {0xe2553f, 0xffc64a, 0x3fb0a4, 0x9a6fd0, 0xfff4dc, 0xf28cb0};
static const Color papers[SNUG_COLORS][3] = { // Wall, flowers, panels
    {0xf0c987, 0xd9924f, 0x9c5f42}, {0xeab4ac, 0xc8616a, 0x8a4c55}, {0xb4d6d2, 0xf2ead0, 0x4c7f86},
    {0xc2cf98, 0x7d9a57, 0x6b6a42}, {0xcfbde2, 0x9676b8, 0x6b5385}, {0x4d5c8c, 0xffd66e, 0x39406a}};
static const Color cloths[SNUG_COLORS] = {0xb93c41, 0x2f8a88, 0xe0a63e, 0x7f4c88, 0xf3e6cc, 0x4b7a50};
static const Color plush[SNUG_COLORS] = {0x2f7f86, 0xb9433f, 0xd99b35, 0x764a86, 0xd77f8c, 0x6f8f4d};
static const Color burning[SPARK_COLORS][2] = {{0xff8a3c, 0xffcf5a}, {0x4c8cff, 0xaee6ff}, {0x3fc46a, 0xd8ff9a}, {0xff5fa8, 0xffc8e4}};

Color doorInk(const Save *p) {
    return doors[snugColor(p, FRONT_DOOR)];
}
Color choiceInk(int k, int c) {
    return k == FRONT_DOOR ? doors[c] : k == TOWER_FLAG ? flags[c] : k == SNUG_PAPER ? papers[c][0] : k == SNUG_CURTAINS ? cloths[c] : plush[c];
}

// Outside, at the back corner. It's round, because Talla had always wanted to.
static void roundWall(float x, float y, float z, float r, float s, float h, Color c) {
    const int N = 10; // No top or bottom, because there's always something on it
    for (int i = 0; i < N; i++) {
        float a = i * 2 * PI / N, b = a + 2 * PI / N;
        quad((V){x + r * sinf(a), y, z + r * cosf(a)}, (V){x + r * sinf(b), y, z + r * cosf(b)}, (V){x + s * sinf(b), y + h, z + s * cosf(b)}, (V){x + s * sinf(a), y + h, z + s * cosf(a)},
             shade(c, .97f + .03f * (i % 3)));
    }
}
void towerOutside(const Save *p, Color wall, Color roof) {
    const float x = TOWER_X, z = TOWER_Z;
    float y = ground(x, z);
    roundWall(x, y - 1, z, 1.12f, 1.06f, 1.62f, 0x70606a);
    roundWall(x, y + .62f, z, 1, .96f, 6.1f, wall);
    roundWall(x, y + 2.86f, z, 1.05f, 1.05f, .15f, 0x5f3a34);
    roundWall(x, y + 6.5f, z, 1.02f, 1.2f, .3f, 0x5f3a34);
    roundWall(x, y + 4.86f, z, 1.02f, 1.02f, .13f, 0x5f3a34);
    // A pointed hat, in three courses, a bit wider than it needs to be
    roundWall(x, y + 6.64f, z, 1.5f, 1.08f, .92f, roof);
    roundWall(x, y + 7.48f, z, 1.16f, .62f, 1, shade(roof, 1.09f));
    roundWall(x, y + 8.38f, z, .7f, .02f, 1.35f, roof);
    int first;
    static const float look[][2] = {{0, 5.35f}, {1.6f, 5.35f}, {3.2f, 5.35f}, {-1.6f, 5.35f}, {.45f, 3.4f}, {.95f, 1.5f}}; // Which way each window faces, and how high
    for (int k = 0; k < (int)COUNT(look); k++) {
        float s = sinf(look[k][0]), c = cosf(look[k][0]);
        V m = {x + 1.0f * s, y + look[k][1], z + 1.0f * c};
#define AT(u, v, d) ((V){m.x + (u) * c + (d) * s, m.y + (v), m.z - (u) * s + (d) * c})
        quad(AT(-.35f, -.12f, .03f), AT(.35f, -.12f, .03f), AT(.35f, .86f, .03f), AT(-.35f, .86f, .03f), 0x5f3a34);
        first = nv;
        quad(AT(-.25f, 0, .055f), AT(.25f, 0, .055f), AT(.25f, .76f, .055f), AT(-.25f, .76f, .055f), 0xffe08a);
        aglow(first);
        quad(AT(-.025f, 0, .075f), AT(.025f, 0, .075f), AT(.025f, .76f, .075f), AT(-.025f, .76f, .075f), 0x5f3a34);
        quad(AT(-.25f, .36f, .075f), AT(.25f, .36f, .075f), AT(.25f, .41f, .075f), AT(-.25f, .41f, .075f), 0x5f3a34);
#undef AT
    }
    limb((V){x, y + 9.58f, z}, (V){x, y + 10.83f, z}, .035f, .025f, 5, GILDED);
    Color cloth = flags[snugColor(p, TOWER_FLAG)];
    for (int i = 0; i < 2; i++) { // A swallowtail, a bit out of the wind
        float at = .46f * i, next = .46f * (i + 1), sway = i ? .1f : 0;
        quad((V){x + at, y + 10.73f, z + sway}, (V){x + next, y + 10.71f, z + .1f * (i + 1)}, (V){x + next, y + 10.2f, z + .1f * (i + 1)}, (V){x + at, y + 10.16f, z + sway}, shade(cloth, i ? .9f : 1));
    }
    tri((V){x + .92f, y + 10.71f, z + .2f}, (V){x + 1.3f, y + 10.64f, z + .14f}, (V){x + .92f, y + 10.48f, z + .2f}, cloth);
    tri((V){x + .92f, y + 10.44f, z + .2f}, (V){x + 1.3f, y + 10.26f, z + .14f}, (V){x + .92f, y + 10.2f, z + .2f}, shade(cloth, .9f));
    // The parlor: low, against the back wall, with a chimney of its own
    const float a = PARLOR_X - PARLOR_WIDE, b = PARLOR_X + PARLOR_WIDE, back = -9.02f, front = PARLOR_Z;
    y = ground(PARLOR_X, front);
    box3(PARLOR_X, y - .8f, .5f * (back + front), PARLOR_WIDE, 3, .5f * (front - back), wall);
    box3(PARLOR_X, y - .7f, .5f * (back + front), PARLOR_WIDE + .04f, 1.12f, .5f * (front - back) + .04f, 0x70606a);
    for (int i = 0; i < 2; i++) { // Two courses, down from under the eaves
        float u = i * .5f, v = u + .56f;
        quad((V){a - .14f, y + 3.12f - .95f * u + .03f * i, back + 1.18f * u}, (V){b + .14f, y + 3.12f - .95f * u + .03f * i, back + 1.18f * u}, (V){b + .14f, y + 3.12f - .95f * v, back + 1.18f * v},
             (V){a - .14f, y + 3.12f - .95f * v, back + 1.18f * v}, shade(roof, i ? 1.1f : .98f));
    }
    tri((V){a, y + 2.2f, back}, (V){a, y + 2.2f, front}, (V){a, y + 3.1f, back}, shade(wall, .9f));
    tri((V){b, y + 2.2f, back}, (V){b, y + 2.2f, front}, (V){b, y + 3.1f, back}, shade(wall, .9f));
    Face f = {PARLOR_X, front, 0, 1};
    int from = nv;
    float up = y - upon(&f, 0, 0, 0).y;
    for (int k = -1; k <= 1; k += 2) {
        facing(&f, .72f * k, .74f, .03f, .46f, 1.06f, 0x5f3a34);
        first = nv;
        facing(&f, .72f * k, .84f, .05f, .37f, .86f, 0xffe08a);
        aglow(first);
        facing(&f, .72f * k, .84f, .07f, .025f, .86f, 0x5f3a34);
        facing(&f, .72f * k, 1.24f, .07f, .37f, .05f, 0x5f3a34);
    }
    for (int i = from; i < nv; i++)
        verts[i].y += up;
    box3(CHIMNEY_X, y - .6f, front - .28f, .3f, 4.6f, .26f, BRICKY);
    for (int i = 0; i < 4; i++)
        box3(CHIMNEY_X + (i % 2 ? .12f : -.12f), y + .5f + .75f * i, front - .015f, .11f, .13f, .012f, BRICKLIT);
    box3(CHIMNEY_X, y + 3.9f, front - .28f, .38f, .22f, .34f, 0x5f3a34);
    taper(CHIMNEY_X, y + 4.12f, front - .28f, .16f, .13f, .3f, 7, BRICKLIT);
}
void towerSmoke(const Game *g) { // So that people know there's a fire in
    if (g->p.area != FIELD || !(g->p.snug & FIRE_LIT) || dist(eye.x - CHIMNEY_X, eye.z - PARLOR_Z) > 70)
        return;
    float y = ground(CHIMNEY_X, PARLOR_Z) + 4.4f;
    Color c = sparkColor(&g->p) ? blend(0xe6dccf, burning[sparkColor(&g->p)][1], .45f) : 0xe6dccf;
#if defined(__APPLE__)
    dfFXSmoke(CHIMNEY_X,y,PARLOR_Z-.28f,.59f,renderPose(g)*DT,c);
#else
    float t = g->poseTime * DT;
    for (int i = 0; i < 5; i++) {
        float u = fmodf(t * .16f + i * .2f, 1), r = (.1f + .3f * u) * fminf(1, 7 * (1 - u));
        ball((V){CHIMNEY_X + .25f * sinf(t * .6f + i * 2) * u, y + 2.3f * u, PARLOR_Z - .28f + .5f * u}, r, c);
    }
#endif
}

static void armchair(float x, float z, float turn, Color c) { // Seat at .5, like all the chairs that people sit in
    Stand q = {{x, 0, z}, sinf(turn), cosf(turn), 1, 1};
    static const float parts[][6] = { // Middle, then half of how big
        {0, .24f, 0, .42f, .1f, .4f}, {0, .42f, .04f, .36f, .09f, .38f}, {0, .74f, -.4f, .46f, .5f, .12f}, {-.48f, .42f, .02f, .12f, .28f, .42f}, {.48f, .42f, .02f, .12f, .28f, .42f}};
#if defined(__APPLE__)
    dfSeatPads(x,z,turn,c);
    int upholstery=nv;
#endif
    for (int i = 0; i < (int)COUNT(parts); i++) {
#if defined(__APPLE__)
        if (i==1 || i==2) continue;
#endif
        const float *b = parts[i];
        V v[8];
        for (int k = 0; k < 8; k++)
            v[k] = in(&q, b[0] + (k & 1 ? b[3] : -b[3]), b[1] + (k & 2 ? b[4] : -b[4]), b[2] + (k & 4 ? b[5] : -b[5]));
        Color m = shade(c, i == 1 ? 1.14f : i > 2 ? .92f : 1);
        quad(v[4], v[5], v[7], v[6], m);
        quad(v[1], v[0], v[2], v[3], shade(m, .82f));
        quad(v[0], v[4], v[6], v[2], shade(m, .88f));
        quad(v[5], v[1], v[3], v[7], shade(m, .9f));
        quad(v[6], v[7], v[3], v[2], shade(m, 1.12f));
    }
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.48f * k, .72f, -.36f}, (V){.48f * k, .72f, .45f}, .135f, .135f, 8, shade(c, 1.08f));
#if defined(__APPLE__)
        dfSurfaceFinish(upholstery,true);
        int legs = nv;
#endif
        for (int j = -1; j <= 1; j += 2)
            part(&q, (V){.4f * k, 0, .3f * j}, (V){.4f * k, .16f, .3f * j}, .035f, .06f, 5, OAKDARK);
#if defined(__APPLE__)
        appleMaterial(legs,DFPost);
        int stud = nv;
#endif
        part(&q, (V){.17f * k, 1.02f, -.285f}, (V){.17f * k, 1.02f, -.27f}, .035f, .02f, 6, GILDED); // Buttons
#if defined(__APPLE__)
        appleMaterial(stud,DFBrass);
        upholstery = nv;
#endif
    }
    part(&q, (V){-.485f, 1.24f, -.4f}, (V){.485f, 1.24f, -.4f}, .125f, .125f, 8, shade(c, 1.08f));
#if defined(__APPLE__)
    dfSurfaceFinish(upholstery,true);
#endif
}
static void fireplace(void) {
#if defined(__APPLE__)
    int firstFinish = nv;
#endif
    box3(0, 0, 4.72f, 1.7f, 2, .3f, BRICKY);
    box3(0, 2, 4.8f, 1.15f, CEILING_AT - 2, .22f, shade(BRICKY, .93f));
    for (int side = -1; side <= 1; side += 2) // Two fat piers with an arch between them
        for (int i = 0; i < 5; i++)
            for (int j = 0; j < 2; j++)
                box3(side * (1.17f + .35f * j + (i % 2 ? .06f : 0)), .05f + .37f * i, 4.38f, .155f, .165f, .045f, shade(BRICKLIT, .86f + .07f * ((i * 3 + j * 2) % 4)));
    box3(0, .06f, 4.4f, .95f, 1.3f, .02f, 0x241a26);
    for (int i = 0; i < 9; i++) {
        float a = PI * (i + .5f) / 9;
        limb((V){-1.02f * cosf(a - .15f), 1.14f + .62f * sinf(a - .15f), 4.36f}, (V){-1.02f * cosf(a + .15f), 1.14f + .62f * sinf(a + .15f), 4.36f}, .12f, .12f, 5, shade(BRICKLIT, .9f + .1f * (i % 2)));
    }
#if defined(__APPLE__)
    appleMaterial(firstFinish,DFVaultStone);
    firstFinish = nv;
#endif
    box3(0, 1.98f, 4.5f, 1.86f, .13f, .5f, OAK);
    box3(0, 1.88f, 4.55f, 1.74f, .1f, .42f, OAKDARK);
#if defined(__APPLE__)
    dfSurfaceFinish(firstFinish,false);
    firstFinish = nv;
#endif
    box3(0, 0, 3.95f, 1.6f, .07f, .5f, HEARTHSTONE);
    for (int i = 0; i < 4; i++)
        box3(-1.2f + .8f * i, .07f, 3.95f, .37f, .012f, .46f, shade(HEARTHSTONE, 1.06f + .05f * (i % 2)));
#if defined(__APPLE__)
    appleMaterial(firstFinish,DFVaultStone);
    firstFinish = nv;
#endif
    // Firedogs, with dogs on
    for (int k = -1; k <= 1; k += 2) {
        limb((V){.62f * k, .07f, 4.1f}, (V){.62f * k, .46f, 4.1f}, .05f, .04f, 6, INKY);
        ball((V){.62f * k, .54f, 4.1f}, .1f, 0x3d3a56);
        for (int e = -1; e <= 1; e += 2)
            taper(.62f * k + .06f * e, .6f, 4.1f, .035f, .008f, .1f, 4, 0x3d3a56);
    }
#if defined(__APPLE__)
    appleMaterial(firstFinish,DFMetalwork);
#endif
    // Along the top: three jars of colored sparks, a clock and a snow globe
    static const Color jars[] = {0x4c8cff, 0x3fc46a, 0xff5fa8};
    for (int i = 0; i < 3; i++) {
        float x = -1.45f + .33f * i;
        int first = nv;
        taper(x, 2.12f, 4.4f, .11f, .11f, .17f, 8, jars[i]);
        aglow(first);
        taper(x, 2.29f, 4.4f, .115f, .1f, .09f, 8, 0xdff2f4);
        taper(x, 2.38f, 4.4f, .08f, .08f, .06f, 7, OAK);
    }
    box3(.15f, 2.11f, 4.45f, .34f, .1f, .16f, OAKDARK);
    limb((V){.15f, 2.48f, 4.6f}, (V){.15f, 2.48f, 4.32f}, .3f, .3f, 14, OAK);
    limb((V){.15f, 2.48f, 4.32f}, (V){.15f, 2.48f, 4.305f}, .24f, .24f, 14, LINEN);
    for (int i = 0; i < 4; i++) {
        float a = i * PI / 2;
        box3(.15f + .185f * sinf(a), 2.46f + .185f * cosf(a), 4.297f, .016f, .04f, .006f, OAKDARK);
    }
    taper(1.2f, 2.11f, 4.42f, .17f, .15f, .09f, 9, OAKDARK);
    ball((V){1.2f, 2.34f, 4.42f}, .17f, 0xcfeaf6);
    taper(1.2f, 2.2f, 4.27f, .07f, .01f, .15f, 5, 0x4b8a5a);
}
static void bookOfColors(void) {
    const float x = sites[SNUG_BOOK].x, z = sites[SNUG_BOOK].z;
    taper(x, 0, z, .3f, .12f, .1f, 9, OAKDARK);
    limb((V){x, .08f, z}, (V){x, .95f, z}, .07f, .06f, 7, OAK);
    quad((V){x - .42f, .9f, z + .26f}, (V){x + .42f, .9f, z + .26f}, (V){x + .42f, 1.16f, z - .22f}, (V){x - .42f, 1.16f, z - .22f}, HONEYPINE);
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 6; i++) { // Six squares of something on each page
            float u = x + k * (.1f + .1f * (i % 3)), v = i / 3 ? -.03f : .15f;
            Color c = k < 0 ? papers[i][0] : cloths[i];
            if (!i)
                quad((V){x + (k < 0 ? -.38f : .015f), .93f, z + .22f}, (V){x + (k < 0 ? -.015f : .38f), .93f, z + .22f}, (V){x + (k < 0 ? -.015f : .38f), 1.152f, z - .19f}, (V){x + (k < 0 ? -.38f : .015f), 1.152f, z - .19f}, LINEN);
            quad((V){u - .04f, 1.055f - .54f * v, z + v + .055f}, (V){u + .04f, 1.055f - .54f * v, z + v + .055f}, (V){u + .04f, 1.115f - .54f * v, z + v - .055f}, (V){u - .04f, 1.115f - .54f * v, z + v - .055f}, c);
        }
}
static void roundTable(void) {
    const float x = sites[SNUG_TABLE].x, z = sites[SNUG_TABLE].z;
    taper(x, 0, z, .5f, .16f, .14f, 10, OAKDARK);
    taper(x, .14f, z, .13f, .17f, .56f, 8, OAK);
    taper(x, .7f, z, .88f, .92f, .09f, 18, HONEYPINE);
    taper(x, .73f, z, .7f, .7f, .068f, 18, 0x3f7f78); // The cloth goes right down into the wood
    // A crate with some apples still in it, a jigsaw half done, and two cards
    for (int i = 0; i < 6; i++) {
        float a = .5f + i * 1.05f, r = .33f + .05f * (i % 3);
        quad((V){x + r * sinf(a) - .07f, .806f, z + r * cosf(a) + .06f}, (V){x + r * sinf(a) + .07f, .806f, z + r * cosf(a) + .07f}, (V){x + r * sinf(a) + .06f, .806f, z + r * cosf(a) - .07f},
             (V){x + r * sinf(a) - .06f, .806f, z + r * cosf(a) - .06f}, (Color[]){0xffc64a, 0x3fb0a4, 0xe2553f, 0xfff0c8, 0x9a6fd0, 0x5a86c0}[i]);
    }
    box3(x + .05f, .8f, z - .02f, .24f, .06f, .07f, OAK);
    for (int k = -1; k <= 1; k += 2)
        box3(x + .05f + .24f * k, .8f, z - .02f, .02f, .36f, .07f, OAK);
    for (int i = 0; i < 5; i++)
        ball((V){x - .1f + .1f * (i % 4), .92f + .1f * (i / 4), z - .02f}, .05f, i % 2 ? 0x8fc050 : 0xe04a40);
    stool(x + 1.5f, z, .5f, 0xe0705a);
    stool(x - .2f, z - 1.45f, .5f, 0x5fa0c8);
}
static void frames(const Face *f, const Save *p, int first) {
    for (int i = 0; i < JIGSAWS / 2; i++) {
        int k = first + i;
        float u = -2.4f + 1.6f * (i % 4), y = i / 4 ? 1.3f : 2.9f;
        plate(f, u, y - .07f, .075f, .59f, 1.39f, pictureHung(p, k) ? GILDED : OAK);
        if (!pictureHung(p, k)) { // Waiting for its picture
            facing(f, u, y, .09f, .52f, 1.25f, 0x6a4c44);
            facing(f, u, y + .04f, .1f, .48f, 1.17f, 0x7d5c50);
        }
    }
}
void snugRoom(void) { // Everything else can change, so it's below
    box3(0, -.35f, 0, W, .3f, D, OAKDARK);
}
static void hangPictures(const Face *f, const Save *p, int first) {
    for (int i = 0; i < JIGSAWS / 2; i++) {
        int k = first + i;
        if (!pictureHung(p, k))
            continue;
        float u = -2.4f + 1.6f * (i % 4), y = i / 4 ? 1.3f : 2.9f;
        hangWoodcut(upon(f, u - .52f, y, .11f), upon(f, u + .52f, y, .11f), upon(f, u + .52f, y + 1.25f, .11f), upon(f, u - .52f, y + 1.25f, .11f), k, jigsaws[k].plate);
    }
}
static void flamesUp(const Game *g, float t) {
    const Color *c = burning[sparkColor(&g->p)];
#if defined(__APPLE__)
    dfFXFlame(0,.52f,4.04f,1.1f,c[0],renderPose(g)*DT);
#endif
    int first = nv;
    for (int i = 0; i < 9; i++) {
        float x = -.56f + .14f * i, tall = .34f + .3f * sinf(PI * (i + .5f) / 9), h = tall * (1 + .2f * sinf(t * (6 + i % 4) + i * 2.1f));
        limb((V){x, .22f, 4.17f}, (V){x + .06f * sinf(t * 4 + i), .26f + h, 4.2f}, .13f, .008f, 5, c[0]);
        if (i % 2)
            limb((V){x, .22f, 4.08f}, (V){x + .04f * sinf(t * 5 + i), .24f + .6f * h, 4.1f}, .085f, .006f, 5, c[1]);
    }
    for (int i = 0; i < 5; i++) { // Sparks
        float u = fmodf(t * .45f + i * .2f, 1);
        ball((V){.4f * sinf(i * 2.4f + t * .3f) + .1f * sinf(t * 3 + i), .4f + 1.1f * u, 4.12f}, .022f * (1 - u), c[1]);
    }
    aglow(first);
}
static void seated(const Game *g, float x, float z, float face) {
    static Game you;
    you.p = g->p;
    you.p.x = x;
    you.p.z = z;
    you.p.yaw = face;
    you.p.riding = you.p.weapon = 0;
    you.page = PLAY;
    you.sitting = true;
    you.opt = g->opt;
    you.tick = g->tick;
    you.poseTime = g->poseTime;
    traveler(&you, (V){x, 0, z}, face);
}
// Draw after the room cache. Two travelers can have the same paper,
// furniture and puzzles and still have signed quite different terms.
void winterParcel(const Save *p, float x, float y, float z, float s) {
    if (p->palace & STREET_FIRES) {
        box3(x, y, z, .208f*s, .043f*s, .136f*s, INKY);
        box3(x, y+.043f*s, z, .18f*s, .146f*s, .113f*s, 0xcd5032);
        int first = nv;
        box3(x, y+.189f*s, z, .165f*s, .018f*s, .1f*s, 0xff992d);
        aglow(first);
        for (int side = -1; side <= 1; side += 2)
            box3(x+.11f*side*s, y+.04f*s, z, .016f*s, .177f*s, .122f*s, 0xffcc80);
    } else {
        taper(x, y, z, .16f*s, .125f*s, .065f*s, 8, 0x486283);
        int first = nv;
        taper(x, y+.065f*s, z, .1f*s, .129f*s, .235f*s, 8, 0xffed96);
        aglow(first);
        for (int side = -1; side <= 1; side += 2)
            box3(x+.113f*side*s, y+.055f*s, z, .019f*s, .25f*s, .018f*s, INKY);
        taper(x, y+.3f*s, z, .185f*s, .058f*s, .115f*s, 8, 0x486283);
        ball((V){x, y+.437f*s, z}, .047f*s, 0xffbf67);
    }
}

void snugScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    bool lit = p->snug & FIRE_LIT;
    static Still still;
    unsigned key = 1 + (p->snug >> CHOICES & 0x7fff) + ((p->games & 0xffff) << 15);
    if (!stillAgain(&still, key)) {
#if defined(__APPLE__)
        // This room is recarved when its paper, furniture or pictures change.
        dfInteriorBegin(SNUG);
#endif
        const Color *w = papers[snugColor(p, SNUG_PAPER)];
        Color curtain = cloths[snugColor(p, SNUG_CURTAINS)], chair = plush[snugColor(p, SNUG_CHAIRS)];
        roomShell(&(Decor){w[0], w[2], LINEN, 0xb77d50}, W, D);
        papered(W, D, w[0], w[1]);
        Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
        for (int k = -1; k <= 1; k += 2)
            pane(&north, 3.6f * k, curtain);
        fireplace();
        frames(&west, p, 0);
        frames(&east, p, JIGSAWS / 2);
#if defined(__APPLE__)
        int carpet=nv;
#endif
        for (int i = 0; i < 4; i++) // A rug that's nearly round, and thick enough to lose a shoe in
            taper(0, .006f + .006f * i, 1.5f, 2.35f - .5f * i, 2.33f - .5f * i, .006f, 22, i % 2 ? LINEN : i ? shade(curtain, 1.1f) : curtain);
#if defined(__APPLE__)
        appleMaterial(carpet,DFRug);
#endif
        armchair(sites[SNUG_CHAIR].x, sites[SNUG_CHAIR].z, CHAIR_TURN, chair);
        armchair(sites[SNUG_GUEST].x, sites[SNUG_GUEST].z, -CHAIR_TURN, chair);
        roundTable();
        bookOfColors();
        for (int i = 0; i < 9; i++) { // Logs, stacked by somebody careful
            float x = 2.36f + .2f * (i % 4) + (i > 3 ? .1f : 0) + (i > 6 ? .1f : 0), y = .13f + .19f * (i > 6 ? 2 : i > 3);
            limb((V){x, y, 4.05f}, (V){x, y, 4.78f}, .1f, .1f, 7, i % 2 ? 0x7d5238 : 0x8d6040);
            limb((V){x, y, 4.05f}, (V){x, y, 4.04f}, .08f, .08f, 7, 0xe2b47e);
        }
        // A globe with the edges worn off, and ferns that like it warm
        taper(-4.45f, 0, 4.1f, .28f, .1f, .5f, 8, OAKDARK);
        ball((V){-4.45f, .92f, 4.1f}, .4f, 0x5a9ab8);
        for (int i = 0; i < 5; i++) {
            float a = i * 1.3f;
            ball((V){-4.45f + .3f * sinf(a), .92f + .17f * sinf(a * 2.3f), 4.1f + .3f * cosf(a)}, .14f, 0x8fb45c);
        }
        limb((V){-4.45f, .42f, 4.1f}, (V){-4.75f, .92f, 4.1f}, .03f, .03f, 5, BRASSY);
        limb((V){-4.75f, .92f, 4.1f}, (V){-4.45f, 1.42f, 4.1f}, .03f, .03f, 5, BRASSY);
        pot(-5.1f, 3.6f, 1.05f, 0);
        // Games. The boxes on the top have lost their lids, and nobody's sorry
        box3(5.55f, 0, 3.7f, .38f, 1.05f, .82f, OAK);
        for (int i = 0; i < 2; i++)
            box3(5.2f, .1f + .47f * i, 3.7f, .05f, .38f, .74f, 0x4a2f30);
        for (int i = 0; i < 7; i++)
            box3(5.35f, i < 4 ? .1f + .1f * i : 1.05f + .11f * (i - 4), 3.7f + .06f * (i % 3 - 1), .25f, .045f, .52f - .05f * (i % 3), shade(cloths[(i * 5 + 1) % 6], i % 2 ? .9f : 1.08f));
#if defined(__APPLE__)
        dfInteriorEnd();
#endif
        stillKeep(&still);
    }
    if (p->palace & DAWN_PLATE)
        winterParcel(p, .74f, 2.11f, 4.30f, 1.08f);
    Face east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
    hangPictures(&west, p, 0);
    hangPictures(&east, p, JIGSAWS / 2);
    for (int k = 0; k < 3; k++) // What you've laid, or what's burning
        if (lit || g->snug.laid)
            limb((V){-.55f + .1f * k, .15f + (k == 2 ? .17f : 0), 4.02f + .14f * k - (k == 2 ? .2f : 0)}, (V){.55f - .16f * k, .15f + (k == 2 ? .17f : 0), 4.06f + .13f * k - (k == 2 ? .08f : 0)}, .085f, .08f, 7, lit ? 0x5a3428 : 0x7d5238);
    if (!lit && g->snug.laid == 2) {
        for (int i = 0; i < 7; i++)
            limb((V){-.3f + .1f * i, .22f, 3.98f}, (V){-.24f + .08f * i, .48f, 4.1f}, .018f, .01f, 4, TWIGS);
        int first = nv;
        ball((V){0, .3f, 3.99f}, .03f + .012f * sinf(t * 5), 0xff8a3c);
        aglow(first);
        for (int i = 0; i < 3; i++) {
            float u = fmodf(t * .3f + i / 3.f, 1);
            ball((V){.05f * sinf(t * 2 + i), .36f + .8f * u, 4.05f}, .05f * sinf(PI * u) + .004f, 0xcdc6cc);
        }
    }
    if (lit) {
        flamesUp(g, t);
        glowPool(SNUG, 0, 2.7f, 3 + .1f * sinf(t * 7), 165, burning[sparkColor(p)][1]);
        // He was in the other room. He must have run
        flatCat(&(Sitter){.at = {-.25f, .03f, 1.55f}, .turn = .5f, .t = t, .size = 1.15f, .mood = LOAF, .look = towards(g, -.25f, 1.55f, .5f, 3.4f)});
        contact(SNUG, -.25f, 1.55f, .4f, .46f, 120);
    }
    roomLamps(SNUG, cloths[snugColor(p, SNUG_CURTAINS)]);
    float a = t * PI / 30; // The clock's hands. It's nearly right
    for (int i = 0; i < 2; i++) {
        float turn = i ? a : 2 * PI * localMinute(p) / 720.f, far = i ? .17f : .12f;
        limb((V){.15f, 2.48f, 4.29f}, (V){.15f + (i ? -1 : -1) * far * sinf(turn), 2.48f + far * cosf(turn), 4.288f}, .012f, .008f, 4, INKY);
    }
    int k = snugCaller(p);
    if (k >= 0) {
        const Site *s = sites + SNUG_GUEST;
        visitor(g, callerSite(k), (V){s->x, 0, s->z}, -CHAIR_TURN, 2.6f, true);
    }
    if (g->page == TALK && g->dialog == SNUG_CHAIR)
        seated(g, sites[SNUG_CHAIR].x, sites[SNUG_CHAIR].z, CHAIR_TURN);
}
