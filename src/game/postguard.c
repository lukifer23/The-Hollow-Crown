#include "game.h"

// A light catches the hare on that side of the road. The other can
// spring. On the next turn the hares have traded sides AND the lead.
// The lamp is the reference even if the camera or the traveler moves.
static int partner(int n) {
    return n == SWIFT_FOE ? SURE_FOE : SWIFT_FOE;
}
static int sideOf(const HareWatch *t, int n) {
    return ((n == SWIFT_FOE) != t->reversed) ? -1 : 1;
}

void windHares(Game *g) {
    unsigned k = g->p.turn;
    bool set = g->p.area == HARES_TURN && (k & WOUND_HARES) && !(k & STOPPED_HARES);
    g->hares = (HareWatch){.left = HARE_FIRST, .runner = SWIFT_FOE};
    for (int n = SWIFT_FOE; n <= SURE_FOE; n++) {
        const Encounter *s = encounters + n;
        g->enemy[n] = (Enemy){.x = s->x, .z = s->z, .hp = set ? s->hp : 0, .yaw = PI, .state = PATROL, .move = n == SWIFT_FOE};
    }
}

int lightHeld(const Game *g) {
    if (!g->shield || !inDanger(&g->p))
        return 0;
    const HareWatch *t = &g->hares;
    for (int n = SWIFT_FOE; n <= SURE_FOE; ++n) {
        if (!hostile(g, n) || !hostile(g, partner(n)))
            return 0;
        float x = sideOf(t, n) * LANTERN_X;
        if (dist(g->p.x - x, g->p.z - LANTERN_Z) <= LANTERN_R)
            return n;
    }
    return 0;
}

bool hareVulnerable(const Game *g, int n) {
    const HareWatch *t = &g->hares;
    return t->engaged && t->runner == n && t->phase == HARE_PAUSE &&
           (t->anchor || !hostile(g, partner(n)));
}

int postHareBlow(Game *g, int n, int amount) {
    if (!inDanger(&g->p))
        return 0;
    const Enemy *e = &g->enemy[n];
    if (hareVulnerable(g, n)) {
        // A blow winds the shared spring. The pair turns at once,
        // before the next sword swing, even for a first-time visitor.
        // Carry the whole impact through, including a perfect guard.
        if (hostile(g, partner(n))) {
            g->hares.phase = HARE_CROSS;
            g->hares.left = HARE_SWAP;
            g->hares.anchor = g->hares.hold = 0;
            g->enemy[partner(n)].pulse = 16;
            note(g, "They swap   /   Hold a light again");
        }
        return e->stun ? amount + (amount + 1) / 2 : amount;
    }
    if (!g->notice)
        note(g, g->hares.anchor == n ? "Held by the light   /   Hit the other" :
                !g->hares.anchor && hostile(g, partner(n)) ? "Stand on a light and hold L1" :
                                                             "Counter after the spring");
    impact(g, e->x, e->z, .89f, 0xffcf51, 1);
    return 0;
}

void postHareWon(Game *g) {
    HareWatch *t = &g->hares;
    if (hostile(g, SWIFT_FOE) || hostile(g, SURE_FOE)) {
        t->runner = hostile(g, SWIFT_FOE) ? SWIFT_FOE : SURE_FOE;
        t->phase = HARE_WAIT;
        t->left = 54;
        t->anchor = t->hold = 0;
        note(g, "One left   /   Counter after the spring");
        return;
    }
    if (g->p.turn & STOPPED_HARES)
        return;
    g->p.turn |= STOPPED_HARES;
    g->save = 1;
    *t = (HareWatch){0};
    g->fight.conflict = g->fight.chosen = 0;
    int xp = g->p.xp;
    gainExperience(&g->p, 30);
    snprintf(g->later, sizeof g->later, "Both hares quiet   /   +%d XP   /   %s", g->p.xp - xp,
             turnSigned(g->p.turn) ? "Back to the road" : turnChapter(&g->p)->task.goal);
    note(g, g->later);
    g->sound = CHIME;
}

// The two routes bend apart. One returns along the nearer row of
// stones while its partner takes the high arc at the foot of the hills.
static void lope(Game *g, int n, float x, float z, float pace) {
    Enemy *e = &g->enemy[n];
    float rx = x - e->x, rz = z - e->z;
    float d = dist(rx, rz);
    if (d < .035f)
        return;
    float step = fminf(pace * DT, d);
    float u = e->x + rx * (step / d), v = e->z + rz * (step / d);
    // If the traveler is already on the path, go round them.
    float dx = u - g->p.x, dz = v - g->p.z;
    if (dist(dx, dz) < .92f && dx * rx + dz * rz < 0) {
        float side = dx * rz - dz * rx < 0 ? -1 : 1;
        u = e->x + side * rz * (step / d);
        v = e->z - side * rx * (step / d);
    }
    e->yaw = atan2f(u - e->x, v - e->z);
    e->x = clamp(u, -16, 16);
    e->z = clamp(v, HARE_LINE + .62f, 15.5f);
    e->walk = fmodf(e->walk + step * 2.83f, 2 * PI);
    e->speed = step / DT;
}

static void crossRoad(Game *g) {
    HareWatch *t = &g->hares;
    float fraction = 1.f - (float)t->left / HARE_SWAP;
    for (int n = SWIFT_FOE; n <= SURE_FOE; ++n) {
        if (!hostile(g, n))
            continue;
        int side = sideOf(t, n);
        float z = POST_HILL + (n == SWIFT_FOE ? 1.9f : -1.9f) * sinf(fraction * PI);
        float x = LANTERN_X * side * cosf(fraction * PI);
        lope(g, n, x, z, 10);
    }
    if (--t->left)
        return;
    t->reversed = !t->reversed;
    if (hostile(g, partner(t->runner)))
        t->runner = partner(t->runner);
    t->phase = HARE_WAIT;
    t->left = 130;
}

static void postCharge(Game *g, int n) {
    Enemy *e = &g->enemy[n];
    HareWatch *t = &g->hares;
    if (e->wind) {
        if (!--e->wind) {
            e->state = CHASE;
            t->phase = HARE_DASH;
            g->sound = WHIRL;
            e->drive = 46;
        }
        return;
    }
    float step = n == SWIFT_FOE ? .34f : .293f;
    float x = e->x + step * sinf(e->aim), z = e->z + step * cosf(e->aim);
    if (e->drive > 0 && z >= HARE_LINE + .55f && z <= 15.5f && fabsf(x) <= 16 &&
        dist(e->x - e->last.x, e->z - e->last.z) > .34f) {
        if (dist(x - g->p.x, z - g->p.z) <= 1.05f)
            hurt(g, n, false);
        else {
            e->x = x;
            e->z = z;
            e->walk = fmodf(e->walk + step * 3.1f, 2 * PI);
            e->speed = step / DT;
            if (--e->drive)
                return;
        }
    }
    e->drive = e->wind = 0;
    e->state = RECOVER;
    t->phase = HARE_PAUSE;
    t->left = HARE_BREATH + (g->fight.glow ? 58 : 0);
    if (hareVulnerable(g, n)) {
        note(g, n == SWIFT_FOE ? "Counter Swift now" : "Counter Sure now");
        g->sound = TONE_HIGH;
    }
}

static void windSpring(Game *g) {
    HareWatch *t = &g->hares;
    int n = t->runner;
    Enemy *e = &g->enemy[n];
    const Species *s = &species[BRASS_HARE];
    float x = g->p.x - e->x, z = g->p.z - e->z;
    e->yaw = atan2f(x, z);
    if (dist(x, z) > s->reach || !seeWindup(g, e)) {
        // No surprise launch from outside the camera. Approach visibly
        // and let a traveler who turned away find the runner again.
        float aimX = g->p.x + 4.f * sinf(g->p.yaw), aimZ = g->p.z + 4.f * cosf(g->p.yaw);
        lope(g, n, clamp(aimX, -14, 14), clamp(aimZ, HARE_LINE + 2, 14), s->speed);
        return;
    }
    t->phase = HARE_AIM;
    e->state = WARNING;
    e->windLength = e->wind = s->windup + (n == SURE_FOE ? 27 : 0) + (g->opt.mode ? 0 : 24);
    ++e->attacks;
    e->last = (Point){g->p.x, g->p.z};
    e->aim = e->yaw;
    g->sound = WOOD_HIGH;
}

// Stepping back across gold cancels the attack at once. Let the
// runners walk home from wherever the player last saw them. Keep
// their current sides until the next survey so they never trade
// lights behind the player's back.
static void returnToLights(Game *g) {
    HareWatch *t = &g->hares;
    bool reset = t->engaged;
    if (reset) {
        g->fight.chosen = g->fight.conflict = 0;
        g->fight.focus = -1;
        *t = (HareWatch){.left = HARE_FIRST, .runner = SWIFT_FOE, .reversed = t->reversed};
        note(g, "Safe   /   Hares reset   /   Map kept");
    }
    for (int n = SWIFT_FOE; n <= SURE_FOE; ++n) {
        Enemy *e = g->enemy + n;
        float x = LANTERN_X * sideOf(t, n);
        if (reset)
            *e = (Enemy){.x = e->hp > 0 ? e->x : x, .z = e->hp > 0 ? e->z : POST_HILL,
                         .hp = encounters[n].hp, .yaw = PI, .state = PATROL, .move = n == SWIFT_FOE};
        if (e->x == x && e->z == POST_HILL)
            continue;
        if (dist(e->x - x, e->z - POST_HILL) < .14f) {
            e->x = x;
            e->z = POST_HILL;
            e->yaw = PI;
            e->speed = 0;
        } else
            lope(g, n, x, POST_HILL, 8.4f);
    }
}

void haresTick(Game *g) {
    HareWatch *t = &g->hares;
    if (!hostile(g, SWIFT_FOE) && !hostile(g, SURE_FOE))
        return;
    if (!inDanger(&g->p)) {
        returnToLights(g);
        return;
    }
    g->fight.conflict = 175;
    if (!t->engaged) {
        t->engaged = true;
        note(g, "Stand on a light   /   Hold L1");
    }
    for (int n = SWIFT_FOE; n <= SURE_FOE; ++n) {
        Enemy *e = &g->enemy[n];
        e->flash -= e->flash > 0;
        e->pulse -= e->pulse > 0;
        e->stun -= e->stun > 0;
        e->chill -= e->chill > 0;
        e->speed = 0;
    }
    Enemy *e = &g->enemy[t->runner];
    if (t->phase == HARE_PAUSE) {
        if (--t->left > 0 || e->stun)
            return;
        t->anchor = t->hold = 0;
        t->phase = HARE_CROSS;
        t->left = HARE_SWAP;
        note(g, hostile(g, partner(t->runner)) ? "They swap   /   Hold a light again" : "Watch for the next spring");
        g->sound = TONE_LOW;
        return;
    }
    if (t->phase == HARE_CROSS) {
        crossRoad(g);
        return;
    }
    if (e->chill & 1)
        return;
    if (t->phase == HARE_AIM || t->phase == HARE_DASH) {
        postCharge(g, t->runner);
        return;
    }
    // Both lights work. Guarding for a fifth of a second is enough.
    if (!t->anchor) {
        int id = lightHeld(g);
        if (id) {
            if (++t->hold == HARE_HOLD) {
                t->runner = partner(id);
                t->anchor = id;
                t->left = 18;
                g->sound = TONE_TOP;
                note(g, id == SWIFT_FOE ? "Swift held   /   Watch Sure" : "Sure held   /   Watch Swift");
            }
        } else
            t->hold = 0;
    }
    if (t->left > 0)
        --t->left;
    else
        windSpring(g);
}
