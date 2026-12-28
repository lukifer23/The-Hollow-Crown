#include "game.h"
#include "roster.h"

bool drawing(const Game *g) {
    return g->attack && g->fight.action.form == SUNSTRING &&
           forms[SUNSTRING].duration - g->attack < forms[SUNSTRING].contact;
}

// Fold the charged bow safely on dodge, pause, journal or interaction.
// Keep the visual follow-through independent of the actual hit window.
void lowerBow(Game *g) {
    if (!drawing(g))
        return;
    Handling *h = &g->fight.hand;
    h->form = SUNSTRING;
    h->age = forms[SUNSTRING].duration - g->attack;
    h->recovery = FOLLOW_THROUGH;
    g->attack = 0;
    g->cool = 6;
    g->fight.lowerTrigger = true;
    g->fight.action = (Sequence){0};
}

float arrowReach(const Game *g) {
    const Save *p = &g->p;
    int limb = bowLimb(p), tension = g->fight.action.tension;
    float reach = weapon(BOW)->reach + stringExtra(limb) * tension / (float)STRING_POWER;
    // From its own sun the vane draws a blue arrow the last few steps.
    // Only the part of a true shot up to the bird, never past it. Manual
    // aim and the sight use this very same line. Cover still stops flight.
    const Signal *s = limb == WILLOW_BOW && tension == STRING_POWER ? onDisk(p) : NULL;
    if (s) {
        float x = s->vane.x - p->x, z = s->vane.z - p->z;
        float dx = sinf(g->face), dz = cosf(g->face);
        float along = x * dx + z * dz;
        if (along > reach && fabsf(x * dz - z * dx) < VANE_RADIUS &&
            missileLine(p->area, p->x, p->z, s->vane.x, s->vane.z))
            return along;
    }
    return reach;
}

// The accurate shot favours the direction of the camera. Do not snap
// sideways to a much closer creature while tracking a more distant one.
int bowTarget(const Game *g) {
    if (!g->opt.assist)
        return -1;
    const Save *p = &g->p;
    float x = sinf(p->yaw), z = cosf(p->yaw), best = 1;
    float limit = weapon(BOW)->reach + stringExtra(bowLimb(p));
    int id = -1;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int i = *local.at;
        if (!hostile(g, i))
            continue;
        const Enemy *e = &g->enemy[i];
        float dx = e->x - p->x, dz = e->z - p->z, d = dist(dx, dz);
        if (d > limit || d < .001f)
            continue;
        float off = (dx * z - dz * x) / d, along = (dx * x + dz * z) / d;
        float score = fabsf(off) + .002f * d;
        if (along >= .93f && score < best && missileLine(p->area, p->x, p->z, e->x, e->z)) {
            best = score;
            id = i;
        }
    }
    return id;
}

// Releasing early still nocks the arrow and completes the shot. The
// final pose can be held indefinitely. No repeated trigger is required.
bool drawBow(Game *g, Cmd c) {
    Sequence *a = &g->fight.action;
    const Technique *m = &forms[SUNSTRING];
    int age = m->duration - g->attack;
    if (!(c.held & SHOT))
        a->released = true;
    if (!a->released && age == TAUT)
        return true;
    if (age >= NOCKED && a->released) {
        g->attack = m->duration - TAUT;
        g->cool = m->duration - TAUT + (improved(&g->p, BOW) ? 1 : 6);
    } else if (age >= NOCKED) {
        // The pose always runs from slack through TAUT. The limbs set
        // how many real ticks those poses take. Contact follows release.
        int ticks = pullTime(bowLimb(&g->p));
        if (a->pullTicks < ticks)
            a->pullTicks++;
        a->tension = a->pullTicks * STRING_POWER / ticks;
        g->attack = m->duration - NOCKED - a->tension + 1;
        if (a->tension == STRING_POWER)
            g->sound = CHIME;
    }
    return false;
}
