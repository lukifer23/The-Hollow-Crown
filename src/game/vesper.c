#include "game.h"

// The astronomer's heron is still doing her job. The target is always
// one of three royal clasps. Between shots a wing folds back to cool it.
// The three mirrors can return a measured hour without hurting her.
void resetVesper(Game *g) {
    const Encounter *def = encounters + VESPER;
    g->heron = (Sunbird){0};
    g->enemy[VESPER] = (Enemy){.x = def->x,
                               .z = def->z,
                               .hp = unbound(&g->p) == FREE_WINGS ? 0 : LOCK_HP,
                               .yaw = PI,
                               .aim = PI,
                               .state = PATROL};
}

static void openLock(Game *g, int skill) {
    Enemy *e = g->enemy + VESPER;
    Save *p = &g->p;
    int n = unbound(p);
    if (n == FREE_WINGS)
        return;
    p->keeper = (p->keeper & ~FREE_WINGS) | (n + 1);
    if (skill >= 0)
        train(g, skill, 6);
    g->save = 1;
    g->sound = TRUE_NOTE;
    e->flash = 8;
    e->wind = e->wave = e->stun = e->attacks = 0;
    e->state = NOTICE;
    e->wait = IDLE_WINGS;
    e->hp = n == 2 ? 0 : LOCK_HP;
    g->heron.loose = IDLE_WINGS;
    g->shade.set = false;
    g->invul = IDLE_WINGS;
    impact(g, e->x, e->z, 2.19f, 0xffefb7, 3);
    if (n == 2) {
        g->fight.conflict = 0;
        g->fight.focus = -1;
        g->sound = GUEST_CALL;
        note(g, "Vesper is free. North to the well!");
    } else
        note(g, n ? "Two free!  Next, the north sun" : "One free!  Next, the east star");
}

void cutBinding(Game *g, int id, int amount) {
    Enemy *e = g->enemy + VESPER;
    if (e->state != RECOVER) {
        g->fight.amount = 0;
        impact(g, e->x, e->z, 1.83f, 0xffb553, 1);
        g->sound = STEEL;
        if (!g->heron.dazzle && !g->heron.loose)
            note(g, "Strike after the wings open");
        g->heron.dazzle = 32;
        return;
    }
    g->fight.amount = amount > e->hp ? e->hp : amount;
    e->hp -= amount;
    e->flash = 9;
    g->sound = STEEL;
    impact(g, e->x, e->z, 2.1f, id == STAFF ? 0x87ffff : 0xffea85, 2);
    if (e->hp <= 0) {
        tally(&g->p, LEDGER_FOES, 1);
        openLock(g, discipline(id));
    }
}

static bool shadowOn(const Game *g, int site) {
    return g->shade.set && atMirror(site, g->shade.foot.x, g->shade.foot.z);
}
static void coolWing(Game *g) {
    Enemy *e = g->enemy + VESPER;
    e->state = RECOVER;
    e->wait = species[STAR_HERON].rest +
              (g->opt.mode == 0   ? 45
               : g->opt.mode == 1 ? 0
                                  : -14) +
              (e->stun ? 53 : 0);
    e->stun = 0;
    e->wind = e->wave = 0;
}
static bool underRay(const Enemy *e, float bearing, float x, float z) {
    float dx = x - e->x, dz = z - e->z;
    float s = sinf(bearing), c = cosf(bearing);
    return dx * s + dz * c > 0 && fabsf(dx * c - dz * s) < 1.02f;
}

static void fireRay(Game *g) {
    Enemy *e = g->enemy + VESPER;
    const Save *p = &g->p;
    int site = MOON_SOCKET + unbound(p);
    bool hit = underRay(e, e->aim, p->x, p->z);
    bool shadow = shadowOn(g, site);
    g->sound = MAGIC;
    g->heron.ray = 16;
    g->heron.bearing = e->aim;
    if (e->move == FAN_ATTACK) {
        hit |=
            underRay(e, e->aim - SUN_FAN, p->x, p->z) || underRay(e, e->aim + SUN_FAN, p->x, p->z);
    } else if ((shadow && underRay(e, e->aim, g->shade.foot.x, g->shade.foot.z)) ||
               (!g->y && hit && g->shield && atMirror(site, p->x, p->z))) {
        g->heron.answered = true;
        impact(g, sites[site].x, sites[site].z, 1.21f, 0x87ffff, 3);
        openLock(g, shadow ? SORCERY : DEFENSE);
        return;
    }
    if (hit)
        hurt(g, VESPER, false);
    coolWing(g);
}
static void raiseWing(Game *g) {
    Enemy *e = g->enemy + VESPER;
    int n = unbound(&g->p);
    // Each new pair of wings teaches one attack before the returning ray.
    // Legend varies the last fan. The answering shot still comes on time.
    bool echo = g->opt.mode == 2 && n == 2 && e->attacks % 3 == 1;
    bool next = n == 2 && g->opt.mode == 2 ? e->attacks % 3 == 0 : !(e->attacks & 1);
    e->move = echo ? FAN_ATTACK : n && next ? n == 1 ? FAN_ATTACK : TIDE_ATTACK : RAY_ATTACK;
    e->attacks++;
    e->state = WARNING;
    e->wind = e->windLength = species[STAR_HERON].windup + (g->opt.mode == 0   ? 37
                                                            : g->opt.mode == 1 ? 0
                                                                               : -13);
    e->hitWave = 0;
    g->heron.aimed = g->heron.answered = false;
    g->sound = e->move == TIDE_ATTACK ? WEIGHT : e->move == FAN_ATTACK ? WHIRL : GLASS_CALL;
}

void advanceVesper(Game *g) {
    Enemy *e = g->enemy + VESPER;
    const Save *p = &g->p;
    g->fight.conflict = 90;
    e->memory = 1;
    if (e->flash)
        --e->flash;
    if (!g->heron.awake) {
        g->heron.awake = true;
        e->state = NOTICE;
        e->wait = 48;
    }
    if (e->wait) {
        --e->wait;
        return;
    }
    if (e->wave) {
        float r = meridianRadius(e);
        if (!e->hitWave && fabsf(dist(p->x - e->x, p->z - e->z) - r) < .64f) {
            e->hitWave = 1;
            hurt(g, VESPER, true);
        }
        if (!--e->wave || e->stun)
            coolWing(g);
        return;
    }
    if (!e->wind)
        raiseWing(g);
    int site = MOON_SOCKET + unbound(p);
    if (e->wind >= DRAW_RAY) {
        bool mirror = e->move == RAY_ATTACK && shadowOn(g, site);
        Point target = mirror ? g->shade.foot : (Point){p->x, p->z};
        e->aim = atan2f(target.x - e->x, target.z - e->z);
        if (e->wind == DRAW_RAY) {
            g->heron.aimed = true;
            g->sound = e->move == TIDE_ATTACK ? TONGS : CHIME;
        }
    }
    e->yaw += clamp(remainderf(e->aim - e->yaw, 2 * PI), -.102f, .102f);
    if (--e->wind)
        return;
    if (e->move == TIDE_ATTACK) {
        e->wave = FLOOD_TICKS;
        g->sound = BELL_DROP;
    } else
        fireRay(g);
}

void heronStep(Game *g) {
    Sunbird *v = &g->heron;
    if (unbound(&g->p) == FREE_WINGS && g->enemy[VESPER].flash)
        --g->enemy[VESPER].flash;
    if (v->loose)
        --v->loose;
    if (v->dazzle)
        --v->dazzle;
    if (v->ray)
        --v->ray;
    if (g->p.area == HOURWELL) {
        if (v->pulse)
            --v->pulse;
        receiveOrder(g);
    } else if (v->awake && unbound(&g->p) < FREE_WINGS && !seekingDawn(&g->p)) {
        resetVesper(g);
        g->fight.conflict = 0;
        g->fight.impactTime = 0;
        g->shade.set = false;
        note(g, "Safe. Open locks stay open.");
    }
}
