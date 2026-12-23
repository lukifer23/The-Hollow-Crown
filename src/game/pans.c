#include "pans.h"
#include <stddef.h>

const PanBoard panBoards[PAN_BOARDS] = {
    {2, 0},                             // Both on the hob
    {3, 0 | 1 << 2 | 0 << 4},           // One already on the drainer
    {4, 2 | 1 << 2 | 1 << 4 | 0 << 6}}; // And after a very big supper

int panAt(int state, int pan) {
    return state >> (2 * pan) & 3;
}
bool panValid(const PanBoard *b, int state) {
    if (!b || state < 0 || state >> (2 * b->pans))
        return false;
    for (int i = 0; i < b->pans; i++)
        if (panAt(state, i) >= PAN_HOOKS)
            return false;
    return true;
}
int topPan(const PanBoard *b, int state, int hook) {
    if (!panValid(b, state))
        return -1;
    for (int i = 0; i < b->pans; i++)
        if (panAt(state, i) == hook)
            return i;
    return -1;
}
int panMove(const PanBoard *b, int state, int from, int to) {
    int pan = topPan(b, state, from), under = topPan(b, state, to);
    if (pan < 0 || to < 0 || to >= PAN_HOOKS || from == to || (under >= 0 && under < pan))
        return -1;
    return (state & ~(3 << (2 * pan))) | to << (2 * pan);
}
int panHint(const PanBoard *b, int state, int *from, int *to) {
    if (!panValid(b, state) || !from || !to)
        return -1;
    // The biggest that isn't home has to go there, so everything smaller has to
    // be waiting on the hook that is left.
    int left = 0, want = SHELF_HOOK;
    for (int i = b->pans - 1; i >= 0; i--) {
        int at = panAt(state, i);
        if (at == want)
            continue;
        left += 1 << i;
        *from = at;
        *to = want;
        want = PAN_HOOKS - at - want;
    }
    return left;
}
