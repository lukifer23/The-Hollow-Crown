#include "march.h"
#include <assert.h>
#include <stdio.h>

// Try every state a player can reach on every board, not only the way through.
void marchChecks(void) {
    static const int expected[TIDES] = {3, 5, 7};
    int total = 0;
    for (int n = 0; n < TIDES; n++) {
        const TideBoard *t = tides + n;
        static unsigned char seen[TIDE_STATES];
        static int queue[TIDE_STATES];
        int head = 0, tail = 0, stuck, rope, way, used = 0;
        for (int i = 0; i < TIDE_STATES; i++)
            seen[i] = 0;
        assert(tideTip(t, tideStart(t), &rope, &way) == expected[n]);
        seen[queue[tail++] = tideStart(t)] = 1;
        while (head < tail) {
            int at = queue[head++], left = tideTip(t, at, &rope, &way);
            // Nobody can be stranded, and each hint is one honest step closer.
            assert(left >= 0 && (left == 0) == stairSet(t, at));
            if (left) {
                int next = pullRope(t, at, rope, way, &stuck), a, b;
                assert(stuck < 0 && tideTip(t, next, &a, &b) == left - 1);
                used |= 1 << rope;
            }
            for (int k = 0; k < 2 * t->ropes; k++) {
                int next = pullRope(t, at, k / 2, k & 1 ? -1 : 1, &stuck);
                if (stuck >= 0) {
                    assert(next == at && stuck < t->boats);
                    continue;
                }
                assert(pullRope(t, next, k / 2, k & 1 ? 1 : -1, &stuck) == at && stuck < 0);
                if (!seen[next])
                    seen[queue[tail++] = next] = 1;
            }
        }
        assert(used == (1 << t->ropes) - 1); // Every rope earns its place.
        assert(tideTip(t, -1, &rope, &way) == -1);
        assert(tideTip(t, 1 << (2 * t->boats), &rope, &way) == -1);
        total += tail;
    }
    printf("PASS three tide boards, %d reachable states, each with a true hint home\n", total);
}
