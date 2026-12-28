#include "joinery.h"
#include "roster.h"
#include "dungeon.h"
#include "render.h"
#include "interface.h"
#include "manners.h"
#include "rig.h"
#include "thicket.h"

// Nine people on an outing, with a suitcase each, and a paper star by every
// town's spare chair. What they say is in src/game/heard.c.
enum { PAPERY = 0xffe08a, PAPERFOLD = 0xf2b84a, POLEWOOD = 0x9a7250, SNOWBALL = 0xeef4ff, RUMBLY = 0xa8afcc, RUMBLYDARK = 0x8f96b8 };
static const struct {
    Guest look;
    float face;
    Color bag, strap;
} trippers[OUTING] = {
    {{0, 5, 1, 2, 3, MOSSCLOAK}, 2.6f, 0xc8503c, 0xffd66e},   {{4, 3, 2, 4, 1, SMITH_APRON}, 3, 0x5a86b4, 0xf4ecd8},
    {{1, 5, 5, 0, 2, POST_RIDER}, 3.4f, 0x3f6e8c, 0xffd66e},  {{5, 2, 4, 2, 1, FERRY_COAT}, 2.2f, 0xd9d4ff, 0x7a68c4},
    {{4, 1, 2, 5, 3, NIGHTCOAT}, 3.6f, 0x8a5aa8, 0xffd66e},   {{3, 0, 4, 1, 5, SMITH_APRON}, 3.4f, 0x6f9a54, 0xf4ecd8},
    {{5, 2, 3, 4, 1, NIGHTCOAT}, 2.4f, 0xf0c8e0, 0x6a4a5a},   {{2, 3, 4, 1, 2, SMITH_APRON}, 3.1f, 0xe08a4a, 0xf4ecd8},
    {{2, 3, 1, 4, 2, NIGHTCOAT}, 2.7f, 0xb4543c, 0xf4ecd8}};
static void suitcase(V at, float face, Color c, Color strap) { // Packed by somebody who has never been anywhere
    const float s = sinf(face), k = cosf(face);
#define ON(u, v, w) ((V){at.x + (u) * k + (w) * s, at.y + (v), at.z - (u) * s + (w) * k})
    static const signed char faces[5][4][3] = {{{-1, 0, 1}, {-1, 1, 1}, {1, 1, 1}, {1, 0, 1}}, {{1, 0, -1}, {1, 1, -1}, {-1, 1, -1}, {-1, 0, -1}},
                                               {{1, 0, 1}, {1, 1, 1}, {1, 1, -1}, {1, 0, -1}}, {{-1, 0, -1}, {-1, 1, -1}, {-1, 1, 1}, {-1, 0, 1}}, {{-1, 1, 1}, {-1, 1, -1}, {1, 1, -1}, {1, 1, 1}}};
    for (int f = 0; f < 5; f++) {
        V q[4], w[4];
        for (int i = 0; i < 4; i++) {
            const signed char *v = faces[f][i];
            q[i] = ON(.27f * v[0], .37f * v[1], .1f * v[2]);
            w[i] = ON(.045f * v[0] + .13f, .375f * v[1], .108f * v[2]);
        }
        quad(q[0], q[1], q[2], q[3], shade(c, f == 4 ? 1.12f : f < 2 ? 1 : .86f));
        if (f != 2 && f != 3)
            quad(w[0], w[1], w[2], w[3], strap);
    }
    limb(ON(-.08f, .37f, 0), ON(-.05f, .44f, 0), .022f, .022f, 4, strap);
    limb(ON(-.05f, .44f, 0), ON(.05f, .44f, 0), .022f, .022f, 4, strap);
    limb(ON(.05f, .44f, 0), ON(.08f, .37f, 0), .022f, .022f, 4, strap);
#undef ON
}
static void paperStar(const Save *p, int k, float t) { // Somebody folded it, and it nearly came out right
    const Site *s = sites + VISITOR_CHAIR + k;
    const float face = chairFace(k), a = sinf(face), c = cosf(face), x = s->x + .74f * c - .3f * a, z = s->z - .74f * a - .3f * c;
    const float y = surface(p->area, x, z), sway = .1f * sinf(t * 1.1f + k), turn = face + .3f * sinf(t * .6f + k);
    limb((V){x, y, z}, (V){x, y + 1.95f, z}, .035f, .028f, 5, POLEWOOD);
    limb((V){x, y + 1.92f, z}, (V){x + .3f * c, y + 2.02f, z - .3f * a}, .024f, .02f, 4, POLEWOOD);
    const V m = {x + .3f * c + sway * .3f, y + 1.6f, z - .3f * a};
    limb((V){x + .3f * c, y + 2.02f, z - .3f * a}, (V){m.x, m.y + .2f, m.z}, .008f, .008f, 3, 0xf4ecd8);
    V ring[10];
    const int minute = localMinute(p), first = nv;
    const float u = cosf(turn), w = -sinf(turn);
    for (int i = 0; i < 10; i++) {
        float b = i * PI / 5 + sway, r = i % 2 ? .11f : .23f + .012f * ((i + k) % 3);
        ring[i] = (V){m.x + r * sinf(b) * u, m.y + r * cosf(b), m.z + r * sinf(b) * w};
    }
    for (int side = -1; side <= 1; side += 2) {
        V nose = {m.x + .08f * side * sinf(turn), m.y, m.z + .08f * side * cosf(turn)};
        for (int i = 0; i < 10; i++)
            tri(nose, ring[side > 0 ? i : (i + 1) % 10], ring[side > 0 ? (i + 1) % 10 : i], i % 2 ? PAPERFOLD : PAPERY);
    }
    if (minute >= 1110 || minute < 390 || !outside(p->area)) { // There's a candle end in it
        aglow(first);
        glowPool(p->area, m.x, m.z, 1.9f + .05f * sinf(t * 2.3f + k), 90, 0xffd98a);
    }
}
void heardScene(const Game *g, float t) {
    const Save *p = &g->p;
    if (!skyNamed(p))
        return;
    for (int k = 1; k < CHAIRS; k++) { // The green's got a table to look after
        const Site *s = sites + VISITOR_CHAIR + k;
        if (s->area == p->area && inView(s->x, s->z, 2) && dist(s->x - eye.x, s->z - eye.z) < 38)
            paperStar(p, k, t);
    }
    unsigned here = visitorsHere(p, p->area);
    unsigned guests = here & ((1u << OUTING) - 1);
    while (guests) {
        int k = takeFirst(&guests);
        const Site *s = sites + DAY_OUT + k;
        if (dist(s->x - eye.x, s->z - eye.z) > 40 || !inView(s->x, s->z, 1.8f))
            continue;
        const float y = surface(p->area, s->x, s->z), face = trippers[k].face, bx = s->x + .72f * cosf(face), bz = s->z - .72f * sinf(face);
        figure(g, trippers[k].look, (V){s->x, y, s->z}, face, 6, 241 + k);
        contact(p->area, s->x, s->z, .42f, .42f, 120);
        if (g->page == PLAY && !outMet(p, k) && dist(s->x - eye.x, s->z - eye.z) > 1.6f)
            newsBubble((V){s->x, y + 2.2f, s->z}, t + k);
        if (dist(s->x - eye.x, s->z - eye.z) < 24)
            suitcase((V){bx, surface(p->area, bx, bz), bz}, face + .3f, trippers[k].bag, trippers[k].strap);
        if (sites[DAY_OUT + k].area == SPINE) { // Rumble, having the best day of its life
            const V m = {s->x - .95f, y + .3f, s->z + .1f};
            ball((V){m.x, m.y - .06f, m.z}, .33f, SNOWBALL);
            for (int i = 0; i < 6; i++) {
                float b = i * 1.05f + .2f * sinf(t);
                ball((V){m.x + .26f * sinf(b), m.y + .5f + .05f * sinf(t * 1.6f + i), m.z + .2f * cosf(b)}, .2f + .04f * (i % 3), i % 2 ? RUMBLYDARK : RUMBLY);
            }
            limb((V){m.x + .2f * sinf(face), m.y + .52f, m.z + .2f * cosf(face)}, (V){m.x + .56f * sinf(face), m.y + .5f, m.z + .56f * cosf(face)}, .06f, .012f, 6, 0xff9a4a);
            for (int e = -1; e <= 1; e += 2)
                ball((V){m.x + .43f * sinf(face) + .12f * e * cosf(face), m.y + .64f, m.z + .43f * cosf(face) - .12f * e * sinf(face)}, .04f, 0x1c1838);
        }
    }
    const Site *n = sites + SUPPER_GUEST;
    if ((here & (1u << OUTING)) && dist(n->x - eye.x, n->z - eye.z) < 40 && inView(n->x, n->z, 2))
        noughtAt(g, SUPPER_GUEST, t);
}
bool heardCamera(const Game *g) { // From wherever there's room to stand
    if (g->page != TALK || g->dialog < DAY_OUT || g->dialog > SUPPER_GUEST)
        return false;
    const Site *s = sites + g->dialog;
    const float ground = surface(s->area, s->x, s->z), viewing = atan2f(s->x - g->p.x, s->z - g->p.z);
    for (int i = 0; i < 8; i++) {
        const float a = viewing + (i % 2 ? -1 : 1) * (.5f + .3f * (i / 2)), r = 2.1f, x = s->x - r * sinf(a), z = s->z - r * cosf(a);
        if ((solid(s->area, x, z, .25f) || solid(s->area, s->x - 1.2f * sinf(a), s->z - 1.2f * cosf(a), .2f) || surface(s->area, x, z) > ground + .7f) && i < 7)
            continue;
        eye = (V){x, ground + 1.62f, z};
        yaw = a;
        pitch = .28f;
        return true;
    }
    return false;
}
