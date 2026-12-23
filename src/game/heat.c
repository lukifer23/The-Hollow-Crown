#include "heat.h"
#include <stddef.h>

// Two pulls of one lever, then both bellows and the flue, then a longer way round.
const HeatBoard heatBoards[HEAT_BOARDS] = {
    {0, 6, {3, 5, -2}},
    {0, 7, {3, 5, -4}},
    {0, 8, {3, 6, -5}}};

int heatPull(const HeatBoard *b, int heat, int lever) {
    if (!b || (unsigned)heat > HEAT_TOP || (unsigned)lever >= HEAT_LEVERS)
        return -1;
    int next = heat + b->lever[lever];
    return next < 0 || next > HEAT_TOP ? heat : next;
}
int heatHint(const HeatBoard *b, int heat, int *lever) {
    if (!b || !lever || (unsigned)heat > HEAT_TOP)
        return -1;
    if (heat == b->want)
        return 0;
    // Search forward from here. There are only thirteen heats.
    int queue[HEAT_TOP + 1], from[HEAT_TOP + 1], far[HEAT_TOP + 1], head = 0, tail = 0;
    for (int i = 0; i <= HEAT_TOP; i++)
        far[i] = -1;
    far[heat] = 0;
    queue[tail++] = heat;
    while (head < tail) {
        int at = queue[head++];
        for (int k = 0; k < HEAT_LEVERS; k++) {
            int next = heatPull(b, at, k);
            if (next < 0 || far[next] >= 0)
                continue;
            far[next] = far[at] + 1;
            from[next] = at == heat ? k : from[at];
            if (next == b->want) {
                *lever = from[next];
                return far[next];
            }
            queue[tail++] = next;
        }
    }
    return -1;
}
