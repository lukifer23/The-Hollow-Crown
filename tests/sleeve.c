#include "pilot.h"
#include <string.h>

static void page(int mode) {
    if (g.page != SLEEVE_PAGE || g.hem.mode != mode || !valid(&g.p))
        fprintf(stderr, "Wanted hem %d got %d/%d in %d near %d sleeve %x %s\n", mode, g.page,
                g.hem.mode, g.p.area, nearest(&g), g.p.sleeve, g.msg);
    assert(g.page == SLEEVE_PAGE && g.hem.mode == mode && valid(&g.p));
}
static void ring(int i) {
    assert(g.page == PLAY && g.p.area == sites[i].area);
    strollTo(i);
    if (nearest(&g) != i)
        fprintf(stderr, "Expected %s at %.2f %.2f near %d\n", sites[i].name, g.p.x, g.p.z,
                nearest(&g));
    assert(nearest(&g) == i);
    press(A);
}
static void putAway(void) {
    Save p = g.p;
    resumeTrip();
    assert(g.p.sleeve == p.sleeve && g.p.xp == p.xp && g.p.gold == p.gold &&
           g.p.farstep == p.farstep && g.p.quay == p.quay && g.p.sundrift == p.sundrift &&
           g.p.tallrain == p.tallrain && g.p.passage == p.passage && g.p.hammer == p.hammer &&
           validSleeve(&g.p));
}
static void followLine(int i) {
    assert(goal(&g) && goal(&g)->site == i);
    ring(i);
}
static void stitch(int frame) {
    // A is the first dial down, a the first dial up. These are hand
    // solutions. Neither a press nor its direction comes from the hint.
    static const char *const answers[][4] = {
        {"A", "a"}, {"aDDe", "aBBe", "AADD", "aBBD"}, {"AAbCf", "AAbCF", "AcDDF", "AAbCCDf"}};
    page(HEM_TURN);
    Sleeve *s = &g.hem.frame;
    assert(frame == s->frame && !s->turns && !s->helped);
    const char *a = answers[frame][sleevePattern(&g.p, frame)];
    assert(s->best == (int)strlen(a));
    while (*a) {
        int col = *a >= 'a' ? *a - 'a' : *a - 'A';
        while (s->cursor < col)
            press(RIGHT);
        assert(s->cursor == col);
        press(*a++ >= 'a' ? UP : DOWN);
    }
    press(A);
    page(frame == SHIP_FRAME && !(g.p.sleeve & NETTLE_SAILED) ? HEM_SAIL : HEM_SET);
    assert((g.p.sleeve & (NEAT_HEM << frame)) && (g.p.sleeve & (HOME_SLEEVE << frame)));
}
static void trip(int dest) {
    page(HEM_CHOOSE);
    assert(g.hem.origin != dest);
    for (int i = 0; i < 5 && g.hem.row != dest; i++)
        press(DOWN);
    assert(g.hem.row == dest);
    press(A);
    page(HEM_KNOT);
    unsigned before = g.p.sleeve;
    press(B);
    page(HEM_CHOOSE);
    assert(g.p.sleeve == before && g.hem.row == dest);
    press(A);
    press(A);
    assert(sleevePort(g.p.area) == dest && valid(&g.p));
    if (dest < 4 && !(before & (SAILED_TOGETHER << dest))) {
        static const char *const moment[] = {"atTheRain", "atTheGarden", "atTheSteps",
                                             "atTheTrees"};
        page(HEM_LAND);
        mark(moment[dest]);
        press(A);
    }
    assert(g.page == PLAY);
}
static void farewell(int i) {
    static const int who[] = {PINDA, TAVI, NETTY, HESTER};
    static const int back[] = {RAIN_JETTY, SAND_PIER, PILE_PIER, STEP_LAND};
    static const char *const view[] = {"rattleButton", "glassButton", "bagButton", "woodButton"};
    ring(who[i]);
    assert(g.page == TALK && (g.p.sleeve & (PINDA_BUTTON << i)));
    mark(view[i]);
    sayGoodbye();
    ring(back[i]);
    press(X);
    page(HEM_CHOOSE);
}

void sleeveWalk(bool old) {
    assert(g.page == PLAY && g.p.area == FIELD && sleeveOpen(&g.p) && !g.p.sleeve);
    int xp = g.p.xp, coins = g.p.gold;
    printf("Nettle from %d XP, coins %d, calls %x, cup %x, lamps %d, day %d\n", xp, coins,
           g.p.calls, g.p.thirdCup, g.p.lamps, g.p.sunrises);
    assert(sleeveTask(&g.p, Q_SLEEVE)->site == CALL_DOOR + TANGLE);
    ring(CALL_DOOR + TANGLE);
    assert(g.p.area == NET_LOFT);
    ring(THREAD_TIN);
    page(HEM_OFFER);
    assert(g.p.tracked == Q_SLEEVE);
    mark("oneEnd");
    press(Y);
    for (int i = 0; i < 4; i++) {
        page(HEM_LETTER);
        assert(g.hem.letter == i);
        if (i == 1)
            mark("personalLetter");
        press(RIGHT);
    }
    press(B);
    press(A);
    page(HEM_RULE);
    press(A);
    page(HEM_TURN);
    press(A);
    assert(g.hem.frame.miss > 0);
    mark("wrongButton");
    press(L);
    assert(g.hem.frame.hint != 0);
    if (old) {
        assert(g.p.calls & KNOT_DONE);
        int eye = g.hem.frame.cursor;
        press(Y);
        assert(g.hem.frame.turns == 1 && (g.p.sleeve & TIN_HELP));
        assert(g.hem.frame.cursor == eye && g.hem.frame.miss == -3);
        mark("oneClaw");
    }
    press(B);
    press(B);
    assert(g.p.xp == xp && !(g.p.sleeve & HOME_SLEEVE));
    putAway();
    followLine(THREAD_TIN);
    press(A);
    press(A);
    stitch(HOME_FRAME);
    press(A);
    followLine(CALL_OUT + TANGLE);
    if (!old) {
        catchUp(BESS);
        assert(nearest(&g) == BESS);
        press(A);
        assert(g.page == TALK && (g.p.sleeve & LOFT_LESSON));
        mark("clipOnLamp");
        sayGoodbye();
    }
    assert(sleeveGlow(&g.p));
    followLine(SALT_TENDER);
    mark("shoreChoice");
    press(X);
    page(HEM_RULE);
    press(A);
    press(RIGHT);
    press(RIGHT);
    press(UP);
    assert(!g.hem.frame.turns && g.hem.frame.miss < 0);
    press(X);
    press(R);
    assert(g.hem.frame.glow);
    pauseSteps(44);
    mark("lightsOut");
    pauseSteps(96);
    assert(!g.hem.frame.turns && g.hem.frame.glow);
    stitch(TIDE_FRAME);
    press(A);
    putAway();
    followLine(SALT_TENDER);
    press(A);
    followLine(SHIP_STAIR);
    followLine(THREAD_BELL);
    page(HEM_RULE);
    mark("fourPulls");
    pauseSteps(92);
    press(A);
    press(RIGHT);
    press(UP);
    assert(g.hem.frame.eye[1] == 3 && g.hem.frame.eye[4] == 2);
    mark("twoLoops");
    press(X);
    assert(!g.hem.frame.turns && g.hem.frame.eye[1] == 0 && g.hem.frame.eye[4] == 3);
    stitch(SHIP_FRAME);
    assert(!completed(&g.p, Q_SLEEVE) && g.p.xp == xp + 75);
    mark("soupStillHot");
    pauseSteps(54);
    page(HEM_SAIL);
    mark("firstBell");
    pauseSteps(100);
    page(HEM_SAIL);
    mark("someoneElse");
    press(B);
    putAway();
    followLine(THREAD_BELL);
    page(HEM_CHOOSE);
    mark("passenger");
    int start = old ? 1 : 3;
    trip(start);
    assert(completed(&g.p, Q_SLEEVE) && g.p.xp == xp + 130 &&
           ((g.p.sleeve / FIRST_BUTTON) & 3) == (unsigned)start);
    putAway();
    for (int j = 0; j < 4; j++) {
        if (j)
            trip((start + j) % 4);
        farewell((start + j) % 4);
    }
    assert((g.p.sleeve & FOUR_BUTTONS) == FOUR_BUTTONS);
    trip(4);
    putAway();
    ring(SALT_TENDER);
    press(X);
    page(HEM_CHOOSE);
    mark("fiveCalls");
    trip(start);
    ring(old ? SAND_PIER : STEP_LAND);
    press(A);
    assert(g.p.area == SHIP_DECK);
    ring(SHIP_STAIR);
    if (!(g.p.tallrain & RETURN_CARGO)) {
        ring(GALLEY_BRIM);
        assert(g.page == TALK && (g.p.tallrain & RETURN_CARGO) && !(g.p.sleeve & BRIM_TOLD));
        sayGoodbye();
    }
    ring(GALLEY_BRIM);
    assert(g.page == TALK && (g.p.sleeve & BRIM_TOLD));
    mark("aDayOff");
    sayGoodbye();
    ring(GALLEY_STAIR);
    ring(SHIP_STERN);
    press(A);
    ring(CALL_DOOR + TANGLE);
    // Nettle still owes a returning player the story of Knot's first parade.
    if ((g.p.thursday & FRONT_SEAT) && !(g.p.thursday & NETTLE_CHEER)) {
        ring(NETTLE);
        assert(g.page == TALK && (g.p.thursday & NETTLE_CHEER) && !(g.p.sleeve & FOUR_LETTERS));
        sayGoodbye();
    }
    for (int n = 0; n < 2; n++) {
        ring(NETTLE);
        assert(g.page == TALK);
        if (n)
            mark("enoughButtons");
        else {
            assert((g.p.sleeve & NETTLE_TOLD) && !(g.p.sleeve & FOUR_LETTERS));
            mark("firstStop");
        }
        sayGoodbye();
    }
    assert((g.p.sleeve & NETTLE_TOLD) && (g.p.sleeve & FOUR_LETTERS));
    putAway();
    ring(THREAD_TIN);
    press(A);
    page(HEM_LOG);
    mark("fullTin");
    press(DOWN);
    press(A);
    press(A);
    stitch(TIDE_FRAME);
    press(A);
    ring(CALL_OUT + TANGLE);
    putAway();
    assert((g.p.sleeve & MATCHED_HEMS) == MATCHED_HEMS && g.p.tracked == Q_SLEEVE);
    printf("PASS Nettle %x, XP %d, coins %d, sunrise %d, p %x\n", g.p.sleeve, g.p.xp, g.p.gold,
           g.p.sunrises, g.p.passage);
    assert(g.p.xp == xp + 155 && g.p.gold == coins);
}

// Walk outwards from every possible solution. Unlike the hint routine,
// this moves the real controls and follows each cord from right to left.
static int code(const Sleeve *s) {
    int n = 0;
    for (int i = 0; i < s->count; i++)
        n = 4 * n + s->eye[i];
    return n;
}
static Sleeve decode(Sleeve start, int n) {
    for (int i = start.count - 1; i >= 0; i--) {
        start.eye[i] = n % 4;
        n /= 4;
    }
    return start;
}
static bool joined(const Sleeve *s) {
    for (int j = 0; j < 4; j++) {
        int pos = j;
        for (int i = s->count - 1; i >= 0; i--) {
            if (!s->eye[i])
                continue;
            if (pos == s->eye[i])
                --pos;
            else if (pos == s->eye[i] - 1)
                ++pos;
        }
        assert(pullCord(s, pos, s->count) == j);
        if (pos != s->goal[j])
            return false;
    }
    return true;
}
static int possibilities(int frame, int design) {
    int q[4096], dist[4096], front = 0, end = 0;
    Sleeve s;
    threadSleeve(&s, frame, design);
    int n = 1 << (2 * s.count);
    for (int i = 0; i < n; i++) {
        Sleeve a = decode(s, i);
        dist[i] = -1;
        if (frame == TIDE_FRAME && a.eye[2] != 2)
            continue;
        if (frame == SHIP_FRAME && (a.eye[4] + 1) % 4 != a.eye[1])
            continue;
        if (joined(&a)) {
            dist[i] = 0;
            q[end++] = i;
        }
    }
    assert(end);
    while (front < end) {
        int k = q[front++];
        for (int i = 0; i < s.count; i++)
            for (int d = -1; d <= 1; d += 2) {
                Sleeve a = decode(s, k);
                turnEye(&a, i, d);
                int b = code(&a);
                assert(b >= 0 && b < n);
                if (dist[b] < 0) {
                    dist[b] = dist[k] + 1;
                    q[end++] = b;
                }
            }
    }
    assert(end == (1 << (6 + 2 * frame)) && dist[code(&s)] == s.best && s.best > 0);
    for (int i = 0; i < end; i++) {
        Sleeve a = decode(s, q[i]);
        int hint = 0, d = sleeveMoves(&a, &hint);
        assert(d == dist[q[i]]);
        if (!d)
            assert(!hint && joined(&a));
        else {
            assert(hint && hint >= -s.count && hint <= s.count);
            turnEye(&a, (hint < 0 ? -hint : hint) - 1, hint < 0 ? -1 : 1);
            assert(dist[code(&a)] == d - 1);
        }
    }
    return end;
}

void sleeveChecks(void) {
    int n = 0;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < (i ? 4 : 2); j++)
            n += possibilities(i, j);
    assert(n == 5248);
    printf("PASS shortest turns for %d sleeve configurations including both sides of the linked "
           "pair\n",
           n);
    Game t = {0};
    assert(!sleeveOpen(&t.p) && !sleeveVisit(&t, THREAD_TIN) && t.page != SLEEVE_PAGE);
    t.p.farstep = HEEL_TRAIL;
    t.p.sleeve = HELD_THE_END | HOME_SLEEVE;
    assert(!validSleeve(&t.p));
    t.p.calls = 1u << TANGLE;
    assert(validSleeve(&t.p));
    t.page = SHIP_PAGE;
    t.helm.mode = SEA_SIGN;
    assert(!sleeveShortcut(&t, A | X) && !sleeveShortcut(&t, B | X));
    assert(sleeveShortcut(&t, X));
    sleeveInput(&t, (Cmd){.hit = A});
    sleeveInput(&t, (Cmd){.hit = R | Y});
    assert(!t.hem.frame.turns && !t.hem.frame.glow && !t.hem.frame.helped);
    t.p.sleeve |= TIDE_SLEEVE | SHIP_SLEEVE;
    for (int i = 0; i < 4; i++) {
        Game a = t;
        a.p.sleeve |= NETTLE_SAILED | i * FIRST_BUTTON | (SAILED_TOGETHER << i);
        assert(validSleeve(&a.p));
        a.p.sleeve ^= (SAILED_TOGETHER << i);
        assert(!validSleeve(&a.p));
    }
}
