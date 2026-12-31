#include "game.h"

// Three lessons away from the broken machinery. Each teacher lends a
// working model of one part of the race. Nobody can lose a tool or spend
// mana while they're finding out what the arrows mean.
const char *handName(int hand) {
    static const char *const names[] = {"Frost", "Glow", "Growing"};
    return (unsigned)hand < HANDS ? names[hand] : "Plain";
}
int runLength(const Millrace *m) {
    return m->race ? WATER_ROWS : 4;
}
int rillFlag(const Millrace *m) {
    return m->hand == ICE_HAND ? (m->race ? 3 : 1) : (m->race ? 1 : 3);
}
int millCurrent(int row) {
    static const int large[WATER_ROWS] = {-1, 1, 1, -1, 1, -1, 1};
    return large[row];
}
int flowAt(const Millrace *m, int row) {
    static const int small[] = {1, -1, 1, -1};
    return m->race ? millCurrent(row) : small[row];
}
// One bit per channel, west to east. The boat can coast with a side
// current or freeze it for one length. The willow bends toward light.
int stakesAt(const Millrace *m, int row) {
    static const int tub[] = {8, 4, 1, 16}, race[] = {4, 18, 4, 4, 9, 17, 4};
    static const int bed[] = {12, 1, 4, 3}, roots[] = {12, 20, 3, 18, 6, 8, 24};
    if (m->hand == ICE_HAND)
        return m->race ? race[row] : tub[row];
    return m->race ? roots[row] : bed[row];
}
// Water the roots on both sides of the dry patch. No health or clock.
int poolAt(const Millrace *m, int row) {
    if (m->hand != GREEN_HAND)
        return -1;
    if (!m->race)
        return row == 1 ? 2 : -1;
    return row == 1 ? 1 : row == 4 ? 3 : -1;
}
int mirrorCount(const Millrace *m) {
    return m->race ? PAN_COUNT : 3;
}
// The first ray comes in from the left on row four. It must leave at the
// top over column four or east on the mill roof. Visiting the same cell in both directions is
// legal.
int mirrorCell(const Millrace *m, int i) {
    static const int pans[] = {25, 7, 10}, race[] = {25, 13, 17, 23, 22, 4};
    return m->race ? race[i] : pans[i];
}
void millBeam(const Millrace *m, Beam *b) {
    *b = (Beam){.last = -1};
    for (int i = 0; i < mirrorCount(m); i++)
        b->face[mirrorCell(m, i)] = 1 + ((m->mirrors >> i) & 1);
    int x = 0, z = 4, dir = 1;
    static const int ax[] = {0, 1, 0, -1}, az[] = {-1, 0, 1, 0};
    while ((unsigned)x < GLASS_EDGE && (unsigned)z < GLASS_EDGE) {
        int cell = z * GLASS_EDGE + x, in = 1 << (dir ^ 2);
        if (b->show[cell] & in)
            return;
        b->show[cell] |= in;
        if (b->face[cell])
            dir ^= b->face[cell] == 1 ? 1 : 3;
        b->show[cell] |= 1 << dir;
        b->last = cell;
        b->count++;
        x += ax[dir];
        z += az[dir];
    }
    b->lit = m->race ? x == GLASS_EDGE && z == 0 : z < 0 && x == 4;
}
void millStart(Millrace *m) {
    m->step = m->message = m->hint = m->row = 0;
    m->done = false;
    m->at = m->record[0] = 2;
    m->mirrors = m->race ? 11 : 5;
}
// The key legend and a single move see only the next row. Looking
// farther down the course is reserved for an explicit hint.
int rillAim(const Millrace *m, int row, int at, int button) {
    if ((unsigned)row >= (unsigned)runLength(m))
        return at;
    if (m->hand == ICE_HAND)
        return at + ((button & X) ? flowAt(m, row) : 0);
    return at + ((button & LEFT) ? -1 : (button & RIGHT) ? 1 : 0);
}
int rillBlock(const Millrace *m, int row, int lane) {
    if ((unsigned)row >= (unsigned)runLength(m))
        return RILL_END;
    if ((unsigned)lane >= 5)
        return RILL_BANK;
    if (stakesAt(m, row) & (1 << lane))
        return RILL_POST;
    int drop = poolAt(m, row);
    return drop >= 0 && drop != lane ? RILL_DRY : RILL_OPEN;
}
// Bounded lookahead from this square. A hint can recommend backing up
// without undoing any part of a successful crossing on its own.
static int course(const Millrace *m, int row, int at) {
    if (row == runLength(m))
        return at == rillFlag(m) ? A : 0;
    const int frost[] = {A, X}, leaf[] = {LEFT, A, RIGHT};
    bool ice = m->hand == ICE_HAND;
    for (int j = 0; j < (ice ? 2 : 3); j++) {
        int button = ice ? frost[j] : leaf[j];
        int x = rillAim(m, row, at, button);
        if (!rillBlock(m, row, x) && course(m, row + 1, x))
            return button;
    }
    return 0;
}
int millHint(const Millrace *m) {
    if (m->hand != BRIGHT_HAND) {
        int best = course(m, m->step, m->at);
        return best ? best : UP;
    }
    return m->row == mirrorHint(m) ? A : RIGHT;
}
int mirrorHint(const Millrace *m) {
    int n = mirrorCount(m), nearest = n + 1, best = -1;
    // Try every mirror arrangement. Prefer the one needing the fewest
    // turns, even when there is a second, shorter path for the light.
    for (int set = 0; set < (1 << n); set++) {
        int flip = set ^ m->mirrors;
        if (__builtin_popcount(flip) >= nearest)
            continue;
        Beam b;
        Millrace trial = *m;
        trial.mirrors = set;
        millBeam(&trial, &b);
        if (b.lit) {
            best = flip;
            nearest = __builtin_popcount(flip);
        }
    }
    return best <= 0 ? m->row : __builtin_ctz(best);
}
void millTry(Millrace *m, int h) {
    if (m->done)
        return;
    if (h & Y) {
        m->hint = millHint(m);
        m->message = 0;
        return;
    }
    if (h & R) {
        millStart(m);
        return;
    }
    m->message = m->hint = 0;
    if (m->hand == BRIGHT_HAND) {
        int n = mirrorCount(m);
        if (h & (LEFT | UP))
            m->row = (m->row + n - 1) % n;
        else if (h & (RIGHT | DOWN))
            m->row = (m->row + 1) % n;
        else if (h & A) {
            m->mirrors ^= 1 << m->row;
            Beam b;
            millBeam(m, &b);
            m->done = b.lit;
        }
        return;
    }
    if (h & UP) {
        if (m->step)
            m->at = m->record[--m->step];
        return;
    }
    if (m->step < runLength(m) && !(h & (m->hand == ICE_HAND ? (A | X) : (LEFT | A | RIGHT))))
        return;
    int x = rillAim(m, m->step, m->at, h);
    m->message = rillBlock(m, m->step, x);
    if (m->message)
        return;
    m->move[m->step] = h;
    m->record[++m->step] = m->at = x;
    if (m->step == runLength(m)) {
        m->done = x == rillFlag(m);
        if (!m->done)
            m->message = RILL_END;
    }
}
const char *millGuide(const Millrace *m) {
    if (m->message)
        return m->message == RILL_BANK ? "At the bank. Try again."
               : m->message == RILL_POST ? "A post blocks that way."
               : m->message == RILL_DRY  ? "Dry roots! Take the drop."
                                         : "Missed the flag. Up to undo.";
    if (m->hint == UP)
        return "Up   Back one space";
    if (m->hand == BRIGHT_HAND)
        return m->hint == A       ? "A   Turn this mirror"
               : m->hint == RIGHT ? "Right   Try the next mirror"
                                  : "Send the beam to the star.";
    if (m->hand == GREEN_HAND)
        return m->hint == A       ? "A   Straight up"
               : m->hint == LEFT  ? "Left   Lean left"
               : m->hint == RIGHT ? "Right   Lean right"
                                  : "Catch every drop. Reach the flag.";
    if (m->hint)
        return m->hint == X ? "X   Let it drift" : "A   Freeze the current";
    if (m->step >= runLength(m))
        return "Up   Back one space";
    return flowAt(m, m->step) < 0 ? "The next row flows left." : "The next row flows right.";
}
