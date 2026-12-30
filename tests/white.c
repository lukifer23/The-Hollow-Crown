#include "game.h"
#include <assert.h>

// Play from the printed directions. At every stop reload the route into
// an empty board and undo, including the moves that spent a stove.
static void home(bool high, const char *moves, bool bird, int left) {
    const WhiteMap *m = whiteChart(high);
    Sleigh s;
    assert(readTrip(high, 0, &s) && sledPost(m, s.spot) == 'H');
    unsigned tape = 1;
    for (int i = 0; moves[i]; i++) {
        const char *labels = "ULRD";
        const char *digit = strchr(labels, moves[i]);
        assert(digit);
        int d = digit - labels;
        Sleigh before = s, back;
        int fee = sledCharge(m, &s, d);
        assert(fee > 0 && fee <= s.coal);
        int step = sledStep(m, &s, d);
        tape = tape * 4 + d;
        assert(readTrip(high, i ? tape / 4 : 0, &back));
        assert(back.moves == i && back.spot == before.spot && back.coal == before.coal &&
               back.taken == before.taken && back.aboard == before.aboard);
        assert(s.coal == before.coal - fee || (s.taken != before.taken && s.coal <= m->coal));
        if (moves[i + 1]) {
            assert(step == SLED_GO && readTrip(high, tape, &back));
            assert(s.moves == i + 1 && back.moves == s.moves && back.spot == s.spot &&
                   s.coal == back.coal && s.taken == back.taken && s.aboard == back.aboard);
        } else {
            assert(step == SLED_HOME && s.coal == left && !readTrip(high, tape, &back));
            assert(s.aboard == (ROAD_PAIR | (bird ? SLED_WREN : 0)) && sledPost(m, s.spot) == 'E');
        }
    }
}

void whiteChecks(void) {
    home(false, "UURRRDRDD", false, 5);
    home(false, "UURRRDURDDD", true, 0);
    home(true, "UURRURRDDDL", false, 1); // The route in the last hint.
    home(true, "RUURURRDDDL", false, 1); // Reach the stove from the south.
    home(true, "UUURRDURRDDDL", true, 1);
    for (int i = 0; i < 2; i++) {
        const WhiteMap *m = whiteChart(i);
        for (int j = 0; j < ROAD_POSTS; j++) {
            for (int dir = 0; dir < 4; dir++) {
                Sleigh s = {.spot = j, .coal = 0};
                int fee = sledCharge(m, &s, dir);
                assert(sledStep(m, &s, dir) == (fee ? SLED_COLD : SLED_WALL));
                assert(!s.moves && !s.coal && !s.taken && !s.aboard && s.spot == j);
                if (!fee)
                    continue;
                assert(fee == 1 || fee == 2);
                s.coal = fee;
                assert(sledStep(m, &s, dir) == SLED_GO);
                s.aboard = 0;
                int opposite = 3 - dir;
                assert(sledCharge(m, &s, opposite) == fee);
                s.moves = ROAD_MOVES;
                assert(sledStep(m, &s, opposite) == SLED_ROPE);
                s.aboard = ROAD_PAIR;
                assert(sledCharge(m, &s, opposite) == fee + 2 + (i && fee == 2));
            }
        }
        Sleigh unused;
        unsigned wrong[] = {1, 2, 3, 5, 8, 16u * 3, ROUTE_MASK + 1u, ~0u};
        for (int j = 0; j < COUNT(wrong); j++)
            assert(!readTrip(i, wrong[j], &unused));
        // Spend the first stove, then run between it and the start.
        assert(readTrip(i, 4, &unused));
        assert(unused.coal == m->coal);
        assert(readTrip(i, 4 * 16 + 12, &unused));
        assert(unused.coal == m->coal - 2 && __builtin_popcount(unused.taken) == 1);
    }
    // Thread the long stretch after one pickup. Stowing the needle
    // halfway through a different board cannot silently change its costs.
    const WhiteMap *m = whiteChart(true);
    Sleigh s;
    assert(readTrip(true, 0, &s));
    unsigned tape = 1;
    const char *path = "UURRURRDDD", *dirs = "ULRD";
    for (int i = 0; path[i]; ++i)
        tape = tape * 4 + (unsigned)(strchr(dirs, path[i]) - dirs);
    assert(readTrip(true, tape | THREAD_MODE, &s) && s.threaded && !s.used);
    Sleigh plain;
    assert(readTrip(true, tape, &plain) && !plain.threaded && plain.spot == s.spot);
    assert(sledCharge(m, &plain, SLED_LEFT) == 5 && plain.coal == s.coal);
    assert(sledStep(m, &plain, SLED_LEFT) == SLED_HOME && !plain.used && plain.coal == 1);
    assert(needleCrossing(m, &s, SLED_LEFT) && sledCharge(m, &s, SLED_LEFT) == 3);
    assert(sledStep(m, &s, SLED_LEFT) == SLED_HOME && s.used && s.coal == 3);
    assert(!readTrip(true, THREAD_MODE, &s));
    assert(!readTrip(true, tape | THREAD_MODE | 1u << 30, &s));
    puts("PASS both rescue maps, costs, stoves, exact undo, wren and stale homecomings");
}
