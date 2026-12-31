#include "rig.h"
#include "roads.h"
#define inside insideRoom
#include "masonry.h"
#undef inside

// The Drowned March. Stone quays, upper floors and washing lines are baked once
// with the district. Water, boats, cups and lamps move, so they are drawn live.
enum {
    COPING = 0xd8c3a0,
    QUAY = 0x7f7a86,
    WEEDY = 0x3f6b62,
    PLASTER = 0xe9d3ad,
    ROSE = 0xd98f78,
    SAGE_WALL = 0x9dbb9f,
    SKYWALL = 0x8fb2c4,
    TIMBER = 0x6b4a3f,
    PLANKS = 0xb98758,
    PALE_PLANK = 0xd5a873,
    TILE_RED = 0xb8563f,
    TILE_BLUE = 0x3d6480,
    TILE_TEAL = 0x2f7470,
    WINDOW = 0xffd489,
    ROPE = 0xd9bd85,
    BRONZE_OLD = 0x5fa58c,
    BRONZE_DARK = 0x35685f,
    BRONZE_LIT = 0x97d6b4,
    BLUE_CUP = 0x4f9fdc,
    BLUE_LIGHT = 0x9fe0ff,
    TAR = 0x2a2836,
    CLOTH_RED = 0xdf6a55,
    CLOTH_GOLD = 0xf2c25f,
    CLOTH_MILK = 0xf6ead2
};
static V up(V p, float h) {
    p.y += h;
    return p;
}
static V mix(V a, V b, float k) {
    return (V){a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k, a.z + (b.z - a.z) * k};
}

// Lamps and lit windows keep their own colour after dark. Everything drawn since
// `first` is marked, baked or live, so a glow costs nothing more to draw.
static void aglow(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}

// Quays. March the edge of the streets on a one metre grid, so the stone you
// see ends just past where a traveler can stand.
enum { EDGE_PAST = 25 };
static float inside(float x, float z) {
    return marchStreet(x, z) + EDGE_PAST * .01f;
}
// Four adjacent squares share a corner. Measure each one once per cell,
// including the odd grid points used to test the two-metre shortcuts.
typedef struct {
    float edge[17][17];
    int x, z;
} Paving;
static void surveyQuay(Paving *p, int x, int z) {
    Parcel streets;
    nearbyRoads(&streets, MARCH, x, z);
    p->x = x;
    p->z = z;
    for (int i = 0; i <= 16; i++)
        for (int j = 0; j <= 16; j++)
            p->edge[i][j] = quayEdge(&streets, x + i, z + j) + EDGE_PAST * .01f;
}
// The part of one grid square that is street. Returns corners in order.
static int paving(const Paving *grid, int x, int z, V *out, int *cut) {
    const float px[] = {x, x + 1, x + 1, x}, pz[] = {z, z, z + 1, z + 1};
    float f[4];
    int n = 0;
    *cut = -1;
    for (int i = 0; i < 4; i++)
        f[i] = grid->edge[(int)px[i] - grid->x][(int)pz[i] - grid->z];
    if (f[0] <= 0 && f[1] <= 0 && f[2] <= 0 && f[3] <= 0)
        return 0;
    if (gapAt(x + .5f, z + .5f, 0) >= 0)
        return 0;
    float y = marchFloor(x + .5f, z + .5f);
    for (int i = 0; i < 4; i++) {
        int j = (i + 1) % 4;
        if (f[i] > 0)
            out[n++] = (V){px[i], y, pz[i]};
        if ((f[i] > 0) != (f[j] > 0)) {
            float k = f[i] / (f[i] - f[j]);
            if (f[i] > 0)
                *cut = n;
            out[n++] = (V){px[i] + (px[j] - px[i]) * k, y, pz[i] + (pz[j] - pz[i]) * k};
        }
    }
    return n;
}
void marchSoil(int X, int Z) {
    Paving grid;
    surveyQuay(&grid, X, Z);
    for (int x = X; x < X + 16; x++)
        for (int z = Z; z < Z + 16; z++) {
            V p[8];
            int cut, n;
            // Whole two metre squares need only two triangles.
            if (!(x & 1) && !(z & 1) && grid.edge[x - X + 1][z - Z + 1] > 1.5f &&
                gapAt(x + 1, z + 1, 1) < 0) {
                float y = marchFloor(x + 1, z + 1);
                quad((V){x, y, z}, (V){x + 2, y, z}, (V){x + 2, y, z + 2}, (V){x, y, z + 2},
                     0xffffff);
                continue;
            }
            int a = x & ~1, b = z & ~1;
            if (grid.edge[a - X + 1][b - Z + 1] > 1.5f && gapAt(a + 1, b + 1, 1) < 0)
                continue;
            n = paving(&grid, x, z, p, &cut);
            for (int i = 2; i < n; i++)
                tri(p[0], p[i - 1], p[i], 0xffffff);
        }
}
static void quays(int X, int Z) {
    Paving grid;
    surveyQuay(&grid, X, Z);
    for (int x = X; x < X + 16; x++)
        for (int z = Z; z < Z + 16; z++) {
            V p[8];
            int cut, n = paving(&grid, x, z, p, &cut);
            if (n < 3 || cut < 0)
                continue;
            V a = p[cut], b = p[(cut + 1) % n];
            float tone = .88f + .12f * sinf(x * 1.7f + z * 2.3f);
            V c = a, d = b, low = a, deep = b;
            c.y -= .24f, d.y -= .24f;
            low.y = deep.y = .12f;
            quad(up(a, .03f), up(b, .03f), d, c, shade(COPING, tone));
            quad(c, d, deep, low, shade(QUAY, tone));
            // Weed as high as the highest tide, and dark stone below it.
            V foot = low, toe = deep;
            foot.y = toe.y = -2.7f;
            quad(low, deep, toe, foot, shade(WEEDY, tone));
        }
}
// Square ends where a street stops for the boats.
static void quayEnds(int X, int Z) {
    for (int i = 0; i < TIDES; i++) {
        const Gap *g = marchGaps + i;
        for (int e = 0; e < 2; e++) {
            float x = e ? g->x1 : g->x0, z = e ? g->z1 : g->z0, y = e ? g->high : g->low;
            if (x < X || x >= X + 16 || z < Z || z >= Z + 16)
                continue;
            bool across = g->z0 == g->z1;
            float w = g->half + .3f, u = across ? 0 : w, v = across ? w : 0;
            box3(x, -2.7f, z, across ? .16f : w, y + 2.7f, across ? w : .16f, QUAY);
            box3(x, y - .2f, z, across ? .22f : w + .1f, .23f, across ? w + .1f : .22f, COPING);
            for (int s = -1; s <= 1; s += 2) {
                float a = x + s * u, b = z + s * v;
                taper(a, y - 1.4f, b, .19f, .15f, 2.4f, 7, TIMBER);
                taper(a, y + 1, b, .22f, .1f, .13f, 7, CLOTH_GOLD);
                taper(a, y + .5f, b, .21f, .21f, .16f, 7, ROPE);
            }
        }
    }
}

// Upper floors. Every house has a waterline, a lit window or two and a way out
// through the attic. Nobody here has used a front door for years.
static void townHouse(const House *h, int i) {
    static const Color walls[] = {PLASTER, ROSE, SAGE_WALL, SKYWALL, 0xe0b878};
    static const Color roofs[] = {TILE_RED, TILE_BLUE, TILE_TEAL, 0x8c4a52};
    Color wall = walls[i * 3 % 5], roof = roofs[(i * 5 + i / 4) % 4];
    float x = h->x, z = h->z, w = h->w, d = h->d, top = h->h - 1.7f;
    box3(x, -2.7f, z, w, 3.15f, d, shade(wall, .42f));
    box3(x, .43f, z, w, top - .43f, d, wall);
    box3(x, .36f, z, w + .04f, .16f, d + .04f, WEEDY);
    box3(x, top * .56f, z, w + .07f, .15f, d + .07f, TIMBER);
    for (int s = -1; s <= 1; s += 2)
        for (int k = -1; k <= 1; k += 2)
            box3(x + s * w, .4f, z + k * d, .11f, top - .4f, .11f, TIMBER);
    // A steep roof with its ridge along the longer side, eaves on all four.
    bool along = i % 2;
    float ew = w + .42f, ed = d + .42f, r = .32f;
    V a = {x - ew, top - .12f, z - ed}, b = {x + ew, top - .12f, z - ed},
      c = {x + ew, top - .12f, z + ed}, e = {x - ew, top - .12f, z + ed};
    V m = {along ? x - ew * r : x, h->h + .9f, along ? z : z - ed * r};
    V n = {along ? x + ew * r : x, h->h + .9f, along ? z : z + ed * r};
    if (along) {
        quad(a, b, n, m, shade(roof, .86f));
        quad(c, e, m, n, shade(roof, 1.08f));
        tri(b, c, n, roof);
        tri(e, a, m, shade(roof, .95f));
    } else {
        quad(b, c, n, m, shade(roof, .86f));
        quad(e, a, m, n, shade(roof, 1.08f));
        tri(a, b, m, roof);
        tri(c, e, n, shade(roof, .95f));
    }
    // Courses of tile, a shade apart, each lapping over the one below.
    for (int side = 0; side < 4; side++) {
        const V foot[4][2] = {{a, b}, {b, c}, {c, e}, {e, a}};
        V l = foot[side][0], r = foot[side][1], tl, tr;
        if (along)
            tl = side == 0 ? m : side == 2 ? n : side == 1 ? n : m, tr = side == 0 ? n : side == 2 ? m : side == 1 ? n : m;
        else
            tl = side == 1 ? m : side == 3 ? n : side == 0 ? m : n, tr = side == 1 ? n : side == 3 ? m : side == 0 ? m : n;
        for (int k = 0; k < 4; k++) {
            float lo = .06f + .24f * k, hi = lo + .12f;
            quad(up(mix(l, tl, lo), .05f), up(mix(r, tr, lo), .05f), up(mix(r, tr, hi), .03f), up(mix(l, tl, hi), .03f),
                 shade(roof, (side == 0 ? .78f : side == 2 ? 1.2f : 1.1f) + .05f * (k % 2)));
        }
    }
    quad(a, b, c, e, shade(TIMBER, .7f));
    linkBeam(up(m, .02f), up(n, .02f), .12f, .12f, 5, COPING);
    float cx = x + (i % 3 - 1) * w * .4f, cz = z + d * .34f;
    box3(cx, h->h - .9f, cz, .3f, 1.95f, .3f, 0x94574c);
    box3(cx, h->h + 1.02f, cz, .37f, .14f, .37f, COPING);
    // Windows on all four faces. About half have somebody home.
    float y = top * .56f + .4f, tall = fminf(1.05f, top - y - .15f);
    for (int face = 0; face < 4; face++)
        for (int s = -1; s <= 1; s += 2) {
            bool side = face & 1;
            float o = face < 2 ? -1 : 1, u = (side ? d : w) * .5f * s;
            float wx = side ? x + o * (w + .03f) : x + u, wz = side ? z + u : z + o * (d + .03f);
            bool lit = (i * 7 + face * 3 + s) % 5 < 2;
            Face f = {side ? x + o * w : x, side ? z : z + o * d, side ? (int)o : 0, side ? 0 : (int)o};
            float at = side ? wz - z : wx - x;
            at *= upon(&f, 1, 0, 0).x - f.x + upon(&f, 1, 0, 0).z - f.z; // Along this wall, whichever way it runs
            plate(&f, at, y - .09f, .08f, .47f, tall + .18f, TIMBER);
            int first = nv;
            facing(&f, at, y, .1f, .37f, tall, lit ? WINDOW : 0x35506e);
            if (lit)
                aglow(first);
            // Glazing bars.
            facing(&f, at, y, .115f, .03f, tall, TIMBER);
            facing(&f, at, y + tall * .52f, .115f, .37f, .05f, TIMBER);
            box3(wx, y - .2f, wz, side ? .2f : .5f, .13f, side ? .5f : .2f, PALE_PLANK);
            if ((i + face + s) % 3 == 0)
                for (int k = -1; k <= 1; k++)
                    taper(wx + (side ? o * .1f : k * .27f), y - .08f, wz + (side ? k * .27f : o * .1f),
                          .13f, .05f, .24f, 5, k ? 0xff9a7c : 0x7fce92);
        }
    // Braces, shutters and a shop sign or two. The signs are all upstairs now.
    static const Color paints[] = {CLOTH_RED, 0x4b8aa5, 0x5c9b7a, CLOTH_GOLD};
    for (int face = 0; face < 4; face++) {
        bool side = face & 1;
        int o = face < 2 ? -1 : 1;
        Face f = {side ? x + o * w : x, side ? z : z + o * d, side ? o : 0, side ? 0 : o};
        float half = side ? d : w, floor = top * .56f;
        for (int s = -1; s <= 1; s += 2) {
            float foot = s * (half - .12f), lean = s * (half - .75f);
            quad(upon(&f, foot - .07f, .56f, .05f), upon(&f, foot + .07f, .56f, .05f), upon(&f, lean + .07f, floor, .05f), upon(&f, lean - .07f, floor, .05f), TIMBER);
            for (int k = -1; k <= 1; k += 2) // Shutters, hooked back
                facing(&f, half * .5f * s + .6f * k, y - .04f, .06f, .17f, tall + .08f, shade(paints[(i + face) % 4], k > 0 ? 1.04f : .9f));
        }
        for (int k = 0; k < 3; k++) // Where the plaster has gone, and the brick hasn't
            if ((i * 5 + face * 3 + k) % 4 == 0)
                for (int b = 0; b < 3; b++)
                    facing(&f, half * (.62f * k - .6f) + .14f * (b % 2), .62f + .15f * b, .02f, .2f, .11f, shade(0xb0705a, .9f + .1f * (b % 3)));
        if ((i + face) % 5 == 0)
            hangingSign(&f, 0, floor + .15f, i % SIGN_TRADES);
    }
    // Half a window looks out at the water from the floor below.
    if (i % 2)
        box3(x + w * .3f, .1f, z - d - .02f, .4f, .62f, .05f, 0x1f3b52);
}

// A row of cloths between two posts. Stiff enough to bake, gone still at dusk.
static void washing(V a, V b, int n, int seedling) {
    static const Color cloth[] = {CLOTH_MILK, CLOTH_RED, 0x7fb8d6, CLOTH_GOLD, 0x8fc7a2};
    taper(a.x, a.y - 2.6f, a.z, .08f, .06f, 2.7f, 5, TIMBER);
    taper(b.x, b.y - 2.6f, b.z, .08f, .06f, 2.7f, 5, TIMBER);
    V last = a;
    for (int i = 1; i <= n; i++) {
        float k = i / (float)n;
        V p = mix(a, b, k);
        p.y -= .5f * sinf(PI * k);
        linkBeam(last, p, .018f, .018f, 3, ROPE);
        V l = mix(last, p, .16f), r = mix(last, p, .84f);
        float drop = .62f + .28f * ((i * 5 + seedling) % 3);
        Color c = cloth[(i + seedling) % 5];
        if ((i + seedling) % 4 == 3)
            // A pair of long socks.
            for (int s = 0; s < 2; s++) {
                V q = mix(l, r, .25f + .5f * s);
                box3(q.x, q.y - .7f, q.z, .07f, .7f, .07f, CLOTH_RED);
                box3(q.x + .07f, q.y - .74f, q.z, .13f, .13f, .07f, CLOTH_MILK);
            }
        else {
            quad(l, r, up(r, -drop), up(l, -drop), c);
            // The stripe goes all the way round, a finger's width off the cloth
            float w = .012f / dist(r.x - l.x, r.z - l.z), nx = (r.z - l.z) * w, nz = (l.x - r.x) * w;
            for (int s = -1; s <= 1; s += 2) {
                V p = {l.x + nx * s, l.y, l.z + nz * s}, q = {r.x + nx * s, r.y, r.z + nz * s};
                quad(up(q, -drop * .7f), up(p, -drop * .7f), up(p, -drop * .8f), up(q, -drop * .8f), shade(c, .8f));
            }
        }
        last = p;
    }
}
static void lampPost(float x, float z) {
    float y = marchFloor(x, z);
    taper(x, y, z, .1f, .07f, 2.5f, 6, TAR);
    taper(x, y, z, .2f, .12f, .3f, 6, TAR);
    taper(x, y + 2.46f, z, .2f, .24f, .07f, 6, TAR);
    int first = nv;
    taper(x, y + 2.53f, z, .15f, .18f, .36f, 6, WINDOW);
    aglow(first);
    taper(x, y + 2.89f, z, .26f, .02f, .28f, 6, TILE_TEAL);
}
static const Point lamps[] = {{-43, 18.3f}, {-35.6f, 13.9f}, {-10.5f, 12.1f}, {-9.3f, 24.2f},
                              {-14.2f, 40}, {-3.4f, -1.2f},  {20, 16.1f},     {31, 18.2f},
                              {33.4f, 1},   {18.9f, 51},     {31, 51}};

// A plain market boat along x or z, open side up.
static void hull(V p, float length, float w, bool across, Color paint, float tilt) {
    float s = across ? 1 : 0, c = across ? 0 : 1;
#define HULL(u, h, v) ((V){p.x + (u) * s + (v) * c, p.y + (h) + tilt * (v) / w, p.z + (u) * c + (v) * s})
    V bow = HULL(length, .74f, 0), stern = HULL(-length, .68f, 0);
    V keelA = HULL(length * .72f, -.34f, 0), keelB = HULL(-length * .74f, -.34f, 0);
    for (int k = -1; k <= 1; k += 2) {
        V a = HULL(-length * .55f, .5f, k * w), b = HULL(length * .5f, .5f, k * w);
        quad(a, b, keelA, keelB, shade(paint, k > 0 ? .98f : .8f));
        tri(b, bow, keelA, shade(paint, k > 0 ? 1.08f : .88f));
        tri(a, stern, keelB, shade(paint, k > 0 ? 1.03f : .84f));
        linkBeam(a, b, .06f, .06f, 4, PALE_PLANK);
        linkBeam(b, bow, .06f, .05f, 4, PALE_PLANK);
        linkBeam(a, stern, .06f, .05f, 4, PALE_PLANK);
    }
    quad(HULL(-length * .5f, .16f, -w * .8f), HULL(length * .45f, .16f, -w * .8f),
         HULL(length * .45f, .16f, w * .8f), HULL(-length * .5f, .16f, w * .8f), TIMBER);
    for (int i = -1; i <= 1; i++)
        quad(HULL(i * length * .36f - .16f, .42f, -w * .95f), HULL(i * length * .36f + .16f, .42f, -w * .95f),
             HULL(i * length * .36f + .16f, .42f, w * .95f), HULL(i * length * .36f - .16f, .42f, w * .95f),
             PLANKS);
#undef HULL
}

static void belfry(void) {
    float x = 25, z = 56.6f, y = marchFloor(25, 52);
    // A round pool in the middle of the old ropewalk, open to the sea below.
    V last = {x, y + .42f, z + 3.15f}, in = {x, y + .42f, z + 2.8f};
    for (int i = 1; i <= 20; i++) {
        float a = PI * i / 10, s = sinf(a), c = cosf(a);
        V o = {x + 3.15f * s, y + .42f, z + 3.15f * c}, n = {x + 2.8f * s, y + .42f, z + 2.8f * c};
        Color tone = shade(COPING, i % 2 ? .93f : 1.04f);
        quad(last, o, n, in, tone);
        quad(last, o, up(o, -.45f), up(last, -.45f), shade(QUAY, i % 2 ? .9f : 1.05f));
        quad(in, n, up(n, -.6f), up(in, -.6f), WEEDY);
        last = o;
        in = n;
    }
    // Four raking legs, two great beams, and the ropes.
    V top = {x, y + 7.6f, z};
    for (int i = 0; i < 4; i++) {
        float sx = i & 1 ? 1 : -1, sz = i & 2 ? 1 : -1;
        V foot = {x + 3.6f * sx, y - .1f, z + 3.6f * sz}, head = {x + 1.1f * sx, y + 7.5f, z + 1.1f * sz};
        linkBeam(foot, head, .3f, .23f, 6, TIMBER);
        box3(foot.x, y - .1f, foot.z, .5f, .3f, .5f, QUAY);
        V tie = mix(foot, head, .54f), other = tie;
        other.x = 2 * x - tie.x;
        if (sx < 0)
            linkBeam(tie, other, .14f, .14f, 5, PLANKS);
    }
    box3(x, top.y - .2f, z, 1.6f, .4f, 1.6f, TIMBER);
    taper(x, top.y + .2f, z, 2.1f, .1f, 1.5f, 8, TILE_BLUE);
    // The old rope lofts on both sides, open towards the bell.
    for (int s = -1; s <= 1; s += 2) {
        float u = x + s * 7.1f;
        for (int k = 0; k < 3; k++)
            taper(u, y, 51 + k * 3.4f, .12f, .1f, 2.6f, 6, TIMBER);
        quad((V){u - 1.3f * s, y + 2.5f, 50.2f}, (V){u - 1.3f * s, y + 2.5f, 58.6f},
             (V){u + .7f * s, y + 3.2f, 58.6f}, (V){u + .7f * s, y + 3.2f, 50.2f}, TILE_TEAL);
        for (int k = 0; k < 4; k++) {
            float v = 51.6f + k * 1.9f;
            for (int j = 0; j < 3; j++)
                taper(u, y + .14f * j, v, .42f - .07f * j, .4f - .07f * j, .14f, 9,
                      j % 2 ? 0xc6a56c : ROPE);
        }
    }
    // Two oak runners on the west side, still lashed on.
    for (int k = 0; k < 2; k++)
        limb((V){x - 4.5f + .5f * k, y + .14f, z - 2.6f + .3f * k},
             (V){x - 4.1f + .5f * k, y + .3f, z + 2.4f + .3f * k}, .21f, .21f, 7,
             k ? 0x8a5a3c : 0x9c6844);
}
static void cupHouse(void) {
    // Nineteen cups on a rail. The live ones hang here, so bake only the wood.
    float y = marchFloor(-16, 53);
    for (int s = -1; s <= 1; s += 2)
        taper(-16 + s * 3, y, 55.3f, .11f, .09f, 2.5f, 6, TIMBER);
    box3(-16, y + 2.34f, 55.3f, 3.2f, .13f, .1f, PLANKS);
    box3(-16, y + 1.44f, 55.3f, 3, .1f, .09f, PLANKS);
    quad((V){-19.5f, y + 2.6f, 56.2f}, (V){-12.5f, y + 2.6f, 56.2f}, (V){-12.5f, y + 3.1f, 54.4f},
         (V){-19.5f, y + 3.1f, 54.4f}, TILE_BLUE);
    box3(-13.2f, y, 50.4f, 1.1f, .74f, .55f, PLANKS);
    for (int k = 0; k < 4; k++)
        taper(-13.9f + k * .5f, y + .74f, 50.4f, .1f, .15f, .12f, 7, k % 2 ? CLOTH_RED : CLOTH_GOLD);
}
static void slipway(void) {
    float y = marchFloor(-8, -18);
    // The slope the oxen climbed runs out under the south edge.
    for (int i = 0; i < 8; i++)
        box3(-8, y - .15f - i * .33f, -22.4f - i * .8f, 2.3f, .16f, .3f, i % 2 ? TIMBER : PLANKS);
    box3(-8, y, -21.2f, 3.4f, 2.6f, .22f, 0x8f8993);
    box3(-8, y + 2.6f, -21.2f, 3.6f, .17f, .34f, COPING);
    for (int i = 0; i < 8; i++) {
        float x = -10.7f + i * .77f, h = y + 1.75f + .1f * sinf(i * 2.2f);
        limb((V){x - .3f, h, -20.9f}, (V){x, h + .15f, -20.88f}, .055f, .07f, 5, 0xa9744a);
        limb((V){x, h + .15f, -20.88f}, (V){x + .3f, h, -20.9f}, .07f, .055f, 5, 0xa9744a);
        for (int s = -1; s <= 1; s += 2)
            taper(x + s * .17f, h - .34f, -20.9f, .03f, .03f, .4f, 4, TIMBER);
        // A knotted rag with two uneven tails, so nobody takes it for a bell.
        Color rag = i % 3 == 1 ? 0xa9c0c6 : i % 3 ? 0xd9a48c : 0xe3d6b8;
        V knot = {x, h + .06f, -20.84f};
        limb(up(knot, .05f), up(knot, -.06f), .085f, .085f, 5, rag);
        for (int s = -1; s <= 1; s += 2) {
            V tip = {x + s * (.13f + .02f * (i % 2)), h - .24f - .05f * ((i + s) & 3), -20.82f};
            tri(up(knot, -.02f), (V){tip.x - .08f, tip.y, tip.z}, (V){tip.x + .07f, tip.y + .06f, tip.z}, rag);
        }
    }
}
static void redSteps(void) {
    // Eleven, and only the top three are dry.
    float edge = 28;
    while (inside(edge, -14) > 0)
        edge -= .1f;
    for (int i = 0; i < 11; i++) {
        float x = edge + 2.4f - .56f * i, y = marchFloor(28, -11) - .12f - .3f * i;
        box3(x - 2.6f, y - .25f, -14, .3f, .3f, 1.3f, i % 2 ? 0xbb4d3f : 0xd4634d);
    }
    float y = marchFloor(28, -11);
    box3(28.4f, y, -14.9f, 2.4f, 2.5f, .2f, 0x9d8f95);
    for (int i = 0; i < 9; i++) // One cut for each year, crowding towards the top.
        box3(28.4f, y + 2.2f * (1 - powf(.74f, i + 1)), -14.68f, .5f + .09f * (i % 3), .03f, .03f,
             i > 6 ? CLOTH_RED : 0x4a4356);
}
static void sedgeYard(void) {
    float y = marchFloor(23, 23);
    // Her boat lies on trestles with one plank to go.
    for (int s = -1; s <= 1; s += 2) {
        box3(21.3f + s * .8f, y, 24, .1f, .62f, .5f, TIMBER);
        box3(21.3f + s * .8f, y + .6f, 24, .13f, .1f, .62f, PLANKS);
    }
    hull((V){21.3f, y + 1.04f, 24}, 1.75f, .66f, true, BLUE_CUP, 0);
    // The bow post, and the hook for the cup.
    taper(20, y, 22.6f, .08f, .06f, 2.2f, 6, TIMBER);
    limb((V){20, y + 2.1f, 22.6f}, (V){20.42f, y + 2.22f, 22.4f}, .035f, .028f, 5, TAR);
    box3(30.6f, y, 22, .5f, .85f, 1.1f, PLANKS);
    for (int k = 0; k < 3; k++)
        limb((V){30.2f, y + .95f, 21.3f + k * .55f}, (V){30.9f, y + .9f, 21.5f + k * .55f}, .035f,
             .05f, 5, k == 1 ? CLOTH_RED : TAR);
    taper(29.2f, y, 16.1f, .3f, .34f, .5f, 8, TAR);
}
static void market(void) {
    float y = marchFloor(-6, 18);
    // Pollard's stove, with a pot nobody has ever quite cleaned.
    taper(-10.6f, y, 21.6f, .55f, .46f, .56f, 8, 0x5f5464);
    int first = nv;
    box3(-10.6f, y + .12f, 21.13f, .2f, .24f, .06f, 0xff9850);
    aglow(first);
    taper(-10.6f, y + .56f, 21.6f, .33f, .47f, .46f, 9, TAR);
    taper(-10.6f, y + 1, 21.6f, .4f, .4f, .03f, 9, 0xc8894a);
    taper(-11.15f, y, 22, .08f, .07f, 2.8f, 6, TAR);
    // Three stalls and a table with a rail round it, so the bowls stay on.
    static const Color awning[] = {CLOTH_RED, CLOTH_GOLD, 0x5fa9b8};
    for (int i = 0; i < 3; i++) {
        float x = -11.7f + 3.6f * i + (i == 2 ? 1.4f : 0), z = 10.4f + (i == 0 ? .9f : 0);
        box3(x, y, z, 1.2f, .82f, .42f, PLANKS);
        for (int s = -1; s <= 1; s += 2)
            taper(x + s * 1.15f, y, z - .3f, .05f, .05f, 2.2f, 5, TIMBER);
        for (int k = 0; k < 5; k++) {
            float u = x - 1.25f + .5f * k;
            quad((V){u, y + 2.3f, z - .5f}, (V){u + .5f, y + 2.3f, z - .5f}, (V){u + .5f, y + 1.9f, z + .75f},
                 (V){u, y + 1.9f, z + .75f}, k % 2 ? CLOTH_MILK : awning[i]);
        }
        for (int k = 0; k < 5; k++)
            taper(x - .9f + .44f * k, y + .82f, z + .1f * sinf(k * 3 + i), .13f, .06f, .2f, 6,
                  i == 0 ? (k % 2 ? 0xe59b4a : 0x7fae58) : i == 1 ? 0x9fb7c9 : (k % 2 ? CLOTH_RED : 0x8e6aa5));
    }
    // The signal lamp on its iron stand, and the slate beside it.
    y = marchFloor(0, 14);
    taper(.5f, y, 13.2f, .4f, .16f, .3f, 7, TAR);
    taper(.5f, y + .3f, 13.2f, .09f, .08f, 1.2f, 6, TAR);
    taper(.5f, y + 1.5f, 13.2f, .3f, .3f, .66f, 8, 0x8a5b41);
    taper(.5f, y + 2.16f, 13.2f, .34f, .06f, .3f, 8, TAR);
    first = nv;
    limb((V){.72f, y + 1.84f, 13.4f}, (V){.93f, y + 1.84f, 13.56f}, .2f, .23f, 9, WINDOW);
    aglow(first);
    box3(-1.1f, y + .8f, 11.4f, .62f, .95f, .05f, 0x27303f);
    box3(-1.1f, y + .72f, 11.4f, .7f, .08f, .08f, PLANKS);
    for (int i = 0; i < 5; i++)
        for (int k = 0; k < 3; k++)
            box3(-1.5f + .3f * k, y + 1.58f - .16f * i, 11.46f, (i + k) % 2 ? .1f : .04f, .05f, .02f,
                 CLOTH_MILK);
    for (int s = -1; s <= 1; s += 2)
        taper(-1.1f + s * .6f, y, 11.4f, .04f, .04f, .9f, 5, TIMBER);
}
static void eastDoors(void) {
    // Owlhold from below. The same owl, looking the other way.
    float x = -56.4f, y = marchFloor(-52, 16), z = 16;
    box3(x - 1.2f, -2.7f, z, 2.4f, 13.5f, 6.2f, 0x75606a);
    box3(x + 1.15f, -2.7f, z, .2f, 6, 6.3f, 0x4a3a50);
    box3(x - 1.2f, 10.6f, z, 2.7f, .5f, 6.5f, 0xb79c86);
    for (int s = -1; s <= 1; s += 2) {
        taper(x - 1.2f, 11.1f, z + 4.2f * s, 1.5f, .04f, 3.1f, 8, 0x37576b);
        box3(x + 1.3f, y, z + s * 1.05f, .1f, 3.4f, 1, 0x6f4034);
        for (int k = 0; k < 3; k++)
            box3(x + 1.42f, y + .5f + 1.15f * k, z + s * 1.05f, .03f, .15f, .94f, TAR);
        box3(x + 1.38f, y, z + s * 2.35f, .24f, 3.7f, .28f, 0xb79c86);
        limb((V){x + 1.3f, 8.4f, z + s * .4f}, (V){x + 1.3f, 9.5f, z + s * 3.4f}, .28f, .16f, 5, 0xb79c86);
        limb((V){x + 1.1f, 7.7f, z + s * 1.75f}, (V){x + 1.5f, 7.7f, z + s * 1.75f}, .95f, .95f, 12,
             0xb79c86);
        int first = nv;
        limb((V){x + 1.3f, 7.7f, z + s * 1.75f}, (V){x + 1.56f, 7.7f, z + s * 1.75f}, .7f, .7f, 12,
             0xffd66e);
        aglow(first);
        limb((V){x + 1.4f, 7.7f, z + s * 1.75f}, (V){x + 1.62f, 7.7f, z + s * 1.75f}, .28f, .28f, 9,
             0x4a3a50);
    }
    box3(x + 1.38f, y + 3.5f, z, .24f, .36f, 2.7f, 0xb79c86);
}
static void farTowers(void) {
    // A drowned cathedral a long way out. Nobody has a boat for that yet.
    V p = {-37, -2.7f, 76};
    box3(p.x, p.y, p.z, 3.4f, 12, 5, 0x5f7488);
    for (int s = -1; s <= 1; s += 2) {
        box3(p.x + s * 3.2f, p.y, p.z - 5, 1.7f, 18, 1.7f, 0x6b8094);
        taper(p.x + s * 3.2f, p.y + 18, p.z - 5, 2.3f, .05f, 8.5f, 4, 0x48647b);
    }
    taper(p.x, p.y + 12, p.z, 5.2f, .4f, 4, 4, 0x48647b);
    limb((V){p.x, 6.6f, p.z - 5.2f}, (V){p.x, 6.6f, p.z - 5.6f}, 1.5f, 1.5f, 12, 0x9fc6d2);
    for (int i = 0; i < 9; i++) {
        float a = .4f + i * .69f, x = 74 * sinf(a), z = 25 + 74 * cosf(a);
        if (fabsf(x + 37) < 12 && z > 60)
            continue;
        box3(x, -2.7f, z, 2.6f + i % 2, 5 + i % 3, 2.6f, 0x5a7387);
        taper(x, 2.3f + i % 3, z, 3.9f, .2f, 2.6f, 4, 0x496279);
    }
}

void marchCell(int x, int z) {
#define IN_CELL(u, v) ((u) >= x && (u) < x + 16 && (v) >= z && (v) < z + 16)
    quays(x, z);
    quayEnds(x, z);
    for (int i = 0; i < nMarchHouses; i++)
        if (IN_CELL(marchHouses[i].x, marchHouses[i].z))
            townHouse(marchHouses + i, i);
    for (int i = 0; i < COUNT(lamps); i++)
        if (IN_CELL(lamps[i].x, lamps[i].z))
            lampPost(lamps[i].x, lamps[i].z);
    // Lines cross the water between houses, well above anybody's head.
    static const float lines[][6] = {
        {-44, 4.1f, 25, -41, 4.3f, 25.6f},   {-35.4f, 4.4f, 25.4f, -32, 4.3f, 28},
        {-26.4f, 4.5f, 28.6f, -22, 4.7f, 29}, {-16.4f, 4.4f, 37, -13.2f, 4.6f, 36.6f},
        {4.4f, 5.4f, 31, 9.6f, 5.6f, 30.6f},  {-15.5f, 4.2f, 3.6f, -14.2f, 4.2f, 2.6f},
        {19.7f, 6.7f, 38, 21.9f, 6.8f, 37.4f}, {28, 6.8f, 37.6f, 30.4f, 6.8f, 37.4f},
        {35.4f, 6.2f, 20.6f, 38, 6.2f, 16.2f}, {36.4f, 6.4f, 52, 33.6f, 6.4f, 53}};
    for (int i = 0; i < COUNT(lines); i++)
        if (IN_CELL(lines[i][0], lines[i][2]))
            washing((V){lines[i][0], lines[i][1], lines[i][2]},
                    (V){lines[i][3], lines[i][4], lines[i][5]}, i % 3 ? 4 : 5, i);
    // Boats tied up out of everybody's way.
    static const float moored[][3] = {{-42, 21.6f, 1}, {-34.6f, 9, 1}, {-15.8f, 33, 0},
                                      {-3.6f, 38.6f, 0}, {4.6f, -3, 0},  {-14.6f, -4.4f, 0},
                                      {38.6f, 7, 0},   {33.8f, 47, 1},  {15.6f, 47.6f, 1}};
    static const Color paint[] = {CLOTH_RED, 0x4b8aa5, CLOTH_GOLD, 0x5c9b7a, 0xe28a5a};
    for (int i = 0; i < COUNT(moored); i++)
        if (IN_CELL(moored[i][0], moored[i][1]))
            hull((V){moored[i][0], .05f, moored[i][1]}, 2.1f, .8f, moored[i][2] > 0, paint[i % 5],
                 .03f * (i % 3 - 1));
    if (IN_CELL(25, 56.6f))
        belfry();
    if (IN_CELL(-16, 53))
        cupHouse();
    if (IN_CELL(-8, -18))
        slipway();
    if (IN_CELL(28, -11))
        redSteps();
    if (IN_CELL(23, 23))
        sedgeYard();
    if (IN_CELL(-6, 18))
        market();
    if (IN_CELL(-54, 16))
        eastDoors();
    if (IN_CELL(-37, 76))
        farTowers();
#undef IN_CELL
}

// The sea. Small squares nearby carry a slow swell. Farther off they are flat
// and wide, and the mist takes them before the edge.
static float swell(float x, float z, float t, float level, float away) {
    float soft = clamp((30 - away) * .06f, 0, 1);
    return level + soft * (.055f * sinf(x * .7f + t * .9f) + .045f * sinf(z * .83f - t * .7f + x * .2f));
}
static void sea(float t, float level) {
    const float half = 72;
#if defined(__APPLE__)
    int water = nv;
#endif
    int cx = (int)floorf(eye.x / 16) * 16, cz = (int)floorf(eye.z / 16) * 16;
    float light = .42f + .58f * day;
    for (int X = cx - 80; X <= cx + 64; X += 16)
        for (int Z = cz - 80; Z <= cz + 64; Z += 16) {
            float mx = X + 8, mz = Z + 8, away = dist(mx - eye.x, mz - eye.z);
            if (away > half + 12 || !inView(mx, mz, 13))
                continue;
            int step = away < 34 ? 4 : 16;
            for (int x = X; x < X + 16; x += step)
                for (int z = Z; z < Z + 16; z += step) {
                    V p[4];
                    for (int k = 0; k < 4; k++) {
                        float u = x + (k == 1 || k == 2 ? step : 0), v = z + (k > 1 ? step : 0);
                        p[k] = (V){u, swell(u, v, t, level, dist(u - eye.x, v - eye.z)), v};
                    }
                    // Broad bands of light move across, never a glitter.
                    float s = sinf(x * .31f + z * .17f + t * .35f) + sinf(z * .29f - x * .13f - t * .22f);
                    Color c = s > 1.05f ? 0x7fc9c6 : s > .1f ? 0x4d9ba6 : 0x3c8494;
                    c = shade(c, light * (step == 16 ? .97f : .95f + .04f * ((x ^ z) >> 2 & 1)));
                    tri(p[0], p[1], p[2], c);
                    tri(p[0], p[2], p[3], shade(c, .97f));
                }
        }
#if defined(__APPLE__)
    appleWater(water);
#endif
}

// One stair of boats. Before the ropes are set the decks sit where the board
// starts. Afterwards they follow the same slope a traveler walks on.
static void stair(const Save *p, int n, float t, float level) {
    static const Color paint[] = {CLOTH_RED, 0x4b8aa5, CLOTH_GOLD, 0x5c9b7a, 0xe28a5a};
    const Gap *g = marchGaps + n;
    const TideBoard *b = tides + n;
    bool set = p->march & (ROW_SET << n), across = g->z0 == g->z1;
    int start = tideStart(b);
    float length = across ? g->x1 - g->x0 : g->z1 - g->z0, each = length / b->boats;
    for (int i = 0; i < b->boats; i++) {
        float u0 = i * each + .07f, u1 = (i + 1) * each - .07f, mid = (u0 + u1) / 2;
        float bob = .035f * sinf(t * .8f + i * 1.7f + n);
        float drop = set ? 0 : -.55f + .3f * boatHeight(start, i) - g->low + .55f + bob;
        float y0 = set ? g->low + (g->high - g->low) * u0 / length : g->low + drop - .2f;
        float y1 = set ? g->low + (g->high - g->low) * u1 / length : y0;
        float w = g->half + (set ? .12f : -.35f);
#define ON(u, y, v) (across ? (V){g->x0 + (u), y, g->z0 + (v)} : (V){g->x0 + (v), y, g->z0 + (u)})
        V hullAt = ON(mid, level - .05f + bob, 0);
        hull(hullAt, g->half + .75f, each * .42f, !across, paint[(i + n) % 5], 0);
        // Posts carry the deck, so the boats may rise and fall underneath it.
        for (int s = -1; s <= 1; s += 2) {
            V foot = ON(mid, level + bob, s * w * .8f), head = ON(mid, (y0 + y1) / 2 - .06f, s * w * .8f);
            if (head.y > foot.y + .1f)
                linkBeam(foot, head, .09f, .08f, 5, TIMBER);
        }
        int planks = 5;
        for (int k = 0; k < planks; k++) {
            float a = u0 + (u1 - u0) * k / planks, c = u0 + (u1 - u0) * (k + .92f) / planks;
            float ya = y0 + (y1 - y0) * k / planks, yc = y0 + (y1 - y0) * (k + .92f) / planks;
            quad(ON(a, ya, -w), ON(c, yc, -w), ON(c, yc, w), ON(a, ya, w), k % 2 ? PLANKS : PALE_PLANK);
        }
        for (int s = -1; s <= 1; s += 2)
            quad(ON(u0, y0, s * w), ON(u1, y1, s * w), ON(u1, y1 - .17f, s * w), ON(u0, y0 - .17f, s * w),
                 TIMBER);
        quad(ON(u0, y0, -w), ON(u0, y0, w), ON(u0, y0 - .17f, w), ON(u0, y0 - .17f, -w), TIMBER);
        // A painted band on every pole shows where its deck belongs.
        for (int s = -1; s <= 1; s += 2) {
            float mark = g->low + (g->high - g->low) * mid / length;
            V pole = ON(mid, -1, s * (g->half + .33f));
            taper(pole.x, -2, pole.z, .08f, .07f, mark + 3.1f, 5, TIMBER);
            taper(pole.x, mark - .1f, pole.z, .11f, .11f, .2f, 6, set ? 0x7fe0c0 : CLOTH_GOLD);
            if (set && i) {
                V from = ON(mid - each, mark - (g->high - g->low) / b->boats + .92f, s * (g->half + .33f));
                linkBeam(from, up(pole, mark + 1.92f), .025f, .025f, 4, ROPE);
            }
        }
#undef ON
    }
}
// Bronze, green with water, hung a hand's breadth out of true.
static void bronze(V lip, float size, float sway, float strike) {
    static const float ring[][2] = {{2.42f, 0}, {2.2f, .3f}, {1.86f, 1}, {1.62f, 2},
                                    {1.46f, 3}, {1.2f, 3.7f}, {.62f, 4.1f}};
    for (int j = 0; j + 1 < COUNT(ring); j++)
        for (int k = 0; k < 16; k++) {
            V q[4];
            for (int c = 0; c < 4; c++) {
                const float *r = ring[j + (c > 1)];
                float a = PI * (k + (c == 1 || c == 2)) / 8, h = r[1];
                q[c] = (V){lip.x + size * (r[0] * sinf(a) + (h - 7) * (sway - .035f)),
                           lip.y + size * (h + .05f * r[0] * sinf(a)), lip.z + size * r[0] * cosf(a)};
            }
            float glow = .82f + .2f * sinf(PI * k / 8 - .9f) + .13f * strike;
            Color c = j == 0 ? BRONZE_LIT : j == 2 ? BRONZE_DARK : BRONZE_OLD;
            quad(q[0], q[1], q[2], q[3], shade(c, glow));
        }
    taper(lip.x - .1f * size, lip.y + 4.05f * size, lip.z, .3f * size, .24f * size, .7f * size, 7, BRONZE_DARK);
    // The filed place, bright where the bronze shows through.
    for (int k = 0; k < 3; k++) {
        float y = lip.y + size * (1.25f + .2f * k), z = lip.z + size * (-1.86f + .07f * k);
        float a = lip.x - .58f * size, b = lip.x + .4f * size;
        quad((V){a, y, z}, (V){b, y + .02f * size, z}, (V){b, y + .16f * size, z + .05f * size},
             (V){a, y + .14f * size, z + .05f * size}, 0xe3c98a);
    }
}
static void greatBell(const Save *p, float t, float strike, float level) {
    float y = marchFloor(25, 52) + .22f;
    V hang = {25, y + 7.3f, 56.6f};
    // Once the great one has gone home, a very small one does its best.
    bool little = p->choir & BELL_HOME;
    float size = little ? .22f : 1, lift = little ? 2.2f : 0;
    float sway = little ? .16f * strike * sinf(t * 17) : .012f * sinf(t * .6f) + .02f * strike * sinf(t * 9);
    bronze((V){hang.x, y + lift, hang.z}, size, sway, strike);
    float crown = little ? y + lift + 4.6f * size : y + 4.6f;
    for (int k = 0; k < 4; k++) {
        float a = PI * k / 2 + .785f;
        limb((V){hang.x + .25f * size * sinf(a), crown, hang.z + .25f * size * cosf(a)},
             (V){hang.x + .8f * sinf(a), y + 7.3f, hang.z + .8f * cosf(a)}, .11f, .11f, 6, ROPE);
    }
    // Water in the pool, with one soft ring after each stroke.
    float pool = y - .05f + .1f * level;
    V o = {25, pool, 56.6f}, last = {25, pool, 59.4f};
    for (int k = 1; k <= 16; k++) {
        float a = PI * k / 8;
        V next = {25 + 2.8f * sinf(a), pool, 56.6f + 2.8f * cosf(a)};
        tri(o, last, next, shade(k % 2 ? 0x3c8494 : 0x438f9d, .45f + .55f * day));
        last = next;
    }
}
// Five letters, cut deep enough for a finger. Strokes on a grid of 4 by 6.
static void osierName(V o, float side) {
    static const signed char stroke[][5] = {
        {0, 0, 0, 1, 6}, {0, 3, 0, 1, 6}, {0, 1, 0, 2, 1}, {0, 1, 5, 2, 1},                  // O
        {1, 0, 0, 4, 1}, {1, 0, 3, 4, 1}, {1, 0, 5, 4, 1}, {1, 3, 1, 1, 2}, {1, 0, 4, 1, 1}, // S
        {2, 1, 0, 2, 6},                                                                    // I
        {3, 0, 0, 1, 6}, {3, 1, 0, 3, 1}, {3, 1, 3, 2, 1}, {3, 1, 5, 3, 1},                  // E
        {4, 0, 0, 1, 6}, {4, 1, 5, 2, 1}, {4, 3, 3, 1, 2}, {4, 1, 2, 2, 1}, {4, 2, 1, 1, 1}, {4, 3, 0, 1, 1}}; // R
    const float unit = .1f;
    for (int i = 0; i < COUNT(stroke); i++) {
        const signed char *s = stroke[i];
        // The last letter waves a little.
        float x = (s[0] * 5 - 12 + s[1] + s[3] * .5f) * unit, y = (s[2] + (s[0] == 4 ? .35f * s[1] : 0)) * unit;
        box3(o.x - side * x, o.y + y, o.z, s[3] * unit * .5f, s[4] * unit, .03f, 0x26505c);
    }
}
// The little boat, for anybody going upstairs, on the water in front of the sign
void osierSteps(const Game *g, float t) {
    static Point shore;
    const Site *way = sites + OSIER_STEPS;
    if (!siteStands(g, OSIER_STEPS) || dist(eye.x - way->x, eye.z - way->z) > 60 || !inView(way->x, way->z, 6))
        return;
    if (!shore.x) {
        shore = (Point){way->x, way->z};
        while (shore.z > way->z - 14 && ground(shore.x, shore.z) > waterline(shore.x) - .3f)
            shore.z -= .2f;
        shore.z -= 1.3f;
    }
    float y = ground(way->x - .9f, way->z - 1);
    V a = {way->x - .9f, y, way->z - 1}, bow = {shore.x + .4f, waterline(shore.x) + .2f + .02f * sinf(t * 1.4f), shore.z};
    contact(FIELD, a.x, a.z, .3f, .3f, 110);
    limb(a, (V){a.x, y + 2.1f, a.z}, .07f, .055f, 6, 0x6a4632);
    limb((V){a.x, y + 2, a.z}, (V){a.x + .6f, y + 2, a.z}, .04f, .04f, 5, 0x6a4632);
    int first = nv;
    taper(a.x + .55f, y + 1.55f + .02f * sinf(t * 1.3f), a.z, .1f, .13f, .26f, 6, 0xffd98a);
    aglow(first);
    box3(a.x, y + 1.05f, a.z, .55f, .3f, .1f, 0xd9b483); // A picture of a boat, for anybody who can't read yet
    for (int s = -1; s <= 1; s += 2) {
        float z = a.z + .112f * s;
        quad((V){a.x - .3f, y + 1.24f, z}, (V){a.x + .3f, y + 1.24f, z}, (V){a.x + .2f, y + 1.11f, z}, (V){a.x - .2f, y + 1.11f, z}, 0x8a5aa0);
        tri((V){a.x - .02f, y + 1.26f, z}, (V){a.x - .02f, y + 1.33f, z}, (V){a.x + .16f, y + 1.26f, z}, 0xffffff);
    }
    rowBoat(bow, .35f, .02f * sinf(t), 0x8a5aa0, false);
    limb((V){a.x, y + .5f, a.z}, (V){bow.x + .55f, bow.y + .5f, bow.z + 1.55f}, .02f, .02f, 4, ROPE);
}
// What the traveler and the people above and below decided, at the old school.
void osierLanding(const Game *g, float t) {
    const Waymark *m = waymarks + OSIER;
    unsigned k = g->p.choir;
    if (!(k & BELL_CHOSEN))
        return;
    V roof = {m->x, ground(m->x, m->z) + 3.25f, m->z};
    if (k & BELL_STAYS) {
        box3(roof.x + .33f, roof.y, roof.z, 1.38f, 1.12f, .3f, 0xe6d3ae); // Beside the taller pillar.
        box3(roof.x + .33f, roof.y + 1.12f, roof.z, 1.44f, .14f, .4f, 0xb8896a);
        for (int s = -1; s <= 1; s += 2)
            osierName((V){roof.x + .33f, roof.y + .26f, roof.z + .31f * s}, s);
        return;
    }
    static const float leg[][2] = {{-1.42f, -1.2f}, {1.42f, -1.2f}, {1.42f, 1.2f}, {-1.42f, 1.2f}};
    float beam = roof.y + 4.9f;
    for (int i = 0; i < 4; i++) {
        V a = {roof.x + leg[i][0], roof.y - .2f, roof.z + leg[i][1]}, b = {roof.x + 1.35f * leg[i][0], beam, roof.z + 1.2f * leg[i][1]};
        limb(a, b, .17f, .15f, 6, 0x7a4c3a);
        int n = (i + 1) % 4;
        limb(b, (V){roof.x + 1.35f * leg[n][0], beam, roof.z + 1.2f * leg[n][1]}, .15f, .15f, 6, 0x8a5a3e);
    }
    limb((V){roof.x - 2, beam + .1f, roof.z}, (V){roof.x + 2, beam + .1f, roof.z}, .2f, .2f, 7, 0x7a4c3a);
    // One slow stroke at noon and at dusk, and otherwise the wind.
    bronze((V){roof.x, roof.y + 1.25f, roof.z}, .72f, .035f + .01f * sinf(t * .7f), 0);
    limb((V){roof.x, roof.y + 4.5f, roof.z}, (V){roof.x, beam + .1f, roof.z}, .12f, .14f, 6, ROPE);
    for (int i = 0; i < 9; i++) // Willow, tied on by somebody who was very pleased.
        limb((V){roof.x - 1.9f + .475f * i, beam + .16f, roof.z - .2f},
             (V){roof.x - 1.86f + .475f * i + .05f * sinf(t + i), beam - .5f - .14f * (i % 3), roof.z - .26f}, .06f, .02f, 4, i % 2 ? 0x7faa50 : 0x5f903a);
}
static void cup(V p, float size, Color c, float hop) {
    p.y += hop;
    taper(p.x, p.y, p.z, .075f * size, .11f * size, .17f * size, 7, c);
    limb((V){p.x + .1f * size, p.y + .04f * size, p.z}, (V){p.x + .17f * size, p.y + .09f * size, p.z},
         .02f * size, .02f * size, 4, c);
}
void beltCup(V at, bool lit) {
    linkBeam(up(at, .1f), up(at, .2f), .012f, .012f, 3, ROPE);
    cup(at, .9f, BLUE_CUP, -.06f);
    if (lit) {
        int first = nv;
        taper(at.x, at.y + .08f, at.z, .085f, .015f, .13f, 6, 0xe4f8ff);
        aglow(first);
    }
}
// Long, short, short, and a rest. The same three blinks all night.
static bool sedgeBlinks(const Game *g) {
    int beat = g->tick % 330;
    const BlinkWord *w = blinkWords;
    if (g->page == BLUE_SIGNAL)
        return blinkLit(blinkWords[blinkRounds[g->blue.round]].asked, g->blue.tick);
    return blinkLit(w->asked, beat);
}
void marchScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT, level = marchTide(g->tick), strike = marchBell(g->tick);
    float dark = clamp((.72f - day) * 2.4f, 0, 1);
    sea(t, level);
    for (int i = 0; i < TIDES; i++) {
        const Gap *q = marchGaps + i;
        if (inView((q->x0 + q->x1) / 2, (q->z0 + q->z1) / 2, 11))
            stair(p, i, t, level);
    }
    if (dist(eye.x - 25, eye.z - 56.6f) < 62 && inView(25, 56.6f, 4))
        greatBell(p, t, strike, level);
    for (int i = 0; i < COUNT(lamps); i++) {
        float y = marchFloor(lamps[i].x, lamps[i].z);
        if (dark > .05f && dist(eye.x - lamps[i].x, eye.z - lamps[i].z) < 40) {
            lampPool(MARCH, lamps[i].x, lamps[i].z, 2.4f, (int)(150 * dark));
            float f = 1 + .06f * sinf(t * 7 + i * 2.1f);
            int first = nv;
            taper(lamps[i].x, y + 2.52f, lamps[i].z, .19f * f, .21f * f, .38f, 6, 0xffe7a0);
            aglow(first);
        }
    }
    // The blue light, seen from anywhere in town.
    float y = marchFloor(23, 23);
    V hook = {20.44f, y + 1.86f, 22.4f};
    bool lit = sedgeBlinks(g);
    cup(hook, 2, BLUE_CUP, .05f * strike * fabsf(sinf(t * 12)));
    if (lit) {
        // Small by day. After dark it is the first thing you see across the water.
        float reach = .45f + .85f * dark;
        int first = nv;
        taper(hook.x, hook.y + .3f, hook.z, .2f, .3f, .24f, 7, BLUE_LIGHT);
        taper(hook.x, hook.y + .54f, hook.z, .3f, .02f, .34f, 7, 0xe4f8ff);
        for (int k = 0; k < 6; k++) {
            float a = k * PI / 3 + yaw;
            V far = {hook.x + reach * sinf(a) * cosf(yaw), hook.y + .5f + reach * cosf(a),
                     hook.z - reach * sinf(a) * sinf(yaw)};
            linkBeam(up(hook, .5f), far, .045f, .004f, 4, BLUE_LIGHT);
        }
        aglow(first);
        glowPool(MARCH, hook.x, hook.z, 2.8f, (int)(170 * dark), 0x8fd8ff);
    }
    // Nineteen cups. They jump when the bell is struck and settle again.
    if (dist(eye.x + 16, eye.z - 55) < 26 && inView(-16, 55, 4))
        for (int i = 0; i < 19; i++) {
            static const Color glaze[] = {CLOTH_MILK, CLOTH_RED, 0x7fb8d6, CLOTH_GOLD, 0x8fc7a2};
            int row = i >= 10;
            V at = {-18.7f + (row ? i - 10 + .5f : i) * .6f, marchFloor(-16, 53) + (row ? 1.16f : 2.05f),
                    55.18f};
            linkBeam(up(at, .16f), up(at, .3f), .012f, .012f, 3, TAR);
            cup(at, 1.15f, glaze[i * 3 % 5], .13f * strike * fabsf(sinf(t * 13 + i * 1.9f)));
        }
    // Steam from the pot, and lamplight at the shutter while it's open.
    if (dist(eye.x + 10.6f, eye.z - 21.6f) < 26)
        for (int k = 0; k < 6; k++) {
            float u = fmodf(.34f * t + k * .169f, 1), w = .1f * sinf(u * PI);
            V at = {-10.6f + .16f * sinf(t + k * 2.4f), marchFloor(-10, 21) + 1.1f + 1.1f * u,
                    21.6f + .12f * cosf(t * 1.1f + k)};
            tri((V){at.x - w * cosf(yaw), at.y, at.z + w * sinf(yaw)},
                (V){at.x + w * cosf(yaw), at.y, at.z - w * sinf(yaw)}, up(at, 3 * w), 0xf4e6d0);
        }
    if (g->page == BLUE_SIGNAL && g->blue.flash) {
        y = marchFloor(0, 14);
        int first = nv;
        limb((V){.93f, y + 1.84f, 13.56f}, (V){1.5f, y + 1.9f, 14}, .24f, .5f, 9, 0xffefb0);
        aglow(first);
    }
}
bool marchCamera(int id) {
    static const struct {
        int id;
        V at;
        float yaw, pitch;
    } views[] = {{MARCH_BELL, {25, 8.2f, 43.8f}, 0, .17f},
                 {BELL_RUNNERS, {18.3f, 6.7f, 52.9f}, .95f, .42f},
                 {BELL_HEART, {30.4f, 5.6f, 53.8f}, -1.05f, -.06f},
                 {CUP_HOOKS, {-16, 3.6f, 49.6f}, 0, .2f},
                 {OLD_YOKES, {-8, 3.5f, -15.6f}, PI, .2f},
                 {RED_STEPS, {29.4f, 8.6f, -11.2f}, -1.83f, .62f},
                 {SIGNAL_LAMP, {-3.4f, 4.3f, 12.2f}, 1.2f, .02f},
                 {ROW_ROPES, {-28.4f, 4.4f, 20.6f}, 1.9f, .3f},
                 {MARKET_ROPES, {-1, 5.2f, 23.6f}, 1.9f, .2f},
                 {STREET_ROPES, {25.8f, 6.6f, 23.4f}, -.04f, .1f}};
    for (int i = 0; i < COUNT(views); i++)
        if (views[i].id == id) {
            eye = views[i].at;
            yaw = views[i].yaw;
            pitch = views[i].pitch;
            return true;
        }
    return false;
}
