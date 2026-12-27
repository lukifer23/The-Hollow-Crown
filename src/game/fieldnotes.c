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
    return closestDen(&g->p, k) >= 0 ? looking + k : roadTo(g->p.area, kinds[k].area);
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

const Chapter *windowChapter(const Save *p) {
    static const Chapter window[] = {
        {1,
         {0, GOOSE_TARGET, "Sketch a barley goose"},
         "Tor wants to see past the pear tree. A paper lamp can put an animal's shadow on the "
         "curtain. A goose, owl, ibex or crab will do.",
         "Try the barn south of Gannet Farm. Face a goose and hold L1 still. Or talk to Ivi and "
         "press Y to choose another animal."},
        {1,
         {0, HEALER, "Show Ivi one drawing"},
         "Tor can see one pear tree from his bed. Take your sketch to Ivi to make a paper lamp for "
         "his window.",
         "Talk to Ivi by the pear tree. Press Y, pick a ready drawing, then A. One lamp is enough. "
         "Ivi's four-page book is a separate request."},
        {0,
         {0, -1, "Tor has a paper lamp"},
         "Tor has a new view from his bed. Look up above Ivi's door by the pear tree to see which "
         "animal is keeping him company.",
         "Talk to Ivi and press Y to swap the lamp for free. Pages 5 to 8 fit the window. Press R1 "
         "to ask her how Tor liked it."}};
    return &window[p->nightlight ? 2 : p->hillside ? 1 : 0];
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
    g->wild.binding = true;
    g->page = FIELD_GUIDE;
    g->row = lampKind(&g->p);
    if (!g->p.hillside)
        g->row = BARLEY_GOOSE;
    else if (g->row < 0) {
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
    if (!same)
        g->save = 1;
    g->sound = same ? RUSTLE : CHIME;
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
        first ? (p->xp == MAX_XP ? "   XP full" : "   +12 XP") : "");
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
        } else if (c.hit & A) {
            if (sketched(&g->p, k))
                hangLight(g);
            else {
                // A request for directions is not proof of a sketch. The chosen
                // animal is a temporary trail like the ones in Ivi's field guide.
                if (!g->p.hillside && !hasLead(&g->p, Q_TOR)) {
                    addPage(&g->p.leads, Q_TOR);
                    g->save = 1;
                }
                pinDirection(g, -NMARKS - 1 - k);
                w->binding = false;
                g->page = PLAY;
                g->sound = RUSTLE;
                note(g, "Face the animal and hold L1 to draw");
            }
        } else if (move) {
            g->row = IVI_PAGES + (k - IVI_PAGES + move + KINDS - IVI_PAGES) % (KINDS - IVI_PAGES);
            g->sound = RUSTLE;
        }
    } else if (turnLeaf(g, c.hit)) {
        return;
    } else if (c.hit & B) {
        g->page = BOOK;
        g->row = EXPLORING;
    } else if (k >= LEAF_FOLK && (c.hit & A)) {
        int site = everybody[k - LEAF_FOLK].site;
        if (!folkAbout(&g->p, k - LEAF_FOLK)) {
            note(g, site == SHOW_JUDGE ? "Not today. There's a new judge every morning" :
                    (site == PELLEN || site == NERIS) && !greyOpen(&g->p) ? "First help Winnow in Ashbank" :
                    site == NERIS ? "First help Pellen clear the post road" : "They're not about just now");
            return;
        }
        g->page = PLAY;
        markSpot(g, site);
    } else if (k >= KINDS) {
        return;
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
    }
}
