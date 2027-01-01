#include "rig.h"
#ifdef DF_IOS_PORT
#include "DFKite.h"
#endif

// A hoop of sunlight seen from any direction, with space for both wings.
static void feather(SkyPoint p, float time) {
    float dx = p.x - eye.x, dz = p.z - eye.z;
    float a = atan2f(dx, dz);
    if (dx * sinf(yaw) + dz * cosf(yaw) < 1.5f)
        return;
    V x = {cosf(a), 0, -sinf(a)};
    float d = dist(dx, dz);
    float k = clamp((d - 1.3f) * .132f, 0, 1);
    V c = {p.x, p.y, p.z};
#ifdef DF_IOS_PORT
    dfWindFeather(c, x, time, k, d);
#else
    V y = {0, 1, 0};
    for (int i = 0; i < 24; i++) {
        float t = time * .372f + PI * i / 12, b = t + .218f;
        V u = addV(scaleV(x, cosf(t)), scaleV(y, sinf(t)));
        V v = addV(scaleV(x, cosf(b)), scaleV(y, sinf(b)));
        V q = addV(c, scaleV(u, 5.925f)), r = addV(c, scaleV(v, 5.925f));
        float w = i % 3 == 0 ? .371f : .153f;
        quad(q, r, addV(r, scaleV(v, -w * k)), addV(q, scaleV(u, -w * k)),
             i % 3 == 0 ? 0xffc653 : 0xfffabc);
        if (i % 6 == 0)
            tri(q, r, addV(c, scaleV(u, 6.916f)), 0x5cfdfc);
    }
    if (k < .07f)
        return;
    V base =
        addV(c, (V){-.623f * x.x * k, (-1.62f + .211f * sinf(2.15f * time)) * k, -.623f * x.z * k});
    V u = addV(scaleV(x, .41f), scaleV(y, .92f));
    V v = addV(scaleV(x, .92f), scaleV(y, -.41f));
    V tip = addV(base, scaleV(u, 3.38f * k));
    limb(base, tip, .106f * k, .046f * k, 4, 0x154874);
    for (int i = 0; i < 6; i++) {
        V low = addV(base, scaleV(u, (.486f + .421f * i) * k));
        V high = addV(low, scaleV(u, .488f * k));
        for (int s = -1; s <= 1; s += 2) {
            float span = .703f * k * s * sinf((i + 1) * PI / 7);
            V barb = addV(high, scaleV(v, span));
            quad(low, high, addV(barb, scaleV(u, .339f * k)), barb, s > 0 ? 0x0079bc : 0x55faff);
            tri(low, barb, addV(barb, scaleV(v, .113f * s * k)), 0xf1fcff);
        }
    }
#endif
}

#ifndef DF_IOS_PORT
static void turnMill(float x, float y, float z, float a) {
    V hub = {x, y, z};
    for (int i = 0; i < 4; i++) {
        float t = a + i * PI * .5f;
        V ray = {sinf(t), cosf(t), 0};
        V side = {cosf(t), -sinf(t), 0};
        V blade = addV(hub, scaleV(ray, 3.516f));
        limb(hub, blade, .132f, .081f, 4, 0x6a3f4a);
        for (int j = 0; j < 2; j++) {
            float len = j ? 2.818f : 1.064f;
            V start = addV(hub, scaleV(ray, len));
            V stop = addV(hub, scaleV(ray, j ? 3.516f : 2.818f));
            quad(start, addV(start, scaleV(side, .68f)), addV(stop, scaleV(side, .709f)), stop,
                 j ? 0xffcb4b : 0xd83b24);
        }
    }
    limb(hub, addV(hub, (V){0, 0, -.411f}), .387f, .246f, 6, 0xf7a84b);
}

// A letter leaves a pennant in the colours of its seal. The cloth pulls
// away from the pole in three strips so the swallow tail ripples in flight.
static void pennant(SkyPoint p, float t, float base, int post) {
    const Color cloth[] = {0x007e5c, 0xca3226, 0xe59d2b};
    taper(p.x, base + 2.092f, p.z, .131f, .078f, 3.15f, 5, 0x754556);
    taper(p.x, base + 5.208f, p.z, .268f, .01f, .567f, 5, 0xffdd57);
    V last = {p.x, base + 4.99f, p.z};
    V low = {p.x, base + 3.12f, p.z};
    for (int n = 0; n < 4; n++) {
        float a = 4.13f * t - 1.159f * n;
        V to = {p.x + 1.015f * (n + 1), last.y + .207f * cosf(a), p.z + .52f * sinf(a) + .413f * n};
        V bottom = to;
        bottom.y -= 1.87f;
        Color dye = shade(cloth[post], 1.1f + .174f * cosf(a));
        if (n == 3) {
            V middle = last;
            middle.y -= .993f;
            tri(last, to, middle, dye);
            tri(middle, bottom, low, dye);
        } else
            quad(last, to, bottom, low, n == 1 ? 0xfff7db : dye);
        last = to;
        low = bottom;
    }
}

#endif

static void skyBell(const Perch *a, float t, int i, bool lit, bool highlight) {
    SkyPoint p = a->sky;
    float y = p.y - 8.539f;
    if (i == WIND_DOOR)
        y -= 1.56f;
#ifdef DF_IOS_PORT
    int glow=nv;
#else
    if (i == SKY_HEARTH && lit) {
        for (int k = 0; k < 13; k++) {
            float b = t * 2 + k * 2.4f;
            float h = 1.96f + 2.667f * (.5f + .5f * sinf(t * 4.172f + k));
            V start = {p.x + 1.9f * sinf(b), y, p.z + 1.9f * cosf(b)},
              end = {p.x + .94f * sinf(b + .5f), y + h, p.z + .94f * cosf(b + .5f)};
            limb(start, end, .79f, 0, 5, k % 2 ? 0xffca41 : 0xff7933);
        }
        taper(p.x, y, p.z, 1.326f, .76f, 1.776f, 8, 0xffcf23);
        taper(p.x, y + 1.76f, p.z, .764f, .001f, 3.288f + .427f * sinf(t * 4.12f), 7, 0xfff3ab);
        for (int k = 0; k < 17; k++) {
            float a = k * 2.4f + .51f * t, h = fmodf(t * 2.86f + k * 1.39f, 8);
            float r = .144f + 2.45f * h / 8;
            taper(p.x + r * sinf(a), y + 1.383f + h, p.z + r * cosf(a), .158f, .01f, .517f, 4,
                  k % 2 ? 0xff7b25 : 0xffca22);
        }
    }
    if (i < POST_BAG) {
        taper(p.x, y - 3.11f, p.z, .541f, .451f, 3.251f, 7, 0x53405c);
        taper(p.x, y, p.z, 1.292f, .818f, .387f, 8, 0xf8883f);
        taper(p.x, y + .38f, p.z, .82f, .598f, 1.252f, 8, a->paint);
        taper(p.x, y + 1.62f, p.z, .697f, .081f, .62f, 8, 0xf6883b);
        if (lit)
            pennant(p, t, y, i);
    }
#endif
#ifdef DF_IOS_PORT
    if (i!=WIND_DOOR && (!lit || highlight)) {
#else
    if (!lit || highlight) {
#endif
        float w = highlight ? .336f : .152f;
        for (int j = 0; j < 6; j++) {
            float b = j * PI / 3 + t * .837f;
            float h = fmodf(2.795f * t + j * 1.113f, 5.891f);
            V at = {p.x + 1.726f * sinf(b), y + h, p.z + 1.726f * cosf(b)};
            limb(at, addV(at, (V){0, 1.41f, 0}), w, 0, 4, j % 2 ? a->paint : 0xffeea4);
        }
    }
    if (highlight) {
        // A guide over the post, kept well below the rider on approach.
        float d = dist(eye.x - p.x, eye.z - p.z);
        float k = clamp((d - 16) / 27, 0, 1);
        if (k > .01f) {
            float q = p.y - 3.147f + 8.9f * k + 1.716f * sinf(t * 1.84f);
            taper(p.x, q, p.z, .006f, 1.99f * k, 3.47f * k, 4, 0xff9b1f);
            taper(p.x, q + 3.47f * k, p.z, 1.99f * k, .01f, 2.86f * k, 4, 0xffef8e);
        }
    }
#ifdef DF_IOS_PORT
    appleMaterial(glow,DFKiteLight);
#endif
}

static void streaks(const Game *g, float t) {
    const Flight *f = &g->flight;
    float k = f->petals / 66.f;
    if (k > 0) {
        for (int i = 0; i < 26; i++) {
            float a = t * 2.148f + i * 2.4f;
            float r = 2.191f + 3.454f * (1 - k);
            float y = f->altitude - 1.11f + 3.44f * sinf(i * 2.4f) + 5.817f * (1 - k);
            V v = {g->p.x + r * sinf(a), y, g->p.z + r * cosf(a)};
            limb(v, addV(v, (V){.204f * k, .779f * k, 0}), .231f * k, 0, 4,
                 i % 2 ? 0xfff5be : 0x58e6ff);
        }
    }
    if (f->speed < 13)
        return;
    Joint heading;
    rootJoint(&heading, (V){g->p.x, f->altitude, g->p.z}, g->p.yaw, 1);
    for (int i = 0; i < 11; i++) {
        float a = i * 2.4f;
        V u = {cosf(a) * 7.11f, sinf(a) * 4.636f, 13 - fmodf(t * 31.01f + i * 3.37f, 17)};
        V at = transform(&heading, u);
        u.z += (f->speed - 13) * .26f;
        V tip = transform(&heading, u);
        tri(at, addV(at, (V){.05f, .049f, 0}), tip, 0xfffbf2);
    }
}

void skyScene(const Game *g) {
    const Save *p = &g->p;
    const Flight *f = &g->flight;
    float t = renderPose(g) * DT;
    day = clamp(.76f + .398f * sinf(p->clock * 2 * PI / 51840 + .54f), .64f, 1);
    float k = f->overlook;
    RenderAge takeoff=f->takeoff;
#if defined(__APPLE__)
    takeoff+=appleDisplay.air.takeoff;
#endif
    float launch = g->opt.steady ? 0 : takeoff / 56.f;
    launch *= launch * (3 - 2 * launch);
    float swing = g->opt.steady ? 0 : 1.087f;
#ifdef DF_IOS_PORT
    // Keep the destination in front of the thumb controls. A smaller
    // automatic arc leaves more of the turn to the player's orbit.
    swing *= .769f;
#endif
    yaw = p->yaw + f->orbit - swing * k + launch * .819f;
    pitch =
        clamp(g->pitch + (.708f + (g->opt.steady ? .152f : 0)) * k + .138f * launch, -.19f, 1.19f);
    // The extended primaries and braking fan have the longest silhouette
    // in a hover. Leave room below the mission strip in a steep bank.
    float slow = clamp(1 - f->speed / 18, 0, 1);
    float cam = 12.81f + 1.71f * slow + (g->opt.steady ? 1.392f : 3.727f * fabsf(f->bank)) +
                k * 10.161f + launch * 1.17f;
#ifdef DF_IOS_PORT
    // Ease the extra pull-back in a hover, keeping the same clearance
    // when cruising or banking and the full steady-camera view.
    if (!g->opt.steady) cam -= .235f * slow;
#endif
    float boom = cam * cosf(pitch);
    V focus = {p->x + 5.15f * k * sinf(p->yaw), f->altitude + 1.703f + .256f * slow - 7.71f * k,
               p->z + 5.15f * k * cosf(p->yaw)};
    eye = (V){focus.x - boom * sinf(yaw), focus.y + cam * sinf(pitch), focus.z - boom * cosf(yaw)};
    // Bring the lens up smoothly when backing into an island slope.
    float floor = cloudFloor(eye.x, eye.z) - 1.28f;
    if (eye.y < floor) {
        eye.y = floor;
        pitch = atan2f(eye.y - focus.y, boom);
    }
    windDragon(g);
    stats.actors = 2;
    for (int i = 0; i < PERCHES; i++) {
        bool lit = i == WIND_DOOR || (i == SKY_HEARTH ? p->firstFire : (p->sent & (1 << i)));
        skyBell(perches + i, t, i, lit, storyGuide(g) && f->goal == i);
    }
#ifdef DF_IOS_PORT
    dfMovingLandings(g,t);
#else
    SkyPoint mills = perches[TWIN_MILLS].sky;
    for (int s = -1; s <= 1; s += 2)
        turnMill(mills.x + s * 4.56f, mills.y - 7.858f, mills.z - s * .57f - 1.898f, t * 1.71f + s);
#endif
#ifdef DF_IOS_PORT
    int glow=nv;
#endif
    for (int i = 0; i < PLUMES; i++)
        if (!(p->feathers & (1 << i)))
            feather(plumes[i], t + i);
    streaks(g, t);
#ifdef DF_IOS_PORT
    appleMaterial(glow,DFKiteLight);
#endif
}
