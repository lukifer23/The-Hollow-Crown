#include "conversations.h"
#include "dragonroads.h"
#include <stdlib.h>
#include <string.h>

// A storm on a mountain, and five squalls round it. Every one of them can be
// broken, or ridden out, and either will do. It's meant to be hard. It isn't
// meant to be unfair.
static Game t;
static const unsigned allWinds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD;
static int mode = 1;
static void start(unsigned bits, int area) {
    Save p = beforeCrosswinds();
    p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL | GROWN_UP, p.post = POST_BITS, p.warm = WARM_BITS, p.kinds = KIND_BITS, p.winds = allWinds, p.peak = bits, p.sunrises = 1;
    p.area = area, p.x = area == HOP_HILL ? 4.4f : 0, p.z = area == HOP_HILL ? 3.4f : area == AIRING ? -3.2f : 0, p.yaw = 0;
    const Save want = p;
    t = (Game){.p = p, .opt = {.mode = mode}};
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
static void upThere(unsigned bits, int who) {
    start(bits, HOP_HILL);
    leaveHill(&t);
    t.p.winds = (t.p.winds & ~(7u * LAST_FLYER)) | (unsigned)who * LAST_FLYER;
    enterPeak(&t);
    assert(t.page == ROUND_PAGE && t.winds.peak.here && valid(&t.p));
}
static void sane(void) {
    const WindTrip *w = &t.winds;
    assert(isfinite(w->x + w->y + w->z + w->yaw + w->speed) && dist(w->x, w->z) < PEAK_WIDE + 1 && w->y > .5f && w->y <= ROUND_TOP && w->peak.pips >= 0 && w->peak.pips <= PATIENCE);
    if (t.page == ROUND_PAGE && !(t.p.peak & BOOM_CALM && w->y > 28) && dist(w->x - boomHome[0], w->z - boomHome[2]) < peakWall(w->y) - 3.5f) { // Nobody's inside anybody
        fprintf(stderr, "in the rock at %.1f %.1f %.1f, %.1f\n", w->x, w->y, w->z, peakWall(w->y));
        abort();
    }
}
static void asking(void) {
    start(0, FIELD);
    t.p.winds = WINDS_ASKED;
    assert(!peakOpen(&t.p) && !peakAsk(&t, INNKEEPER) && peakTask(&t.p, Q_PEAK));
    t.p.peak = PEAK_ASKED;
    assert(!validPeak(&t.p));
    start(0, FIELD);
    assert(peakOpen(&t.p) && peakChapter(&t.p)->task.site == INNKEEPER && !peakAsk(&t, SMITH) && !goalOpen(&t.p, GO_PEAK));
    const char *said = peakAsk(&t, INNKEEPER);
    assert(said && t.p.peak == PEAK_ASKED && t.p.tracked == Q_PEAK && !peakAsk(&t, INNKEEPER) && valid(&t.p) && goalOpen(&t.p, GO_PEAK));
    readable(said);
    for (int i = 0; i < MUTTERS; i++) {
        char line[200];
        const char *const all[] = {mutters[i].cross, mutters[i].better, mutters[i].puffed};
        for (int k = 0; k < 3; k++) {
            snprintf(line, sizeof line, "%s   /   %s", mutters[i].name, all[k]);
            assert(strlen(line) < 118);
            readable(line);
        }
    }
    // They'll fly you all the way there from the hill
    start(PEAK_ASKED, HOP_HILL);
    leaveHill(&t);
    assert(t.winds.goal == GO_PEAK);
    step(&t, (Cmd){.hit = UP});
    int n = 0;
    for (; n < 60 * 90 && !t.winds.peak.here; n++)
        step(&t, (Cmd){0});
    assert(t.winds.peak.here && t.p.peak & SAW_PEAK && t.page == ROUND_PAGE);
    puts("PASS there's a storm in the north, and your dragon knows the way");
}
static Cmd headFor(WindSpot s, float stop, float slow) {
    const WindTrip *w = &t.winds;
    const float turn = remainderf(atan2f(s.x - w->x, s.z - w->z) - w->yaw, 2 * PI), far = dist(s.x - w->x, s.z - w->z), up = s.y - w->y;
    Cmd c = {.x = clamp(3 * turn, -1, 1), .z = far < slow ? clamp((far - stop) * .25f - .7f, -.75f, 1) : fabsf(turn) > 1 ? 0 : 1};
    c.held = up > 1.2f ? Y : up < -1.2f ? B : 0;
    return c;
}
static Cmd toIt(bool listen) { // Somebody with a stick
    return headFor(goalSpot(&t), listen ? 4 : 10, listen ? 14 : 18);
}
static int settle(int who, bool kindly, bool sitBack) { // All five, whichever way you like
    upThere(PEAK_ASKED, who);
    int n = 0, went = 0;
    for (; n < 60 * 420 && (t.p.peak & EVERY_MUTTER) != EVERY_MUTTER; n++) {
        if (t.page != ROUND_PAGE) { // Down to the hill for a rest, and back again. Everything's kept
            const unsigned kept = t.p.peak;
            assert(t.page == PLAY && t.p.area == HOP_HILL && valid(&t.p) && t.p.hp > 0);
            went++;
            leaveHill(&t), enterPeak(&t);
            assert(t.p.peak == kept);
        }
        Cmd c = sitBack && t.winds.steer ? (Cmd){0} : sitBack ? (Cmd){.hit = UP} : toIt(kindly);
        if (!kindly && n % 24 == 0)
            c.hit |= A;
        step(&t, c);
        if (t.page == ROUND_PAGE)
            sane();
    }
    if ((t.p.peak & EVERY_MUTTER) != EVERY_MUTTER) {
        fprintf(stderr, "%s, %s: only %d, gone home %d times, at %.1f %.1f %.1f for %d\n", flyers[who].name, kindly ? "steady" : "breathing", muttersDone(&t.p), went, t.winds.x, t.winds.y, t.winds.z, t.winds.peak.goal);
        abort();
    }
    assert((t.p.peak / MUTTER_KINDLY & 31) == (kindly ? 31u : 0u) && valid(&t.p));
    return n / 60 + 1000 * went;
}
static void moods(void) {
    for (int who = 0; who < WIND_FLYERS * 3; who++) {
        mode = who / WIND_FLYERS;
        const int a = settle(who % WIND_FLYERS, true, false), b = settle(who % WIND_FLYERS, false, false), c = settle(who % WIND_FLYERS, true, true);
        printf("%-9s %d   steady %d s, home %d times. breathing %d s, home %d. sitting back %d s, home %d\n", flyers[who % WIND_FLYERS].name, mode, a % 1000, a / 1000, b % 1000, b / 1000, c % 1000, c / 1000);
        assert(a < 1000 * (2 + mode) && b < 1000 * (2 + mode) && c < 1000 * (2 + mode));
    }
    mode = 1;
    upThere(PEAK_ASKED, 0); // It stings, and you go home. That's all it does
    t.p.peak |= EVERY_MUTTER;
    const Save before = t.p;
    t.p.peak = PEAK_ASKED | SAW_PEAK;
    for (int n = 0; n < 60 * 240 && t.page == ROUND_PAGE; n++) {
        const WindSpot s = mutterAt(&t, 0, NULL);
        t.winds.x = s.x + 14, t.winds.y = s.y, t.winds.z = s.z;
        step(&t, (Cmd){0});
    }
    assert(t.page == PLAY && t.p.area == HOP_HILL && t.p.hp == before.hp && t.p.gold == before.gold && !occupied(&t, HOP_HILL, t.p.x, t.p.z, .32f));
    puts("PASS five squalls, either way, every dragon, at every difficulty");
}
static void thunder(void) {
    // Everybody's got to be able to win it, and to get out of the way
    for (int turn_ = 0; turn_ < WIND_FLYERS * 3; turn_++) {
        const int who = turn_ % WIND_FLYERS;
        mode = turn_ / WIND_FLYERS;
        upThere(PEAK_ASKED | SAW_PEAK | EVERY_MUTTER, who);
        bool two = false;
        assert(t.winds.peak.goal == AT_BOOM);
        int n = 0, went = 0;
        for (; n < 60 * 300 && !(t.p.peak & BOOM_CALM); n++) {
            if (t.page != ROUND_PAGE)
                went++, leaveHill(&t), enterPeak(&t);
            const float d = dist(t.winds.x - boomHome[0], t.winds.z - boomHome[2]), turn = remainderf(atan2f(boomHome[0] - t.winds.x, boomHome[2] - t.winds.z) - t.winds.yaw, 2 * PI);
            const PeakTrip *k = &t.winds.peak;
            Cmd c = {.x = clamp(3 * turn, -1, 1), .z = d > 30 ? 1 : d < 20 ? -.9f : .1f};
            const float want = k->act == BOOM_REST ? boomHome[1] + 3 : boomRings(&t) > 1 ? boomHome[1] - 3 : boomHome[1] + 9; // Up out of the way. When there are two, down
            two |= boomRings(&t) > 1 && boomRing(k, 1) > 0;
            if (k->bolt && dist(k->boltX - t.winds.x, k->boltZ - t.winds.z) < BOLT_WIDE + 2) // Not there
                c.x = 1, c.z = 1;
            c.held = t.winds.y < want - 1 ? Y : t.winds.y > want + 1 ? B : 0;
            if (k->act == BOOM_REST && n % 30 == 0 && d < 36 && fabsf(turn) < .4f)
                c.hit = A;
            step(&t, c);
        }
        printf("%-9s %d   Dudgeon in %d s, home %d times\n", flyers[who].name, mode, n / 60, went);
        assert(two == (mode > 0));
        if (!(t.p.peak & BOOM_CALM) || t.p.peak & BOOM_KINDLY || went > 1 + mode) {
            fprintf(stderr, "%s and Dudgeon: %d, home %d times, round %d\n", flyers[who].name, t.p.peak, went, t.winds.peak.round);
            abort();
        }
        assert(valid(&t.p) && peakGoalOpen(&t.p, AT_PEAK_HOME));
    }
    mode = 1;
    for (int k = 0; k < 3; k++) { // Lightning always says where first, and stays there. If you don't move, it'll get you
        mode = k;
        upThere(PEAK_ASKED | SAW_PEAK | MUTTER_DONE * 3, KIND_RUSTY);
        PeakTrip *q = &t.winds.peak;
        int glowed = 0, hits = 0;
        for (int n = 0; n < 60 * 40 && t.page == ROUND_PAGE; n++) {
            const int pips = q->pips, was = q->bolt;
            t.winds.x = q->bolt ? q->boltX : 0, t.winds.z = q->bolt ? q->boltZ : -60, t.winds.y = 15, t.winds.speed = 0;
            step(&t, (Cmd){.z = -.75f});
            glowed = was && q->bolt ? glowed + 1 : 0;
            if (q->pips < pips && q->by == BY_BOLT)
                assert(was >= boltWarns(&t) - 1 && boltWarns(&t) >= 60), hits++;
        }
        assert(hits >= 2);
        upThere(PEAK_ASKED | SAW_PEAK | MUTTER_DONE, KIND_RUSTY); // And not till there's two gone
        for (int n = 0; n < 60 * 20 && t.page == ROUND_PAGE; n++)
            step(&t, (Cmd){.x = 1, .z = -.4f}), assert(!t.winds.peak.bolt);
    }
    mode = 1;
    // Counting. Get every one of them wrong first
    upThere(PEAK_ASKED | SAW_PEAK | EVERY_MUTTER, KIND_BLUEBELL);
    step(&t, (Cmd){.hit = UP});
    for (int n = 0; n < 60 * 120 && t.page == ROUND_PAGE; n++)
        step(&t, (Cmd){0});
    assert(t.page == COUNT_PAGE);
    for (int go = 0; go < COUNTS; go++) {
        assert(t.winds.peak.go == go);
        for (int tries = 0; tries < 2; tries++) {
            for (int n = 0; n < countLasts(go); n++)
                step(&t, (Cmd){.hit = n % 5 ? 0 : A}); // Nobody can answer too early
            assert(t.winds.peak.beat == countLasts(go) && !t.winds.peak.right);
            const int want = tries ? countFor(go) : countFor(go) % COUNT_MOST + 1;
            while (t.winds.peak.say != want)
                step(&t, (Cmd){.hit = RIGHT});
            step(&t, (Cmd){.hit = A});
            assert(tries ? t.winds.peak.right : t.winds.peak.nearly && !t.winds.peak.beat);
        }
        while (t.page == COUNT_PAGE && t.winds.peak.right)
            step(&t, (Cmd){0});
    }
    assert(t.page == ROUND_PAGE && t.p.peak & BOOM_CALM && t.p.peak & BOOM_KINDLY && valid(&t.p));
    for (int n = 0; n < 400; n++) { // It doesn't start all over again
        step(&t, (Cmd){.z = -.75f});
        assert(t.page == ROUND_PAGE);
    }
    step(&t, (Cmd){.hit = UP}); // And home, without lifting a finger
    for (int n = 0; n < 60 * 90 && t.page == ROUND_PAGE; n++)
        step(&t, (Cmd){0});
    assert(t.page == PLAY && t.p.area == HOP_HILL && !t.winds.peak.here);
    upThere(PEAK_ASKED | SAW_PEAK | EVERY_MUTTER, KIND_PARCEL); // You don't have to count if you'd rather not
    t.page = COUNT_PAGE;
    step(&t, (Cmd){.hit = B});
    assert(t.page == ROUND_PAGE && !(t.p.peak & BOOM_CALM));
    unsigned dice = 11; // Whatever anybody presses
    for (int k = 0; k < 30; k++) {
        upThere(PEAK_ASKED | SAW_PEAK | (k % 2 ? EVERY_MUTTER : 0), k % WIND_FLYERS);
        Cmd c = {0};
        for (int i = 0; i < 4000 && (t.page == ROUND_PAGE || t.page == COUNT_PAGE); i++) {
            dice = dice * 1664525 + 1013904223;
            if (i % 40 == 0)
                c = (Cmd){.x = (dice >> 8 & 255) / 127.f - 1, .z = (dice >> 16 & 255) / 127.f - 1, .held = dice >> 24 & 1 ? Y : dice >> 25 & 3 ? B : 0};
            c.hit = i % 31 == 0 ? 1u << (dice >> 5) % 10 : 0;
            step(&t, c), sane();
        }
        assert(t.p.hp > 0 && valid(&t.p));
    }
    puts("PASS Dudgeon, by breath and by counting, and lightning you can see coming");
}
static void at(int site) {
    const Site s = sites[site];
    t.p.area = s.area, t.p.x = s.x, t.p.z = s.z, t.page = PLAY;
    if (!windSiteOpen(&t.p, site) || occupied(&t, s.area, s.x, s.z, .32f) || solid(s.area, s.x, s.z, .32f))
        fprintf(stderr, "%s: %d %d %d\n", s.name, windSiteOpen(&t.p, site), occupied(&t, s.area, s.x, s.z, .32f), solid(s.area, s.x, s.z, .32f));
    assert(windSiteOpen(&t.p, site) && !occupied(&t, s.area, s.x, s.z, .32f) && !solid(s.area, s.x, s.z, .32f));
    interact(&t, site);
    assert(t.page == TALK);
    readable(t.msg);
}
static void after(void) {
    start(PEAK_BITS & ~PEAK_TOLD, HOP_HILL);
    for (int i = 0; i < 4; i++)
        at(MUTTER_FOLK);
    assert(!windSiteOpen(&t.p, BOOM_BOX));
    t.p.peak = PEAK_ASKED; // The post's there to be read before you go
    t.p.clock = 12960, t.p.area = FIELD;
    assert(windSiteOpen(&t.p, MUTTER_FOLK) && weatherAt(&t.p).wind > .8f && weatherAt(&t.p).cloud > .6f);
    for (int i = 0; i < 4; i++)
        at(MUTTER_FOLK);
    t.p.peak = 0;
    assert(!windSiteOpen(&t.p, MUTTER_FOLK));
    t.p.peak = PEAK_BITS & ~PEAK_TOLD;
    const int gold = t.p.gold;
    const char *said = peakAsk(&t, INNKEEPER);
    readable(said);
    assert(completed(&t.p, Q_PEAK) && t.p.gold == gold + 100 && !peakAsk(&t, INNKEEPER) && valid(&t.p));
    for (int i = 0; i < 6; i++)
        at(MUTTER_FOLK);
    at(BOOM_BOX);
    assert(skyPicked(&t.p) == SKY_STORMY && valid(&t.p));
    Save p = t.p;
    p.area = FIELD, p.clock = 12960;
    const Weather w = weatherAt(&p);
    assert(w.rumble > .5f && w.rain > .5f);
    at(BOOM_BOX); // And back in, till next time
    assert(!skyPicked(&t.p) && valid(&t.p));
    Save back;
    const Save kept = safeProfile(&t);
    assert(writeSave(1, &kept) && load(1, &back) > 0 && back.peak == t.p.peak);
    static const unsigned bad[] = {SAW_PEAK, PEAK_ASKED | MUTTER_DONE, PEAK_ASKED | SAW_PEAK | MUTTER_KINDLY, PEAK_ASKED | SAW_PEAK | BOOM_CALM, PEAK_ASKED | SAW_PEAK | EVERY_MUTTER | BOOM_KINDLY, PEAK_ASKED | SAW_PEAK | EVERY_MUTTER | PEAK_TOLD, PEAK_BITS + 1};
    for (int i = 0; i < COUNT(bad); i++) {
        back.peak = bad[i];
        assert(!validPeak(&back));
    }
    back.peak = PEAK_BITS & ~PEAK_TOLD, back.winds = allWinds | SKY_STORMY * SKY_TODAY; // It's not in the box yet
    assert(!valid(&back));
    puts("PASS a post with your name on it, and what's left in a hatbox");
}
static int inFlight(const PeakTrip *k, int from) {
    int count = 0;
    for (int n = 0; n < HAILSTONES; n++) {
        const Flying *q = k->hail+n;
        if (q->left) {
            assert(isfinite(q->x+q->y+q->z+q->u+q->v+q->w));
            if (k->source[n] == from)
                count++;
        }
    }
    return count;
}
static void patterns(void) {
    WindTrip *w = &t.winds;
    PeakTrip *k = &w->peak;
    for (mode = 0; mode < 3; mode++)
        for (int i = 0; i < MUTTERS; i++) {
            upThere(PEAK_ASKED | SAW_PEAK, KIND_RUSTY);
            assert(!peakGoalOpen(&t.p, -1) && !peakGoalOpen(&t.p, PEAK_GOALS));
            const WindSpot s = mutterAt(&t, i, NULL), q = quietAir(&t, i);
            assert(q.y > peakFloor(q.x,q.z) && q.y < ROUND_TOP);
            w->x = s.x, w->y = s.y, w->z = s.z, w->speed = 12;
            k->wait[i] = 1;
            peakTick(&t); // Flying straight through its centre. No point-blank shot.
            assert(!inFlight(k,i) && !k->aim[i].ticks && !w->near);
            w->z -= 17;
            peakTick(&t);
            assert(k->aim[i].ticks >= 60 && k->aim[i].z == w->z);
            int count = 0;
            const float target = w->x;
            w->x += 5; // Move clear. The warning must stay where it was.
            while (k->aim[i].ticks) {
                assert(k->aim[i].x == target && t.page == ROUND_PAGE);
                if (count < squallWarns(&t))
                    assert(!inFlight(k,i));
                else
                    assert(i == TATTER_TWIST && inFlight(k,i) == 1);
                peakTick(&t);
                count++;
            }
            const int numbers[] = {1, 2, 3, 3, 3};
            assert(inFlight(k,i) == numbers[i] && k->pips == PATIENCE);
            if (i == RAKE_TILES || i == HARROW_ICE)
                assert(k->hail[0].u > 0 && k->hail[numbers[i]-1].u < 0);
            if (i == FLINT_SPARK)
                assert(k->hail[0].v < k->hail[1].v && k->hail[1].v < k->hail[2].v);
            w->x = q.x, w->y = q.y, w->z = q.z, w->speed = 0;
            for (int n = 0; n < 3*STEADY_FOR; n++)
                peakTick(&t);
            assert(t.p.peak & (unsigned)MUTTER_KINDLY << i);
            assert(!inFlight(k,i) && k->pips == PATIENCE);
        }
    mode = 1;
    upThere(PEAK_ASKED | SAW_PEAK, KIND_FIZZ);
    w->x = boomHome[0], w->z = boomHome[2], w->y = 31;
    for (int n = 0; n < 35; n++)
        peakTick(&t);
    sane();
    // A change of mind has no lasting cost. One breath, a full rest,
    // then listen. Start the next one quietly and switch to action.
    upThere(PEAK_ASKED | SAW_PEAK, KIND_FIZZ);
    WindSpot q = quietAir(&t, HOWL_WIND);
    w->x = q.x, w->y = q.y, w->z = q.z, w->speed = 0;
    peakSteer(&t, (Cmd){.hit = A});
    assert(k->riled == RILED_FOR);
    for (int n = 0; n < RILED_FOR + 3*STEADY_FOR; n++) {
        w->x = q.x, w->y = q.y, w->z = q.z;
        peakTick(&t);
    }
    assert(t.p.peak & MUTTER_KINDLY);
    q = quietAir(&t, RAKE_TILES);
    w->x = q.x, w->y = q.y, w->z = q.z;
    for (int n = 0; n < STEADY_FOR; n++)
        peakTick(&t);
    assert(w->hold == STEADY_FOR);
    peakSteer(&t, (Cmd){.hit = A});
    assert(!w->hold && k->riled && !(t.p.peak & (MUTTER_DONE << RAKE_TILES)));
    puts("PASS five different warnings and attacks, shelter, centre, retreat and changing course");
}
void peakChecks(void) {
    asking();
    patterns();
    moods();
    thunder();
    after();
}

// All of it, for real
static void shut(void) {
    for (int i = 0; i < 6 && g.page != PLAY; i++)
        press(g.page == TALK ? A : B);
    assert(g.page == PLAY);
}
static Cmd near(bool listen, const WindSpot *spot) { // The same hands
    const Game mine = t;
    t.p = g.p, t.winds = g.winds, t.poseTime = g.poseTime, t.page = g.page;
    const Cmd c = spot ? headFor(*spot, 1, 14) : toIt(listen);
    t = mine;
    return c;
}
void peakWalk(void) {
    assert(peakOpen(&g.p) && !g.p.peak);
    shut();
    catchUp(INNKEEPER);
    press(A);
    assert(g.p.peak == PEAK_ASKED);
    pauseSteps(50);
    mark("sixDays");
    shut();
    upHopHill();
    travelTo(MUTTER_FOLK);
    press(A);
    pauseSteps(50);
    mark("theStormPost");
    shut();
    travelTo(WIND_BOARD);
    press(A);
    assert(g.page == WING_PAGE);
    press(A);
    assert(g.page == ROUND_PAGE && g.winds.goal == GO_PEAK);
    pauseSteps(30);
    press(UP);
    for (int n = 0; !g.winds.peak.here; n++) {
        assert(n < 60 * 60);
        const WindSpot s = windGoals[GO_PEAK];
        if (dist(s.x - g.winds.x, s.z - g.winds.z) < 50 && g.winds.goal == GO_PEAK) {
            mark("overTheRound");
            while (!g.winds.peak.here)
                pauseSteps(1);
            break;
        }
        pauseSteps(1);
    }
    pauseSteps(130);
    mark("fiveSqualls");
    bool iced = false;
    for (int i = 0; i < MUTTERS; i++) { // Three to ride out, and two to break
        const bool listen = i != 1 && i != 3;
        bool shown = i > 1;
        while (g.winds.peak.goal != i)
            press(RIGHT);
        for (int n = 0; !(g.p.peak & (unsigned)MUTTER_DONE << i); n++) {
            assert(n < 60 * 120 && g.page == ROUND_PAGE);
            if (!shown && (listen ? g.winds.hold == 90 : g.winds.peak.hurt[i] == 2)) {
                shown = true;
                if (i == 0)
                    mark("holdSteady");
                if (i == 1)
                    mark("tilesGoingRound");
            }
            for (int k = 0; k < HAILSTONES && !iced; k++) {
                const Flying *q = g.winds.peak.hail + k;
                const float ahead = (q->x - g.winds.x) * sinf(g.winds.yaw) + (q->z - g.winds.z) * cosf(g.winds.yaw);
                if (q->left && ahead > 3.5f && ahead < 7)
                    iced = true, mark("hail");
            }
            Cmd c = near(listen, NULL);
            if (i == HARROW_ICE && !iced) {
                // Pause outside the quiet air to see the warning and the
                // actual wall of hail. Then climb into shelter.
                const Game mine = t;
                t.p = g.p, t.winds = g.winds, t.poseTime = g.poseTime, t.page = g.page;
                c = headFor(mutterAt(&g, i, NULL), 17, 22);
                t = mine;
            }
            if (!listen && n % 40 == 39)
                c.hit = A;
            cmd(c);
        }
        assert(shown);
    }
    assert(iced);
    pauseSteps(150);
    mark("darkestJustBefore");
    assert(g.winds.peak.goal == AT_BOOM);
    bool seen = false, breath = false, there = false;
    const WindSpot wait = {-3, boomHome[1] + 9, boomHome[2] - 27};
    for (int n = 0; g.page == ROUND_PAGE; n++) { // Up out of the way till he's had his turn, and then in close
        assert(n < 60 * 120);
        const PeakTrip *k = &g.winds.peak;
        Cmd c = near(true, there ? NULL : &wait);
        if (!there && dist(g.winds.x - wait.x, g.winds.z - wait.z) < 7)
            there = true;
        if (there && (!breath || k->act != BOOM_REST)) {
            const float turn = remainderf(atan2f(boomHome[0] - g.winds.x, boomHome[2] - g.winds.z) - g.winds.yaw, 2 * PI);
            c = (Cmd){.x = clamp(3 * turn, -1, 1), .z = -.75f, .held = g.winds.y < wait.y - 1 ? Y : 0};
            if (!seen && fabsf(turn) < .15f && k->act == BOOM_REST)
                seen = true, mark("dudgeon");
            if (seen && !breath && k->act == BOOM_GATHER && k->clock == 80)
                breath = true, mark("itsClosing");
        }
        cmd(c);
    }
    assert(g.page == COUNT_PAGE && seen && breath);
    for (int go = 0; go < COUNTS; go++) {
        while (g.winds.peak.beat < countLasts(go)) {
            if (go == 0 && g.winds.peak.beat == COUNT_FLASH + 4 * COUNT_BEAT + 40)
                mark("fromTheFlash");
            pauseSteps(1);
        }
        while (g.winds.peak.say != countFor(go))
            press(RIGHT);
        if (go == 0)
            mark("howManyBeats");
        press(A);
        pauseSteps(40);
        if (go == COUNTS - 1)
            mark("rightOverhead");
        while (g.page == COUNT_PAGE && g.winds.peak.right)
            pauseSteps(1);
    }
    assert(g.p.peak & BOOM_KINDLY && g.page == ROUND_PAGE);
    pauseSteps(300);
    mark("itLetsGo");
    press(UP);
    while (g.page == ROUND_PAGE)
        pauseSteps(1);
    assert(g.p.area == HOP_HILL);
    pauseSteps(20);
    oldRoadHome();
    ringFor(farStopOf(FIELD));
    catchUp(INNKEEPER);
    press(A);
    assert(completed(&g.p, Q_PEAK));
    pauseSteps(50);
    mark("neverTouchedUs");
    shut();
    upHopHill();
    travelTo(MUTTER_FOLK);
    press(A);
    pauseSteps(50);
    mark("threeHundredYearsBelow");
    shut();
    travelTo(WIND_BOARD);
    press(A);
    press(A);
    while (g.winds.goal != GO_CUPBOARD)
        press(RIGHT);
    press(UP);
    while (g.page == ROUND_PAGE)
        pauseSteps(1);
    assert(g.p.area == AIRING);
    strollTo(BOOM_BOX);
    press(A);
    pauseSteps(50);
    mark("whatWasLeft");
    assert(skyPicked(&g.p) == SKY_STORMY);
    shut();
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.peak == g.p.peak);
    puts("PASS five squalls, Dudgeon, and every roof still on");
}
