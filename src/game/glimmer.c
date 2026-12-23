#include "glimmer.h"

const GlimmerBoard glimmerBoards[GLIMMER_BOARDS] = {
    {36, {8, 6, 4}, 0},                                  // Lamp at 4, water 0, tilt 1.
    {70, {7, 3, 8}, (unsigned char)(1 << 2)},            // Slot 2 is broken.
    {84, {2, 5, 8}, (unsigned char)(1 << 1 | 1 << 5)}};  // Slots 1 and 5 are broken.

static int litLine(int a, int w, int s) {
    int drop = s + 1;
    int k = drop * (8 - a) - 6 + 2 * w;
    if (k < 1 || k > 9 || 6 - w >= drop * (8 - a))
        return 0;
    return k;
}

bool glimmerValid(int state) {
    if (state < 0 || state >> 9)
        return false;
    return (state & 7) <= 6 && ((state >> 5) & 3) <= 2;
}

int glimmerLine(int state) {
    if (!glimmerValid(state))
        return -1;
    return litLine(state & 7, (state >> 3) & 3, (state >> 5) & 3);
}

bool glimmerRead(int state) {
    return glimmerValid(state) && ((state >> 7) & 3) == GLIMMER_WORDS;
}

int glimmerMove(const GlimmerBoard *b, int state, int move) {
    if (!b || !glimmerValid(state) || move < 0 || move >= GLIMMER_MOVES)
        return -1;
    int a = state & 7, w = (state >> 3) & 3, s = (state >> 5) & 3;
    int done = (state >> 7) & 3;
    if (b->rock & (1 << a))
        return -1;
    int nextA = a, nextW = w, nextS = s;
    switch (move) {
    case 0:
        if (a > 0 && !(b->rock & (1 << (a - 1))))
            nextA = a - 1;
        break;
    case 1:
        if (a < 6 && !(b->rock & (1 << (a + 1))))
            nextA = a + 1;
        break;
    case 2:
        if (w > 0)
            nextW = w - 1;
        break;
    case 3:
        if (w < 3)
            nextW = w + 1;
        break;
    case 4:
        if (s > 0)
            nextS = s - 1;
        break;
    case 5:
        if (s < 2)
            nextS = s + 1;
        break;
    }
    if (nextA == a && nextW == w && nextS == s)
        return state;
    int next = nextA | nextW << 3 | nextS << 5 | done << 7;
    int line = glimmerLine(next);
    if (done < GLIMMER_WORDS && line > 0 && line == b->word[done])
        next = nextA | nextW << 3 | nextS << 5 | (done + 1) << 7;
    return next;
}

int glimmerHint(const GlimmerBoard *b, int state, int *move) {
    if (!b || !glimmerValid(state) || (b->rock & (1 << (state & 7))))
        return -1;
    if (((state >> 7) & 3) == GLIMMER_WORDS)
        return 0;
    if (!move)
        return -1;
    // Breadth-first search finds a shortest route, and visiting moves in
    // order keeps the first move lowest when two routes are equally short.
    int dist[512], first[512], queue[512];
    for (int i = 0; i < 512; i++) {
        dist[i] = -1;
        first[i] = -1;
    }
    int head = 0, tail = 0;
    dist[state] = 0;
    queue[tail++] = state;
    while (head < tail) {
        int at = queue[head++];
        for (int m = 0; m < GLIMMER_MOVES; m++) {
            int next = glimmerMove(b, at, m);
            if (next < 0 || dist[next] >= 0)
                continue;
            dist[next] = dist[at] + 1;
            first[next] = at == state ? m : first[at];
            queue[tail++] = next;
        }
    }
    int best = -1, bestMove = -1;
    for (int at = 0; at < 512; at++) {
        if (dist[at] < 0 || ((at >> 7) & 3) != GLIMMER_WORDS)
            continue;
        if (best < 0 || dist[at] < best || (dist[at] == best && first[at] < bestMove)) {
            best = dist[at];
            bestMove = first[at];
        }
    }
    if (best < 0)
        return -1;
    *move = bestMove;
    return best;
}
