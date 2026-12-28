#include "pilot.h"
#include "memories.h"
#include "conversations.h"

// Supply partial conversations to unit fixtures through the real topic
// resolver. The controller routes below earn the complete chain themselves.
void tableFixture(Save *p, int steps) {
    const int speakers[] = {PIP, INNKEEPER, SMITH, INNKEEPER};
    Game t = {.p = *p};
    t.p.histories = 3;
    t.p.tales |= SCORE | PIPES;
    t.p.tracked = Q_SCORE;
    for (int i = 0; i < steps; ++i) {
        askAround(&t, speakers[i]);
        converse(&t, A);
        assert(tableSteps(&t.p) == (1 << (i + 1)) - 1);
        converse(&t, B);
    }
    t.p.tracked = p->tracked;
    *p = t.p;
}

static void ask(int who, const char *wanted, const char *view, const char *reply) {
    assert(g.page == PLAY && g.target == who);
    if (who == SMITH) {
        press(A | L);
        assert(g.page == TALK && g.stories.mode == ASK);
        mark("byTheAnvil");
    } else {
        press(A);
        assert(g.page == TALK && !g.stories.mode);
        pauseSteps(27);
        if (view)
            mark("atTheKettle");
    }
    assert(g.dialog == who && metBefore(&g.p, who));
    press(R);
    assert(g.stories.mode == QUESTIONS);
    int count = questionCount(&g);
    assert(count > 1 && count <= 4 + secondJourney());
    press(UP);
    press(DOWN);
    Question q = questionAt(&g, g.stories.topic);
    assert(!q.heard && strstr(q.question, wanted));
    if (view)
        mark(view);
    int time = g.p.clock;
    press(A);
    assert(g.stories.mode == ANSWERING && questionAt(&g, g.stories.topic).heard);
    pauseSteps(64);
    if (reply)
        mark(reply);
    assert(g.p.clock == time);
    Save loaded;
    assert(load(g.slot, &loaded) == SLOT_READY &&
           !memcmp(loaded.conversations, g.p.conversations, sizeof loaded.conversations));
    press(A);
    assert(g.stories.mode == QUESTIONS);
    press(X);
    assert(g.stories.mode == ASK);
    press(R);
    assert(g.stories.mode == QUESTIONS && !questionAt(&g, g.stories.topic).heard);
    press(B);
    assert(g.page == PLAY);
}
static void sit(void) {
    assert(g.target == BLUE_JUG);
    press(A);
    assert(g.stories.mode == TABLE_INVITE);
    press(A);
    assert(g.page == TALK && g.stories.mode == AT_TABLE && g.dialog == INNKEEPER);
    assert(g.p.clock >= 60 * MINUTE_TICKS && g.p.clock < 120 * MINUTE_TICKS);
}

// Odyssey approaches through Pip after meeting everyone. Social starts the
// story at the inn with just the score complete. Neither route requires the
// player to weave a quilt or own a cottage.
void tableWalk(bool pipFirst) {
    int xp = g.p.xp, gold = g.p.gold;
    assert(!tableKnown(&g.p) && journalRow(&g.p, Q_TABLE) < 0);
    int first = pipFirst ? PIP : INNKEEPER;
    int second = pipFirst ? INNKEEPER : PIP;
    visitReader(first, NULL);
    ask(first, pipFirst ? "lowest" : "missing", "personal", "firstLead");
    assert(tableKnown(&g.p) && g.p.tracked == Q_TABLE && !invitedInside(&g.p));
    resumeTrip();
    assert(tableSteps(&g.p) == (pipFirst ? 1 : 2) && goal(&g)->site == second);
    press(SELECT);
    assert(g.row == Q_TABLE);
    mark("tableJournal");
    press(Y);
    mark("tableHelp");
    press(B);
    seek(second, NULL);
    ask(second, pipFirst ? "missing" : "lowest", NULL, "otherSide");
    assert(tableSteps(&g.p) == 3);
    seek(SMITH, NULL);
    ask(SMITH, "mend", NULL, "newBowl");
    assert(tableSteps(&g.p) == 7);
    resumeTrip();
    seek(INNKEEPER, NULL);
    ask(INNKEEPER, "new bowl", NULL, "invitation");
    assert(tableSteps(&g.p) == 15 && invitedInside(&g.p));
    seek(DOOR, NULL);
    use(DOOR);
    assert(g.p.area == INN && goal(&g)->site == BLUE_JUG);
    resumeTrip();
    seek(BLUE_JUG, NULL);
    look(3.16f, -.37f, .15f);
    mark("blueJug");
    press(A);
    mark("takeASeat");
    int time = g.p.clock;
    press(B);
    assert(g.page == PLAY && g.p.clock == time + 1 && !g.p.breakfast);
    sit();
    for (int i = 0; i < 3; i++)
        press(A);
    assert(tableChoice(&g));
    press(RIGHT);
    press(B);
    assert(!g.p.breakfast && g.p.xp == xp && invitedInside(&g.p));
    resumeTrip();
    sit();
    static const char *const gallery[] = {"opening", "apology",  "forgiven", "twoMarks",
                                          "theGift", "yourTurn", "tea"};
    for (int i = 0; i < COUNT(gallery); i++) {
        assert(g.stories.mode == AT_TABLE && tableChoice(&g) == (i == 3));
        if (i == 3) {
            press(RIGHT);
            if (!pipFirst)
                press(LEFT);
        }
        pauseSteps(54);
        mark(gallery[i]);
        press(A);
        if (i == 3) {
            Save loaded;
            assert(load(g.slot, &loaded) == SLOT_READY && loaded.breakfast == g.stories.stamp &&
                   loaded.xp == xp + 18);
        }
    }
    int stamp = pipFirst ? TABLE_DOOR : TABLE_DUCK;
    assert(g.page == PLAY && g.p.breakfast == stamp && completed(&g.p, Q_TABLE));
    assert(g.p.xp == xp + 18 && g.p.gold == gold);
    resumeTrip();
    assert(g.p.breakfast == stamp && completed(&g.p, Q_TABLE));
    sit();
    pauseSteps(41);
    mark("anotherDay");
    for (int i = 0; i < 3; i++)
        press(A);
    assert(g.page == PLAY && g.p.xp == xp + 18 && g.p.gold == gold && g.p.breakfast == stamp);
    if (pipFirst) {
        viewSwitch();
        go(.63f, .68f);
        look(1.42f, 2.49f, -.25f);
        mark("newLadle");
        viewSwitch();
        go(0, -3);
        use(RETURN);
        visitReader(PIP, NULL);
        press(A | L);
        press(R);
        assert(g.stories.mode == QUESTIONS);
        for (int i = 0; i < 4 && g.stories.topic; i++)
            press(UP);
        assert(questionAt(&g, 0).heard);
        press(A);
        assert(strstr(g.msg, "door on Marn"));
        mark("remembers");
        press(B);
        press(SELECT);
        press(SHOT);
        assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_CABLE);
        mark("allTwentyTwo");
        press(B);
        press(X);
        assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "windlass"));
        mark("copperShaving");
        press(B);
        findCottage("breakfastBend");
        resumeTrip();
        viewSwitch();
        go(-.72f, 2.9f);
        look(-1.486f, 4.48f, -.152f);
        mark("littleDoor");
        viewSwitch();
        go(0, -3);
        use(LEAVE);
        assert(g.p.area == FIELD);
    }
}
void socialWalk(void) {
    recitalWalk();
    tableWalk(false);
    resumeTrip();
    assert(g.p.breakfast == TABLE_DUCK && !g.p.gold && g.p.xp == 83);
}
static void copiedTracks(void);
static void watchQuestions(void);
void socialChecks(void) {
    watchQuestions();
    copiedTracks();
    Save s = {.hp = 100, .area = FIELD, .x = 0, .z = -4, .tracked = Q_SCORE};
    assert(!metBefore(&s, SMITH) && !canDiscuss(&s, WICK) && !canDiscuss(&s, RIME));
    for (int n = 0; n <= 4; n++) {
        Save p = s;
        tableFixture(&p, n);
        assert(valid(&p));
        p.breakfast = TABLE_DOOR;
        assert(valid(&p) == (n == 4));
        p.breakfast = 3;
        assert(!valid(&p));
    }
    puts("PASS no invitation without both halves of the story and a replacement bowl");
}

static bool offered(Game *t, int id, const char *match) {
    askAround(t, id);
    assert(t->dialog == id && t->stories.mode == QUESTIONS);
    for (int i = 0; i < questionCount(t); ++i)
        if (strstr(questionAt(t, i).question, match))
            return true;
    return false;
}

static void answer(Game *t, int id, const char *match) {
    assert(offered(t, id, match));
    for (int i = 0; i < questionCount(t); i++)
        if (strstr(questionAt(t, i).question, match)) {
            t->stories.topic = i;
            converse(t, A);
            assert(questionAt(t, i).heard && valid(&t->p));
            return;
        }
    assert(0);
}

// A copied hoofprint is enough to ask Ivi before meeting any animal.
// The answer replaces the notice, but dropping the only proof of how
// the question opened used to make the writer reject its own bytes.
static void copiedTracks(void) {
    for (int follow = 0; follow < 2; ++follow) {
        Game t = {.p = {.hp = 100, .z = -27, .area = FIELD}};
        Save back;
        assert(!offered(&t, HEALER, "biggest track"));
        addPage(&t.p.leads, Q_LISTENER);
        addPage(&t.p.leads, Q_TOR);
        t.p.tracked = follow ? Q_LISTENER : Q_LAMP;
        assert(writeSave(2, &t.p) && load(2, &back) == SLOT_READY);
        t.p = back;
        answer(&t, HEALER, "biggest track");
        assert(listenerKnown(&t.p) && !t.p.listener);
        assert(samePages(activeLeads(&t.p), onePage(Q_TOR)));
        Save missing = t.p;
        missing.leads = onePage(Q_TOR);
        assert(!valid(&missing) && !writeSave(2, &missing));
        for (int j = 0; j < 2; ++j) {
            assert(writeSave(2, &t.p) && load(2, &back) == SLOT_READY);
            assert(valid(&back) && listenerKnown(&back) && !back.listener);
            assert(back.tracked == t.p.tracked && samePages(back.leads, t.p.leads));
            assert(samePages(activeLeads(&back), onePage(Q_TOR)));
            assert(samePages(bookPages(&back), bookPages(&t.p)));
            t.p = back;
        }
        // The first real sign makes the old invitation unnecessary.
        t.p.listener = ROOT_FOUND;
        assert(writeSave(2, &t.p) && load(2, &back) == SLOT_READY);
        assert(valid(&back) && listenerKnown(&back) && back.listener == ROOT_FOUND);
        assert(samePages(back.leads, onePage(Q_TOR)));
    }
    puts("PASS copied hoofprint, Ivi before a sighting, kept evidence across both banks, then real tracks");
}

// Try the glass first, or let Una work out how to burn a pie first.
// A guess about a cold cup requires both accounts and the real table.
static void watchQuestions(void) {
    for (int glassFirst = 0; glassFirst <= 1; ++glassFirst) {
        Game t = {.p = {.hp = 100, .x = 0, .z = -27, .area = FIELD}};
        assert(!offered(&t, GUARD, "aim at") && !offered(&t, SAGE, "burn five") &&
               !offered(&t, BESS, "bite out") && !offered(&t, TRADER, "cart that wide"));
        readPlace(&t, WATCH_SEAL);
        assert(!offered(&t, GUARD, "without a bolt"));
        readPlace(&t, KINGSLIT);
        assert(!offered(&t, GUARD, "without a bolt"));
        answer(&t, GUARD, "aim at");
        answer(&t, GUARD, "without a bolt");
        if (glassFirst) {
            readPlace(&t, FAR_LENS);
            answer(&t, BESS, "bite out");
            assert(!offered(&t, SAGE, "burn five"));
        }
        readPlace(&t, HOUR_TABLE);
        assert(!offered(&t, BESS, "Una thinks"));
        answer(&t, SAGE, "burn five");
        if (!glassFirst) {
            assert(!offered(&t, BESS, "Una thinks"));
            answer(&t, BESS, "bite out");
        }
        answer(&t, BESS, "Una thinks");
        assert(strstr(t.msg, "only one"));
        answer(&t, BESS, "Una thinks");
        assert(strstr(t.msg, "eyes shut"));
        Save bad = t.p;
        bad.passRead &= ~(1u << (HOUR_TABLE - LAUREL_POST));
        assert(!valid(&bad));
        bad = t.p;
        bad.conversations[6] = 0; // Una was never told
        assert(!valid(&bad));
    }
    puts("PASS gate evidence, both orders of the glass and missing accounts");
}

// Cross every topic edge available on a historical profile. This is a
// knowledge and serialization unit test, separate from physical travel.
void readerChecks(const Save *seed) {
    Game t = {.p = *seed};
    assert(!offered(&t, KEEPER, "Rime remembers"));
    bool farm = t.p.works & GANNET_FLOW;
    assert(offered(&t, TRADER, "to Gannet") == farm);
    assert(offered(&t, ORLA, "school has water") == !farm);
    assert(offered(&t, EDA, "called Fox") == !!t.p.skyInk);
    assert(!offered(&t, EDA, "Jory always"));
    assert(!offered(&t, SAGE, "Wick's little city"));
    if (seed->snow & WOKE_RIME) {
        assert(canDiscuss(&t.p, RIME));
        askAround(&t, RIME);
        converse(&t, A);
        assert(strstr(t.msg, "grandfather"));
        assert(offered(&t, KEEPER, "Rime remembers"));
        assert(!offered(&t, SAGE, "Wick's little city"));
    }
    for (int pass = 0; pass < 4; pass++)
        for (int site = 0; site < SITES; ++site) {
            if (!canDiscuss(&t.p, site))
                continue;
            askAround(&t, site);
            int memory = memoryIndex(site);
            if (memory >= 0)
                assert(!strcmp(speakerName(site), memories[memory].name));
            int n = questionCount(&t);
            assert(n > 0 && n <= 4);
            for (int j = 0; j < n; j++) {
                t.stories.topic = j;
                converse(&t, A);
                assert(t.stories.mode == ANSWERING && valid(&t.p));
                assert(t.msg[0] && questionAt(&t, j).heard);
                converse(&t, A);
            }
            converse(&t, B);
        }
    assert(offered(&t, SAGE, "Wick's little city") == !!t.p.secondFire);
    assert(offered(&t, EDA, "Jory always"));
    assert(offered(&t, TRADER, "to Gannet") == farm);
    assert(offered(&t, ORLA, "school has water") == !farm);
    assert(t.p.xp == seed->xp && t.p.gold == seed->gold);
    int speakers = 0, answers = 0;
    for (int i = 0; i < CONTACTS; i++) {
        uint32_t bits = t.p.conversations[i];
        speakers += bits != 0;
        answers += __builtin_popcount(bits >> 1);
    }
    assert(speakers == 18 + !!seed->wick + !!(seed->snow & WOKE_RIME) && answers >= speakers);
    for (int slot = 1; slot <= 2; slot++) {
        Save copy = t.p;
        if (invitedInside(&copy))
            copy.breakfast = slot;
        for (int n = 0; n < 11; n++) {
            assert(writeSave(slot, &copy));
            Save disk;
            assert(load(slot, &disk) == SLOT_READY);
            assert(!memcmp(disk.conversations, t.p.conversations, sizeof disk.conversations));
            assert(disk.breakfast == copy.breakfast && disk.xp == seed->xp &&
                   disk.works == seed->works && disk.gold == seed->gold);
            copy = disk;
        }
    }
    Save disk;
    assert(load(0, &disk) == SLOT_READY &&
           !memcmp(disk.conversations, seed->conversations, sizeof disk.conversations));
    assert(load(1, &disk) == SLOT_READY && disk.breakfast == invitedInside(&disk));
    printf("PASS %s readership %d speakers %d topics and 22 bank rotations\n",
           farm ? "Gannet" : "Osier", speakers, answers);
}
