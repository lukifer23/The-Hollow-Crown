// Things to see from a long way off, out where there was only grass. They stand
// clear of every path. What's solid is in fixtures, in world.c.
#include "wall.h"
#include "rig.h"

enum { LIMESTONE = 0xcdbb9c, MOSSY = 0x7d9a5c, HAY = 0xe8c25a, TWINE = 0xa8703a, BRICKED = 0x9a8f8c, BLUE_ICE = 0x9fdcf2, PACKED = 0xe9f3fb };

static float foot(int area, float x, float z) {
    return countryGround(area, x, z);
}
static float some(int seed) {
    unsigned n = (unsigned)seed * 7919u + 77u;
    n = (n ^ n >> 15) * 2246822519u;
    return (n ^ n >> 13) % 1000 * .001f;
}
// A ring of blocks standing on edge, from one angle to another
static void archStones(V middle, float cosine, float sine, float in, float out, float deep, float from, float to, int n, Color c, int seed) {
    for (int i = 0; i < n; i++) {
        float a = from + (to - from) * i / n, b = from + (to - from) * (i + .94f) / n, jut = .08f * some(seed + i);
        V p[8];
        for (int k = 0; k < 8; k++) {
            float t = k & 1 ? b : a, r = k & 2 ? out + jut : in, d = k & 4 ? deep : -deep, u = r * cosf(t);
            p[k] = (V){middle.x + u * cosine + d * sine, middle.y + r * sinf(t), middle.z - u * sine + d * cosine};
        }
        Color tint = shade(c, .9f + .22f * some(seed + i + 30));
        quad(p[0], p[1], p[3], p[2], shade(tint, .82f));
        quad(p[4], p[5], p[7], p[6], tint);
        quad(p[2], p[3], p[7], p[6], shade(tint, 1.18f));
        quad(p[0], p[1], p[5], p[4], shade(tint, .62f));
        if (!i) // Hardly anything shows between two stones
            quad(p[0], p[2], p[6], p[4], shade(tint, .76f));
        if (i == n - 1)
            quad(p[1], p[3], p[7], p[5], shade(tint, .9f));
    }
}
// Half an aqueduct. Nobody in Windmere remembers what it carried.
static void brokenArch(void) {
    const float x = 32, z = -10;
    float y = fminf(foot(WINDMERE, x - 3, z), foot(WINDMERE, x + 3, z)) - .4f;
    for (int j = -1; j <= 1; j += 2)
        for (int i = 0; i < 5; i++)
            box3(x + 3.2f * j + .05f * (some(i + 3 * j) - .5f), y + .98f * i, z, .86f - .02f * i, .95f, .92f - .02f * i, shade(LIMESTONE, .84f + .2f * some(i * 7 + j)));
    archStones((V){x, y + 4.85f, z}, 1, 0, 2.38f, 3.3f, .84f, 0, PI, 11, LIMESTONE, 5);
    box3(x - 3.62f, y + 4.9f, z, .42f, 3.24f, .82f, shade(LIMESTONE, .82f));
    box3(x - 2.72f, y + 6.95f, z, .5f, 1.2f, .81f, shade(LIMESTONE, .88f));
    for (int i = 0; i < 4; i++) // The road on top gives out half way
        box3(x - 3.5f + 1.12f * i, y + 8.12f, z, .55f, .4f + .06f * (i & 1), .95f, shade(LIMESTONE, .92f + .06f * i));
    archStones((V){x + 6.4f, y + 4.85f, z}, 1, 0, 2.38f, 3.3f, .84f, PI, PI * .72f, 3, LIMESTONE, 25); // One more started, and stopped
    for (int i = 0; i < 6; i++) { // What fell
        float a = some(i + 60) * 2.4f, u = x + 4.9f + 1.5f * cosf(a * 3), v = z + 1.5f * sinf(a * 4);
        taper(u, foot(WINDMERE, u, v) - .25f, v, .4f + .2f * some(i), .28f, .55f + .3f * some(i + 9), 5, shade(LIMESTONE, .78f + .2f * some(i + 4)));
    }
    Wall west = {x - 3.2f, y, z + .94f, 0, 1, .9f};
    vine(west, -.2f, 5.6f, .5f, 0xfff0d4, 71);
    vine((Wall){x + 4.08f, y, z, 1, 0, .9f}, .1f, 4.4f, -.3f, 0, 77);
    for (int i = 0; i < 3; i++)
        taper(x - 3.3f + 1.4f * i, y + 8.5f, z + .4f * (i & 1 ? 1 : -1), .5f, .2f, .24f, 5, MOSSY);
}
static void bale(V o, float turn, float r, float half) {
    V u = {sinf(turn) * half, 0, cosf(turn) * half}, out = {cosf(turn), 0, -sinf(turn)};
    linkBeam(addV(o, scaleV(u, -1)), addV(o, u), r, r, 8, HAY);
    for (int j = -1; j <= 1; j += 2) {
        linkBeam(addV(o, scaleV(u, .52f * j - .05f)), addV(o, scaleV(u, .52f * j + .05f)), r * 1.025f, r * 1.025f, 8, TWINE);
        for (int k = 0; k < 2; k++) { // The end, and the curl in the middle of it
            V heart = addV(o, scaleV(u, k ? 1.03f * j : j));
            float wide = k ? r * .6f : r;
            for (int i = 0; i < 8; i++) {
                float a = i * PI / 4, b = a + PI / 4;
                tri(heart, addV(heart, addV(scaleV(out, wide * sinf(a)), (V){0, wide * cosf(a), 0})),
                    addV(heart, addV(scaleV(out, wide * sinf(b)), (V){0, wide * cosf(b), 0})), k ? 0xf6da84 : 0xcfa84a);
            }
        }
    }
}
static void hayfield(void) {
    static const float at[][3] = {{-34.4f, 27.2f, .2f}, {-32.2f, 27.6f, .32f}, {-31, 30.6f, 1.3f}, {-36.6f, 30.4f, 2.2f}};
    for (int i = 0; i < 4; i++)
        bale((V){at[i][0], foot(WINDMERE, at[i][0], at[i][1]) + .82f, at[i][1]}, at[i][2], .95f, .78f);
    bale((V){-33.3f, foot(WINDMERE, -33.3f, 27.4f) + 2.36f, 27.4f}, .26f, .93f, .78f); // Somebody got one up there
    float y = foot(WINDMERE, -33.3f, 27.4f) + 3.2f;
    limb((V){-33.3f, y, 27.4f}, (V){-33.3f, y + 1.1f, 27.4f}, .035f, .03f, 4, TWINE);
    tri((V){-33.3f, y + 1.08f, 27.4f}, (V){-33.3f, y + .58f, 27.4f}, (V){-32.55f, y + .85f, 27.6f}, 0xd9524a);
}
// How much of each side is still up. Nothing at all is the way in, though there isn't anything in there.
static float tumbled(int i) {
    return i == 8 ? 0 : i > 6 && i < 11 ? 1.7f + .9f * some(i) : 5.2f + 1.1f * some(i + 40);
}
// Somebody kept a watch over Bellwater once.
static void tumbledown(void) {
    const float x = 45, z = 46;
    float y = foot(BELLWATER, x, z) - .7f;
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6, broken = tumbled(i);
        for (int k = 0; k * 1.45f < broken; k++) {
            float lo = 1.45f * k, hi = fminf(lo + 1.42f, broken), r = 2.5f - .08f * k, q = r - .55f;
            V p[4] = {{x + r * sinf(a), y + lo, z + r * cosf(a)}, {x + r * sinf(b), y + lo, z + r * cosf(b)},
                      {x + q * sinf(b), y + lo, z + q * cosf(b)}, {x + q * sinf(a), y + lo, z + q * cosf(a)}};
            V t[4];
            for (int c = 0; c < 4; c++)
                t[c] = (V){p[c].x, y + hi, p[c].z};
            Color tint = shade(BRICKED, .8f + .3f * some(i * 5 + k));
            quad(p[0], p[1], t[1], t[0], tint);
            quad(p[2], p[3], t[3], t[2], shade(tint, .7f));
            if (hi >= broken - .01f || k == 0)
                quad(t[0], t[1], t[2], t[3], shade(tint, 1.2f));
            if (tumbled((i + 1) % 12) < hi) // Only where the next one's gone
                quad(p[1], p[2], t[2], t[1], shade(tint, .84f));
            if (tumbled((i + 11) % 12) < hi)
                quad(p[0], p[3], t[3], t[0], shade(tint, .84f));
        }
    }
    for (int i = 0; i < 2; i++) { // Two windows with the evening in them
        float a = (i ? 1.5f : 4.5f) * PI / 6;
        Wall w = {x + 2.33f * sinf(a), y, z + 2.33f * cosf(a), sinf(a), cosf(a), .6f};
        panelAt(w, 0, 2.7f, .2f, .95f, .02f, 0x2f3148);
        tri(pt(w, -.2f, 3.65f, .02f), pt(w, .2f, 3.65f, .02f), pt(w, 0, 3.95f, .02f), 0x2f3148);
    }
    vine((Wall){x - 2.42f, y, z, -1, 0, 1}, .2f, 4.5f, -.4f, 0xa678d8, 91);
    vine((Wall){x, y, z + 2.42f, 0, 1, 1}, -.2f, 4.7f, .4f, 0, 97);
    for (int i = 0; i < 5; i++) {
        float a = 4.1f + .34f * i, r = 3.1f + .7f * some(i + 80), u = x + r * sinf(a), v = z + r * cosf(a);
        taper(u, foot(BELLWATER, u, v) - .2f, v, .34f + .14f * some(i), .24f, .5f, 5, shade(BRICKED, .8f + .2f * some(i + 7)));
    }
}
// An igloo. The door's just big enough for something small.
static void igloo(void) {
    const float x = -16, z = -21;
    float y = foot(SPINE, x, z) - .25f;
    for (int k = 0; k < 5; k++) {
        float a = k * .3f, b = a + .3f;
        for (int i = 0; i < 12; i++) {
            float u = (i + .5f * (k & 1)) * PI / 6, v = u + PI / 6 * .97f;
            float r = 2 * cosf(a), q = 2 * cosf(b), lo = 2 * sinf(a), hi = 2 * sinf(b);
            quad((V){x + r * sinf(u), y + lo, z + r * cosf(u)}, (V){x + r * sinf(v), y + lo, z + r * cosf(v)},
                 (V){x + q * sinf(v), y + hi, z + q * cosf(v)}, (V){x + q * sinf(u), y + hi, z + q * cosf(u)},
                 (Color[]){PACKED, 0xd6e8f6, 0xc4dcf0}[(i * 2 + k) % 3]);
        }
    }
    taper(x, y + 1.9f, z, .32f, .1f, .16f, 8, PACKED);
    // The porch, on the side the road's on
    archStones((V){x + 2.05f, y + .2f, z}, 0, 1, .62f, .95f, .55f, 0, PI, 7, 0xdcecf8, 3);
    quad((V){x + 2.4f, y + .22f, z - .6f}, (V){x + 2.4f, y + .22f, z + .6f}, (V){x + 1.7f, y + .8f, z + .5f}, (V){x + 1.7f, y + .8f, z - .5f}, 0x34507a);
    int first = nv; // And somebody's left a lamp in
    taper(x + 2.2f, y + .3f, z + .3f, .1f, .07f, .22f, 5, 0xffcf7a);
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
static void iceArch(void) {
    const float x = 38, z = -8;
    const float cosine = .8f, sine = .6f;
    // Down to the lower foot. It's on a hill.
    float y = fminf(foot(SPINE, x + 3.9f * cosine, z - 3.9f * sine), foot(SPINE, x - 3.9f * cosine, z + 3.9f * sine)) - .1f;
    archStones((V){x, y + .6f, z}, cosine, sine, 2.6f, 3.9f, .8f, -.2f, PI + .2f, 10, BLUE_ICE, 11);
    archStones((V){x, y + .75f, z}, cosine, sine, 3.88f, 4.25f, .92f, .5f, PI - .5f, 6, PACKED, 23);
    for (int i = 0; i < 7; i++) {
        float a = .7f + i * .29f, r = 2.62f, h = .5f + .5f * some(i + 13);
        taper(x + r * cosf(a) * cosine, y + .6f + r * sinf(a) - h, z - r * cosf(a) * sine, .02f, .13f, h, 4, 0xd8f4ff);
    }
    for (int j = -1; j <= 1; j += 2)
        for (int i = 0; i < 3; i++) {
            float u = x + (3.5f + .5f * i) * j * cosine, v = z - (3.5f + .5f * i) * j * sine + .8f * (i - 1);
            taper(u, foot(SPINE, u, v) - .2f, v, .34f - .06f * i, .05f, 1.6f - .4f * i, 5, i & 1 ? BLUE_ICE : 0xc4e8f8);
        }
}
// A ring you could dance in, if you were small, or felt like it
static void mushroomRing(void) {
    static const Color caps[] = {0xe0588f, 0x6fd8c8, 0xf0a04a};
    const float x = 16, z = -21;
    for (int i = 0; i < 7; i++) {
        float a = i * 2 * PI / 7 + .3f, u = x + 3.4f * sinf(a), v = z + 3.4f * cosf(a), y = foot(BLACKROOT, u, v) - .2f, h = 1.2f + 1.5f * some(i + 5), r = .75f + .5f * some(i + 15);
        Color c = caps[i % 3];
        linkBeam((V){u, y, v}, (V){u, y + h, v}, .2f, .15f, 5, 0xf0dcc4);
        linkBeam((V){u, y + h - .1f, v}, (V){u, y + h + .06f, v}, .1f, r, 7, 0xc99ab0);
        linkBeam((V){u, y + h + .06f, v}, (V){u, y + h + .36f, v}, r, r * .62f, 7, c);
        linkBeam((V){u, y + h + .36f, v}, (V){u, y + h + .68f, v}, r * .62f, 0, 7, shade(c, 1.15f));
        int first = nv;
        for (int k = 0; k < 4; k++) {
            // Flat on every other side of the cap
            float b = (2 * k + .5f) * 2 * PI / 7, sn = sinf(b), cs = -cosf(b), low = r * .9f * .92f + .015f, high = r * .9f * .72f + .015f, w = .11f;
            V at[2] = {{u + low * sn, y + h + .06f + .3f * .08f / .38f + .015f, v + low * cs}, {u + high * sn, y + h + .06f + .3f * .28f / .38f + .015f, v + high * cs}};
            quad((V){at[0].x + w * cs, at[0].y, at[0].z - w * sn}, (V){at[1].x + w * cs, at[1].y, at[1].z - w * sn},
                 (V){at[1].x - w * cs, at[1].y, at[1].z + w * sn}, (V){at[0].x - w * cs, at[0].y, at[0].z + w * sn}, 0xfff2cf);
        }
        for (int k = first; k < nv; k++)
            verts[k].a = 0; // The spots shine
    }
}
void farSights(int area) {
    switch (area) {
    case WINDMERE:
        brokenArch();
        hayfield();
        break;
    case BELLWATER:
        tumbledown();
        break;
    case SPINE:
        igloo();
        iceArch();
        break;
    case BLACKROOT:
        mushroomRing();
        break;
    }
}
