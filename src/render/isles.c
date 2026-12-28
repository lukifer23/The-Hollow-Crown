#include "interface.h"
#include "masonry.h"
#include "joinery.h"
#include "dungeon.h"
#include "frost.h"

// The first of the Starless Isles: nine bits of hillside that nobody told about
// falling, a house that is really a tea cozy, and some very bad hiding.
enum {
    MOSSBLUE = 0x4f8f9c, MOSSLIT = 0x79c3b8, MOSSDARK = 0x35667f, EARTHY = 0x6b5a86, EARTHDARK = 0x43396a, EARTHDEEP = 0x2d2850, GEM = 0xb49bff,
    COZYRED = 0xd9574a, COZYCREAM = 0xfaeed2, COZYBLUE = 0x4f8fc4, COZYGOLD = 0xf4c04a, STARGOLD = 0xffe071, NIGHTINK = 0x2b2450, CLOUDY = 0xb9b4ea
};
static const Color starInk[4] = {0xfff0a4, 0xffd98a, 0xffe071, 0xffc79a}; // The one on the stool, the sneezer, the high one and the giggler

static void aglow(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
static float rough(int i) {
    float v = sinf(i * 12.9898f + 4.1f) * 43758.547f;
    return v - floorf(v);
}
static V rim(const Islet *s, int k, int n, int i, float r, float y) { // One wobbly ring, the same wobble at every height
    float a = 2 * PI * k / n, w = 1 + .075f * sinf(3 * a + i * 1.7f) + .045f * sinf(7 * a + i);
    return (V){s->x + r * w * sinf(a), y, s->z + r * w * cosf(a)};
}
void skyStone(const Islet *s, int i, bool (*blocked)(float, float, float, float)) {
    static const float ring[][2] = {{1.02f, -.02f}, {1.05f, -.34f}, {.9f, -1.2f}, {.58f, -2.7f}, {.27f, -4.4f}, {.02f, -6}};
    static const Color side[] = {MOSSDARK, EARTHY, 0x584a78, EARTHDARK, EARTHDEEP};
    int n = s->r > 9 ? 32 : s->r > 5 ? 20 : s->r > 3.5f ? 16 : 12;
    float deep = .55f + .09f * s->r;
    V c = {s->x, 0, s->z};
    for (int k = 0; k < n; k++) {
        V a = rim(s, k, n, i, s->r * .62f, 0), b = rim(s, k + 1, n, i, s->r * .62f, 0), d = rim(s, k, n, i, s->r * 1.02f, -.02f), e = rim(s, k + 1, n, i, s->r * 1.02f, -.02f);
        tri(c, a, b, k % 2 ? MOSSBLUE : 0x559aa4);
        quad(a, d, e, b, k % 2 ? 0x5fa9ab : 0x68b3b0);
        for (int j = 0; j < COUNT(side); j++) {
            float r0 = ring[j][0] * s->r, r1 = ring[j + 1][0] * s->r, y0 = ring[j][1] * (j ? deep : 1), y1 = ring[j + 1][1] * deep;
            quad(rim(s, k, n, i, r0, y0), rim(s, k, n, i, r1, y1), rim(s, k + 1, n, i, r1, y1), rim(s, k + 1, n, i, r0, y0), shade(side[j], .86f + .26f * rough(k * 5 + j + i * 31)));
        }
    }
    int first = nv;
    for (int k = 0; k < 3 + (s->r > 3); k++) { // Something underneath that glows. It does it when nobody's looking, too.
        float a = rough(i * 7 + k) * 2 * PI, r = s->r * (.4f + .2f * rough(k + i));
        taper(s->x + r * sinf(a), -deep * 3.4f, s->z + r * cosf(a), .02f, .16f, deep * 1.2f, 5, k % 2 ? GEM : 0x8fe0ff);
    }
    aglow(first);
    for (int k = 0; k < (int)(s->r * 5); k++) { // Grass, combed upward
        float a = rough(i * 13 + k) * 2 * PI, r = s->r * sqrtf(rough(k * 3 + i)) * .93f, x = s->x + r * sinf(a), z = s->z + r * cosf(a);
        if (blocked(x, z, .1f, .5f))
            continue;
        float h = .16f + .16f * rough(k + 90);
        for (int j = -1; j <= 1; j++)
            tri((V){x - .035f + .05f * j, 0, z}, (V){x + .035f + .05f * j, 0, z}, (V){x + .1f * j, h * (j ? .75f : 1), z + .03f * j}, j ? MOSSLIT : 0x9fdccb);
    }
    first = nv;
    for (int k = 0; k < 2 + (int)(s->r * .8f); k++) { // Flowers that think they're lamps
        float a = rough(i * 17 + k + 40) * 2 * PI, r = s->r * (.45f + .45f * rough(k * 5 + i + 3)), x = s->x + r * sinf(a), z = s->z + r * cosf(a);
        if (!blocked(x, z, .2f, .5f))
            taper(x, .16f, z, .035f, .075f, .09f, 5, (Color[]){0xffc2e0, 0xbfe8ff, 0xfff0a4}[(k + i) % 3]);
    }
    aglow(first);
}
void fifthStar(V m, float size, float face, float lean, int mood, float t);
static void toadstool(float x, float z, float h, Color cap) {
    limb((V){x, 0, z}, (V){x + .08f, h, z}, .15f, .1f, 8, 0xf2e6d8);
    taper(x + .08f, h - .12f, z, .62f, .5f, .2f, 12, shade(cap, .85f));
    taper(x + .08f, h + .08f, z, .5f, .1f, .28f, 12, cap);
    int first = nv;
    for (int i = 0; i < 5; i++)
        ball((V){x + .08f + .33f * sinf(i * 1.257f), h + .19f, z + .33f * cosf(i * 1.257f)}, .06f, 0xfff4d8);
    aglow(first);
}
// A teapot that nobody has finished with, and its cozy, with a door in.
// Everything that comes off when it does. It's still up there. It's having a lovely time.
static void teaCozy(float up, bool whole) {
    const float x = isleRocks[0].x, z = isleRocks[0].z;
    static const float ring[][2] = {{0, 1.72f}, {.45f, 1.76f}, {.9f, 1.7f}, {1.35f, 1.55f}, {1.8f, 1.31f}, {2.2f, .98f}, {2.52f, .6f}, {2.7f, .22f}};
    static const Color stripe[] = {COZYRED, COZYCREAM, COZYBLUE, COZYCREAM, COZYGOLD, COZYRED, COZYCREAM};
    enum { N = 18 };
    for (int j = 0; j < COUNT(stripe); j++)
        for (int k = 0; k < N; k++) {
            float a = 2 * PI * k / N, b = 2 * PI * (k + 1) / N, r = ring[j][1], q = ring[j + 1][1], rib = k % 2 ? 1.02f : .97f;
            V e = {x + r * rib * sinf(a), up + ring[j][0], z + r * rib * cosf(a)}, f = {x + r * (2 - rib) * sinf(b), up + ring[j][0], z + r * (2 - rib) * cosf(b)}, h = {x + q * (2 - rib) * sinf(b), up + ring[j + 1][0], z + q * (2 - rib) * cosf(b)}, i = {x + q * rib * sinf(a), up + ring[j + 1][0], z + q * rib * cosf(a)};
            quad(e, f, h, i, shade(stripe[j], k % 2 ? 1.04f : .93f));
            if (!whole) { // You can see up inside it
                V lining[4] = {i, h, f, e};
                for (int m = 0; m < 4; m++)
                    lining[m].x = x + (lining[m].x - x) * .94f, lining[m].z = z + (lining[m].z - z) * .94f, lining[m].y -= .05f;
                quad(lining[0], lining[1], lining[2], lining[3], shade(stripe[j], .62f));
            }
        }
    ball((V){x, up + 2.9f, z}, .34f, COZYBLUE);
    for (int i = 0; i < 9; i++)
        ball((V){x + .27f * sinf(i * 2.4f), up + 2.9f + .2f * cosf(i * 1.3f), z + .27f * cosf(i * 2.4f)}, .13f, i % 2 ? 0x6fa9d8 : COZYBLUE);
    if (!whole)
        return;
    limb((V){x - 1.5f, .8f, z + .2f}, (V){x - 2.25f, 1.5f, z + .35f}, .24f, .15f, 9, 0xf6efe0); // The spout. Smoke comes out of it.
    limb((V){x - 2.22f, 1.46f, z + .34f}, (V){x - 2.36f, 1.62f, z + .36f}, .17f, .2f, 9, 0x7fa9d8);
    // One curved handle. Separate beams overlapped on both flat sides
    // at each bend, particularly noticeable on the way to the last star.
    static const Point section[] = {{.1f, 0}, {.05f, .0866f}, {-.05f, .0866f},
                                    {-.1f, 0}, {-.05f, -.0866f}, {.05f, -.0866f}};
    static const Color china[] = {0xfff9ea, 0xe9e1d3, 0xbeb9ad, 0x9b978e, 0xc3bdb1, 0xf6efe0};
    V edge[2][COUNT(section)];
    for (int i = 0; i <= 9; i++) { // Both ends tucked into the knitting
        float a = -1.55f + i * .39f, c = cosf(a), s = sinf(a);
        V *here = edge[i & 1], *last = edge[!(i & 1)];
        for (int k = 0; k < COUNT(section); k++) {
            float r = section[k].x;
            here[k] = (V){x + 1.45f + (.7f + r) * c, 1.15f + (.62f + r) * s, z + .3f + section[k].z};
        }
        if (i)
            for (int k = 0; k < COUNT(section); k++) {
                int j = (k + 1) % COUNT(section);
                quad(last[k], last[j], here[j], here[k], china[k]);
            }
    }
    Face front = {x, z - 1.62f, 0, -1};
    lancet(&front, 0, 0, .1f, .52f, 1.3f, false, 0x7a5236);
    lancet(&front, 0, 0, .14f, .43f, 1.2f, false, 0x4f8f7c);
    for (int k = -1; k <= 1; k++)
        slab(&front, .2f * k, .1f, .15f, .012f, .95f, .012f, 0x3b7060);
    ball(upon(&front, .28f, .62f, .2f), .055f, COZYGOLD);
    int first = nv;
    for (int k = -1; k <= 1; k += 2) { // Two round windows, and one of them winks
        V m = {x + 1.02f * k, 1.18f, z - 1.36f};
        for (int i = 0; i < 10; i++)
            tri(m, (V){m.x + .22f * sinf(i * PI / 5), m.y + .22f * cosf(i * PI / 5), m.z - .1f}, (V){m.x + .22f * sinf((i + 1) * PI / 5), m.y + .22f * cosf((i + 1) * PI / 5), m.z - .1f}, 0xffd98a);
    }
    aglow(first);
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 10; i++)
            limb((V){x + 1.02f * k + .24f * sinf(i * PI / 5), 1.18f + .24f * cosf(i * PI / 5), z - 1.48f}, (V){x + 1.02f * k + .24f * sinf((i + 1) * PI / 5), 1.18f + .24f * cosf((i + 1) * PI / 5), z - 1.48f}, .035f, .035f, 5, COZYCREAM);
    box3(x, .005f, z - 2.35f, .52f, .035f, .32f, 0xb9783f); // The mat
    box3(x, .04f, z - 2.35f, .4f, .008f, .2f, 0xd9a05c);
}
void islesRoom(void) {
    for (int i = 0; i < ISLETS; i++)
        skyStone(islets + i, i, isleSolid);
    toadstool(isleRocks[3].x, isleRocks[3].z, 1.9f, 0xb27adf);
    toadstool(-3.6f, -20.9f, .7f, 0xe87aa8);
    toadstool(13.9f, 3.6f, .85f, 0x7fb4ff);
    toadstool(-10.4f, 2.6f, .6f, 0xb27adf);
    // The bent post on the north island. Somebody was going to hang a lamp there, once.
    limb((V){.6f, 0, 16.3f}, (V){.6f, 2.6f, 16.35f}, .14f, .1f, 7, 0x8f7fc0);
    limb((V){.6f, 2.55f, 16.35f}, (V){.6f, 3.5f, 15.95f}, .1f, .08f, 7, 0x9b8bcc);
    limb((V){.6f, 3.47f, 15.97f}, (V){.6f, 3.6f, 15.2f}, .08f, .06f, 7, 0xa798d8);
    for (int i = 0; i < 6; i++)
        taper(.6f + .42f * sinf(i * 1.05f), 0, 16.3f + .42f * cosf(i * 1.05f), .16f, .1f, .16f + .06f * (i % 2), 6, 0x7a6b9e);
    { // A boot, too big for anybody anybody knows
        float x = isleRocks[4].x, z = isleRocks[4].z;
        limb((V){x, .1f, z}, (V){x, 1.02f, z}, .34f, .38f, 11, 0x9a5f42);
        limb((V){x, .2f, z}, (V){x - .62f, .17f, z - .34f}, .27f, .22f, 9, 0x9a5f42);
        taper(x, .93f, z, .41f, .41f, .13f, 11, 0xc98a5c);
        box3(x - .3f, 0, z - .16f, .62f, .06f, .3f, 0x5b3a34);
        for (int i = 0; i < 3; i++)
            limb((V){x - .36f, .42f + .2f * i, z - .2f}, (V){x - .2f, .5f + .2f * i, z - .33f}, .022f, .022f, 4, 0xf4e6c4);
    }
    { // A wheelbarrow, full to the top with nothing
        float x = isleRocks[5].x, z = isleRocks[5].z;
        V q[4] = {{x - .55f, .75f, z - .4f}, {x + .65f, .75f, z - .4f}, {x + .65f, .75f, z + .4f}, {x - .55f, .75f, z + .4f}}, w[4] = {{x - .3f, .32f, z - .24f}, {x + .4f, .32f, z - .24f}, {x + .4f, .32f, z + .24f}, {x - .3f, .32f, z + .24f}};
        for (int i = 0; i < 4; i++)
            quad(q[i], q[(i + 1) % 4], w[(i + 1) % 4], w[i], i % 2 ? 0x5fa07f : 0x6fb48f);
        quad(w[0], w[1], w[2], w[3], 0x3f6f5c);
        for (int k = -1; k <= 1; k += 2) {
            limb((V){x + .3f, .5f, z + .34f * k}, (V){x + 1.15f, .72f, z + .34f * k}, .035f, .035f, 5, 0x9a6a45);
            limb((V){x + .4f, .5f, z + .3f * k}, (V){x + .5f, 0, z + .32f * k}, .035f, .035f, 5, 0x9a6a45);
        }
        for (int i = 0; i < 9; i++)
            limb((V){x - .62f + .22f * cosf(i * .698f), .24f + .22f * sinf(i * .698f), z}, (V){x - .62f + .22f * cosf((i + 1) * .698f), .24f + .22f * sinf((i + 1) * .698f), z}, .045f, .045f, 5, 0x4a3b52);
    }
    { // A stone with a hole through it
        float x = isleRocks[6].x, z = isleRocks[6].z;
        for (int i = 0; i < 9; i++) {
            float a = i * 2 * PI / 9, b = a + 2 * PI / 9;
            limb((V){x + .5f * sinf(a), .82f + .56f * cosf(a), z}, (V){x + .5f * sinf(b), .82f + .56f * cosf(b), z}, .25f + .05f * rough(i), .25f + .05f * rough((i + 1) % 9), 7, shade(0x8f86b4, .86f + .24f * rough(i + 5)));
        }
        taper(x, 0, z, .7f, .5f, .28f, 9, 0x6f6694);
    }
    // The stool, which is for sitting on and counting
    stool(isleRocks[7].x, isleRocks[7].z, .5f, COZYRED);
    { // The kettle. It hasn't got a bottom. It hasn't needed one.
        float x = isleRocks[8].x, z = isleRocks[8].z;
        for (int i = 0; i < 5; i++)
            taper(x + .4f * sinf(i * 1.257f), 0, z + .4f * cosf(i * 1.257f), .15f, .1f, .17f, 6, 0x7a6b9e);
        for (int k = 0; k < 3; k++)
            limb((V){x + .52f * sinf(k * 2.094f), 0, z + .52f * cosf(k * 2.094f)}, (V){x, 1.35f, z}, .035f, .03f, 5, 0x9b8bcc);
        taper(x, .5f, z, .26f, .33f, .22f, 11, 0xc9713f);
        taper(x, .72f, z, .33f, .16f, .16f, 11, 0xde8a50);
        limb((V){x + .26f, .62f, z}, (V){x + .52f, .84f, z}, .07f, .045f, 6, 0xde8a50);
        ball((V){x, .92f, z}, .05f, 0x3b3454);
    }
    { // Rime's end: a lantern on a crook, and somewhere soft to land
        limb((V){3.3f, 0, -20.9f}, (V){3.3f, 1.8f, -20.9f}, .07f, .055f, 6, 0x9b8bcc);
        limb((V){3.3f, 1.78f, -20.9f}, (V){2.95f, 1.95f, -20.9f}, .055f, .045f, 6, 0x9b8bcc);
        taper(2.95f, 1.5f, -20.9f, .1f, .13f, .24f, 7, COZYGOLD);
        int first = nv;
        taper(2.95f, 1.54f, -20.9f, .115f, .14f, .16f, 7, 0xfff0a4);
        aglow(first);
    }
    for (int i = 0; i < 9; i++) { // A cloud for a dragon
        float a = i * 2.4f, r = i ? 1.1f + .55f * (i % 3) : 0;
        taper(8.6f + r * sinf(a), -1.15f, -18.6f + r * 1.1f * cosf(a), .9f, 1.35f, .55f, 9, shade(CLOUDY, .95f + .04f * (i % 3)));
        taper(8.6f + r * sinf(a), -.62f, -18.6f + r * 1.1f * cosf(a), 1.35f, .55f, .34f, 9, shade(0xd9d4ff, .95f + .04f * (i % 3)));
    }
    // The other islands. There's somebody hiding on every one.
    static const float far[][4] = {{-34, 7, 24, 5.4f}, {-24, -9, 44, 4}, {8, 12, 52, 5}, {33, -3, 37, 4.6f}, {38, 9, 4, 4}, {-36, -5, -9, 4.4f}};
    for (int i = 0; i < COUNT(far); i++) {
        float x = far[i][0], y = far[i][1], z = far[i][2], r = far[i][3];
        taper(x, y, z, r, r * .94f, .5f, 11, 0x4b6f94);
        taper(x, y - 2.2f, z, r * .55f, r, 2.2f, 11, 0x40386c);
        taper(x, y - 6, z, .1f, r * .55f, 3.8f, 11, 0x332d5c);
        taper(x + r * .3f, y + .5f, z - r * .2f, r * .3f, r * .06f, r * (.4f + .2f * (i % 3)), 8, 0x46628c);
        int first = nv; // Two eyes, or a lamp. It's hard to tell from here.
        for (int k = 0; k < 2; k++)
            taper(x - .5f + .5f * k, y + .75f, z - r * .7f, .09f, .09f, .15f, 5, 0xffe9a0);
        aglow(first);
    }
}

// Five points, a face and an opinion. Mood: 0 is wide awake, 1 is laughing, 2 is not looking.
static void hidingStar(V m, float size, float face, float lean, int mood, Color c, float t) {
    float s = sinf(face), k = cosf(face);
#define ON(u, v, w) ((V){m.x + ((u) * k + (w) * s) * size, m.y + (v) * size, m.z + (-(u) * s + (w) * k) * size})
    V ring[10];
    int first = nv;
    for (int i = 0; i < 10; i++) {
        float a = lean + i * PI / 5, r = i % 2 ? .54f : 1 + .045f * sinf(t * 5 + i * 1.3f);
        ring[i] = ON(r * sinf(a), r * cosf(a), 0);
    }
    V nose = ON(0, 0, .34f), back = ON(0, 0, -.34f);
    for (int i = 0; i < 10; i++) {
        tri(nose, ring[i], ring[(i + 1) % 10], shade(c, i % 2 ? 1.05f : .92f));
        tri(back, ring[i], ring[(i + 1) % 10], shade(c, i % 2 ? .82f : .74f));
    }
    aglow(first);
    for (int e = -1; e <= 1; e += 2) {
        if (mood == 2) { // Mittens, over where the eyes are
            ball(ON(.22f * e, .1f, .36f), .2f * size, COZYRED);
            limb(ON(.62f * e, -.12f, .1f), ON(.26f * e, .06f, .36f), .08f * size, .1f * size, 5, c);
        } else if (mood == 1) {
            limb(ON(.3f * e, .1f, .33f), ON(.2f * e, .2f, .37f), .035f * size, .035f * size, 4, NIGHTINK);
            limb(ON(.2f * e, .2f, .37f), ON(.1f * e, .1f, .39f), .035f * size, .035f * size, 4, NIGHTINK);
        } else {
            ball(ON(.21f * e, .13f, .33f), .1f * size, NIGHTINK);
            ball(ON(.21f * e + .03f, .17f, .42f), .035f * size, 0xffffff);
        }
        ball(ON(.36f * e, -.05f, .26f), .075f * size, 0xff9a8a);
    }
    if (mood == 2)
        ball(ON(0, -.16f, .35f), (.05f + .035f * fabsf(sinf(t * 2.6f))) * size, NIGHTINK); // Eleventy. Nine.
    else
        for (int e = -1; e <= 1; e += 2)
            limb(ON(.15f * e, -.1f, .35f), ON(0, -.2f, .36f), .035f * size, .035f * size, 4, NIGHTINK);
#undef ON
}
void fifthStar(V m, float size, float face, float lean, int mood, float t) {
    hidingStar(m, size, face, lean, mood, 0xffe9b8, t);
}
static float toward(const Game *g, V at) {
    bool talk = g->page == TALK; // To whoever is listening, which is you
    return atan2f((talk ? eye.x : g->p.x) - at.x, (talk ? eye.z : g->p.z) - at.z);
}
void noughtAt(const Game *g, int site, float t) {
    const Site *s = sites + site;
    bool talk = g->page == TALK && g->dialog == site;
    const float ground = surface(s->area, s->x, s->z);
    float face = dist(g->p.x - s->x, g->p.z - s->z) < 7 ? toward(g, (V){s->x, 0, s->z}) : PI + .5f * sinf(t * .3f), a = sinf(face), c = cosf(face);
    float bob = ground + .1f + .05f * sinf(t * 1.3f), chat = talk && g->speaking < 240 ? .03f * fabsf(sinf(t * 15)) : 0;
#define AT(u, v, w) ((V){s->x + (u) * c + (w) * a, bob + (v), s->z - (u) * a + (w) * c})
    V m = AT(0, 0, 0);
    taper(m.x, m.y, m.z, .46f, .3f, .5f, 12, 0x6a57a8); // A dressing gown, with stars on, for company
    taper(m.x, m.y + .5f, m.z, .3f, .22f, .22f, 12, 0x7b67bc);
    taper(m.x, m.y, m.z, .475f, .46f, .07f, 12, COZYGOLD);
    int first = nv;
    for (int i = 0; i < 7; i++) {
        float b = face + i * .9f, r = .43f - .1f * (i % 3) * .5f;
        ball((V){m.x + r * sinf(b), m.y + .16f + .13f * (i % 3), m.z + r * cosf(b)}, .032f, 0xfff0a4);
    }
    aglow(first);
    for (int e = -1; e <= 1; e += 2) { // Slippers don't touch the ground. Nor does anybody else, much.
        ball(AT(.15f * e, -.02f + .03f * sinf(t * 1.7f + e), .2f), .1f, COZYRED);
        V elbow = AT(.38f * e, .42f, .1f), hand = talk ? AT(.3f * e, .66f + .08f * sinf(t * 4 + e), .3f) : AT(.13f * e, .4f, .34f);
        limb(AT(.23f * e, .64f, 0), elbow, .1f, .1f, 7, 0x7b67bc);
        limb(elbow, hand, .1f, .085f, 7, 0x7b67bc);
        ball(hand, .07f, 0xe8b68c);
    }
    for (int i = 0; i < 10; i++) { // One long scarf, that has given up on hanging down
        float b = face + 2.6f + i * .12f;
        V p = AT(-.2f - .16f * i, .74f + .05f * i + .06f * sinf(t * 1.8f - i * .6f), -.16f - .05f * i), q = AT(-.2f - .16f * (i + 1), .74f + .05f * (i + 1) + .06f * sinf(t * 1.8f - (i + 1) * .6f), -.16f - .05f * (i + 1));
        (void)b;
        limb(p, q, .07f, .07f, 5, i % 2 ? COZYCREAM : COZYRED);
    }
    taper(m.x, m.y + .7f, m.z, .24f, .24f, .1f, 11, COZYRED);
    V head = AT(0, 1.02f, .02f);
    ball(head, .3f, 0xe8b68c);
    ball(AT(0, .98f, .33f), .085f, 0xdd9a78);
    for (int e = -1; e <= 1; e += 2) {
        ball(AT(.12f * e, 1.06f, .27f), .042f, NIGHTINK);
        ball(AT(.12f * e + .012f, 1.075f, .305f), .014f, 0xffffff);
        limb(AT(.05f * e, 1.17f, .3f), AT(.25f * e, 1.2f + .02f * sinf(t * 1.1f), .23f), .035f, .055f, 5, 0xf4f0ff); // Eyebrows to be proud of
        ball(AT(.3f * e, 1, .02f), .1f, 0xf4f0ff);
        ball(AT(.33f * e, 1.1f, -.04f), .08f, 0xf4f0ff);
        limb(AT(.02f * e, .9f, .3f), AT(.2f * e, .86f - chat, .24f), .055f, .03f, 5, 0xf4f0ff); // And a mustache
    }
    limb(AT(0, 1.17f, -.03f), AT(.1f, 1.5f, -.14f), .29f, .16f, 10, 0x4f8fc4); // A nightcap, going up
    limb(AT(.1f, 1.5f, -.14f), AT(.32f, 1.78f + .05f * sinf(t * 1.5f), -.18f), .16f, .05f, 8, 0x5f9fd4);
    taper(head.x, head.y + .13f, head.z, .31f, .3f, .08f, 12, COZYCREAM);
    first = nv;
    ball(AT(.35f, 1.84f + .05f * sinf(t * 1.5f), -.18f), .085f, 0xfff0a4);
    aglow(first);
#undef AT
    contact(s->area, s->x, s->z, .5f, .46f, 130);
    stats.actors++;
}
static void pebbles(float t) { // Small stones, each going round something for a reason of its own
    for (int i = 0; i < ISLETS; i++) {
        const Islet *s = islets + i;
        if (!inView(s->x, s->z, s->r + 1.4f))
            continue;
        for (int k = 0; k < 4; k++) {
            float a = t * (.05f + .02f * k) * (i % 2 ? 1 : -1) + k * 1.57f + i, r = s->r + .7f + .35f * (k % 2), y = -.7f - .5f * k + .16f * sinf(t * .7f + k + i);
            ball((V){s->x + r * sinf(a), y, s->z + r * cosf(a)}, .13f + .05f * (k % 3), k % 2 ? 0x7a6b9e : MOSSBLUE);
        }
    }
}
static void stars(const Game *g, float t) {
    const Save *p = &g->p;
    unsigned k = p->isles;
    float wave = .07f * sinf(t * 2);
    V seat = {isleRocks[7].x, .98f, isleRocks[7].z};
    if (g->isle.rising) { // All holding hands, for as long as anybody can reach
        float u = 1 - g->isle.rising / (float)RISING_TICKS, y = 1 + 30 * u * u, r = .75f + 2.2f * u;
        V at[4];
        for (int i = 0; i < 4; i++) {
            float a = i * PI / 2 + 5 * u + .4f;
            at[i] = (V){seat.x + r * sinf(a), y + .1f * sinf(t * 4 + i), seat.z + r * cosf(a)};
            hidingStar(at[i], .42f + .1f * u, toward(g, at[i]), .15f * sinf(t * 4 + i), i ? 1 : 0, starInk[i], t + i);
        }
        int first = nv;
        for (int i = 0; i < 4 && u < .6f; i++)
            limb(at[i], at[(i + 1) % 4], .03f, .03f, 4, 0xfff6d0);
        for (int i = 0; i < 24; i++) { // And they shed a bit
            float v = fmodf(rough(i) + t * .4f, 1), a = i * 2.4f + 4 * u;
            ball((V){seat.x + (r + .3f * v) * sinf(a), y - 4.5f * v, seat.z + (r + .3f * v) * cosf(a)}, .05f * (1 - v), 0xfff0a4);
        }
        aglow(first);
        glowPool(STARLESS, seat.x, seat.z, 5 * (1 - u) + .5f, 150 * (1 - u), 0xffe9a0);
        return;
    }
    if (!(k & STARS_UP)) {
        hidingStar((V){seat.x, seat.y + .5f * wave, seat.z}, .46f, dist(p->x - seat.x, p->z - seat.z) < 9 ? toward(g, seat) : PI, .06f * sinf(t * 1.3f), 2, starInk[0], t);
        glowPool(STARLESS, seat.x, seat.z, 3.4f, 150, 0xffe9a0);
        static const Point wait[HIDING] = {{.35f, 6.7f}, {2.7f, 6.6f}, {2.5f, 5.3f}}; // Found, and very pleased about it
        const bool here[HIDING] = {(k & FOUND_SNEEZER) != 0, (k & FOUND_HIGH) != 0, (k / RAN_OFF & 3) == CHASES};
        for (int i = 0; i < HIDING; i++)
            if (here[i] && !(g->page == TALK && g->dialog == (i ? i == 2 ? RUNAWAY + CHASES - 1 : HIGH_STAR : SNEEZY_BUCKET))) {
                V at = {wait[i].x, .5f + .16f * fabsf(sinf(t * 2.7f + i)), wait[i].z};
                hidingStar(at, .34f, toward(g, at), .2f * sinf(t * 2.7f + i), i == 2, starInk[i + 1], t + i);
            }
    }
    if ((k & HEARD_COUNT) && !(k & FOUND_HIGH) && inView(.6f, 15.2f, 2)) { // It hangs on to the hook with one point
        V at = {.6f, 3.12f + .03f * sinf(t * 3), 15.2f};
        hidingStar(at, .4f, toward(g, at), .12f * sinf(t * 1.9f), fmodf(t, 5) < 1.4f, starInk[2], t);
        glowPool(STARLESS, .6f, 15, 2.6f, 110, 0xffe9a0);
    }
    int ran = k / RAN_OFF & 3;
    if (g->page == TALK && g->dialog == SNEEZY_BUCKET) { // Out, and very glad of it
        V at = {isleRocks[2].x, 1.28f + .1f * fabsf(sinf(t * 3)), isleRocks[2].z};
        hidingStar(at, .42f, toward(g, at), .2f * sinf(t * 3), 1, starInk[1], t);
    }
    bool caught = g->page == TALK && g->dialog == RUNAWAY + CHASES - 1;
    if ((k & HEARD_COUNT) && (ran < CHASES || caught)) {
        const Site *s = sites + RUNAWAY + (caught ? CHASES - 1 : ran);
        V at = {s->x, .62f + .22f * fabsf(sinf(t * 3.4f)), s->z};
        hidingStar(at, .4f, toward(g, at), .25f * sinf(t * 3.4f), 1, starInk[3], t);
        glowPool(STARLESS, s->x, s->z, 2.4f, 120, 0xffd0a0);
    }
    if (g->isle.spotted && g->isle.lastSpot >= 0) { // FOUND me!
        const Site *s = sites + GAME_SPOT + g->isle.lastSpot;
        float u = g->isle.spotted / 90.f;
        V at = {s->x + .8f * u, .7f + 6 * u * u, s->z + .5f};
        hidingStar(at, .38f, toward(g, at), 5 * u, 1, starInk[g->isle.lastSpot % 4], t);
    }
}
static void bucket(const Game *g, float t) {
    const IsleRock *b = isleRocks + 2;
    if (!inView(b->x, b->z, 1.5f))
        return;
    bool hiding = (g->p.isles & HEARD_COUNT) && !(g->p.isles & FOUND_SNEEZER);
    float sneeze = hiding ? fmaxf(0, sinf(t * 1.1f) - .86f) * 2.2f : 0, tip = g->p.isles & FOUND_SNEEZER ? .34f : 0;
    float y = sneeze;
    limb((V){b->x, y + .02f, b->z}, (V){b->x + tip, y + .86f, b->z}, .58f, .44f, 14, 0x9fb0c8);
    limb((V){b->x, y, b->z}, (V){b->x + .1f * tip, y + .1f, b->z}, .62f, .6f, 14, 0x7f90ac);
    taper(b->x + tip, y + .84f, b->z, .44f, .4f, .03f, 14, 0x8494b0);
    int first = nv;
    if (sneeze > 0) { // ATCHOO
        for (int i = 0; i < 10; i++)
            ball((V){b->x + (.6f + sneeze) * sinf(i * .628f), .1f + .3f * sneeze, b->z + (.6f + sneeze) * cosf(i * .628f)}, .06f, 0xfff0a4);
        taper(b->x, .02f, b->z, .5f, .5f, sneeze, 12, 0xffe9a0);
    }
    aglow(first);
    if (hiding)
        glowPool(STARLESS, b->x, b->z, 1.5f + 2 * sneeze, 130, 0xffe9a0);
}
void isleRime(const Game *g);
void islesScene(const Game *g) {
    float t = g->poseTime * DT;
    if (potFlying(g)) { // A long way above all this
        halfwayScene(g);
        return;
    }
    if (cozyOn(g))
        teaCozy(potScene(g) && g->teapot.page > 1 ? .05f * fabsf(sinf(t * 17)) * (g->teapot.page - 1) : 0, true);
    else
        teaCozy(3.4f + (potScene(g) && g->teapot.page == 4 ? 2.4f * fminf(1, g->teapot.turning / 60.f) * fmaxf(0, 1 - g->teapot.turning / 200.f) : 0) + .22f * sinf(t * .8f), false);
    isleTeapot(g, t);
    isleRime(g);
    noughtAt(g, NOUGHT, t);
    stars(g, t);
    bucket(g, t);
    pebbles(t);
    skyCrowd(g, t);
    { // Tea, in balls
        const IsleRock *k = isleRocks + 8;
        int first = nv;
        for (int i = 0; i < 3; i++)
            taper(k->x + .13f * sinf(i * 2.1f), .14f, k->z + .13f * cosf(i * 2.1f), .1f, .01f, .3f + .06f * sinf(t * 8 + i * 2), 5, i % 2 ? 0xff9a3c : 0xffd45e);
        aglow(first);
        for (int i = 0; i < 5; i++) {
            float u = fmodf(t * .11f + .2f * i, 1);
            ball((V){k->x + .55f + .5f * u + .08f * sinf(t + i), .9f + 1.5f * u, k->z + .22f * sinf(t * .8f + i * 2)}, (.05f + .035f * (i % 3)) * (u > .85f ? (1 - u) / .15f : 1), 0xb9783f);
        }
        glowPool(STARLESS, k->x, k->z, 2.6f, 110, 0xffb45c);
    }
    glowPool(STARLESS, 2.95f, -20.9f, 3, 130, 0xffd98a);
    glowPool(STARLESS, -3.5f, 3.6f, 2.4f, 100, 0xffd98a);
    for (int i = 0; i < 3 && cozyOn(g); i++) { // Out of the spout
        float u = fmodf(t * .16f + i / 3.f, 1);
        ball((V){-5.86f - .5f * u, 7.62f - 6 + 1.9f * u, 6.36f}, .1f + .16f * u, 0xc9c4ee);
    }
    int first = nv;
    for (int i = 0; i < 22; i++) { // Dust, going up. It's in no hurry.
        float v = fmodf(rough(i) + t * (.02f + .02f * rough(i + 60)), 1);
        ball((V){g->p.x - 9 + 18 * rough(i + 20) + .3f * sinf(t * .6f + i), -2.5f + 8 * v, g->p.z - 5 + 16 * rough(i + 40)}, .024f, i % 3 ? 0xcfc8ff : 0xfff0c0);
    }
    { // Home. A very long way down.
        float beat = 1 + .1f * sinf(t * 2);
        ball((V){-9.5f, -17, -6}, .34f * beat, 0xffd45e);
        for (int i = 0; i < 4; i++) {
            float a = i * PI / 2;
            tri((V){-9.5f + .16f * cosf(a), -17, -6 - .16f * sinf(a)}, (V){-9.5f - .16f * cosf(a), -17, -6 + .16f * sinf(a)}, (V){-9.5f + 1.3f * beat * sinf(a), -17, -6 + 1.3f * beat * cosf(a)}, 0xffb84a);
        }
    }
    aglow(first);
}
// On the White Spine, by her nest. It fills up as people remember things that they weren't using.
void homewardLamp(const Game *g) {
    const Site *s = sites + HOMEWARD_LAMP;
    unsigned k = g->p.isles;
    if (g->p.area != SPINE || !(k & ASKED_YARA) || !inView(s->x, s->z + .8f, 3) || dist(s->x - eye.x, s->z - eye.z) > 70)
        return;
    float x = s->x, z = s->z + .9f, y = surface(SPINE, x, z), t = g->poseTime * DT, swing = .05f * sinf(t * 1.4f);
    for (int i = 0; i < 6; i++)
        taper(x + .42f * sinf(i * 1.05f), surface(SPINE, x + .42f * sinf(i * 1.05f), z + .42f * cosf(i * 1.05f)) - .1f, z + .42f * cosf(i * 1.05f), .2f, .12f, .34f, 6, i % 2 ? 0x8f9cbc : 0xa9b4d0);
    limb((V){x, y - .2f, z}, (V){x, y + 3.5f, z}, .13f, .09f, 8, 0x8a5e3c);
    limb((V){x, y + 3.45f, z}, (V){x, y + 3.75f, z - .45f}, .09f, .07f, 7, 0x8a5e3c);
    limb((V){x, y + 3.75f, z - .45f}, (V){x, y + 3.62f, z - .8f}, .07f, .045f, 7, 0x8a5e3c);
    taper(x, y + 1.2f, z, .15f, .15f, .12f, 8, COZYGOLD);
    V m = {x + swing, y + 2.85f, z - .82f};
    if (k & GOT_RING) {
        limb((V){x, y + 3.6f, z - .8f}, (V){m.x, m.y + .42f, m.z}, .025f, .025f, 4, 0x4a4460);
        taper(m.x, m.y + .3f, m.z, .34f, .07f, .16f, 10, 0xc9713f);
        taper(m.x, m.y - .3f, m.z, .3f, .32f, .07f, 10, 0xc9713f);
        for (int i = 0; i < 5; i++)
            limb((V){m.x + .3f * sinf(i * 1.257f), m.y - .26f, m.z + .3f * cosf(i * 1.257f)}, (V){m.x + .3f * sinf(i * 1.257f), m.y + .32f, m.z + .3f * cosf(i * 1.257f)}, .025f, .025f, 4, 0xe08a50);
    }
    int first = nv;
    bool lit = k & LIT_HOMEWARD;
    if (k & GOT_GLASS)
        taper(m.x, m.y - .22f, m.z, .23f, .24f, .5f, 10, lit ? 0xffe28a : 0x9fd8d0);
    if (lit) {
        float beat = 1 + .06f * sinf(t * 5) + .04f * sinf(t * 7.3f);
        for (int i = 0; i < 8; i++) { // Rays, for anybody coming home from above
            float a = i * PI / 4 + t * .12f, r = (i % 2 ? .95f : 1.35f) * beat;
            tri((V){m.x + .1f * cosf(a), m.y - .1f * sinf(a), m.z - .27f}, (V){m.x - .1f * cosf(a), m.y + .1f * sinf(a), m.z - .27f}, (V){m.x + r * sinf(a), m.y + r * cosf(a), m.z - .27f}, 0xffd45e);
        }
    }
    aglow(first);
    if (k & GOT_WICK && !lit)
        limb((V){m.x, m.y - .2f, m.z - .25f}, (V){m.x, m.y + .1f, m.z - .25f}, .04f, .05f, 5, 0xf4ecff);
    if (lit)
        glowPool(SPINE, x, z - .8f, 6.5f, 190, 0xffc45c);
    contact(SPINE, x, z, .6f, .6f, 130);
}
