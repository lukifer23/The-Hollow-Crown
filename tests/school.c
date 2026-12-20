#include "pilot.h"

static void walk(float x, float z) {
    stroll(x, z, 0);
}
static void bank(void) {
    int flags = g.p.works, xp = g.p.xp;
    resumeTrip();
    assert(g.p.works == flags && g.p.xp == xp && valid(&g.p));
}
static void pilot(int key) {
    assert(g.page == LOCK_PILOT);
    int n = g.p.skiff;
    press(key);
    pauseSteps(17);
    assert(g.p.skiff != n);
}

void schoolWalk(void) {
    init(&g);
    press(A);
    press(A);
    walkToWheel();
    walkToVeil();
    assert(!roadKnown(&g.p));
    press(A);
    press(Y);
    assert(g.p.area == RAIN_STAIR && g.p.tracked == Q_WORKS && g.p.works == UNDER_MILL);
    bank();
    go(5.4f, 10.3f);
    go(5.4f, -2);
    use(DRIFTWOOD);
    go(5.4f, 10);
    go(-5.4f, 10);
    go(-5.4f, 8);
    use(EAST_WHEEL);
    go(0, 10);
    go(0, 11.8f);
    use(VEIL_UP);
    assert(g.p.area == FIELD && nearbyPlace(&g) == FOUNTAIN_HEAD);
    press(A);
    press(Y);
    go(-8, 10);
    go(-8, -10);
    go(0, -11.43f);
    use(STAIR_BACK);
    go(6, 8);
    go(0, 11);
    use(ROYAL_SEAL);
    assert(!floodUnlocked(&g.p) && g.p.area == PUMP_HALL);
    go(-7, 8);
    go(-10, 0);
    use(LOCK_DOOR);
    go(8, -10.67f);
    go(8, -1);
    look(7, 2, .302f);
    pauseSteps(60);
    go(8, 2);
    press(A);
    assert(g.page==TALK && g.dialog==PURL_DEN);
    mark("purl");
    pauseSteps(135);
    press(A);
    go(8, -10.74f);
    go(0, -10.4f);
    use(HELM);
    // Low route. The otter lives on the other branch.
    int turns[] = {RIGHT, A, RIGHT, UP, A, A, LEFT, LEFT, UP, A, A, UP, RIGHT, A, RIGHT};
    for (int i = 0; i < COUNT(turns); i++)
        pilot(turns[i]);
    assert(g.p.skiff % POOLS == POST_POOL && !(g.p.works & PURL_FREE));
    mark("lowerPost");
    press(B);
    bank();
    int xp = g.p.xp;
    use(HELM);
    press(X);
    for (int k = 0; k < 20 && lockHint(g.p.skiff); k++)
        pilot(lockHint(g.p.skiff));
    assert(g.p.works & PURL_FREE && g.p.xp == xp + 8 && g.p.skiff % POOLS == POST_POOL);
    press(X);
    for (int k = 0; k < 20 && lockHint(g.p.skiff); k++)
        pilot(lockHint(g.p.skiff));
    assert(g.p.xp == xp + 8);
    press(A);
    go(0, -11.6f);
    use(LOCK_BACK);
    go(-6, -8);
    go(0, -10.2f);
    look(0, 0, -.14f);
    pauseSteps(180);
    mark("litPump");
    go(6, -8);
    go(6, 8);
    go(0, 11.4f);
    use(ROYAL_SEAL);
    go(-6, -6);
    go(-6, 4.8f);
    use(SCHOOL_ROLL);
    go(-2.44f, 1);
    use(CHANNEL_FORK);
    press(A);
    press(RIGHT);
    assert(!g.pilot.confirm);
    press(A);
    mark("chooseOsier");
    press(A);
    assert(g.page == PLAY && (g.p.works & OSIER_FLOW));
    bank();
    go(-6, -4);
    go(0, -11.58f);
    use(SEAL_BACK);
    go(6, 8);
    go(6, -8);
    go(0, -11.6f);
    use(MILL_UP);
    assert(g.p.area == FIELD && !(g.p.works & BRIDGE_STEPS));
    go(152, 39.7f);
    look(148.02f, 40.55f, .317f);
    mark("purlHome");
    go(152, 41);
    go(154, 36);
    go(154, 29);
    look(141, 41, -.04f);
    mark("workingWheel");
    walk(154, 24);
    walk(164, 12);
    walk(167, -5);
    walk(149, -18);
    walk(141, -18);
    walk(128, -18);
    walk(108, -18);
    walk(98, -32);
    walk(94, -44);
    walk(91, -54);
    walk(80, -68);
    walk(54, -57);
    walk(23, -48);
    walk(8, -42);
    walk(0, -36);
    walk(-18, -45);
    walk(-38, -51);
    walk(-58, -43);
    walk(-75, -28);
    walk(-94, -24);
    walk(-90, 0);
    walk(-90, 18);
    walk(-90, 25);
    walk(-105, 43);
    walk(-122, 54);
    walk(-150, 54);
    walk(-166, 46);
    walk(-163.35f,44.4f);
    look(-166, 31, .174f);
    mark("schoolBank");
    assert(nearbyPlace(&g) == OSIER);
    press(A);
    mark("schoolDock");
    press(Y);
    assert(g.page == ANGLING);
    landFish();
    bank();
    assert(g.p.xp == 84 && g.p.fish == 1 && completed(&g.p, Q_WORKS));
    press(SELECT);
    mark("osierEnd");
    press(B);
}

void millChecks(void) {
    int queue[PILOT_STATES] = {0}, head = 0, tail = 1;
    bool seen[PILOT_STATES] = {true};
    int keys[] = {LEFT, RIGHT, UP, DOWN, A};
    while (head < tail) {
        int s = queue[head++], n = s;
        assert(legalLock(s));
        for (int i = 0; i < COUNT(keys); ++i) {
            int motion = 0, next = tryLock(s, keys[i], &motion);
            assert(legalLock(next));
            if (!seen[next]) {
                queue[tail++] = next;
                seen[next] = true;
            }
        }
        for (int i = 0; i < 20 && lockHint(n); i++) {
            int motion;
            n = tryLock(n, lockHint(n), &motion);
        }
        assert(n % POOLS == POST_POOL);
    }
    for (int i = 0; i < PILOT_STATES; i++)
        assert(legalLock(i) == seen[i]);
    assert(tail == 27 && !legalLock(-1) && !legalLock(PILOT_STATES));
    int base = UNDER_MILL | DRIFT_LIFTED | BOTH_SEALS | ROLL_READ;
    Game s = {.p = {.hp = 100,
                    .x = 80,
                    .z = -63.7f,
                    .works = base | GANNET_FLOW,
                    .placesRead = 1 << SPLIT_MILL,
                    .herbs = 98}};
    assert(valid(&s.p));
    readPlace(&s, GOLDEN_MILL);
    step(&s, (Cmd){.hit = Y});
    assert(!(s.p.works & BED_PICKED) && s.p.herbs == 98);
    s.p.herbs--;
    readPlace(&s, GOLDEN_MILL);
    step(&s, (Cmd){.hit = Y});
    assert(s.p.works & BED_PICKED && s.p.herbs == 99);
    passTime(&s.p, DAY_TICKS);
    assert(s.p.works == (base | GANNET_FLOW));
    printf("PASS all %d reachable water levels, gates, hint paths and Gannet dawn\n", tail);
}
