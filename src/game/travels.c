#include "game.h"
#include "freight.h"

// What a traveler has done, counted from one tick to the next. Purses are
// compared rather than each shop and reward, so a new way to earn a coin is
// counted on the day it is written.
enum { WORD = 27 * 27 * 27 * 27 * 27 * 27, HALF_NAME = NAME_LETTERS / 2 };
_Static_assert(HALF_NAME == 6, "Six letters fit one record");

static void add(int *line, int n) {
    *line = n > LEDGER_MAX - *line ? LEDGER_MAX : *line + n;
}
void tally(Save *p, int line, int n) {
    if (n > 0)
        add(p->travels + line, n);
}
// Twelve letters in two words. A zero digit ends the name.
bool validName(const Save *p) {
    char text[NAME_LETTERS + 1];
    int again[2];
    if ((unsigned)p->name[0] >= WORD || (unsigned)p->name[1] >= WORD)
        return false;
    travelerName(p, text);
    packName(text, again);
    return again[0] == p->name[0] && again[1] == p->name[1];
}
void travelerName(const Save *p, char *text) {
    int n = 0;
    for (int half = 0; half < 2; half++)
        for (int k = 0, place = WORD / 27; k < HALF_NAME; k++, place /= 27) {
            int letter = p->name[half] / place % 27;
            if (!letter) {
                text[n] = 0;
                return;
            }
            text[n] = (n ? 'a' : 'A') + letter - 1;
            n++;
        }
    text[n] = 0;
}
void packName(const char *text, int name[2]) {
    int n = (int)strlen(text);
    for (int half = 0; half < 2; half++) {
        name[half] = 0;
        for (int k = 0; k < HALF_NAME; k++) {
            int i = half * HALF_NAME + k, c = i < n ? text[i] | 32 : 0;
            name[half] = name[half] * 27 + (c >= 'a' && c <= 'z' ? c - 'a' + 1 : 0);
        }
    }
}

// Travelers from before 0.75 never kept these figures. Their saves still hold
// two clocks that can only run high for time spent out in the world: the
// days, which resting also advances, and the number of times the slot was
// written, at least once in every thirty seconds of play. Take the lower.
// Purses, purchases and stilled guardians give the least the rest can be.
void openLedger(Save *p, unsigned timesSaved) {
    if (p->travels[LEDGER_SINCE])
        return;
    float days = (p->sunrises + p->clock / (float)DAY_TICKS) * (DAY_TICKS / 60.f);
    float seconds = fminf(days, timesSaved * 30.f);
    int spent = improved(p, SWORD) * 15 + improved(p, BOW) * 12 + improved(p, STAFF) * 17;
    for (int i = 0; i < p->partnership; i++)
        spent += runs[i].cost;
    int gifts = !!(p->flags & FAVOR) * 10 + !!(p->flags & FOUND) * 12 +
                !!(p->flags & BEACON) * 18 + !!(p->flags & PAID) * 35 + !!(p->tales & STRIDER) * 16;
    int foes = completed(p, Q_VESPER);
    for (int i = 0; i < ENCOUNTERS; i++)
        if ((encounters[i].flag & p->flags) || (encounters[i].bit & p->cleared)) {
            foes++;
            gifts += encounters[i].coins;
        }
    int earned = (int)fmaxf(p->gold + spent, gifts);
    p->travels[LEDGER_SINCE] = p->sunrises + 2;
    p->travels[LEDGER_SECONDS] = (int)seconds;
    p->travels[LEDGER_WALKED] = (int)(seconds * WALKED_GUESS);
    p->travels[LEDGER_FOES] = foes;
    p->travels[LEDGER_EARNED] = earned;
    p->travels[LEDGER_SPENT] = earned - p->gold;
}
bool ledgerGuessed(const Save *p) {
    return p->travels[LEDGER_SINCE] != 1;
}

static void distance(Game *g, int line, float metres) {
    float *part = g->travels.part + line;
    *part += metres;
    if (*part >= 1) {
        int whole = (int)*part;
        tally(&g->p, line, whole);
        *part -= whole;
    }
}
// The real controller and monotonic presentation clock are the only callers.
// A long gap, backgrounding or loading a destination never earns hours.
// Keep one aggregate for time here, one estimate after allowing for reading.
// No wall time, inputs, or activity history are retained.
static uint32_t laterTime(uint32_t was, uint32_t more) {
    return more > TRAVEL_TIME_MAX - was ? TRAVEL_TIME_MAX : was + more;
}

void visitFrame(Game *g, double ms, bool ready) {
    if (!underway(g))
        return;
    g->visit.measuring = true;
    if (!ready || !(ms > 0 && ms < 1000) || g->page == PAUSE ||
        (g->page == MILL_PAGE && g->mill.mode == MILL_HOLD) ||
        (g->page == GREEN_PAGE && g->green.mode == STAGE_STOP) ||
        (g->page == ROOT_RUN && g->leaf.state == FOLDED) ||
        (g->page == ESCORT_PAGE && g->escort.mode == CART_REST) ||
        (g->page == YARD_PAGE && g->yard.mode == YARD_PAUSE) ||
        (g->page == RAIN_PAGE && g->rain.mode == RAIN_STOP) ||
        (g->page == SHIP_PAGE && g->helm.mode == SEA_STOP) ||
        (g->page == THURSDAY && g->midway.mode == TIN_BREAK) ||
        (g->page == WORKSHOP && g->bench.mode == FLOOR_REST))
        return;
    g->visit.remainder += ms;
    uint32_t ticks = (uint32_t)(g->visit.remainder / 100);
    if (!ticks)
        return;
    g->visit.remainder -= 100 * ticks;
    // Give someone studying a page, a map or a puzzle five quiet minutes.
    uint32_t grace = g->page == PLAY ? 900 : 3000;
    uint32_t left = g->visit.idle < grace ? grace - g->visit.idle : 0;
    uint32_t more = laterTime(g->p.here, ticks) - g->p.here;
    g->p.here += more;
    g->p.active += more < left ? more : left;
    g->visit.session = laterTime(g->visit.session, ticks);
    g->visit.idle = laterTime(g->visit.idle, ticks);
}
void visitInput(Game *g, Cmd c) {
    if (c.hit || c.held || fabsf(c.x) + fabsf(c.z) + fabsf(c.turn) + fabsf(c.tilt) > .02f)
        g->visit.idle = 0;
}

void keepLedger(Game *g, const Moment *was) {
    Save *p = &g->p;
    if (was->page <= CREATE || g->page <= CREATE || !p->travels[LEDGER_SINCE] ||
        (was->page == OPTIONS && g->shelf.settings))
        return;
    // Preserve the original simulation counter for deterministic routes.
    // Never fold those ticks into a measured traveler or a historical estimate.
    if (!g->visit.measuring && !p->here && was->page != PAUSE && ++g->travels.ticks >= 60) {
        g->travels.ticks = 0;
        tally(p, LEDGER_SECONDS, 1);
    }
    tally(p, LEDGER_EARNED, p->gold - was->gold);
    tally(p, LEDGER_SPENT, was->gold - p->gold);
    if (p->area != was->area)
        return;
    if (p->area == KITE_SEA) {
        if (was->page == PLAY)
            distance(g, LEDGER_FLOWN, fabsf(g->flight.speed) * DT);
        return;
    }
    // Rowan at full gallop covers a quarter of this. More is a doorway.
    float d = dist(p->x - was->x, p->z - was->z);
    if (d <= 0 || d > 1)
        return;
    distance(g, p->riding || g->cart.active || g->line.active ? LEDGER_RIDDEN
                : g->gait.gliding                             ? LEDGER_FLOWN
                                                              : LEDGER_WALKED, d);
}

void openPen(Game *g) {
    g->pen = (Pen){.open = true};
    travelerName(&g->p, g->pen.text);
    g->notice = 0;
}
void penInput(Game *g, unsigned h) {
    Pen *pen = &g->pen;
    int n = (int)strlen(pen->text);
    if (!h)
        return;
    g->sound = UI;
    if (h & B) {
        pen->open = false;
        return;
    }
    int dx = !!(h & RIGHT) - !!(h & LEFT), dy = !!(h & DOWN) - !!(h & UP);
    pen->letter = (pen->letter % 9 + 9 + dx) % 9 + 9 * ((pen->letter / 9 + 3 + dy) % 3);
    if (h & (Y | START) || ((h & A) && pen->letter == 26)) {
        packName(pen->text, g->p.name);
        pen->open = false;
        g->sound = CHIME;
        if (g->page != CREATE)
            g->save = 1;
    } else if (h & X) {
        if (n)
            pen->text[n - 1] = 0;
    } else if ((h & A) && n < NAME_LETTERS) {
        pen->text[n] = (n ? 'a' : 'A') + pen->letter;
        pen->text[n + 1] = 0;
    }
}
void travelsInput(Game *g, unsigned h) {
    if (g->visit.showTime)
        h &= X | B | R | START | SELECT;
    if (h & Y) {
        openPen(g);
        g->sound = UI;
    } else if ((h & X) && !(h & (A | B | R | START | SELECT))) {
        g->visit.showTime = !g->visit.showTime;
        g->sound = RUSTLE;
    } else if (h & (A | B | R | START | SELECT)) {
        g->page = h & (START | SELECT) ? PLAY : PAUSE;
        g->row = g->oldRow;
        g->sound = UI;
    }
}
