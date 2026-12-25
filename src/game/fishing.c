#include "game.h"

int biteTime(int difficulty) {
    return difficulty == 0 ? 200 : difficulty == 1 ? 116 : 74;
}
float hookWidth(int difficulty) {
    return difficulty == 0 ? .45f : difficulty == 1 ? .306f : .226f;
}
void cast(Game *g) {
    castAt(g, RIVER);
}
void castAt(Game *g, int water) {
    const Water *w = waters + water;
    if (w->item && stock(&g->p, w->item) == 99) {
        note(g, water == RIVER ? "No room for trout" : "No room in your pack");
        return;
    }
    if (g->p.catchWait) {
        note(g, water == RIVER ? "Give the river a moment" : "Give the water a moment");
        return;
    }
    unsigned roll = ((unsigned)g->p.clock + 337u * catchCount(&g->p, water)) * 1103515245u + 12345u;
    int kind = whoBites(&g->p, water, (roll ^ (unsigned)g->tick) * 2654435761u >> 7);
    const Fish *f = fishes + kind;
    g->rod = (Rod){.mode = CASTING, .delay = 74 + (int)(roll % 97), .water = water, .kind = kind,
                   .size = f->low + (int)(roll >> 14) % (f->high - f->low + 1)};
    // Rising insects bring the trout to the surface during a shower.
    float rain = weatherAt(&g->p).rain;
    g->rod.delay -= (int)(rain * g->rod.delay * .4f);
    g->rod.size += (int)(rain * (f->high - g->rod.size) * .28f);
    if (plump(&g->p, kind)) {
        g->rod.delay = g->rod.delay * 3 / 4;
        g->rod.size += (f->high - g->rod.size + 1) / 2;
    }
    if (g->p.tackle & OWNS_FLOAT) // Fathom's. It's very patient, so they aren't
        g->rod.delay = g->rod.delay * 3 / 5;
    g->page = ANGLING;
    g->notice = g->attack = g->shield = g->dodge = 0;
    g->sound = SWEEP;
}
static void phase(Game *g, int mode, int sound) {
    g->rod.mode = mode;
    g->rod.time = 0;
    g->sound = sound;
}
static void catchTrout(Game *g) {
    Rod *r = &g->rod;
    if (r->kind >= OLD_FISH) {
        landed(g);
        phase(g, LANDED, r->fresh ? TRUE_NOTE : CHIME);
        return;
    }
    if (!changeStock(&g->p, waters[r->water].item, 1)) {
        g->page = PLAY;
        note(g, "Pack full");
        return;
    }
    int *count = r->water == RIVER ? &g->p.catches : g->p.marchCatch + r->water - 1;
    int *best = r->water == RIVER ? &g->p.longest : g->p.marchBest + r->water - 1;
    if (*count < 9999)
        ++*count;
    if (r->size > *best) {
        r->record = true;
        *best = r->size;
        train(g, EXPLORING, 3);
    }
    g->p.catchWait = 240;
    g->save = 1;
    phase(g, LANDED, CHIME);
}
void angleLine(Game *g, Cmd c) {
    Rod *r = &g->rod;
    if (c.hit & (B | START)) {
        g->page = c.hit & START ? PAUSE : PLAY;
        g->row = 0;
        g->sound = UI;
        updateCamera(g, true);
        return;
    }
    int difficulty = g->opt.mode;
    r->time = (r->time + 1) % 5184000;
    switch (r->mode) {
    case CASTING:
        if (r->time >= 32)
            phase(g, WAITING, SPLASH);
        break;
    case WAITING:
        // Hushfins lie still on the bottom until the bell has finished.
        if (r->water == QUAY_WATER && marchBell(g->tick) > 0 && r->time >= r->delay)
            r->delay = r->time + 12;
        if (r->time >= r->delay)
            phase(g, BITE, SPLASH);
        break;
    case BITE:
        if (c.hit & A || (!difficulty && c.held & A)) {
            phase(g, REEL, BELL);
        } else if (r->time >= biteTime(difficulty))
            phase(g, SLIPPED, SPLASH);
        break;
    case REEL: {
        // Let the player hold the reel. No rapid tapping needed.
        float t = r->time * DT * (.82f + difficulty * .218f);
        r->trout = .577f * sinf(t * 1.92f) + .219f * sinf(t * 3.19f);
        int keys = !!(c.held & RIGHT) - !!(c.held & LEFT);
        float direction = clamp(c.x + keys, -1, 1);
        r->cursor = clamp(r->cursor + .037f * direction, -1, 1);
        r->aligned = fabsf(r->trout - r->cursor) <= reelWidth(g);
        if ((c.held & A) && r->aligned) {
            r->progress += difficulty == 0 ? 3 : 2;
            if (r->progress % 64 == 0)
                g->sound = SPLASH;
        } else if ((c.held & A) && difficulty > 0 && r->progress > 0 && r->time % 2 == 0) {
            r->progress--;
        }
        if (r->progress >= 260)
            catchTrout(g);
        else if (difficulty && r->time >= (difficulty == 1 ? 1440 : 900))
            phase(g, SLIPPED, SPLASH);
        break;
    }
    case LANDED:
        if (c.hit & A) {
            g->page = PLAY;
            g->sound = UI;
        }
        break;
    case SLIPPED:
        if (c.hit & A)
            castAt(g, r->water);
        break;
    }
}
