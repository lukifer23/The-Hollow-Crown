#include "animal.h"
#include "dungeon.h"
#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif
#include "rig.h"
#include <stdlib.h>
#include "joinery.h"
#include "thicket.h"

// The Grumbling Peak. It's the darkest place on the round, and it gets lighter
// with every squall you stop. Nothing up here flashes. Lightning comes up slowly,
// where it's going to land, and the bolt's a thin thing that fades.
enum { WARMGLOW = 0xffcf7a, COLDGLOW = 0xd8d2ff, BOLTLIGHT = 0xf4f0ff, PEAKROCK = 0x5b5674, PEAKSUN = 0xb98f86, OLDWOOD = 0x8a6a4c, PALEWOOD = 0xe2c08c };
static const float PEAK_UP = 70;

static Color between(Color a, Color b, float u) {
    const float v = clamp(u, 0, 1);
    return (Color)(int)((a >> 16) + ((int)(b >> 16) - (int)(a >> 16)) * v) << 16 | (Color)(int)((a >> 8 & 255) + ((int)(b >> 8 & 255) - (int)(a >> 8 & 255)) * v) << 8 | (Color)(int)((a & 255) + ((int)(b & 255) - (int)(a & 255)) * v);
}
static void hoopOf(float x, float z, float low, float high, float r, float q, int n, Color c) {
    for (int i = 0; i < n; i++) {
        const float a = 2 * PI * i / n, b = 2 * PI * (i + 1) / n;
        quad((V){x + r * sinf(a), low, z - r * cosf(a)}, (V){x + r * sinf(b), low, z - r * cosf(b)}, (V){x + q * sinf(b), high, z - q * cosf(b)}, (V){x + q * sinf(a), high, z - q * cosf(a)}, shade(c, .95f + .05f * sinf(a + b)));
    }
}
static void lump(V c, float r, int n, float light, float glow) { // Slate underneath, till somebody's cheered it up
    static const Color dark[] = {0x262748, 0x383a60, 0x545782}, gold[] = {0xe2a898, 0xf7d3b4, 0xfff4e0};
    Color k[3];
    for (int i = 0; i < 3; i++)
        k[i] = between(between(dark[i], gold[i], light), WARMGLOW, glow * (1 - .22f * i));
    hoopOf(c.x, c.z, c.y - .85f * r, c.y - .3f * r, .5f * r, .96f * r, n, k[0]);
    hoopOf(c.x, c.z, c.y - .3f * r, c.y + .3f * r, .96f * r, .96f * r, n, k[1]);
    hoopOf(c.x, c.z, c.y + .3f * r, c.y + .78f * r, .96f * r, .56f * r, n, k[2]);
    hoopOf(c.x, c.z, c.y + .78f * r, c.y + .95f * r, .56f * r, 0, n, k[2]);
}
static float speck(int i) {
    const float v = sinf(i * 41.73f + 2.1f) * 43758.547f;
    return v - floorf(v);
}
static void darkSea(float light) {
    static const float ring[] = {0, 20, 44, 76, 120, 200};
    const int first = nv;
    for (int k = 0; k < 5; k++)
        for (int i = 0; i < 18; i++) {
            const float a = 2 * PI * i / 18, b = 2 * PI * (i + 1) / 18;
#define SEA(q, n) ((V){ring[q] * sinf(n), PEAK_UP - 1.8f + 1.5f * sinf(3 * (n) + 2 * (q)) * ((q) > 0), ring[q] * cosf(n)})
            const Color c = between((i * 7 + k * 5) % 3 ? 0x32345a : (i + k) % 2 ? 0x3a3c66 : 0x2c2e52, (i * 7 + k * 5) % 3 ? 0xf4cdb4 : (i + k) % 2 ? 0xfbe0c4 : 0xeabbaa, light);
            quad(SEA(k, a), SEA(k, b), SEA(k + 1, b), SEA(k + 1, a), c);
#undef SEA
        }
    for (int i = 0; i < 34; i++) {
        const float a = i * 2.4f, d = 16 * sqrtf(i + 1);
        if (dist(d * sinf(a), d * cosf(a) - boomHome[2]) > 20)
            lump((V){d * sinf(a), PEAK_UP - 2, d * cosf(a)}, 3 + 3.6f * speck(i), 7, light, 0);
    }
    aglow(first);
}
static void heapOf(const float *h, int i, float light) {
    const float r = h[3], tall = h[1] + 3, low = PEAK_UP - 3;
    const int first = nv;
    static const float tiers[][3] = {{.16f, .74f, .46f}, {.45f, .58f, .43f}, {.74f, .32f, .4f}};
    static const int many[] = {6, 5, 3};
    for (int k = 0; k < 3; k++)
        for (int j = 0; j < many[k]; j++) {
            const float a = 2 * PI * (j + .5f * k) / many[k] + i;
            lump((V){h[0] + r * tiers[k][1] * sinf(a), low + tall * tiers[k][0], h[2] + r * tiers[k][1] * cosf(a)}, r * (tiers[k][2] + .1f * (speck(i * 31 + k * 7 + j) - .5f)), 8, light, 0);
        }
    aglow(first);
}
static void spire(float light) { // Rock, right up through the middle, with somebody sitting on it
    const float x = boomHome[0], z = boomHome[2];
    static const float turn[][3] = {{-4, 17, 0}, {5, 12, .9f}, {13, 8.4f, -.5f}, {20, 5.6f, .4f}, {26.4f, 4.4f, 0}};
    const int first = nv;
    for (int k = 0; k + 1 < COUNT(turn); k++)
        for (int i = 0; i < 9; i++) {
            const float a = 2 * PI * i / 9, b = 2 * PI * (i + 1) / 9;
#define ROCK(q, n, i) ((V){x + turn[q][2] + turn[q][1] * (1 + .16f * (speck((i) % 9 + 13 * (q)) - .5f)) * sinf(n), PEAK_UP + turn[q][0], z + turn[q][1] * (1 + .16f * (speck((i) % 9 + 13 * (q)) - .5f)) * cosf(n)})
            quad(ROCK(k, a, i), ROCK(k, b, i + 1), ROCK(k + 1, b, i + 1), ROCK(k + 1, a, i), shade(between(k == 3 ? 0x8a88ad : PEAKROCK, k == 3 ? 0xfff0dc : PEAKSUN, light), .84f + .2f * speck(i + 7 * k) + .1f * cosf(a)));
#undef ROCK
        }
    hoopOf(x, z, PEAK_UP + 26.4f, PEAK_UP + 26.9f, 4.4f, 0, 9, between(0x9c9abc, 0xfff6e6, light));
    aglow(first);
}
static void thick(V c, float r, int n, Color low, Color mid, Color high) { // Storm cloud. You see it from underneath, so it's got an underneath
    static const float round[][2] = {{0, -.88f}, {.5f, -.8f}, {.86f, -.42f}, {1, .02f}, {.86f, .46f}, {.48f, .8f}, {0, .92f}};
    const Color by[] = {low, low, between(low, mid, .6f), mid, between(mid, high, .7f), high};
    for (int k = 0; k + 1 < COUNT(round); k++)
        hoopOf(c.x, c.z, c.y + round[k][1] * r, c.y + round[k + 1][1] * r, round[k][0] * r, round[k + 1][0] * r, n, by[k]);
}
static Color stormy(int tier, float u, float glow) { // Nearly black underneath, and the light catches the top
    static const Color dark[] = {0x1b1c31, 0x2d2f4e, 0x484b74}, pale[] = {0x3c3e64, 0x66699a, 0xa6a9cf};
    return between(between(dark[tier], pale[tier], u), COLDGLOW, glow * (1 - .2f * tier));
}
static float twist(float low, float high, int rows, const float *at, const float *wide, float lean, float spin, float ragged, float u, float glow) { // Wound up like a rope, and it's turning
    enum { SIDES = 12 };
    for (int k = 0; k < rows; k++)
        for (int i = 0; i < SIDES; i++) {
            V q[4];
            for (int c = 0; c < 4; c++) {
                const int row = k + (c > 1), side = i + (c == 1 || c == 2);
                const float v = (float)row / rows, a = 2 * PI * side / SIDES + spin + 1.9f * v, r = (wide[0] + (wide[1] - wide[0]) * powf(v, 1.7f)) * (1 + ragged * (speck(side % SIDES + 13 * row) - .5f));
                q[c] = (V){at[0] + lean * (1 - v) * sinf(.8f * spin + 3 * v) + r * sinf(a), low + (high - low) * v, at[2] + lean * (1 - v) * cosf(.6f * spin + 2.4f * v) + r * cosf(a)};
            }
            const float v = (float)k / rows, here = glow * (1 - .5f * v);
            const int band = i % 4;
            quad(q[0], q[1], q[2], q[3], band ? stormy(band == 2, u + .5f * v, .35f * here) : stormy(2, u + .25f * v, fminf(1, 1.25f * here)));
        }
    return high;
}
static void squall(int i, V m, float t, float apart, bool still) { // Thin at the bottom, wide at the top, and rain under it
    static const float spin[MUTTERS] = {3, 2.5f, 2, 1.8f, 1.1f}, wide[MUTTERS] = {3.1f, 3.5f, 3.9f, 3.3f, 4.2f};
    const float turn = (still ? .5f : 1) * spin[i] * t, glow = i == 3 ? .75f * fmaxf(0, sinf(1.1f * t)) : .12f * fmaxf(0, sinf(.8f * t + i)), u = .3f * apart + (i == 4 ? .28f : 0), whole = 1 - apart;
    const int first = nv;
    if (whole > .06f)
        twist(m.y - 5.2f + 3.4f * apart, m.y + 2.6f, 7, (float[]){m.x, 0, m.z}, (float[]){.4f * whole, .8f * wide[i] * whole}, .9f, turn, .22f, u, glow);
    for (int j = 0; j < 9; j++) { // The top of it's rags
        const float a = 2 * PI * j / 9 + .45f * turn, r = wide[i] * (.72f + .3f * speck(j + 9 * i)) * (1 + 1.5f * apart);
        thick((V){m.x + r * sinf(a), m.y + 2.4f + 1.5f * speck(3 * j + i) + 1.5f * apart, m.z + r * cosf(a)}, (1.05f + .6f * speck(5 * j + i)) * whole, 6, stormy(0, u, glow), stormy(1, u, glow), stormy(2, u, glow));
    }
    thick((V){m.x, m.y + 3.1f, m.z}, .72f * wide[i] * whole, 8, stormy(0, u, glow), stormy(1, u, glow), stormy(2, u, glow));
    if (apart <= .5f)
        for (int k = 0; k < 12; k++) { // Slanting rain
            const float a = 2.4f * k, r = 1 + .3f * k, f = fmodf(1.5f * t + .37f * k, 1), x = m.x + r * sinf(a) + 1.6f * f, y = m.y + 1 - 7.5f * f;
            limb((V){x, y, m.z + r * cosf(a)}, (V){x + .5f, y - 1.7f, m.z + r * cosf(a)}, .035f, .02f, 3, 0x7f8cba);
        }
    if (i == 1 && apart <= .5f) // Whatever wasn't nailed down
        for (int k = 0; k < 9; k++) {
            const float a = .7f * k + 1.1f * turn, r = 2.4f + .28f * k, y = m.y - 3.4f + .6f * k + .3f * sinf(2 * t + k);
            const V q = {m.x + r * sinf(a), y, m.z + r * cosf(a)};
            limb(q, (V){q.x + .55f * cosf(a), y + .25f * sinf(3 * t + k), q.z - .55f * sinf(a)}, .24f, .24f, 4, k % 3 ? 0xb0553e : 0x5b7fae);
        }
    if (i == 2 && apart <= .5f) // Hail, going up and coming down
        for (int k = 0; k < 10; k++) {
            const float a = .63f * k + turn, f = fmodf(.6f * t + .1f * k, 1);
            ball((V){m.x + 3.2f * sinf(a), m.y - 4 + 6.6f * sinf(PI * f), m.z + 3.2f * cosf(a)}, .2f, 0xdfeaff);
        }
    aglow(first);
}
static float stormLight(const Game *g) { // How lit up it is, inside. It comes up slowly and it goes slowly
    const PeakTrip *k = &g->winds.peak;
    if (g->page == COUNT_PAGE)
        return k->right ? .3f : k->beat < COUNT_FLASH ? .85f * sinf(PI * k->beat / COUNT_FLASH) : 0;
    if (g->p.peak & BOOM_CALM)
        return 0;
    const int warn = boltWarns(g);
    const float bolt = k->bolt > warn ? .35f * (1 - (float)(k->bolt - warn) / BOLT_LASTS) : 0;
    return fmaxf(bolt, k->act == BOOM_GATHER ? .7f * k->clock / GATHER_FOR : k->act == BOOM_RING ? .7f * fmaxf(0, 1 - k->clock / 90.f) : 0);
}
static void dudgeon(const Game *g, float t) { // It goes right up out of the mountain, and spreads out flat at the top
    const PeakTrip *k = &g->winds.peak;
    const bool calm = g->p.peak & BOOM_CALM, count = g->page == COUNT_PAGE;
    const float gone = calm ? k->golden ? clamp(k->golden / 420.f, 0, 1) : 1 : 0;
    if (gone >= 1)
        return;
    const float glow = stormLight(g), yaw = count ? PI : atan2f(g->winds.x - boomHome[0], g->winds.z - boomHome[2]), full = !count && k->act == BOOM_GATHER ? (float)k->clock / GATHER_FOR : 0;
    const float torn = count ? .1f * k->go : .07f * k->round, by = PEAK_UP + boomHome[1], whole = 1 - gone, spin = .22f * t;
    const int first = nv;
    twist(by - 3, by + 21, 13, (float[]){boomHome[0], 0, boomHome[2]}, (float[]){7.6f * whole, 5.6f * whole}, .5f, spin, .2f, torn, glow);
    twist(by + 20, by + 26, 3, (float[]){boomHome[0], 0, boomHome[2]}, (float[]){5.4f * whole, 17 * whole}, 0, spin + 1.9f, .2f, .12f + torn, .5f * glow);
    static const float tiers[][5] = {{-1.6f, 6.6f, 3, 6, .05f}, {4.6f, 5.6f, 3, 6, .08f}, {11, 5, 3, 5, .14f}, {17, 4.8f, 2.8f, 5, .2f}, {25.4f, 15.4f, 3.4f, 11, .3f}, {27.4f, 8, 5.4f, 5, .45f}};
    for (int n = 0; n < COUNT(tiers); n++)
        for (int j = 0; j < (int)tiers[n][3]; j++) {
            const float a = 2 * PI * (j + .55f * speck(31 * n + j)) / tiers[n][3] + (n < 4 ? 1.1f : .5f) * spin + n, rough = .7f + .6f * speck(11 * n + j);
            const float r = tiers[n][1] * (1 + .9f * gone - .08f * full) * (.92f + .16f * speck(7 * n + j)), u = tiers[n][4] + .4f * gone + torn;
            // The light's right inside. It only gets out through the cracks
            const float here = .3f * glow * clamp(1.1f - .2f * n + .4f * sinf(2 * a + 1.3f * t), 0, 1);
            const V at = {boomHome[0] + r * sinf(a), by + tiers[n][0] + (n < 4 ? 4.6f : 1.4f) * (speck(5 * n + 3 * j) - .4f) + 5 * gone * n / 5 + .3f * sinf(.7f * t + j), boomHome[2] + r * cosf(a)};
            thick(at, tiers[n][2] * rough * whole, (g->p.peak & EVERY_MUTTER) == EVERY_MUTTER ? 9 : 6, stormy(0, u, here), stormy(1, u, here), stormy(2, u, here));
        }
    const bool overhead = count && k->right && k->go == COUNTS - 1; // And there's the sky
    if (!calm && (!count || overhead) && (g->p.peak & EVERY_MUTTER) == EVERY_MUTTER) { // Where to aim. It's only open while it's resting
        const float open = overhead ? 2.3f * clamp((90 - k->right) / 45.f, 0, 1) : k->act == BOOM_REST ? fminf(1, k->clock / 30.f + .35f) : k->act == BOOM_GATHER ? fmaxf(0, 1 - k->clock / 50.f) : 0;
        if (open > .02f) { // A hollow, going round, with all the light down at the bottom of it
            static const float bowl[][2] = {{3.6f, 10.4f}, {2.7f, 9.9f}, {1.6f, 8.7f}, {0, 7.9f}};
            const Color *lit = overhead ? (const Color[]){0x8a7aa8, 0xffc98a, 0xfff3d0} : (const Color[]){0x4d5080, 0xa9a2f0, BOLTLIGHT};
            for (int n = 0; n < 3; n++)
                for (int i = 0; i < 12; i++) {
                    V q[4];
                    for (int c = 0; c < 4; c++) {
                        const int row = n + (c > 1);
                        const float a = 2 * PI * (i + (c == 1 || c == 2)) / 12 + 1.1f * t + .5f * row, r = open * bowl[row][0] * (1 + (row ? 0 : .16f * (i % 2 ^ (c == 1 || c == 2)))), out = bowl[row][1] + 3.2f * overhead;
                        q[c] = (V){boomHome[0] + out * sinf(yaw) + r * sinf(a) * cosf(yaw), by + (overhead ? 5.5f : 3) + r * cosf(a), boomHome[2] + out * cosf(yaw) - r * sinf(a) * sinf(yaw)};
                    }
                    quad(q[0], q[1], q[2], q[3], shade(lit[n], i % 2 ? 1 : .88f));
                }
        }
    }
    aglow(first);
}
static void counting(const Game *g, float t) { // One more cloud lights up for every beat between the flash and the thunder
    const PeakTrip *k = &g->winds.peak;
    const int all = countFor(k->go), first = nv;
    for (int i = 0; i < all; i++) {
        const int out = k->beat - COUNT_FLASH - COUNT_BEAT * i;
        const float lit = k->right ? 1 : fmaxf(0, fminf(1, out / 24.f)), x = 3 * (i - .5f * (all - 1));
        static const float puffs[][4] = {{0, .2f, 0, 1.05f}, {.85f, -.1f, .1f, .75f}, {-.85f, -.12f, .1f, .78f}};
        for (int n = 0; n < COUNT(puffs); n++)
            if (!k->right || k->go < COUNTS - 1)
                thick((V){x + puffs[n][0], PEAK_UP + 30.9f + puffs[n][1] + .08f * sinf(t + i), 17.4f + puffs[n][2]}, puffs[n][3], 8, stormy(0, .5f, .55f * lit), stormy(1, .5f, .9f * lit), stormy(2, .5f, lit));
    }
    aglow(first);
}
static void lightningHere(const Game *g, float t) {
    const PeakTrip *k = &g->winds.peak;
    if (!k->bolt || g->page != ROUND_PAGE)
        return;
    const int warn = boltWarns(g), first = nv;
    const float x = k->boltX, z = k->boltZ;
    if (k->bolt < warn) { // The air glows first. A ring of it, all the way up, drawing in
        const float u = (float)k->bolt / warn, r = BOLT_WIDE * (1.25f - .35f * u), low = PEAK_UP + fmaxf(1, g->winds.y - 11);
        for (int n = 0; n < 6; n++)
            for (int i = 0; i < 6; i++) {
                const float a = 2 * PI * i / 6 + .5f * n + 1.4f * t;
                ball((V){x + r * sinf(a), low + 4.2f * n, z + r * cosf(a)}, .16f + .3f * u, i % 2 ? COLDGLOW : 0xa9a2f0);
            }
        limb((V){x, PEAK_UP - 1, z}, (V){x, PEAK_UP + 52, z}, .05f + .12f * u, .05f + .12f * u, 4, 0x9f98e6);
    } else {
        const float left = 1 - (float)(k->bolt - warn) / BOLT_LASTS;
        V was = {x + 3, PEAK_UP + 52, z + 2};
        for (int n = 1; n <= 9; n++) {
            const V to = n == 9 ? (V){x, PEAK_UP - 1, z} : (V){x + 3.4f * (speck(n + (int)(x * 7)) - .5f), PEAK_UP + 52 - 5.9f * n, z + 3.4f * (speck(n + 40 + (int)(z * 7)) - .5f)};
            limb(was, to, .42f * left, .42f * left, 5, BOLTLIGHT);
            if (n == 4 || n == 6)
                limb(to, (V){to.x + (n == 4 ? 5 : -4.4f), to.y - 6, to.z + 1.5f}, .26f * left, .02f, 4, COLDGLOW);
            was = to;
        }
    }
    aglow(first);
}
static void drivingRain(const Game *g, float t) { // All round you, and it's going sideways
    if (g->page != ROUND_PAGE)
        return;
    const float hard = 1 - g->winds.peak.light;
    const int first = nv;
    for (int i = 0; i < (int)(80 * hard); i++) {
        static const float box = 26;
#define WRAP(v, c) ((v) - box * floorf(((v) - (c)) / box + .5f))
        const float x = WRAP(box * speck(3 * i) + 9 * t, eye.x), y = WRAP(box * speck(3 * i + 1) - 24 * t, eye.y), z = WRAP(box * speck(3 * i + 2) + 3 * t, eye.z);
#undef WRAP
        if (dist(x - eye.x, z - eye.z) > 3)
            limb((V){x, y, z}, (V){x + .62f, y - 1.5f, z + .2f}, .024f, .012f, 3, 0x9aa6d2);
    }
    aglow(first);
}
// Three feathers circling the pocket of still air. A contracting pair
// of brackets stays at the spot the squall is aiming for. Even a rider
// looking back can see the same warning in words below.
static void airMarks(const Game *g, int i, float t) {
    const PeakTrip *k = &g->winds.peak;
    const int first = nv;
    if (k->goal == i || g->winds.near == i+1) {
        const WindSpot s = quietAir(g, i);
        for (int n = 0; n < 3; n++) {
            const float a = .67f*t + 2*PI*n/3, dx = cosf(a), dz = sinf(a);
            const V root = {s.x + 2.42f*dx, PEAK_UP + s.y + .46f*sinf(2*a), s.z + 2.42f*dz};
            const V tip = {root.x-.82f*dz, root.y+.85f, root.z+.82f*dx};
            const V crown = {tip.x+.28f*dz, tip.y-.61f, tip.z-.28f*dx};
            limb(root, tip, .035f, .046f, 4, 0xffd37b);
            for (int side = -1; side <= 1; side += 2)
                quad(root, (V){crown.x+.25f*dx*side, crown.y+.25f, crown.z+.25f*dz*side},
                     tip, crown, side > 0 ? 0xfff5dc : 0xa6dee9);
        }
    }
    if (k->aim[i].ticks) {
        const float r = 1.65f + 2.6f*k->aim[i].ticks/squallWarns(g);
        for (int n = 0; n < 16; n++) {
            if ((n+1)%4 == 0)
                continue;
            const float a = PI*n/8, b = PI*(n+1)/8;
            V from = {k->aim[i].x+r*cosf(a), PEAK_UP + k->aim[i].y-.89f, k->aim[i].z+r*sinf(a)};
            V to = {k->aim[i].x+r*cosf(b), from.y, k->aim[i].z+r*sinf(b)};
            limb(from, to, .107f, .107f, 4, 0xffb06e);
        }
    }
    aglow(first);
}
static void flyingBits(const Game *g, float t) {
    const PeakTrip *k = &g->winds.peak;
    const int who = lastFlyer(&g->p);
    const int first = nv;
    for (int i = 0; i < HAILSTONES; i++) {
        const Flying *q = k->hail + i;
        if (!q->left)
            continue;
        const V m = {q->x, PEAK_UP + q->y, q->z};
        const int from = k->source[i];
        if (from == RAKE_TILES) {
            const V a = {.55f*cosf(6*t), .55f*sinf(6*t), .16f};
            limb(addV(m, a), addV(m, scaleV(a, -1)), .48f, .49f, 4, 0xc65a38);
        } else {
            ball(m, .56f, from == FLINT_SPARK ? 0xffe280 : 0xf2faff);
            if (from == FLINT_SPARK)
                limb((V){m.x-.24f, m.y-.88f, m.z}, (V){m.x+.24f, m.y+.88f, m.z}, .087f, .07f, 4, 0xfff6d7);
        }
        limb(m, (V){m.x - 1.6f * q->u, m.y - 1.6f * q->v, m.z - 1.6f * q->w}, .4f, .01f, 6,
             from == TATTER_TWIST ? 0xe7a588 : from == RAKE_TILES ? 0xffd888 : 0x9fc8ee);
    }
    for (int i = 0; i < PUFFS_OUT; i++) { // Whatever they breathe
        const Flying *q = k->puff + i;
        if (!q->left)
            continue;
        const float age = 1 - (float)q->left / PUFF_LASTS, r = .45f + .5f * age;
        const V m = {q->x, PEAK_UP + q->y, q->z};
        for (int n = 0; n < 4; n++) {
            const float a = n * PI / 2 + t * 6;
            const V c = {m.x + .35f * r * sinf(a), m.y + .35f * r * cosf(a), m.z - .3f * n * q->w};
            if (who == KIND_FIZZ)
                ball(c, r * .5f, n % 2 ? 0xc4ecf7 : 0xe9d6ff);
            else if (who == KIND_SLEET || who == KIND_BLUEBELL)
                ball(c, r * .5f, n % 2 ? 0xffffff : 0xbfe2f7);
            else if (who == KIND_RUSTY)
                quad((V){c.x - r * .5f, c.y, c.z}, (V){c.x, c.y + r * .4f, c.z}, (V){c.x + r * .5f, c.y, c.z}, (V){c.x, c.y - r * .4f, c.z}, n % 2 ? 0xf0a13a : 0xc9402f);
            else if (who == KIND_PARCEL)
                quad((V){c.x - r * .4f, c.y - r * .4f, c.z}, (V){c.x + r * .4f, c.y - r * .4f, c.z}, (V){c.x + r * .4f, c.y + r * .4f, c.z}, (V){c.x - r * .4f, c.y + r * .4f, c.z}, n % 2 ? 0x5a9fe0 : 0xf0b84a);
            else
                ball(c, r * .5f, n % 2 ? 0xffb23c : 0xffe08a);
        }
    }
    for (int n = 0; n < boomRings(g) && g->page != COUNT_PAGE; n++) { // You can see it coming a long way off. Go over it, or under it
        const float out = boomRing(k, n), fade = fminf(1, (RING_FOR + n * RING_GAP - k->clock) / 40.f), y = PEAK_UP + boomRingHigh(n);
        if (out <= 0)
            continue;
        for (int i = 0; i < 44; i++)
            for (int j = 0; j < 6; j++) {
                V q[4];
                for (int c = 0; c < 4; c++) {
                    const float a = 2 * PI * (i + (c == 1 || c == 2)) / 44, b = 2 * PI * (j + (c > 1)) / 6, thickness = .85f * fade * (1 + .18f * sinf(5 * a + 4 * t));
                    const float from = out + thickness * cosf(b);
                    q[c] = (V){boomHome[0] + from * sinf(a), y + .35f * sinf(5 * a + t * 3) + thickness * sinf(b), boomHome[2] + from * cosf(a)};
                }
                quad(q[0], q[1], q[2], q[3], between(n ? 0x7f97f0 : 0xa79ff0, BOLTLIGHT, .5f + .5f * sinf(2 * PI * j / 6)));
            }
    }
    aglow(first);
}
void peakScene(const Game *g, float t) {
    const PeakTrip *k = &g->winds.peak;
    static Still sea, heaps[PEAK_HEAPS - 1], rock;
    const unsigned look = 1 + (unsigned)lrintf(k->light * 12);
    const float light = (look - 1) / 12.f;
    if (!stillAgain(&sea, look)) {
        darkSea(light);
        stillKeep(&sea);
    }
    if (!stillAgain(&rock, look)) {
        spire(light);
        stillKeep(&rock);
    }
    for (int i = 0; i < PEAK_HEAPS - 1; i++)
        if (inView(peakHeaps[i][0], peakHeaps[i][2], peakHeaps[i][3] + 6) && !stillAgain(heaps + i, look)) {
            heapOf(peakHeaps[i], i, light);
            stillKeep(heaps + i);
        }
    dudgeon(g, t);
    for (int i = 0; i < MUTTERS && g->page != COUNT_PAGE; i++) {
        const bool done = g->p.peak & (unsigned)MUTTER_DONE << i;
        if (done && !k->gone[i])
            continue;
        const WindSpot s = mutterAt(g, i, NULL);
        if (!done)
            airMarks(g, i, t);
        if (inView(s.x, s.z, 9))
            squall(i, (V){s.x, PEAK_UP + s.y, s.z}, t, done ? 1 - (float)k->gone[i] / GONE_FOR : .1f * k->hurt[i], g->winds.near == i + 1);
    }
    flyingBits(g, t);
    lightningHere(g, t);
    drivingRain(g, t);
    if (g->page == COUNT_PAGE)
        counting(g, t);
    // The way home's a ring of ordinary sunshine
    const int first = nv;
    for (int i = 0; i < 18; i++) {
        const float a = 2 * PI * i / 18 + t * .1f;
        lump((V){4.4f * sinf(a), PEAK_UP + 14 + 4.4f * cosf(a), -PEAK_WIDE + 4}, .8f, 7, 1, .25f);
    }
    aglow(first);
}
void grumblingHeap(const Game *g, float t) { // From the ordinary round. It's a long way off, and you can hear it from here
    static Still kept;
    const bool calm = g->p.peak & BOOM_CALM;
    const float light = calm ? .92f : .11f * muttersDone(&g->p);
    const WindSpot *q = windGoals + GO_PEAK;
    if (!inView(q->x, q->z, 20))
        return;
    if (!stillAgain(&kept, 1 + (unsigned)(light * 100))) {
        heapOf((float[]){q->x - 6, q->y + 6, q->z + 9, 13}, 3, light);
        stillKeep(&kept);
    }
    if (calm)
        return;
    const float glow = fmaxf(0, sinf(t * .7f));
    const int first = nv;
    for (int k = 0; k < 3; k++) {
        const float here = .8f * glow * glow * (k == (int)(t * .7f / (2 * PI)) % 3), u = .2f + light;
        thick((V){q->x - 10 + 5 * k, PEAK_UP + q->y - 4 + 5 * (k == 1), q->z + 1 + (k != 1)}, 3.6f, 9, stormy(0, u, here), stormy(1, u, here), stormy(2, u, here));
    }
    for (int k = 0; k < 9; k++) { // It stands up over everything else, and it's flat on top
        const float a = 2 * PI * k / 9 + .05f * t, r = k < 3 ? 2.5f : 8;
        thick((V){q->x - 6 + r * sinf(a), PEAK_UP + q->y + (k < 3 ? 14 : 19), q->z + 9 + r * cosf(a)}, k < 3 ? 5 : 4, 7, stormy(0, .5f + light, 0), stormy(1, .5f + light, 0), stormy(2, .6f + light, 0));
    }
    aglow(first);
}
void stormPost(const Game *g, float t) { // Everything the riders knew about it, cut deep, so that it'd last
    const V m = {-7, 0, 1.2f};
    const Stand s = {m, 1, 0, 1, 1}; // It faces the path
    const bool over = g->p.peak & PEAK_TOLD;
    taper(m.x, 0, m.z, .3f, .26f, .16f, 9, 0x9a94a0);
    taper(m.x, .1f, m.z, .17f, .13f, 2.5f, 8, OLDWOOD);
    for (int k = 0; k < 2; k++) // Iron bands
        limb((V){m.x, .5f + 1.95f * k, m.z}, (V){m.x, .58f + 1.95f * k, m.z}, .19f - .03f * k, .19f - .03f * k, 8, 0x4a4a5c);
    const V a = in(&s, 0, 1.52f, .19f);
    box3(a.x, a.y - .56f, a.z, .05f, 1.1f, .62f, OLDWOOD);
    box3(a.x, a.y + .54f, a.z, .12f, .07f, .7f, shade(OLDWOOD, .7f));
    box3(a.x, a.y - .62f, a.z, .08f, .06f, .66f, shade(OLDWOOD, .7f));
    for (int k = 0; k < 6; k++) { // Dudgeon across the top, and five under it. And how many times
        const float y = 1.92f - .165f * k - .04f * !!k, face = .253f, from = k ? .5f : .36f, till = k ? .16f : -.36f;
        for (int n = 0; n < (k ? 5 : 7); n++) { // Cut with a knife, a stroke at a time
            const float w = (from - till) / (k ? 5 : 7), x = from - w * n;
            part(&s, (V){x, y - .04f, face}, (V){x - .25f * w, y + .045f, face}, k ? .011f : .017f, k ? .011f : .017f, 3, 0x33231f);
            part(&s, (V){x - .25f * w, y + (n % 2 ? .045f : -.04f), face}, (V){x - .75f * w, y + (n % 3 ? -.02f : .045f), face}, k ? .011f : .017f, k ? .011f : .017f, 3, 0x33231f);
        }
        for (int n = 0; k && n < 6 - k / 2; n++)
            part(&s, (V){.06f - .07f * n, y - .045f, face}, (V){.06f - .07f * n, y + .045f, face}, .01f, .01f, 3, 0x33231f);
        if (k && over) // One more
            part(&s, (V){-.44f, y - .055f, face}, (V){-.44f, y + .055f, face}, .017f, .017f, 3, PALEWOOD);
    }
    // A brass dragon on top, that turns with the wind
    const float w = .5f * sinf(.6f * t) + .2f * sinf(2.3f * t);
    limb((V){m.x, 2.55f, m.z}, (V){m.x, 2.92f, m.z}, .03f, .025f, 5, 0x4a4a5c);
    const Stand d = {{m.x, 2.95f, m.z}, sinf(w), cosf(w), 1, 1};
    part(&d, (V){0, 0, -.38f}, (V){0, .03f, .2f}, .02f, .085f, 6, 0xc99a4c);
    part(&d, (V){0, .03f, .2f}, (V){0, .15f, .4f}, .08f, .05f, 6, 0xc99a4c);
    ball(in(&d, 0, .18f, .45f), .075f, 0xc99a4c);
    for (int k = -1; k <= 1; k += 2) {
        part(&d, (V){.05f * k, .06f, .05f}, (V){.42f * k, .3f, -.12f}, .035f, .015f, 4, 0xe0b566);
        part(&d, (V){.05f * k, .05f, -.05f}, (V){.34f * k, .16f, -.24f}, .03f, .012f, 4, 0xe0b566);
    }
    // And a storm lantern, lit for as long as somebody ought to know
    limb(in(&s, -.6f, 2.02f, .25f), in(&s, -.6f, 1.78f, .25f), .012f, .012f, 3, 0x4a4a5c);
    const V l = in(&s, -.6f, 1.62f, .3f);
    limb((V){l.x, l.y + .13f, l.z}, (V){l.x, l.y + .2f, l.z}, .12f, .03f, 7, 0x4a4a5c);
    limb((V){l.x, l.y - .15f, l.z}, (V){l.x, l.y - .11f, l.z}, .12f, .12f, 7, 0x4a4a5c);
    const int first = nv;
    limb((V){l.x, l.y - .11f, l.z}, (V){l.x, l.y + .13f, l.z}, .09f, .09f, 7, g->p.peak & BOOM_CALM ? 0x8d93b4 : between(0xff8a3c, 0xffc96a, .5f + .5f * sinf(3 * t)));
    aglow(first);
    contact(HOP_HILL, m.x, m.z, .5f, .45f, 130);
}
void hatbox(const Game *g, float t) { // What's left of it. There's a strap
    const bool out = skyPicked(&g->p) == SKY_STORMY;
    const V m = {-5, 0, 1.7f};
    box3(m.x, 0, m.z, .5f, .5f, .5f, 0xd99a5a);
    limb((V){m.x, .5f, m.z}, (V){m.x, 1.02f, m.z}, .4f, .4f, 14, 0x575a86);
    for (int k = 0; k < 2; k++)
        limb((V){m.x, .58f + .3f * k, m.z}, (V){m.x, .64f + .3f * k, m.z}, .415f, .415f, 14, 0xc99a4c);
    const float shake = out ? 0 : .012f * sinf(t * 23) * fmaxf(0, sinf(t * .8f));
    if (!out) {
        const V lid = {m.x + shake, 1.02f, m.z};
        const int first = nv; // It gets out round the edge a bit
        limb(lid, (V){lid.x, lid.y + .03f, lid.z}, .405f, .405f, 14, between(0x575a86, COLDGLOW, .15f + .6f * fmaxf(0, sinf(t * .8f))));
        aglow(first);
        limb((V){lid.x, lid.y + .03f, lid.z}, (V){lid.x, lid.y + .17f, lid.z}, .44f, .44f, 14, 0x454870);
        for (int k = 0; k < 8; k++) { // The strap goes right over
            const float a = PI * k / 8, b = PI * (k + 1) / 8;
            limb((V){lid.x, .62f + .6f * fminf(1, 1.6f * sinf(a)), m.z + .475f * cosf(a)}, (V){lid.x, .62f + .6f * fminf(1, 1.6f * sinf(b)), m.z + .475f * cosf(b)}, .035f, .035f, 4, 0x8f4a34);
        }
        box3(m.x + .02f, .98f, m.z - .46f, .13f, .13f, .05f, 0xe0b566);
        return;
    }
    limb((V){m.x + .1f, .3f, m.z - .62f}, (V){m.x + .16f, .36f, m.z - .75f}, .44f, .44f, 14, 0x454870);
    const int first = nv;
    const float glow = .5f * fmaxf(0, sinf(.9f * t)); // It's as tall as you are, and no taller
    twist(.98f, 1.86f, 6, (float[]){m.x, 0, m.z}, (float[]){.07f, .36f}, .1f, 2.2f * t, .2f, .15f, glow);
    for (int k = 0; k < 7; k++) {
        const float a = 2 * PI * k / 7 + 1.1f * t, r = .34f + .06f * speck(k);
        thick((V){m.x + r * sinf(a), 1.86f + .07f * speck(k + 9), m.z + r * cosf(a)}, .15f + .05f * speck(k + 20), 7, stormy(0, .2f, glow), stormy(1, .2f, glow), stormy(2, .2f, glow));
    }
    thick((V){m.x, 1.92f, m.z}, .28f, 8, stormy(0, .2f, glow), stormy(1, .2f, glow), stormy(2, .2f, glow));
    aglow(first);
}
void peakSky(const Game *g) { // Laid over the ordinary one. The mountains show through
    const PeakTrip *k = &g->winds.peak;
    const float glow = .16f * stormLight(g);
    for (int i = 0; i < 12; i++) {
        const float u = (i + .5f) / 12;
        const Color c = between(between(0x14142c, 0x454669, u), between(0xf0a080, 0xffe6b4, u), k->light);
        rect(0, 40 * i, 640, 40, between(c, COLDGLOW, glow), 222 - 60 * k->light);
    }
}
Color peakAir(const Game *g) {
    return between(0x3d3e62, 0xf6cfae, g->winds.peak.light);
}
bool peakCamera(const Game *g) {
    if (g->page != COUNT_PAGE)
        return false;
    // Once the answer is in, let the opening fill the sky without
    // losing the outside of the funnel or covering the rim with text.
    const PeakTrip *k = &g->winds.peak;
    const float u = k->right && k->go == COUNTS-1 ? clamp((90-k->right)/54.f, 0, 1) : 0;
    const float pull = u*u*(3-2*u);
    eye = (V){1.2f, PEAK_UP + 33.6f + 3.5f*pull, 6.2f - 16*pull};
    yaw = -.05f;
    pitch = .16f - .049f*pull;
    return true;
}

// ---- What it says on the glass
void peakPanel(const Game *g) {
    static const char *const names[] = {"Howl", "Rake", "Harrow", "Flint", "Tatter", "Dudgeon", "Down to the round"};
    const WindTrip *w = &g->winds;
    const PeakTrip *k = &w->peak;
    const Save *p = &g->p;
    const WindSpot q = goalSpot(g);
    int metres=(int)dist(dist(q.x - w->x, q.z - w->z), q.y - w->y);
    if (TOUCH_UI) touchFlight(g,names[k->goal],metres);
    else {
        panel(16, 12, 330, 46);
        label(30, 22, 0, w->steer ? TEAL : GOLD, "<  %s  >", names[k->goal]);
        label(-312, 22, 0, CREAM, "%dm", metres);
    }
    int inset=touchInset();
    panel(436+2*inset, 12, 188, 46);
    for (int i = 0; i < PATIENCE; i++) // How much more of this your dragon can take
        icon(450 + 2*inset + 33 * i, 21, 28, I_PAW, i < k->pips ? k->ouch && i == k->pips - 1 ? CREAM : GOLD : 0x4a5274);
    const bool boomUp = (p->peak & (EVERY_MUTTER | BOOM_CALM)) == EVERY_MUTTER;
    static const char *const hit[] = {"Hail! Keep moving, or loop", "Lightning! Watch for where the air glows", "The thunder caught you. Over it, or under"};
    const int warn = boltWarns(g);
    const float under = dist(w->x - k->boltX, w->z - k->boltZ);
    static const char *const dodge[MUTTERS] = {
        "Howl   /   Turn across the wind, or loop",
        "Rake   /   Two tiles. Between them or below",
        "Harrow   /   Hail, side by side! Climb over it",
        "Flint   /   A tall spark! Turn to one side",
        "Tatter   /   Two throws. Keep turning"
    };
    static const char *const shelter[MUTTERS] = {
        "Howl pulls west. Find the feathers on the east side",
        "Rake   /   Look for the feathers below the tiles",
        "Harrow   /   There's quiet air above the hail",
        "Flint   /   Feathers on the far side, to the north",
        "Tatter   /   Follow the feathers round the rock"
    };
    int incoming = -1;
    for (int i = 0; i < MUTTERS; i++)
        if (k->aim[i].ticks && (incoming < 0 || k->aim[i].ticks < k->aim[incoming].ticks))
            incoming = i;
    if (k->riled && !(p->peak & BOOM_CALM)) {
        int top=TOUCH_UI ? 76 : 65;
        panel(16, top, 306, 38);
        label(28, top+10, 0, CREAM, "Rest %ds to listen again", (k->riled+59)/60);
    }
    if (w->gust && !w->near) {
        const float side = w->drift*cosf(w->yaw+w->orbit);
        panel(436+2*inset, 65, 188, 38);
        label(-530-2*inset, 75, 0, CREAM, "%s", fabsf(side) < .6f ?
              (w->drift*sinf(w->yaw+w->orbit) < 0 ? "Headwind" : "Tailwind") :
              side < 0 ? "<<  Wind left" : "Wind right  >>");
    }
    const char *say = w->home > 6                     ? "Keep holding, and you'll fly home"
                      : k->ouch > 30                  ? hit[k->by]
                      : k->bolt && k->bolt < warn && under < 12 ? under < BOLT_WIDE + 1 ? "You're right under it. MOVE!" : "The air's glowing. Don't be under it"
                      : incoming >= 0                 ? dodge[incoming]
                      : w->near && w->hold            ? w->near == AT_BOOM + 1 ? "Hold steady... watch for the flash" : "Hold steady... it's blowing itself out"
                      : w->near                       ? "Slow right down, and hold steady"
                      : boomUp && k->act == BOOM_GATHER ? boomRings(g) > 1 ? "It's closing. TWO rings. Get right down under" : "It's closing. Get well above, or below"
                      : boomUp && k->act == BOOM_RING   ? "Here it comes! Over it, or under it"
                      : boomUp && k->clock              ? "It's open! Breathe into the pale place"
                      : k->goal < MUTTERS && !k->riled && (w->steer || dist(q.x-w->x,q.z-w->z) < 28)
                                                        ? shelter[k->goal]
                      : w->steer                        ? "Your dragon knows the way"
                      : p->peak & BOOM_CALM             ? "You can see all the way to Hearthvale"
                                                        : TOUCH_UI ? "Breathe or loop. Get close and hold steady." :
                                                          "A: breathe   X: loop   Or go close, and hold steady";
    panel(16+inset, 426, 608, 42);
    label(-320-inset, 438, 0, w->near || k->ouch || w->home > 6 || (boomUp && k->act != BOOM_REST) ? GOLD : CREAM, "%s", say);
    if (w->hold) {
        panel(230+inset, 386, 180, 26);
        rect(238+inset, 394, 164 * w->hold / ((w->near == AT_BOOM + 1 ? 1 : 3) * STEADY_FOR), 10, GOLD, 255);
    }
}
void countPanel(const Game *g) {
    const PeakTrip *k = &g->winds.peak;
    const int thunder = COUNT_FLASH + COUNT_BEAT * countFor(k->go);
    const bool asking = k->beat >= countLasts(k->go) && !k->right;
    panel(16, 12, 360, 46);
    label(32, 20, 1, GOLD, "How far off is the middle?");
    panel(520, 12, 104, 46);
    for (int i = 0; i < COUNTS; i++)
        icon(532 + 28 * i, 22, 26, I_SPARK, i < k->go || (i == k->go && k->right) ? GOLD : 0x4a5274);
#if defined(__APPLE__)
    if (TOUCH_UI) { dfThunder(k,asking,thunder); return; }
#endif
    if (asking) {
        panel(130, 340, 380, 76);
        for (int i = 1; i <= COUNT_MOST; i++) {
            const bool on = i == k->say;
            rect(146 + 59 * (i - 1), 354, 50, 48, on ? 0xfff0d8 : 0x2b3050, 255);
            label(-(171 + 59 * (i - 1)), 364, 1, on ? 0x2a2438 : MUTED, "%d", i);
        }
    }
    panel(16, 426, 608, 42);
    label(-320, 438, 0, k->right ? TEAL : GOLD, "%s", k->right ? k->go == COUNTS - 1 ? "ONE. It's right overhead, and it's open. UP!" : "That's it. The middle's coming closer" : asking ? "<  >  How many beats?       A   Say it" : k->beat < COUNT_FLASH ? k->nearly ? "Not quite. It'll flash again. Count..." : "There! Now count till the thunder..." : k->beat < thunder ? "One elephant... two elephants..." : "THUNDER");
}
