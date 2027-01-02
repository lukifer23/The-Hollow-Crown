#include "render.h"

// The road sees the sheltered side of the watch. Limestone, black flint
// footings and steep copper roofs. Five round windows share a single sun.
enum {
    ROCK = 0x867886,
    LIMESTONE = 0xc9ab93,
    TRIM = 0xead4ae,
    BASE = 0x554858,
    IRON = 0x322e43,
    SHALEROCK = 0x283b53,
    FIRED = 0xb05038,
    GILT = 0xf5b949,
    OXIDE = 0x27717a,
    COPPER = 0x358890,
    HIGH_GLASS = 0x83ded5
};

// A facade looks west (the gate and keep) or south (the postern and
// library). Distance across the face is horizontal, relief faces outward.
static V along(V origin, bool west, float across, float rise, float outward) {
    return (V){origin.x + (west ? -outward : across), origin.y + rise,
               origin.z + (west ? across : -outward)};
}
static void band(V a, bool west, float t, float h, float offset, float w, float y, float d,
                 Color col) {
    V u = along(a, west, t, h, offset);
    box3(u.x, u.y, u.z, west ? d : w, y, west ? w : d, col);
}

static void disc(V at, bool west, float r, float inside, int n, Color color) {
    for (int k = 0; k < n; k++) {
        float a = k * 2 * PI / n, b = (k + 1) * 2 * PI / n;
        V u = along(at, west, r * cosf(a), r * sinf(a), 0);
        V v = along(at, west, r * cosf(b), r * sinf(b), 0);
        if (!inside)
            tri(at, u, v, color);
        else
            quad(u, v, along(at, west, inside * cosf(b), inside * sinf(b), 0),
                 along(at, west, inside * cosf(a), inside * sinf(a), 0), color);
    }
}
// Inlay a sun in each fifth of the plate. Every triangle ends at its
// neighbor, instead of drawing small marks on top of a large flat disk.
// D16 cannot resolve those layers across a courtyard.
static void sunDial(V at, bool west, float r, bool small) {
    if (small) {
        disc(at, west, r, .54f * r, 10, GILT);
        return;
    }
    disc(at, west, r, .87f * r, 20, GILT);
    disc(at, west, .87f * r, .8f * r, 20, OXIDE);
    for (int k = 0; k < 5; ++k) {
        float a = 2 * PI * k / 5;
        float sn = sinf(a), cs = cosf(a);
        V c = along(at, west, .526f * r * sn, .526f * r * cs, 0);
        V rim[10], lens[10];
        for (int j = 0; j < 10; j++) {
            // Four chords on the outside. The two inward edges each
            // use three steps so even the inboard lens edge is round.
            float b = a + clamp(j - 5, -2, 2) * PI / 10;
            float radius = .8f * r * clamp(fminf(j, 10 - j) / 3.f, 0, 1);
            rim[j] = along(at, west, radius * sinf(b), radius * cosf(b), 0);
            float t = a + (j - 5) * PI / 5;
            float q = k == 3 && j == 6 ? .035f : .18f;
            lens[j] = along(c, west, r * q * sinf(t), r * q * cosf(t), 0);
        }
        for (int j = 0; j < 10; j++) {
            int next = (j + 1) % 10;
            quad(rim[j], rim[next], lens[next], lens[j], SHALEROCK);
            tri(c, lens[j], lens[next], 0xffde86);
        }
    }
}
static void pennant(float x, float y, float z, float size, Color cloth, bool small) {
    taper(x, y, z, .085f * size, .061f * size, size * 3.4f, 4, IRON);
    taper(x, y + size * 3.3f, z, .224f * size, 0, .53f * size, 4, GILT);
    V a = {x, y + size * 3.14f, z}, b = {x, y + size * 1.57f, z};
    V c = {x - size * 1.42f, y + size * 2.02f, z + .46f * size}, d = {c.x, y + size * 3.19f, c.z};
    quad(a, b, c, d, cloth);
    for (int i = 0; i < 2; i++) {
        V u = i ? d : c;
        V v = {x - size * (i ? 4.63f : 3.91f), y + size * (i ? 3.6f : 1.77f), z - size * .19f};
        tri(u, (V){c.x, y + size * 2.53f, c.z}, v, shade(cloth, .85f));
    }
    if (!small) {
        V m = {x - .66f * size, y + size * 2.42f, z + .21f * size};
        for (int i = -1; i <= 1; i += 2)
            disc((V){m.x, m.y, m.z + i * .09f * size}, false, .297f * size, .179f * size, 8, GILT);
    }
}

// The same rising tiers and roof profile survive the long view. Spend
// near detail on corbels and small recessed lights, below the eaves.
static void turret(const WatchWork *a, bool small) {
    float x = a->x, z = a->z, r = a->w, h = a->h, y = COURT_Y + h;
    bool high = a->kind == WARD_BELFRY, gate = a->kind == WARD_BEACON;
    Color body = gate ? LIMESTONE : high ? 0xae9090 : 0x9f8c8a;
    float start = small ? -2 : 2.73f;
    taper(x, COURT_Y + start, z, r, r * .91f, h - 1 - start, 8, body);
    taper(x, y - 1, z, .91f * r, 1.104f * r, 1.35f, 8, ROCK);
    taper(x, y + .35f, z, 1.104f * r, 1.104f * r, .61f, 8, TRIM);
    taper(x, y + .96f, z, .938f * r, .938f * r, 3.04f, 8, SHALEROCK);
    for (int k = 0; k < 8; k++) {
        float t = 2 * PI * k / 8;
        float u = cosf(t), v = sinf(t);
        float cx = x + u * r * .934f, cz = z + v * r * .934f;
        if (k % 2 == 0 || !small)
            box3(cx, y + .78f, cz, .36f, 3.22f, .36f, gate ? TRIM : ROCK);
        if (!small) {
            if (!gate || k != 4) {
                V mark = {x + r * .96f * u, COURT_Y + 5, z + r * .96f * v};
                limb(mark, (V){x + r * .951f * u, y + .34f, z + r * .951f * v}, .228f, .39f, 4,
                     ROCK);
            }
            float s = cosf(t + PI / 8), c = sinf(t + PI / 8);
            {
                float size = .23f;
                V lo = {x + r * .89f * s, y - 5.94f, z + r * .89f * c};
                limb(lo, (V){lo.x, y - 3.09f, lo.z}, size, .79f * size, 4, IRON);
            }
            V u1 = {x + r * .895f * s, y + 1.43f, z + r * .895f * c};
            limb(u1, (V){u1.x, y + 3.46f, u1.z}, .31f, .13f, 4, high ? HIGH_GLASS : 0xffce73);
        }
    }
    if (!small) {
        taper(x, COURT_Y - 1, z, 1.011f * r, r, 3.35f, 8, BASE);
        taper(x, COURT_Y + 2.35f, z, r, 1.005f * r, .38f, 8, TRIM);
        taper(x, y - 2.61f, z, .963f * r, .963f * r, .35f, 8, BASE);
        if (gate) {
            V p = {x - r - .39f, y - 9, z};
            band(p, true, 0, 4.51f, 0, 1.62f, .24f, .25f, BASE);
            for (int j = -1; j <= 1; j += 2) {
                float t = 1.19f * j;
                V a = along(p, true, t, 4.51f, 0), b = along(p, true, t, -3.64f, .106f);
                V c = along(p, true, 0, -3.64f, .36f);
                quad(a, b, c, along(p, true, 0, 4.51f, .16f), j > 0 ? FIRED : 0x953535);
                tri(b, c, along(p, true, .39f * j, -5.24f, .14f), j > 0 ? 0xe5a441 : 0xfacb65);
            }
            sunDial(along(p, true, 0, 1.43f, .63f), true, .85f, true);
        }
    }
    float roof = high ? 11.7f : gate ? 8.54f : 6.25f;
    taper(x, y + 4, z, r * 1.23f, r * 1.23f, .42f, 8, SHALEROCK);
    taper(x, y + 4.42f, z, r * 1.23f, r * .78f, 1.89f, 8, COPPER);
    taper(x, y + 6.31f, z, r * .78f, .47f, roof, 8, OXIDE);
    taper(x, y + 6.31f + roof, z, .52f, 0, 1.5f, 6, GILT);
    if (!small) {
        taper(x, y + 4.43f, z, r * 1.24f, r * 1.2f, .17f, 8, GILT);
        taper(x, y + 6.32f, z, r * .806f, r * .79f, .18f, 8, SHALEROCK);
    }
    if (gate || high)
        pennant(x, y + 6.9f + roof, z, high ? 1.83f : 1.26f, high ? GILT : FIRED, small);
}

static void rampart(const WatchWork *a, bool small) {
    bool west = a->d > a->w;
    float w = west ? a->d : a->w, d = west ? a->w : a->d;
    V c = {a->x, COURT_Y, a->z};
    float h = a->h;
    band(c, west, 0, -2, 0, w, h + 1.34f, d, 0xb5a19a);
    band(c, west, 0, h - .66f, 0, w, .66f, d + .31f, ROCK);
    int n = roundf(w * .81f);
    for (int k = 0; k < n; k++)
        band(c, west, (2 * k + 1 - n) * w / n, h, 0, .71f, 1.24f, d - .12f, LIMESTONE);
    if (small)
        return;
    band(c, west, 0, -1, 0, w, 2.34f, d + .16f, BASE);
    band(c, west, 0, 1.34f, 0, w, .32f, d + .24f, ROCK);
    band(c, west, 0, h - .83f, 0, w, .21f, d + .29f, TRIM);
    for (int k = 0; k < n; k++) {
        float t = (2 * k + 1 - n) * w / n;
        if (!(k & 1)) {
            band(c, west, t, -.7f, 0, .38f, h - .29f, d + .67f, ROCK);
            band(c, west, t, h - 1.47f, 0, .47f, .42f, d + .78f, LIMESTONE);
        } else {
            // The defenses face east. Narrow on the outside, deep on the inside.
            if (west && a->x > 450) {
                band(c, west, t, h - 5.8f, d, .34f, 2.43f, .011f, BASE);
                band(c, west, t, h - 5.8f, d, .12f, 2.32f, .034f, IRON);
                band(c, west, t, h - 5.9f, d, .48f, .25f, .22f, TRIM);
                band(c, west, t, h - 5.26f, -d, .12f, 1.77f, .023f, IRON);
            } else {
                band(c, west, t, h - 3.27f, d, .29f, .39f, .021f, ROCK);
            }
        }
    }
}

static void entrance(const WatchWork *a, bool small) {
    bool high = a->kind == WARD_ARCH;
    WatchArch arch = watchArch(high);
    float spring = arch.spring, r = arch.half, d = high ? a->w : a->d;
    float height = arch.rise;
    V o = {a->x, COURT_Y, a->z};
    int n = high ? 12 : 8;
    for (int j = 0; j < n; j++) {
        float t = PI * j / n, u = PI * (j + 1) / n;
        float s = r * cosf(t), b = r * cosf(u), v = spring + height * sinf(t),
              w = spring + height * sinf(u);
        quad(along(o, high, s, v, -d), along(o, high, b, w, -d), along(o, high, b, w, d),
             along(o, high, s, v, d), BASE);
        for (int k = -1; k <= 1; k += 2) {
            quad(along(o, high, s, v, k * d), along(o, high, b, w, k * d),
                 along(o, high, b, a->h, k * d), along(o, high, s, a->h, k * d), LIMESTONE);
            if (!small) {
                float f = k * (d + .04f);
                quad(along(o, high, s, v, f), along(o, high, b, w, f),
                     along(o, high, 1.12f * b, w + .54f, f), along(o, high, 1.12f * s, v + .54f, f),
                     j % 2 ? TRIM : 0xb58068);
            }
        }
    }
    band(o, high, 0, a->h, 0, r, .48f, d + .37f, BASE);
    if (high) {
        band(o, true, 0, a->h + .48f, 0, r, 1.7f, d, ROCK);
        band(o, true, 0, a->h + 2.18f, 0, r, .48f, d + .45f, TRIM);
        sunDial(along(o, true, 0, a->h + .26f, d + .68f), true, 1.86f, small);
    }
    if (!small)
        for (int side = -1; side <= 1; side += 2) {
            float t = side * (r - .06f);
            band(o, high, t, -.23f, 0, .28f, spring + .4f, d + .31f, BASE);
            band(o, high, t, spring - .47f, 0, .47f, .44f, d + .37f, TRIM);
            if (!high)
                band(o, high, t, -.31f, 0, .18f, 4.1f, d + .34f, 0x996845);
        }
}

// Build the lead lines into each pair of lancets. No surface decals on
// top of the panes, even when the player views the hall from the gate.
static void lancet(V at, bool west, float t, float y, float depth, float scale, bool lit) {
    V a = along(at, west, t, y, depth);
    float out = depth > 0 ? 1 : -1;
    float s = scale;
    Color glass = lit ? 0xffae53 : 0x489ca4, shine = lit ? 0xffe394 : HIGH_GLASS;
    for (int j = -1; j <= 1; j += 2) {
        float w = .63f * s * j;
        V p = along(a, west, w, 0, .095f * out), q = along(p, west, 0, s * 1.9f, 0);
        V apex = along(a, west, 0, 2.94f * s, .095f * out);
        V u = along(a, west, .74f * w, .11f * s, .166f * out), v = along(u, west, 0, s * 1.66f, 0);
        V point = along(a, west, .33f * w, 2.39f * s, .166f * out);
        V foot = along(a, west, 0, 0, .095f * out),
          seam = along(a, west, .08f * w, .11f * s, .166f * out);
        V top = along(seam, west, 0, 1.66f * s, 0);
        quad(foot, p, u, seam, IRON);
        quad(p, q, v, u, BASE);
        quad(q, apex, point, v, SHALEROCK);
        quad(seam, foot, apex, top, IRON);
        tri(apex, point, top, SHALEROCK);
        tri(top, point, v, shine);
        V lo = along(u, west, 0, .52f * s, 0), hi = along(seam, west, 0, .52f * s, 0);
        quad(u, seam, hi, lo, OXIDE);
        tri(lo, hi, top, glass);
        tri(lo, v, top, j > 0 ? shine : shade(glass, 1.11f));
        V tip = along(a, west, 0, 3.26f * s, .16f * out);
        quad(q, apex, tip, along(q, west, .31f * w, .08f * s, .092f * out),
             j > 0 ? LIMESTONE : TRIM);
    }
    band(at, west, t, y - .24f, depth, .86f * s, .24f, .38f, TRIM);
}
static void wardHouse(const WatchWork *a, bool small) {
    bool keep = a->kind == WARD_HALL;
    bool north = a->kind == WARD_FORGE || a->kind == WARD_STORE;
    float w = keep ? a->d : a->w, d = keep ? a->w : a->d;
    float h = a->h, rise = keep ? 7.24f : d * .77f;
    V at = {a->x, COURT_Y, a->z};
    Color color = keep ? OXIDE : north ? SHALEROCK : FIRED;
    band(at, keep, 0, -1, 0, w, h + 1, d, LIMESTONE);
    // Hipped roofs, with extra weight over the shorter stone eaves.
    V left = along(at, keep, -w * .68f, h + rise, 0),
      right = along(at, keep, w * .68f, h + rise, 0);
    for (int j = -1; j <= 1; j += 2) {
        V p = along(at, keep, -w - .83f, h, j * (d + .87f)),
          q = along(at, keep, w + .83f, h, j * (d + .87f));
        quad(p, q, right, left, j > 0 ? color : shade(color, .74f));
        V s = along(at, keep, j * (w + .83f), h, -d - .87f),
          t = along(at, keep, j * (w + .83f), h, d + .87f);
        tri(s, t, j > 0 ? right : left, shade(color, j > 0 ? .89f : 1.13f));
    }
    band(at, keep, 0, h - .3f, 0, w + .84f, .3f, d + .88f, SHALEROCK);
    if (keep) {
        // A tall center ridge capped by a hollow copper sun.
        V sun = along(at, true, 0, h + rise + 7, 0);
        band(at, true, 0, h + rise - 1, 0, .75f, 2.8f, .76f, BASE);
        disc(sun, true, 6.2f, 5.59f, 24, GILT);
        disc(sun, true, 5.59f, 4.74f, 24, FIRED);
        disc(sun, true, 4.74f, 4.51f, 24, GILT);
        for (int k = 0; k < 12; k++) {
            float c = cosf(k * PI / 6), s = sinf(k * PI / 6);
            limb(along(sun, true, 6 * c, 6 * s, 0), along(sun, true, 8 * c, 8 * s, 0), .63f, .02f,
                 4, GILT);
        }
    }
    if (small)
        return;
    float side = north ? -1 : 1;
    band(at, keep, 0, -.27f, 0, w + .14f, 1.31f, d + .13f, ROCK);
    band(at, keep, 0, h - 1.11f, 0, w + .19f, .55f, d + .17f, BASE);
    band(at, keep, 0, h - 1.4f, 0, w + .18f, .29f, d + .18f, TRIM);
    band(at, keep, 0, h + rise - .18f, 0, w * .7f, .35f, .26f, keep ? GILT : SHALEROCK);
    for (int j = -1; j <= 1; j += 2) {
        band(at, keep, j * (w - .35f), -.13f, 0, .57f, h - .46f, d + .26f, BASE);
        band(at, keep, j * (w - .35f), h - 1.61f, 0, .63f, .43f, d + .32f, TRIM);
        float size = keep ? 1.55f : .64f;
        int panes = keep ? 3 : w < 6 ? 1 : 2;
        for (int i = 0; i < panes; i++) {
            float t = j * (keep ? 6.34f + 2.32f * i : size + (w - 1 - size) * (i + .56f) / panes);
            float y = keep ? 4.8f : 1.77f;
            lancet(at, keep, t, y, side * d, keep ? 1.36f : size, a->kind == WARD_FORGE);
            if (keep)
                lancet(at, true, t, y + 5.45f, d, 1.36f, (i == 2) == (j > 0));
        }
    }
    float door = keep ? 2.1f : 1, hed = keep ? 6.7f : 3.37f;
    band(at, keep, 0, -.1f, side * d, door + .32f, hed + .33f, .27f, IRON);
    band(at, keep, 0, 0, side * (d + .28f), door, hed, .2f, 0x864339);
    band(at, keep, 0, 0, side * (d + .49f), .066f, hed, .05f, BASE);
    band(at, keep, 0, hed + .23f, side * d, door + .7f, .42f, .7f, TRIM);
    for (int i = 0; i < 3; i++)
        band(at, keep, 0, hed * (.17f + .3f * i), side * (d + .593f), door, .14f, .091f, GILT);
    for (int j = -1; j <= 1; j += 2) {
        V handle = along(at, keep, .32f * j, 1.38f, side * (d + .656f));
        disc(handle, keep, .18f, .118f, 9, GILT);
    }
    if (keep) {
        sunDial(along(at, true, 0, 12, d + .66f), true, 4.23f, false);
        for (int i = -1; i <= 1; i += 2)
            band(at, true, i * 4.4f, -.25f, d, .72f, h - 1.34f, .79f, ROCK);
    } else {
        band(at, false, w * .59f, h - 1, 0, .62f, rise + 2.4f, .68f, ROCK);
        band(at, false, w * .59f, h + rise + 1.4f, 0, .72f, .48f, .74f, BASE);
    }
}

// Colors by the door, a lamp for the late watch, and whatever the house is for
static void livery(const WatchWork *a) {
    bool keep = a->kind == WARD_HALL, north = a->kind == WARD_FORGE || a->kind == WARD_STORE;
    float d = keep ? a->w : a->d, side = north ? -1 : 1, out = keep ? d + .84f : d + .06f;
    V at = {a->x, COURT_Y, a->z};
    Color cloth = keep ? OXIDE : a->kind == WARD_FORGE ? 0xa8402f : north ? 0x3f6f8a : 0x7a4a86;
    for (int j = -1; j <= 1; j += 2) {
        // Between the windows
        float t = j * (keep ? 4.4f : .64f + (a->w - 1.64f) * .53f), half = keep ? .56f : .34f, top = keep ? 10.6f : 3.9f, low = keep ? 4.2f : 1.7f, mid = (top + low) * .5f;
        band(at, keep, t, top, side * out, half + .12f, .1f, .07f, GILT);
        V c[5] = {along(at, keep, t - half, top, side * (out + .03f)), along(at, keep, t + half, top, side * (out + .03f)), along(at, keep, t + half, low, side * (out + .05f)),
                  along(at, keep, t, low - half * 1.1f, side * (out + .05f)), along(at, keep, t - half, low, side * (out + .05f))};
        quad(c[0], c[1], c[2], c[4], cloth);
        tri(c[4], c[2], c[3], cloth);
        disc(along(at, keep, t, mid, side * (out + .09f)), keep, half * .62f, half * .34f, 10, GILT);
        for (int k = 0; k < 5; k++) {
            float g = k * 2 * PI / 5;
            tri(along(at, keep, t + half * .7f * sinf(g - .16f), mid + half * .7f * cosf(g - .16f), side * (out + .09f)),
                along(at, keep, t + half * .7f * sinf(g + .16f), mid + half * .7f * cosf(g + .16f), side * (out + .09f)),
                along(at, keep, t + half * .95f * sinf(g), mid + half * .95f * cosf(g), side * (out + .09f)), GILT);
        }
        // The lamps burn all day. Somebody up here is always coming in from the cold.
        V lamp = along(at, keep, j * (keep ? 3.05f : 1.27f), keep ? 3.1f : 2.55f, side * (d + (keep ? .5f : .34f)));
        limb(along(lamp, keep, 0, .42f, -side * .34f), along(lamp, keep, 0, .42f, 0), .035f, .035f, 4, IRON);
        taper(lamp.x, lamp.y + .28f, lamp.z, .16f, .03f, .16f, 5, IRON);
        taper(lamp.x, lamp.y - .07f, lamp.z, .06f, .11f, .07f, 5, IRON);
        int first = nv;
        taper(lamp.x, lamp.y, lamp.z, .09f, .12f, .28f, 5, 0xffd27c);
        for (int k = first; k < nv; k++)
            verts[k].a = 0;
        // Tubs of something hardy
        V tub = along(at, keep, j * (keep ? 7.4f : a->w - .85f), 0, side * (d + .42f));
        taper(tub.x, tub.y - .1f, tub.z, .27f, .34f, .56f, 7, 0x7d5140);
        taper(tub.x, tub.y + .4f, tub.z, .35f, .08f, .62f, 6, 0x4f7f66);
        for (int k = 0; k < 4; k++) {
            float g = k * PI / 2 + j;
            taper(tub.x + .2f * sinf(g), tub.y + .52f + .08f * (k & 1), tub.z + .2f * cosf(g), .07f, .02f, .1f, 4, k & 1 ? 0xfff0d4 : 0xe58fb0);
        }
    }
    if (a->kind == WARD_FORGE) // Shields waiting for somebody to grow into them
        for (int i = 0; i < 3; i++) {
            V s = along(at, false, -a->w + 1.1f + .78f * i, .95f + .08f * (i & 1), side * (d + .2f));
            disc(s, false, .34f, .24f, 9, GILT);
            disc(s, false, .24f, 0, 9, (Color[]){OXIDE, 0xa8402f, 0xe9ddb3}[i]);
        }
}
// The yard was laid by people who meant to stay
static void courtyard(void) {
    static const Color worn[] = {0x9c8d92, 0x857985, 0xaa9890, 0x776c7c};
    for (int i = 0; i < 9; i++)
        for (int j = 0; j < 7; j++) {
            unsigned n = (unsigned)(i * 131 + j * 977 + 7) * 2654435761u;
            n ^= n >> 15;
            if (n % 7 == 0)
                continue; // Grass wins a few
            float x = 428.5f + 2.35f * i + .5f * (n % 11) / 11, z = -41 + 2.35f * j + .5f * (n / 11 % 13) / 13, r = .74f + .3f * (n / 200 % 9) / 9;
            if (!solid(FIELD, x, z, r + .2f))
                taper(x, ground(x, z) - .12f, z, r, r * .9f, .155f, 5 + n % 3, worn[n / 64 % 4]);
        }
}

void watchPage(int i, int j, bool small) {
    if (i < 12 || i > 14 || j < -3 || j > -1)
        return;
    if (!small && blockX(438) == i && blockZ(-34) == j)
        courtyard();
    for (int n = 0; n < nWorks; n++) {
        const WatchWork *a = watchWorks + n;
        if (blockX(a->x) != i || blockZ(a->z) != j)
            continue;
        // The lookout sees both beacons through its broken lens.
        // Across the pass the hall fills the arch while its own cell
        // is still distant. Share these landmarks across both meshes.
        bool distant = small;
#if defined(DF_IOS_PORT)
        if (a->kind == WARD_ARCH || a->kind == WARD_BEACON || a->kind == WARD_HALL)
            distant = false;
#endif
        switch (a->kind) {
        case WARD_WALL:
            rampart(a, distant);
            break;
        case WARD_TURRET:
        case WARD_BELFRY:
        case WARD_BEACON:
            turret(a, distant);
            break;
        case WARD_ARCH:
        case WARD_SALLY:
            entrance(a, distant);
            break;
        default:
            wardHouse(a, distant);
            if (!distant)
                livery(a);
            break;
        }
    }
}

static void dish(V c, float radius, int n, Color color) {
    for (int k = 0; k < n; k++) {
        float a = 2 * PI * k / n, b = 2 * PI * (k + 1) / n;
        tri(c, (V){c.x + radius * cosf(a), c.y, c.z + radius * sinf(a)},
            (V){c.x + radius * cosf(b), c.y, c.z + radius * sinf(b)}, color);
    }
}

static void lookingGlass(float x, float y, float z, bool small) {
    taper(x, y - 1, z, 1.17f, 1.17f, 1.36f, 8, BASE);
    taper(x, y + .36f, z, .97f, .8f, .29f, 8, LIMESTONE);
    taper(x, y + .65f, z, .76f, .48f, .47f, 8, OXIDE);
    V o = {x, y + 2.22f, z};
    for (int pass = 0; pass < (small ? 1 : 2); pass++)
        for (int j = 0; j < 20; j++) {
            float a = j * PI * .1f, b = (j + 1) * PI * .1f, r = pass ? 1.08f : 1.19f;
            V ends[2];
            for (int k = 0; k < 2; k++) {
                float s = sinf(k ? b : a) * r, c = cosf(k ? b : a) * r;
                ends[k] = (V){o.x + .3f * s, o.y + c, o.z + .954f * s};
            }
            limb(ends[0], ends[1], pass ? .036f : .092f, pass ? .036f : .092f, 5,
                 pass ? GILT : IRON);
            if (!pass && j >= 11 && j <= 15)
                tri(ends[0], ends[1], (V){x - .22f, y + 2.22f + .67f * cosf(a), z - .68f},
                    HIGH_GLASS);
        }
}
static void breakfast(float x, float y, float z, bool small) {
    taper(x, y - .46f, z, .89f, .61f, 1.29f, 8, BASE);
    taper(x, y + .79f, z, 1.66f, 1.7f, .23f, 10, 0x98563e);
    if (small)
        return;
    taper(x, y + .76f, z, 1.68f, 1.68f, .08f, 10, GILT);
    for (int j = 0; j < 5; j++) {
        float a = j * PI * .4f, dx = sinf(a), dz = cosf(a);
        float u = x + .79f * dx, v = z + .79f * dz;
        dish((V){u, y + 1.037f, v}, .302f, 12, 0x572e39);
        dish((V){u, y + 1.044f, v}, .272f, 12, 0xac7251);
        dish((V){u, y + 1.053f, v}, .179f, 12, 0xf9c65b);
        if (j == 3)
            dish((V){u - .143f, y + 1.059f, v - .026f}, .092f, 8, 0xac7251);
        V cup = {x + dx * 1.32f, y + 1.02f, z + dz * 1.32f};
        taper(cup.x, cup.y, cup.z, .115f, .161f, .22f, 8, 0xffe0a5);
        taper(cup.x, cup.y + .18f, cup.z, .164f, .164f, .046f, 8, COPPER);
        dish((V){cup.x, cup.y + .233f, cup.z}, .122f, 8, BASE);
        V ear = {cup.x + .183f * dz, cup.y + .139f, cup.z - .183f * dx};
        limb((V){cup.x, cup.y + .197f, cup.z}, ear, .04f, .032f, 4, TRIM);
        limb(ear, (V){cup.x, cup.y + .041f, cup.z}, .032f, .029f, 4, TRIM);
    }
}

// One tattered, hollow sleeve of luminous molt. A line of claw toes
// crosses the understory from the torn margin.
static void castOff(float x, float y, float z, bool small) {
    V prev[7];
    for (int j = 0; j <= 7; j++) {
        V here[7];
        for (int i = 0; i <= 6; i++) {
            float t = i * PI / 6;
            float h = (.94f - .04f * j) * sinf(t) + .11f * sinf(j * 1.76f + t);
            here[i] = (V){x + (j - 3.5f) * .47f, y + h - .056f,
                          z + cosf(t) * (1.29f - .063f * j) + .21f * sinf(.88f * j)};
            if (i && j && !(j == 7 && i % 3 == 1)) {
                Color glint = i == 4 || j % 3 == 2 ? 0xffca59 : 0xf1a64a;
                tri(prev[i - 1], prev[i], here[i], glint);
                tri(prev[i - 1], here[i], here[i - 1], (j + i) % 3 ? 0xffe69c : 0xeff5c5);
            }
        }
        memcpy(prev, here, sizeof here);
    }
    if (!small)
        for (int step = 0; step < 13; step++) {
            float u = x - .92f * step - 2.5f, v = z + 1.2f * step + (step % 2 ? -.22f : .39f);
            float h = ground(u, v);
            for (int toe = -1; toe <= 1; toe++) {
                float a = u - .28f + .143f * toe, b = v + .21f + .17f * toe;
                limb((V){u, h + .04f, v}, (V){a, ground(a, b) + .045f, b}, .069f, .034f, 4,
                     0x6b483f);
            }
        }
}

void watchMark(int id, float y, bool small) {
    const Waymark *m = waymarks + id;
    float x = m->x, z = m->z;
    switch (id) {
    case LAUREL_POST:
        taper(x, y - .91f, z, 1, .66f, 3.18f, 6, ROCK);
        taper(x, y + 2.27f, z, .86f, .91f, .28f, 6, TRIM);
        taper(x, y + 2.55f, z, .82f, .12f, .86f, 6, OXIDE);
        if (!small) {
            V a = {x, y + .36f, z - .92f};
            box3(x, y + .31f, z - .74f, .534f, 1.8f, .142f, BASE);
            limb(a, along(a, false, 0, 1.58f, 0), .037f, .035f, 4, GILT);
            for (int k = 0; k < 6; k++) {
                float side = k % 2 ? 1 : -1;
                V p = along(a, false, 0, .176f + k * .208f, 0);
                V tip = along(p, false, .43f * side, .27f, 0);
                limb(p, along(p, false, .23f * side, .112f, 0), .048f, .105f, 4, GILT);
                limb(along(p, false, .23f * side, .112f, 0), tip, .105f, .013f, 4, GILT);
                for (int t = -1; t <= 1; t += 2) {
                    V toe = along(tip, false, t * .044f, .105f, 0);
                    limb(toe, along(toe, false, 0, .075f, 0), .035f, .018f, 5, TRIM);
                }
            }
        }
        break;
    case FAR_LENS:
        lookingGlass(x, y, z, small);
        break;
    case WATCH_SEAL:
        if (!small)
            for (int j = 0; j < 21; j++) {
                float a = j * 2 * PI / 21;
                float w = x + 1.29f * cosf(a), v = z + 1.03f * sinf(a);
                for (int leaf = -1; leaf <= 1; leaf++) {
                    V tip = {w + .25f * leaf, y + .27f + .18f * sinf(a * 5 + leaf),
                             v + .14f * sinf(j)};
                    tri((V){w - .09f, y - .036f, v}, (V){w + .09f, y - .036f, v + .066f}, tip,
                        leaf == 0 ? 0xa4b249 : 0x517451);
                }
                if (j % 4 == 1)
                    taper(w, y + .17f, v, .08f, .024f, .47f, 4, 0xffc651);
            }
        for (int j = 0; j < 9; j++)
            box3(x + (j - 4) * .28f, y - .23f, z, .134f, .373f, .925f, 0x753e35);
        for (int t = -1; t <= 1; t += 2) {
            box3(x, y + .144f, z + .677f * t, 1.24f, .107f, .11f, IRON);
            taper(x + .59f * t, y + .14f, z, .119f, .093f, .4f, 6, GILT);
        }
        limb((V){x - .59f, y + .52f, z}, (V){x + .59f, y + .52f, z}, .11f, .11f, 8, GILT);
        break;
    case HOUR_TABLE:
        breakfast(x, y, z, small);
        break;
    case KINGSLIT:
        box3(x, y - .1f, z, .69f, 1.21f, .74f, ROCK);
        box3(x, y + 1.11f, z, .73f, .16f, .79f, TRIM);
        if (!small) {
            // One arrow, set in dark stone, with its tip a finger short of the crown.
            box3(x, y + 1.27f, z, .67f, .022f, .72f, SHALEROCK);
            float h = y + 1.305f;
            limb((V){x - .42f, h, z}, (V){x - .08f, h, z}, .049f, .051f, 4, TRIM);
            tri((V){x + .119f, h, z}, (V){x - .132f, h, z + .204f}, (V){x - .132f, h, z - .204f},
                0xf97048);
            for (int t = -1; t <= 1; t += 2)
                limb((V){x - .39f, h, z + .161f * t}, (V){x - .544f, h, z}, .043f, .046f, 4, TRIM);
            for (int k = -1; k <= 1; k++)
                tri((V){x + .27f, h, z + .215f * (k - .5f)},
                    (V){x + .27f, h, z + .215f * (k + .5f)},
                    (V){x + (k ? .509f : .593f), h, z + .363f * k}, GILT);
            quad((V){x + .19f, h, z - .323f}, (V){x + .19f, h, z + .323f},
                 (V){x + .27f, h, z + .323f}, (V){x + .27f, h, z - .323f}, GILT);
        }
        break;
    case OX_TOKEN:
        if (!small)
            for (int side = -1; side <= 1; side += 2) {
                V edge[2] = {0};
                for (int k = 0; k <= 15; k++) {
                    float a = 447 + 3.38f * side + .048f * sinf(k * .49f);
                    float v = -66.43f - .66f * k;
                    float half = k ? .136f : .04f;
                    V p = {a - half, ground(a - half, v) + .051f, v},
                      q = {a + half, ground(a + half, v) + .051f, v};
                    if (k)
                        quad(edge[0], edge[1], q, p, k % 4 == 3 ? 0x74494a : 0x573e49);
                    edge[0] = p;
                    edge[1] = q;
                }
            }
        box3(x, y - .09f, z, .49f, 1.32f, .47f, 0x754335);
        disc((V){x, y + 1.33f, z - .52f}, false, 1.28f, 1.1f, 12, IRON);
        if (!small)
            for (int k = 0; k < 8; k++)
                limb(
                    (V){x, y + 1.33f, z - .52f},
                    (V){x + 1.2f * cosf(k * PI / 4), y + 1.33f + 1.2f * sinf(k * PI / 4), z - .52f},
                    .073f, .057f, 4, 0xbf7345);
        limb((V){x, y + 1.33f, z - .37f}, (V){x, y + 1.33f, z - .72f}, .27f, .21f, 7, GILT);
        break;
    case FIRST_HIDE:
        castOff(x, y, z, small);
        break;
    case CROOK_REST:
        for (int s = -1; s <= 1; s += 2)
            box3(x + s, y - .67f, z, .41f, 1.22f, .67f, BASE);
        box3(x, y + .55f, z, 1.67f, .34f, .95f, LIMESTONE);
        if (!small) {
            for (int s = -1; s <= 1; s += 2)
                limb((V){x - 1.26f, y + .89f, z + .42f * s}, (V){x + 1.26f, y + .89f, z + .57f * s},
                     .06f, .063f, 4, BASE);
            limb((V){x - .52f, y + .89f, z - .476f}, (V){x + .57f, y + .89f, z + .517f}, .068f,
                 .052f, 4, OXIDE);
        }
        break;
    }
}

void watchCamera(int id) {
    const Waymark *m = waymarks + id;
    float x = m->x, z = m->z, y = ground(x, z);
    yaw = 0;
    switch (id) {
    case LAUREL_POST:
        eye = (V){x, y + 1.65f, z - 4.45f};
        pitch = .266f;
        break;
    case FAR_LENS: {
        const float d = dist(408 - x, -34 - z);
        yaw = atan2f(408 - x, -34 - z);
        eye = (V){x - 3.4f * sinf(yaw), y + 1.06f, z - 3.4f * cosf(yaw)};
        pitch = atan2f(eye.y - 83.26f, d + 3.4f) + .087f;
        break;
    }
    case HOUR_TABLE:
        eye = (V){x, y + 5.43f, z - 1.98f};
        pitch = 1.345f;
        break;
    case KINGSLIT:
        eye = (V){x - 1.73f, y + 3.45f, z};
        yaw = PI * .5f;
        pitch = 1.077f;
        break;
    case OX_TOKEN:
        eye = (V){x + 3.88f, y + 4.21f, z - 8.74f};
        yaw = -.069f;
        pitch = .535f;
        break;
    case WATCH_SEAL:
        eye = (V){x - .87f, y + 3.37f, z - 2.33f};
        yaw = .36f;
        pitch = 1.12f;
        break;
    case FIRST_HIDE:
        eye = (V){x - 3.73f, y + 3.7f, z - 4.75f};
        yaw = .361f;
        pitch = .75f;
        break;
    case CROOK_REST:
        eye = (V){x + .38f, y + 3.92f, z - 2.62f};
        yaw = -.154f;
        pitch = 1.075f;
        break;
    }
}
