#include "conversations.h"
#include "memories.h"
#include "pilot.h"
#include <string.h>

static const Save ferried = {.hp = 100, .area = OWLHOLD, .z = -6, .knock = ENTERED_BOUGH, .hold = HOLD_BITS,
                             .march = MARCH_BITS, .marchSites = MARCH_SIGHTS};

static void through(int site) {
    seek(site, NULL);
    use(site);
}
static void hangUp(void) {
    press(B);
    if (g.page == TALK)
        press(B);
    assert(g.page == PLAY);
}
// Read an ordinary page the way its hint star would.
static void setLock(int n, const char *open, const char *half, const char *done) {
    seek(LOW_LOCK + n, NULL);
    press(A);
    assert(g.page == WATER_DOORS && g.lock.board == n && !(g.p.choir & (FIRST_LOCK << n)));
    pauseSteps(24);
    if (open)
        mark(open);
    for (int i = 0; g.page == WATER_DOORS; i++) {
        int move, left = breathHint(breathBoards + n, g.lock.state, &move);
        assert(left > 0 && i < 24);
        if (move == BREATH_MOVES - 1)
            press(DOWN);
        else {
            while (g.lock.door != move)
                press(RIGHT);
            press(A);
        }
        pauseSteps(18);
        if (i == 1 && half)
            mark(half);
    }
    assert(g.page == TALK && g.dialog == LOW_LOCK + n && (g.p.choir & (FIRST_LOCK << n)));
    pauseSteps(40);
    if (done)
        mark(done);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static void ringBells(const char *first, const char *last) {
    seek(CHANGE_ROPES_SITE, NULL);
    press(A);
    assert(g.page == WINDOW_ROPES);
    pauseSteps(20);
    if (first)
        mark(first);
    for (int pulls = 0; g.page == WINDOW_ROPES;) {
        if (g.ropes.wait) {
            if (last && g.ropes.round == CHANGE_BOARDS - 1 && g.ropes.wait == 30)
                mark(last);
            cmd((Cmd){0});
            continue;
        }
        int rope, left = changeHint(changeBoards + g.ropes.round, g.ropes.state, &rope);
        assert(left > 0 && pulls++ < 40);
        while (g.ropes.rope != rope)
            press(RIGHT);
        press(A);
        pauseSteps(26);
    }
    assert(g.page == TALK && (g.p.choir & RANG_WINDOWS));
    press(A);
}
static void readWall(const char *first, const char *last) {
    static const int key[GLIMMER_MOVES] = {LEFT, RIGHT, DOWN, UP, L, R};
    seek(WATER_WALL, NULL);
    press(A);
    assert(g.page == WATER_LIGHT);
    pauseSteps(24);
    if (first)
        mark(first);
    for (int moves = 0; g.page == WATER_LIGHT;) {
        if (g.light.wait) {
            if (last && g.light.round == GLIMMER_BOARDS - 1 && g.light.wait == 30)
                mark(last);
            cmd((Cmd){0});
            continue;
        }
        int move, left = glimmerHint(glimmerBoards + g.light.round, g.light.state, &move);
        assert(left > 0 && moves++ < 48);
        press(key[move]);
        pauseSteps(20);
    }
    assert(g.page == TALK && (g.p.choir & READ_WATERLIGHT));
    press(A);
}
static void hear(int site, unsigned fact, const char *word, const char *frame) {
    seek(site, NULL);
    press(A);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word) && (g.p.choir & fact) == fact);
    pauseSteps(40);
    if (frame)
        mark(frame);
    hangUp();
}
// Seven slow swings. The first one is allowed to land.
static void practise(void) {
    int hp = g.p.hp, xp = g.p.xp;
    go(4.1f, 11.1f); // The needle never points at them.
    look(sites[OAR_RACK].x, sites[OAR_RACK].z, .1f);
    mark("oarRack");
    assert(nearest(&g) == OAR_RACK);
    press(A);
    assert(g.page == OAR_BOUT && !g.oars.turn);
    pauseSteps(OAR_LIFT);
    mark("paddedOars");
    press(RIGHT);
    assert(g.oars.land && !g.oars.blocked && g.oars.missed == 1);
    pauseSteps(12);
    mark("softBop");
    while (g.page == OAR_BOUT) {
        while (g.page == OAR_BOUT && (g.oars.land || g.oars.clock < OAR_LIFT))
            cmd((Cmd){0});
        if (g.page != OAR_BOUT)
            break;
        int turn = g.oars.turn, side = oarSide(turn);
        press(side < 0 ? LEFT : side ? RIGHT : UP);
        assert(g.oars.blocked && g.oars.missed == 1);
        pauseSteps(12);
        if (turn == 2)
            mark("tok");
    }
    assert(g.page == TALK && (g.p.choir & SPARRED) && g.p.hp == hp && g.p.xp == xp);
    pauseSteps(30);
    mark("bothWon");
    hangUp();
}
static void toArea(int area) {
    for (int hop = 0; hop < 9 && g.p.area != area; hop++)
        through(goal(&g)->site);
    assert(g.p.area == area);
}
static void study(int kind, const char *lens) {
    Roost h = roadPerch(&g, kind);
    look(h.at.x, h.at.z, .04f);
    assert(watchingRoad(&g) == kind);
    for (int i = 0; i < 2 * FLOWER_STUDY && !(g.p.roadLife[kind] & ACTION_NOTED); i++)
        cmd((Cmd){0});
    assert(g.p.roadLife[kind] & ACTION_NOTED);
    for (int i = 0; i < 40; i++)
        cmd((Cmd){.held = L, .hit = i ? 0 : L});
    assert(g.wild.road == kind + 1);
    markHeld(lens, (Cmd){.held = L});
    cmd((Cmd){0});
}

// The whole story on foot. Everything here is done with a player's buttons.
void keeperWalk(bool home, bool returning) {
    int xp = g.p.xp, gold = g.p.gold;
    StoryPages before = finishedStories(&g.p);
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_KEEPER; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_KEEPER);
    mark("redNotice");
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == Q_KEEPER && !g.p.choir);
    for (int hop = 0; hop < 9 && goal(&g)->site != JOSS; hop++)
        through(goal(&g)->site);
    seek(JOSS, NULL);
    press(A);
    assert(g.page == TALK && g.p.choir == PAID_FARE && strstr(g.msg, "fare"));
    pauseSteps(40);
    mark("theFare");
    hangUp();
    for (int hop = 0; hop < 9 && goal(&g)->site != CHOIR_STEPS; hop++)
        through(goal(&g)->site);
    seek(CHOIR_STEPS, "ferryWaits");
    use(CHOIR_STEPS);
    assert(g.p.area == CHOIR && (g.p.choir & ENTERED_CHOIR) && valid(&g.p));
    pauseSteps(30);
    look(0, 8, .02f);
    mark("choirFirst");
    // The water is only ever something to look at.
    go(0, -10);
    for (int i = 0; i < 90; i++)
        cmd((Cmd){.z = 1});
    assert(g.p.z < channels[0] && g.p.hp > 0);
    if (!returning) {
        seek(LOW_LOCK, NULL);
        press(A);
        press(Y);
        assert(g.lock.help);
        pauseSteps(10);
        mark("breathStar");
        press(B);
        assert(g.page == PLAY && !(g.p.choir & FIRST_LOCK));
        resumeTrip();
    }
    setLock(0, "lowDoors", "halfBreath", "firstRaft");
    setLock(1, NULL, NULL, NULL);
    setLock(2, "highDoors", NULL, NULL);
    go(0, 7.8f);
    look(0, 15.4f, -.1f);
    mark("riverWarden");
    seek(RIVER_WARDEN, NULL);
    greetReader(RIVER_WARDEN, "smallCup");
    assert(g.p.choir & MET_WARDEN);
    askReader("lonely", "notVery");
    hangUp();
    if (!returning)
        practise();
    ringBells("fiveBells", "threeWindows");
    readWall("waterLight", "keptHerCompany");
    hear(PALACE_PIPE, HEARD_ORDER, "same cough", "oldEcho");
    press(A); // Word for word, twice.
    assert(g.page == TALK && strstr(g.msg, "sock"));
    hangUp();
    hear(BREATH_GRATE, HEARD_BREATHER, "winces", "breathing");
    if (!returning) {
        Roost h = roadPerch(&g, PANE_FISH);
        go(h.at.x + (h.at.x > 0 ? -3 : 3), h.at.z + 1.9f);
        study(PANE_FISH, "paneLens");
        h = roadPerch(&g, WICK_SNAIL);
        // The stone hides it from the wrong side, however close anybody stands.
        go(h.at.x + (h.at.x > 0 ? -1.9f : 1.9f), h.at.z - 2.75f * cosf(h.yaw));
        h = roadPerch(&g, WICK_SNAIL);
        look(h.at.x, h.at.z, .02f);
        pauseSteps(40);
        assert(!g.p.roadLife[WICK_SNAIL] && watchingRoad(&g) != WICK_SNAIL);
        go(0, g.p.z); // Over the raft, and round to its own side.
        go(0, h.at.z + 2.8f * cosf(h.yaw));
        go(h.at.x + (h.at.x > 0 ? -1.4f : 1.4f), h.at.z + 2.8f * cosf(h.yaw));
        study(WICK_SNAIL, "snailLens");
        press(SELECT);
        press(A);
        mark("choirMap");
        press(A);
        if (g.page != PLAY)
            press(B);
        go(0, g.p.z);
        go(0, 10.6f);
    }
    resumeTrip();
    // Nobody may choose for them. The Warden sends the traveler up to ask.
    if (g.p.x < -3)
        go(-3, 11.4f);
    go(0, 10.6f);
    greetReader(RIVER_WARDEN, NULL);
    assert(g.page == TALK && strstr(g.msg, "isn't mine") && !(g.p.choir & BELL_CHOSEN));
    hangUp();
    for (int hop = 0; hop < 4 && goal(&g)->site != SEDGE; hop++)
        through(goal(&g)->site);
    seek(SEDGE, NULL);
    greetReader(SEDGE, "carryACorner");
    assert(g.p.choir & ASKED_MARCH);
    hangUp();
    for (int hop = 0; hop < 9 && goal(&g)->site != JORY; hop++)
        through(goal(&g)->site);
    visitReader(JORY, NULL);
    greetReader(JORY, "sheSaidHello");
    assert((g.p.choir & ASKED_OSIER) && g.p.xp == xp);
    hangUp();
    resumeTrip();
    toArea(CHOIR);
    seek(RIVER_WARDEN, NULL);
    press(A);
    assert(g.page == BELL_CHOICE);
    pauseSteps(12);
    mark("bothAreKind");
    press(B); // It can wait as long as anybody likes.
    assert(g.page == PLAY && !(g.p.choir & BELL_CHOSEN));
    seek(RIVER_WARDEN, NULL);
    press(A);
    if (!home)
        press(DOWN);
    press(A);
    assert(g.page == TALK && (g.p.choir & BELL_CHOSEN) == (unsigned)(home ? BELL_HOME : BELL_STAYS));
    pauseSteps(40);
    mark(home ? "sheGoesHome" : "sheStays");
    hangUp();
    resumeTrip();
    for (int hop = 0; hop < 3 && g.p.area != MARCH; hop++)
        through(goal(&g)->site);
    if (!returning) {
        static const Point up[] = {{36, 0}, {34, 10}, {26, 17}, {25, 26}, {25, 46}};
        static const Point back[] = {{25, 26}, {25, 20}, {9, 20}, {-2, 20}, {-6, 18}};
        for (int i = 0; i < COUNT(up); i++)
            go(up[i].x, up[i].z);
        look(25, 56, -.12f);
        mark(home ? "smallProudBell" : "sheSings");
        go(25, 50.6f);
        look(25, 56, -.12f);
        assert(nearest(&g) == MARCH_BELL);
        press(A);
        assert(g.page == TALK && strstr(g.msg, home ? "Twice" : "Thank you"));
        hangUp();
        for (int i = 0; i < COUNT(back); i++)
            go(back[i].x, back[i].z);
    }
    visitReader(JOSS, NULL);
    greetReader(JOSS, "spareCoat");
    assert(strstr(g.msg, "spare coat.") && !!strstr(g.msg, "way home?") == home);
    assert(!!strstr(g.msg, "bell stayed") == !home);
    assert(completed(&g.p, Q_KEEPER) && g.p.xp == xp + 90 && g.p.gold == gold);
    hangUp();
    wearReward(FERRY_COAT, "coatFront", "coatBack");
    if (g.page != PLAY)
        press(B);
    press(START);
    press(Y);
    press(LEFT);
    assert(g.page == RECAP && storyCard(&g.p, g.row).quest == Q_KEEPER &&
           storyCard(&g.p, g.row).plate == 26);
    mark("sleeperCut");
    press(LEFT);
    assert(storyCard(&g.p, g.row).plate == 25);
    mark("keeperCut");
    press(B);
    if (g.page != PLAY)
        press(B);
    assert(samePages(finishedStories(&g.p), joinPages(before, onePage(Q_KEEPER))));
    resumeTrip();
    assert(valid(&g.p) && g.p.outfit == FERRY_COAT);
    if (!returning) {
        int after = g.p.xp;
        assert(g.p.choir & TOLD_JOSS);
        greetReader(JOSS, "thursdayAgain");
        assert(strstr(g.msg, "Thursdays") && !!strstr(g.msg, "hums") == home);
        hangUp();
        assert(g.p.xp == after && g.p.gold == gold && completed(&g.p, Q_KEEPER));
    }
    puts(home ? "PASS three water doors, five bells, one wall of words and Osier's bell is home"
              : "PASS the River Warden after every other story, and the bell stays to sing");
}

// Every history of the choir, worked out again from the story and not the table.
static bool choirRules(unsigned k) {
    static const unsigned need[][2] = {
        {ENTERED_CHOIR, PAID_FARE},       {FIRST_LOCK, ENTERED_CHOIR},
        {SECOND_LOCK, FIRST_LOCK},        {THIRD_LOCK, SECOND_LOCK},
        {MET_WARDEN, THIRD_LOCK},         {RANG_WINDOWS, MET_WARDEN},
        {READ_WATERLIGHT, MET_WARDEN},    {SPARRED, MET_WARDEN},
        {HEARD_ORDER, RANG_WINDOWS},      {HEARD_ORDER, READ_WATERLIGHT},
        {HEARD_BREATHER, HEARD_ORDER},    {ASKED_MARCH, HEARD_BREATHER},
        {ASKED_OSIER, HEARD_BREATHER},    {BELL_HOME, ASKED_MARCH},
        {BELL_HOME, ASKED_OSIER},         {BELL_STAYS, ASKED_MARCH},
        {BELL_STAYS, ASKED_OSIER}};
    for (int i = 0; i < COUNT(need); i++)
        if ((k & need[i][0]) && !(k & need[i][1]))
            return false;
    if ((k & BELL_HOME) && (k & BELL_STAYS))
        return false;
    return !(k & TOLD_JOSS) || (k & BELL_CHOSEN);
}
static void histories(void) {
    int good = 0;
    for (unsigned k = 0; k <= CHOIR_BITS; k++) {
        Save p = ferried;
        p.choir = k;
        bool ok = choirRules(k);
        assert(validChoir(&p) == ok && valid(&p) == ok);
        if (!ok)
            continue;
        good++;
        const Chapter *c = choirChapter(&p);
        assert(strlen(c->story) < 240 && strlen(c->hint) < 170 && (c->task.site >= 0 || (k & TOLD_JOSS)));
        assert(completed(&p, Q_KEEPER) == !!(k & TOLD_JOSS));
        assert(strlen(storyCard(&p, recapCount(&p) - 1).memory) < 170);
        // The oars are never the next thing to do, and nothing is missing without them.
        Save quiet = p;
        quiet.choir &= ~SPARRED;
        assert(choirChapter(&quiet)->task.site == c->task.site && c->task.site != OAR_RACK &&
               completed(&quiet, Q_KEEPER) == completed(&p, Q_KEEPER));
        Save disk;
        assert(writeSave(2, &p) && load(2, &disk) == 1 && disk.choir == k && valid(&disk));
        // Set down past a raft that never came.
        p.area = CHOIR;
        p.x = 0;
        static const float bank[] = {-12, -4, 4, 10};
        for (int i = 0; i < COUNT(bank); i++) {
            p.z = bank[i];
            unsigned raft = i ? FIRST_LOCK << (i - 1) : ENTERED_CHOIR;
            assert(valid(&p) == !!(k & raft));
        }
        p.area = OWLHOLD;
        p.z = -6;
        p.march &= ~CARRIED_WORD;
        assert(valid(&p) == !k);
    }
    printf("PASS %d real histories of the choir, one next step each, nobody left over water\n", good);
}
static void panels(void) {
    static Game t;
    // A page closed halfway leaves nothing behind, and a missed answer costs nothing.
    for (int site = LOW_LOCK; site <= OAR_RACK; site++) {
        if (site == RIVER_WARDEN || site == PALACE_PIPE || site == BREATH_GRATE)
            continue;
        Save p = ferried;
        p.choir = site <= HIGH_LOCK ? (FIRST_LOCK << (site - LOW_LOCK)) - 1 : MET_WARDEN * 2 - 1;
        assert(valid(&p));
        resume(&t, p);
        unsigned facts = t.p.choir;
        assert(!choirVisit(&t, site) && t.page != PLAY && t.page != TALK);
        for (int i = 0; i < 400; i++) {
            static const unsigned keys[] = {A, LEFT, RIGHT, DOWN, Y, L, X, R};
            Cmd c = {.hit = site == OAR_RACK ? (i % 90 == 60 ? DOWN : 0) : keys[(i * 5 + i / 7) % 8]};
            if (t.page == WATER_DOORS)
                choirDoors(&t, c);
            else if (t.page == WINDOW_ROPES)
                choirRopes(&t, c);
            else if (t.page == WATER_LIGHT)
                choirLight(&t, c);
            else if (t.page == OAR_BOUT)
                oarBout(&t, c);
            else
                break;
            assert(t.p.hp == 100 && !t.p.xp && breathValid(t.page == WATER_DOORS ? t.lock.state : 0));
        }
        if (t.page == TALK) { // A lucky one. It must have been honest about it.
            assert(t.p.choir != facts && valid(&t.p));
            continue;
        }
        assert(t.p.choir == facts && !t.save);
        Cmd shut = {.hit = B};
        if (t.page == WINDOW_ROPES)
            t.ropes.wait = 0;
        if (t.page == WATER_LIGHT)
            t.light.wait = 0;
        t.page == WATER_DOORS    ? choirDoors(&t, shut)
        : t.page == WINDOW_ROPES ? choirRopes(&t, shut)
        : t.page == WATER_LIGHT  ? choirLight(&t, shut)
                                 : oarBout(&t, shut);
        assert(t.page == PLAY && t.p.choir == facts && !t.save);
    }
    // The bout, in all three modes, with every wrong side tried first.
    for (int mode = 0; mode < 3; mode++) {
        Save p = ferried;
        p.choir = MET_WARDEN * 2 - 1;
        resume(&t, p);
        t.opt.mode = mode;
        choirVisit(&t, OAR_RACK);
        assert(t.p.area == OWLHOLD || t.page == OAR_BOUT);
        t.p.area = CHOIR;
        assert(valid(&t.p) && !solid(CHOIR, t.p.x, t.p.z, .3f));
        for (int i = 0; i < 900 && !mode; i++)
            oarBout(&t, (Cmd){0});
        assert(mode || (!t.oars.land && !t.oars.turn && !t.oars.missed)); // It waits.
        for (int turn = 0; turn < OAR_TURNS; turn++) {
            static const unsigned keys[] = {LEFT, UP, RIGHT};
            int side = oarSide(turn) + 1;
            for (int k = 1; k < 4; k++) {
                assert(t.page == OAR_BOUT && t.oars.turn == turn && !(t.p.choir & SPARRED));
                oarBout(&t, (Cmd){.hit = keys[(side + k) % 3]});
                assert(t.oars.blocked == (k == 3));
                while (t.page == OAR_BOUT && t.oars.land)
                    oarBout(&t, (Cmd){0});
            }
        }
        assert(t.page == TALK && (t.p.choir & SPARRED) && t.save && t.p.hp == 100 && !t.p.xp && valid(&t.p));
        t.save = 0;
        t.page = PLAY;
        choirVisit(&t, OAR_RACK); // Again, just for fun. Nothing new is written.
        for (int i = 0; i < 2000 && t.page == OAR_BOUT; i++) {
            int side = oarSide(t.oars.turn);
            oarBout(&t, (Cmd){.hit = t.oars.land ? 0 : side < 0 ? LEFT : side ? RIGHT : UP});
        }
        assert(t.page == TALK && !t.save);
    }
    puts("PASS five pages closed halfway, seven swings in three modes, nobody hurt");
}
static void consequences(void) {
    static Game t;
    for (int home = 0; home < 2; home++) {
        Save p = ferried;
        p.choir = (ASKED_OSIER * 2 - 1);
        resume(&t, p);
        t.p.area = CHOIR;
        t.p.x = 0;
        t.p.z = 10.4f;
        assert(!choirVisit(&t, RIVER_WARDEN) && t.page == BELL_CHOICE && !(t.p.choir & BELL_CHOSEN));
        if (!home)
            bellChoice(&t, (Cmd){.hit = DOWN});
        bellChoice(&t, (Cmd){.hit = A});
        assert(t.page == TALK && t.save && valid(&t.p));
        assert(!!(t.p.choir & BELL_HOME) == home && !!(t.p.choir & BELL_STAYS) == !home);
        // The question isn't asked twice.
        assert(choirVisit(&t, RIVER_WARDEN) && t.page != BELL_CHOICE);
        assert(!completed(&t.p, Q_KEEPER) && !canWear(&t.p, FERRY_COAT));
        int xp = t.p.xp;
        assert(ferryWord(&t) && completed(&t.p, Q_KEEPER) && canWear(&t.p, FERRY_COAT) && t.p.xp == xp + 90);
        resume(&t, t.p);
        const char *next = ferryWord(&t);
        assert(next && t.p.xp == xp + 90 && valid(&t.p) && strlen(next) < sizeof t.msg);
        assert(strstr(next, "Thursdays") && !!strstr(next, "hums") == home);
        assert(!!strstr(next, "hands") == !home && t.p.choir & TOLD_JOSS);
    }
    puts("PASS two endings, both final, both worth the same");
}
void choirChecks(void) {
    histories();
    panels();
    consequences();
}

// A finished 0.77 traveler pays the fare, sets one raft and stops for the night.
void choirOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    Save old = g.p;
    assert(!old.choir && hasPage(availableLeads(&old), Q_KEEPER) && journalRow(&old, Q_KEEPER) < 0 &&
           samePages(finishedStories(&old), firstPages(Q_KEEPER)));
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.index.leads && g.index.count == 1 + sidesOpen(&g.p) + caseNotice() && g.index.ids[0] == Q_KEEPER);
    press(X);
    if (g.page == BOOK)
        press(B);
    if (!outside(g.p.area)) {
        go(0, -3);
        use(LEAVE);
    }
    visitReader(JOSS, NULL);
    greetReader(JOSS, NULL);
    hangUp();
    toArea(CHOIR);
    setLock(0, NULL, NULL, NULL);
    resumeTrip();
    resumeTrip();
    assert(g.p.choir == (PAID_FARE | ENTERED_CHOIR | FIRST_LOCK) && g.p.gold == old.gold &&
           g.p.xp == old.xp && samePages(finishedStories(&g.p), finishedStories(&old)) &&
           g.p.march == old.march && g.p.tracks == old.tracks && g.p.outfit == old.outfit);
    puts("PASS a finished 0.77 traveler takes the ferry and keeps every earlier record");
}
