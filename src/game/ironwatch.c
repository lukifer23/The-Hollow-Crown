#include "game.h"

// A watch has one brass whistle. It passes shield -> sower -> hook.
// A missing partner costs one beat, never an unbounded wait for a path.
// Enemy owns health, footing, the exact tell, interruption and recovery.
enum { APPROACH = 132 };
static int passFrom(int n) {
    return n == HOOK_FOE ? WATTLE_FOE : n + 1;
}

void wakeWatch(Game *g) {
    bool awake = g->p.area == TOOTH_GAP && !(g->p.drove & (DROVE_SILENT | DROVE_PIN | DROVE_OPEN));
    g->reedWatch = (Watch){.next = SOWER_FOE, .previous = -1};
    for (int i = WATTLE_FOE; i < WATCH_END; i++) {
        const Encounter *start = encounters + i;
        g->enemy[i] = (Enemy){.x = start->x, .z = start->z, .yaw = PI,
                             .hp = awake ? start->hp : 0, .state = PATROL};
    }
}

bool watchShield(const Game *g) {
    const Enemy *e = g->enemy + WATTLE_FOE;
    return hostile(g, WATTLE_FOE) && !e->stun && !e->wind && !e->wait && !e->chill &&
           e->state != RECOVER;
}
// A physical screen. A side shot must actually pass the end of the hurdle.
// When the defender follows a feint it leaves the shooter exposed.
bool screened(const Game *g, int n) {
    if (!watchShield(g) || (n != SOWER_FOE && n != WATTLE_FOE))
        return false;
    const Enemy *e = g->enemy + WATTLE_FOE;
    float dx = g->p.x - e->x, dz = g->p.z - e->z;
    if (dx * sinf(e->yaw) + dz * cosf(e->yaw) <= .45f * dist(dx, dz))
        return false;
    if (n == WATTLE_FOE)
        return true;
    const Enemy *s = g->enemy + SOWER_FOE;
    float x = s->x - e->x, z = s->z - e->z;
    return x * dx + z * dz < 0 && x * x + z * z < 22 &&
           fabsf(x * dz - z * dx) < 1.38f * dist(x - dx, z - dz) &&
           clear(TOOTH_GAP, e->x, e->z, s->x, s->z);
}
static void dropSignal(Game *g, int n, int pause) {
    Watch *w = &g->reedWatch;
    if (w->next != n)
        return;
    w->calling = false;
    w->offer = 0;
    w->previous = n;
    w->next = passFrom(n);
    w->breath = pause;
    if (n == HOOK_FOE)
        w->turn = !w->turn;
}
int watchBlow(Game *g, int n, int id, int amount) {
    if (!inDanger(&g->p)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (screened(g, n)) {
        if (!heavyHit(g, id)) {
            if (!g->notice)
                note(g, n == WATTLE_FOE ? "Wait for the swing or go round" : "Wattle blocks it   /   Move sideways");
            impact(g, g->enemy[WATTLE_FOE].x, g->enemy[WATTLE_FOE].z, 1.1f, 0xffc975, 2);
            return n == WATTLE_FOE ? (amount + 5) / 6 : 0;
        }
        staggered(g, WATTLE_FOE, 68);
        note(g, "Hurdle down!   /   Clear shot");
    }
    // Hit the receiver while the whistle is in the air. A normal hit
    // works here, even with the sword from the first village.
    Watch *w = &g->reedWatch;
    if (n == w->next && !w->calling && w->alerted && w->breath && w->breath <= PASS_TICKS) {
        staggered(g, n, PASS_REST);
        dropSignal(g, n, PASS_REST);
        note(g, "Missed the catch!   /   Free swing");
    }
    return amount;
}
void watchWon(Game *g, int n) {
    dropSignal(g, n, PASS_REST);
    for (int i = WATTLE_FOE; i < WATCH_END; i++)
        if (hostile(g, i))
            return;
    g->p.drove |= DROVE_SILENT;
    g->save = 1;
    g->sound = CHIME;
    note(g, "All quiet   /   Swing the striped gate");
}

void watchTick(Game *g) {
    Watch *w = &g->reedWatch;
    // The first walk runs from one to zero in remaining ticks.
    // A later call sends the same flock back, then out again.
    if (w->sheep)
        w->sheep += w->sheep > 0 ? -1 : 1;
    if (g->p.drove & (DROVE_SILENT | DROVE_PIN | DROVE_OPEN))
        return;
    if (!inDanger(&g->p)) {
        w->alerted = false;
        g->fight.conflict = 0;
        w->previous = -1;
        w->calling = false;
        w->offer = w->breath = 0;
        return;
    }
    // The watch owns the combat banner from the warning onwards,
    // including a perfect defense before the first damaging hit.
    g->fight.conflict = 175;
    if (!w->alerted) {
        w->alerted = true;
        w->next = hostile(g, SOWER_FOE) ? SOWER_FOE : WATTLE_FOE;
        w->breath = PASS_REST;
        g->sound = TONE_HIGH;
        note(g, "One whistle   /   Watch who has it");
    }
    if (w->calling) {
        // Includes external interrupts (Glow, roots, a shatter or parry).
        if (!g->enemy[w->next].wind || g->enemy[w->next].stun)
            dropSignal(g, w->next, PASS_REST);
        return;
    }
    if (!hostile(g, w->next)) {
        for (int i = WATTLE_FOE; i < WATCH_END && !hostile(g, w->next); i++)
            w->next = passFrom(w->next);
    }
    if (w->breath) {
        if (--w->breath == PASS_TICKS)
            g->sound = WOOD_HIGH;
    } else if (++w->offer >= APPROACH)
        dropSignal(g, w->next, PASS_TICKS + 1);
}
static bool visibleTurn(const Game *g, const Enemy *e) {
    // Only start where the traveler can see the full warning. Use the
    // ordinary ground view. No geometry submission or render-time state.
    float x = e->x - g->p.x, z = e->z - g->p.z;
    float s = sinf(g->p.yaw), c = cosf(g->p.yaw);
    float depth = x * s + z * c + fminf(4, g->view.arm);
    return depth > 1.3f && fabsf(x * c - z * s) < .62f * depth;
}

static Point watchPost(const Game *g, int n, float d) {
    const Enemy *e = g->enemy + n;
    const Watch *w = &g->reedWatch;
    Point p = {g->p.x, g->p.z};
    if (n == WATTLE_FOE && hostile(g, SOWER_FOE) && w->next != n) {
        const Enemy *s = g->enemy + SOWER_FOE;
        float x = p.x - s->x, z = p.z - s->z;
        float t = fminf(.65f, 2.32f / fmaxf(.1f, dist(x, z)));
        return (Point){s->x + x * t, s->z + z * t};
    }
    if (n == SOWER_FOE) {
        // Set up across from the last shot, and yield space up close.
        // Taking cover makes the shooter come to the edge of the stone.
        if (!clear(TOOTH_GAP, e->x, e->z, p.x, p.z))
            return (Point){0, p.z + 2};
        float side = e->attacks & 1 ? -1 : 1;
        if (d < 6 || e->wait)
            return (Point){p.x + 4 * side, p.z + (p.z > 9 ? -6 : 6)};
        if (d < 13 && visibleTurn(g, e))
            return (Point){e->x, e->z};
    }
    if (n == HOOK_FOE && (w->next != n || w->breath || d > 5)) {
        float side = w->turn ? -1 : 1;
        p.x += side * fminf(4.15f, d * .46f);
        p.z += w->next == n ? .9f : 1.8f;
    }
    return p;
}
void advanceWatch(Game *g, int n) {
    Watch *w = &g->reedWatch;
    Enemy *e = g->enemy + n;
    const Encounter *spawn = encounters + n;
    const Species *s = species + spawn->kind;
    e->speed = 0;
    e->flash -= e->flash > 0;
    e->steady -= e->steady > 0;
    e->pulse -= e->pulse > 0;
    if (!inDanger(&g->p)) {
        e->wind = e->memory = e->wait = e->pulse = e->chill = e->stun = 0;
        e->state = PATROL;
        enemyStep(g, n, (Point){spawn->x, spawn->z}, s->speed, .15f);
        if (!e->speed)
            e->yaw += clamp(remainderf(PI - e->yaw, 2 * PI), -.09f, .09f);
        return;
    }
    if (e->stun) {
        e->wind = 0;
        --e->stun;
        return;
    }
    if (e->chill && (--e->chill & 1))
        return;
    e->memory = 120;
    float x = g->p.x - e->x, z = g->p.z - e->z, d = dist(x, z);
    if (e->wind) {
        if (!--e->wind) {
            float along = x * sinf(e->aim) + z * cosf(e->aim);
            bool lined = n == SOWER_FOE ? along > 0 && fabsf(x * cosf(e->aim) - z * sinf(e->aim)) < LANE_HALF_WIDTH
                                       : along > d * (n == HOOK_FOE ? .48f : .18f);
            e->wait = s->rest;
            e->state = RECOVER;
            e->pulse = 12;
            g->sound = WHIRL;
            if (lined && d < s->reach + WATCH_MARGIN && clear(TOOTH_GAP, e->x, e->z, g->p.x, g->p.z))
                hurt(g, n, false);
            dropSignal(g, n, e->stun ? PASS_REST : PASS_TICKS + 1);
        }
        return;
    }
    e->wait -= e->wait > 0;
    e->state = e->wait ? RECOVER : CHASE;
    float facing = atan2f(x, z);
    if (w->next == n && !w->breath && !w->calling && !e->wait && d < s->reach && visibleTurn(g, e) &&
        clear(TOOTH_GAP, e->x, e->z, g->p.x, g->p.z)) {
        w->calling = true;
        e->windLength = e->wind = s->windup + (g->opt.mode == 0 ? 22 : 0);
        e->state = WARNING;
        e->yaw = e->aim = facing;
        ++e->attacks;
        g->sound = TONE_HIGH;
        return;
    }
    float yaw = e->yaw;
    if (!e->stagger && (!e->wait || n == SOWER_FOE)) {
        Point post = watchPost(g, n, d);
        post.x = clamp(post.x, -12, 12);
        post.z = clamp(post.z, DROVE_LINE + .93f, 15);
        enemyStep(g, n, post, s->speed, .34f);
        e->z = fmaxf(e->z, DROVE_LINE + s->radius);
    }
    e->yaw = yaw + clamp(remainderf(facing - yaw, 2 * PI), -.074f, .074f);
}
