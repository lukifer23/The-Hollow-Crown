#include "game.h"

enum { NAV_UP = 1, NAV_DOWN, NAV_LEFT, NAV_RIGHT, NAV_A, NAV_DELIVERED };
#include "paperlock.inc"

// The low radix is the basin ID. The four base-three digits above it
// count turns on the four drums, from each drum's authored starting level.
Point basinCenter(int basin) {
    return (Point){(basin % 3 - 1) * 4, (basin / 3) * 4 - 6};
}

int lockLevel(int state, int basin) {
    const Basin *b = basins + basin;
    return (b->depth + (b->lift ? state / b->lift : 0)) % 3;
}

bool legalLock(int state) {
    return (unsigned)state < PILOT_STATES && pilotSteps[state];
}

int lockHint(int state) {
    static const int keys[] = {0, UP, DOWN, LEFT, RIGHT, A, 0};
    return legalLock(state) ? keys[pilotSteps[state]] : 0;
}

// The hint table never moves the boat. Compare water levels at the actual
// gate so free exploration, recovery and assisted travel use one rule.
int tryLock(int state, unsigned button, int *motion) {
    *motion = BOAT_REST;
    if (!legalLock(state) || state % POOLS == POST_POOL)
        return state;
    int dock = state % POOLS, lift = basins[dock].lift;
    if (button == A) {
        *motion = lift ? BOAT_LIFT : NO_LIFT;
        return lift ? state + lift * (state / lift % 3 == 2 ? -2 : 1) : state;
    }
    int delta = button == UP      ? 3
                : button == DOWN  ? -3
                : button == LEFT  ? -1
                : button == RIGHT ? 1
                                  : 0;
    if (!delta)
        return state;
    int to = dock + delta;
    if ((unsigned)to >= POOLS || !(basins[dock].gates & (1 << to))) {
        *motion = NO_GATE;
        return state;
    }
    if (lockLevel(state, dock) != lockLevel(state, to)) {
        *motion = UNEVEN;
        return state;
    }
    *motion = BOAT_MOVE;
    return state + delta;
}

void lockInput(Game *g, Cmd c) {
    Helmsman *view = &g->pilot;
    Save *p = &g->p;
    unsigned h = c.hit;
    if (h & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (view->age < 240)
        view->age++;
    if (h & Y) {
        view->help = !view->help;
        g->sound = UI;
        return;
    }
    if (view->age < 10 &&
        (view->motion == BOAT_MOVE || view->motion == BOAT_LIFT || view->motion == PURL_SAVED))
        return;
    if (!h)
        return;
    if (h & X) {
        // Returning for the otter is possible even after unsealing the archive.
        if (p->skiff)
            g->save = 1;
        p->skiff = 0;
        view->from = view->age = view->motion = 0;
        g->sound = SPLASH;
        return;
    }
    if (p->skiff % POOLS == POST_POOL) {
        if (h & A) {
            g->page = PLAY;
            g->sound = UI;
        }
        return;
    }
    unsigned key = h & (UP | DOWN | LEFT | RIGHT | A);
    if (!key || (key & (key - 1)))
        return;
    view->from = p->skiff;
    view->age = 0;
    int state = tryLock(p->skiff, key, &view->motion);
    if (state == p->skiff) {
        g->sound = RUSTLE;
        return;
    }
    p->skiff = state;
    g->save = 1;
    g->sound = view->motion == BOAT_MOVE ? SPLASH : TONE_LOW + lockLevel(state, state % POOLS);
    if (state % POOLS == DEN_POOL && !(p->works & PURL_FREE)) {
        p->works |= PURL_FREE;
        gainExperience(p, 8);
        g->sound = BIRD;
        view->motion = PURL_SAVED;
    }
    if (state % POOLS == POST_POOL) {
        if (!(p->works & POST_DELIVERED)) {
            p->works |= POST_DELIVERED;
            train(g, EXPLORING, 6);
            gainExperience(p, 14);
        }
        view->motion = POST_ARRIVES;
        g->sound = BELL;
    }
}
