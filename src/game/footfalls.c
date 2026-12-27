#include "game.h"

// A walker takes four steps across a bank and four back. Each call
// moves one or both feet. They reverse at either edge, never wrap.
// The traveler and the sapling ride the foot they were standing on.
int rootTrack(int phase) {
    int w = (unsigned)phase & 7u;
    return w > 4 ? 8 - w : w;
}
int shelterTrack(int leg) {
    static const int stone[] = {2, 0, 4, 2};
    return stone[leg];
}
int firstTrack(int leg, int who) {
    static const int start[][2] = {{0, 6}, {6, 3}, {1, 7}};
    return start[leg][who];
}
int nextTrack(int leg, int who, int signal, int phase) {
    // Each pair of calls can reach all 64 stances, including after
    // a mistaken step. On the last slope the near root backs up.
    static const int pace[][2][2] = {{{1, 0}, {0, 1}}, {{1, 1}, {0, 1}}, {{1, 1}, {-1, 2}}};
    return (8 + phase + pace[leg][signal][who]) % 8;
}
int footTrack(const Footpath *f, int place) {
    if (place == 0 || place == 3)
        return shelterTrack(f->leg + (place == 3));
    return rootTrack(f->beat[place - 1]);
}

static bool canCross(const Footpath *s) {
    return s->place < 3 && footTrack(s, s->place) == footTrack(s, s->place + 1);
}
static void moveRoots(Footpath *f, int signal) {
    for (int i = 0; i < 2; i++) {
        f->previous[i] = f->beat[i];
        f->beat[i] = nextTrack(f->leg, i, signal, f->beat[i]);
    }
}

// First walk across every available joint. No call is needed to step
// and there is no way off this bank except across the two roots.
// Search only when asked for help or at the start of a span.
static int path(const Footpath *start, int *first) {
    enum { STRIDES = 3 * 8 * 8 };
    typedef struct {
        unsigned char near, far, row, depth, lead;
    } Survey;
    Survey todo[STRIDES];
    bool seen[STRIDES] = {0};
    int head = 0, tail = 0;
    Footpath f = *start;

    *first = 0;
    {
        while (canCross(&f))
            f.place++;
        if (f.place == 3)
            return 0;
        int key = f.beat[0] + 8 * f.beat[1] + 64 * f.place;
        todo[tail++] = (Survey){f.beat[0], f.beat[1], f.place, 0, 0};
        seen[key] = true;
    }
    while (head < tail) {
        Survey s = todo[head++];
        for (int signal = 0; signal < 2; signal++) {
            f.beat[0] = s.near;
            f.beat[1] = s.far;
            f.place = s.row;
            moveRoots(&f, signal);
            int lead = s.lead ? s.lead : signal + 1;
            while (canCross(&f))
                ++f.place;
            if (f.place == 3) {
                *first = lead;
                return s.depth + 1;
            }
            int key = f.beat[0] + 8 * f.beat[1] + 64 * f.place;
            if (!seen[key]) {
                seen[key] = true;
                todo[tail++] = (Survey){f.beat[0], f.beat[1], f.place, s.depth + 1, lead};
            }
        }
    }
    return -1;
}
int stepsLeft(const Footpath *f) {
    int first;
    return path(f, &first);
}
int callHint(const Footpath *f) {
    if (canCross(f))
        return 0;
    int first;
    return path(f, &first) < 0 ? -1 : first;
}

static void bank(Game *g, int leg) {
    Footpath *f = &g->foot;
    f->place = f->move = f->calls = f->tip = 0;
    f->leg = leg;
    for (int i = 0; i < 2; i++)
        f->previous[i] = f->beat[i] = firstTrack(leg, i);
    f->row = stepsLeft(f);
    farstepPage(g, STEP_SONG);
}
void farstepWhistle(Game *g) {
    Footpath *f = &g->foot;
    unsigned k = g->p.farstep;
    f->practice = (k & TREE_ACROSS) != 0;
    int leg = f->practice ? 0 : (k & NEXT_LEDGE) ? 2 : !!(k & FIRST_LEDGE);
    f->marked = !!leg;
    bank(g, leg);
}
void guideRoots(Game *g, unsigned hit) {
    Footpath *f = &g->foot;
    if (hit & (START | SELECT)) {
        farstepPage(g, STEP_HELP);
        return;
    }
    if (f->move) {
        if (!--f->move && f->place == 3) {
            if (f->calls != f->row)
                f->marked = true;
            if (f->leg == ROOT_SPANS - 1) {
                farstepWin(g, false);
                return;
            }
            unsigned stamp = f->leg ? NEXT_LEDGE : FIRST_LEDGE;
            if (!f->practice && !(g->p.farstep & stamp)) {
                g->p.farstep |= stamp;
                g->save = 1;
            }
            bank(g, f->leg + 1);
            f->tip = NEW_BANK;
            g->sound = CHIME;
        }
        return;
    }
    if (hit & B) {
        bank(g, f->leg);
        f->marked = true;
        f->tip = FROM_LEDGE;
        return;
    }
    if (hit & L) {
        f->marked = true;
        f->tip = 10 + callHint(f);
        g->sound = RUSTLE;
    } else if (hit & A) {
        if (!canCross(f)) {
            f->tip = CANNOT_STEP;
            g->sound = WOOD_LOW;
            return;
        }
        f->place++;
        f->tip = NEW_ROOT;
        f->move = 24;
        g->sound = WOOD_HIGH;
    } else if (hit & (X | Y)) {
        int signal = !(hit & X);
        moveRoots(f, signal);
        if (f->calls < 999)
            ++f->calls;
        f->tip = signal ? OTHER_ROOT : LITTLE_WAIT;
        f->move = 24;
        g->sound = signal ? CHIME : TRUE_NOTE;
    }
}
