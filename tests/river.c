#include "pilot.h"

static unsigned configs;
static void visit(int side, int i, int state) {
    if (i < PIPE_COUNT) {
        int count = canalCode(side, state, i) ? 4 : 1;
        for (int k = 0; k < count; k++) {
            visit(side, i + 1, state);
            state = turnPipe(state, i);
        }
        return;
    }
    // The two plans have unique routes with 2 orientations for straights.
    // Independently verify the pipe masks needed at every occupied cell.
    static const int path[][PIPE_COUNT] = {{0, 6, 12, 0, 10, 9, 3, 10, 0, 0, 0, 0},
                                           {0, 6, 10, 10, 10, 13, 0, 0, 0, 3, 10, 10}};
    bool done = true;
    for (int k = 0; k < PIPE_COUNT; k++)
        if (canalCode(side, state, k) != path[side][k])
            done = false;
    Current flow = sendWater(side, state);
    assert(flow.opens == done);
    int next = advice(side, state);
    assert(done == (next == -1));
    if (!done) {
        assert(next >= 0 && next < PIPE_COUNT);
        int count = neededTurns(side, state, next);
        assert(count > 0 && count <= 3);
        while (count--)
            state = turnPipe(state, next);
        assert(canalCode(side, state, next) == path[side][next]);
    }
    configs++;
}
static void reset(void) {
    int west = g.p.westPipe, east = g.p.eastPipe, progress = g.p.mill;
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.area == BELLWATER && west == g.p.westPipe &&
           east == g.p.eastPipe && g.p.mill == progress);
}
static void westBank(void) {
    go(-15, 20);
    go(-11, 25);
    look(-8, 27, .19f);
    mark("sluice");
    go(-9.62f, 26);
    use(WEST_CISTERN);
    assert(g.page == SLUICE && !sendWater(0, 0).opens);
    mark("dry");
    press(A); // inlet right
    press(RIGHT);
    press(A);
    press(B);
    assert(g.p.westPipe && !(g.p.mill & WEST_FLOW));
    reset();
    use(WEST_CISTERN);
    press(RIGHT);
    press(A);
    press(UP);
    press(A);
    press(A);
    press(A);
    press(RIGHT);
    press(A);
    assert(g.page == SLUICE);
    mark("half");
    press(DOWN);
    press(A);
    press(A);
    press(A);
    assert(g.page == PLAY && (g.p.mill & WEST_FLOW));
    mark("wet");
    use(WEST_CISTERN);
    assert(g.p.xp == 15);
    go(-11, 25);
    go(-15, 20);
    go(-16, 12);
}
static void atMill(void) {
    go(16, 12);
    go(16, 19);
    look(14.33f, 19.16f, .08f);
    press(A);
    assert(g.page == TALK && g.dialog == ORLA);
    mark("orla");
    press(A);
}
static void eastBank(void) {
    go(17, 22);
    go(16, 31);
    go(18, 39);
    go(16.78f, 39);
    use(EAST_CISTERN);
    assert(g.page == SLUICE);
    press(Y);
    mark("split");
    for (int i = 0; i < 32 && g.page == SLUICE; i++) {
        press(A);
        if (i == 3)
            mark("branch");
    }
    assert(g.page == PLAY && (g.p.mill & EAST_FLOW));
    reset();
    go(18, 39);
    go(16, 31);
    go(17, 22);
}
static void riverStart(void) {
    init(&g);
    press(A);
    press(A);
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_RIVER; i++)
        press(DOWN);
    press(Y);
    mark("letter");
    press(X);
    assert(goal(&g)->site == EAST_ROAD);
    go(0, 12);
    go(47, 12);
    use(EAST_ROAD);
    assert(goal(&g)->site == ORLA);
    go(-30, 12);
    go(-21, 10);
    go(-16, 12);
}
void riverWalk(void) {
    visit(0, 0, 0);
    visit(1, 0, 0);
    assert(configs == 69632);
    riverStart();
    westBank();
    assert(goal(&g)->site == ORLA);
    atMill();
    assert(goal(&g)->site == EAST_CISTERN);
    eastBank();
    assert(goal(&g)->site == PADDLE_HOUSE);
    go(10, 21.76f);
    look(9, 24, .06f);
    use(PADDLE_HOUSE);
    assert(g.page == REVEAL && (g.p.mill & REVERSED));
    for (int i = 0; i < 257; i++) {
        cmd((Cmd){0});
        if (i == 25)
            mark("brake");
        if (i == 123)
            mark("rising");
        if (i == 218)
            mark("hidden");
    }
    assert(g.page == PLAY && goal(&g)->site == FOAM_SHELF);
    reset();
    go(17, 22);
    go(16, 12);
    go(-9, 12);
    go(-16, 12);
    go(-15, 20);
    go(-11, 25);
    go(-14, 37);
    look(0, 61, -.162f);
    mark("archway");
    go(-10, 49);
    go(-10, 57);
    look(-3, 61, .044f);
    mark("stairs");
    go(-7.19f, 58.3f);
    press(A);
    assert(g.page == TALK && g.dialog == FOAM_SHELF);
    mark("fifth");
    press(A);
    assert(g.p.gold == 12 && g.p.xp == 70 && completed(&g.p, Q_RIVER));
    reset();
    assert(g.p.gold == 12 && g.p.mill == 31 && valid(&g.p));
    Save bad = g.p;
    bad.eastPipe = 0;
    assert(!valid(&bad));
    bad = g.p;
    bad.mill &= ~REVERSED;
    assert(!valid(&bad));
    bad = g.p;
    bad.westPipe |= 1;
    assert(!valid(&bad));
    countWalk();
    printf("PASS %u lock arrangements, independent banks, hints and river reveal\n", configs);
}
