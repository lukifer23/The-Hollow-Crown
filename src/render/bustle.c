#include "dungeon.h"
#include "animal.h"
#include "joinery.h"
#include "march.h"
#include "thicket.h"
#include "expression.h"
#include "pelt.h"
#include "dungeon.h"
#include "rig.h"
#include "manners.h"
#if defined(DF_IOS_PORT)
#include "DFPoseClock.h"
#endif

// Everybody in src/game/bustle.c, on their way. Whoever it is, their feet go as
// fast as the ground does.
enum { HAY = 0xe8c05a, HAY_DARK = 0xc99a3c, FLEECE = 0xf6eee0, DUN = 0x9a8478, TIMBER = 0x7a4a2c };
static Stand standing(V at, float yaw, float size) {
    return (Stand){at, sinf(yaw), cosf(yaw), size, 1};
}
// Legs that belong to the speed they're really going, so that nobody skates.
// Whoever's small takes more steps to get there.
void afoot(const Game *g, Guest who, V at, float yaw, float phase, float pace, int seed) {
    static Game other;
    if (!inView(at.x, at.z, 1.6f))
        return;
    other.p = (Save){.hp = 100, .area = g->p.area, .x = at.x, .z = at.z, .yaw = yaw, .hair = who.hair, .skin = who.skin,
                     .style = who.style, .coat = who.coat, .features = who.features, .outfit = who.outfit & (DOZING_OFF - 1)};
    other.page = PLAY;
    other.poseTime = g->poseTime + 61 * seed;
    other.tick = g->tick + 61 * seed;
    other.opt = g->opt;
    other.gait.speed = pace;
    other.gait.heading = other.face = yaw;
    other.stride = strolling(pace);
    other.walk = phase;
    contact(g->p.area, at.x, at.z, .5f, .42f, 150);
    float away = dist(eye.x - at.x, eye.z - at.z);
    guestHeight = who.outfit & STILL_SMALL ? .74f : 1;
    guestFar = (away > 10) + (away > 21);
#ifdef DF_IOS_PORT
    // A passerby borrows the same bones, never the traveler's settling
    // history. Their position and phase already come from the path.
    const Manners walking = {.who = seed};
    guestManners = &walking;
#endif
    traveler(&other, at, yaw);
#ifdef DF_IOS_PORT
    guestManners = NULL;
#endif
    guestFar = 0;
    guestHeight = 1;
    stats.actors++;
}
// At one speed, all the way
void keepingUp(const Game *g, Guest who, V at, float yaw, float gone, float pace, int seed) {
    float size = who.outfit & STILL_SMALL ? .74f : 1;
    afoot(g, who, at, yaw, strollOn(0, gone / size, pace / size), pace / size, seed);
}
static void walker(const Game *g, Guest who, V at, float yaw, float gone, float pace, int seed) {
    if (pace) // Beside a cart on a hillside isn't as high up as the cart is
        at.y = surface(g->p.area, at.x, at.z);
    keepingUp(g, who, at, yaw, gone, pace, seed);
}
static V beside(V at, float yaw, float right, float up, float ahead) {
    float s = sinf(yaw), c = cosf(yaw);
    return (V){at.x + right * c + ahead * s, at.y + up, at.z - right * s + ahead * c};
}
static void fourLegs(const Stand *q, float wide, float back, float front, float hip, float r, float swing, float phase, Color c) {
    for (int i = 0; i < 4; i++) {
        float side = i & 1 ? wide : -wide, z = i & 2 ? front : back, step = swing * sinf(phase + (i == 0 || i == 3 ? 0 : PI));
        part(q, (V){side, hip, z}, (V){side, .01f, z + step}, r, r * .8f, 5, c);
    }
}
static void donkey(V at, float yaw, float t, float phase, bool far) {
    Stand q = standing(at, yaw, 1);
    float nod = .04f * sinf(phase * 2);
    fourLegs(&q, .17f, -.42f, .4f, .75f, .075f, .22f, phase, 0x6e5a52);
    part(&q, (V){0, .95f, -.55f}, (V){0, .96f, .5f}, .3f, .27f, 8, DUN);
    part(&q, (V){0, 1.02f, .42f}, (V){0, 1.42f + nod, .78f}, .2f, .15f, 7, DUN);
    part(&q, (V){0, 1.45f + nod, .7f}, (V){0, 1.27f + nod, 1.16f}, .16f, .1f, 7, DUN);
    part(&q, (V){0, 1.28f + nod, 1.1f}, (V){0, 1.25f + nod, 1.23f}, .11f, .09f, 7, 0xe6d8c8);
    for (int k = -1; k <= 1; k += 2) {
        if (far) {
            part(&q, (V){.08f * k, 1.52f + nod, .72f}, (V){.17f * k, 1.93f + nod, .64f}, .06f, .02f, 3, 0x7b675d);
            continue;
        }
        float flick = .06f * fmaxf(0, sinf(t * 1.3f + k)) * k;
        part(&q, (V){.08f * k, 1.52f + nod, .72f}, (V){.17f * k + flick, 1.93f + nod, .64f}, .06f, .02f, 4, 0x7b675d);
        part(&q, (V){.13f * k, 1.45f + nod, .87f}, (V){.15f * k, 1.45f + nod, .88f}, .025f, .025f, 4, 0x2c2a44);
    }
    if (!far)
        part(&q, (V){0, 1.0f, -.55f}, (V){.05f * sinf(t * 1.7f), .55f, -.72f}, .035f, .05f, 4, 0x5b4740);
    part(&q, (V){0, 1.24f, .3f}, (V){0, .7f, .33f}, .24f, .24f, 8, 0xb14a37); // The collar, which is her best one
}
static void hayCart(V at, float yaw, float t, float gone) {
    float roll = gone / .5f;
    Stand q = standing(at, yaw, 1);
    bool far = dist(eye.x - at.x, eye.z - at.z) > 17; // Wheels, boards and ears are all smaller than a dot from here
    part(&q, (V){-.55f, .66f, -.9f}, (V){-.55f, .66f, 2.0f}, .05f, .05f, 4, TIMBER);
    part(&q, (V){.55f, .66f, -.9f}, (V){.55f, .66f, 2.0f}, .05f, .05f, 4, TIMBER);
    if (far)
        part(&q, (V){0, .74f, -1.1f}, (V){0, .74f, 1.04f}, .7f, .7f, 4, 0x95623a);
    for (int i = 0; i < 5 && !far; i++)
        part(&q, (V){-.62f, .74f, -1.0f + .48f * i}, (V){.62f, .74f, -1.0f + .48f * i}, .22f, .22f, 4, i & 1 ? 0xa06b3a : 0x8a5a34);
    for (int k = -1; k <= 1; k += 2) {
        V hub = {.76f * k, .5f, -.05f};
        if (far) {
            part(&q, (V){.72f * k, .5f, -.05f}, (V){.8f * k, .5f, -.05f}, .5f, .5f, 7, 0x5b3a2c);
            continue;
        }
        for (int i = 0; i < 8; i++) {
            float a = roll + i * PI / 4, b = a + PI / 4;
            V p = {hub.x, hub.y + .47f * cosf(a), hub.z + .47f * sinf(a)}, r = {hub.x, hub.y + .47f * cosf(b), hub.z + .47f * sinf(b)};
            part(&q, p, r, .055f, .055f, 4, 0x5b3a2c);
            if (i & 1)
                part(&q, hub, p, .035f, .035f, 3, 0xe0a24a);
        }
    }
    static const float lump[6][4] = {{-.25f, 1.05f, -.6f, .5f}, {.28f, 1.05f, -.5f, .48f}, {-.22f, 1.1f, .2f, .5f}, {.26f, 1.08f, .3f, .46f}, {0, 1.5f, -.25f, .48f}, {.05f, 1.85f, -.15f, .3f}};
    for (int i = 0; i < 6; i++) {
        const float *l = lump[i];
        part(&q, (V){l[0], l[1] - l[3] * .7f, l[2]}, (V){l[0], l[1] + l[3] * .5f, l[2]}, l[3], l[3] * .55f, far ? 5 : 7, i & 1 ? HAY_DARK : HAY);
    }
    donkey(beside(at, yaw, 0, 0, 2.15f), yaw, t, gone * 4.2f, far);
}
// A small body for the traveling flock. Bend the knees on the rising
// half of each diagonal step. A single ewe keeps the stolen geranium.
void droveSheep(V at, float yaw, float t, float phase, bool grazing, int id) {
    Stand q = standing(at, yaw, 1);
    if (id < 0)
        fourLegs(&q, .15f, -.25f, .25f, .4f, .05f, .12f, phase, 0x4a3b46);
    else {
        for (int i = 0; i < 4; ++i) {
            float x = i & 1 ? .15f : -.15f, z = i & 2 ? .25f : -.25f;
            float f = phase + (i == 0 || i == 3 ? 0 : PI);
            float lift = grazing ? 0 : .118f * fmaxf(0, cosf(f));
            float step = .147f * sinf(f);
            V knee = {x, .194f + lift * .7f, z + step * .52f + (i & 2 ? .041f : -.041f)};
            part(&q, (V){x, .42f, z}, knee, .069f, .053f, 5, 0x56404b);
            part(&q, knee, (V){x, .025f + lift, z + step}, .052f, .047f, 5, 0x3b3043);
        }
        float swish = .065f * sinf(t * 6);
        part(&q, (V){0, .69f, -.354f}, (V){swish, .53f, -.49f}, .083f, .06f, 5, FLEECE);
    }
    part(&q, (V){0, .56f, -.42f}, (V){0, .58f, 0}, .24f, .36f, 8, FLEECE);
    part(&q, (V){0, .58f, 0}, (V){0, .6f, .4f}, .36f, .24f, 8, shade(FLEECE, .95f));
    float chew = .012f * sinf(t * 7);
    float low = grazing && id != 0 ? clamp((sinf(t * 1.13f) + .16f) * 2, 0, 1) : 0;
    float lift = .28f * low;
    part(&q, (V){0, .74f - lift, .36f}, (V){0, .66f + chew - .51f * low, .68f}, .15f, .1f, 7, 0x4a3b46);
    part(&q, (V){0, .84f - lift, .28f}, (V){0, .92f - .41f * low, .44f}, .16f, .1f, 6, FLEECE);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.12f * k, .8f - lift, .42f}, (V){.27f * k, .74f - lift, .4f}, .05f, .02f, 4, 0x5d4c58);
        float y = .77f - .39f * low;
        part(&q, (V){.105f * k, y, .53f}, (V){.12f * k, y, .54f}, .024f, .024f, 4, 0xfff6e0);
    }
    if (id <= 0)
        part(&q, (V){.02f, .52f, .6f}, (V){.2f, .44f, .72f}, .03f, .05f, 4, 0xf08aa8);
}
void flockSheep(V at, float yaw, float t, float phase) {
    droveSheep(at, yaw, t, phase, false, -1);
}
static void snail(V at, float yaw, float t, int who) {
    static const Color shells[3] = {0xf0803a, 0x7fa8f0, 0x9ad08a};
    Stand q = standing(at, yaw, 1.25f);
    float stretch = .03f * sinf(t * 1.1f + who * 2);
    part(&q, (V){0, .03f, -.2f}, (V){0, .06f, .2f + stretch}, .03f, .06f, 6, 0xe8d2b0);
    part(&q, (V){0, .06f, .17f + stretch}, (V){0, .15f, .24f + stretch}, .055f, .045f, 6, 0xe8d2b0);
    for (int k = -1; k <= 1; k += 2)
        part(&q, (V){.02f * k, .16f, .24f + stretch}, (V){.05f * k, .27f, .27f + stretch}, .01f, .02f, 4, 0x6e5a52);
    part(&q, (V){-.09f, .17f, -.03f}, (V){.09f, .17f, -.03f}, .15f, .15f, 9, shells[who]);
    part(&q, (V){-.11f, .17f, -.03f}, (V){.11f, .17f, -.03f}, .08f, .08f, 7, 0xfff0d4);
}
static void parcels(V at, float yaw, float gone) {
    static const Color wrap[5] = {0xc97441, 0x7fa8f0, 0xf0c04a, 0xb14a37, 0x9ad08a};
    for (int i = 0; i < 5; i++) {
        float lean = .012f * i * i * sinf(gone * 2.3f);
        V p = beside(at, yaw, lean, .92f + .27f * i, .42f);
        Stand q = standing(p, yaw + .3f * sinf(i * 2.1f), 1);
        float w = .27f - .025f * i;
        part(&q, (V){0, 0, 0}, (V){0, .26f, 0}, w, w, 4, wrap[i]);
        part(&q, (V){0, .1f, 0}, (V){0, .15f, 0}, w + .01f, w + .01f, 4, 0xfff0d4);
    }
}
static void sledge(V at, float yaw) {
    Stand q = standing(at, yaw, 1);
    for (int k = -1; k <= 1; k += 2) {
        part(&q, (V){.24f * k, .05f, -.5f}, (V){.24f * k, .05f, .5f}, .035f, .035f, 4, 0xe0a24a);
        part(&q, (V){.24f * k, .05f, .5f}, (V){.24f * k, .3f, .68f}, .035f, .03f, 4, 0xe0a24a);
    }
    for (int i = 0; i < 4; i++)
        part(&q, (V){-.27f, .2f, -.4f + .25f * i}, (V){.27f, .2f, -.4f + .25f * i}, .1f, .1f, 4, 0xb14a37);
    part(&q, (V){0, .2f, -.1f}, (V){0, .62f, -.1f}, .2f, .16f, 7, 0x7fa8f0); // Everything you'd need for a picnic in the snow
    part(&q, (V){0, .3f, .22f}, (V){0, .56f, .22f}, .15f, .13f, 7, 0xe8d2b0);
}
static void rope(V a, V b, Color c) {
    V mid = {(a.x + b.x) / 2, (a.y + b.y) / 2 - .12f, (a.z + b.z) / 2};
    linkBeam(a, mid, .018f, .018f, 3, c);
    linkBeam(mid, b, .018f, .018f, 3, c);
}
static void hull(V at, float yaw, bool tub) {
    Stand q = standing(at, yaw, 1);
    if (tub) {
        part(&q, (V){0, -.15f, 0}, (V){0, .45f, 0}, .68f, .82f, 12, 0xa06b3a);
        part(&q, (V){0, .02f, 0}, (V){0, .1f, 0}, .77f, .78f, 12, 0x4a3b46);
        part(&q, (V){0, .3f, 0}, (V){0, .38f, 0}, .82f, .83f, 12, 0x4a3b46);
        return;
    }
    part(&q, (V){0, .1f, -.8f}, (V){0, .1f, .35f}, .4f, .42f, 6, 0x2f6f7f);
    part(&q, (V){0, .1f, .35f}, (V){0, .22f, 1.05f}, .42f, .06f, 6, 0x2f6f7f);
    part(&q, (V){0, .3f, -.1f}, (V){0, 1.9f, -.1f}, .05f, .035f, 5, TIMBER);
}
static void balloon(V at, float t) {
    static const Color stripe[3] = {0xf0803a, 0xfff0d4, 0x3f8f8a};
    const float r[7] = {.5f, 1.7f, 2.7f, 3.1f, 2.8f, 1.7f, .2f};
    float sway = .15f * sinf(t * .5f);
    for (int k = 0; k < 6; k++)
        for (int i = 0; i < 12; i++) {
            float a = i * PI / 6, b = a + PI / 6, lo = at.y + 2.2f + .95f * k, hi = lo + .95f;
            quad((V){at.x + r[k] * sinf(a), lo, at.z + r[k] * cosf(a)}, (V){at.x + r[k] * sinf(b), lo, at.z + r[k] * cosf(b)},
                 (V){at.x + r[k + 1] * sinf(b), hi, at.z + r[k + 1] * cosf(b)}, (V){at.x + r[k + 1] * sinf(a), hi, at.z + r[k + 1] * cosf(a)}, stripe[i % 3]);
        }
    taper(at.x + sway, at.y, at.z, .5f, .62f, .75f, 8, 0xa06b3a);
    for (int i = 0; i < 4; i++) {
        float a = i * PI / 2 + .4f;
        limb((V){at.x + sway + .55f * sinf(a), at.y + .72f, at.z + .55f * cosf(a)}, (V){at.x + .5f * sinf(a), at.y + 2.25f, at.z + .5f * cosf(a)}, .03f, .03f, 3, TIMBER);
    }
}
// Out and back again, always the same way for a pair of feet or a wheel
static float covered(const Whereabouts *w) {
    return w->returning ? 2 * w->whole - w->gone : w->gone;
}
static const Guest people[OUTINGS][2] = {
    [HAY_CART] = {{2, 1, 3, 4, 2, 0}},
    [HAT_CHASE] = {{6, 2, 1, 1, 3, 0}},
    [LATE_STROLL] = {{7, 1, 2, 5, 4, 0}, {7, 3, 5, 2, 1, 0}},
    [WASHTUB] = {{3, 2, 4, 3, 1, STILL_SMALL}},
    [SLEDGE_RUN] = {{4, 0, 6, 1, 2, STILL_SMALL}},
    [LANTERN_WALK] = {{1, 3, 2, 3, 0, STILL_SMALL}, {5, 1, 4, 5, 2, STILL_SMALL}},
    [PARCEL_TOWER] = {{0, 2, 0, 2, 3, 0}},
    [SHEEP_OUT] = {{3, 0, 3, 1, 1, 0}}};

// Formations follow the same path at staggered distances. A trailing
// shepherd must turn at the corner he reaches, not the one his sheep do.
static float spacing(int k,int index) {
    if (!index) return 0;
    switch (k) {
    case GOOSE_SCHOOL: return index<7 ? .5f+.55f*index : -1;
    case SLEDGE_RUN: return index==1 ? 1.5f : -1;
    case LANTERN_WALK: return index<4 ? 1.3f*index : -1;
    case SNAIL_RACE: return index<3 ? .16f*index : -1;
    case SHEEP_OUT: return index==1 ? 4 : -1;
    default: return -1;
    }
}
#if defined(DF_IOS_PORT)
// A preview between fixed steps reads the two poses without advancing
// them. Each group has one leader and at most six followers.
typedef struct {
    Whereabouts now, before;
    bool visible;
} Walker;
static Walker street[OUTINGS][7];
static int streetArea,streetSlot,streetTick;
static bool walking;

void dfAdvanceOutings(const Game *g) {
    if (!g || g->page!=PLAY || !outside(g->p.area)) {
        walking=false;
        return;
    }
    bool same=walking && streetArea==g->p.area && streetSlot==g->slot;
    if (same && streetTick==g->poseTime) return;
    bool next=same && streetTick+1==g->poseTime;
    streetArea=g->p.area;
    streetSlot=g->slot;
    streetTick=g->poseTime;
    walking=true;
    for (int k=0;k<OUTINGS;++k) {
        if (outings[k].area!=streetArea) continue;
        for (int i=0;i<COUNT(street[k]);++i) {
            float gap=spacing(k,i);
            if (gap<0) break;
            Walker *w=&street[k][i];
            bool follow=next && w->visible;
            w->before=w->now;
            w->visible=outingAt(&g->p,k,g->bustle[k].late,gap,&w->now);
            if (!w->visible) continue;
            if (!follow || dist(w->now.at.x-w->before.at.x,w->now.at.z-w->before.at.z)>1) {
                w->before=w->now;
            } else if (outings[k].high<=0) {
                float turn=remainderf(w->now.yaw-w->before.yaw,2*PI);
                w->now.yaw=remainderf(w->before.yaw+clamp(turn*.3f,-.15f,.15f),2*PI);
            }
        }
    }
}
#endif

static bool follower(const Game *g, int k, int index, V *at, Whereabouts *w) {
#if defined(DF_IOS_PORT)
    if (walking && streetArea==g->p.area && streetSlot==g->slot &&
        streetTick==g->poseTime && g->page==PLAY) {
        const Walker *person=&street[k][index];
        if (!person->visible) return false;
        *w=person->now;
        const Whereabouts *prior=&person->before;
        float back=appleDisplay.poseBack;
        w->at.x+=back*(prior->at.x-w->at.x);
        w->at.z+=back*(prior->at.z-w->at.z);
        w->yaw+=back*remainderf(prior->yaw-w->yaw,2*PI);
        if (prior->returning==w->returning && fabsf(prior->gone-w->gone)<1)
            w->gone+=back*(prior->gone-w->gone);
    } else
#endif
    {
        float behind=spacing(k,index);
        if (!outingAt(&g->p, k, g->bustle[k].late, behind, w))
            return false;
        if (outings[k].high <= 0)
            w->yaw = turnTo(g, 5000 + 64 * k + (int)(8 * behind), w->yaw);
    }
    *at = (V){w->at.x, outings[k].high > 0 ? outings[k].high : surface(outings[k].area, w->at.x, w->at.z), w->at.z};
    return true;
}
void bustleScene(const Game *g) {
    float t = g->poseTime * DT;
    for (int k = 0; k < OUTINGS; k++) {
        const Outing *o = outings + k;
        Whereabouts w;
        V at;
        if (g->p.area != o->area || !follower(g, k, 0, &at, &w))
            continue;
        if (dist(at.x - eye.x, at.z - eye.z) > (o->high > 0 ? 150 : 46) || !inView(at.x, at.z, o->high > 0 ? 6 : 5))
            continue;
        const Guest *who = people[k];
        float yaw = w.yaw, gone = covered(&w);
        switch (k) {
        case HAY_CART:
            contact(o->area, at.x, at.z, 1, 1.4f, 140);
            hayCart(at, yaw, t, gone);
            walker(g, who[0], beside(at, yaw, 1.15f, 0, 1.5f), yaw, gone, o->pace, 201);
            break;
        case GOOSE_SCHOOL:
            for (int i = 0; i < 7 && dist(at.x - eye.x, at.z - eye.z) < 32; i++)
                if (follower(g, k, i, &at, &w)) {
                    contact(o->area, at.x, at.z, i ? .2f : .36f, i ? .2f : .36f, 120);
                    valleyAnimal(BARLEY_GOOSE, at, w.yaw, t + i, w.gone * (i ? 11 : 5), .5f, i ? .45f : 1, (Point){0, 0}, 0, 0);
                }
            break;
        case HAT_CHASE: {
            walker(g, who[0], at, yaw, gone, o->pace, 202);
            V hat = beside(at, yaw, .4f * sinf(t * 1.7f), .25f + .5f * fabsf(sinf(t * 2.3f)), 1.9f);
            Stand q = standing(hat, t * 3, 1);
            part(&q, (V){0, 0, 0}, (V){0, .03f, 0}, .3f, .3f, 9, 0xb14a37);
            part(&q, (V){0, .03f, 0}, (V){.02f, .24f, 0}, .17f, .13f, 8, 0xb14a37);
            break;
        }
        case LATE_STROLL:
            for (int i = 0; i < 2; i++)
                walker(g, who[i], beside(at, yaw, i ? .42f : -.42f, 0, 0), yaw, gone, o->pace, 203 + i);
            break;
        case WASHTUB:
        case CAT_CAPTAIN: {
            float bob = .05f * sinf(t * 1.4f);
            at.y = (o->area == MARCH ? marchTide(g->tick) : 0) + bob;
            hull(at, yaw, k == WASHTUB);
            if (k == WASHTUB) {
                walker(g, who[0], beside(at, yaw, 0, .02f, 0), yaw + .2f * sinf(t * .6f), 0, 0, 205);
                break;
            }
            V mast = beside(at, yaw, 0, 1.8f, -.1f), low = beside(at, yaw, 0, .55f, -.1f), out = beside(at, yaw, .25f * sinf(t * .7f), .6f, -1.15f);
            tri(mast, low, out, 0xfff0d4);
            kitten(beside(at, yaw, 0, .5f, .3f), yaw, 1, t, false);
            break;
        }
        case SLEDGE_RUN: {
            walker(g, who[0], at, yaw, gone, o->pace, 206);
            V behind;
            Whereabouts s;
            if (follower(g, k, 1, &behind, &s)) {
                sledge(behind, s.yaw);
                rope(beside(behind, s.yaw, 0, .28f, .62f), beside(at, yaw, 0, .62f, -.12f), 0xd8b98a);
            }
            break;
        }
        case LANTERN_WALK:
            for (int i = 0; i < 4; i++)
                if (follower(g, k, i, &at, &w)) {
                    walker(g, who[i & 1], at, w.yaw, covered(&w), o->pace, 207 + i);
                    V lamp = beside(at, w.yaw, .3f, .62f, .3f);
                    int first = nv;
                    taper(lamp.x, lamp.y, lamp.z, .09f, .12f, .2f, 6, i & 1 ? 0xffb85c : 0x8fe0d0);
                    for (int j = first; j < nv; j++)
                        verts[j].a = 0;
                    glowPool(o->area, lamp.x, lamp.z, 1.5f, 110, i & 1 ? 0xffc878 : 0xa8f0e0);
                }
            break;
        case SNAIL_RACE:
            for (int i = 0; i < 3; i++)
                if (follower(g, k, i, &at, &w))
                    snail(beside(at, w.yaw, .5f * (i - 1), 0, 0), w.yaw, t, i);
            break;
        case PARCEL_TOWER:
            walker(g, who[0], at, yaw, gone, o->pace, 212);
            parcels(at, yaw, gone);
            break;
        case SHEEP_OUT:
            contact(o->area, at.x, at.z, .4f, .5f, 130);
            flockSheep(at, yaw, t, gone * 6);
            if (follower(g, k, 1, &at, &w))
                walker(g, who[0], at, w.yaw, covered(&w), o->pace, 213);
            break;
        case BALLOON:
            balloon(at, t);
            break;
        }
    }
}
