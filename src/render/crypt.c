#include "dungeon.h"
#include "render.h"
#include "masonry.h"
#include <stdlib.h>
#ifdef DF_IOS_PORT
#include "DFUndertow.h"
#endif

// The low crypt. Warm by the stairs, and cold blue past the brass line. The walls
// come from the same table that a traveler bumps into.
enum {
    COLDSTONE = 0x4a5268,
    COLDFLOOR = 0x5d667a,
    TIDEMARK = 0x2f6f70,
    OLDBRASS = 0xc98d43,
    VERDIGRIS = 0x4f8f86,
    DULLIRON = 0x3a4458,
    KELP = 0x3f6a4e,
    CORAL = 0xd8705f,
    LAMPLIGHT = 0xffd66e,
    WISPLIGHT = 0x8fe8ff,
    DEADLIGHT = 0x76f0c8,
    BONEWHITE = 0xe6dcc2
};
enum { CEILING = 5 };
static void aglow(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
static void slabs(void) {
    box3(0, -.5f, 0, 16, .42f, 22, DULLIRON);
    for (int j = 0; j < 20; j++)
        for (int i = 0; i < 15; i++) {
            float x = -14.93f + i * 2.133f, z = -20.9f + j * 2.2f;
            if (cryptSolid(x, z, -.9f))
                continue;
            bool warm = z < CRYPT_LINE && (fabsf(x) < 5 || x < BOLT_X);
            float tone = .82f + .06f * ((3 * i + 5 * j + i * j) % 5);
            float drop = (i * 7 + j * 3) % 11 ? 0 : -.05f;
            quad((V){x - 1.05f, drop, z - 1.08f}, (V){x + 1.05f, drop, z - 1.08f}, (V){x + 1.05f, drop, z + 1.08f},
                 (V){x - 1.05f, drop, z + 1.08f}, shade(warm ? 0x8d7f78 : COLDFLOOR, tone));
        }
}
// A candle in some of the slots, a tide line twice, and a skirting.
static void courses(const Face *f, float from, float to, int seed) {
    const Bond b = {COLDSTONE, TIDEMARK, 0x6a6478, 1.7f, LAMPLIGHT};
    ashlar(f, from, to, CEILING, 6, seed, &b);
    for (int k = 0; k < 2; k++) // How high the water came, twice
        plate(f, (from + to) / 2, 1.1f + .6f * k, .07f, (to - from) / 2, .05f, shade(TIDEMARK, k ? .8f : 1.1f));
    plate(f, (from + to) / 2, 0, .06f, (to - from) / 2, .32f, shade(COLDSTONE, .7f));
}
#ifdef DF_IOS_PORT
// Trace across the face in wall coordinates. The backing box is
// continuous. Carve courses and candle niches only on exposed spans,
// including the inside of every door jamb and passage.
static void exposedCourses(const Face *f, float half, int seed) {
    float x = f->x + .01f * f->nx, z = f->z + .01f * f->nz;
    if (fabsf(x) > 16 || fabsf(z) > 22)
        return;
    float start = -half;
    while (start < half) {
        float stop = half, resume = half;
        for (int i = 0; i < cryptWallCount; i++) {
            const CryptWall *w = cryptWalls + i;
            if (f->nx ? fabsf(w->x - x) >= w->wide : fabsf(w->z - z) >= w->deep)
                continue;
            float center = f->nz * (w->x - x) + f->nx * (w->z - z);
            float span = f->nz ? w->wide : w->deep;
            if (center + span > start && center - span < stop) {
                stop = center - span;
                resume = center + span;
            }
        }
        if (stop - start > .04f) {
            if (half > .6f)
                courses(f, start, stop, seed);
            else
                plate(f, (start + stop) * .5f, 0, .04f, (stop - start) * .5f, CEILING, shade(COLDSTONE, .96f));
        }
        start = resume;
    }
}
#endif
static void walls(void) {
    for (int i = 0; i < cryptWallCount; i++) {
        const CryptWall *w = cryptWalls + i;
        box3(w->x, -.1f, w->z, w->wide, CEILING + .1f, w->deep, shade(COLDSTONE, .5f));
        Face side[4] = {{w->x, w->z - w->deep, 0, -1}, {w->x, w->z + w->deep, 0, 1}, {w->x - w->wide, w->z, -1, 0}, {w->x + w->wide, w->z, 1, 0}};
        for (int k = 0; k < 4; k++) {
            float half = k < 2 ? w->wide : w->deep;
#ifdef DF_IOS_PORT
            exposedCourses(side + k, half, i * 71 + k * 17);
#else
            if (half > .6f)
                courses(side + k, -half, half, i * 71 + k * 17);
            else
                plate(side + k, 0, 0, .04f, half, CEILING, shade(COLDSTONE, .96f));
#endif
        }
    }
    for (int k = 0; k < 4; k++) {
        Face f = inside(k, 16, 22);
        float half = k < 2 ? 22 : 16;
        slab(&f, 0, -.1f, -.3f, half + .3f, CEILING + .1f, .29f, shade(COLDSTONE, .5f));
#ifdef DF_IOS_PORT
        exposedCourses(&f, half, 900 + k * 37);
#else
        courses(&f, -half, half, 900 + k * 37);
#endif
    }
    // Groined vaults, bay by bay, with a rib where two meet.
    enum { BAYX = 4, BAYZ = 5 };
    const Color web = 0x2c3450, rib = 0x59627c;
    for (int i = 0; i < BAYX; i++)
        for (int j = 0; j < BAYZ; j++) {
            float x0 = -16 + 8.f * i, x1 = x0 + 8, z0 = -22 + 8.8f * j, z1 = z0 + 8.8f;
            V m = {x0 + 4, CEILING + 1.1f, z0 + 4.4f}, c[4] = {{x0, CEILING - .5f, z0}, {x1, CEILING - .5f, z0}, {x1, CEILING - .5f, z1}, {x0, CEILING - .5f, z1}};
            for (int k = 0; k < 4; k++) {
                V a = c[k], b = c[(k + 1) % 4], h = {(a.x + b.x) / 2, CEILING + .75f, (a.z + b.z) / 2};
                float t = (const float[]){.8f, 1.05f, 1.2f, .92f}[k];
                tri(a, h, m, shade(web, t));
                tri(h, b, m, shade(web, t * 1.07f));
#ifdef DF_IOS_PORT
                // Both tips meet inside the polished stone boss.
                linkBeam(a, m, .13f, .1f, 4, rib);
#else
                limb(a, m, .13f, .1f, 4, rib);
#endif
                if (k < 2 || (k == 2 && j == BAYZ - 1) || (k == 3 && !i)) {
#ifdef DF_IOS_PORT
                    linkBeam(a, h, .15f, .12f, 4, shade(rib, 1.1f));
#else
                    limb(a, h, .15f, .12f, 4, shade(rib, 1.1f));
#endif
                    limb(h, b, .12f, .15f, 4, shade(rib, 1.1f));
                }
            }
            taper(m.x, m.y - .2f, m.z, .16f, .34f, .2f, 7, OLDBRASS); // A boss in the middle, polished once
        }
}
static void pillars(void) {
    for (int i = 0; i < cryptPillarCount; i++) {
        float x = cryptPillars[i].x, z = cryptPillars[i].z;
#ifdef DF_IOS_PORT
        dfCryptPier(x, z, i);
#else
        taper(x, 0, z, .62f, .5f, .5f, 9, shade(COLDSTONE, .8f));
        taper(x, .5f, z, .43f, .38f, 3.5f, 9, shade(COLDSTONE, 1.12f));
        taper(x, 4, z, .4f, .75f, 1, 9, shade(COLDSTONE, .95f));
        for (int k = 0; k < 4; k++) {
            float a = k * 1.7f + i;
            limb((V){x + .44f * sinf(a), 2.2f + .3f * k, z + .44f * cosf(a)},
                 (V){x + .5f * sinf(a + .5f), .1f, z + .5f * cosf(a + .5f)}, .07f, .03f, 4, k % 2 ? KELP : 0x568a63);
        }
#endif
    }
    // Arches over every doorway, so a way through always looks like one.
    static const float door[][3] = {{0, -13, 1.8f}, {0, 5, 2}, {9.25f, 5.5f, 1.25f}};
#ifdef DF_IOS_PORT
    for (int i = 0; i < COUNT(door); i++)
        dfCryptArch(door[i][0], door[i][1], door[i][2], i);
#else
    for (int i = 0; i < COUNT(door); i++)
        for (int k = -1; k <= 1; k += 2) {
            float x = door[i][0], z = door[i][1], w = door[i][2];
            limb((V){x + w * k, 0, z}, (V){x + w * k, 2.6f, z}, .2f, .17f, 6, i ? VERDIGRIS : 0xb8896a);
            limb((V){x + w * k, 2.6f, z}, (V){x, 3.7f, z}, .18f, .13f, 6, i ? VERDIGRIS : 0xb8896a);
        }
#endif
}
static void lampPost(float x, float z, Color flame) {
#ifdef DF_IOS_PORT
    dfCryptLamp(x, z, flame);
#else
    taper(x, 0, z, .3f, .2f, .16f, 8, OLDBRASS);
    limb((V){x, .1f, z}, (V){x, 1.8f, z}, .06f, .05f, 6, OLDBRASS);
    taper(x, 2.35f, z, .3f, .06f, .2f, 8, OLDBRASS);
    int first = nv;
    taper(x, 1.8f, z, .16f, .22f, .54f, 8, flame);
    aglow(first);
#endif
}
static void chest(float x, float z, float turn, bool open) {
    float s = sinf(turn), c = cosf(turn);
    box3(x, 0, z, fabsf(c) * .55f + fabsf(s) * .36f, .5f, fabsf(s) * .55f + fabsf(c) * .36f, 0x7a4c3a);
    if (open)
        box3(x + .42f * s, .5f, z + .42f * c, fabsf(c) * .55f + fabsf(s) * .08f, .52f,
             fabsf(s) * .55f + fabsf(c) * .08f, 0x8a5a3e);
    else
        box3(x, .5f, z, fabsf(c) * .57f + fabsf(s) * .38f, .2f, fabsf(s) * .57f + fabsf(c) * .38f, 0x8a5a3e);
    box3(x - .37f * s, .34f, z - .37f * c, .12f, .22f, .12f, OLDBRASS);
}
static void cryptThings(void) {
    // Stairs back up, and the safe lamp.
    for (int i = 0; i < 6; i++)
        box3(0, .0f, -21.9f + .02f * i, 1.7f - .05f * i, .26f * (6 - i) * .34f, .55f - .08f * i, i % 2 ? 0xa3584a : 0x8e4a40);
    box3(-3.4f, 0, -16, .9f, .42f, .4f, 0x7a4c3a); // A bench, with a cushion.
    box3(-3.4f, .42f, -16, .8f, .1f, .34f, 0xd8553f);
    for (int i = 0; i < COUNT(cryptSills); i++) {
        float x = (cryptSills[i].left + cryptSills[i].right) * .5f;
        float w = x - cryptSills[i].left;
        box3(x, 0, CRYPT_LINE, w, .05f, .14f, OLDBRASS);
        int first = nv;
        box3(x, .05f, CRYPT_LINE, w, .015f, .05f, LAMPLIGHT);
        aglow(first);
    }
    // Osier's shelf. Everything on it has been dusted.
    float sx = -11.25f, sz = sites[OSIER_SHELF].z;
    for (int k = -1; k <= 1; k += 2)
        box3(sx - .14f, 0, sz + k * 1.4f, .08f, 1.96f, .07f, 0x664136);
    for (int k = 0; k < 3; k++)
        box3(sx, .5f + .62f * k, sz, .24f, .07f, 1.5f, 0x8a5a3e);
    // A patched diamond, its bow still taut, and a ladle with a copper bowl.
    V left = {sx + .1f, 1.51f, sz - 1.24f}, right = {sx + .1f, 1.59f, sz - .37f};
    V high = {sx + .08f, 1.73f, sz - .86f}, low = {sx + .13f, 1.2f, sz - .69f};
    tri(left, high, right, 0xe3bb62);
    tri(left, right, low, 0xd8553f);
    limb(left, right, .015f, .015f, 4, BONEWHITE);
    limb(high, low, .016f, .016f, 4, BONEWHITE);
    taper(sx + .08f, 1.2f, sz + .62f, .065f, .15f, .125f, 8, 0xd57645);
    taper(sx + .08f, 1.325f, sz + .62f, .13f, .13f, .004f, 8, 0x642e24);
    limb((V){sx + .07f, 1.27f, sz + .72f}, (V){sx + .04f, 1.71f, sz + 1.14f}, .024f, .035f, 5, OLDBRASS);
    box3(sx + .246f, .96f, sz + .09f, .013f, .25f, .29f, BONEWHITE);
    for (int i = 0; i < 3; i++)
        box3(sx + .263f, 1.02f + i * .056f, sz + .04f, .008f, .012f, i == 2 ? .11f : .2f, 0x5d4b3d);
    box3(sx + .26f, 1.152f, sz + .09f, .018f, .045f, .022f, OLDBRASS);
    // Broken things in the gallery. Old pews, half a bell, a very patient statue.
    for (int i = 0; i < 3; i++) {
        float x = i == 1 ? 4.2f : -4.3f, z = -11.2f + 3.8f * i + (i == 1 ? 1.2f : 0);
        box3(x, .1f, z, .3f, .32f, .9f, 0x5b3f3a);
        box3(x + (x > 0 ? .28f : -.28f), .1f, z, .06f, .8f, .9f, 0x6b4a40);
    }
    taper(13.4f, 0, 3.2f, .95f, .5f, 1.1f, 10, VERDIGRIS);
    taper(13.4f, 0, 3.2f, 1.02f, .95f, .16f, 10, 0x6fae9c);
    limb((V){-7.1f, 0, -10}, (V){-7.1f, 1.5f, -10}, .34f, .26f, 7, 0x8f8a94);
    taper(-7.1f, 1.5f, -10, .24f, .2f, .4f, 7, 0x9d98a0);
    limb((V){-7.35f, 1.3f, -10}, (V){-7.2f, 1.75f, -9.6f}, .09f, .07f, 5, 0x9d98a0);
    // The hall at the end: a table for the tide book, and a stand for one helmet.
    box3(-9.9f, 0, 20.6f, .7f, .86f, .5f, 0x5b3f3a);
    box3(-9.9f, .86f, 20.5f, .42f, .08f, .3f, BONEWHITE);
    dais(0, .012f, 20.4f, 1.3f, .3f, 12, shade(COLDSTONE, 1.2f));
    limb((V){0, .3f, 20.5f}, (V){0, 1.25f, 20.5f}, .16f, .12f, 7, OLDBRASS);
    for (int i = 0; i < cryptLampCount; i++)
        lampPost(cryptLamps[i].x, cryptLamps[i].z, i < 3 ? LAMPLIGHT : i % 3 == 2 ? DEADLIGHT : WISPLIGHT);
}
void cryptHall(void) {
    slabs();
    walls();
    pillars();
    cryptThings();
}
// The low door upstairs in the choir. A red board says why it is low.
void cryptDoor(void) {
    float z = sites[CRYPT_DOOR].z;
    box3(-13.7f, 0, z, .3f, 1.9f, .85f, 0x3f3440);
    for (int k = -1; k <= 1; k += 2)
        limb((V){-13.45f, 0, z + .95f * k}, (V){-13.45f, 2, z + .95f * k}, .15f, .14f, 6, 0xb3a596);
    limb((V){-13.45f, 2, z - 1}, (V){-13.45f, 2, z + 1}, .16f, .16f, 6, 0xb3a596);
    for (int k = 0; k < 3; k++)
        box3(-13.38f, .4f + .55f * k, z, .03f, .08f, .8f, OLDBRASS);
    box3(-13.3f, 2.25f, z, .05f, .5f, .95f, 0xc4473a);
    tri((V){-13.23f, 2.33f, z + .3f}, (V){-13.23f, 2.33f, z - .3f}, (V){-13.23f, 2.68f, z}, 0xffe3a3);
    box3(-13.2f, 2.45f, z, .02f, .14f, .04f, 0xc4473a);
}

// A tiny frame of reference, forward along the yaw.
typedef struct {
    V o;
    float s, c, k, h;
} Stand;
static V in(const Stand *q, float side, float height, float ahead) {
    side *= q->k;
    ahead *= q->k;
    return (V){q->o.x + side * q->c + ahead * q->s, q->o.y + height * q->k * q->h,
               q->o.z - side * q->s + ahead * q->c};
}
static void part(const Stand *q, V a, V b, float r, float s, int n, Color c) {
    // An empty suit settles into a low heap on the floor, never through it.
    float flat = 1 - q->h, thin = 1 - .6f * flat;
    V from = in(q, a.x, a.y, a.z), to = in(q, b.x, b.y, b.z);
    from.y += r * thin * q->k * flat;
    to.y += s * thin * q->k * flat;
    limb(from, to, r * thin * q->k, s * thin * q->k, n, c);
}
static void sheet(const Stand *q, const V *p, Color c) {
    V a = in(q, p[0].x, p[0].y, p[0].z), b = in(q, p[1].x, p[1].y, p[1].z), d = in(q, p[2].x, p[2].y, p[2].z),
      e = in(q, p[3].x, p[3].y, p[3].z);
    quad(a, b, d, e, c);
}
static float ease(float u) {
    u = clamp(u, 0, 1);
    return u * u * (3 - 2 * u);
}
static void armor(const Enemy *e, bool captain, V pos, float t) {
    float gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), captain ? 1.42f : 1, 1 - .72f * ease(gone * 1.6f) - .24f * ease(gone * 4 - 3)};
    bool lit = !e->fading;
    int full = e->windLength ? e->windLength : 58;
    float w = e->wind ? 1 - e->wind / (float)full : 0, raise = e->wind ? ease(w * 1.5f) : 0;
    int rest = species[captain ? DROWNED_CAPTAIN : SENTINEL].rest;
    float hit = e->state == RECOVER && !e->stun ? clamp(1 - (rest - e->wait) / 16.f, 0, 1) : 0;
    float swing = e->state == RECOVER && e->wait > rest - 26 && !e->stun ? 1 : 0;
    float stride = clamp(e->speed / 2, 0, 1), step = .3f * stride * sinf(e->walk);
    float sway = e->stun ? .14f * sinf(t * 9) : .025f * sinf(t * 1.3f);
    float bow = e->stun ? -.16f : .1f * hit - .1f * raise;
    Color steel = e->flash ? 0xf5f1dc : captain ? 0x415a75 : 0x47606a, trim = captain ? 0xd9a441 : VERDIGRIS;
    Color dark = shade(steel, .72f);
    for (int k = -1; k <= 1; k += 2) {
        V hip = {.21f * k, .92f, 0}, knee = {.25f * k, .5f, .1f + step * k}, foot = {.26f * k, .08f, step * k * 1.3f};
        part(&q, hip, knee, .17f, .13f, 6, dark);
        part(&q, knee, foot, .15f, .12f, 6, steel);
        part(&q, foot, (V){foot.x, .06f, foot.z + .26f}, .13f, .08f, 5, dark);
        part(&q, (V){knee.x, .5f, knee.z + .08f}, (V){knee.x, .56f, knee.z + .16f}, .12f, .05f, 5, trim);
    }
    V chest = {sway, 1.3f, bow};
    part(&q, (V){0, .84f, 0}, chest, .3f, .42f, 9, dark);
    part(&q, chest, (V){sway, 1.66f, bow}, .45f, .3f, 9, steel);
    part(&q, (V){sway, 1.18f, bow + .06f}, (V){sway, 1.24f, bow + .06f}, .42f, .43f, 9, trim);
    // Kelp for a cloak. It has been down here a long time.
    for (int i = 0; i < 7; i++) {
        float x = -.36f + .12f * i;
        part(&q, (V){x + sway, 1.62f, bow - .26f},
             (V){x * 1.35f, .32f + .1f * (i % 3), bow - .5f - .06f * sinf(t * 1.1f + i) - .15f * stride}, .1f, .03f, 4,
             i % 2 ? KELP : 0x568a63);
    }
    if (captain) {
        for (int k = -1; k <= 1; k += 2) { // A scallop on each shoulder, and barnacles wherever they liked
            V at = {.5f * k + sway, 1.66f, bow};
            for (int i = 0; i < 6; i++) {
                float a = PI * (i + .5f) / 6 - PI / 2;
                part(&q, at, (V){at.x + (.1f + .28f * cosf(a)) * k, at.y + .1f - .05f * abs(2 * i - 5) * .4f, at.z + .32f * sinf(a)}, .05f, .1f, 5, i % 2 ? 0xf2d9c4 : 0xe0a990);
            }
            for (int i = 0; i < 3; i++)
                part(&q, (V){(.3f + .07f * i) * k + sway, 1.42f - .1f * i, bow + .33f - .06f * i}, (V){(.33f + .08f * i) * k + sway, 1.45f - .1f * i, bow + .42f - .06f * i}, .055f, .025f, 5, BONEWHITE);
        }
        // A belt with a proper buckle, a coat with skirts, and the ship's wheel he kept.
        part(&q, (V){0, .84f, .02f}, (V){0, .93f, .02f}, .35f, .36f, 9, 0x4b342e);
        part(&q, (V){0, .885f, .34f}, (V){0, .885f, .41f}, .1f, .09f, 4, trim);
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4 + .39f, r = .36f;
            if (cosf(a) < .75f)
                part(&q, (V){r * sinf(a), .86f, r * cosf(a)}, (V){1.4f * r * sinf(a), .4f + .05f * (i % 2), 1.4f * r * cosf(a) - .1f * stride}, .14f, .1f, 4, i % 2 ? 0x2f4a66 : 0x375674);
        }
        V hub = {sway - .02f, 1.42f, bow - .42f};
        for (int i = 0; i < 8; i++) {
            float a = i * PI / 4, b = a + PI / 4;
            part(&q, (V){hub.x + .36f * sinf(a), hub.y + .36f * cosf(a), hub.z}, (V){hub.x + .36f * sinf(b), hub.y + .36f * cosf(b), hub.z}, .045f, .045f, 5, 0x8a5a3c);
            part(&q, hub, (V){hub.x + .54f * sinf(a), hub.y + .54f * cosf(a), hub.z}, .03f, .038f, 5, 0xa8744a);
        }
        part(&q, (V){hub.x, hub.y, hub.z + .05f}, (V){hub.x, hub.y, hub.z - .07f}, .1f, .07f, 7, trim);
        // A beard, of course. Mostly weed, and one small crab.
        for (int i = 0; i < 5; i++)
            part(&q, (V){sway + .07f * (i - 2), 1.8f, bow + .28f}, (V){sway + .1f * (i - 2) + .02f * sinf(t * 1.6f + i), 1.44f + .05f * abs(i - 2), bow + .42f}, .06f, .015f, 4, i % 2 ? KELP : 0x6fae7a);
        V crab = {.5f + sway, 1.86f, bow + .1f};
        part(&q, (V){crab.x - .07f, crab.y, crab.z}, (V){crab.x + .07f, crab.y, crab.z}, .06f, .06f, 6, 0xe8704c);
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){crab.x + .08f * k, crab.y, crab.z + .03f}, (V){crab.x + .13f * k, crab.y + .1f, crab.z + .06f}, .02f, .035f, 4, 0xf28a5e);
    }
    // Nobody is in the helmet. Only a small cold light, while it lasts.
    V head = {sway, 1.92f, bow + .05f};
    part(&q, (V){head.x, 1.68f, head.z}, head, .2f, .27f, 8, steel);
    part(&q, head, (V){head.x, 2.2f, head.z}, .27f, .1f, 8, steel);
    part(&q, (V){head.x, 1.86f, head.z + .15f}, (V){head.x, 1.95f, head.z + .15f}, .19f, .19f, 7, 0x141a26);
    if (lit) {
        int first = nv;
        for (int k = -1; k <= 1; k += 2)
            part(&q, (V){head.x + .09f * k, 1.88f, head.z + .3f}, (V){head.x + .09f * k, 1.94f, head.z + .31f}, .045f, .045f,
                 5, e->wind ? 0xffb35c : captain ? WISPLIGHT : DEADLIGHT);
        aglow(first);
    }
    if (captain)
        for (int i = 0; i < 5; i++) // A crest of coral, like a very stern crown.
            part(&q, (V){head.x, 2.14f, head.z + .16f - .1f * i},
                 (V){head.x + .05f * sinf(i * 2.f), 2.62f - .06f * abs(i - 2), head.z + .2f - .16f * i}, .07f, .02f, 5, CORAL);
    else { // The old guard's plate: shoulders, a comb on the helmet, a slotted visor and a belt.
        for (int k = -1; k <= 1; k += 2) {
            V top = {.42f * k + sway, 1.74f, bow};
            for (int i = 0; i < 3; i++)
                part(&q, (V){top.x + .06f * i * k, top.y - .11f * i, top.z}, (V){top.x + (.12f + .06f * i) * k, top.y - .1f - .11f * i, top.z}, .19f - .01f * i, .2f - .02f * i, 6, i % 2 ? dark : steel);
            part(&q, (V){top.x + .02f * k, top.y - .02f, top.z}, (V){top.x + .05f * k, top.y + .05f, top.z}, .08f, .03f, 5, trim);
            part(&q, (V){.09f * k, .86f, .16f}, (V){.17f * k, .56f, .22f + step * k * .3f}, .15f, .12f, 4, k > 0 ? dark : steel);
        }
        part(&q, (V){0, .86f, 0}, (V){0, .94f, 0}, .345f, .355f, 9, 0x4b342e);
        part(&q, (V){0, .9f, .33f}, (V){0, .9f, .39f}, .08f, .07f, 5, OLDBRASS);
        for (int i = 0; i < 5; i++) {
            float a = -.9f + .5f * i, b = a + .5f;
            part(&q, (V){head.x, 1.98f + .27f * cosf(a), head.z - .02f + .27f * sinf(a)}, (V){head.x, 1.98f + .27f * cosf(b), head.z - .02f + .27f * sinf(b)}, .035f, .035f, 4, trim);
        }
        for (int i = -1; i <= 1; i++)
            part(&q, (V){head.x + .1f * i, 1.74f, head.z + .235f - .03f * abs(i)}, (V){head.x + .1f * i, 1.84f, head.z + .27f - .03f * abs(i)}, .02f, .02f, 3, 0x141a26);
        part(&q, (V){sway, 1.42f, bow + .37f}, (V){sway, 1.42f, bow + .43f}, .1f, .07f, 6, trim); // A drowned sun
        for (int i = 0; i < 6; i++) {
            float a = i * PI / 3;
            part(&q, (V){sway + .1f * sinf(a), 1.42f + .1f * cosf(a), bow + .40f}, (V){sway + .18f * sinf(a), 1.42f + .18f * cosf(a), bow + .39f}, .025f, .008f, 3, trim);
        }
        for (int i = 0; i < 4; i++) // Barnacles.
            part(&q, (V){.38f - .08f * i, 1.5f + .06f * (i % 2), .16f + .05f * i},
                 (V){.43f - .08f * i, 1.56f + .06f * (i % 2), .24f + .05f * i}, .06f, .03f, 5, BONEWHITE);
    }
    // Right arm and its blade. Straight up for the warning, then all the way down.
    V shoulder = {.46f + sway, 1.56f, bow};
    float up = raise * (1 - hit), down = swing;
    V hand = {.66f - .2f * down, 1.02f + 1.1f * up - .1f * down, .24f - .3f * up + .52f * down};
    // The captain's anchor goes back over his shoulder. The ceiling isn't that high.
    float high = captain ? .3f : .86f, back = captain ? 1.5f : 1.15f, reach = captain ? .02f : .3f;
    V tip = {hand.x + .06f, hand.y + .5f + high * up - 1.02f * down, hand.z + .95f - back * up + reach * down};
    part(&q, shoulder, (V){.68f, 1.26f + .5f * up, .02f}, .17f, .12f, 6, trim);
    part(&q, (V){.68f, 1.26f + .5f * up, .02f}, hand, .12f, .1f, 6, dark);
    V hilt = {hand.x, hand.y - .1f, hand.z - .12f};
    part(&q, hilt, hand, .045f, .045f, 5, 0x6b4a40);
    if (captain) { // An anchor, on the end of a pole.
        part(&q, hand, tip, .05f, .06f, 6, 0x8f97a8);
        for (int k = -1; k <= 1; k += 2)
            part(&q, tip, (V){tip.x + .42f * k, tip.y - .16f, tip.z - .1f}, .09f, .03f, 5, 0xc3cbd6);
        part(&q, tip, (V){tip.x, tip.y + .2f, tip.z + .1f}, .08f, .02f, 5, 0xc3cbd6);
    } else
        part(&q, hand, tip, .09f, .03f, 4, 0xb9c6cc);
    // Left arm. A church door for a shield, or a bell with a light in it.
    V elbow = {-.66f, 1.26f, .1f};
    part(&q, (V){-.46f + sway, 1.56f, bow}, elbow, .17f, .12f, 6, trim);
    if (captain) {
        float ring = e->pulse && e->wind ? .3f * sinf(t * 24) : .06f * sinf(t * 1.7f);
        V grip = {-.62f, 1.05f + .8f * (e->pulse ? raise : 0), .42f};
        part(&q, elbow, grip, .12f, .09f, 6, dark);
        part(&q, (V){grip.x + ring, grip.y - .5f, grip.z}, (V){grip.x, grip.y - .08f, grip.z}, .24f, .08f, 9, 0x6fae9c);
        if (lit) {
            int first = nv;
            part(&q, (V){grip.x + ring, grip.y - .66f, grip.z}, (V){grip.x + ring, grip.y - .5f, grip.z}, .05f, .15f, 6, WISPLIGHT);
            aglow(first);
        }
        return;
    }
    bool guard = !e->stun && !e->wind && !e->wait && e->state != PATROL && lit;
    float x = guard ? -.12f : -.74f, z = guard ? .62f : .18f, low = guard ? .3f : .02f, turn = guard ? .06f : .34f;
    part(&q, elbow, (V){x, low + .8f, z - .06f}, .12f, .09f, 6, dark);
    V a = {x - .42f, low, z - turn}, b = {x + .42f, low, z + turn}, c = {x + .42f, low + 1.15f, z + turn},
      d = {x - .42f, low + 1.15f, z - turn};
    sheet(&q, (V[]){a, b, c, d}, 0x6b4a40);
    V peak = {x, low + 1.55f, z + .02f};
    V p = in(&q, d.x, d.y, d.z), r = in(&q, c.x, c.y, c.z), s = in(&q, peak.x, peak.y, peak.z);
    tri(p, r, s, 0x6b4a40); // The shield is drawn on both sides.
    for (int i = 0; i < 3; i++)
        part(&q, (V){a.x, low + .18f + .42f * i, a.z + .03f}, (V){b.x, low + .18f + .42f * i, b.z + .03f}, .045f, .045f, 4,
             i == 1 ? OLDBRASS : VERDIGRIS);
    // Hinges, a ring that still knocks, and weed that likes it there.
    float dz = turn / .42f;
    for (int i = 0; i < 6; i++) {
        float a = i * PI / 3, b = a + PI / 3, y = low + .8f;
        part(&q, (V){x + .1f * sinf(a), y + .1f * cosf(a), z + .1f * sinf(a) * dz + .07f}, (V){x + .1f * sinf(b), y + .1f * cosf(b), z + .1f * sinf(b) * dz + .07f}, .02f, .02f, 4, OLDBRASS);
    }
    for (int i = 0; i < 6; i++) {
        float u = -.33f + .33f * (i % 3), y = low + .18f + .84f * (i / 3);
        part(&q, (V){x + u, y, z + u * dz + .05f}, (V){x + u, y, z + u * dz + .11f}, .035f, .02f, 5, 0xc3cbd6);
    }
    for (int i = 0; i < 3; i++)
        part(&q, (V){x + .12f + .11f * i, low + 1.16f - .06f * i, z + (.12f + .11f * i) * dz + .06f}, (V){x + .1f + .12f * i, low + .8f - .1f * i, z + (.1f + .12f * i) * dz + .1f}, .04f, .015f, 3, i % 2 ? KELP : 0x568a63);
}
static void wisp(const Enemy *e, V pos, float t) {
    float k = e->fading ? e->fading / (float)STILL_TICKS : 1, bob = .12f * sinf(t * 2.7f + pos.x);
    float w = e->wind ? 1 - e->wind / (float)(e->windLength ? e->windLength : 50) : 0;
    V o = {pos.x, pos.y + 1.28f + bob - .9f * (1 - k), pos.z};
    float tilt = .2f * sinf(t * 3.1f);
    // A lost lantern. The cage is bent, and the flame has opinions.
    for (int i = 0; i < 4; i++) {
        float a = PI * i / 2 + t * .9f;
        limb((V){o.x + .2f * sinf(a), o.y - .26f, o.z + .2f * cosf(a)},
             (V){o.x + .23f * sinf(a + tilt), o.y + .27f, o.z + .23f * cosf(a + tilt)}, .025f, .025f, 4, OLDBRASS);
    }
    taper(o.x, o.y - .32f, o.z, .15f, .25f, .08f, 8, 0x8a5a36);
    taper(o.x, o.y + .26f, o.z, .27f, .05f, .2f, 8, 0x8a5a36);
    if (e->fading)
        return;
    int first = nv;
    Color flame = e->flash ? 0xffffff : e->wind ? 0xffa05c : WISPLIGHT;
    float r = .15f + .13f * w;
    taper(o.x, o.y - .24f, o.z, .05f, r, .2f, 7, flame);
    taper(o.x, o.y - .04f, o.z, r, .01f, .3f + .12f * w + .03f * sinf(t * 13), 7, flame);
    taper(o.x, o.y - .1f, o.z, .06f, .01f, .2f, 5, 0xffffff);
    for (int i = 0; i < 5; i++) {
        float a = t * 1.7f + 2 * PI * w * w + i * 1.257f, d = .42f + .1f * sinf(t * 2 + i);
        taper(o.x + d * sinf(a), o.y + .18f * sinf(a * 1.7f), o.z + d * cosf(a), .035f, .005f, .1f, 4, flame);
    }
    aglow(first);
}
void cryptBody(const Enemy *e, int kind, V pos, float t) {
    if (e->fading == 1)
        return;
    if (kind == WISP)
        wisp(e, pos, t);
    else
        armor(e, kind == DROWNED_CAPTAIN, pos, t);
}
// The label in Mabel's drawer lets the traveler take just the smallest pair.
// Move the others up, as the traveler does in the story, even after a reload.
static void dryShoes(const Save *p) {
    static const Color dye[] = {0x5f8fc4, 0xe5bd66, 0x6f8f4e, 0xa98ad6, 0xc98d43, 0x7fc9b8};
    bool gone = threadGot(p, NELLS_SHOES);
    for (int i = 0; i <= COUNT(dye); i++) {
        bool small = i == 3;
        if (small && gone)
            continue;
        Color c = small ? threadWool[NELLS_SHOES] : dye[i - (i > 3)];
        float off = (i - 3) * .39f + (gone ? (i < 3 ? .195f : -.195f) : 0);
        float heel = small ? .12f : .17f + .04f * (i % 3), toe = small ? .08f : .12f;
        for (int side = -1; side <= 1; side += 2) {
            float z = sites[OSIER_SHELF].z + off + side * .074f;
            box3(-11.22f, .575f, z, toe + .045f, .028f, .059f, 0x493335);
            box3(-11.18f, .602f, z, toe, toe * .8f, .054f, c);
            box3(-11.29f, .602f, z, .067f, heel, .055f, shade(c, .87f));
            box3(-11.29f, .603f + heel, z, .044f, .005f, .038f, 0x3e303c);
            if (small)
                box3(-11.20f, .67f, z, .03f, .038f, .041f, 0xffd065);
        }
    }
}
void cryptScene(const Game *g) {
    standingBlade(g);
    dryShoes(&g->p);
    unsigned k = g->p.crypt;
    float t = g->poseTime * DT;
    // The side door, on its hinge or against the wall.
    if (k & DREW_BOLT)
        box3(-11.05f, 0, -19.35f, .6f, 2.3f, .08f, 0x6b4a40);
    else {
        box3(BOLT_X, 0, BOLT_Z, .1f, 2.3f, 1.25f, 0x6b4a40);
        for (int i = 0; i < 3; i++)
            box3(BOLT_X, .35f + .75f * i, BOLT_Z, .13f, .1f, 1.25f, OLDBRASS);
        box3(-11.8f, 1.15f, -18.1f, .08f, .12f, .5f, 0xd9a441);
        // The ring can be pulled from the lamp side as well.
        box3(BOLT_X + .13f, 1.53f, BOLT_Z, .09f, .09f, .09f, OLDBRASS);
        limb((V){BOLT_X + .19f, 1.57f, BOLT_Z}, (V){BOLT_X + .19f, 1.12f, BOLT_Z},
             .034f, .034f, 5, OLDBRASS);
        for (int i = 0; i < 8; i++) {
            float a = PI * .25f * i, b = a + PI * .25f;
            limb((V){BOLT_X + .19f, .94f + .18f * cosf(a), BOLT_Z + .18f * sinf(a)},
                 (V){BOLT_X + .19f, .94f + .18f * cosf(b), BOLT_Z + .18f * sinf(b)},
                 .038f, .038f, 4, LAMPLIGHT);
        }
    }
    chest(sites[WEST_CHEST].x, sites[WEST_CHEST].z + .9f, 0, k & WEST_HOARD);
    chest(sites[EAST_CHEST].x + .7f, sites[EAST_CHEST].z, PI / 2, k & EAST_HOARD);
    if (k & BEAT_UNDERTOW) {
        // His helmet on the stand, looking straight ahead as he liked to.
        V o = {0, 1.25f, 20.5f};
#ifdef DF_IOS_PORT
        if (!dfCryptRelic(o))
#endif
        {
            taper(o.x, o.y, o.z, .28f, .38f, .34f, 9, 0x415a75);
            taper(o.x, o.y + .34f, o.z, .38f, .12f, .32f, 9, 0x415a75);
            for (int i = 0; i < 5; i++)
                limb((V){0, o.y + .6f, o.z - .2f + .1f * i}, (V){0, o.y + 1.1f - .06f * abs(i - 2), o.z - .3f + .15f * i},
                     .08f, .02f, 5, CORAL);
        }
        if (!(k & TIDE_CLASP)) {
            int first = nv;
            limb((V){-.2f, .62f + .03f * sinf(t * 2), 19.95f}, (V){.2f, .7f + .03f * sinf(t * 2), 19.95f}, .07f, .05f, 6, 0xdff6ff);
            aglow(first);
        }
    }
}
