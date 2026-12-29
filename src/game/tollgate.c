#include "game.h"

// The bell pays the toll for a moving suit of armour. On the second
// trip they change sides and the driver listens for a second footfall.
void wakePatrol(Game *g) {
    int leg = cartsHome(g->p.lateCart);
    bool live = g->p.area == TOLL_CUT && (g->p.lateCart & AVIS_HERE) && leg < 2;
    g->patrol = (Patrol){0};
    for (int i = RAM_FOE; i <= BELL_FOE; ++i) {
        const Encounter *s = &encounters[i];
        g->enemy[i] = (Enemy){.x = leg == 1 ? -s->x : s->x, .z = s->z, .yaw = PI,
                              .hp = live ? s->hp : 0, .state = PATROL};
    }
}

float coverHere(int beat) {
    return beat == 0 ? 0 : beat == 1 ? -3.5f : 3.5f;
}
bool coverReady(const Game *g) {
    const Patrol *t = &g->patrol;
    return t->engaged && cartsHome(g->p.lateCart) == 2 && g->shield &&
           dist(g->p.x - coverHere(t->covered), g->p.z - SLATE_COVER_Z) <= SLATE_COVER_R;
}

static void stones(Game *g) {
    Patrol *t = &g->patrol;
    if (t->grace || --t->stones > 0)
        return;
    // Missing a beat costs time, never a passenger. The next light
    // waits where it fell. You can always go back for the shutters.
    float x = coverHere(t->covered);
    bool ready = coverReady(g);
    impact(g, x, SLATE_COVER_Z, .65f, ready ? 0x99f7da : 0xffb94a, 2);
    t->stones = STONE_BEAT + (g->opt.mode == 0 ? 30 : 0);
    g->sound = ready ? BELL : WOOD_HIGH;
    if (!ready) {
        note(g, "No harm done   /   Try the same shield");
        return;
    }
    if (++t->covered == HORN_BEATS) {
        passSlateCart(g, VIA_GUARD);
        return;
    }
    note(g, t->covered == 1 ? "One   /   West shield" : "Two   /   East shield");
    if (t->covered == 2)
        t->stones += 46;
}

static void breakNote(Game *g) {
    Patrol *t = &g->patrol;
    Enemy *bell = &g->enemy[BELL_FOE];
    t->ringing = false;
    t->wall = 0;
    bell->wind = 0;
    bell->wait = 154;
    bell->state = RECOVER;
    if (bell->hp > 0)
        staggered(g, BELL_FOE, 56);
    g->sound = WOOD_HIGH;
    impact(g, bell->x, bell->z, 1.3f, 0x94fff5, 2);
    note(g, "Broken note   /   Armour down");
}

void patrolTick(Game *g) {
    Patrol *t = &g->patrol;
    int leg = cartsHome(g->p.lateCart);
    // Wait for the traveller to stand clear of the road before
    // bringing up the second watch. They can stay and look around.
    if (t->wheels || t->regroup) {
        if (t->wheels && --t->wheels)
            return;
        if (leg == 1 && inDanger(&g->p)) {
            t->regroup = true;
        } else {
            wakePatrol(g);
        }
        return;
    }
    if (!(g->p.lateCart & AVIS_HERE) || leg >= NIGHT_CARTS)
        return;
    if (!inDanger(&g->p)) {
        if (t->engaged) {
            // Re-form without moving a visible enemy across the field.
            // Progress belongs to the carts already across the pass.
            *t = (Patrol){0};
            g->fight.conflict = g->fight.chosen = 0;
            g->fight.focus = -1;
            note(g, "Safe   /   Lamp or shelter shutters");
        }
        return;
    }
    g->fight.conflict = 175;
    if (!t->engaged) {
        t->engaged = true;
        t->grace = 39;
        t->stones = STONE_BEAT;
        g->sound = TONE_HIGH;
        note(g, leg == 2 ? "Avis   /   Hold L1 in the shield" :
                leg ? "Rufus   /   Two stamps before the rush" : "Dinah   /   Hit the ringing bell");
    }
    t->grace -= t->grace > 0;
    t->wall -= t->wall > 0;
    if (leg == 2) {
        stones(g);
        return;
    }
    Enemy *bell = &g->enemy[BELL_FOE];
    if (t->ringing && (!bell->wind || bell->stun))
        breakNote(g);
}

int slateBlow(Game *g, int n, int id, int amount) {
    Patrol *t = &g->patrol;
    if (!inDanger(&g->p)) {
        if (!g->notice)
            note(g, "Cross gold to guard the carts");
        return 0;
    }
    if (n == BELL_FOE) {
        if (t->ringing)
            breakNote(g);
        return amount;
    }
    if (t->wall && !t->cracked) {
        if (!g->notice)
            note(g, "Strike the bell or lure the ram into stone");
        impact(g, g->enemy[n].x, g->enemy[n].z, .9f, 0xffce57, 1);
        return 0;
    }
    if (t->cracked)
        return amount + (amount + 1) / 2;
    // Heavy steel dents the front plate. A quick weapon with good
    // position can strike the leather ties behind it instead.
    Enemy *e = &g->enemy[n];
    float x = g->p.x - e->x, z = g->p.z - e->z;
    if (heavyHit(g, id) || x * sinf(e->yaw) + z * cosf(e->yaw) <= .2f * dist(x, z))
        return amount;
    return (amount + 2) / 3;
}

void slateWon(Game *g, int n) {
    Patrol *t = &g->patrol;
    t->wall = 0;
    t->ringing = false;
    if (!hostile(g, RAM_FOE) && !hostile(g, BELL_FOE)) {
        passSlateCart(g, VIA_GUARD);
        return;
    }
    if (n == RAM_FOE) {
        Enemy *bell = &g->enemy[BELL_FOE];
        bell->wind = 0;
        bell->state = RECOVER;
        bell->wait = 30;
        note(g, "One loose bell");
    } else {
        note(g, "No toll   /   Watch the ram");
    }
}

// Unlike ordinary pursuit the ram cannot steer after the stamp. Test
// the same two stones as collision, one short step at a time. Never
// slide the ram round a post or let it cross the refuge line.
static void charge(Game *g, Enemy *e) {
    Patrol *t = &g->patrol;
    float x = e->x + SLATE_CHARGE * sinf(e->aim);
    float z = e->z + SLATE_CHARGE * cosf(e->aim);
    float radius = species[TOLL_RAM].radius;
    Enemy *bell = &g->enemy[BELL_FOE];
    bool post = dist(fabsf(x) - SLATE_POST_X, z - SLATE_POST_Z) <= SLATE_RADIUS + radius;
    if (post) {
        t->cracked = true;
        t->wall = 0;
        e->stun = 138;
        e->pulse = 17;
        g->sound = STEEL;
        note(g, "Plate cracked   /   Strike now");
        impact(g, e->x, e->z, 1, 0xffd268, 3);
    } else if (z < SLATE_LINE + radius || solid(TOLL_CUT, x, z, radius) ||
               (bell->hp > 0 && dist(bell->x - x, bell->z - z) < radius + species[TOLL_BELL].radius)) {
        e->pulse = 6;
    } else if (dist(x - g->p.x, z - g->p.z) <= radius + .49f && clear(TOLL_CUT, e->x, e->z, g->p.x, g->p.z)) {
        hurt(g, RAM_FOE, false);
    } else {
        e->x = x;
        e->z = z;
        e->walk = fmodf(e->walk + SLATE_CHARGE * 3.4f, 2 * PI);
        e->speed = SLATE_CHARGE / DT;
        if (--e->drive)
            return;
    }
    e->drive = 0;
    e->wait = post ? 18 : 74;
    e->state = RECOVER;
}

// The supporting bell sounds where you can see it. When left on its
// own it strikes a small circle, with a full separate warning.
static void ringToll(Game *g, Enemy *e, float d) {
    Patrol *t = &g->patrol;
    const Species *s = &species[TOLL_BELL];
    bool paired = hostile(g, RAM_FOE);
    e->yaw = atan2f(g->p.x - e->x, g->p.z - e->z);
    if (e->wind) {
        if (--e->wind)
            return;
        t->ringing = false;
        e->state = RECOVER;
        e->wait = paired ? 190 : s->rest;
        e->pulse = 14;
        g->sound = TONE_LOW;
        if (paired && !t->cracked) {
            t->wall = 163;
            note(g, "Toll paid   /   Lure the ram into stone");
        } else if (!paired && d < s->reach && clear(TOLL_CUT, e->x, e->z, g->p.x, g->p.z))
            hurt(g, BELL_FOE, true);
        return;
    }
    if (e->wait)
        return;
    if (seeWindup(g, e) && (paired || d < s->reach) &&
        clear(TOLL_CUT, e->x, e->z, g->p.x, g->p.z)) {
        e->windLength = e->wind = s->windup + (g->opt.mode == 0 ? 24 : 0);
        e->state = WARNING;
        ++e->attacks;
        t->ringing = paired;
        e->move = paired;
        g->sound = TONE_HIGH;
        return;
    }
    enemyStep(g, BELL_FOE, (Point){g->p.x, g->p.z}, s->speed, paired ? 3.1f : 1.25f);
}

void advancePatrol(Game *g, int n) {
    Patrol *t = &g->patrol;
    Enemy *e = &g->enemy[n];
    const Encounter *spawn = &encounters[n];
    const Species *s = &species[spawn->kind];
    bool again = cartsHome(g->p.lateCart) == 1;
    e->speed = 0;
    e->flash -= e->flash > 0;
    e->steady -= e->steady > 0;
    e->pulse -= e->pulse > 0;
    if (!t->engaged || !inDanger(&g->p)) {
        e->wind = e->memory = e->wait = e->drive = e->chill = e->stun = 0;
        e->state = PATROL;
        enemyStep(g, n, (Point){again ? -spawn->x : spawn->x, spawn->z}, s->speed, .17f);
        if (!e->speed)
            e->yaw += clamp(remainderf(PI - e->yaw, 2 * PI), -.08f, .08f);
        return;
    }
    if (e->stun) {
        e->wind = e->drive = 0;
        e->state = RECOVER;
        if (!--e->stun && n == RAM_FOE)
            t->cracked = false;
        return;
    }
    if (t->grace || (e->chill && (--e->chill & 1)))
        return;
    float x = g->p.x - e->x, z = g->p.z - e->z, distance = dist(x, z);
    e->memory = 150;
    e->wait -= e->wait > 0;
    if (n == BELL_FOE) {
        ringToll(g, e, distance);
    } else if (e->drive) {
        charge(g, e);
    } else if (e->wind) {
        if (again && e->wind > SLATE_WIND) {
            // The second set of horns swings around once. The path
            // stays locked from the second stamp until the charge.
            e->yaw = e->aim = atan2f(x, z);
            if (e->wind == SLATE_WIND + 1)
                g->sound = WOOD_HIGH;
        }
        if (!--e->wind) {
            g->sound = WHIRL;
            e->drive = CHARGE_TICKS;
            e->state = CHASE;
        }
    } else if (!e->wait) {
        if (distance < s->reach && seeWindup(g, e)) {
            e->windLength = e->wind = SLATE_WIND + (again ? 54 : 0) + (g->opt.mode == 0 ? 24 : 0);
            e->state = WARNING;
            e->yaw = e->aim = atan2f(x, z);
            ++e->attacks;
            g->sound = WOOD_HIGH;
        } else {
            e->state = CHASE;
            enemyStep(g, n, (Point){g->p.x, g->p.z}, s->speed, 1.5f);
        }
    }
    e->z = fmaxf(e->z, SLATE_LINE + s->radius);
}
