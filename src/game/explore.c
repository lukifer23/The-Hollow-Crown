#include "game.h"

_Static_assert(BELL_CUT == 24 && PASS_BOWL - BELL_CUT == 6 && LAUREL_POST - PASS_BOWL == 10 &&
                   NMARKS - LAUREL_POST < 31,
               "review discovery banks");

bool seenPlace(const Save *p, int id) {
    if ((unsigned)id >= NMARKS)
        return false;
    if (id >= LAUREL_POST)
        return p->passRead & (1u << (id - LAUREL_POST));
    if (id >= PASS_BOWL)
        return p->shore & (1 << (id - PASS_BOWL));
    return id < BELL_CUT ? p->placesRead & (1 << id) : p->cutRead & (1 << (id - BELL_CUT));
}
int readCount(const Save *p) {
    return __builtin_popcount((unsigned)p->placesRead) + __builtin_popcount((unsigned)p->cutRead) +
           __builtin_popcount((unsigned)p->shore) + __builtin_popcount(p->passRead);
}

int nearbyPlace(const Game *g) {
    const Save *p = &g->p;
    if (p->area != FIELD || g->gait.gliding || g->gait.over || g->y > .3f ||
        (fabsf(p->x) < 18 && fabsf(p->z - 24) < 55))
        return -1;
    int best = -1;
    float nearest = 2.97f;
    for (int i = 0; i < NMARKS; ++i) {
        const Waymark *m = waymarks + i;
        float x = fabsf(p->x - m->x), z = fabsf(p->z - m->z);
        float d = m->d ? dist(fmaxf(0, x - m->w), fmaxf(0, z - m->d)) : dist(x, z) - m->w;
        if (i == FOUNTAIN_HEAD && p->x > 197)
            continue;
        if (d < nearest) {
            nearest = d;
            best = i;
        }
    }
    return best;
}

// A stationary worker can overlap the only easy approach to a clue.
// Offer the same interaction during the greeting, with exactly the same reach.
int sharedPlace(const Game *g) {
    if (g->page != TALK || g->stories.mode ||
        (g->dialog != EDA && g->dialog != JORY && g->dialog != BESS && g->dialog != KIT))
        return -1;
    return nearbyPlace(g);
}

int markedPlace(const Save *p, int row) {
    if (row <= 0)
        return -1;
    for (int i = 0; i < NMARKS; ++i)
        if (seenPlace(p, i) && !--row)
            return i;
    return -1;
}
void readPlace(Game *g, int id) {
    lowerBow(g);
    g->page = WAYSIDE;
    g->inspected = id;
    g->school.keel = false;
    g->notice = 0;
    g->sound = UI;
    if (!seenPlace(&g->p, id)) {
        if (id < BELL_CUT)
            g->p.placesRead |= 1 << id;
        else if (id >= LAUREL_POST)
            g->p.passRead |= 1u << (id - LAUREL_POST);
        else if (id >= PASS_BOWL)
            g->p.shore |= 1 << (id - PASS_BOWL);
        else
            g->p.cutRead |= 1 << (id - BELL_CUT);
        train(g, EXPLORING, 3);
        gainExperience(&g->p, 3);
        g->save = 1;
        g->sound = CHIME;
    }
}

// Route to a bridge by the full crossing distance. Once on the deck point
// straight along it until the far abutment is clear.
void guideCrossing(const Save *p, Point *to) {
    float from = p->z - greyZ(p->x), there = to->z - greyZ(to->x);
    if (fabsf(there) < .1f)
        return;
    int near = bridgeNear(p->x);
    float side = there < 0 ? -1 : 1;
    if (near >= 0 && fabsf(from) < 5.4f) {
        float x = crossings[near];
        *to = (Point){x, greyZ(x) + side * 6};
    } else if (from * there < 0) {
        float best = 1e6f;
        Point via = *to;
        for (int k = 0; k < nCrossings; k++) {
            float x = crossings[k], z = greyZ(x);
            float cost = dist(p->x - x, p->z - z) + dist(to->x - x, to->z - z);
            if (cost < best) {
                best = cost;
                via = (Point){x, z - side * 5.41f};
            }
        }
        *to = via;
    }
}
