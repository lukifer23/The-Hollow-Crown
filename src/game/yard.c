#include "game.h"

// The little lamp is called a two-hander. There's a dent in each handle.
// One is quite round. The other is the shape of Dot's thumb.
static const Chapter trialPages[] = {
    {1, {0, YARD_GATE, "Find the west yard"},
     "Dot needs somebody to take the other end. There's a door past the wardens' board.",
     "Look on the west side of Owlhold, beyond the stove. Bring your knitted owl."},
    {1, {0, YARD_POST, "One narrow bridge"},
     "One of us has to hold the bridge while the other crosses. Or try the shield drill with the Stag.",
     "Stand on a crescent and switch with Y. In a bout, step aside when the Stag lowers its horns."},
    {1, {0, YARD_POST, "The split road"},
     "Now we have to find each other across two bridges. Or take on the Hare. She's fast.",
     "The suns work in pairs too. In a bout watch the Hare's second cut before striking."},
    {1, {0, YARD_POST, "The last crossing"},
     "Bring both ends home. The last bout takes two of us as well. Dot can catch a shield.",
     "Y changes places in the drill. In a bout use Y to change opponents after a touch."},
    {1, {0, YARD_BELL, "Ring it together"},
     "Dot wants to show me something at the back of the yard. A bell with two handles.",
     "Go past the practice floor, to the big bell. Take one handle."},
    {0, {0, -1, "Both ends home"},
     "Dot and I rang the bell for two. Nobody has to take the whole weight alone.",
     "Try the last crossing with the lamp lit. Press Y at the lesson. Find Talla's fitting on the west wall."}
};
bool yardOpen(const Save *p) {
    return (p->hold & OWL_BADGE) != 0;
}
int yardScores(unsigned k) {
    return ((k / BRIDGE_MARK) | (k / BOUT_MARK)) & 7;
}
int yardRound(unsigned k) {
    int marks = yardScores(k);
    for (int i = 0; i < YARD_ROUNDS; ++i)
        if (!(marks & (1 << i)))
            return i;
    return YARD_ROUNDS;
}
bool validYard(const Save *p) {
    unsigned k = p->trials;
    if (!k)
        return p->area != DRILL_YARD;
    if (!yardOpen(p) || !(k & YARD_ENTERED) || (k & ~YARD_MASK))
        return false;
    int marks = yardScores(k), fit = (k / FITTING) & 3;
    if ((k & YARD_READ && !(k & HALL_SIGNED)) || marks != (1 << yardRound(k)) - 1 || (k & HALL_SIGNED && marks != 7))
        return false;
    if (((k / CLEAN_MARK) & 7) & ~(k / BOUT_MARK))
        return false;
    return fit < FITTINGS && (!fit || (k & FITTING_PAID)) && (!(k & FITTING_PAID) || (p->flags & ARMED));
}
const Chapter *yardChapter(const Save *p) {
    return trialPages + (!p->trials ? 0 : p->trials & HALL_SIGNED ? 5 : 1 + yardRound(p->trials));
}
const Task *yardTask(const Save *p, int quest) {
    if (quest != Q_TRIALS || !yardOpen(p) || completed(p, quest))
        return NULL;
    const Task *task = &yardChapter(p)->task;
    int area = sites[task->site].area;
    return area == p->area ? task : roadTo(p->area, area);
}
const char *yardHint(const Save *p, int quest) {
    return quest == Q_TRIALS && yardOpen(p) ? yardChapter(p)->hint : NULL;
}
const char *yardAsk(Game *g, int site) {
    // Let Brock and Dot finish any news or hunting business first.
    if (site != DOT || !(g->p.trials & HALL_SIGNED) || (g->p.trials & YARD_READ))
        return NULL;
    g->p.trials |= YARD_READ;
    g->save = 1;
    return (g->p.trials & (4 * BOUT_MARK))
        ? "You know just when to call for help. Took Brock six winters to learn that. Took me seven."
        : "I got across. I stopped on the other side to look at you coming after me. I don't usually get to see that bit.";
}

const char *gripName(int fit) {
    static const char *const names[FITTINGS] = {"Oak grip", "Reed grip", "Bell guard"};
    return names[fit];
}
int swordGrip(const Save *p) {
    return holds(p, SWORD) || longReady(p) ? ORIGINAL_GRIP : (p->trials / FITTING) & 3;
}
// Crosscut lasts 22 ticks, Return cut 19. Even the quickest fitting
// leaves room for their full motion (Return cut comes four ticks sooner).
int yardDelay(int fit) {
    return fit == QUICK_GRIP ? 23 : fit == HEAVY_GRIP ? 30 : 26;
}
int yardParry(int fit) {
    return fit == QUICK_GRIP ? 7 : fit == HEAVY_GRIP ? 14 : 10;
}
int guardWindow(const Save *p, bool gentle) {
    int fit = p->weapon == SWORD ? swordGrip(p) : ORIGINAL_GRIP;
    return yardParry(fit) + (gentle ? 8 : 0) + (p->outfit == FEATHER_MAIL ? 5 : 0)
           + (ovenRing(p, p->weapon) ? 6 : 0);
}
int parryWindow(const Game *g) {
    return guardWindow(&g->p, !g->opt.mode);
}
const char *yardName(int round) {
    static const char *const names[YARD_ROUNDS] = {"Narrow bridge", "Split road", "Two at once"};
    return names[round];
}
static void go(Game *g, int area, float x, float z, float facing) {
    enter(g, area, x, z);
    g->face = g->p.yaw = facing;
    g->pitch = .14f;
    g->save = 1;
    g->page = PLAY;
    g->sound = FOOT;
}
static void openYard(Game *g, int mode) {
    unsigned k = g->p.trials;
    int n = yardRound(k);
    g->page = YARD_PAGE;
    g->yard = (Yard){.mode = mode, .round = n == YARD_ROUNDS ? 0 : n, .fit = (k / FITTING) & 3};
    g->notice = 0;
    g->sound = RUSTLE;
}
const char *yardVisit(Game *g, int site) {
    Save *p = &g->p;
    if (!yardOpen(p))
        return NULL;
    if (site == YARD_GATE && p->area == OWLHOLD) {
        bool first = !p->trials;
        if (first) {
            p->trials = YARD_ENTERED;
            leadQuest(g, Q_TRIALS);
        }
        // Clear the knob behind the traveler. On a cart visit come
        // down the right of the mat with the little flag in view.
        if (!g->pin && p->tracked == Q_DRIVER && driverChapter(p)->task.site == SOUP_CART)
            go(g, DRILL_YARD, 2.47f, -5.75f, .96f);
        else
            go(g, DRILL_YARD, 0, -5.38f, 0);
        if (first)
            openYard(g, YARD_WELCOME);
        return NULL;
    }
    if (p->area != DRILL_YARD)
        return NULL;
    switch (site) {
    case DRILL_OUT:
        if (!g->pin && p->tracked == Q_DRIVER && nextBowl(p->convoy))
            go(g, OWLHOLD, -5.88f, 4.66f, -2.886f);
        else
            go(g, OWLHOLD, -6.01f, 7.12f, PI/2);
        break;
    case YARD_POST: openYard(g, YARD_BOARD); break;
    case YARD_FORGE: openYard(g, YARD_BENCH); break;
    case YARD_CARVING: openYard(g, YARD_LOG); break;
    case YARD_BELL:
        if (yardRound(p->trials) != YARD_ROUNDS)
            return "There are two ropes, both too short. There's a stool and a padlock. 'We've got to do the crossings first,' says Dot.";
        if (!(p->trials & HALL_SIGNED)) {
            p->trials |= HALL_SIGNED;
            gainExperience(p, 80);
            train(g, EXPLORING, 6);
            g->save = 1;
        }
        openYard(g, YARD_RETURN);
        g->sound = BELL_DROP;
        break;
    }
    return NULL;
}
static void leave(Game *g) {
    g->page = PLAY;
    g->sound = RUSTLE;
    g->yard = (Yard){0};
}
static void fitGuard(Game *g) {
    Save *p = &g->p;
    int fit = g->yard.fit;
    if (p->area != DRILL_YARD || !yardOpen(p) || !(p->trials & YARD_ENTERED) ||
        !(p->flags & ARMED) || (unsigned)fit >= FITTINGS)
        return;
    if (fit != (int)((p->trials / FITTING) & 3)) {
        if (!(p->trials & FITTING_PAID)) {
            if (p->gold < FIT_COST || !stock(p, SKY_GLASS)) {
                g->yard.message = SAY_SHORT;
                g->yard.mode = YARD_BENCH;
                return;
            }
            if (!changeStock(p, SKY_GLASS, -1))
                return;
            p->gold -= FIT_COST;
            p->trials |= FITTING_PAID;
        }
        p->trials = (p->trials & ~(3u * FITTING)) | (fit * FITTING);
        g->save = 1;
    }
    leave(g);
    note(g, longReady(p) ? "Fitted to Sunsteel   /   Longwatch is still ready" : holds(p, SWORD) ? "Fitted to Sunsteel   /   Bodkin is still ready" : gripName(fit));
    g->sound = TONGS;
}
void yardResult(Game *g, bool won) {
    Yard *y = &g->yard;
    if (y->mode != YARD_FLOOR || g->p.area != DRILL_YARD || (unsigned)y->round >= YARD_ROUNDS ||
        y->round > yardRound(g->p.trials))
        return;
    y->won = won;
    y->mode = YARD_RESULT;
    y->time = 0;
    g->sound = won ? CHIME : WEIGHT;
    y->newMark = false;
    if (!won || y->sample)
        return;
    if (y->round == 2)
        stampRematch(g, YARD_CALL);
    unsigned add = (y->bout ? BOUT_MARK : BRIDGE_MARK) << y->round;
    if (y->bout && y->lives == 3)
        add |= CLEAN_MARK << y->round;
    if (add & ~g->p.trials) {
        y->newMark = !(yardScores(g->p.trials) & (1 << y->round));
        g->p.trials |= add;
        if (y->newMark)
            gainExperience(&g->p, 30);
        g->save = 1;
    }
}
static void beginTrial(Game *g) {
    Yard *y = &g->yard;
    *y = (Yard){.mode = YARD_FLOOR, .round = y->round, .bout = y->bout, .fit = y->fit,
                .sample = y->sample, .tile = {1,3}, .stick = true, .lit = y->lit};
    if (y->bout)
        startBout(y);
    g->sound = TONE_MIDDLE;
}
static void choose(Game *g, bool bout) {
    g->yard.mode = YARD_BRIEF;
    g->yard.bout = bout;
    g->yard.lit = false;
    g->yard.time = 0;
    g->sound = FOOT;
}

// South edge first. A small mark holds down all the matching bridges.
// Boards lock under a boot so opening the other side can never drop you.
static const char yardPaths[YARD_ROUNDS][GRID_CELLS + 1] = {
    "#...#" "#m..#" "##M##" "#..m#" "#o.o#",
    "....." "m...s" "#S#M#" "s.#.m" "#o.o#",
    "....s" "#S#M#" "m...s" "#M#S#" "so.o#"
};
char yardTile(int round, int cell) {
    if ((unsigned)round >= YARD_ROUNDS || (unsigned)cell >= GRID_CELLS)
        return '#';
    return yardPaths[round][cell];
}
int yardGoal(int a, int b) {
    return (a == 21 && b == 23) || (b == 21 && a == 23);
}
int yardStep(int round, int a, int b, int step) {
    if (yardTile(round, a) == '#' || yardTile(round, b) == '#' ||
        (step != -5 && step != 5 && step != -1 && step != 1))
        return -SAY_OFF;
    int next = a + step;
    char c = yardTile(round, next);
    if (c == '#' || (step == 1 && a%5 == 4) || (step == -1 && !(a%5)))
        return -SAY_OFF;
    if (next == b)
        return -SAY_TOGETHER;
    if (c == 'M' && yardTile(round, b) != 'm')
        return -SAY_MOON;
    if (c == 'S' && yardTile(round, b) != 's')
        return -SAY_SUN;
    return next;
}
// Changing hands without moving a boot doesn't shift the weight.
// Dot can brace the pole for a third step. Both paths work unassisted.
static int sameEnd(const Yard *y) {
    return y->active ? -y->load : y->load;
}
bool needsHand(const Yard *y) {
    return y->lit && sameEnd(y) == 2 && !y->brace;
}
static void crossBridge(Game *g, Cmd c) {
    Yard *y = &g->yard;
    if (c.hit & X) {
        beginTrial(g);
        return;
    }
    if (y->stepping) {
        if (!--y->stepping && yardGoal(y->tile[0], y->tile[1]))
            yardResult(g, true);
        return;
    }
    if (c.hit & Y) {
        y->active ^= 1;
        y->stick = true;
        y->timeout = 0;
        g->sound = y->active ? TONE_HIGH : TONE_LOW;
        return;
    }
    if ((c.hit & A) && needsHand(y)) {
        y->brace = y->helped = true;
        y->message = SAY_BRACE;
        y->timeout = 115;
        g->sound = TONE_MIDDLE;
        return;
    }
    int step = c.hit & LEFT ? -1 : c.hit & RIGHT ? 1 : c.hit & UP ? 5 : c.hit & DOWN ? -5 : 0;
    if (fabsf(c.x) < .37f && fabsf(c.z) < .37f)
        y->stick = false;
    if (!step && !y->stick && (fabsf(c.x) > .62f || fabsf(c.z) > .62f)) {
        step = fabsf(c.z) > fabsf(c.x) ? (c.z > 0 ? 5 : -5) : (c.x > 0 ? 1 : -1);
        y->stick = true;
    }
    if (!step)
        return;
    int *who = &y->tile[y->active];
    int next = yardStep(y->round, *who, y->tile[y->active^1], step);
    if (next < 0) {
        y->message = -next;
        y->timeout = 144;
        g->sound = WEIGHT;
        return;
    }
    if (y->lit) {
        if (sameEnd(y) >= 3 || needsHand(y)) {
            y->message = SAY_WEIGHT;
            y->timeout = 144;
            g->sound = WEIGHT;
            return;
        }
        int load = sameEnd(y) > 0 ? sameEnd(y) + 1 : 1;
        y->load = y->active ? -load : load;
        y->brace = false;
    }
    if (y->turns < 9999)
        ++y->turns;
    y->timeout = 0;
    y->from = *who;
    *who = next;
    y->stepping = 10;
    char k = yardTile(y->round, next);
    g->sound = k == 's' ? TONE_TOP : k == 'm' ? TONE_MIDDLE : k == 'o' ? CHIME : FOOT;
}
static void backToBoard(Game *g) {
    int round = g->yard.round, fit = g->yard.fit;
    bool bench = g->yard.sample;
    openYard(g, bench ? YARD_BENCH : YARD_BOARD);
    g->yard.round = round;
    if (bench)
        g->yard.fit = fit;
}
void yardInput(Game *g, Cmd c) {
    unsigned h = c.hit;
    Yard *y = &g->yard;
    Save *p = &g->p;
    if (y->mode == YARD_PAUSE) {
        if (h & B)
            backToBoard(g);
        else if (h & (A | SELECT | START))
            y->mode = YARD_FLOOR;
        return;
    }
    y->time = (y->time + 1) % 36000;
    if (y->timeout)
        --y->timeout;
    if (y->mode == YARD_FLOOR) {
        if ((h & (SELECT | START)) || (!y->bout && (h & B))) {
            y->mode = YARD_PAUSE;
            g->sound = RUSTLE;
        } else if (y->bout)
            playBout(g, c);
        else
            crossBridge(g, c);
        return;
    }
    if (h & (B | SELECT)) {
        if (y->mode == YARD_BUY)
            y->mode = YARD_BENCH;
        else if (y->mode == YARD_BRIEF || y->mode == YARD_RESULT)
            backToBoard(g);
        else
            leave(g);
        return;
    }
    int d = h & (LEFT | UP) ? -1 : h & (RIGHT | DOWN) ? 1 : 0;
    switch (y->mode) {
    case YARD_BOARD:
        if (d) {
            int n = yardRound(p->trials);
            n = n < YARD_ROUNDS ? n+1 : YARD_ROUNDS;
            y->round = (y->round + d + n) % n;
            g->sound = UI;
        } else if (h & (A | X))
            choose(g, !(h & A));
        break;
    case YARD_BENCH:
        if (d) {
            y->fit = (y->fit + d + FITTINGS) % FITTINGS;
            y->message = SAY_NONE;
            g->sound = UI;
        } else if (h & X) {
            y->sample = true;
            y->round = 0;
            choose(g, true);
        } else if (h & A) {
            if (!(p->flags & ARMED))
                return;
            if (y->fit == (int)((p->trials / FITTING) & 3))
                leave(g);
            else if (!(p->trials & FITTING_PAID) && (p->gold < FIT_COST || !stock(p, SKY_GLASS)))
                y->message = SAY_SHORT;
            else {
                y->mode = YARD_BUY;
                g->sound = RUSTLE;
            }
        }
        break;
    case YARD_BUY:
        if (h & A)
            fitGuard(g);
        break;
    case YARD_BRIEF:
        if (h & A)
            beginTrial(g);
        else if ((h & Y) && y->round == 2 && !y->sample) {
            y->lit = !y->lit;
            g->sound = y->lit ? TONE_HIGH : TONE_LOW;
        }
        break;
    case YARD_RESULT:
        if (h & X)
            beginTrial(g);
        else if (h & A) {
            if (y->sample || !y->won)
                backToBoard(g);
            else if (yardRound(p->trials) < YARD_ROUNDS)
                openYard(g, YARD_BOARD);
            else
                leave(g);
        }
        break;
    default:
        if (h & A)
            leave(g);
        break;
    }
}
