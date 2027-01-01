#include "dungeon.h"
#include "rig.h"
#include "manners.h"
#if defined(DF_IOS_PORT)
#include "DFWolves.h"
#endif

// Owlhold. The gatehouse has an owl's face, and the hall behind it is one
// long room. Everything that stays put is baked once. Lamps, the wolf and the
// view from the north window belong to the traveler's own history.
enum {
    FLAG = 0x8f7a70,
    WALLSTONE = 0x75606a,
    DEEPSTONE = 0x4a3a50,
    PALE = 0xb79c86,
    OAKEN = 0x6f4034,
    PLANK = 0x8d5539,
    IRONWORK = 0x35304a,
    LAMPLIGHT = 0xffd66e,
    CANDLE = 0xfff0b4,
    MOSS = 0x3f7a68,
    NIGHT = 0x1c2749,
    BLUECUP = 0x6fc4ff,
    WOLF = 0x6d6c86
};
static V up(V p, float h) {
    p.y += h;
    return p;
}
static V earth(float x, float z) {
    return (V){x, countryGround(BELLBOUGH, x, z), z};
}
// A round plate on a wall that faces along x.
static void plate(float x, float y, float z, float r, int n, Color c) {
    V last = {x, y, z + r};
    for (int i = 1; i <= n; i++) {
        float a = 2 * PI * i / n;
        V next = {x, y + r * sinf(a), z + r * cosf(a)};
        tri((V){x, y, z}, last, next, c);
        last = next;
    }
}

// Outside. The door faces west, down the path to the Common Tree.
static const float eyeline = 5.62f;
void owlGate(void) {
    const Site *s = sites + HOLD_DOOR;
    float x = 52.2f, z = s->z, y = earth(s->x, z).y, front = 48.9f;
    box3(x, y - 3.2f, z, 3.3f, 11.4f, 3.9f, WALLSTONE);
    box3(x, y - 3.2f, z, 3.42f, 3.72f, 4.02f, DEEPSTONE);
    box3(x, y + 4.02f, z, 3.4f, .23f, 4, PALE);
    box3(x, y + 8.1f, z, 3.62f, .5f, 4.22f, DEEPSTONE);
    // Alternate long and short quoins keep the corners from reading as a box.
    for (int k = -1; k <= 1; k += 2)
        for (int i = 0; i < 9; i++)
            box3(front + .2f, y + .53f + i * .86f, z + k * 3.72f, i % 2 ? .3f : .44f, .7f,
                 i % 2 ? .3f : .46f, i % 3 ? PALE : FLAG);
    // Two peaked towers are the ear tufts. A low slate roof joins them.
    for (int k = -1; k <= 1; k += 2) {
        float w = z + 2.55f * k;
        taper(x - 1.7f, y + 8.5f, w, 1.5f, 1.4f, 1.3f, 8, FLAG);
        taper(x - 1.7f, y + 9.8f, w, 1.83f, .03f, 2.9f, 8, 0x37576b);
        taper(x - 1.7f, y + 9.72f, w, 1.9f, 1.83f, .12f, 8, PALE);
        limb((V){x - 1.7f, y + 12.6f, w}, (V){x - 1.7f, y + 13.3f, w}, .05f, .03f, 5, LAMPLIGHT);
    }
    V a = {x - 2.8f, y + 8.6f, z - 1.3f}, b = {x - 2.8f, y + 8.6f, z + 1.3f};
    V c = {x + 3.6f, y + 8.6f, z + 4.1f}, d = {x + 3.6f, y + 8.6f, z - 4.1f};
    V r = {x + .4f, y + 10.6f, z};
    tri(a, b, r, 0x3f6478);
    tri(b, c, r, 0x2f4c60);
    tri(c, d, r, 0x294256);
    tri(d, a, r, 0x365a6e);
    // Brow, beak and breast feathers.
    for (int k = -1; k <= 1; k += 2) {
        V in = {front - .3f, y + eyeline + .5f, z + k * .22f};
        V out = {front - .3f, y + eyeline + 2.13f, z + k * 3.3f};
        limb(in, out, .3f, .17f, 5, PALE);
        limb(up(in, -.16f), up(out, -.22f), .22f, .1f, 5, DEEPSTONE);
        plate(front - .1f, y + eyeline, z + k * 1.72f, 1.32f, 16, PALE);
        plate(front - .14f, y + eyeline, z + k * 1.72f, 1.12f, 16, DEEPSTONE);
        for (int i = 0; i < 12; i++) {
            float u = i * PI / 6;
            limb((V){front - .16f, y + eyeline + 1.1f * sinf(u), z + k * 1.72f + 1.1f * cosf(u)},
                 (V){front - .1f, y + eyeline + 1.4f * sinf(u), z + k * 1.72f + 1.4f * cosf(u)},
                 .1f, .02f, 4, i % 2 ? FLAG : PALE);
        }
    }
    V beak = {front - .72f, y + eyeline - .86f, z};
    tri((V){front, y + eyeline + .34f, z}, (V){front, y + eyeline - .5f, z - .42f}, beak, 0xf0a94e);
    tri((V){front, y + eyeline + .34f, z}, beak, (V){front, y + eyeline - .5f, z + .42f}, 0xd58540);
    tri((V){front, y + eyeline - .5f, z - .42f}, (V){front, y + eyeline - .5f, z + .42f}, beak,
        0x9a5838);
    // Doorway with a rounded head and the wardens' small brass owl.
    float w = 1.32f, h = 2.5f;
    for (int ring = 0; ring < 3; ring++) {
        float g = ring == 0 ? .42f : ring == 1 ? .2f : 0, f = front - .06f - .05f * ring;
        Color paint = ring == 0 ? PALE : ring == 1 ? 0x2c2137 : PLANK;
        quad((V){f, y, z - w - g}, (V){f, y, z + w + g}, (V){f, y + h, z + w + g},
             (V){f, y + h, z - w - g}, paint);
        V last = {f, y + h, z + w + g};
        for (int i = 1; i <= 10; i++) {
            float u = PI * i / 10;
            V next = {f, y + h + (.93f + g) * sinf(u), z + (w + g) * cosf(u)};
            tri((V){f, y + h, z}, last, next, paint);
            last = next;
        }
    }
    for (int i = -2; i <= 2; i++)
        box3(front - .18f, y + .06f, z + i * .5f, .015f, h + .2f, .018f, 0x4f2b2e);
    for (int i = 0; i < 3; i++)
        box3(front - .2f, y + .5f + i * .93f, z, .03f, .14f, w - .06f, IRONWORK);
    plate(front - .25f, y + 1.9f, z, .27f, 10, LAMPLIGHT);
    for (int k = -1; k <= 1; k += 2) {
        plate(front - .27f, y + 1.96f, z + k * .1f, .085f, 8, IRONWORK);
        tri((V){front - .25f, y + 2.08f, z + k * .06f}, (V){front - .25f, y + 2.3f, z + k * .23f},
            (V){front - .25f, y + 2.02f, z + k * .24f}, LAMPLIGHT);
    }
    for (int i = 0; i < 3; i++)
        box3(front - .45f - .4f * i, y - .62f, z, .32f, .74f - .16f * i, 1.9f + .3f * i,
             i % 2 ? FLAG : PALE);
    // Wood stacked against the damp, and Dot's row of little snow owls.
    for (int i = 0; i < 9; i++)
        limb((V){front - .62f, y + .2f + .3f * (i / 4), z + 2.45f + .3f * (i % 4)},
             (V){front - .02f, y + .2f + .3f * (i / 4), z + 2.45f + .3f * (i % 4)}, .15f, .14f, 6,
             i % 3 ? OAKEN : PLANK);
    for (int i = 0; i < 3; i++) {
        float t = z - 2.4f - .5f * i, size = .24f - .04f * i;
        taper(front - .5f, y + .05f, t, size * .8f, size * .7f, size * 1.7f, 7, 0xd9d2cf);
        for (int k = -1; k <= 1; k += 2) {
            taper(front - .5f, y + .05f + 1.6f * size, t + k * size * .45f, size * .22f, 0,
                  size * .7f, 4, 0xd9d2cf);
            box3(front - .5f - size * .78f, y + .05f + 1.15f * size, t + k * size * .3f, .012f,
                 .05f, .02f, IRONWORK);
        }
    }
}
void nightPosts(int x, int z) {
    for (int i = 0; i < ROADS; i++) {
        Point q = roadPosts[i];
        if (q.x < x || q.x >= x + 16 || q.z < z || q.z >= z + 16)
            continue;
        V p = earth(q.x, q.z);
        float in = q.z > 15.5f ? -1 : 1;
        taper(p.x, p.y - .5f, p.z, .3f, .22f, .92f, 6, DEEPSTONE);
        limb(up(p, .3f), up(p, 3.3f), .12f, .1f, 6, OAKEN);
        V arm = {p.x, p.y + 3.16f, p.z + .9f * in};
        limb(up(p, 3.16f), arm, .075f, .06f, 5, OAKEN);
        limb(up(p, 2.5f), (V){p.x, p.y + 3.1f, p.z + .56f * in}, .05f, .05f, 5, PLANK);
        limb(arm, up(arm, -.36f), .02f, .02f, 4, IRONWORK);
        taper(arm.x, arm.y - .48f, arm.z, .27f, .05f, .17f, 6, IRONWORK);
        taper(arm.x, arm.y - 1, arm.z, .22f, .24f, .07f, 6, IRONWORK);
        for (int k = 0; k < 6; k++) {
            float u = k * PI / 3;
            limb((V){arm.x + .2f * sinf(u), arm.y - .95f, arm.z + .2f * cosf(u)},
                 (V){arm.x + .22f * sinf(u), arm.y - .46f, arm.z + .22f * cosf(u)}, .018f, .018f, 3,
                 IRONWORK);
        }
        // A brass owl on the post tells travelers whose lamp this is.
        taper(p.x, p.y + 3.28f, p.z, .13f, .1f, .24f, 6, LAMPLIGHT);
        for (int k = -1; k <= 1; k += 2)
            taper(p.x, p.y + 3.5f, p.z + .06f * k, .04f, 0, .11f, 4, LAMPLIGHT);
    }
    if (41.5f >= x && 41.5f < x + 16 && 21.2f >= z && 21.2f < z + 16) {
        // The den, a hollow under two leaning stones.
        V p = earth(41.5f, 21.2f);
        for (int k = -1; k <= 1; k += 2)
            limb((V){p.x + 1.16f * k, p.y - .4f, p.z + .5f}, (V){p.x + .2f * k, p.y + 1.36f, p.z + .4f},
                 .55f, .38f, 5, k > 0 ? 0x5b5a72 : 0x6a6a80);
        limb((V){p.x, p.y - .3f, p.z + 1.2f}, (V){p.x, p.y + 1.3f, p.z + .7f}, .95f, .5f, 6, 0x4b4a66);
        taper(p.x, p.y - .2f, p.z - .2f, 1.2f, 1.05f, .26f, 9, 0x8a6647);
        for (int i = 0; i < 9; i++) {
            float u = i * .7f;
            limb((V){p.x + .9f * sinf(u), p.y + .02f, p.z - .2f + .8f * cosf(u)},
                 (V){p.x + 1.2f * sinf(u + .5f), p.y + .16f, p.z - .2f + 1.05f * cosf(u + .5f)}, .05f,
                 .02f, 4, i % 2 ? 0xc99a5c : 0x9d7347);
        }
    }
}
void owlRoad(const Game *g) {
    const Save *p = &g->p;
    if (dist(p->x - 43, p->z - 16) > 46)
        return;
    float t = g->poseTime * DT;
    const Site *s = sites + HOLD_DOOR;
    float y = earth(s->x, s->z).y + eyeline;
    // The left window is the one lamp left burning. The other eye opens when
    // the whole road is lit. Both blink, as anybody would.
    for (int k = -1; k <= 1; k += 2) {
        bool lit = k > 0 || (p->hold & LONG_LIT);
        float z = s->z + k * 1.72f;
        bool wink = fmodf(t + 40, 7.3f) < .16f;
        plate(48.72f, y, z, .94f, 14, lit ? LAMPLIGHT : 0x28304e);
        if (lit)
            plate(48.7f, y - .1f, z, .7f, 12, CANDLE);
        if (wink && lit)
            box3(48.68f, y - .06f, z, .02f, .14f, .8f, 0x6f4034);
        else
            plate(48.68f, y, z - .1f * k, .34f, 10, lit ? 0x553246 : 0x1b2140);
        box3(48.69f, y - .94f, z, .02f, 1.88f, .035f, IRONWORK);
    }
    int n = roadsLit(p);
    for (int i = 0; i < n; i++) {
        V q = earth(roadPosts[i].x, roadPosts[i].z);
        float in = roadPosts[i].z > 15.5f ? -1 : 1;
        float f = 1 + .06f * sinf(t * 7 + i * 2.1f);
        // The glass keeps its own light. Night can't dim it.
        int first = nv;
        taper(q.x, q.y + 2.22f, q.z + .9f * in, .17f * f, .19f * f, .42f, 6, LAMPLIGHT);
        taper(q.x, q.y + 2.27f, q.z + .9f * in, .1f, 0, .36f * f, 5, CANDLE);
        for (int v = first; v < nv; v++)
            verts[v].a = 0;
        // A warm pool on the ground, following the slope of the path.
        lampPool(BELLBOUGH, q.x, q.z + .9f * in, 2.3f * f, 150);
    }
    // Dumpling, and four pups who only come out from under her once it's safe.
#if defined(DF_IOS_PORT)
    if (!dfDrawWolf(g,0))
#endif
    {
        const Dumpling *b = &g->dumpling;
        Point at = dumplingAt(g);
        WolfPose self = {b->yaw, b->lie, b->sit, b->look, b->awake, b->joy / 300.f,
                         b->stride, b->speed / species[HOUND].speed};
        if (!b->here)
            self = (WolfPose){.yaw = n ? PI : -2.25f, .lie = 1};
        self.yaw = turnTo(g, 3000, self.yaw);
        self.lie = easeTo(g, 3001, self.lie, .035f), self.sit = easeTo(g, 3002, self.sit, .045f), self.look = easeTo(g, 3003, self.look, .06f), self.joy = easeTo(g, 3004, self.joy, .03f);
        contact(BELLBOUGH, at.x, at.z, .85f, .95f, 150);
        denWolf(earth(at.x, at.z), &self, t, 1.12f, footing(BELLBOUGH, at.x, at.z, self.yaw, 1), 0);
    }
    stats.actors++;
    if (!n || dist(p->x - dumplingDen.x, p->z - dumplingDen.z) > 26)
        return;
    // They need a bigger circle and more room to sit as they grow.
    float size = pupSize(pupStage(p)), room = size / .4f;
    for (int i = 0; i < 4; i++) {
#if defined(DF_IOS_PORT)
        if (!dfCubAtHome(g,i+1)) continue;
        if (dfDrawWolf(g,i+1)) {
            stats.actors++;
            continue;
        }
#endif
        // Two chase each other round the den, one sits up, one won't wake for anybody.
        static const Point bed[] = {{-1.25f, -.35f}, {1.3f, -.2f}, {-.95f, -1.25f}, {1.1f, -1.1f}};
        float x = dumplingDen.x + bed[i].x * room, z = dumplingDen.z + bed[i].z * room;
        float d = dist(p->x - x, p->z - z), side = atan2f(p->x - x, p->z - z);
        WolfPose q = {.yaw = PI + .7f * (i - 1.5f), .awake = 1};
        if (i < 2) {
            float a = t * 1.15f + i * 2.2f, r = .42f * room;
            bool play = d > 1.9f;
            q.yaw = play ? a + PI * .5f : side;
            q.pace = play ? .3f : 0;
            q.stride = play ? remainderf(a * 7, 2 * PI) : 0;
            q.joy = 1;
            q.sit = !play;
            // Off the ring and onto their haunches, and off again
            float out = easeTo(g, 3010 + i, play, .03f);
            q.pace = .3f * out, q.sit = easeTo(g, 3015 + i, q.sit, .05f), q.stride = remainderf(a * 7, 2 * PI);
            x += out * r * sinf(a);
            z += out * r * cosf(a);
        } else if (i == 2) {
            q.sit = 1;
            q.look = d < 7 ? clamp(remainderf(side - q.yaw, 2 * PI), -.85f, .85f) : .4f * sinf(t * .7f);
            q.joy = d < 4;
        } else
            q = (WolfPose){.yaw = 2.2f, .lie = 1};
        q.yaw = turnTo(g, 3020 + i, q.yaw), q.joy = easeTo(g, 3025 + i, q.joy, .03f);
        contact(BELLBOUGH, x, z, .8f * size, .9f * size, 110);
        denWolf(earth(x, z), &q, t + i * 1.7f, size, footing(BELLBOUGH, x, z, q.yaw, size), 1 + i);
        stats.actors++;
    }
}

// The hall. Half width 10, half depth 13. Nothing below the trusses hangs
// lower than the camera's own ceiling.
static void flags(void) {
    box3(0, -.4f, 0, 10, .37f, 13, DEEPSTONE);
    for (int j = 0; j < 13; j++)
        for (int i = 0; i < 10; i++) {
            float x = -9 + 2 * i, z = -12 + 2 * j, step = (j % 2) * .34f;
            float lo = i ? x - .98f + step : -10, hi = i < 9 ? x + .98f + step : 10;
            Color c = shade(FLAG, .84f + .052f * ((3 * i + 5 * j + i * j) % 6));
            quad((V){lo, 0, z - .98f}, (V){hi, 0, z - .98f}, (V){hi, 0, z + .98f},
                 (V){lo, 0, z + .98f}, c);
        }
    // Two polished grooves, from the west doors to the east. The runners were
    // oak and the stone still holds a little of its color.
    for (int k = -1; k <= 1; k += 2) {
        float z = 7.6f + .8f * k;
        for (int i = 0; i < 20; i++) {
            float a = -10 + i, wear = .03f * sinf(i * 1.9f);
            quad((V){a, .011f, z - .27f + wear}, (V){a + 1, .011f, z - .27f - wear},
                 (V){a + 1, .011f, z + .27f - wear}, (V){a, .011f, z + .27f + wear}, 0x41344a);
            quad((V){a, .016f, z - .17f + wear}, (V){a + 1, .016f, z - .17f - wear},
                 (V){a + 1, .016f, z + .17f - wear}, (V){a, .016f, z + .17f + wear},
                 i % 3 ? 0xa3897c : 0xb79a83);
        }
    }
    // A knitted rug by the stove, one square for every winter.
    for (int j = 0; j < 4; j++)
        for (int i = 0; i < 3; i++) {
            Color yarn[] = {MOSS, 0xcf6b45, 0xe5b65f, 0x5b7fae, 0xb5586b};
            float x = -7.1f + .62f * i, z = -2.4f + .62f * j;
            box3(x, .012f, z, .3f, .03f, .3f, yarn[(i * 2 + j) % 5]);
            box3(x, .044f, z, .12f, .006f, .12f, yarn[(i * 2 + j + 2) % 5]);
        }
}
static void shell(void) {
    float high = 8.3f;
    for (int k = -1; k <= 1; k += 2) {
        box3(10.4f * k, -.4f, 0, .4f, high + .5f, 13.8f, k > 0 ? WALLSTONE : shade(WALLSTONE, 1.12f));
        box3(0, -.4f, 13.4f * k, 10, high + .5f, .4f, k > 0 ? shade(WALLSTONE, .9f) : WALLSTONE);
        box3(9.93f * k, 0, 0, .07f, .62f, 13, DEEPSTONE);
        box3(0, 0, 12.93f * k, 10, .62f, .07f, DEEPSTONE);
        box3(9.9f * k, 5.72f, 0, .1f, .16f, 13, PALE);
        // Odd lighter blocks, set by several generations of masons.
        for (int i = 0; i < 34; i++) {
            float z = -12.4f + fmodf(i * 7.31f, 24.8f), y = .9f + fmodf(i * 2.17f, 6.6f);
            box3(9.985f * k, y, z, .03f, .4f, .34f + .13f * (i % 3), i % 2 ? PALE : 0x8b737a);
        }
        // A roof of dark boards, closing to a ridge above the north lamp.
        V a = {10 * k, high, -13}, b = {10 * k, high, 13}, c = {0, high + 3.4f, 13},
          d = {0, high + 3.4f, -13};
        quad(a, b, c, d, k > 0 ? 0x3a2838 : 0x46303e);
        for (int i = 1; i < 7; i++) {
            float f = i / 7.f, y = high + 3.4f * f - .03f, x = 10 * k * (1 - f);
            box3(x, y - .05f, 0, .05f, .06f, 13, 0x2c2030);
        }
        tri((V){-10, high, 13 * k}, (V){10, high, 13 * k}, (V){0, high + 3.4f, 13 * k}, 0x54414f);
    }
    for (int i = 0; i < 5; i++) {
        float z = -11 + 5.5f * i;
        box3(0, high - .24f, z, 10, .36f, .2f, OAKEN);
        limb((V){0, high, z}, (V){0, high + 3.3f, z}, .17f, .15f, 6, OAKEN);
        for (int k = -1; k <= 1; k += 2) {
            limb((V){4.9f * k, high, z}, (V){1.1f * k, high + 2.8f, z}, .13f, .12f, 5, PLANK);
            limb((V){9.8f * k, high - 2.4f, z}, (V){7.7f * k, high - .1f, z}, .16f, .14f, 6, PLANK);
            box3(9.82f * k, 0, z, .2f, high, .25f, OAKEN);
            box3(9.78f * k, 0, z, .29f, .5f, .34f, FLAG);
        }
    }
    // The bell came in by one pair of doors and left by the other. Both are
    // barred now. The bars have been oiled all the same.
    for (int k = -1; k <= 1; k += 2) {
        float x = 9.9f * k;
        box3(x, 0, 7.6f, .1f, 5.3f, 2.44f, PALE);
        box3(x - .06f * k, 0, 7.6f, .1f, 5, 2.14f, 0x2c2137);
        for (int i = -6; i <= 6; i++) {
            float z = 7.6f + i * .33f - (i > 0 ? .02f : 0);
            box3(x - .12f * k, .06f, z, .08f, 4.7f + .24f * cosf(i * .24f), .15f,
                 i % 2 ? PLANK : shade(PLANK, .87f));
        }
        for (int i = 0; i < 3; i++)
            box3(x - .23f * k, .7f + 1.6f * i, 7.6f, .04f, .2f, 2, IRONWORK);
        limb((V){x - .32f * k, 1.7f, 5.3f}, (V){x - .32f * k, 1.7f, 9.9f}, .13f, .13f, 6, 0xb0713f);
        skySlot(k > 0 ? 1 : 3, 10 * k, 1.35f, -8.2f, 0x9fc9dc);
    }
    skyDoor(HOLD_OUT, false);
    // Long knitted banners. Brock began the second before the first was dry.
    for (int k = -1; k <= 1; k += 2) {
        float x = 5 * k, z = -12.84f;
        Color wool = k > 0 ? 0xb95742 : MOSS;
        limb((V){x - 1, 6.7f, z + .1f}, (V){x + 1, 6.7f, z + .1f}, .06f, .06f, 5, LAMPLIGHT);
        quad((V){x - .85f, 6.7f, z}, (V){x + .85f, 6.7f, z}, (V){x + .85f, 3.9f, z},
             (V){x - .85f, 3.9f, z}, wool);
        for (int i = 0; i < 3; i++)
            tri((V){x - .85f + .567f * i, 3.9f, z}, (V){x - .283f + .567f * i, 3.9f, z},
                (V){x - .567f + .567f * i, 3.4f, z}, wool);
        for (int s = -1; s <= 1; s += 2) {
            for (int j = 0; j < 8; j++) {
                float a = j * PI / 4, b = a + PI / 4;
                V o = {x + .33f * s, 5.62f, z + .03f};
                tri(o, (V){o.x + .3f * cosf(a), o.y + .3f * sinf(a), o.z},
                    (V){o.x + .3f * cosf(b), o.y + .3f * sinf(b), o.z}, CANDLE);
                o.z += .02f;
                tri(o, (V){o.x + .13f * cosf(a), o.y + .13f * sinf(a), o.z},
                    (V){o.x + .13f * cosf(b), o.y + .13f * sinf(b), o.z}, IRONWORK);
            }
            tri((V){x + .1f * s, 5.86f, z + .02f}, (V){x + .72f * s, 6.32f, z + .02f},
                (V){x + .66f * s, 5.74f, z + .02f}, CANDLE);
        }
        tri((V){x - .12f, 5.5f, z + .04f}, (V){x + .12f, 5.5f, z + .04f}, (V){x, 5.18f, z + .04f},
            0xf0a94e);
        for (int i = 0; i < 6; i++) {
            float u = x + .3f * (i % 3 - 1), y = 4.9f - .36f * (i / 3);
            tri((V){u - .13f, y, z + .02f}, (V){u + .13f, y, z + .02f}, (V){u, y - .25f, z + .02f},
                CANDLE);
        }
    }
}
// The view is painted on the outer face of the wall and framed by its reveal.
enum { HILLS = 9 };
static float hill(int i) {
    return 3.5f + .55f * sinf(i * 1.9f) + .32f * cosf(i * 3.7f);
}
static void northWindow(void) {
    float z = 12.985f;
    // Keep the stone surround behind the painted sky, not in front of it.
    box3(0, .95f, 12.96f, 5.3f, 6.7f, .04f, PALE);
    box3(0, 1.2f, 12.9f, 4.86f, 6.2f, .02f, 0x2c2137);
    z = 12.87f;
    for (int i = 0; i < 6; i++) {
        float lo = 3 + .7f * i;
        Color sky[] = {0x3c4a78, 0x344170, 0x2d3966, 0x26325b, 0x202b52, NIGHT};
        box3(0, lo, z, 4.7f, .71f, .004f, sky[i]);
    }
    for (int i = 0; i < 26; i++) {
        float x = 4.4f * sinf(i * 2.63f), y = 5 + fmodf(i * .73f, 2);
        box3(x, y, z - .012f, .02f + .012f * (i % 3), .04f + .02f * (i % 3), .003f, CANDLE);
    }
    float w = 9.4f / HILLS;
    for (int i = 0; i < HILLS; i++) {
        float x = -4.7f + w * i;
        quad((V){x, 1.3f, z - .02f}, (V){x + w, 1.3f, z - .02f}, (V){x + w, hill(i + 1), z - .02f},
             (V){x, hill(i), z - .02f}, i % 2 ? 0x1d3348 : 0x203850);
    }
    // Black water at the far end of the road.
    box3(.4f, 3.02f, z - .03f, 2.4f, .22f, .003f, 0x4d6d96);
    for (int i = 0; i < 7; i++)
        box3(-1.3f + .55f * i, 3.07f + .05f * (i % 3), z - .035f, .17f, .02f, .003f, 0x86a8c9);
    for (int i = 0; i < 13; i++) {
        float x = -4.4f + .74f * i, h = .9f + .5f * fabsf(sinf(i * 2.2f));
        if (fabsf(x - .7f) < 1.1f)
            continue;
        for (int k = 0; k < 3; k++)
            tri((V){x - .32f + .07f * k, 1.3f + .3f * k * h, z - .05f},
                (V){x + .32f - .07f * k, 1.3f + .3f * k * h, z - .05f},
                (V){x, 1.3f + h * (.55f + .3f * k), z - .05f}, k % 2 ? 0x15283c : 0x122234);
    }
    for (int i = -3; i <= 3; i++)
        box3(i * 1.42f, 1.2f, 12.76f, i % 3 ? .045f : .1f, 6.1f, .06f, OAKEN);
    for (int i = 0; i < 4; i++)
        box3(0, 1.2f + 1.92f * i, 12.74f, 4.86f, .1f, .06f, OAKEN);
    box3(0, 1, 12.62f, 5.2f, .16f, .34f, PALE);
}
static void greatLamp(void) {
    float x = 0, z = 11;
    taper(x, 0, z, 1.1f, .98f, .3f, 12, DEEPSTONE);
    taper(x, .3f, z, .72f, .5f, .86f, 10, OAKEN);
    taper(x, 1.12f, z, .95f, .95f, .12f, 12, 0xc98845);
    taper(x, 3.2f, z, .96f, .92f, .16f, 12, 0xc98845);
    taper(x, 3.36f, z, 1, .2f, .62f, 12, 0x8f5337);
    taper(x, 3.94f, z, .14f, .2f, .22f, 8, LAMPLIGHT);
    for (int i = 0; i < 8; i++) {
        float a = i * PI / 4;
        limb((V){x + .9f * sinf(a), 1.2f, z + .9f * cosf(a)},
             (V){x + .9f * sinf(a), 3.24f, z + .9f * cosf(a)}, .045f, .045f, 5, 0xc98845);
    }
    // The square socket faces the room at a grown-up's elbow.
    limb((V){x, .82f, z - .5f}, (V){x, .82f, z - .8f}, .2f, .19f, 8, 0xc98845);
    box3(x, .75f, z - .82f, .075f, .15f, .012f, 0x2c2137);
}
static void stove(void) {
    float x = -9.2f, z = -1.5f;
    box3(x - .1f, 0, z, .76f, 2.5f, 2.2f, 0x9b6d5b);
    box3(x + .04f, 2.44f, z, .84f, .22f, 2.34f, PALE);
    box3(x - .3f, 2.6f, z, .5f, 3, 1.2f, 0x86604f);
    box3(x + .62f, .28f, z, .07f, 1.42f, 1.16f, 0x2a2030);
    for (int k = -1; k <= 1; k += 2)
        box3(x + .66f, .2f, z + 1.26f * k, .1f, 1.74f, .16f, PALE);
    box3(x + .66f, 1.76f, z, .11f, .22f, 1.42f, PALE);
    for (int i = -2; i <= 2; i++)
        limb((V){x + .52f, .34f, z + .36f * i - .2f}, (V){x + .72f, .5f, z + .36f * i + .22f}, .1f,
             .09f, 6, OAKEN);
    // The stone owl keeps an eye on the pot.
    float y = 2.66f, u = x + .2f;
    taper(u, y, z, .62f, .74f, .8f, 9, 0xa9988f);
    taper(u, y + .8f, z, .74f, .54f, .72f, 9, 0xb9a89c);
    taper(u, y + 1.5f, z, .6f, .56f, .42f, 9, 0xb9a89c);
    for (int k = -1; k <= 1; k += 2) {
        taper(u, y + 1.88f, z + .4f * k, .17f, 0, .42f, 4, 0xa9988f);
        limb((V){u + .46f, y + 1.62f, z + .27f * k}, (V){u + .6f, y + 1.62f, z + .27f * k}, .27f,
             .24f, 10, 0xd9cbbd);
        limb((V){u + .6f, y + 1.62f, z + .27f * k}, (V){u + .64f, y + 1.62f, z + .27f * k}, .15f,
             .15f, 8, LAMPLIGHT);
        limb((V){u + .64f, y + 1.62f, z + .25f * k}, (V){u + .66f, y + 1.62f, z + .25f * k}, .075f,
             .07f, 7, 0x2c2137);
        limb((V){u, y + 1.1f, z + .7f * k}, (V){u + .1f, y + .16f, z + .62f * k}, .23f, .1f, 6,
             0x93837d);
    }
    tri((V){u + .56f, y + 1.56f, z - .1f}, (V){u + .56f, y + 1.56f, z + .1f},
        (V){u + .74f, y + 1.3f, z}, 0xf0a94e);
    for (int i = 0; i < 6; i++)
        tri((V){u + .76f, y + .98f - .24f * (i / 3), z + .24f * (i % 3 - 1) - .11f},
            (V){u + .76f, y + .98f - .24f * (i / 3), z + .24f * (i % 3 - 1) + .11f},
            (V){u + .76f, y + .78f - .24f * (i / 3), z + .24f * (i % 3 - 1)}, 0x86766f);
    limb((V){x + .6f, 1.68f, z}, (V){x + 1, 1.68f, z}, .035f, .035f, 5, IRONWORK);
    taper(x + .98f, .82f, z, .2f, .36f, .34f, 9, IRONWORK);
    taper(x + .98f, 1.14f, z, .33f, .33f, .035f, 9, 0xe8c787);
    limb((V){x + .98f, 1.66f, z}, (V){x + .98f, 1.2f, z}, .02f, .02f, 4, IRONWORK);
}
static void furniture(void) {
    // The road table. Boards, a parchment and one short leg on a cork.
    box3(0, .92f, -1.5f, 1.86f, .14f, 1.12f, PLANK);
    for (int i = 0; i < 4; i++)
        box3((i % 2 ? 1 : -1) * 1.55f, 0, -1.5f + (i / 2 ? 1 : -1) * .82f, .13f, .92f, .13f, OAKEN);
    box3(0, .3f, -1.5f, 1.5f, .1f, .07f, OAKEN);
    box3(0, 1.06f, -1.5f, 1.62f, .012f, .94f, 0xe3c793);
    box3(0, 1.071f, -1.5f, 1.5f, .004f, .84f, 0xecd6a8);
    const NightRoad *r = nightRoads + ROADS - 1;
    for (int i = 0; i < r->paths; i++) {
        const int8_t *a = r->at[r->path[i][0]], *b = r->at[r->path[i][1]];
        limb((V){-1.2f + .6f * a[0], 1.082f, -.86f - .42f * a[1]},
             (V){-1.2f + .6f * b[0], 1.082f, -.86f - .42f * b[1]}, .026f, .026f, 4, 0x9a6a48);
    }
    // Two bunks to a side. The quilts have an owl's feathers.
    for (int k = -1; k <= 1; k += 2) {
        float x = 8.2f * k, z = -10.6f;
        for (int i = 0; i < 4; i++)
            box3(x + (i % 2 ? 1.6f : -1.6f), 0, z + (i / 2 ? 1.05f : -1.05f), .09f, 3.2f, .09f, OAKEN);
        for (int level = 0; level < 2; level++) {
            float y = .5f + 1.5f * level;
            box3(x, y, z, 1.62f, .14f, 1.08f, PLANK);
            box3(x, y + .14f, z, 1.52f, .17f, .98f, 0xd9c7ab);
            box3(x + 1.16f * k, y + .3f, z, .34f, .14f, .68f, CANDLE);
            for (int i = 0; i < 4; i++) {
                Color wool[] = {MOSS, 0xcf6b45, 0x5b7fae, 0xe5b65f};
                box3(x - (.96f - .56f * i) * k, y + .3f, z, .28f, .08f, 1.02f,
                     wool[(i + level + (k > 0)) % 4]);
            }
        }
    }
    // Forty lamps, filled, trimmed and waiting to be asked.
    box3(9.7f, 0, 1.2f, .27f, 3.5f, 3.06f, OAKEN);
    for (int j = 0; j < 4; j++) {
        float y = .3f + .84f * j;
        box3(9.42f, y, 1.2f, .5f, .07f, 3.06f, PLANK);
        for (int i = 0; i < 7; i++) {
            float z = -1.35f + .85f * i;
            if (j == 1 && i == 4)
                continue;
            taper(9.34f, y + .07f, z, .19f, .17f, .07f, 7, 0xb87b46);
            taper(9.34f, y + .14f, z, .14f, .16f, .28f, 7, (i + j) % 4 ? 0x6f86a0 : 0xffcf72);
            taper(9.34f, y + .42f, z, .2f, .06f, .12f, 7, 0xb87b46);
            limb((V){9.34f, y + .54f, z - .07f}, (V){9.34f, y + .54f, z + .07f}, .02f, .02f, 4,
                 IRONWORK);
        }
    }
    // The gap on the shelf holds a jar of string and a drawing of a wolf.
    taper(9.34f, 1.21f, 2.05f, .15f, .15f, .3f, 7, 0xcf6b45);
    // A lectern, with the ribbon that once held the handle.
    limb((V){5.6f, 0, 4.7f}, (V){5.6f, 1, 4.6f}, .15f, .12f, 6, OAKEN);
    taper(5.6f, 0, 4.7f, .46f, .3f, .16f, 8, OAKEN);
    quad((V){5.05f, 1.02f, 4.12f}, (V){6.15f, 1.02f, 4.12f}, (V){6.15f, 1.34f, 4.86f},
         (V){5.05f, 1.34f, 4.86f}, PLANK);
    for (int k = -1; k <= 1; k += 2) {
        quad((V){5.6f, 1.08f, 4.19f}, (V){5.6f + .48f * k, 1.06f, 4.19f},
             (V){5.6f + .48f * k, 1.34f, 4.8f}, (V){5.6f, 1.36f, 4.8f}, k > 0 ? 0xf3dfb4 : 0xe5cd9d);
        for (int i = 0; i < 6; i++) {
            float f = .12f + .13f * i, y = 1.085f + .28f * f, z = 4.19f + .61f * f;
            float w = i == 0 ? .1f : .16f;
            quad((V){5.6f + .26f * k - w, y, z}, (V){5.6f + .26f * k + w, y, z},
                 (V){5.6f + .26f * k + w, y + .012f, z + .03f},
                 (V){5.6f + .26f * k - w, y + .012f, z + .03f}, 0x72505a);
        }
    }
    // Seven pegs at the height of a child, five boots and one good stool.
    box3(9.93f, .86f, -3.55f, .06f, .2f, 1.5f, PLANK);
    for (int i = 0; i < 7; i++)
        limb((V){9.9f, .95f, -4.75f + .4f * i}, (V){9.68f, 1.01f, -4.75f + .4f * i}, .035f, .045f, 5,
             0xb0713f);
    // Dot's own desk, a box too low for anybody else, with the lamp log open on it.
    box3(8.5f, 0, -8.95f, .72f, .62f, .4f, PLANK);
    box3(8.5f, .62f, -8.95f, .8f, .06f, .47f, OAKEN);
    for (int k = -1; k <= 1; k += 2) {
        quad((V){8.5f, .7f, -9.22f}, (V){8.5f + .36f * k, .69f, -9.22f}, (V){8.5f + .36f * k, .69f, -8.7f},
             (V){8.5f, .7f, -8.7f}, k > 0 ? 0xf3dfb4 : 0xe9d3a4);
        for (int i = 0; i < 6; i++) // Forty small ticks. Three of them are missing.
            for (int j = 0; j < 3; j++)
                if (k < 0 || i < 4 || j)
                    box3(8.5f + (.09f + .1f * j) * k, .7f, -9.15f + .075f * i, .022f, .012f, .01f, 0x72505a);
    }
    taper(9.15f, .68f, -8.8f, .06f, .05f, .13f, 6, 0xb95742);
    limb((V){9.15f, .75f, -8.8f}, (V){9.23f, 1.02f, -8.86f}, .02f, .012f, 4, LAMPLIGHT);
    // The wardens' board. Paper slips, brass pins and one wool owl.
    for (int k = -1; k <= 1; k += 2)
        box3(-9.72f, 0, 3.55f + 1.2f * k, .07f, 2.7f, .07f, OAKEN);
    box3(-9.76f, 1, 3.55f, .05f, 1.6f, 1.2f, PLANK);
    box3(-9.7f, 2.6f, 3.55f, .1f, .12f, 1.34f, OAKEN);
    box3(-9.7f, .9f, 3.55f, .1f, .1f, 1.34f, OAKEN);
    for (int i = 0; i < 6; i++) {
        float z = 2.75f + .8f * (i % 3), y = 1.83f - .74f * (i / 3), a = .04f * (i % 2 ? 1 : -1);
        Color note[] = {0xf6e4bd, 0xf0c48c, 0xd7e3c0};
        if (i == 4) {
            plate(-9.68f, y + .28f, z, .25f, 10, MOSS);
            for (int k = -1; k <= 1; k += 2)
                plate(-9.67f, y + .33f, z + .1f * k, .08f, 8, CANDLE);
            continue;
        }
        quad((V){-9.69f, y, z - .27f}, (V){-9.69f, y + a, z + .27f}, (V){-9.69f, y + .56f + a, z + .27f},
             (V){-9.69f, y + .56f, z - .27f}, note[i % 3]);
        for (int j = 0; j < 3; j++)
            box3(-9.68f, y + .38f - .12f * j, z - .03f * j, .006f, .025f, .19f - .03f * j, 0x72505a);
        plate(-9.66f, y + .5f, z, .035f, 6, LAMPLIGHT);
    }
    // Oil cans and rag for Dot's round.
    for (int i = 0; i < 3; i++) {
        float x = 5.1f + .34f * i, z = -5.55f - .1f * (i % 2);
        taper(x, 0, z, .15f, .12f, .3f, 7, i % 2 ? 0x5b7fae : 0xb87b46);
        limb((V){x, .28f, z}, (V){x + .1f, .5f, z + .12f}, .03f, .012f, 4, 0xb87b46);
    }
}
void owlHall(void) {
    flags();
    shell();
    northWindow();
    greatLamp();
    stove();
    furniture();
}
bool holdCamera(int id) {
    if (id == ROAD_TABLE) {
        eye = (V){0, 2.9f, -3.7f};
        yaw = 0;
        pitch = .72f;
        return true;
    }
    if (id == WATCH_LOG) {
        eye = (V){5.6f, 2.35f, 3.55f};
        yaw = 0;
        pitch = .86f;
        return true;
    }
    if (id == ROAD_LAMP) {
        eye = (V){-1.9f, 2.6f, 7.4f};
        yaw = .27f;
        pitch = -.1f;
        return true;
    }
    if (id == SOCK_PEGS) {
        eye = (V){7.2f, 1.3f, -3.55f};
        yaw = PI * .5f;
        pitch = .19f;
        return true;
    }
    if (id == SLEDGE_GROOVE) {
        eye = (V){-6.4f, 2.5f, 5.1f};
        yaw = .52f;
        pitch = .47f;
        return true;
    }
    return false;
}
// The last peg. Jory's first, and then the one he knitted, which is wobblier.
static void lastSock(const Game *g) {
    const Save *p = &g->p;
    if (threadCarried(p, JORYS_SOCK) && !takingThread(g, JORYS_SOCK))
        return;
    bool knitted = threadHome(p, JORYS_SOCK);
    float w = knitted ? .02f : 0;
    limb((V){9.71f, .97f, -2.35f}, (V){9.71f, .66f, -2.35f + w}, .075f + w, .07f, 6, knitted ? 0x5fb0d8 : 0x4f8fd0);
    limb((V){9.71f, .67f, -2.35f + w}, (V){9.58f, .6f, -2.49f}, .075f, .06f + w, 6, knitted ? 0x5fb0d8 : 0x4f8fd0);
    limb((V){9.6f, .6f, -2.47f}, (V){9.555f, .58f, -2.52f}, .066f, .05f, 6, knitted ? 0xe06a5a : 0xe5b65f);
    box3(9.71f, .92f, -2.35f, .08f + w, .06f, .08f + w, CANDLE);
}
void holdScene(const Game *g) {
    keptLamp(g);
    const Save *p = &g->p;
    if (p->convoy & DRIVER_CUP) {
        // A little side shelf at the end of the rug, in sight of
        // arrivals from the yard. Keep the bowl over the hearthstone.
        box3(-8.496f, .932f, .573f, .311f, .104f, .278f, OAKEN);
        limb((V){-8.535f, .42f, .53f}, (V){-8.31f, .931f, .65f}, .061f, .052f, 5, OAKEN);
        taper(-8.349f, 1.038f, .659f, .117f, .177f, .189f, 10, 0x238e9c);
        taper(-8.349f, 1.226f, .659f, .177f, .182f, .041f, 10, PALE);
        taper(-8.349f, 1.267f, .659f, .154f, .154f, .012f, 10, 0xffc453);
        limb((V){-8.351f, 1.273f, .674f}, (V){-8.456f, 2.06f, .668f}, .021f, .019f, 5, OAKEN);
        // The tip looks along the shelf, broadside to the approach.
        V top = {-8.456f, 2.06f, .668f}, bottom = {-8.413f, 1.75f, .668f};
        V tip = {-8.829f, 1.94f, .965f}, hem = {-8.568f, 1.876f, .779f};
        tri(top, bottom, hem, LAMPLIGHT);
        tri(top, hem, tip, 0xff672c);
    }
    if (yardOpen(p))
        drillDoor();
    lastSock(g);
    if (p->hold & OWL_BADGE)
        huntStand(g);
    dotsBook(g);
    float t = g->poseTime * DT;
    // Two hanging lamps, well above the camera, and the fire below the owl.
#if defined(__APPLE__)
    dfFXFlame(-8.51f,.62f,-1.5f,1.47f,0xff9a44,t);
#endif
    for (int i = 0; i < 2; i++) {
        float z = -6 + 8 * i, sway = .03f * sinf(t * .8f + i);
        limb((V){0, 8.1f, z}, (V){sway, 7.95f, z}, .03f, .03f, 4, IRONWORK);
        taper(sway, 7.72f, z, .4f, .1f, .24f, 8, 0xb87b46);
        taper(sway, 7.3f, z, .24f, .28f, .42f, 8, LAMPLIGHT);
#if defined(__APPLE__)
        dfFXLight(sway,7.27f,z,11.7f,LAMPLIGHT,1.42f);
        dfFXFlare(sway,7.27f,z,.77f,LAMPLIGHT,.37f);
#endif
    }
    for (int i = 0; i < 7; i++) {
        float z = -1.5f + .26f * (i - 3), f = .5f + .22f * sinf(t * 6.1f + i * 2.4f);
        limb((V){-8.62f, .44f, z}, (V){-8.6f, .5f + f, z + .06f * sinf(t * 4 + i)}, .14f, .01f, 4,
             i % 2 ? 0xffb646 : 0xf6713a);
    }
    for (int i = 0; i < 4; i++) {
        float f = fmodf(t * .3f + i * .25f, 1);
        taper(-8.22f + .06f * sinf(t + i), 1.2f + .8f * f, -1.5f + .08f * cosf(t * .7f + i * 2),
              .06f + .08f * f, .03f, .12f, 5, 0xc9b6a8);
    }
    // Lamps already placed on the long map, one road at a time.
    const NightRoad *r = nightRoads + ROADS - 1;
    int lit = roadsLit(p) * r->posts / ROADS;
    for (int i = 0; i < r->posts; i++) {
        float x = -1.2f + .6f * r->at[i][0], z = -.86f - .42f * r->at[i][1];
        bool den = r->dens & (1 << i);
        taper(x, 1.074f, z, .07f, .06f, .05f, 7, den ? 0x3b3350 : i < lit ? 0xc98845 : 0x9a6a48);
        if (!den && i < lit)
            taper(x, 1.12f, z, .05f, .01f, .15f + .01f * sinf(t * 7 + i), 6, LAMPLIGHT);
    }
    bool awake = p->hold & ROAD_OPEN;
    float beat = fmodf(t, 6.4f);
    bool blink = beat < 1.1f || (beat > 1.6f && beat < 1.9f) || (beat > 2.3f && beat < 2.6f);
    taper(0, 1.24f, 11, .78f, .78f, 1.96f, 12, awake ? (blink ? CANDLE : LAMPLIGHT) : 0x5f7a92);
    if (p->hold & READ_LOG) {
        // The handle fits, and stays, once the log has given it back.
        float a = awake ? t * .6f : .7f;
        V hub = {0, .82f, 10.16f}, end = {.34f * sinf(a), .82f + .34f * cosf(a), 10.16f};
        limb((V){0, .82f, 10.24f}, hub, .06f, .06f, 6, LAMPLIGHT);
        limb(hub, end, .04f, .04f, 5, LAMPLIGHT);
        limb(end, (V){end.x, end.y, 9.96f}, .055f, .055f, 6, 0xb95742);
    } else {
        limb((V){5.42f, 1.12f, 4.1f}, (V){5.42f, 1.14f, 3.98f}, .04f, .04f, 5, LAMPLIGHT);
        limb((V){5.42f, 1.14f, 3.98f}, (V){5.8f, 1.14f, 3.98f}, .04f, .04f, 5, LAMPLIGHT);
        limb((V){5.8f, 1.14f, 3.98f}, (V){5.8f, 1.14f, 3.82f}, .055f, .055f, 6, 0xb95742);
    }
    // The road through the window. Gold comes nearer with every map solved.
    int n = roadsLit(p) * 4;
    for (int i = 0; i < 12; i++) {
        float f = i / 11.f, x = .4f - 1.9f * f + .95f * sinf(f * 5.2f) * (1 - .7f * f), y = 1.55f + 1.5f * f;
        float size = .085f - .055f * f;
        box3(x, y, 12.8f, size * .4f, size, .004f, 0x3d4663);
        if (i < n) {
            float glow = size * (1.25f + .1f * sinf(t * 3 + i));
            box3(x, y + size, 12.79f, glow, 2 * glow, .004f, LAMPLIGHT);
            box3(x, y + size + glow * .4f, 12.785f, glow * .55f, 1.1f * glow, .004f, CANDLE);
        }
    }
    if (awake) {
        // One long, two short, offset so that it answers the great lamp.
        float back = fmodf(t + 3.2f, 6.4f);
        // It never goes quite dark, so a child who looks between blinks still finds it.
        // West of the great lamp, where neither camera has the lamp in the way.
        bool answer = back < 1.1f || (back > 1.6f && back < 1.9f) || (back > 2.3f && back < 2.6f);
        float x = -1.55f, r = answer ? .16f : .075f;
        box3(x, 3.24f - r, 12.79f, r, 2 * r, .004f, BLUECUP);
        if (answer) {
            box3(x, 3.18f, 12.785f, .06f, .12f, .004f, 0xe9f8ff);
            box3(x, 2.84f, 12.79f, .04f, .2f, .004f, 0x4a86bd);
        }
        sparkle((V){0, 1.5f, 10.95f}, t, 1.2f, CANDLE);
    }
}
