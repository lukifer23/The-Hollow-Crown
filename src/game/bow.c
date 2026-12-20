#include "game.h"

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
    return weapon(BOW)->reach + STRING_EXTRA * g->fight.action.tension / (float)STRING_POWER;
}

// The accurate shot favours the direction of the camera. Do not snap
// sideways to a much closer creature while tracking a more distant one.
int bowTarget(const Game *g) {
    if (!g->opt.assist)
        return -1;
    const Save *p = &g->p;
    float x = sinf(p->yaw), z = cosf(p->yaw), best = 1;
    float limit = weapon(BOW)->reach + STRING_EXTRA;
    int id = -1;
    for (int i = 0; i < ENCOUNTERS; i++) {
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
    } else if (age >= NOCKED && ++a->tension == STRING_POWER)
        g->sound = CHIME;
    return false;
}
