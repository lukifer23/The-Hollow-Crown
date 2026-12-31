#include "pilot.h"

static void waitTicks(int n) {
    for (int i = 0; i < n; i++)
        cmd((Cmd){0});
}
static void newArrival(void) {
    init(&g);
    press(A);
    press(RIGHT);
    press(DOWN);
    for (int j = 0; j < 4; j++)
        press(RIGHT);
    press(DOWN);
    press(RIGHT);
    press(DOWN);
    press(RIGHT);
    press(DOWN);
    press(RIGHT);
    press(RIGHT);
    press(X);
    waitTicks(59);
    mark("close");
    press(X);
    for (int i = 0; i < 62; i++)
        cmd((Cmd){.turn = 1});
    mark("braids");
    press(A);
    go(0, -4);
    go(6, .2);
    use(SMITH);
    assert(g.p.weapon == SWORD);
}
static void guide(void) {
    press(SELECT);
    press(RIGHT);
    waitTicks(44);
    mark("steel");
    press(DOWN);
    waitTicks(36);
    mark("ash");
    press(DOWN);
    waitTicks(36);
    mark("glass");
    press(DOWN);
    press(X);
    assert(g.page == MOVES && g.lesson.form == SWEEP_OUT);
    press(Y);
    press(A);
    for (int i = 0; i < FORMS + 1; i++) {
        assert(g.lesson.form == i);
        waitTicks(i == SUNFALL ? 38 : 21);
        if (i == SUNFALL)
            mark("plunge");
        if (i == DRAW_BOW)
            mark("nock");
        if (i == SWEEP_OUT)
            mark("cut");
        waitTicks(50);
        if (i == FORMS) {
            for (int n = 0; n < 13; n++)
                cmd((Cmd){.turn = 1});
            mark("guard");
        }
        waitTicks(18);
        press(RIGHT);
    }
    press(B);
    press(B);
    assert(g.page == PLAY && !g.p.blades && g.p.gold == 0 && g.mana == 100);
}
static void restart(void) {
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.area == TRAINING && !g.bout.running && valid(&g.p));
}
static void upTheStairs(void) {
    go(4, 3.6f);
    go(6.6f, 7.6f); // Round the bandstand
    go(6.6f, 11.8f);
    go(11.7f, 11.8f);
    look(17, 15.5f, .03f);
    mark("flags");
    go(17, 11.8f);
    use(WATCH_DOOR);
    assert(g.p.area == TRAINING && g.p.tracked == Q_FEN && !g.p.badges);
    waitTicks(150);
    look(0, 1.5f, .078f);
    mark("high");
    press(SELECT);
    press(A);
    assert(g.page == MAP);
    waitTicks(42);
    mark("chart");
    press(A);
}
static void shoot(int key) {
    for (int i = 0; i < 48 && g.cool; i++)
        cmd((Cmd){0});
    press(key);
    waitTicks(11);
    if (!g.bout.running)
        mark(key == R ? "staff" : (g.p.badges & AIM_MARK) ? "closeShot" : "arrow");
    waitTicks(32);
}
static void blockWing(bool counter) {
    Enemy *e = &g.enemy[CAPTAIN];
    for (int i = 0; i < 270 && e->wind < 18; ++i)
        cmd((Cmd){0});
    assert(e->wind >= 18);
    while (e->wind > 18)
        cmd((Cmd){0});
    if (!counter)
        mark("stretch");
    while (e->wind > 4)
        cmd((Cmd){0});
    for (int i = 0; i < 6; i++)
        cmd((Cmd){.held = L, .hit = i ? 0 : L});
    assert(e->stun && g.fight.action.counter);
    if (counter) {
        press(X);
        waitTicks(6);
        mark("counter");
        assert(g.bout.marks & GUARD_MARK);
    } else {
        mark("parried");
        assert(g.p.badges & GUARD_MARK);
    }
    waitTicks(25);
}
static void sunfall(bool first) {
    for (int i = 0; i < 140; ++i) {
        cmd((Cmd){.held = X});
        if (first && g.fight.action.form == SWEEP_OUT && g.attack == forms[SWEEP_OUT].duration - 9)
            markHeld("swing", (Cmd){.held = X});
        if (g.fight.action.form == SUNFALL && g.attack == forms[SUNFALL].duration - 14) {
            if (first)
                mark("sunfall");
            break;
        }
    }
    if (!((g.bout.running ? g.bout.marks : g.p.badges) & CUT_MARK))
        fprintf(stderr,
                "miss first=%d pos %.2f %.2f heading %.2f weapon %d form %d age %d flags %d %d "
                "timer %d\n",
                first, g.p.x, g.p.z, g.face, g.p.weapon, g.fight.action.form, g.attack, g.p.badges,
                g.bout.marks, g.bout.ticks);
    assert((g.bout.running ? g.bout.marks : g.p.badges) & CUT_MARK);
    waitTicks(36);
}
void earnFeathers(bool preview) {
    newArrival();
    if (preview)
        guide();
    upTheStairs();
    passWatch();
    assert(g.p.gold==12 && g.p.xp==35 && g.p.hp==100);
}
void passWatch(void) {
    int archery=g.p.archery, xp=g.p.xp,gold=g.p.gold;
    shoot(SHOT);
    assert(g.p.badges == AIM_MARK);
    restart();
    assert(g.p.badges == AIM_MARK && g.p.archery == archery+5);
    go(0, -.86f);
    look(0, 1.5f, .16f);
    shoot(SHOT);
    assert(g.p.badges == AIM_MARK && g.p.archery == archery+5);
    blockWing(false);
    sunfall(true);
    assert(g.p.badges == (GUARD_MARK | AIM_MARK | CUT_MARK));
    shoot(R);
    assert(g.p.badges == GRADUATED && g.p.gold == gold+12 && g.p.xp == xp+30);
    mark("graduated");
}

// The timed one, for somebody who's already got the four feathers.
void raceHer(void) {
    const int hp = g.p.hp;
    go(-3.75f, -5.1f);
    use(HOURGLASS);
    assert(g.bout.running && !g.bout.remembers);
    shoot(SHOT);
    go(-1.15f, -.5f);
    look(0, 1.5f, .176f);
    sunfall(false);
    blockWing(true);
    shoot(R);
    assert(!g.bout.running && g.p.bestBout && g.p.hp == hp);
    waitTicks(52);
}

void sparWalk(void) {
    earnFeathers(true);
    wearReward(FEATHER_MAIL, "feather", "owl");
    mark("armored");
    waitTicks(120);
    go(-3.75, -5.1);
    use(HOURGLASS);
    assert(g.bout.running);
    restart();
    assert(g.p.badges == GRADUATED && !g.p.bestBout);
    use(HOURGLASS);
    assert(g.bout.running);
    TripNote note;
    tripNote(&g, false, &note);
    assert(!note.free && strstr(note.title, "rematch"));
    nextFootstep(&g, &note);
    assert(strstr(note.body, "Sunsteel"));
    mark("timer");
    shoot(SHOT);
    assert(g.bout.marks == AIM_MARK);
    go(-1.15f, -.5f);
    look(0, 1.5f, .176f);
    sunfall(false);
    assert(g.bout.marks == (AIM_MARK | CUT_MARK));
    nextFootstep(&g, &note);
    assert(strstr(note.body, "L1") && strstr(note.body, "X"));
    blockWing(true);
    shoot(R);
    assert(!g.bout.running && g.p.bestBout && g.p.hp == 100);
    mark("record");
    assert(rank(&g.p, BLADES) == 2);
    int best = g.p.bestBout;
    waitTicks(52);
    look(0, 1.5f, .29f);
    mark("lesson");
    cmd((Cmd){.held = L | X, .hit = L | X});
    assert(g.fight.action.form == SUNWHEEL && g.attack);
    waitTicks(14);
    mark("pivot");
    waitTicks(6);
    mark("wheel");
    waitTicks(9);
    mark("catch");
    assert(g.fight.action.struck == (1u << CAPTAIN));
    waitTicks(31);
    press(SELECT);
    press(RIGHT);
    press(X);
    for (int i = 0; i < FORMS + 1 && g.lesson.form != SUNWHEEL; i++)
        press(LEFT);
    assert(g.page == MOVES && g.lesson.form == SUNWHEEL);
    if (!g.lesson.slow)
        press(Y);
    press(A);
    waitTicks(58);
    mark("turntable");
    waitTicks(87);
    press(B);
    press(B);
    assert(g.page == PLAY && !g.attack);
    for (int i = 0; i < 110; i++) {
        Cmd stepSide = {.x = i < 34 || i >= 89 ? 1 : -1, .z = -.44f, .held = L, .hit = i ? 0 : L};
        cmd(stepSide);
        if (i == 47)
            markHeld("shuffle", stepSide);
    }
    waitTicks(20);
    go(0, -8.51f);
    look(0, -12, .026f);
    mark("stairs");
    use(WATCH_EXIT);
    assert(g.p.area == FIELD && g.p.gold == 12 && g.p.xp == 35);
    press(START);
    press(UP);
    press(A);
    press(A);
    assert(rank(&g.p, BLADES) == 2);
    assert(valid(&g.p) && g.p.bestBout == best && completed(&g.p, Q_FEN) &&
           g.p.outfit == FEATHER_MAIL);
    Save bad = g.p;
    bad.badges = 14;
    assert(!valid(&bad));
    bad = g.p;
    bad.flags = 0;
    bad.weapon = 0;
    bad.bestBout = 0;
    assert(!valid(&bad));
    printf("PASS Captain Clack, four feathers out of order, interrupted practice and rematch in "
           "%.2fs\n",
           best * DT);
}

void lessonChecks(void) {
    Game r = {.opt = {.mode = 1}};
    resume(&r, (Save){.hp = 100, .x = 17, .z = 11.8f});
    step(&r, (Cmd){.hit = A});
    assert(r.p.area == FIELD && r.p.tracked == Q_FEN && goal(&r)->site == SMITH);
    Save base = {.area = TRAINING, .hp = 100, .flags = ARMED, .weapon = SWORD, .z = -1.34f};
    resume(&r, base);
    for (int t = 0; t < 128 && r.enemy[CAPTAIN].wind != 10; t++)
        step(&r, (Cmd){0});
    assert(r.enemy[CAPTAIN].wind == 10 && !r.p.badges);
    step(&r, (Cmd){.hit = B});
    for (int t = 0; t < 16; ++t)
        step(&r, (Cmd){0});
    assert(r.p.badges == GUARD_MARK && r.p.defense == 5 && r.p.z < -2.1f && r.p.hp == 100);
    // Walk across the test line mid-flight in both directions. Only the
    // position at release matters, even when using the shortcut with a sword.
    for (int i = 0; i < 2; i++) {
        base.z = i ? -3.58f : -3.42f;
        resume(&r, base);
        step(&r, (Cmd){.hit = SHOT});
        for (int t = 0; t < forms[DRAW_BOW].contact; ++t)
            step(&r, (Cmd){0});
        assert(!r.p.badges);
        for (int t = 0; t < 10; ++t)
            step(&r, (Cmd){.z = i ? 1 : -1});
        assert((r.p.z > -3.50f) == i);
        assert(r.p.badges == (i ? AIM_MARK : 0));
    }
    // Waiting, taking hits or firing from too close never earns a lesson.
    resume(&r, (Save){.area = TRAINING, .hp = 19, .flags = ARMED, .weapon = SWORD, .z = -1.2f});
    for (int t = 0; t < 790; ++t)
        step(&r, (Cmd){.held = SHOT});
    assert(r.enemy[CAPTAIN].attacks > 3 && r.p.hp == 19 && !r.p.badges && !r.p.archery);
    puts("PASS unarmed directions, dodging clear, bow release distance and safe practice");
}
