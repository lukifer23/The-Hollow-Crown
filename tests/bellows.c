#include "pilot.h"
#include "mixer.h"
#include <string.h>

static void key(Game *t, unsigned h) {
    greyInput(t, (Cmd){.hit = h, .held = h});
}

static void cross(Game *t, int i, int area) {
    assert(t->page == PLAY && sites[i].area == t->p.area);
    assert(!greyVisit(t, i));
    assert(t->page == PLAY && t->p.area == area && validBellows(&t->p));
    assert(!solid(area, t->p.x, t->p.z, .34f));
}

static void setArm(Game *t, int i, int n) {
    unsigned before = t->p.bellows;
    assert(!greyVisit(t, i) && t->grey.mode == GREY_WEIGHT);
    key(t, LEFT);
    key(t, B);
    assert(t->p.bellows == before && t->page == PLAY);
    greyVisit(t, i);
    int side = i == MASS_EAST;
    for (int turn = 0; turn < 4 && woodWeight(t->grey.preview, side) != n; ++turn)
        key(t, RIGHT);
    key(t, A);
    assert(woodWeight(t->p.bellows, side) == n);
    assert(woodWeight(t->p.bellows, !side) == woodWeight(before, !side));
}

static void quiet(Game *t) {
    assert(t->p.area == GREY_MILE && t->p.bellows & MET_PELLEN);
    assert(greyVisit(t, BRAZIER));
    assert(greyVisit(t, HIGH_SCREEN));
    assert(greyVisit(t, GHOST_KETTLE));
    assert(greyVisit(t, LOW_SCREEN));
    assert(!(t->p.bellows & DEAD_FIRE));
    greyVisit(t, BRAZIER);
    key(t, A);
    assert(t->grey.advice && !(t->p.bellows & DEAD_FIRE));
    key(t, RIGHT);
    key(t, B);
    assert(!(t->p.bellows & DEAD_FIRE));
    greyVisit(t, BRAZIER);
    key(t, RIGHT);
    key(t, A);
    greyVisit(t, GHOST_KETTLE);
    key(t, B);
    assert(!(t->p.bellows & PASS_FREE));
    greyVisit(t, GHOST_KETTLE);
    key(t, A);
    assert(t->grey.mode == GREY_WIN && t->p.bellows & MISLED_PACK);
    key(t, B);
    assert(t->page == PLAY && validBellows(&t->p));
}

// Use only the two sticks and the buttons, even in the isolated fixture.
// An ordinary traveler has no lesson, fitting, companion, or weapon.
// A bow can turn a leap at range. A maul stops a prepared pounce.
// A short blade meets them on the road, with no extra training needed.
static Cmd defend(const Game *t, bool schools) {
    const GreyHold *h = &t->grey.hold;
    const Marten *low = h->pair + hotMarten(h), *high = h->pair + !hotMarten(h);
    int w = t->p.weapon;
    if (h->rest)
        return (Cmd){0};
    bool fixed = high->action == MARTEN_LEAP ||
                 (high->action == MARTEN_CROUCH && high->warning - high->tick <= 30);
    if (fixed && low->turned)
        return (Cmd){.x = high->toX > 0 ? -1 : 1};
    float d = dist(low->x - h->x, low->z - h->z);
    unsigned hit = 0, held = 0;
    if (schools && low->action == MARTEN_CROUCH && low->tick == (w == BOW ? 9 : 51))
        hit = h->stage == 0 ? A : h->stage == 1 ? Y : R;
    else if (w == BOW && low->action == MARTEN_CROUCH && low->tick > 3)
        held = X;
    else if (w && w != BOW && low->action == MARTEN_LEAP && d < turnReach(&t->p) - .1f)
        hit = X;
    else if (!w && low->action == MARTEN_LEAP && d < 1.83f)
        held = L;
    float x = low->toX - h->x, z = low->toZ - h->z;
    return (Cmd){.x = fabsf(x) > .11f ? clamp(x * 6, -1, 1) : 0,
                 .z = fabsf(z) > .11f ? clamp(z * 6, -1, 1) : 0,
                 .held = held | hit,
                 .hit = hit};
}

static void tryPack(Game *t, int weapon, bool magic) {
    t->p.weapon = weapon;
    t->p.school = magic ? SCHOOL_LESSONS | ROOT_REACH | LONG_FROST | BRIEF_GLOW : 0;
    int xp = t->p.xp;
    unsigned k = t->p.bellows;
    greyVisit(t, MARTEN_GATE);
    key(t, A);
    assert(onActionFloor(t));
    key(t, START);
    assert(t->grey.mode == GREY_PAUSE);
    GreyHold start = t->grey.hold;
    key(t, 0);
    assert(!memcmp(&start, &t->grey.hold, sizeof start));
    key(t, A);
    for (int i = 0; i < 2100 && t->grey.mode == GREY_RUN; i++)
        greyInput(t, defend(t, magic));
    if (t->grey.mode != GREY_WIN || t->grey.hold.stained)
        fprintf(stderr, "Guard %d schools %d wave %d lives %d\n", weapon, magic, t->grey.hold.stage,
                t->grey.hold.lives);
    assert(t->grey.mode == GREY_WIN && !t->grey.hold.stained);
    assert(t->p.xp == xp + (k & PASS_FREE ? 0 : 65));
    if (k & PASS_FREE)
        assert(t->p.bellows == k);
    else
        assert((t->p.bellows & (CLEAR_GUARD | HELD_PACK)) == (CLEAR_GUARD | HELD_PACK));
    key(t, B);
}

static void returnPost(Game *t, bool old) {
    assert(t->p.area == REED_VAULT && t->p.bellows & SAW_RETURN);
    assert(!greyVisit(t, COUNTER_LETTER));
    key(t, RIGHT);
    key(t, B);
    assert(!(t->p.bellows & BOX_OPEN));
    greyVisit(t, COUNTER_LETTER);
    if (old)
        key(t, LEFT);
    key(t, A);
    assert(t->p.bellows & BOX_OPEN && !!(t->p.bellows & LEFT_LETTER) == old);
    cross(t, REED_UP, BIRCH_LOFT);
    cross(t, REED_DROP, REED_VAULT);
    assert(greyVisit(t, COUNTER_LETTER));
    cross(t, CHUTE_HOME, BELLOWS_HALL);
    cross(t, LETTER_LIFT, REED_VAULT);
    cross(t, CHUTE_HOME, BELLOWS_HALL);
    cross(t, WOOD_BACK, GREY_MILE);
    assert(t->grey.cleanRun);
    t->p.z = 0;
    t->p.x = old ? -4.22f : 0;
    for (int i = 0; i < 684; i++)
        greyStep(t);
    assert(t->grey.cleanRun == old && (old ? t->p.z == 0 : t->p.z < 0));
    int xp = t->p.xp;
    greyVisit(t, PELLEN);
    assert(t->grey.mode == GREY_THANKS && completed(&t->p, Q_BELLOWS));
    assert(validBellows(&t->p) && t->p.xp == xp + 60);
    key(t, A);
    assert(greyVisit(t, PELLEN) && t->p.xp == xp + 60);
    assert(!!(t->p.bellows & DRY_SATCHEL) == old);
    assert(!greyTask(&t->p, Q_BELLOWS));
    assert(strstr(greyAsk(t, SENNET), old ? "Winnow" : "long round"));
}

void greyChecks(void) {
    Game seed = {.page = PLAY};
    seed.p.area = CINDER_CUT;
    assert(!greyOpen(&seed.p) && !greyVisit(&seed, HIGH_MILE));
    seed.p.ember = ENTERED_EMBER;
    seed.p.ashbank = FOUND_ASHBANK | FOUND_CUT;
    assert(strstr(greyVisit(&seed, HIGH_MILE), "red thread") && seed.p.area == CINDER_CUT);
    seed.p.ashbank = BREAD_DELIVERED;
    assert(validAshbank(&seed.p));
    cross(&seed, HIGH_MILE, GREY_MILE);
    assert(greyVisit(&seed, MILE_HATCH) && greyVisit(&seed, MARTEN_GATE));
    greyVisit(&seed, PELLEN);
    key(&seed, B);
    const int arms[] = {0, SWORD, MAUL, STAFF, BOW};
    for (int hard = 0; hard < 2; hard++)
        for (int i = 0; i < COUNT(arms); i++) {
            Game t = seed;
            t.opt.mode = hard;
            tryPack(&t, arms[i], false);
            tryPack(&t, arms[i], true);
        }
    Game way = seed;
    greyVisit(&way, MARTEN_GATE);
    key(&way, A);
    key(&way, A);
    assert(!way.grey.hold.cool && packAdvice(&way));
    assert(!tuneHeard(&way.p, M_HALFTEETH));
    controllerAway(&way);
    for (int frame = 0; frame < 130; frame++)
        step(&way, (Cmd){0});
    assert(way.grey.mode == GREY_PAUSE && !tuneHeard(&way.p, M_HALFTEETH));
    key(&way, A);
    int stopped = way.tick;
    for (int frame = 0; frame < 120; frame++)
        step(&way, (Cmd){0});
    assert(way.tick == stopped && tuneHeard(&way.p, M_HALFTEETH));
    for (int i = 0; i < 2300 && way.grey.mode == GREY_RUN; i++)
        key(&way, 0);
    assert(way.grey.mode == GREY_LOST && !(way.p.bellows & PASS_FREE));
    key(&way, B);
    quiet(&way);
    tryPack(&way, SWORD, false);
    cross(&way, MILE_HATCH, BELLOWS_HALL);
    assert(greyVisit(&way, LETTER_LIFT));
    cross(&way, WOOD_STAIR, BIRCH_LOFT);
    assert(greyVisit(&way, REED_DROP));
    for (int i = 0; i < 16; i++) {
        Game t = way;
        setArm(&t, MASS_WEST, i / 4);
        setArm(&t, MASS_EAST, i % 4);
        int count[2] = {0};
        for (int frame = 0; frame < 480; frame++) {
            greyStep(&t);
            for (int side = 0; side < 2; side++)
                count[side] += feedOpen(&t, side);
        }
        assert(count[0] == (i / 4 == 3 ? 480 : 204) && count[1] == (i % 4 == 1 ? 480 : 204));
        t.grey.pressure = 0;
        if (!feedHeld(t.p.bellows, 1)) {
            assert(!greyVisit(&t, HATCH_EAST) && t.p.area == BIRCH_LOFT);
            assert(!(t.p.bellows & BOTH_HEARTS));
        }
        setArm(&t, MASS_WEST, 3);
        setArm(&t, MASS_EAST, 1);
        cross(&t, HATCH_EAST, BELLOWS_HALL);
        cross(&t, VALVE_EAST, BIRCH_LOFT);
        assert(!(t.p.bellows & HEART_DOWN));
        cross(&t, HATCH_WEST, BELLOWS_HALL);
        cross(&t, VALVE_WEST, BIRCH_LOFT);
        assert(!(t.p.bellows & FAST_BELLOWS));
        setArm(&t, MASS_EAST, 0);
        setArm(&t, MASS_WEST, 0);
        cross(&t, REED_DROP, REED_VAULT);
        assert(greyVisit(&t, COUNTER_LETTER) && !(t.p.bellows & BOX_OPEN));
        cross(&t, CHUTE_HOME, BELLOWS_HALL);
        assert(greyVisit(&t, NERIS));
        cross(&t, LETTER_LIFT, REED_VAULT);
        returnPost(&t, i % 2);
    }
    cross(&way, WOOD_DOWN, BELLOWS_HALL);
    greyVisit(&way, NERIS);
    way.grey.pressure = 24;
    cross(&way, VALVE_WEST, BIRCH_LOFT);
    way.grey.pressure = 264;
    cross(&way, HATCH_EAST, BELLOWS_HALL);
    assert(way.p.bellows & FAST_BELLOWS);
    assert(way.p.xp == 105);
    puts("PASS both martens on both difficulties, without equipment and with four weapons and "
         "three hands, switch after failure, all 16 weights, early entry, both answers, repeat "
         "lift and return");
}

static void visitPost(int site) {
    assert(g.page == PLAY && g.p.area == sites[site].area);
    strollTo(site);
    if (nearest(&g) != site)
        fprintf(stderr, "At %d, got %d (%g,%g)\n", site, nearest(&g), g.p.x, g.p.z);
    assert(nearest(&g) == site);
}
static void doorway(int site, int area) {
    visitPost(site);
    press(A);
    assert(g.page == PLAY && g.p.area == area && valid(&g.p));
}
static void ask(int site, const char *word, const char *frame) {
    visitPost(site);
    signSays(site, word, frame);
}
static void ready(int site, int mode) {
    visitPost(site);
    press(A);
    assert(g.page == GREY_PAGE && g.grey.mode == mode);
}

static void holdShelter(void) {
    ready(MARTEN_GATE, GREY_GATE);
    mark("twoAtTheGate");
    press(Y);
    mark("twoKindsOfLeap");
    press(A);
    pauseSteps(81);
    mark("splitTrack");
    press(START);
    int age = g.grey.hold.age;
    pauseSteps(18);
    assert(g.grey.mode == GREY_PAUSE && g.grey.hold.age == age);
    press(B);
    assert(g.page == PLAY && (g.p.bellows & OPENED_PACK));
    resumeTrip();
    ready(MARTEN_GATE, GREY_GATE);
    press(A);
    for (int n = 0; n < 1600 && g.grey.mode == GREY_RUN; ++n)
        cmd((Cmd){0});
    assert(g.grey.mode == GREY_LOST && !(g.p.bellows & PASS_FREE));
    mark("lostTheFire");
    press(A);
    unsigned seen = 0;
    for (int n = 0; n < 1800 && g.grey.mode == GREY_RUN; n++) {
        const GreyHold *h = &g.grey.hold;
        const Marten *low = h->pair + hotMarten(h), *high = h->pair + !hotMarten(h);
        if (h->rest == 0) {
            if (!h->stage && low->action == MARTEN_LEAP && !(seen & 1)) {
                mark("oneBelow");
                seen |= 1;
            }
            if (h->stage == 1 && high->action == MARTEN_LEAP && high->tick == 28) {
                mark("overTheBag");
                seen |= 2;
            }
            if (h->stage == 2 && low->action == MARTEN_CROUCH && low->tick == 41) {
                mark("changeOfWind");
                seen |= 4;
            }
        }
        cmd(defend(&g, true));
    }
    assert(g.grey.mode == GREY_WIN && (g.p.bellows & CLEAR_GUARD) && seen == 7);
    mark("postThrough");
    press(A);
}
static void rideOnBreath(int site, int area) {
    visitPost(site);
    bool east = site == HATCH_EAST || site == VALVE_EAST;
    for (int i = 0; i < 480 && g.grey.pressure != (east ? 310 : 70); i++)
        pauseSteps(1);
    assert(feedOpen(&g, east));
    mark(east ? "reedOut" : "reedIn");
    press(A);
    assert(g.page == PLAY && g.p.area == area);
}

static void carryCoal(void) {
    ask(HIGH_SCREEN, "lower one", "twoKnots");
    resumeTrip();
    ask(LOW_SCREEN, "mended", "oneKnot");
    ready(BRAZIER, GREY_FIRE);
    press(A);
    assert(g.grey.advice && !(g.p.bellows & DEAD_FIRE));
    mark("keepOneCoal");
    press(RIGHT);
    press(A);
    assert(g.page == PLAY && g.p.bellows & DEAD_FIRE);
    go(0, -4.85f);
    for (int n = 0; n < 684 && g.grey.wind != 214; n++)
        pauseSteps(1);
    look(0, 14, .03f);
    mark("fringeOfAsh");
    float z = g.p.z;
    int hp = g.p.hp;
    for (int n = 0; n < 684 && z == g.p.z; n++)
        pauseSteps(1);
    assert(g.p.z < z && hp == g.p.hp && g.p.bellows & DEAD_FIRE);
    mark("ashOnTheFlap");
    ready(GHOST_KETTLE, GREY_BOARD);
    press(B);
    resumeTrip();
    ready(GHOST_KETTLE, GREY_BOARD);
    mark("emptyShelter");
    press(A);
    assert(g.grey.mode == GREY_WIN && (g.p.bellows & MISLED_PACK));
    mark("twoByTheKettle");
    press(A);
    look(7.2f, 7.92f, .13f);
    pauseSteps(20);
    mark("curledTails");
}
static void slowBellows(void) {
    doorway(WOOD_STAIR, BIRCH_LOFT);
    ask(REED_DROP, "missing", NULL);
    visitPost(BREATH_GLASS);
    look(0, .4f, .32f);
    mark("oneBigLung");
    press(A);
    assert(g.page == GREY_PAGE && g.grey.mode == GREY_GAUGE);
    mark("armAndGauge");
    press(B);
    ready(MASS_EAST, GREY_WEIGHT);
    press(RIGHT);
    mark("oneOnTheRight");
    press(A);
    resumeTrip();
    ready(MASS_WEST, GREY_WEIGHT);
    press(LEFT);
    press(B);
    assert(!feedHeld(g.p.bellows, 0));
    ready(MASS_WEST, GREY_WEIGHT);
    press(LEFT);
    mark("threeOnTheLeft");
    press(A);
    assert(feedHeld(g.p.bellows, 0) && feedHeld(g.p.bellows, 1));
    doorway(HATCH_EAST, BELLOWS_HALL);
    resumeTrip();
    doorway(VALVE_WEST, BIRCH_LOFT);
    assert((g.p.bellows & BOTH_HEARTS) == BOTH_HEARTS && !(g.p.bellows & FAST_BELLOWS));
}

void greyWalkTest(bool old) {
    assert(g.p.area == FIELD && g.page == PLAY && !g.p.bellows && completed(&g.p, Q_ASHBANK));
    int xp = g.p.xp, coins = g.p.gold;
    unsigned bread = g.p.ashbank;
    strollTo(bellSite(MAP_VALE));
    ringFor(MAP_EMBER);
    doorway(WHITE_ARCH, ASHBANK);
    doorway(ASH_ROAD, CINDER_CUT);
    look(-2.29f, 12.63f, .08f);
    mark("redThread");
    doorway(HIGH_MILE, GREY_MILE);
    if (g.p.tracked != Q_BELLOWS) {
        press(SELECT);
        for (int n = 0; n < QUEST_COUNT && g.row != Q_BELLOWS; n++)
            press(DOWN);
        assert(g.row == Q_BELLOWS);
        press(X);
    }
    assert(g.p.tracked == Q_BELLOWS && goal(&g)->site == PELLEN);
    pauseSteps(39);
    mark("inTheBirches");
    press(SELECT);
    mark("postStory");
    press(A);
    assert(g.page == MAP);
    mark("greyMap");
    press(B);
    press(B);
    ready(PELLEN, GREY_INTRO);
    mark("theRunner");
    press(A);
    if (old)
        holdShelter();
    else
        carryCoal();
    assert(goal(&g)->site == MILE_HATCH);
    resumeTrip();
    doorway(MILE_HATCH, BELLOWS_HALL);
    look(0, 1, .09f);
    mark("breathingWood");
    ask(NERIS, "reed", "makersEar");
    if (old) {
        rideOnBreath(VALVE_WEST, BIRCH_LOFT);
        rideOnBreath(HATCH_EAST, BELLOWS_HALL);
        doorway(WOOD_STAIR, BIRCH_LOFT);
        assert(g.p.bellows & FAST_BELLOWS);
    } else
        slowBellows();
    doorway(REED_DROP, REED_VAULT);
    mark("theQuietReed");
    if (!old) {
        doorway(CHUTE_HOME, BELLOWS_HALL);
        assert(goal(&g)->site == LETTER_LIFT);
        doorway(LETTER_LIFT, REED_VAULT);
    }
    ready(COUNTER_LETTER, GREY_STAMP);
    mark("elevenPricks");
    press(B);
    assert(!(g.p.bellows & BOX_OPEN));
    ready(COUNTER_LETTER, GREY_STAMP);
    if (!old)
        press(RIGHT);
    press(A);
    resumeTrip();
    assert((g.p.bellows & BOX_OPEN) && !!(g.p.bellows & LEFT_LETTER) == !old);
    doorway(CHUTE_HOME, BELLOWS_HALL);
    ask(NERIS, old ? "stairs" : "bakery", "afterTheCount");
    doorway(WOOD_BACK, GREY_MILE);
    assert(g.grey.cleanRun);
    go(-8.97f, 14.27f);
    go(-8.97f, .12f);
    go(-9.92f, -1.9f);
    go(-9.92f, -13.99f);
    go(-1.01f, -14.6f);
    assert(g.grey.cleanRun);
    ready(PELLEN, GREY_THANKS);
    assert(g.p.bellows & DRY_SATCHEL);
    mark("runnersRibbon");
    press(A);
    resumeTrip();
    ask(PELLEN, old ? "stool" : "crumbs", NULL);
    doorway(MILE_OUT, CINDER_CUT);
    ask(SENNET, old ? "long round" : "count", NULL);
    doorway(CUT_OUT, ASHBANK);
    ask(WINNOW, old ? "Pellen" : "lark", "byThePrice");
    doorway(ASH_OUT, EMBERFALL);
    ringFor(MAP_VALE);
    assert(completed(&g.p, Q_BELLOWS) && g.p.area == FIELD && g.p.xp == xp + 165 &&
           g.p.gold == coins);
    assert(g.p.ashbank == bread && g.p.tracked == Q_BELLOWS);
    printf("Grey Mile %x, %d XP, %d gold, %d followed\n", g.p.bellows, g.p.xp, coins, g.p.tracked);
}
