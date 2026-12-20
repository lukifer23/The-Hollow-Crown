#include "game.h"

int biteTime(int difficulty) {
    return difficulty == 0 ? 200 : difficulty == 1 ? 116 : 74;
}
float hookWidth(int difficulty) {
    return difficulty == 0 ? .45f : difficulty == 1 ? .306f : .226f;
}
void cast(Game *g) {
    if (g->p.fish == 99) {
        note(g, "No room for trout");
        return;
    }
    if (g->p.catchWait) {
        note(g, "Give the river a moment");
        return;
    }
    unsigned roll = ((unsigned)g->p.clock + 337u * g->p.catches) * 1103515245u + 12345u;
    g->rod =
        (Rod){.mode = CASTING, .delay = 74 + (int)(roll % 97), .size = 18 + (int)(roll >> 14) % 41};
    // Rising insects bring the trout to the surface during a shower.
    float rain = weatherAt(&g->p).rain;
    g->rod.delay -= (int)(rain * g->rod.delay * .4f);
    g->rod.size += (int)(rain * (58 - g->rod.size) * .28f);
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
    if (!changeStock(&g->p, TROUT, 1)) {
        g->page = PLAY;
        note(g, "Pack full");
        return;
    }
    if (g->p.catches < 9999)
        g->p.catches++;
    if (r->size > g->p.longest) {
        r->record = true;
        g->p.longest = r->size;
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
        r->aligned = fabsf(r->trout - r->cursor) <= hookWidth(difficulty);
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
            cast(g);
        break;
    }
}
