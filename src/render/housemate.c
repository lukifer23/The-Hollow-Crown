#include "dungeon.h"
#include "interface.h"
#include "masonry.h"
#include "rig.h"
#include "conversations.h"
#include "animal.h"
#if defined(DF_IOS_PORT)
#include "standing.h"
#include "DFSight.h"
#include "DFWorldTap.h"
#endif

// Three newcomers, everything they brought with them, and one party.
enum { TIMBER = 0x7a4a34, PALETIMBER = 0xc9955c, CREAMY = 0xf4ead2, BRASSWORK = 0xe2ae4c, REDDISH = 0xe0705a, LEAFY = 0x5f9a52, INKY = 0x2c2a44 };
static const Color bunting[] = {0xe0705a, 0xffd25a, 0x6fb0c0, 0x9f86c4, 0x8fce78};
const Guest mateLooks[NEWCOMERS] = {{2, 1, 4, 3, 2, SMITH_APRON}, {4, 3, 1, 2, 3, POST_RIDER}, {6, 2, 5, 4, 1, PATCHWORK}};

static V onGrass(float x, float y, float z) {
    return (V){x, ground(x, z) + y, z};
}
static void crate(float x, float y, float z, float w, float h, float d, Color c) {
    box3(x, ground(x, z) + y, z, w, h, d, c);
}
static void cone(float x, float y, float z, float r, float top, float h, int n, Color c) {
    taper(x, ground(x, z) + y, z, r, top, h, n, c);
}
static void hoop(V m, float r, float w, Color c, bool across) {
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6;
        V p = {m.x + (across ? r * sinf(a) : 0), m.y + r * cosf(a), m.z + (across ? 0 : r * sinf(a))};
        V q = {m.x + (across ? r * sinf(b) : 0), m.y + r * cosf(b), m.z + (across ? 0 : r * sinf(b))};
        linkBeam(p, q, w, w, 4, c);
    }
}
static void pieStall(float x, float y, float z, bool tasting) {
    box3(x, y + .5f, z, 1.85f, .34f, .5f, 0xf0c56a);
    box3(x, y + .84f, z, 1.95f, .07f, .6f, PALETIMBER);
    for (int k = -1; k <= 1; k += 2) {
        V hub = {x + 1.25f * k, y + .45f, z - .54f};
        hoop(hub, .43f, .045f, REDDISH, true);
        for (int i = 0; i < 6; i++)
            limb(hub, (V){hub.x + .42f * sinf(i * PI / 3), hub.y + .42f * cosf(i * PI / 3), hub.z}, .022f, .022f, 4, CREAMY);
        limb((V){x + 1.8f * k, y + .9f, z + .5f}, (V){x + 1.8f * k, y + 2.5f, z + .5f}, .045f, .045f, 5, TIMBER);
        limb((V){x + 1.8f * k, y + .9f, z - .5f}, (V){x + 1.8f * k, y + 2.32f, z - .5f}, .045f, .045f, 5, TIMBER);
    }
    for (int i = 0; i < 8; i++) { // A striped awning
        float a = x - 2.05f + i * .5125f;
        quad((V){a, y + 2.2f, z - .85f}, (V){a + .5125f, y + 2.2f, z - .85f}, (V){a + .5125f, y + 2.62f, z + .62f}, (V){a, y + 2.62f, z + .62f}, i % 2 ? REDDISH : CREAMY);
        tri((V){a + .5125f, y + 2.2f, z - .85f}, (V){a, y + 2.2f, z - .85f}, (V){a + .256f, y + 1.98f, z - .87f}, i % 2 ? REDDISH : CREAMY);
    }
    static const float at[PIES] = {8.4f, 9.7f, 11};
    for (int i = 0; i < PIES; i++) {
        float px = at[i], py = y + .91f, pz = z - .25f, h = i == 2 ? .42f : .14f;
        taper(px, py, pz, .24f, .3f, .05f, 11, 0xdfe6ea);
        if (!tasting && i == 1) { // Somebody's had it
            taper(px + .05f, py + .05f, pz, .03f, .02f, .02f, 4, 0xd99a52);
            continue;
        }
        taper(px, py + .05f, pz, .25f, .29f, h, 11, 0xd99a52);
        taper(px, py + .05f + h, pz, .31f, .2f, .07f, 11, 0xeebb6c);
        if (i == 0)
            for (int k = 0; k < 5; k++) {
                float a = k * 2 * PI / 5;
                tri((V){px + .05f * sinf(a - .7f), py + .275f, pz + .05f * cosf(a - .7f)}, (V){px + .05f * sinf(a + .7f), py + .275f, pz + .05f * cosf(a + .7f)}, (V){px + .15f * sinf(a), py + .28f, pz + .15f * cosf(a)}, 0xfff0b0);
            }
        if (i == 2) // A bit of stripy wool, sticking out
            limb((V){px + .2f, py + .3f, pz - .2f}, (V){px + .3f, py + .12f, pz - .3f}, .05f, .035f, 5, REDDISH);
    }
}
static void pieCart(const Game *g, float t) {
    const float x = 9.7f, z = 13.3f, y = ground(x, z);
    contact(FIELD, x, z, 1.9f, .7f, 130);
    bool tasting = companyOpen(&g->p, PIE_PLATE);
    static Still still;
    if (!stillAgain(&still, tasting)) {
        pieStall(x, y, z, tasting);
        stillKeep(&still);
    }
    for (int k = 0; tasting && k < 3; k++) { // The middle one's hot
        float q = fmodf(t * .5f + k / 3.f, 1);
        taper(x + .07f * sinf(t * 2 + 2 * k), y + 1.21f + .7f * q, z - .25f, .05f + .05f * q, .06f + .05f * q, .1f, 5, 0xf6f2ea);
    }
}
static void deskAndSign(float x, float y, float z) {
    for (int k = 0; k < 4; k++)
        limb(onGrass(x + (k & 1 ? .38f : -.38f), 0, z + (k & 2 ? .72f : -.72f)), (V){x + (k & 1 ? .34f : -.34f), y + .8f, z + (k & 2 ? .68f : -.68f)}, .04f, .05f, 5, TIMBER);
    box3(x, y + .78f, z, .5f, .07f, .85f, PALETIMBER);
    for (int i = 0; i < 5; i++) // Rolled up, in a barrel that has been spoken to
        limb((V){x + .1f + .09f * sinf(i * 1.3f), y + .3f, z + 1.45f + .09f * cosf(i * 1.3f)}, (V){x + .1f + .3f * sinf(i * 1.3f), y + 1.05f + .1f * (i % 3), z + 1.45f + .3f * cosf(i * 1.3f)}, .05f, .05f, 6, i % 2 ? 0xf6e6be : 0xe8d2a0);
    cone(x + .1f, 0, z + 1.45f, .3f, .36f, .35f, 9, TIMBER);
    cone(x + .1f, .35f, z + 1.45f, .36f, .3f, .33f, 9, 0x8a5a40);
    // A signpost. All of it points at the same bush.
    limb(onGrass(x + .9f, 0, z - 1.1f), onGrass(x + .9f, 2.5f, z - 1.1f), .06f, .05f, 6, TIMBER);
    for (int i = 0; i < 4; i++) {
        float h = y + 2.3f - .34f * i, a = .1f * sinf(i * 2.3f);
        Color c = bunting[i];
        float v = z - 1.2f - .015f * i; // Each behind the last
        quad((V){x + 1.02f, h - .12f, v + .03f}, (V){x + .1f, h - .12f + a, v}, (V){x + .1f, h + .12f + a, v}, (V){x + 1.02f, h + .12f, v + .03f}, c);
        tri((V){x + .1f, h - .17f + a, v}, (V){x - .14f, h + a, v}, (V){x + .1f, h + .17f + a, v}, c);
    }
}
static void mapDesk(const Game *g, float t) {
    const float x = 21.2f, z = 1.6f, y = ground(x, z);
    contact(FIELD, x, z, .8f, 1.1f, 130);
    static Still still;
    if (!stillAgain(&still, 0)) {
        deskAndSign(x, y, z);
        stillKeep(&still);
    }
    float flap = .05f * sinf(t * 2.3f);
    quad((V){x - .42f, y + .86f, z + .6f}, (V){x - .42f, y + .86f, z - .6f}, (V){x + .34f, y + .86f, z - .6f}, (V){x + .34f, y + .86f + flap, z + .6f}, 0xf6e6be);
    int corners = 0;
    for (int i = 0; i < MAP_CORNERS; i++)
        corners += favorsDone(&g->p, HOLLIS_TOO) || (g->company.corners >> i & 1);
    static const Color patch[] = {0x8fc07a, 0x7ab8d4, 0xe0a45a};
    for (int i = 0; i < corners; i++)
        quad((V){x - .36f + .23f * i, y + .872f, z + .2f}, (V){x - .36f + .23f * i, y + .872f, z - .4f}, (V){x - .16f + .23f * i, y + .872f, z - .4f}, (V){x - .16f + .23f * i, y + .872f, z + .2f}, patch[i]);
}
static void hornAssembly(float x, float y, float z, float blow) {
    static const float path[][3] = {{1.5f, .5f, 0}, {.9f, .42f, .16f}, {.1f, .5f, .26f}, {-.6f, .78f, .16f}, {-.8f, 1.3f, -.02f}, {-.45f, 1.75f, -.12f}, {.1f, 1.86f, -.06f}, {.46f, 1.6f, .1f}, {.3f, 1.2f, .2f}, {-.2f, 1.12f, .1f}, {-.5f, 1.5f, -.1f}, {-.5f, 2.2f, -.22f}};
    for (int i = 0; i + 1 < (int)COUNT(path); i++) {
        float r = .05f + .016f * i, s = .05f + .016f * (i + 1);
        linkBeam((V){x + path[i][0], y + path[i][1], z + path[i][2]}, (V){x + path[i + 1][0], y + path[i + 1][1], z + path[i + 1][2]}, r, s, 8, i % 2 ? BRASSWORK : 0xefc266);
    }
    V bell = {x - .5f, y + 2.2f, z - .22f};
    limb(bell, (V){bell.x + .02f, bell.y + .45f, bell.z - .36f}, .24f, .5f + blow, 11, BRASSWORK);
    limb((V){bell.x + .02f, bell.y + .45f, bell.z - .36f}, (V){bell.x + .03f, bell.y + .62f, bell.z - .6f}, .5f + blow, .95f + 2 * blow, 12, 0xefc266);
    limb((V){bell.x + .03f, bell.y + .6f, bell.z - .58f}, (V){bell.x + .03f, bell.y + .605f, bell.z - .586f}, .84f + 2 * blow, .84f + 2 * blow, 12, 0x6a3a3c);
}
// Pedals, for smaller feet than Perrin's
static void pedals(float x, float y, float z) {
    for (int k = -1; k <= 1; k += 2)
        limb(onGrass(x + .7f * k, 0, z + .5f), (V){x + .2f * k, y + 1.1f, z + .12f}, .05f, .045f, 5, TIMBER);
    static const float at[PEDALS] = {-17.9f, -16.6f, -15.3f};
    for (int i = 0; i < PEDALS; i++) {
        V from = onGrass(at[i], .1f, z - .95f);
        crate(at[i], 0, z - .95f, .26f, .08f, .34f, TIMBER);
        crate(at[i], .1f, z - .98f, .22f, .06f, .3f, bunting[i]);
        limb(from, (V){x + .3f * (i - 1), y + .5f + .2f * i, z + .1f}, .025f, .025f, 4, BRASSWORK);
    }
}
static void bigHorn(const Game *g, float t) {
#if defined(DF_IOS_PORT)
    Point stand=dfHornStand(),rim=dfHornRim();
    float x=stand.x,z=stand.z,y=ground(x,z);
#else
    const float x = -16.6f, z = 13.4f, y = ground(x, z);
#endif
    contact(FIELD, x, z, 1.5f, .8f, 140);
    float blow = g->sound == HORN_LOW || g->sound == HORN_MIDDLE || g->sound == HORN_NOTE ? .05f : 0;
    static Still still[2]; // Quiet, and not
#if defined(DF_IOS_PORT)
    DFSight bell=dfSightBegin(g,(V){rim.x,y+3.46f,rim.z},.96f+2*blow);
    if (g->page==PLAY) {
        // The mouth can overhang the lens even after its axis has
        // crossed behind us. Keep the feet and pedal linkage readable.
        float dx=eye.x-rim.x,dy=eye.y-y-2.82f,dz=eye.z-rim.z;
        float d=sqrtf(dx*dx+dy*dy+dz*dz);
        float fade=clamp((d-1.08f)/.76f,0,1);
        int level=(int)(16*fade*fade*(3-2*fade)+.5f);
        if (level<bell.level) bell.level=level;
        for (int i=0;i<PEDALS;++i) {
            float px=sites[HORN_PEDAL+i].x;
            dfWorldSite(HORN_PEDAL+i,onGrass(px,0,z-.98f),.21f,.30f);
        }
    }
    if (bell.level<16) {
        hornAssembly(x,y,z,blow);
        dfSightEnd(bell);
        pedals(x,y,z);
    } else
#endif
    if (!stillAgain(still + (blow > 0), 0)) {
        hornAssembly(x, y, z, blow);
        pedals(x,y,z);
        stillKeep(still + (blow > 0));
    }
    if (favorsDone(&g->p, PERRIN_TOO) == FAVORS) { // He's in the band now
        float hop = .06f * fabsf(sinf(t * 2.1f));
        V f = {x + 1.5f, y + .62f + hop, z - .02f};
        taper(f.x, f.y, f.z, .11f, .06f, .1f, 7, 0x6fc05a);
        for (int k = -1; k <= 1; k += 2)
            taper(f.x + .045f * k, f.y + .09f, f.z - .05f, .03f, .025f, .04f, 5, 0xfff6dc);
    }
}
// Still there while you're reading about it, even if that was the last of it.
static bool stillThere(const Game *g, int site) {
    return companyOpen(&g->p, site) || (g->page == TALK && g->dialog == site);
}
static void favorPieces(const Game *g, float t) {
    for (int i = 0; i < MAP_CORNERS; i++) {
        const Site *s = sites + MAP_CORNER + i;
        if (!stillThere(g, MAP_CORNER + i) || !inView(s->x, s->z, 1))
            continue;
        limb(onGrass(s->x, 0, s->z), onGrass(s->x + .1f, 1.3f, s->z), .03f, .02f, 4, TIMBER);
        if (g->company.corners >> i & 1)
            continue;
        float f = .12f * sinf(t * 5 + i);
        V a = onGrass(s->x + .08f, 1.25f, s->z);
        quad(a, (V){a.x, a.y - .5f, a.z}, (V){a.x + .55f, a.y - .46f, a.z + f}, (V){a.x + .6f, a.y + .04f, a.z - f}, 0xfff6dc);
        quad((V){a.x + .1f, a.y - .1f, a.z - .02f}, (V){a.x + .1f, a.y - .3f, a.z - .02f}, (V){a.x + .4f, a.y - .28f, a.z + .7f * f - .02f}, (V){a.x + .4f, a.y - .08f, a.z - .7f * f - .02f}, bunting[i]);
    }
    static const Color cloth[FLAGS_OUT] = {0xe0584a, 0x5f8ad8, 0xffd040};
    for (int i = 0; i < FLAGS_OUT; i++) {
        const Site *s = sites + MAP_FLAG + i;
        if (!stillThere(g, MAP_FLAG + i) || !inView(s->x, s->z, 2))
            continue;
        limb(onGrass(s->x, 0, s->z), onGrass(s->x, 2.6f, s->z), .04f, .03f, 5, CREAMY);
        V a = onGrass(s->x, 2.55f, s->z);
        float f = .16f * sinf(t * 3.4f + i);
        quad(a, (V){a.x, a.y - .7f, a.z}, (V){a.x + .55f, a.y - .66f, a.z + f}, (V){a.x + .55f, a.y - .02f, a.z + f}, cloth[i]);
        quad((V){a.x + .55f, a.y - .02f, a.z + f}, (V){a.x + .55f, a.y - .66f, a.z + f}, (V){a.x + 1.05f, a.y - .6f, a.z - f}, (V){a.x + 1.05f, a.y - .06f, a.z - f}, shade(cloth[i], .92f));
    }
    if (stillThere(g, PIN_GOOSE)) {
        Point at = gooseAt(g);
        if (inView(at.x, at.z, 1.5f)) {
            float to = atan2f(g->p.x - at.x, g->p.z - at.z) + (g->page == TALK || g->company.hop == GOOSE_HOPS - 1 ? 0 : PI);
            V feet = onGrass(at.x, 0, at.z);
            contact(FIELD, at.x, at.z, .5f, .4f, 140);
            valleyAnimal(BARLEY_GOOSE, feet, to, t, t * 3, .2f, 1, (Point){0, 0}, 0, 0);
            V beak = {feet.x + .55f * sinf(to), feet.y + .98f, feet.z + .55f * cosf(to)};
            limb((V){beak.x - .34f * cosf(to), beak.y, beak.z + .34f * sinf(to)}, (V){beak.x + .34f * cosf(to), beak.y, beak.z - .34f * sinf(to)}, .06f, .06f, 7, PALETIMBER);
        }
    }
}
static void archFlags(float x, float y, float z, float t, bool strings) {
    for (int k = -1; k <= 1; k += 2) { // Flags to a pole on each side
        V pole = onGrass(x + 4.6f * k, 2.5f, z - .6f), top = {x + 1.25f * k, y + 2, z};
        if (strings)
            limb(onGrass(x + 4.6f * k, 0, z - .6f), pole, .05f, .04f, 5, CREAMY);
        for (int i = 0; i < 7; i++) {
            float u = i / 7.f, v = (i + 1) / 7.f, sag = .5f;
            V a = {pole.x + (top.x - pole.x) * u, pole.y + (top.y - pole.y) * u - sag * u * (1 - u) * 4 * .5f, pole.z + (top.z - pole.z) * u};
            V b = {pole.x + (top.x - pole.x) * v, pole.y + (top.y - pole.y) * v - sag * v * (1 - v) * 4 * .5f, pole.z + (top.z - pole.z) * v};
            if (strings) {
                limb(a, b, .01f, .01f, 3, CREAMY);
                continue;
            }
            tri(a, b, (V){.5f * (a.x + b.x), .5f * (a.y + b.y) - .32f, a.z + .05f * sinf(t * 4 + i)}, bunting[(i + (k > 0) * 2) % 5]);
            tri(b, a, (V){.5f * (a.x + b.x), .5f * (a.y + b.y) - .32f, a.z + .05f * sinf(t * 4 + i)}, bunting[(i + (k > 0) * 2) % 5]);
        }
    }
}
static void archAndTable(float x, float y, float z, bool blooms, bool cake) {
    for (int k = -1; k <= 1; k += 2)
        limb(onGrass(x + 1.25f * k, 0, z), (V){x + 1.25f * k, y + 1.7f, z}, .08f, .07f, 6, PALETIMBER);
    for (int i = 0; i < 9; i++) {
        float a = -PI / 2 + i * PI / 9, b = a + PI / 9;
        limb((V){x + 1.25f * sinf(a), y + 1.7f + 1.1f * cosf(a), z}, (V){x + 1.25f * sinf(b), y + 1.7f + 1.1f * cosf(b), z}, .075f, .075f, 6, PALETIMBER);
    }
    for (int i = 0; i < 17; i++) { // Leaves all the way round, and flowers if somebody brought them
        float a = -PI / 2 + i * PI / 16, px = x + 1.3f * sinf(a), py = y + 1.72f + 1.16f * cosf(a);
        limb((V){px, py, z}, (V){px + .24f * sinf(a + (i % 2 ? .8f : -.8f)), py + .24f * cosf(a + (i % 2 ? .8f : -.8f)), z - .1f}, .09f, .01f, 4, i % 3 ? LEAFY : 0x7fb860);
        if (blooms && i % 2 == 0) {
            limb((V){px, py, z - .1f}, (V){px, py + .02f, z - .2f}, .05f, .14f, 6, i % 4 ? 0xffd25a : 0xfff0c8);
            limb((V){px, py + .01f, z - .17f}, (V){px, py + .02f, z - .22f}, .05f, .05f, 5, REDDISH);
        }
    }
    // The table. A plate, or five layers.
    float tx = x - 2.6f, tz = z + .3f, ty = ground(tx, tz);
    taper(tx, ty, tz, .3f, .12f, .7f, 6, TIMBER);
    taper(tx, ty + .7f, tz, .75f, .75f, .07f, 12, CREAMY);
    taper(tx, ty + .77f, tz, .42f, .46f, .04f, 11, 0xdfe6ea);
    if (cake) {
        for (int i = 0; i < 5; i++)
            taper(tx, ty + .81f + .17f * i, tz, .4f - .07f * i, .4f - .07f * i, .15f, 11, i % 2 ? 0xf4b6bd : 0xfff6e6);
        for (int i = 0; i < 10; i++)
            taper(tx + .36f * sinf(i * .63f), ty + .95f, tz + .36f * cosf(i * .63f), .035f, .02f, .05f, 5, bunting[i % 5]);
        taper(tx - .05f, ty + 1.66f, tz, .03f, .025f, .1f, 5, REDDISH);
        taper(tx + .05f, ty + 1.66f, tz, .03f, .025f, .1f, 5, 0x6fb0c0);
    }
    archFlags(x, y, z, 0, true);
}
static void archway(const Game *g, float t) {
    const float x = ARCH_X, z = ARCH_Z, y = ground(x, z);
    bool blooms = g->p.company & FLOWERS_UP, cake = g->p.company & CAKE_MADE && !livesWithYou(&g->p);
    static Still still;
    if (!stillAgain(&still, blooms * 2 + cake)) {
        archAndTable(x, y, z, blooms, cake);
        stillKeep(&still);
    }
    archFlags(x, y, z, t, false);
}
// A chair with the biggest wheels Talla could find.
void frontRow(const Game *g, float x, float z, float yaw) {
    float y = surface(g->p.area, x, z), s = sinf(yaw), c = cosf(yaw);
    contact(g->p.area, x, z, .7f, .7f, 140);
    for (int k = -1; k <= 1; k += 2) {
        V hub = {x + .42f * k * c, y + .46f, z - .42f * k * s};
        for (int i = 0; i < 12; i++) {
            float a = i * PI / 6, b = a + PI / 6;
            V p = {hub.x + .44f * sinf(a) * s, hub.y + .44f * cosf(a), hub.z + .44f * sinf(a) * c};
            V q = {hub.x + .44f * sinf(b) * s, hub.y + .44f * cosf(b), hub.z + .44f * sinf(b) * c};
            linkBeam(p, q, .04f, .04f, 4, REDDISH);
            if (i % 3 == 0)
                limb(hub, p, .018f, .018f, 3, CREAMY);
        }
    }
    // Both wheels share the axle. The blanket rests across the
    // footboard. Tor keeps the three party ribbons away from the rim.
    limb((V){x-.45f*c,y+.46f,z+.45f*s},(V){x+.45f*c,y+.46f,z-.45f*s},.045f,.045f,6,TIMBER);
    for (int k=-1;k<=1;k+=2)
        limb((V){x+.28f*c*k,y+.45f,z-.28f*s*k},
             (V){x+.28f*c*k+.48f*s,y+.19f,z-.28f*s*k+.48f*c},.03f,.03f,5,TIMBER);
    limb((V){x-.31f*c+.48f*s,y+.19f,z+.31f*s+.48f*c},
         (V){x+.31f*c+.48f*s,y+.19f,z-.31f*s+.48f*c},.084f,.084f,6,PALETIMBER);
    if (celebrating(g)) {
        float t=g->poseTime*DT;
        for (int k=0;k<3;++k) {
            float dx=k==2?.33f:-.32f;
            V a={x+dx*c-.31f*s,y+1.17f-.095f*(k==1),z-dx*s-.31f*c};
            for (int i=0;i<4;++i) {
                V b={a.x-.175f,a.y+.046f*sinf(t*4-i+k)-.055f,a.z+.043f*cosf(t*3-i+k)};
                linkBeam(a,b,.033f,.03f,4,bunting[k]);
                a=b;
            }
        }
        V mouth={x+.127f*s,y+1.126f,z+.127f*c};
        limb(mouth,(V){x+.28f*s,y+1.093f,z+.28f*c},.025f,.055f,5,BRASSWORK);
    }
    V low = {x - .3f * s, y + .44f, z - .3f * c};
    limb((V){low.x - .3f * c, low.y, low.z + .3f * s}, (V){low.x - .32f * c, low.y + .72f, low.z + .32f * s}, .04f, .04f, 5, TIMBER);
    limb((V){low.x + .3f * c, low.y, low.z - .3f * s}, (V){low.x + .32f * c, low.y + .72f, low.z - .32f * s}, .04f, .04f, 5, TIMBER);
    quad((V){low.x + .32f * c, low.y + .1f, low.z - .32f * s}, (V){low.x - .32f * c, low.y + .1f, low.z + .32f * s}, (V){low.x - .32f * c, low.y + .7f, low.z + .32f * s}, (V){low.x + .32f * c, low.y + .7f, low.z - .32f * s}, 0x6fb0c0);
    figure(g, (Guest){3, 2, 0, 5, 1, SITTING_DOWN | STILL_SMALL}, (V){x, y + .1f, z}, yaw, 0, 67);
    limb((V){x + .02f * s, y + .56f, z + .02f * c}, (V){x + .44f * s, y + .5f, z + .44f * c}, .24f, .2f, 7, 0x5fa8b8);
    limb((V){x + .1f * s, y + .6f, z + .1f * c}, (V){x + .4f * s, y + .54f, z + .4f * c}, .2f, .2f, 7, 0xffd25a);
}
bool celebrating(const Game *g) {
    return g->page == TALK && g->dialog == GREEN_ARCH && g->company.scene > 0;
}
static void party(const Game *g, float t) {
    int who = partnerOf(&g->p), scene = g->company.scene;
    float y = ground(ARCH_X, ARCH_Z);
    // The two of you, under the arch, facing whoever's come
    V left = onGrass(ARCH_X - .48f, 0, ARCH_Z - .1f), right = onGrass(ARCH_X + .48f, 0, ARCH_Z - .1f);
    float turn = scene >= 3 ? .9f : .25f;
    static Game you;
    you.p = g->p;
    you.p.x = left.x;
    you.p.z = left.z;
    you.p.riding = 0;
    you.p.weapon = 0; // Not today
    you.p.yaw = PI - turn;
    you.page = PLAY;
    you.opt = g->opt;
    you.tick = g->tick;
    you.poseTime = g->poseTime;
    traveler(&you, left, PI - turn);
    figure(g, mateLooks[who], right, PI + turn, 0, 83);
    static const int faces[] = {KEEPER, INNKEEPER, SMITH, GUARD, SHEPHERD};
    static const Point seats[] = {{-25.2f, 8.9f}, {-24.3f, 7.4f}, {-20.7f, 7.4f}, {-19.8f, 8.7f}, {-19.2f, 10}};
    for (int i = 0; i < (int)COUNT(faces); i++) {
        float hop = scene >= 5 ? .16f * fabsf(sinf(t * 4 + i * 1.7f)) : 0;
        V at = onGrass(seats[i].x, hop, seats[i].z);
        visitor(g, faces[i], at, atan2f(ARCH_X - at.x, ARCH_Z - at.z), 0, false);
    }
    for (int i = 0, k = 0; i < NEWCOMERS; i++)
        if (i != who) {
            V at = onGrass(k ? -19.4f : -25.9f, scene >= 5 ? .16f * fabsf(sinf(t * 4.4f + i)) : 0, k ? 11.4f : 10.3f);
            figure(g, mateLooks[i], at, atan2f(ARCH_X - at.x, ARCH_Z - at.z), 0, 97 + i);
            k++;
        }
    frontRow(g, -22.5f, 8.2f, 0);
    if (scene >= 5) {
        V feet = onGrass(-24.2f, 0, 10.4f);
        valleyAnimal(BARLEY_GOOSE, feet, .9f, t, t * 3, .2f, 1, (Point){0, 0}, 0, 0);
        for (int i = 0; i < 46; i++) { // Petals
            float q = fmodf(t * .22f + i * .137f, 1), a = i * 2.4f + t * .4f, r = .5f + 3.1f * fmodf(i * .381f, 1);
            V m = {ARCH_X + r * sinf(a), y + 4 - 4 * q, ARCH_Z - 1.6f + .9f * r * cosf(a)};
            float w = .07f + .03f * (i % 3), f = sinf(t * 5 + i);
            quad((V){m.x - w, m.y, m.z}, (V){m.x, m.y - w * f, m.z - w}, (V){m.x + w, m.y, m.z}, (V){m.x, m.y + w * f, m.z + w}, bunting[i % 5]);
        }
    }
}
void newcomersScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    if (p->area == HOME) {
        if (companyOpen(p, INDOOR_MATE))
            figure(g, mateLooks[partnerOf(p)], (V){sites[INDOOR_MATE].x, 0, sites[INDOOR_MATE].z}, .4f, 5, 83);
        return;
    }
    if (p->area != FIELD)
        return;
#if defined(DF_IOS_PORT)
    dfSunShop(g);
#endif
    if (inView(9.7f, 13.3f, 3.4f))
        pieCart(g, t);
    if (inView(21.2f, 1.6f, 2.6f))
        mapDesk(g, t);
    if (inView(-16.6f, 13.4f, 3))
        bigHorn(g, t);
    favorPieces(g, t);
    bool on = celebrating(g);
    for (int i = 0; i < NEWCOMERS; i++)
        if (!on && companyOpen(p, JUNIPER + i)) {
            const Site *s = sites + JUNIPER + i;
            static const float homes[NEWCOMERS] = {PI, -PI / 2, PI};
            figure(g, mateLooks[i], onGrass(s->x, 0, s->z), homes[i], 6, NEWCOMER_POSE + i);
        }
    if (partnerOf(p) >= 0 && inView(ARCH_X, ARCH_Z, 5.4f))
        archway(g, t);
    if (on)
        party(g, t);
    if (companyOpen(p, GARDEN_MATE)) {
        const Site *s = sites + GARDEN_MATE;
        figure(g, mateLooks[partnerOf(p)], onGrass(s->x, 0, s->z), 1.8f, 4, 83);
        if (inView(s->x, s->z, 2)) { // A can, and a basket with yesterday in it
            cone(s->x + .7f, 0, s->z - .5f, .17f, .15f, .3f, 8, 0x6fb0c0);
            limb(onGrass(s->x + .85f, .1f, s->z - .5f), onGrass(s->x + 1.15f, .32f, s->z - .42f), .035f, .03f, 5, 0x6fb0c0);
            cone(s->x - .6f, 0, s->z - .6f, .2f, .28f, .22f, 8, PALETIMBER);
            for (int i = 0; i < 3; i++)
                cone(s->x - .6f + .1f * (i - 1), .2f, s->z - .6f + .07f * (i % 2), .05f, .09f, .1f, 5, 0xffd25a);
        }
    }
}
// Where to stand to see everybody, and then just the two who matter.
bool partyCamera(const Game *g) {
    if (!celebrating(g))
        return false;
    int k = g->company.scene;
    float y = ground(ARCH_X, ARCH_Z);
    if (k == 2) { // Tor, from the arch
        eye = (V){-20.3f, y + 1.55f, 11.2f};
        yaw = atan2f(-22.5f - eye.x, 8.2f - eye.z);
        pitch = .21f;
    } else if (k == 3 || k == 4) {
        eye = (V){ARCH_X + .3f, y + 1.75f, 8.75f};
        yaw = -.09f;
        pitch = .1f;
    } else {
        eye = (V){ARCH_X + 1.2f, y + 3.5f, 4.7f};
        yaw = -.16f;
        pitch = .4f;
    }
    return true;
}
void questionPanel(const Game *g) {
    int who = g->dialog - JUNIPER, row = g->company.row;
    if ((unsigned)who >= NEWCOMERS)
        return;
    static const char *const answers[ANSWERS] = {"Shall we get married?", "Best friends, and you move in?", "Lovely weather, isn't it"};
    static const char *const words[ANSWERS] = {"One house, two names on the door, and a party on the green. The whole village comes.",
                                               "One house, two best friends in it, and a party on the green. The whole village comes.",
                                               "You can always ask another day. Nobody minds."};
    panel(40, 96, 560, 316);
    icon(62, 114, 32, I_HEART, GOLD);
    label(108, 114, 1, GOLD, "A big question for %s", newNames[who]);
    paragraph("You've got a house with a loft in it. There's somebody here whose favorite person is you. You can say yes to one friend, so pick your words.", 62, 158, 510, CREAM);
    for (int i = 0; i < ANSWERS; i++) {
        int y = 236 + 32 * i;
        if (row == i)
            rect(54, y, 532, 32, SELECTED, 255);
        icon(64, y + 6, 20, i == 0 ? I_HEART : i == 1 ? I_HOME : I_SUN, row == i ? GOLD : MUTED);
        label(98, y + 7, 0, row == i ? GOLD : CREAM, "%s", answers[i]);
    }
    rect(62, 340, 516, 1, GOLD, 145);
    paragraph(words[row], 62, 350, 510, TEAL);
    rect(16, 428, 608, 38, INK, 241);
    label(-320, 435, 0, CREAM, "A  Say it     B  Not yet");
}
