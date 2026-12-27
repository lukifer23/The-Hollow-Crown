#include "game.h"

static void whisper(Game *g, int which, int sound) {
    g->midway.note = which;
    g->midway.until = 94;
    g->sound = sound;
}

static int sideways(Cmd c) {
    return !!(c.hit & RIGHT) - !!(c.hit & LEFT);
}

// The Salty Socks. The first is a short hop. Each triangular pennant
// on the line means one more peg in that direction. Miss and only this
// particular fish goes back up on its washing line.
int sockWind(const Thursday *t) {
    static const int gusts[] = {1, -2, 2};
    int n = t->count < SOCKS_TO_NET ? t->count : SOCKS_TO_NET - 1;
    return t->gust ? -gusts[n] : gusts[n];
}
int sockStart(const Thursday *t) {
    return t->count == 2 ? (t->gust ? 3 : 1) : 2;
}
int sockPeg(const Thursday *t) {
    return sockStart(t) + sockWind(t);
}
static void catchSocks(Game *g, Cmd c) {
    Thursday *t = &g->midway;
    if (t->hook) {
        if (!--t->hook) {
            if (t->won && ++t->count == SOCKS_TO_NET) {
                midwayWin(g, !t->missed);
                return;
            }
            t->spin = 0;
            t->won = false;
        }
        return;
    }
    int d = sideways(c);
    if (d && (unsigned)(t->pos + d) < SOCK_WIDTH) {
        t->from = t->pos;
        t->pos += d;
        t->glide = 6;
        g->sound = FOOT;
    } else if (t->glide)
        --t->glide;
    if ((c.hit & Y) && (g->p.pets & WALKIES)) {
        t->paw = !t->paw;
        whisper(g, t->paw ? TIN_DOG : TIN_QUIET, RUSTLE);
    }
    if (c.hit & X) {
        t->deliberate = !t->deliberate;
        g->sound = UI;
        return;
    }
    if (t->deliberate) {
        if (!(c.hit & A))
            return;
        t->spin += SOCK_FLIGHT / 3;
    } else
        ++t->spin;
    if (t->spin < SOCK_FLIGHT)
        return;
    int off = t->pos - sockPeg(t);
    t->won = !off || (t->paw && (off == -1 || off == 1));
    if (!t->won) {
        t->missed = 1;
        whisper(g, TIN_SHORT, SPLASH);
    } else if (off)
        whisper(g, TIN_REACH, BIRD);
    else {
        t->until = 0;
        g->sound = TONE_LOW + t->count;
    }
    t->hook = SOCK_WAIT;
}

// A pot weighs three buns, a goose two. A hand on the tray only
// previews the proposed new balance. Undo never removes the teapot.
int teaSeat(const Thursday *t, int slot) {
    if (slot == 1)
        return 0;
    for (int i = 0; i < t->count; ++i)
        if (t->plates[i] == slot)
            return i + 1;
    return -1;
}
static int arm(int slot) {
    return slot < GOOSE_SEATS / 2 ? slot - 3 : slot - 2;
}
int teaTip(const Thursday *t, bool preview) {
    int sum = -6;
    for (int i = 0; i < t->count; ++i)
        sum += (i ? 1 : 2) * arm(t->plates[i]);
    if (preview && t->count < TEA_PLATES && teaSeat(t, t->pos) < 0)
        sum += (t->count ? 1 : 2) * arm(t->pos);
    return sum;
}
static void tea(Game *g, Cmd c) {
    Thursday *t = &g->midway;
    if (t->won) {
        if (!--t->hook || (c.hit & A))
            midwayWin(g, t->plates[0] == GOOSE_SEATS - 1);
        return;
    }
    int d = sideways(c);
    if (c.hit & X) {
        if (t->count) {
            t->pos = t->plates[--t->count];
            t->until = 0;
            g->sound = RUSTLE;
        }
    } else if (d) {
        t->pos = (t->pos + d + GOOSE_SEATS) % GOOSE_SEATS;
        t->until = 0;
        g->sound = UI;
    } else if (c.hit & A) {
        if (t->count == TEA_PLATES) {
            whisper(g, TIN_TIPPED, WEIGHT);
            return;
        }
        if (teaSeat(t, t->pos) >= 0) {
            whisper(g, TIN_OCCUPIED, RUSTLE);
            return;
        }
        t->plates[t->count++] = t->pos;
        t->until = 0;
        g->sound = t->count == 1 ? GOOSE_CALL : LAND;
        if (t->count == TEA_PLATES) {
            if (!teaTip(t, false)) {
                t->won = true;
                t->hook = 54;
                g->sound = KETTLE_CALL;
            } else
                whisper(g, TIN_TIPPED, WEIGHT);
        } else {
            do
                t->pos = (t->pos + 1) % GOOSE_SEATS;
            while (teaSeat(t, t->pos) >= 0);
        }
    }
}

// The Slip Jig. Two spool bumpers and three dinner bells. A bell
// sounds on crossing it. The flag counts only at the end of a slide.
int jigCell(int cell) {
    switch (cell) {
    case 1:
    case 4:
        return -1;
    case 2:
        return 1;
    case 6:
        return 2;
    case 9:
        return 4;
    default:
        return 0;
    }
}
int jigNext(int cell, int direction) {
    int next = cell + direction;
    if ((unsigned)next >= JIG_SIDE * JIG_SIDE ||
        ((direction == 1 || direction == -1) && next / JIG_SIDE != cell / JIG_SIDE) ||
        jigCell(next) < 0)
        return cell;
    return next;
}
static void jig(Game *g, Cmd c) {
    Thursday *t = &g->midway;
    if (t->won) {
        if (!--t->hook || (c.hit & A))
            midwayWin(g, t->moves <= JIG_PAR);
        return;
    }
    if (c.hit & X) {
        t->pos = JIG_START;
        t->slide = t->glide = t->struck = t->moves = t->until = 0;
        g->sound = RUSTLE;
        return;
    }
    if (!t->slide) {
        int d = sideways(c);
        if (!d)
            d = (!!(c.hit & DOWN) - !!(c.hit & UP)) * JIG_SIDE;
        if (!d)
            return;
        if (t->pos == jigNext(t->pos, d)) {
            whisper(g, TIN_KNOCK, WEIGHT);
            return;
        }
        t->until = 0;
        t->slide = d;
        if (t->moves < 999)
            ++t->moves;
        g->sound = SWEEP;
    }
    if (++t->glide < JIG_STEP)
        return;
    t->glide = 0;
    t->pos += t->slide;
    int bell = jigCell(t->pos);
    if (bell && !(t->struck & bell)) {
        t->struck |= bell;
        g->sound = bell == 1 ? TONE_HIGH : bell == 2 ? TONE_MIDDLE : TONE_LOW;
    }
    if (t->pos != jigNext(t->pos, t->slide))
        return;
    t->slide = 0;
    if (t->pos == JIG_FLAG) {
        if (t->struck == 7) {
            t->won = true;
            t->hook = 42;
            g->sound = BELL;
        } else
            whisper(g, TIN_NEED_BELLS, BELL_DROP);
    }
}
void sideshow(Game *g, Cmd c) {
    Thursday *t = &g->midway;
    switch (t->mode) {
    case TIN_RULES:
        if ((c.hit & A) || ((c.hit & X) && t->town == AT_TANGLE)) {
            if (t->town == AT_TANGLE) {
                t->mode = TIN_CATCH;
                t->pos = t->from = SOCK_WIDTH / 2;
                t->deliberate = (c.hit & X) != 0;
                t->gust = !!(g->p.thursday & SOCK_STAMP);
            } else if (t->town == AT_BAKERS) {
                t->mode = TIN_BALANCE;
                t->pos = 3;
            } else {
                t->mode = TIN_SLIDE;
                t->pos = JIG_START;
            }
            t->age = 0;
            g->sound = BELL;
        }
        break;
    case TIN_CATCH:
        catchSocks(g, c);
        break;
    case TIN_BALANCE:
        tea(g, c);
        break;
    case TIN_SLIDE:
        jig(g, c);
        break;
    }
}
