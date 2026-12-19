#include "game.h"

const Phrase phrases[VERSES] = {
    {3, {DOWN, LEFT, UP}},
    {4, {RIGHT, UP, LEFT, DOWN}},
    {6, {DOWN, LEFT, UP, RIGHT, LEFT, DOWN}},
};
static int noteIndex(unsigned button) {
    return button == DOWN ? 0 : button == LEFT ? 1 : button == RIGHT ? 2 : 3;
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
    if (waited <= 0) {
        waited += 51840;
        p->picked = p->harvest = 0;
    }
    if (p->crop)
        p->crop = (int)fminf(p->crop + waited, 3601);
    p->catchWait = (int)fmaxf(p->catchWait - waited, 0);
    p->clock = hour;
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
        if (hit & A || pos >= 14 + phrase->count * 32) {
            r->playback = r->flash = 0;
            return;
        }
        if (pos >= 14 && (pos - 14) % 32 == 0)
            ring(g, noteIndex(phrase->keys[(pos - 14) / 32]));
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
