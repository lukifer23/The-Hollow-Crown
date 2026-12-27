#include "game.h"

// Turn the hand you are holding by one hour. The follower on the
// eastern clock has a second set of teeth. Both can always reach the
// same star, even starting with the wrong hand or turning backwards.
int shadeMark(int station) {
    return station ? 2 : 10;
}
void shadeTurn(int *hand, int station, int which, int dir, unsigned knot) {
    int other = 1 - which;
    int carry = which ? 1 + station : station;
    if (knot & FAST_KNOT)
        carry = 0;
    if (knot & SLIP_KNOT)
        carry = -carry;
    hand[which] = (hand[which] + dir + SHADE_HOURS) % SHADE_HOURS;
    hand[other] = (hand[other] + dir * carry + SHADE_HOURS) % SHADE_HOURS;
}
// Each of the twelve possible short-hand turns leaves exactly one
// long-hand turn that puts the point on the star. Check the follower too.
// Short first keeps the suggestion stable while the player follows it.
int shadeHint(const int *hand, int station, unsigned knot, int *which) {
    int goal = shadeMark(station), trial[] = {hand[0], hand[1]};
    for (int i = 0; i < SHADE_HOURS; ++i) {
        int test[] = {trial[0], trial[1]};
        int j = (goal - trial[0] + SHADE_HOURS) % SHADE_HOURS;
        for (int n = 0; n < j; ++n)
            shadeTurn(test, station, 0, 1, knot);
        if (test[1] == goal) {
            *which = i != 0;
            int d = i ? i : j;
            return d > SHADE_HOURS / 2 ? d - SHADE_HOURS : d;
        }
        shadeTurn(trial, station, 1, 1, knot);
    }
    *which = 0;
    return 0;
}
// A pull of either handle moves whole cups. Frost holds the lip after
// one cup crosses. A refused move has no cost, time limit or side effect.
int glassMove(int *glass, int which, int move, bool frost) {
    int cap = which ? 3 : 5;
    if (move == TAKE_WATER) {
        int amount = cap - glass[which];
        glass[which] = cap;
        return amount;
    }
    if (move == TIP_WATER) {
        int amount = glass[which];
        glass[which] = 0;
        return amount;
    }
    int other = 1 - which, spare = (which ? 5 : 3) - glass[other];
    int amount = glass[which] < spare ? glass[which] : spare;
    if (frost && amount)
        amount = 1;
    glass[which] -= amount;
    glass[other] += amount;
    return amount;
}
unsigned waterLatch(const int *glass) {
    return (glass[1] == 1 ? LATCH_ONE : 0u) | (glass[0] == 2 ? LATCH_TWO : 0u) |
           (glass[0] == 4 ? LATCH_FOUR : 0u);
}
// A hint is a single legal move from the current waterline. The hint
// never requires a spell, even after saving with frost in the glass.
int glassHint(const int *glass, unsigned target) {
    int next[24], first[24], in = 0, out = 0;
    for (int i = 0; i < 24; i++)
        first[i] = -2;
    int start = 4 * glass[0] + glass[1];
    if (waterLatch(glass) & target)
        return -1;
    first[start] = -1;
    next[in++] = start;
    while (out < in) {
        int k = next[out++];
        for (int i = 0; i < 2 * GLASS_MOVES; i++) {
            int trial[] = {k / 4, k % 4};
            if (!glassMove(trial, i / GLASS_MOVES, i % GLASS_MOVES, false))
                continue;
            int to = 4 * trial[0] + trial[1];
            if (first[to] != -2)
                continue;
            first[to] = first[k] == -1 ? i : first[k];
            if (waterLatch(trial) & target)
                return first[to];
            next[in++] = to;
        }
    }
    return -1;
}
