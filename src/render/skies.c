#include <stdlib.h>
#include "dungeon.h"
#include "rig.h"
#include "thicket.h"
#if defined(__APPLE__)
#include "DFSight.h"
#endif

// Izzy's weather station, a snowman, everybody's umbrellas, footprints in the
// snow, and a musical box with five dancers on it.
enum { SOUWESTER = 0xf6c22e, OILSKIN = 0xffd64a, MAST = 0xf4ead8, VANE = 0xd9573f, SNOW = 0xf2f8ff, SNOWSHADE = 0xcfe0f2, BRASS = 0xe2ae4c, HENFEATHER = 0xc9743c, REDCOMB = 0xe0423c, WALNUT = 0x7a4630, MAHOGANY = 0x94452f, SKIRT = 0xe88aa0 };
static const Guest forecaster = {3, 1, 4, 3, 1, FERRY_COAT};

static V up(float x, float y, float z) {
    return (V){x, ground(x, z) + y, z};
}

// Eight slices, two colors, a spike and a stick. Everybody has a spot for the
// handle over one shoulder, because both hands are usually busy.
void umbrella(V feet, float yaw, float tall, Color a, Color b, float t) {
    float s = sinf(yaw), c = cosf(yaw), rock = .035f * sinf(t * 1.6f + feet.x);
    V grip = {feet.x + .27f * c * tall - .05f * s, feet.y + 1.02f * tall, feet.z - .27f * s * tall - .05f * c};
    V top = {feet.x + .1f * c + rock, feet.y + 2.13f * tall, feet.z - .1f * s + rock};
    limb(grip, top, .018f, .016f, 4, 0x5c3a2c);
    limb(grip, (V){grip.x + .05f * s, grip.y - .05f, grip.z + .05f * c}, .022f, .02f, 4, 0x5c3a2c);
    limb(top, (V){top.x + .06f * rock, top.y + .13f, top.z}, .02f, .006f, 4, BRASS);
    for (int i = 0; i < 8; i++) {
        float m = yaw + i * PI / 4, w = m + PI / 4;
        V p = {top.x + .42f * sinf(m), top.y - .09f, top.z + .42f * cosf(m)}, q = {top.x + .42f * sinf(w), top.y - .09f, top.z + .42f * cosf(w)};
        V u = {top.x + .72f * sinf(m), top.y - .32f, top.z + .72f * cosf(m)}, v = {top.x + .72f * sinf(w), top.y - .32f, top.z + .72f * cosf(w)};
        Color k = i % 2 ? a : b;
        tri(top, p, q, shade(k, 1.05f));
        quad(p, u, v, q, k);
    }
}
bool showery(const Game *g) {
    // Down again for a chat. You can't talk to somebody with your umbrella in their eye.
    return g->page == PLAY && (outside(g->p.area) || openAir(g->p.area)) && weatherAt(&g->p).rain > .2f;
}
void neighborUmbrella(const Game *g, int id, V feet, float yaw, float tall) {
    static const Color pair[][2] = {{0xd9573f, 0xffe3b0}, {0x3f7f9c, 0xbfe6ea}, {0xf2b63a, 0xfff0c4}, {0x7d5aa6, 0xe6d3f4}, {0x4f9a5c, 0xd8f0c0}, {0xe07a9a, 0xffdfe6}};
    int k = (unsigned)id * 7 % COUNT(pair);
    umbrella(feet, yaw, tall, pair[k][0], pair[k][1], renderPose(g) * DT + id);
}
void ownUmbrella(const Game *g, V feet, float yaw) {
    if (!umbrellaUp(g) || g->p.riding || g->attack || g->dodge || g->shield || g->fight.conflict || g->line.active || g->cart.active)
        return;
    umbrella(feet, yaw, 1, SOUWESTER, 0x2f6f96, renderPose(g) * DT);
}

// Barometer. She's round, she's brown, and she's right.
static void barometer(const Game *g, float t) {
    const Site *s = sites + WEATHER_HEN;
    int mind = dayInMind(g->p.sunrises);
    V box = up(s->x, 0, s->z);
    contact(FIELD, s->x, s->z, .5f, .5f, 120);
    for (int k = 0; k < 4; k++) // A box that says THIS WAY UP, the wrong way up
        limb((V){box.x + (k & 1 ? .27f : -.27f), box.y - .2f, box.z + (k & 2 ? .27f : -.27f)}, (V){box.x + (k & 1 ? .24f : -.24f), box.y + .62f, box.z + (k & 2 ? .24f : -.24f)}, .045f, .04f, 4, 0x7a4a34);
    box3(box.x, box.y + .58f, box.z, .33f, .09f, .33f, 0xb98352);
    float hop = g->skies.hop ? .11f * fabsf(sinf(g->skies.hop * .24f)) : 0, sit = mind == DAY_SHOWERY ? -.1f : 0;
    float face = mind == DAY_WINDY ? 0 : PI + .5f * sinf(t * .4f);
    Stand q = {{box.x, box.y + .69f + hop + sit, box.z}, sinf(face), cosf(face), 1, 1};
    float peck = fmaxf(0, sinf(t * .7f)) * fmaxf(0, sinf(t * 5));
    for (int k = -1; k <= 1; k += 2)
        if (mind != DAY_SNOWY || k > 0) // On one leg
            part(&q, (V){.07f * k * (mind != DAY_SNOWY), -sit, 0}, (V){.07f * k, .16f, 0}, .014f, .02f, 4, 0xf2a83a);
    part(&q, (V){0, .2f, -.2f}, (V){0, .26f, -.02f}, .1f, .19f, 8, HENFEATHER);
    part(&q, (V){0, .26f, -.02f}, (V){0, .3f, .15f}, .19f, .1f, 8, shade(HENFEATHER, 1.1f));
    part(&q, (V){0, .3f, .1f}, (V){0, .5f - .1f * peck, .17f + .06f * peck}, .1f, .062f, 7, shade(HENFEATHER, 1.2f));
    V head = {0, .53f - .12f * peck, .18f + .08f * peck};
    part(&q, (V){head.x, head.y - .04f, head.z}, (V){head.x, head.y + .06f, head.z}, .07f, .05f, 7, shade(HENFEATHER, 1.25f));
    part(&q, (V){0, head.y, head.z + .05f}, (V){0, head.y - .015f, head.z + .14f}, .03f, .004f, 5, 0xf2b04a);
    for (int k = 0; k < 3; k++)
        part(&q, (V){0, head.y + .05f, head.z + .035f - .035f * k}, (V){0, head.y + .115f - .012f * k, head.z + .035f - .04f * k}, .02f, .012f, 4, REDCOMB);
    part(&q, (V){0, head.y - .03f, head.z + .07f}, (V){0, head.y - .09f, head.z + .07f}, .014f, .02f, 4, REDCOMB);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.055f * k, head.y + .015f, head.z + .035f}, (V){.066f * k, head.y + .015f, head.z + .04f}, .014f, .012f, 5, mind == DAY_FOGGY ? shade(HENFEATHER, .8f) : 0x1f1a28);
        part(&q, (V){.15f * k, .3f, .06f}, (V){.17f * k, .24f, -.2f}, .07f, .03f, 5, shade(HENFEATHER, .82f));
    }
    for (int k = -1; k <= 1; k++) // Tail
        part(&q, (V){.03f * k, .28f, -.16f}, (V){.07f * k, .47f - .03f * abs(k), -.28f}, .05f, .02f, 5, k ? shade(HENFEATHER, .75f) : 0x5c3a3a);
}
static void instruments(float x, float z) { // The parts the wind can't get at
    V m = up(x, 0, z);
    taper(x, m.y - .15f, z, .34f, .26f, .34f, 8, 0x8f98a8);
    for (int k = 0; k < 6; k++) // Red and white, so the clouds don't bump into it
        taper(x, m.y + .15f + .62f * k, z, .085f - .006f * k, .079f - .006f * k, .62f, 7, k % 2 ? VANE : MAST);
    // Rain gauge, with a small boat in it. A thermometer that only goes up.
    V jar = up(x - 1.1f, 0, z + .5f);
    limb((V){jar.x, jar.y - .1f, jar.z}, (V){jar.x, jar.y + .72f, jar.z}, .04f, .035f, 5, 0x7a4a34);
    taper(jar.x, jar.y + .72f, jar.z, .1f, .15f, .34f, 9, 0xbfe0ea);
    taper(jar.x, jar.y + 1.06f, jar.z, .15f, .2f, .07f, 9, BRASS);
    limb((V){jar.x - .06f, jar.y + 1.13f, jar.z}, (V){jar.x + .08f, jar.y + 1.13f, jar.z}, .035f, .03f, 5, VANE);
    tri((V){jar.x, jar.y + 1.15f, jar.z}, (V){jar.x + .09f, jar.y + 1.19f, jar.z + .02f}, (V){jar.x, jar.y + 1.36f, jar.z}, 0xfff4dc);
    // Room for two, and one of them's a hen
    V b0 = up(sites[WEATHER_SEAT].x, 0, sites[WEATHER_SEAT].z);
    for (int k = -1; k <= 1; k += 2) {
        box3(b0.x + .62f * k, b0.y - .15f, b0.z, .07f, .53f, .17f, 0x7a4a34);
        box3(b0.x, b0.y + .38f, b0.z + .115f * k, .8f, .06f, .105f, k > 0 ? 0xb98352 : 0xa9764a);
    }
    box3(b0.x - .45f, b0.y + .44f, b0.z, .23f, .05f, .18f, VANE); // One cushion. It's Barometer's.
    // The board says SUN. It has always said SUN.
    V n = up(x + .9f, 0, z + 1);
    limb((V){n.x, n.y - .1f, n.z}, (V){n.x, n.y + 1.2f, n.z}, .05f, .045f, 5, 0x7a4a34);
    box3(n.x, n.y + 1.02f, n.z - .02f, .42f, .56f, .035f, 0x2f4a66);
    box3(n.x, n.y + .97f, n.z - .02f, .46f, .05f, .05f, 0xb98352);
    box3(n.x, n.y + 1.58f, n.z - .02f, .46f, .05f, .05f, 0xb98352);
    float cy = n.y + 1.32f, cz = n.z - .075f;
    for (int k = 0; k < 8; k++) {
        float q = k * PI / 4, u = q + PI / 4;
        tri((V){n.x, cy, cz}, (V){n.x + .11f * sinf(q), cy + .11f * cosf(q), cz}, (V){n.x + .11f * sinf(u), cy + .11f * cosf(u), cz}, SOUWESTER);
        tri((V){n.x + .14f * sinf(q + .2f), cy + .14f * cosf(q + .2f), cz}, (V){n.x + .14f * sinf(u - .2f), cy + .14f * cosf(u - .2f), cz}, (V){n.x + .21f * sinf(q + .39f), cy + .21f * cosf(q + .39f), cz}, 0xffb04a);
    }
}
static void station(const Game *g, float t, const Weather *w) {
    const Site *s = sites + IZZY_BARR;
    if (inView(s->x, s->z, 1.2f)) {
        figure(g, forecaster, up(s->x, 0, s->z), PI + .5f, 6, 61);
    }
    noteFace(g, HEN_FACE, up(sites[WEATHER_HEN].x, .1f, sites[WEATHER_HEN].z), true);
    if (inView(sites[WEATHER_HEN].x, sites[WEATHER_HEN].z, 1.2f))
        barometer(g, t);
    float x = -33.9f, z = -32.2f;
    if (!inView(x, z, 2.6f))
        return;
    V m = up(x, 0, z);
    contact(FIELD, x, z, .6f, .6f, 130);
    contact(FIELD, sites[WEATHER_SEAT].x, sites[WEATHER_SEAT].z, .95f, .4f, 110);
    static Still still;
    if (!stillAgain(&still, 0)) {
        instruments(x, z);
        stillKeep(&still);
    }
    float top = m.y + 3.86f, turn = .7f + .35f * sinf(t * .31f) + .25f * w->wind * sinf(t * 2.3f), blow = clamp(w->wind, .12f, 1);
    float a = sinf(turn), b = cosf(turn);
    // The sock hangs limp, or stands straight out, or somewhere in between.
    V last = {x, top - .24f, z};
    for (int k = 0; k < 5; k++) {
        float droop = (1 - blow) * (.5f + .12f * k) + .05f * twoSpeeds(t, 3, 8, blow, k), out = .34f * cosf(droop * 1.3f), fall = .34f * sinf(droop * 1.3f);
        V next = {last.x - out, last.y - fall, last.z + .07f * sinf(t * 2.6f + k) * blow};
        limb(last, next, .17f - .022f * k, .155f - .022f * k, 8, k % 2 ? MAST : 0xff8a3a);
        last = next;
    }
    // A fish, because the cockerel was frightened of Barometer
    limb((V){x, top - .15f, z}, (V){x, top + .26f, z}, .025f, .02f, 5, BRASS);
    float y = top + .34f;
    limb((V){x - .42f * a, y, z - .42f * b}, (V){x, y + .01f, z}, .05f, .13f, 7, BRASS);
    limb((V){x, y + .01f, z}, (V){x + .36f * a, y, z + .36f * b}, .13f, .03f, 7, shade(BRASS, 1.12f));
    for (int k = -1; k <= 1; k += 2)
        tri((V){x - .38f * a, y, z - .38f * b}, (V){x - .62f * a, y + .15f * k, z - .62f * b}, (V){x - .54f * a, y, z - .54f * b}, shade(BRASS, .85f));
}

// Three snowballs, and what was lying about.
static void snowball(float x, float y, float z, float r) {
    taper(x, y - r, z, r * .45f, r * .87f, r * .5f, 9, SNOWSHADE);
    taper(x, y - r * .5f, z, r * .87f, r, r * .5f, 9, shade(SNOW, .96f));
    taper(x, y, z, r, r * .87f, r * .5f, 9, SNOW);
    taper(x, y + r * .5f, z, r * .87f, r * .3f, r * .47f, 9, 0xffffff);
}
static void snowman(const Game *g, float t, float lying) {
    const Site *s = sites + SNOW_HEAP;
    int rolled = snowRolled(&g->p);
    if (lying < .06f || !inView(s->x, s->z, 1.4f))
        return;
    float melt = clamp(.35f + .65f * lying, 0, 1);
    V m = up(s->x, 0, s->z);
    contact(FIELD, s->x, s->z, .8f, .8f, 110);
    if (!rolled) { // Good deep snow, all swept into a heap
        taper(m.x, m.y - .15f, m.z, .8f * melt, .45f * melt, .4f * melt, 9, SNOWSHADE);
        taper(m.x, m.y - .15f + .4f * melt, m.z, .45f * melt, .1f, .2f * melt, 9, SNOW);
        return;
    }
    float y = m.y + .42f * melt;
    snowball(m.x, y, m.z, .5f * melt);
    if (rolled < 2)
        return;
    y += .68f * melt;
    snowball(m.x, y, m.z, .36f * melt);
    if (rolled < FULL_SNOWMAN)
        return;
    float chest = y;
    y += .5f * melt;
    snowball(m.x, y, m.z, .25f * melt);
    float face = atan2f(g->p.x - m.x, g->p.z - m.z); // He's been watching you all along.
    if (dist(g->p.x - m.x, g->p.z - m.z) > 7)
        face = PI;
    Stand q = {{m.x, y, m.z}, sinf(face), cosf(face), melt, 1};
    part(&q, (V){0, -.02f, .2f}, (V){0, -.05f, .52f}, .045f, .006f, 6, 0xff7d3c);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){.09f * k, .07f, .2f}, (V){.095f * k, .07f, .245f}, .03f, .024f, 6, 0x1f1a28);
    for (int k = -2; k <= 2; k++) // A smile, one bit of coal at a time
        part(&q, (V){.055f * k, -.12f + .012f * k * k, .2f}, (V){.056f * k, -.12f + .012f * k * k, .235f}, .016f, .013f, 5, 0x1f1a28);
    static const Color wool[4] = {0xd9573f, 0x3f7f9c, 0x4f9a5c, 0x9a5aa6};
    Color scarf = wool[snowmen(&g->p) % 4];
    part(&q, (V){0, -.27f, 0}, (V){0, -.19f, 0}, .24f, .23f, 10, scarf);
    part(&q, (V){.13f, -.24f, .2f}, (V){.17f + .04f * sinf(t * 1.7f), -.56f, .3f}, .07f, .06f, 5, scarf);
    Stand body = {{m.x, chest, m.z}, q.s, q.c, melt, 1};
    for (int k = 0; k < 3; k++)
        part(&body, (V){0, .17f - .15f * k, .32f + .015f * k}, (V){0, .17f - .15f * k, .37f + .015f * k}, .03f, .025f, 6, 0x3a2f44);
    for (int k = -1; k <= 1; k += 2) { // One arm's waving
        float wave = k > 0 ? .5f + .14f * sinf(t * 3) : .12f;
        V hand = {.78f * k, .1f + wave, .08f};
        part(&body, (V){.3f * k, .08f, 0}, hand, .028f, .02f, 5, 0x5c3a2c);
        for (int j = -1; j <= 1; j++)
            part(&body, hand, (V){hand.x + .1f * k, hand.y + .1f * j + .05f, .08f}, .014f, .008f, 4, 0x5c3a2c);
    }
    switch (snowmen(&g->p) % 4) { // Whichever hat was going
    case 0: // A bucket
        part(&q, (V){0, .19f, 0}, (V){0, .46f, 0}, .2f, .15f, 9, 0x8fa6b8);
        part(&q, (V){0, .19f, 0}, (V){0, .22f, 0}, .215f, .21f, 9, 0x6b8094);
        break;
    case 1: // Izzy's second hat
        part(&q, (V){0, .16f, 0}, (V){0, .2f, 0}, .34f, .24f, 10, SOUWESTER);
        part(&q, (V){0, .2f, 0}, (V){0, .4f, 0}, .22f, .1f, 10, OILSKIN);
        break;
    case 2: // A plant pot, with the plant
        part(&q, (V){0, .18f, 0}, (V){0, .4f, 0}, .14f, .2f, 9, 0xc4704a);
        for (int k = 0; k < 4; k++)
            part(&q, (V){0, .38f, 0}, (V){.16f * sinf(k * 1.57f), .62f, .16f * cosf(k * 1.57f)}, .03f, .01f, 4, 0x5fa858);
        break;
    default: // His Majesty
        part(&q, (V){0, .18f, 0}, (V){0, .3f, 0}, .19f, .21f, 8, 0xffd25a);
        for (int k = 0; k < 6; k++)
            part(&q, (V){.19f * sinf(k * 1.047f), .29f, .19f * cosf(k * 1.047f)}, (V){.21f * sinf(k * 1.047f), .42f, .21f * cosf(k * 1.047f)}, .04f, .008f, 4, 0xffe48a);
    }
}
void weatherStation(const Game *g) {
    if (g->p.area != FIELD || dist(sites[IZZY_BARR].x - eye.x, sites[IZZY_BARR].z - eye.z) > 44)
        return;
    float t = renderPose(g) * DT;
    Weather w = weatherAt(&g->p);
    station(g, t, &w);
#if defined(__APPLE__)
    const Site *pile=sites+SNOW_HEAP;
    DFSight sight=dfSightBegin(g,up(pile->x,dfSnowHeight(&g->p),pile->z),.56f);
#endif
    snowman(g, t, w.lying);
#if defined(__APPLE__)
    dfSightEnd(sight);
#endif
}

// A box with a key in the side. A dancer comes out for every ten tunes.
static void dancer(int k, V at, float turn) {
    static const Color coat[DANCERS] = {0xf08a3c, 0xffe27a, 0x9a6a4a, 0x8fa8d8, 0xf6f0e6};
    Stand q = {at, sinf(turn), cosf(turn), .62f, 1};
    Color c = coat[k];
    part(&q, (V){0, 0, 0}, (V){0, .3f, 0}, .13f, .06f, 9, k == 3 ? 0x5a6aa8 : k == 1 ? 0xffc94a : SKIRT); // Everybody gets a skirt
    part(&q, (V){0, .28f, 0}, (V){0, .38f, 0}, .062f, .055f, 7, c);
    part(&q, (V){0, .38f, 0}, (V){0, .5f, 0}, .075f, .055f, 8, c);
    for (int e = -1; e <= 1; e += 2) {
        part(&q, (V){.05f * e, .32f, 0}, (V){.17f * e, .44f, .02f}, .022f, .016f, 5, c);
        if (k == 0 || k == 2 || k == 4)
            part(&q, (V){.045f * e, .47f, 0}, (V){.055f * e, k == 4 ? .68f : .57f, 0}, k == 2 ? .035f : .028f, k == 2 ? .03f : .006f, 5, k == 4 ? shade(c, .92f) : c);
        part(&q, (V){.028f * e, .45f, .058f}, (V){.028f * e, .45f, .072f}, .011f, .009f, 4, 0x1f1a28);
    }
    if (k == 1) // The duck
        part(&q, (V){0, .43f, .05f}, (V){0, .42f, .13f}, .03f, .02f, 5, 0xf2953a);
    if (k == 3) // The moon, who isn't very good at it yet
        part(&q, (V){0, .5f, 0}, (V){0, .55f, 0}, .05f, .01f, 8, 0xffffff);
    if (k == 0) {
        part(&q, (V){0, .41f, .05f}, (V){0, .4f, .12f}, .035f, .01f, 5, 0xfff0dc);
        part(&q, (V){0, .08f, -.1f}, (V){0, .2f, -.24f}, .03f, .05f, 6, c);
    }
}
void musicBox(const Game *g) {
    const Site *s = sites + MUSIC_BOX;
    if (!inView(s->x, s->z, 1.4f))
        return;
    float t = renderPose(g) * DT, x = s->x, z = s->z;
    bool wound = g->p.boxTune > 0;
    contact(TREASURE_HALL, x, z, .85f, .85f, 150);
    for (int k = 0; k < 6; k++) { // Six little lion feet, all different lions
        float a = k * 1.047f;
        taper(x + .46f * sinf(a), .03f, z + .46f * cosf(a), .075f, .05f, .12f, 6, BRASS);
    }
    taper(x, .14f, z, .56f, .6f, .1f, 12, WALNUT);
    taper(x, .24f, z, .54f, .54f, .46f, 12, MAHOGANY);
    for (int k = 0; k < 12; k++) { // Mother-of-pearl moons and stars, one to a side
        float a = (k + .5f) * PI / 6, r = .536f, u = cosf(a), v = -sinf(a), lift = .47f, big = k % 2 ? .075f : .055f;
        V m = {x + r * sinf(a), lift, z + r * cosf(a)};
        tri((V){m.x - big * u, m.y, m.z - big * v}, (V){m.x, m.y + big * 1.6f, m.z}, (V){m.x + big * u, m.y, m.z + big * v}, k % 2 ? 0xffe9a0 : 0xc8f0ea);
        tri((V){m.x + big * u, m.y, m.z + big * v}, (V){m.x, m.y - big * 1.6f, m.z}, (V){m.x - big * u, m.y, m.z - big * v}, k % 2 ? 0xffe9a0 : 0xc8f0ea);
    }
    taper(x, .7f, z, .6f, .57f, .07f, 12, BRASS);
    float spin = wound ? t * .5f : 0;
    for (int k = 0; k < 12; k++) { // The stage goes round
        float a = spin + k * PI / 6, b = a + PI / 6;
        tri((V){x, .79f, z}, (V){x + .52f * sinf(a), .785f, z + .52f * cosf(a)}, (V){x + .52f * sinf(b), .785f, z + .52f * cosf(b)}, k % 2 ? 0x2f4a86 : 0x3f62a6);
    }
    int out = (int)fminf(DANCERS, tunesHeard(&g->p) / 10);
    for (int k = 0; k < out; k++) {
        float a = spin + k * 2 * PI / DANCERS, bob = wound ? .035f * fabsf(sinf(t * 3 + k)) : 0;
        dancer(k, (V){x + .33f * sinf(a), .79f + bob, z + .33f * cosf(a)}, wound ? a + t * (k % 2 ? -2 : 2) : a);
    }
    taper(x, .79f, z, .035f, .03f, .5f, 6, BRASS); // And a gold star in the middle
    for (int k = 0; k < 5; k++) {
        float a = -spin + k * 2 * PI / 5, b = a + PI / 5, c = a - PI / 5;
        for (int e = -1; e <= 1; e += 2)
            tri((V){x + .05f * sinf(b), 1.38f, z + .05f * cosf(b)}, (V){x + .15f * sinf(a), 1.38f, z + .15f * cosf(a)}, (V){x, 1.38f + .06f * e, z}, e > 0 ? 0xffe48a : 0xe2ae4c),
            tri((V){x + .15f * sinf(a), 1.38f, z + .15f * cosf(a)}, (V){x + .05f * sinf(c), 1.38f, z + .05f * cosf(c)}, (V){x, 1.38f + .06f * e, z}, e > 0 ? 0xffd25a : 0xc9953a);
    }
    float key = wound ? t * 1.2f : .4f; // The key sticks out on the side that the carpet comes from
    V in = {x, .46f, z - .54f}, tip = {x, .46f, z - .78f};
    limb(in, tip, .03f, .03f, 6, BRASS);
    for (int e = -1; e <= 1; e += 2)
        limb(tip, (V){x + .15f * e * cosf(key), .46f + .15f * e * sinf(key), z - .8f}, .03f, .055f, 6, shade(BRASS, 1.1f));
    if (wound)
        for (int k = 0; k < 4; k++) { // Notes
            float q = fmodf(t * .32f + k * .25f, 1), a = k * 1.7f + t * .5f, r = .2f + .5f * q;
            V n = {x + r * sinf(a), 1.45f + .9f * q, z + r * cosf(a)};
            int first = nv;
            limb(n, (V){n.x, n.y + .14f * (1 - q), n.z}, .009f, .009f, 3, 0xffe9a0);
            taper(n.x - .025f, n.y - .025f, n.z, .034f * (1 - q), .022f * (1 - q), .035f, 5, k % 2 ? 0xffc0d8 : 0xffe9a0);
            aglow(first);
        }
}
