#include "dungeon.h"
#include "thicket.h"
#include "masonry.h"

// Emberfall, the listening mine and the old workings. Three rooms cut out of one
// warm mountain. The rock is baked once, and everything that glows, breathes or
// has been mended is drawn over it.
enum {
    ROCK = 0x5a4658,
    ROCKDEEP = 0x3c3048,
    ROCKWARM = 0x7a5458,
    FLAG = 0x84706c,
    FORGEGLOW = 0xff9a4a,
    CLAYTILE = 0xb5573f,
    PLASTER = 0xe6c9a0,
    TIMBER = 0x6b4132,
    PLANK = 0x9a6a45,
    BLACKIRON = 0x454254,
    BRASSWORK = 0xd9a03f,
    HIDE = 0xd98f7a,
    HIDELIT = 0xefb28f,
    GOLDHAIR = 0xffd98a,
    WATER = 0x5fb9c4,
    LINEN = 0xf2e6cc
};
static float rough(int i) {
    float v = sinf(i * 127.1f + 11.7f) * 43758.55f;
    return v - floorf(v);
}
// How brightly a slab of rock catches whatever light there is, from its slope.
static Color facet(V a, V b, V c, Color stone, float extra) {
    V u = {b.x - a.x, b.y - a.y, b.z - a.z}, v = {c.x - a.x, c.y - a.y, c.z - a.z};
    V n = {u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x};
    float l = sqrtf(n.x * n.x + n.y * n.y + n.z * n.z) + .0001f, d = (.42f * n.x + .3f * n.z) / l + .55f * fabsf(n.y) / l;
    return shade(stone, .84f + .26f * d + extra);
}
// Rock walls all the way round. The beds run level through the whole mountain, some
// hard and some soft, and lean in as they rise. Nothing stands further out than a
// hand's breadth from the old wall, except above head height.
// Is there a door in this bit of wall, or anything else to walk up to?
static bool wayThrough(int area, V foot) {
    for (int i = 0; i < SITES; i++)
        if (sites[i].area == area && dist(sites[i].x - foot.x, sites[i].z - foot.z) < 2.7f)
            return true;
    return false;
}
void cavern(int area, float w, float d, float high, Color stone, Color roof, int seed) {
    enum { TIERS = 6 };
    static const float bed[TIERS + 1] = {0, .1f, .24f, .4f, .58f, .8f, 1}, step[TIERS + 1] = {-.1f, .1f, -.06f, .3f, .12f, .62f, .9f};
    static const float tone[TIERS] = {.8f, 1.02f, .86f, 1.08f, .92f, .82f};
    for (int side = 0; side < 4; side++) {
        bool along = side < 2; // North and south run along x
        float half = along ? w : d, sign = side % 2 ? 1 : -1, wall = along ? d : w;
        int n = (int)(half * 2 / 2.1f);
        for (int i = 0; i < n; i++) {
            V p[TIERS + 1][2];
            for (int k = 0; k <= TIERS; k++)
                for (int c = 0; c < 2; c++) {
                    int a = i + c, id = seed + 71 * side + 13 * a + 5 * k;
                    float u = -half - 1 + (2 * half + 2) * a / n + (a && a < n ? .5f * (rough(id + 3) - .5f) : 0);
                    float y = high * (bed[k] + (k && k < TIERS ? .05f * (rough(id + 7) - .5f) : 0)) - (k ? 0 : .3f);
                    float in = step[k] + (k ? .34f * (rough(id) - .4f) : 0);
                    float v = sign * (wall + .12f - (k < 3 ? fminf(in, .16f) : in));
                    p[k][c] = along ? (V){u, y, v} : (V){v, y, u};
                }
            for (int k = 0; k < TIERS; k++) {
                float extra = (side == 0 ? -.08f : side == 1 ? .05f : side == 2 ? 0 : .07f) + .07f * (rough(seed + i * 7 + k * 31 + side) - .5f);
                Color c = shade(stone, tone[k]);
                V a = p[k][0], b = p[k][1], e = p[k + 1][1], f = p[k + 1][0];
                if ((i + k) & 1) {
                    tri(a, b, e, facet(a, b, e, c, extra));
                    tri(a, e, f, facet(a, e, f, c, extra));
                } else {
                    tri(a, b, f, facet(a, b, f, c, extra));
                    tri(b, e, f, facet(b, e, f, c, extra));
                }
            }
            if (rough(seed + i * 17 + side * 5) > .62f && !wayThrough(area, p[0][0])) { // A rib of something harder, holding the roof up
                V foot = p[0][0], top = p[TIERS][0];
                Color c = shade(stone, .74f + .14f * rough(seed + i));
                V waist = {foot.x + (top.x - foot.x) * .3f, high * .46f, foot.z + (top.z - foot.z) * .3f};
                limb(foot, waist, .5f, .34f, 5, c);
                limb(waist, top, .34f, .8f, 5, shade(c, 1.1f));
            }
            if (rough(seed + i * 11 + side * 3) > .45f && !wayThrough(area, p[0][1])) { // What has come down over the years
                V foot = p[0][1];
                float r = .22f + .26f * rough(seed + i * 5 + side);
                taper(foot.x, -.06f, foot.z, r * 1.3f, r * .7f, r * 1.1f, 5, shade(stone, .78f + .2f * rough(i + side)));
            }
            if (rough(seed + i * 23 + side * 9) > .84f) { // Nobody has mined these. They're too small, and it seemed rude
                V m = p[2][0];
                int first = nv;
                for (int q = 0; q < 3; q++) {
                    float lean = .16f * (q - 1), h = .26f + .22f * rough(i + q * 3), out = -.12f * sign;
                    V tip = {m.x + (along ? lean : out * 2), m.y + h, m.z + (along ? out * 2 : lean)};
                    limb(m, tip, .07f, .005f, 5, blend(stone, q == 1 ? 0xffffff : 0x9fe8ff, .5f));
                }
                aglow(first);
            }
        }
    }
    int nx = (int)(w / 1.9f), nz = (int)(d / 1.9f);
    for (int i = 0; i < nx; i++)
        for (int j = 0; j < nz; j++) {
            V p[4];
            for (int c = 0; c < 4; c++) {
                int a = i + (c == 1 || c == 2), b = j + (c > 1);
                float x = 2.f * a / nx - 1, z = 2.f * b / nz - 1;
                p[c] = (V){x * (w + .3f), high - .5f + 1.9f * (1 - x * x) * (1 - z * z * z * z) - .7f * rough(seed + a * 17 + b * 5), z * (d + .3f)};
            }
            float up = .1f * (rough(seed + i * 3 + j * 11) - .5f);
            tri(p[0], p[1], p[2], facet(p[0], p[1], p[2], roof, up));
            tri(p[0], p[2], p[3], facet(p[0], p[2], p[3], roof, up));
            float pick = rough(seed + i * 29 + j * 7);
            if (pick > .8f) { // Dripping, very slowly
                float h = .7f + 5 * (pick - .8f) * 1.5f;
                V top = {p[0].x, p[0].y + .15f, p[0].z};
                limb(top, (V){top.x + .1f, top.y - h * .55f, top.z}, .42f, .2f, 5, shade(roof, 1.08f));
                limb((V){top.x + .1f, top.y - h * .55f, top.z}, (V){top.x + .1f, top.y - h, top.z}, .2f, .01f, 5, shade(roof, 1.24f));
            }
        }
}
// Slabs cut by somebody with an eye rather than a ruler. No two joints line up.
void flagstones(float w, float d, float size, Color c, int seed, float gap0, float gap1) {
    int nz = (int)(d * 2 / size);
    for (int j = 0; j < nz; j++) {
        float sz = 2 * d / nz, z0 = -d + j * sz, z1 = z0 + sz, x0 = -w;
        for (int i = 0; x0 < w - .05f; i++) {
            float x1 = x0 + size * (.72f + .75f * rough(seed + i * 13 + j * 41));
            if (x1 > w - size * .5f)
                x1 = w;
            float a = x0 + .03f, b = x1 - .03f, wear = .07f * (rough(seed + i * 5 + j * 37) - .5f);
            x0 = x1;
            if (z1 > gap0 && z0 < gap1)
                continue;
            float t = .93f + .16f * rough(seed + i * 5 + j * 37), cut = .12f * rough(seed + i * 3 + j * 19);
            // One corner of each has been knocked off by three hundred years of boots
            V p = {a + cut, 0, z0 + .03f}, q = {b, 0, z0 + .03f + wear * .3f}, r = {b, 0, z1 - .03f}, s = {a, 0, z1 - .03f}, m = {a, 0, z0 + .03f + cut};
            tri(p, q, r, shade(c, t));
            tri(p, r, s, shade(c, t));
            tri(p, s, m, shade(c, t));
        }
    }
}
void boulder(float x, float y, float z, float r, float h, Color c, int seed) {
    taper(x, y - .1f, z, r, r * .86f, h * .5f, 7, shade(c, .84f + .1f * rough(seed)));
    taper(x + .1f * r, y - .1f + h * .5f, z, r * .86f, r * .34f, h * .5f, 7, shade(c, 1.02f + .1f * rough(seed + 1)));
}
static void lampPost(float x, float z, float h) {
    limb((V){x, 0, z}, (V){x, h, z}, .07f, .05f, 6, BLACKIRON);
    limb((V){x, h, z}, (V){x + .3f, h + .14f, z}, .04f, .03f, 5, BLACKIRON);
    taper(x + .3f, h - .34f, z, .12f, .15f, .06f, 6, BLACKIRON);
    taper(x + .3f, h - .02f, z, .17f, .03f, .14f, 6, BLACKIRON);
    int first = nv;
    taper(x + .3f, h - .28f, z, .1f, .12f, .26f, 6, LAMPGOLD);
    aglow(first);
}
// A house cut from the rock, with a front put on it afterwards.
static const Glazing hearth = {0xb98a72, 0xd8b090, 0xffcf74, TIMBER, true};
static void houseFront(const Face *f, float half, Color door, int seed, bool shop) {
    Color paint = shade(door, .8f);
    plate(f, 0, 0, .12f, half, .62f, ROCKWARM);
    for (int s = -1; s <= 1; s += 2) {
        quoins(f, s * half, -s, .62f, 2.6f, 0xc9a088);
        plate(f, s * half * .34f, 2.35f, .07f, .07f, .95f, TIMBER);
    }
    plate(f, 0, 2.3f, .086f, half, .14f, TIMBER);
    plate(f, 0, 3.16f, .16f, half + .1f, .16f, TIMBER);
    float at = -half * .42f;
    doorway(f, at, .5f, 1.35f, 0xb98a72, door, BRASSWORK);
    wallLantern(f, at + .95f, 1.9f, LAMPGOLD);
    float u = half * .5f, w = shop ? .72f : .46f;
    window(f, u, .95f, w, .78f, false, &hearth);
    if (!shop) {
        shutterPair(f, u, .95f, w, .9f, paint);
        flowerBox(f, u, .78f, .55f, seed);
    }
    hangingSign(f, at - .9f, 2.75f, (seed * 2 + 1) % SIGN_TRADES);
}
static void rockHouse(const CryptWall *w, Color door, int seed) {
    float face = w->z > -5 ? -1 : 1, h = 3.3f, side = fabsf(w->x) > 12 ? -copysignf(1, w->x) : 0;
    Color wall = shade(PLASTER, .92f + .06f * (seed % 2));
    box3(w->x, -.1f, w->z, w->wide, h + .1f, w->deep, wall);
    // Eleven courses of clay tile, and a ridge that has settled in the middle.
    float ex = w->wide + .34f, ez = w->deep + .4f, rise = 2.1f;
    enum { COURSES = 6 };
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < COURSES; k++) {
            float a = 1 - k / (float)COURSES, b = a - 1.f / COURSES, y = h - .08f + rise * k / COURSES, y2 = h - .08f + rise * (k + 1) / COURSES;
            int n = (int)(ex * 2 / .8f);
            for (int i = 0; i < n; i++) {
                float x0 = w->x - ex + 2 * ex * i / n, x1 = w->x - ex + 2 * ex * (i + 1) / n;
                quad((V){x0, y + .07f, w->z + s * ez * a}, (V){x1, y + .07f, w->z + s * ez * a}, (V){x1, y2 + .02f, w->z + s * ez * b}, (V){x0, y2 + .02f, w->z + s * ez * b},
                     shade(CLAYTILE, (s > 0 ? 1.04f : .84f) + .16f * (rough(seed * 31 + i * 7 + k * 13 + s) - .5f)));
            }
            quad((V){w->x - ex, y, w->z + s * ez * a}, (V){w->x + ex, y, w->z + s * ez * a}, (V){w->x + ex, y + .07f, w->z + s * ez * a}, (V){w->x - ex, y + .07f, w->z + s * ez * a}, shade(CLAYTILE, .62f));
        }
    limb((V){w->x - ex, h + rise - .02f, w->z}, (V){w->x + ex, h + rise - .02f, w->z}, .13f, .13f, 5, shade(CLAYTILE, .74f));
    for (int s = -1; s <= 1; s += 2) {
        tri((V){w->x + s * w->wide, h, w->z - w->deep}, (V){w->x + s * w->wide, h, w->z + w->deep}, (V){w->x + s * w->wide, h + rise - .2f, w->z}, shade(wall, s > 0 ? .94f : .84f));
        for (int e = -1; e <= 1; e += 2)
            limb((V){w->x + s * ex, h - .1f, w->z + e * ez}, (V){w->x + s * ex, h + rise + .02f, w->z}, .09f, .09f, 4, TIMBER);
        Face end = {w->x + s * w->wide, w->z, s, 0};
        lancet(&end, 0, h + .3f, .05f, .24f, .3f, false, TIMBER);
        int first = nv;
        lancet(&end, 0, h + .36f, .08f, .17f, .26f, false, 0xffcf74);
        aglow(first);
    }
    // A stovepipe with a hat on, because even here somebody's grandmother feels the cold.
    float cx = w->x + .5f * w->wide * (seed % 2 ? 1 : -1), cz = w->z - face * w->deep * .4f;
    limb((V){cx, h + .6f, cz}, (V){cx, h + 2.9f, cz}, .2f, .17f, 7, BLACKIRON);
    taper(cx, h + 2.95f, cz, .34f, .04f, .22f, 7, BRASSWORK);
    Face front = {w->x, w->z + face * w->deep, 0, (int)face}, square = {w->x + side * w->wide, w->z, (int)side, 0};
    if (side) {
        houseFront(&square, w->deep, door, seed, false);
        plate(&front, 0, 0, .1f, w->wide, .62f, ROCKWARM);
        window(&front, 0, 1.1f, .5f, .7f, false, &hearth);
        flowerBox(&front, 0, .92f, .6f, seed + 4);
    } else {
        houseFront(&front, w->wide, door, seed, seed == 1);
        for (int s = -1; s <= 1; s += 2) {
            Face end = {w->x + s * w->wide, w->z, s, 0};
            plate(&end, 0, 0, .1f, w->deep, .62f, ROCKWARM);
            window(&end, 0, 1.1f, .42f, .7f, false, &hearth);
        }
    }
}
// Upstairs, most of the town simply carries on into the mountain.
static void cliffHome(const Face *f, float u, float y, float half, Color door, int seed) {
    float d = .95f;
    Face out = {f->x + f->nx * d, f->z + f->nz * d, f->nx, f->nz};
    slab(f, u, y - .2f, .3f, half, 2.7f, .66f, shade(PLASTER, .82f + .08f * (seed % 3)));
    slab(f, u, y - .5f, .55f, half + .2f, .3f, 1, ROCKDEEP);
    slab(f, u, y + 2.44f, .5f, half + .16f, .16f, .7f, TIMBER);
    for (int k = 0; k < 3; k++) { // A strip of roof, to keep the drips off
        V a = upon(&out, u - half - .24f, y + 2.6f + .24f * (2 - k), .1f + .24f * k), b = upon(&out, u + half + .24f, y + 2.6f + .24f * (2 - k), .1f + .24f * k);
        V p = upon(&out, u + half + .24f, y + 2.6f + .24f * (3 - k), -.18f + .24f * k), q = upon(&out, u - half - .24f, y + 2.6f + .24f * (3 - k), -.18f + .24f * k);
        quad(a, b, p, q, shade(CLAYTILE, .8f + .1f * ((k + seed) % 3)));
    }
    float at = seed % 2 ? half * .46f : -half * .46f;
    lancet(&out, at, y, .05f, .5f, 1.35f, false, 0xb98a72);
    lancet(&out, at, y, .08f, .38f, 1.35f, false, door);
    window(&out, -at, y + .55f, .4f, .62f, false, &hearth);
    if (seed % 3)
        shutterPair(&out, -at, y + .55f, .4f, .7f, shade(door, .82f));
    balustrade(&out, u, y - .2f, .62f, half + .1f, TIMBER);
    for (int s = -1; s <= 1; s += 2)
        limb(upon(f, u + s * half * .8f, y - 1.6f, .3f), upon(f, u + s * half * .9f, y - .45f, 1.4f), .1f, .1f, 4, TIMBER);
    flowerBox(&out, -at, y + .36f, .5f, seed);
}
static void cliffStreet(float w, float d) {
    static const Color paint[] = {0xc4574a, 0x3f7f86, 0xe0a63a, 0x7f8f4a, 0x8a5a86};
    Face east = inside(EAST_WALL, w, d), west = inside(WEST_WALL, w, d);
    for (int k = 0; k < 2; k++) {
        const Face *f = k ? &west : &east;
        for (int i = 0; i < 3; i++) {
            float z = (k ? -13 : -12.4f) + 7.4f * i, y = 3.7f + .7f * ((i + k) % 2);
            Face here = {f->x, z, f->nx, 0};
            cliffHome(&here, 0, y, 1.7f, paint[(i * 2 + k) % COUNT(paint)], i + 3 * k);
            if (i < 2) { // A plank walk to next door, with a rope to hold
                float next = 3.7f + .7f * ((i + 1 + k) % 2), x = f->x + f->nx * 1.36f;
                for (int n = 0; n < 8; n++) {
                    float t = (n + .5f) / 8, Z = z + 1.95f + 3.5f * t, Y = y - .28f + (next - y) * t - .3f * sinf(PI * t);
                    box3(x, Y, Z, .3f, .06f, .18f, n % 2 ? PLANK : TIMBER);
                }
                for (int s = -1; s <= 1; s += 2)
                    for (int n = 0; n < 4; n++) {
                        float t0 = n / 4.f, t1 = (n + 1) / 4.f;
                        limb((V){x + .3f * s, y + .55f + (next - y) * t0 - .3f * sinf(PI * t0), z + 1.95f + 3.5f * t0}, (V){x + .3f * s, y + .55f + (next - y) * t1 - .3f * sinf(PI * t1), z + 1.95f + 3.5f * t1}, .025f, .025f, 3, LINEN);
                    }
            }
        }
        // The stairs. Everybody's knees are excellent.
        float x = f->x + f->nx * .72f, z = 4.4f;
        for (int n = 0; n < 9; n++)
            box3(x, .02f + .38f * n, z + 3.3f - .38f * n, .34f, .12f, .24f, n % 2 ? PLANK : TIMBER);
        limb((V){x + .3f * f->nx, .8f, z + 3.5f}, (V){x + .3f * f->nx, 4.3f, z}, .04f, .04f, 4, TIMBER);
    }
}
static void doorFrame(float x, float z, Color c) {
    for (int s = -1; s <= 1; s += 2)
        box3(x + 1.5f * s, 0, z, .3f, 3.4f, .4f, c);
    box3(x, 3.3f, z, 1.9f, .4f, .46f, shade(c, 1.15f));
}
void emberTown(void) {
    float w = places[EMBERFALL].width, d = places[EMBERFALL].depth;
    box3(0, -.4f, 0, w, .37f, d, ROCKDEEP);
    flagstones(w, d, 1.9f, FLAG, 5, 99, 99);
    cavern(EMBERFALL, w, d, 9.4f, ROCKWARM, ROCK, 3);
    static const Color doors[] = {0x3f7f86, 0xc4574a, 0xe0a63a};
    for (int i = 0; i < 3; i++)
        rockHouse(emberWalls + i, doors[i], i);
    cliffStreet(w, d);
    for (int i = FIRST_VISIT; i < EMBER_END; i++)
        callFront(i);
    // The forge has the whole north wall and a chimney that goes up through the roof.
    const CryptWall *f = emberWalls + 3;
    box3(f->x, 0, f->z, f->wide, 1.1f, f->deep, ROCKDEEP);
    for (int s = -1; s <= 1; s += 2)
        box3(f->x + s * 2.6f, 1.1f, f->z, .8f, 1.9f, f->deep, ROCK);
    box3(f->x, 1.1f, f->z + 1.2f, 1.9f, 1.9f, .8f, 0x2b2030);
    box3(f->x, 3, f->z, f->wide + .2f, .5f, f->deep + .2f, 0x8d6a62);
    taper(f->x, 3.5f, f->z, 2.7f, 1.5f, 2, 8, ROCK);
    taper(f->x, 5.5f, f->z, 1.5f, 1.25f, 5.4f, 8, ROCKWARM);
    for (int k = 0; k < 3; k++)
        taper(f->x, 5.7f + 1.6f * k, f->z, 1.6f - .06f * k, 1.6f - .06f * k, .16f, 8, BLACKIRON);
    Face hearthWall = {f->x, f->z - f->deep, 0, -1};
    for (int i = 0; i < 3; i++) { // Big dressed stones, with the arch they were cut for
        plate(&hearthWall, 0, 3.02f + .16f * i, .1f + .08f * i, 3.4f + .1f * i, .15f, shade(0x8d6a62, .9f + .1f * i));
        for (int s = -1; s <= 1; s += 2)
            plate(&hearthWall, s * 2.6f, .1f + 1 * i, .1f, .84f - .08f * (i % 2), .94f, shade(ROCKWARM, .94f + .1f * (i % 2)));
    }
    archBand(&hearthWall, 0, 1.9f, .12f, 1.7f, .32f, false, 0xb98a72);
    for (int i = 0; i < 9; i++) // Tongs, rakes and one ladle, on the mantel
        if (i != 4)
            limb(upon(&hearthWall, -2.9f + .72f * i, 3.5f, .36f), upon(&hearthWall, -2.9f + .72f * i + .06f * (i % 3 - 1), 3.5f + .5f + .2f * (i % 3), .3f), .03f, i % 2 ? .1f : .05f, 5, i % 3 ? BLACKIRON : BRASSWORK);
    for (int k = 0; k < 8; k++) { // Rivets round the hood
        float a = k * PI / 4 + .39f;
        limb((V){f->x + 2.4f * sinf(a), 3.9f, f->z + 2.4f * cosf(a)}, (V){f->x + 2.62f * sinf(a), 3.92f, f->z + 2.62f * cosf(a)}, .1f, .07f, 5, BRASSWORK);
    }
    for (int i = 4; i < 6; i++) {
        box3(emberWalls[i].x, 0, emberWalls[i].z, .46f, 4.6f, .46f, ROCKWARM);
        box3(emberWalls[i].x, 0, emberWalls[i].z, .54f, .3f, .54f, ROCKDEEP);
        box3(emberWalls[i].x, 4.4f, emberWalls[i].z, .62f, .3f, .62f, BRASSWORK);
    }
    // Anvil, trough and a rack where every hammer has its own nail.
    box3(-1.1f, 0, 7.6f, .34f, .55f, .28f, TIMBER);
    box3(-1.1f, .55f, 7.6f, .2f, .2f, .16f, BLACKIRON);
    box3(-1.1f, .75f, 7.6f, .5f, .2f, .22f, 0x6d6a80);
    limb((V){-1.55f, .86f, 7.6f}, (V){-2, .9f, 7.6f}, .1f, .02f, 6, 0x6d6a80);
    // The workbench, with a hinge on it.
    box3(-5.9f, .7f, 9.8f, .8f, .1f, .4f, PLANK);
    for (int s = -1; s <= 1; s += 2)
        box3(-5.9f + .66f * s, 0, 9.8f, .08f, .7f, .32f, TIMBER);
    box3(-5.7f, .8f, 9.72f, .2f, .05f, .1f, BRASSWORK);
    // Bellows as tall as a pony.
    for (int s = -1; s <= 1; s += 2)
        box3(6.6f + .9f * s, 0, 11.8f, .12f, 2, .7f, TIMBER);
    box3(6.6f, 0, 11.8f, 1.2f, .2f, .9f, ROCKDEEP);
    limb((V){5.5f, .8f, 12.2f}, (V){3.2f, .9f, 13}, .22f, .16f, 7, BRASSWORK);
    // Pipes from the forge to the lift, and one kettle that somebody plumbed in.
    limb((V){3, 4.4f, 15.9f}, (V){12.8f, 4.4f, 16.4f}, .16f, .16f, 7, BRASSWORK);
    limb((V){12.8f, 4.5f, 16.4f}, (V){12.8f, 3, 16.4f}, .16f, .16f, 7, BRASSWORK);
    for (int i = 0; i < 5; i++)
        limb((V){4.2f + 2 * i, 4.4f, 15.96f + .06f * i}, (V){4.35f + 2 * i, 4.4f, 15.96f + .06f * i}, .22f, .22f, 7, 0x9a6a35);
    // Six hooks. Five little stools under them.
    box3(-6.8f, 0, 17.4f, 2.2f, 3, .5f, ROCKDEEP);
    box3(-6.8f, 2.1f, 16.86f, 2, .2f, .06f, TIMBER);
    static const Color cloth[] = {0x4f8fa8, 0xc9d7e8, 0x8fe0d0, 0xffd06a, 0xe07a4a};
    for (int i = 0; i < 6; i++) {
        float x = -8.4f + .64f * i;
        limb((V){x, 2.14f, 16.8f}, (V){x, 2.1f, 16.62f}, .035f, .03f, 5, BRASSWORK);
        if (i == 5)
            continue;
        taper(x, 0, 16.2f + .1f * (i % 2), .22f, .2f, .06f, 7, TIMBER);
        taper(x, .06f, 16.2f + .1f * (i % 2), .07f, .07f, .32f, 5, TIMBER);
        taper(x, .38f, 16.2f + .1f * (i % 2), .23f, .23f, .09f, 8, cloth[i]);
        box3(x, 2.4f, 16.84f, .14f, .2f, .03f, cloth[i]);
    }
    // The spring, ringed with stones worn smooth by feet.
    for (int i = 0; i < 22; i++) {
        float a = i * 2 * PI / 22;
        boulder(SPRING_X + SPRING_R * sinf(a), 0, SPRING_Z + SPRING_R * cosf(a), .46f, .46f + .1f * rough(i), i % 3 ? FLAG : ROCKWARM, i);
    }
    taper(SPRING_X, .02f, SPRING_Z, SPRING_R - .2f, SPRING_R - .2f, .1f, 22, 0x2f6f80);
    box3(-7.9f, .9f, 3.8f, .5f, .34f, .04f, PLANK);
    box3(-7.9f, 0, 3.8f, .05f, 1, .05f, TIMBER);
    box3(-7.9f, 1.05f, 3.75f, .36f, .05f, .02f, LINEN);
    // The lift, and its cage of brass.
    doorFrame(13.4f, 16.9f, BLACKIRON);
    box3(13.4f, 0, 16.6f, 1.4f, .16f, .9f, BRASSWORK);
    for (int i = -2; i <= 2; i++)
        limb((V){13.4f + .6f * i, .1f, 17.3f}, (V){13.4f + .6f * i, 3.2f, 17.3f}, .05f, .05f, 5, BRASSWORK);
    // Nub's sign. It took all afternoon.
    for (int s = -1; s <= 1; s += 2)
        limb((V){-16.2f, 0, 13.4f + 2.1f * s}, (V){-16.2f, 3, 13.4f + 2 * s}, .16f, .14f, 6, TIMBER);
    box3(-16.3f, 2.8f, 13.4f, .1f, .24f, 2.3f, TIMBER);
    box3(-16.5f, 0, 13.4f, .1f, 2.9f, 1.8f, 0x1c1424);
    box3(-15.98f, 1.4f, 15.9f, .06f, 1.1f, .62f, 0xc4473a);
    for (int i = 0; i < 3; i++)
        box3(-15.9f, 2.2f - .26f * i, 15.9f, .02f, .07f, .46f - .08f * i, LINEN);
    limb((V){-15.88f, 1.5f, 15.6f}, (V){-15.88f, 1.66f, 16.2f}, .035f, .035f, 5, LINEN);
    box3(-15.98f, 0, 15.9f, .06f, 1.4f, .06f, TIMBER);
    for (int i = 0; i < 6; i++) {
        static const Point at[6] = {{-6.4f, -13.4f}, {6, -13.4f}, {-6.2f, -5.4f}, {6.2f, -5.4f}, {9.2f, 8.4f}, {-12.4f, 8}};
        lampPost(at[i].x, at[i].z, 2.7f);
    }
    // Tie the wash to the gables, above a walking camera. The old
    // low line hung a towel through the lens beside the hot stone.
    V left = {-7.8f, 4.9f, -10}, right = {7.4f, 4.9f, -10.4f};
    limb(left, right, .02f, .02f, 3, LINEN);
    for (int i = 0; i < 9; i++) {
        float x = -6.4f + 1.55f * i;
        float slope = (right.z - left.z) / (right.x - left.x);
        float z = left.z + (x - left.x) * slope, hem = left.y - .8f - .1f * (i % 3);
        quad((V){x - .3f, left.y - .01f, z - .3f * slope}, (V){x + .3f, left.y - .01f, z + .3f * slope},
             (V){x + .27f, hem, z + .04f + .27f * slope}, (V){x - .27f, hem, z + .04f - .27f * slope},
             i % 4 == 0 ? 0xc4574a : i % 4 == 1 ? LINEN : i % 4 == 2 ? 0x4f8fa8 : 0xe0a63a);
    }
    skyDoor(EMBER_OUT, false);
}
void steam(float x, float y, float z, float t, float r) {
#if defined(DF_IOS_PORT)
    dfFXSteam(x, y, z, r, t);
#else
    for (int j = 0; j < 4; j++) {
        float k = fmodf(t * .6f + j, 4), a = sinf(PI * k / 4);
        taper(x + .2f * sinf(t + j) + .06f * k, y + k * .6f, z + .1f * cosf(t + j * 2), r * (.4f + .2f * k) * a, r * (.5f + .2f * k) * a, .4f * r * (a + .1f), 6, 0xd9c8c4);
    }
#endif
}
static void flame(float x, float y, float z, float size, float t, int seed) {
    int first = nv;
    for (int i = 0; i < 5; i++) {
        float a = i * 2.5f + seed, r = i ? .34f * size : 0, h = size * (1.1f - .14f * i + .16f * sinf(t * 7 + i * 2));
        taper(x + r * sinf(a), y, z + r * cosf(a) * .7f, .26f * size, 0, h, 6, i % 3 == 0 ? 0xffe08a : i % 3 == 1 ? FORGEGLOW : 0xff6a34);
    }
    aglow(first);
}
static V middle(V a, V b) {
    return (V){(a.x + b.x) / 2, (a.y + b.y) / 2, (a.z + b.z) / 2};
}
void emberScene(const Game *g) {
    float t = g->poseTime * DT;
    const Save *p = &g->p;
    bool lit = p->ember & LIT_FORGE, calm = p->ember & PULLED_SPLINTER;
    if (inView(0, 13, 4)) {
        // Until it's mended it only glows and sulks.
        if (lit)
            flame(0, 1.1f, 13.6f, 1.2f + (calm ? .1f : .25f * fabsf(sinf(t * 1.3f))), t, 1);
        int first = nv;
        for (int i = 0; i < 12; i++)
            taper(-1.5f + .27f * i, 1.1f, 13.1f + .4f * rough(i), .15f, .07f, .16f, 5, lit ? (i % 2 ? FORGEGLOW : 0xffc25b) : i % 3 ? 0x6a3230 : 0xa04a34);
        aglow(first);
        if (lit)
            glowPool(EMBERFALL, 0, 10.8f, 5, 150, 0xff9a4a);
    }
    if (inView(6.6f, 11.8f, 2)) { // Breathing in time with something
        float puff = lit ? .5f + .5f * sinf(t * 1.2f) : g->page == FORGE_HEAT ? g->heat.blow / 24.f : .1f;
        for (int i = 0; i < 5; i++)
            box3(6.6f, .3f + (.16f + .14f * puff) * i, 11.8f, .74f - .04f * (i % 2), .12f + .1f * puff, .58f, i % 2 ? 0x8a4a36 : 0xb0623f);
        box3(6.6f, .3f + (.16f + .14f * puff) * 5, 11.8f, .8f, .1f, .64f, PLANK);
        limb((V){6.6f, .5f + (.16f + .14f * puff) * 5, 11.8f}, (V){5.5f, 1.1f + .8f * puff, 10.9f}, .06f, .06f, 6, TIMBER);
    }
    if ((p->palace & DAWN_PLATE) && inView(-8.23f, 2.60f, 2)) {
        // On the existing stone ring, out of the footpath.
        box3(-8.23f, .18f, 2.60f, .12f, .55f, .12f, TIMBER);
        box3(-8.23f, .73f, 2.60f, .39f, .08f, .39f, PLANK);
        winterParcel(p, -8.23f, .81f, 2.60f, 1.7f);
        if (p->palace & STREET_FIRES) {
            box3(-8.31f, 1.18f, 2.53f, .081f, .044f, .167f, 0x73cfd1);
            box3(-8.31f, .94f, 2.355f, .081f, .26f, .045f, 0x73cfd1);
            box3(-8.31f, 1.04f, 2.35f, .085f, .037f, .05f, LINEN);
            box3(-8.37f, .92f, 2.34f, .13f, .079f, .061f, 0x73cfd1);
            box3(-8.50f, .92f, 2.34f, .031f, .079f, .061f, LINEN);
        }
    }
    if (inView(SPRING_X, SPRING_Z, 4)) {
        for (int i = 0; i < 26; i++) {
            float a = i * 2.4f, r = .56f * sqrtf(i) + .05f, x = SPRING_X + r * sinf(a), z = SPRING_Z + r * cosf(a), k = .2f + .1f * sinf(t * 2 + i);
            quad((V){x - k, .14f, z}, (V){x, .145f, z - .06f}, (V){x + k, .14f, z}, (V){x, .145f, z + .06f}, i % 3 ? 0x8fdcdc : 0xc9f2ea);
        }
        for (int i = 0; i < 3 && g->page != ANGLING; i++) // Somebody's trying to see their float
            steam(SPRING_X - 1.4f + 1.5f * i, .2f, SPRING_Z + .6f * (i - 1), t + i * 1.3f, .7f);
        glowPool(EMBERFALL, SPRING_X + 2.9f, SPRING_Z, 3, 90, 0x7fd8e0);
    }
    if (lit) { // Steam in the pipes, and a lamp over the lift
        steam(9.4f, 4.6f, 16.2f, t, .5f);
        int first = nv;
        taper(13.4f, 3.75f, 16.7f, .2f, .14f, .3f, 7, calm ? 0x9ff0c0 : LAMPGOLD);
        aglow(first);
        glowPool(EMBERFALL, 13.2f, 14.6f, 2.6f, 120, LAMPGOLD);
    }
    static const Point lamps[6] = {{-6.1f, -13.4f}, {6.3f, -13.4f}, {-5.9f, -5.4f}, {6.5f, -5.4f}, {9.5f, 8.4f}, {-12.1f, 8}};
    for (int i = 0; i < 6; i++)
        if (inView(lamps[i].x, lamps[i].z, 3))
            lampPool(EMBERFALL, lamps[i].x, lamps[i].z, 2.8f, 110);
    int first = nv;
    for (int i = 0; lit && i < 14; i++) { // Sparks off the hearth
        float u = fmodf(t * .31f + rough(i), 1), x = 1.6f * sinf(i * 2.4f + t * .5f), z = 12.2f - 1.4f * u;
        taper(x, 1.3f + 3.4f * u, z, .035f * (1 - u), 0, .07f, 4, i % 2 ? FORGEGLOW : 0xffe08a);
    }
    aglow(first);
    figure(g, (Guest){4, 2, 3, 5, 3, SMITH_APRON}, (V){sites[ONDRA].x, 0, sites[ONDRA].z}, PI, 5, 21);
    figure(g, (Guest){2, 4, 5, 3, 0, 0}, (V){sites[NUB].x, 0, sites[NUB].z}, 2.2f, 5, 23);
    if (inView(sites[NUB].x + .5f, sites[NUB].z, 1)) { // Never put down, except to eat
        first = nv;
        taper(sites[NUB].x + .5f, .16f, sites[NUB].z - .2f, .12f, .14f, .26f, 7, LAMPGOLD);
        aglow(first);
        taper(sites[NUB].x + .5f, 0, sites[NUB].z - .2f, .16f, .14f, .16f, 7, BLACKIRON);
        taper(sites[NUB].x + .5f, .42f, sites[NUB].z - .2f, .17f, .03f, .14f, 7, BLACKIRON);
    }
}

// The way in, from the snow. Bare wet rock, a round door and one lamp.
void emberGate(void) {
    float x = 41.8f, z = 24, y = countryGround(SPINE, 39, z);
    for (int i = 0; i < 9; i++) {
        float a = PI * i / 8, s = 3.1f * cosf(a), h = 4.1f * sinf(a);
        boulder(x + .3f * rough(i), y + h - .8f, z + s, 1.25f, 1.9f, i % 2 ? 0x5b4a5c : 0x6d5562, i);
    }
    for (int i = 0; i < 5; i++)
        boulder(x + 1.5f, y - .5f + 1.1f * i, z + 1.6f * sinf(i * 2.4f), 2.6f - .3f * i, 2.2f, 0x55465a, i + 20);
    box3(x - .2f, y - .3f, z, .5f, 3.1f, 1.7f, 0x2a1c26);
    for (int s = -1; s <= 1; s += 2)
        box3(x - .75f, y - .3f, z + 1.5f * s, .2f, 3, .22f, TIMBER);
    box3(x - .75f, y + 2.6f, z, .26f, .3f, 1.9f, TIMBER);
    box3(x - 1, y + 2.64f, z, .05f, .2f, .5f, BRASSWORK);
    for (int i = 0; i < 6; i++) // Steps that somebody sweeps
        box3(x - 1.4f - .5f * i, y - .28f + .02f * (5 - i), z, .26f, .24f, 1.4f + .06f * i, i % 2 ? FLAG : 0x746069);
    for (int s = -1; s <= 1; s += 2) // Wet stones all the way down, and no snow on any of them
        for (int i = 0; i < 5; i++) {
            float u = x - 1.6f - 1.05f * i, v = z + s * (2.3f + .26f * i);
            boulder(u, countryGround(SPINE, u, v) - .1f, v, .5f - .04f * i, .7f - .08f * i, i % 2 ? 0x6d5562 : 0x5b4a5c, 40 + i + 7 * s);
        }
    limb((V){x - 3, y - .3f, z + 2.6f}, (V){x - 3, y + 1.5f, z + 2.6f}, .06f, .05f, 5, TIMBER);
    box3(x - 3.04f, y + .9f, z + 2.6f, .04f, .5f, .6f, PLANK);
    for (int i = 0; i < 2; i++)
        box3(x - 3.1f, y + 1.18f - .16f * i, z + 2.6f, .01f, .06f, .44f - .12f * i, ROCKDEEP);
}
void emberGateGlow(const Game *g) {
    if (!inView(40, 24, 5) || dist(g->p.x - 40, g->p.z - 24) > 54)
        return;
    float t = g->poseTime * DT, x = 41.8f, z = 24, y = countryGround(SPINE, 39, z);
    int first = nv;
    box3(x - .72f, y - .1f, z, .02f, 2.6f, 1.24f, FORGEGLOW);
    box3(x - .75f, y - .1f, z, .02f, 1.7f + .1f * sinf(t * 2), .8f, 0xffc97a);
    aglow(first);
    glowPool(SPINE, x - 2.6f, z, 2.8f, 150, FORGEGLOW);
    for (int j = 0; j < 4; j++) {
        float k = fmodf(t * .6f + j, 4), a = sinf(PI * k / 4);
        taper(x - .9f - .3f * k, y + 2.5f + .7f * k, z + .3f * sinf(t + j), (.3f + .2f * k) * a, (.4f + .2f * k) * a, .4f * a + .02f, 6, 0xe6ddd8);
    }
}

// A low roof of hanging lamps turns blue as you approach Shale's
// sky glass. Nothing on the floor between the carts and the bridge.
static void pitLamp(float x, float z, float y, bool blue) {
    box3(x, y + .75f, z, .033f, 5.84f - y - .75f, .034f, 0x342d42);
    taper(x, y, z, .188f, .298f, .153f, 6, BLACKIRON);
    int first = nv;
    taper(x, y + .148f, z, .225f, .257f, .436f, 6, blue ? 0x8ce6ef : 0xffd57e);
    aglow(first);
    taper(x, y + .574f, z, .356f, .131f, .219f, 6, 0xb4804c);
    for (int s = -1; s <= 1; s += 2)
        limb((V){x + s * .178f, y + .064f, z - .147f}, (V){x + s * .174f, y + .607f, z - .186f},
             .027f, .026f, 4, BLACKIRON);
}
static void pitBraces(float z, int side, int row) {
    float x = side * 12.3f;
    for (int i = 0; i < 3; i++)
        box3(x, .43f + 2.02f * i, z, .282f, .23f, .283f, 0xa87256);
    float u = side * (row == 3 ? 5.358f : 8.34f);
    limb((V){x, 4.847f, z}, (V){u, 5.875f, z}, .089f, .134f, 5, 0xa07458);
    pitLamp(u, z, 3.84f - .419f * (row % 2), row < 2 && side < 0);
    if (row == 3) {
        box3(u, 5.58f, z, .31f, .614f, .303f, 0x9a694b);
        box3(u, 5.56f, z, .234f, .26f, .32f, BRASSWORK);
    }
}
// Shale's mine. The north wall is not a wall.
void listeningMine(void) {
    float w = places[LISTENING_MINE].width, d = places[LISTENING_MINE].depth;
    float a = GAP_Z - GAP_HALF, b = GAP_Z + GAP_HALF;
    // Two floors and a gap that goes a long way down.
    box3(0, -7, (-d + a) * .5f, w, 6.96f, (a + d) * .5f, ROCKDEEP);
    box3(0, -7, (d + b) * .5f, w, 6.96f, (d - b) * .5f, ROCKDEEP);
    int n = (int)(w * 2 / 2.1f);
    for (int half = 0; half < 2; half++) {
        float z0 = half ? b : -d, z1 = half ? d : a;
        int m = (int)((z1 - z0) / 2);
        for (int j = 0; j < m; j++)
            for (int i = 0; i < n; i++) {
                float x0 = -w + 2 * w * i / n, x1 = -w + 2 * w * (i + 1) / n, u = z0 + (z1 - z0) * j / m, v = z0 + (z1 - z0) * (j + 1) / m;
                quad((V){x0, 0, u}, (V){x1, 0, u}, (V){x1, 0, v}, (V){x0, 0, v}, shade(half ? 0x6d5a66 : 0x64586a, .84f + .24f * rough(i * 5 + j * 37 + half * 90)));
            }
    }
    box3(0, -7.2f, GAP_Z, w, .2f, GAP_HALF, 0x1c1628);
    cavern(LISTENING_MINE, w, d, 6.6f, 0x55485f, 0x41374e, 9);
    for (int i = 0; i < mineWallCount - 1; i++) {
        const CryptWall *r = mineWalls + i;
        if (i < 2)
            for (int k = -1; k <= 1; k++)
                boulder(r->x + 1.4f * k, 0, r->z, 1.1f, 2.3f + .7f * rough(i * 3 + k + 4), ROCK, i * 9 + k);
        else {
            taper(r->x, -.1f, r->z, .8f, .46f, 2.6f, 8, 0x6d5a72);
            taper(r->x, 2.5f, r->z, .46f, 1.1f, 4.4f, 8, 0x5f4e66);
        }
    }
    const CryptWall *c = mineWalls + mineWallCount - 1; // Lunch and lamp oil
    for (int i = 0; i < 3; i++) {
        box3(c->x - .8f + 1.1f * i * (i < 2), i < 2 ? 0 : 1, c->z, .52f, 1, .8f, i % 2 ? TIMBER : PLANK);
        box3(c->x - .8f + 1.1f * i * (i < 2), i < 2 ? .42f : 1.42f, c->z + .82f, .54f, .1f, .02f, BLACKIRON);
    }
    // Pit props, in pairs.
    for (int i = 0; i < 4; i++) {
        float z = -13.4f + 5 * i + (i > 1 ? 4.4f : 0);
        for (int s = -1; s <= 1; s += 2) {
            pitBraces(z,s,i);
            box3(12.3f * s, 0, z, .24f, 6, .24f, TIMBER);
            limb((V){12.2f * s, 4.2f, z}, (V){10.4f * s, 5.8f, z}, .14f, .12f, 5, TIMBER);
        }
        box3(0, 5.8f, z, 12.6f, .3f, .24f, TIMBER);
    }
    // The wheel the rope goes over, high above the gap.
    for (int s = -1; s <= 1; s += 2)
        limb((V){3.4f * s, 0, -7.2f}, (V){.2f * s + 1.6f, 5.2f, -6.4f}, .16f, .13f, 6, TIMBER);
    // Sky glass in the seam, growing in the dark.
    for (int i = 0; i < 11; i++)
        boulder(-12.4f + .5f * rough(i), .1f + .24f * i, -11.4f + .46f * i, .5f, .7f, 0x64708a, i);
    // Shale's corner. A crate, a cushion worn flat, and thirty-one notebooks.
    box3(-5.6f, 0, 4.9f, .5f, .42f, .46f, PLANK);
    box3(-5.6f, .42f, 4.9f, .46f, .1f, .42f, 0x7a4a68);
    for (int i = 0; i < 16; i++)
        box3(-7.5f + .3f * (i % 4), .1f * (i / 4), 5.4f, .13f, .09f, .19f, i % 3 == 0 ? 0x4f8fa8 : i % 3 == 1 ? 0xb5573f : 0xe0a63a);
    // A nail with two cups on it.
    box3(-12.5f, 1.2f, 5.6f, .06f, .5f, .7f, TIMBER);
    for (int s = -1; s <= 1; s += 2)
        limb((V){-12.36f, 1.5f, 5.6f + .3f * s}, (V){-12.08f, 1.5f, 5.6f + .3f * s}, .1f, .14f, 8, s > 0 ? 0xd9dde4 : 0x9aa0ae);
    // LIGHT DRILL No. 1. Eleven teeth and a gap.
    float x = 9.6f, z = 5.4f;
    for (int s = -1; s <= 1; s += 2) {
        box3(x + 1.5f * s, 0, z, .34f, .9f, 2.4f, BLACKIRON);
        for (int i = -2; i <= 2; i++)
            limb((V){x + 1.5f * s - .4f, .42f, z + .95f * i}, (V){x + 1.5f * s + .4f, .42f, z + .95f * i}, .4f, .4f, 8, 0x5f5a6e);
    }
    box3(x, .7f, z - .2f, 1.3f, 1.5f, 2, 0x7a6a72);
    box3(x, 2.2f, z - 1, 1.1f, .9f, .9f, 0x8d7a7a);
    taper(x - .5f, 3, z - 1, .2f, .26f, 1.1f, 8, BLACKIRON);
    limb((V){x, 1.5f, z + 1.7f}, (V){x, 1.5f, z + 2.7f}, 1, .84f, 12, BRASSWORK);
    limb((V){x, 1.5f, z + 2.7f}, (V){x, 1.5f, z + 3.5f}, .84f, .14f, 12, 0xb5793a);
    for (int i = 1; i < 12; i++) {
        float q = i * PI / 6;
        limb((V){x + .84f * sinf(q), 1.5f + .84f * cosf(q), z + 2.6f}, (V){x + .98f * sinf(q), 1.5f + .98f * cosf(q), z + 3.1f}, .13f, .02f, 5, 0xffe3a3);
    }
    box3(x - 1.34f, 1.3f, z - .4f, .04f, .5f, .5f, BRASSWORK);
    for (int i = 0; i < 3; i++)
        box3(x - 1.4f, 1.62f - .13f * i, z - .4f, .01f, .04f, .4f - .08f * i, 0x5b3a2a);
    limb((V){x - 1.2f, 2.3f, z - 1.6f}, (V){x - 1.7f, 2.6f, z - 1.8f}, .08f, .34f, 9, BRASSWORK);
    lampPost(4.4f, 9.6f, 2.5f);
    lampPost(-9.4f, 1.8f, 2.5f);
    skyDoor(MINE_UP, false);
}
static float breath(const Game *g, float t) {
    if (g->page == SLOW_PULL)
        return 1 - g->pull.out;
    return .5f + .5f * sinf(t * (g->p.ember & PULLED_SPLINTER ? .9f : 1.5f));
}
static void cart(float x, float y, float z, int load, float t) {
    box3(x, y + .3f, z, .6f, .5f, .5f, 0x7a6a72);
    box3(x, y + .78f, z, .68f, .1f, .58f, BLACKIRON);
    for (int s = -1; s <= 1; s += 2)
        limb((V){x + .4f * s, y + .2f, z - .5f}, (V){x + .4f * s, y + .2f, z + .5f}, .2f, .2f, 8, BLACKIRON);
    for (int i = 0; i < load; i++)
        boulder(x - .32f + .32f * (i % 3), y + .84f + .2f * (i / 3), z + .14f * (i % 2 ? 1 : -1), .2f, .3f, FLAG, i);
    limb((V){x, y + .9f, z}, (V){x * .5f + .8f, 5.2f + .01f * sinf(t), z * .5f - 3.2f}, .025f, .025f, 4, LINEN);
}
void mineScene(const Game *g) {
    float t = g->poseTime * DT, in = breath(g, t);
    unsigned k = g->p.ember;
    bool set = k & SET_CARTS, calm = k & PULLED_SPLINTER;
    float lean = set ? 0 : g->page == CART_SCALES ? g->carts.tilt : 1;
    // The bridge. It hangs by one end until both carts agree.
    float up = set ? 0 : 1.2f;
    V hinge = {0, .02f, GAP_Z - GAP_HALF - .1f};
    for (int i = 0; i < 8; i++) {
        float r = .2f + .4f * i;
        box3(0, set ? -.12f : hinge.y + r * sinf(up), set ? hinge.z + r : hinge.z + r * cosf(up), 1.6f, .1f, set ? .18f : .09f, i % 2 ? PLANK : TIMBER);
    }
    if (set)
        for (int s = -1; s <= 1; s += 2) {
            for (int i = 0; i < 3; i++)
                box3(1.62f * s, 0, GAP_Z - 1.6f + 1.6f * i, .07f, .9f, .07f, TIMBER);
            box3(1.62f * s, .84f, GAP_Z, .06f, .09f, 1.7f, PLANK);
        }
    if (inView(7.6f, -8.2f, 3)) {
        cart(7.6f, set ? .2f : .24f - .22f * lean, -9.1f, set ? 3 : 1, t);
        cart(7.6f, set ? .2f : .24f + .22f * lean, -7.3f, set ? 2 : 3, t);
    }
    // Low mist in the gap, so that it looks deep and soft and not like a trap.
    for (int i = 0; i < 9; i++) {
        float x = -11 + 2.75f * i + .5f * sinf(t * .4f + i);
        taper(x, -2.4f + .16f * sinf(t * .7f + i), GAP_Z, 1.5f, 1.2f, .3f, 7, 0x5b5278);
    }
    int first = nv;
    for (int i = 0; i < 11; i++) {
        if (i == 5 && (k & SEAM_TODAY))
            continue;
        float x = -12 + .3f * rough(i + 40), y = .5f + .24f * i, z = -11.4f + .46f * i, s = .2f + .12f * rough(i);
        limb((V){x, y, z}, (V){x + .34f + s, y + .3f * rough(i + 9), z}, .12f, .01f, 5, blend(0x5fb9d2, 0xd8fff6, .5f + .5f * sinf(t * 1.4f + i)));
    }
    aglow(first);
    glowPool(LISTENING_MINE, -10.8f, -9.2f, 2.6f, 110, 0x7fd8ff);
    lampPool(LISTENING_MINE, 4.7f, 9.6f, 2.8f, 120);
    lampPool(LISTENING_MINE, -9.1f, 1.8f, 2.8f, 120);
    figure(g, (Guest){5, 1, 2, 1, 4, 0}, (V){sites[SHALE].x, 0, sites[SHALE].z}, -1.6f, 5, 27);
    // The side of the sleeper. It rises and falls, and nobody has ever seen the rest.
    if (!inView(0, 17, 14))
        return;
    enum { ACROSS = 18, HIGH = 6 };
    V p[ACROSS + 1][HIGH + 1];
    for (int i = 0; i <= ACROSS; i++)
        for (int j = 0; j <= HIGH; j++) {
            float x = -13.2f + 26.4f * i / ACROSS, a = j / (float)HIGH, y = 7.4f * a - .2f;
            float swell = (1.1f + .55f * in) * sinf(PI * (.12f + .8f * a)) * (1 - .3f * x * x / 174);
            p[i][j] = (V){x, y, 17.7f - swell - .1f * sinf(x * 1.7f + j)};
        }
    for (int i = 0; i < ACROSS; i++)
        for (int j = 0; j < HIGH; j++) {
            float sore = calm ? 0 : clamp(1.4f - .5f * dist(p[i][j].x + .7f, p[i][j].y - 1.6f), 0, 1);
            Color c = blend(blend(HIDE, HIDELIT, clamp(.16f * j + .3f * in, 0, 1)), 0xe0523f, .7f * sore);
            float tone = .9f + .05f * sinf(i * .9f + j * .7f) + .03f * sinf(i * .37f - j * 1.9f);
            quad(p[i][j], p[i + 1][j], p[i + 1][j + 1], p[i][j + 1], shade(c, tone - .07f));
            // Each scale laps over the one below, and every other row sits half a scale along
            if (j & 1 && i == ACROSS - 1)
                continue;
            V l = p[i][j + 1], r = p[i + 1][j + 1], u = p[i][j], v = p[i + 1][j];
            if (j & 1)
                l = middle(l, r), r = middle(p[i + 1][j + 1], p[i + 2][j + 1]), u = middle(u, v), v = middle(p[i + 1][j], p[i + 2][j]);
            V tip = middle(u, v), s = middle(l, u), e = middle(r, v);
            l.z -= .02f, r.z -= .02f, s.z -= .06f, e.z -= .06f, tip.z -= .1f;
            tip.y -= .06f;
            quad(l, r, e, s, shade(c, tone + .05f));
            tri(s, e, tip, shade(c, tone + .12f));
        }
    first = nv;
    for (int i = 0; i < 60; i++) { // Gold hairs that all lean the way the breath goes
        int u = 1 + i * 7 % (ACROSS - 1), v = 1 + i * 5 % (HIGH - 1);
        V a = p[u][v];
        a.x += .9f * rough(i);
        limb((V){a.x, a.y, a.z - .02f}, (V){a.x + .06f, a.y - .2f + .16f * in, a.z - .26f}, .016f, .004f, 3, GOLDHAIR);
    }
    aglow(first);
    if (calm) { // A plaster, with a lamp drawn on it
        float z = 17.62f - (1.1f + .55f * in) * .86f;
        box3(0, 1.3f, z - .06f, .56f, .4f, .03f, LINEN);
        box3(0, 1.4f, z - .1f, .1f, .16f, .01f, BRASSWORK);
        box3(0, 1.56f, z - .1f, .03f, .06f, .01f, TIMBER);
        return;
    }
    // The tooth, brass and as long as you are. It comes out one notch at a time.
    float notch = g->page == SLOW_PULL ? g->pull.notch * .26f + (g->pull.pulled ? .06f * g->pull.out : 0) + (g->pull.early ? .03f * sinf(t * 40) : 0) : 0;
    float z = 16.7f - .5f * in - notch;
    limb((V){0, 1.5f, z + .4f}, (V){0, 1.62f, z - .7f}, .16f, .34f, 9, BRASSWORK);
    limb((V){0, 1.62f, z - .7f}, (V){0, 1.64f, z - .94f}, .34f, .28f, 9, 0xb5793a);
    if (g->page == SLOW_PULL)
        for (int s = -1; s <= 1; s += 2) { // Tongs with wool on the ends
            limb((V){.36f * s, 1.62f, z - .62f}, (V){-.1f * s, 1.3f, z - 1.8f}, .05f, .05f, 5, BLACKIRON);
            limb((V){.4f * s, 1.62f, z - .8f}, (V){.34f * s, 1.62f, z - .4f}, .12f, .12f, 6, LINEN);
        }
    glowPool(LISTENING_MINE, 0, 14.6f, 2.6f, 80 + (int)(50 * in), 0xff8a5a);
}

// The old workings. Nobody switched anything off.
static void rail(float x0, float z0, float x1, float z1) {
    float l = dist(x1 - x0, z1 - z0), dx = (x1 - x0) / l, dz = (z1 - z0) / l;
    for (int s = -1; s <= 1; s += 2)
        limb((V){x0 + .42f * s * dz, .07f, z0 - .42f * s * dx}, (V){x1 + .42f * s * dz, .07f, z1 - .42f * s * dx}, .045f, .045f, 4, 0x7d7789);
    for (float a = .3f; a < l; a += .8f)
        limb((V){x0 + dx * a + .62f * dz, .03f, z0 + dz * a - .62f * dx}, (V){x0 + dx * a - .62f * dz, .03f, z0 + dz * a + .62f * dx}, .07f, .07f, 4, TIMBER);
}
// At the far end, two old winding wheels and the lamp the miners
// copied for the Colossus. Keep the grate in shadow, so silhouettes
// and the red warning on the floor still read in front of it.
static void windingWheel(const Face *f, float x, float y, float r, float depth, float angle) {
    for (int i = 0; i < 18; i++) {
        float a = angle + 2 * PI * i / 18, b = angle + 2 * PI * (i + 1) / 18;
        float ax = r * cosf(a), ay = r * sinf(a), bx = r * cosf(b), by = r * sinf(b);
        V m = upon(f, x + ax, y + ay, depth), n = upon(f, x + bx, y + by, depth);
        quad(m, n, upon(f, x + .79f * bx, y + .79f * by, depth),
             upon(f, x + .79f * ax, y + .79f * ay, depth), i % 3 ? 0xb56839 : 0xe2a150);
        quad(m, n, upon(f, x + bx, y + by, depth - .22f), upon(f, x + ax, y + ay, depth - .22f),
             shade(0x754946, .9f + .22f * sinf(a)));
        if (!(i % 3)) {
            V end = upon(f, x + .82f * ax, y + .82f * ay, depth - .09f);
            limb(upon(f, x, y, depth - .09f), end, .124f, .091f, 4, 0xba8154);
        }
    }
    limb(upon(f, x, y, depth - .36f), upon(f, x, y, depth + .084f), .29f * r, .19f * r, 8,
         0x654255);
    limb(upon(f, x, y, depth + .078f), upon(f, x, y, depth + .13f), .12f * r, .095f * r, 6,
         BRASSWORK);
}
static void windingHouse(const Face *f) {
    plate(f, 0, 0, .51f, 7.2f, 6.48f, 0x443445);
    lancet(f, 0, .12f, .555f, 2.8f, 3.1f, false, 0x241f34);
    archBand(f, 0, 3.1f, .628f, 2.8f, .276f, false, 0x96736e);
    for (int i = -5; i <= 5; i++)
        facing(f, i * .465f, 0, .59f, .078f, 3.06f + sqrtf(7.84f - .465f * .465f * i * i),
               0x4b4358);
    for (int side = -1; side <= 1; side += 2) {
        float x = side * 4.86f;
        plate(f, 3 * side, .03f, .67f, .235f, 3.14f, 0x957072);
        plate(f, 5.14f * side, .03f, .579f, 1.69f, 5.76f, 0x2f2739);
        for (int k = -1; k <= 1; k += 2) {
            float u = x + k * 1.387f;
            facing(f, u, 0, .694f, .066f, 4.02f, 0xb38a70);
            plate(f, side * 5.17f + 1.85f * k, .22f, .755f, .179f, 6.3f, BLACKIRON);
        }
        windingWheel(f, x, 3.865f, 1.49f, .943f, .29f * side);
        for (int i = 0; i < 4; i++)
            facing(f, side * 5.17f, .3f + .284f * i, .711f, 1.07f, .141f, 0x855050);
    }
    plate(f, 0, 6.27f, .862f, 7.5f, .36f, 0x9a5942);
    plate(f, 0, 6.64f, .899f, 7.56f, .108f, BRASSWORK);
    // The headlamp sits on the grille, between the two wheels.
    V mount = upon(f, 0, 4.64f, .691f);
    limb(mount, upon(f, 0, 4.64f, 1.044f), 1.044f, .95f, 12, 0x684751);
    limb(upon(f, 0, 4.64f, 1.019f), upon(f, 0, 4.64f, 1.163f), .94f, .82f, 12, 0xd29243);
    int first = nv;
    limb(upon(f, 0, 4.64f, 1.143f), upon(f, 0, 4.64f, 1.241f), .648f, .535f, 12, 0xffb85b);
    limb(upon(f, 0, 4.64f, 1.232f), upon(f, 0, 4.64f, 1.32f), .51f, .308f, 10, 0xffeeb4);
    aglow(first);
}
static void ironBraces(const CryptWall *r) {
    float x = r->x, z = r->z;
    int s = x > 0 ? 1 : -1;
    for (int k = -1; k <= 1; k += 2) {
        Face face = {x, z + k * r->deep, 0, k};
        for (int j = 0; j < 3; j++) {
            float y = .72f + 1.7f * j;
            facing(&face, 0, y, .026f, .498f, .76f, 0x493747);
            facing(&face, 0, y + .168f, .054f, .237f, .47f, 0x956554);
            facing(&face, 0, y + 1.013f, .095f, .083f, .1f, BRASSWORK);
        }
    }
    box3(x, 5.79f, z, r->wide + .12f, .39f, r->deep + .13f, 0x915942);
    box3(x, 6.19f, z, r->wide + .24f, .28f, r->deep + .248f, BRASSWORK);
    limb((V){x - .56f * s, 4.845f, z}, (V){x - 2.46f * s, 6.739f, z}, .218f, .175f, 5, 0x9a5a45);
    if (s > 0) {
        box3(0, 6.519f, z, x + 1.26f, .457f, .338f, BLACKIRON);
        box3(0, 6.976f, z, x + 1.207f, .215f, .355f, 0x8f654d);
    }
}
void oldWorkings(void) {
    float w = places[OLD_WORKINGS].width, d = places[OLD_WORKINGS].depth;
    box3(0, -.4f, 0, w, .37f, d, 0x2b2234);
    flagstones(w, d, 2.3f, 0x67565e, 23, 99, 99);
    cavern(OLD_WORKINGS, w, d, 8.6f, 0x57424f, 0x3d3142, 17);
    Face end=inside(NORTH_WALL,w,d);
    windingHouse(&end);
    for (int i = 0; i < workWallCount; i++) {
        const CryptWall *r = workWalls + i;
        if (r->wide > 2) { // Spoil heaps, tipped in a row
            int n = (int)(r->wide * 1.2f);
            for (int k = 0; k <= n; k++)
                boulder(r->x - r->wide + .7f + (2 * r->wide - 1.4f) * k / n, 0, r->z + .12f * sinf(k * 5), .95f, 1.9f + 1.1f * rough(i * 11 + k), k % 3 ? ROCK : ROCKWARM, i * 7 + k);
        } else {
            ironBraces(r);
            box3(r->x, 0, r->z, r->wide, 7.6f, r->deep, 0x6b5560);
            box3(r->x, 0, r->z, r->wide + .12f, .5f, r->deep + .12f, ROCKDEEP);
            for (int k = 0; k < 3; k++)
                box3(r->x, 1.6f + 1.7f * k, r->z, r->wide + .07f, .2f, r->deep + .07f, BLACKIRON);
        }
    }
    rail(0, -20, 0, -9);
    rail(0, -9, 2.4f, -4.4f);
    rail(2.4f, -4.4f, 0, 2);
    rail(0, 2, 0, 11);
    // A cart that lost its wheels, and the board that was never rubbed out.
    box3(-9.8f, .1f, -10.6f, .8f, .8f, .6f, 0x7a6a72);
    box3(-9.8f, .84f, -10.6f, .9f, .1f, .7f, BLACKIRON);
    for (int s = -1; s <= 1; s += 2)
        limb((V){-5.6f + .9f * s, 0, -20.2f}, (V){-5.6f + .86f * s, 2.3f, -20.2f}, .08f, .07f, 5, TIMBER);
    box3(-5.6f, .9f, -20.2f, 1.1f, 1.3f, .07f, 0x2b2436);
    for (int i = 0; i < 30; i++)
        box3(-6.5f + .2f * (i % 10), 1.84f - .34f * (i / 10), -20.1f, .015f, .11f, .01f, LINEN);
    box3(5.8f, 0, -19.4f, .34f, .5f, .34f, PLANK);
    // The two boxes. One is a very good lunch box.
    box3(-16.2f, 0, -2, .4f, .5f, .5f, 0xb5573f);
    box3(-16.2f, .5f, -2, .44f, .16f, .54f, 0x8a4030);
    box3(16.2f, 0, -1.6f, .4f, .6f, .6f, 0x4f6f86);
    box3(16.2f, .6f, -1.6f, .44f, .18f, .64f, BRASSWORK);
    // Lava behind a grating, north, where it can only be looked at.
    for (int s = -1; s <= 1; s += 2) {
        box3(11.4f * s, 0, 21.3f, 3.2f, 3.4f, .4f, ROCKDEEP);
        int first = nv;
        box3(11.4f * s, .5f, 20.86f, 2.6f, 2.4f, .05f, 0xff7a3a);
        aglow(first);
        for (int i = -4; i <= 4; i++)
            box3(11.4f * s + .62f * i, .3f, 20.76f, .07f, 2.8f, .07f, BLACKIRON);
    }
    skyDoor(WORKINGS_OUT, false);
    int first = nv;
    for (int i = 0; i < 2; i++) // The same promise as everywhere else
        box3(0, .012f, WORK_LINE - .9f - .16f * i, w - .1f, .02f, .05f, i ? 0xffe3a3 : 0xffc64a);
    aglow(first);
}
void workingsScene(const Game *g) {
    float t = g->poseTime * DT;
    int first = nv;
    taper(5.8f, .56f, -19.4f, .15f, .17f, .34f, 7, LAMPGOLD);
    aglow(first);
    taper(5.8f, .5f, -19.4f, .2f, .2f, .06f, 7, BLACKIRON);
    taper(5.8f, .9f, -19.4f, .2f, .16f, .06f, 7, BLACKIRON);
    taper(5.8f, .96f, -19.4f, .16f, .18f, .2f, 8, 0xc4473a); // Soup
    steam(5.8f, 1.2f, -19.4f, t, .24f);
    lampPool(OLD_WORKINGS, 5.4f, -18.4f, 4, 170);
    for (int s = -1; s <= 1; s += 2)
        glowPool(OLD_WORKINGS, 11.4f * s, 18.6f, 4, 120 + (int)(20 * sinf(t * 1.7f + s)), 0xff7a3a);
    first = nv;
    for (int i = 0; i < 18; i++) { // Embers, drifting up out of the cracks
        float u = fmodf(t * .13f + rough(i * 3), 1), x = -15 + 30 * rough(i), z = -10 + 29 * rough(i + 50);
        if (inView(x, z, .3f))
            taper(x + .3f * sinf(t + i), .1f + 3.6f * u, z, .035f * (1 - u), 0, .07f, 4, i % 2 ? FORGEGLOW : 0xffd98a);
    }
    aglow(first);
    if ((g->p.ember & BEAT_COLOSSUS) && g->enemy[COLOSSUS_FOE].fading < 2 && inView(0, 16.4f, 3))
        colossusSeated((V){0, 0, 16.6f}, PI, t);
}
