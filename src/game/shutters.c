#include "game.h"

// Sector zero is at the top. The image on disk is independent of
// presentation timing. Only the interpolation between two stops is transient.
int ringPosition(const Save *p, int ring) {
    return (p->lark >> (3 + ring * 3)) & 7;
}
int firstRay(int ring) {
    int slot = raySource;
    for (int k = 0; k < ring; ++k)
        slot = (slot + shutters[k].bend + PANES) % PANES;
    return slot;
}
int litRings(const Save *p) {
    for (int k = 0; k < SHUTTERS; ++k)
        if (ringPosition(p, k) != firstRay(k))
            return k;
    return SHUTTERS;
}
int nextTurn(const Save *p, int ring) {
    int d = (firstRay(ring) - ringPosition(p, ring) + PANES) % PANES;
    return d > PANES / 2 ? -1 : d > 0;
}

void roseInput(Game *g, Cmd c) {
    SchoolView *s = &g->school;
    Save *p = &g->p;
    if (g->page != ROSE_WINDOW || p->area != SCHOOLROOM || (p->lark & BOTH_TRACES) != BOTH_TRACES)
        return;
    for (int i = 0; i < SHUTTERS; i++)
        s->tween[i] -= clamp(s->tween[i], -.129f, .129f);
    if (s->wrong)
        --s->wrong;
    if (s->glow)
        --s->glow;
    unsigned hit = c.hit;
    if (hit & (B | START) || ((p->lark & EIGHTH_LIGHT) && (hit & A))) {
        if (s->changed)
            g->save = 1;
        g->page = PLAY;
        g->sound = RUSTLE;
        return;
    }
    if (!hit || (p->lark & EIGHTH_LIGHT))
        return;
    int complete = litRings(p);
    if (hit & Y) {
        s->help = !s->help;
        if (s->help && complete < SHUTTERS)
            s->ring = complete;
        g->sound = UI;
    } else if (hit & (UP | DOWN)) {
        s->ring = (s->ring + SHUTTERS + ((hit & DOWN) ? 1 : -1)) % SHUTTERS;
        g->sound = UI;
    } else if (hit & (LEFT | RIGHT)) {
        int k = s->ring, delta = hit & RIGHT ? 1 : -1;
        int pos = (ringPosition(p, k) + delta + PANES) % PANES;
        int shift = 3 + k * 3;
        p->lark = (p->lark & ~(7 << shift)) | (pos << shift);
        s->changed = true;
        s->tween[k] = clamp(s->tween[k] - delta, -1.25f, 1.25f);
        s->wrong = 0;
        int now = litRings(p);
        g->sound = now > complete ? THREAD_ONE + k : RUSTLE;
        // Checkpoint a partial solution on exit. One turn need not
        // force a synchronous storage commit.
    } else if (hit & A) {
        if (complete < SHUTTERS) {
            s->wrong = 96;
            s->ring = complete;
            g->sound = TONE_LOW;
        } else {
            p->lark |= EIGHTH_LIGHT;
            gainExperience(p, 30);
            train(g, EXPLORING, 4);
            s->changed = false;
            s->glow = 150;
            g->sound = BELL;
            g->save = 1;
        }
    }
}
