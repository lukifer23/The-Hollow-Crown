#include "callroom.h"
#include "dungeon.h"
#include "manners.h"
#include "rig.h"
#include "thicket.h"
#include <string.h>

// A town that hangs from the bottom of a rock, and the same town from the
// other side. Everything's built once, the ordinary way up, and then turned
// over. The rules are in src/game/topsy.c.
enum {
    ROCKY = 0x6f6390, ROCKDEEP = 0x574d78, COBBLES = 0x8d82ad, COBBLELIT = 0xa297bf, DUSKGRASS = 0x5f8f86, DUSKLIT = 0x74a893, TIMBERY = 0x8a5a3c, TIMBERLIT = 0xb07a4c,
    PLASTERY = 0xf4dcb8, PLASTERDIM = 0xe6c497, TILERED = 0xd4614a, TILELIT = 0xe98a5c, TILETEAL = 0x3f8f98, LAMPISH = 0xffd267, BRASSLIT = 0xd9a441, BRASSDIM = 0xa87830, GLASSY = 0xd4f1ff,
    WAXY = 0xfff1d6, FLAMEY = 0xffb13d, BATTY = 0x4c3f6b, BALLROOM = 0xf0e2d2, BALLDARK = 0xb98f9f, VELVETY = 0xa83a58
};
static const Guest overheadLook = {4, 1, 2, 5, 3, NIGHTCOAT}, tumbleLook = {1, 4, 5, 2, 1, SMITH_APRON}, loftLook = {3, 2, 1, 3, 0, MOSSCLOAK | SITTING_DOWN};
static const Color lampInk[TOP_LANTERNS] = {0xffc65a, 0xff9a6e, 0x86dcb4, 0xbfa0ff, 0xffe27a, 0xff9cc0, 0x86d0ff};

static void block(float x, float y, float z, float wide, float high, float deep, Color c) { // By its middle, and its whole size
    box3(x, y - high / 2, z, wide / 2, high, deep / 2, c);
}
static float speck(int i) {
    float v = sinf(i * 41.313f + 2.7f) * 43758.547f;
    return v - floorf(v);
}
// Turning over. Holding on to the rope, that's half a turn, so everything's still facing the way it was
static void turnOver(int first) {
    for (int i = first; i < nv; i++)
        verts[i].y = ROOF_HIGH - verts[i].y, verts[i].z = -ROOF_ALONG - verts[i].z;
}
static void byTheKnees(int first, float high) { // And this is only hanging about
    for (int i = first; i + 2 < nv; i += 3) {
        for (int k = 0; k < 3; k++)
            verts[i + k].y = high - verts[i + k].y;
        Vertex v = verts[i + 1];
        verts[i + 1] = verts[i + 2], verts[i + 2] = v;
    }
}
// ---- The town, the way they'd build it
static void topHouse(int i) {
    const TopThing *h = topHouses + i;
    float face = atan2f(-h->x, fabsf(h->x) < 1 ? -6 : 0), s = sinf(face), c = cosf(face), r = h->r * .86f, high = h->h * .56f;
    int n = i % 2 ? 6 : 8;
    Color wall = i % 3 == 1 ? PLASTERDIM : PLASTERY, tile = (Color[]){TILERED, TILETEAL, TILELIT}[i % 3];
    taper(h->x, 0, h->z, r * 1.06f, r * 1.04f, .28f, n, COBBLES);
    taper(h->x, .28f, h->z, r, r * .96f, high - .28f, n, wall);
    taper(h->x, high * .55f, h->z, r * 1.01f, r * 1.005f, .1f, n, TIMBERY);
    taper(h->x, high - .04f, h->z, r * 1.28f, r * .62f, h->h * .3f, n, tile);
    taper(h->x, high + h->h * .3f - .06f, h->z, r * .72f, .05f, h->h * .34f, n, shade(tile, 1.1f));
    ball((V){h->x, high + h->h * .64f, h->z}, .11f, LAMPISH);
    limb((V){h->x - r * .55f * c, high + .2f, h->z + r * .55f * s}, (V){h->x - r * .55f * c, high + h->h * .52f, h->z + r * .55f * s}, .17f, .15f, 5, ROCKY);
    Face front = {h->x + s * (r + .02f), h->z + c * (r + .02f), s, c};
    static const Glazing pane = {.stone = TIMBERY, .trim = TIMBERLIT, .lit = true, .glass = LAMPISH, .frame = TIMBERY};
    lancet(&front, 0, 0, .06f, .5f, 1.42f, false, TIMBERY);
    lancet(&front, 0, 0, .13f, .4f, 1.28f, false, i % 2 ? TILETEAL : VELVETY);
    slab(&front, .24f, .6f, .18f, .08f, .1f, .05f, LAMPISH);
    for (int k = -1; k <= 1; k += 2) { // One either side, round the corner a bit
        float a = face + .95f * k;
        Face side = {h->x + sinf(a) * (r + .05f), h->z + cosf(a) * (r + .05f), sinf(a), cosf(a)};
        window(&side, 0, .72f, .3f, .62f, false, &pane);
    }
}
static void lanternString(int i, float up) { // They float. From underneath they hang, which comes to the same thing
    const Site *s = sites + TOP_LANTERN + i;
    taper(s->x, 0, s->z, .2f, .14f, .12f, 7, ROCKDEEP);
    limb((V){s->x, .1f, s->z}, (V){s->x, up - .3f, s->z}, .018f, .018f, 4, TIMBERLIT);
}
static void lanternAt(V m, int i, float t) {
    float sway = .05f * sinf(t * 1.1f + i * 1.9f);
    int first = nv;
    // Build the ribs upright, then lean the paper. A beam lit relative
    // to its axis exchanged its bright and dark sides at each reversal.
    Color ink = lampInk[i];
    taper(m.x, m.y - .3f, m.z, .17f, .33f, .3f, 10, ink);
    taper(m.x, m.y, m.z, .33f, .17f, .3f, 10, shade(ink, 1.08f));
    for (int j = first; j < nv; j++) {
        Vertex *v = verts + j;
        v->x += sway * (.5f + (v->y - m.y) / .6f);
        // Most of the light comes from inside, even on the far side.
        v->r = (v->r + 3 * (ink >> 16)) / 4;
        v->g = (v->g + 3 * (ink >> 8 & 255)) / 4;
        v->b = (v->b + 3 * (ink & 255)) / 4;
        v->a = 0;
    }
    taper(m.x, m.y - .36f, m.z, .15f, .18f, .07f, 8, TIMBERY);
    taper(m.x + sway, m.y + .28f, m.z, .18f, .12f, .08f, 8, TIMBERY);
}
static void topTree(int i) { // Round ones. From underneath they look like somebody's dropped them
    static const short at[7][2] = {{-124, -178}, {124, -172}, {-126, -96}, {128, -76}, {126, 10}, {-60, -196}, {66, -198}};
    float x = at[i][0] / 10.f, z = at[i][1] / 10.f, h = 1.5f + .5f * speck(i + 90);
    Color c = (Color[]){0xd98ab0, 0x7fb8a4, 0xe8b46a}[i % 3];
    taper(x, 0, z, .17f, .1f, h, 6, TIMBERY);
    taper(x, h - .5f, z, .5f, .95f, .6f, 9, shade(c, .86f));
    taper(x, h + .1f, z, .95f, .78f, .5f, 9, c);
    taper(x, h + .6f, z, .78f, .2f, .5f, 9, shade(c, 1.12f));
}
static void upstairs(void) { // Street, houses and strings. Standing up
    taper(0, -.6f, -8, 15.4f, 17.2f, .6f, 26, ROCKDEEP);
    taper(0, .01f, -8, 16.9f, 16.9f, .01f, 26, ROCKY);
    for (int j = 0; j < 14; j++)
        for (int i = 0; i < 3; i++)
            if (speck(i + 5 * j) > .16f)
                taper(-1.3f + 1.3f * i + .3f * speck(j + 60 * i), .025f, -20.5f + 1.7f * j + .4f * speck(i + 9 * j), .56f, .5f, .025f, 7, speck(3 * i + j) > .5f ? COBBLES : COBBLELIT);
    for (int i = 0; i < TOP_HOUSES; i++)
        topHouse(i);
    for (int i = 0; i < 7; i++)
        topTree(i);
}
static void bat(V m, float face, float size, float flap, bool hanging, float t, int i) { // They're very pleased to see you
    int first = nv;
    Stand q = {m, sinf(face), cosf(face), size, 1};
    ball(in(&q, 0, .3f, 0), .24f * size, BATTY);
    ball(in(&q, 0, .32f, .12f), .16f * size, 0x7a6a9c);
    for (int s = -1; s <= 1; s += 2) {
        part(&q, (V){.12f * s, .46f, 0}, (V){.19f * s, .74f, .02f}, .1f, .012f, 5, BATTY);
        ball(in(&q, .085f * s, .37f, .23f), .045f * size, 0xffffff);
        ball(in(&q, .08f * s, .37f, .265f), .026f * size, INKY);
        V a = in(&q, .18f * s, .36f, 0), b, c, d;
        if (hanging) // Wrapped up in them, like a blanket
            b = in(&q, .27f * s, .2f, .16f), c = in(&q, .16f * s, -.02f, .13f), d = in(&q, .1f * s, .02f, -.1f);
        else
            b = in(&q, .56f * s, .42f + .34f * flap, .04f), c = in(&q, .92f * s, .2f + .7f * flap, -.06f), d = in(&q, .3f * s, .06f, -.1f);
        s > 0 ? (tri(a, b, d, 0x64548a), tri(b, c, d, 0x5a4a7c)) : (tri(a, d, b, 0x64548a), tri(b, d, c, 0x5a4a7c));
        float lift = -.03f * size; // And the other side of the wing
        a.y += lift, b.y += lift, c.y += lift, d.y += lift;
        s > 0 ? (tri(a, d, b, 0x54467a), tri(b, d, c, 0x4a3d6c)) : (tri(a, b, d, 0x54467a), tri(b, c, d, 0x4a3d6c));
        limb(in(&q, .07f * s, .08f, 0), in(&q, .07f * s, -.08f, 0), .022f * size, .02f * size, 4, INKY);
    }
    if (hanging)
        byTheKnees(first, 2 * m.y + .06f * sinf(t * 1.3f + i));
}

// ---- Underneath
void topsyGround(void) {
    static const Islet stone = {0, 0, TOPSY_ROUND};
    skyStone(&stone, 31, topsySolid);
    taper(0, .012f, 0, TOPSY_ROUND - .5f, TOPSY_ROUND - .5f, .012f, 28, DUSKGRASS);
    taper(0, .026f, 1, 11.6f, 11.6f, .012f, 26, DUSKLIT);
    for (int i = 0; i < 22; i++) { // The way up from the teapot, right round to the rope
        float z = -11.6f + 1.08f * i;
        taper(.24f * sinf(i * 2.1f) + (fabsf(z - 5) < 2 ? -2.2f : 0), .042f, z, .52f, .47f, .022f, 7, i % 2 ? COBBLES : COBBLELIT);
    }
    int first = nv;
    upstairs();
    for (int i = 0; i < TOP_LANTERNS; i++)
        lanternString(i, 1.9f);
    turnOver(first);
    for (int k = 0; k < 2; k++) { // Two bars, for hanging up by your knees
        const TopThing *a = topThings + 1 + 2 * k, *b = a + 1;
        for (int j = 0; j < 2; j++) {
            const TopThing *post = j ? b : a;
            taper(post->x, 0, post->z, .15f, .12f, 3.35f, 7, TIMBERY);
            taper(post->x, 0, post->z, .26f, .2f, .16f, 7, COBBLES);
            ball((V){post->x, 3.42f, post->z}, .15f, LAMPISH);
        }
        limb((V){a->x, 3.1f, a->z}, (V){b->x, 3.1f, b->z}, .07f, .07f, 7, TIMBERLIT);
    }
    { // A front door, and nothing behind it
        const TopThing *d = topThings + 5;
        for (int side = -1; side <= 1; side += 2) {
            Face f = {d->x, d->z + .1f * side, 0, (float)side};
            lancet(&f, 0, 0, .02f, .74f, 2.5f, false, PLASTERY);
            lancet(&f, 0, 0, .1f, .58f, 2.3f, false, TILERED);
            slab(&f, 0, 1.75f, .16f, .5f, .3f, .04f, LAMPISH); // PLEASE KNOCK. It's upside down
            slab(&f, .06f, 1.86f, .21f, .32f, .035f, .02f, INKY), slab(&f, -.04f, 1.94f, .21f, .3f, .035f, .02f, INKY);
            slab(&f, .38f, 1.1f, .17f, .1f, .1f, .06f, LAMPISH);
        }
        block(d->x, .06f, d->z, 2, .12f, 1.4f, COBBLES);
        block(d->x, .15f, d->z - .9f, .9f, .05f, .5f, TILETEAL); // The mat says WELCOME BACK
    }
    { // Soup
        const TopThing *d = topThings + 6;
        for (int k = 0; k < 3; k++)
            limb((V){d->x + .7f * sinf(k * 2.1f), 0, d->z + .7f * cosf(k * 2.1f)}, (V){d->x + .42f * sinf(k * 2.1f), .4f, d->z + .42f * cosf(k * 2.1f)}, .07f, .08f, 5, INKY);
        taper(d->x, .3f, d->z, .52f, .84f, .4f, 12, 0x4c5672);
        taper(d->x, .7f, d->z, .84f, .8f, .34f, 12, 0x5d6886);
        taper(d->x, 1.02f, d->z, .9f, .9f, .08f, 12, BRASSLIT);
        taper(d->x, 1.05f, d->z, .74f, .74f, .06f, 12, TILELIT);
    }
    { // Pudding. The lid's tied on
        const TopThing *d = topThings + 7;
        for (int k = 0; k < 2; k++) {
            block(d->x, .4f + .48f * k, d->z, 1.7f, .08f, 1, k ? PLASTERY : TIMBERLIT);
            for (int j = 0; j < 2; j++)
                block(d->x + .78f * (2 * j - 1), .55f, d->z + .42f * (2 * k - 1), .07f, .9f, .07f, BRASSLIT), taper(d->x + .78f * (2 * j - 1), 0, d->z + .42f * (2 * k - 1), .1f, .1f, .12f, 7, INKY);
        }
        taper(d->x, .92f, d->z, .52f, .56f, .05f, 14, 0xffffff);
        taper(d->x, .97f, d->z, .4f, .3f, .3f, 12, 0x8a5a3c);
        taper(d->x, 1.24f, d->z, .34f, .1f, .12f, 12, WAXY);
        ball((V){d->x, 1.4f, d->z}, .08f, TILERED);
    }
    { // Washing up
        float x = sites[COURSE + WASHING_UP].x, z = 10.4f;
        taper(x, 0, z, .74f, .9f, .74f, 14, TIMBERLIT);
        taper(x, .2f, z, .8f, .82f, .08f, 14, BRASSLIT);
        taper(x, .7f, z, .92f, .92f, .07f, 14, TIMBERY);
        taper(x, .72f, z, .78f, .78f, .06f, 14, 0x9fdcff);
        for (int k = 0; k < 6; k++) // A great many plates
            taper(x + 1.35f, .04f + .07f * k, z + .3f, .2f, .32f, .05f, 11, k % 2 ? 0xffffff : 0xcfe3f4);
    }
    for (int i = 0; i < 18; i++) { // Bunting, all the way round. It's pinned on so that it points at the sky
        float a = 2 * PI * i / 18, b = a + 2 * PI / 18, rr = TOPSY_ROUND - .3f;
        V p = {rr * sinf(a), 1.5f, rr * cosf(a)}, q = {rr * sinf(b), 1.5f, rr * cosf(b)};
        taper(p.x, 0, p.z, .1f, .07f, 1.55f, 6, TIMBERLIT);
        ball((V){p.x, 1.6f, p.z}, .11f, LAMPISH);
        V last = p;
        for (int k = 1; k <= 5; k++) {
            float u = k / 5.f;
            V m = {p.x + (q.x - p.x) * u, 1.5f - .5f * u * (1 - u) * 2, p.z + (q.z - p.z) * u};
            limb(last, m, .018f, .018f, 3, WAXY);
            if (k < 5) {
                float tx = .16f * cosf(a), tz = -.16f * sinf(a);
                Color c = lampInk[(i + k) % 7];
                V l = {m.x - tx, m.y, m.z - tz}, w = {m.x + tx, m.y, m.z + tz}, up = {m.x, m.y + .36f, m.z};
                tri(l, w, up, c), tri((V){w.x * .997f, w.y, w.z * .997f}, (V){l.x * .997f, l.y, l.z * .997f}, (V){up.x * .997f, up.y, up.z * .997f}, shade(c, .9f));
            }
            last = m;
        }
    }
    for (int i = 0; i < 26; i++) { // Mushrooms. Topsy says they're little tables
        float a = i * 2.39996f, d = 11 + 4.6f * speck(i), x = d * sinf(a), z = d * cosf(a), h = .24f + .3f * speck(i + 30);
        if (topsySolid(x, z, .6f, 0) || fabsf(x) < 1.6f || dist(x - 3.6f, z + 11.6f) < 1.4f)
            continue;
        taper(x, 0, z, .07f, .05f, h, 6, WAXY);
        int lit = nv;
        taper(x, h - .02f, z, .24f, .06f, .15f, 8, (Color[]){0xff9cc0, 0x86d0ff, 0xffc65a}[i % 3]);
        aglow(lit);
    }
}
static void starLantern(V m, float t, float face) { // It's doing its very best
    float wink = sinf(t * .9f) > .82f, sway = .05f * sinf(t * 1.1f + 7.6f);
    lanternAt(m, NOT_A_LANTERN, t);
    Stand q = {{m.x + sway * .5f, m.y, m.z}, sinf(face), cosf(face), 1, 1};
    int first = nv;
    for (int k = 0; k < 5; k++) { // Those aren't handles
        float a = k * 2 * PI / 5;
        part(&q, (V){.25f * sinf(a), .25f * cosf(a), 0}, (V){.47f * sinf(a), .47f * cosf(a), 0}, .12f, .015f, 4, 0xfff0a8);
    }
    aglow(first);
    for (int s = -1; s <= 1; s += 2) {
        if (wink && s > 0)
            part(&q, (V){.05f, .05f, .33f}, (V){.15f, .06f, .32f}, .02f, .02f, 4, INKY);
        else
            ball(in(&q, .1f * s, .05f, .32f), .04f, INKY);
        part(&q, (V){0, -.09f, .335f}, (V){.06f * s, -.065f, .33f}, .016f, .014f, 4, 0xc0566a);
    }
}
void topsyScene(const Game *g) {
    if (potFlying(g)) {
        halfwayScene(g);
        return;
    }
    const Save *p = &g->p;
    const TopsyTrip *s = &g->topsy;
    float t = g->poseTime * DT;
    flyingTeapot((V){topThings[0].x, .16f + .05f * sinf(t * 1.1f), topThings[0].z}, .86f, PI, .02f * sinf(t * .7f), t, 1);
    contact(TOPSY, topThings[0].x, topThings[0].z, 1.3f, 1.3f, 120);
    glowPool(TOPSY, 0, -12.2f, 3, 90, 0xffe0a0);
    if ((p->topsy & FOUND_EIGHTH) && !(p->topsy & EIGHTH_UP)) { // The wrong way up. It says it's more comfortable
        int first = nv;
        fifthStar((V){topThings[0].x, 0, topThings[0].z}, .42f, atan2f(p->x, p->z - topThings[0].z), .15f * sinf(t * 3), 1, t);
        byTheKnees(first, 3.05f + .06f * sinf(t * 3));
    }
    for (int i = 0; i < TOP_LANTERNS; i++) {
        const Site *l = sites + TOP_LANTERN + i;
        float z = -ROOF_ALONG - l->z;
        if (i == NOT_A_LANTERN && p->topsy & FOUND_EIGHTH)
            continue;
        int first = nv;
        lanternAt((V){l->x, 1.9f, l->z}, i, t);
        turnOver(first);
        glowPool(TOPSY, l->x, z, 3, 64, lampInk[i]);
    }
    for (int k = 0; k < 2; k++) {
        V at = k ? (V){-10.7f, 0, 1.7f} : (V){0, 0, 5.4f};
        int first = nv;
        figure(g, k ? tumbleLook : overheadLook, at, k ? PI / 2 : PI, k ? 3.4f : 6, 201 + k);
        byTheKnees(first, 3.12f + .02f * sinf(t * 1.2f + k)); // Head at the bottom, where you can talk to it
    }
    { // Upsy's shoes, on the other end of the bar
        for (int k = 0; k < 3; k++) {
            float z = .75f + (k == 2 ? 2 : .5f * k), y = 2.5f + .05f * sinf(t * 1.6f + k);
            limb((V){-10.7f, 3.1f, z}, (V){-10.7f, y + .2f, z}, .014f, .014f, 4, TIMBERLIT);
            limb((V){-10.7f, y + .24f, z}, (V){-10.7f, y - .06f, z}, .1f, .11f, 7, (Color[]){VELVETY, TILETEAL, LAMPISH}[k]);
            limb((V){-10.72f, y - .02f, z}, (V){-10.4f, y - .05f, z}, .11f, .09f, 7, (Color[]){VELVETY, TILETEAL, LAMPISH}[k]);
        }
    }
    { // The rope, with a knot in it
        float sway = .12f * sinf(t * .9f);
        V top = {0, ROOF_HIGH, 12.9f}, low = {sway, 1.05f, 12.9f};
        limb(top, low, .05f, .055f, 6, 0xd9b27c);
        ball(low, .16f, 0xe8c48e);
        limb(low, (V){sway * 1.1f, .62f, 12.9f}, .05f, .1f, 6, 0xc99f68);
        glowPool(TOPSY, 0, 12.4f, 2.4f, p->topsy & SAID_HELLO ? 120 : 40, 0xffe0a0);
    }
    for (int k = 0; k < 9; k++) { // The bubbles go down
        float u = fmodf(t * .21f + k * .111f, 1), a = k * 2.4f + t * .3f;
        ball((V){sites[COURSE + WASHING_UP].x + .5f * sinf(a), 3.1f - 2.3f * u, 10.4f + .5f * cosf(a)}, .05f + .05f * speck(k), 0xe4f7ff);
    }
    for (int k = 0; k < 4; k++) { // Steam does, too. Into the soup
        float u = fmodf(t * .3f + k * .25f, 1);
        ball((V){topThings[6].x + .2f * sinf(t + 2 * k), 2.6f - 1.4f * u, topThings[6].z + .2f * cosf(t + 2 * k)}, .05f + .09f * (1 - u), 0xe8dff0);
    }
    for (int i = 0; i < 5; i++) { // Asleep, along the bottoms of the roofs
        const TopThing *h = topHouses + i;
        float z = -ROOF_ALONG - h->z;
        if (inView(h->x, z, 3))
            bat((V){h->x + (h->x > 0 ? -1.9f : 1.9f), ROOF_HIGH - h->h * .52f - .1f, z + .5f}, h->x > 0 ? -PI / 2 : PI / 2, .9f, 0, true, t, i);
    }
    for (int k = 0; k < 3; k++) {
        float a = t * (.42f + .07f * k) + 2.1f * k, r = 7 + 2.4f * k;
        bat((V){r * sinf(a), 3.9f + .5f * sinf(t * 1.7f + k), 1 + r * cosf(a)}, a + PI / 2, .85f, sinf(t * 13 + k * 2), false, t, k);
    }
    if (s->clap) // Everybody claps
        for (int k = 0; k < 10; k++) {
            float u = 1 - s->clap / 60.f, a = k * 2.39996f;
            ball((V){1.2f * sinf(a) * (1 + u), 3.2f - 2.4f * u + .3f * speck(k), 5 + .9f * cosf(a) * (1 + u)}, .06f * (1 - u) + .015f, lampInk[k % TOP_LANTERNS]);
        }
}

// ---- And the other way up
void topsideGround(void) {
    const float w = TOPSIDE_WIDE, d = TOPSIDE_DEEP;
    for (int j = 0; j < 11; j++)
        for (int i = 0; i < 6; i++) {
            float x = -w + 5.f * i, z = -d + 4.f * j;
            quad((V){x, 0, z}, (V){x + 5, 0, z}, (V){x + 5, 0, z + 4}, (V){x, 0, z + 4}, (i * 7 + j * 3) % 4 ? ROCKY : 0x685c88);
        }
    for (int i = 0; i < 74; i++) { // A wall of rock round the edge, about as high as your knee
        float u = i * (4 * (w + d)) / 74, x, z;
        if (u < 2 * w)
            x = u - w, z = -d + .35f;
        else if (u < 2 * w + 2 * d)
            x = w - .35f, z = u - 2 * w - d;
        else if (u < 4 * w + 2 * d)
            x = 3 * w + 2 * d - u, z = d - .35f;
        else
            x = -w + .35f, z = 4 * w + 3 * d - u;
        float h = .55f + .5f * speck(i);
        taper(x, 0, z, 1.05f, .62f, h, 6, i % 3 ? ROCKDEEP : ROCKY);
    }
    for (int j = 0; j < 14; j++) // The street
        for (int i = 0; i < 3; i++) {
            float z = -20.5f + 1.7f * j + .4f * speck(i + 9 * j);
            if (z < 2.6f)
                taper(-1.3f + 1.3f * i + .3f * speck(j + 60 * i), .025f, z, .56f, .5f, .025f, 7, speck(3 * i + j) > .5f ? COBBLES : COBBLELIT);
        }
    for (int i = 0; i < TOP_HOUSES; i++)
        topHouse(i);
    for (int i = 0; i < 7; i++)
        topTree(i);
    for (int i = 0; i < TOP_LANTERNS; i++)
        lanternString(i, 1.55f);
    { // Half a turn away, there's a teapot and some mushrooms
        int first = nv;
        taper(0, -.9f, 0, 13, 16.2f, .9f, 26, ROCKDEEP);
        taper(0, .01f, 0, 16, 16, .01f, 26, DUSKGRASS);
        taper(0, .03f, 1, 11.6f, 11.6f, .01f, 24, DUSKLIT);
        for (int i = 0; i < 22; i++)
            taper(.24f * sinf(i * 2.1f), .045f, -11.6f + 1.08f * i, .52f, .47f, .02f, 6, COBBLELIT);
        for (int i = 0; i < 16; i++) {
            float a = i * 2.39996f, r = 9 + 6 * speck(i);
            taper(r * sinf(a), 0, r * cosf(a), .09f, .07f, .5f, 5, WAXY);
            taper(r * sinf(a), .46f, r * cosf(a), .32f, .08f, .2f, 7, (Color[]){0xff9cc0, 0x86d0ff, 0xffc65a}[i % 3]);
        }
        turnOver(first);
    }
    // The Grand Ballroom. It hasn't got walls. They'd only get in the way of the twirling
    for (int j = 0; j < 8; j++)
        for (int i = 0; i < 12; i++) {
            float x = -12 + 2.f * i, z = 4.6f + 2.f * j;
            quad((V){x, .03f, z}, (V){x + 2, .03f, z}, (V){x + 2, .03f, z + 2}, (V){x, .03f, z + 2}, (i + j) % 2 ? BALLROOM : BALLDARK);
        }
    for (int s = -1; s <= 1; s += 2) { // A balustrade
        for (int k = 0; k < 9; k++) {
            float x = s * (4 + 1.15f * k);
            taper(x, 0, DANCE_LINE, .16f, .09f, .42f, 6, PLASTERY);
            taper(x, .42f, DANCE_LINE, .09f, .16f, .4f, 6, PLASTERY);
        }
        block(s * 8.7f, .92f, DANCE_LINE, 10.2f, .16f, .42f, BRASSLIT);
        taper(s * 3.75f, 0, DANCE_LINE, .26f, .22f, 1.25f, 8, PLASTERDIM);
        ball((V){s * 3.75f, 1.4f, DANCE_LINE}, .22f, BRASSLIT);
    }
    block(0, .045f, DANCE_LINE, 7.2f, .05f, .18f, LAMPISH);
    for (int i = 0; i < BALL_PILLARS; i++) {
        const TopThing *c = ballPillars + i;
        taper(c->x, 0, c->z, .8f, .7f, .35f, 10, BRASSLIT);
        taper(c->x, .35f, c->z, .48f, .42f, 3.6f, 10, PLASTERY);
        taper(c->x, 3.9f, c->z, .44f, .74f, .4f, 10, BRASSLIT);
        for (int k = 0; k < 9; k++) { // Ribbon, going round
            float a = k * .9f + i, y = .6f + .36f * k;
            limb((V){c->x + .47f * sinf(a), y, c->z + .47f * cosf(a)}, (V){c->x + .46f * sinf(a + .9f), y + .36f, c->z + .46f * cosf(a + .9f)}, .055f, .055f, 4, VELVETY);
        }
    }
    for (int i = 0; i < 6; i++) { // Small gold chairs, along the back, for getting your breath
        float x = (i < 3 ? -11.2f : 7.2f) + 2 * (i % 3), z = 20.1f;
        block(x, .48f, z, .6f, .09f, .55f, VELVETY);
        block(x, .9f, z + .26f, .56f, .8f, .07f, BRASSLIT);
        for (int k = 0; k < 4; k++)
            block(x + (k % 2 ? .24f : -.24f), .23f, z + (k / 2 ? .22f : -.22f), .06f, .46f, .06f, BRASSLIT);
    }
    { // The sign
        limb((V){-2.6f, 0, 2.9f}, (V){-2.6f, 1.5f, 2.9f}, .06f, .05f, 6, TIMBERLIT);
        block(-2.6f, 1.45f, 2.88f, 1.25f, .72f, .08f, WAXY);
        block(-2.6f, 1.63f, 2.82f, 1, .1f, .03f, TILERED);
        for (int k = 0; k < 2; k++)
            block(-2.6f, 1.42f - .14f * k, 2.82f, .8f, .05f, .03f, INKY);
    }
    block(3.4f, .34f, 19.8f, 1.3f, .68f, .8f, VELVETY); // The cloakroom
    block(3.4f, .72f, 19.8f, 1.36f, .12f, .86f, BRASSLIT);
    { // Uncle Loft's armchair
        block(-5.8f, .3f, -7.7f, 1.1f, .4f, 1, TILETEAL);
        block(-6.3f, .85f, -7.7f, .3f, 1.3f, 1.1f, shade(TILETEAL, .88f));
        for (int s = -1; s <= 1; s += 2)
            block(-5.8f, .6f, -7.7f + .55f * s, 1.1f, .36f, .2f, shade(TILETEAL, 1.12f));
    }
}
static void flame(const Stand *q, V at, float size, float t, int i) {
    int first = nv;
    float lean = .03f * sinf(t * 9 + i * 2);
    part(q, at, (V){at.x + lean * .4f, at.y + .1f * size, at.z}, .03f * size, .08f * size, 6, FLAMEY);
    part(q, (V){at.x + lean * .4f, at.y + .1f * size, at.z}, (V){at.x + lean, at.y + (.34f + .04f * sinf(t * 13 + i)) * size, at.z}, .08f * size, .006f, 6, 0xffe08a);
    aglow(first);
}
// Six arms, one bow tie, and it's never once been asked.
static void theChandelier(const Enemy *e, V pos, float face, float calm, bool dark, float t) {
    float w = windUp(e), three = fmodf(t * 1.6f, 3), hop = calm > .5f ? .12f * fmaxf(0, 1 - three) : 0, turn = calm > .5f ? .5f * sinf(t * .8f) : 0;
    Stand q = {{pos.x, pos.y + hop, pos.z}, sinf(face), cosf(face), 1.12f, 1};
    Color brass = e->flash ? 0xffffff : e->chill ? ICEBLUE : BRASSLIT, dim = e->flash ? 0xffffff : BRASSDIM, glass = e->flash ? 0xffffff : dark ? 0x9fb2cf : GLASSY;
    for (int k = 0; k < 3; k++) { // Three curly feet. That's how it knows what comes after two
        float a = k * 2 * PI / 3 + turn, s = sinf(a), c = cosf(a);
        part(&q, (V){.2f * s, .5f, .2f * c}, (V){.72f * s, .34f, .72f * c}, .1f, .09f, 6, dim);
        part(&q, (V){.72f * s, .34f, .72f * c}, (V){.84f * s, .06f, .84f * c}, .09f, .13f, 6, brass);
    }
    part(&q, (V){0, .4f, 0}, (V){0, .95f, 0}, .2f, .34f, 10, dim);
    part(&q, (V){0, .95f, 0}, (V){0, 1.5f, 0}, .5f, .78f, 14, brass); // A face, more or less
    part(&q, (V){0, 1.5f, 0}, (V){0, 1.95f, 0}, .78f, .5f, 14, brass);
    part(&q, (V){0, 1.95f, 0}, (V){0, 2.2f, 0}, .5f, .2f, 12, dim);
    part(&q, (V){0, 2.2f, 0}, (V){0, 2.75f, 0}, .12f, .16f, 8, brass);
    part(&q, (V){0, 2.75f, 0}, (V){0, 3, 0}, .24f, .1f, 10, dim);
    flame(&q, (V){0, 3, 0}, dark ? 0 : 1.6f, t, 9);
    for (int k = 0; k < 6; k++) {
        float a = k * PI / 3 + PI / 6 + turn + (calm > .5f ? 0 : .25f * sinf(t * 1.4f)), s = sinf(a), c = cosf(a), lift = .1f * sinf(t * 2.2f + k) + .3f * w;
        V elbow = {1.05f * s, 1.42f + lift * .5f, 1.05f * c}, hand = {1.42f * s, 1.86f + lift, 1.42f * c};
        part(&q, (V){.62f * s, 1.68f, .62f * c}, elbow, .075f, .065f, 6, brass);
        part(&q, elbow, hand, .065f, .06f, 6, brass);
        part(&q, hand, (V){hand.x, hand.y + .08f, hand.z}, .1f, .22f, 9, dim);
        part(&q, (V){hand.x, hand.y + .08f, hand.z}, (V){hand.x, hand.y + .46f, hand.z}, .085f, .08f, 7, WAXY);
        if (!dark)
            flame(&q, (V){hand.x, hand.y + .46f, hand.z}, 1, t, k);
        for (int j = 0; j < 2; j++) { // It tinkles
            float sway = .07f * sinf(t * 3.1f + k + 2 * j);
            V top = j ? elbow : (V){hand.x, hand.y, hand.z};
            part(&q, (V){top.x, top.y - .06f, top.z}, (V){top.x + sway * .5f, top.y - .24f, top.z}, .012f, .085f, 4, glass);
            part(&q, (V){top.x + sway * .5f, top.y - .24f, top.z}, (V){top.x + sway, top.y - .46f, top.z}, .085f, .008f, 4, glass);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        if (dark || e->stun || (calm > .5f && sinf(t * .8f) > .93f))
            part(&q, (V){.16f * s, 1.6f, .78f}, (V){.4f * s, 1.6f, .7f}, .03f, .03f, 4, INKY);
        else {
            part(&q, (V){.28f * s, 1.6f, .66f}, (V){.29f * s, 1.6f, .76f}, .17f, .16f, 11, 0xffffff);
            part(&q, (V){.27f * s, 1.58f, .76f}, (V){.275f * s, 1.58f, .8f}, .085f, .08f, 8, INKY);
        }
        if (calm > .5f)
            part(&q, (V){.15f * s, 1.86f, .68f}, (V){.42f * s, 1.84f, .58f}, .035f, .025f, 5, dim);
        else
            part(&q, (V){.1f * s, 1.74f, .78f}, (V){.46f * s, 1.92f - .06f * w, .6f}, .05f, .035f, 5, INKY);
        part(&q, (V){0, 1.24f - (calm > .5f ? .03f : -.05f), .7f}, (V){.17f * s, 1.24f, .68f}, .032f, .028f, 5, 0x6b3a2a);
        part(&q, (V){0, .98f, .56f}, (V){.27f * s, 1.02f, .54f}, .04f, .13f, 5, VELVETY); // And a bow tie. You never know
    }
    ball(in(&q, 0, .98f, .6f), .075f, LAMPISH);
}
void ballBody(const Enemy *e, int kind, V pos, float t) {
    float u = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, face = e->yaw;
    if (kind == CANDLEWICK) {
        if (e->fading == 1)
            return;
        float w = windUp(e), hop = fabsf(sinf(e->walk * 2.4f + t * 2)) * .16f * (1 - u), size = fminf(1, 2.4f * (1 - u)), tall = .72f + .2f * w;
        Stand q = {{pos.x, pos.y + .1f + hop, pos.z}, sinf(face), cosf(face), size, 1};
        Color wax = e->flash ? 0xffffff : e->chill ? ICEBLUE : WAXY;
        part(&q, (V){0, 0, 0}, (V){0, .14f, 0}, .34f, .3f, 12, e->flash ? 0xffffff : BRASSLIT); // A dish, for a skirt
        part(&q, (V){0, .1f, 0}, (V){0, .1f + tall, 0}, .23f, .2f, 11, wax);
        part(&q, (V){0, .1f + tall, 0}, (V){0, .16f + tall, 0}, .23f, .15f, 11, shade(wax, 1.04f));
        for (int k = 0; k < 4; k++) // Drips
            part(&q, (V){.2f * sinf(k * 1.7f + .8f), .1f + tall, .2f * cosf(k * 1.7f + .8f)}, (V){.225f * sinf(k * 1.7f + .8f), tall - .12f - .08f * k, .225f * cosf(k * 1.7f + .8f)}, .05f, .03f, 5, shade(wax, .95f));
        part(&q, (V){0, .14f + tall, 0}, (V){.02f, .27f + tall, 0}, .02f, .016f, 4, INKY);
        if (!e->fading)
            flame(&q, (V){.02f, .25f + tall, 0}, 1.25f + .5f * w, t, (int)(e->x * 3));
        else // Pff!
            for (int k = 0; k < 3; k++)
                ball(in(&q, .05f * sinf(k * 2 + t * 5), .3f + tall + .2f * k + .5f * u, 0), .06f * (1 - u) + .01f, 0xc9c2d6);
        for (int s = -1; s <= 1; s += 2) {
            ball(in(&q, .085f * s, .1f + tall * .62f, .19f), .048f * size, INKY);
            part(&q, (V){.03f * s, .24f + tall * .62f, .215f}, (V){.14f * s, .29f + tall * .62f, .19f}, .018f, .014f, 4, INKY);
            part(&q, (V){.12f * s, .06f, .05f}, (V){.13f * s, -.09f, .1f + .07f * sinf(t * 8 + s)}, .05f, .07f, 5, BRASSDIM);
        }
        part(&q, (V){-.045f, .1f + tall * .42f, .218f}, (V){.045f, .1f + tall * .42f, .218f}, .02f, .02f, 4, 0xa5563c);
        return;
    }
    const Encounter *home = encounters + CHANDELIER_FOE;
    if (u > 0) {
        u = u * u * (3 - 2 * u);
        pos.x += (home->x - pos.x) * u, pos.z += (home->z - pos.z) * u;
        face += remainderf(PI - face, 2 * PI) * u;
    }
    theChandelier(e, pos, face, u, e->stun > 0, t);
}
void topsideScene(const Game *g) {
    const Save *p = &g->p;
    const bool telling = g->page == TALK && g->dialog == TOP_LANTERN + NOT_A_LANTERN && strstr(g->msg, "winks at you");
    float t = g->poseTime * DT;
    for (int i = 0; i < TOP_LANTERNS; i++) {
        const Site *l = sites + TOP_LANTERN + i;
        V at = {l->x, 1.55f + .05f * sinf(t * 1.3f + i), l->z};
        if (i == NOT_A_LANTERN) { // It stays where it is till it's finished telling you
            if (p->topsy & FOUND_EIGHTH && !telling)
                continue;
            starLantern(at, t, atan2f(p->x - l->x, p->z - l->z));
        } else
            lanternAt(at, i, t);
        glowPool(TOPSIDE, l->x, l->z, 2.8f, 110, lampInk[i]);
    }
    if ((p->topsy & FOUND_EIGHTH) && !(p->topsy & EIGHTH_UP) && !telling) { // It wouldn't miss this
        int first = nv;
        fifthStar((V){p->x + 1.1f * sinf(t * .8f), 0, p->z + 1.1f * cosf(t * .8f)}, .34f, t * .8f + PI, .1f * sinf(t * 3), 1, t);
        byTheKnees(first, 2.5f + .08f * sinf(t * 3));
    }
    figure(g, loftLook, (V){-5.75f, .16f, -7.7f}, PI / 2, 5, 203);
    { // The other way up, a teapot
        int first = nv;
        flyingTeapot((V){topThings[0].x, .16f + .05f * sinf(t * 1.1f), topThings[0].z}, .86f, PI, .02f * sinf(t * .7f), t, 0);
        turnOver(first);
    }
    { // The rope goes up. It went down last time
        float sway = .12f * sinf(t * .9f);
        V low = {sway, 1.05f, -20.9f};
        limb((V){0, ROOF_HIGH, -20.9f}, low, .05f, .055f, 6, 0xd9b27c);
        ball(low, .16f, 0xe8c48e);
        limb(low, (V){sway * 1.1f, .62f, -20.9f}, .05f, .1f, 6, 0xc99f68);
        glowPool(TOPSIDE, 0, -20.4f, 2.4f, 100, 0xffe0a0);
    }
    for (int k = 0; k < 3; k++) { // The bats don't mind which
        float a = -t * (.36f + .06f * k) + 2.1f * k, r = 6 + 2.2f * k;
        bat((V){r * sinf(a), 3.7f + .5f * sinf(t * 1.5f + k), -8 + r * cosf(a)}, a - PI / 2, .85f, sinf(t * 13 + k * 2), false, t, k);
    }
    const Enemy *e = g->enemy + CHANDELIER_FOE;
    if (chandelierSettled(p) && !e->fading) {
        const Enemy still = {.yaw = PI};
        V at = {encounters[CHANDELIER_FOE].x, 0, encounters[CHANDELIER_FOE].z};
        theChandelier(&still, at, PI, 1, false, t);
        contact(TOPSIDE, at.x, at.z, 1.3f, 1.2f, 110);
        glowPool(TOPSIDE, at.x, at.z, 4.4f, 120, 0xffdf9a);
        stats.actors++;
        if (p->topsy & DANCED) { // The music box. It's still going
            block(-1.9f, .2f, 15.4f, .6f, .4f, .5f, TIMBERLIT);
            taper(-1.9f, .4f, 15.4f, .2f, .18f, .08f, 10, BRASSLIT);
            taper(-1.9f, .48f, 15.4f, .1f, .02f, .32f, 8, 0xffffff);
            limb((V){-1.6f, .2f, 15.4f}, (V){-1.4f, .2f, 15.4f}, .03f, .03f, 5, BRASSLIT);
            limb((V){-1.4f, .2f, 15.4f}, (V){-1.4f, .2f + .14f * cosf(t * 2), 15.4f + .14f * sinf(t * 2)}, .03f, .03f, 5, BRASSLIT);
        }
    } else if (e->hp > 0)
        glowPool(TOPSIDE, e->x, e->z, g->topsy.dark ? 1.6f : 4.6f, g->topsy.dark ? 40 : 150, 0xffdf9a);
}
bool topsyCamera(const Game *g) {
    if (g->page != TALK || potFlying(g) || (g->p.area != TOPSY && g->p.area != TOPSIDE))
        return false;
    static const struct {
        int site;
        float x, z, high, r;
    } close[] = {{OVERHEAD, 0, 5.4f, 1.62f, 2.1f}, {UPSY, -10.7f, 1.7f, 1.62f, 2.1f}, {UNCLE_LOFT, -5.75f, -7.7f, 1.62f, 2.1f}, {TOP_LANTERN + NOT_A_LANTERN, 5.6f, -1.2f, 1.85f, 1.7f}, {CHANDELIER_FRIEND, 0, 13.4f, 2.3f, 4.6f}};
    for (int k = 0; k < COUNT(close); k++) {
        if (g->dialog != close[k].site)
            continue;
        float viewing = atan2f(close[k].x - g->p.x, close[k].z - g->p.z);
        for (int i = 0; i < 6; i++) {
            float a = viewing + (i % 2 ? -1 : 1) * (.5f + .3f * (i / 2)), x = close[k].x - close[k].r * sinf(a), z = close[k].z - close[k].r * cosf(a);
            if ((g->p.area == TOPSY ? topsySolid : topsideSolid)(x, z, .25f, 1) && i < 5)
                continue;
            eye = (V){x, close[k].high, z};
            yaw = a;
            pitch = .28f;
            return true;
        }
    }
    return false;
}
