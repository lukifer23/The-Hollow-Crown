#include "palace_work.h"

// The first founder's two clappers face two catches across an empty
// shaft. The clapper stays here. Its note can travel to either catch.
static void soundBell(Game *g, unsigned h) {
    Palace *w = &g->palace;
    RailLesson *l = &w->lesson;
    if (g->p.watchfire & BELL_KEPT) {
        if (h & A) {
            // A second way out of the vault, available only after the
            // two stairs have opened and the lower trial is complete.
            palaceLeave(g);
            enter(g, LOWER_GEAR, 0, -7.86f);
            note(g, "The bell wakes the lower lift.");
            g->save = 1;
            g->sound = BELL;
        }
        return;
    }
    int step = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
    if (step) {
        w->row = (w->row + step + 4) % 4;
        g->sound = UI;
    } else if (h & X) {
        l->turn = l->message = 0;
        g->sound = WOOD_LOW;
    } else if (h & A) {
        if (w->row < 2) {
            if (l->turn) {
                l->message = 1;
                g->sound = WOOD_LOW;
                return;
            }
            l->turn = w->row + 1;
            l->message = 0;
            g->sound = w->row ? TONE_HIGH : BELL;
        } else if (!l->turn) {
            l->message = 2;
            g->sound = WOOD_LOW;
        } else {
            int latch = w->row - 2;
            l->from = l->turn - 1;
            l->next = w->row;
            l->slide = 24;
            bool match = l->turn == 2 - latch;
            l->turn = 0;
            l->message = match ? 4 : 3;
            g->sound = match ? STEEL : BELL_DROP;
            if (match)
                w->result |= 1 << latch;
            if (w->result == 3) {
                g->p.watchfire |= BELL_KEPT;
                w->age = 0;
                g->save = 1;
                g->sound = TRUE_NOTE;
            }
        }
    }
}

int framePart(int part, int turn, int col) {
    int pos = (turn + col) % 3;
    return part ? 3 - pos : 1 + pos;
}

// Two hinged branches take the weight between three carved stops.
// Nothing is consumed while trying them against the old orchard gate.
static void setBranches(Game *g, unsigned h) {
    Palace *w = &g->palace;
    RailLesson *l = &w->lesson;
    if (g->p.watchfire & WINTER_FRAME) {
        if (h & A)
            palaceLeave(g);
        return;
    }
    int turn = !!(h & RIGHT) - !!(h & LEFT);
    if (h & (UP | DOWN)) {
        w->row = !w->row;
        g->sound = UI;
    } else if (turn) {
        int *side = w->row ? &l->next : &l->turn;
        *side = (*side + turn + 3) % 3;
        l->message = 0;
        g->sound = WOOD_HIGH;
    } else if (h & A) {
        for (int i = 0; i < 3; ++i)
            if (framePart(0, l->turn, i) + framePart(1, l->next, i) != (i == 1 ? 2 : 5)) {
                l->message = 1;
                g->sound = WOOD_LOW;
                return;
            }
        g->p.watchfire |= WINTER_FRAME;
        w->age = 0;
        g->save = 1;
        g->sound = TRUE_NOTE;
    }
}

void lostFound(Game *g, unsigned h) {
    Palace *w = &g->palace;
    if (w->lesson.slide)
        --w->lesson.slide;
    if (h & B) {
        if (w->advice)
            w->advice = 0;
        else
            palaceLeave(g);
    } else if (h & Y) {
        w->advice = !w->advice;
        g->sound = RUSTLE;
    } else if (!w->advice && w->mode == BELL_FOUNDRY) {
        // The lifting chain has to catch before the bell can be used again.
        if (!(g->p.watchfire & BELL_KEPT) || w->result != 3 || w->age > 24)
            soundBell(g, h);
    } else if (!w->advice)
        setBranches(g, h);
}
