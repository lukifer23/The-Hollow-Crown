#include "pilot.h"

static void chooseQuest(int id) {
    press(SELECT);
    assert(g.page == BOOK && g.bookTab == QUESTS);
    for (int i = 0; i < QUEST_COUNT && g.row != id; i++)
        press(DOWN);
    press(Y);
    mark("songbook");
    press(X);
    assert(g.page == PLAY && g.p.tracked == id);
}
void playPhrase(int verse) {
    assert(g.page == CARILLON && g.p.melody == verse);
    const Phrase *phrase = &phrases[verse];
    assert(phrase->count >= 2 && phrase->count <= NOTES);
    // Listen all the way through. Confirm each heard pitch and lit pipe.
    int played = 0;
    for (int j = 0; j < 222 && g.recital.playback; ++j) {
        cmd((Cmd){0});
        if (g.sound >= TONE_LOW && g.sound <= TONE_TOP) {
            assert(g.recital.flash && g.recital.key == (int)g.sound - TONE_LOW);
            ++played;
            if (verse == 0 && played == 2)
                mark("listen");
        }
    }
    assert(played == phrase->count && !g.recital.playback);
    for (int i = 0; i < phrase->count; ++i) {
        if (verse == 0 && i == 1) {
            press(RIGHT);
            assert(g.recital.error && g.recital.progress == 1);
            press(Y);
            mark("lesson");
        }
        press(phrase->keys[i]);
        assert(g.recital.progress == i + 1);
    }
    assert(g.recital.delay && g.p.melody == verse + 1);
    if (verse == 2)
        mark("echoes");
    for (int i = 0; i < 64 && g.recital.delay; ++i)
        cmd((Cmd){0});
}
static void restart(void) {
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.tracked == Q_SCORE);
}
void recitalWalk(void) {
    init(&g);
    press(A);
    press(A);
    chooseQuest(Q_SCORE);
    assert(goal(&g)->site == TOWER);
    go(0, -6);
    go(0, 20);
    go(0, 33);
    go(2, 40);
    go(4, 47);
    go(7, 56);
    go(8, 63);
    use(TOWER);
    assert(g.p.area == HUSH && goal(&g)->site == WATER_WAY);
    go(0, -4.5);
    go(-4.5, -5);
    go(-8.84, -.45);
    use(WATER_WAY);
    assert(goal(&g)->site == TALLY);
    go(0, 9);
    go(-5.61f, 10.3f);
    press(A);
    assert(g.page == TALK && g.dialog == TALLY);
    mark("chart");
    press(A);
    restart();
    assert(g.p.area == RILL && g.p.histories == 2 && goal(&g)->site == RILL_BACK);
    press(SELECT);
    mark("oneRecord");
    press(Y);
    assert(g.hint && strstr(hintFor(&g, Q_SCORE), "Lantern Archive"));
    mark("otherRecord");
    press(B);
    go(0, 9);
    go(0, -12.6f);
    use(RILL_BACK);
    assert(goal(&g)->site == LIGHT_WAY);
    go(-4.5, -5);
    go(4.5, -5);
    go(8.84, -.45);
    use(LIGHT_WAY);
    assert(goal(&g)->site == MEMORY && strstr(hintFor(&g, Q_SCORE), "log"));
    go(4.4, -10);
    press(A);
    assert(g.page == TALK && g.dialog == MEMORY);
    mark("diary");
    press(A);
    go(0, -12.14f);
    use(ARCHIVE_BACK);
    go(4.5, -5);
    go(0, -12.64f);
    use(HUSH_UP);
    assert(g.p.histories == 3 && goal(&g)->site == SAGE);
    go(7, 56);
    go(4, 47);
    go(2, 40);
    go(0, 33);
    go(0, 19);
    go(3, 16);
    press(A);
    assert(g.page == TALK && g.dialog == SAGE);
    mark("una");
    press(A);
    restart();
    press(A);
    assert(g.page == TALK && g.dialog == SAGE && strstr(g.msg, "Pip") && g.p.xp == 15);
    press(B);
    assert(goal(&g)->site == PIP);
    go(0, 12);
    go(0, -11);
    go(-3, -14);
    use(PIP);
    assert(goal(&g)->site == CHIMES && g.p.xp == 25);
    press(A);
    assert(g.page == TALK && g.dialog == PIP && strstr(g.msg, "pipes"));
    press(A);
    assert(g.p.xp == 25);
    go(-3, -2.1f);
    use(CHIMES);
    playPhrase(0);
    press(B);
    restart();
    assert(g.p.melody == 1);
    use(CHIMES);
    playPhrase(1);
    playPhrase(2);
    assert(g.recital.clock == 1 && completed(&g.p, Q_SCORE) && !g.p.weapon);
    press(RIGHT);
    mark("curfew");
    press(X);
    assert(g.recital.clock == 2);
    press(LEFT);
    mark("freestyle");
    press(B);
    press(A);
    assert(g.page == PLAY && g.p.clock >= 31860 && g.p.clock < 31864);
    look(0, 10, -.06f);
    mark("evening");
    restart();
    assert(g.p.melody == VERSES && g.p.xp == 65);
    use(CHIMES);
    assert(g.recital.clock == 1);
    press(A);
    assert(g.p.clock < 4 && g.p.xp == 65);
    mark("morning");
}
void recitalChecks(void) {
    Game test = {0};
    Save p = {.hp = 100,
              .x = -3,
              .z = -2,
              .tales = SCORE | PIPES,
              .histories = 3,
              .melody = 3,
              .clock = 26100,
              .picked = 7,
              .harvest = 15,
              .catchWait = 200,
              .crop = 151};
    assert(valid(&p));
    resume(&test, p);
    startRecital(&test);
    playChimes(&test, (Cmd){.hit = RIGHT});
    playChimes(&test, (Cmd){.hit = A});
    assert(test.p.clock == 31860 && test.p.harvest == 15 && test.p.picked == 7 &&
           !test.p.catchWait && test.p.crop == 3601);
    startRecital(&test);
    playChimes(&test, (Cmd){.hit = A});
    assert(!test.p.clock && !test.p.picked && !test.p.harvest);
    // Waiting twice at the chimes cannot stand in for a day on the road.
    test.p.oddities |= 1u << HALF_TICKET;
    assert(valid(&test.p));
    int before = test.p.gold;
    for (int i = 0; i < 20; ++i) {
        startRecital(&test);
        playChimes(&test, (Cmd){.hit = A});
        assert(test.page == PLAY && !test.p.clock && valid(&test.p));
    }
    printf("Twenty waits at the chimes gave %d coins\n", test.p.gold - before);
    assert(test.p.gold == before + 3);
    assert(test.p.ferryWalk == FERRY_WALK);
    for (int n = 0; n < FERRY_WALK; ++n)
        serveCustomers(&test, false);
    assert(test.p.ferryWalk == FERRY_WALK);
    for (int n = 1; n < FERRY_WALK; ++n)
        serveCustomers(&test, true);
    startRecital(&test);
    playChimes(&test, (Cmd){.hit = A});
    assert(test.p.ferryWalk == 1 && test.p.gold == before + 3);
    Save back;
    Save sample = safeProfile(&test);
    assert(valid(&sample) && writeSave(2, &sample) && load(2, &back) == SLOT_READY);
    assert(back.ferryWalk == 1 && back.gold == before + 3);
    resume(&test, back);
    serveCustomers(&test, true);
    assert(!test.p.ferryWalk);
    startRecital(&test);
    playChimes(&test, (Cmd){.hit = A});
    assert(test.p.gold == before + 6 && test.p.ferryWalk == FERRY_WALK);
    for (unsigned k = FERRY_WALK; k > 0; k >>= 1) {
        sample.ferryWalk = k;
        assert(writeSave(2, &sample) && load(2, &back) == SLOT_READY && back.ferryWalk == k);
    }
    test.p.ferryWalk++;
    assert(!valid(&test.p));
    p.ferryWalk = 1;
    assert(!valid(&p));
    p.ferryWalk = 0;
    p.tales = PIPES;
    assert(!valid(&p));
    p.tales = SCORE;
    assert(!valid(&p));
    p.melody = 0;
    p.histories = 1;
    assert(!valid(&p));
    p.tales = STRIDER;
    assert(!valid(&p));
    p.tales = LETTER;
    assert(!valid(&p));
    for (int a = 0; a < AREAS; a++) {
        test.p.area = a;
        for (int q = 0; q < QUEST_COUNT; q++) {
            test.p.tracked = q;
            assert(questTitle(q) && questStep(&test, q)->goal && questStory(&test, q) &&
                   hintFor(&test, q));
            Point target;
            if (waypoint(&test, &target))
                assert(isfinite(target.x) && isfinite(target.z));
        }
    }
    puts("PASS song clock, quest data, irreversible reward validation");
}
