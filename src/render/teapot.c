#include "callroom.h"
#include "manners.h"
#include "rig.h"
#include "room.h"

// A teapot that flies, the sky between two islands, and a rock with sheep on
// it. The rules are in src/game/teapot.c.
enum {
    CHINA = 0xf2f6ff, CHINADIM = 0xd5e0f4, CHINABLUE = 0x3a6fc4, CHINADARK = 0x2a4f98, GILDEDGE = 0xf4c04a, NIGHTINK = 0x2b2450, FLEECE = 0xf6f3ff, FLEECEDIM = 0xdcd8f2, SHEEPFACE = 0x574f7c,
    ROCKMOSS = 0x5fa9ab, HUTRED = 0xd9574a, HUTCREAM = 0xfaeed2, STEAMY = 0xe6e2ff, CROOKWOOD = 0x9b8bcc
};
static const Guest mizzleLook = {5, 2, 4, 2, 1, FERRY_COAT};

static float speck(int i) {
    float v = sinf(i * 53.117f + 2.7f) * 43758.547f;
    return v - floorf(v);
}
// ---- The teapot. Its door is at the front, its spout is on the left.
typedef struct {
    V at;
    float s, c, size, bank;
} Pot;
static V on(const Pot *q, float u, float v, float w) {
    float cb = cosf(q->bank), sb = sinf(q->bank), a = u * cb - v * sb, b = u * sb + v * cb;
    return (V){q->at.x + (a * q->c + w * q->s) * q->size, q->at.y + b * q->size, q->at.z + (-a * q->s + w * q->c) * q->size};
}
void flyingTeapot(V at, float size, float face, float bank, float t, int detail) {
    Pot q = {at, sinf(face), cosf(face), size, bank};
    static const float ring[][2] = {{.02f, .8f}, {.16f, 1.12f}, {.55f, 1.52f}, {1.05f, 1.64f}, {1.55f, 1.46f}, {1.95f, 1.05f}, {2.12f, .8f}};
    static const Color band[] = {GILDEDGE, CHINA, CHINA, CHINABLUE, CHINA, CHINADIM};
    int n = detail ? 20 : 14;
    V foot = on(&q, 0, .02f, 0);
    for (int k = 0; k < n; k++) {
        float a = 2 * PI * k / n, b = 2 * PI * (k + 1) / n;
        for (int j = 0; j < COUNT(band); j++) {
            float r = ring[j][1], p = ring[j + 1][1], light = .9f + .13f * cosf(a + face - .7f);
            quad(on(&q, r * sinf(a), ring[j][0], r * cosf(a)), on(&q, r * sinf(b), ring[j][0], r * cosf(b)), on(&q, p * sinf(b), ring[j + 1][0], p * cosf(b)), on(&q, p * sinf(a), ring[j + 1][0], p * cosf(a)), shade(band[j], light));
        }
        tri(foot, on(&q, .8f * sinf(b), .02f, .8f * cosf(b)), on(&q, .8f * sinf(a), .02f, .8f * cosf(a)), CHINADARK);
        // The lid
        quad(on(&q, .84f * sinf(a), 2.12f, .84f * cosf(a)), on(&q, .84f * sinf(b), 2.12f, .84f * cosf(b)), on(&q, .6f * sinf(b), 2.34f, .6f * cosf(b)), on(&q, .6f * sinf(a), 2.34f, .6f * cosf(a)), shade(CHINABLUE, .92f + .1f * cosf(a + face - .7f)));
        tri(on(&q, .6f * sinf(a), 2.34f, .6f * cosf(a)), on(&q, .6f * sinf(b), 2.34f, .6f * cosf(b)), on(&q, 0, 2.48f, 0), 0x5d8cd8);
    }
    limb(on(&q, 0, 2.44f, 0), on(&q, 0, 2.6f, 0), .08f * size, .08f * size, 7, GILDEDGE);
    ball(on(&q, 0, 2.7f, 0), .16f * size, GILDEDGE);
    V spout[4] = {on(&q, -1.42f, .82f, 0), on(&q, -1.95f, 1.12f, 0), on(&q, -2.2f, 1.62f, 0), on(&q, -2.5f, 1.86f, 0)};
    static const float wide[4] = {.36f, .27f, .2f, .22f};
    for (int k = 0; k < 3; k++)
        limb(spout[k], spout[k + 1], wide[k] * size, wide[k + 1] * size, 10, k == 2 ? CHINABLUE : CHINA);
    for (int k = 0; k < 8; k++) {
        float a = -1.35f + k * .34f, b = a + .34f;
        limb(on(&q, 1.36f + .84f * cosf(a), 1.18f + .7f * sinf(a), 0), on(&q, 1.36f + .84f * cosf(b), 1.18f + .7f * sinf(b), 0), .12f * size, .12f * size, 7, k % 4 == 1 ? GILDEDGE : CHINABLUE);
    }
    // Gold stars, all the way round the blue bit
    int first = nv;
    for (int k = 0; k < 9; k++) {
        float a = 2 * PI * k / 9 + .35f;
        if (fabsf(remainderf(a - PI, 2 * PI)) < .3f)
            continue;
        V m = on(&q, 1.63f * sinf(a), 1.3f, 1.63f * cosf(a));
        for (int i = 0; i < 5; i++) {
            float b = i * 2 * PI / 5, u = .17f, w = .068f;
#define STARPOINT(ang, r) on(&q, 1.63f * sinf(a) + (r) * sinf(ang) * cosf(a), 1.3f + (r) * cosf(ang), 1.63f * cosf(a) - (r) * sinf(ang) * sinf(a))
            V tip = STARPOINT(b, u), l = STARPOINT(b - PI / 5, w), r = STARPOINT(b + PI / 5, w);
            tri(m, l, tip, 0xffe07a);
            tri(m, tip, r, 0xffd45e);
#undef STARPOINT
        }
    }
    aglow(first);
    // The round door, and a window on each side
    for (int k = 0; k < 14; k++) {
        float a = 2 * PI * k / 14, b = 2 * PI * (k + 1) / 14;
        tri(on(&q, 0, .82f, -1.67f), on(&q, .46f * sinf(a), .82f + .5f * cosf(a), -1.62f), on(&q, .46f * sinf(b), .82f + .5f * cosf(b), -1.62f), k % 2 ? 0x4f8f7c : 0x478471);
        limb(on(&q, .48f * sinf(a), .82f + .52f * cosf(a), -1.63f), on(&q, .48f * sinf(b), .82f + .52f * cosf(b), -1.63f), .05f * size, .05f * size, 5, GILDEDGE);
    }
    ball(on(&q, .26f, .8f, -1.71f), .05f * size, GILDEDGE);
    for (int s = -1; s <= 1; s += 2) {
        float a = PI + .78f * s, x = 1.6f * sinf(a), z = 1.6f * cosf(a);
        first = nv;
        for (int k = 0; k < 10; k++) {
            float b = 2 * PI * k / 10, c = 2 * PI * (k + 1) / 10;
            tri(on(&q, x * 1.04f, .98f, z * 1.04f), on(&q, x * 1.03f + .25f * sinf(b) * cosf(a), .98f + .25f * cosf(b), z * 1.03f - .25f * sinf(b) * sinf(a)), on(&q, x * 1.03f + .25f * sinf(c) * cosf(a), .98f + .25f * cosf(c), z * 1.03f - .25f * sinf(c) * sinf(a)), 0xffdf96);
        }
        aglow(first);
        for (int k = 0; k < 10; k++) {
            float b = 2 * PI * k / 10, c = 2 * PI * (k + 1) / 10;
            limb(on(&q, x * 1.04f + .27f * sinf(b) * cosf(a), .98f + .27f * cosf(b), z * 1.04f - .27f * sinf(b) * sinf(a)), on(&q, x * 1.04f + .27f * sinf(c) * cosf(a), .98f + .27f * cosf(c), z * 1.04f - .27f * sinf(c) * sinf(a)), .035f * size, .035f * size, 4, GILDEDGE);
        }
    }
    first = nv;
    for (int i = 0; i < 5; i++) { // Steam, out of the spout
        float u = fmodf(t * .35f + i / 5.f, 1);
        V m = spout[3];
        ball((V){m.x - .5f * u * q.c * size + .12f * sinf(t * 2 + i), m.y + 1.3f * u * size, m.z + .5f * u * q.s * size}, (.1f + .2f * u) * (u > .8f ? (1 - u) * 5 : 1) * size, STEAMY);
    }
    for (int i = 0; i < 6; i++) { // And something warm underneath, which is what's doing it
        float a = i * PI / 3 + t * .6f;
        taper(at.x + .5f * size * sinf(a), at.y - .2f * size - .05f * sinf(t * 7 + i), at.z + .5f * size * cosf(a), .02f, .13f * size, .2f * size, 5, i % 2 ? 0xffb45c : 0xffe07a);
    }
    aglow(first);
}

// ---- On the first isle
static float potBob(float t) {
    return .16f + .05f * sinf(t * 1.1f);
}
// The house, whichever way it's dressed. True when the cozy's still on.
bool cozyOn(const Game *g) {
    return potScene(g) ? g->teapot.page < 4 : !(g->p.teapot & KETTLE_ON);
}
void isleTeapot(const Game *g, float t) {
    const float x = isleRocks[0].x, z = isleRocks[0].z;
    const Save *p = &g->p;
    if (!cozyOn(g)) {
        flyingTeapot((V){x, potBob(t), z}, 1.02f, 0, .02f * sinf(t * .7f), t, 1);
        contact(STARLESS, x, z, 1.5f, 1.5f, 120);
        glowPool(STARLESS, x, z - 2, 3.4f, 110, 0xffd98a);
        // The little step
        box3(-4.6f, 0, 4.35f, .36f, .16f, .22f, 0xb9783f);
        box3(-4.35f, .16f, 4.55f, .3f, .16f, .2f, 0xd9a05c);
    } else {
        if (p->teapot & ASKED_POT)
            box3(-4.6f, 0, 4.35f, .36f, .16f, .22f, 0xb9783f);
        if (potScene(g)) { // Puffing out of every seam
            int first = nv, page = g->teapot.page;
            for (int i = 0; i < 8 * page; i++) {
                float u = fmodf(speck(i) + t * (.3f + .2f * page), 1), a = i * 2.4f, r = 1.7f + .8f * u;
                ball((V){x + r * sinf(a), .4f + 2.4f * u, z + r * cosf(a)}, .1f + .2f * u * (1 - u) * page, STEAMY);
            }
            aglow(first);
        }
    }
    if (!(p->teapot & ASKED_POT))
        return;
    for (int i = 0; i < TEA_BALLS; i++) { // Tea, about the size of a melon
        const Site *s = sites + TEA_BALL + i;
        if (!teapotOpen(p, TEA_BALL + i) || !inView(s->x, s->z, 1.5f))
            continue;
        float y = 2.45f + .12f * sinf(t * 1.4f + i * 2), w = .04f * sinf(t * 3 + i);
        int first = nv;
        limb((V){s->x - .12f - w, y - .1f, s->z}, (V){s->x + .12f + w, y + .1f, s->z}, .27f + w, .27f - w, 11, 0xc9803f);
        ball((V){s->x - .1f, y + .13f, s->z - .24f}, .07f, 0xffe6c0);
        for (int k = 0; k < 3; k++) {
            float a = t * .9f + k * 2.1f;
            ball((V){s->x + .52f * sinf(a), y + .1f * sinf(a * 2), s->z + .52f * cosf(a)}, .06f + .015f * k, 0xe8a25c);
        }
        aglow(first);
        glowPool(STARLESS, s->x, s->z, 1.6f, 90, 0xffc98a);
    }
    if (g->teapot.splash) {
        float u = 1 - g->teapot.splash / 40.f;
        for (int i = 0; i < 9; i++)
            ball((V){g->p.x + (.3f + .7f * u) * sinf(i * .7f), 2.4f + .5f * u - 1.2f * u * u, g->p.z + (.3f + .7f * u) * cosf(i * .7f)}, .06f * (1 - u) + .01f, 0xe8a25c);
    }
    if (teapotOpen(p, TEA_LEAF)) { // As big as a blanket
        const Site *s = sites + TEA_LEAF;
        const float n = 6;
        for (int i = 0; i < n; i++) {
            float a = i / n, b = (i + 1) / n, wa = .62f * sinf(PI * powf(a, .8f)), wb = .62f * sinf(PI * powf(b, .8f)), xa = s->x - .9f + 1.8f * a, xb = s->x - .9f + 1.8f * b, ya = .1f + .16f * a * a, yb = .1f + .16f * b * b;
            for (int k = -1; k <= 1; k += 2) {
                V e = {xa, ya, s->z + .3f}, f = {xb, yb, s->z + .3f}, u = {xa, ya + .16f, s->z + .3f + wa * k}, v = {xb, yb + .16f, s->z + .3f + wb * k};
                quad(e, f, v, u, i % 2 ? 0x7cc46a : 0x6fb85e);
                u.y -= .045f, v.y -= .045f, e.y -= .045f, f.y -= .045f; // The underneath
                quad(u, v, f, e, 0x57984c);
            }
            limb((V){xa, ya, s->z + .3f}, (V){xb, yb, s->z + .3f}, .03f, .03f, 4, 0xbfe6a0);
        }
        limb((V){s->x - .9f, .1f, s->z + .3f}, (V){s->x - 1.25f, .22f, s->z + .3f}, .035f, .045f, 5, 0x57984c);
    }
    if (teapotOpen(p, POT_SPARK)) {
        int first = nv;
        for (int i = 0; i < 10; i++) {
            float a = i * PI / 5, r = i % 2 ? .1f : .22f + .02f * sinf(t * 5), b = a + PI / 5, q = i % 2 ? .22f + .02f * sinf(t * 5) : .1f;
            tri((V){.6f, 1.15f, 15.92f}, (V){.6f + r * sinf(a), 1.15f + r * cosf(a), 15.94f}, (V){.6f + q * sinf(b), 1.15f + q * cosf(b), 15.94f}, 0xffd45e);
        }
        aglow(first);
        glowPool(STARLESS, .6f, 15.4f, 1.8f, 130, 0xffe9a0);
    }
    if ((p->teapot & FOUND_FIFTH) && (!(p->teapot & FIFTH_UP) || g->teapot.rising)) { // Number five, next to Nought, and then not
        float u = g->teapot.rising ? 1 - g->teapot.rising / (float)RISING_TICKS : 0;
        V m = {sites[NOUGHT].x + 1.15f + .7f * sinf(7 * u), 1.9f + 28 * u * u + .06f * sinf(t * 3), sites[NOUGHT].z + .3f};
        fifthStar(m, .42f + .1f * u, atan2f(eye.x - m.x, eye.z - m.z), .15f * sinf(t * 3), 1, t);
        if (u > 0) {
            int first = nv;
            for (int i = 0; i < 12; i++) {
                float v = fmodf(speck(i) + t * .5f, 1);
                ball((V){m.x + .4f * sinf(i * 2.4f), m.y - 3 * v, m.z + .4f * cosf(i * 2.4f)}, .05f * (1 - v), 0xfff0a4);
            }
            aglow(first);
        }
    }
}

// ---- The way across. All of it's a long way up, so that nothing else is in the picture.
static const float ALOFT = 90, WIDE_SKY = 4.4f, HIGH_SKY = 4, PER_TICK = .16f;
static V skyAt(float x, float y, float ahead) {
    return (V){x * WIDE_SKY, ALOFT + y * HIGH_SKY, ahead};
}
static void puffRing(V m, float r, bool caught, float t, int k) {
    int first = nv;
    float swell = caught ? 1.25f : 1 + .03f * sinf(t * 3 + k);
    for (int i = 0; i < 14; i++) {
        float a = 2 * PI * i / 14 + t * .25f;
        ball((V){m.x + r * swell * sinf(a), m.y + r * swell * cosf(a), m.z + .08f * sinf(a * 3 + t)}, .27f + .05f * (i % 3), caught ? 0xffe9a0 : i % 2 ? 0xfffaf0 : 0xd8d2ff);
    }
    aglow(first);
}
static void sheepBody(V m, float face, float size, int legs, float trot, bool cross, Color wool);
static void flight(const Game *g, float t) {
    const TeapotTrip *f = &g->teapot;
    float gone = renderTravel(f->gone);
    V pot = skyAt(f->x, f->y, 0);
    pot.y -= .85f;
    flyingTeapot(pot, .62f, PI / 2, 0, t, 0);
    if (g->p.teapot & FOUND_FIFTH && !(g->p.teapot & FIFTH_UP)) // It wants to steer
        fifthStar((V){pot.x, pot.y + 2, pot.z}, .3f, PI, .3f * sinf(t * 4), 1, t);
    for (int k = POT_RINGS - 1; k >= 0; k--) {
        float ahead = (ringTick(k) - gone) * PER_TICK;
        if (ahead < -5 || ahead > 62)
            continue;
        Point r = steamRing(k);
        puffRing(skyAt(r.x, r.z, ahead), 1.5f, f->through >> k & 1, t, k);
    }
    for (int k = 0; k < FLIGHT_SHEEP; k++) {
        float ahead = (skySheepTick(k) - gone) * PER_TICK;
        if (ahead < -5 || ahead > 62)
            continue;
        Point s = skySheep(k, gone);
        V m = skyAt(s.x, s.z, ahead);
        m.y -= .6f;
        sheepBody(m, PI + .4f * sinf(t + k), 1.15f, 4, t * 9 + k, false, FLEECE);
    }
    for (int i = 0; i < 26; i++) { // Bits of cloud, to go fast past
        float ahead = 62 * fmodf(speck(i) + 1 - fmodf(gone * PER_TICK / 62 * (1 + .2f * speck(i + 9)), 1), 1) - 4, side = i % 2 ? 1 : -1;
        V m = {side * (7 + 9 * speck(i + 40)), ALOFT - 7 + 13 * speck(i + 80), ahead};
        for (int k = 0; k < 3; k++)
            ball((V){m.x + .7f * (k - 1), m.y + (k == 1 ? .2f : 0), m.z}, .5f + .22f * (k == 1), k == 1 ? 0xb9b2ea : 0x8f88cc);
    }
    // Where it's going, getting bigger
    float ahead = (FLIGHT_LONG - gone) * PER_TICK + 9, r = f->to != STARLESS ? 6.5f : 4.6f;
    if (ahead < 88) {
        V m = {0, ALOFT - 5.4f, ahead};
        taper(m.x, m.y - .5f, m.z, r * .96f, r, .5f, 20, ROCKMOSS);
        taper(m.x, m.y - 2.4f, m.z, r * .55f, r * .96f, 1.9f, 16, 0x6b5a86);
        taper(m.x, m.y - 6, m.z, .1f, r * .55f, 3.6f, 14, 0x43396a);
        if (f->to != STARLESS) {
            for (int k = 0; k < 6; k++)
                sheepBody((V){-3 + 1.2f * k, m.y, m.z - 2.6f + .6f * (k % 2)}, k * 1.3f, .7f, 4, t * 2 + k, false, FLEECE);
            taper(-3.6f, m.y, m.z + 1, 1.5f, 1.5f, .1f, 12, HUTCREAM);
            taper(-3.6f, m.y + .9f, m.z + 1, 1.7f, .1f, 1, 12, HUTRED);
        } else
            for (int k = 0; k < 6; k++) // The cozy, still up there, having a lovely time
                taper(-1.2f, m.y + 1.2f + .4f * k + .1f * sinf(t), m.z, 1.35f - .19f * k, 1.35f - .19f * (k + 1), .4f, 14, (Color[]){HUTRED, HUTCREAM, 0x4f8fc4}[k % 3]);
    }
}
bool teapotCamera(const Game *g) {
    static const float shot[POT_PAGES][6] = {{-5.9f, 1.5f, 1.6f, -3.9f, .9f, 5}, {-7, 1.1f, 2.2f, -3.4f, 1.2f, 5.6f}, {.4f, 2.5f, .1f, -3.5f, 1.7f, 6}, {-6.6f, 1.7f, -3.6f, -3.6f, 1.55f, 6}, {-1.9f, 1.6f, .2f, -3.5f, 1.4f, 6}};
    if (potFlying(g)) {
        const TeapotTrip *f = &g->teapot;
        float baa = renderRecovery(f->baa);
        float shake = baa && (!TOUCH_UI || !g->opt.steady) ? .1f * sinf(baa * .9f) * baa / BAA : 0;
        eye = (V){f->x * WIDE_SKY * .72f + shake, ALOFT + f->y * HIGH_SKY * .72f + 1, -8.4f};
        yaw = .05f * f->x;
        pitch = .05f - .05f * f->y;
        return true;
    }
    if (g->page == TALK && (g->dialog == MIZZLE || g->dialog == RUMBLE || (g->dialog >= FOLD_SHEEP && g->dialog < FOLD_SHEEP + CLOUD_SHEEP))) {
        bool person = g->dialog == MIZZLE, small = g->dialog == RUMBLE;
        const CloudSheep *f = g->teapot.sheep + (person || small ? 0 : g->dialog - FOLD_SHEEP);
        Point s = person ? (Point){-6.3f, 1.8f} : small ? (Point){4.3f, 1.2f} : g->teapot.grazing ? (Point){f->x, f->z} : sheepStand(g->dialog - FOLD_SHEEP);
        float viewing = atan2f(s.x - g->p.x, s.z - g->p.z), r = person ? 1.9f : small ? 1.75f : 2.1f;
        for (int i = 0; i < 6; i++) { // Over a shoulder, whichever has more room
            float a = viewing + (i % 2 ? -1 : 1) * (.5f + .3f * (i / 2)), x = s.x - r * sinf(a), z = s.z - r * cosf(a);
            if (halfwaySolid(x, z, .25f, 1) && i < 5)
                continue;
            eye = (V){x, person ? 1.55f : small ? 1.05f : 1.2f, z};
            yaw = a;
            pitch = person ? .3f : small ? .45f : .42f;
            return true;
        }
    }
    if (!potScene(g))
        return false;
    const float *s = shot[(int)clamp(g->teapot.page - 1, 0, POT_PAGES - 1)];
    float rattle = g->teapot.page == 2 || g->teapot.page == 3 ? .015f * sinf(renderPose(g) * DT * 31) : 0;
    eye = (V){s[0] + rattle, s[1], s[2]};
    yaw = atan2f(s[3] - s[0], s[5] - s[2]);
    pitch = atan2f(s[1] - s[4], dist(s[3] - s[0], s[5] - s[2]));
    return true;
}
void flightPanel(const Game *g) {
    const TeapotTrip *f = &g->teapot;
    int best = bestRings(&g->p);
    panel(16, 12, 440, 54);
    for (int k = 0; k < POT_RINGS; k++)
        icon(30 + 35 * k, 27, 24, f->through >> k & 1 ? I_SUN : I_MOON, f->through >> k & 1 ? GOLD : f->gone > ringTick(k) ? 0x3f3a5c : MUTED);
    panel(500, 12, 124, 78);
    label(-562, 18, 1, TEAL, "%d", f->rings);
    label(-562, 60, 0, best ? CREAM : MUTED, best ? "Best  %d" : "Rings", best);
    panel(16, TOUCH_UI?365:414, 608, TOUCH_UI?43:54);
    label(-320, TOUCH_UI?374:420, 0, f->baa ? GOLD : CREAM, "%s", f->baa ? "Boing!  'Baa.'  Sorry!" : f->gone < 150 ? "Steer through the rings of steam. You can't crash. Sheep are soft." : f->to == HALFWAY ? "On the way to Halfway Rock" : f->to == DRIP_END ? "On the way to Drip End. Mind the drips" : f->to == DAWDLE ? "On the way to Dawdle. There's no hurry" : f->to == TOPSY ? "On the way to Topsy. Hold on to your hat" : f->to == UM ? "On the way to... um" : "On the way back to Nought's");
    if (TOUCH_UI) {
        int text=TOUCH_MOVE_RIGHT?316:16;
        touchBox(text,414,308,60,9,INK,235);
        label(-text-154,432,0,CREAM,"%s",TOUCH_MOVE_RIGHT?"Drag on the right to steer":"Drag on the left to steer");
        touchButton(TOUCH_MOVE_RIGHT?16:330,414,294,60,"Let the teapot do it",B);
    } else label(-320,443,0,MUTED,"D-pad or stick   Steer          B   Let the teapot do it");
}

// ---- Halfway Rock, which stays where it is
static void arrow(float y, float face, Color c, int k) {
    const HalfRock *r = halfRocks + 1;
    float s = sinf(face), q = cosf(face);
#define ARROW(u, v, w) ((V){r->x + (u) * s + (w) * q, y + (v), r->z + (u) * q - (w) * s})
    for (int side = -1; side <= 1; side += 2) {
        float w = .05f * side;
        V a = ARROW(-.35f, -.17f, w), b = ARROW(.85f, -.17f, w), d = ARROW(.85f, .17f, w), e = ARROW(-.35f, .17f, w), tip = ARROW(1.2f, 0, w), l = ARROW(.85f, -.3f, w), h = ARROW(.85f, .3f, w);
        if (side > 0) {
            quad(a, b, d, e, c), tri(l, tip, h, c);
        } else {
            quad(e, d, b, a, shade(c, .8f)), tri(h, tip, l, shade(c, .8f));
        }
        limb(ARROW(-.2f, -.13f + .02f * k, w * 1.5f), ARROW(.8f, .13f, w * 1.5f), .028f, .028f, 4, HUTRED);
        limb(ARROW(-.2f, .13f, w * 1.5f), ARROW(.8f, -.13f + .02f * k, w * 1.5f), .028f, .028f, 4, HUTRED);
    }
    limb(ARROW(-.35f, .17f, 0), ARROW(.85f, .17f, 0), .05f, .05f, 4, shade(c, 1.06f));
    limb(ARROW(-.35f, -.17f, 0), ARROW(.85f, -.17f, 0), .05f, .05f, 4, shade(c, .7f));
#undef ARROW
}
static const float arrowWay[4] = {2.5f, -1.2f, .5f, -2.5f};
static void goldStar(int k) { // Stuck over the crosses by somebody with five points
    const HalfRock *r = halfRocks + 1;
    float s = sinf(arrowWay[k]), q = cosf(arrowWay[k]), y = 1.25f + .44f * k;
    for (int side = -1; side <= 1; side += 2) {
        float w = .13f * side;
        V m = {r->x + .3f * s + w * q, y, r->z + .3f * q - w * s}, at[10];
        for (int i = 0; i < 10; i++) {
            float a = i * PI / 5, d = i % 2 ? .13f : .29f;
            at[i] = (V){m.x + d * sinf(a) * s, m.y + d * cosf(a), m.z + d * sinf(a) * q};
        }
        for (int i = 0; i < 10; i++) {
            Color c = shade(GILDEDGE, i % 2 ? 1.12f : .96f);
            side > 0 ? tri(m, at[(i + 1) % 10], at[i], c) : tri(m, at[i], at[(i + 1) % 10], c);
        }
    }
}
void halfwayGround(void) {
    static const Islet stone = {0, 0, HALF_ROUND};
    skyStone(&stone, 11, halfwaySolid);
    // The fold
    enum { POSTS = 24 };
    V last = {0, 0, 0};
    bool joined = false;
    for (int i = 0; i <= POSTS; i++) {
        float gap = .38f, a = PI + gap + (2 * PI - 2 * gap) * i / POSTS;
        V m = {FOLD_ROUND * sinf(a), 0, FOLD_Z + FOLD_ROUND * cosf(a)};
        bool end = i == 0 || i == POSTS;
        limb(m, (V){m.x, end ? 1.15f : .82f, m.z}, end ? .09f : .06f, end ? .075f : .045f, 6, end ? 0xb8a8e4 : CROOKWOOD);
        if (end)
            ball((V){m.x, 1.2f, m.z}, .1f, GILDEDGE);
        if (joined)
            for (int k = 0; k < 2; k++)
                limb((V){last.x, .34f + .3f * k, last.z}, (V){m.x, .34f + .3f * k, m.z}, .032f, .032f, 4, 0xb0a0de);
        last = m;
        joined = true;
    }
    { // It used to be an umbrella
        const HalfRock *r = halfRocks;
        taper(r->x, 0, r->z, 1.55f, 1.5f, 1.55f, 14, 0xe9dcc6);
        for (int k = 0; k < 14; k++) {
            float a = 2 * PI * k / 14, b = 2 * PI * (k + 1) / 14;
            Color c = k % 2 ? HUTRED : HUTCREAM;
            V top = {r->x, 3.1f, r->z}, p = {r->x + 1.3f * sinf(a), 2.55f, r->z + 1.3f * cosf(a)}, q = {r->x + 1.3f * sinf(b), 2.55f, r->z + 1.3f * cosf(b)}, u = {r->x + 2.25f * sinf(a), 1.45f, r->z + 2.25f * cosf(a)}, v = {r->x + 2.25f * sinf(b), 1.45f, r->z + 2.25f * cosf(b)}, m = {r->x + 2.0f * sinf((a + b) / 2), 1.62f, r->z + 2.0f * cosf((a + b) / 2)};
            tri(top, p, q, shade(c, 1.05f));
            quad(p, u, m, q, c);
            tri(q, m, v, shade(c, .95f));
            limb(top, p, .025f, .025f, 4, 0x6b5a86);
            limb(p, u, .025f, .02f, 4, 0x6b5a86);
            ball(u, .05f, GILDEDGE);
        }
        limb((V){r->x, 3.05f, r->z}, (V){r->x, 3.7f, r->z}, .06f, .03f, 6, 0x6b5a86);
        Face front = {r->x, r->z - 1.53f, 0, -1};
        lancet(&front, 0, 0, .06f, .42f, 1.1f, false, 0x6b5a86);
        lancet(&front, 0, 0, .1f, .34f, 1.02f, false, 0x7fa9d8);
        slab(&front, 0, 1.3f, .7f, .66f, .2f, .04f, HUTCREAM);
        for (int k = 0; k < 5; k++)
            slab(&front, -.44f + .22f * k, 1.36f, .75f, .06f, .035f, .02f, NIGHTINK);
        ball(upon(&front, .22f, .55f, .16f), .045f, GILDEDGE);
        for (int k = 0; k < 6; k++) { // Six little woolly blankets
            float x = r->x + 1.3f + .36f * k, y = 1.35f - .1f * sinf(PI * k / 5);
            quad((V){x - .14f, y, r->z - 2.1f}, (V){x + .14f, y, r->z - 2.1f}, (V){x + .14f, y - .36f, r->z - 2.1f}, (V){x - .14f, y - .36f, r->z - 2.1f}, gay[k]);
            quad((V){x + .14f, y, r->z - 2.05f}, (V){x - .14f, y, r->z - 2.05f}, (V){x - .14f, y - .36f, r->z - 2.05f}, (V){x + .14f, y - .36f, r->z - 2.05f}, shade(gay[k], .85f));
        }
        limb((V){r->x + 1.05f, 1.4f, r->z - 2.1f}, (V){r->x + 2.2f, 1.27f, r->z - 2.1f}, .015f, .015f, 3, HUTCREAM);
        limb((V){r->x + 2.2f, 1.27f, r->z - 2.1f}, (V){r->x + 3.4f, 1.4f, r->z - 2.1f}, .015f, .015f, 3, HUTCREAM);
        limb((V){r->x + 3.4f, 0, r->z - 2.1f}, (V){r->x + 3.4f, 1.45f, r->z - 2.1f}, .05f, .035f, 5, CROOKWOOD);
    }
    { // The signpost
        const HalfRock *r = halfRocks + 1;
        limb((V){r->x, 0, r->z}, (V){r->x + .06f, 3, r->z}, .13f, .09f, 8, 0x8f7fc0);
        ball((V){r->x + .06f, 3.05f, r->z}, .14f, GILDEDGE);
        for (int i = 0; i < 5; i++)
            taper(r->x + .3f * sinf(i * 1.257f), 0, r->z + .3f * cosf(i * 1.257f), .15f, .09f, .15f, 6, 0x7a6b9e);
        for (int k = 0; k < 4; k++)
            arrow(1.25f + .44f * k, arrowWay[k], (Color[]){0xf0dcb0, 0xbfe0ea, 0xe8c6dc, 0xcfe6b8}[k], k);
    }
    { // The well
        const HalfRock *r = halfRocks + 3;
        for (int j = 0; j < 3; j++)
            for (int i = 0; i < 11; i++) {
                float a = 2 * PI * (i + .5f * (j % 2)) / 11;
                box3(r->x + .92f * sinf(a), .28f * j, r->z + .92f * cosf(a), .2f, .26f, .16f, shade(0x9b92c4, .84f + .28f * speck(i + 11 * j)));
            }
        int first = nv;
        taper(r->x, .62f, r->z, .84f, .84f, .03f, 14, 0x9fdcff);
        aglow(first);
        for (int k = -1; k <= 1; k += 2)
            limb((V){r->x + 1.02f * k, 0, r->z}, (V){r->x + 1.02f * k, 1.7f, r->z}, .07f, .06f, 6, CROOKWOOD);
        limb((V){r->x - 1.1f, 1.68f, r->z}, (V){r->x + 1.1f, 1.68f, r->z}, .06f, .06f, 6, CROOKWOOD);
    }
    limb((V){halfRocks[4].x, 0, halfRocks[4].z}, (V){halfRocks[4].x + .1f, 1.5f, halfRocks[4].z}, .17f, .11f, 8, 0xf2e6d8);
    taper(halfRocks[4].x + .1f, 1.4f, halfRocks[4].z, .75f, .55f, .22f, 12, 0x8f62bc);
    taper(halfRocks[4].x + .1f, 1.62f, halfRocks[4].z, .55f, .1f, .3f, 12, 0xb27adf);
    for (int h = 5; h < 7; h++) // Somebody's been shearing
        for (int i = 0; i < 6; i++) {
            float a = i * 1.05f, r = i ? .42f : 0;
            ball((V){halfRocks[h].x + r * sinf(a), .3f + (i ? 0 : .32f), halfRocks[h].z + r * cosf(a)}, .4f - .03f * (i % 3), i % 2 ? FLEECE : FLEECEDIM);
        }
    // Mind the edge. Round stones, all the way
    for (int i = 0; i < 40; i++) {
        float a = 2 * PI * i / 40 + .05f * speck(i), r = HALF_ROUND - .12f;
        taper(r * sinf(a), 0, r * cosf(a), .34f + .1f * speck(i + 3), .16f, .24f + .2f * speck(i + 7), 6, i % 5 ? 0x7a6b9e : 0x9a8cc4);
    }
    static const float far[][4] = {{-34, 9, 22, 5}, {-20, -8, 40, 4}, {14, 13, 46, 5}, {36, -2, 26, 4.6f}, {34, 8, -14, 4}, {-37, -4, -12, 4.4f}};
    for (int i = 0; i < COUNT(far); i++) {
        float x = far[i][0], y = far[i][1], z = far[i][2], r = far[i][3];
        taper(x, y, z, r, r * .94f, .5f, 11, 0x4b6f94);
        taper(x, y - 2.2f, z, r * .55f, r, 2.2f, 11, 0x40386c);
        taper(x, y - 6, z, .1f, r * .55f, 3.8f, 11, 0x332d5c);
    }
}
static void sheepBody(V m, float face, float size, int legs, float trot, bool cross, Color wool) {
    float s = sinf(face), c = cosf(face);
#define SHEEP(u, v, w) ((V){m.x + ((u) * c + (w) * s) * size, m.y + (v) * size, m.z + (-(u) * s + (w) * c) * size})
    static const float puff[][4] = {{0, .62f, 0, .36f}, {.17f, .66f, .2f, .25f}, {-.17f, .66f, .2f, .25f}, {.18f, .64f, -.2f, .26f}, {-.18f, .64f, -.2f, .26f}, {0, .8f, .04f, .27f}, {0, .66f, -.38f, .2f}};
    for (int i = 0; i < COUNT(puff); i++)
        ball(SHEEP(puff[i][0], puff[i][1] + .012f * sinf(trot + i), puff[i][2]), puff[i][3] * size, i % 3 == 1 ? shade(wool, .94f) : wool);
    ball(SHEEP(0, .74f, -.56f), .1f * size, wool);
    static const float foot[5][2] = {{.16f, .2f}, {-.16f, .2f}, {.16f, -.22f}, {-.16f, -.22f}, {0, .02f}};
    for (int i = 0; i < legs; i++) {
        float kick = .07f * sinf(trot + (i == 0 || i == 3 ? 0 : PI));
        limb(SHEEP(foot[i][0], .42f, foot[i][1]), SHEEP(foot[i][0], .02f, foot[i][1] + kick), .055f * size, .045f * size, 5, i == 4 ? 0xffd45e : SHEEPFACE);
    }
    limb(SHEEP(0, .86f, .36f), SHEEP(0, .76f, .66f), .15f * size, .1f * size, 8, SHEEPFACE);
    ball(SHEEP(0, .98f, .4f), .14f * size, wool);
    for (int e = -1; e <= 1; e += 2) {
        limb(SHEEP(.12f * e, .9f, .4f), SHEEP(.31f * e, .84f, .36f), .055f * size, .02f * size, 5, SHEEPFACE);
        ball(SHEEP(.1f * e, .86f, .57f), .035f * size, 0xffffff);
        ball(SHEEP(.105f * e, .86f, .6f), .02f * size, NIGHTINK);
        if (cross)
            ball(SHEEP(.12f * e, .77f, .6f), .035f * size, 0xff9a8a);
    }
#undef SHEEP
}
static void rumble(const Game *g, float t) {
    const Site *s = sites + RUMBLE;
    V m = {4.3f, .52f + .03f * sinf(t * 1.2f), 1.2f};
    if (!inView(m.x, m.z, 1.5f))
        return;
    float face = atan2f(g->p.x - m.x, g->p.z - m.z), c = cosf(face), q = sinf(face), grr = g->teapot.rumble ? .02f * sinf(t * 40) : 0;
    static const float puff[][4] = {{0, 0, 0, .32f}, {.27f, -.05f, 0, .24f}, {-.27f, -.05f, 0, .24f}, {.13f, .18f, -.03f, .24f}, {-.14f, .16f, -.03f, .23f}};
    for (int i = 0; i < COUNT(puff); i++)
        ball((V){m.x + puff[i][0] * c + grr, m.y + puff[i][1], m.z - puff[i][0] * q}, puff[i][3], i > 2 ? 0x7f86b4 : 0x656c9c);
    for (int e = -1; e <= 1; e += 2) { // One ear up, one ear down
        V ear = {m.x + .16f * e * c, m.y + .3f, m.z - .16f * e * q};
        limb(ear, (V){ear.x + .1f * e * c, ear.y + (e > 0 ? .24f : .02f), ear.z - .1f * e * q}, .07f, .03f, 5, 0x565c8a);
        ball((V){m.x + .1f * e * c + .29f * q, m.y + .05f, m.z - .1f * e * q + .29f * c}, .05f, 0xffffff);
        ball((V){m.x + .1f * e * c + .33f * q, m.y + .05f, m.z - .1f * e * q + .33f * c}, .027f, NIGHTINK);
    }
    ball((V){m.x + .34f * q, m.y - .07f, m.z + .34f * c}, .05f, NIGHTINK);
    if (g->teapot.rumble > 50) {
        int first = nv;
        V a = {m.x, m.y - .3f, m.z}, b = {m.x + .12f, m.y - .38f, m.z}, d = {m.x - .05f, m.y - .42f, m.z}, e = {m.x + .06f, m.y - .52f, m.z};
        limb(a, b, .03f, .03f, 4, 0xfff0a4), limb(b, d, .03f, .03f, 4, 0xfff0a4), limb(d, e, .03f, .01f, 4, 0xfff0a4);
        aglow(first);
        glowPool(HALFWAY, m.x, m.z, 2, 150, 0xfff0a4);
    }
    contact(HALFWAY, s->x + .7f, s->z + .6f, .5f, .4f, 110);
    stats.actors++;
}
void halfwayScene(const Game *g) {
    float t = renderPose(g) * DT;
    if (potFlying(g)) {
        flight(g, t);
        return;
    }
    const Save *p = &g->p;
    const TeapotTrip *f = &g->teapot;
    bool found = p->teapot & FOUND_FIFTH;
    flyingTeapot((V){halfRocks[2].x, potBob(t), halfRocks[2].z}, .86f, PI, .02f * sinf(t * .7f), t, 1);
    contact(HALFWAY, halfRocks[2].x, halfRocks[2].z, 1.3f, 1.3f, 120);
    glowPool(HALFWAY, 0, -9.8f, 3, 110, 0xffd98a);
    if (g->p.wave & SIXTH_UP)
        goldStar(1);
    bool out = g->page == TALK && g->dialog == FOLD_SHEEP + FIFTH_SHEEP; // Just this minute
    if (out && found) {
        Point s = sheepStand(FIFTH_SHEEP);
        fifthStar((V){s.x, .98f + .05f * sinf(t * 4), s.z}, .4f, atan2f(eye.x - s.x, eye.z - s.z), .2f * sinf(t * 4), 1, t);
    } else if (found && !(p->teapot & FIFTH_UP)) { // Number five, in the best seat
        V m = {halfRocks[2].x, 3 + .06f * sinf(t * 3), halfRocks[2].z};
        fifthStar(m, .42f, atan2f(p->x - m.x, p->z - m.z), .15f * sinf(t * 3), 1, t);
    }
    figure(g, mizzleLook, (V){-6.3f, 0, 1.8f}, 2.4f, 5, 176);
    { // The crook. Somebody has to hold it
        limb((V){-5.75f, 0, 1.5f}, (V){-5.75f, 1.75f, 1.5f}, .035f, .03f, 5, 0xb9783f);
        for (int k = 0; k < 5; k++) {
            float a = k * .75f, b = a + .75f;
            limb((V){-5.6f - .15f * cosf(a), 1.75f + .15f * sinf(a), 1.5f}, (V){-5.6f - .15f * cosf(b), 1.75f + .15f * sinf(b), 1.5f}, .028f, .028f, 5, 0xb9783f);
        }
    }
    rumble(g, t);
    for (int k = 0; k < CLOUD_SHEEP; k++) {
        const CloudSheep *s = f->sheep + k;
        Point at = f->grazing ? (Point){s->x, s->z} : sheepStand(k);
        if (k == FIFTH_SHEEP && found) {
            if (p->teapot & SHEEP_HOME) { // The suit
                Point m = sheepStand(k);
                for (int i = 0; i < 3; i++)
                    taper(m.x, .08f * i, m.z, .3f - .05f * i, .28f - .05f * i, .08f, 9, i % 2 ? FLEECEDIM : FLEECE);
            }
            continue;
        }
        if (!inView(at.x, at.z, 1.2f))
            continue;
        float pace = dist(s->vx, s->vz), hop = s->hop ? .22f * sinf(PI * (1 - s->hop / 24.f)) : 0;
        bool laughing = k == FIFTH_SHEEP;
        sheepBody((V){at.x, hop + .02f * sinf(t * 1.3f + k), at.z}, f->grazing ? s->face : PI, 1 + .05f * (k % 3), laughing ? 5 : 4, pace > .3f ? t * 11 + k : .25f * sinf(t * .7f + k), laughing, k % 3 == 2 ? 0xe8e4fb : FLEECE);
        contact(HALFWAY, at.x, at.z, .38f, .46f, 110);
        stats.actors++;
    }
    { // Up it goes
        const HalfRock *w = halfRocks + 3;
        int first = nv;
        for (int i = 0; i < 16; i++) {
            float v = fmodf(speck(i) + t * (.35f + .2f * speck(i + 20)), 1), a = i * 2.4f, r = .15f + .55f * speck(i + 40);
            limb((V){w->x + r * sinf(a), .7f + 3.2f * v, w->z + r * cosf(a)}, (V){w->x + r * sinf(a), .84f + 3.2f * v, w->z + r * cosf(a)}, .018f * (1 - v * v), .006f, 4, 0x9fdcff);
        }
        for (int i = 0; i < 20; i++) { // Dust, going up. It's in no hurry
            float v = fmodf(speck(i) + t * (.02f + .02f * speck(i + 60)), 1);
            ball((V){p->x - 9 + 18 * speck(i + 20) + .3f * sinf(t * .6f + i), -2.5f + 8 * v, p->z - 5 + 16 * speck(i + 40)}, .024f, i % 3 ? 0xcfc8ff : 0xfff0c0);
        }
        aglow(first);
        glowPool(HALFWAY, w->x, w->z, 2.6f, 100, 0x9fdcff);
    }
    if (herding(g)) // This way in
        glowPool(HALFWAY, 0, FOLD_Z - FOLD_ROUND, 2.2f + .2f * sinf(t * 3), 150, 0xffe07a);
}

// ---- Inside. It's bigger than it looks, and there's a smell of tea
void teapotRoom(void) {
    static const Decor decor = {CHINA, CHINABLUE, GILDEDGE, 0xa8714a};
    roomShell(&decor, W, D);
    papered(W, D, 0xe6eefc, 0xbcd0f0);
    doorway2(W, D, TEAPOT_ROOM);
    Face north = inside(NORTH_WALL, W, D), east = inside(EAST_WALL, W, D), west = inside(WEST_WALL, W, D);
    // The big round window at the front, with sky in it
    for (int k = 0; k < 18; k++) {
        float a = 2 * PI * k / 18, b = 2 * PI * (k + 1) / 18;
        int first = nv;
        V m = upon(&north, 0, 2.05f, .05f), p = upon(&north, 1.35f * sinf(a), 2.05f + 1.05f * cosf(a), .05f), q = upon(&north, 1.35f * sinf(b), 2.05f + 1.05f * cosf(b), .05f);
        tri(m, p, q, k > 4 && k < 14 ? 0x3a3478 : 0x2b2660);
        aglow(first);
        limb(upon(&north, 1.4f * sinf(a), 2.05f + 1.1f * cosf(a), .1f), upon(&north, 1.4f * sinf(b), 2.05f + 1.1f * cosf(b), .1f), .08f, .08f, 6, GILDEDGE);
    }
    int first = nv;
    for (int i = 0; i < 4; i++) { // There are four, and then there's a gap
        V m = upon(&north, -.5f + .3f * i, 2.4f + .14f * (i % 2), .1f);
        ball(m, .045f, 0xfff0a4);
    }
    aglow(first);
    // The spoon. It goes right down through the floor
    limb((V){0, 0, 4.2f}, (V){0, .7f, 4.2f}, .5f, .42f, 12, CHINABLUE);
    limb((V){0, .7f, 4.2f}, (V){0, .78f, 4.2f}, .46f, .46f, 12, GILDEDGE);
    limb((V){0, .7f, 4.2f}, (V){.12f, 1.95f, 3.75f}, .05f, .045f, 7, 0xdfe6f2);
    limb((V){.12f, 1.95f, 3.75f}, (V){.15f, 2.35f, 3.62f}, .1f, .17f, 9, 0xf2f6ff);
    ball((V){.155f, 2.4f, 3.6f}, .17f, 0xdfe6f2);
    // The map, which is mostly map
    table(-3.4f, 1.1f, 1.25f, .8f, .78f, HONEYPINE);
    quad((V){-4.5f, .87f, .45f}, (V){-2.3f, .87f, .45f}, (V){-2.3f, .87f, 1.75f}, (V){-4.5f, .87f, 1.75f}, 0x2f3a78);
    quad((V){-4.5f, .87f, 1.75f}, (V){-2.3f, .87f, 1.75f}, (V){-2.3f, .87f, .45f}, (V){-4.5f, .87f, .45f}, 0x2f3a78);
    for (int k = 0; k < 4; k++)
        limb((V){-3.4f, .885f, 1.1f}, (V){-3.4f + 1.05f * (k & 1 ? 1 : -1), .885f, 1.1f + .6f * (k & 2 ? 1 : -1)}, .012f, .012f, 3, 0x8fa8e8);
    taper(-3.4f, .875f, 1.1f, .13f, .1f, .03f, 9, ROCKMOSS);
    taper(-3.85f, .875f, .75f, .1f, .08f, .03f, 9, ROCKMOSS);
    limb((V){-2.5f, .89f, 1.5f}, (V){-2.75f, .89f, 1.25f}, .025f, .012f, 5, GILDEDGE);
    // The stove
    box3(5, 0, -.6f, .55f, .95f, .55f, 0x4a4456);
    box3(5, .95f, -.6f, .6f, .06f, .6f, 0x6b6480);
    limb((V){5.2f, 1, -.6f}, (V){5.2f, 3.1f, -.6f}, .13f, .13f, 8, 0x4a4456);
    first = nv;
    box3(4.43f, .3f, -.6f, .02f, .32f, .3f, 0xffa24a);
    aglow(first);
    teapot((V){4.8f, 1.02f, -.45f}, 1, CHINABLUE, true);
    // The hammock
    for (int k = -1; k <= 1; k += 2)
        limb((V){4.4f + 1.3f * k, 0, 3.7f}, (V){4.4f + 1.3f * k, 1.7f, 3.7f}, .08f, .06f, 6, OAK);
    for (int k = 0; k < 8; k++) {
        float a = k / 8.f, b = (k + 1) / 8.f, xa = 3.1f + 2.6f * a, xb = 3.1f + 2.6f * b, ya = 1.5f - 1.9f * a * (1 - a) * 1.6f, yb = 1.5f - 1.9f * b * (1 - b) * 1.6f, wa = .42f * sinf(PI * a) + .04f, wb = .42f * sinf(PI * b) + .04f;
        quad((V){xa, ya, 3.7f - wa}, (V){xb, yb, 3.7f - wb}, (V){xb, yb, 3.7f + wb}, (V){xa, ya, 3.7f + wa}, k % 2 ? HUTRED : HUTCREAM);
        ya -= .05f, yb -= .05f;
        quad((V){xa, ya, 3.7f + wa}, (V){xb, yb, 3.7f + wb}, (V){xb, yb, 3.7f - wb}, (V){xa, ya, 3.7f - wa}, k % 2 ? 0xb8463c : 0xdccfb4);
    }
    ball((V){5.1f, 1.08f, 3.7f}, .2f, CHINA);
    // Cups on hooks, all the way along, and a barrel of best leaves
    ledge(&west, 0, 1.7f, 3.4f, OAK);
    for (int i = 0; i < 7; i++) {
        V m = upon(&west, -1.5f + .5f * i, 1.78f, .22f);
        taper(m.x, m.y, m.z, .08f, .13f, .17f, 9, gay[i % 6]);
        limb((V){m.x, m.y + .13f, m.z + .12f}, (V){m.x, m.y + .05f, m.z + .19f}, .018f, .018f, 4, gay[i % 6]);
    }
    ledge(&east, 1.2f, 2.1f, 1.7f, OAK);
    for (int i = 0; i < 4; i++) {
        V m = upon(&east, .6f + .4f * i, 2.18f, .22f);
        taper(m.x, m.y, m.z, .13f, .13f, .26f, 10, (Color[]){0x7cc46a, 0xe8a25c, 0xc97ab8, 0x5f9ae0}[i]);
        taper(m.x, m.y + .26f, m.z, .14f, .12f, .05f, 10, GILDEDGE);
    }
    taper(-4.6f, 0, -3.6f, .42f, .5f, .4f, 11, OAK);
    taper(-4.6f, .4f, -3.6f, .5f, .42f, .4f, 11, OAK);
    taper(-4.6f, .8f, -3.6f, .4f, .1f, .16f, 11, 0x6f8f4a);
    // A rug, like a saucer
    taper(0, .004f, 0, 1.75f, 1.75f, .012f, 22, CHINABLUE);
    taper(0, .016f, 0, 1.55f, 1.55f, .012f, 22, CHINA);
    taper(0, .028f, 0, .7f, .7f, .012f, 18, GILDEDGE);
}
void teapotScene(const Game *g) {
    float t = renderPose(g) * DT;
    int first = nv;
    for (int i = 0; i < 3; i++) {
        float u = fmodf(t * .3f + i / 3.f, 1);
        ball((V){4.3f - .2f * u, 1.5f + .9f * u, -.45f}, .05f + .1f * u * (1 - u) * 2, STEAMY);
    }
    if (g->p.teapot & SAW_HALFWAY) // Somebody drew this. It's a very good sheep
        for (int k = 0; k < 4; k++)
            ball((V){-3.4f + .09f * (k - 1.5f), .92f, 1.1f + .02f * (k % 2)}, .04f, FLEECE);
    if (g->p.teapot & FOUND_FIFTH && !(g->p.teapot & FIFTH_UP))
        fifthStar((V){1.35f, 1.5f + .08f * sinf(t * 2.4f), 3.4f}, .36f, atan2f(g->p.x - 1.35f, g->p.z - 3.4f), .2f * sinf(t * 2.4f), 1, t);
    aglow(first);
    glowPool(TEAPOT_ROOM, 4, -.6f, 2.6f, 120, 0xffa24a);
    glowPool(TEAPOT_ROOM, 0, 3, 2.6f, 90, 0x9fb0ff);
}
