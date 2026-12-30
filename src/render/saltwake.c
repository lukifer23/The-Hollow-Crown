#include <stdlib.h>
#include "dungeon.h"
#include "masonry.h"

// Saltwake. Limewash over tarred plinths, copper beaten like the fins of
// a fish. The vent in every roof once carried the salt smoke out to sea.
enum {
    PITCH = 0x33283e,
    TEAK = 0x744139,
    LIME = 0xffdfb9,
    TIDE = 0x267276,
    SURF = 0x59b6a6,
    REEF = 0xe85a42,
    DEEP = 0x174960,
    BRASS = 0xe29938,
    RUST = 0x9f4230,
    FOAM = 0xb7ecd8
};

// Copper beaten into overlapping scales, laid over one side of a swept roof.
// Every other course is offset, and here and there one has gone green.
static void finScales(float x, float y, float z, float w, float d, float h, Color c) {
    enum { ROWS = 4 };
    for (int r = 0; r < ROWS; r++) {
        float lo = r / (float)ROWS, hi = lo + .74f / ROWS;
        int n = 5 + r % 2;
        for (int k = 0; k < n; k++) {
            float u = -1 + 2.f * k / n, v = u + 2.f / n, m = (u + v) * .5f;
#define ON(U, T) (V){x + w * (U) * (1 - .29f * (T)), y + (1 - (T)) * (.30f * fabsf(U) - .16f) + (T) * h + .035f, z + d * (1 - (T)) * 1.012f}
            unsigned odd = (unsigned)(k * 7 + r * 13 + (int)(x * 3)) % 11;
            Color one = odd == 3 ? SURF : shade(c, .86f + .05f * odd + .06f * r);
            V a = ON(u, lo + .09f), b = ON(v, lo + .09f), e = ON(m, lo + .005f);
            quad(a, b, ON(v, hi), ON(u, hi), one);
            tri(a, e, b, shade(one, .82f));
#undef ON
        }
    }
}
static void finRoof(float x, float y, float z, float w, float d, float h, int kind, bool small) {
    const Color tile[] = {TIDE, DEEP, RUST};
    Color c = tile[kind];
    // A swept ridge with raised corners. The seam follows the roof pitch
    // and continues across the lip in the colours of the local sailmaker.
    for (int s = -1; s <= 1; s += 2) {
        V a = {x - w, y + .14f, z + s * d}, b = {x, y - .16f, z + s * d},
          e = {x + w, y + .14f, z + s * d};
        V p = {x - .71f * w, y + h, z}, q = {x + .71f * w, y + h, z};
        quad(a, b, q, p, shade(c, s < 0 ? .73f : 1.12f));
        tri(b, e, q, shade(c, s < 0 ? .82f : 1.19f));
        tri((V){x + s * w, y + .14f, z - d}, (V){x + s * w, y + .14f, z + d}, s < 0 ? p : q,
            shade(c, s < 0 ? .65f : 1.33f));
        if (small)
            continue;
        finScales(x, y, z, w, d * s, h, c);
        limb(a, b, .077f, .087f, 4, BRASS);
        limb(b, e, .087f, .077f, 4, BRASS);
        limb(a, p, .09f, .06f, 4, SURF);
        limb(e, q, .09f, .06f, 4, SURF);
        V tip = {x + s * .87f * w, y + h + .55f, z};
        limb(s > 0 ? q : p, tip, .13f, .025f, 4, SUNLIT);
        for (int k = -2; k <= 2; k++) {
            float u = .23f * k;
            V start = {x + w * u, y - .12f + .30f * fabsf(u), z + s * d};
            limb(start, (V){x + .66f * w * u, y + h + .04f, z}, .05f, .04f, 3, shade(c, 1.38f));
        }
    }
    if (!small)
        box3(x, y + h - .085f, z, w * .75f, .17f, .12f, BRASS);
}

static void grate(float x, float y, float z, float half, bool east, bool lit) {
    Color c = lit ? 0xffc773 : SURF;
    for (int k = 0; k < 2; k++) {
        float r = half - k * .095f;
        box3(x, y + k * .098f, z, east ? .137f + .075f * k : r, half * 2.48f - k * .19f,
             east ? r : .137f + .075f * k, k ? c : PITCH);
    }
    box3(x, y, z, east ? .269f : .047f, half * 2.48f, east ? .047f : .269f, TEAK);
    box3(x, y + half * 1.66f, z, east ? .271f : half, .065f, east ? half : .271f, TEAK);
}

// Two fronts face the lane without a public door. One dries fish over
// the sill. At the other, the cork line still runs through the net.
static void dryingRack(const Face *f, float y, bool net) {
    slab(f, 0, y + 2.18f, .12f, .8f, .1f, .15f, TEAK);
    if (net) {
        // Pull the middle down a little as the corks take the weight.
        // Each crossing is two flat strands on the limewash.
        for (int i = 0; i < 6; i++) {
            float x = (i - 2.5f) * .275f, drop = 1.38f - .56f * fabsf(x);
            float base = y + 2.2f - drop;
            V knot = upon(f, x, base, .27f);
            taper(knot.x, base - .12f, knot.z, .071f, .118f, .13f, 5, i % 2 ? LIME : REEF);
            taper(knot.x, base + .01f, knot.z, .118f, .071f, .094f, 5, i % 2 ? REEF : LIME);
            for (int k = -1; k <= 1; k += 2) {
                if ((i == 0 && k < 0) || (i == 5 && k > 0))
                    continue;
                float u = x + k * .275f, other = 1.38f - .56f * fabsf(u);
                for (int r = 0; r < 4; r++) {
                    float y0 = y + 2.2f - drop * r * .25f, y1 = y + 2.2f - other * (r + 1) * .25f;
                    float z = .16f + r * .028f + k * .007f;
                    quad(upon(f, x - .031f, y0, z), upon(f, x + .031f, y0, z),
                         upon(f, u + .031f, y1, z + .028f), upon(f, u - .031f, y1, z + .028f), k > 0 ? TIDE : DEEP);
                }
            }
        }
    } else
        for (int i = -1; i <= 1; i++) {
            float x = .52f * i, v = y + 1.9f + i * .11f;
            facing(f, x, v, .16f, .022f, y + 2.2f - v, TEAK);
            tri(upon(f, x - .15f, v, .2f), upon(f, x + .15f, v, .2f), upon(f, x, v - .26f, .2f), REEF);
            quad(upon(f, x, v - .16f, .2f), upon(f, x - .18f, v - .56f, .2f), upon(f, x, v - .81f, .2f),
                 upon(f, x + .18f, v - .56f, .2f), i ? FOAM : SURF);
            facing(f, x + .035f, v - .64f, .21f, .04f, .079f, DEEP);
        }
}
static void tideHome(const TideHouse *t, bool small) {
    float x = t->x, z = t->z, y = ground(x, z), w = t->w, d = t->d, h = t->h;
    float eave = h * .61f;
    Color c = t->roof == 1 ? 0xe7b887 : t->roof ? 0xfbd7af : 0xdca179;
    box3(x, y - 1.8f, z, w, eave + 1.89f, d, c);
    finRoof(x, y + eave, z, w + .66f, d + .64f, h * .28f, t->roof, small);
    taper(x, y + h * .75f, z, .42f, .31f, h * .19f, 5, PITCH);
    taper(x, y + h * .94f, z, .64f, 0, h * .078f, 5, BRASS);
    if (small) {
        for (int s = -1; s <= 1; s += 2)
            for (int a = -1; a <= 1; a += 2) {
                float u = x + w * .45f * s, v = z + d * a;
                quad((V){u - .52f, y + 1.3f, v + .25f * a}, (V){u + .52f, y + 1.3f, v + .25f * a},
                     (V){u + .52f, y + 2.6f, v + .25f * a}, (V){u - .52f, y + 2.6f, v + .25f * a},
                     DEEP);
                u = x + (w + .25f) * s;
                v = z + d * .45f * a;
                quad((V){u, y + 1.3f, v - .52f}, (V){u, y + 1.3f, v + .52f},
                     (V){u, y + 2.6f, v + .52f}, (V){u, y + 2.6f, v - .52f}, DEEP);
            }
        return;
    }
    box3(x, y - .51f, z, w + .05f, 1.26f, d + .05f, SLATE);
    box3(x, y + eave - .34f, z, w + .13f, .25f, d + .13f, TEAK);
    int front = tideFront(t);
    for (int s = -1; s <= 1; s += 2) {
        for (int a = -1; a <= 1; a += 2) {
            box3(x + s * (w - .08f), y - .28f, z + a * (d - .08f), .18f, eave + .2f, .18f, TEAK);
            grate(x + s * w * .49f, y + eave * .27f, z + a * d, .47f, false, a == 1);
        }
        grate(x + w * front, y + 1.04f, z + d * .58f * s, .435f, true, s == 1);
    }
    Face f = {x + front * w, z, front, 0};
    if (saltDoor(t) < 0)
        dryingRack(&f, y, front > 0);
    else {
        box3(x + front * w, y, z, .14f, 2.43f, .73f, PITCH);
        box3(x + front * w, y, z, .17f, 2.2f, .58f, TIDE);
        box3(x + front * w, y + 1.54f, z, .188f, .12f, .39f, SUNLIT);
        for (int k = 0; k < 5; k++)
            box3(x + front * (w + .43f), y + 2.44f, z + .38f * (k - 2), .64f, .14f, .19f,
                 k % 2 ? LIME : REEF);
    }
    // Whoever lives here. Shutters, a lamp, pots and something drying outside.
    int who = abs((int)(x * 3 + z));
    const Color paint[] = {REEF, TIDE, BRASS, 0x7c5a8c};
    for (int s = -1; s <= 1; s += 2) {
        shutterPair(&f, d * .58f * s * front, y + 1.04f, .435f, 1.08f, paint[who % 4]);
        if (s < 0)
            flowerBox(&f, d * .58f * s * front, y + .98f, .5f, who + s);
    }
    wallLantern(&f, .98f, y + 1.9f, SUNLIT);
    for (int s = -1; s <= 1; s += 2) {
        Face g = {x, z + s * d, 0, s};
        plate(&g, 0, y + .75f, .05f, .09f, eave - 1.05f, TEAK);
        for (int k = -1; k <= 1; k += 2)
            quad(upon(&g, w * .92f * k, y + eave * .27f + 1.37f, .05f), upon(&g, w * .92f * k, y + eave * .27f + 1.6f, .05f), upon(&g, w * .45f * k, y + eave - .34f, .05f), upon(&g, w * .34f * k, y + eave - .34f, .05f), TEAK);
        plate(&g, 0, y + eave * .27f + 1.24f, .05f, w * .95f, .13f, TEAK);
        // Limewash comes off in patches, and the older coat shows.
        for (int k = 0; k < 3; k++)
            facing(&g, w * (-.78f + .66f * k), y + .86f + .27f * ((who + k) % 4), .012f, .32f + .11f * ((who + k) % 3), .15f, shade(c, .87f));
    }
    if (who % 2) { // A net over a rail
        Face g = {x, z + d, 0, 1};
        slab(&g, 0, y + eave * .82f, .3f, w * .72f, .07f, .07f, TEAK);
        for (int k = -4; k < 5; k++) { // Two flat strands from every knot
            for (int o = -1; o <= 1; o += 2) {
                V top = upon(&g, w * .15f * k, y + eave * .82f, .36f), low = upon(&g, w * .15f * k + .26f * o, y + eave * .42f, .38f);
                tri(top, low, (V){low.x + .05f, low.y + .02f, low.z}, o > 0 ? 0xc9b48a : 0xa89272);
            }
            if (k & 1) {
                V p = upon(&g, w * .15f * k, y + eave * .42f, .42f);
                limb((V){p.x, p.y - .1f, p.z}, (V){p.x, p.y + .08f, p.z}, .1f, 0, 4, k > 0 ? REEF : SUNLIT);
            }
        }
    } else { // Supper, a row of it
        Face g = {x, z + d, 0, 1};
        facing(&g, 0, y + eave * .80f, .36f, w * .72f, .03f, 0xc9b48a);
        for (int k = 0; k < 6; k++) {
            float u = w * (-.6f + .24f * k), top = y + eave * .80f;
            Color fish = k % 3 ? MOONLIT : SURF;
            quad(upon(&g, u, top - .02f, .37f), upon(&g, u + .17f, top - .32f, .39f), upon(&g, u, top - .7f, .37f), upon(&g, u - .17f, top - .32f, .39f), fish);
            tri(upon(&g, u, top - .62f, .38f), upon(&g, u + .16f, top - .88f, .38f), upon(&g, u - .16f, top - .88f, .38f), shade(fish, .8f));
        }
    }
    float side = d * .84f * (who % 3 ? 1 : -1);
    taper(x + front * (w + .52f), y - .1f, z + side, .34f, .31f, .82f, 6, TEAK);
    linkBeam((V){x + front * (w + .52f), y + .27f, z + side}, (V){x + front * (w + .52f), y + .35f, z + side}, .37f, .37f, 6, BRASS);
}

// Water uses one horizontal plane with a fixed world-space tile grid.
// The same plane is used by movement and aerial recovery. The shallows
// are painted on the relief, leaving a white ring along either bank.
static void brine(int i, int j, bool small) {
    int step = small ? 8 : 4;
    for (int u = 0; u < 32; u += step)
        for (int v = 0; v < 32; v += step) {
            int x = i * 32 + u, z = HEART_Z + j * 32 + v;
            if (x < -40 || x >= 40 || z + step <= -652 || z >= -535)
                continue;
            float a = fmaxf(z, -652), b = fminf(z + step, -535);
            float h = ground(x + step * .5f, (a + b) * .5f);
            // Keep the far mesh slightly wider than the detailed waterline.
            if (h > (small ? 8 : 6))
                continue;
            float y = BRINE_LEVEL;
            Color c = h < -2 ? 0x2388a4 : h < .4f ? 0x389fb1 : 0x5dc3bf;
            unsigned k = (unsigned)x * 593u + (unsigned)z * 353u;
            quad((V){x, y, a}, (V){x + step, y, a}, (V){x + step, y, b}, (V){x, y, b},
                 shade(c, .93f + ((k >> 4) % 8) * .014f));
            if (!small && h < .6f && ((k >> 4) & 3))
                tri((V){x + .3f, y + .025f, a + 1}, (V){x + 2.2f, y + .025f, a + .88f},
                    (V){x + 3.6f, y + .025f, a + 1.14f}, h < -2 ? 0x56bfd2 : FOAM);
        }
}

void tidePage(int i, int j, bool small) {
    if (j >= -COUNTRY_SIDE - SOUTH_SIDE)
        return;
    if (i >= -2 && i < 2)
        brine(i, j, small);
    for (int s = -1; s <= 1; s += 2) {
        float x, z;
        stitchBell(s, &x, &z);
        if (blockX(x) != i || blockZ(z) != j)
            continue;
        float y = ground(x, z);
        taper(x, y - 1, z + 1, .19f, .12f, 4.22f, 5, TEAK);
        box3(x, y + 2.9f, z + .52f, .16f, .21f, .86f, TEAK);
        if (small)
            taper(x, y + 2, z, .48f, .22f, .93f, 5, SUNLIT);
    }
    if (i > 0)
        for (int k = 0; k < nTideHouses; ++k) {
            const TideHouse *t = tideHouses + k;
            if (blockX(t->x) == i && blockZ(t->z) == j)
                tideHome(t, small);
        }
    for (int k = 0; k < SALT_CALLS && !small; k++)
        if (blockX(sites[CALL_DOOR + k].x) == i && blockZ(sites[CALL_DOOR + k].z) == j)
            callFront(k);
    for (int k = THREE_BUCKETS; k < EVERY_CALL && !small; k++)
        if (blockX(sites[callDoor(k)].x) == i && blockZ(sites[callDoor(k)].z) == j)
            callFront(k);
}

static void daymark(float x, float y, float z, bool small) {
    int n = small ? 6 : 10;
    taper(x, y - 3, z, 4.9f, 4.48f, 6, n, SLATE);
    // Build the bands end-to-end. Two nested shells shimmer at long
    // range on the handheld depth buffer.
    const float band[] = {3, 4.5f, 7.4f, 12.5f, 15.4f, 21};
    for (int k = 1; k < COUNT(band); ++k) {
        float u = band[k - 1], v = band[k];
        taper(x, y + u, z, 4.51f - (u - 3) * .112f, 4.51f - (v - 3) * .112f, v - u, n,
              k % 2 ? LIME : REEF);
    }
    taper(x, y + 21, z, 2.52f, 4.37f, 2.4f, n, TIDE);
    taper(x, y + 23.4f, z, 4.46f, 4.46f, .51f, n, BRASS);
    for (int s = -1; s <= 1; s += 2) {
        taper(x + 3 * s, y + 23.8f, z, .39f, .28f, 6.8f, small ? 4 : 6, PITCH);
        if (!small) {
            taper(x + s * 3.5f, y - .4f, z, .7f, .61f, 4.56f, 6, COPPER);
            taper(x + s * 3.5f, y + 4.16f, z, 1.15f, 0, 1.58f, 6, BRASS);
        }
    }
    wheel((V){x, y + 27, z}, 3.15f, .33f, small ? 10 : 24, BRASS);
    wheel((V){x, y + 27, z + .06f}, 2.86f, .115f, small ? 8 : 22, PEARL);
    // The old lamp is gone. Glaziers hung one diamond-shaped pane.
    V mid = {x, y + 27, z};
    tri((V){x, y + 29.8f, z}, (V){x - 1.81f, mid.y, z}, (V){x, y + 24.2f, z}, FOAM);
    tri((V){x, y + 29.8f, z}, (V){x + 1.81f, mid.y, z}, (V){x, y + 24.2f, z}, MOONLIT);
    taper(x, y + 30.05f, z, 4.26f, 1.24f, 1.82f, 8, DEEP);
    taper(x, y + 31.86f, z, 1.32f, 0, 2.97f, 5, BRASS);
    if (small)
        return;
    for (int k = 0; k < 6; k++) {
        float a = k * .84f;
        V a1 = {x + sinf(a) * (4.31f - .318f * k), y + 4 + 2.84f * k,
                z + cosf(a) * (4.31f - .318f * k)};
        box3(a1.x, a1.y, a1.z, .42f, 1.31f, .42f, DEEP);
    }
    box3(x, y, z + 4.29f, 1.05f, 3.21f, .35f, PITCH);
    box3(x, y, z + 4.43f, .86f, 2.94f, .23f, DEEP);
    wheel((V){x, y + 2.1f, z + 4.69f}, .57f, .13f, 16, SUNLIT);
    for (int k = 0; k < 12; k++) {
        float a = k * PI / 6;
        taper(x + 4.24f * sinf(a), y + 23.9f, z + 4.24f * cosf(a), .075f, .059f, 1.18f, 4, BRASS);
    }
    dais(x, y + 25.08f, z, 4.4f, .26f, 12, SUNLIT);
}

static void tideCourt(float x, float y, float z, bool small) {
    box3(x, y - 1.74f, z, 3.4f, 2.37f, 3.4f, SLATE);
    box3(x, y + .63f, z, 3.42f, .3f, 3.42f, LIME);
    box3(x, y + .93f, z, 2.25f, 4.86f, 2.25f, TIDE);
    for (int s = -1; s <= 1; s += 2)
        for (int t = -1; t <= 1; t += 2) {
            float u = x + s * 3, v = z + t * 3;
            taper(u, y + .92f, v, .35f, .27f, 5.21f, small ? 4 : 6, TEAK);
            if (small)
                continue;
            for (int k = 0; k < 6; k++) {
                taper(u, y + 1.44f + k * .415f, v, .396f - .006f * k, .38f - .006f * k,
                      k == 0 ? .104f : .061f, 6, k == 0 ? MOONLIT : BRASS);
            }
            taper(u, y + 4.89f, v, .31f, .81f, .92f, 6, BRASS);
            grate(x + s * 2.25f, y + 2.1f, z + t * 1.17f, .625f, true, true);
            grate(x + t * 1.17f, y + 2.1f, z + s * 2.25f, .625f, false, true);
        }
    box3(x, y + 5.62f, z, 3.48f, .4f, 3.48f, REEF);
    finRoof(x, y + 6, z, 4.72f, 4.72f, 2.7f, 0, small);
    taper(x, y + 7.7f, z, 2.29f, 1.8f, 3.38f, 6, LIME);
    taper(x, y + 11, z, 2.64f, .23f, 3.66f, 6, TIDE);
    taper(x, y + 14.55f, z, .32f, .06f, 2.44f, 5, BRASS);
    tri((V){x, y + 16.95f, z}, (V){x, y + 15.44f, z}, (V){x + 4, y + 15.11f, z + 1}, REEF);
    if (!small) {
        for (int k = 0; k < 3; k++)
            box3(x + 3.37f + .43f * k, y - .45f, z, .23f, 1.3f - .26f * k, 1.55f, 0xad806b);
        for (int s = -1; s <= 1; s += 2) {
            wheel((V){x, y + 10, z + 2 * s}, .97f, .14f, 16, BRASS);
            rune(RUNE_SUN, (V){x, y + 10, z + 2.02f * s}, .75f, true, REEF);
        }
    }
}

static void lanternLoft(float x, float y, float z, bool small) {
    box3(x, y - 1.8f, z, 3.87f, 4.2f, 3.89f, SLATE);
    box3(x, y + 2.4f, z, 3.85f, 4.2f, 3.88f, REEF);
    box3(x, y + 6.6f, z, 3.54f, 3.56f, 3.61f, LIME);
    finRoof(x, y + 6.36f, z, 4.52f, 4.52f, 1.63f, 1, small);
    finRoof(x, y + 10, z, 4.56f, 4.57f, 2.86f, 0, small);
    box3(x - 2.1f, y + 11, z - 2.24f, .47f, 2.73f, .54f, RUST);
    if (small)
        return;
    for (int d = -1; d <= 1; d += 2) {
        for (int k = -1; k <= 1; k++) {
            grate(x + 3.53f * d, y + 7.61f, z + k * 2.1f, .61f, true, true);
            grate(x + k * 2.1f, y + 7.61f, z + 3.6f * d, .61f, false, true);
            grate(x + k * 2.1f, y + 3.35f, z + 3.87f * d, .54f, false, false);
        }
    }
    box3(x + 3.875f, y + .14f, z, .045f, 5.45f, 3.5f, PITCH);
    for (int k = 0; k < 2; k++) {
        float v = y + .76f + 2.37f * k;
        box3(x + 3.96f, v, z, .26f, .14f, 3.58f, TEAK);
        for (int i = -2; i <= 2; i++) {
            float u = x + 4.01f, a = z + 1.26f * i;
            taper(u, v + .13f, a, .32f, .43f, .28f, 5, BRASS);
            taper(u, v + .41f, a, .43f, .32f, .77f, 5, i == 2 && !k ? MOONLIT : SUNLIT);
            taper(u, v + 1.18f, a, .39f, .11f, .36f, 5, TIDE);
        }
    }
}

static void pans(float x, float y, float z, bool small) {
    box3(x, y - 1.2f, z, 4.09f, 1.76f, 3.22f, SLATE);
    box3(x + 2.61f, y + .54f, z, 1.42f, 4.6f, 3.18f, LIME);
    finRoof(x + 1.77f, y + 5, z, 2.87f, 3.86f, 2.4f, 2, small);
    for (int s = -1; s <= 1; s += 2) {
        taper(x + 2.52f, y + 5, z + s * 1.91f, .42f, .59f, s < 0 ? 4.75f : 3.68f, 6, TIDE);
        if (!small) {
            box3(x - 2.04f, y + .53f, z + s * 1.47f, 1.81f, .47f, 1.31f, TEAK);
            box3(x - 2.04f, y + 1, z + s * 1.47f, 1.62f, .075f, 1.12f, s < 0 ? SURF : FOAM);
            for (int k = 0; k < 3; k++)
                taper(x - 3.03f + k, y + 1.07f, z + 1.47f * s + .22f * k, .59f, .22f,
                      .27f + .13f * k, 6, LIME);
            V joint = {x - .56f, y + 2.73f, z + s * 1.52f};
            limb((V){x + 1.5f, y + 2.73f, joint.z}, joint, .18f, .18f, 6, COPPER);
            limb(joint, (V){x - .56f, y + 1.66f, joint.z}, .19f, .225f, 6, COPPER);
        }
    }
}

static void windFish(float x, float y, float z, bool small) {
    taper(x, y - 1, z, 1.86f, .91f, 2.3f, 6, SLATE);
    taper(x, y + 1.3f, z, .28f, .135f, 11.65f, 5, TEAK);
    V head = {x, y + 12, z}, body = {x + 2, y + 12.2f, z + .64f},
      tail = {x + 6, y + 13.1f, z + 1.97f};
    limb(head, body, .64f, 1.28f, 7, REEF);
    limb(body, tail, 1.29f, .29f, 7, BRASS);
    V end = {tail.x + 2.4f, tail.y + .2f, tail.z + .91f};
    tri(tail, (V){end.x, end.y + 1.3f, end.z}, (V){end.x - .84f, end.y, end.z - .24f}, REEF);
    tri(tail, (V){end.x - .84f, end.y, end.z - .24f}, (V){end.x, end.y - 1.3f, end.z}, RUST);
    if (small)
        return;
    for (int s = -1; s <= 1; s += 2) {
        V spot = {body.x - .74f, body.y + .25f, body.z - .22f + s * 1.08f};
        limb(spot, (V){spot.x, spot.y, spot.z + .07f * s}, .34f, .32f, 7, LIME);
        limb(spot, (V){spot.x - .05f, spot.y, spot.z + .11f * s}, .19f, .17f, 6, PITCH);
        tri(body, (V){body.x + 3, body.y - .85f, body.z + 2.45f * s},
            (V){tail.x - .82f, tail.y, tail.z}, TIDE);
        V anchor = {x + .31f * s, y + 1.21f, z + .68f};
        limb(anchor, head, .034f, .034f, 3, LIME);
    }
    for (int k = 0; k < 14; k++)
        box3(x, y + 1.41f + k * .55f, z + .67f - .035f * k, .39f - .019f * k, .057f, .063f, BRASS);
}

static V strake(V a, V b, float t) {
    return (V){a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
}

static void brokenHull(float x, float y, float z, bool small) {
    // The ferry boat wore a reed goose at the prow. Both carved eyes
    // still point out to the water, though most of the paint is gone.
    V bow = {x, y + 4.49f, z - 5.22f};
    V throat = {x, y + 4.87f, z - 5.027f};
    V head = {x, y + 5.29f, z - 5.237f};
    limb(bow, throat, .283f, .159f, 6, FOAM);
    limb(throat, head, .16f, .171f, 6, LIME);
    limb((V){x, y + 5.33f, z - 4.986f}, (V){x, y + 5.287f, z - 5.42f}, .169f, .237f, 8, LIME);
    limb((V){x, y + 5.28f, z - 5.419f}, (V){x, y + 5.157f, z - 5.833f}, .162f, 0, 6, BRASS);
    if (!small) {
        limb((V){x - .225f, y + 5.344f, z - 5.299f}, (V){x + .225f, y + 5.344f, z - 5.299f}, .072f,
             .072f, 7, PITCH);
        V socket = {x + 1.77f, y + 5.758f, z - .938f};
        limb(throat, socket, .039f, .033f, 4, TEAK);
        for (int k = 1; k < 8; k++) {
            V a = strake(throat, socket, k * .12f), b = strake(throat, socket, k * .12f + .08f);
            V tip = strake(a, b, .47f);
            tip.y -= k % 3 ? .53f : .309f;
            tip.x += .107f;
            tri(a, b, tip, k % 3 == 0 ? REEF : k % 3 == 1 ? SUNLIT : SURF);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        V a = {x, y + .76f, z - 5}, b = {x + 2.68f * s, y - .61f, z - .71f},
          c = {x + 2.41f * s, y + .34f, z + 4};
        V d = {x, y + 4.6f, z - 5.24f}, e = {x + 2.04f * s, y + 2.43f, z - .93f},
          f = {x + 1.99f * s, y + 2.73f, z + 4.34f};
        if (small)
            quad(a, b, e, d, s < 0 ? TIDE : TEAK);
        else {
            const Color paint[] = {DEEP, TIDE, TEAK, BRONZE, TEAK, RUST, BRASS, TIDE, LIME};
            for (int i = 0; i < COUNT(paint); i++) {
                float lo = i / 9.f, hi = (i + 1) / 9.f;
                V u = strake(a, d, hi), v = strake(b, e, hi);
                quad(strake(a, d, lo), strake(b, e, lo), v, u, paint[i]);
                if (i >= 2 && i < 7)
                    limb(u, v, .045f, .031f, 4, i == 6 ? SUNLIT : PITCH);
            }
            for (int k = 0; k < 4; k++) {
                V u = strake(strake(a, d, .152f), strake(b, e, .15f), .11f + .216f * k);
                V v = strake(strake(a, d, .99f), strake(b, e, .99f), .114f + .217f * k);
                u.x += s * .09f;
                v.x += s * .085f;
                limb(u, v, .117f, .075f, 4, BRONZE);
            }
        }
        quad(b, c, f, e, s < 0 ? DEEP : RUST);
        limb(d, e, .19f, .15f, 4, PITCH);
        limb(e, f, .15f, .17f, 4, TEAK);
        if (small)
            continue;
        for (int k = 0; k < 5; k++) {
            float t = z - 1 + k * 1.22f;
            limb((V){x + 1.93f * s, y + 2.43f + .09f * k, t},
                 (V){x + 2.89f * s, y - .4f + .21f * k, t}, .16f, .14f, 4, BRONZE);
        }
        float r = s > 0 ? .204f : .16f, u = x + 1.809f, v = z + .4f * s;
        Color glaze = s > 0 ? TIDE : 0xffd498;
        taper(u, y + 2.601f, v, r * .829f, r, .071f, 8, PITCH);
        taper(u, y + 2.667f, v, r, r + .026f, .305f, 8, glaze);
        taper(u, y + 2.97f, v, r + .026f, r + .027f, .019f, 8, s > 0 ? FOAM : SUNLIT);
        taper(u, y + 2.989f, v, r - .007f, r - .007f, .003f, 8, s > 0 ? 0x543236 : TEAK);
        for (int j = 0; j < 6; ++j) {
            float a = j * PI / 6, b = a + PI / 6;
            limb((V){u, y + 2.817f + .112f * cosf(a), v + s * (r + .029f + .117f * sinf(a))},
                 (V){u, y + 2.817f + .112f * cosf(b), v + s * (r + .029f + .117f * sinf(b))}, .023f,
                 .025f, 5, s > 0 ? FOAM : BRASS);
        }
        if (s < 0) {
            V last = {u + .152f, y + 2.653f, v - .051f};
            for (int k = 1; k <= 5; k++) {
                V m = {u + .155f + k * .0061f, y + 2.651f + k * .068f,
                       v + (k % 2 ? .041f : 0) - .035f};
                limb(last, m, .012f, .011f, 5, 0xbe651a);
                last = m;
            }
        } else {
            for (int j = 0; j < 2; j++)
                taper(u, y + 2.74f + .083f * j, v, r + .014f + j * .008f, r + .016f + j * .008f,
                      .021f, 8, FOAM);
        }
    }
    box3(x, y + 2.36f, z + 1.35f, 2.19f, .24f, 3.04f, TEAK);
    if (!small) {
        // A faded cloth laid each year for the two ferry hands.
        for (int k = 0; k < 11; k++)
            box3(x + .77f, y + 2.601f, z - 1.088f + .218f * k, 1.263f, .009f, .108f,
                 (k == 0 || k == 10) ? BRASS : (k % 3 == 0 ? DEEP : TIDE));
        for (int k = 0; k < 6; k++) {
            float u = x + .44f + .222f * k;
            box3(u, y + 2.61f, z - .97f, .052f, .01f, .032f, FOAM);
            box3(u, y + 2.61f, z + .97f, .052f, .01f, .032f, FOAM);
        }
    }
    // The old side bench is just wide enough for three little guests.
    if (!small) {
        for (int i = 0; i < 4; i++)
            box3(x + 2.166f + .283f * i, y + 2.48f, z + .84f, .139f, .16f, 2.11f,
                 i % 2 ? BRONZE : TEAK);
        for (int s = -1; s <= 1; s += 2)
            limb((V){x + 2.26f, y + 1.52f, z + .84f + s * 1.79f},
                 (V){x + 3.085f, y + 2.53f, z + .84f + s * 1.79f}, .126f, .109f, 5, PITCH);
    }
    limb((V){x, y, z - 3}, (V){x + 1.79f, y + 5.8f, z - .89f}, .23f, .12f, 5, PITCH);
}

static void tollBowl(float x, float y, float z, bool small) {
    taper(x, y - 1, z, 2.36f, 2.01f, 1.37f, 8, SLATE);
    taper(x, y + .37f, z, 1.68f, .81f, .88f, 8, TIDE);
    taper(x, y + 1.25f, z, .97f, 2.21f, .81f, 10, BRASS);
    taper(x, y + 2.06f, z, 1.89f, .3f, .35f, 8, LIME);
    if (small)
        return;
    dais(x, y + 2.1f, z, 2.36f, .29f, 16, SUNLIT);
    for (int k = 0; k < 12; k++) {
        float a = k * PI / 6;
        taper(x + 1.57f * sinf(a), y + 1.82f, z + 1.57f * cosf(a), .18f, .05f, .61f, 4, FOAM);
    }
    taper(x + 2.18f, y + 1.88f, z, .24f, .34f, .27f, 7, REEF);
    taper(x + 2.2f, y + 2.15f, z, .091f, .113f, .012f, 6, RUST);
}

static void seat(float x, float y, float z, bool small) {
    box3(x, y - .91f, z, 2.19f, 1.26f, 1.66f, TEAK);
    box3(x, y + .3f, z, .62f, .67f, .81f, BRONZE);
    box3(x, y + .94f, z, .84f, .15f, .95f, REEF);
    for (int s = -1; s <= 1; s += 2) {
        limb((V){x - .61f, y + .28f, z + s * .8f}, (V){x - 1.13f, y + 2.56f, z + s * .8f}, .11f,
             .084f, 4, TEAK);
        if (!small)
            box3(x, y + 1.37f, z + s * .83f, .78f, .14f, .11f, TEAK);
    }
    quad((V){x - .74f, y + 1, z - .83f}, (V){x - .74f, y + 1, z + .83f},
         (V){x - 1.1f, y + 2.44f, z + .83f}, (V){x - 1.1f, y + 2.44f, z - .83f}, LIME);
    taper(x - 1.65f, y + .29f, z - 1.22f, .112f, .062f, 9, 4, TEAK);
    tri((V){x - 1.65f, y + 9.29f, z - 1.22f}, (V){x - 1.65f, y + 7.92f, z - 1.22f},
        (V){x + 1, y + 8.61f, z - 1.98f}, REEF);
    if (!small) {
        tri((V){x - .31f, y + 1.103f, z - .19f}, (V){x + .4f, y + 1.103f, z + .22f},
            (V){x + .15f, y + 1.128f, z - .22f}, FOAM);
    }
}

static void stitch(float x, float y, float z, bool small) {
    taper(x, y - 1.85f, z, 1.22f, .88f, 3.81f, 6, SLATE);
    taper(x, y + 1.96f, z, .92f, .33f, 1.34f, 6, COPPER);
    wheel((V){x, y + 4.34f, z}, 1.14f, .27f, 12, SUNLIT);
    if (!small) {
        taper(x, y + 1.96f, z, .39f, .18f, 1.93f, 5, DEEP);
        taper(x, y + 3.81f, z, .18f, 0, .78f, 5, MOONLIT);
    }
}

void shoreSite(int n, float y, bool small) {
    float x = waymarks[n].x, z = waymarks[n].z;
    switch (n) {
    case PASS_BOWL:
        tollBowl(x, y, z, small);
        break;
    case GULL_BACK:
        seat(x, y, z, small);
        break;
    case SHELL_KILN:
        potHouse(x, y, z, small);
        break;
    case HALF_HULL:
        brokenHull(x, y, z, small);
        break;
    case SALT_STITCH:
        stitch(x, y, z, small);
        break;
    case TIDE_COURT:
        tideCourt(x, y, z, small);
        break;
    case SUN_HOUSE:
        pans(x, y, z, small);
        break;
    case LAMP_LOFT:
        lanternLoft(x, y, z, small);
        break;
    case WIND_CUP:
        windFish(x, y, z, small);
        break;
    case DAYMARK:
        daymark(x, y, z, small);
        break;
    }
}

// A flock trades banks above the pans. No actor slots, random draws or
// collision. Let them turn in loose pairs, then coast on the return run.
static void tern(float a, float flap, float lift) {
    float c = cosf(a), s = sinf(a);
    V root = {5 + 36 * c, 11 + lift + 5 * sinf(a * 3), -591 + 42 * s};
    if (!inView(root.x, root.z, 2))
        return;
    V head = {root.x - .52f * s, root.y + .11f, root.z + .52f * c};
    V tail = {root.x + .53f * s, root.y - .09f, root.z - .53f * c};
    float beat = .3f + .44f * sinf(flap) * clamp(.6f + s, 0, 1);
    for (int d = -1; d <= 1; d += 2) {
        V wrist = {root.x + d * .61f * c, root.y + beat + .14f * d * c, root.z + d * .61f * s};
        V tip = {root.x + d * 1.15f * c + .42f * s, root.y + beat * 1.68f - .34f + d * .27f * c,
                 root.z + d * 1.15f * s - .42f * c};
        tri(head, tail, wrist, LIME);
        tri(tail, wrist, tip, SLATE);
    }
}
void saltAir(const Game *g) {
    float t = g->tick / 60.f;
    if (dist(eye.x, eye.z + 591) < 142) {
        for (int k = 0; k < 7; ++k)
            tern(t * .231f + k * .142f + (k / 3) * 2, t * 6 + k * 2.1f, k * .81f);
        for (int s = -1; s <= 1; s += 2) {
            float x, z;
            stitchBell(s, &x, &z);
            if (!inView(x, z, 2) || dist(eye.x - x, eye.z - z) > 104)
                continue;
            float y = ground(x, z) + 2.9f;
            V socket = {x, y, z};
            float sway = .26f * sinf(t * 2 + s) * sinf(.77f * t);
            V rim = {x + sway, y - .73f, z};
            limb(socket, rim, .27f, .46f, 6, BRASS);
            limb(rim, (V){x + 1.2f * sway, y - .86f, z}, .52f, .56f, 6, SUNLIT);
        }
    }
    if (inView(2, -713, 6) && dist(eye.x - 2, eye.z + 713) < 229) {
        float y = ground(2, -713) + 27;
        float r = .32f + 1.96f * powf(.5f + .5f * sinf(1.36f * t), 7);
        for (int s = -1; s <= 1; s += 2) {
            tri((V){2, y + s * r * 1.59f, -712.9f}, (V){2 + .2f * r, y, -712.9f},
                (V){2 - .2f * r, y, -712.9f}, PEARL);
            tri((V){2 + s * r * 2, y, -712.9f}, (V){2, y + .22f * r, -712.9f},
                (V){2, y - .22f * r, -712.9f}, PEARL);
        }
    }
}
