#include "conversations.h"
#include "dragonroads.h"
#include "warmview.h"
#include <stdlib.h>
#include <string.h>

// Three baths, five eggs, one very small class, and a letter that got there first.
static Game t;
static const unsigned settled = GOT_REPLY | SAW_WARM | MET_SCORCH | POOLS_RIGHT | EVERY_NEST | EVERY_CLASS;
static void start(unsigned bits, int area) {
    Save p = beforeCrosswinds();
    p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP, p.post = POST_BITS, p.warm = bits, p.kinds = p.winds = p.peak = 0;
    p.area = area, p.x = 0, p.z = area == WARM_ROCK ? -15.6f : area == OLD_ROAD ? 27.5f : 0, p.yaw = 0;
    const Save want = p;
    t = (Game){.p = p, .opt = {.mode = 1}};
    resume(&t, t.p);
    t.p.area = want.area, t.p.x = want.x, t.p.z = want.z, t.page = PLAY;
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
    const Site s = liveSite(&t, site);
    t.p.area = s.area, t.p.x = s.x, t.p.z = s.z, t.page = PLAY;
    assert(warmSiteOpen(&t.p, site));
    interact(&t, site);
    if (t.page == TALK)
        readable(t.msg);
}
static void gettingThere(void) {
    start(0, FIELD);
    assert(warmOpen(&t.p) && warmChapter(&t.p)->task.site == JOSS && !warmSiteOpen(&t.p, WARM_RIDE) && !warmLetter(&t, WICK));
    // Seed 1341, moment 113, copy 4 used to open at Warm Rock without
    // the letter. Speaking to Nan then produced MET_SCORCH alone.
    Save moved = t.p;
    moved.area = WARM_ROCK;
    moved.x = 0;
    moved.z = 0;
    assert(!valid(&moved) && !validWarm(&moved));
    moved.warm = GOT_REPLY;
    assert(!valid(&moved) && !validWarm(&moved));
    moved.warm |= SAW_WARM;
    assert(validWarm(&moved));
    moved.warm = 0;
    moved.area = OLD_ROAD;
    moved.post = ASKED_POST | SAW_OFFICE | MET_SORTER | SORTED_POST;
    assert(!validPost(&moved));
    moved.post |= SAW_OLD_ROAD;
    assert(validPost(&moved));
    moved.area = SORTING_ROOM;
    moved.post = ASKED_POST;
    assert(!validPost(&moved));
    moved.post |= SAW_OFFICE;
    assert(validPost(&moved));
    moved.area = HOP_HILL;
    moved.post = moved.hop = 0;
    assert(!validHop(&moved));
    moved.hop = SAW_HILL;
    assert(validHop(&moved));
    const char *said = warmLetter(&t, JOSS);
    assert(said && t.p.warm == GOT_REPLY && t.p.tracked == Q_WARM && !warmLetter(&t, JOSS));
    readable(said);
    assert(warmChapter(&t.p)->task.site == WARM_RIDE);
    at(WARM_RIDE);
    assert(t.p.area == WARM_ROCK && t.p.warm & SAW_WARM && valid(&t.p) && !occupied(&t, WARM_ROCK, t.p.x, t.p.z, .32f));
    // Somewhere to stand by all of it, whoever's at home
    for (int away = 0; away < 2; away++) {
        t.p.warm = away ? settled | READ_REPLY : settled;
        for (int i = WARM_HOME; i <= WARM_END; i++)
            if (occupied(&t, WARM_ROCK, sites[i].x, sites[i].z, .32f)) {
                fprintf(stderr, "%s is in the way\n", sites[i].name);
                abort();
            }
    }
    // Before the post, it's the post you want
    start(0, FIELD);
    t.p.post = 0;
    assert(!warmOpen(&t.p) && validWarm(&t.p) && warmTask(&t.p, Q_WARM));
    t.p.warm = GOT_REPLY;
    assert(!validWarm(&t.p));
    puts("PASS a letter for whoever lit the lamps, and somewhere to stand");
}
static void baths(void) {
    int ways = 0;
    for (int n = 0; n < 27; n++) {
        const WarmTrip w = {.tap = {n % 3, n / 3 % 3, n / 9}};
        int right = 0;
        for (int k = 0; k < WARM_POOLS; k++)
            right += poolWarmth(&w, k) == poolLikes[k];
        ways += right == WARM_POOLS;
        assert(n || right < WARM_POOLS);
    }
    assert(ways == 1);
    // Anybody who just keeps turning gets there in the end, like an odometer
    start(GOT_REPLY | SAW_WARM | MET_SCORCH, WARM_ROCK);
    int turns = 0;
    for (int a = 0; a < 3 && !(t.p.warm & POOLS_RIGHT); a++, at(POOL_TAP + 2), turns++)
        for (int b = 0; b < 3 && !(t.p.warm & POOLS_RIGHT); b++, at(POOL_TAP + 1), turns++)
            for (int c = 0; c < 3 && !(t.p.warm & POOLS_RIGHT); c++, turns++) {
                at(POOL_TAP);
                if (t.p.warm & POOLS_RIGHT)
                    goto done;
            }
done:
    assert(t.p.warm & POOLS_RIGHT && turns < 40 && !warmSiteOpen(&t.p, POOL_TAP) && warmSiteOpen(&t.p, SOAK_STEP));
    t.p.hp = 12;
    at(SOAK_STEP);
    assert(t.p.hp == 100 && t.p.warm & SOAKED && valid(&t.p));
    puts("PASS three baths, twenty seven ways, and one that's just right");
}
static void eggs(void) {
    start(GOT_REPLY | SAW_WARM | MET_SCORCH | POOLS_RIGHT, WARM_ROCK);
    for (int n = 0; n < WARM_NESTS; n++) {
        const int k = WARM_NESTS - 1 - n; // Any order you like
        readable(warmEggs[k].listens), readable(warmEggs[k].cozy);
        at(NEST_EGG + k);
        assert(t.page == NEST_PAGE && t.warm.egg == k);
        step(&t, (Cmd){.hit = B}); // Later's fine
        assert(t.page == PLAY && !(t.p.warm & (unsigned)NEST_COZY << k));
        at(NEST_EGG + k);
        for (int tries = 0; t.page == NEST_PAGE; tries++) {
            assert(tries < WARM_NESTS);
            step(&t, (Cmd){.hit = A});
            if (t.page == NEST_PAGE)
                step(&t, (Cmd){.hit = RIGHT});
        }
        assert(t.page == TALK && t.p.warm & (unsigned)NEST_COZY << k && valid(&t.p));
        t.page = PLAY;
        at(NEST_EGG + k); // And it's still nice to be asked
        assert(t.page == TALK);
    }
    assert(warmNest(&t.p) < 0);
    puts("PASS five eggs, five things they'd like, and a wrong one only rolls over");
}
static void school(void) {
    static const unsigned moves[WARM_MOVES] = {UP, LEFT, RIGHT, DOWN};
    start(settled & ~(unsigned)EVERY_CLASS, WARM_ROCK);
    for (int k = 0; k < WARM_CLASSES; k++) {
        at(SCORCH);
        assert(t.page == CLASS_PAGE && t.warm.class_ == k);
        for (int guard = 0; t.page == CLASS_PAGE; guard++) {
            assert(guard < 1000);
            if (t.warm.wait) {
                step(&t, (Cmd){0});
                continue;
            }
            const int m = classMoves[k][t.warm.move], was = t.warm.move;
            step(&t, (Cmd){.hit = moves[(m + 1) % WARM_MOVES]}); // Not that one. Nobody minds
            assert(t.warm.move == was && !t.warm.wait && t.page == CLASS_PAGE);
            step(&t, (Cmd){.hit = moves[m]});
            assert(t.warm.move == was + 1);
        }
        assert(t.page == PLAY && warmTaught(&t.p) == k + 1 && valid(&t.p));
    }
    at(PARCEL);
    assert(t.p.warm & READ_REPLY && warmAway(&t.p) && !warmSiteOpen(&t.p, SCORCH) && warmChapter(&t.p)->task.site == WARM_EDGE);
    at(WARM_EDGE);
    assert(completed(&t.p, Q_WARM) && !warmAway(&t.p) && warmSiteOpen(&t.p, SCORCH));
    for (int i = PARCEL; i <= LITTLE_ONES; i++)
        for (int n = 0; n < 6; n++)
            at(i);
    t.p.tracked = Q_SKY, t.pin = 0, t.p.warm = GOT_REPLY | SAW_WARM; // Whatever else you were in the middle of
    t.page = PLAY;
    assert(goal(&t)->site == SCORCH);
    t.p.warm = GOT_REPLY, t.p.area = OLD_ROAD, t.p.x = 0, t.p.z = 20; // And on the way there
    assert(goal(&t)->site == WARM_RIDE);
    puts("PASS three lessons, one letter, and nine lamps a long way off");
}
static void keeping(void) {
    Save back;
    start(WARM_BITS, FIELD);
    const Save kept = safeProfile(&t);
    assert(writeSave(1, &kept) && load(1, &back) > 0 && back.warm == WARM_BITS);
    static const unsigned bad[] = {SAW_WARM, GOT_REPLY | MET_SCORCH, GOT_REPLY | SAW_WARM | POOLS_RIGHT, GOT_REPLY | SAW_WARM | MET_SCORCH | TAUGHT << 1, GOT_REPLY | SAW_WARM | MET_SCORCH | SOAKED,
                                   (settled & ~(unsigned)NEST_COZY) | READ_REPLY, settled | LAMPS_SEEN, WARM_BITS + 1u};
    for (int i = 0; i < COUNT(bad); i++) {
        back.warm = bad[i];
        assert(!validWarm(&back));
    }
}
// Just after "Up", standing with Nan behind us used to put the
// walking camera inside her wing. Turn all the way past each adult.
static void betweenLessons(void) {
    start(settled, WARM_ROCK);
    for (int i = 0; i < POST_DRAGONS; ++i) {
        WarmSpot a = warmDragons[i];
        t.p.x = a.x;
        t.p.z = a.z - 2.65f;
        for (int steady = 0; steady < 2; ++steady) {
            t.opt.steady = steady;
            float last = 0;
            for (int k = 0; k < 360; ++k) {
                t.p.yaw = k * (PI / 180);
                float arm = warmArm(&t, -sinf(t.p.yaw), -cosf(t.p.yaw), 4.45f);
                if (k)
                    assert(fabsf(arm - last) < .65f);
                last = arm;
                updateCamera(&t, true);
                assert(isfinite(t.view.arm) && t.view.arm > 0 && t.view.arm <= 4.46f);
                for (int step = 1; step <= 8; ++step) {
                    float x = t.p.x + (t.view.x - t.p.x) * step / 8;
                    float z = t.p.z + (t.view.z - t.p.z) * step / 8;
                    assert(dist(x - a.x, z - a.z) > a.r + .35f);
                }
            }
        }
    }
    WarmSpot nan = warmDragons[KIND_NAN];
    t.p.x = nan.x;
    t.p.z = nan.z - 2.5f;
    t.p.yaw = PI;
    updateCamera(&t, true);
    assert(t.view.arm < 1 && t.view.z < nan.z - 1.7f);
    t.opt.firstPerson = true;
    updateCamera(&t, true);
    assert(t.view.x == t.p.x && t.view.z == t.p.z);
    t.opt.firstPerson = false;
    t.p.warm |= READ_REPLY;
    updateCamera(&t, true);
    assert(t.view.arm > 4);
    t.p.warm = settled;
    t.p.kinds = KINDS_ASKED;
    assert(kindPlace(&t.p, KIND_NAN) != WARM_ROCK);
    updateCamera(&t, true);
    assert(t.view.arm > 4);
}

void warmChecks(void) {
    betweenLessons();
    gettingThere();
    baths();
    eggs();
    school();
    keeping();
}

// All of it, on foot
static void shut(void) {
    for (int i = 0; i < 6 && g.page != PLAY; i++)
        press(g.page == TALK ? A : B);
    assert(g.page == PLAY);
}
static void say(int site, const char *name) {
    travelTo(site);
    press(A);
    pauseSteps(50);
    if (name)
        mark(name);
    shut();
}
void warmWalk(void) {
    assert(warmOpen(&g.p) && !g.p.warm);
    shut();
    oldRoadHome();
    ringFor(farStopOf(sites[JOSS].area));
    catchUp(JOSS);
    press(A);
    assert(g.p.warm == GOT_REPLY);
    pauseSteps(50);
    mark("myBestHandwriting");
    shut();
    upHopHill();
    travelTo(OFFICE_DOOR);
    press(A);
    strollTo(ROAD_DOOR);
    press(A);
    pauseSteps(20);
    travelTo(WARM_RIDE);
    mark("mindThePaving");
    press(A);
    pauseSteps(60);
    mark("warmAsToast");
    say(SCORCH, "tailPlease");
    for (int k = 0; k < WARM_POOLS; k++)
        for (int n = 0; n < (int[]){2, 0, 1}[k]; n++) {
            strollTo(POOL_TAP + k);
            press(A);
            pauseSteps(20);
        }
    assert(g.p.warm & POOLS_RIGHT);
    pauseSteps(30);
    mark("threeAahs");
    strollTo(SOAK_STEP);
    press(A);
    pauseSteps(40);
    static const char *const cozy[WARM_NESTS] = {"ting", NULL, NULL, "againAgain", "onlyForAMinute"};
    for (int k = 0; k < WARM_NESTS; k++) {
        travelTo(NEST_EGG + k);
        press(A);
        pauseSteps(12);
        if (k == 1)
            mark("whatWouldItLike");
        for (int n = 0; n < 8 && g.page == NEST_PAGE; n++)
            press(g.warm.choice == k ? A : RIGHT);
        assert(g.p.warm & (unsigned)NEST_COZY << k);
        pauseSteps(40);
        if (cozy[k])
            mark(cozy[k]);
        shut();
    }
    static const unsigned moves[WARM_MOVES] = {UP, LEFT, RIGHT, DOWN};
    for (int k = 0; k < WARM_CLASSES; k++) {
        travelTo(SCORCH);
        press(A);
        pauseSteps(16);
        assert(g.page == CLASS_PAGE);
        while (g.page == CLASS_PAGE)
            if (g.warm.wait) {
                pauseSteps(1);
                if (k == 2 && g.warm.move == 2 && g.warm.wait == 26)
                    mark("everybodyCopies");
            } else
                press(moves[classMoves[k][g.warm.move]]);
        assert(warmTaught(&g.p) == k + 1);
        pauseSteps(15);
        if (!k)
            mark("afterUp");
        pauseSteps(15);
    }
    say(LITTLE_ONES, "aVerySmallClass");
    say(PARCEL, "readItAgain");
    assert(g.p.warm & READ_REPLY);
    travelTo(WARM_EDGE);
    mark("allInARow");
    press(A);
    pauseSteps(400);
    mark("itsUs");
    shut();
    assert(completed(&g.p, Q_WARM));
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.warm == g.p.warm);
    puts("PASS a letter back, three baths, five eggs, and somewhere to be home");
}
