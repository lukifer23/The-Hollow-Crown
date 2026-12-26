#include "dragonroads.h"
#include <stdlib.h>

// These are full, legitimate late travelers. The playable journey below
// starts on the title page and never arranges a position or inventory.
static Game t;
static void start(unsigned loft, int dragon) {
    Save p = beforeCrosswinds();
    p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL | GROWN_UP;
    p.post = POST_BITS, p.warm = WARM_BITS, p.kinds = KIND_BITS;
    p.winds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD | dragon*LAST_FLYER;
    p.loft = loft, p.peak = 0, p.sunrises = 1, p.tracked = Q_CROSS;
    p.area = HOP_HILL, p.x = 4.4f, p.z = 3.4f, p.yaw = 0;
    t = (Game){.p = p, .opt = {.mode = 1}};
    resume(&t, p);
    assert(valid(&t.p) && crossOpen(&t.p));
    leaveHill(&t);
    assert(lastFlyer(&t.p) == dragon);
}
static void advance(Cmd c) {
    step(&t, c);
    WindTrip *w = &t.winds;
    if (t.page == ROUND_PAGE) {
        assert(isfinite(w->x + w->y + w->z + w->speed + w->orbit));
        assert(w->y <= ROUND_TOP && w->y >= 2 && dist(w->x, w->z) <= ROUND_WIDE+.01f);
    }
}
static void goFor(int goal) {
    for (int i = 0; i < WIND_GOALS && t.winds.goal != goal; i++)
        advance((Cmd){.hit = RIGHT});
    assert(t.winds.goal == goal && goalOpen(&t.p, goal));
    advance((Cmd){.hit = UP});
}
static Cmd byHand(WindSpot q, bool stop) {
    const WindTrip *w = &t.winds;
    const float dx = q.x-w->x, dz = q.z-w->z, dy = q.y-w->y;
    const float angle = remainderf(atan2f(dx, dz)-w->yaw, 2*PI);
    Cmd c = {.x = clamp(3.5f*angle, -1, 1), .z = fabsf(angle) > 1 ? 0 : 1};
    if (stop && dist(dx, dz) < 13)
        c.z = -.9f;
    c.held = dy > 1.2f ? Y : dy < -1.2f ? B : 0;
    if (!stop && fabsf(angle) < .55f)
        c.held |= SPRINT;
    return c;
}
static void finished(int course) {
    for (int n = 0; n < 60*120 && t.page == ROUND_PAGE && !t.winds.done; n++)
        advance((Cmd){0});
    if (!t.winds.done || t.winds.course != course)
        fprintf(stderr, "%s stuck on %d at %d, %.1f %.1f %.1f\n", flyers[lastFlyer(&t.p)].name,
                course, t.winds.ring, t.winds.x, t.winds.y, t.winds.z);
    assert(t.winds.done && t.winds.course == course && valid(&t.p));
}
static void raceAgain(int course) {
    start(0, KIND_FIZZ);
    goFor(course == GEESE_RUN ? GO_RACE : GO_SHUTTLE);
    for (int n = 0; n < 60*20 && t.winds.ring < 1; n++)
        advance((Cmd){0});
    assert(t.winds.ring == 1);
    WindSpot missed = coursePost(course, 2);
    // Pass too high, then fly away without changing the destination.
    t.winds.x = missed.x, t.winds.y = missed.y+8, t.winds.z = missed.z;
    for (int i = 0; i < 90 && !t.winds.missed; i++)
        advance((Cmd){.held = Y});
    assert(t.winds.missed && t.winds.ring == 1);
    int clock = t.winds.clock;
    advance((Cmd){.hit = L});
    assert(!t.winds.missed && t.winds.ring == 1 && t.winds.practice && t.winds.clock == clock);
    advance((Cmd){.hit = UP});
    finished(course);
    assert(!t.p.gooseTime && !t.p.shuttleTime && !t.winds.won && !t.winds.best);
    advance((Cmd){.hit = R});
    assert(t.winds.racing == course && !t.winds.practice && !t.winds.ring && !t.winds.clock);
    finished(course);
    unsigned best = course == GEESE_RUN ? t.p.gooseTime : t.p.shuttleTime;
    assert(t.winds.best && best == (unsigned)t.winds.clock);
    Save disk = safeProfile(&t), back;
    assert(writeSave(0, &disk) && load(0, &back) == SLOT_READY && back.area == HOP_HILL);
    assert(back.gooseTime == t.p.gooseTime && back.shuttleTime == t.p.shuttleTime);
    advance((Cmd){.hit = R});
    advance((Cmd){.hit = RIGHT});
    assert(!t.winds.racing);
    goFor(course == GEESE_RUN ? GO_RACE : GO_SHUTTLE);
    for (int n = 0; n < 1200 && !t.winds.racing; n++)
        advance((Cmd){0});
    assert(t.winds.racing);
    t.winds.clock = BEST_LIMIT;
    finished(course);
    assert(!t.winds.best && (course == GEESE_RUN ? t.p.gooseTime : t.p.shuttleTime) == best);
    advance((Cmd){.hit = START});
    assert(t.page == PLAY && t.p.area == HOP_HILL && !t.winds.racing);
}
static void raceByHand(int course) {
    start(0, KIND_RUSTY);
    const int goal = course == SHUTTLE_RUN ? GO_SHUTTLE : GO_RACE;
    while (t.winds.goal != goal)
        advance((Cmd){.hit = RIGHT});
    for (int n = 0; n < 60*120 && !t.winds.done; n++) {
        advance(byHand(goalSpot(&t), false));
        assert(!t.winds.steer);
    }
    assert(t.winds.done && t.winds.best && t.winds.course == course && valid(&t.p));
    assert(!t.winds.practice && t.winds.clock <= targetTime(course));
    printf("Race %d by hand %d ticks, target %d\n", course, t.winds.clock, targetTime(course));
}
static void rescue(int dragon, bool easy) {
    start(FURL_ASKED, dragon);
    goFor(GO_KITE);
    for (int n = 0; n < 60*40 && t.winds.hold < STEADY_FOR; n++)
        advance((Cmd){0});
    assert(t.winds.hold == STEADY_FOR && t.p.loft == FURL_ASKED);
    advance((Cmd){.hit = A});
    assert(carryingFurl(&t.p) && !t.winds.flap && valid(&t.p));
    assert(t.winds.goal == GO_LOFT && !t.winds.direct);
    advance((Cmd){.hit = R});
    assert(t.winds.direct && goalSpot(&t).x == windGoals[GO_LOFT].x);
    if (easy) {
        advance((Cmd){.hit = R});
        assert(!t.winds.direct && goalSpot(&t).x == leePosts[0].x);
        advance((Cmd){.hit = UP});
    }
    for (int n = 0; n < 60*60 && t.page == ROUND_PAGE; n++)
        advance(easy ? (Cmd){0} : byHand(windGoals[GO_LOFT], false));
    if (t.p.area != REED_LOFT)
        fprintf(stderr, "Missed the loft on %s (%d), goal %d, flag %d, %.1f %.1f %.1f\n",
                flyers[dragon].name, easy, t.winds.goal, t.winds.lee, t.winds.x, t.winds.y, t.winds.z);
    assert(t.p.area == REED_LOFT && !carryingFurl(&t.p) && t.p.loft & FURL_HOME);
    assert(!!(t.p.loft & BY_THE_LEE) == easy && valid(&t.p));
}

static void tryReeds(void) {
    start(FURL_ASKED | FURL_FOUND | FURL_HOME, KIND_PARCEL);
    const Save base = t.p;
    for (int i = 0; i < 27; i++) {
        t.p = base;
        t.p.loft |= (i%3)*REED_WEST + (i/3%3)*REED_MIDDLE + (i/9)*REED_EAST;
        assert(valid(&t.p));
        for (int j = 0; j < 3; j++) {
            const int reed = (int[]){0, 2, 1}[j], goal = (int[]){2, 0, 1}[reed];
            for (int n = 0; n < 3 && (reedLevel(&t.p, reed) != goal || (!j && n == 0)); n++)
                assert(loftVisit(&t, LOFT_WEST+reed));
        }
        // The starting arrangement itself can already play the home call.
        if (!(t.p.loft & REEDS_SING))
            for (int n = 0; n < 3; n++)
                assert(loftVisit(&t, LOFT_MIDDLE));
        assert(t.p.loft & REEDS_SING);
        for (int j = 0; j < 3; j++) {
            const int reed = (int[]){2, 0, 1}[j], goal = (int[]){0, 2, 0}[reed];
            for (int n = 0; n < 3 && reedLevel(&t.p, reed) != goal; n++)
                assert(loftVisit(&t, LOFT_WEST+reed));
        }
        assert(t.p.loft & REED_SECRET && t.p.loft & GOLD_THREAD && valid(&t.p));
        int xp = t.p.xp;
        for (int n = 0; n < 3; n++)
            assert(loftVisit(&t, LOFT_MIDDLE));
        assert(t.p.xp == xp);
        assert(loftVisit(&t, LOFT_ECHO) && !(t.p.loft & GOLD_THREAD) && t.p.xp == xp);
        assert(loftVisit(&t, LOFT_ECHO) && t.p.loft & GOLD_THREAD && t.p.xp == xp);
    }
    t.p = base;
    const unsigned bad[] = {FURL_FOUND, FURL_TOLD, FURL_ASKED|REEDS_SING, FURL_ASKED|GOLD_THREAD,
                            FURL_ASKED|BY_THE_LEE, FURL_ASKED|FURL_FOUND|FURL_HOME|3*REED_WEST, LOFT_BITS+1};
    for (int i = 0; i < COUNT(bad); i++) {
        t.p.loft = bad[i];
        assert(!validCross(&t.p));
    }
    t.p = base;
    t.p.gooseTime = t.p.shuttleTime = BEST_LIMIT;
    assert(valid(&t.p));
    t.p.shuttleTime++;
    assert(!valid(&t.p));
    t.p.shuttleTime = 1;
    assert(!valid(&t.p));
    assert(!goalOpen(&t.p,-1) && !goalOpen(&t.p,WIND_GOALS));
    assert(gustAt(40, 3, 16) > 3 && gustAt(40, 34, 16) < -3 && !gustAt(40, 3, 5));
}
static void clearance(void) {
    int bounced = 0;
    for (int i = 0; i < CLOUD_HEAPS; i++)
        for (int side = -1; side <= 1; side += 2) {
            start(0, KIND_RUSTY);
            WindTrip *w = &t.winds;
            const float *h = cloudHeaps[i];
            const float a = atan2f(h[0], h[2]) + .42f*side;
            w->x = h[0] - (h[3]+7)*sinf(a), w->z = h[2] - (h[3]+7)*cosf(a);
            w->y = roundFloor(w->x,w->z);
            w->goal = GO_GOOSE, w->yaw = a, w->speed = 22, w->steer = false;
            bool met = false;
            for (int n = 0; n < 300 && t.page == ROUND_PAGE; n++) {
                const float last = w->y;
                advance((Cmd){.held = B | SPRINT, .z = 1});
                if (t.page != ROUND_PAGE)
                    break;
                assert(w->y+.01f >= roundFloor(w->x,w->z) && w->y - last <= 14*DT + .001f);
                met |= w->boing > 0;
            }
            bounced += met;
        }
    assert(bounced >= CLOUD_HEAPS);
    printf("PASS flying low toward both sides of %d clouds, %d soft landings\n", CLOUD_HEAPS, bounced);
}
void crossChecks(void) {
    clearance();
    for (int id = 1; id <= 2; id++) {
        raceAgain(id);
        raceByHand(id);
    }
    for (int i = 0; i < WIND_FLYERS; i++) {
        rescue(i, true);
        rescue(i, false);
    }
    tryReeds();
    puts("PASS two races, missed gates, retries, recovery, seven lifts, straight across, 27 pipe settings");
}

static void shut(void) {
    for (int i = 0; i < 6 && g.page != PLAY; i++)
        press(g.page == TALK ? A : B);
    assert(g.page == PLAY);
}
static void faceGoal(int goal) {
    assert(g.page == ROUND_PAGE && goalOpen(&g.p, goal));
    for (int n = 0; n < WIND_GOALS && g.winds.goal != goal; n++)
        press(RIGHT);
    assert(g.winds.goal == goal);
    press(UP);
}
static void stopAt(int site) {
    strollTo(site);
    press(A);
    assert(g.page == TALK);
}
static void turn(int site) {
    stopAt(site);
    pauseSteps(12);
    shut();
}
// From Wobble's string to a real return through the cupboard. The first
// attempt lands halfway through. No temporary flying state is kept on disk.
void crossWalk(void) {
    assert(crossOpen(&g.p) && !g.p.loft && g.p.gooseTime);
    shut();
    upHopHill();
    travelTo(WOBBLE);
    int prior = g.p.tracked;
    int beforePin = g.pin;
    bool active = !completed(&g.p, prior) || g.pin;
    press(A);
    assert(g.page == TALK && g.p.loft == FURL_ASKED);
    int star;
    assert(journeysEnd(&g, Q_CROSS, &star)->site == WIND_BOARD && star == HOP_HILL);
    int savedArea = g.p.area;
    g.p.area = BIG_ROOM;
    assert(questStep(&g, Q_CROSS)->site == YARD_DOOR);
    g.p.area = BACK_YARD;
    assert(questStep(&g, Q_CROSS)->site == HILL_STILE);
    g.p.area = savedArea;
    // Keep a pin or unfinished story until the traveler chooses this one.
    assert(g.p.tracked == (active ? prior : Q_CROSS) && g.pin == beforePin);
    pauseSteps(50);
    mark("bothFeetOffTheGround");
    shut();
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_CROSS; i++)
        press(DOWN);
    assert(g.page == BOOK && g.row == Q_CROSS);
    press(Y);
    pauseSteps(16);
    mark("theTailOfTheKite");
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_CROSS && !g.pin);
    travelTo(WIND_BOARD);
    press(A);
    assert(g.page == WING_PAGE);
    pauseSteps(20);
    mark("bestSoFar");
    press(A);
    faceGoal(GO_SHUTTLE);
    bool across = false;
    for (int n = 0; !g.winds.done; n++) {
        assert(g.page == ROUND_PAGE && n < 60*90);
        if (g.winds.racing && g.winds.ring == 0 && g.winds.clock == 58)
            mark("threadTheNeedle");
        if (!across && g.winds.racing && g.winds.ring == 3 && g.winds.gust < 0)
            mark("acrossTheWind"), across = true;
        pauseSteps(1);
    }
    assert(g.p.shuttleTime && g.winds.best);
    mark("ourFirstTime");
    faceGoal(GO_KITE);
    bool seen = false;
    for (int n = 0; g.winds.hold < STEADY_FOR; n++) {
        assert(g.page == ROUND_PAGE && n < 60*60);
        if (!seen && dist(g.winds.x-43, g.winds.z-64) < 22)
            mark("aRedBow"), seen = true;
        pauseSteps(1);
    }
    pauseSteps(24);
    mark("catchTheString");
    press(A);
    assert(carryingFurl(&g.p));
    pauseSteps(45);
    mark("holdOnTight");
    press(START);
    assert(g.page == PLAY && g.p.area == HOP_HILL);
    resumeTrip();
    assert(carryingFurl(&g.p) && g.p.shuttleTime);
    travelTo(WIND_BOARD);
    press(A), press(A);
    faceGoal(GO_LOFT);
    bool flutter = false, door = false;
    for (int n = 0; g.page == ROUND_PAGE; n++) {
        assert(n < 60*90);
        if (g.winds.lee == 1 && !flutter)
            mark("theQuietWay"), flutter = true;
        if (!door && g.winds.lee == 2 && dist(g.winds.x-75,g.winds.z+15) < 28)
            mark("redSails"), door = true;
        pauseSteps(1);
    }
    assert(flutter && door && g.p.area == REED_LOFT && g.p.loft & BY_THE_LEE);
    assert(journeysEnd(&g, Q_CROSS, &star)->site == LOFT_SCORE && star == REED_LOFT);
    assert(roadTo(AIRING, REED_LOFT)->site == AIRING_OUT);
    assert(roadTo(HOP_HILL, REED_LOFT)->site == WIND_BOARD);
    pauseSteps(35);
    mark("insideTheCloud");
    stopAt(LOFT_FURL);
    pauseSteps(44);
    mark("theKiteKeeper");
    shut();
    stopAt(LOFT_SCORE);
    pauseSteps(35);
    mark("readingMusic");
    shut();
    turn(LOFT_WEST);
    resumeTrip();
    assert(reedLevel(&g.p, 0) == 1 && reedLevel(&g.p, 1) == 1 && !reedLevel(&g.p, 2));
    turn(LOFT_WEST);
    stopAt(LOFT_EAST);
    assert(g.p.loft & REEDS_SING && !completed(&g.p, Q_CROSS));
    pauseSteps(35);
    mark("theWayHome");
    shut();
    turn(LOFT_ECHO);
    turn(LOFT_EAST);
    turn(LOFT_EAST);
    turn(LOFT_WEST);
    turn(LOFT_MIDDLE);
    stopAt(LOFT_MIDDLE);
    assert(g.p.loft & REED_SECRET && g.p.loft & GOLD_THREAD);
    pauseSteps(35);
    mark("oneMoreNote");
    shut();
    strollTo(LOFT_CHUTE);
    press(A);
    assert(g.page == PLAY && g.p.area == AIRING);
    pauseSteps(35);
    mark("laundryChute");
    strollTo(CHUTE_BACK);
    press(A);
    assert(g.p.area == REED_LOFT);
    resumeTrip();
    strollTo(LOFT_OUT);
    press(A);
    assert(g.p.area == HOP_HILL);
    travelTo(WOBBLE);
    press(A);
    assert(g.page == TALK && completed(&g.p, Q_CROSS));
    pauseSteps(45);
    mark("letGo");
    shut();
    const int xp = g.p.xp, gold = g.p.gold;
    press(A);
    assert(g.page == TALK && g.p.xp == xp && g.p.gold == gold);
    shut();
    travelTo(WIND_BOARD);
    press(A), press(A);
    pauseSteps(73);
    mark("sunOnAString");
    press(START);
    oldRoadHome();
    ringFor(farStopOf(FIELD));
    assert(g.page == PLAY && g.p.area == FIELD);
    resumeTrip();
    assert(g.p.loft & GOLD_THREAD && completed(&g.p, Q_CROSS) && g.p.shuttleTime && g.p.gooseTime);
    puts("PASS Crosswinds, both races, Furl on the kite, sheltered return, both calls, chute and home");
}
