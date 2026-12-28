#include "pilot.h"
static void ascent(void) {
    init(&g);
    press(A);
    press(A);
    // Find the dragon post first. The tracked story must lead through
    // the rope maker and ice, never back to a locked sanctuary.
    press(SELECT);
    for (int k = 0; k < QUEST_COUNT && g.row != Q_SKY; ++k)
        press(UP);
    assert(g.row == Q_SKY);
    press(X);
    assert(goal(&g)->site == WEST_ROAD);
    go(0, 12);
    go(-47, 12);
    use(WEST_ROAD);
    go(31, 12);
    go(20, 10);
    go(8, 12);
    go(8, 27);
    go(6, 38);
    go(-9, 36);
    go(-6, 42);
    go(0, 59);
    look(0, 72, .08f);
    mark("threshold");
    go(-2.8, 62);
    go(-2.8, 64);
    go(0, 68);
    go(0, 71);
    use(NORTH_ARCH);
    assert(g.p.area == SPINE && valid(&g.p) && g.p.tracked == Q_SKY && goal(&g)->site == YARA);
    for (int i = 0; i < 158; i++)
        cmd((Cmd){0});
    look(0, 60, .035f);
    mark("ridge");
}
static void checkGlides(void) {
    bool seen[ICE_CELLS][8] = {{false}};
    int queue[ICE_CELLS * 8] = {ICE_START * 8};
    int moves[] = {UP, LEFT, DOWN, RIGHT};
    seen[ICE_START][0] = true;
    int n = 1;
    for (int i = 0; i < n; i++) {
        int at = queue[i] / 8, mask = queue[i] % 8;
        for (int j = 0; j < 4; j++) {
            int bits = mask;
            int end = iceMove(at, moves[j], &bits);
            assert(!icePillar(end) && end >= 0 && end < 81);
            assert((bits & mask) == mask && bits >= 0 && bits <= 7);
            if (!seen[end][bits]) {
                queue[n++] = end * 8 + bits;
                seen[end][bits] = true;
            }
        }
        for (int j = 0; j < 25 && mask != SUNS_ALL; j++) {
            int hint = iceAdvice(at, mask);
            int next = hint == X ? ICE_START : iceMove(at, hint, &mask);
            assert(next != at);
            at = next;
        }
        assert(mask == SUNS_ALL);
    }
    printf("PASS hints from %d ice positions and light sets\n", n);
}

void skatePond(void) {
    int base=g.p.xp;
    checkGlides();
    use(SKATES);
    assert(g.page == SKATING && g.skater.from == ICE_START);
    mark("startice");
    press(Y);
    assert(g.skater.help == UP);
    mark("line");
    press(UP);
    for (int i = 0; i < 22; i++)
        cmd((Cmd){0});
    mark("skating");
    assert(g.skater.lit == 1 && !g.p.iceStop && !g.p.suns);
    Save before;
    assert(load(0, &before) == SLOT_READY && !before.iceStop && !before.suns && valid(&before));
    press(B);
    for (int i = 0; i < 80 && g.page == SKATING; i++)
        cmd((Cmd){0});
    assert(g.page == PLAY && g.p.iceStop == 50 && g.p.suns == 1);
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.area == SPINE);
    if (g.p.snow & MET_YARA) {
        int suns = g.p.suns;
        assert(g.p.iceStop == 50 && iceMove(49, UP, &suns) == 49);
        for (int page = 0; page < 2; ++page) {
            Game visitor = g;
            int quest = page ? Q_SKY : Q_RIME;
            trackQuest(&visitor, quest);
            assert(goal(&visitor)->site == SKATES);
            TripNote note;
            tripNote(&visitor, false, &note);
            assert(strstr(note.body, "caught one sun"));
            tripNote(&visitor, true, &note);
            assert(!strcmp(note.body, hintFor(&visitor, quest)));
            assert(!strstr(note.body, "north") && strstr(note.body, "Y"));
            nextFootstep(&visitor, &note);
            assert(strstr(note.body, "press A") && strstr(note.body, "Y"));
        }
    }
    use(SKATES);
    assert(g.skater.from == 49 && g.p.suns == 1);
    Game advice = g;
    step(&advice, (Cmd){.hit = Y});
    int same = g.p.suns;
    assert(advice.skater.help && iceMove(49, advice.skater.help, &same) != 49);
    mark("reopen");
    press(X);
    assert(g.p.iceStop == 0 && g.p.suns == 1);
    int sequence[] = {LEFT, UP, RIGHT, DOWN, RIGHT, UP, LEFT, UP};
    for (int i = 0; i < COUNT(sequence); i++) {
        press(sequence[i]);
        assert(g.skater.duration);
        while (g.skater.duration)
            cmd((Cmd){0});
        if (i == 2) {
            assert(g.p.suns == 3);
            mark("two");
        }
    }
    assert(g.page == PLAY && g.p.suns == 7 && valid(&g.p));
    if (!journeyDone(&g.p) && !lessonsPassed(&g.p)) // Late is fine, too. Nobody has to be following anything.
        assert(g.p.tracked == Q_SKY && goal(&g)->site == RIME);
    mark("gold");
    int xp = g.p.xp;
    use(SKATES);
    assert(g.page == PLAY && xp == g.p.xp && xp == base+32);
    Save bad = g.p;
    bad.iceStop = 11;
    assert(!valid(&bad));
    bad = g.p;
    bad.suns = 1;
    assert(!valid(&bad));
}
void wakeCourier(void) {
    ascent();
    go(0, -13);
    look(-7, -6, .089f);
    mark("station");
    go(-1.7, -9);
    press(A);
    assert(g.page == TALK && g.dialog == YARA);
    assert(g.p.tracked == Q_SKY && goal(&g)->site == SKATES);
    mark("yara");
    press(A);
    go(0, 3);
    look(0, 26, .062f);
    mark("ice");
    go(0, 10.6f);
    assert(nearest(&g) == SKATES);
    mark("landing");
    skatePond();
    go(0, 3);
    go(12, 4);
    go(24, -1);
    use(WIND_SHELTER);
    go(13, 3);
    go(21, 9);
    go(21, 26);
    look(26.5f, 42, .054f);
    mark("nesting");
    go(24, 38);
    assert(nearest(&g) == RIME);
    mark("dozing");
    press(A);
    assert(g.page == TALK && g.dialog == RIME && g.wake);
    mark("sleeper");
    for (int i = 0; i < 74; i++)
        cmd((Cmd){0});
    mark("stirring");
    for (int i = 0; i < 72; i++)
        cmd((Cmd){0});
    assert(!g.wake);
    mark("rime");
    press(A);
    assert(g.p.xp == 54 && (g.p.snow & WOKE_RIME));
    use(RIME);
    assert(g.p.tracked == Q_SKY && goal(&g)->site == GONG);
    assert(g.p.xp == 54);
    go(18, 48);
    go(5, 52);
    look(0, 63, -.084f);
    mark("sanctuary");
    go(0, 60.16f);
    assert(nearest(&g) == AERIE);
    go(5, 52);
    go(-12, 51);
    go(-24, 43);
    go(-32, 29);
    use(GONG);
    assert(g.p.tracked == Q_SKY && goal(&g)->site == AERIE);
    use(GONG);
    assert(g.p.xp == 64);
    wearReward(STORMWEAVE, "storm", "compass");
}
void snowWalk(void) {
    wakeCourier();
    go(-30, 28);
    look(4, 4, .25f);
    mark("pass");
    go(-24, 23);
    go(-21, 13);
    go(-12, 5);
    go(0, 3);
    go(0, -23);
    use(SOUTH_ARCH);
    assert(g.p.area == WINDMERE && valid(&g.p));
}
