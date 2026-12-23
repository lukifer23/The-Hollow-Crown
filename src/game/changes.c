#include "changes.h"
#include <string.h>

// The first board teaches single swaps, then two boards bring in double pulls.
const ChangeBoard changeBoards[CHANGE_BOARDS] = {
    {{1, 2, 4}, 16593},  // Goal order 1, 2, 3, 0, 4.
    {{1, 4, 10}, 17475}, // Goal order 3, 0, 1, 2, 4.
    {{1, 5, 10}, 2257}}; // Goal order 1, 2, 3, 4, 0.

enum { PERMUTATIONS = 120 };

static bool validRope(int mask) {
    // One or two swaps, and two only when they are not side by side.
    return mask > 0 && (mask & ~0x0F) == 0 && (mask & (mask << 1)) == 0;
}

static bool validBoard(const ChangeBoard *b) {
    if (b == NULL || !changeValid(b->goal))
        return false;
    for (int r = 0; r < CHANGE_ROPES; r++)
        if (!validRope(b->rope[r]))
            return false;
    return true;
}

static int permRank(int state) {
    // Lehmer rank keeps the hint arrays small enough for a shallow stack.
    int digits[BELLS_HUNG], rank = 0;
    for (int i = 0; i < BELLS_HUNG; i++)
        digits[i] = (state >> (3 * i)) & 7;
    for (int i = 0; i < BELLS_HUNG; i++) {
        int smaller = 0;
        for (int j = i + 1; j < BELLS_HUNG; j++)
            if (digits[j] < digits[i])
                smaller++;
        rank = rank * (BELLS_HUNG - i) + smaller;
    }
    return rank;
}

int changeStart(void) {
    int state = 0;
    for (int i = 0; i < BELLS_HUNG; i++)
        state |= i << (3 * i);
    return state;
}

bool changeValid(int state) {
    if (state < 0 || state >= 1 << (3 * BELLS_HUNG))
        return false;
    unsigned seen = 0;
    for (int i = 0; i < BELLS_HUNG; i++) {
        int bell = (state >> (3 * i)) & 7;
        if (bell >= BELLS_HUNG || (seen & (1u << bell)) != 0)
            return false;
        seen |= 1u << bell;
    }
    return seen == 0x1Fu;
}

int bellAt(int state, int position) {
    if (!changeValid(state) || position < 0 || position >= BELLS_HUNG)
        return -1;
    return (state >> (3 * position)) & 7;
}

int pullChange(const ChangeBoard *b, int state, int rope) {
    if (b == NULL || !changeValid(state) || rope < 0 || rope >= CHANGE_ROPES)
        return -1;
    int mask = b->rope[rope];
    if (!validRope(mask))
        return -1;
    int next = state;
    for (int i = 0; i + 1 < BELLS_HUNG; i++) {
        if ((mask & (1 << i)) == 0)
            continue;
        int low = 3 * i, high = low + 3;
        int first = (next >> low) & 7, second = (next >> high) & 7;
        next &= ~((7 << low) | (7 << high));
        next |= (first << high) | (second << low);
    }
    return next;
}

bool changeRung(const ChangeBoard *b, int state) {
    return validBoard(b) && changeValid(state) && state == b->goal;
}

int changeHint(const ChangeBoard *b, int state, int *rope) {
    if (!validBoard(b) || !changeValid(state) || rope == NULL)
        return -1;
    if (state == b->goal)
        return 0;
    // Every pull is its own undo, so a search back from the goal measures the
    // shortest way home from every state on the board.
    signed char dist[PERMUTATIONS];
    int queue[PERMUTATIONS];
    int head = 0, tail = 0;
    memset(dist, -1, sizeof dist);
    dist[permRank(b->goal)] = 0;
    queue[tail++] = b->goal;
    while (head < tail) {
        int at = queue[head++];
        int from = dist[permRank(at)];
        for (int r = 0; r < CHANGE_ROPES; r++) {
            int next = pullChange(b, at, r);
            int rank = permRank(next);
            if (dist[rank] >= 0)
                continue;
            dist[rank] = (signed char)(from + 1);
            queue[tail++] = next;
        }
    }
    int left = dist[permRank(state)];
    if (left < 0)
        return -1;
    for (int r = 0; r < CHANGE_ROPES; r++) {
        int next = pullChange(b, state, r);
        if (dist[permRank(next)] == left - 1) {
            *rope = r;
            return left;
        }
    }
    return -1;
}
