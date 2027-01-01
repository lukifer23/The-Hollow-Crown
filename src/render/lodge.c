#include <stdlib.h>
#include <string.h>
#include "dungeon.h"
#include "wall.h"
#include "interface.h"
#include "manners.h"
#include "rig.h"
#include "thicket.h"
#if defined(__APPLE__)
#include "DFSight.h"
#include "DFPanels.h"
#endif
#define window tallWindow
#define hangingSign shopSign
#include "masonry.h"
#undef window
#undef hangingSign

// The inn at Bellwater. The walls are baked once. Whatever a traveler has mended,
// painted or hung up is drawn over them, so the house always looks like the work
// that has gone into it.
enum {
    WALL = 0xd8b98f,
    BEAM = 0x6b4132,
    BOARD = 0x9a6a45,
    PLANKING = 0x7d5238,
    SLATEROOF = 0x4a5876,
    STONEWORK = 0x9a8f8c,
    SOOT = 0x2b2433,
    LAMP = 0xffd66e,
    CLOTH = 0xf4ead0,
    IRONPOT = 0x4b4f63,
    REDCOPPER = 0xc87644
};
const Guest hettieLook = {4, 0, 4, 2, 4, 0};
static const float HX = 17.5f, HZ = 3.5f; // The middle of the house
static float yard(void) {
    return countryGround(BELLWATER, 16.9f, 7) + .12f;
}
static void window(float x, float y, float z, float w) {
    box3(x, y, z, w, 1.1f, .06f, BEAM);
    box3(x, y + .08f, z + .05f, w - .1f, .94f, .03f, 0x3a4a66);
    box3(x, y + .08f, z + .08f, .035f, .94f, .02f, BEAM);
    box3(x, y + .52f, z + .08f, w - .1f, .05f, .02f, BEAM);
    box3(x, y - .08f, z + .1f, w + .12f, .09f, .14f, BOARD);
}
void innHouse(void) {
    float y = yard(), front = HZ + 3;
    box3(HX, y - 1.6f, HZ, 4, 2.2f, 3, STONEWORK);
    box3(HX, y + .6f, HZ, 3.94f, 2.3f, 2.94f, WALL);
    box3(HX, y + 2.7f, HZ, 4.2f, .22f, 3.24f, BEAM);
    box3(HX, y + 2.9f, HZ, 4.1f, 2, 3.14f, shade(WALL, 1.06f));
    for (int i = -2; i <= 2; i++)
        box3(HX + 1.98f * i, y + .55f, front - .02f, .11f, 4.3f, .1f, BEAM);
    for (int k = -1; k <= 1; k += 2) {
        limb((V){HX + 1.98f * k, y + 3, front + .14f}, (V){HX + 3.9f * k, y + 4.8f, front + .14f}, .09f, .09f, 4, BEAM);
        // Two long slopes of slate and a gable at either end.
        for (int j = 0; j < 5; j++) {
            float a = j / 5.f, b = (j + 1.12f) / 5.f, lo = 3.75f * (1 - a), hi = 3.75f * (1 - b), rise = 2.9f;
            quad((V){HX - 4.6f, y + 4.7f + rise * a, HZ + lo * k}, (V){HX + 4.6f, y + 4.7f + rise * a, HZ + lo * k},
                 (V){HX + 4.6f, y + 4.84f + rise * b, HZ + hi * k}, (V){HX - 4.6f, y + 4.84f + rise * b, HZ + hi * k},
                 shade(SLATEROOF, (k > 0 ? 1.12f : .8f) + .07f * (j % 2)));
        }
        tri((V){HX + 4.04f * k, y + 4.8f, HZ - 3.1f}, (V){HX + 4.04f * k, y + 4.8f, HZ + 3.1f},
            (V){HX + 4.04f * k, y + 7.3f, HZ}, shade(WALL, k > 0 ? .8f : .92f));
        // Timbers in the gable, with one little window for the attic.
        float gx = HX + 4.1f * k;
        box3(gx, y + 4.7f, HZ, .06f, .16f, 3.1f, BEAM);
        box3(gx, y + 4.8f, HZ, .06f, 2.4f, .09f, BEAM);
        for (int j = -1; j <= 1; j += 2) {
            box3(gx - .02f * k, y + .55f, HZ + 2.86f * j, .06f, 4.2f, .11f, BEAM);
            limb((V){gx, y + 4.85f, HZ + 1.9f * j}, (V){gx, y + 6.2f, HZ + .3f * j}, .07f, .07f, 4, BEAM);
            box3(gx + .01f * k, y + 3.2f, HZ + 1.3f * j, .06f, 1, .44f, BEAM);
            box3(gx + .05f * k, y + 3.28f, HZ + 1.3f * j, .04f, .84f, .36f, 0x3a4a66);
        }
        limb((V){HX + 4.55f * k, y + 4.7f, HZ - 3.7f}, (V){HX + 4.55f * k, y + 7.66f, HZ}, .1f, .1f, 4, BEAM);
        limb((V){HX + 4.55f * k, y + 4.7f, HZ + 3.7f}, (V){HX + 4.55f * k, y + 7.66f, HZ}, .1f, .1f, 4, BEAM);
    }
    box3(HX, y + 7.6f, HZ, 4.7f, .16f, .16f, BOARD);
    // One big chimney for the hearth and a thin one for the stove.
    box3(HX + 2.6f, y + 5, HZ - 1, .56f, 4.1f, .5f, STONEWORK);
    box3(HX + 2.6f, y + 9, HZ - 1, .68f, .2f, .62f, shade(STONEWORK, .8f));
    taper(HX - 2.8f, y + 5.4f, HZ - 1.4f, .17f, .17f, 2.9f, 8, IRONPOT);
    taper(HX - 2.8f, y + 8.4f, HZ - 1.4f, .34f, .02f, .24f, 8, IRONPOT);
    // The door, a step and a porch on two posts that lean the same way.
    float x = 16.9f;
    box3(x, y - .05f, front + .1f, .78f, 2.4f, .1f, BEAM);
    box3(x, y - .16f, front + .5f, 1.05f, .16f, .5f, STONEWORK);
    for (int k = -1; k <= 1; k += 2)
        limb((V){x + 1.25f * k, y - .4f, front + 1.05f}, (V){x + 1.25f * k + .05f, y + 2.6f, front + 1.05f}, .09f, .08f, 6, BEAM);
    for (int j = 0; j < 3; j++)
        quad((V){x - 1.6f, y + 3.06f - .2f * j, front + .02f + .46f * j}, (V){x + 1.6f, y + 3.06f - .2f * j, front + .02f + .46f * j},
             (V){x + 1.6f, y + 2.82f - .2f * j, front + .56f + .46f * j}, (V){x - 1.6f, y + 2.82f - .2f * j, front + .56f + .46f * j},
             shade(SLATEROOF, 1 + .1f * j));
    window(HX - 2.9f, y + 1.15f, front, .62f);
    window(HX + 1.5f, y + 1.15f, front, .62f);
    window(HX + 3, y + 1.15f, front, .62f);
    for (int i = -1; i <= 1; i++)
        window(HX + 2.6f * i, y + 3.4f, front + .16f, .56f);
    // Every window has flowers, and the back's as much of a house as the front.
    static const Color nasturtium[2] = {0xf0803a, 0xffd66e}, violets[2] = {0xa678d8, 0xfff0d4};
    Wall face = {HX, y, front, 0, 1, 4}, rear = {HX, y, HZ - 2.96f, 0, -1, 4};
    windowBox(face, 2.9f, 1.15f, .6f, 0x7a4a2c, nasturtium, 3); // u runs the other way on this side
    windowBox(face, -1.5f, 1.15f, .6f, 0x7a4a2c, violets, 5);
    windowBox(face, -3, 1.15f, .6f, 0x7a4a2c, nasturtium, 7);
    for (int i = -1; i <= 1; i++) {
        farPane((Wall){HX, y, HZ - 3.1f, 0, -1, 4}, 2.6f * i, 3.3f, .42f, 0x4a5876, false);
        if (i) {
            farPane(rear, 2.6f * i, 1.1f, .44f, 0x4f7f78, true);
            windowBox(rear, 2.6f * i, 1.1f, .5f, 0x7a4a2c, i < 0 ? nasturtium : violets, 11 + i);
        }
    }
    for (int i = -2; i <= 2; i++)
        panelAt((Wall){HX, y, HZ - 3.15f, 0, -1, 4}, 1.98f * i, 2.92f, .1f, 1.95f, .05f, BEAM);
    panelAt(rear, 0, .6f, 3.9f, .12f, .05f, BEAM);
    vine(rear, .2f, 3.1f, .5f, 0xa678d8, 13);
    vine((Wall){HX + 3.96f, y, HZ, 1, 0, 3}, 1.4f, 4.4f, -.5f, 0xf0803a, 19);
    for (int k = -1; k <= 1; k += 2)
        plinth((Wall){HX + 4.02f * k, y - .05f, HZ, k, 0, 3}, 31 + k);
    plinth((Wall){HX, y - .05f, HZ - 3.02f, 0, -1, 4}, 43);
    // The arm that holds the sign, over the road.
    limb((V){HX + 3.9f, y + 3.4f, front + .1f}, (V){HX + 3.9f, y + 3.7f, front + 1.5f}, .06f, .05f, 5, IRONPOT);
    limb((V){HX + 3.9f, y + 2.8f, front + .1f}, (V){HX + 3.9f, y + 3.55f, front + .8f}, .04f, .04f, 5, IRONPOT);
    // Hettie's bench, worn in the middle.
    box3(14.5f, y + .32f, front + .42f, .7f, .09f, .2f, BOARD);
    for (int k = -1; k <= 1; k += 2)
        box3(14.5f + .55f * k, y - .3f, front + .42f, .07f, .62f, .16f, BEAM);
    // Garden wall. Low enough to sit on, which people do.
    float gx = 8.8f, gz = 4.6f, gy = countryGround(BELLWATER, gx, gz);
    for (int k = -1; k <= 1; k += 2) {
        box3(gx + 1.14f * k, gy - .5f, gz, .1f, .8f, 1.9f, STONEWORK);
        box3(gx, gy - .5f, gz + 1.84f * k, 1.2f, .8f, .1f, shade(STONEWORK, 1.08f));
    }
    box3(gx, gy - .4f, gz, 1.08f, .58f, 1.78f, 0x5a3b30);
}

// People here share the traveler's own bones. A game that nobody plays holds
// the hair, the coat and the pose.
int guestHabit = -1;
void figure(const Game *g, Guest who, V at, float home, float reach, int seed) {
    noteFace(g, seed, at, who.outfit & STILL_SMALL);
    if (!inView(at.x, at.z, 1.6f) || behindHouse(g->p.area, at, 1, 2.5f))
        return;
    // All you'd see is the inside of their hair, or the whole of their back when you're walking past
    if (dist(eye.x - at.x, eye.z - at.z) < (g->page == PLAY ? .85f : .5f) && eye.y < at.y + 2)
        return;
#if defined(__APPLE__)
    DFSight sight=dfSightBegin(g,(V){at.x,at.y+(who.outfit & STILL_SMALL ? 1.54f : 2.08f),at.z},.47f);
#endif
#ifdef DF_IOS_PORT
    dfGuestPose(g, who, at, home, reach, seed, guestHabit, true);
    dfSightEnd(sight);
}

void dfGuestPose(const Game *g, Guest who, V at, float home, float reach, int seed, int habit, bool draw) {
#else
    int habit = guestHabit;
#endif
    static Game other;
    float distance = dist(g->p.x - at.x, g->p.z - at.z);
    bool close = distance < reach;
    float to = atan2f(g->p.x - at.x, g->p.z - at.z);
#ifdef DF_IOS_PORT
    // Let an idle guest glance around without swiveling both planted
    // boots. A real approach still turns the body to meet the visitor.
    Manners m = mannersOf(g, seed, at, close ? to : home, reach > 0, close);
    if (draw && g->page == PLAY)
        dfKeepGuest(m.carry, who, home, reach, habit);
    float glance = clamp((distance - reach) * .72f, 0, 1);
    if (!(who.outfit & DOZING_OFF))
        m.look += .18f * glance * sinf(renderPose(g) * DT * .31f + seed);
#else
    Manners m = mannersOf(g, seed, at, close ? to : home + .18f * sinf(g->poseTime * DT * .31f + seed), reach > 0, close);
#endif
    float face = m.face;
    m.asleep = who.outfit & DOZING_OFF;
    m.talking &= !m.asleep;
    if (who.outfit & SITTING_DOWN && m.habit != WAVING && m.habit != OFFER_HELP &&
        m.habit != HEAD_SCRATCH && m.habit != CHIN_REST)
        m.habit = AT_EASE;
    other.p = (Save){.hp = 100, .area = g->p.area, .x = at.x, .z = at.z, .yaw = face, .hair = who.hair, .skin = who.skin,
                     .style = who.style, .coat = who.coat, .features = who.features, .outfit = who.outfit & (DOZING_OFF - 1)};
    if (seed == 91)
        other.p.sleeve = g->p.sleeve;
    // The table guest borrows a pose, never the traveler's position or controls.
    other.hem.age = g->page == SLEEVE_PAGE && g->hem.mode == HEM_SAIL && seed == 91 ? g->hem.age : 0;
    other.sitting = who.outfit & SITTING_DOWN;
    // Neither woman waves through the hearing or the oath. Keep the small
    // nod of recognition on approach and let the scene own the hands.
    other.audience = (Audience){0};
    if ((seed == VESKA && g->p.area == HIGH_WALK) ||
        (seed == MALKA && g->p.area == FIRST_FURNACE)) {
        bool audience = g->page == AUDIENCE_PAGE;
        if (audience)
            other.audience = g->audience;
        if (audience || m.habit == WAVING) {
            m.habit = AT_EASE;
            m.weight = 0;
            if (audience)
                m.nod = 0;
        }
    }
    other.page = PLAY;
    other.poseTime = g->poseTime + 61 * seed;
    other.tick = g->tick + 61 * seed;
    if (who.outfit & DOZING_OFF) // In the middle of a very long blink
        other.poseTime = other.tick = 130;
    other.opt = g->opt;
    guestHeight = who.outfit & STILL_SMALL ? .74f : 1;
    float away = dist(eye.x - at.x, eye.z - at.z);
    guestFar = (away > 10) + (away > 21); // The same as everybody else in town
    if (m.talking) { // They know what they're saying
        memcpy(other.msg, g->msg, sizeof other.msg);
        other.speaking = g->speaking;
        other.roomVoice = g->roomVoice;
        other.dialog = g->dialog;
        if (g->dialog == QUILL)
            other.p.city = g->p.city;
        if (g->dialog == MALKA)
            other.p.furnace = g->p.furnace;
    }
    if (habit >= 0 && !m.talking) // Somebody with a job to do
        m.habit = habit, m.weight = 1;
    guestManners = &m;
    guestTalking = m.talking;
#ifdef DF_IOS_PORT
    if (!draw) {
        dfGuestBones(&other, at, face);
        guestManners = NULL;
        guestTalking = false;
        guestFar = 0;
        guestHeight = 1;
        return;
    }
#endif
    contact(g->p.area, at.x, at.z, .5f, .42f, 150);
    traveler(&other, at, face);
    guestManners = NULL;
    guestTalking = false;
    if (away < 24 && showery(g) && !other.sitting)
        neighborUmbrella(g, seed, at, face, guestHeight);
#if defined(__APPLE__) && !defined(DF_IOS_PORT)
    dfSightEnd(sight);
#endif
    guestFar = 0;
    guestHeight = 1;
    stats.actors++;
}
static void smoke(V at, float t, float size) {
#if defined(__APPLE__)
    dfFXSmoke(at.x,at.y,at.z,size,t,0xdacdc1);
#else
    for (int j = 0; j < 4; j++) {
        float k = fmodf(t * .8f + j, 4);
        taper(at.x + k * .34f, at.y + k * .9f, at.z + .1f * k, (.2f + .1f * k) * size, (.26f + .09f * k) * size, .6f * size, 6, 0xdacdc1);
    }
#endif
}
static void pony(V at, float yaw, float t) {
    // Only the front of Biscuit ever comes out. The rest of him is happy where it is.
    float s = sinf(yaw), c = cosf(yaw), nod = .06f * sinf(t * 1.1f);
    V neck = {at.x + .3f * s, at.y + 1.25f, at.z + .3f * c}, poll = {at.x + .72f * s, at.y + 1.72f + nod, at.z + .72f * c};
    V nose = {at.x + 1.26f * s, at.y + 1.34f + 1.5f * nod, at.z + 1.26f * c};
    limb((V){at.x - .3f * s, at.y + .85f, at.z - .3f * c}, neck, .44f, .36f, 8, 0xc08a55);
    limb(neck, poll, .34f, .21f, 8, 0xc08a55);
    limb(poll, nose, .22f, .13f, 7, 0xc99461);
    limb(nose, (V){nose.x + .1f * s, nose.y - .06f, nose.z + .1f * c}, .14f, .1f, 7, 0xf0d9b8);
    for (int k = -1; k <= 1; k += 2) {
        float x = poll.x + .13f * k * c, z = poll.z - .13f * k * s;
        limb((V){x, poll.y + .12f, z}, (V){x + .04f * k * c, poll.y + .4f, z - .04f * k * s}, .06f, .01f, 5, 0xc08a55);
        float ex = poll.x + .22f * s + .18f * k * c, ez = poll.z + .22f * c - .18f * k * s;
        taper(ex, poll.y - .08f, ez, .035f, .035f, .07f, 6, SOOT);
    }
    for (int i = 0; i < 6; i++) { // A fringe he can hardly see through
        float f = i / 5.f;
        V a = {neck.x + (poll.x - neck.x) * f, neck.y + (poll.y - neck.y) * f + .24f, neck.z + (poll.z - neck.z) * f};
        limb(a, (V){a.x + .12f * s + .05f * c, a.y - .3f, a.z + .12f * c - .05f * s}, .09f, .03f, 5, CLOTH);
    }
}
static void hangingSign(const Game *g, float t) {
    const Save *p = &g->p;
    float y = yard(), sway = .06f * sinf(t * 1.3f), x = HX + 3.9f, z = HZ + 4.35f;
    bool own = p->inn & OWN_INN;
    Color c = own ? shutterPaints[innPaint(p)] : 0x7c7468;
    limb((V){x, y + 3.62f, z}, (V){x + sway, y + 3.3f, z}, .02f, .02f, 3, IRONPOT);
    box3(x + sway, y + 2.35f, z, .06f, .95f, .56f, BEAM);
    box3(x + sway, y + 2.41f, z, .08f, .83f, .48f, c);
    if (!own)
        return;
    int first = nv; // One plain picture for each name, big enough to know from the road
    static const uint8_t art[SIGNBOARDS][5] = {{0, 14, 31, 14, 0}, {4, 6, 4, 14, 4}, {14, 10, 14, 14, 14}, {6, 6, 6, 14, 15},
                                               {4, 14, 31, 14, 14}, {14, 14, 4, 4, 4}, {16, 27, 14, 4, 0}, {14, 31, 27, 31, 14}};
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++)
            if (art[innName(p)][i] & (16 >> j))
                for (int k = -1; k <= 1; k += 2)
                    box3(x + sway + .085f * k, y + 3.02f - .13f * i, z + .15f * (j - 2) * k, .012f, .11f, .064f, LAMP);
    aglow(first);
}
void innYard(const Game *g) {
    const Save *p = &g->p;
    if (!inView(HX - 3, HZ, 14) || dist(p->x - HX, p->z - HZ) > 62)
        return;
    float t = g->poseTime * DT, y = yard(), front = HZ + 3;
    bool own = p->inn & OWN_INN, open = p->inn & INN_OPENED;
    Color paint = own ? shutterPaints[innPaint(p)] : 0x8a8276;
    // The door. Two boards across it until somebody has the key.
    box3(16.9f, y - .03f, front + .21f, .62f, 2.24f, .04f, paint);
    for (int i = -1; i <= 1; i++)
        box3(16.9f + .31f * i, y - .03f, front + .255f, .015f, 2.2f, .01f, shade(paint, .7f));
    box3(16.9f + .45f, y + .95f, front + .27f, .05f, .12f, .04f, LAMP);
    const float shutters[6][3] = {{-2.9f, 1.15f, 0}, {1.5f, 1.15f, 0}, {3, 1.15f, 0}, {-2.6f, 3.4f, .16f}, {0, 3.4f, .16f}, {2.6f, 3.4f, .16f}};
    int first = nv;
    for (int i = 0; i < 6; i++) {
        bool lit = i < 3 ? mended(p, i ? MEND_HEARTH : MEND_KITCHEN) : mended(p, MEND_ROOMS);
        float x = HX + shutters[i][0], z = front + shutters[i][2];
        if (lit)
            box3(x, y + shutters[i][1] + .1f, z + .07f, .5f, .9f, .02f, i % 2 ? LAMP : 0xffe09a);
    }
    aglow(first);
    for (int i = 0; i < 6; i++) {
        bool lit = i < 3 ? mended(p, i ? MEND_HEARTH : MEND_KITCHEN) : mended(p, MEND_ROOMS);
        float x = HX + shutters[i][0], z = front + shutters[i][2] + .13f;
        for (int k = -1; k <= 1; k += 2) // Closed until there's a reason to open them
            box3(x + (lit ? .82f : .27f) * k, y + shutters[i][1], z, .25f, 1.08f, .03f, shade(paint, k > 0 ? 1 : .9f));
        if (lit)
            for (int k = -1; k <= 1; k++) // A window box
                taper(x + .28f * k, y + shutters[i][1] + .02f, z + .1f, .1f, .13f, .16f, 5, k ? 0xe2607a : 0xffc64a);
    }
    if (mended(p, MEND_HEARTH))
        smoke((V){HX + 2.6f, y + 9.1f, HZ - 1}, t, 1.2f);
    if (mended(p, MEND_KITCHEN))
        smoke((V){HX - 2.8f, y + 8.6f, HZ - 1.4f}, t + 1.7f, .7f);
    hangingSign(g, t);
    // The stable has its own half door, in the end wall by the lane.
    float sx = HX - 4.02f;
    box3(sx, y - .3f, HZ - .6f, .06f, 2.5f, 1.05f, BEAM);
    box3(sx - .05f, y - .3f, HZ - .6f, .04f, 2.36f, .9f, SOOT);
    if (mended(p, MEND_STABLE)) {
        pony((V){sx - .1f, y - .1f, HZ - .6f}, -PI / 2, t);
        box3(sx - .12f, y - .3f, HZ - .6f, .05f, 1.2f, .92f, paint);
    } else { // Off its hinge, and leaning
        limb((V){sx - .5f, y - .3f, HZ - 1.4f}, (V){sx - .12f, y + 1.6f, HZ - 1.3f}, .4f, .4f, 4, 0x8a8276);
    }
    if (open) { // Boots on the step. One pair for each guest.
        lampPool(BELLWATER, 16.9f, front + 1.4f, 2.6f, 120);
        int n = innGuests(p);
        for (int i = 0; i < n && i < 6; i++)
            for (int k = 0; k < 2; k++)
                box3(15.62f - .3f * (i % 3) + .11f * k, y - .02f, front + .84f + .34f * (i / 3), .045f, .2f, .1f, i % 2 ? 0x7a4433 : 0x3b5a4c);
        first = nv;
        taper(16.9f, y + 2.4f, front + 1, .14f, .17f, .3f, 7, LAMP);
        aglow(first);
    }
    if (!own) {
        // Stand the board by its own post, close to the wall. From the
        // night lamp you can see past it to the box under the last window.
        float bx = sites[SALE_BOARD].x, bz = 6.92f, by = countryGround(BELLWATER, bx, bz);
        for (int k = -1; k <= 1; k += 2)
            limb((V){bx + .38f * k, by - .3f, bz}, (V){bx + .38f * k, by + 1.6f, bz}, .06f, .05f, 5, BEAM);
        box3(bx, by + .8f, bz, .56f, .8f, .05f, CLOTH);
        for (int i = 0; i < 3; i++)
            box3(bx - .04f * i, by + 1.36f - .2f * i, bz + .06f, .4f - .07f * i, .07f, .01f, i ? 0x72505a : 0xc4473a);
    }
    // The garden. Nettles, or four rows and a scarecrow's hat.
    float gx = 8.8f, gz = 4.6f, gy = countryGround(BELLWATER, gx, gz) + .18f;
    bool dug = mended(p, MEND_GARDEN);
    for (int i = 0; i < 24; i++) {
        float x = gx - .78f + .52f * (i % 4), z = gz - 1.45f + .58f * (i / 4), wave = .04f * sinf(t * 1.6f + i);
        if (!dug) {
            limb((V){x, gy, z}, (V){x + wave + .1f * (i % 3 - 1), gy + .5f + .12f * (i % 4), z}, .035f, .02f, 3, 0x4d7a4a);
            tri((V){x - .2f, gy + .3f, z}, (V){x + .2f, gy + .34f, z}, (V){x + wave, gy + .6f, z + .1f}, i % 2 ? 0x5f9455 : 0x47744a);
            continue;
        }
        int row = i % 4;
        if (row == 3) { // Starblooms
            limb((V){x, gy, z}, (V){x + wave, gy + .34f, z}, .02f, .015f, 3, 0x4f8f5a);
            taper(x + wave, gy + .33f, z, .04f, .13f, .1f, 5, i / 4 == 5 && (p->inn & BLOOM_TODAY) ? 0x4f8f5a : 0x7fd4ff);
        } else if (row == 1) { // Beans on sticks
            limb((V){x, gy, z}, (V){x, gy + .95f, z}, .02f, .015f, 3, BOARD);
            for (int k = 0; k < 3; k++)
                taper(x + .07f * (k - 1) + wave, gy + .2f + .26f * k, z, .12f, .05f, .16f, 4, k % 2 ? 0x6fb35a : 0x4f8f4a);
        } else
            taper(x, gy, z, .17f + .02f * (i % 3), .07f, .24f, 6, row ? 0x8fce78 : 0xd8e07a);
    }
    if (g->page > TITLE)
        figure(g, hettieLook, (V){14.4f, countryGround(BELLWATER, 14.4f, 7.8f), 7.8f}, .2f, 5, 3);
}

// Inside. Half width 11, half depth 9.
static void table(float x, float z, int seed) {
    taper(x, 0, z, .42f, .16f, .1f, 8, BEAM);
    taper(x, .1f, z, .12f, .12f, .68f, 7, BEAM);
    taper(x, .76f, z, .8f, .8f, .08f, 12, BOARD);
    for (int i = 0; i < 3; i++) {
        float a = seed + i * 2.1f, r = 1.16f;
        taper(x + r * sinf(a), 0, z + r * cosf(a), .2f, .24f, .46f, 7, i % 2 ? PLANKING : BEAM);
    }
}
void innRoom(void) {
    float high = 5.1f;
    box3(0, -.3f, 0, 11, .28f, 9, BEAM);
    for (int i = 0; i < 22; i++) {
        float x = -10.5f + i;
        for (int j = 0; j < 3; j++)
            quad((V){x - .48f, 0, -9 + 6 * j + (i % 3) - (j ? 0 : i % 3)}, (V){x + .48f, 0, -9 + 6 * j + (i % 3) - (j ? 0 : i % 3)},
                 (V){x + .48f, 0, j == 2 ? 9 : -3 + 6 * j + (i % 3) - .04f}, (V){x - .48f, 0, j == 2 ? 9 : -3 + 6 * j + (i % 3) - .04f},
                 shade(BOARD, .84f + .06f * ((i * 2 + j * 3) % 5)));
    }
    for (int k = -1; k <= 1; k += 2) {
        box3(11.3f * k, -.3f, 0, .3f, high + .3f, 9.6f, k > 0 ? WALL : shade(WALL, .94f));
        box3(0, -.3f, 9.3f * k, 11, high + .3f, .3f, k > 0 ? shade(WALL, 1.04f) : shade(WALL, .9f));
        box3(10.96f * k, 0, 0, .06f, 1.1f, 9, PLANKING);
        box3(0, 0, 8.96f * k, 11, 1.1f, .06f, PLANKING);
        box3(10.93f * k, 1.1f, 0, .1f, .1f, 9, BEAM);
        box3(0, 1.1f, 8.93f * k, 11, .1f, .1f, BEAM);
        quad((V){11 * k, high, -9}, (V){11 * k, high, 9}, (V){0, high + 1.7f, 9}, (V){0, high + 1.7f, -9}, k > 0 ? 0x5a3b34 : 0x664439);
        tri((V){-11, high, 9 * k}, (V){11, high, 9 * k}, (V){0, high + 1.7f, 9 * k}, shade(WALL, .8f));
        // Two windows in each long wall, looking at a bit of green.
        for (int i = -1; i <= 1; i += 2) {
            float z = 5.4f * i - (k < 0 ? .4f : -.2f);
            if (k < 0 && i > 0)
                z = 4.1f;
#if defined(__APPLE__)
            // The curtains below are live casters. When the inn changes
            // hands, the opening widens without changing the window mesh.
            dfInteriorWindow(10.81f*k,1.8f,z,-k,0,.88f,1.3f,DFRectangular,0xa9d8dc);
#endif
            box3(10.95f * k, 1.7f, z, .08f, 1.5f, 1, BEAM);
            box3(10.9f * k, 1.8f, z, .06f, 1.3f, .88f, 0xa9d8dc);
            box3(10.88f * k, 1.8f, z, .06f, .5f, .88f, 0x7fae7a);
            box3(10.84f * k, 1.8f, z, .04f, 1.3f, .04f, BEAM);
            box3(10.84f * k, 2.42f, z, .04f, .06f, .88f, BEAM);
        }
    }
    for (int i = -2; i <= 2; i++) {
        box3(0, high - .28f, 4 * i, 11, .3f, .16f, BEAM);
        for (int k = -1; k <= 1; k += 2)
            limb((V){10.8f * k, high - 1.6f, 4 * i}, (V){9.2f * k, high - .16f, 4 * i}, .12f, .1f, 5, BEAM);
    }
    // Panels below and timber above. The plaster has been patched by whoever was passing.
    for (int side = 0; side < 4; side++) {
        Face f = inside(side, 11, 9);
        float half = side < 2 ? 9 : 11;
        int n = (int)(half / .7f);
        for (int i = 0; i < n; i++)
            facing(&f, -half + (2 * i + 1) * half / n, .16f, .075f, half / n - .07f, .78f, shade(PLANKING, 1.1f + .06f * (i % 3)));
        for (int i = -2; i <= 2; i++) {
            float u = i * half * .46f;
            if (side == SOUTH_WALL && abs(i) < 1) // The way out
                continue;
            facing(&f, u, 1.2f, .05f, .09f, high - 1.2f, BEAM);
            quad(upon(&f, u, high - 1.2f, .06f), upon(&f, u + .16f, high - 1.2f, .06f), upon(&f, u + 1, high - .1f, .06f), upon(&f, u + .84f, high - .1f, .06f), BEAM);
        }
        facing(&f, 0, high - .16f, .07f, half, .16f, BEAM);
        for (int i = 0; i < 5; i++)
            facing(&f, half * (.38f * i - .78f), 1.5f + .55f * (i * 7 % 5), .02f, .34f + .07f * (i % 3), .24f, shade(WALL, i % 2 ? 1.1f : .84f));
    }
    for (int k = -1; k <= 1; k += 2) // Rafters
        for (int i = 0; i < 13; i++)
            limb((V){10.9f * k, high + .02f, -8.4f + 1.4f * i}, (V){0, high + 1.62f, -8.4f + 1.4f * i}, .09f, .09f, 4, i % 2 ? 0x7a5040 : BEAM);
    // Herbs, onions and somebody's good boots, hung up to dry.
    for (int i = 0; i < 15; i++) {
        float x = -8.4f + 4.1f * (i % 5) + .5f * (i % 3), z = -4 + 4.f * (i / 5), y = high - .34f;
        if (fabsf(x) > 3 && fabsf(x) < 4.4f) // Not over the lamps
            x += 1.2f;
        limb((V){x, y + .1f, z}, (V){x, y - .18f, z}, .015f, .015f, 3, CLOTH);
        if (i % 4 == 3)
            for (int k = 0; k < 4; k++)
                taper(x + .09f * (k % 2 ? 1 : -1), y - .34f - .14f * k, z, .03f, .1f, .13f, 6, k % 2 ? 0xd9904a : 0xe8b46a);
        else {
            taper(x, y - .62f, z, .2f, .05f, .46f, 6, i % 3 == 0 ? 0x7f9a5a : i % 3 == 1 ? 0xa88ac0 : 0x5f8a58);
            taper(x, y - .24f, z, .06f, .06f, .07f, 5, CLOTH);
        }
    }
    Face north = inside(NORTH_WALL, 11, 9), east = inside(EAST_WALL, 11, 9), south = inside(SOUTH_WALL, 11, 9);
    // A rail of best plates nobody has ever been allowed to use.
    slab(&north, 6, 3.3f, 0, 4.4f, .08f, .3f, BOARD);
    for (int i = 0; i < 11; i++) {
        V a = upon(&north, 2 + .8f * i, 3.62f, .06f), b = upon(&north, 2 + .8f * i, 3.6f, .13f);
        if (i % 4 == 3)
            taper(b.x, 3.38f, b.z - .04f, .13f, .1f, .34f, 8, REDCOPPER);
        else {
            limb(a, b, .24f, .22f, 10, i % 3 ? CLOTH : 0x9fc0d8);
            limb(b, upon(&north, 2 + .8f * i, 3.6f, .14f), .13f, .12f, 8, i % 2 ? 0x5f8fc0 : 0xc87a5a);
        }
    }
    painting(&east, -1.6f, 2, .62f, .8f, 0, BOARD);
    painting(&south, -8.1f, 1.9f, .7f, .9f, 2, BOARD);
    painting(&south, 8.4f, 2, .6f, .8f, 1, BOARD);
    // A rag rug under the middle table. It has bits of everybody in it.
    static const Color rags[] = {0xb85a4a, 0xe0b46a, 0x5f8a8a, 0xd9c8a0, 0x7a5a86};
    for (int i = 0; i < 5; i++)
        taper(-2.3f, .006f + .004f * i, 2.2f, 1.75f - .32f * i, 1.75f - .32f * i, .004f, 18, rags[i]);
    skyDoor(INN_EXIT, false);
    // The chimney breast, a stage two boards high, and a counter with a dip in it.
    box3(-10.5f, 0, 0, .56f, high, 1.8f, STONEWORK);
    box3(-9.9f, 1.62f, 0, .22f, .16f, 1.95f, BOARD);
    box3(-9.96f, .1f, 0, .08f, 1.3f, .95f, SOOT);
    for (int k = -1; k <= 1; k += 2)
        box3(-9.92f, 0, 1.15f * k, .16f, 1.5f, .18f, shade(STONEWORK, 1.2f));
    box3(-9.4f, 0, 0, .5f, .07f, 1.4f, shade(STONEWORK, .85f));
    box3(-.6f, 0, 7.6f, 1.9f, .07f, 1.4f, PLANKING);
    box3(-.6f, .07f, 7.6f, 1.82f, .03f, 1.32f, BOARD);
    box3(7.2f, 0, 4.1f, 2.4f, .98f, .34f, PLANKING);
    box3(7.2f, .98f, 4.1f, 2.5f, .09f, .44f, BOARD);
    for (int i = 0; i < 5; i++)
        box3(5.2f + i, .12f, 3.74f, .38f, .72f, .02f, shade(PLANKING, .8f));
    // The desk by the door, with a hook for every key.
    box3(4.6f, 0, -5.9f, .9f, .86f, .36f, PLANKING);
    box3(4.6f, .86f, -5.9f, .98f, .08f, .44f, BOARD);
    box3(4.6f, 1.7f, -8.9f, 1.1f, .8f, .06f, PLANKING);
    for (int i = 0; i < 10; i++) {
        float x = 3.8f + .4f * (i % 5), y = 2.28f - .34f * (i / 5);
        taper(x, y, -8.8f, .03f, .03f, .03f, 5, LAMP);
        limb((V){x, y, -8.78f}, (V){x, y - .2f, -8.78f}, .018f, .018f, 3, i % 3 ? LAMP : IRONPOT);
    }
    table(-4, -3.4f, 0);
    table(2.7f, 0, 1);
    table(-2.3f, 2.2f, 2);
    // A rail and long curtains, so that the beds have a corner to themselves.
    limb((V){-10.8f, 3.1f, 5.1f}, (V){-3.3f, 3.1f, 5.1f}, .05f, .05f, 6, BEAM);
    limb((V){-3.3f, 0, 5.1f}, (V){-3.3f, 3.2f, 5.1f}, .09f, .08f, 7, BEAM);
    // Forty years of drawings by guests.
    for (int i = 0; i < 4; i++) {
        float x = -2.6f + 1.02f * i, y = 1.75f + .3f * (i % 2);
        box3(x - 1.9f, y, -8.92f, .3f, .4f, .03f, BEAM);
        box3(x - 1.9f, y + .05f, -8.88f, .25f, .3f, .03f, i % 2 ? 0xf0dcae : 0xd9ecea);
        tri((V){x - 2.08f, y + .09f, -8.84f}, (V){x - 1.72f, y + .09f, -8.84f}, (V){x - 1.9f + .05f * i, y + .3f, -8.84f}, i % 2 ? 0x4f8f5a : 0xc4473a);
    }
    // The hatch.
    box3(3, .01f, 8.15f, .72f, .05f, .62f, BEAM);
    for (int i = -1; i <= 1; i++)
        box3(3 + .44f * i, .06f, 8.15f, .2f, .02f, .55f, i ? PLANKING : shade(PLANKING, 1.2f));
    limb((V){2.8f, .1f, 7.72f}, (V){3.2f, .1f, 7.72f}, .035f, .035f, 5, IRONPOT);
    box3(3, 1.5f, 8.94f, .42f, .54f, .04f, 0xc4473a);
    box3(3, 1.62f, 8.89f, .3f, .06f, .02f, CLOTH);
    box3(3, 1.8f, 8.89f, .3f, .1f, .02f, CLOTH);
}
static void keepsakeAt(int thing, float x, float y, float z, float t) {
    int first = nv;
    switch (thing) {
    case 1: // A ladle that has stirred forty years of soup
        limb((V){x, y + .12f, z - .4f}, (V){x, y + .2f, z + .3f}, .03f, .025f, 5, REDCOPPER);
        taper(x, y + .04f, z - .46f, .08f, .15f, .13f, 8, REDCOPPER);
        break;
    case 2:
        taper(x, y, z, .16f, .13f, .24f, 8, REDCOPPER);
        taper(x, y + .24f, z, .11f, .13f, .2f, 8, LAMP);
        for (int k = -1; k <= 1; k += 2)
            taper(x, y + .44f, z + .09f * k, .05f, 0, .14f, 4, REDCOPPER);
        break;
    case 3:
        limb((V){x, y + .5f, z - .2f}, (V){x, y + .5f, z + .2f}, .025f, .025f, 5, BEAM);
        taper(x + .02f * sinf(t), y + .12f, z, .2f, .08f, .34f, 9, 0x86e0c0);
        break;
    case 4:
        taper(x, y + .06f, z, .16f, .1f, .12f, 7, 0xb9c7d6);
        for (int k = -1; k <= 1; k += 2) {
            for (int i = 0; i < 3; i++)
                limb((V){x + .08f * (i - 1), y + .1f, z + .1f * k}, (V){x + .12f * (i - 1), y, z + .26f * k}, .02f, .015f, 3, 0x93a3b8);
            taper(x + .12f, y + .12f, z + .2f * k, .06f, .03f, .1f, 5, 0xe96452);
        }
        break;
    case 5:
        for (int i = -1; i <= 1; i++) {
            limb((V){x, y + .02f, z + .18f * i}, (V){x - .06f, y + .42f, z + .2f * i}, .022f, .02f, 4, 0xc9d3d9);
            taper(x - .06f, y + .4f, z + .2f * i, .05f, .07f, .16f, 7, 0xe3ebef);
        }
        break;
    case 6:
        box3(x - .04f, y, z, .03f, .56f, .24f, BOARD);
        box3(x, y + .05f, z, .012f, .46f, .19f, CLOTH);
        taper(x + .03f, y + .26f, z, .1f, .04f, .06f, 7, 0xff9fc0);
        limb((V){x + .02f, y + .08f, z}, (V){x + .02f, y + .28f, z}, .012f, .012f, 3, 0x4f8f5a);
        break;
    case 7:
        for (int i = 0; i < 10; i++) {
            float a = i * PI / 5, b = a + PI / 5;
            tri((V){x + .02f, y + .42f, z}, (V){x - .03f, y + .42f + .4f * sinf(a), z + .4f * cosf(a)},
                (V){x - .03f, y + .42f + .4f * sinf(b), z + .4f * cosf(b)}, i % 2 ? REDCOPPER : shade(REDCOPPER, 1.15f));
        }
        taper(x + .05f, y + .37f, z, .06f, .06f, .1f, 6, LAMP);
        break;
    default:
        return;
    }
    if (thing == 2)
        aglow(first);
}
void innScene(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    bool own = p->inn & OWN_INN;
    Color paint = own ? shutterPaints[innPaint(p)] : 0x8a8276;
    // Curtains and a runner, in the color on the shutters.
    for (int k = -1; k <= 1; k += 2)
        for (int i = -1; i <= 1; i += 2) {
            float z = k < 0 && i > 0 ? 4.1f : 5.4f * i - (k < 0 ? .4f : -.2f);
            for (int j = -1; j <= 1; j += 2)
                box3(10.8f * k, 1.6f, z + (own ? .92f : .45f) * j, .04f, 1.7f, own ? .2f : .46f, shade(paint, j > 0 ? 1 : .88f));
        }
    if (own)
        for (int i = 0; i < 9; i++)
            quad((V){-.8f, .012f, -7.6f + i * .72f}, (V){.8f, .012f, -7.6f + i * .72f}, (V){.8f, .012f, -6.92f + i * .72f},
                 (V){-.8f, .012f, -6.92f + i * .72f}, i % 2 ? paint : shade(paint, 1.25f));
    if (own && p->inn / INN_SHELF & 7)
        keepsakeAt(innShelf(p), -9.86f, 1.78f, 0, t);
    int first;
    if (mended(p, MEND_HEARTH)) {
        for (int i = -1; i <= 1; i++)
            limb((V){-9.75f, .2f, .34f * i - .3f}, (V){-9.7f, .24f, .34f * i + .3f}, .09f, .08f, 6, BEAM);
        first = nv;
        for (int i = 0; i < 6; i++) {
            float z = .24f * (i - 2.5f), f = .5f + .2f * sinf(t * 6.1f + i * 2.4f);
            limb((V){-9.72f, .24f, z}, (V){-9.7f, .34f + f, z + .06f * sinf(t * 4 + i)}, .13f, .01f, 4, i % 2 ? 0xffb646 : 0xf6713a);
        }
        aglow(first);
#if defined(__APPLE__)
        dfFXFlame(-9.5f,.44f,0,1.32f,0xff913a,t);
#endif
        lampPool(ROADHOUSE, -8.2f, 0, 2.6f, 150);
        // Two good chairs, turned the right way.
        for (int k = -1; k <= 1; k += 2) {
            box3(-7.7f, .3f, 1.95f * k, .38f, .16f, .38f, paint);
            box3(-7.4f, .3f, 1.95f * k, .1f, .95f, .38f, shade(paint, .85f));
            for (int i = 0; i < 4; i++)
                box3(-7.7f + (i & 1 ? .3f : -.3f), 0, 1.95f * k + (i & 2 ? .3f : -.3f), .04f, .3f, .04f, BEAM);
        }
    } else
        for (int i = 0; i < 9; i++) { // Sticks. The jackdaw is still very proud of it.
            float a = i * 1.7f;
            limb((V){-9.6f + .2f * sinf(a), .1f + .05f * i, .4f * cosf(a)}, (V){-9.5f - .2f * sinf(a), .3f + .05f * i, -.5f * cosf(a)}, .03f, .02f, 3, BEAM);
        }
    if (mended(p, MEND_KITCHEN)) {
        box3(8, 0, 8.5f, 1.4f, 1.05f, .46f, IRONPOT);
        box3(8, 1.05f, 8.5f, 1.46f, .07f, .5f, shade(IRONPOT, .7f));
        taper(9.1f, 1.1f, 8.6f, .15f, .15f, 3.4f, 7, IRONPOT);
        first = nv;
        for (int i = 0; i < 2; i++)
            box3(7.4f + 1.2f * i, .3f, 8.02f, .32f, .34f, .02f, i ? 0xf6913a : 0xffb646);
        aglow(first);
        bool big = p->inn & BEAT_COPPER;
        taper(7.4f, 1.12f, 8.45f, big ? .5f : .26f, big ? .58f : .3f, big ? .66f : .34f, 10, big ? REDCOPPER : 0x5f7a92);
        taper(7.4f, big ? 1.72f : 1.4f, 8.45f, big ? .5f : .25f, big ? .5f : .25f, .03f, 10, 0xe8b46a);
        smoke((V){7.4f, big ? 1.8f : 1.5f, 8.45f}, t, .34f);
        box3(5.6f, 2, 8.86f, 1.1f, .06f, .18f, BOARD);
        for (int i = 0; i < 6; i++)
            taper(4.7f + .36f * i, 2.06f, 8.84f, .12f, .14f, .16f + .05f * (i % 3), 7, i % 3 == 0 ? paint : i % 3 == 1 ? CLOTH : 0xc87644);
        for (int i = 0; i < 4; i++) { // On the counter
            float x = 5.4f + 1.1f * i;
            taper(x, 1.07f, 4.1f, .2f, .23f, .05f, 9, CLOTH);
            taper(x, 1.12f, 4.1f, .19f, .12f, .11f, 9, i % 2 ? 0xd99a4e : 0xc8743c);
        }
    } else {
        box3(8, 0, 8.5f, 1.4f, .95f, .46f, 0x5a5450);
        for (int i = 0; i < 8; i++)
            limb((V){7.8f + .3f * sinf(i), .96f, 8.4f + .2f * cosf(i)}, (V){7.8f + .34f * sinf(i + 1.4f), 1.14f, 8.4f + .24f * cosf(i + 1.4f)}, .03f, .02f, 3, BOARD);
    }
    bool beds = mended(p, MEND_ROOMS);
    for (int k = 0; k < 2; k++) {
        float x = k ? -5.2f : -9.2f, z = 7;
        if (beds) {
            box3(x, .24f, z, .8f, .16f, 1.5f, BOARD);
            box3(x, .4f, z, .76f, .18f, 1.44f, CLOTH);
            box3(x, .56f, z + 1.05f, .5f, .12f, .28f, 0xfffaf0);
            for (int i = 0; i < 4; i++)
                box3(x, .57f, z - 1.2f + .5f * i, .79f, .06f, .25f, i % 2 ? CLOTH : k ? shade(paint, 1.1f) : paint);
            box3(x, .2f, z + 1.52f, .84f, 1.1f, .06f, BEAM);
            for (int i = 0; i < 4; i++)
                box3(x + (i & 1 ? .72f : -.72f), 0, z + (i & 2 ? 1.4f : -1.4f), .06f, .3f, .06f, BEAM);
        } else {
            limb((V){x - .5f, .26f, z - 1.4f}, (V){x - .5f, k ? .34f : .06f, z + 1.4f}, .3f, .3f, 4, 0x7c7468);
            limb((V){x + .4f, .26f, z - 1.4f}, (V){x + .4f, k ? .34f : .16f, z + 1.4f}, .3f, .3f, 4, 0x8a8276);
        }
    }
    // The stable door is a half door with the yard behind it.
    box3(10.95f, 0, -2.4f, .1f, 2.7f, 1.3f, BEAM);
    box3(10.86f, 0, -2.4f, .06f, 2.5f, 1.1f, mended(p, MEND_STABLE) ? 0x6f8f5e : SOOT);
    if (mended(p, MEND_STABLE)) {
        pony((V){10.8f, 0, -2.4f}, -PI / 2, t + 2);
        box3(10.74f, 0, -2.4f, .06f, 1.05f, 1.12f, paint);
    } else {
        pony((V){10.8f, -.1f, -2.4f}, -PI / 2, t + 2);
        limb((V){10.5f, .1f, -3.5f}, (V){10.7f, 1.7f, -3.5f}, .3f, .3f, 4, 0x7c7468);
    }
    // Part the curtains as someone approaches the two broken beds.
    // Once the beds are made, leave them tied back for the guests.
    float fold = beds ? 1 : clamp((5.9f - fabsf(p->x + 7.2f)) * .46f, 0, 1) *
                            clamp((4.9f - fabsf(p->z - 5.1f)) * .38f, 0, 1);
    for (int i = 0; i < 6; i++) {
        float shut = -10.4f + 1.05f * i, tied = -10.6f + .16f * i + (i > 2 ? 6.4f : 0);
        float x = shut + fold * (tied - shut);
        box3(x, .5f + .05f * (i % 2), 5.1f, .5f - .4f * fold, 2.58f - .05f * (i % 2), .05f, shade(paint, i % 2 ? .86f : 1.05f));
    }
    if (p->inn & INN_OPENED) {
        static const float at[3][2] = {{-4, -3.4f}, {2.7f, 0}, {-2.3f, 2.2f}};
        bool hot = suppers(p);
        for (int k = 0; k < 3; k++) {
            float x = at[k][0], z = at[k][1];
            taper(x, .84f, z, .07f, .05f, .2f, 7, CLOTH);
            first = nv;
            taper(x, 1.04f, z, .04f + .006f * sinf(t * 9 + k), 0, .13f, 5, LAMP);
            aglow(first);
            for (int i = 0; i < 3; i++) {
                float a = k + i * 2.1f, mx = x + .52f * sinf(a), mz = z + .52f * cosf(a);
                if (hot) {
                    taper(mx, .84f, mz, .13f, .19f, .09f, 9, CLOTH);
                    taper(mx, .92f, mz, .16f, .16f, .012f, 9, i % 2 ? 0xd9803e : 0xc65f3a);
                }
                taper(x + .5f * sinf(a + .6f), .84f, z + .5f * cosf(a + .6f), .075f, .08f, .16f, 7, i % 2 ? paint : REDCOPPER);
            }
        }
    }
    // Lamps only when somebody lives here again.
    for (int i = -1; i <= 1; i += 2) {
        float x = 3.6f * i, sway = .03f * sinf(t * .8f + i);
        limb((V){x, 4.9f, -.6f}, (V){x + sway, 4.4f, -.6f}, .025f, .025f, 4, IRONPOT);
        taper(x + sway, 4.3f, -.6f, .34f, .1f, .2f, 8, REDCOPPER);
        first = nv;
        taper(x + sway, 4, -.6f, .18f, .22f, .3f, 8, p->inn & INN_OPENED ? LAMP : 0x5f6a80);
        if (p->inn & INN_OPENED)
            aglow(first);
    }
    if (own) { // The ledger, always open at today
        for (int k = -1; k <= 1; k += 2)
            quad((V){4.6f, .97f, -6.12f}, (V){4.6f + .36f * k, .95f, -6.12f}, (V){4.6f + .36f * k, .95f, -5.66f}, (V){4.6f, .97f, -5.66f}, k > 0 ? 0xf3dfb4 : 0xe9d3a4);
        taper(5.3f, .95f, -5.8f, .12f, .15f, .2f, 8, p->innTill >= DAY_TICKS ? LAMP : IRONPOT);
    }
    // The cook, the fiddle and whoever came in by the road today.
    if (mended(p, MEND_KITCHEN))
        figure(g, (Guest){7, 2, 1, 5, 3, 0}, (V){sites[BRAM].x, 0, 5.4f}, PI, 4.4f, 5);
    if (mended(p, MEND_HEARTH)) {
        const Site *s = sites + FIG;
        figure(g, (Guest){6, 3, 6, 3, 2, 0}, (V){s->x, .1f, 7.7f}, PI, 4, 8);
        // Four strings, and one of them is string.
        V body = {s->x + .34f, .92f, 7.38f};
        limb(body, (V){body.x - .16f, body.y + .1f, body.z}, .15f, .11f, 8, 0xb0623a);
        limb((V){body.x - .16f, body.y + .1f, body.z}, (V){body.x - .74f, body.y + .3f, body.z}, .03f, .025f, 4, BEAM);
    }
    static const Guest looks[INN_FRIENDS] = {{2, 3, 4, 4, 1, 0}, {5, 1, 0, 1, 2, 0}, {2, 0, 2, 5, 0, WARDEN_SASH},
                                             {4, 5, 3, 1, 4, FERRY_COAT}, {3, 1, 5, 2, 1, 0}, {1, 6, 2, 3, 5, STORMWEAVE}};
    static const float homes[INN_GUESTS] = {2.4f, -2.1f, 2.5f};
    for (int i = 0; i < INN_GUESTS; i++) {
        int who = innVisitor(p, i);
        if (who >= 0) {
            const Site *s = sites + FIRST_GUEST + i;
            Guest coat = who == INN_DINAH ? nightDrivers[0] : looks[who];
            coat.outfit &= ~SITTING_DOWN;
            figure(g, coat, (V){s->x, 0, s->z}, homes[i], 3, who == INN_DINAH ? 7061 : 11 + who);
        }
    }
}

// The cellar. Half width 9, half depth 13.
static void cask(float x, float z, float r, float h, int i) {
    for (int k = 0; k < 2; k++)
        taper(x, h * .5f * k, z, r * (k ? 1 : .84f), r * (k ? .84f : 1), h * .5f, 10, i % 2 ? PLANKING : BOARD);
    for (int k = 0; k < 2; k++)
        taper(x, h * (.16f + .6f * k), z, r * .95f, r * .95f, .09f, 10, IRONPOT);
}
// The cooper built the end wall round the old vats. The centre one
// still carries the orchard mark. Everything sits in the wall recess
// or above the fight, clear of the lid and the line by the stairs.
static void coopersMark(const Face *wall) {
    const Color cooper = 0xe6a15d;
    for (int i = -2; i <= 2; i++) {
        float u = i * 3.42f, r = i ? 1.105f : 1.433f, level = i ? 1.775f : 2.103f;
        lancet(wall, u, .201f, .083f, r, level, false, SOOT);
        archBand(wall, u, level, .138f, r, .152f, false, 0xb28e79);
        for (int s = -1; s <= 1; s += 2)
            plate(wall, u + s * (r + .076f), .137f, .141f, .076f, level - .139f, 0xb28e79);
        for (int j = 0; j < (i ? 3 : 1); j++) {
            float x = u + (j ? j == 1 ? .521f : -.521f : 0);
            float y = i ? level + (j ? -.687f : .198f) : level;
            float size = i ? .493f : 1.291f;
            V at = upon(wall, x, y, .174f);
            limb(at, upon(wall, x, y, .203f), size, size, 14, IRONPOT);
            limb(upon(wall, x, y, .21f), upon(wall, x, y, .23f), size * .922f, size * .901f, 14,
                 i ? BOARD : cooper);
            if (i) {
                facing(wall, x, y - .194f, .237f, .296f, .034f, BEAM);
                facing(wall, x, y + .143f, .237f, .296f, .035f, BEAM);
                facing(wall, x, y - .063f, .242f, .053f, .092f, SOOT);
            } else {
                limb(upon(wall, 0, y, .237f), upon(wall, 0, y, .253f), 1.038f, 1.071f, 16,
                     0x692f36);
                for (int s = -1; s <= 1; s += 2) {
                    float side = .23f * s;
                    limb(upon(wall, side, y - .155f, .26f),
                         upon(wall, side, y - .155f, .279f + s * .004f), .419f, .46f, 9, 0xff9762);
                    tri(upon(wall, 0, y + .32f, .308f), upon(wall, s * .22f, y + .696f, .31f),
                        upon(wall, s * .613f, y + .725f, .311f), 0xace998);
                    tri(upon(wall, 0, y + .32f, .308f), upon(wall, s * .446f, y + .389f, .309f),
                        upon(wall, s * .613f, y + .725f, .311f), 0x64bf96);
                }
                facing(wall, 0, y + .128f, .29f, .043f, .516f, 0xf4ce8d);
            }
        }
        plate(wall, u, .112f, .18f, r + .18f, .15f, BEAM);
    }
    plate(wall, 0, 4.013f, .182f, 8.97f, .21f, PLANKING);
    plate(wall, 0, 3.946f, .214f, 8.98f, .047f, cooper);
}
static void cellarRibs(void) {
    for (int i = -2; i <= 2; i++) {
        float z = 5 * i;
        box3(0, 4.896f, z, 9, .304f, .203f, BEAM);
        for (int s = -1; s <= 1; s += 2) {
            linkBeam((V){s * 8.921f, 2.964f, z}, (V){s * 6.977f, 5.013f, z}, .162f, .169f, 5,
                     PLANKING);
            box3(8.907f * s, 0, z, .09f, 4.891f, .208f, BEAM);
            if (i == 0)
                linkBeam((V){s * 3.612f, 3.799f, .204f}, (V){s * 1.765f, 4.941f, .15f}, .166f,
                         .153f, 6, BOARD);
        }
        if (i && i != -2) {
            // Amber glass in a dark basket with a little metal hat.
            float x = i == 2 ? 0 : (i < 0 ? -1 : 1) * 2.06f;
            limb((V){x, 4.42f, z}, (V){x, 4.926f, z}, .033f, .033f, 4, IRONPOT);
            taper(x, 4.293f, z, .342f, .067f, .216f, 8, IRONPOT);
            int b = nv;
            taper(x, 3.867f, z, .189f, .254f, .417f, 8, 0xffcd82);
            aglow(b);
            taper(x, 3.798f, z, .092f, .259f, .082f, 8, REDCOPPER);
        }
    }
}
void innCellar(void) {
    box3(0, -.3f, 0, 9, .28f, 13, SOOT);
    for (int j = 0; j < 13; j++)
        for (int i = 0; i < 9; i++) {
            float x = -8 + 2 * i, z = -12 + 2 * j;
            quad((V){x - .97f, 0, z - .97f}, (V){x + .97f, 0, z - .97f}, (V){x + .97f, 0, z + .97f}, (V){x - .97f, 0, z + .97f},
                 shade(0x7d7480, .8f + .06f * ((i * 3 + j * 5 + i * j) % 6)));
        }
    for (int k = -1; k <= 1; k += 2) {
        box3(9.3f * k, -.3f, 0, .3f, 5.6f, 13.6f, k > 0 ? 0x776c7a : 0x857886);
        box3(0, -.3f, 13.3f * k, 9, 5.6f, .3f, 0x6f6473);
        quad((V){9 * k, 5.2f, -13}, (V){9 * k, 5.2f, 13}, (V){0, 6.4f, 13}, (V){0, 6.4f, -13}, k > 0 ? 0x4b4252 : 0x564b5e);
        tri((V){-9, 5.2f, 13 * k}, (V){9, 5.2f, 13 * k}, (V){0, 6.4f, 13 * k}, 0x5f5464);
        const Bond cool = {0x7d7280, 0x66707a, 0x9a8a90, .8f, LAMP};
        Face side = inside(k > 0 ? EAST_WALL : WEST_WALL, 9, 13), end = inside(k > 0 ? NORTH_WALL : SOUTH_WALL, 9, 13);
        ashlar(&side, -13, 13, 5.2f, 7, 60 + k, &cool);
        if (k > 0) {
            Bond shadow = cool;
            shadow.candle = 0;
            ashlar(&end, -9, 9, 5.2f, 7, 360 + k, &shadow);
            coopersMark(&end);
        } else
            ashlar(&end, -9, 9, 5.2f, 7, 360 + k, &cool);
    }
    cellarRibs();
    for (int i = 0; i < 4; i++) { // Four stacks of casks
        const CryptWall *w = cellarWalls + i;
        for (int j = 0; j < 4; j++)
            cask(w->x + (j & 1 ? .58f : -.58f), w->z + (j & 2 ? .8f : -.8f), .56f, 1.5f, i + j);
        cask(w->x, w->z, .56f, 2.4f, i);
    }
    const CryptWall *w = cellarWalls + 4; // Jars, and nobody can read the labels
    box3(w->x, 0, w->z, w->wide, .9f, w->deep, PLANKING);
    for (int i = 0; i < 7; i++)
        taper(w->x - 1.2f + .4f * i, .9f, w->z + .2f * (i % 2), .16f, .13f, .34f, 7, i % 3 == 0 ? 0xc0473f : i % 3 == 1 ? 0xe0a63a : 0x7f5a86);
    for (int i = 5; i < cellarWallCount; i++) {
        w = cellarWalls + i;
        box3(w->x, 0, w->z, w->wide, 4.9f, w->deep, 0x8d8190);
        box3(w->x, .427f, w->z, .566f, .303f, .567f, 0xa86b42);
        box3(w->x, 3.832f, w->z, .568f, .556f, .569f, PLANKING);
        for (int j = 0; j < 2; j++)
            box3(w->x, 3.88f + .413f * j, w->z, .584f, .073f, .582f, REDCOPPER);
        for (int s = -1; s <= 1; s += 2) {
            float z = w->z + s * .562f;
            box3(w->x, 1.46f, z, .215f, 1.221f, .009f, 0x62596c);
            for (int j = 0; j < 3; j++)
                box3(w->x, 1.632f + .347f * j, z, .157f, .115f, .019f, 0xe9c289);
        }
        box3(w->x, 0, w->z, w->wide + .1f, .4f, w->deep + .1f, 0x6f6473);
        box3(w->x, 4.4f, w->z, w->wide + .2f, .5f, w->deep + .2f, 0x6f6473);
    }
    cask(7.9f, 10.2f, .74f, 1.6f, 3);
    skyDoor(CELLAR_STAIRS, false);
    int first = nv;
    for (int i = 0; i < 2; i++) // The line. Nothing hostile crosses it, or looks over it.
        box3(0, .012f, CELLAR_LINE - .9f - .16f * i, 8.96f, .02f, .05f, i ? 0xffe3a3 : 0xffc64a);
    aglow(first);
}
static void lid(V at, float lean, float turn, float r) {
    V up = {sinf(lean) * sinf(turn), cosf(lean), sinf(lean) * cosf(turn)};
    V a = {cosf(turn), 0, -sinf(turn)}, b = {up.y * a.z, up.z * a.x - up.x * a.z, -up.y * a.x};
    for (int i = 0; i < 12; i++) {
        float u = i * PI / 6, v = u + PI / 6;
        V p = {at.x + r * (cosf(u) * a.x + sinf(u) * b.x), at.y + r * (cosf(u) * a.y + sinf(u) * b.y), at.z + r * (cosf(u) * a.z + sinf(u) * b.z)};
        V q = {at.x + r * (cosf(v) * a.x + sinf(v) * b.x), at.y + r * (cosf(v) * a.y + sinf(v) * b.y), at.z + r * (cosf(v) * a.z + sinf(v) * b.z)};
        tri((V){at.x + .16f * up.x, at.y + .16f * up.y, at.z + .16f * up.z}, p, q, i % 2 ? REDCOPPER : shade(REDCOPPER, 1.2f));
        tri(at, q, p, 0x8a4a30);
    }
    limb((V){at.x + .14f * up.x, at.y + .14f * up.y, at.z + .14f * up.z}, (V){at.x + .32f * up.x, at.y + .32f * up.y, at.z + .32f * up.z}, .1f, .12f, 7, LAMP);
}
// Hettie's paper tag stays on the hoop after the cordial is gone.
static void rainyDay(bool empty) {
    box3(7.197f, 1.02f, 10.2f, .014f, .34f, .242f, 0xffe6b8);
    for (int i = -1; i <= 1; i += 2)
        box3(7.175f, 1.094f, 10.2f + .068f * i, .011f, .175f, .014f, 0x673c38);
    box3(7.175f, 1.169f, 10.2f, .011f, .028f, .06f, 0x673c38);
    limb((V){7.18f, 1.32f, 10.2f}, (V){7.134f, 1.32f, 10.2f}, .039f, .034f, 7, 0xad4033);
    if (empty) {
        taper(7.9f, 1.603f, 10.2f, .527f, .527f, .01f, 10, 0x281c22);
        box3(8.45f, 1.578f, 10.2f, .075f, .16f, .155f, IRONPOT);
        limb((V){8.289f, 2.13f, 10.2f}, (V){8.36f, 2.154f, 10.2f}, .554f, .554f, 10, BOARD);
        for (int i = -1; i <= 1; i += 2) {
            float z = 10.2f + .23f * i;
            limb((V){8.134f, 2.556f, z}, (V){8.42f, 1.70f, z}, .04f, .04f, 5, BEAM);
        }
    }
}
void cellarScene(const Game *g) {
    rainyDay(g->p.inn & CELLAR_HOARD);
    float t = g->poseTime * DT;
    for (int i = 0; i < 4; i++) {
        float x = i % 2 ? 8.5f : -8.5f, z = i < 2 ? -8.6f : 3.2f;
        box3(x, 2.1f, z, .2f, .08f, .2f, IRONPOT);
        int first = nv;
        taper(x, 2.18f, z, .1f, .1f, .24f, 6, CLOTH);
        taper(x, 2.42f, z, .08f + .01f * sinf(t * 8 + i), 0, .22f, 5, LAMP);
        aglow(first);
        glowPool(INN_CELLAR, x * .86f, z, 2.2f, 110, 0xffb15e);
    }
    const Enemy *e = g->enemy + COPPER_FOE;
    if (e->toy <= 0 || e->hp <= 0)
        return;
    // The lid in the air, and then on its edge, spinning like a dropped plate.
    for (int i = 0; i < PROJECTILES; i++) {
        const Missile *m = g->fight.shots + i;
        if (m->left > 0 && m->owner == COPPER_FOE && !m->reflected) {
            contact(INN_CELLAR, m->x, m->z, .7f, .7f, 150);
            lid((V){m->x, 1.05f, m->z}, .16f, t * 22, .74f);
            return;
        }
    }
    if (e->toy > LID_BACK && dist(e->path.x - e->x, e->path.z - e->z) > 1) {
        contact(INN_CELLAR, e->path.x, e->path.z, .7f, .7f, 150);
        lid((V){e->path.x, .4f, e->path.z}, .5f + .2f * sinf(t * 9), t * 14, .74f);
    }
}
static void eyesOn(V at, float yaw, float r, float y, float gap, float size, bool cross) {
    float s = sinf(yaw), c = cosf(yaw);
    for (int k = -1; k <= 1; k += 2) {
        float x = at.x + r * s + gap * k * c, z = at.z + r * c - gap * k * s;
        int first = nv;
        limb((V){x - .06f * s, y, z - .06f * c}, (V){x + .02f * s, y, z + .02f * c}, size, size * .9f, 8, LAMP);
        limb((V){x + .02f * s, y, z + .02f * c}, (V){x + .035f * s, y, z + .035f * c}, size * .45f, size * .45f, 6, SOOT);
        aglow(first);
        if (cross)
            limb((V){x + .05f * s - .5f * gap * k * c, y + size * .7f, z + .05f * c + .5f * gap * k * s},
                 (V){x + .05f * s + .6f * gap * k * c, y + size * 1.5f, z + .05f * c - .6f * gap * k * s}, size * .24f, size * .2f, 4, SOOT);
    }
}
void cellarBody(const Enemy *e, int kind, V pos, float t) {
    float gone = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, k = 1 - .8f * gone, wind = fmaxf(0, windUp(e));
    if (gone > .97f)
        return;
    float s = sinf(e->yaw), c = cosf(e->yaw), hop = e->stun ? 0 : fabsf(sinf(e->walk * .5f)) * .3f;
    Color tint = e->flash ? 0xffffff : e->chill ? 0xbfe6f2 : 0;
    if (kind == POTLING) {
        Color iron = tint ? tint : IRONPOT;
        V at = {pos.x - .24f * wind * s, pos.y + hop + .3f * wind, pos.z - .24f * wind * c};
        for (int i = 0; i < 3; i++) {
            float a = e->yaw + i * 2 * PI / 3;
            limb((V){at.x + .2f * k * sinf(a), at.y + .16f, at.z + .2f * k * cosf(a)}, (V){at.x + .28f * k * sinf(a), at.y, at.z + .28f * k * cosf(a)}, .06f, .05f, 5, iron);
        }
        taper(at.x, at.y + .12f, at.z, .26f * k, .42f * k, .3f * k, 10, iron);
        taper(at.x, at.y + .12f + .3f * k, at.z, .42f * k, .34f * k, .26f * k, 10, iron);
        taper(at.x, at.y + .12f + .56f * k, at.z, .4f * k, .4f * k, .06f, 10, tint ? tint : 0x6d7389);
        for (int i = -1; i <= 1; i += 2)
            limb((V){at.x + .4f * i * c, at.y + .56f * k, at.z - .4f * i * s}, (V){at.x + .54f * i * c, at.y + .44f * k, at.z - .54f * i * s}, .05f, .05f, 5, REDCOPPER);
        eyesOn(at, e->yaw, .37f * k, at.y + .46f * k, .14f, .075f, !e->stun && !e->fading);
        // Still full. The soup is nobody's fault, and it slops when it hops.
        Stand q = {at, s, c, k, k};
        float slop = .03f * sinf(t * 7 + pos.x) + .1f * hop;
        part(&q, (V){0, .69f, 0}, (V){0, .71f + slop, 0}, .35f, .33f, 10, tint ? tint : 0x9ec46a);
        for (int i = 0; i < 4; i++) {
            float a = 1.3f + i * 1.5f, up = fmodf(t * .8f + i * .27f, 1);
            part(&q, (V){.2f * sinf(a), .7f + slop, .2f * cosf(a)}, (V){.2f * sinf(a), .74f + slop + .06f * up, .2f * cosf(a)}, .07f * (1 - up) + .02f, .02f, 5, i % 2 ? 0xffb35c : 0xc6e08a);
            part(&q, (V){.41f * sinf(a), .7f, .41f * cosf(a)}, (V){.43f * sinf(a), .5f - .07f * (i % 3), .43f * cosf(a)}, .05f, .035f, 4, 0x86b05a); // A dribble
        }
        part(&q, (V){-.16f, .66f, -.12f}, (V){-.36f, 1.04f, -.24f}, .03f, .03f, 5, BOARD); // The spoon it won't give back
        part(&q, (V){0, .4f, 0}, (V){0, .44f, 0}, .425f, .43f, 10, tint ? tint : 0x5a6178);
        part(&q, (V){-.13f, .33f, .385f}, (V){.13f, .33f + .05f * (e->wind != 0), .385f}, .035f, .035f, 5, SOOT); // Mouth
        part(&q, (V){.05f, .34f, .40f}, (V){.05f, .26f, .41f}, .035f, .03f, 4, 0xfff0d8); // Tooth
        part(&q, (V){.3f, .3f, -.22f}, (V){.34f, .3f, -.25f}, .11f, .09f, 6, REDCOPPER); // Mended
        return;
    }
    if (kind == SKILLET) {
        Color iron = tint ? tint : 0x3f4356;
        float lean = -.75f * wind + (e->state == RECOVER && e->wait > 58 ? .8f : 0), y = pos.y + .74f + .5f * hop;
        V head = {pos.x + lean * .7f * s, y + .34f - .2f * fabsf(lean), pos.z + lean * .7f * c};
        limb((V){pos.x, pos.y + .02f, pos.z}, head, .06f, .08f, 6, BOARD);
        for (int i = -1; i <= 1; i += 2)
            limb((V){pos.x, pos.y + .2f, pos.z}, (V){pos.x + .2f * i * c, pos.y, pos.z - .2f * i * s}, .05f, .06f, 5, iron);
        limb((V){head.x - .06f * s, head.y + .2f, head.z - .06f * c}, (V){head.x + .05f * s, head.y + .2f, head.z + .05f * c}, .52f * k, .56f * k, 14, iron);
        limb((V){head.x + .04f * s, head.y + .2f, head.z + .04f * c}, (V){head.x + .06f * s, head.y + .2f, head.z + .06f * c}, .46f * k, .46f * k, 14, tint ? tint : 0x5d647b);
        eyesOn((V){head.x, 0, head.z}, e->yaw, .08f, head.y + .32f, .17f, .085f, !e->stun && !e->fading);
        // There is an egg on the back. It has been there since breakfast.
        Stand q = {{head.x, head.y + .2f, head.z}, s, c, k, k};
        part(&q, (V){0, 0, -.06f}, (V){0, 0, -.09f}, .5f, .47f, 14, tint ? tint : 0x353849);
        for (int i = 0; i < 5; i++) {
            float a = i * 1.257f + .4f;
            part(&q, (V){.03f + .15f * sinf(a), .02f + .15f * cosf(a), -.09f}, (V){.03f + .15f * sinf(a), .02f + .15f * cosf(a), -.115f - .004f * i}, .15f - .02f * (i % 2), .12f, 7, 0xfff4e0);
        }
        part(&q, (V){.03f, .04f, -.11f}, (V){.03f, .04f, -.18f}, .1f, .05f, 8, LAMP);
        part(&q, (V){-.14f, -.17f, .065f}, (V){.14f, -.17f + .07f * (e->wind != 0), .065f}, .03f, .03f, 5, SOOT); // Mouth
        for (int i = -1; i <= 1; i += 2) // Rivets, and a lip to pour from
            part(&q, (V){.1f * i, -.4f, .05f}, (V){.1f * i, -.4f, .09f}, .035f, .025f, 5, tint ? tint : 0xa8b0c4);
        part(&q, (V){.44f, .2f, 0}, (V){.62f, .28f, 0}, .09f, .04f, 4, iron);
        part(&q, (V){-.12f, .02f, .062f}, (V){-.3f, .16f, .062f}, .012f, .02f, 3, 0x8d95ac); // Scratches
        part(&q, (V){.18f, -.06f, .062f}, (V){.34f, .06f, .062f}, .012f, .02f, 3, 0x8d95ac);
        return;
    }
    // Forty suppers wide. It rocks from foot to foot, and the lid never sits straight.
    Color skin = tint ? tint : REDCOPPER;
    float rock = .05f * sinf(e->walk + t * 1.7f), swell = 1 + (e->pulse ? .12f * wind : .03f * sinf(t * 2.3f));
    V at = {pos.x - .3f * wind * s * !e->pulse, pos.y, pos.z - .3f * wind * c * !e->pulse};
    for (int i = 0; i < 4; i++) {
        float a = e->yaw + PI / 4 + i * PI / 2;
        limb((V){at.x + .6f * k * sinf(a), .34f, at.z + .6f * k * cosf(a)}, (V){at.x + .74f * k * sinf(a), fmaxf(0, rock * (i % 2 ? 2 : -2)), at.z + .74f * k * cosf(a)}, .14f, .12f, 6, IRONPOT);
    }
    taper(at.x, .28f, at.z, .72f * k, 1.06f * k * swell, .8f * k, 14, shade(skin, .86f));
    taper(at.x, .28f + .8f * k, at.z, 1.06f * k * swell, .88f * k, .7f * k, 14, skin);
    taper(at.x, .28f + 1.46f * k, at.z, .96f * k, .96f * k, .1f, 14, tint ? tint : LAMP);
    for (int i = -1; i <= 1; i += 2) {
        V hip = {at.x + 1.02f * i * c * k, 1.2f * k, at.z - 1.02f * i * s * k};
        bool ladle = i > 0;
        V hand = ladle && !e->move && !e->pulse ? (V){hip.x + .5f * c * i - .7f * wind * s, 1.2f + 1.1f * wind, hip.z - .5f * s * i - .7f * wind * c}
                                                : (V){hip.x + .34f * i * c, .9f + .9f * wind * !e->pulse, hip.z - .34f * i * s};
        limb(hip, hand, .11f, .09f, 6, IRONPOT);
        if (ladle) {
            limb(hand, (V){hand.x + .3f * s, hand.y + .8f, hand.z + .3f * c}, .05f, .05f, 5, BOARD);
            taper(hand.x + .3f * s, hand.y + .72f, hand.z + .3f * c, .12f, .24f, .2f, 8, REDCOPPER);
        }
    }
#define AROUND(turn, out, up) ((V){at.x + (out) * k * sinf(e->yaw + (turn)), at.y + (up) * k, at.z + (out) * k * cosf(e->yaw + (turn))})
    for (int i = 0; i < 16; i++) { // Two hoops. A rivet wherever they cross a seam
        float a = i * PI / 8, b = a + PI / 8;
        limb(AROUND(a, 1.075f * swell, 1.06f), AROUND(b, 1.075f * swell, 1.06f), .05f, .05f, 4, tint ? tint : shade(LAMP, i % 2 ? .72f : .66f));
        if (cosf(a) < .8f && i % 2 == 0) {
            limb(AROUND(a, 1.08f * swell, 1.06f), AROUND(a, 1.15f * swell, 1.06f), .06f, .04f, 6, LAMP);
            limb(AROUND(a, .86f * swell, .52f), AROUND(a, 1.03f * swell, .98f), .022f, .022f, 3, shade(skin, .62f));
            limb(AROUND(a, 1.04f * swell, 1.16f), AROUND(a, .89f, 1.68f), .022f, .022f, 3, shade(skin, .72f));
        }
    }
    // Mended twice, and dented by the same person both times.
    limb(AROUND(-1.25f, .98f * swell, 1.36f), AROUND(-1.25f, 1.05f * swell, 1.38f), .2f, .18f, 6, tint ? tint : 0xc98a5a);
    for (int i = 0; i < 4; i++)
        limb(AROUND(-1.25f + .13f * (i % 2 ? 1 : -1), 1.03f * swell, 1.37f + .1f * (i < 2 ? 1 : -1)), AROUND(-1.25f + .13f * (i % 2 ? 1 : -1), 1.07f * swell, 1.37f + .1f * (i < 2 ? 1 : -1)), .025f, .02f, 4, LAMP);
    limb(AROUND(2.3f, .92f * swell, .82f), AROUND(2.3f, 1.02f * swell, .84f), .22f, .19f, 7, shade(skin, .7f));
    // The fire it carries about underneath, and what has boiled over.
    int heat = nv;
    for (int i = 0; i < 6 && !e->chill; i++) {
        float a = i * PI / 3 + .3f, h = .26f + .08f * sinf(t * 9 + i * 2);
        limb(AROUND(a, .34f, .04f), AROUND(a, .3f, h), .1f, .01f, 5, i % 2 ? 0xff8a3a : LAMP);
    }
    aglow(heat);
    for (int i = 0; i < 6; i++) {
        float a = .55f + i * .92f, drop = .2f + .14f * ((i * 5) % 4);
        limb(AROUND(a, .92f, 1.52f), AROUND(a, 1.0f * swell, 1.52f - drop), .09f, .06f, 5, i % 2 ? 0x9ec46a : 0x86b05a);
    }
#undef AROUND
    eyesOn(at, e->yaw, .98f * k * swell, 1.16f * k, .32f, .15f, !e->stun && !e->fading);
    float mouth = .74f * k, u = .9f * k * swell;
    limb((V){at.x + u * s - .34f * c, mouth, at.z + u * c + .34f * s}, (V){at.x + u * s + .34f * c, mouth, at.z + u * c - .34f * s}, .1f + .08f * wind, .1f + .08f * wind, 6, SOOT);
    for (int i = -2; i <= 2; i++) { // Square teeth. One is a cork
        float x = .12f * i, r = u + .08f + .05f * wind;
        limb((V){at.x + r * s + x * c, mouth + .09f + .06f * wind, at.z + r * c - x * s}, (V){at.x + r * s + x * c, mouth - .01f + .06f * wind, at.z + r * c - x * s}, .05f, .045f, 4, i == 1 ? 0xb07a48 : 0xfff0d8);
    }
    float rim = .28f + 1.56f * k;
    if (e->toy > 0 && e->hp > 0) { // Bare. You can see the soup it wishes it had.
        taper(at.x, rim - .02f, at.z, .84f * k, .84f * k, .035f, 14, SOOT);
        smoke((V){at.x, rim, at.z}, t * 1.6f, .7f);
    } else
        lid((V){at.x, rim + .03f + (e->move == LID_TOSS ? .5f * wind : .04f * fabsf(sinf(t * 5))), at.z}, .06f + .3f * wind * (e->move == LID_TOSS), t * .7f, .98f * k);
    if (e->pulse && e->wind)
        smoke((V){at.x, rim + .1f, at.z}, t * 3, 1);
}

// The ledger. One page at a time, in plain words, and never a minus sign at the end.
static void line(int y, const char *what, const char *why, int coins, Color c) {
    label(62, y, 0, CREAM, "%s", what);
    label(232, y, 0, MUTED, "%s", why);
    label(505, y, 0, c, coins < 0 ? "%d" : "+%d", coins);
}
static void account(const Game *g) {
    const Save *p = &g->p;
    int guests = innGuests(p), wages = innWages(p), coins = p->innTill / DAY_TICKS, nights = (p->innLarder + DAY_TICKS - 1) / DAY_TICKS;
    char why[64];
    if (!(p->inn & INN_OPENED)) {
        label(62, 140, 0, GOLD, "Not open yet");
        snprintf(why, sizeof why, "%d of %d", mendedCount(p), OPENING);
        label(505, 140, 0, TEAL, "%s", why);
        label(62, 168, 0, CREAM, "Mend any three things and the first guests will come.");
    } else {
        snprintf(why, sizeof why, "%d tonight", guests);
        line(134, "Beds", why, guests, TEAL);
        snprintf(why, sizeof why, "%s", suppers(p) ? "Hot supper for everybody" : p->inn & HIRED_BRAM ? "Toast. The larder is empty" : "No cook yet");
        line(158, "Suppers", why, suppers(p) ? guests : 0, TEAL);
        line(182, "Wages", !wages ? "Nobody hired yet" : wages > WAGE ? "Bram and Fig" : p->inn & HIRED_BRAM ? "Bram" : "Fig", -wages, RUST);
        rect(62, 210, 516, 2, MUTED, 136);
        line(217, "Each day", "While you're out on the road", innRate(p), GOLD);
    }
    int y = 252;
    for (int i = 0; i < 1 + LARDER_GOODS; i++, y += 33) {
        if (i == g->row)
            rect(48, y - 3, 544, 32, SELECTED, 255);
        if (!i) {
            icon(60, y, 24, I_COIN, coins ? GOLD : MUTED);
            label(94, y + 1, 0, CREAM, "Empty the till");
            label(400, y + 1, 0, coins ? GOLD : MUTED, "%d coins", coins);
        } else {
            int id = larderGoods[i - 1];
            icon(60, y, 24, id == TROUT ? I_FISH : id == COMB ? I_SUN : I_BLOOM, p->inn & HIRED_BRAM ? TEAL : MUTED);
            label(94, y + 1, 0, p->inn & HIRED_BRAM ? CREAM : MUTED, "Larder    %s", item(id)->name);
            label(400, y + 1, 0, stock(p, id) ? GOLD : MUTED, "You have %d", stock(p, id));
        }
    }
    label(62, 388, 0, MUTED, "Larder   %d of %d nights", nights, LARDER_DAYS);
}
static void work(const Game *g) {
    const Save *p = &g->p;
    for (int i = 0; i < REPAIRS + 2; i++) {
        int y = 138 + 34 * i;
        bool hire = i >= REPAIRS, done = hire ? (p->inn & (i == REPAIRS ? HIRED_BRAM : HIRED_FIG)) != 0 : mended(p, i);
        if (i == g->row)
            rect(48, y - 4, 544, 34, SELECTED, 255);
        icon(60, y, 24, done ? I_CHECK : hire ? I_PEOPLE : I_HAMMER, done ? TEAL : GOLD);
        label(94, y + 1, 0, done ? MUTED : CREAM, "%s", hire ? (i == REPAIRS ? "Hire Bram, the cook" : "Hire Fig, the musician") : repairs[i].job);
        if (done)
            label(400, y + 1, 0, TEAL, hire ? "Here to stay" : "Done");
        else if (hire)
            label(400, y + 1, 0, GOLD, "%d a night", WAGE);
        else
            label(400, y + 1, 0, GOLD, "%d coins", repairs[i].coins);
    }
}
static void looks(const Game *g) {
    const Save *p = &g->p;
    static const char *const names[HOUSE_PAINTS] = {"River blue", "Barn red", "Garden green", "Lamp yellow"};
    const char *rows[3][2] = {{"Name on the sign", innTitle(p)}, {"Shutters and door", names[innPaint(p)]}, {"Over the fireplace", shelfName(innShelf(p))}};
    for (int i = 0; i < 3; i++) {
        int y = 142 + 62 * i;
        if (i == g->row)
            rect(48, y - 8, 544, 52, SELECTED, 255);
        label(62, y + 4, 0, MUTED, "%s", rows[i][0]);
        label(-436, y + 4, 0, i == 1 ? CREAM : GOLD, "%s", rows[i][1]);
        if (i == g->row) {
            label(302, y + 4, 0, TEAL, "<");
            label(562, y + 4, 0, TEAL, ">");
        }
        if (i == 1)
            rect(332, y + 5, 20, 20, shutterPaints[innPaint(p)], 255);
    }
    paragraph("Change your mind as often as you like. More things for the fireplace come from doing them.", 62, 334, 516, TEAL);
}
static void askFirst(const Game *g) {
    const Save *p = &g->p;
    const Lodge *k = &g->lodge;
    const char *yes = "Mend it", *why = innProblem(g, k->review);
    if (k->review == INN_BUY) {
        yes = "Buy it";
        label(62, 98, 1, GOLD, "For sale, to the right person");
        paragraph("Four rooms to put right, one garden, one pony who won't leave. Hettie will stay on the porch. She says "
                  "that's not extra.", 62, 146, 516, CREAM);
        label(62, 238, 0, TEAL, "One price     %d coins", INN_PRICE);
        label(62, 268, 0, CREAM, p->gold >= INN_PRICE ? "You have %d. That would leave %d." : "You have %d so far.", p->gold, p->gold - INN_PRICE);
        label(62, 298, 0, MUTED, "Nothing more to pay, ever. It's yours for good.");
    } else if (k->review == INN_MEND) {
        const Repair *r = repairs + k->repair;
        label(62, 98, 1, GOLD, "%s", r->job);
        paragraph(r->before, 62, 146, 516, CREAM);
        for (int i = 0; i < 2; i++) {
            int y = 232 + 36 * i;
            if (i == k->barter)
                rect(48, y - 4, 544, 33, SELECTED, 255);
            icon(60, y, 24, i ? I_PACK : I_COIN, i == k->barter ? GOLD : MUTED);
            if (i)
                label(94, y + 1, 0, CREAM, "%d %s     /     You have %d", r->goods.count, item(r->goods.item)->name, stock(p, r->goods.item));
            else
                label(94, y + 1, 0, CREAM, "%d coins     /     You have %d", r->coins, p->gold);
        }
        label(62, 308, 0, MUTED, TOUCH_UI ? "Choose how to pay before you mend it." :
                                           "Coins, or something from your pack. X swaps.");
    } else {
        bool cook = !k->repair;
        yes = "Hire";
        label(62, 98, 1, GOLD, cook ? "Bram, the cook" : "Fig, the musician");
        paragraph(cook ? "Hot suppers, when there's something in the larder. Each guest pays one coin more for a hot supper."
                       : "Three more guests every night. They come for the slow one about the boat.", 62, 146, 516, CREAM);
        label(62, 238, 0, TEAL, "%d coins a night, out of the till", WAGE);
        label(62, 268, 0, MUTED, "If the till is empty, nobody minds.");
    }
    if (why || g->notice)
        label(-320, 347, 0, RUST, "%s", g->notice ? g->msg : why);
    if (TOUCH_UI) {
        touchOrderBar(yes,k->review==INN_MEND ? (k->barter ? "Pay with coins" : "Use supplies") : NULL,!why);
        return;
    }
    for (int i = 0; i < 2; i++) {
        int x = 61 + 262 * i;
        rect(x, 388, 247, 40, i == k->agree ? SELECTED : 0x20324a, 255);
        label(-x - 123, 396, 0, i && why ? MUTED : i == k->agree ? GOLD : CREAM, "%s  %s", i == k->agree ? "A" : " ", i ? yes : "Not now");
    }
    label(-320, 432, 0, MUTED, "Left / Right   Choose       B  Back");
}
void innPanel(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI && !g->lodge.review) {
        dfInnLedger(g);
        return;
    }
#endif
    const Save *p = &g->p;
    static const char *const tabs[INN_TABS] = {"Ledger", "Work", "Looks"};
    rect(0, 0, 640, 480, INK, 124);
    panel(23, 14, 594, 452);
    icon(48, 33, 30, I_HOME, GOLD);
    label(92, 29, 1, GOLD, "%s", innTitle(p));
    icon(467, 36, 26, I_COIN, GOLD);
    label(500, 37, 0, CREAM, "%d", p->gold);
    rect(48, 79, 545, 2, GOLD, 132);
    if (g->lodge.review) {
        askFirst(g);
        return;
    }
    label(49, 95, 0, MUTED, "L1");
    for (int i = 0; i < INN_TABS; i++) {
        int x = 93 + i * 154;
        rect(x, 91, 146, 34, i == g->lodge.tab ? SELECTED : 0x1f2e45, 255);
        label(-x - 73, 96, 0, i == g->lodge.tab ? GOLD : CREAM, "%s", tabs[i]);
    }
    label(565, 95, 0, MUTED, "R1");
    if (g->lodge.tab == INN_ACCOUNT)
        account(g);
    else if (g->lodge.tab == INN_WORK)
        work(g);
    else
        looks(g);
    if (g->notice) {
        rect(48, 384, 544, 32, 0x1d3848, 255);
        label(-320, 388, 0, TEAL, "%s", g->msg);
    }
    label(-320, 430, 0, MUTED, g->lodge.tab == INN_LOOKS ? "Up / Down      Left / Right   Change      B  Close"
                                                          : "Up / Down      A  Choose      B  Close");
}
