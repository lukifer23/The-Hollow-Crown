#include "charge.h"
#include "memories.h"
#include "conversations.h"
#include <string.h>

// The watch walk is also played from Brindlewick without this fixture.
static const Save atPot = {.hp = 100, .area = DRILL_YARD, .z = -6.79f, .knock = ENTERED_BOUGH,
                           .hold = HOLD_BITS, .trials = YARD_ENTERED, .tracked = Q_TRIALS};

static void supperFlags(void) {
    Save p = atPot;
    assert(valid(&p));
    for (unsigned n = 0; n < PAPER_TRY; ++n) {
        p.convoy = n;
        bool ok = !n || (n & DRIVER_NOTE);
        bool gap = false;
        int first = 0;
        for (int k = 0; k < 3; ++k) {
            bool blue = n & (BLUE_ROAD << k), red = n & (RED_ROAD << k);
            if (!blue && (n & (BLUE_SMOOTH << k)))
                ok = false;
            if (!red && (n & (RED_SMOOTH << k)))
                ok = false;
            if (!blue && !red)
                gap = true;
            else if (gap)
                ok = false;
            else
                ++first;
        }
        if (gap && (n & (DRIVER_CUP | FINISHED_ON_GUARD)))
            ok = false;
        if (!gap && !(n & ((n & FINISHED_ON_GUARD ? RED_ROAD : BLUE_ROAD) << 2)))
            ok = false;
        assert(validConvoy(&p) == ok);
        if (!ok)
            continue;
        assert(watchStop(n) == first && completed(&p, Q_DRIVER) == !!(n & DRIVER_CUP));
        if (n & DRIVER_CUP)
            assert(!driverTask(&p, Q_DRIVER));
        else
            assert(driverTask(&p, Q_DRIVER)->site == (gap ? SOUP_CART : DRILL_OUT));
    }
    p = (Save){.hp = 100, .area = FIELD, .z = -4, .convoy = DRIVER_NOTE};
    assert(!validConvoy(&p));
    p.convoy = DRIVER_MASK + 1u;
    assert(!validConvoy(&p));
    p.convoy = DRIVER_TITLE * WORN_TITLE;
    assert(!validConvoy(&p));
    for (int i = 0; i < SKILL_COUNT; ++i) {
        p.convoy = CART_SKILL << i;
        assert(!validConvoy(&p));
        p.convoy = WORN_TITLE * (i + 1);
        assert(!validConvoy(&p));
        p.convoy |= PAPER_TRY << i;
        assert(valid(&p) && !laterBegun(&p, Q_DRIVER));
    }
    p.convoy = 63u * PAPER_TRY | 7u * CART_SKILL;
    assert(!validConvoy(&p));
}

static void pressCart(Game *t, unsigned h) {
    assert(t->page == ESCORT_PAGE);
    escortStep(t, (Cmd){.held = h, .hit = h});
}
static void twoBoats(void) {
    Save p = {.hp = 100, .area = FIELD, .z = -4, .tracked = Q_LAMP};
    assert(valid(&p) && !watchTrust(&p) && !distinction(&p));
    Game t = {.p = p, .page = PORTRAIT_PAGE};
    for (int i = 0; i < SKILL_COUNT; ++i) {
        assert(!trainedFor(&t.p, i));
        openNotebook(&t, i);
        pressCart(&t, X);
        assert(t.escort.message == CART_FIRST_TRY);
        pressCart(&t, A);
        pressCart(&t, B);
        assert(t.escort.mode == CART_LEAVES && !riderTaught(&t.p, i));
        pressCart(&t, A);
        for (int k = 0; k < 2; ++k) {
            const CartExample *a = cartExample(i, k);
            if (a->answer == t.escort.choice)
                pressCart(&t, RIGHT);
            pressCart(&t, A);
            assert(t.escort.message == CART_RETRY && t.escort.exercise == k);
            for (int j = 0; j < 3 && t.escort.choice != a->answer; ++j)
                pressCart(&t, RIGHT);
            pressCart(&t, A);
        }
        assert(t.escort.mode == CART_LEARNED && trainedFor(&t.p, i) && riderTaught(&t.p, i));
        pressCart(&t, X);
        assert(i < 2 ? cartReady(&t.p, i) : t.escort.message == CART_FULL);
        pressCart(&t, B);
        assert(t.page == PORTRAIT_PAGE && valid(&t.p));
    }
    assert(watchSkill(&t.p, 0) == BLADES && watchSkill(&t.p, 1) == ARCHERY);
    assert(!watchTitle(&t.p, DRIVER_TITLE) && watchTrust(&t.p) == 1);
    assert(t.p.tracked == Q_LAMP && t.p.xp == 0 && !laterBegun(&t.p, Q_DRIVER));
    openNotebook(&t, BLADES);
    pressCart(&t, X);
    pressCart(&t, UP);
    pressCart(&t, X);
    assert(watchSkill(&t.p, 0) == ARCHERY && watchSkill(&t.p, 1) == CRAFT);
    pressCart(&t, Y);
    pressCart(&t, LEFT);
    pressCart(&t, B);
    assert(!distinction(&t.p));
    pressCart(&t, Y);
    pressCart(&t, LEFT);
    pressCart(&t, A);
    assert(distinction(&t.p) == CRAFT + 1 && valid(&t.p));
    Save back;
    assert(writeSave(1, &t.p) && load(1, &back) == SLOT_READY);
    assert(back.convoy == t.p.convoy && back.tracked == p.tracked && !laterBegun(&back, Q_DRIVER));
    pressCart(&t, Y);
    pressCart(&t, RIGHT);
    pressCart(&t, A);
    assert(!distinction(&t.p) && watchSkill(&t.p, 1) == CRAFT);
    p.blades = 15;
    p.xp = 399;
    assert(!trainedFor(&p, BLADES));
    ++p.xp;
    assert(trainedFor(&p, BLADES) && !riderTaught(&p, BLADES));
    p.xp = 0;
    p.blades = 35;
    assert(trainedFor(&p, BLADES) && !trainedFor(&p, ARCHERY));
    assert(!trainedFor(&p, SKILL_COUNT) && !cartReady(&p, -1));
}

static int topicAt(const Game *t, const char *words) {
    for (int j = 0; j < questionCount(t); ++j)
        if (strstr(questionAt(t, j).question, words))
            return j;
    return -1;
}

static void sixTeachers(void) {
    static const int teacher[SKILL_COUNT] = {SMITH, YARA, SAGE, ORLA, SHEPHERD, PIP};
    static const char *const prompt[SKILL_COUNT] = {"scarf off a wheel", "bell with an arrow",
        "frost stops a leak", "sluice with a post", "tracks stop at a fence", "pin in a wheel"};
    for (int i = 0; i < SKILL_COUNT; ++i) {
        Game t = {.page = PLAY, .p = {.hp = 100, .area = FIELD, .z = -4, .tracked = Q_LAMP}};
        askAround(&t, teacher[i]);
        assert(t.dialog == teacher[i] && topicAt(&t, prompt[i]) < 0);
        t.p.convoy = PAPER_TRY << i;
        askAround(&t, teacher[i]);
        int j = topicAt(&t, prompt[i]);
        assert(j >= 0 && !questionAt(&t, j).heard);
        for (int n = 0; n < questionCount(&t) && t.stories.topic != j; ++n)
            converse(&t, DOWN);
        assert(t.stories.topic == j);
        converse(&t, A);
        assert(t.stories.mode == ANSWERING && questionAt(&t, j).heard && t.msg[0]);
        assert(!t.p.xp && !t.p.gold && t.p.tracked == Q_LAMP && !distinction(&t.p));
        char first[sizeof t.msg];
        strcpy(first, t.msg);
        assert(valid(&t.p) && writeSave(2, &t.p) && load(2, &t.p) == SLOT_READY);
        assert(questionAt(&t, j).heard && !laterBegun(&t.p, Q_DRIVER));
        converse(&t, A);
        converse(&t, A);
        assert(t.stories.mode == ANSWERING && t.msg[0] && strcmp(t.msg, first));
        Save missing = t.p;
        missing.convoy = 0;
        assert(!valid(&missing));
    }
}
static void cartBoard(Game *t, int leg, bool armed) {
    openCart(t);
    if (t->escort.mode == CART_WELCOME)
        pressCart(t, A);
    assert(t->escort.mode == CART_BOARD);
    for (int k = 0; k < 3 && t->escort.leg != leg; ++k)
        pressCart(t, UP);
    assert(t->escort.leg == leg);
    if (armed)
        pressCart(t, RIGHT);
    pressCart(t, A);
    assert(t->escort.mode == CART_RULES && t->escort.armed == armed);
    pressCart(t, A);
    assert(t->escort.mode == CART_WALK);
}

static void through(Game *t, int lane, bool boat) {
    Escort *e = &t->escort;
    for (int i = 0; i < 2 && e->lane != lane; ++i)
        pressCart(t, e->lane < lane ? RIGHT : LEFT);
    assert(e->lane == lane);
    pressCart(t, boat ? Y : A);
    assert(e->moving > 0);
    for (int k = 0; k < 60 && e->moving; ++k)
        pressCart(t, 0);
    assert(!e->moving);
}

static void quilt(Game *t, int leg) {
    static const int path[][5] = {{0, 1, 2}, {2, 2, 1, 0}, {0, 1, 2, 1, 0}};
    for (int row = 0; row < leg + 3; ++row)
        through(t, path[leg][row], false);
    assert(t->escort.mode == CART_RESULT && t->escort.won && t->escort.clean);
}

static void salutes(Game *t, int special) {
    Escort *e = &t->escort;
    for (int frame = 0; frame < 2000 && e->mode == CART_WALK; ++frame) {
        Cmd c = {0};
        bool tryIt = special >= 0 && !e->spent;
        if (tryIt && boatWindow(t, special))
            c.hit = Y;
        else if (e->phase == LOWER_OAR && e->age + 6 >= e->length)
            c.held = L;
        else if (e->phase == REPLY_STEP && !e->strike && e->lane == e->side && !e->moving)
            c.hit = X;
        else if (e->phase != FALSE_STEP && e->phase != SALUTE_STEP && e->side != e->lane &&
                 !(tryIt && e->phase == SWEEP_STEP && (special == CRAFT || special == ARCHERY)))
            c.hit = e->side < e->lane ? LEFT : RIGHT;
        escortStep(t, c);
    }
    assert(e->mode == CART_RESULT && e->won && e->clean);
    assert(e->connects == watchTurns(e->leg));
    assert(e->spent == (special < 0 ? 0 : 1u << special));
}

static void rollBack(void) {
    // Distinct uses on the same short walk. Every retry must give the
    // trick and any lost soup back, without creating new rewards.
    static const int moves[][3] = {{1, 1, 2}, {2, 1, 2}, {1, 1, 2}, {0, 0, 2}, {0, 2, 2}, {0, 2, 2}};
    for (int i = 0; i < SKILL_COUNT; ++i) {
        Game t = {.p = atPot, .page = PLAY};
        t.p.convoy = (PAPER_TRY | CART_SKILL) << i;
        assert(valid(&t.p));
        cartBoard(&t, 0, false);
        int row = 0;
        if (i == DEFENSE || i == EXPLORING) {
            through(&t, 0, false);
            ++row;
        } else if (i == CRAFT) {
            through(&t, 2, false);
            ++row;
        } else if (i == SORCERY) {
            pressCart(&t, START);
            pressCart(&t, B);
            pressCart(&t, B);
            t.p.convoy |= DRIVER_NOTE | BLUE_ROAD;
            cartBoard(&t, 1, false);
        }
        int hurts = t.escort.hurts;
        int target = moves[i][row];
        if (i == EXPLORING)
            target = 2;
        through(&t, target, true);
        assert(t.escort.spent == (1u << i));
        pressCart(&t, B);
        assert(!t.escort.spent && t.escort.turn == row && t.escort.hurts == hurts);
        through(&t, target, true);
        unsigned k = t.p.convoy;
        pressCart(&t, START);
        assert(t.escort.mode == CART_REST);
        pressCart(&t, B);
        assert(t.escort.mode == CART_BOARD && t.p.convoy == k);
        cartBoard(&t, 0, true);
        salutes(&t, i);
        assert(valid(&t.p));
    }
}
static void allStops(bool firstRed) {
    Game t = {.p = atPot, .page = PLAY};
    Save back;
    for (int leg = 0; leg < 3; ++leg) {
        for (int twice = 0; twice < 3; ++twice) {
            bool armed = firstRed ^ !!twice;
            cartBoard(&t, leg, armed);
            assert(!completed(&t.p, Q_DRIVER) && t.p.tracked == Q_TRIALS);
            if (armed)
                salutes(&t, -1);
            else
                quilt(&t, leg);
            assert(t.escort.first == !twice && t.escort.claimed == (twice < 2));
            assert(t.p.xp == 30 * (leg + 1));
            assert(writeSave(1, &t.p) && load(1, &back) == SLOT_READY && back.convoy == t.p.convoy);
            t.p = back;
            assert(valid(&back));
            pressCart(&t, B);
            pressCart(&t, B);
            assert(t.page == PLAY);
        }
        assert(watchStop(t.p.convoy) == leg + 1);
    }
    assert(!!(t.p.convoy & FINISHED_ON_GUARD) == firstRed);
    assert(driverTask(&t.p, Q_DRIVER)->site == DRILL_OUT && watchTrust(&t.p) == 2);
    t.p.area = OWLHOLD;
    t.p.x = -7.8f;
    t.p.z = -1.5f;
    assert(driverTask(&t.p, Q_DRIVER)->site == HOLD_STOVE && !completed(&t.p, Q_DRIVER));
    assert(!driverAsk(&t, DOT));
    assert(driverAsk(&t, HOLD_STOVE) && completed(&t.p, Q_DRIVER) && watchTrust(&t.p) == 3);
    assert(!driverAsk(&t, HOLD_STOVE));
    assert(t.p.xp == 170 && t.p.tracked == Q_TRIALS && !driverTask(&t.p, Q_DRIVER));
    assert(writeSave(1, &t.p) && load(1, &back) == SLOT_READY && back.convoy == t.p.convoy && back.xp == 170);
    assert(valid(&back) && completed(&back, Q_DRIVER));
}
static void oarChecks(void) {
    for (int difficulty = 0; difficulty < 2; ++difficulty) {
        Game t = {.p = atPot, .page = PLAY};
        t.opt.mode = difficulty;
        cartBoard(&t, 0, true);
        unsigned before = t.p.convoy;
        pressCart(&t, X);
        assert(t.escort.message == CART_EARLY);
        for (int i = 0; i < 1600 && t.escort.mode == CART_WALK; ++i)
            pressCart(&t, L);
        assert(!t.escort.won && t.escort.mode == CART_RESULT && t.p.convoy == before);
        pressCart(&t, A);
        assert(!t.escort.turn && !t.escort.hurts);
        salutes(&t, -1);
        int ordinary = cartStride(&t.p), guard = cartGuard(&t);
        t.p.flags |= ARMED;
        t.p.weapon = SWORD;
        t.p.trials |= FITTING_PAID | HEAVY_GRIP * FITTING;
        assert(cartStride(&t.p) > ordinary && cartGuard(&t) > guard);
        cartBoard(&t, 1, true);
        salutes(&t, -1);
        t.p.trials ^= (HEAVY_GRIP | QUICK_GRIP) * FITTING;
        assert(cartStride(&t.p) < ordinary && cartGuard(&t) < guard);
        cartBoard(&t, 2, true);
        salutes(&t, -1);
        assert(valid(&t.p));
    }
}
static void takeShift(Game *t, int leg, bool guard) {
    openCart(t);
    for (int i = 0; i < leg; i++)
        pressCart(t, DOWN);
    if (guard)
        pressCart(t, RIGHT);
    pressCart(t, X);
    assert(t->escort.relief.together);
    pressCart(t, X);
    assert(!t->escort.relief.together);
    pressCart(t, X);
    pressCart(t, A);
    pressCart(t, A);
    assert(t->escort.leg == leg && t->escort.armed == guard);
    assert(t->escort.relief.together && !t->escort.relief.time);
}

static void holdTheCart(Game *t) {
    Escort *e = &t->escort;
    int left = e->relief.time;
    assert(left);
    pressCart(t, START);
    assert(e->mode == CART_REST);
    for (int i = 0; i < 300; ++i)
        pressCart(t, 0);
    assert(e->relief.time == left);
    pressCart(t, A);
    assert(e->mode == CART_WALK && e->relief.time == left);
}

static void reliefChecks(void) {
    Game t = {.p = atPot, .page = PLAY};
    openCart(&t);
    pressCart(&t, A);
    pressCart(&t, X);
    assert(!t.escort.relief.together);
    t.p.convoy |= 7 * BLUE_ROAD;
    pressCart(&t, X);
    assert(!t.escort.relief.together && nextBowl(t.p.convoy));
    t.p.convoy |= DRIVER_CUP;
    Save driver = t.p;
    assert(valid(&driver));
    Escort *e = &t.escort;
    CartRelief *r = &e->relief;
    for (int night = 0; night < 2; night++) {
        driver.clock = night ? DAY_TICKS / 2 : 0;
        t.p = driver;
        assert(reliefWarden(&t.p) == (night ? DOT : BROCK));
        assert(strstr(driverHint(&t.p, Q_DRIVER), "X shares"));
        for (int guarded = 0; guarded < 2; guarded++) {
            if (guarded)
                t.p.convoy |= FINISHED_ON_GUARD | (RED_ROAD << 2);
            assert(valid(&t.p));
            const char *meal = driverSupper(&t);
            assert(strstr(meal, night ? "Dot " : "Brock ") == meal);
            assert(strstr(meal, guarded ? "nick" : "mill"));
            assert(strstr(meal, "Health, stamina and mana restored."));
        }
        t.p = driver;
        takeShift(&t, 0, false);
        through(&t, 2, false); // The first rut spills one splash.
        assert(e->hurts == 1 && e->turn == 1 && !e->spent && r->time);
        holdTheCart(&t);
        unsigned pass = night ? RIGHT : LEFT;
        assert(reliefSide(&t) == (night ? 1 : -1));
        pressCart(&t, night ? LEFT : RIGHT);
        pressCart(&t, A);
        for (int i = 0; i < 999; i++)
            pressCart(&t, 0);
        assert(r->time && !r->reach && e->hurts == 1);
        pressCart(&t, B);
        assert(!e->hurts && !r->time && !e->turn);
        through(&t, 2, false);
        pressCart(&t, pass);
        pressCart(&t, A);
        assert(r->refilled && r->reach && !e->hurts);
        for (int i = 0; i < RELIEF_TICKS; ++i)
            pressCart(&t, B);
        assert(!r->time && e->turn == 1 && e->lane == 2);
        through(&t, 1, false);
        pressCart(&t, B);
        assert(e->turn == 1 && !r->time && r->refilled && !e->hurts);
        pressCart(&t, B);
        assert(!e->turn && !r->refilled && !e->hurts && !e->spent);
        through(&t, 2, false);
        pressCart(&t, pass);
        pressCart(&t, A);
        for (int i = 0; i < RELIEF_TICKS; i++)
            pressCart(&t, 0);
        through(&t, 1, false);
        through(&t, 2, false);
        assert(e->won && !e->clean && !e->hurts && !e->claimed && driver.convoy == t.p.convoy);

        for (int mode = 0; mode < 3; mode++)
            for (int leg = 0; leg < WATCH_LEGS; leg++)
                for (int attempt = 0; attempt < 4; attempt++) {
                    t.opt.mode = mode;
                    t.p = driver;
                    t.save = 0;
                    takeShift(&t, leg, true);
                    int caught = 0;
                    for (int j = 0; j < 2400 && e->mode == CART_WALK; ++j) {
                        unsigned h = 0;
                        if (r->time) {
                            int side = reliefSide(&t);
                            if (r->time == 1 && !r->reach) {
                                assert(!caught++);
                                holdTheCart(&t);
                                assert(side == (leg == 1 ? -1 : 1) * (night ? 1 : -1));
                                h = (side < 0 ? LEFT : RIGHT) | L; // Covered already.
                            } else if (r->time == reliefLimit(&t) && !r->reach && attempt < 2)
                                h = (side < 0 ? RIGHT : LEFT) | L; // Last possible moment.
                        } else if (e->phase == LOWER_OAR && e->age + 6 >= e->length)
                            h = e->turn || attempt == 0 ? L : 0;
                        else if (e->phase == REPLY_STEP && !e->strike && e->lane == e->side && !e->moving)
                            h = X;
                        else if (e->phase != FALSE_STEP && e->phase != SALUTE_STEP && e->side != e->lane)
                            h = e->side < e->lane ? LEFT : RIGHT;
                        if (attempt == 3 && !e->turn && !r->time)
                            h = 0;
                        pressCart(&t, h);
                    }
                    assert(caught == 1 && e->mode == CART_RESULT);
                    assert(r->slipped == (attempt >= 2) && r->refilled == (attempt == 1));
                    assert(!e->first && !e->award && t.p.xp == driver.xp && valid(&t.p));
                    if (attempt == 3) {
                        assert(!e->won && !t.save && t.p.convoy == driver.convoy);
                        pressCart(&t, A);
                        assert(r->together && !r->time && !r->refilled && !r->slipped && !e->hurts);
                        pressCart(&t, START);
                        pressCart(&t, B);
                        assert(e->mode == CART_BOARD && !r->together);
                        continue;
                    }
                    assert(e->won && e->claimed && e->clean == !attempt);
                    assert(e->hurts == (attempt >= 2 ? 2 : 0));
                    assert((t.p.convoy & driver.convoy) == driver.convoy);
                    assert(!!(t.p.convoy & (RED_SMOOTH << leg)) == !attempt);
                    Save back;
                    assert(writeSave(1, &t.p) && load(1, &back) == SLOT_READY && back.convoy == t.p.convoy);
                }
    }
    puts("PASS two watches, 72 guard runs, wrong handle, last tick, refill, undo, pause, missed load and old marks");
}

void driverChecks(void) {
    supperFlags();
    twoBoats();
    sixTeachers();
    rollBack();
    allStops(false);
    allStops(true);
    oarChecks();
    reliefChecks();
    puts("PASS six lessons, titles, old evidence, both watches, every stop, second chances and one bowl");
}
