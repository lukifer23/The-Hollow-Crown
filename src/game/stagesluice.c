#include "game.h"

// A little model of the sluices on the west wing. The top of the
// drawing faces the back of the stage. Each slot has exactly two mouths.
// The last pair of boards have counterweights. Turn the upstream
// shutter and the one below it turns back, as far as you turned it.
enum { N = 1, E = 2, S = 4, W = 8 };
typedef struct {
    int in, out, hinge[ELBOWS], start[ELBOWS], seat[HOUSE_TILES];
} WaterBoard;
static const WaterBoard table[] = {
    {0,
     7,
     {0, 1, 5, 6, 7},
     {1, 3, 0, 1, 0},
     {W | E, W | S, 0, 0, 0, N | E, W | E, W | E, 0, 0, 0, 0, 0, 0, 0, 0}},
    {8,
     7,
     {9, 13, 14, 10, 6},
     {1, 3, 2, 0, 1},
     {0, 0, 0, 0, 0, 0, S | E, W | E, W | E, W | S, N | S, 0, 0, N | E, W | N, 0}},
    {12,
     3,
     {8, 5, 0, 2, 10},
     {3, 2, 1, 3, 2},
     {S | E, W | E, W | S, S | E, E | N, S | W, N | S, S | N, S | E, W | N, E | N, W | N, W | N, 0,
      0, 0}}};
_Static_assert(COUNT(table) == HOUSE_CATCHES, "one drawing per catch");
int hingeAt(int round, int i) {
    return table[round].hinge[i];
}
static int twist(unsigned k, int round, int i) {
    int t = table[round].start[i] + wingSetting(k, i);
    if ((i == 1 && round >= 1) || (i == 3 && round == 2))
        t += 4 - wingSetting(k, i - 1);
    return t & 3;
}
static int rotated(int bits, int turns) {
    return ((bits << turns) | (bits >> (4 - turns))) & 15;
}
void stageWater(unsigned k, WaterPath *path) {
    int n = houseRound(k);
    *path = (WaterPath){.hot = -1};
    if (n >= HOUSE_CATCHES)
        return;
    const WaterBoard *b = table + n;
    path->source = b->in;
    path->outlet = b->out;
    for (int i = 0; i < HOUSE_TILES; i++) {
        path->mask[i] = b->seat[i];
        path->next[i] = -1;
    }
    for (int i = 0; i < ELBOWS; i++) {
        int pos = b->hinge[i];
        path->mask[pos] = rotated(b->seat[pos], twist(k, n, i));
    }
    int at = b->in, mouth = W;
    // End at the first closed mouth. Never wrap to the next row.
    while (!(path->through & (1 << at))) {
        path->hot = at;
        if (!(path->mask[at] & mouth))
            break;
        path->through |= 1 << at;
        int out = path->mask[at] ^ mouth;
        if (at == b->out && out == E) {
            path->works = true;
            path->hot = -1;
            break;
        }
        if ((out == E && at % 4 == 3) || (out == W && at % 4 == 0))
            break;
        int to = at + (out == E ? 1 : out == W ? -1 : out == N ? -4 : 4);
        if ((unsigned)to >= HOUSE_TILES || !path->mask[to])
            break;
        path->next[at] = to;
        at = to;
        mouth = rotated(out, 2);
    }
}
int stageHint(unsigned k) {
    int n = houseRound(k);
    if (n >= HOUSE_CATCHES)
        return -1;
    // Fix the upstream end first. A straight length has two valid
    // orientations. Never make the player turn it through 180 degrees.
    const WaterBoard *b = table + n;
    for (int i = 0; i < ELBOWS; i++) {
        int mask = b->seat[b->hinge[i]];
        if (rotated(mask, twist(k, n, i)) != mask)
            return i;
    }
    return -1;
}

void stagePipes(Game *g, unsigned h) {
    if (!h)
        return;
    GreenWater *d = &g->green;
    unsigned *k = &g->p.curtain;
    int change = !!(h & (DOWN | RIGHT)) - !!(h & (UP | LEFT));
    d->message = 0;
    if (h & A) {
        WaterPath p;
        stageWater(*k, &p);
        if (p.works) {
            houseRelease(g, false);
            return;
        }
        d->message = 1;
        g->sound = WEIGHT;
    } else if (h & Y) {
        int next = stageHint(*k);
        if (next >= 0)
            d->row = next;
        d->message = 2;
        g->sound = RUSTLE;
    } else if ((h & SELECT) && (*k & SHUNT_BITS)) {
        *k &= ~SHUNT_BITS;
        g->sound = RUSTLE;
        g->save = 1;
    } else if (h & X) {
        int shift = SHUNT_SHIFT + 2 * d->row;
        unsigned turn = (wingSetting(*k, d->row) + 1) & 3;
        *k = (*k & ~(3u << shift)) | (turn << shift);
        g->sound = turn & 1 ? TONE_HIGH : TONE_LOW;
        g->save = 1;
    } else if (change) {
        d->row = (d->row + change + ELBOWS) % ELBOWS;
        g->sound = RUSTLE;
    }
}
