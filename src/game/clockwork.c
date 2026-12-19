#include "game.h"

// Rush distance and the painted lane share a single step length. Stop
// on contact, even when blocked. A dodge also lets the traveler evade the hit.
static void charge(Game *g, int n) {
    Enemy *e = g->enemy + n;
    float r = species[encounters[n].kind].radius;
    float dx = g->p.x - e->x, dz = g->p.z - e->z;
    float x = e->x, z = e->z;
    float u = sinf(e->aim), v = cosf(e->aim);
    float gap = dist(dx, dz);
    if (gap <= r + .659f && dx * u + dz * v > 0 && clear(TRAINING, x, z, g->p.x, g->p.z)) {
        e->drive = 0;
        hurt(g, n, false);
    } else {
        --e->drive;
        enemyStep(g, n, (Point){x + u * .42f, z + v * .42f}, RUSH_STEP * 60, 0);
        if (dist(x - e->x, z - e->z) < .1f)
            e->drive = 0;
    }
    if (!e->drive) {
        e->state = RECOVER;
        e->wait = n == ROOK ? 51 : 64;
        impact(g, e->x, e->z, .15f, 0xffcf79, 1);
    }
}

static void perform(Game *g, int n) {
    Enemy *e = g->enemy + n;
    ++e->attacks;
    e->state = RECOVER;
    e->wait = 52;
    switch (e->move) {
    case CLOCK_RUSH:
        e->state = CHASE;
        e->drive = RUSH_LENGTH;
        g->sound = SWEEP;
        break;
    case CLOCK_WAVE:
        e->wave = 26;
        e->hitWave = 0;
        e->wait = 62;
        impact(g, e->x, e->z, .1f, 0xffbc56, 2);
        g->sound = LAND;
        break;
    case CLOCK_VOLLEY: {
        int fan = n == ROOK ? 1 : 0;
        for (int j = -fan; j <= fan; j++)
            fire(g, n, 0, e->x, e->z, e->aim + j * FAN_ANGLE, 22, 1);
        e->wait = fan ? 41 : 83;
        break;
    }
    }
}

// The two kites move in opposite parts of a figure eight. One keeps
// dancing while the other stops to fire. They never shoot through cover.
static void flutter(Game *g, int n) {
    float a = g->tick * .013f + (n == PEAL ? 0 : PI);
    Point next = {6.9f * cosf(a), 2.45f + 3.93f * sinf(2 * a) + 1.32f * sinf(a)};
    enemyStep(g, n, next, 4.43f, .13f);
}

void paradeEnemy(Game *g, int n) {
    Enemy *e = g->enemy + n;
    bool kite = n == PEAL || n == CHIME_KITE;
    float dx = g->p.x - e->x, dz = g->p.z - e->z, d = dist(dx, dz);
    float angle = atan2f(dx, dz);
    e->speed = 0;
    e->memory = 90;
    g->fight.conflict = 160;
    if (e->flash)
        --e->flash;
    if (e->wave) {
        float r = (27 - e->wave) * .25f;
        if (!e->hitWave && fabsf(d - r) < .484f && clear(TRAINING, e->x, e->z, g->p.x, g->p.z)) {
            hurt(g, n, true);
            e->hitWave = 1;
        }
        --e->wave;
    }
    if (e->stun) {
        e->wind = e->drive = 0;
        --e->stun;
        return;
    }
    if (e->drive) {
        charge(g, n);
        return;
    }
    if (e->wind) {
        if (e->wind > (e->move == CLOCK_RUSH ? 29 : 17))
            e->aim = e->yaw = angle;
        if (!--e->wind)
            perform(g, n);
        return;
    }
    e->yaw = remainderf(e->yaw + clamp(remainderf(angle - e->yaw, 2 * PI), -.22f, .22f), 2 * PI);
    if (e->wait) {
        if (kite)
            flutter(g, n);
        --e->wait;
        return;
    }
    static const int pattern[] = {CLOCK_VOLLEY, CLOCK_WAVE, CLOCK_RUSH, CLOCK_WAVE};
    int plan = n == ROOK ? pattern[e->attacks % COUNT(pattern)] : kite ? CLOCK_VOLLEY : CLOCK_RUSH;
    float reach = plan == CLOCK_WAVE ? 5.36f : plan == CLOCK_RUSH ? RUSH_LENGTH * RUSH_STEP : 22.f;
    if (d > reach || !clear(TRAINING, e->x, e->z, g->p.x, g->p.z)) {
        e->state = CHASE;
        enemyStep(g, n, (Point){g->p.x, g->p.z}, n == BOLT ? 5.1f : 3.88f, .37f);
        return;
    }
    e->move = plan;
    e->pulse = plan == CLOCK_WAVE;
    e->state = WARNING;
    e->aim = e->yaw = angle;
    int base = e->pulse ? 72 : kite ? 53 : n == BOLT ? 47 : 54;
    e->wind = e->windLength = base + (g->opt.mode == 0 ? 12 : g->opt.mode == 2 ? -7 : 0);
    g->sound = e->pulse ? ROAR : RUSTLE;
}
