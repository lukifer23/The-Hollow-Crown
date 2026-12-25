#include "thicket.h"
#include <stdlib.h>

// The wheel on the green, three shy things, and two things to do in every
// season. What the leaves do is in gpu.c, and costs no triangles at all.
static const Color quarter[SEASONS] = {0x8ec94f, 0xf0923a, 0xcfe6f7, 0xffa9c9}, dark[SEASONS] = {0x6ba63d, 0xc96a28, 0xa3c6e4, 0xe57fa8};
enum { TIMBERS = 0x8a5a3a, PLANK = 0xb98352, GILT = 0xffcf5a };

static V rise(const Site *s, float x, float y, float z) {
    return (V){s->x + x, surface(s->area, s->x + x, s->z + z) + y, s->z + z};
}
static bool near(const Game *g, int site, float r) {
    return sites[site].area == g->p.area && inView(sites[site].x, sites[site].z, r);
}
static void petalled(V c, float r, int n, Color col, float turn, float out) { // A flat flower, a sun or a star, facing north or south
    for (int i = 0; i < n; i++) {
        float a = turn + i * 2 * PI / n, w = PI / n * .8f;
        tri((V){c.x + r * .35f * sinf(a - w), c.y + r * .35f * cosf(a - w), c.z}, (V){c.x + r * sinf(a), c.y + r * cosf(a), c.z + out}, (V){c.x + r * .35f * sinf(a + w), c.y + r * .35f * cosf(a + w), c.z}, col);
    }
}
static void autumnLeaf(V c, float r, float turn, float tip) {
    float a = sinf(turn), b = cosf(turn), s = sinf(tip);
    V u = {r * a, r * s, r * b}, v = {.55f * r * b, .2f * r * cosf(turn * 1.7f), -.55f * r * a};
    tri((V){c.x - u.x, c.y - u.y, c.z - u.z}, (V){c.x + v.x, c.y + v.y, c.z + v.z}, (V){c.x + u.x, c.y + u.y, c.z + u.z}, 0xffb83a);
    tri((V){c.x - u.x, c.y - u.y, c.z - u.z}, (V){c.x + u.x, c.y + u.y, c.z + u.z}, (V){c.x - v.x, c.y - v.y, c.z - v.z}, 0xe8862c);
    limb((V){c.x - u.x, c.y - u.y, c.z - u.z}, (V){c.x - 1.45f * u.x, c.y - 1.45f * u.y, c.z - 1.45f * u.z}, .012f, .01f, 3, 0x8a4f2a);
}
static void autumnLeafSmall(V c, float r, float turn, Color col) {
    float a = sinf(turn), b = cosf(turn);
    tri((V){c.x - r * a, c.y, c.z - r * b}, (V){c.x + .6f * r * b, c.y + .3f * r, c.z - .6f * r * a}, (V){c.x + r * a, c.y + .1f * r, c.z + r * b}, col);
}
static void snowflake(V c, float r, float turn) {
    int first = nv;
    for (int i = 0; i < 6; i++) {
        float a = turn + i * PI / 3;
        V e = {c.x + r * sinf(a), c.y + r * cosf(a), c.z};
        limb(c, e, .02f * r / .2f, .008f, 3, 0xffffff);
        for (int k = -1; k <= 1; k += 2)
            limb((V){c.x + .6f * r * sinf(a), c.y + .6f * r * cosf(a), c.z}, (V){c.x + .9f * r * sinf(a + .3f * k), c.y + .9f * r * cosf(a + .3f * k), c.z}, .012f, .006f, 3, 0xe6f6ff);
    }
    aglow(first);
}
static void budOnStalk(V c, float open) {
    limb((V){c.x, c.y - .3f, c.z}, c, .02f, .024f, 5, LEAFLIT);
    for (int i = 0; i < 5; i++) {
        float a = i * 2 * PI / 5, r = .04f + .1f * open;
        limb((V){c.x + .03f * sinf(a), c.y, c.z + .03f * cosf(a)}, (V){c.x + r * sinf(a), c.y + .15f, c.z + r * cosf(a)}, .045f, .012f, 5, i % 2 ? 0xffa9c9 : 0xff8db6);
    }
    taper(c.x, c.y - .02f, c.z, .05f, .06f, .05f, 6, LEAFGREEN);
}
static void yearWheel(const Game *g, float t) {
    if (!near(g, YEAR_WHEEL, 3))
        return;
    const Save *p = &g->p;
    const Site *s = sites + YEAR_WHEEL;
    float x = s->x, z = s->z + 1.5f, y = surface(FIELD, x, z), R = 1.3f, h = y + 1.95f;
    float left = g->turning.spin, slow = left * left * (3 - 2 * left);
    bool turns = yearTurns(p);
    // Not quite still, even when it's stuck. It would like to go.
    float at = (seasonOf(p) - slow) * PI / 2 + (turns ? .012f : .02f) * sinf(t * (turns ? 1.1f : 2.6f));
    contact(FIELD, x, z, 1.5f, .5f, 120);
    for (int k = -1; k <= 1; k += 2) {
        limb((V){x + .75f, y - .1f, z + .34f * k}, (V){x, h + .06f, z + .3f * k}, .085f, .07f, 6, TIMBERS);
        limb((V){x - .75f, y - .1f, z + .34f * k}, (V){x, h + .06f, z + .3f * k}, .085f, .07f, 6, TIMBERS);
    }
    limb((V){x, h, z - .42f}, (V){x, h, z + .42f}, .1f, .1f, 8, GILT);
    for (int q = 0; q < SEASONS; q++) { // Each quarter, on both faces
        float mid = q * PI / 2 - at;
        for (int f = -1; f <= 1; f += 2) {
            if (f * (eye.z - z) < -.11f) // The back of it, and nobody's round there
                continue;
            float w = z + .11f * f;
            for (int i = 0; i < 4; i++) {
                float a = mid - PI / 4 + i * PI / 8, b = a + PI / 8;
                tri((V){x, h, w}, (V){x + R * sinf(a), h + R * cosf(a), w}, (V){x + R * sinf(b), h + R * cosf(b), w}, i % 2 ? quarter[q] : dark[q]);
            }
            V c = {x + .72f * R * sinf(mid), h + .72f * R * cosf(mid), w + .02f * f};
            if (dist(x - eye.x, z - eye.z) > 20)
                ; // The color says it, from over there
            else if (q == SUMMER)
                petalled(c, .3f, 8, 0xffe05a, t * .1f, .01f * f), petalled((V){c.x, c.y, c.z + .012f * f}, .17f, 5, 0xffb43a, 0, .01f * f);
            else if (q == AUTUMN)
                for (int i = -1; i <= 1; i++)
                    petalled((V){c.x + .16f * i, c.y - .1f * abs(i), c.z}, .17f, 3, i ? 0xffd25a : 0xb8402a, i * .9f, .01f * f);
            else if (q == WINTER)
                petalled(c, .28f, 6, 0xffffff, 0, .01f * f), petalled((V){c.x, c.y, c.z + .012f * f}, .18f, 6, 0x7fb2dd, PI / 6, .01f * f);
            else
                petalled(c, .27f, 5, 0xffffff, 0, .01f * f), petalled((V){c.x, c.y, c.z + .012f * f}, .12f, 5, 0xffd25a, .6f, .01f * f);
        }
        float e = mid - PI / 4;
        limb((V){x, h, z}, (V){x + R * sinf(e), h + R * cosf(e), z}, .055f, .05f, 5, PLANK);
        // A peg on the rim of everything but summer, and whatever belongs on it
        if (q) {
            V peg = {x + (R + .02f) * sinf(mid), h + (R + .02f) * cosf(mid), z - .16f};
            limb((V){peg.x, peg.y, z}, (V){peg.x, peg.y, z - .26f}, .03f, .036f, 5, GILT);
            if (yearHung(p, q - 1)) {
                peg.z = z - .3f;
                if (q == AUTUMN)
                    autumnLeaf(peg, .2f, 1.3f, .5f);
                else if (q == WINTER)
                    snowflake(peg, .22f, t * .3f);
                else
                    budOnStalk(peg, 1);
            }
        }
    }
    for (int i = 0; i < 16; i++) { // The rim
        float a = i * PI / 8 - at, b = a + PI / 8;
        limb((V){x + R * sinf(a), h + R * cosf(a), z}, (V){x + R * sinf(b), h + R * cosf(b), z}, .1f, .1f, dist(x - eye.x, z - eye.z) < 10 ? 5 : 4, i % 2 ? PLANK : 0xa8744a);
    }
    // An arrow over the top. Whatever's under it is what it is.
    limb((V){x, y, z + .5f}, (V){x, h + R + .62f, z + .3f}, .06f, .05f, 6, TIMBERS);
    for (int f = -1; f <= 1; f += 2)
        tri((V){x - .2f, h + R + .62f, z + .06f * f}, (V){x + .2f, h + R + .62f, z + .06f * f}, (V){x, h + R + .26f, z}, GILT);
    limb((V){x, h + R + .6f, z + .3f}, (V){x, h + R + .6f, z}, .04f, .04f, 5, GILT);
    if (turns) { // The wedge, in or out
        bool in = p->year & YEAR_WEDGED;
        float wx = in ? x + .5f : sites[YEAR_CHOCK].x, wz = in ? z : sites[YEAR_CHOCK].z + .5f, wy = surface(FIELD, wx, wz), tall = in ? .66f : .3f;
        V a = {wx - .28f, wy, wz - .14f}, b = {wx + .28f, wy, wz - .14f}, c = {wx + .28f, wy + tall, wz - .14f};
        V d = {a.x, wy, wz + .14f}, e = {b.x, wy, wz + .14f}, f = {c.x, c.y, wz + .14f};
        tri(a, b, c, 0xd0553e), tri(d, f, e, 0xd0553e), quad(a, c, f, d, 0xe8735a), quad(b, e, f, c, 0xa83e2c);
    }
}
static void allYear(const Game *g) {
    if (near(g, FIRST_LEAF, 2)) { // A thin little tree with nothing else on it
        V r = rise(sites + FIRST_LEAF, 0, 0, 1), top = {r.x + .1f, r.y + 1.9f, r.z};
        contact(WINDMERE, r.x, r.z, .5f, .5f, 100);
        limb((V){r.x, r.y - .1f, r.z}, top, .09f, .05f, 6, TIMBERS);
        limb(top, (V){top.x - .7f, top.y + .5f, top.z - .1f}, .045f, .015f, 5, TIMBERS);
        limb(top, (V){top.x + .6f, top.y + .7f, top.z + .1f}, .045f, .015f, 5, TIMBERS);
        limb((V){r.x + .06f, r.y + 1.3f, r.z}, (V){r.x + .62f, r.y + 1.55f, r.z - .3f}, .04f, .015f, 5, TIMBERS);
    }
    if (near(g, BUD_WATER, 1.4f)) {
        V r = rise(sites + BUD_WATER, 0, 0, .8f);
        contact(BELLWATER, r.x, r.z, .6f, .6f, 120);
        taper(r.x, r.y - .05f, r.z, .4f, .47f, .4f, 10, PLANK);
        taper(r.x, r.y + .35f, r.z, .47f, .4f, .4f, 10, PLANK);
        for (int k = 0; k < 2; k++)
            taper(r.x, r.y + .14f + .4f * k, r.z, .475f, .475f, .06f, 10, 0x59606e);
        taper(r.x, r.y + .72f, r.z, .36f, .36f, .04f, 10, 0x8fdcf0);
    }
    if (near(g, YEAR_SPOT + 4, 2)) { // An old post, and the snow on it
        V r = rise(sites + YEAR_SPOT + 4, 0, 0, .9f);
        contact(FIELD, r.x, r.z, .45f, .45f, 110);
        taper(r.x, r.y - .1f, r.z, .3f, .26f, .75f, 9, TIMBERS);
        taper(r.x, r.y + .65f, r.z, seasonOf(&g->p) == WINTER ? .3f : .24f, .2f, .07f, 9, seasonOf(&g->p) == WINTER ? 0xf4f9ff : PLANK);
    }
}
static void theThree(const Game *g, float t) {
    const Save *p = &g->p;
    const bool talk = g->page == TALK; // Stay where they are until you've heard about it
    if (!(p->year & WHEEL_SEEN) || yearTurns(p))
        return;
    if (talk && g->dialog >= FIRST_LEAF && g->dialog < FIRST_FLAKE) {
        V r = rise(sites + g->dialog, .55f * sinf(t * 1.4f), 1.35f + .25f * sinf(t * 1.9f), .5f + .35f * cosf(t * 1.4f));
        autumnLeaf(r, .24f, t * 1.8f, sinf(t * 1.5f));
    } else if (!yearFound(p, FIND_LEAF)) {
        const Site *s = sites + FIRST_LEAF;
        if (g->turning.hop == 0) {
            if (near(g, FIRST_LEAF, 2)) {
                V r = rise(s, .62f, 1.42f, .7f);
                autumnLeaf(r, .2f, 1.1f + .3f * sinf(t * 3.1f), 1.1f + .3f * sinf(t * 4.3f));
            }
        } else if (near(g, FIRST_LEAF + g->turning.hop, 2)) {
            V r = rise(sites + FIRST_LEAF + g->turning.hop, .5f * sinf(t * .9f), 1.25f + .22f * sinf(t * 1.7f), .5f * cosf(t * .9f));
            autumnLeaf(r, .24f, t * 1.6f, sinf(t * 1.3f));
        }
    }
    if (!yearFound(p, FIND_FLAKE) && near(g, FIRST_FLAKE, 2)) {
        const Site *s = sites + FIRST_FLAKE;
        // Round and round a long way up. The longer you stand still, the nearer it comes.
        float brave = clamp((g->turning.still - 12) / (float)(FLAKE_WAIT - 12), 0, 1), r = .8f * (1 - brave);
        float cx = brave > 0 ? g->turning.x : s->x, cz = brave > 0 ? g->turning.z : s->z;
        cx = s->x + (cx - s->x) * brave, cz = s->z + (cz - s->z) * brave;
        snowflake((V){cx + r * sinf(t * 1.3f), surface(s->area, cx, cz) + 2.5f - .95f * brave + .12f * sinf(t * 2.1f), cz + r * cosf(t * 1.3f)}, .22f, t * .8f);
    }
    bool woke = talk && g->dialog == FIRST_BUD && yearFound(p, FIND_BUD);
    if (!yearFound(p, FIND_BUD) || woke) {
        if (near(g, FIRST_BUD, 1.4f)) {
            V r = rise(sites + FIRST_BUD, 0, 0, .7f);
            contact(BELLWATER, r.x, r.z, .4f, .4f, 90);
            taper(r.x, r.y - .06f, r.z, .4f, .24f, .16f, 8, 0x6b4636);
            budOnStalk((V){r.x + .012f * sinf(t * 1.4f), r.y + .5f + .012f * sinf(t * .9f), r.z}, woke ? 1 : .05f);
            for (int k = -1; k <= 1; k += 2)
                tri((V){r.x, r.y + .12f, r.z}, (V){r.x + .34f * k, r.y + .4f, r.z - .06f}, (V){r.x + .2f * k, r.y + .2f, r.z + .1f}, k > 0 ? LEAFLIT : LEAFGREEN);
        }
    }
}
static void robin(V c, float t, float hop) {
    c.y += .12f * fabsf(sinf(hop));
    taper(c.x, c.y + .05f, c.z, .07f, .1f, .08f, 8, 0xf2ede0);
    taper(c.x, c.y + .13f, c.z, .1f, .07f, .1f, 8, 0x8a6a4a);
    taper(c.x, c.y + .1f, c.z - .055f, .055f, .04f, .1f, 7, 0xf0603a);
    float look = .04f * sinf(t * .7f);
    taper(c.x + look, c.y + .22f, c.z - .02f, .065f, .03f, .09f, 8, 0x8a6a4a);
    limb((V){c.x + look, c.y + .26f, c.z - .07f}, (V){c.x + look, c.y + .255f, c.z - .13f}, .014f, .004f, 4, 0x4a3a30);
    limb((V){c.x, c.y + .16f, c.z + .08f}, (V){c.x, c.y + .2f, c.z + .23f}, .03f, .02f, 4, 0x6f5238);
    for (int k = -1; k <= 1; k += 2) {
        taper(c.x + look + .035f * k, c.y + .262f, c.z - .062f, .009f, .009f, .018f, 4, 0x1c1a20);
        limb((V){c.x + .03f * k, c.y - .02f, c.z}, (V){c.x + .03f * k, c.y + .06f, c.z}, .008f, .008f, 3, 0x4a3a30);
    }
}
static void duckling(V c, float yaw, float t, int k) {
    float a = sinf(yaw), b = cosf(yaw), bob = .015f * sinf(t * 3 + k * 1.9f);
    c.y += bob;
    limb((V){c.x - .09f * a, c.y + .05f, c.z - .09f * b}, (V){c.x + .06f * a, c.y + .06f, c.z + .06f * b}, .07f, .08f, 7, 0xffd84a);
    limb((V){c.x - .12f * a, c.y + .07f, c.z - .12f * b}, (V){c.x - .19f * a, c.y + .13f, c.z - .19f * b}, .04f, .008f, 5, 0xf0bf3a);
    taper(c.x + .08f * a, c.y + .11f, c.z + .08f * b, .06f, .035f, .1f, 7, 0xffe06a);
    limb((V){c.x + .13f * a, c.y + .15f, c.z + .13f * b}, (V){c.x + .2f * a, c.y + .145f, c.z + .2f * b}, .02f, .012f, 4, 0xf08a3a);
    for (int e = -1; e <= 1; e += 2)
        taper(c.x + .12f * a + .035f * e * b, c.y + .165f, c.z + .12f * b - .035f * e * a, .009f, .009f, .018f, 4, 0x1c1a20);
}
static void pond(float x, float z, bool ice) {
    float y = surface(BELLWATER, x, z);
    static Still still[2];
    contact(BELLWATER, x, z, 2.4f, 2.4f, 90);
    if (stillAgain(&still[ice], 0))
        return;
    taper(x, y - .1f, z, 2.35f, 2.2f, .15f, 16, 0x6a7a66);
    taper(x, y + .05f, z, 2, 2, .02f, 16, 0x6fb8cf);
    taper(x - .3f, y + .07f, z + .2f, 1.2f, 1.2f, .01f, 12, 0x93d3e2);
    for (int i = 0; i < 11; i++) {
        float a = i * 2 * PI / 11;
        if (cosf(a) > -.75f)
            taper(x + 2.2f * sinf(a), y - .06f, z + 2.2f * cosf(a), .27f, .17f, .24f, 6, i % 2 ? 0x8d9a92 : 0x74827d);
    }
    stillKeep(&still[ice]);
}
static void sights(const Game *g, float t) {
    const Save *p = &g->p;
    if (!yearTurns(p))
        return;
    int now = seasonOf(p), show = g->turning.show - 1;
    float u = show >= 0 ? 1 - g->turning.playing / (float)SIGHT_SHOW : 0; // Nought to one, while it's happening
    if (near(g, YEAR_SPOT + 1, 5)) // The pond's there all year
        pond(sites[YEAR_SPOT + 1].x, sites[YEAR_SPOT + 1].z + 3.4f, false);
    if (now == SUMMER && near(g, YEAR_SPOT, 3)) { // As tall as you are
        V r = rise(sites + YEAR_SPOT, 0, 0, .9f);
        limb((V){r.x, r.y - .05f, r.z}, (V){r.x + .03f * sinf(t), r.y + 1.05f, r.z}, .035f, .025f, 5, LEAFLIT);
        V c = {r.x + .03f * sinf(t), r.y + 1.12f, r.z};
        for (int k = -1; k <= 1; k += 2)
            tri((V){r.x, r.y, r.z}, (V){r.x + .5f * k, r.y + .2f, r.z - .1f}, (V){r.x + .3f * k, r.y + .06f, r.z + .1f}, LEAFGREEN);
        taper(c.x, c.y - .04f, c.z, .05f, .04f, .08f, 6, 0xc9b98a);
        for (int i = 0; i < 26; i++) {
            float a = i * 2.39996f, v = 1 - 2 * (i + .5f) / 26, q = sqrtf(1 - v * v), off = show == 0 ? fmaxf(0, u * 3.2f - .03f * i) : 0, back = show == 0 ? clamp((u - .85f) * 7, 0, 1) : 1;
            V d = {q * sinf(a), v, q * cosf(a)}, e = {c.x + (.24f + off) * d.x + off * .8f, c.y + .24f * d.y + off * .7f, c.z + (.24f + off) * d.z};
            if (show == 0 && off > 0 && back > 0)
                e = (V){c.x + .24f * back * d.x, c.y + .24f * back * d.y, c.z + .24f * back * d.z};
            if (off <= 0 || back > 0)
                limb(c, e, .004f, .004f, 3, 0xf4f1e4);
            petalled(e, .055f, 5, 0xffffff, a, .02f);
        }
    }
    if (now == SUMMER && show == 1 && near(g, YEAR_SPOT + 1, 5)) { // A small fish, and a few rings
        const Site *s = sites + YEAR_SPOT + 1;
        float a = u * 9, x = s->x + .8f * sinf(a), z = s->z + 2.5f + .5f * cosf(a), y = surface(BELLWATER, s->x, s->z + 3.4f) + .1f;
        limb((V){x, y, z}, (V){x + .2f * cosf(a), y, z - .2f * sinf(a)}, .03f, .06f, 6, 0xff9a4e);
        tri((V){x, y, z}, (V){x - .12f * cosf(a + .5f), y + .05f, z + .12f * sinf(a + .5f)}, (V){x - .12f * cosf(a - .5f), y - .02f, z + .12f * sinf(a - .5f)}, 0xffb86e);
    }
    if (now == AUTUMN && near(g, YEAR_SPOT + 2, 3)) {
        V r = rise(sites + YEAR_SPOT + 2, 0, 0, 1.3f);
        static const Color fall[5] = {0xf0923a, 0xffc24a, 0xd0553e, 0xe8782c, 0xb8762f};
        float flat = show == 2 ? clamp(u * 8, 0, 1) * clamp((1 - u) * 3, 0, 1) : 0;
        contact(FIELD, r.x, r.z, 1.5f, 1.3f, 110);
        taper(r.x, r.y - .1f, r.z, 1.35f, .85f, .5f * (1 - .5f * flat), 11, 0xd9782e);
        taper(r.x, r.y - .1f + .5f * (1 - .5f * flat), r.z, .85f, .2f, .4f * (1 - .6f * flat), 10, 0xf0a03e);
        for (int i = 0; i < 40; i++) { // The ones on the outside
            float a = i * 2.4f, q = .3f + 1.05f * ((i * 37 % 40) / 40.f), y = r.y + .8f - .62f * q - .25f * flat, up = 0;
            if (show == 2 && i % 2)
                up = 1.9f * sinf(PI * clamp(u * 1.5f - .01f * i, 0, 1)), q += .8f * sinf(PI * .5f * clamp(u * 1.5f, 0, 1)) * (up > 0);
            autumnLeafSmall((V){r.x + q * sinf(a), y + up, r.z + q * cosf(a)}, .23f, a + 5 * up, fall[i % 5]);
        }
    }
    if (near(g, YEAR_SPOT + 3, 5)) { // It's always there. It's only worth shaking in the autumn
        V r = rise(sites + YEAR_SPOT + 3, 0, 0, 1.5f);
        Color top = now == AUTUMN ? 0xe0862c : now == WINTER ? 0xe9f1f6 : now == SPRING ? 0xffe3ee : 0x5f9a3f;
        float shake = show == 3 ? .1f * sinf(t * 38) * clamp(1 - u * 3, 0, 1) : 0;
        contact(WINDMERE, r.x, r.z, 1.4f, 1.4f, 110);
        limb((V){r.x, r.y - .2f, r.z}, (V){r.x, r.y + 2, r.z}, .3f, .22f, 8, TIMBERS);
        for (int k = -1; k <= 1; k += 2)
            limb((V){r.x, r.y + 1.7f, r.z}, (V){r.x + .9f * k, r.y + 2.6f, r.z}, .15f, .07f, 6, TIMBERS);
        foliage(r.x + shake, r.y + 1.8f, r.z, 1.9f, 2.7f, 8, top);
        foliage(r.x - .9f + shake, r.y + 2.1f, r.z + .3f, 1.15f, 1.6f, 7, shade(top, .92f));
        foliage(r.x + 1 + shake, r.y + 2.2f, r.z - .2f, 1.1f, 1.6f, 7, shade(top, 1.07f));
        if (now == AUTUMN)
            for (int i = 0; i < 6; i++) { // Three on the ground, and three that weren't
                float a = 2.2f + i * .55f, q = 1.1f + .3f * (i % 2), y = i < 3 ? 0 : show == 3 ? 2.2f * (1 - clamp(u * 5 - .4f * (i - 3), 0, 1)) : -1;
                if (y < 0)
                    continue;
                V c = {r.x + q * sinf(a), 0, r.z + q * cosf(a)};
                c.y = surface(WINDMERE, c.x, c.z) + y * y / 2.2f + .02f;
                taper(c.x, c.y, c.z, .06f, .085f, .05f, 7, 0x8a3f22);
                taper(c.x, c.y + .05f, c.z, .085f, .03f, .06f, 7, 0xb8623a);
            }
    }
    if (now == WINTER && near(g, YEAR_SPOT + 4, 2)) {
        V r = rise(sites + YEAR_SPOT + 4, 0, 0, .9f);
        V c = {r.x, r.y + .74f, r.z};
        if (show == 4) { // Two hops and a flutter, and it's nearly on your thumb
            float n = clamp(u * 3, 0, 1) * clamp((1 - u) * 6, 0, 1);
            c.z -= .55f * n, c.y += .36f * n;
        }
        robin(c, t, show == 4 ? u * 26 : fmaxf(0, sinf(t * .9f) - .8f) * 15);
    }
    if (now == WINTER && near(g, YEAR_SPOT + 5, 4)) {
        V r = rise(sites + YEAR_SPOT + 5, 0, 0, 1.2f);
        taper(r.x, r.y + .01f, r.z, 1.7f, 1.6f, .03f, 13, 0xa9d3ea);
        taper(r.x + .2f, r.y + .04f, r.z, 1, 1, .008f, 11, 0xd6eefa);
        for (int i = -1; i <= 1; i += 2) // Somebody's been here before you
            box3(r.x + .12f * i, r.y + .05f, r.z, .035f, .006f, 1.1f, 0xffffff);
    }
    if (now == SPRING && near(g, YEAR_SPOT + 6, 5)) {
        const Site *s = sites + YEAR_SPOT + 6;
        float cx = s->x, cz = s->z + 3.4f, y = surface(BELLWATER, cx, cz) + .08f, go = t * .35f;
        for (int k = 0; k < 6; k++) { // One is always late
            float a = go - .42f * k - (k == 5 ? .38f + .2f * sinf(t * .8f) : 0), q = 1.25f + .1f * sinf(a * 3);
            duckling((V){cx + q * sinf(a), y, cz + q * cosf(a)}, a + PI / 2, t, k);
        }
    }
    if (now == SPRING && near(g, YEAR_SPOT + 7, 5)) {
        V r = rise(sites + YEAR_SPOT + 7, 0, 0, 1.3f);
        contact(FIELD, r.x, r.z, 1.4f, 1.4f, 110);
        limb((V){r.x, r.y - .2f, r.z}, (V){r.x + .2f, r.y + 1.7f, r.z}, .2f, .15f, 7, 0x6b4a42);
        for (int i = 0; i < 4; i++) {
            float a = i * PI / 2 + .4f;
            V e = {r.x + .2f + 1.2f * sinf(a), r.y + 2.5f, r.z + 1.2f * cosf(a)};
            limb((V){r.x + .2f, r.y + 1.6f, r.z}, e, .1f, .05f, 5, 0x6b4a42);
            foliage(e.x, e.y - .5f, e.z, .95f, 1.2f, 7, i % 2 ? 0xffc3d9 : 0xffafcc);
        }
        foliage(r.x + .2f, r.y + 2.2f, r.z, 1.2f, 1.7f, 8, 0xffd3e4);
        for (int i = 0; i < (show == 7 ? 60 : 14); i++) {
            float age = t * .17f + i * .618f, a = i * 2.4f + t * .3f, q = .3f + 1.6f * ((i * 29 % 60) / 60.f);
            age -= floorf(age);
            petalled((V){r.x + q * sinf(a), r.y + 2.4f * (1 - age), r.z + q * cosf(a)}, .06f, 4, i % 3 ? 0xffc3d9 : 0xffffff, t * 2 + i, .02f);
        }
    }
}
void seasonsScene(const Game *g) {
    float t = g->poseTime * DT;
    winterCoats(blooming(g->p.area) && seasonOf(&g->p) == WINTER);
    if (g->p.area == FIELD)
        yearWheel(g, t);
    if (g->p.area == FIELD || g->p.area == WINDMERE || g->p.area == BELLWATER || g->p.area == SPINE)
        allYear(g), theThree(g, t), sights(g, t);
}
