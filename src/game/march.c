#include "march.h"
#include <stdint.h>
#include <string.h>

const TideBoard tides[TIDES] = {
    {"The mooring row", 3, 2, {{0, 1, -1}, {1, 0, -1}}, {2, 0, 1}, {0, 1, 2}},
    {"The market stair",
     4,
     4,
     {{0, -1, 1, 0}, {1, 0, 0, 1}, {1, 0, -1, 0}, {0, 0, -1, 1}},
     {3, 0, 2, 3},
     {0, 1, 2, 3}},
    {"Sedge's street",
     5,
     5,
     {{-1, 1, 0, 0, 0}, {1, 0, 0, 0, -1}, {0, 0, 1, 0, 1}, {-1, 0, 0, 1, 0}, {0, 0, -1, 0, 1}},
     {2, 0, 3, 1, 1},
     {0, 1, 2, 3, 3}}};

int boatHeight(int state, int boat) {
    return state >> (2 * boat) & 3;
}
static int packed(const TideBoard *t, const signed char *heights) {
    int state = 0;
    for (int i = 0; i < t->boats; i++)
        state |= heights[i] << (2 * i);
    return state;
}
int tideStart(const TideBoard *t) {
    return packed(t, t->start);
}
bool stairSet(const TideBoard *t, int state) {
    return state == packed(t, t->stair);
}
int pullRope(const TideBoard *t, int state, int rope, int way, int *stuck) {
    int next = 0;
    *stuck = -1;
    for (int i = 0; i < t->boats; i++) {
        int h = boatHeight(state, i) + way * t->rope[rope][i];
        if (h < 0 || h >= BOAT_HEIGHTS) {
            *stuck = i;
            return state;
        }
        next |= h << (2 * i);
    }
    return next;
}
int tideTip(const TideBoard *t, int state, int *rope, int *way) {
    // Search back from the stair. Any pull can be let out again, so the step
    // that first reaches a state is the reverse of the one a player needs.
    int16_t pulls[TIDE_STATES], queue[TIDE_STATES];
    int8_t by[TIDE_STATES];
    int head = 0, tail = 0, stuck;
    *rope = *way = 0;
    if (state < 0 || state >= 1 << (2 * t->boats))
        return -1;
    memset(pulls, -1, sizeof pulls);
    int goal = packed(t, t->stair);
    pulls[goal] = 0;
    queue[tail++] = (int16_t)goal;
    while (head < tail && pulls[state] < 0) {
        int at = queue[head++];
        for (int k = 0; k < 2 * t->ropes; k++) {
            int next = pullRope(t, at, k / 2, k & 1 ? -1 : 1, &stuck);
            if (stuck >= 0 || pulls[next] >= 0)
                continue;
            pulls[next] = (int16_t)(pulls[at] + 1);
            by[next] = (int8_t)k;
            queue[tail++] = (int16_t)next;
        }
    }
    if (pulls[state] > 0) {
        *rope = by[state] / 2;
        *way = by[state] & 1 ? 1 : -1;
    }
    return pulls[state];
}
