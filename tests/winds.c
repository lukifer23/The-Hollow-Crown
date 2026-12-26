#include "conversations.h"
#include "dragonroads.h"
#include <stdlib.h>
#include <string.h>

// A long way up, with seven different people to fly with, a race nobody's told
// the geese about, and a cupboard with all the weather in it.
static Game t;
static void start(unsigned bits, int area) {
    Save p = beforeCrosswinds();
    p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL | GROWN_UP, p.post = POST_BITS, p.warm = WARM_BITS, p.kinds = KIND_BITS, p.winds = bits, p.peak = 0, p.sunrises = 1;
    p.area = area, p.x = area == HOP_HILL ? 4.4f : 0, p.z = area == HOP_HILL ? 3.4f : area == AIRING ? -3.2f : 0, p.yaw = 0;
    const Save want = p;
    t = (Game){.p = p, .opt = {.mode = 1}};
    resume(&t, t.p);
    t.p.area = want.area, t.p.x = want.x, t.p.z = want.z, t.p.sunrises = 1, t.page = PLAY;
    step(&t, (Cmd){0});
}
static void readable(const char *line) {
    if (strlen(line) > 157 || strchr(line, '%')) {
        fprintf(stderr, "%d letters: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void at(int site) {
    const Site s = sites[site];
    t.p.area = s.area, t.p.x = s.x, t.p.z = s.z, t.page = PLAY;
    if (!windSiteOpen(&t.p, site) || occupied(&t, s.area, s.x, s.z, .32f) || solid(s.area, s.x, s.z, .32f))
        fprintf(stderr, "%s: %d %d %d\n", s.name, windSiteOpen(&t.p, site), occupied(&t, s.area, s.x, s.z, .32f), solid(s.area, s.x, s.z, .32f));
    assert(windSiteOpen(&t.p, site) && !occupied(&t, s.area, s.x, s.z, .32f) && !solid(s.area, s.x, s.z, .32f));
    interact(&t, site);
    if (t.page == TALK)
        readable(t.msg);
}
static void upWith(int who) {
    at(WIND_BOARD);
    assert(t.page == WING_PAGE);
    for (int i = 0; i < WIND_FLYERS && t.winds.pick != who; i++)
        step(&t, (Cmd){.hit = RIGHT});
    step(&t, (Cmd){.hit = A});
}
static void sane(void) {
    const WindTrip *w = &t.winds;
    assert(isfinite(w->x + w->y + w->z + w->yaw + w->speed + w->climb + w->bank + w->dive + w->orbit) && dist(w->x, w->z) < ROUND_WIDE + 1 && w->y > .5f && w->y <= ROUND_TOP && fabsf(w->speed) < 35);
}
static void asking(void) {
    start(0, FIELD);
    assert(windsOpen(&t.p) && windChapter(&t.p)->task.site == IZZY_BARR && !windAsk(&t, SMITH));
    for (int i = WIND_BOARD; i <= WIND_END; i++)
        assert(!windSiteOpen(&t.p, i));
    const char *said = windAsk(&t, IZZY_BARR);
    assert(said && t.p.winds == WINDS_ASKED && t.p.tracked == Q_WINDS && !windAsk(&t, IZZY_BARR) && valid(&t.p));
    readable(said);
    start(0, FIELD); // It all comes after the six kinds
    t.p.kinds = KINDS_ASKED;
    assert(!windsOpen(&t.p) && !windAsk(&t, IZZY_BARR) && windTask(&t.p, Q_WINDS));
    t.p.winds = WINDS_ASKED;
    assert(!validWinds(&t.p));
    puts("PASS it says stuck, and there's a bell to ring");
}
// Everybody can take you everywhere by themselves, and so can you
static void flying(void) {
    int slowest = 0, quickest = 1 << 30;
    for (int who = 0; who < WIND_FLYERS; who++)
        for (int goal = 0; goal < WIND_GOALS; goal++) {
            const unsigned got = goal == GO_CUPBOARD ? EVERY_LABEL : 0;
            start(WINDS_ASKED | got | (who == KIND_BLUEBELL ? EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD : 0), HOP_HILL);
            upWith(who);
            assert(t.page == ROUND_PAGE && lastFlyer(&t.p) == who && valid(&t.p));
            if (!goalOpen(&t.p, goal))
                continue;
            for (int i = 0; i < WIND_GOALS && t.winds.goal != goal; i++)
                step(&t, (Cmd){.hit = RIGHT});
            step(&t, (Cmd){.hit = UP});
            assert(t.winds.goal == goal && t.winds.steer);
            const int mine = goal < WIND_LABELS ? LABEL_GOT << goal : 0;
            int n = 0;
            for (; n < 60 * 90 && t.page == ROUND_PAGE && (goal == GO_RACE || goal == GO_SHUTTLE ? !t.winds.done : !(t.p.winds & mine) || !mine); n++)
                step(&t, (Cmd){0}), sane();
            if (n == 60 * 90 || (goal == GO_CUPBOARD && t.p.area != AIRING) || (goal == GO_HOME && t.page != PLAY)) {
                fprintf(stderr, "%s never got to %d: %.1f %.1f %.1f\n", flyers[who].name, goal, t.winds.x, t.winds.y, t.winds.z);
                abort();
            }
            if (goal == GO_RACE)
                slowest = n > slowest ? n : slowest, quickest = n < quickest ? n : quickest;
            assert(valid(&t.p));
        }
    printf("the race, sitting back: %d to %d seconds, and the geese take %d\n", quickest / 60, slowest / 60, (int)(raceLength() / 10.6f + GEESE_REST / 60.f));
    puts("PASS seven of them, and they all know the way");
}
static Cmd byHand(const Game *q) { // Somebody with a stick, and one eye on the arrow
    const WindSpot s = goalSpot(q);
    const WindTrip *w = &q->winds;
    const float turn = remainderf(atan2f(s.x - w->x, s.z - w->z) - w->yaw, 2 * PI), far = dist(s.x - w->x, s.z - w->z), up = s.y - w->y;
    const bool stop = w->goal >= GO_BLANKET && w->goal <= GO_HANKY;
    Cmd c = {.x = clamp(3 * turn, -1, 1), .z = stop && far < 14 ? clamp((far - 4) * .25f - .7f, -.75f, 1) : fabsf(turn) > 1 ? 0 : 1};
    c.held = up > 1.2f ? Y : up < -1.2f ? B : 0;
    return c;
}
static void hands(void) {
    for (int goal = 0; goal <= GO_HANKY; goal++) {
        start(WINDS_ASKED, HOP_HILL);
        upWith(KIND_FIZZ);
        while (t.winds.goal != goal)
            step(&t, (Cmd){.hit = RIGHT});
        int n = 0;
        for (; n < 60 * 120 && !(t.p.winds & LABEL_GOT << goal); n++) {
            step(&t, byHand(&t)), sane();
            assert(!t.winds.steer);
        }
        if (n == 60 * 120) {
            fprintf(stderr, "by hand, never got %d\n", goal);
            abort();
        }
        assert(goal || (t.winds.done && t.winds.won == !!(t.p.winds & GEESE_BEATEN)));
    }
    // You can't fall off, whatever you do
    unsigned dice = 7;
    for (int k = 0; k < 40; k++) {
        start(WINDS_ASKED, HOP_HILL);
        upWith(k % 2 ? ON_CINDER : KIND_RUSTY);
        Cmd c = {0};
        for (int i = 0; i < 3000 && t.page == ROUND_PAGE; i++) {
            dice = dice * 1664525 + 1013904223;
            if (i % 40 == 0)
                c = (Cmd){.x = (dice >> 8 & 255) / 127.f - 1, .z = (dice >> 16 & 255) / 127.f - 1, .held = dice >> 24 & 1 ? Y : dice >> 25 & 3 ? B : 0};
            c.hit = i % 97 == 0 ? A | X : 0;
            step(&t, c), sane();
        }
        assert(t.p.hp > 0 && valid(&t.p));
    }
    start(WINDS_ASKED, HOP_HILL); // And you can always go home
    upWith(KIND_PARCEL);
    for (int i = 0; i < HOME_HOLD + 2 && t.page == ROUND_PAGE; i++)
        step(&t, (Cmd){.held = DOWN});
    assert(t.page == PLAY && t.p.area == HOP_HILL && !occupied(&t, HOP_HILL, t.p.x, t.p.z, .32f));
    // There's no way into the fog
    start(WINDS_ASKED, HOP_HILL);
    upWith(KIND_PARCEL);
    t.winds.x = windGoals[GO_CUPBOARD].x, t.winds.y = windGoals[GO_CUPBOARD].y, t.winds.z = windGoals[GO_CUPBOARD].z - 4;
    step(&t, (Cmd){0});
    assert(t.page == ROUND_PAGE && t.winds.foggy);
    // And somebody's got to mind the eggs
    upWith(KIND_PARCEL);
    t.page = PLAY;
    at(WIND_BOARD);
    t.winds.pick = KIND_BLUEBELL;
    step(&t, (Cmd){.hit = A});
    assert(t.page == WING_PAGE && !flyerAsks(&t.p, KIND_BLUEBELL));
    puts("PASS by hand, upside down, and always home in time");
}
static void cupboard(void) {
    start(WINDS_ASKED | EVERY_LABEL, AIRING);
    assert(valid(&t.p) && !windSiteOpen(&t.p, ODDS_DRAWER));
    at(FLANNEL), at(FLANNEL), at(HANKY);
    for (int i = 0; i < WIND_LABELS; i++) {
        at(AIR_DRAWER + i);
        assert(t.page == LABEL_PAGE && t.winds.drawer == i);
        for (int k = 0; k < WIND_LABELS && t.page == LABEL_PAGE && !t.winds.hung; k++) { // Every wrong one first
            const bool right = labelFor(i) == t.winds.card;
            step(&t, (Cmd){.hit = A});
            assert(right ? t.winds.hung : t.winds.fell && !(t.p.winds & LABEL_HUNG << i));
            if (!right)
                step(&t, (Cmd){.hit = RIGHT});
        }
        assert(t.p.winds & LABEL_HUNG << i && valid(&t.p));
        for (int k = 0; k < 61; k++)
            step(&t, (Cmd){0});
        assert(t.page == (i == WIND_LABELS - 1 ? TALK : PLAY));
    }
    readable(t.msg);
    assert(windChapter(&t.p)->task.site == AIR_DRAWER + 1 && windSiteOpen(&t.p, ODDS_DRAWER));
    for (int i = 0; i < AIR_DRAWERS; i++) {
        at(AIR_DRAWER + i);
        assert(skyPicked(&t.p) == SKY_FOGGY + i && valid(&t.p));
        Save p = t.p;
        p.area = FIELD, p.clock = 12960;
        const Weather w = weatherAt(&p);
        assert(i == 0 ? w.fog > .5f && w.rain == 0 : i == 1 ? w.cloud + w.rain + w.snow + w.fog == 0 : i == 2 ? w.snow > .5f && w.lying > .5f : i == 3 ? w.rain > .5f && w.snow == 0 : w.bow > .5f);
    }
    at(ODDS_DRAWER); // Shut it again
    assert(!skyPicked(&t.p) && t.p.winds & SKY_PICKED);
    at(AIR_DRAWER + 2);
    shutDrawers(&t.p);
    assert(!skyPicked(&t.p) && valid(&t.p));
    at(AIRING_OUT);
    assert(t.p.area == HOP_HILL && t.page == PLAY);
    at(PICNICKERS), at(PICNICKERS), at(PICNICKERS), at(WOBBLE), at(WOBBLE), at(WOBBLE);
    const int gold = t.p.gold;
    const char *said = windAsk(&t, IZZY_BARR);
    readable(said);
    assert(completed(&t.p, Q_WINDS) && t.p.gold == gold + 90 && !windAsk(&t, IZZY_BARR) && valid(&t.p));
    start(WINDS_ASKED | LABEL_GOT << BLANKET_LABEL, AIRING); // With only some of them
    t.p.winds |= LABEL_GOT << HANKY_LABEL;
    for (int i = 0; i < WIND_LABELS; i++) {
        at(AIR_DRAWER + i);
        assert(t.page == (labelInHand(&t.p, labelFor(i)) || windLabels(&t.p) ? LABEL_PAGE : TALK));
    }
    puts("PASS four labels, five drawers and half a rainbow");
}
static void keeping(void) {
    Save back;
    const unsigned all = WINDS_ASKED | EVERY_LABEL | GEESE_BEATEN | EVERY_HOOK | SKY_PICKED | WINDS_TOLD | SKY_SNOWY * SKY_TODAY | ON_CINDER * LAST_FLYER;
    start(all, FIELD);
    const Save kept = safeProfile(&t);
    assert(writeSave(1, &kept) && load(1, &back) > 0 && back.winds == all);
    static const unsigned bad[] = {LABEL_GOT, WINDS_ASKED | GEESE_BEATEN, WINDS_ASKED | LABEL_HUNG, WINDS_ASKED | EVERY_LABEL | SKY_PICKED, WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | WINDS_TOLD, WINDS_ASKED | SKY_TODAY, WINDS_ASKED | 7 * LAST_FLYER, WINDS_ASKED | KIND_BLUEBELL * LAST_FLYER, WIND_BITS, WIND_BITS + 1u};
    for (int i = 0; i < COUNT(bad); i++) {
        back.winds = bad[i];
        assert(!validWinds(&back));
    }
    back.winds = WINDS_ASKED, back.area = AIRING; // Nobody's in there who can't be
    assert(!validWinds(&back));
}
void wingsChecks(void) {
    asking();
    flying();
    hands();
    cupboard();
    keeping();
}

// All of it, for real
static void shut(void) {
    for (int i = 0; i < 6 && g.page != PLAY; i++)
        press(g.page == TALK ? A : B);
    assert(g.page == PLAY);
}
static void goTo(int goal, const char *name, int when) { // The first part's by hand
    while (g.winds.goal != goal)
        press(RIGHT);
    for (int n = 0; g.page == ROUND_PAGE && !(goal < WIND_LABELS && g.p.winds & LABEL_GOT << goal); n++) {
        assert(n < 60 * 90);
        if (name && (goal == GO_RACE ? g.winds.racing && g.winds.ring == when : g.winds.hold == when))
            mark(name), name = NULL;
        cmd(n < 150 ? byHand(&g) : (Cmd){.hit = n == 150 ? UP : 0});
    }
    assert(!name);
}
void wingsWalk(void) {
    assert(windsOpen(&g.p) && !g.p.winds);
    shut();
    oldRoadHome();
    ringFor(farStopOf(FIELD));
    catchUp(IZZY_BARR);
    press(A);
    assert(g.p.winds == WINDS_ASKED);
    pauseSteps(50);
    mark("itSaysStuck");
    shut();
    upHopHill();
    travelTo(WIND_BOARD);
    press(A);
    assert(g.page == WING_PAGE);
    press(LEFT);
    pauseSteps(20);
    mark("practicingOnTheHill");
    press(RIGHT), press(RIGHT), press(RIGHT), press(RIGHT);
    pauseSteps(20);
    mark("mindTheLeaves");
    press(A);
    assert(g.page == ROUND_PAGE);
    pauseSteps(100);
    mark("onTopOfAllTheCloud");
    goTo(GO_RACE, "nobodyToldTheGeese", 4);
    pauseSteps(90);
    goTo(GO_BLANKET, "twoHedgehogsAndAPicnic", 20);
    press(X);
    pauseSteps(LOOP_TICKS / 2);
    mark("rightOverTheTop");
    pauseSteps(LOOP_TICKS);
    goTo(GO_GOOSE, "notLooking", 20);
    goTo(GO_HANKY, "somebodyLittleCrying", 20);
    pauseSteps(60);
    mark("fourLabels");
    goTo(GO_CUPBOARD, NULL, 0);
    assert(g.p.area == AIRING);
    strollTo(FLANNEL);
    press(A);
    pauseSteps(50);
    mark("mindTheDrawers");
    shut();
    for (int i = 0; i < WIND_LABELS; i++) {
        strollTo(AIR_DRAWER + i);
        press(A);
        assert(g.page == LABEL_PAGE);
        if (i == 0) { // A wrong one
            press(A);
            pauseSteps(16);
            mark("veryPoliteAboutIt");
        }
        while (g.winds.card != labelFor(i))
            press(RIGHT);
        press(A);
        pauseSteps(70);
    }
    assert(g.page == TALK && (g.p.winds & EVERY_HOOK) == EVERY_HOOK);
    shut();
    strollTo(HANKY);
    press(A);
    pauseSteps(50);
    mark("onlyABitOfRain");
    shut();
    strollTo(ODDS_DRAWER);
    press(A);
    pauseSteps(50);
    mark("halfARainbow");
    shut();
    strollTo(AIR_DRAWER + 2);
    press(A);
    pauseSteps(50);
    assert(skyPicked(&g.p) == SKY_SNOWY);
    shut();
    strollTo(AIRING_OUT);
    press(A);
    assert(g.p.area == HOP_HILL);
    pauseSteps(20);
    travelTo(WOBBLE);
    press(A);
    pauseSteps(50);
    mark("allTheSameHeight");
    shut();
    travelTo(PICNICKERS);
    press(A);
    pauseSteps(50);
    mark("wouldYouLikeASandwich");
    shut();
    oldRoadHome();
    ringFor(farStopOf(FIELD));
    pauseSteps(60);
    mark("snowInWhateverMonthItIs");
    catchUp(IZZY_BARR);
    press(A);
    assert(completed(&g.p, Q_WINDS));
    pauseSteps(50);
    mark("itWasACupboard");
    shut();
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.winds == g.p.winds);
    puts("PASS four labels, one race and all the weather there is");
}
