#include "game.h"

// Both swings start with the same ten ticks over the right shoulder.
// Once a press has ended it can't be extended by tapping again.
void liftMaul(Game *g, Cmd c) {
    Sequence *a = &g->fight.action;
    int age = forms[a->form].duration - g->attack + 1;
    if (!a->released && !(c.held & X)) {
        a->released = true;
        a->clearNote = a->form == GREAT_TOLL && age >= NOTE_OPEN && age <= NOTE_CLOSE;
        if (a->clearNote)
            g->sound = CHIME;
    }
    if (age != RAISE_MAUL || a->released || g->y || a->form != SWING_BELL)
        return;
    if (g->energy < TOLL_COST) {
        if (!g->notice)
            note(g, "Great Toll needs 24 stamina");
        return;
    }
    g->energy -= TOLL_COST;
    a->form = GREAT_TOLL;
    g->attack = forms[GREAT_TOLL].duration - age + 1;
    g->cool = forms[GREAT_TOLL].duration + 7 - age;
}

float swingAngle(float age) {
    const Technique *s = forms + SWING_BELL;
    return (1 - 2 * (age - s->contact) / (s->through - s->contact)) * 1.21f;
}

float tollRadius(int age, bool clearNote) {
    const Technique *t = forms + GREAT_TOLL;
    float u = clamp((float)(age - t->contact) / (t->through - t->contact), 0, 1);
    return .41f + (clearNote ? 2.17f : 1.57f) * u * (1.42f - .42f * u);
}

// Pin the wave to the striking face, independent of subsequent movement.
// Stop its origin at the first wall. The two sight lines also guard against
// catching an enemy across a thin corner beside the impact.
void toll(Game *g, int age) {
    Sequence *a = &g->fight.action;
    const Technique *t = forms + GREAT_TOLL;
    Save *p = &g->p;
    if (age == t->contact) {
        a->bell = (Point){p->x, p->z};
        float dx = .174f * sinf(g->face), dz = .174f * cosf(g->face);
        for (int k = 0; k < 9; k++) {
            float x = a->bell.x + dx, z = a->bell.z + dz;
            if (solid(p->area, x, z, .086f))
                break;
            a->bell = (Point){x, z};
        }
        impact(g, a->bell.x, a->bell.z, .14f, a->clearNote ? 0x94ffec : 0xffcf47, 3);
    }
    Point hit = a->bell;
    float radius = tollRadius(age, a->clearNote);
    int amount = damage(g, MAUL) + t->bonus + (a->clearNote ? NOTE_BONUS : 0);
    for (int i = 0; i < ENCOUNTERS; i++) {
        if ((a->struck & (1u << i)) || !hostile(g, i))
            continue;
        Enemy *e = g->enemy + i;
        float d = dist(e->x - hit.x, e->z - hit.z);
        if (fabsf(d - radius) > .52f || !clear(p->area, hit.x, hit.z, e->x, e->z) ||
            !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        a->struck |= 1u << i;
        strike(g, i, MAUL, amount);
        if (i != CAPTAIN && i != ROOK && i != VESPER && encounters[i].kind != WARDEN && e->hp > 0) {
            e->stun = (int)fmaxf(e->stun, a->clearNote ? 42 : 25);
            e->state = RECOVER;
            e->wind = 0;
        }
    }
    if (age == t->contact && g->sound != CHIME)
        g->sound = a->clearNote ? TRUE_NOTE : BELL_DROP;
}
