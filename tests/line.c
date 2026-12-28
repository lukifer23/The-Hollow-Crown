#include "pilot.h"
#include "conversations.h"
#include "memories.h"

static void openStation(int mark) {
    assert(g.page == PLAY && nearbyPlace(&g) == mark);
    if (goal(&g)->site == LINE_TARGET && mark == lineLead(&g.p)) {
        TripNote note;
        nextFootstep(&g, &note);
        assert(strstr(note.body, "Press A") && strstr(note.body, "press Y"));
    }
    press(A);
    assert(g.page == WAYSIDE && g.inspected == mark);
    press(Y);
    assert(g.page == CABLE && valid(&g.p));
}
static void ringPipe(int symbol, const char *name) {
    assert(reedGlass[g.line.reed] == symbol);
    press(A);
    assert(g.p.line & (GLASS_RAIN << symbol));
    pauseSteps(20);
    mark(name);
    pauseSteps(33);
}
static void westBrake(bool large) {
    mark("counter");
    press(A);
    assert(g.line.tested < 0 && !(g.p.line & WIRE_BRAKE));
    press(Y);
    pauseSteps(36);
    mark("twoStones");
    press(Y);
    if (!large) {
        press(RIGHT);
        press(RIGHT);
    }
    press(DOWN);
    press(RIGHT);
    if (large)
        press(RIGHT);
    assert(wirePull(&g.line) == 7);
    pauseSteps(42);
    mark("balanced");
    press(A);
    assert(g.p.line & WIRE_BRAKE);
    pauseSteps(52);
    mark("setBrake");
}
static void travelWire(void) {
    float high = 0;
    for (int i = 0; i < 1200 && g.line.active; i++) {
        assert(g.page == PLAY && g.gait.over && !g.gait.gliding && g.y >= 0 && g.y < 64);
        assert(g.view.y > surface(FIELD, g.view.x, g.view.z));
        high = fmaxf(high, g.y);
        cmd((Cmd){0});
    }
    assert(!g.line.active && !g.gait.over && g.y == 0 && high > 45);
}
void cableWalk(bool returning) {
    if (!returning) {
        init(&g);
        pauseSteps(25);
        press(A);
        press(RIGHT);
        press(A);
        assert(!g.p.flags && !readCount(&g.p));
    } else {
        go(10, -23);
        go(0, -27);
    }
    int xp = g.p.xp;
    assert(!g.p.line && !seenPlace(&g.p, HIGH_WINCH));
    walkToWire();
    look(-75, -339, -.18f);
    openStation(HIGH_WINCH);
    assert(journalRow(&g.p, Q_CABLE) >= 0);
    westBrake(returning);
    press(B);
    if (g.p.tracked != Q_CABLE) {
        press(A);
        press(X);
    }
    assert(g.p.tracked == Q_CABLE && goal(&g)->site == LINE_TARGET);
    press(SELECT);
    mark("cradlePage");
    press(B);
    seek(LINE_TARGET, "pipePath");
    openStation(HUSH_CAVE);
    press(A);
    assert(!(g.p.line & GLASS_WORDS));
    press(RIGHT);
    ringPipe(0, "rainPipe");
    press(B);
    resumeTrip();
    assert((g.p.line & GLASS_WORDS) == GLASS_RAIN);
    openStation(HUSH_CAVE);
    press(LEFT);
    press(LEFT);
    press(LEFT);
    ringPipe(2, "homePipe");
    press(LEFT);
    ringPipe(1, "starPipe");
    assert((g.p.line & GLASS_WORDS) == GLASS_WORDS);
    press(Y);
    mark("pipeKey");
    pauseSteps(90);
    press(B);
    assert(lineLead(&g.p) == LAMP_HOUSE);
    seek(LINE_TARGET, "signalWalk");
    openStation(LAMP_HOUSE);
    press(A);
    assert(g.line.tested > 0 && !wireReady(&g.p));
    mark("noReply");
    press(Y);
    mark("wickKey");
    pauseSteps(79);
    press(Y);
    press(UP);
    press(RIGHT);
    press(DOWN);
    press(RIGHT);
    mark("address");
    pauseSteps(46);
    press(A);
    assert(wireReady(&g.p));
    pauseSteps(66);
    mark("answered");
    press(A);
    assert(g.line.active && g.gait.over);
    pauseSteps(152);
    int tick = g.line.tick;
    for (int i = 0; i < 36; i++)
        cmd((Cmd){.held = A, .turn = .35f, .tilt = .22f});
    assert(g.line.tick == tick && g.line.braking);
    markHeld("hanging", (Cmd){.held = A});
    press(B);
    pauseSteps(193);
    assert(!g.line.active && g.p.x > 68 && !(g.p.line & WIRE_LETTER));
    openStation(LAMP_HOUSE);
    press(A);
    pauseSteps(458);
    mark("copperAir");
    assert(g.y > 34 && validCable(&g.p));
    resumeTrip();
    assert(g.p.x > 68 && !g.line.active && !(g.p.line & WIRE_LETTER) && wireReady(&g.p));
    openStation(LAMP_HOUSE);
    press(A);
    pauseSteps(112);
    mark("rollers");
    for (int i = 0; i < 45; i++)
        cmd((Cmd){.turn = -.32f, .tilt = .185f});
    pauseSteps(195);
    mark("hollowBelow");
    travelWire();
    assert(g.page == CABLE && g.line.letter && g.p.x < -68 && g.p.line == WIRE_ALL &&
           g.p.xp == xp + 37);
    mark("inside");
    pauseSteps(170);
    press(A);
    press(B);
    resumeTrip();
    assert(g.p.line == WIRE_ALL && g.p.xp == xp + 37);
    openStation(HIGH_WINCH);
    press(Y);
    assert(g.line.letter);
    press(B);
    press(A);
    travelWire();
    assert(g.p.x > 68 && g.p.xp == xp + 37);
    openStation(LAMP_HOUSE);
    press(A);
    if (returning) {
        pauseSteps(430);
        for (int i = 0; i < 36; i++)
            cmd((Cmd){.held = Y, .z = 1});
        assert(!g.line.active && g.gait.gliding && g.y > 24);
        markHeld("launchWire", (Cmd){.held = Y, .z = 1});
        for (int i = 0; i < 3500 && g.y > 0; i++)
            cmd((Cmd){.held = Y, .z = 1});
        assert(!g.y && !g.gait.over && valid(&g.p));
        mark("landingWire");
        press(SELECT);
        press(SHOT);
        assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TERN &&
               strstr(loosePage(&g.p), "feather"));
        mark("allTwentyThree");
        press(B);
        press(X);
        assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "feather"));
        mark("featherTip");
        press(B);
    } else
        travelWire();
    assert(g.page == PLAY && !g.line.active && g.p.xp == xp + 37 && g.p.line == WIRE_ALL);
    resumeTrip();
}
// In addition to the connected controller journeys, exercise every order
// of arrival and every possible glass code on isolated mechanism fixtures.
static void workAt(Game *t, int site) {
    const Waymark *m = waymarks + site;
    t->p.x = m->x;
    t->p.z = m->z + m->d + 1.6f;
    assert(nearbyPlace(t) == site);
    readPlace(t, site);
    step(t, (Cmd){.hit = Y});
    assert(t->page == CABLE && valid(&t->p));
    if (site == HUSH_CAVE) {
        for (int i = 0; i < REEDS; i++) {
            step(t, (Cmd){.hit = A});
            step(t, (Cmd){.hit = LEFT});
        }
    } else if (site == HIGH_WINCH && !(t->p.line & WIRE_BRAKE)) {
        step(t, (Cmd){.hit = DOWN});
        step(t, (Cmd){.hit = RIGHT});
        step(t, (Cmd){.hit = RIGHT});
        step(t, (Cmd){.hit = A});
    } else if (site == LAMP_HOUSE && !(t->p.line & WIRE_LIGHT)) {
        bool known = (t->p.line & GLASS_WORDS) == GLASS_WORDS;
        for (int i = 0; i < 27; i++) {
            Game trial = *t;
            trial.line.glass[0] = i / 9;
            trial.line.glass[1] = i / 3 % 3;
            trial.line.glass[2] = i % 3;
            step(&trial, (Cmd){.hit = A});
            assert(!!(trial.p.line & WIRE_LIGHT) == (known && i == 5));
        }
        step(t, (Cmd){.hit = UP});
        step(t, (Cmd){.hit = RIGHT});
        step(t, (Cmd){.hit = DOWN});
        step(t, (Cmd){.hit = A});
        assert(!!(t->p.line & WIRE_LIGHT) == known);
    }
    assert(t->page == CABLE && valid(&t->p));
    step(t, (Cmd){.hit = B | A});
    assert(t->page == PLAY && !t->line.active);
}
static bool askWire(Game *t, int site, const char *phrase) {
    askAround(t, site);
    for (int j = 0; j < questionCount(t); j++) {
        if (strstr(questionAt(t, j).question, phrase)) {
            t->stories.topic = j;
            converse(t, A);
            assert(t->stories.mode == ANSWERING && *t->msg && valid(&t->p));
            return true;
        }
    }
    return false;
}
static void orders(void) {
    const int stops[] = {HUSH_CAVE, HIGH_WINCH, LAMP_HOUSE};
    for (int a = 0; a < 3; a++)
        for (int b = 0; b < 3; b++) {
            if (a == b)
                continue;
            Game t = {.p = {.hp = 100, .area = FIELD, .z = -27}};
            workAt(&t, stops[a]);
            workAt(&t, stops[b]);
            workAt(&t, stops[3 - a - b]);
            if (!(t.p.line & WIRE_LIGHT))
                workAt(&t, LAMP_HOUSE);
            assert(wireReady(&t.p) && !completed(&t.p, Q_CABLE));
            assert(!askWire(&t, TRADER, "heavy load"));
            readPlace(&t, t.inspected);
            step(&t, (Cmd){.hit = Y});
            step(&t, (Cmd){.hit = A});
            assert(t.line.active);
            for (int i = 0; i < 1200 && t.line.active; i++) {
                int tick = t.line.tick;
                step(&t, (Cmd){.turn = 1, .hit = SELECT | X | SHOT | Y, .held = Y | X});
                assert(!t.attack && !t.gait.gliding && tick != t.line.tick);
                Save s = safeProfile(&t);
                assert(valid(&s) && !solid(FIELD, s.x, s.z, .32f));
            }
            assert(t.line.letter && t.p.xp == 37);
            assert(askWire(&t, TRADER, "heavy load") && strstr(t.msg, "sister"));
            assert(!askWire(&t, SMITH, "child hid"));
            assert(!askWire(&t, PIP, "green dust"));
            readPlace(&t, BELL_RUNNER);
            assert(askWire(&t, PIP, "green dust"));
            assert(!askWire(&t, SMITH, "child hid"));
            assert(askWire(&t, SMITH, "bell rode"));
            assert(askWire(&t, SMITH, "child hid") && strstr(t.msg, "teeth"));
            assert(!askWire(&t, BESS, "go back"));
            assert(askWire(&t, BESS, "letter") && metWriter(&t.p));
            assert(!askWire(&t, BESS, "Dad") && !askWire(&t, KIT, "bell from"));
            assert(askWire(&t, SMITH, "child made it") && strstr(t.msg, "No names"));
            assert(!askWire(&t, SMITH, "child hid"));
            assert(askWire(&t, BESS, "go back") && rescuedBirds(&t.p));
            assert(askWire(&t, KIT, "bell from") && !knowsTheShoes(&t.p));
            assert(askWire(&t, BESS, "Dad") && knowsTheShoes(&t.p));
            t.p.line &= ~WIRE_LETTER;
            assert(!valid(&t.p));
        }
    puts("PASS all six station orders, 27 pane settings, dock protection, Vico, Pip and Talla");
}
void cableChecks(void) {
    orders();
    for (int end = 0; end < 2; end++) {
        Point at = wirePoint(end ? .96f : .04f);
        assert(!solid(FIELD, at.x, at.z, .49f));
    }
    for (int i = 0; i <= 2000; i++) {
        float t = .04f + i * (.92f / 2000);
        Point at = wirePoint(t);
        assert(wireHeight(t) - surface(FIELD, at.x, at.z) > 4.3f);
    }
    puts("PASS unobstructed post landings and 2001 cable clearance samples");
}
