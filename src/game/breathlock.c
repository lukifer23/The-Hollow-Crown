#include "breathlock.h"
#include <string.h>

enum {
    BREATH_STATE_SPACE = 1 << 12,
    BREATH_PHASES = 6,
    BREATH_BASINS = 3,
    BREATH_GATES = 3
};
static const int breathTide[BREATH_PHASES] = {0, 1, 2, 3, 2, 1};

// The first board traps high water, the second also drains a basin, and the
// last freezes all three basins at different heights.
const BreathBoard breathBoards[BREATH_BOARDS] = {
    {0, {3, -1, -1}},
    {0, {1, 2, -1}},
    {0, {3, 1, 2}}};

bool breathValid(int state) {
    return state >= 0 && state < BREATH_STATE_SPACE && (state & 7) < BREATH_PHASES;
}

int breathOutside(int state) {
    return breathValid(state) ? breathTide[state & 7] : -1;
}

int breathHeight(int state, int basin) {
    if (!breathValid(state) || basin < 0 || basin >= BREATH_BASINS)
        return -1;
    return state >> (6 + 2 * basin) & 3;
}

bool breathGate(int state, int gate) {
    if (!breathValid(state) || gate < 0 || gate >= BREATH_GATES)
        return false;
    return (state >> (3 + gate) & 1) != 0;
}

static int packState(int phase, int gates, const int height[BREATH_BASINS]) {
    int state = phase | gates << 3;
    for (int i = 0; i < BREATH_BASINS; i++)
        state |= height[i] << (6 + 2 * i);
    return state;
}

static int settledState(int phase, int gates, const int before[BREATH_BASINS]) {
    int after[BREATH_BASINS];
    int outside = breathTide[phase];
    // Only the chain of open gates starting at gate 0 reaches the outside.
    int connected = 0;
    if (gates & 1) {
        connected = 1;
        if (gates & 2) {
            connected = 2;
            if (gates & 4)
                connected = 3;
        }
    }
    for (int i = 0; i < connected; i++)
        after[i] = outside;
    // What is shut off settles in runs, using the heights from before settling.
    for (int first = connected; first < BREATH_BASINS;) {
        int last = first;
        while (last + 1 < BREATH_BASINS && (gates >> (last + 1) & 1))
            last++;
        int total = 0;
        for (int i = first; i <= last; i++)
            total += before[i];
        int level = total / (last - first + 1);
        for (int i = first; i <= last; i++)
            after[i] = level;
        first = last + 1;
    }
    return packState(phase, gates, after);
}

int breathMove(int state, int move) {
    if (!breathValid(state) || move < 0 || move >= BREATH_MOVES)
        return -1;
    int phase = state & 7;
    int gates = state >> 3 & 7;
    int height[BREATH_BASINS];
    for (int i = 0; i < BREATH_BASINS; i++)
        height[i] = state >> (6 + 2 * i) & 3;
    if (move == 3)
        phase = (phase + 1) % BREATH_PHASES;
    else
        gates ^= 1 << move;
    return settledState(phase, gates, height);
}

bool breathSolved(const BreathBoard *b, int state) {
    if (!b || !breathValid(state) || (state >> 3 & 7) != 0)
        return false;
    for (int i = 0; i < BREATH_BASINS; i++) {
        int want = b->want[i];
        if (want != -1 && breathHeight(state, i) != want)
            return false;
    }
    return true;
}

int breathHint(const BreathBoard *b, int state, int *move) {
    if (!b || !move || !breathValid(state))
        return -1;
    if (breathSolved(b, state)) {
        *move = -1;
        return 0;
    }
    // A layer-by-layer search finds the fewest moves and visits moves in order,
    // so the first solution also has the lowest-numbered first move.
    unsigned short queue[BREATH_STATE_SPACE];
    unsigned char seen[BREATH_STATE_SPACE / 8];
    signed char first[BREATH_STATE_SPACE];
    memset(seen, 0, sizeof seen);
    int head = 0, tail = 0;
    queue[tail++] = (unsigned short)state;
    first[state] = -1;
    seen[state >> 3] = (unsigned char)(seen[state >> 3] | 1u << (state & 7));
    int distance = 0;
    while (head < tail) {
        int layerEnd = tail;
        distance++;
        while (head < layerEnd) {
            int at = queue[head++];
            for (int m = 0; m < BREATH_MOVES; m++) {
                int next = breathMove(at, m);
                if (seen[next >> 3] & 1u << (next & 7))
                    continue;
                seen[next >> 3] = (unsigned char)(seen[next >> 3] | 1u << (next & 7));
                first[next] = (signed char)(at == state ? m : first[at]);
                if (breathSolved(b, next)) {
                    *move = first[next];
                    return distance;
                }
                queue[tail++] = (unsigned short)next;
            }
        }
    }
    return -1;
}
