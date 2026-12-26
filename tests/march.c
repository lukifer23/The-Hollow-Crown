#include "conversations.h"
#include "memories.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// Pull ropes with the buttons a player has, reading the board's own hint.
static void haulAll(const char *start, const char *done, const char *told) {
    int n = g.tide.board;
    assert(g.page == TIDE_ROPES && !(g.p.march & (ROW_SET << n)));
    pauseSteps(20);
    if (start)
        mark(start);
    while (g.page == TIDE_ROPES) {
        int rope, way, left = tideTip(tides + n, g.tide.state, &rope, &way);
        assert(left > 0 && left < 24);
        while (g.tide.rope != rope)
            press(RIGHT);
        if (left == 1 && done) {
            pauseSteps(40);
            mark(done);
        }
        press(way > 0 ? UP : DOWN);
        pauseSteps(24);
    }
    assert(g.page == TALK && g.dialog == ROW_ROPES + n && (g.p.march & (ROW_SET << n)));
    pauseSteps(30);
    if (told)
        mark(told);
    press(A);
    assert(g.page == PLAY);
}
static void lookAt(int id, unsigned fact, const char *word, const char *frame) {
    look(sites[id].x, sites[id].z, .1f);
    assert(nearest(&g) == id);
    press(A);
    assert(g.page == TALK && g.dialog == id && strstr(g.msg, word) && (g.p.march & fact) == fact);
    pauseSteps(40);
    if (frame)
        mark(frame);
    press(A);
    assert(g.page == PLAY);
}
static void hangUp(void) {
    press(B);
    if (g.page == TALK)
        press(B);
    assert(g.page == PLAY);
}
static void along(const Point *p, int n) {
    for (int i = 0; i < n; i++)
        go(p[i].x, p[i].z);
}
static void reply(int word) {
    for (int i = 0; i < blinkCount(word); i++) {
        press(word >> i & 1 ? X : A);
        pauseSteps(10);
    }
}
// Dot's round. The player only ever follows her.
static void dotsRound(void) {
    int xp = g.p.xp, hp = g.p.hp;
    assert(wardenNight(&g.p) && !(g.p.march & WALKED_ROUND));
    visitReader(DOT, NULL);
    greetReader(DOT, "dotsRounds");
    assert(strstr(g.msg, "rounds") && g.nightWalk.active);
    hangUp();
    seek(HOLD_OUT, NULL);
    use(HOLD_OUT);
    assert(g.p.area == BELLBOUGH && g.nightWalk.active);
    int leg = 0;
    for (int i = 0; i < 3000 && !roundDone(&g); i++) {
        // Turn and walk together, the way a player follows somebody.
        Point dot = g.nightWalk.at;
        float x = dot.x - g.p.x, z = dot.z - g.p.z;
        float turn = remainderf(atan2f(x, z) - g.p.yaw, 2 * PI);
        cmd((Cmd){.turn = clamp(turn * 3, -.67f, .67f), .z = dist(x, z) > 2.6f && fabsf(turn) < .6f});
        if (g.nightWalk.leg != leg) {
            leg = g.nightWalk.leg;
            if (leg == 1) {
                pauseSteps(50);
                mark("lampOne");
            }
        }
    }
    assert(roundDone(&g));
    Point dot = g.nightWalk.at;
    for (int i = 0; i < 600 && dist(dot.x - g.p.x, dot.z - g.p.z) > 1.6f; i++) {
        look(dot.x, dot.z, .06f);
        cmd((Cmd){.z = 1});
    }
    look(dot.x, dot.z, .06f);
    assert(nearest(&g) == DOT);
    press(A);
    assert(g.page == TALK && (g.p.march & WALKED_ROUND) && g.p.xp == xp + 24 && g.p.hp >= hp);
    pauseSteps(30);
    mark("goodMoth");
    hangUp();
}
void marchWalk(bool returning) {
    int xp;
    // The new page waits in the index with everything else that has been left lying about.
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_WATERBELL; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_WATERBELL);
    mark("cupHandle");
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == Q_WATERBELL && !(g.p.march & ENTERED_MARCH));
    for (int hop = 0; hop < 9 && g.p.area != MARCH; hop++) {
        int site = goal(&g)->site;
        assert(gateAt(site) || site == HOLD_DOOR || site == MARCH_DOOR);
        seek(site, NULL);
        if (site == MARCH_DOOR)
            mark("eastDoors");
        use(site);
    }
    assert(g.p.area == MARCH && g.p.march & ENTERED_MARCH && valid(&g.p));
    xp = g.p.xp;
    pauseSteps(30);
    look(0, 16, .04f);
    mark("marchFirst");
    // Boats too low to step on. Walk at the water and stay dry.
    go(-34, 16);
    go(-26, 16);
    look(0, 16, .1f);
    mark("boatsLow");
    for (int i = 0; i < 90; i++)
        cmd((Cmd){.z = 1});
    assert(g.p.x < -23.5f && g.p.hp > 0);
    seek(ROW_ROPES, NULL);
    press(A);
    if (!returning) {
        // A rope that has gone as far as it can says so, and undo is one button.
        int state = g.tide.state;
        for (int i = 0; i < 6 && g.tide.stuck < 0; i++)
            press(UP);
        assert(g.tide.stuck >= 0);
        mark("tooHigh");
        press(X);
        assert(g.tide.state == state && !g.tide.pulls);
        press(Y);
        assert(g.tide.help);
        pauseSteps(8);
        mark("ropeStar");
        press(B);
        assert(g.page == PLAY && !(g.p.march & ROW_SET));
        resumeTrip();
        seek(ROW_ROPES, NULL);
        press(A);
    }
    haulAll("rowBoard", "rowLast", "rowStair");
    go(-26, 16);
    look(0, 16, .06f);
    mark("boatStair");
    go(-12, 16);
    assert(surface(MARCH, g.p.x, g.p.z) > 1.4f);
    go(-8.6f, 18.8f);
    lookAt(POLLARD, MET_POLLARD, "washing", "pollard");
    if (!returning) {
        go(-6, 18);
        go(-1.6f, 21.4f);
        lookAt(MARKET_ROPES, 0, "tied down", NULL);
        go(-6, 18);
    }
    seek(SIGNAL_LAMP, NULL);
    press(A);
    assert(g.page == BLUE_SIGNAL);
    for (int i = 0; i < BLINK_ROUNDS; i++) {
        const BlinkWord *w = blinkWords + blinkRounds[i];
        assert(g.page == BLUE_SIGNAL && g.blue.round == i);
        pauseSteps(blinkTicks(w->asked) + 40);
        if (!i)
            mark("blinkSlate");
        if (!i && !returning) {
            for (int k = 0; k < 2; k++) {
                reply(blinkWords[1].reply);
                assert(g.blue.wrong && g.blue.wait && g.blue.round == 0);
                pauseSteps(12);
                if (!k)
                    mark("notThatOne");
                while (g.blue.wait)
                    cmd((Cmd){0});
            }
            press(X);
            press(DOWN);
            assert(g.blue.sent == 1);
            press(Y);
            pauseSteps(60);
            mark("slateStar");
        }
        reply(w->reply);
        assert(!g.blue.wrong && g.blue.wait);
        pauseSteps(10);
        if (i == 1)
            mark("understood");
        while (g.page == BLUE_SIGNAL && g.blue.wait)
            cmd((Cmd){0});
    }
    assert(g.page == TALK && (g.p.march & ANSWERED_BLUE));
    pauseSteps(30);
    mark("comeAndHaveSome");
    press(A);
    resumeTrip();
    if (!returning) {
        static const Point north[] = {{-6, 24}, {-9, 34}, {-16, 43}, {-16, 50}, {-16, 52}};
        static const Point back[] = {{-16, 43}, {-9, 34}, {-6, 24}, {-6, 12}};
        static const Point south[] = {{-2, 0}, {-8, -9}, {-8, -15}, {-8, -17.2f}};
        static const Point home[] = {{-8, -9}, {-2, 0}, {-6, 12}, {-6, 17}};
        along(north, 5);
        lookAt(CUP_HOOKS, SEEN_HOOKS, "Nineteen", "nineteenCups");
        along(back, 4);
        along(south, 4);
        lookAt(OLD_YOKES, SEEN_YOKES, "Eight ox yokes", "quietYokes");
        along(home, 4);
    }
    seek(MARKET_ROPES, NULL);
    press(A);
    haulAll("marketBoard", NULL, "fourDecks");
    seek(SEDGE, NULL);
    greetReader(SEDGE, "sedge");
    assert(g.p.march & MET_SEDGE);
    askReader("light in a cup", "oneLightOn");
    hangUp();
    if (!returning) {
        static const Point out[] = {{26, 17}, {34, 10}, {36, 0}, {30, -8}, {28.6f, -9.8f}};
        static const Point in[] = {{30, -8}, {36, 0}, {34, 10}, {26, 17}, {25, 20}};
        along(out, 5);
        lookAt(RED_STEPS, SEEN_STEPS, "Eleven red steps", "elevenRed");
        along(in, 5);
    }
    seek(STREET_ROPES, NULL);
    press(A);
    haulAll("streetBoard", NULL, "fiveBoats");
    go(25, 26);
    look(25, 60, -.02f);
    mark("upTheStreet");
    seek(MARCH_BELL, NULL);
    look(25, 56, -.12f);
    mark("greatBell");
    press(A);
    assert(g.page == TALK && (g.p.march & FOUND_BELL));
    pauseSteps(40);
    mark("touchBell");
    press(A);
    seek(BELL_RUNNERS, NULL);
    lookAt(BELL_RUNNERS, READ_RUNNERS, "oak runners", "oakRunners");
    seek(BELL_HEART, NULL);
    lookAt(BELL_HEART, READ_HEART, "Osier made me", "osierMadeMe");
    resumeTrip();
    seek(SEDGE, NULL);
    greetReader(SEDGE, "yardHigh");
    assert((g.p.march & NAMED_BELL) && !completed(&g.p, Q_WATERBELL) && g.p.xp == xp);
    askReader("on purpose", "tuckedIn");
    hangUp();
    for (int hop = 0; hop < 4 && goal(&g)->site != TANSY; hop++) {
        int site = goal(&g)->site;
        assert(site == MARCH_OUT || site == HOLD_OUT);
        seek(site, NULL);
        use(site);
        if (g.p.area == OWLHOLD && wardenNight(&g.p) && !(g.p.march & WALKED_ROUND)) {
            dotsRound();
            xp += 24;
        }
    }
    seek(TANSY, NULL);
    greetReader(TANSY, "thirdCup");
    assert(completed(&g.p, Q_WATERBELL) && g.p.xp == xp + 72);
    hangUp();
    press(START);
    press(Y);
    press(LEFT);
    assert(g.page == RECAP && storyCard(&g.p, g.row).quest == Q_WATERBELL &&
           storyCard(&g.p, g.row).plate == 23);
    mark("bellCut");
    press(B);
    if (g.page != PLAY)
        press(B);
    assert(g.page == PLAY);
    resumeTrip();
    if (!returning && !(g.p.march & WALKED_ROUND)) {
        // Wait for dark under the lamps, then keep the promise to Dot.
        go(3, 16);
        look(20, 16, .1f);
        assert(!cupLight(&g.p));
        while (!wardenNight(&g.p))
            cmd((Cmd){0});
        while (!cupLight(&g.p))
            cmd((Cmd){0});
        mark("cupGlow");
        dotsRound();
        xp += 24;
        resumeTrip();
    }
    assert(valid(&g.p) && completed(&g.p, Q_WATERBELL) && g.p.xp == xp + 72);
    puts(returning ? "PASS The Drowned March after every other story, three stairs and Osier's bell"
                   : "PASS The Drowned March on a first journey, every sight, three stairs, a signal "
                     "and Osier's bell");
}

// A finished 0.75 traveler lifts the bar, sets one stair and stops for the night.
void marchOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    Save old = g.p;
    assert(!old.march && !old.marchSites && hasPage(availableLeads(&old), Q_WATERBELL) &&
           journalRow(&old, Q_WATERBELL) < 0);
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.index.leads && g.index.count == 2 + sidesOpen(&g.p) + caseNotice() && g.index.ids[0] == Q_WATERBELL);
    press(X);
    if (g.page == BOOK)
        press(B);
    if (!outside(g.p.area)) {
        go(0, -3);
        use(LEAVE);
    }
    for (int hop = 0; hop < 9 && g.p.area != MARCH; hop++) {
        int site = goal(&g)->site;
        seek(site, NULL);
        use(site);
    }
    seek(ROW_ROPES, NULL);
    press(A);
    haulAll(NULL, NULL, NULL);
    resumeTrip();
    resumeTrip();
    assert(g.p.area == MARCH && g.p.march == (ENTERED_MARCH | ROW_SET) && g.p.gold == old.gold &&
           g.p.xp == old.xp && samePages(finishedStories(&g.p), finishedStories(&old)) &&
           g.p.hold == old.hold && g.p.knock == old.knock);
    puts("PASS a finished 0.75 traveler sets the mooring row and keeps every earlier record");
}

// An independent statement of what can follow what.
static bool marchRules(unsigned k) {
    static const unsigned need[][2] = {
        {ROW_SET, ENTERED_MARCH},       {MET_POLLARD, ROW_SET},
        {ANSWERED_BLUE, ROW_SET},       {SEEN_HOOKS, ROW_SET},
        {SEEN_YOKES, ROW_SET},          {MARKET_SET, ANSWERED_BLUE},
        {MET_SEDGE, MARKET_SET},        {SEEN_STEPS, MARKET_SET},
        {STREET_SET, MET_SEDGE},        {FOUND_BELL, STREET_SET},
        {READ_RUNNERS, FOUND_BELL},     {READ_HEART, FOUND_BELL},
        {NAMED_BELL, READ_RUNNERS},     {NAMED_BELL, READ_HEART},
        {CARRIED_WORD, NAMED_BELL}};
    for (int i = 0; i < COUNT(need); i++)
        if ((k & need[i][0]) && !(k & need[i][1]))
            return false;
    return true;
}
static void marchStates(void) {
    int good = 0;
    for (unsigned k = 0; k <= MARCH_BITS; k++) {
        Save p = {.hp = 100, .area = OWLHOLD, .z = -6, .knock = ENTERED_BOUGH, .hold = HOLD_BITS};
        p.march = k;
        bool ok = marchRules(k) && (!(k & ~WALKED_ROUND) || (k & ENTERED_MARCH));
        assert(validMarch(&p) == ok && valid(&p) == ok);
        if (!ok)
            continue;
        good++;
        // Whatever has been done so far, there is one clear next thing.
        const Chapter *c = marchChapter(&p);
        const Task *next = marchTask(&p, Q_WATERBELL);
        assert(strlen(c->story) < 240 && strlen(c->hint) < 170 && next->site >= 0);
        assert(sites[next->site].area == OWLHOLD && strlen(storyCard(&p, recapCount(&p) - 1).memory) < 170);
        assert(completed(&p, Q_WATERBELL) == !!(k & CARRIED_WORD));
        p.area = MARCH;
        p.x = -46;
        p.z = 16;
        assert(valid(&p) == !!(k & ENTERED_MARCH));
        if (k & ENTERED_MARCH)
            assert(sites[marchTask(&p, Q_WATERBELL)->site].area == MARCH);
        p.hold &= ~OWL_BADGE;
        assert(!k || !valid(&p));
    }
    // Set down on a quay whose boats haven't been set, or in the water.
    static const struct {
        float x, z;
        unsigned need;
    } spots[] = {{-46, 16, 1}, {-19, 16, 2}, {-6, 18, 2}, {-16, 52, 2}, {9, 20, 1 + 2 + 16 + 4},
                 {25, 20, 1 + 2 + 16 + 4}, {25, 36, 63}, {25, 50, 63}};
    for (int i = 0; i < COUNT(spots); i++)
        for (int k = 0; k < 4; k++) {
            static const unsigned known[] = {1, 1 | 2, 1 | 2 | 16 | 4, 63};
            Save p = {.hp = 100, .area = MARCH, .knock = ENTERED_BOUGH, .hold = HOLD_BITS};
            p.march = known[k];
            p.x = spots[i].x;
            p.z = spots[i].z;
            assert(valid(&p) == ((known[k] & spots[i].need) == spots[i].need));
        }
    printf("PASS %d real histories of the March, one next step each, nobody left over water\n", good);
}
static void signalChecks(void) {
    static Game t;
    // Every other row on the slate is a gentle no. Only one is the answer.
    for (int round = 0; round < BLINK_ROUNDS; round++)
        for (int word = 0; word < BLINK_WORDS; word++) {
            resume(&t, (Save){.hp = 100, .area = OWLHOLD, .z = -6, .knock = ENTERED_BOUGH, .hold = HOLD_BITS, .march = ENTERED_MARCH | ROW_SET});
            t.page = BLUE_SIGNAL;
            t.blue = (SignalPanel){.sent = 1, .round = round};
            for (int i = 0; i < blinkCount(blinkWords[word].reply) && !t.blue.wait; i++)
                signalInput(&t, (Cmd){.hit = blinkWords[word].reply >> i & 1 ? X : A});
            if (blinkCount(blinkWords[word].reply) < blinkCount(blinkWords[blinkRounds[round]].reply)) {
                assert(!t.blue.wait && !t.blue.wrong); // Not finished. It keeps waiting.
                continue;
            }
            assert(t.blue.wait && t.blue.wrong == (word != blinkRounds[round]));
            while (t.page == BLUE_SIGNAL && t.blue.wait)
                signalInput(&t, (Cmd){0});
            bool last = round == BLINK_ROUNDS - 1 && word == blinkRounds[round];
            assert(!!(t.p.march & ANSWERED_BLUE) == last && (t.page == TALK) == last);
            if (!last)
                assert(t.blue.round == round + (word == blinkRounds[round]) && t.blue.sent == 1);
        }
    for (int i = 0; i < BLINK_WORDS; i++)
        for (int k = 0; k < i; k++)
            assert(blinkWords[i].asked != blinkWords[k].asked && blinkWords[i].reply != blinkWords[k].reply);
    puts("PASS five signals, fifteen answers, two dozen quiet refusals and no penalty");
}
static void nightChecks(void) {
    static Game t;
    // Two weeks of pups, counting from the first lamp and not from the wall clock.
    int last = 0, seen = 0;
    for (int day = 0; day < 16; day++) {
        Save p = {.hold = HOLD_BITS, .sunrises = 4 + day, .pupDay = 5};
        int stage = pupStage(&p);
        assert(stage >= last && stage - last <= 1 && pupSize(stage) < .75f);
        seen |= 1 << stage;
        last = stage;
    }
    assert(seen == (1 << PUP_STAGES) - 1 && !pupStage(&(Save){0}));
    assert(!pupStage(&(Save){.sunrises = 40}) && pupStage(&(Save){.sunrises = 40, .pupDay = 1}) == 4);
    // The cup needs the promise kept, the open air and the dark.
    for (int k = 0; k < 8; k++) {
        Save p = {.march = k & 1 ? CARRIED_WORD : 0, .area = k & 2 ? FIELD : OWLHOLD,
                  .clock = k & 4 ? 38000 : 9000};
        assert(cupLight(&p) == (k == 7));
    }
    // By day there is no round. At night one starts, and walking off ends it quietly.
    Save p = {.hp = 100, .area = OWLHOLD, .z = -4, .knock = ENTERED_BOUGH, .hold = HOLD_BITS, .clock = 9000};
    resume(&t, p);
    assert(!startRound(&t));
    t.p.clock = 38000;
    assert(startRound(&t) && !startRound(&t));
    t.p.area = BELLBOUGH;
    t.p.x = 47;
    t.p.z = 14.8f;
    t.page = PLAY;
    int stops = 0, waited = 0;
    Point was = t.nightWalk.at;
    for (int i = 0; i < 9000 && !roundDone(&t); i++) {
        // Stand still for a while halfway. She waits.
        if (i < 1200 || i > 2400) {
            t.p.x = t.nightWalk.at.x + 1.4f;
            t.p.z = t.nightWalk.at.z + .4f;
        } else if (i == 1200)
            t.p.x += 14;
        int leg = t.nightWalk.leg;
        roundTick(&t);
        stops += t.nightWalk.leg != leg;
        assert(dist(t.nightWalk.at.x - was.x, t.nightWalk.at.z - was.z) < .035f);
        assert(!solid(BELLBOUGH, t.nightWalk.at.x, t.nightWalk.at.z, .3f));
        waited += t.nightWalk.at.x == was.x && t.nightWalk.at.z == was.z;
        was = t.nightWalk.at;
        assert(!(t.p.march & WALKED_ROUND));
    }
    assert(roundDone(&t) && stops == ROUND_STOPS && waited > 1000);
    assert(askOnRound(&t) && t.p.xp == 24 && t.save && t.nightWalk.active && valid(&t.p));
    // She waits to say goodnight, and only once does it count.
    for (int i = 0; i < 300; i++)
        roundTick(&t);
    assert(t.nightWalk.active && !roundDone(&t) && askOnRound(&t) && t.p.xp == 24);
    t.p.x -= 12;
    roundTick(&t);
    assert(!t.nightWalk.active && startRound(&t));
    t.nightWalk.leg = ROUND_STOPS;
    assert(askOnRound(&t) && t.p.xp == 24);
    startRound(&t);
    t.nightWalk.leg = 1;
    t.p.area = FIELD;
    roundTick(&t);
    assert(!t.nightWalk.active);
    puts("PASS five ages of four pups, a cup for the dark, and Dot's round at Dot's pace");
}

// Try every state a player can reach on every board, not only the way through.
static void tideChecks(void) {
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
void marchChecks(void) {
    tideChecks();
    marchStates();
    signalChecks();
    nightChecks();
}
