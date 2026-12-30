#include "palace_work.h"

// Malka's model ridge. The two upright figures ride in the sled. A
// carved wren weighs nothing. Wood at a stove can only be used once.
// The last drift costs an extra coal with riders on the upper ridge.
static const WhiteMap charts[] = {
    {{".1A2.1.2*", "1   2 1 1", "+1.2.1+1B", "1 2 1   1", "H1. .1.1.", "  1 2 1 2", ".1.1. .1E"},
     16},
    {{"*1.2.1.1A", "1   1 2 1", ".1.1+ .2.", "1 2   1 1", "+ .2.1. .", "1 1 1   1", "H1. .1E2B"},
     15},
};

const WhiteMap *whiteChart(bool high) {
    return &charts[high];
}

char sledPost(const WhiteMap *m, int spot) {
    return m->grid[2 * (spot / SLED_COLS)][2 * (spot % SLED_COLS)];
}

static const int dx[] = {0, -1, 1, 0}, dy[] = {-1, 0, 0, 1};

static int roadLength(const WhiteMap *m, const Sleigh *s, int dir) {
    if ((unsigned)dir > SLED_DOWN)
        return 0;
    int x = s->spot % SLED_COLS, y = s->spot / SLED_COLS;
    if ((unsigned)(x + dx[dir]) >= SLED_COLS || (unsigned)(y + dy[dir]) >= SLED_ROWS)
        return 0;
    int cost = m->grid[2 * y + dy[dir]][2 * x + dx[dir]] - '0';
    return cost > 0 ? cost : 0;
}

bool needleCrossing(const WhiteMap *m, const Sleigh *s, int dir) {
    return s->threaded && !s->used && (s->aboard & ROAD_PAIR) && roadLength(m, s, dir) == 2;
}

int sledCharge(const WhiteMap *m, const Sleigh *s, int dir) {
    int cost = roadLength(m, s, dir);
    if (!cost)
        return 0;
    if (needleCrossing(m, s, dir))
        cost = 1;
    unsigned load = s->aboard & ROAD_PAIR;
    bool uphill = m == whiteChart(true) && cost == 2 && load;
    return cost + __builtin_popcount(load) + uphill;
}

// One rule for preview, the actual move, restoring the board and undo.
// Failed moves never spend anything. The two travelers can board in
// either order, and passing the hearth with an empty seat is allowed.
int sledStep(const WhiteMap *m, Sleigh *s, int dir) {
    int fee = sledCharge(m, s, dir);
    if (!fee)
        return SLED_WALL;
    if (s->moves == ROAD_MOVES)
        return SLED_ROPE;
    if (s->coal < fee)
        return SLED_COLD;
    if (needleCrossing(m, s, dir))
        s->used = true;
    s->coal -= fee;
    s->moves++;
    s->spot += dy[dir] * SLED_COLS + dx[dir];
    unsigned bit = 1u << s->spot;
    switch (sledPost(m, s->spot)) {
    case '+':
        if (!(s->taken & bit)) {
            s->taken |= bit;
            s->coal += BRAZIER_COAL;
            if (s->coal > m->coal)
                s->coal = m->coal;
        }
        break;
    case 'A':
        s->aboard |= 1;
        break;
    case 'B':
        s->aboard |= 2;
        break;
    case '*':
        s->aboard |= SLED_WREN;
        break;
    case 'E':
        if ((s->aboard & ROAD_PAIR) == ROAD_PAIR)
            return SLED_HOME;
        break;
    }
    return SLED_GO;
}

bool readTrip(bool high, unsigned tape, Sleigh *s) {
    const WhiteMap *m = whiteChart(high);
    *s = (Sleigh){.coal = m->coal, .spot = high ? 15 : 10};
    if (!tape)
        return true;
    s->threaded = (tape & THREAD_MODE) != 0;
    tape &= ~THREAD_MODE;
    if (tape < 4 || tape > ROUTE_MASK)
        return false;
    int bits = 0;
    for (unsigned u = tape; u != 1; u >>= 2) {
        if (u < 4)
            return false;
        bits += 2;
    }
    while (bits > 0) {
        bits -= 2;
        // A homecoming is replaced atomically by its stamp, even on a repeat.
        if (sledStep(m, s, (tape >> bits) & 3) != SLED_GO)
            return false;
    }
    return true;
}

enum SledLine {
    SET_OUT,
    FIRE_AHEAD,
    NEED_A_PAIR,
    BOTH_RIDING,
    ONE_RIDING,
    SAFE_BIRD,
    TAKEN_COAL,
    EMPTY_STOVE,
    BACK_ONE,
    FIRST_POST,
    NEED_TURN,
    PICK_ROAD,
    STILL_HERE
};

static bool up(const Game *g) {
    return g->p.area == UPPER_GEAR;
}

static unsigned *plan(Save *p) {
    return p->area == UPPER_GEAR ? &p->lastTrip : &p->whiteTrip;
}

const char *sledCall(const Game *g) {
    const RailLesson *l = &g->palace.lesson;
    if (l->message == NEED_TURN)
        return "No road there. Pick another way.";
    if (l->message == PICK_ROAD)
        return "Choose a road first. Then press A.";
    if (l->sled.moves == ROAD_MOVES)
        return "End of rope. X goes back a step.";
    const WhiteMap *m = whiteChart(up(g));
    bool go = false;
    for (int d = 0; d < 4; ++d) {
        int fee = sledCharge(m, &l->sled, d);
        go |= fee && fee <= l->sled.coal;
    }
    if (!go)
        return "Out of coal. X goes back a step.";
    if (l->face >= 0 && sledCharge(m, &l->sled, l->face) > l->sled.coal)
        return "Too costly. Turn or undo with X.";
    static const char *const line[] = {"Take both people to the house.",
                                       "Both aboard. Find the house.",
                                       "Home. Find the missing riders.",
                                       "Both aboard. Head for the house.",
                                       "One aboard. Find the other.",
                                       "The wren rides for free.",
                                       "Hot stove! Up to 7 more coal.",
                                       "This stove is cold now.",
                                       "One step back. Coal restored.",
                                       "Back at the first post.",
                                       "No road there.",
                                       "Pick a road.",
                                       "The sled waited here for you."};
    return line[l->message];
}

static void board(Game *g) {
    Palace *w = &g->palace;
    RailLesson *l = &w->lesson;
    w->mode = WHITE_RUN;
    w->advice = 0;
    if (!readTrip(up(g), *plan(&g->p), &l->sled)) {
        palaceLeave(g);
        return;
    }
    if (!*plan(&g->p))
        l->sled.threaded = l->next != 0;
    l->from = l->sled.spot;
    l->slide = 0;
    l->face = -1;
    l->message = l->sled.moves ? STILL_HERE : SET_OUT;
    g->sound = WOOD_LOW;
}

void startRescue(Game *g, int site) {
    palaceShow(g, site, WHITE_RULES);
    g->palace.lesson.next = (*plan(&g->p) & THREAD_MODE) != 0;
}

static void makeMove(Game *g) {
    RailLesson *l = &g->palace.lesson;
    const WhiteMap *m = whiteChart(up(g));
    unsigned *tape = plan(&g->p);
    Sleigh before = l->sled;
    int d = l->face;
    if (d < 0) {
        l->message = PICK_ROAD;
        g->sound = WOOD_LOW;
        return;
    }
    int result = sledStep(m, &l->sled, d);
    if (result == SLED_HOME) {
        *tape = 0;
        g->save = 1;
        takeStamp(g, false, l->sled.aboard & SLED_WREN);
        return;
    }
    if (result != SLED_GO) {
        g->sound = WOOD_LOW;
        return;
    }
    unsigned path = *tape & ~THREAD_MODE;
    *tape = ((path ? path : 1u) << 2) | (unsigned)d | (l->sled.threaded ? THREAD_MODE : 0);
    g->save = 1;
    g->sound = WOOD_HIGH;
    l->face = -1;
    l->from = before.spot;
    l->slide = 12;
    bool full = (l->sled.aboard & ROAD_PAIR) == ROAD_PAIR;
    l->message = full ? FIRE_AHEAD : SET_OUT;
    char at = sledPost(m, l->sled.spot);
    if (before.aboard != l->sled.aboard) {
        l->message = at == '*' ? SAFE_BIRD : full ? BOTH_RIDING : ONE_RIDING;
        g->sound = CHIME;
    } else if (at == '+') {
        l->message = before.taken != l->sled.taken ? TAKEN_COAL : EMPTY_STOVE;
    } else if (at == 'E')
        l->message = NEED_A_PAIR;
}

void rescueInput(Game *g, unsigned h) {
    Palace *w = &g->palace;
    RailLesson *l = &w->lesson;
    unsigned *tape = plan(&g->p);
    if (w->mode == WHITE_HELP) {
        if (h & B) {
            w->mode = w->row;
            w->advice = 0;
        } else if (h & (A | Y))
            w->advice = (w->advice + 1) % 3;
        return;
    }
    if (w->mode == WHITE_ERASE) {
        if (h & B)
            w->mode = WHITE_RUN;
        else if (h & A) {
            *tape = 0;
            g->save = 1;
            board(g);
        }
        return;
    }
    if (h & (B | START | SELECT)) {
        palaceLeave(g);
        return;
    }
    if (h & Y) {
        w->row = w->mode;
        w->mode = WHITE_HELP;
        w->advice = 0;
        g->sound = RUSTLE;
        return;
    }
    if (w->mode == WHITE_RULES) {
        if ((h & R) && !*tape && (g->p.watchfire & NEEDLE_KEPT)) {
            l->next = !l->next;
            g->sound = l->next ? CHIME : UI;
        } else if (h & A)
            board(g);
        return;
    }
    if (l->slide)
        l->slide--;
    if (h & X) {
        if (*tape) {
            unsigned path = (*tape & ~THREAD_MODE) >> 2;
            *tape = path == 1 ? 0 : path | (*tape & THREAD_MODE);
            g->save = 1;
            board(g);
            l->message = *tape ? BACK_ONE : FIRST_POST;
        } else
            l->message = FIRST_POST;
    } else if ((h & L) && *tape) {
        w->mode = WHITE_ERASE;
        g->sound = RUSTLE;
    } else if (h & (LEFT | RIGHT | UP | DOWN)) {
        int d = h & UP ? SLED_UP : h & LEFT ? SLED_LEFT : h & RIGHT ? SLED_RIGHT : SLED_DOWN;
        bool open = sledCharge(whiteChart(up(g)), &l->sled, d) != 0;
        l->face = open ? d : -1;
        l->message = !open                                       ? NEED_TURN
                     : (l->sled.aboard & ROAD_PAIR) == ROAD_PAIR ? FIRE_AHEAD
                                                                 : SET_OUT;
        g->sound = open ? UI : WOOD_LOW;
    } else if (h & A)
        makeMove(g);
}
