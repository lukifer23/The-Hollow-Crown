#include "dragonroads.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The recorders use ordinary controller commands. The shorter boundary
// tests below use copies so that no failed defense can affect a traveler.
static Game t;
static void sendOne(Game *v, Cmd c) {
    if (v == &g)
        cmd(c);
    else
        nightInput(v, c);
}
static void tapOnce(Game *v, int button) {
    sendOne(v, (Cmd){.hit = button, .held = button});
    sendOne(v, (Cmd){0});
}
static void inFlight(Game *v, bool film) {
    WindTrip *w = &v->winds;
    NightRun *n = &w->night;
    for (int i = 0; i < 2500 && n->stage == NIGHT_FLY; ++i) {
        WindSpot q = nightMark(n->stop, n->span);
        float x = q.x - w->x, y = q.y - w->y;
        float turn = clamp(x * .37f - nightWind(n) / 11, -1, 1);
        Cmd c = {.x = turn, .held = y > .39f ? Y : y < -.39f ? B : 0};
        sendOne(v, c);
        if (v == &g && n->stop == 4 && i == 210)
            mark("throughTheStairs");
        if (film && i == 78)
            mark("overTheFerry");
    }
    if (n->stage != NIGHT_PERCH) {
        fprintf(stderr, "Night leg %d missed post %d at %.2f %.2f %.2f\n", n->stop, n->span, w->x, w->y, w->z);
        abort();
    }
}
// Solve by the marks on the three hoods. Try each of the 27 settings,
// checking the links independently of the real switch operation.
static int solution(const NightRun *n) {
    const MailLeg *l = mailLegs + n->stop;
    int best = -1;
    for (int choice = 0; choice < 27; ++choice) {
        int h[3] = {n->hood[0],n->hood[1],n->hood[2]}, k = choice;
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                if (l->link[i] & (1 << j))
                    h[j] = (h[j] + k % 3) % 3;
            k /= 3;
        }
        if (!memcmp(h, l->hood, sizeof h)) {
            assert(best == -1);
            best = choice;
        }
    }
    assert(best >= 0);
    return best;
}
static void lightUp(Game *v, bool film) {
    NightRun *n = &v->winds.night;
    int k = solution(n);
    if (film)
        mark("theHoods");
    for (int i = 0; i < 3 && n->stage == NIGHT_RELAY; ++i, k /= 3) {
        if (i)
            tapOnce(v, RIGHT);
        for (int j = 0; j < k%3; ++j)
            tapOnce(v, A);
    }
    assert(n->stage == NIGHT_SIGNAL && !n->seen);
    if (film)
        mark("signalInTheDark");
    int keys[] = {B,A,Y};
    tapOnce(v, keys[(nightSignal(n, 0)+1) % 3]);
    assert(!n->seen && n->message);
    for (int i = 0; i < 3; ++i) {
        assert(n->seen == i && litForMail(n, i));
        tapOnce(v, keys[nightSignal(n,i)]);
    }
    assert(n->stage == NIGHT_PERCH);
}
static void guardMail(Game *v, bool film) {
    NightRun *n = &v->winds.night;
    assert(n->stage == NIGHT_FIGHT);
    for (int i = 0; n->stage == NIGHT_FIGHT && i < 1600; ++i) {
        int move = nightAttack(n);
        int distance = nightWarning(n) - n->age;
        bool guard = move == LANTERN_DIVE || move == BRASS_FEINT;
        Cmd c = {0};
        if (distance > 0) {
            c.held = move == LOW_SWEEP ? B : move == BRASS_FEINT ? Y : 0;
            c.x = move == HOOK_LEFT ? 1 : move == HOOK_RIGHT ? -1 : 0;
            if (guard && distance == 19)
                c.hit = c.held |= A;
        }
        if (distance == -(HAWK_LIFT + 12))
            c.held = c.hit = X;
        sendOne(v,c);
        if (v == &g && n->stop == 5 && !n->move && distance == 13)
            mark("aFalseDive");
        if (film && !n->move && distance == 52)
            mark("snaplock");
        if (film && !n->move && distance == -HAWK_LIFT-18)
            mark("underTheWing");
        if (film && n->move == 1 && distance == 6)
            mark("theBrassGuard");
    }
    assert(n->stage == NIGHT_LETTER && n->flame == 3);
}
static void waitForLanding(Game *v) {
    NightRun *n = &v->winds.night;
    for (int i = 0; i < 64 && n->stage == NIGHT_PERCH; ++i)
        sendOne(v, (Cmd){0});
    assert(n->stage == (n->defend ? NIGHT_FIGHT : NIGHT_LETTER));
}
static void openAtMap(void) {
    Save p = beforeCrosswinds();
    p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL | GROWN_UP;
    p.post = POST_BITS, p.warm = WARM_BITS, p.kinds = KIND_BITS;
    p.winds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD;
    p.peak = PEAK_BITS;
    p.area = SORTING_ROOM, p.x = 0, p.z = -3;
    p.tracked = Q_NIGHT;
    t = (Game){.p = p, .page = PLAY, .opt = {.mode = 1}};
    assert(nightOpen(&p) && valid(&p) && !completed(&p,Q_NIGHT));
    assert(questStep(&t,Q_NIGHT)->site == EXPRESS);
    assert(nightAsk(&t,EXPRESS) && t.p.night == NIGHT_ASKED);
    assert(nightChapter(&t.p)->task.site == ROUND_MAP);
    nightMap(&t,false);
}
static void reloaded(void) {
    Save before = safeProfile(&t), after;
    assert(valid(&before));
    assert(writeSave(0, &before) && load(0,&after) == SLOT_READY);
    assert(after.night == before.night && after.xp == before.xp && after.gold == before.gold);
    resume(&t,after);
    assert(t.page == PLAY && t.p.area == SORTING_ROOM && !t.winds.night.stage);
}
static void everyCourier(void) {
    static Game test;
    int flew = 0;
    for (int i = 0; i < MAIL_STOPS; ++i) {
        for (int j = 0; j < WIND_FLYERS; ++j) {
            test = t;
            test.p.night = NIGHT_ASKED + MAIL_COUNT*i;
            assert(valid(&test.p));
            nightMap(&test,false);
            NightRun *n = &test.winds.night;
            for (int turn = 0; turn < WIND_FLYERS && test.winds.pick != j; ++turn)
                tapOnce(&test,R);
            if (j == mailLegs[i].dragon) {
                assert(test.winds.pick != j);
                continue;
            }
            assert(test.winds.pick == j);
            ++flew;
            tapOnce(&test,A);
            inFlight(&test,false);
            waitForLanding(&test);
            WindSpot a = nightMark(i,MAIL_SPANS-1);
            assert(fabsf(test.winds.x-a.x) < .01f && fabsf(test.winds.y-a.y+1.88f) < .01f);
            assert(fabsf(test.winds.z-89) < .01f && !n->defend && valid(&test.p));
            assert(test.p.night == (unsigned)(NIGHT_ASKED | MAIL_COUNT*(i+1) | MAIL_FLOWN<<i));
        }
    }
    assert(flew == 36);

    // In the last leg a missed fifth arch should put you back at the
    // fourth one, without anything signed or the optional guard lost.
    test = t;
    test.p.night = NIGHT_ASKED + MAIL_COUNT*5;
    nightMap(&test,false);
    tapOnce(&test,Y);
    tapOnce(&test,A);
    NightRun *n = &test.winds.night;
    n->span = MAIL_SPANS-1;
    test.winds.z = nightMark(5,n->span).z-.01f;
    test.winds.y = MAIL_BOTTOM;
    sendOne(&test,(Cmd){0});
    assert(n->stage == NIGHT_RETRY);
    sendOne(&test,(Cmd){.hit = A});
    WindSpot a = nightMark(5,MAIL_SPANS-2);
    assert(n->stage == NIGHT_FLY && n->defend && n->span == MAIL_SPANS-1);
    assert(test.winds.x == a.x && test.winds.y == a.y && test.winds.z == a.z);
    for (int i = 0; i < 100; ++i)
        sendOne(&test,(Cmd){.z = -1});
    assert(test.winds.z == a.z && test.p.night == NIGHT_ASKED + MAIL_COUNT*5);

    // The first and last visible cues both accept an answer. Starting
    // one tick too soon leaves the spring wound and the flame at risk.
    for (int k = -1; k <= 1; ++k) {
        test = t;
        test.winds.night = (NightRun){.stage=NIGHT_FIGHT,.move=1,.flame=3};
        n = &test.winds.night;
        assert(nightAttack(n) == LANTERN_DIVE);
        n->age = nightWarning(n) - (k > 0 ? 1 : DEFLECT_TICKS-k);
        sendOne(&test,(Cmd){.hit=A});
        while (n->age < nightWarning(n))
            sendOne(&test,(Cmd){0});
        assert(n->braced == (k >= 0));
        assert(n->flame == (k >= 0 ? 3 : 2));
        n->age += HAWK_LIFT + (k > 0 ? counterFor(n)-1 : 0);
        sendOne(&test,(Cmd){.hit=X});
        assert(n->hit == (k >= 0));
    }
}
static void lettersAtHome(int count) {
    unsigned replies = 0, first = 0;
    unsigned before = t.p.night;
    for (int i = 0; i < MAIL_STOPS+count; ++i) {
        const char *line = postVisit(&t,LETTER_WALL);
        for (int j = 0; j < MAIL_STOPS; ++j) {
            if (line == mailLegs[j].reply)
                replies |= 1u<<j;
            if (line == oldLetters[j].says)
                first |= 1u<<j;
        }
    }
    assert(first == MAIL_ALL && replies == (1u<<count)-1 && before == t.p.night);
    assert(!strcmp(liveSite(&t,LETTER_WALL).name,"Letters and answers"));
}
void mailChecks(void) {
    openAtMap();
    everyCourier();
    unsigned letters = 0, drakes = 0;
    NightRun *n = &t.winds.night;
    for (int i = 0; i < MAIL_STOPS; ++i) {
        const MailLeg *l = mailLegs + i;
        letters |= 1u << l->letter;
        drakes |= 1u << l->dragon;
        assert(strlen(l->received) < 90 && strlen(l->reply) < 145 && strlen(l->trace) < 150);
        for (int j = 0; j < 27; ++j) {
            NightRun start = {.stop = i, .hood = {j%3,j/3%3,j/9}};
            solution(&start);
        }
    }
    assert(letters == MAIL_ALL && drakes == MAIL_ALL);
    Save bad = t.p;
    bad.peak = 0;
    assert(!nightOpen(&bad) && !validNight(&bad) && laterFirst(&bad,Q_NIGHT) == Q_PEAK);
    unsigned wrong[] = {MAIL_COUNT, NIGHT_ASKED | MAIL_ESCORT, NIGHT_ASKED | MAIL_FLOWN,
                        NIGHT_ASKED | MAIL_WROTE, NIGHT_ASKED | MAIL_FOUND, NIGHT_ASKED | MAIL_CLEAR,
                        NIGHT_ASKED | (7 * MAIL_COUNT), NIGHT_MASK + 1};
    for (int i = 0; i < COUNT(wrong); ++i) {
        bad = t.p;
        bad.night = wrong[i];
        assert(!validNight(&bad) && !valid(&bad));
    }
    const int xp = t.p.xp, coins = t.p.gold;
    tapOnce(&t,A);
    tapOnce(&t,SELECT);
    int paused = n->age;
    for (int j = 0; j < 120; ++j)
        sendOne(&t,(Cmd){.held = Y});
    assert(n->help && n->age == paused);
    tapOnce(&t,B);
    for (int j = 0; j < 360 && n->stage == NIGHT_FLY; ++j)
        sendOne(&t,(Cmd){.x = 1,.held = Y});
    assert(n->stage == NIGHT_RETRY && n->fault == DARK_ARCH && !mailCount(&t.p));
    tapOnce(&t,A);
    assert(!n->span && n->stage == NIGHT_FLY);
    tapOnce(&t,L);
    tapOnce(&t,RIGHT);
    tapOnce(&t,Y);
    tapOnce(&t,A);
    lightUp(&t,false);
    waitForLanding(&t);
    for (int i = 0; i < 1000 && n->stage == NIGHT_FIGHT; ++i)
        sendOne(&t,(Cmd){0});
    assert(n->stage == NIGHT_RETRY && n->fault == LIGHT_OUT && !mailCount(&t.p));
    tapOnce(&t,A);
    assert(n->stage == NIGHT_FIGHT && n->flame == 3);
    tapOnce(&t,START);
    reloaded();
    assert(t.p.night == NIGHT_ASKED);
    for (int i = 0; i < MAIL_STOPS; ++i) {
        nightMap(&t,false);
        assert(n->stop == i && n->stage == NIGHT_PLAN);
        tapOnce(&t,RIGHT);
        tapOnce(&t,A);
        lightUp(&t,false);
        waitForLanding(&t);
        assert(n->stage == NIGHT_LETTER && mailCount(&t.p) == i+1 && valid(&t.p));
        reloaded();
        lettersAtHome(i+1);
    }
    assert(!completed(&t.p,Q_NIGHT) && questStep(&t,Q_NIGHT)->site == ROAD_DOOR);
    nightMap(&t,false);
    assert(n->stage == NIGHT_READ && n->seen == MAIL_STOPS-1);
    tapOnce(&t,B);
    enter(&t, OLD_ROAD, 0, 30);
    nightMap(&t,true);
    for (int i = 0; i < 4; i++)
        tapOnce(&t,A);
    assert(n->stage == NIGHT_SIGN);
    tapOnce(&t,A);
    tapOnce(&t,A);
    assert(completed(&t.p,Q_NIGHT) && t.p.gold == coins && t.p.xp == xp+390 && printKnown(&t.p,SIGNED_PLATE));
    const unsigned wrote = t.p.night;
    assert(valid(&t.p) && !(wrote & MAIL_FOUND));
    nightMap(&t,true);
    for (int i = 0; i < 5; ++i)
        tapOnce(&t,A);
    assert(!n->stage && t.p.night == wrote);
    enter(&t,SORTING_ROOM,0,-1);
    assert(!strcmp(liveSite(&t,ROAD_END).name,"Read the riders' log"));
    unsigned remembered = 0;
    for (int i = 0; i < 6; ++i) {
        const char *line = nightAsk(&t,EXPRESS);
        if (!line)
            line = postVisit(&t,EXPRESS);
        if (strstr(line,"We found them."))
            remembered |= 1;
        if (strstr(line,"sock"))
            remembered |= 2;
        if (strstr(line,"lamps on"))
            remembered |= 4;
    }
    assert(remembered == 7 && t.p.night == wrote);
    nightMap(&t,false);
    tapOnce(&t,Y);
    for (int i = 0; i < MAIL_STOPS; ++i) {
        for (int j = 0; j < WIND_FLYERS; ++j) {
            assert(t.winds.pick != mailLegs[i].dragon);
            tapOnce(&t,R);
        }
        tapOnce(&t,A);
        inFlight(&t,false);
        waitForLanding(&t);
        guardMail(&t,false);
        tapOnce(&t,A);
        tapOnce(&t,A);
    }
    assert(t.p.night == (wrote | MAIL_CLEAR) && valid(&t.p) && t.p.xp == xp+390 && t.p.gold == coins);
    puts("PASS the log, all six night routes, 162 lantern settings, retreat, guard and a fresh escort after the ending");
}

void mailWalk(bool guard) {
    assert(nightOpen(&g.p) && !g.p.night && g.page == PLAY);
    oldRoadHome();
    upHopHill();
    travelTo(OFFICE_DOOR);
    press(A);
    assert(g.p.area == SORTING_ROOM);
    // A real restore point for short, supervised checks of the finale.
    resumeTrip();
    strollTo(EXPRESS);
    press(A);
    pauseSteps(45);
    assert(g.page == TALK && (g.p.night & NIGHT_ASKED));
    mark("sixReplies");
    press(B);
    strollTo(ROUND_MAP);
    press(A);
    NightRun *n = &g.winds.night;
    assert(g.page == ROUND_PAGE && n->stage == NIGHT_PLAN);
    pauseSteps(34);
    mark("theOtherWay");
    if (guard) {
        press(Y);
        press(SELECT);
        assert(n->help);
        pauseSteps(24);
        mark("nightInstructions");
        press(B);
        assert(!n->help);
    }
    for (int i = 0; i < MAIL_STOPS; ++i) {
        assert(n->stage == NIGHT_PLAN && n->stop == i && mailCount(&g.p) == i);
        bool relay = (i % 2 == 0) != guard;
        if (n->relay != relay)
            press(RIGHT);
        if (i == 2)
            press(L);
        if (guard && i == 1) {
            press(A);
            assert(n->stage == NIGHT_RELAY);
            press(SELECT);
            pauseSteps(16);
            mark("underTheHandle");
            press(A);
            press(X);
            assert(n->stage == NIGHT_PLAN);
        }
        pauseSteps(18);
        press(A);
        if (relay)
            lightUp(&g,i < 2);
        else
            inFlight(&g,i < 2);
        if (guard && !i) {
            pauseSteps(36);
            mark("togetherOnTheStep");
        }
        waitForLanding(&g);
        if (guard)
            guardMail(&g,i == 0);
        assert(n->stage == NIGHT_LETTER && mailCount(&g.p) == i+1);
        pauseSteps(48);
        if (!i)
            mark("oneTicket");
        press(A);
        pauseSteps(35);
        if (i == 3)
            mark("aSmallHand");
        press(A);
        if (!guard && i == 2) {
            press(START);
            assert(g.page == PLAY);
            resumeTrip();
            assert(mailCount(&g.p) == 3 && g.p.area == SORTING_ROOM);
            strollTo(ROUND_MAP);
            press(A);
            press(X);
            assert(n->stage == NIGHT_READ && n->seen == 2);
            press(LEFT);
            press(A);
            press(B);
        }
    }
    assert(g.page == PLAY && valid(&g.p) && mailCount(&g.p) == MAIL_STOPS);
    assert(!!(g.p.night & MAIL_CLEAR) == guard);
    resumeTrip();
    travelTo(ROAD_END);
    strollTo(ROAD_END);
    press(A);
    assert(n->stage == NIGHT_LOG);
    for (int i = 0; i < 4; ++i) {
        pauseSteps(58);
        if (!i)
            mark("inTheirHands");
        if (i == 1)
            mark("downToTheWater");
        if (i == 3)
            mark("inTheMorning");
        press(A);
    }
    assert(n->stage == NIGHT_SIGN);
    if (guard)
        press(RIGHT);
    pauseSteps(42);
    mark("lastLine");
    press(A);
    pauseSteps(164);
    mark("everyWindow");
    press(A);
    assert(g.page == PLAY && completed(&g.p,Q_NIGHT) && !!(g.p.night & MAIL_FOUND) == guard);
    resumeTrip();
    const unsigned signedFor = g.p.night;
    int xp = g.p.xp;
    travelTo(ROAD_BACK);
    strollTo(ROAD_BACK);
    press(A);
    assert(g.page == PLAY && g.p.area == SORTING_ROOM);
    strollTo(EXPRESS);
    press(A);
    assert(g.page == TALK && strstr(g.msg,guard ? "They found us" : "We found them"));
    pauseSteps(45);
    mark("byReturn");
    press(B);
    strollTo(LETTER_WALL);
    press(A);
    assert(g.page == TALK && strstr(g.msg,"Joss"));
    pauseSteps(39);
    mark("aCopyForJoss");
    press(B);
    strollTo(ROUND_MAP);
    press(A);
    press(X);
    assert(n->stage == NIGHT_READ && n->seen == MAIL_STOPS-1);
    pauseSteps(28);
    mark("theOtherSide");
    press(B);
    press(B);
    assert(g.page == PLAY && g.p.night == signedFor && g.p.xp == xp);
    oldRoadHome();
    assert(g.p.area == FIELD && valid(&g.p));
    puts("PASS six replies, the night run and the first evening, signed into the log");
}
