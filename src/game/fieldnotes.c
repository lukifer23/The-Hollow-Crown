#include "memories.h"

// Positive pins identify local landmarks and people. The first NMARKS
// negative pins are valley sites. Animal pins are transient and can follow
// the target through an arch. They never replace a saved quest.
int fieldPin(const Game *g) {
    int k = -1 - NMARKS - g->pin;
    return (unsigned)k < KINDS ? k : -1;
}
const Task *fieldVisit(const Game *g, int k) {
    static const Task looking[KINDS] = {[MEADOW_HARE] = {0, WILD_TARGET, "Look for meadow hares"},
                                        [FOLD_LAMB] = {0, WILD_TARGET, "Look for cloud lambs"},
                                        [WIND_FAWN] = {0, WILD_TARGET, "Look for reed fawns"},
                                        [SKIMMER] = {0, WILD_TARGET, "Watch for river kites"},
                                        [BARLEY_GOOSE] = {0, WILD_TARGET, "Find the barley geese"},
                                        [LOCKET_OWL] = {0, WILD_TARGET, "Find a locket owl"},
                                        [FLINT_IBEX] = {0, WILD_TARGET, "Find a flint ibex"},
                                        [KETTLE_CRAB] = {0, WILD_TARGET, "Find a kettle crab"}};
    return g->p.area == kinds[k].area ? looking + k : roadTo(g->p.area, kinds[k].area);
}

Point animalLead(const Game *g) {
    int target = fieldPin(g);
    return animalTrail(g, target >= 0 ? target : unseenKind(&g->p));
}
Point animalTrail(const Game *g, int target) {
    const Save *p = &g->p;
    Point at = {p->x, p->z};
    float best = 1e6f;
    // Distant guidance is to the habitat, close guidance to the animal.
    for (int n = 0; n < g->wild.count; n++) {
        if (homeOf(&g->wild, n)->kind != target)
            continue;
        Point a = g->wild.animal[n].at;
        float d = dist(p->x - a.x, p->z - a.z);
        if (d < best) {
            best = d;
            at = a;
        }
    }
    if (best < 38)
        return at;
    int n = closestDen(p, target);
    if (n >= 0) {
        Point den = habitat[n].den;
        if (dist(p->x - den.x, p->z - den.z) < best)
            at = den;
    }
    return at;
}

const char *lampStory(int k) {
    switch (k) {
    case BARLEY_GOOSE:
        return "Tor made a paper goose. At night its shadow leans down to steal crumbs from his "
               "plate.";
    case LOCKET_OWL:
        return "Tor says the owl keeps watch at his window. Now the dark gets to have a friend "
               "too.";
    case KETTLE_CRAB:
        return "Tor taps his teaspoon on the window twice. Now I have to tap back every time I "
               "pass the door.";
    case FLINT_IBEX:
        return "Tor drew a mountain under the ibex. He's added a new peak each morning since.";
    default:
        return "Tor can see one pear tree from his bed. Can you bring him a view of the hills?";
    }
}
int lampKind(const Save *p) {
    for (int k = IVI_PAGES; k < KINDS; k++)
        if (kinds[k].stamp == p->nightlight)
            return k;
    return -1;
}
void bindWindow(Game *g) {
    if (!g->p.hillside)
        return;
    g->wild.binding = true;
    g->page = FIELD_GUIDE;
    g->row = lampKind(&g->p);
    if (g->row < 0) {
        g->row = IVI_PAGES;
        while (g->row < KINDS - 1 && !sketched(&g->p, g->row))
            ++g->row;
    }
    g->sound = RUSTLE;
}

static void hangLight(Game *g) {
    Save *p = &g->p;
    bool first = !p->nightlight;
    int k = g->row;
    if (k < IVI_PAGES || k >= KINDS || !sketched(p, k))
        return;
    bool same = k == lampKind(p);
    p->nightlight = kinds[k].stamp;
    g->save = 1;
    g->sound = CHIME;
    g->wild.binding = false;
    g->page = TALK;
    g->speaking = 0;
    if (first) {
        gainExperience(p, 12);
        train(g, CRAFT, 5);
    }
    if (same) {
        snprintf(g->msg, sizeof g->msg, "%s", lampStory(k));
        return;
    }
    const char *memory =
        first && heardStory(p, memoryIndex(HEALER), 0) ? "One more lamp for our family. " : "";
    snprintf(
        g->msg, sizeof g->msg, "%s%s%s", memory,
        k == LOCKET_OWL
            ? "Look! Two gold eyes on the curtain. Tor wants to leave the light on all night."
        : k == KETTLE_CRAB ? "Tor wanted to know how many legs it takes to walk off with my good "
                             "teapot. Now he can count them."
        : k == FLINT_IBEX
            ? "There. Tor traced the horns with his finger. Now he's drawing mountains."
            : "We put the goose by the pear tree. Tor says it can have the crusts from his supper.",
        first ? "   Window lamp   +12 XP" : "");
}

void guideInput(Game *g, Cmd c) {
    Wildlife *w = &g->wild;
    int k = g->row;
    int move = !!(c.hit & (RIGHT | DOWN)) - !!(c.hit & (LEFT | UP));
    if (c.hit & SELECT) {
        g->page = PLAY;
        w->binding = false;
    } else if (w->binding) {
        if (c.hit & B) {
            g->page = TALK;
            w->binding = false;
        } else if (c.hit & A)
            hangLight(g);
        else if (move) {
            for (int i = IVI_PAGES; i < KINDS; i++) {
                k = IVI_PAGES + (k - IVI_PAGES + move + KINDS - IVI_PAGES) % (KINDS - IVI_PAGES);
                if (sketched(&g->p, k))
                    break;
            }
            g->row = k;
        }
    } else if (c.hit & B) {
        g->page = BOOK;
        g->row = EXPLORING;
    } else if ((c.hit & Y) && k >= IVI_PAGES && sketched(&g->p, k) && g->p.area == FIELD) {
        pinDirection(g, nlandmarks + 1 + HEALER);
        g->page = PLAY;
        note(g, "Ask Ivi about Tor's window");
    } else if ((c.hit & X) && k >= IVI_PAGES && sketched(&g->p, k)) {
        w->call = k;
        w->chorus = 240;
        w->answer = outside(g->p.area) ? 55 : 0;
        w->range = 0;
        g->page = PLAY;
        g->sound = GOOSE_CALL + k - IVI_PAGES;
        note(g, w->answer ? "You copy the call and listen..." : "You practice the call");
    } else if (c.hit & A) {
        if (k < IVI_PAGES && !g->p.softStep) {
            if (g->p.tracked != Q_WILD)
                g->save = 1;
            trackQuest(g, Q_WILD);
            note(g, "Following Ivi's field guide");
        } else if (outside(g->p.area)) {
            bool clear = fieldPin(g) == k;
            pinDirection(g, clear ? 0 : -NMARKS - 1 - k);
            note(g, clear ? "Animal trail cleared" : "Following an animal trail");
        } else {
            note(g, "Find the trail outdoors");
        }
        g->page = PLAY;
    } else if (move) {
        g->row = (k + KINDS + move) % KINDS;
        g->sound = RUSTLE;
    }
}
