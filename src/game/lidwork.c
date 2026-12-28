#include "conversations.h"

static void place(Game *g, int mode) {
    g->haul = (Haul){.mode = mode};
    g->page = HAUL_PAGE;
    g->notice = 0;
    g->sound = UI;
}

// The lid is separate from the rain chain. Taking it first cannot
// interfere with fitting the hooks or playing Jemima's song.
void liftLid(Game *g) {
    if (!lidOpen(&g->p) || (g->p.lid & EXTRA_LID))
        return;
    g->p.lid |= EXTRA_LID;
    suggestQuest(g, Q_LID);
    place(g, TAKE_COVER);
    g->save = 1;
}

const char *lidVisit(Game *g, int site) {
    Save *p = &g->p;
    if (!lidStands(p, site))
        return NULL;
    if (site == DUCK_PRESS) {
        place(g, TRY_HANDLE);
        g->haul.row = 1;
        g->haul.turn[0] = 1;
    } else {
        if (onStage(g, INNKEEPER))
            return "Marn is playing at the bandstand. The bowl will keep until the last note.";
        if (g->timed || runningCourse(p->riding))
            return "Finish the ride first. We'll keep a place for you.";
        place(g, p->lid & MARN_FED ? MORE_SOUP : SET_PLACES);
    }
    return NULL;
}

// The solder and the bill have the same weight. Their midpoint is
// the only place a single hook can lift the lid without spilling.
// The spout blows right. A felt cap makes that side safe too.
int lidTilt(const Haul *w) {
    return (w->turn[0] ? 3 : 2) - w->row;
}
bool lidCool(const Haul *w, unsigned k) {
    return !w->turn[0] || (k & IVI_FELT);
}
static void press(Game *g, unsigned h) {
    Haul *w = &g->haul;
    Save *p = &g->p;
    if (h & (LEFT | RIGHT | UP | DOWN)) {
        if (h & (UP | DOWN))
            w->turn[0] ^= 1;
        else if ((h & LEFT) ? w->row > 0 : w->row < 4)
            w->row += (h & LEFT) ? -1 : 1;
        w->score = 0;
        w->age = 0;
        g->sound = TONGS;
    } else if (h & Y) {
        w->score = w->score == 3 ? 0 : 3;
        g->sound = UI;
    } else if ((h & A) && lidStands(p, DUCK_PRESS)) {
        if (lidTilt(w) || !lidCool(w, p->lid)) {
            w->score = lidTilt(w) ? 1 : 2;
            w->age = 0;
            g->sound = FOOT;
            return;
        }
        p->lid |= LID_LEVEL | (w->turn[0] ? BILL_EAST : 0);
        if (spotPin(g) == DUCK_PRESS)
            followSpot(g, ONION_BENCH);
        place(g, LEVEL_DUCK);
        g->save = 1;
        g->sound = TRUE_NOTE;
    }
}

static void serve(Game *g) {
    Save *p = &g->p;
    if (!lidStands(p, ONION_BENCH) || (p->lid & MARN_FED) || onStage(g, INNKEEPER))
        return;
    // Only a confirmed knock moves the clock. In particular, no free
    // sunrise for pressing B and opening the card again.
    if (!supperTime(p)) {
        int seat = (12 * 60 + 50) * MINUTE_TICKS; // 18.50, after both arrivals
        passTime(p, (seat + DAY_TICKS - p->clock) % DAY_TICKS);
        updateNeighbors(g, true);
    } else {
        // A neighbor can stop on the way over while in talking range.
        // Only these two are called to the table by the confirmed knock.
        routine(g, PIP, &g->folk[PIP], true, 0);
        routine(g, INNKEEPER, &g->folk[INNKEEPER], true, 0);
    }
    p->lid |= MARN_FED | (g->haul.row ? TAP_TWICE : 0);
    sayHello(g, INNKEEPER);
    introduce(g, INNKEEPER);
    int xp = p->xp;
    gainExperience(p, 55);
    place(g, HOT_TOGETHER);
    g->haul.xp = p->xp - xp;
    g->save = 1;
    g->sound = TONGS;
}

void lidInput(Game *g, unsigned hit) {
    Haul *w = &g->haul;
    if (hit & B) {
        g->sound = UI;
        if (w->mode == KNOCK_FOR_MARN)
            place(g, SET_PLACES);
        else
            g->page = PLAY;
        return;
    }
    switch (w->mode) {
    case TRY_HANDLE:
        press(g, hit);
        break;
    case SET_PLACES:
        if (hit & A)
            place(g, KNOCK_FOR_MARN);
        break;
    case KNOCK_FOR_MARN:
        if (hit & (UP | DOWN)) {
            w->row ^= 1;
            g->sound = UI;
        } else if (hit & A)
            serve(g);
        break;
    case HOT_TOGETHER:
    case MORE_SOUP:
        if (w->age == 10 && (g->p.lid & TAP_TWICE))
            g->sound = TONGS;
        if ((hit & A) && (w->mode == HOT_TOGETHER || supperTime(&g->p)) && w->row < 2) {
            ++w->row;
            g->sound = w->row == 2 ? BELL : UI;
            break;
        }
        // fall through
    default:
        if (hit & A) {
            g->page = PLAY;
            g->sound = UI;
        }
        break;
    }
}
