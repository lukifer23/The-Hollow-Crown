#include "game.h"

const Phrase phrases[VERSES] = {
    {3, {DOWN, LEFT, UP}},
    {4, {RIGHT, UP, LEFT, DOWN}},
    {6, {DOWN, LEFT, UP, RIGHT, LEFT, DOWN}},
};
static int noteIndex(unsigned button) {
    return button == DOWN ? 0 : button == LEFT ? 1 : button == RIGHT ? 2 : 3;
}
enum { PRELUDE = 14, BETWEEN_NOTES = 32 };

// The calendar never advances while listening. The shell and Pip's
// pipes share the same intervals, but only the pipes score a performance.
int shellSongAge(const Game *g, int *key) {
    if (g->page != TALK || g->dialog != NEST || !following(&g->p, BELLWING))
        return -1;
    int age = g->speaking - PRELUDE;
    const Phrase *phrase = phrases + (g->p.melody == VERSES ? VERSES - 1 : 0);
    if (age < 0 || age >= phrase->count * BETWEEN_NOTES)
        return -1;
    *key = noteIndex(phrase->keys[age / BETWEEN_NOTES]);
    return age % BETWEEN_NOTES;
}

static void ring(Game *g, int key) {
    g->recital.flash = 24;
    g->recital.key = key;
    g->sound = TONE_LOW + key;
}
static void listen(Game *g) {
    g->recital.playback = 1;
    g->recital.progress = g->recital.error = g->recital.delay = 0;
}
void startRecital(Game *g) {
    g->page = CARILLON;
    g->notice = 0;
    g->recital = (Recital){.show = g->opt.mode == 0, .clock = g->p.melody == VERSES};
    if (!g->recital.clock)
        listen(g);
    g->row = 0;
}

static void waitForLight(Game *g, unsigned hit) {
    Save *p = &g->p;
    if (hit & (LEFT | RIGHT | UP | DOWN)) {
        g->row ^= 1;
        g->sound = UI;
    }
    if (hit & X) {
        g->recital.clock = 2;
        return;
    }
    if (!(hit & A))
        return;
    int hour = g->row ? 31860 : 0;
    int waited = hour - p->clock;
    passTime(p, waited <= 0 ? waited + DAY_TICKS : waited);
    updateNeighbors(g, true);
    g->target = nearest(g);
    g->sound = BELL;
    g->save = 1;
    g->page = PLAY;
    note(g, g->row ? "Stars over Brindlewick" : "Good morning, Brindlewick");
    updateCamera(g, true);
}
void playChimes(Game *g, Cmd input) {
    Recital *r = &g->recital;
    Save *p = &g->p;
    unsigned hit = input.hit;
    if (r->error)
        --r->error;
    if (r->flash)
        --r->flash;
    if (hit & (B | START)) {
        if (r->clock == 2 && !(hit & START)) {
            r->clock = 1;
            return;
        }
        g->page = hit & START ? PAUSE : PLAY;
        g->row = 0;
        updateCamera(g, true);
        return;
    }
    if (r->delay) {
        if (!--r->delay) {
            if (p->melody < VERSES)
                listen(g);
            else {
                r->clock = 1;
                g->sound = CHIME;
            }
        }
        return;
    }
    if (r->clock == 1) {
        waitForLight(g, hit);
        return;
    }
    unsigned key = hit & (LEFT | RIGHT | UP | DOWN);
    if (key & (key - 1))
        key = 0;
    if (r->clock == 2) {
        if (key)
            ring(g, noteIndex(key));
        return;
    }
    const Phrase *phrase = phrases + p->melody;
    if (hit & Y)
        r->show = !r->show;
    if (hit & X)
        listen(g);
    if (r->playback) {
        int pos = r->playback - 1;
        if (hit & A || pos >= PRELUDE + phrase->count * BETWEEN_NOTES) {
            r->playback = r->flash = 0;
            return;
        }
        if (pos >= PRELUDE && (pos - PRELUDE) % BETWEEN_NOTES == 0)
            ring(g, noteIndex(phrase->keys[(pos - PRELUDE) / BETWEEN_NOTES]));
        ++r->playback;
        return;
    }
    if (!key)
        return;
    ring(g, noteIndex(key));
    if (key != phrase->keys[r->progress]) {
        r->error = 48;
        return;
    }
    r->error = 0;
    if (++r->progress != phrase->count)
        return;
    ++p->melody;
    if (p->melody == VERSES) {
        gainExperience(p, 40);
        train(g, EXPLORING, 10);
    }
    r->delay = 54;
    g->save = 1;
}
