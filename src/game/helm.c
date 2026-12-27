#include "game.h"

// Marks are measured across the water, relative to the line of the two
// lighthouses. Moving the tiller changes where we will arrive. Current is
// part of the crossing, even with all sail down.
typedef struct {
    int middle, tide;
} Sounding;
static const Sounding reaches[][BUOY_COUNT] = {
    {{1, 0}, {-1, -1}, {0, 1}, {0, -1}},  // learn the drift
    {{-1, 1}, {1, 1}, {2, -1}, {-1, -2}}, // the outflow round the spit
    {{2, 1}, {-1, -1}, {1, 2}, {0, 1}},   // catch the tide, then work against it
    {{-2, -1}, {1, 1}, {-2, -1}, {2, 2}}  // an extra night watch
};
int buoyCenter(int leg, int mark) {
    if ((unsigned)leg >= COUNT(reaches) || (unsigned)mark >= BUOY_COUNT)
        return 0;
    return reaches[leg][mark].middle;
}
int buoyStream(int leg, int mark) {
    if ((unsigned)leg >= COUNT(reaches) || (unsigned)mark >= BUOY_COUNT)
        return 0;
    return reaches[leg][mark].tide;
}
int helmGoal(const ShipWatch *t) {
    return t->course + t->trim + buoyStream(t->leg, t->mark);
}
float keelX(const ShipWatch *t) {
    // Retaining the starting position of the most recent correction
    // prevents a late turn snapping the hull sideways across the water.
    float f = clamp((float)(t->step - t->start) / (SEA_PACE - t->start), 0, 1);
    // Leave room for the stern to clear the old posts and bring the
    // bow straight through the next ones. Each correction starts at
    // the actual position, even when the player changes tack late.
    f = f * f * (3.f - 2.f * f);
    return t->keel + (helmGoal(t) - t->keel) * f;
}
static void shipEnd(Game *g) {
    ShipWatch *t = &g->helm;
    unsigned *k = &g->p.passage;
    if (t->leg == 0 && (*k & (FED_CREW | RIGGED)) == (FED_CREW | RIGGED) && !(*k & ADRIFT)) {
        *k |= ADRIFT;
    } else if (t->leg == 1 && (*k & TRUE_NORTH) && !(*k & ROUND_SPIT)) {
        *k |= ROUND_SPIT;
    } else if (t->leg == 2 && (*k & ROUND_SPIT) && !(*k & FIRST_VOYAGE)) {
        *k |= FIRST_VOYAGE;
        gainExperience(&g->p, 85);
    } else if (t->leg == 3 && (*k & FIRST_VOYAGE) && !(*k & WATCH_STAR) && !t->waited &&
               !t->misses) {
        *k |= WATCH_STAR;
        t->first = true;
    } else {
        embarkMode(g, SEA_RESULT);
        return;
    }
    embarkMode(g, SEA_RESULT);
    g->sound = t->leg ? TRUE_NOTE : BELL_DROP;
    g->save = 1;
}
static void trim(Game *g, int to) {
    ShipWatch *t = &g->helm;
    if (to < -SEA_TRIM || to > SEA_TRIM || to == t->trim)
        return;
    t->keel = keelX(t);
    t->start = t->step;
    t->trim = to;
    g->sound = RUSTLE;
}
// Nip calls the initial correction exactly once at the start of each
// reach. A missed mark gets a new call. Pausing cannot repeat it.
static void bowWatch(Game *g) {
    ShipWatch *t = &g->helm;
    if (!(g->p.passage & BOW_COMPASS) || t->leg == 3)
        return;
    int need = buoyCenter(t->leg, t->mark) - helmGoal(t);
    if (need)
        g->sound = need < 0 ? NIP_PORT : NIP_STARBOARD;
}
void conningInput(Game *g, Cmd c) {
    ShipWatch *t = &g->helm;
    unsigned h = c.hit;
    if (t->mode == SEA_STOP) {
        if (h & (B | SELECT))
            g->page = PLAY;
        else if (h & (A | START))
            embarkMode(g, SEA_RUN);
        return;
    }
    if (t->mode == SEA_HELM) {
        if (h & (B | SELECT))
            g->page = PLAY;
        else if (h & X) {
            t->slow = !t->slow;
            g->sound = UI;
        } else if (h & A) {
            t->waited = t->slow;
            embarkMode(g, SEA_RUN);
            bowWatch(g);
        }
        return;
    }
    if (h & (START | B | SELECT)) {
        embarkMode(g, SEA_STOP);
        return;
    }
    if (t->rest) {
        if (!--t->rest)
            bowWatch(g);
        return;
    }
    if (h & X) {
        t->slow = !t->slow;
        t->waited = true;
        g->sound = UI;
    }
    int d = !!(h & RIGHT) - !!(h & LEFT);
    if ((h & Y) && (g->p.pets & WALKIES)) {
        // Sasha looks straight down the wake and noses the tiller.
        trim(g, buoyCenter(t->leg, t->mark) - t->course - buoyStream(t->leg, t->mark));
        t->waited = true;
        g->sound = WOOF;
    } else if (d)
        trim(g, t->trim + d);
    if (t->slow && !t->step && !(h & A))
        return;
    if (++t->step < SEA_PACE)
        return;
    int target = buoyCenter(t->leg, t->mark), miss = helmGoal(t) - target;
    if (miss) {
        t->error = miss;
        if (t->misses < 999)
            ++t->misses;
        t->rest = 92;
        g->sound = SPLASH;
    } else {
        t->course = target;
        t->rest = 32;
        t->error = 0;
        g->sound = TONE_LOW + t->mark;
        if (++t->mark == BUOY_COUNT) {
            shipEnd(g);
            return;
        }
    }
    t->step = t->start = t->trim = 0;
    t->keel = t->course;
}
