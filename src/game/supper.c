#include "game.h"

bool supperOpen(const Save *p) {
    return (p->sleeve & NETTLE_SAILED) != 0;
}

static int best(const Save *p) {
    return (p->pearYard / BEST_STEW) & 31;
}

bool validSupper(const Save *p) {
    unsigned k = p->pearYard;
    if (!k)
        return p->area != PEAR_YARD;
    if (!supperOpen(p) || !(k & PEAR_GATE) || (k & ~(unsigned)PEAR_BITS))
        return false;
    if ((k & BREAD_ASHORE) && (!(k & GUEST_PINDA) || !(k & GUEST_HESTER)))
        return false;
    if ((k & STEW_ASHORE) && ((k & PEAR_GUESTS) != PEAR_GUESTS || !(k & BREAD_ASHORE)))
        return false;
    if ((k & HOME_BY_SUPPER) && ((k & HOME_BY_SUPPER) == HOME_BY_SUPPER || !(k & STEW_ASHORE)))
        return false;
    if ((k & (WATCH_FED | FIRST_HELPING)) && !(k & HOME_BY_SUPPER))
        return false;
    if (!(k & STEW_ASHORE))
        return !best(p) && !(k & UNDER_SAIL);
    // A first hot supper has to be attainable on this particular set of clocks.
    // Sasha can be sent home afterward, but her friendship remains.
    DishBoat b;
    setBoat(&b, p, true);
    int lid = petBond(p, SASHA_PET) == BEST_OF_FRIENDS || (p->sleeve & FOUR_LETTERS);
    return best(p) >= b.par && best(p) <= b.warm + lid && best(p) <= COURSE_CAP;
}

static const Chapter placesAtTable[] = {
    {1,
     {0, PEAR_DOOR, "The green door"},
     "Four guests in Brindlewick. Pip's filling the dining table with water. Marn says to hurry.",
     "Inside the Copper Kettle in Brindlewick, look beside the way out."},
    {1,
     {0, SUPPER_PINDA, "Pinda's rolls"},
     "Somebody has to stay on watch when everybody goes to supper. Pip has a plan. Ask Pinda and "
     "Hester for bread.",
     "Ask Pinda by the bells, in the near left corner of Marn's pear yard."},
    {1,
     {0, SUPPER_HESTER, "Hester's loaf"},
     "Bread at both ends of the garden. We need a hot loaf to make a bed for the stew.",
     "Ask Hester at the little walking tree to the right of the gate."},
    {1,
     {0, SUPPER_HEAD, "Bring the bread round"},
     "Pip's little boat brings the supper round the table. Catch both loaves and bring them to the "
     "landing while they're hot.",
     "Try the boat at the end nearest the gate. Each stroke turns the clocks. L shows one stroke."},
    {1,
     {0, SUPPER_TAVI, "Tavi's stove"},
     "A boatload of bread! Now the far end of the table. Somebody is winding up a stove.",
     "Go to the far left corner by the clock. Tavi has something to put in the stew."},
    {1,
     {0, SUPPER_NETTY, "A delivery from Netty"},
     "There's a sail on the stew. There's a letter on the sail. Where's the post runner?",
     "Find Netty in the far right corner. Look for the signpost."},
    {1,
     {0, SUPPER_HEAD, "The first hot supper"},
     "All four kitchens are open. A bell, a clock, an oar and a walking tree. Bring back one "
     "helping from each.",
     "Use the boat again. You can go either way or wait under a lid. Bring it all to the landing."},
    {1,
     {0, LATE_BENCH, "One place left"},
     "The first supper has gone down the table. Nobody has taken the last place.",
     "Go round to the empty seat beyond the far end of the table, under the pears."},
    {0,
     {0, -1, "The late tray"},
     "The last supper goes to the person on watch. Today four people went with it. It was cold by "
     "the time they came back.",
     "Speak to Brim aboard the Long Table and to Marn in Brindlewick. Come back to the boat for "
     "another go."},
    {0,
     {0, -1, "The extra chair"},
     "We pulled a chair out under the pears. Whoever comes off watch can have a whole supper. "
     "Somebody always stays.",
     "Ask Brim and Marn about the night watch. Go back to the little boat whenever you like."}};

const Chapter *supperChapter(const Save *p) {
    unsigned k = p->pearYard;
    return placesAtTable + (!(k & PEAR_GATE)        ? 0
                            : !(k & GUEST_PINDA)    ? 1
                            : !(k & GUEST_HESTER)   ? 2
                            : !(k & BREAD_ASHORE)   ? 3
                            : !(k & GUEST_TAVI)     ? 4
                            : !(k & GUEST_NETTY)    ? 5
                            : !(k & STEW_ASHORE)    ? 6
                            : !(k & HOME_BY_SUPPER) ? 7
                            : k & LATE_TRAY         ? 8
                                                    : 9);
}

const Task *supperTask(const Save *p, int quest) {
    if (quest != Q_SUPPER || !supperOpen(p) || completed(p, quest))
        return NULL;
    const Task *t = &supperChapter(p)->task;
    int area = sites[t->site].area;
    return area == p->area ? t : roadTo(p->area, area);
}

const char *supperHint(const Save *p, int quest) {
    return quest == Q_SUPPER && supperOpen(p) ? supperChapter(p)->hint : NULL;
}

static void setPlace(Game *g, unsigned bit, int xp) {
    if (g->p.pearYard & bit)
        return;
    g->p.pearYard |= bit;
    gainExperience(&g->p, xp);
    g->save = 1;
}

const char *supperAsk(Game *g, int site) {
    unsigned k = g->p.pearYard;
    if (!(k & HOME_BY_SUPPER))
        return NULL;
    if (site == GALLEY_BRIM && !(k & WATCH_FED)) {
        setPlace(g, WATCH_FED, 0);
        if (k & LATE_TRAY)
            return "Heard the wheels? We ran the little boat the whole length of the ship. Nip "
                   "rode it once. Now it says NO PASSENGERS.";
        return "Nip's left a gap in every watch bill. Says that's the time you spend sitting down "
               "with the last one in.";
    }
    if (site == INNKEEPER && !(k & FIRST_HELPING) && !needsDawn(&g->p)) {
        setPlace(g, FIRST_HELPING, 0);
        return k & EXTRA_CHAIR ? "Last night two strangers came in by the green door. Each thought "
                                 "the other one was waiting up for them. Both stayed till morning."
                               : "Pip went out with the tray at eight. Came back at ten with the "
                                 "bowl empty. And a whole window box full of sea pinks.";
    }
    return NULL;
}

static void openMeal(Game *g, int mode) {
    g->page = SUPPER_PAGE;
    g->meal.mode = mode;
    g->meal.age = g->meal.row = g->meal.story = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}
static void closeMeal(Game *g) {
    g->page = PLAY;
    g->meal = (Supper){0};
    g->sound = UI;
}

const char *supperVisit(Game *g, int site) {
    Save *p = &g->p;
    if (!supperOpen(p) || site < PEAR_DOOR || site > LATE_BENCH || p->area != sites[site].area)
        return NULL;
    unsigned k = p->pearYard;
    g->meal = (Supper){0};
    if (site == PEAR_DOOR) {
        enter(g, PEAR_YARD, 0, -7.1f);
        if (!k) {
            setPlace(g, PEAR_GATE, 0);
            leadQuest(g, Q_SUPPER);
            openMeal(g, YARD_NOTE);
        }
    } else if (site == PEAR_OUT) {
        enter(g, INN, -2.92f, -3.15f);
    } else if (site >= SUPPER_PINDA && site <= SUPPER_HESTER) {
        int i = site - SUPPER_PINDA;
        g->meal.guest = i;
        setPlace(g, GUEST_PINDA << i, 5);
        openMeal(g, AT_THE_HEAD);
    } else if (site == SUPPER_HEAD) {
        bool stew = (k & BREAD_ASHORE) != 0;
        unsigned need = stew ? PEAR_GUESTS : GUEST_PINDA | GUEST_HESTER;
        if ((k & need) != need) {
            openMeal(g, YARD_NOTE);
            g->meal.story = 1;
        } else {
            setBoat(&g->meal.boat, p, stew);
            openMeal(g, ABOARD_FERRY);
        }
    } else if (!(k & STEW_ASHORE)) {
        openMeal(g, YARD_NOTE);
        g->meal.story = 1;
    } else if (k & HOME_BY_SUPPER)
        openMeal(g, OLD_SEAT);
    else
        openMeal(g, LAST_PLACE);
    return NULL;
}

static void serve(Game *g) {
    DishBoat *b = &g->meal.boat;
    if (b->want == BREAD_PORTS)
        setPlace(g, BREAD_ASHORE, 15);
    else {
        setPlace(g, STEW_ASHORE, 25);
        if (!best(&g->p) || best(&g->p) > b->steps) {
            g->p.pearYard = (g->p.pearYard & ~(31u * BEST_STEW)) | (unsigned)b->steps * BEST_STEW;
            g->save = 1;
        }
        if (b->clock && !b->helped)
            setPlace(g, UNDER_SAIL, 0);
    }
    openMeal(g, SERVED);
    g->sound = BELL;
}

// Clock play is opt-in. A player can stop the clock, undo, or set
// out again with the same batch, even at the last cold stroke.
static void ferry(Game *g, unsigned h) {
    DishBoat *b = &g->meal.boat;
    if (h & (START | B | SELECT)) {
        if (b->clock) {
            b->clock = false;
            b->order = 0;
            b->beat = 0;
            b->helped = true;
            g->sound = UI;
        } else
            closeMeal(g);
        return;
    }
    if (h & X) {
        if (b->steps)
            --b->steps;
        b->clock = false;
        b->helped = true;
        b->beat = 0;
        b->hint = b->order = 0;
        g->sound = RUSTLE;
        return;
    }
    if (h & Y) {
        if (b->steps || b->beat) {
            // Starting over should take a deliberate second press.
            if (b->hint != 5) {
                b->hint = 5;
                b->clock = false;
                b->helped = true;
                b->order = 0;
                g->sound = UI;
                return;
            }
            setBoat(b, &g->p, b->want == STEW_PORTS);
        } else {
            b->clock = !b->clock;
            b->order = 0;
        }
        g->sound = CHIME;
        return;
    }
    if ((h & R) && !b->covered && b->warm < COURSE_CAP &&
        (g->p.pets & WALKIES || g->p.sleeve & FOUR_LETTERS)) {
        b->covered = true;
        b->warm++;
        g->sound = RUSTLE;
        return;
    }
    if (h & L) {
        int len;
        int step = boatWay(b, &len);
        b->hint = len < 0 ? 4 : 2 - step;
        b->helped = true;
        b->clock = false;
        b->order = 0;
        b->beat = 0;
        g->sound = UI;
        return;
    }
    if (b->steps >= b->warm)
        return;
    // The first positive berth is Pinda, on the left at the landing.
    // Keep each key's direction around the canal even at the far bend.
    int d = !!(h & LEFT) - !!(h & RIGHT);
    if (b->clock) {
        if (d || (h & A))
            b->order = (h & A) ? 0 : d;
        if (++b->beat < BOAT_TICKS)
            return;
        d = b->order;
    } else if (!(h & A) && !d)
        return;
    else if (h & A)
        d = 0;
    unsigned have = b->cargo[b->steps];
    if (boatStep(b, d)) {
        g->sound = b->cargo[b->steps] != have ? CHIME : d ? SPLASH : UI;
        if (boatHome(b))
            serve(g);
    }
}

void supperInput(Game *g, Cmd c) {
    Supper *m = &g->meal;
    if (m->age < 36000)
        ++m->age;
    unsigned h = c.hit;
    if (m->mode == ABOARD_FERRY) {
        ferry(g, h);
        return;
    }
    if (h & (START | B | SELECT)) {
        if (m->mode == LAST_PLACE && m->story)
            m->story = 0;
        else
            closeMeal(g);
        return;
    }
    if (m->mode == LAST_PLACE) {
        if (!m->story && (h & (LEFT | RIGHT | UP | DOWN))) {
            m->row ^= 1;
            g->sound = UI;
        } else if (h & A) {
            if (!m->story) {
                m->story = 1;
                g->sound = RUSTLE;
            } else {
                if (!(g->p.pearYard & HOME_BY_SUPPER) && (g->p.pearYard & STEW_ASHORE))
                    setPlace(g, m->row ? EXTRA_CHAIR : LATE_TRAY, 60);
                openMeal(g, AT_SUPPER);
                g->sound = BELL;
            }
        }
    } else if (m->mode == OLD_SEAT && h & X) {
        openMeal(g, AT_SUPPER);
    } else if ((m->mode == AT_SUPPER || m->mode == AT_THE_HEAD) && h & A &&
               m->story < (m->mode == AT_SUPPER ? 3 : 1)) {
        m->story++;
        g->sound = RUSTLE;
    } else if (h & A)
        closeMeal(g);
}
