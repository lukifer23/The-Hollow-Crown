#include "game.h"

// Wind feathers hang in three streams between the islands. The long
// western dive and the high current over the hearth are optional routes.
const SkyPoint plumes[PLUMES] = {{0, 19, -39},  {9, 23, -20},  {26, 26, -19},  {59, 23, 0},
                                 {63, 27, 19},  {34, 41, 48},  {7, 47, 54},    {-47, 46, 51},
                                 {-65, 35, 32}, {-69, 23, 14}, {-36, 26, -37}, {-20, 16, -53}};

// Rime can climb over every roof. Round the rising air at the foot and
// the top so gliding across a ridge never jerks the saddle.
float cloudFloor(float x, float z) {
    float y = 6;
    for (int i = 0; i < PERCHES; i++) {
        SkyPoint a = perches[i].sky;
        float dx = x - a.x, dz = z - a.z;
        if (fabsf(dx) > 44 || fabsf(dz) > 44)
            continue;
        float t = clamp((44 - dist(dx, dz)) / 29, 0, 1);
        y = fmaxf(y, 6 + (a.y - 8) * t * t * (3 - 2 * t));
    }
    return y;
}

static void hearFeather(Game *g) {
    Flight *f = &g->flight;
    Save *p = &g->p;
    for (int i = 0; i < PLUMES; i++) {
        SkyPoint v = plumes[i];
        int bit = 1 << i;
        float dx = v.x - p->x, dz = v.z - p->z, h = v.y - f->altitude;
        if ((bit & p->feathers) || dx * dx + h * h + dz * dz > 4.7f * 4.7f)
            continue;
        p->feathers |= bit;
        f->burst = 105;
        f->petals = 35;
        train(g, EXPLORING, 1);
        g->sound = CHIME;
        g->save = 1;
        if (p->feathers == ALL_PLUMES) {
            gainExperience(p, 24);
            note(g, "All twelve! Rime can ride the fast wind");
            g->sound = BELL;
        } else {
            char line[80];
            snprintf(line, sizeof line, "Blue feather     %d / %d", blueFeathers(p), PLUMES);
            note(g, line);
            g->notice = 74;
        }
    }
}

// Frame both the saddle and the post on a slow, nose-first approach.
// Use the actual heading, so changing addresses or opening mail never
// swings the view away from the bell we just visited.
static void flightCamera(Game *g, Cmd c) {
    Flight *f = &g->flight;
    Save *p = &g->p;
    float sensitivity = .016f + .006f * g->opt.speed;
    if (c.hit & (UP | LEFT | RIGHT))
        f->looking = 0;
    if (fabsf(c.turn) > .025f || fabsf(c.tilt) > .025f)
        f->looking = 82;
    else if (f->looking)
        --f->looking;
    f->orbit = remainderf(f->orbit + sensitivity * c.turn, 2 * PI);
    g->pitch = clamp(g->pitch + sensitivity * c.tilt * (g->opt.invert ? -1 : 1), -.21f, .94f);
    if (!f->looking && f->steer) {
        f->orbit -= clamp(f->orbit, -.078f, .078f);
        g->pitch += clamp(.238f - g->pitch, -.022f, .022f);
    } else if (!f->looking && fabsf(f->speed) > 1.1f)
        f->orbit -= clamp(f->orbit * .073f, -.051f, .051f);
    float near = 0;
    if (!f->looking && fabsf(f->orbit) < .5f && fabsf(g->pitch - .238f) < .24f) {
        for (int i = 0; i < PERCHES; ++i) {
            SkyPoint a = perches[i].sky;
            float x = a.x - p->x, z = a.z - p->z, d = dist(x, z);
            if (d >= 33)
                continue;
            float ahead = x * sinf(p->yaw) + z * cosf(p->yaw);
            float face = clamp((ahead / fmaxf(d, 7) - .59f) * 3.3f, 0, 1);
            float ease = clamp((33 - d) * .052f, 0, 1);
            float height = clamp((a.y + 16 - f->altitude) * .123f, 0, 1);
            float braking = f->steer ? 1 : clamp((12 - f->speed) * .128f, 0, 1);
            near = fmaxf(near, face * ease * height * braking);
        }
    }
    // Reduced motion retains the raised perspective without an orbit.
    f->overlook += clamp((near - f->overlook) * .117f, -.023f, .023f);
}

static void steer(Game *g, Cmd c) {
    Flight *f = &g->flight;
    Save *p = &g->p;
    int d = !!(c.hit & RIGHT) - !!(c.hit & LEFT);
    if (d) {
        f->goal = (f->goal + d + PERCHES) % PERCHES;
        f->steer = true;
        g->sound = UI;
    }
    if (c.hit & UP)
        f->steer = true;
    if (fabsf(c.x) > .09f || c.held & (Y | B) || c.z < -.1f)
        f->steer = false;

    float turn = clamp(c.x, -1, 1) * .039f;
    float climb = (!!(c.held & Y) - !!(c.held & B)) * 8.75f;
    float throttle = clamp(c.z, -1, 1);
    float speed = throttle * (throttle < 0      ? 5.45f
                              : f->burst        ? 26
                              : c.held & SPRINT ? p->feathers == ALL_PLUMES ? 24 : 19
                                                : 12.5f);
    if (f->steer) {
        SkyPoint v = perches[f->goal].sky;
        float dx = v.x - p->x, dz = v.z - p->z, distTo = dist(dx, dz);
        float angle = remainderf(atan2f(dx, dz) - p->yaw, 2 * PI);
        if (distTo > 10.96f) {
            turn = clamp(angle * .195f, -.04f, .04f);
            speed *= clamp(1.28f - fabsf(angle), 0, 1);
            speed = fminf(speed, (distTo - 10.17f) * 1.89f);
        } else
            turn = speed = 0;
        climb = clamp((v.y + .68f - f->altitude) * 2.4f, -9.6f, 9.6f);
    }
    // A small yaw spring sets the leading edge into a turn. Reversing
    // the stick steers the other way before the bank has fully unwound.
    f->turn += clamp((turn - f->turn) * .247f, -.008f, .008f);
    p->yaw = remainderf(p->yaw + f->turn, 2 * PI);
    f->speed += clamp((speed - f->speed) * .116f, -1.16f, .76f);
    f->climb += clamp((climb - f->climb) * .14f, -.74f, .74f);
    if (fabsf(f->speed) < .022f && !speed)
        f->speed = 0;
    if (fabsf(f->climb) < .017f && !climb)
        f->climb = 0;

    float x = p->x + DT * f->speed * sinf(p->yaw), z = p->z + DT * f->speed * cosf(p->yaw);
    float r = dist(x, z);
    if (r > FLIGHT_LIMIT) {
        float rate = FLIGHT_LIMIT / r;
        x *= rate;
        z *= rate;
        // A boundary gust bleeds off forward speed. Turning away or
        // flying backwards is always possible, even at a dead stop.
        f->speed *= .845f;
    }
    p->x = x;
    p->z = z;
    float base = cloudFloor(x, z), old = f->altitude;
    f->altitude = clamp(old + DT * f->climb, base, FLIGHT_TOP);
    if ((f->altitude <= base && f->climb < 0) || (f->altitude >= FLIGHT_TOP && f->climb > 0))
        f->climb = 0;
    p->altitude = (int)roundf(f->altitude * 1000);
    f->angle += clamp(((old - f->altitude) * 1.68f - f->angle) * .124f, -.02f, .02f);
    f->angle = clamp(f->angle, -.36f, .36f);
    float desired = -f->turn * (4.78f + .443f * fabsf(f->speed));
    f->bank += clamp((desired - f->bank) * .13f, -.025f, .025f);
    float previousBeat = f->beat;
    f->beat = fmodf(
        f->beat + DT * (4.91f + .131f * fmaxf(0, f->speed) + .217f * fmaxf(0, f->climb)), 2 * PI);
    if (previousBeat < 2.32f && f->beat >= 2.32f && !g->sound)
        g->sound = DOWNSTROKE;
    g->face = p->yaw;

    flightCamera(g, c);
}
void skyStep(Game *g, Cmd c) {
    Flight *f = &g->flight;
    if (f->petals)
        --f->petals;
    if (f->takeoff)
        --f->takeoff;
    if (f->burst)
        --f->burst;
    if (c.held & DOWN) {
        if (++f->recall == CALL_HOME) {
            flyHome(g);
            return;
        }
    } else
        f->recall = 0;
    if (c.hit & (X | A)) {
        f->recall = 0;
        checkMail(g, (c.hit & X) != 0);
        return;
    }
    steer(g, c);
    int had = g->p.feathers;
    hearFeather(g);
    // Nobody has to remember what was said before they took off
    if (g->p.feathers != had)
        f->aimless = 0;
    else if (++f->aimless % RIME_ASKS == 0)
        note(g, "Rime   /   Hold Down, and I'll take us home");
}
