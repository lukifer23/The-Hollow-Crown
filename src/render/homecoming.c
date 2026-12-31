#include "callroom.h"
#include "manners.h"

// Osier. A lake that isn't going anywhere, boards to walk on, three houses with
// their front doors upstairs, and a rowing boat. The rules are in
// src/game/homecoming.c.
#define LAKE_LEVEL -.42f
enum { PLANKY = 0xb98a5a, PLANKDIM = 0x8a6242, PILE = 0x6a4a3a, OLDSTONE = 0x8d92a4, MOSSY = 0x6f8f6a, GRASS = 0x7fae5e, GRASSDIM = 0x5f9458, SANDY = 0xd9c48e, REEDY = 0x8aa65a, LAKEBLUE = 0x3f8fa6, LAKEDEEP = 0x2f7490, LAKEPALE = 0x7fc4cc, DAUB = 0xf6ead0, BEAMS = 0x6b4434, SWANNY = 0xfdfbf4, TINNISH = 0xc9d6dc };
static const Color roofInk[LAKE_ROOFS] = {0xcf4f3c, 0x4a82c4, 0xf0bd3a, 0x64a254};
static const Color hullInk[HULL_COLORS] = {0xcf4f3c, 0x62b0dc, 0xf6d264, 0x6fb45c, 0x7a4a86, 0xf09ab4, 0xf6f2e4, 0xf08a34};
static const Color rodInk[RODS] = {0xe85a42, 0xffd23e, 0x5a9fe0};
static const Color wishInk[WISHES] = {0xffc64a, 0xf6f2e4, 0x8fce78, 0xc9d6dc, 0x62b0dc, 0xffa65a, 0xd99cf0};
static const Point lampPosts[MOTH_LAMPS] = {{-1.25f, -8.2f}, {1.25f, -2.4f}, {-6, 5.3f}, {6, 5.3f}, {-3.4f, 13.05f}};
static const Point plateStands[SUN_PLATES] = {{-13.7f, -12.4f}, {-7.6f, -18.3f}, {9.6f, -17.5f}};
static const Guest teaselLook = {2, 1, 3, 4, 1, PATCHWORK}, rillLook = {5, 3, 2, 1, 3, FERRY_COAT}, rueLook = {7, 1, 4, 5, 2, STILL_SMALL}, nellLook = {4, 2, 1, 3, 4, SITTING_DOWN};

static float speckle(int i) {
    float v = sinf(i * 12.9898f) * 43758.547f;
    return v - floorf(v);
}
// ---- The land, which never changes
static void willowTree(float x, float z, float s, int seed) {
    limb((V){x, -.2f, z}, (V){x + .2f * s, 2.3f * s, z}, .34f * s, .22f * s, 7, BARK);
    limb((V){x + .2f * s, 2.2f * s, z}, (V){x - .5f * s, 3.4f * s, z + .3f * s}, .2f * s, .12f * s, 6, BARK);
    limb((V){x + .2f * s, 2.2f * s, z}, (V){x + .9f * s, 3.5f * s, z - .2f * s}, .2f * s, .12f * s, 6, BARK);
    taper(x, 3.1f * s, z, 1.5f * s, 1.1f * s, .8f * s, 8, GRASSDIM);
    taper(x, 3.9f * s, z, 1.1f * s, .3f * s, .7f * s, 8, 0x8fbf5e);
    for (int i = 0; i < 13; i++) { // Down to the water, nearly
        float a = i * 2 * PI / 13 + seed, r = (1.25f + .35f * speckle(i + seed)) * s, h = (1.7f + 1.1f * speckle(3 * i + seed)) * s;
        V top = {x + .85f * r * sinf(a), 3.5f * s, z + .85f * r * cosf(a)}, end = {x + 1.2f * r * sinf(a), 3.5f * s - h, z + 1.2f * r * cosf(a)};
        float w = .32f * s;
        V side = {w * cosf(a), 0, -w * sinf(a)};
        Color c = i % 3 ? 0x86b45a : 0xa6cc68;
        quad((V){top.x - side.x, top.y, top.z - side.z}, (V){top.x + side.x, top.y, top.z + side.z}, (V){end.x + .4f * side.x, end.y, end.z + .4f * side.z}, (V){end.x - .4f * side.x, end.y, end.z - .4f * side.z}, c);
    }
}
static void roundTree(float x, float z, float s, int k) {
    static const Color leaf[] = {0x5f9a54, 0xe9a24e, 0x7fae5e, 0xf0b8c4, 0x4f8a5e};
    limb((V){x, -.3f, z}, (V){x, 1.8f * s, z}, .2f * s, .14f * s, 5, BARK);
    taper(x, 1.2f * s, z, .5f * s, 1.25f * s, 1 * s, 6, shade(leaf[k % 5], .86f));
    taper(x, 2.2f * s, z, 1.25f * s, .1f, 1.7f * s, 6, leaf[k % 5]);
}
static void reeds(float x, float z, int seed) {
    for (int i = 0; i < 6; i++) {
        float a = i * 2.4f + seed, r = .12f + .3f * speckle(i + seed), h = .8f + .7f * speckle(i * 5 + seed);
        V m = {x + r * sinf(a), -.6f, z + r * cosf(a)}, top = {m.x + .1f * sinf(a), h - .4f, m.z + .1f * cosf(a)};
        limb(m, top, .028f, .012f, 3, i % 2 ? REEDY : 0x6f9450);
        if (i % 3 == 0)
            limb((V){top.x, top.y - .22f, top.z}, top, .045f, .04f, 5, 0x7a4a34);
    }
}
static void boards(const Deck *d, int seed) {
    box3(d->x, -.2f, d->z, d->w, .13f, d->d, PLANKDIM);
    bool across = d->w > d->d;
    int n = (int)((across ? d->w : d->d) / .24f);
    float half = (across ? d->w : d->d) / n;
    for (int i = 0; i < n; i++) {
        float u = (across ? d->x - d->w : d->z - d->d) + (2 * i + 1) * half;
        Color c = shade(PLANKY, .88f + .2f * speckle(i * 7 + seed));
        if (across)
            box3(u, -.09f, d->z, half - .015f, .09f, d->d + .04f, c);
        else
            box3(d->x, -.09f, u, d->w + .04f, .09f, half - .015f, c);
    }
    for (int i = 0; i < 4; i++)
        taper(d->x + (i & 1 ? 1 : -1) * (d->w - .1f), -1.4f, d->z + (i & 2 ? 1 : -1) * (d->d - .1f), .1f, .1f, 1.25f, 5, PILE);
}
static void signPost(float x, float z, Color c) {
    limb((V){x, 0, z}, (V){x, 1.25f, z}, .05f, .045f, 5, BEAMS);
    box3(x, .82f, z, .42f, .4f, .035f, HONEYPINE);
    box3(x, .88f, z, .34f, .28f, .05f, LINEN);
    for (int s = -1; s <= 1; s += 2) {
        V a = {x - .2f, 1.02f, z + .056f * s}, b = {x + .2f, 1.02f, z + .056f * s}, t = {x, 1.13f, z + .056f * s};
        tri(a, b, t, c);
        quad((V){x - .14f, .91f, z + .056f * s}, (V){x + .14f, .91f, z + .056f * s}, (V){x + .14f, 1.02f, z + .056f * s}, (V){x - .14f, 1.02f, z + .056f * s}, shade(c, .8f));
    }
}
void osierRoom(void) {
    int first = nv;
    for (int j = 0; j < 9; j++) // The bank, and a beach a yard wide
        for (int i = 0; i < 16; i++) {
            float x = -32 + 4.f * i, z = -46 + 4.f * j;
            quad((V){x, 0, z}, (V){x + 4, 0, z}, (V){x + 4, 0, fminf(z + 4, -11.2f)}, (V){x, 0, fminf(z + 4, -11.2f)}, GRASS);
        }
    for (int i = first; i < nv; i++) {
        float x = verts[i].x, z = verts[i].z, path = clamp(1.7f - fabsf(x + .5f * sinf(z * .5f)), 0, 1);
        Color c = blend(blend(GRASS, GRASSDIM, .5f + .5f * sinf(x * .7f + z * 1.1f)), SANDY, .8f * path);
        verts[i].r = c >> 16, verts[i].g = c >> 8, verts[i].b = c;
    }
    for (int i = 0; i < 32; i++) {
        float x = -32 + 2.f * i, a = .2f * sinf(i * 1.7f), b = .2f * sinf(i * 1.7f + 1.7f);
        quad((V){x, .01f, -11.5f + a}, (V){x + 2, .01f, -11.5f + b}, (V){x + 2, -.03f, -10.3f + b}, (V){x, -.03f, -10.3f + a}, SANDY);
        quad((V){x, -.03f, -10.3f + a}, (V){x + 2, -.03f, -10.3f + b}, (V){x + 2, -.8f, -9.2f}, (V){x, -.8f, -9.2f}, shade(SANDY, .72f));
    }
    // A path of flat stones, down to the boards
    for (int i = 0; i < 9; i++)
        taper(.35f * sinf(i * 2.1f), -.02f, -20.4f + 1.12f * i, .42f, .36f, .05f, 7, shade(OLDSTONE, 1.05f + .1f * speckle(i)));
    // The pool that you came in on, and the little boat
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6;
        tri((V){0, .015f, -27.4f}, (V){4.6f * sinf(a), .015f, -27.4f + 2.6f * cosf(a)}, (V){4.6f * sinf(b), .015f, -27.4f + 2.6f * cosf(b)}, LAKEBLUE);
    }
    for (int k = -1; k <= 1; k += 2) {
        limb((V){.55f * k, .02f, -27}, (V){.62f * k, .4f, -27}, .1f, .1f, 5, 0x7a4a34);
        quad((V){.5f * k, .06f, -28.1f}, (V){.62f * k, .44f, -28.2f}, (V){.62f * k, .44f, -26}, (V){.5f * k, .06f, -26}, 0xa8643e);
        quad((V){.5f * k, .06f, -26}, (V){.62f * k, .44f, -26}, (V){0, .56f, -25}, (V){0, .1f, -25.2f}, 0xb8704a);
    }
    quad((V){-.5f, .07f, -28.1f}, (V){.5f, .07f, -28.1f}, (V){.5f, .07f, -26}, (V){-.5f, .07f, -26}, PLANKDIM);
    quad((V){-.62f, .44f, -28.2f}, (V){.62f, .44f, -28.2f}, (V){.5f, .06f, -28.1f}, (V){-.5f, .06f, -28.1f}, 0xa8643e);
    box3(0, .28f, -27.2f, .58f, .05f, .16f, HONEYPINE);
    for (int i = 0; i < deckCount; i++)
        boards(decks + i, 31 * i);
    for (int k = -1; k <= 1; k += 2) { // Two willows, and you walk in between them
        willowTree(4.4f * k, -24 + .4f * k, 1.15f, 3 + k);
        willowTree(18.4f * k, -14.6f - k, 1.35f, 7 + k);
    }
    for (int i = 0; i < 26; i++) { // Trees on the land side
        float x = -30 + 2.4f * i, z = -26.4f - 5 * speckle(i + 3) - .02f * x * x * .5f;
        if (fabsf(x) > 6)
            roundTree(x, z, 1.1f + .7f * speckle(i), i);
    }
    for (int i = 0; i < 34; i++) { // And all along the far shore
        float a = -1.75f + 3.5f * i / 33, r = 40 + 5 * speckle(i + 60);
        float x = r * sinf(a), z = 4 + .92f * r * cosf(a);
        roundTree(x, z, 1.7f + 1.1f * speckle(i + 20), i + 2);
    }
    for (int i = 0; i < 20; i++) { // Its bank
        float a = -1.8f + 3.6f * i / 20, b = a + .18f;
        V p = {37 * sinf(a), LAKE_LEVEL - .1f, 4 + 34 * cosf(a)}, q = {37 * sinf(b), LAKE_LEVEL - .1f, 4 + 34 * cosf(b)};
        V u = {60 * sinf(a), 3, 4 + 58 * cosf(a)}, v = {60 * sinf(b), 3, 4 + 58 * cosf(b)};
        quad(p, q, v, u, i % 2 ? GRASSDIM : 0x6a9c58);
    }
    static const float clump[][2] = {{-20.5f, -9.4f}, {-17, -9}, {-4.4f, -9.2f}, {5, -9.1f}, {13, -9.3f}, {20, -8.8f}, {21.6f, 3}, {-21.8f, 8}, {-20.6f, 19.6f}, {20.6f, 20}, {6, 22.8f}, {-15.5f, 22.4f}, {4.6f, -4.9f}, {-3.3f, -3.4f}};
    for (int i = 0; i < COUNT(clump); i++)
        for (int k = 0; k < 2; k++)
            reeds(clump[i][0] + .7f * k, clump[i][1] + .3f * k, i * 5 + k);
    for (int i = 0; i < 22; i++) { // Lily pads. Nobody's sitting on them, and then somebody is.
        float x = -20 + 40 * speckle(i + 90), z = -7 + 29 * speckle(i + 130);
        if (!boatClear(x, z))
            continue;
        taper(x, LAKE_LEVEL + .02f, z, .34f, .3f, .03f, 7, i % 2 ? 0x6fae5c : 0x5c9c50);
        if (i % 4 == 0)
            taper(x + .06f, LAKE_LEVEL + .05f, z, .05f, .16f, .13f, 6, i % 8 ? 0xf6c4d4 : 0xfff6e0);
        if (i == 6) { // Somebody
            taper(x, LAKE_LEVEL + .05f, z, .11f, .07f, .1f, 7, 0x5aa84e);
            for (int k = -1; k <= 1; k += 2)
                ball((V){x + .05f * k, LAKE_LEVEL + .17f, z + .04f}, .03f, 0xf6f0c0);
        }
    }
    signPost(-10.2f, 1.1f, roofInk[0]);
    signPost(10.2f, 6.9f, roofInk[1]);
    signPost(3.2f, 11.9f, roofInk[2]);
    // The board on the square
    for (int k = -1; k <= 1; k += 2)
        limb((V){-2.5f + .82f * k, 0, 7.5f}, (V){-2.5f + .82f * k, 1.9f, 7.5f}, .06f, .055f, 6, BEAMS);
    box3(-2.5f, .72f, 7.5f, .84f, 1.05f, .05f, HONEYPINE);
    quad((V){-3.46f, 1.86f, 7.12f}, (V){-1.54f, 1.86f, 7.12f}, (V){-1.54f, 2.2f, 7.5f}, (V){-3.46f, 2.2f, 7.5f}, roofInk[0]);
    quad((V){-1.54f, 1.86f, 7.88f}, (V){-3.46f, 1.86f, 7.88f}, (V){-3.46f, 2.2f, 7.5f}, (V){-1.54f, 2.2f, 7.5f}, shade(roofInk[0], .8f));
    for (int i = 0; i < 3; i++) // Barrels, with something growing in each
        for (int k = 0; k < 2; k++) {
            float x = (k ? 3.25f : -3.25f), z = 1.35f + .02f * i;
            if (i == 0)
                taper(x, 0, z, .27f, .32f, .5f, 9, OAK);
            else
                taper(x + .12f * (2 * i - 3), .48f, z + .08f, .13f, .2f, .22f + .1f * i, 6, i == 1 ? 0xf08a9a : 0x6fae5c);
        }
    for (int i = 0; i < SUN_PLATES; i++) { // What the tin plates stand on
        taper(plateStands[i].x, -.05f, plateStands[i].z, .3f, .2f, .16f, 7, OLDSTONE);
        limb((V){plateStands[i].x, .05f, plateStands[i].z}, (V){plateStands[i].x, 1.02f, plateStands[i].z}, .05f, .045f, 6, BEAMS);
    }
    for (int i = 0; i < MOTH_LAMPS; i++) {
        float x = lampPosts[i].x, z = lampPosts[i].z;
        limb((V){x, -.1f, z}, (V){x, 1.72f, z}, .055f, .045f, 6, BEAMS);
        box3(x, 1.7f, z, .15f, .04f, .15f, INKY);
        taper(x, 2.08f, z, .19f, .02f, .17f, 4, INKY);
    }
}

// ---- Whatever moves
static void lake(float t) {
    for (int j = 0; j < 9; j++)
        for (int i = 0; i < 14; i++) {
            float x = -42 + 6.f * i, z = j ? -10 + 6.f * j : -9.6f, zz = -4 + 6.f * j;
            if (dist(x + 3 - eye.x, z + 3 - eye.z) > 60 || !inView(x + 3, z + 3, 5))
                continue;
            int first = nv;
            quad((V){x, LAKE_LEVEL, z}, (V){x + 6, LAKE_LEVEL, z}, (V){x + 6, LAKE_LEVEL, zz}, (V){x, LAKE_LEVEL, zz}, LAKEBLUE);
#if defined(__APPLE__)
            appleWater(first);
#endif
            for (int k = first; k < nv; k++) { // No edges. It's all one lake.
                float u = verts[k].x, v = verts[k].z, s = sinf(u * .23f + v * .17f + t * .33f) + sinf(v * .31f - u * .11f - t * .2f), deep = clamp((v + 10) / 14, 0, 1);
                Color c = blend(blend(0x6fbcc0, LAKEBLUE, deep), s > 0 ? 0x62b2c0 : LAKEDEEP, .3f * fabsf(s));
                verts[k].r = c >> 16, verts[k].g = c >> 8, verts[k].b = c;
            }
        }
    for (int i = 0; i < 26; i++) { // Little bright lines that come and go
        float x = -20 + 40 * speckle(i + 7) + .4f * sinf(t * .3f + i), z = -8 + 31 * speckle(i + 47), w = .5f * fmaxf(0, sinf(t * .7f + i * 2.3f));
        if (w > .05f && boatClear(x, z) && inView(x, z, 1))
            quad((V){x - w, LAKE_LEVEL + .035f, z}, (V){x + w, LAKE_LEVEL + .035f, z}, (V){x + .8f * w, LAKE_LEVEL + .035f, z + .07f}, (V){x - .8f * w, LAKE_LEVEL + .035f, z + .07f}, LAKEPALE);
    }
}
// An old roof, from above, through a good deal of water
static void sunkenRoof(int k, float t) {
    const Site *s = sites + SUNK_ROOF + k;
    if (!inView(s->x, s->z, 3))
        return;
    const float y = LAKE_LEVEL + .02f, turn = .5f + k * 1.1f, sn = sinf(turn), cs = cosf(turn);
    static const Color tone[SUNK_ROOFS] = {0x5a6a7c, 0x3f7a7c, 0x46688c};
    V p[6];
    static const float at[6][2] = {{-1.8f, -1.3f}, {1.8f, -1.3f}, {1.8f, 1.3f}, {-1.8f, 1.3f}, {-1.1f, 0}, {1.1f, 0}};
    for (int i = 0; i < 6; i++) {
        float u = at[i][0] + .07f * sinf(t * 1.1f + i * 1.9f), v = at[i][1] + .07f * cosf(t * .9f + i * 2.7f);
        p[i] = (V){s->x + u * cs + v * sn, y, s->z - u * sn + v * cs};
    }
    quad(p[0], p[1], p[5], p[4], shade(tone[k], 1.12f));
    quad(p[3], p[2], p[5], p[4], shade(tone[k], .86f));
    tri(p[1], p[2], p[5], tone[k]);
    tri(p[0], p[3], p[4], shade(tone[k], .95f));
    V m = p[k == 2 ? 4 : 5];
    taper(m.x, y + .005f, m.z, .3f, .27f, .012f, 4, 0x2c5a70);
    float a = t * .4f + k * 2; // A fish going round the chimney
    V f = {m.x + .9f * sinf(a), y + .03f, m.z + .9f * cosf(a)};
    tri((V){f.x + .16f * cosf(a), f.y, f.z - .16f * sinf(a)}, (V){f.x + .06f * sinf(a), f.y, f.z + .06f * cosf(a)}, (V){f.x - .2f * cosf(a), f.y, f.z + .2f * sinf(a)}, 0xf6c46a);
    tri((V){f.x + .16f * cosf(a), f.y, f.z - .16f * sinf(a)}, (V){f.x - .2f * cosf(a), f.y, f.z + .2f * sinf(a)}, (V){f.x - .06f * sinf(a), f.y, f.z - .06f * cosf(a)}, 0xf6c46a);
}
static void lakeHouse(const Save *p, int k, float t) {
    float cx = lakeHouses[k].x, cz = lakeHouses[k].z;
    if (!inView(cx, cz, 5))
        return;
    float turn = callFacing(FIRST_LAKE + k);
    Wall f = {{cx + 2.9f * sinf(turn), 0, cz + 2.9f * cosf(turn)}, sinf(turn), cosf(turn)};
    static Still still[LAKE_HOUSES];
    if (stillAgain(still + k, 1 + raised(p, k) + 2 * lakeRoof(p, k)))
        goto live;
    box3(cx, -1.4f, cz, 2.84f, 1.36f, 2.84f, OLDSTONE); // Downstairs. There's a fish in it.
    for (int i = 0; i < 4; i++)
        taper(cx + (i & 1 ? 2.7f : -2.7f), -1.4f, cz + (i & 2 ? 2.7f : -2.7f), .34f, .3f, 1.42f, 6, shade(OLDSTONE, .9f));
    for (int s = 0; s < 3; s++) { // The tops of the old windows
        float a = turn + PI / 2 * (s + 1);
        Wall w = {{cx + 2.86f * sinf(a), 0, cz + 2.86f * cosf(a)}, sinf(a), cosf(a)};
        for (int i = -1; i <= 1; i += 2)
            panel4(&w, 1.2f * i, -.5f, .02f, .38f, .38f, 0x2c4a5c);
    }
    if (!raised(p, k)) {
        for (int i = 0; i < 4; i++) // Four posts, some string, and a lot of hope
            limb((V){cx + (i & 1 ? 2.4f : -2.4f), -.05f, cz + (i & 2 ? 2.4f : -2.4f)}, (V){cx + (i & 1 ? 2.4f : -2.4f), 1.5f + .5f * (i % 3), cz + (i & 2 ? 2.4f : -2.4f)}, .09f, .08f, 5, HONEYPINE);
        for (int i = 0; i < 4; i++) {
            int n = (i + 1) % 4;
            static const int cx4[] = {-1, 1, 1, -1}, cz4[] = {-1, -1, 1, 1};
            limb((V){cx + 2.4f * cx4[i], .9f, cz + 2.4f * cz4[i]}, (V){cx + 2.4f * cx4[n], .9f, cz + 2.4f * cz4[n]}, .012f, .012f, 3, 0xfff0d4);
        }
        for (int i = 0; i < 5; i++)
            limb((V){cx - 1.1f, .06f + .13f * (i / 3), cz - .5f + .3f * (i % 3) + .15f * (i / 3)}, (V){cx + 1.1f, .06f + .13f * (i / 3), cz - .5f + .3f * (i % 3) + .15f * (i / 3)}, .07f, .07f, 5, PLANKY);
    } else {
        Color roof = roofInk[lakeRoof(p, k)];
        box3(cx, -.04f, cz, 3.02f, .14f, 3.02f, BEAMS);
        box3(cx, .1f, cz, 2.76f, 2.5f, 2.76f, DAUB);
        for (int i = 0; i < 4; i++)
            box3(cx + (i & 1 ? 2.72f : -2.72f), .1f, cz + (i & 2 ? 2.72f : -2.72f), .13f, 2.56f, .13f, BEAMS);
        for (int s = 0; s < 4; s++) {
            float a = turn + PI / 2 * s;
            Wall w = {{cx + 2.76f * sinf(a), 0, cz + 2.76f * cosf(a)}, sinf(a), cosf(a)};
            panel4(&w, 0, 2.42f, .04f, 2.7f, .18f, BEAMS);
            for (int i = -1; i <= 1; i += 2) {
                float u = s ? 1.25f * i : 1.75f * i;
                panel4(&w, u, .92f, .04f, .56f, 1.06f, BEAMS);
                int first = nv;
                panel4(&w, u, 1, .055f, .46f, .9f, 0xffe6a4);
                aglow(first);
                panel4(&w, u, 1.42f, .065f, .46f, .05f, BEAMS);
                panel4(&w, u, 1, .065f, .03f, .9f, BEAMS);
                panel4(&w, u, .74f, .09f, .6f, .16f, shade(roof, .8f)); // A window box
                for (int j = 0; j < 4; j++)
                    ball(off(&w, u - .42f + .28f * j, .95f, .14f), .085f, gay[(j + s + 2 * k) % 6]);
            }
        }
        panel4(&f, 0, .1f, -.06f, .72f, 2.02f, BEAMS); // The door
        panel4(&f, 0, .1f, -.045f, .6f, 1.9f, shade(roof, .9f));
        panel4(&f, 0, 1.3f, -.03f, .2f, .42f, 0xffe6a4);
        ball(off(&f, .44f, 1, .02f), .055f, BRASSY);
        // The ridge runs away from the door
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 6; i++) {
                float u0 = 3.45f - .575f * i, u1 = u0 - .575f, y0 = 2.36f + .34f * i, y1 = y0 + .34f + (i < 5 ? .05f : 0);
                quad(off(&f, s * u0, y0, .45f), off(&f, s * u1, y1, .45f), off(&f, s * u1, y1, -6.2f), off(&f, s * u0, y0, -6.2f), shade(k ? roof : blend(roof, TINNISH, .22f), (s > 0 ? 1 : .84f) * (i % 2 ? 1.05f : .95f)));
            }
        for (int e = 0; e < 2; e++) { // Both ends
            float d = e ? -5.68f : -.13f;
            tri(off(&f, -2.76f, 2.6f, d), off(&f, 2.76f, 2.6f, d), off(&f, 0, 4.2f, d), shade(DAUB, .94f));
            limb(off(&f, -3.4f, 2.3f, e ? -6.2f : .45f), off(&f, 0, 4.42f, e ? -6.2f : .45f), .08f, .08f, 4, BEAMS);
            limb(off(&f, 3.4f, 2.3f, e ? -6.2f : .45f), off(&f, 0, 4.42f, e ? -6.2f : .45f), .08f, .08f, 4, BEAMS);
        }
        limb(off(&f, 0, 4.4f, .5f), off(&f, 0, 4.4f, -6.25f), .09f, .09f, 5, shade(roof, .7f));
        V c = off(&f, 1.5f, 3.1f, -4.2f);
        box3(c.x, c.y, c.z, .3f, 1.5f, .3f, OLDSTONE);
        box3(c.x, c.y + 1.5f, c.z, .37f, .12f, .37f, shade(OLDSTONE, 1.15f));
        // Something over the door that says whose it is
        V m = off(&f, 0, 3.1f, -.06f);
        if (k == 0) { // A basket
            limb((V){m.x, m.y - .16f, m.z}, (V){m.x, m.y + .1f, m.z}, .16f, .25f, 9, 0xd9a45a);
            limb((V){m.x, m.y + .1f, m.z}, (V){m.x, m.y + .14f, m.z}, .27f, .27f, 9, 0xb07a3c);
        } else if (k == 1) { // Two oars, crossed
            for (int s = -1; s <= 1; s += 2) {
                limb(off(&f, -.5f * s, 2.75f, -.04f), off(&f, .42f * s, 3.45f, -.04f), .03f, .03f, 5, HONEYPINE);
                limb(off(&f, .42f * s, 3.45f, -.04f), off(&f, .6f * s, 3.6f, -.04f), .09f, .07f, 4, 0xcf4f3c);
            }
        } else { // A fish, in glass
            int first = nv;
            limb(off(&f, -.3f, 3.1f, -.05f), off(&f, .12f, 3.1f, -.05f), .06f, .17f, 7, 0x8fe4e0);
            limb(off(&f, .12f, 3.1f, -.05f), off(&f, .4f, 3.1f, -.05f), .17f, .03f, 7, 0x8fe4e0);
            tri(off(&f, -.28f, 3.1f, -.05f), off(&f, -.5f, 3.27f, -.05f), off(&f, -.5f, 2.93f, -.05f), 0xf0b83c);
            aglow(first);
        }
        if (k == 1) // The slope, for getting boats in and out
            for (int i = 0; i < 6; i++)
                box3(cx - .9f, -.16f - .11f * i, cz - 3.2f - .42f * i, .9f, .1f, .22f, i % 2 ? PLANKY : PLANKDIM);
    }
    stillKeep(still + k);
live:
    if (!raised(p, k))
        return;
    V c = off(&f, 1.5f, 4.8f, -4.2f);
    for (int i = 0; i < 4; i++) { // Somebody's got the kettle on
        float u = fmodf(t * .16f + i * .25f + .1f * k, 1);
        ball((V){c.x + .5f * u + .12f * sinf(t + i), c.y + 1.7f * u, c.z + .2f * u}, .1f + .17f * u * (1 - .7f * u), blend(0xfff6ea, 0xb8d4dc, u));
    }
    if (k == 0 && granted(p, ETTA_WISH)) // Ticking
        for (int i = 0; i < 3; i++) {
            float u = fmodf(t * .5f + i / 3.f, 1);
            int first = nv;
            ball(off(&f, 1.4f - .9f * i, 3.5f + .3f * i + .5f * u, -1 - 1.3f * i), .05f * (1 - u) + .004f, 0xfff0a0);
            aglow(first);
        }
}
// Trumpet. She's a goose, and she knows it.
static void goose(V m, float yaw, float t, float step, bool swims, int carries) {
    Stand q = {m, sinf(yaw), cosf(yaw), 1, 1};
    float bob = swims ? .02f * sinf(t * 2.2f) - .13f : .015f * fabsf(sinf(step)), up = .38f + bob, look = .05f * sinf(t * .9f);
    if (!swims)
        for (int k = -1; k <= 1; k += 2) {
            float go = .1f * sinf(step + (k > 0 ? PI : 0));
            part(&q, (V){.09f * k, up - .06f, 0}, (V){.1f * k, .03f, go}, .028f, .022f, 5, 0xf08a34);
            part(&q, (V){.1f * k, .025f, go - .03f}, (V){.1f * k, .02f, go + .13f}, .03f, .07f, 4, 0xf08a34);
        }
    part(&q, (V){0, up + .02f, -.27f}, (V){0, up + .06f, .02f}, .13f, .215f, 9, SWANNY);
    part(&q, (V){0, up + .06f, .02f}, (V){0, up + .13f, .25f}, .215f, .11f, 9, SWANNY);
    part(&q, (V){0, up + .04f, -.24f}, (V){0, up + .17f, -.44f}, .11f, .02f, 6, 0xf0ece0);
    for (int k = -1; k <= 1; k += 2) { // Wings, folded, or nearly
        float flap = step ? .1f * fabsf(sinf(step * 1.4f)) : 0;
        part(&q, (V){(.17f + .4f * flap) * k, up + .11f + flap, .12f}, (V){(.1f + flap) * k, up + .12f, -.36f}, .1f, .02f, 6, 0xe4e0d4);
    }
    V neck = {look * .4f, up + .42f, .33f}, head = {look, up + .66f, .32f};
    part(&q, (V){0, up + .12f, .2f}, neck, .1f, .062f, 7, SWANNY);
    part(&q, neck, head, .062f, .06f, 7, SWANNY);
    part(&q, (V){head.x, head.y - .01f, head.z - .05f}, (V){head.x, head.y, head.z + .09f}, .085f, .07f, 8, SWANNY);
    part(&q, (V){head.x, head.y - .02f, head.z + .09f}, (V){head.x, head.y - .04f, head.z + .23f}, .05f, .022f, 6, 0xf08a34);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){head.x + .066f * k, head.y + .025f, head.z + .05f}, (V){head.x + .078f * k, head.y + .025f, head.z + .055f}, .02f, .017f, 5, INKY);
    V b = {head.x, head.y - .05f, head.z + .2f};
    if (carries == 1) { // Not a stick
        part(&q, (V){b.x - .2f, b.y, b.z}, (V){b.x, b.y, b.z}, .02f, .07f, 6, 0x8fb8d0);
        part(&q, (V){b.x, b.y, b.z}, (V){b.x + .2f, b.y, b.z}, .07f, .015f, 6, 0x8fb8d0);
        part(&q, (V){b.x + .18f, b.y, b.z}, (V){b.x + .28f, b.y, b.z}, .012f, .07f, 4, 0x6f9cb8);
    } else if (carries == 2) { // Not a stick either
        part(&q, b, (V){b.x, b.y - .2f, b.z + .02f}, .045f, .045f, 6, 0xcf4f3c);
        part(&q, (V){b.x, b.y - .2f, b.z + .02f}, (V){b.x + .13f, b.y - .23f, b.z + .02f}, .05f, .04f, 6, 0xfff0d4);
    } else if (carries == 3)
        part(&q, (V){b.x - .3f, b.y, b.z}, (V){b.x + .3f, b.y + .02f, b.z}, .025f, .02f, 5, 0x8a5a3c);
}
static const V gooseHome = {2.5f, 0, 6.75f}, gooseSwim = {5.7f, LAKE_LEVEL, -4.4f};
static void trumpet(const Game *g, float t) {
    int n = g->osier.thrown;
    if (!n) {
        contact(OSIER_TOWN, gooseHome.x, gooseHome.z, .32f, .3f, 130);
        float home = PI + .3f * sinf(t * .4f), near = dist(g->p.x - gooseHome.x, g->p.z - gooseHome.z);
        noteFace(g, GOOSE_FACE, gooseHome, true);
        goose(gooseHome, near < 4 ? atan2f(g->p.x - gooseHome.x, g->p.z - gooseHome.z) : home, t, 0, false, granted(&g->p, OLLO_WISH) || !g->osier.tries ? 3 : 0);
        return;
    }
    // Up the square, off the edge, and a good deal of splashing
    static const V way[] = {{2.5f, 0, 6.75f}, {3.3f, 0, 3.2f}, {3.5f, 0, 1}, {4.6f, LAKE_LEVEL, -.6f}, {5.7f, LAKE_LEVEL, -4.4f}};
    if (n < STICK_FLIES) {
        float u = n / (float)STICK_FLIES, a = t * 14;
        V from = {2.5f, 1.2f, 5.6f}, m = {from.x + (gooseSwim.x - from.x) * u, from.y + (gooseSwim.y - from.y) * u + 3.2f * u * (1 - u), from.z + (gooseSwim.z - from.z) * u};
        limb((V){m.x - .28f * cosf(a), m.y - .28f * sinf(a), m.z}, (V){m.x + .28f * cosf(a), m.y + .28f * sinf(a), m.z}, .028f, .022f, 5, 0x8a5a3c);
        goose(gooseHome, atan2f(gooseSwim.x - 2.5f, gooseSwim.z - 6.75f), t, 0, false, 0);
        return;
    }
    float u = (n - STICK_FLIES) / (float)(GOOSE_BRINGS - STICK_FLIES);
    bool back = u > .5f;
    float v = clamp(back ? (1 - u) * 2.3f : u * 2.3f, 0, 1) * (COUNT(way) - 1);
    int i = clamp((int)v, 0, COUNT(way) - 2);
    float w = v - i;
    V a = way[i], b = way[i + 1], m = {a.x + (b.x - a.x) * w, a.y + (b.y - a.y) * w, a.z + (b.z - a.z) * w};
    float yaw = atan2f(b.x - a.x, b.z - a.z) + (back ? PI : 0);
    int kind = granted(&g->p, OLLO_WISH) ? 3 : 1 + g->osier.tries % GOOSE_TRIES;
    goose(m, yaw, t, m.y > -.2f ? n * .5f : 0, m.y <= -.2f, back ? kind : 0);
    if (m.y < -.1f) // Splash
        for (int k = 0; k < 5; k++) {
            float s = fmodf(t * 1.9f + k * .2f, 1), r = .3f + .5f * s;
            ball((V){m.x + r * sinf(k * 2.4f), LAKE_LEVEL + .55f * s * (1 - s) * 4 * .5f, m.z + r * cosf(k * 2.4f)}, .045f * (1 - s) + .004f, 0xe4f6fa);
        }
}
static void swan(float t) { // She's going round the lake, and she won't be hurried
    float a = t * .05f, x = 17.5f + 1.7f * sinf(a), z = 21 + 1.2f * cosf(a);
    for (int k = 0; k < 3; k++) {
        float b = a - .55f * k, s = k ? .4f : 1;
        Stand q = {{k ? 17.5f + 1.7f * sinf(b) : x, LAKE_LEVEL + .012f * sinf(t * 1.6f + k), k ? 21 + 1.2f * cosf(b) : z}, sinf(b + PI / 2), cosf(b + PI / 2), s, 1};
        Color c = k ? 0xc9c4bc : 0xffffff;
        part(&q, (V){0, .12f, -.42f}, (V){0, .2f, .05f}, .14f, .3f, 9, c);
        part(&q, (V){0, .2f, .05f}, (V){0, .26f, .42f}, .3f, .1f, 9, c);
        part(&q, (V){0, .3f, -.2f}, (V){0, .42f, -.55f}, .2f, .02f, 6, c);
        part(&q, (V){0, .26f, .36f}, (V){0, .62f, .52f}, .09f, .06f, 6, c);
        part(&q, (V){0, .62f, .52f}, (V){0, .98f, .4f}, .06f, .05f, 6, c);
        part(&q, (V){0, .97f, .38f}, (V){0, .93f, .56f}, .08f, .05f, 7, c);
        part(&q, (V){0, .93f, .56f}, (V){0, .88f, .72f}, .045f, .015f, 5, 0xf08a34);
    }
}
static void feathers(const Game *g, float t) {
    for (int k = 0; k < SWAN_FEATHERS; k++) {
        const Site *s = sites + SWAN_FEATHER + k;
        if (!siteStands(g, SWAN_FEATHER + k) || !inView(s->x, s->z, 1))
            continue;
        float a = .5f * sinf(t * .5f + k * 2) + k, y = LAKE_LEVEL + .09f + .02f * sinf(t * 1.7f + k);
        Stand q = {{s->x, y, s->z}, sinf(a), cosf(a), 1.5f, 1};
        int first = nv;
        for (int i = 0; i < 4; i++) {
            float z0 = -.26f + .13f * i, z1 = z0 + .13f, w0 = .02f + .07f * sinf(PI * i / 4.f), w1 = .02f + .07f * sinf(PI * (i + 1) / 4.f), h = .05f * i * i * .25f;
            quad(in(&q, -w0, h, z0), in(&q, w0, h, z0), in(&q, w1, h + .02f, z1), in(&q, -w1, h + .02f, z1), i % 2 ? 0xffffff : 0xe8f0f4);
        }
        aglow(first);
    }
}
static void plates(const Game *g, float t) {
    static const int right[SUN_PLATES] = {2, 1, 3};
    int lit = platesLit(g);
    bool all = granted(&g->p, NELL_WISH);
    for (int k = 0; k < SUN_PLATES; k++) {
        Point m = plateStands[k];
        if (!inView(m.x, m.z, 1.5f))
            continue;
        float a = .7f + k * 1.3f + ((all ? right[k] : g->osier.turned[k]) - right[k]) * PI / 2, s = sinf(a), c = cosf(a);
        Point to = k < SUN_PLATES - 1 ? plateStands[k + 1] : (Point){1.6f, -13.6f};
        if ((all || g->osier.turned[k] == right[k]))
            a = atan2f(to.x - m.x, to.z - m.z), s = sinf(a), c = cosf(a);
        V o = {m.x, 1.28f, m.z};
        limb((V){o.x - .03f * s, o.y, o.z - .03f * c}, (V){o.x + .03f * s, o.y, o.z + .03f * c}, .44f, .44f, 14, k < lit ? 0xfff0b0 : TINNISH);
        limb((V){o.x + .03f * s, o.y, o.z + .03f * c}, (V){o.x + .05f * s, o.y, o.z + .05f * c}, .34f, .3f, 14, k < lit ? 0xfffbe0 : 0xe4eef2);
    }
    int first = nv;
    bool sun = day > .55f; // They're only plates at night
    if (sun && lit == SUN_PLATES)
        glowPool(OSIER_TOWN, 1.6f, -13.6f, 1.5f, 170, 0xffe98a);
    for (int k = 0; k < lit && sun; k++) { // It goes from one to the next, like a ball
        Point a = plateStands[k], b = k < SUN_PLATES - 1 ? plateStands[k + 1] : (Point){1.6f, -13.6f};
        limb((V){a.x, 1.28f, a.z}, (V){b.x, k < SUN_PLATES - 1 ? 1.28f : .06f, b.z}, .035f, .035f, 5, 0xffe98a);
        for (int i = 0; i < 3; i++) {
            float u = fmodf(t * .4f + i / 3.f, 1);
            ball((V){a.x + (b.x - a.x) * u, k < SUN_PLATES - 1 ? 1.28f : 1.28f - 1.2f * u, a.z + (b.z - a.z) * u}, .07f, 0xfffbe0);
        }
    }
    aglow(first);
}
static void moths(const Game *g, float t) {
    for (int k = 0; k < MOTH_LAMPS; k++) {
        float x = lampPosts[k].x, z = lampPosts[k].z;
        if (!inView(x, z, 1.5f))
            continue;
        bool lit = mothLit(g, k);
        int first = nv;
        box3(x, 1.78f, z, .11f, .28f, .11f, lit ? 0xffd98a : 0x6a7486);
        if (lit)
            aglow(first);
        if (!lit)
            continue;
        glowPool(OSIER_TOWN, x, z, 2.1f, 110, 0xffc45c);
        if (dist(x - eye.x, z - eye.z) < 2.6f) // Not in your eye
            continue;
        float a = t * 1.3f + k * 2, r = .34f + .08f * sinf(t * 2 + k), flap = .11f * sinf(t * 17 + k);
        V m = {x + r * sinf(a), 1.95f + .12f * sinf(t * 1.9f + k), z + r * cosf(a)}, f = {.07f * cosf(a), 0, -.07f * sinf(a)}, w = {.13f * sinf(a), flap, .13f * cosf(a)};
        for (int s = -1; s <= 1; s += 2)
            tri((V){m.x + f.x, m.y, m.z + f.z}, (V){m.x - f.x, m.y, m.z - f.z}, (V){m.x + s * w.x, m.y + w.y, m.z + s * w.z}, 0xfff0d0);
    }
}
static Color hullTone(const Save *p) {
    return hullInk[hullColor(p)];
}
// Pointed at the front, and square at the back
void rowBoat(V at, float yaw, float lean, Color paint, bool stripe) {
    enum { RIBS = 6 };
    static const float z[RIBS] = {-1.35f, -.7f, .1f, .8f, 1.3f, 1.7f}, wide[RIBS] = {.46f, .62f, .66f, .52f, .28f, .02f}, rim[RIBS] = {.4f, .35f, .34f, .39f, .47f, .58f};
    Stand q = {at, sinf(yaw), cosf(yaw), 1, 1};
#define RIB(i, k, low) in(&q, (k) * wide[i] * ((low) ? .66f : 1), ((low) ? -.16f : rim[i]) + (k) * wide[i] * lean, z[i] * ((low) ? .94f : 1))
    for (int i = 0; i < RIBS - 1; i++)
        for (int k = -1; k <= 1; k += 2) {
            Color c = shade(paint, k > 0 ? 1 : .86f);
            quad(RIB(i, k, 0), RIB(i + 1, k, 0), RIB(i + 1, k, 1), RIB(i, k, 1), c);
            limb(RIB(i, k, 0), RIB(i + 1, k, 0), .045f, .045f, 5, stripe ? 0x4a82c4 : HONEYPINE);
        }
    quad(RIB(0, -1, 0), RIB(0, 1, 0), RIB(0, 1, 1), RIB(0, -1, 1), shade(paint, .94f));
    limb(RIB(0, -1, 0), RIB(0, 1, 0), .045f, .045f, 5, HONEYPINE);
    for (int i = 0; i < RIBS - 1; i++) // The floor
        quad(in(&q, -.8f * wide[i], .02f, z[i]), in(&q, .8f * wide[i], .02f, z[i]), in(&q, .8f * wide[i + 1], .02f, z[i + 1]), in(&q, -.8f * wide[i + 1], .02f, z[i + 1]), shade(PLANKY, .84f + .06f * (i % 2)));
    static const float seats[2] = {-.15f, -1.05f};
    for (int i = 0; i < 2; i++) {
        float w = i ? .5f : .6f;
        for (int e = 0; e < 2; e++)
            quad(in(&q, -w, .27f - .05f * e, seats[i] - .14f), in(&q, w, .27f - .05f * e, seats[i] - .14f), in(&q, w, .27f - .05f * e, seats[i] + .14f), in(&q, -w, .27f - .05f * e, seats[i] + .14f), shade(HONEYPINE, 1 - .2f * e));
    }
    // A lantern on the front, for getting home by
    V p = in(&q, 0, .56f, 1.5f), top = in(&q, 0, 1, 1.56f);
    limb(p, top, .02f, .018f, 4, INKY);
    int first = nv;
    ball(top, .075f, 0xffd98a);
    aglow(first);
#undef RIB
}
static void myOar(V at, float yaw, float side, float swing, float dip, const V *hand) {
    Stand q = {at, sinf(yaw), cosf(yaw), 1, 1};
    V lock = in(&q, .64f * side, .42f, .05f), blade = in(&q, 1.75f * side, .16f - .5f * dip, .05f + .75f * swing), grip = hand ? *hand : in(&q, .2f * side, .5f + .2f * dip, .05f - .3f * swing);
    limb(grip, lock, .026f, .03f, 5, HONEYPINE);
    V neck = {lock.x + .7f * (blade.x - lock.x), lock.y + .7f * (blade.y - lock.y), lock.z + .7f * (blade.z - lock.z)};
    limb(lock, neck, .03f, .026f, 5, HONEYPINE);
    limb(neck, blade, .04f, .1f, 4, 0xf6f2e4);
}
static void inTheBoat(const Game *g, V at, float t) {
    static Game you;
    const Lakeside *n = &g->osier;
    Stand q = {at, sinf(n->yaw), cosf(n->yaw), 1, 1};
    V feet = in(&q, 0, .02f, -.05f);
    you.p = g->p;
    you.p.x = feet.x, you.p.z = feet.z;
    you.p.riding = you.p.weapon = 0;
    you.page = PLAY;
    you.sitting = true;
    you.opt = g->opt;
    you.tick = g->tick;
    you.poseTime = g->poseTime;
    // You sit backward to row. It's the only way it works, and you can see where you've been.
    Manners m = {.face = n->yaw + PI, .weight = 1, .habit = HANDS_TOGETHER, .who = -1, .carry = -1, .sway = .05f * sinf(n->oar), .nod = .08f * cosf(n->oar)};
    guestManners = &m;
    traveler(&you, feet, n->yaw + PI);
    guestManners = NULL;
    float side[2];
    for (int k = 0; k < 2; k++)
        side[k] = (handsNow[k].x - at.x) * cosf(n->yaw) - (handsNow[k].z - at.z) * sinf(n->yaw);
    int right = side[1] > side[0];
    for (int s = -1; s <= 1; s += 2)
        myOar(at, n->yaw, s, sinf(n->oar), fmaxf(0, cosf(n->oar)), handsNow + (s > 0 ? right : !right));
    if (fabsf(n->speed) > .012f) // What you leave behind you
        for (int k = 0; k < 6; k++) {
            float u = fmodf(t * .8f + k / 6.f, 1), w = .5f + 1.1f * u;
            for (int s = -1; s <= 1; s += 2) {
                V a = in(&q, s * w * .55f, .045f, -1.3f - 2.2f * u), b = in(&q, s * w * .8f, .045f, -1.55f - 2.2f * u), c = in(&q, s * w * .72f, .045f, -1.2f - 2.2f * u);
                a.y = b.y = c.y = LAKE_LEVEL + .04f;
                tri(a, b, c, blend(0xe4f6fa, LAKEBLUE, u));
            }
        }
}
static void mooring(const Game *g, float t) {
    for (int k = -1; k <= 1; k += 2)
        taper(MOOR_X + .8f * k, -1.4f, -1.2f, .09f, .08f, 1.9f, 6, PILE);
    if (!(g->p.lake & MY_BOAT))
        return;
    const Lakeside *n = &g->osier;
    bool out = rowing(g);
    V at = {out ? n->x : MOOR_X, LAKE_LEVEL + .1f + .025f * sinf(t * 1.5f), out ? n->z : MOOR_Z - .15f};
    float yaw = out ? n->yaw : PI / 2 + .04f * sinf(t * .7f);
    if (!inView(at.x, at.z, 2.5f))
        return;
    rowBoat(at, yaw, (out ? n->lean : 0) + .03f * sinf(t * 1.1f), hullTone(&g->p), hullColor(&g->p) == 6);
    if (out)
        inTheBoat(g, at, t);
    else {
        for (int s = -1; s <= 1; s += 2) { // Oars in
            Stand q = {at, sinf(yaw), cosf(yaw), 1, 1};
            limb(in(&q, .3f * s, .32f, -1.2f), in(&q, .26f * s, .32f, .7f), .028f, .028f, 5, HONEYPINE);
            limb(in(&q, .26f * s, .32f, .7f), in(&q, .24f * s, .34f, 1.05f), .04f, .09f, 4, 0xf6f2e4);
        }
        limb((V){MOOR_X + .8f, .35f, -1.2f}, (V){at.x + 1.5f, at.y + .5f, at.z}, .018f, .018f, 4, 0xe0c08a);
    }
}
// Everybody home. Six pages of it, and a seat for everybody who wants one.
static void homecoming(const Game *g, float t) {
    int page = g->osier.page;
    float in_ = clamp(g->osier.turning / 260.f, 0, 1), ease = in_ * in_ * (3 - 2 * in_);
    if (page == 1) {
        V at = {19 - 7.4f * ease, LAKE_LEVEL + .1f, -6.4f + 2.6f * ease};
        rowBoat(at, -1.35f, .02f * sinf(t), 0x8a5aa0, false);
        for (int s = -1; s <= 1; s += 2)
            myOar(at, -1.35f, s, sinf(t * 2.4f), fmaxf(0, cosf(t * 2.4f)), NULL);
        Stand q = {at, sinf(-1.35f), cosf(-1.35f), 1, 1};
        visitor(g, STRANGER, in(&q, 0, .02f, -.05f), -1.35f, 0, true);
        figure(g, nellLook, in(&q, 0, .1f, .85f), -1.35f, 0, 161);
    } else {
        Guest standing = nellLook;
        standing.outfit = 0;
        bool hop = page == 4;
        V nell = page < 3 ? (V){8.8f, 0, .6f} : hop ? (V){-.7f, .16f * fabsf(sinf(t * 4)), 3.2f} : (V){-.7f, 0, 4.2f};
        guestHeight = 1;
        figure(g, standing, nell, page == 2 ? 2.4f : PI, 0, 161);
        if (hop)
            for (int s = -1; s <= 1; s += 2) // One for each foot
                contact(OSIER_TOWN, nell.x + .5f * s, nell.z + .45f, .24f, .6f, 190);
        visitor(g, STRANGER, page < 3 ? (V){10.6f, 0, 2.3f} : (V){-2, 0, 5.1f}, PI, 0, false);
    }
    bool shore = page < 3;
    visitor(g, JORY, shore ? (V){9.6f, 0, page == 1 ? .4f : 1.5f} : (V){.7f, 0, 4.2f}, page == 2 ? 2.5f : PI, 0, false);
    visitor(g, EDA, shore ? (V){7.2f, 0, 4.2f} : (V){1.9f, 0, 5}, PI, 0, false);
    if (page >= 5) { // Seven, and one more
        for (int k = 0; k <= WISHES; k++) {
            if (k == WISHES && page == 5 && in_ < .45f)
                break;
            float a = k * 2.399f + .1f * t, r = 1.2f + .28f * k, x = -4.8f + r * sinf(a) * .7f, z = -4.4f + .55f * r * cosf(a);
            V m = {x, LAKE_LEVEL + .05f + .02f * sinf(t * 1.4f + k), z};
            taper(m.x, m.y, m.z, .2f, .24f, .07f, 7, 0xb8784a);
            int first = nv;
            taper(m.x, m.y + .07f, m.z, .15f, .12f, .26f, 6, k < WISHES ? wishInk[k] : 0xffffff);
            aglow(first);
            for (int i = 0; i < 2; i++) { // And in the water
                float w = .12f - .04f * i;
                quad((V){m.x - w, LAKE_LEVEL + .03f, m.z - .3f - .22f * i}, (V){m.x + w, LAKE_LEVEL + .03f, m.z - .3f - .22f * i}, (V){m.x + w, LAKE_LEVEL + .03f, m.z - .42f - .22f * i}, (V){m.x - w, LAKE_LEVEL + .03f, m.z - .42f - .22f * i}, blend(k < WISHES ? wishInk[k] : 0xffffff, LAKEBLUE, .45f + .2f * i));
            }
        }
    }
}
void osierScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    lake(t);
    shoreHood(g);
    if (g->page == GREEN_PAGE) {
        if (g->green.mode == STAGE_ENCORE || g->green.mode == STAGE_RILL) {
            // Same coat and height as on the two jetties.
            float rhythm = sinf(g->green.time * .087f);
            rowBoat((V){-7.56f, LAKE_LEVEL + .143f, -8.1f}, 1.157f, .04f * rhythm, 0x9a4149, true);
            rowBoat((V){-3.28f, LAKE_LEVEL + .16f, -7.7f}, -1.066f, -.052f * rhythm, 0x376c91, true);
            figure(g, rillLook, (V){-6.439f, 0, -12.041f}, 2.248f, 0, 158);
            figure(g, rueLook, (V){-3.511f, 0, -11.991f}, -2.505f + .236f * rhythm, 0, 159);
        }
        return;
    }
    for (int k = 0; k < SUNK_ROOFS; k++)
        sunkenRoof(k, t);
    for (int k = 0; k < LAKE_HOUSES; k++)
        lakeHouse(p, k, t);
    plates(g, t);
    moths(g, t);
    feathers(g, t);
    swan(t);
    mooring(g, t);
    if (inView(-2.5f, 7.5f, 2)) // Seven wishes, and a tick for each that's come true
        for (int k = 0; k < WISHES; k++) {
            float y = 1.62f - .125f * k;
            bool yes = granted(p, k);
            quad((V){-3.22f, y, 7.437f}, (V){-2.05f - .12f * (k % 3), y, 7.437f}, (V){-2.05f - .12f * (k % 3), y + .055f, 7.437f}, (V){-3.22f, y + .055f, 7.437f}, yes ? 0x3f7a4a : 0x8a6a4c);
            if (yes) {
                limb((V){-1.88f, y + .03f, 7.43f}, (V){-1.84f, y - .01f, 7.43f}, .014f, .014f, 3, 0x2f8a3c);
                limb((V){-1.84f, y - .01f, 7.43f}, (V){-1.76f, y + .09f, 7.43f}, .014f, .014f, 3, 0x2f8a3c);
            }
        }
    trumpet(g, t);
    if (homecomingOn(g)) {
        homecoming(g, t);
        figure(g, teaselLook, (V){-2.2f, 0, 2.2f}, .6f, 0, 157);
        figure(g, rillLook, (V){3, 0, 2.4f}, -.6f, 0, 158);
        figure(g, rueLook, (V){-1.5f, 0, 1.5f}, .5f, 0, 159);
        return;
    }
    figure(g, teaselLook, (V){-7.4f, 0, 2.85f}, .3f, 5, 157);
    figure(g, rillLook, (V){7.7f, 0, 2.85f}, -.4f, 5, 158);
    bool wings = granted(p, RUE_WISH);
    V rue = {-2.9f, wings ? .22f * fmaxf(0, sinf(t * 3.1f)) * fmaxf(0, sinf(t * .4f)) : 0, 1.55f};
    figure(g, rueLook, rue, .5f, 5, 159);
    if (wings && inView(rue.x, rue.z, 1.5f)) { // Real feathers. Homemade wings.
        float turn = dist(p->x - rue.x, p->z - rue.z) < 5 ? atan2f(p->x - rue.x, p->z - rue.z) : .5f, flap = .35f * sinf(t * 6) * (rue.y > .01f ? 1 : .25f);
        Stand q = {rue, sinf(turn), cosf(turn), 1, 1};
        for (int s = -1; s <= 1; s += 2)
            for (int i = 0; i < 4; i++)
                part(&q, (V){.09f * s, .82f - .03f * i, -.17f}, (V){(.52f - .07f * i) * s, 1.02f - .16f * i + flap * (1 - .15f * i), -.3f}, .035f, .055f, 4, i % 2 ? 0xe8f0f4 : 0xffffff);
    }
    if (granted(p, NELL_WISH) && p->z < -10 && !rowing(g)) // One for each foot
        for (int s = -1; s <= 1; s += 2)
            contact(OSIER_TOWN, p->x + .42f * s, p->z + .5f, .22f, .62f, 170);
}
bool osierCamera(const Game *g) {
    static const float shot[HOMECOMING_PAGES][6] = {{5.6f, 2.1f, 1.7f, 12.5f, .4f, -4}, {6.9f, 1.9f, -2.6f, 9.2f, .7f, 1.2f}, {-.2f, 2, -.4f, 0, .8f, 4.6f}, {-.6f, 1.6f, .3f, -.7f, .5f, 3.4f}, {.6f, 3.6f, 2.6f, -4.7f, -.4f, -4.2f}, {3.6f, 3.1f, -1.4f, -.8f, .5f, 4.6f}};
    if (rowing(g) && g->page != TITLE) { // High enough to see where you're going, with your face in the way of none of it
        const Lakeside *n = &g->osier;
        float turn = n->yaw, far = 4.6f;
        eye = (V){n->x - far * sinf(turn), 2.75f, n->z - far * cosf(turn)};
        yaw = turn;
        pitch = .36f;
        return true;
    }
    if (g->page == TALK && g->dialog == LAKE_AGAIN + 2) { // On your tummy
        eye = (V){0, 2.9f, -.15f};
        yaw = 0, pitch = 1.12f;
        return true;
    }
    if (!homecomingOn(g))
        return false;
    const float *s = shot[(int)clamp(g->osier.page - 1, 0, HOMECOMING_PAGES - 1)];
    eye = (V){s[0], s[1], s[2]};
    yaw = atan2f(s[3] - s[0], s[5] - s[2]);
    pitch = atan2f(s[1] - s[4], dist(s[3] - s[0], s[5] - s[2]));
    return true;
}

// ---- Indoors
static const Decor lakeDecor[LAKE_HOUSES] = {
    {0xf2e2c0, 0xa8643e, 0xfff4dc, 0xb88a58}, // The Tin House
    {0xc4e0ea, 0x3f6f94, 0xf6f0dc, 0xa88460}, // The Boat House
    {0xd4efe2, 0x3f8078, 0xfff6e0, 0xb0906a}  // The Glass House
};
static const Color lakeFlecks[LAKE_HOUSES] = {0xfaf0d8, 0xd6ecf4, 0xe4f8ee};
static void woven(V m, float r, float h, Color c, bool handle) {
    for (int i = 0; i < 4; i++)
        taper(m.x, m.y + h * i / 4, m.z, r * (.78f + .07f * i), r * (.8f + .07f * i), h / 4, 10, shade(c, i % 2 ? 1.08f : .9f));
    taper(m.x, m.y + h - .01f, m.z, r * 1.08f, r * 1.08f, .035f, 10, shade(c, .72f));
    for (int i = 0; handle && i < 5; i++) {
        float a = i * PI / 5, b = a + PI / 5;
        limb((V){m.x + r * cosf(a), m.y + h + r * 1.1f * sinf(a), m.z}, (V){m.x + r * cosf(b), m.y + h + r * 1.1f * sinf(b), m.z}, .022f, .022f, 4, shade(c, .8f));
    }
}
// A face on paper, pinned up. The nose is always the same nose.
static void pinnedFace(const Face *f, float u, float y, float lean, Color paper, Color hair, Color skin, Color line, bool plaits) {
#define ON(a, b, d) upon(f, u + (a) - lean * (b), y + (b) + lean * (a), d)
    quad(ON(-.32f, 0, .02f), ON(.32f, 0, .02f), ON(.32f, .84f, .05f), ON(-.32f, .84f, .05f), paper);
    quad(ON(.32f, 0, .02f), ON(.32f, 0, .005f), ON(.32f, .84f, .005f), ON(.32f, .84f, .05f), shade(paper, .7f));
    ball(ON(0, .8f, .06f), .035f, 0xc4574a);
    for (int k = -1; k <= 1; k += 2) {
        if (plaits)
            for (int i = 0; i < 3; i++)
                limb(ON(.19f * k + .015f * i * k, .4f - .09f * i, .04f), ON(.2f * k + .015f * i * k, .33f - .09f * i, .045f), .045f, .03f, 5, hair);
        else
            limb(ON(.16f * k, .42f, .04f), ON(.2f * k, .22f, .045f), .06f, .035f, 5, hair);
    }
    limb(ON(0, .46f, .035f), ON(0, .46f, .06f), .21f, .2f, 11, hair);
    limb(ON(0, .42f, .05f), ON(0, .42f, .075f), .17f, .16f, 11, skin);
    for (int k = -1; k <= 1; k += 2)
        limb(ON(.06f * k, .46f, .07f), ON(.06f * k, .46f, .082f), .02f, .018f, 6, line);
    limb(ON(0, .43f, .075f), ON(.035f, .385f, .11f), .018f, .03f, 5, shade(skin, .84f)); // This one
    for (int i = -1; i <= 1; i++)
        limb(ON(.03f * i - .02f, .325f + .012f * i * i, .078f), ON(.03f * i + .02f, .325f + .012f * i * i, .078f), .009f, .009f, 3, line);
    limb(ON(0, .05f, .035f), ON(0, .24f, .05f), .2f, .08f, 8, line);
#undef ON
}
static void tinRoom(void) {
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
    static const Color cane[] = {0xd9a45a, 0xc48a48, 0xe8c078, 0xb07a44, 0xd0b070};
    for (int i = 0; i < 24; i++) // Tin, all over the ceiling
        box3(-W + .25f + .5f * i, 4.55f, 0, .11f, .05f, D, i % 2 ? TINNISH : 0xa9bac4);
    for (int s = 0; s < 2; s++) { // Baskets, and baskets to put them in
        ledge(&north, 2.6f, 1.5f + 1 * s, 2.9f, OAK);
        for (int i = 0; i < 6; i++) {
            V m = upon(&north, .3f + .92f * i, 1.56f + 1 * s, .2f);
            woven(m, .24f + .05f * ((i + s) % 3), .3f + .08f * ((i * 2 + s) % 3), cane[(i * 3 + s) % 5], (i + s) % 2);
        }
    }
    for (int i = 0; i < 5; i++) { // Hung up, out of the way of the goose
        V m = {-3.8f + 1.9f * i, 3.1f - .25f * (i % 2), -2.2f + 1.1f * (i % 3)};
        limb((V){m.x, m.y + .6f, m.z}, (V){m.x, 4.5f, m.z}, .012f, .012f, 3, 0xe0c08a);
        woven(m, .3f, .34f, cane[(i + 2) % 5], true);
    }
    table(0, 2.35f, 1.15f, .62f, .78f, HONEYPINE);
    for (int k = 0; k < RODS; k++) { // Three tubs of willow, dyed
        static const V tub[RODS] = {{-4.7f, 0, 1.4f}, {-4.7f, 0, 2.95f}, {-2.3f, 0, 4.35f}};
        taper(tub[k].x, 0, tub[k].z, .3f, .36f, .5f, 10, OAK);
        taper(tub[k].x, .34f, tub[k].z, .37f, .375f, .07f, 10, rodInk[k]);
        for (int i = 0; i < 9; i++) {
            float a = i * 2.4f, r = .05f + .024f * i;
            limb((V){tub[k].x + r * sinf(a), .4f, tub[k].z + r * cosf(a)}, (V){tub[k].x + 1.9f * r * sinf(a), 1.35f + .12f * (i % 3), tub[k].z + 1.9f * r * cosf(a)}, .022f, .014f, 4, shade(rodInk[k], .85f + .07f * (i % 4)));
        }
    }
    pane(&east, -.4f, 0xd9705a);
    pane(&west, -2.6f, 0xd9705a);
    pinnedFace(&north, -1.15f, 1.7f, .03f, 0xead7ac, 0xd8d4d0, complexions[teaselLook.skin], 0x6b4a3a, false); // Etta, and the first basket she let Teasel finish
    ledge(&north, -2.05f, 1.72f, .4f, OAK);
    woven(upon(&north, -2.05f, 1.78f, .19f), .2f, .22f, 0xb98a5c, true);
    chair((V){1.9f, 0, 1.5f}, 0xe8b04c);
    box3(4.9f, 0, 3.5f, .7f, 1, .55f, 0x4a4456); // A stove, with a kettle
    box3(4.9f, .3f, 2.93f, .34f, .3f, .03f, 0xffa04a);
    limb((V){4.9f, 1, 3.8f}, (V){4.9f, 4.7f, 3.8f}, .12f, .12f, 7, 0x5a5468);
    teapot((V){4.7f, 1.02f, 3.35f}, 1, 0x5f9ae0, true);
    pot(-5.2f, -4, 1, 2);
    pot(5.2f, -4, .9f, 0);
    rug(0, -1.2f, 1.6f, 0xd9705a, 0xf6e4b0);
}
static void tinScene(const Game *g, float t) {
    const Lakeside *n = &g->osier;
    V m = {0, .8f, 2.35f};
    // The one that you're making. It gets taller as you go.
    int rows = n->long_ ? n->at : 0;
    taper(m.x, m.y, m.z, .3f, .32f, .05f, 12, 0xc48a48);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6;
        limb((V){m.x + .31f * sinf(a), m.y + .04f, m.z + .31f * cosf(a)}, (V){m.x + .4f * sinf(a), m.y + .8f + .02f * sinf(t * 1.5f + i), m.z + .4f * cosf(a)}, .013f, .009f, 3, 0xe8c078);
    }
    for (int i = 0; i < rows; i++)
        taper(m.x, m.y + .05f + .095f * i, m.z, .325f + .009f * i, .333f + .009f * i, .09f, 12, rodInk[n->weave[i]]);
    if (n->long_) { // What comes next, on a little rail
        limb((V){-.95f, 1.78f, 2.6f}, (V){.95f, 1.78f, 2.6f}, .025f, .025f, 5, OAKDARK);
        for (int k = -1; k <= 1; k += 2)
            limb((V){.95f * k, .8f, 2.6f}, (V){.95f * k, 1.8f, 2.6f}, .03f, .025f, 5, OAKDARK);
        for (int i = 0; i < n->long_; i++) {
            float x = (i - (n->long_ - 1) * .5f) * .29f;
            bool now = i == n->at;
            float s = now ? .105f + .012f * sinf(t * 4) : .085f;
            limb((V){x, 1.78f, 2.56f}, (V){x, 1.78f, 2.62f}, s, s, 8, i < n->at ? shade(rodInk[n->weave[i]], .45f) : rodInk[n->weave[i]]);
            if (now)
                tri((V){x - .06f, 2.04f, 2.58f}, (V){x + .06f, 2.04f, 2.58f}, (V){x, 1.94f, 2.58f}, 0xfff6dc);
        }
    }
    if (g->p.lake & BASKET_MADE) // Yours, in the window, right at the front
        woven((V){5.45f, 1.74f, .4f}, .2f, .26f, 0xe85a42, true);
}
static void boatRoom(void) {
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
    // Big doors at the back, not quite shut, and the lake in the crack
    slab(&north, -2.2f, 0, .02f, 2.1f, 3.3f, .06f, BEAMS);
    int first = nv;
    slab(&north, -2.2f, .1f, .09f, .22f, 3.1f, .02f, 0xbfe8f0);
    aglow(first);
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 4; i++)
            slab(&north, -2.2f + k * (.43f + .4f * i), .08f, .1f, .185f, 3.1f, .05f, shade(HONEYPINE, .84f + .09f * (i % 2)));
    for (int i = 0; i < 9; i++) // The slope
        box3(-2.2f, .02f, .7f + .46f * i, 1.25f, .035f, .13f, i % 2 ? PLANKDIM : PLANKY);
    for (int k = -1; k <= 1; k += 2)
        box3(-2.2f + 1.2f * k, .02f, 2.5f, .07f, .09f, 2.2f, OAKDARK);
    // The last one, on the rack. It's sold. They keep forgetting to come for it
    rowBoat((V){-2.75f, 1.95f, 4.2f}, PI / 2, 0, 0x59b6a6, true);
    for (int k = -1; k <= 1; k += 2) {
        const float x = -2.75f + .95f * k;
        box3(x, 1.2f, 4.93f, .07f, 1.15f, .05f, OAKDARK);
        limb((V){x, 1.9f, 4.95f}, (V){x, 1.93f, 3.75f}, .055f, .05f, 6, OAK);
        limb((V){x, 1.25f, 4.92f}, (V){x, 1.88f, 4.1f}, .04f, .04f, 5, OAKDARK);
        limb((V){x, 1.93f, 3.78f}, (V){x, 2.2f, 3.7f}, .045f, .04f, 5, OAK);
    }
    ledge(&east, 1.7f, 1.05f, 1.5f, OAK);
    for (int k = 0; k < HULL_COLORS; k++) { // Eight pots of paint
        V m = upon(&east, .46f + .355f * k, 1.1f, .17f);
        taper(m.x, m.y, m.z, .115f, .12f, .24f, 9, 0xb8c2cc);
        taper(m.x, m.y + .24f, m.z, .105f, .105f, .012f, 9, hullInk[k]);
        taper(m.x, m.y + .06f, m.z, .125f, .125f, .1f, 9, hullInk[k]);
    }
    for (int i = 0; i < 5; i++) { // Oars, in a row by size
        float z = -3.9f + .5f * i, h = 2 + .3f * i;
        limb((V){-5.8f, .1f, z}, (V){-5.82f, h, z}, .035f, .035f, 5, HONEYPINE);
        limb((V){-5.82f, h, z}, (V){-5.84f, h + .55f, z}, .06f, .1f, 4, gay[i]);
    }
    slab(&east, -1.4f, 1.15f, .03f, 1, .95f, .05f, OAKDARK);
    slab(&east, -1.4f, 1.22f, .08f, .92f, .8f, .02f, 0x3b4a5c);
    coil((V){4.9f, .05f, -3.7f}, .42f, 4, 0xe0c08a);
    coil((V){1.6f, .05f, 4.1f}, .36f, 5, 0xd0a86a);
    for (int k = 0; k < 2; k++) // A plank across two trestles
        for (int s = -1; s <= 1; s += 2)
            limb((V){3 + 1.3f * k, 0, 3.6f + .3f * s}, (V){3 + 1.3f * k, .78f, 3.6f}, .05f, .05f, 4, OAK);
    box3(3.65f, .78f, 3.6f, 1.2f, .07f, .24f, HONEYPINE);
    for (int i = 0; i < 7; i++) // Curls of wood
        taper(3 + .24f * i, 0, 3.1f + .3f * speckle(i), .1f, .06f, .07f, 5, 0xf0d2a0);
    pane(&west, 2.4f, 0x4a82c4);
    // A plan of a boat with a chimney, a slide and a place for a horse
    slab(&west, -1.4f, 1.5f, .03f, .8f, .95f, .02f, 0xf6ecd2);
    slab(&west, -1.4f, 1.72f, .055f, .52f, .16f, .012f, 0x4a82c4);
    slab(&west, -1.68f, 1.88f, .055f, .09f, .34f, .012f, 0xc4574a);
    slab(&west, -1.3f, 1.88f, .055f, .16f, .2f, .012f, 0x8a5a3c);
    for (int i = 0; i < 4; i++)
        slab(&west, -1.02f + .07f * i, 1.88f, .055f, .035f, .24f - .06f * i, .012f, 0xffc64a);
    for (int i = 0; i < 4; i++) { // Floats, and a net to lose them out of
        V m = {-4.1f + .42f * i, 3.35f - .12f * (i % 2), 4.75f};
        ball(m, .13f, gay[(i * 2) % 6]);
        if (i < 3)
            limb(m, (V){m.x + .42f, 3.35f - .12f * ((i + 1) % 2), 4.75f}, .016f, .016f, 3, 0xe0c08a);
    }
    rug(1.9f, -1.8f, 1.2f, 0x4a82c4, 0xf6ecd2);
}
static void boatScene(const Game *g, float t) {
    const Save *p = &g->p;
    bool mine = p->lake & MY_BOAT;
    // Yours, until it's yours. After that it's the spare, and it has no paint on it.
    rowBoat((V){-2.2f, .3f, 2.4f}, PI, 0, mine ? 0xd9b483 : 0xe0bd8c, false);
    for (int k = -1; k <= 1; k += 2)
        box3(-2.2f, .05f, 2.4f + .85f * k, .8f, .12f, .09f, OAKDARK);
    if (mine) { // Its picture, on the board: the color and the stripe
        Face east = inside(EAST_WALL, W, D);
        Color c = hullTone(p);
        slab(&east, -1.4f, 1.42f, .11f, .44f, .17f, .012f, c);
        slab(&east, -1.4f, 1.59f, .11f, .5f, .04f, .014f, hullColor(p) == 6 ? 0x4a82c4 : 0xf6f2e4);
        for (int i = 0; i < 5; i++)
            slab(&east, -2.1f + .35f * i, 1.33f + .02f * sinf(t * 2 + i), .1f, .13f, .025f, .012f, 0x7fc4e4);
        for (int i = 0; i < 3 + hullName(p) % 5; i++) // Its name, more or less
            slab(&east, -1.4f + .13f * (i - (2 + hullName(p) % 5) * .5f), 1.78f, .1f, .045f, .09f + .03f * (i % 2), .012f, 0xfff6e0);
    }
    int pick = mine ? hullColor(p) : -1;
    if (pick >= 0) {
        Face east = inside(EAST_WALL, W, D);
        V m = upon(&east, .46f + .355f * pick, 1.36f, .17f);
        limb((V){m.x, m.y, m.z}, (V){m.x - .1f, m.y + .3f, m.z + .04f}, .018f, .014f, 5, HONEYPINE);
    }
    float swing = .1f * sinf(t * .8f); // A lantern on a rope
    limb((V){1.9f, 4.4f, -1.8f}, (V){1.9f + swing, 3, -1.8f}, .015f, .015f, 3, 0xe0c08a);
    int first = nv;
    ball((V){1.9f + swing, 2.88f, -1.8f}, .14f, 0xffd98a);
    aglow(first);
}
static void overTheKitchen(void) {
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
    // The river. There's a lot of it.
    slab(&north, 0, .72f, .02f, 2.9f, 2.6f, .05f, OAKDARK);
    int first = nv;
    slab(&north, 0, .82f, .08f, 2.76f, 2.4f, .012f, 0xc4e8f0);
    slab(&north, 0, .82f, .095f, 2.76f, .95f, .012f, 0x58a8bc);
    for (int i = 0; i < 7; i++)
        slab(&north, -2.4f + .8f * i, 1.74f, i % 2 ? .124f : .11f, .42f, .16f + .13f * ((i * 3) % 4), .012f, i % 2 ? 0x7fae72 : 0x669a6c); // They overlap, so every other one is nearer
    for (int i = 0; i < 6; i++) // The river, going off round the hill
        slab(&north, -.2f + .22f * i * (i % 2 ? 1 : .6f), .95f + .13f * i, .11f, .9f - .12f * i, .03f, .012f, 0xb4e4ea);
    aglow(first);
    for (int i = -1; i <= 1; i++)
        slab(&north, 1.4f * i, .78f, .125f, .05f, 2.5f, .03f, OAKDARK);
    slab(&north, 0, 2.1f, .125f, 2.8f, .05f, .03f, OAKDARK);
    slab(&north, 0, .62f, .02f, 3.05f, .1f, .35f, HONEYPINE);
    for (int k = -1; k <= 1; k += 2)
        slab(&north, 3.15f * k, .5f, .1f, .28f, 3, .1f, 0xf0a868);
    // The floor with a kitchen under it
    box3(0, .004f, 1.2f, 1.92f, .03f, 1.32f, OAKDARK);
    quad((V){-1.8f, .04f, 0}, (V){1.8f, .04f, 0}, (V){1.8f, .04f, 2.4f}, (V){-1.8f, .04f, 2.4f}, 0x3f8296);
    for (int i = 0; i < 6; i++) // Flagstones, a long way down
        for (int j = 0; j < 4; j++)
            if ((i + j) % 2)
                quad((V){-1.8f + .6f * i, .043f, .6f * j}, (V){-1.2f + .6f * i, .043f, .6f * j}, (V){-1.2f + .6f * i, .043f, .6f * (j + 1)}, (V){-1.8f + .6f * i, .043f, .6f * (j + 1)}, 0x4a90a2);
    taper(-.35f, .045f, 1.25f, .72f, .72f, .004f, 12, 0x7a6a5c); // A round table, still laid
    for (int i = 0; i < 4; i++) {
        float a = i * PI / 2 + .5f;
        taper(-.35f + .47f * sinf(a), .051f, 1.25f + .47f * cosf(a), .15f, .15f, .003f, 9, 0xdcecec);
        taper(-.35f + 1.02f * sinf(a), .045f, 1.25f + 1.02f * cosf(a), .17f, .17f, .004f, 5, 0x6a5648);
    }
    taper(-.35f, .053f, 1.25f, .13f, .12f, .004f, 9, 0xd98a7a);
    for (int i = 0; i < 6; i++) // Stairs. They stop here.
        quad((V){1.1f, .046f, .2f + .3f * i}, (V){1.7f, .046f, .2f + .3f * i}, (V){1.7f, .046f, .44f + .3f * i}, (V){1.1f, .046f, .44f + .3f * i}, shade(0x8a98a4, .7f + .07f * i));
    for (int k = -1; k <= 1; k += 2)
        box3(.6f * k, .05f, 1.2f, .035f, .015f, 1.25f, OAKDARK);
    // Nell sat next to Rue at school. Rue at six, and Little Rue at six. Look at the noses
    pinnedFace(&north, -4.3f, 1.55f, -.03f, 0xe2cfa2, 0x6a4a3c, blend(complexions[rueLook.skin], 0xe2cfa2, .35f), 0x4a3028, true);
    pinnedFace(&north, -5.15f, 1.6f, .05f, 0xfbf6e8, hairDyes[rueLook.hair], complexions[rueLook.skin], 0x3f3a6a, true);
    slab(&west, 1, 1.72f, .02f, 2.1f, .16f, .06f, HONEYPINE); // Seven hooks, and one more
    for (int k = 0; k <= WISHES; k++) {
        float u = -.75f + .5f * k, y = k < WISHES ? 1.8f : 2.2f;
        V m = upon(&west, u, y, .08f);
        limb(m, (V){m.x + .13f, m.y + .04f, m.z}, .02f, .025f, 5, BRASSY);
    }
    V hat = upon(&west, -.75f + .5f * WISHES, 2.18f, .24f);
    taper(hat.x, hat.y, hat.z, .25f, .25f, .025f, 10, 0x3f4a7a);
    taper(hat.x, hat.y + .02f, hat.z, .15f, .13f, .2f, 9, 0x3f4a7a);
    pane(&east, -1.6f, 0xf0a868);
    ledge(&east, 1.4f, 1.45f, 1.3f, OAK); // Things that came up in the net
    static const Color cups[6] = {0x5f9ae0, 0xe87a5a, 0xfff6e0, 0x64a254, 0xf0c04a, 0xd99cf0};
    for (int i = 0; i < 6; i++) {
        V m = upon(&east, .35f + .42f * i, 1.51f, .16f);
        if (i % 3 == 1)
            bowl(m.x, m.y, m.z, .13f, cups[i], 0x8fdcf0);
        else
            taper(m.x, m.y, m.z, .08f, .11f, .2f + .04f * (i % 2), 8, cups[i]);
    }
    for (int i = 0; i < 4; i++) { // Four pictures of the same river, and it's different in every one
        static const Color sky[4] = {0xffc9d6, 0xbfe4f0, 0xf4b06a, 0xdfe8f4}, bank[4] = {0x8fc46a, 0x5f9a52, 0xc47a3c, 0xffffff};
        float u = .1f + .85f * i;
        slab(&east, u, 2.3f, .03f, .36f, .56f, .03f, OAKDARK);
        slab(&east, u, 2.34f, .065f, .32f, .48f, .012f, sky[i]);
        slab(&east, u, 2.34f, .08f, .32f, .24f, .012f, bank[i]);
        slab(&east, u + .06f, 2.34f, .095f, .09f, .22f, .012f, 0x58a8bc);
    }
    table(4.4f, 2.6f, .75f, .6f, .74f, HONEYPINE);
    teapot((V){4.4f, .8f, 2.6f}, 1.1f, 0x64a254, true);
    bowl(4.8f, .8f, 2.3f, .13f, 0xf6ecd2, 0xc9784a);
    pot(5.2f, -4, 1.1f, 1);
    pot(-5.2f, -4, .9f, 0);
    rug(2.6f, -2.2f, 1.2f, 0x64a254, 0xf6ecd2);
}
static void glassScene(const Game *g, float t) {
    const Save *p = &g->p;
    for (int k = 0; k < 3; k++) { // In at the top and out of the spout
        float a = t * (.5f + .13f * k) + k * 2.1f, x = .1f + (1.15f - .2f * k) * sinf(a), z = 1.2f + (.75f - .1f * k) * cosf(a), s = k ? .11f : .19f;
        float dx = cosf(a), dz = -sinf(a);
        Color c = k == 1 ? 0xffc64a : k ? 0xf08a6a : 0x9fb8c4;
        tri((V){x + s * dx, .062f + .002f * k, z + s * dz}, (V){x + .4f * s * dz, .062f + .002f * k, z - .4f * s * dx}, (V){x - .8f * s * dx, .062f + .002f * k, z - .8f * s * dz}, c);
        tri((V){x + s * dx, .062f + .002f * k, z + s * dz}, (V){x - .4f * s * dz, .062f + .002f * k, z + .4f * s * dx}, (V){x - .8f * s * dx, .062f + .002f * k, z - .8f * s * dz}, shade(c, .85f));
    }
    glowPool(GLASS_ROOM, 0, 1.2f, 2.6f + .1f * sinf(t * .9f), 70, 0x8fe4f0);
    Face west = inside(WEST_WALL, W, D);
    for (int k = 0; k < WISHES; k++) // A coat for each. They're only small.
        if (granted(p, k)) {
            V m = upon(&west, -.75f + .5f * k, 1.78f, .2f);
            taper(m.x, m.y - .72f, m.z, .19f, .1f, .68f, 7, wishInk[k]);
            for (int s = -1; s <= 1; s += 2)
                limb((V){m.x, m.y - .12f, m.z + .07f * s}, (V){m.x + .04f, m.y - .52f, m.z + .19f * s}, .05f, .055f, 5, shade(wishInk[k], .9f));
        }
    if (!granted(p, JORY_WISH))
        return;
    // Her chair, and then her
    V m = {1.5f, 0, 3.75f};
    float turn = PI + .35f;
    Stand q = {m, sinf(turn), cosf(turn), 1, 1};
    if (!(p->lake & ALL_HOME)) {
        chair(m, 0xd99cf0);
        return;
    }
    for (int s = -1; s <= 1; s += 2) // A better one, with arms
        part(&q, (V){.42f * s, .05f, -.2f}, (V){.42f * s, .62f, .2f}, .07f, .07f, 6, OAK);
    part(&q, (V){0, .2f, -.14f}, (V){0, .34f, .1f}, .4f, .36f, 8, 0xd99cf0);
    part(&q, (V){0, .3f, -.36f}, (V){0, 1.25f, -.44f}, .34f, .27f, 8, 0xc98ae4);
    figure(g, nellLook, in(&q, 0, .02f, .02f), PI + .35f, 5, 161);
    goose((V){.55f, 0, 3.55f}, -2.2f, t * .5f, 0, false, 0); // On her feet, more or less
}
void lakeRoom(int call) {
    static void (*const furnish[LAKE_HOUSES])(void) = {tinRoom, boatRoom, overTheKitchen};
    int k = call - FIRST_LAKE;
    roomShell(lakeDecor + k, W, D);
    papered(W, D, lakeDecor[k].wall, lakeFlecks[k]);
    doorway2(W, D, TIN_ROOM + k);
    furnish[k]();
}
void lakeScene(const Game *g, int call) {
    static void (*const live[LAKE_HOUSES])(const Game *, float) = {tinScene, boatScene, glassScene};
    int k = call - FIRST_LAKE;
    live[k](g, g->poseTime * DT);
    roomLamps(g->p.area, lakeDecor[k].panel);
}
