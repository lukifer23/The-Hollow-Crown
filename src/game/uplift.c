#include "game.h"

static float ease(float f) {
    f = clamp(f, 0, 1);
    return f * f * (3 - 2 * f);
}

// The rider and the camera follow the same arc. Gain height before the
// trees. Bank north to look down on the supply trail and the west wall.
SkyPose wingPath(int voyage, float tick) {
    bool kid = voyage == SKY_RESCUE, reverse = voyage == SKY_DOWN;
    const Site *a = sites + (kid ? GILT_KID : LOW_CALL);
    const Site *b = sites + (kid ? LOW_CALL : HIGH_CALL);
    float len = kid ? RESCUE_TICKS : CROSS_TICKS;
    float start = kid ? 97 : 40, finish = 43;
    float now = reverse ? len - tick : tick;
    float t = ease((now - start) / (len - start - finish)), s = sinf(PI * t), c = cosf(PI * t);
    float lift = ease((now - start + 32) / 106.f), settle = ease((len - finish + 34 - now) / 109.f);
    float off = lift * settle;
    float landing = ease((now - start + 32) / 54.f) * ease((len - finish + 34 - now) / 54.f);
    float y = ground(a->x, a->z);
    float dz = b->z - a->z, dx = b->x - a->x;
    float bow = kid ? 2.2f : 13.5f;
    // Bank and shoulder pulse are in model space (positive local Z forward).
    SkyPose bird = {.x = a->x + t * dx,
                    .z = a->z + t * dz + bow * s,
                    .y = y + (ground(b->x, b->z) - y) * t + 1.24f + off * (kid ? 5.51f : 10.f) +
                         (kid ? 4.72f : 18.f) * s,
                    .yaw = atan2f(dx, dz + bow * PI * c) + (reverse ? PI : 0),
                    .pitch = off * (kid ? .21f * c : (reverse ? -.26f : .26f) + .247f * c),
                    .roll = s * (kid       ? .135f
                                 : reverse ? -.29f
                                           : .29f),
                    .fold = 1 - landing,
                    .beat = tick * .105f};
    if (kid && tick < 65) {
        float swoop = ease(1 - tick / 65.f);
        bird.x -= sinf(bird.yaw) * swoop * 9;
        bird.z -= cosf(bird.yaw) * swoop * 9;
        bird.y += swoop * 10;
        bird.fold = 1 - ease(swoop * 4);
        bird.pitch = -.37f * swoop;
    }
    bird.y += .18f * (1 - bird.fold) * sinf(bird.beat - 1.13f);
    return bird;
}

// The herd shares one great shadow. The drum draws her into a low pass,
// a full wingbeat before the gust. No wandering creature or collision pool
// is required when the player is away.
SkyPose skyPose(const Game *g) {
    const HighWind *w = &g->wind;
    if (w->voyage)
        return wingPath(w->voyage, w->tick);
    float now = g->tick + (g->page == WIND_TALE ? w->tick : 0);
    float a = remainderf(now, 1440.f) * (2 * PI / 1440);
    SkyPose bird = {.x = 305 + 20 * cosf(a),
                    .z = -87 + 16 * sinf(a),
                    .y = 34 + 4 * sinf(2 * a),
                    .yaw = atan2f(-20 * sinf(a), 16 * cosf(a)),
                    .pitch = .06f * cosf(2 * a),
                    .roll = -.21f,
                    .beat = now * .086f};
    if (w->carry) {
        float ticks = w->race - VEER_TICKS;
        float dive = ease((ticks + 188) / 117) * ease((64 - ticks) / 42);
        float yaw = atan2f(-30, 14), delta = .29f * ticks;
        bird.x += dive * (g->p.x + sinf(yaw) * delta - bird.x);
        bird.z += dive * (g->p.z + cosf(yaw) * delta - bird.z);
        bird.y += dive * (ground(bird.x, bird.z) + 4.74f + .000617f * ticks * ticks - bird.y);
        bird.yaw += dive * remainderf(yaw - bird.yaw, 2 * PI);
        bird.pitch += dive * .0049f * ticks;
        bird.roll *= (1 - dive);
        bird.beat += dive * remainderf(PI + ticks * .104f - bird.beat, 2 * PI);
    }
    return bird;
}

static void rideShoulders(Game *g) {
    SkyPose bird = skyPose(g);
    g->p.x = bird.x;
    g->p.z = bird.z;
    g->y = bird.y + 1 - ground(bird.x, bird.z);
    g->face = bird.yaw;
}
void takeWing(Game *g, int voyage) {
    g->wind = (HighWind){.voyage = voyage, .origin = {g->p.x, g->p.z}};
    g->page = SKY_LIFT;
    g->notice = g->skillTimer = g->foundTimer = 0;
    g->target = -1;
    g->sound = SAILBACK_CALL;
    if (voyage == SKY_RESCUE)
        return;
    dismount(g);
    g->attack = g->shield = g->cool = g->dodge = g->moving = 0;
    g->vy = g->stride = 0;
    g->gait = (Locomotion){0};
    rideShoulders(g);
}

static void arrive(Game *g) {
    int voyage = g->wind.voyage;
    g->wind = (HighWind){0};
    g->page = PLAY;
    if (voyage != SKY_RESCUE) {
        bool up = voyage == SKY_UP;
        const Site *to = sites + (up ? HIGH_CALL : LOW_CALL);
        g->y = 0;
        g->p.x = to->x + (up ? 3.05f : -3.05f);
        g->p.z = to->z;
        g->p.yaw = g->face = up ? 1.61f : -1.87f;
        g->pitch = .184f;
        g->party = (Party){.area = -1};
        follow(g);
        chart(g);
        note(g, up ? "The high perch   /   Last Watch" : "The low perch   /   Laurel Stair");
    } else
        note(g, "Follow the shepherd north to the gold feathers");
    g->sound = LAND;
    g->save = 1;
    g->target = nearest(g);
    updateCamera(g, true);
}

static void lookAcrossPass(Game *g, Cmd c) {
    HighWind *w = &g->wind;
#if defined(DF_IOS_PORT)
    // Center from the angle actually on screen. A new drag takes
    // over from that angle without completing the rest of the sweep.
    if (c.hit & UP) {
        w->startGlance = w->glance;
        w->startTilt = w->tilt;
        w->centering = w->duration = (int)ceilf(fmaxf(10, 24 * hypotf(w->glance, w->tilt)));
    } else if (c.turn || c.tilt)
        w->centering = 0;
    if (w->centering) {
        float left = ease(--w->centering / (float)w->duration);
        w->glance = w->startGlance * left;
        w->tilt = w->startTilt * left;
        return;
    }
#else
    if (c.hit & UP) {
        w->glance = w->tilt = 0;
        return;
    }
#endif
    float speed = .016f + .006f * g->opt.speed;
    w->glance = remainderf(w->glance + c.turn * speed, 2 * PI);
    w->tilt = clamp(w->tilt + c.tilt * speed * (g->opt.invert ? -1 : 1), -.26f, .68f);
}

void flyPass(Game *g, Cmd c) {
    HighWind *w = &g->wind;
    g->tick = (g->tick + 1) % 5184000;
    passTime(&g->p, 1);
    updateNeighbors(g, false);
    bool rescue = w->voyage == SKY_RESCUE;
    int duration = rescue ? RESCUE_TICKS : CROSS_TICKS;
    if (++w->tick >= duration || (c.hit & B)) {
        arrive(g);
        return;
    }
    if (!rescue)
        rideShoulders(g);
    lookAcrossPass(g, c);
    int launch = rescue ? 110 : 50;
    if (w->tick == launch - 28 && rescue)
        g->sound = IBEX_CALL;
    if (w->tick >= launch && w->tick < duration - 57 && (w->tick - launch) % 120 == 0)
        g->sound = DOWNSTROKE;
}
