#include "fieldcraft.h"
#include "game.h"

// Who came on this walk? Friends in their own homes, on watch in the
// village or waiting at the coast keep those places in the Friends book.
static bool sitting(const Save *p, int n) {
    switch (n) {
    case SITTING_DOG:   return p->pets & WALKIES;
    case SITTING_HARE:  return following(p, HARE);
    case SITTING_DRAKE: return following(p, BELLWING);
    case SITTING_BIRD:  return p->pets & ON_SHOULDER;
    }
    return false;
}

int sittingWith(const Save *p, int row) {
    for (int n = 1; n < SITTING_COUNT; ++n)
        if (sitting(p, n) && row-- == 0)
            return n;
    return SITTING_ALONE;
}

int sittingCount(const Save *p) {
    int count = 0;
    for (int i = 1; i < SITTING_COUNT; ++i)
        count += sitting(p, i);
    return count;
}

static int leaves(const Game *g) {
    switch (g->portrait.tab) {
    case PORTRAIT_SELF:   return sittingCount(&g->p);
    case PORTRAIT_GEAR:   return g->p.weapon ? weaponCount(&g->p) : 0;
    case PORTRAIT_SKILLS: return SKILL_COUNT;
    case PORTRAIT_MAGIC:  return 3;
    case PORTRAIT_ROAD:   return 5;
    }
    return 0;
}

// Never construct a second inventory. Both views of the roll go through
// the workshop reader, including ownership and binding validation.
static int firstArm(const Save *p) {
    for (int i = 0; i < weaponCount(p); ++i)
        if (gear[i].id == p->weapon)
            return i;
    return 0;
}

static void resetView(Game *g, int tab, bool spare) {
    Save different;
    const Save *p = &g->p;
    if (spare && layOut(p, &different))
        p = &different;
    g->portrait = (Portrait){.tab = tab, .spare = p != &g->p,
                             .row = tab == PORTRAIT_GEAR ? firstArm(p) : 0};
}

const Save *portraitKit(const Game *g, Save *view) {
    const Portrait *q = &g->portrait;
    const Save *p = &g->p;
    if (g->page != PORTRAIT_PAGE)
        return p;
    if (q->spare && layOut(p, view))
        return view;
    if (q->tab != PORTRAIT_GEAR || !p->weapon || (unsigned)q->row >= (unsigned)weaponCount(p))
        return p;
    int id = gear[q->row].id;
    if (p->weapon == id && !q->other)
        return p;
    *view = *p;
    view->weapon = id;
    if (q->other)
        swapArm(view, id);
    return view;
}

void foldPortrait(Game *g) {
    resetView(g, g->portrait.tab, false);
}

void openPortrait(Game *g) {
    resetView(g, PORTRAIT_SELF, false);
    g->page = PORTRAIT_PAGE;
    g->sound = RUSTLE;
    g->notice = 0;
}

// Reuse the pack's exact switch. A quiet change may never spend the
// roll, move a pin or put a saved technique on an unowned arm.
static void takeArm(Game *g) {
    Portrait *q = &g->portrait;
    Save view;
    if (q->tab != PORTRAIT_GEAR || q->spare || portraitKit(g, &view) == &g->p ||
        gearTrouble(g) || !validTrove(&view) || !validHammer(&view)) {
        q->confirm = false;
        return;
    }
    if (!q->confirm) {
        q->confirm = true;
        g->sound = UI;
        return;
    }
    if (!equipArm(&g->p, view.weapon, q->other)) {
        q->confirm = false;
        return;
    }
    g->save = 1;
    g->sound = STEEL;
    resetView(g, PORTRAIT_GEAR, false);
}

void portraitInput(Game *g, Cmd c) {
    Portrait *q = &g->portrait;
    unsigned h = c.hit;
    if (g->page != PORTRAIT_PAGE)
        return;
    q->turn = remainderf(q->turn + clamp(c.turn, -1, 1) * .047f, 2 * PI);
    if (!h)
        return;
    g->sound = UI;
    if (h & (B | START | SELECT)) {
        if ((h & B) && q->study)
            q->study = 0;
        else if ((h & B) && q->confirm)
            q->confirm = false;
        else if ((h & B) && q->detail)
            q->detail = false;
        else if ((h & B) && q->spare)
            resetView(g, q->tab, false);
        else {
            *q = (Portrait){0};
            g->page = PAUSE;
        }
        return;
    }
    if (q->confirm) {
        if (h == A)
            takeArm(g);
        return;
    }
    if (q->tab == PORTRAIT_GEAR) {
        if (h == SPRINT) {
            q->study = !q->study;
            return;
        }
        if (q->study) {
            // A never puts on the weapon under the inset. Cancel returns
            // to the same trial fitting, including a spare roll.
            int n = FIELD_STYLES + 1;
            int step = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
            q->study = 1 + (q->study - 1 + n + step) % n;
            return;
        }
    }
    if (h == SPRINT && q->tab == PORTRAIT_SKILLS && !q->spare) {
        openNotebook(g, q->row);
        return;
    }
    int tab = !!(h & R) - !!(h & L), d = !!(h & DOWN) - !!(h & UP);
    if (tab) {
        resetView(g, (q->tab + PORTRAIT_TABS + tab) % PORTRAIT_TABS, q->spare);
        g->sound = RUSTLE;
    } else if (h == X) {
        // Use the workshop's comparison, recovery and confirmation screens.
        resetView(g, q->tab, false);
        visitBench(g, BENCH_ROLL);
    } else if (h == Y && g->p.spare) {
        resetView(g, q->tab, !q->spare);
    } else if (d && leaves(g) > 1 && !(q->tab == PORTRAIT_GEAR && q->spare)) {
        int n = leaves(g);
        q->row = (q->row + n + d) % n;
        if (q->tab == PORTRAIT_MAGIC && !handLearned(g->p.school, q->row))
            q->detail = false;
        q->other = false;
    } else if (q->tab == PORTRAIT_GEAR && g->p.weapon && !q->spare &&
               (h == LEFT || h == RIGHT) && ownsArm(&g->p, armOf(gear[q->row].id))) {
        q->other = !q->other;
    } else if (h == A) {
        if (q->tab == PORTRAIT_GEAR)
            takeArm(g);
        else if (q->tab != PORTRAIT_MAGIC || handLearned(g->p.school, q->row))
            q->detail = !q->detail;
    }
}
