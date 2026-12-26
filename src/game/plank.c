#include "game.h"

// The chalk line is just over three planks wide. Dace teaches the return
// step as a game of tag, then offers a pair of padded swords. Stay on the
// same bank in the save. Both the lesson and the bout are invitations.
bool onPlank(const Game *g) {
    return g->page == CASE_PAGE && g->file.kind==RIVER_FILE && g->file.mode >= FILE_CHASE && g->file.mode <= FILE_RESULT;
}
void plankBegin(Game *g, bool chase) {
    g->file = (FileView){.mode = FILE_LESSON, .slow = chase, .first = -1};
    g->sound = RUSTLE;
}
int plankMove(const FileView *f) {
    static const int moves[] = {TAP, BIND_LEFT, FALSE_TAP, BIND_RIGHT, TWO_BEATS};
    _Static_assert(COUNT(moves) == (int)PLANK_ATTACKS, "teach every attack");
    return moves[f->point % PLANK_ATTACKS];
}
int plankTime(const FileView *f) {
    if (f->slow)
        return 88 - 6 * (f->point / 3);
    if (f->second)
        return 52;
    const int duration[] = {98, 86, 86, 118, 88};
    return duration[plankMove(f)];
}
int plankSide(const FileView *f) {
    if (f->slow) {
        const int trail[] = {-1, 0, 1, 1, -1, 0, -1, 1, -1};
        return trail[f->point % COUNT(trail)];
    }
    switch (plankMove(f)) {
    case BIND_LEFT: return -1;
    case BIND_RIGHT: return 1;
    case FALSE_TAP: return f->age < 51 ? -1 : 1;
    case TWO_BEATS: return f->second ? -1 : 1;
    default: return 0;
    }
}
// Step back across the blade to score. After an overhead tap it is
// enough to hold the middle. Everything here runs in simulation ticks.
int plankReturn(const FileView *f) {
    return f->slow ? plankSide(f) : -plankSide(f);
}
static void finish(Game *g, bool won) {
    FileView *f = &g->file;
    f->mode = FILE_RESULT;
    f->won = won;
    f->age = f->wind = f->counter = f->parry = 0;
    if (!won) {
        g->sound = TONE_LOW;
        return;
    }
    // The same observation is available simply by talking to Fathom.
    // A quicker route awards neither additional evidence nor money.
    unsigned add = CASE_NOTE << MENDED_BOOT;
    if (f->slow)
        add |= CASE_STEP;
    else
        add |= CASE_SPAR | (f->strain ? 0 : CASE_CLEAN);
    if (add & ~g->p.riverCase) {
        g->p.riverCase |= add;
        g->save = 1;
    }
    g->sound = CHIME;
}
static float stepAcross(float from, float to, float v) {
    return from + clamp(to - from, -v, v);
}
static void startBeat(FileView *f) {
    f->age = f->counter = f->wind = f->step = f->parry = 0;
    f->second = false;
}
void plankInput(Game *g, Cmd c) {
    FileView *f = &g->file;
    unsigned h = c.hit;
    if (h & B) {
        g->page = PLAY;
        *f = (FileView){0};
        g->sound = RUSTLE;
        return;
    }
    if (f->mode == FILE_RESULT) {
        if ((h & X) && f->slow)
            plankBegin(g, false);
        else if (h & A)
            plankBegin(g, f->slow);
        else if (h & Y)
            riverFile(g, false), g->file.byBridge = false, g->file.row = MENDED_BOOT;
        return;
    }
    if (f->mode == FILE_LESSON) {
        if (h & A) {
            f->mode = f->slow ? FILE_CHASE : FILE_DUEL;
            g->sound = BELL;
        }
        return;
    }
    if (h & (SELECT | START)) {
        f->pause = !f->pause;
        g->sound = UI;
        return;
    }
    if (f->pause)
        return;
    if (f->parry > 0)
        --f->parry;
    if (f->step > 0)
        --f->step;
    const int side = !!(c.held & RIGHT) - !!(c.held & LEFT);
    const float want = side ? side : fabsf(c.x) > .43f ? copysignf(1, c.x) : 0;
    f->here = stepAcross(f->here, want, .087f);
    if (f->wind) {
        // Let the hit land, then pull apart. A missed opening costs time,
        // never another knock. Dace repeats that particular lesson.
        if (!--f->wind) {
            if (f->strain == 3)
                finish(g, false);
            else if (f->point == (f->slow ? 9 : PLANK_ATTACKS))
                finish(g, true);
            else
                startBeat(f);
        }
        return;
    }
    if (f->counter) {
        int back = plankReturn(f);
        f->there = stepAcross(f->there, back, .077f);
        if ((h & X) && fabsf(f->here - back) <= .34f && fabsf(f->there - back) <= .39f) {
            ++f->point;
            f->wind = 42;
            f->text = 1;
            f->counter = 0;
            g->sound = TONE_TOP;
        } else if (!--f->counter) {
            f->wind = 34;
            f->text = 2;
            g->sound = FOOT;
        }
        return;
    }
    int aim = plankSide(f);
    f->there = stepAcross(f->there, aim, .072f);
    int left = plankTime(f) - f->age;
    if (left == (f->slow ? 31 : 18))
        g->sound = f->slow ? TONE_MIDDLE : SWEEP;
    if (f->slow) {
        if ((h & A) && left <= 31 && fabsf(f->here - aim) <= .34f) {
            ++f->point;
            f->wind = 25;
            f->text = 1;
            g->sound = TONE_HIGH;
            return;
        }
    } else if ((h & Y) && !f->step) {
        f->parry = 18;
        f->step = 34;
        g->sound = FOOT;
    }
    if (++f->age < plankTime(f))
        return;
    if (!f->parry || fabsf(f->here - aim) > .34f) {
        ++f->strain;
        f->wind = 55;
        f->text = 0;
        g->sound = WEIGHT;
    } else if (plankMove(f) == TWO_BEATS && !f->second) {
        f->second = true;
        f->age = f->parry = 0;
        g->sound = STEEL;
    } else {
        f->counter = 59;
        g->sound = STEEL;
    }
}
