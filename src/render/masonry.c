#include "masonry.h"

static void aglowFrom(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
static float chance(int i) {
    float v = sinf(i * 37.1f + 2.3f) * 19173.7f;
    return v - floorf(v);
}
V upon(const Face *f, float u, float y, float d) {
    return (V){f->x + f->nx * d + f->nz * u, y, f->z + f->nz * d + f->nx * u};
}
void slab(const Face *f, float u, float y, float d, float wide, float high, float deep, Color c) {
    V m = upon(f, u, y, d);
    box3(m.x, y, m.z, f->nx ? deep : wide, high, f->nx ? wide : deep, c);
}
void facing(const Face *f, float u, float y, float d, float wide, float high, Color c) {
    quad(upon(f, u - wide, y, d), upon(f, u + wide, y, d), upon(f, u + wide, y + high, d), upon(f, u - wide, y + high, d), c);
}
void plate(const Face *f, float u, float y, float d, float wide, float high, Color c) {
    facing(f, u, y, d, wide, high, c);
    quad(upon(f, u - wide, y + high, d), upon(f, u + wide, y + high, d), upon(f, u + wide, y + high, 0), upon(f, u - wide, y + high, 0), shade(c, 1.2f));
    float end = wide - .003f; // In a corner, wide is the next wall
    for (int s = -1; s <= 1; s += 2)
        quad(upon(f, u + s * end, y, d), upon(f, u + s * end, y + high, d), upon(f, u + s * end, y + high, 0), upon(f, u + s * end, y, 0), shade(c, s > 0 ? .86f : .72f));
}
// Half of a round arch in four steps, or a pointed one in three.
static int crown(float *up, float *over, bool pointed) {
    int n = pointed ? 3 : 4;
    for (int i = 0; i <= n; i++) {
        float t = i / (float)n;
        up[i] = pointed ? 1.35f * sinf(t * PI / 2) : sinf(t * PI / 2);
        over[i] = pointed ? 1 - t * t * .55f - t * .45f : cosf(t * PI / 2);
    }
    return n;
}
void lancet(const Face *f, float u, float y, float d, float half, float high, bool pointed, Color c) {
    float up[6], over[6];
    int n = crown(up, over, pointed);
    quad(upon(f, u - half, y, d), upon(f, u + half, y, d), upon(f, u + half, y + high, d), upon(f, u - half, y + high, d), c);
    for (int i = 0; i < n; i++) {
        float a = over[i] * half, b = over[i + 1] * half, p = y + high + up[i] * half, q = y + high + up[i + 1] * half;
        if (b > .001f)
            quad(upon(f, u - a, p, d), upon(f, u + a, p, d), upon(f, u + b, q, d), upon(f, u - b, q, d), c);
        else
            tri(upon(f, u - a, p, d), upon(f, u + a, p, d), upon(f, u, q, d), c);
    }
}
void archBand(const Face *f, float u, float y, float d, float r, float thick, bool pointed, Color c) {
    float up[6], over[6], big = r + thick;
    int n = crown(up, over, pointed);
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < n; i++) {
            V a = upon(f, u + s * over[i] * r, y + up[i] * r, d), b = upon(f, u + s * over[i + 1] * r, y + up[i + 1] * r, d);
            V p = upon(f, u + s * over[i] * big, y + up[i] * big, d), q = upon(f, u + s * over[i + 1] * big, y + up[i + 1] * big, d);
            quad(a, p, q, b, shade(c, i % 2 ? .93f : 1.07f));
            if (r < .7f) // Too small to see the thickness of
                continue;
            V in = upon(f, u + s * over[i] * r, y + up[i] * r, 0), im = upon(f, u + s * over[i + 1] * r, y + up[i + 1] * r, 0);
            quad(in, a, b, im, shade(c, .68f));
        }
}
void window(const Face *f, float u, float y, float half, float high, bool pointed, const Glazing *g) {
    int first = nv;
    lancet(f, u, y, .03f, half, high, pointed, g->glass);
#if defined(__APPLE__)
    if (g->lit) {
        V center=upon(f,u,y,.038f);
        dfInteriorWindow(center.x,y,center.z,f->nx,f->nz,half,high,pointed,g->glass);
    }
#endif
    if (g->lit)
        aglowFrom(first);
    else // A bit of sky caught in the glass
        quad(upon(f, u - half * .7f, y + high * .3f, .034f), upon(f, u - half * .1f, y + high * .62f, .034f),
             upon(f, u - half * .1f, y + high * .86f, .034f), upon(f, u - half * .7f, y + high * .54f, .034f), shade(g->glass, 1.5f));
    for (int s = -1; s <= 1; s += 2)
        facing(f, u + s * (half + .06f), y, .1f, .065f, high, shade(g->trim, s > 0 ? 1.05f : .92f));
    archBand(f, u, y + high, .1f, half, .13f, pointed, g->trim);
    plate(f, u, y - .13f, .2f, half + .2f, .13f, shade(g->trim, 1.08f));
    facing(f, u, y, .06f, .026f, high + half * (pointed ? 1.3f : .96f), g->frame);
    facing(f, u, y + high * .56f, .06f, half, .045f, g->frame);
}
void shutterPair(const Face *f, float u, float y, float half, float high, Color c) {
    for (int s = -1; s <= 1; s += 2) {
        float at = u + s * (half + .13f + half * .5f);
        facing(f, at, y, .105f, half * .48f, high, c);
        for (int i = 0; i < 3; i++)
            facing(f, at, y + high * (.1f + .29f * i), .115f, half * .36f, high * .2f, shade(c, i % 2 ? .74f : .8f));
    }
}
void doorway(const Face *f, float u, float half, float high, Color stone, Color wood, Color metal) {
    lancet(f, u, 0, .03f, half, high, false, shade(wood, .5f));
    for (int i = -2; i <= 2; i++) // Boards
        facing(f, u + i * half * .39f, .06f, .07f, half * .18f, high + half * (.84f - .15f * i * i), shade(wood, i % 2 ? .9f : 1.08f));
    for (int i = 0; i < 2; i++)
        facing(f, u, high * (.2f + .62f * i), .1f, half * .92f, .07f, metal);
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < 4; i++)
            facing(f, u + s * (half + .13f), high * i / 4, i % 2 ? .15f : .19f, i % 2 ? .13f : .18f, high / 4 - .02f, shade(stone, i % 2 ? .94f : 1.08f));
    archBand(f, u, high, .18f, half, .26f, false, stone);
    plate(f, u, high + half - .02f, .27f, .11f, .34f, shade(stone, 1.16f));
    V knob = upon(f, u + half * .6f, high * .52f, .1f), out = upon(f, u + half * .6f, high * .52f, .19f);
    limb(knob, out, .035f, .06f, 5, metal);
    plate(f, u, 0, .62f, half + .3f, .12f, shade(stone, .86f));
}
void quoins(const Face *f, float u, int side, float y, float high, Color c) {
    int n = (int)(high / .5f);
    for (int i = 0; i < n; i++) {
        float w = i % 2 ? .13f : .23f;
        facing(f, u - side * w, y + high * i / n, .06f, w, high / n - .03f, shade(c, .88f + .24f * chance(i * 7 + (int)(y * 3))));
    }
}
void flowerBox(const Face *f, float u, float y, float half, int seed) {
    static const Color petals[] = {0xe86a7c, 0xffd06a, 0xf4ead0, 0xb79be0, 0xff9a6a};
    plate(f, u, y, .3f, half, .16f, 0x7a4c3a);
    int n = (int)(half * 2 / .15f);
    for (int i = 0; i < n; i++) { // A leaf, a taller leaf and a flower, all flat
        float at = u - half + (i + .5f) * 2 * half / n, h = .14f + .14f * chance(seed + i), d = .2f + .07f * (i % 2);
        tri(upon(f, at - .12f, y + .14f, d), upon(f, at + .1f, y + .14f, d), upon(f, at + .05f, y + .1f + h, d + .03f), i % 2 ? 0x34604a : 0x5a8a4e);
        float v = y + .16f + h, r = .055f + .02f * chance(seed + i + 4);
        quad(upon(f, at - r, v, d + .05f), upon(f, at, v - r, d + .07f), upon(f, at + r, v, d + .05f), upon(f, at, v + r, d + .03f), petals[(seed + i * 3) % 5]);
    }
    for (int i = 0; i < 3; i++) { // Some of it always gets out
        float at = u - half * .8f + half * .8f * i;
        tri(upon(f, at - .08f, y + .14f, .31f), upon(f, at + .08f, y + .14f, .31f), upon(f, at + .02f, y - .16f - .12f * chance(seed + i + 9), .31f), i % 2 ? 0x34604a : 0x46764c);
    }
}
void climber(const Face *f, float u, float high, int lean, int seed) {
    for (int i = 0; i < 7; i++) {
        float y = .1f + high * i / 7, at = u + lean * (.06f * i * i / 3) + .1f * sinf(i * 2.1f + seed);
        for (int k = 0; k < 3; k++) {
            float a = seed + i * 2.4f + k * 2.1f, r = .1f + .17f * chance(seed + i * 5 + k), v = at + r * sinf(a), h = y + r * cosf(a), b = .15f + .06f * (k == 0);
            quad(upon(f, v, h - b, .07f), upon(f, v + b, h, .13f), upon(f, v, h + b, .07f), upon(f, v - b, h, .11f), k == 0 ? 0x5a8a4e : k == 1 ? 0x34604a : 0x46764c);
        }
        if ((i + seed) % 2)
            quad(upon(f, at + .1f, y + .02f, .15f), upon(f, at + .18f, y - .06f, .17f), upon(f, at + .26f, y + .02f, .15f), upon(f, at + .18f, y + .1f, .15f), 0xe86a7c);
    }
}
void wallLantern(const Face *f, float u, float y, Color light) {
    Color iron = 0x2a2844;
    limb(upon(f, u, y + .42f, .02f), upon(f, u, y + .5f, .36f), .03f, .025f, 3, iron);
    limb(upon(f, u, y + .12f, .02f), upon(f, u, y + .46f, .26f), .022f, .02f, 3, iron);
    V at = upon(f, u, y, .36f);
    taper(at.x, y + .34f, at.z, .17f, .03f, .15f, 5, iron);
    int first = nv;
    taper(at.x, y, at.z, .09f, .13f, .34f, 5, light);
    aglowFrom(first);
}
void hangingSign(const Face *f, float u, float y, int trade) {
    Color iron = 0x2a2844, gold = 0xffd06a;
    limb(upon(f, u, y + .5f, .02f), upon(f, u, y + .5f, 1), .035f, .025f, 3, iron);
    limb(upon(f, u, y + .84f, .02f), upon(f, u, y + .52f, .7f), .02f, .02f, 3, iron);
    static const Color board[] = {0x8c3350, 0x2f6c7a, 0x6a5a92, 0x3f6a4e, 0x9a5a3a};
    // Edge on to the wall, so it can be read from along the street.
    V m = upon(f, u, y, .58f);
    float w = f->nx ? .36f : .04f, d = f->nx ? .04f : .36f;
    box3(m.x, y - .3f, m.z, w, .72f, d, board[trade]);
    box3(m.x, y + .4f, m.z, w + .025f, .05f, d + .025f, gold);
    for (int s = -1; s <= 1; s += 2) {
        float e = .05f * s;
#define AT(a, b) upon(f, u + e, y + (b), .58f + (a))
        if (trade == SIGN_BOOT) {
            quad(AT(-.08f, -.12f), AT(.06f, -.12f), AT(.06f, .28f), AT(-.08f, .28f), gold);
            quad(AT(-.08f, -.2f), AT(.24f, -.2f), AT(.22f, -.07f), AT(-.08f, -.04f), gold);
        } else if (trade == SIGN_FISH) {
            quad(AT(-.12f, .06f), AT(.06f, -.08f), AT(.24f, .06f), AT(.06f, .2f), gold);
            tri(AT(-.08f, .06f), AT(-.26f, -.08f), AT(-.26f, .2f), gold);
        } else if (trade == SIGN_BOOK) {
            quad(AT(0, -.12f), AT(.24f, -.06f), AT(.24f, .24f), AT(0, .18f), 0xfff1d0);
            quad(AT(0, -.12f), AT(-.24f, -.06f), AT(-.24f, .24f), AT(0, .18f), 0xe8d0a4);
        } else if (trade == SIGN_KEY) {
            for (int i = 0; i < 6; i++) {
                float a = i * PI / 3, b = a + PI / 3;
                quad(AT(.13f * sinf(a), .2f + .13f * cosf(a)), AT(.13f * sinf(b), .2f + .13f * cosf(b)), AT(.06f * sinf(b), .2f + .06f * cosf(b)), AT(.06f * sinf(a), .2f + .06f * cosf(a)), gold);
            }
            quad(AT(-.03f, -.22f), AT(.03f, -.22f), AT(.03f, .1f), AT(-.03f, .1f), gold);
            quad(AT(.03f, -.2f), AT(.15f, -.2f), AT(.15f, -.1f), AT(.03f, -.1f), gold);
        } else {
            quad(AT(-.16f, -.16f), AT(.1f, -.16f), AT(.1f, .2f), AT(-.16f, .2f), gold);
            quad(AT(.1f, -.06f), AT(.2f, -.02f), AT(.2f, .12f), AT(.1f, .14f), gold);
            quad(AT(-.18f, .2f), AT(.12f, .2f), AT(.08f, .32f), AT(-.14f, .32f), 0xfff1d0);
        }
#undef AT
    }
}
void sunCrest(const Face *f, float u, float y, float d, float r, Color c) {
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6, k = i % 2 ? .56f : 1, m = i % 2 ? 1 : .56f;
        tri(upon(f, u, y, d + .02f), upon(f, u + r * k * sinf(a), y + r * k * cosf(a), d), upon(f, u + r * m * sinf(b), y + r * m * cosf(b), d),
            shade(c, i % 2 ? .88f : 1.08f));
    }
}
void banner(const Face *f, float u, float top, float half, float drop, Color cloth, Color edge) {
    limb(upon(f, u - half - .14f, top, .22f), upon(f, u + half + .14f, top, .22f), .045f, .045f, 5, edge);
    for (int i = 0; i < 2; i++) {
        float a = u - half + half * i, b = a + half, low = top - drop;
        quad(upon(f, a, top, .22f), upon(f, b, top, .22f + .05f * !i), upon(f, b, low, .15f + .05f * !i), upon(f, a, low, .15f), shade(cloth, i ? .84f : 1));
    }
    tri(upon(f, u - half, top - drop, .15f), upon(f, u, top - drop, .2f), upon(f, u - half, top - drop - half * .8f, .13f), cloth);
    tri(upon(f, u + half, top - drop, .15f), upon(f, u, top - drop, .2f), upon(f, u + half, top - drop - half * .8f, .13f), shade(cloth, .84f));
    for (int s = -1; s <= 1; s += 2) {
        float a = u + s * half, b = u + s * half * .84f;
        quad(upon(f, a, top, .235f), upon(f, b, top, .245f), upon(f, b, top - drop, .185f), upon(f, a, top - drop, .165f), edge);
    }
    sunCrest(f, u, top - drop * .44f, .265f, half * .62f, edge);
}
void balustrade(const Face *f, float u, float y, float d, float half, Color c) {
    plate(f, u, y, d, half, .1f, c);
    plate(f, u, y + .56f, d + .04f, half + .04f, .1f, shade(c, 1.1f));
    int n = (int)(half * 2 / .46f);
    for (int i = 0; i < n; i++) { // Waisted, like an egg cup
        float at = u - half + (i + .5f) * 2 * half / n, m = y + .32f;
        quad(upon(f, at - .1f, y + .1f, d), upon(f, at + .1f, y + .1f, d), upon(f, at + .045f, m, d), upon(f, at - .045f, m, d), shade(c, .96f));
        quad(upon(f, at - .045f, m, d), upon(f, at + .045f, m, d), upon(f, at + .1f, y + .56f, d), upon(f, at - .1f, y + .56f, d), shade(c, 1.06f));
    }
}
void balcony(const Face *f, float u, float y, float half, Color stone, Color rail) {
    slab(f, u, y, .42f, half, .14f, .42f, stone);
    for (int s = -1; s <= 1; s += 2) {
        limb(upon(f, u + s * half * .7f, y - .5f, .04f), upon(f, u + s * half * .7f, y, .6f), .1f, .08f, 4, shade(stone, .8f));
        limb(upon(f, u + s * half, y + .66f, .04f), upon(f, u + s * half, y + .66f, .8f), .03f, .03f, 4, rail);
    }
    limb(upon(f, u - half, y + .66f, .8f), upon(f, u + half, y + .66f, .8f), .035f, .035f, 4, rail);
    int n = (int)(half * 2 / .2f);
    for (int i = 0; i <= n; i++) {
        float at = u - half + 2 * half * i / n;
        facing(f, at, y + .1f, .8f, .018f, .56f, rail);
    }
}
void gable(const Face *f, float u, float y, float half, float rise, float depth, Color wall, Color roof, Color board) {
    enum { COURSES = 3 };
    float over = .26f, wide = half + .2f, top = y + rise;
    tri(upon(f, u - half, y, 0), upon(f, u + half, y, 0), upon(f, u, top - .1f, 0), wall);
    tri(upon(f, u - half, y, -depth), upon(f, u + half, y, -depth), upon(f, u, top - .1f, -depth), shade(wall, .7f));
    for (int s = -1; s <= 1; s += 2) {
        for (int i = 0; i < COURSES; i++) { // Each row sits on the one below it
            float p = i / (float)COURSES, q = (i + 1) / (float)COURSES, lift = .07f;
            float a = wide * (1 - p) + .03f, b = wide * (1 - q), h0 = y - .12f + (rise + .12f) * p, h1 = y - .12f + (rise + .12f) * q;
            Color c = shade(roof, (s > 0 ? 1.12f : .94f) + (i % 2 ? .07f : -.04f));
            quad(upon(f, u + s * a, h0 + lift, over), upon(f, u + s * a, h0 + lift, -depth - over), upon(f, u + s * b, h1 + .015f, -depth - over),
                 upon(f, u + s * b, h1 + .015f, over), c);
            quad(upon(f, u + s * a, h0 + lift, over), upon(f, u + s * a, h0 + lift, -depth - over), upon(f, u + s * a, h0 - .03f, -depth - over),
                 upon(f, u + s * a, h0 - .03f, over), shade(roof, .56f));
        }
        V low = upon(f, u + s * (wide + .04f), y - .14f, over + .02f), high = upon(f, u, top + .02f, over + .02f), drop = high;
        V under = low;
        drop.y -= .3f;
        under.y -= .17f;
        quad(low, high, drop, under, shade(board, s > 0 ? 1.08f : .94f));
    }
    limb(upon(f, u, top + .03f, over + .06f), upon(f, u, top + .03f, -depth - over), .09f, .09f, 4, shade(roof, .72f));
    V tip = upon(f, u, top, over);
    taper(tip.x, top, tip.z, .1f, .07f, .16f, 5, 0xd9a648);
    taper(tip.x, top + .16f, tip.z, .09f, .01f, .42f, 5, 0xffdc8a);
}

Face inside(int side, float w, float d) {
    return side == EAST_WALL    ? (Face){w, 0, -1, 0}
           : side == WEST_WALL  ? (Face){-w, 0, 1, 0}
           : side == NORTH_WALL ? (Face){0, d, 0, -1}
                                : (Face){0, -d, 0, 1};
}
void linedWall(const Face *f, float half, float high, int bays, unsigned skip, const Lining *l) {
    float bay = 2 * half / bays, side = f->nx ? (f->nx > 0 ? .97f : .88f) : f->nz > 0 ? .82f : .92f;
    Color wall = shade(l->wall, side), panel = shade(l->panel, side), stone = shade(l->stone, side);
    facing(f, 0, 1.9f, 0, half, high - 1.9f, wall);
    facing(f, 0, 0, 0, half, 1.9f, shade(panel, .8f));
    for (int i = 0; i < bays; i++) {
        float u = -half + bay * (i + .5f), wide = bay / 2 - .36f;
        if (skip >> i & 1)
            continue;
        plate(f, u, 0, .13f, bay / 2, .34f, shade(panel, .7f));
        for (int k = 0; k < 2; k++) {
            float at = u + (k - .5f) * wide, w = wide / 2 - .09f;
            facing(f, at, .5f, .05f, w, 1.1f, shade(panel, 1.16f));
            facing(f, at, .6f, .07f, w - .1f, .9f, panel);
        }
        plate(f, u, 1.76f, .12f, bay / 2, .13f, shade(panel, 1.3f));
    }
    for (int i = 0; i <= bays; i++) {
        float u = fmaxf(-half + .13f, fminf(half - .13f, -half + bay * i)), w = i && i < bays ? .24f : .13f;
        plate(f, u, 0, .32f, w + .09f, .62f, shade(stone, .76f));
        plate(f, u, .62f, .22f, w, high - 1.28f, stone);
        plate(f, u, high - .66f, .34f, w + .1f, .2f, l->metal);
    }
    plate(f, 0, high - .46f, .3f, half, .2f, shade(stone, 1.1f));
    plate(f, 0, high - .26f, .42f, half, .26f, shade(stone, .84f));
    facing(f, 0, high - .32f, .31f, half, .06f, l->metal);
}
void barrelVault(float w, float d, float spring, float rise, int bays, Color roof, Color rib, bool stars) {
    enum { STEPS = 8 };
    V p[STEPS + 1], q[STEPS + 1];
    for (int i = 0; i <= STEPS; i++) {
        float a = PI * i / STEPS;
        p[i] = (V){-w * cosf(a), spring + rise * sinf(a), 0};
        q[i] = (V){-(w - .34f) * cosf(a), spring + (rise - .3f) * sinf(a), 0};
    }
    for (int k = 0; k < bays; k++)
        for (int i = 0; i < STEPS; i++) {
            float z = -d + 2 * d * k / bays, Z = z + 2 * d / bays;
            quad((V){p[i].x, p[i].y, z}, (V){p[i + 1].x, p[i + 1].y, z}, (V){p[i + 1].x, p[i + 1].y, Z}, (V){p[i].x, p[i].y, Z},
                 shade(roof, 1.1f - .3f * sinf(PI * (i + .5f) / STEPS) + (i & 1 ? .03f : -.03f)));
            if (!stars)
                continue;
            int first = nv;
            for (int s = 0; s < 2; s++) { // Painted on, by somebody lying on their back
                float u = .25f + .5f * chance(i * 9 + k * 31 + s * 7), v = z + (Z - z) * (.2f + .3f * s + .3f * chance(i * 5 + k * 17 + s * 3)), r = .05f + .07f * chance(i + k * 13 + s);
                V m = {p[i].x + (p[i + 1].x - p[i].x) * u, p[i].y + (p[i + 1].y - p[i].y) * u - .05f, v}, t = {(p[i + 1].x - p[i].x) * r * .4f, (p[i + 1].y - p[i].y) * r * .4f, 0};
                quad((V){m.x - t.x, m.y - t.y, v}, (V){m.x, m.y, v + r * 1.5f}, (V){m.x + t.x, m.y + t.y, v}, (V){m.x, m.y, v - r * 1.5f}, 0xe8c878);
            }
            aglowFrom(first);
        }
    for (int k = 0; k <= bays; k++) {
        float z = fmaxf(-d + .22f, fminf(d - .22f, -d + 2 * d * k / bays)); // Clear of the end wall
        for (int i = 0; i < STEPS; i++) {
            Color c = shade(rib, i & 1 ? 1.05f : .95f);
            quad((V){q[i].x, q[i].y, z - .2f}, (V){q[i + 1].x, q[i + 1].y, z - .2f}, (V){q[i + 1].x, q[i + 1].y, z + .2f}, (V){q[i].x, q[i].y, z + .2f}, shade(c, .8f));
            for (int s = -1; s <= 1; s += 2)
                quad((V){q[i].x, q[i].y, z + .2f * s}, (V){q[i + 1].x, q[i + 1].y, z + .2f * s}, (V){p[i + 1].x, p[i + 1].y, z + .2f * s}, (V){p[i].x, p[i].y, z + .2f * s}, c);
        }
    }
    for (int s = -1; s <= 1; s += 2)
        for (int i = 0; i < STEPS; i++)
            tri((V){0, spring, s * (d + .01f)}, (V){p[i].x, p[i].y, s * (d + .01f)}, (V){p[i + 1].x, p[i + 1].y, s * (d + .01f)}, shade(roof, s > 0 ? 1.02f : .84f));
}
// Everybody important in the last three hundred years, and a duck.
void painting(const Face *f, float u, float y, float half, float high, int subject, Color frame) {
    static const Color sky[] = {0x7a6a9a, 0xd99a7a, 0x5f8fae, 0x8a7f6a, 0x4a4f78, 0xa0b890};
    Color back = sky[(unsigned)subject % COUNT(sky)];
    plate(f, u, y, .1f, half + .1f, high + .2f, frame);
    facing(f, u, y + .1f, .12f, half, high, back);
    facing(f, u, y + .1f, .13f, half, high * .32f, shade(back, .6f));
#define DAB(ax, ay, bx, by, cx, cy, d, c) \
    tri(upon(f, u + half * (ax), y + .1f + high * (ay), d), upon(f, u + half * (bx), y + .1f + high * (by), d), upon(f, u + half * (cx), y + .1f + high * (cy), d), c)
    if (subject % 3 == 0) { // Hills, and a sun going the right way
        DAB(-1, .3f, -.3f, .74f, .3f, .3f, .14f, shade(back, .74f));
        DAB(-.2f, .3f, .4f, .62f, 1, .3f, .15f, shade(back, .5f));
        lancet(f, u + half * .5f, y + high * .72f, .135f, half * .16f, .001f, false, 0xffd98a);
    } else if (subject % 3 == 1) { // A person with shoulders
        static const Color coat[] = {0x7d3350, 0x39597a, 0x4d6b4f};
        DAB(-.7f, 0, 0, .66f, .7f, 0, .14f, coat[subject / 3 % 3]);
        lancet(f, u, y + high * .56f, .15f, half * .24f, high * .1f, false, subject % 2 ? 0xc68a62 : 0xeec09a);
        plate(f, u, y + high * .56f + high * .1f + half * .18f, .17f, half * .3f, high * .07f, 0xe0b050);
    } else { // The duck
        DAB(-.6f, .34f, .1f, .5f, .5f, .22f, .14f, 0xf4ead4);
        DAB(-.6f, .34f, .5f, .22f, -.2f, .2f, .14f, 0xe0d2b8);
        lancet(f, u + half * .3f, y + high * .5f, .15f, half * .17f, .02f, false, 0xf4ead4);
        DAB(.44f, .5f, .44f, .6f, .76f, .52f, .15f, 0xe89a3c);
    }
#undef DAB
}
void chandelier(float x, float y, float z, float r, float top, Color metal, Color light) {
    enum { ARMS = 8 };
    limb((V){x, y + .9f, z}, (V){x, top, z}, .035f, .035f, 4, shade(metal, .6f));
    taper(x, y + .75f, z, .05f, .16f, .2f, 6, metal);
    for (int i = 0; i < ARMS; i++) {
        float a = i * 2 * PI / ARMS, b = a + 2 * PI / ARMS;
        V p = {x + r * sinf(a), y, z + r * cosf(a)}, q = {x + r * sinf(b), y, z + r * cosf(b)};
        quad(p, q, (V){q.x, y + .13f, q.z}, (V){p.x, y + .13f, p.z}, i % 2 ? metal : shade(metal, 1.16f));
        if (i % 2 == 0)
            limb(p, (V){x, y + .85f, z}, .02f, .02f, 3, shade(metal, .7f));
        taper(p.x, y + .1f, p.z, .05f, .05f, .2f, 4, 0xfff0d8);
        int first = nv;
        taper(p.x, y + .31f, p.z, .06f, .005f, .17f, 4, light);
        aglowFrom(first);
    }
}

static float chip(int i) {
    float v = sinf(i * 61.7f + 9.1f) * 17351.3f;
    return v - floorf(v);
}
static Color stain(Color a, Color b, float u) {
    Color c = 0;
    for (int k = 0; k < 24; k += 8)
        c |= (Color)((a >> k & 255) * (1 - u) + (b >> k & 255) * u) << k;
    return c;
}
void ashlar(const Face *f, float from, float to, float high, int rows, int seed, const Bond *b) {
    float tall = high / rows;
    for (int j = 0; j < rows; j++) {
        float x = from, y = tall * j;
        for (int i = 0; x < to - .02f; i++) {
            int id = seed + i * 13 + j * 47;
            float end = x + (i || j % 2 ? 1.5f : .8f) + .7f * chip(id);
            if (end > to - .5f)
                end = to;
            Color c = y < b->damp ? stain(b->stone, b->low, .2f + .12f * chip(id)) : stain(b->stone, b->high, .3f * chip(id + 2));
            facing(f, (x + end) / 2, y + .025f, .015f + .035f * chip(id + 9), (end - x) / 2 - .025f, tall - .05f, shade(c, .84f + .26f * chip(id + 5)));
            if (b->candle && chip(id + 21) > .93f && j > 1 && end - x > 1) { // A slot, with a candle in
                float u = (x + end) / 2;
                lancet(f, u, y + .1f, .06f, .2f, .34f, false, 0x1c2234);
                V at = upon(f, u, y + .1f, .12f);
                box3(at.x, at.y - .05f, at.z, .2f, .06f, .2f, shade(b->stone, 1.2f));
                taper(at.x, at.y, at.z, .06f, .05f, .2f, 6, 0xe6dcc2);
                int first = nv;
                taper(at.x, at.y + .2f, at.z, .035f, 0, .12f, 5, b->candle);
                for (int k = first; k < nv; k++)
                    verts[k].a = 0;
            }
            x = end;
        }
    }
}
