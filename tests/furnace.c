#include "pilot.h"
#include "roadtime.h"
#include "hammerbeat.h"
#include <string.h>

static void commandFire(Game *t, unsigned key) {
    assert(t->page == FURNACE_PAGE);
    furnaceInput(t, (Cmd){.hit = key, .held = key});
    assert(validFurnace(&t->p));
}
static void downIron(Game *t, int i, int a) {
    assert(t->page == PLAY && t->p.area == sites[i].area);
    assert(!furnaceVisit(t, i));
    assert(t->page == PLAY && t->p.area == a && validFurnace(&t->p));
    assert(!solid(a, t->p.x, t->p.z, .36f));
}
static void tryFire(Game *t, int i, int mode) {
    assert(t->page == PLAY && t->p.area == sites[i].area);
    assert(!furnaceVisit(t, i) && t->page == FURNACE_PAGE && t->furnace.mode == mode);
}
static void tryModel(Game *t) {
    assert(furnaceVisit(t, HAMMER_RAIL) && furnaceVisit(t, LOAD_TABLE));
    tryFire(t, THREE_HOUSES, STOVE_TRY);
    commandFire(t, A);
    commandFire(t, X);
    assert(t->furnace.answer && !(t->p.furnace & TWO_WARM));
    commandFire(t, RIGHT);
    commandFire(t, A);
    commandFire(t, X);
    assert(t->furnace.mode == STOVE_COLD && (t->p.furnace & THREE_COLD));
    commandFire(t, B);
    tryFire(t, THREE_HOUSES, STOVE_TRY);
    commandFire(t, A);
    commandFire(t, X);
    assert(t->furnace.mode == STOVE_DONE && t->p.xp == 25);
    commandFire(t, A);
    tryFire(t, THREE_HOUSES, STOVE_TRY);
    commandFire(t, A);
    commandFire(t, X);
    commandFire(t, A);
    assert(t->p.xp == 25 && furnaceTask(&t->p, Q_FURNACE)->site == LOAD_TABLE);
}
static void gauges(Game *t, bool reverse) {
    tryFire(t, LOAD_TABLE, DIVIDE_TRY);
    commandFire(t, X);
    assert(t->furnace.answer && !(t->p.furnace & LOAD_CLEAR));
    if (reverse)
        commandFire(t, RIGHT);
    commandFire(t, A);
    commandFire(t, reverse ? RIGHT : LEFT);
    commandFire(t, A);
    commandFire(t, X);
    assert(t->furnace.mode == DIVIDE_DONE && t->p.xp == 60 && (t->p.furnace & LOAD_DIVERTED));
    commandFire(t, A);
    assert(furnaceVisit(t, HAMMER_RAIL) && t->page == PLAY);
}
static void hammerWin(Game *t, int weapon) {
    t->p.weapon = weapon;
    tryFire(t, HAMMER_RAIL, RAM_SIGN);
    commandFire(t, A);
    assert(onActionFloor(t));
    int falls = 0, cooled = 0;
    for (int i = 0; i < 1800 && t->furnace.mode == RAM_RUN; ++i) {
        RailFight *r = &t->furnace.ram;
        if (r->stage == RAM_FALL && r->tick == 1) {
            ++falls;
            RailFight snap = *r;
            controllerAway(t);
            controllerAway(t);
            assert(t->furnace.mode == RAM_PAUSE && !onActionFloor(t));
            commandFire(t, 0);
            commandFire(t, Y);
            assert(t->furnace.advice && t->furnace.mode == RAM_PAUSE);
            commandFire(t, Y);
            assert(!t->furnace.advice && !memcmp(&snap, r, sizeof snap));
            commandFire(t, START);
            assert(onActionFloor(t));
        }
        if (ramCooling(r))
            ++cooled;
        commandFire(t, catchBeat(t));
    }
    assert(t->furnace.mode == RAM_CLEAR && falls == 6 && cooled > 0);
    assert((t->p.furnace & (LOAD_CLEAR | TRUE_TEMPER)) == (LOAD_STRUCK | TRUE_TEMPER));
    assert(t->p.xp == 60);
    commandFire(t, B);
    assert(furnaceVisit(t, LOAD_TABLE) && t->page == PLAY);
}
static void driftStops(const Game *seed) {
    // Walk the full transition graph from its only start position.
    bool reached[20] = {0};
    int q[20] = {DRIFT_HOME}, end = 1;
    reached[DRIFT_HOME] = true;
    int dx[] = {1, -1, 0, 0}, dz[] = {0, 0, 1, -1};
    for (int i = 0; i < end; i++) {
        int at = q[i], n = -1;
        for (int j = 0; j < 4; j++)
            if (craneMove(at, dx[j], dz[j], &n)) {
                assert(n >= 0 && n <= DRIFT_HOME && !driftPost(n));
                if (!reached[n]) {
                    assert(end < 20);
                    reached[n] = true;
                    q[end++] = n;
                }
            }
    }
    assert(reached[0] && end == 13);
    for (int i = 0; i < end; i++) {
        int at = q[i];
        for (int j = 0; at && j < 7; j++) {
            int k = driftHint(at);
            assert(craneMove(at, (k == RIGHT) - (k == LEFT), (k == UP) - (k == DOWN), &at));
        }
        assert(!at && !driftHint(at));
    }
    for (int i = 0; i < 32; i++) {
        Save p = seed->p;
        p.furnace |= SAW_STORE | (unsigned)i * DRIFT_STEP;
        assert(validFurnace(&p) == (i <= DRIFT_HOME && reached[DRIFT_HOME - i]));
    }
}
static void salvage(Game *t) {
    downIron(t, STORE_LADDER, SUNK_STORE);
    assert(furnaceTask(&t->p, Q_FURNACE)->site == FLOAT_CRANE);
    assert(furnaceVisit(t, RUSK_PORTER) && (t->p.furnace & MET_RUSK));
    tryFire(t, FLOAT_CRANE, DRIFT_PANEL);
    commandFire(t, LEFT);
    commandFire(t, DOWN);
    commandFire(t, B);
    downIron(t, LADDER_TOP, FIRST_FURNACE);
    downIron(t, STORE_LADDER, SUNK_STORE);
    tryFire(t, FLOAT_CRANE, DRIFT_PANEL);
    assert(driftAt(t->p.furnace) == 8);
    commandFire(t, X);
    assert(driftAt(t->p.furnace) == 19);
    const unsigned directions[] = {LEFT, DOWN, LEFT, UP, LEFT, DOWN};
    for (int i = 0; i < COUNT(directions); i++)
        commandFire(t, directions[i]);
    assert(t->furnace.mode == DRIFT_DONE && repairReady(t->p.furnace, OLD_FLOAT));
    commandFire(t, A);
    assert(furnaceVisit(t, FLOAT_CRANE));
    downIron(t, LADDER_TOP, FIRST_FURNACE);
}
static void pressJaws(Game *t, bool frost) {
    tryFire(t, FIRE_JIG, JIG_HEAT);
    commandFire(t, A);
    assert(t->furnace.answer && !(t->p.furnace & FIRST_JAW));
    for (int i = 0; i < 2; i++) {
        if (frost) {
            assert(t->p.school & TUB_LESSON);
            commandFire(t, Y);
        }
        for (int j = 0; j < 240; j++) {
            if (frost ? t->furnace.value == 2 : forgePosition(t->furnace.tick) == forgeBand(&t->p))
                break;
            commandFire(t, X);
        }
        assert(!frost || t->furnace.value == 2);
        int tick = t->furnace.tick;
        controllerAway(t);
        assert(t->furnace.mode == JIG_PAUSE);
        commandFire(t, 0);
        commandFire(t, A);
        assert(t->furnace.tick == tick);
        commandFire(t, A);
        if (!i) {
            assert((t->p.furnace & FIRST_JAW) && !repairReady(t->p.furnace, NEW_JAWS));
            commandFire(t, B);
            tryFire(t, FIRE_JIG, JIG_HEAT);
        }
    }
    assert(t->furnace.mode == JIG_READY && repairReady(t->p.furnace, NEW_JAWS));
    commandFire(t, B);
}
static void bringHeat(Game *t, bool grow) {
    downIron(t, BED_ARCH, CROCUS_RUN);
    assert(furnaceVisit(t, EAST_PETAL) && furnaceVisit(t, DEEP_SEAM));
    assert(petalFlow(t->p.furnace) == 1);
    if (grow)
        assert(t->p.school & BED_LESSON);
    tryFire(t, EAST_PETAL, PETAL_DIAL);
    commandFire(t, grow ? X : RIGHT);
    commandFire(t, A);
    assert(petalFlow(t->p.furnace) == 1 && furnaceVisit(t, COOL_ROOT));
    tryFire(t, WEST_PETAL, PETAL_DIAL);
    commandFire(t, grow ? X : LEFT);
    commandFire(t, A);
    assert(petalFlow(t->p.furnace) == 3);
    tryFire(t, COOL_ROOT, SEAM_OPEN);
    commandFire(t, A);
    assert(repairReady(t->p.furnace, OPEN_SEAM) && furnaceVisit(t, WEST_PETAL));
    downIron(t, BED_STAIR, FIRST_FURNACE);
}
static void turnWheel(Game *t, int n) {
    assert(furnaceTask(&t->p, Q_FURNACE)->site == TENDER_WHEEL);
    tryFire(t, TENDER_WHEEL, WHEEL_PICK);
    for (int i = 0; i < 3 && t->furnace.row != n - 1; i++)
        commandFire(t, RIGHT);
    commandFire(t, A);
    assert(t->furnace.mode == WHEEL_CONFIRM);
    commandFire(t, B);
    assert(t->furnace.mode == WHEEL_PICK && !chosenRepair(&t->p));
    commandFire(t, A);
    commandFire(t, A);
    assert(chosenRepair(&t->p) == n && t->p.xp == 135 && completed(&t->p, Q_FURNACE));
    assert(t->furnace.mode == WHEEL_DONE && t->furnace.answer);
    unsigned done = t->p.furnace;
    commandFire(t, A);
    tryFire(t, TENDER_WHEEL, WHEEL_DONE);
    assert(!t->furnace.answer);
    commandFire(t, A);
    assert(t->p.xp == 135 && t->p.furnace == done && furnaceVisit(t, FIRE_JIG));
    downIron(t, WORKS_STAIR, KILN_YARD);
    int total = 0;
    for (int m = 0; m < 1440; m++) {
        t->p.clock = ((m + 18 * 60) % 1440) * MINUTE_TICKS;
        bool warm = n == NEW_JAWS    ? m >= 360 && m < 720
                    : n == OLD_FLOAT ? m < 360 || m >= 1080
                                     : m >= 720 && m < 1080;
        assert(localMinute(&t->p) == m && tenderHours(&t->p) == warm);
        total += warm;
        t->p.hp = 62;
        assert(furnaceVisit(t, WASH_LINE) && t->p.hp == (warm ? 100 : 62));
        assert(t->p.furnace == done && t->p.xp == 135);
    }
    assert(total == (n == OLD_FLOAT ? 720 : 360));
}
// Use the ordinary banks once per repair. Arrive on the last tick of
// the previous shift and check a dawn that wraps the saved day counter.
static void nextShift(Save p, int repair) {
    int minute = repair == OLD_FLOAT ? 1080 : repair == OPEN_SEAM ? 720 : 360;
    p.clock = ((minute + 1080) % 1440 * MINUTE_TICKS + DAY_TICKS - 1) % DAY_TICKS;
    p.sunrises = 99999;
    Save back;
    assert(valid(&p) && !tenderHours(&p));
    assert(writeSave(2, &p) && load(2, &back) == SLOT_READY);
    assert(valid(&back) && back.clock == p.clock && back.sunrises == p.sunrises);
    ShiftHours shift = dryingShift(&back);
    assert(shift.start == minute && !tenderHours(&back) && ticksToMinute(&back, minute) == 1);
    passTime(&back, 1);
    assert(tenderHours(&back) && localMinute(&back) == minute && !ticksToMinute(&back, minute));
    assert(back.sunrises == (repair == NEW_JAWS ? 0 : 99999));
    assert(back.xp == p.xp && back.furnace == p.furnace && valid(&back));
}
static void threeHands(const Game *base) {
    for (int hand = 0; hand < HANDS; hand++) {
        Game t = *base;
        tryFire(&t, HAMMER_RAIL, RAM_SIGN);
        commandFire(&t, A);
        unsigned key = hand == ICE_HAND ? A : hand == BRIGHT_HAND ? Y : R;
        commandFire(&t, key);
        assert(!t.furnace.ram.recover);
        t.p.school = SCHOOL_LESSONS;
        commandFire(&t, key);
        RailFight *r = &t.furnace.ram;
        assert(r->recover && r->spell == hand);
        if (hand == ICE_HAND)
            assert(!r->heat && r->chill);
        while (r->stage == RAM_LIFT)
            commandFire(&t, 0);
        assert((hand == BRIGHT_HAND) == ramLoose(&t));
        if (hand == GREEN_HAND) {
            while (r->stage == RAM_FALL)
                commandFire(&t, 0);
            assert(!r->vine && r->parried && !r->spoiled);
        }
        commandFire(&t, START);
        commandFire(&t, B);
        assert(t.page == PLAY && t.p.furnace == base->p.furnace);
    }
}
void furnaceChecks(void) {
    Game seed = {.page = PLAY,
                 .p = {.area = KILN_YARD,
                       .hp = 100,
                       .ember = ENTERED_EMBER,
                       .ashbank = BREAD_DELIVERED,
                       .bellows = GREY_DELIVERED,
                       .debt = CASE_BEGUN}};
    assert(!furnaceOpen(&seed.p) && furnaceVisit(&seed, IRON_STAIR) && !seed.p.furnace);
    seed.p.debt = HEARING_SETTLED;
    assert(validDebt(&seed.p) && furnaceOpen(&seed.p) && validFurnace(&seed.p));
    assert(furnaceTask(&seed.p, Q_FURNACE)->site == IRON_STAIR);
    downIron(&seed, IRON_STAIR, FIRST_FURNACE);
    assert(furnaceTask(&seed.p, Q_FURNACE)->site == MALKA);
    Game alone = seed;
    tryModel(&alone);
    assert(!(alone.p.furnace & MET_MALKA) && (alone.p.furnace & TWO_WARM));
    assert(furnaceVisit(&seed, MALKA) && (seed.p.furnace & MET_MALKA));
    assert(furnaceTask(&seed.p, Q_FURNACE)->site == THREE_HOUSES);
    const unsigned impossible[] = {TWO_WARM,  LOAD_STRUCK, LOAD_DIVERTED, TRUE_TEMPER, FIRST_JAW,
                                   TWIN_JAWS, MET_RUSK,    DRIFT_STEP,    FOUND_SEAM,  WEST_CUT,
                                   EAST_CUT,  CHANNEL_CUT, WHEEL_STEP,    1u << 25};
    for (int i = 0; i < COUNT(impossible); i++) {
        Save p = seed.p;
        p.furnace |= impossible[i];
        assert(!validFurnace(&p));
    }
    Game scout = seed;
    downIron(&scout, STORE_LADDER, SUNK_STORE);
    assert(furnaceVisit(&scout, FLOAT_CRANE) &&
           furnaceTask(&scout.p, Q_FURNACE)->site == LADDER_TOP);
    downIron(&scout, LADDER_TOP, FIRST_FURNACE);
    downIron(&scout, BED_ARCH, CROCUS_RUN);
    assert(furnaceVisit(&scout, DEEP_SEAM) && furnaceVisit(&scout, WEST_PETAL));
    downIron(&scout, BED_STAIR, FIRST_FURNACE);
    tryModel(&seed);
    threeHands(&seed);
    int arms[] = {0, SWORD, STAFF, MAUL, BOW};
    for (int i = 0; i < COUNT(arms); i++)
        for (int j = 0; j < 4; j++) {
            Game t = seed;
            t.opt.mode = j & 1;
            if (j & 2)
                t.p.pets |= WALKIES;
            hammerWin(&t, arms[i]);
        }
    Game rest = seed;
    tryFire(&rest, HAMMER_RAIL, RAM_SIGN);
    commandFire(&rest, A);
    for (int i = 0; i < 1400 && rest.furnace.mode == RAM_RUN; i++)
        commandFire(&rest, 0);
    assert(rest.furnace.mode == RAM_LOST && rest.p.furnace == seed.p.furnace);
    assert(rest.sound == HURT);
    commandFire(&rest, B);
    gauges(&rest, true);
    driftStops(&rest);
    for (int n = 1; n <= 3; n++)
        for (int order = 0; order < 8; order++) {
            Game t = seed;
            if (order & 1) {
                t.p.debt |= ALL_THE_NAMES;
                // A student sent by Cress has already reached Osier and
                // learned both foundation spells before the forge visit.
                t.p.ember = EMBER_BITS & ~SEAM_TODAY;
                t.p.knock = ENTERED_BOUGH | MET_JOSS;
                t.p.deep = ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW;
                t.p.frost = FROST_KNOWN;
                t.p.lake = SAW_OSIER;
                t.p.school = ENTERED_GLASS | MET_CRESS | TUB_LESSON | BED_LESSON;
            }
            if (order & 2) {
                t.p.flags |= ARMED;
                hammerWin(&t, SWORD);
            } else
                gauges(&t, order & 1);
            tryFire(&t, TENDER_WHEEL, WHEEL_PICK);
            commandFire(&t, A);
            assert(t.furnace.answer && !chosenRepair(&t.p));
            commandFire(&t, B);
            if (n == OPEN_SEAM || (order & 4))
                bringHeat(&t, order & 1);
            if (n == OLD_FLOAT || (order & 4))
                salvage(&t);
            if (n == NEW_JAWS || (order & 4))
                pressJaws(&t, order & 1);
            turnWheel(&t, n);
            if (order == 7)
                nextShift(t.p, n);
        }
    puts("PASS both hearings, two loads and three repairs alone and together, every crane stop and "
         "shift minute");
    puts("PASS triphammer with all weapons or bare hands, both modes, Sasha, spells, loss, switch "
         "and disconnect");
}

static void touchFire(int site, int mode) {
    strollTo(site);
    if (nearest(&g) != site)
        fprintf(stderr, "Expected %s, got %d at %.2f %.2f\n", sites[site].name, nearest(&g), g.p.x,
                g.p.z);
    assert(nearest(&g) == site);
    press(A);
    assert(valid(&g.p));
    if (mode < 0)
        assert(g.page == PLAY && g.p.area == -mode);
    else
        assert(g.page == FURNACE_PAGE && g.furnace.mode == mode);
}

static void runTriphammer(void) {
    touchFire(HAMMER_RAIL, RAM_SIGN);
    mark("underTenTons");
    press(A);
    unsigned last = 0;
    int opening = 0;
    bool windup = false, contact = false, cold = false, open = false, doubleBlow = false;
    for (int i = 0; i < 1800 && g.furnace.mode == RAM_RUN; i++) {
        const RailFight *r = &g.furnace.ram;
        // Leave the cotter in view before striking. A first-tick hit
        // would hide the entire opening from the presentation check.
        opening = r->stage == RAM_EXPOSED ? opening + 1 : 0;
        unsigned key = opening && opening < 32 ? 0 : catchBeat(&g);
        if (key == X && (last & X) && g.p.weapon != BOW)
            key = 0;
        Cmd c = {.hit = key & ~last, .held = key};
        last = key;
        if (!windup && r->stage == RAM_LIFT && r->tick < 22) {
            markHeld("letItFall", c);
            windup = true;
        } else if (!contact && r->stage == RAM_FALL && r->tick == 3) {
            markHeld("catchOne", c);
            contact = true;
        } else if (!open && opening == 17) {
            markHeld("aLoosePin", c);
            open = true;
        } else if (!cold && r->stage == RAM_REST && ramCooling(r)) {
            markHeld("coolGrate", c);
            cold = true;
        } else if (!doubleBlow && r->stage == RAM_FALL && r->beat == 1 && r->tick == 12) {
            markHeld("secondFall", c);
            doubleBlow = true;
        } else
            cmd(c);
    }
    assert(windup && contact && open && cold && doubleBlow);
    assert(g.furnace.mode == RAM_CLEAR && (g.p.furnace & TRUE_TEMPER));
    mark("restTheHammers");
    press(A);
}

static void carryHeat(bool old) {
    touchFire(BED_ARCH, -CROCUS_RUN);
    look(0, 2, .13f);
    mark("crocusRun");
    strollTo(DEEP_SEAM);
    signSays(DEEP_SEAM, "root", "wasteHeat");
    touchFire(WEST_PETAL, PETAL_DIAL);
    press(old ? X : LEFT);
    mark("longWhiteRoot");
    press(A);
    assert(petalFlow(g.p.furnace) == 2);
    look(3, 1, .08f);
    mark("halfTheBed");
    touchFire(EAST_PETAL, PETAL_DIAL);
    press(old ? X : RIGHT);
    press(A);
    assert(petalFlow(g.p.furnace) == 3);
    touchFire(COOL_ROOT, SEAM_OPEN);
    mark("spareHeat");
    press(A);
    look(0, -1, .18f);
    mark("warmFlowers");
    touchFire(BED_STAIR, -FIRST_FURNACE);
}

static void hookFloat(void) {
    touchFire(STORE_LADDER, -SUNK_STORE);
    look(0, 3, .1f);
    mark("sunkStore");
    strollTo(RUSK_PORTER);
    signSays(RUSK_PORTER, "hook", "thePorter");
    touchFire(FLOAT_CRANE, DRIFT_PANEL);
    mark("overThePool");
    press(Y);
    mark("floatHook");
    press(LEFT);
    pauseSteps(18);
    press(DOWN);
    pauseSteps(20);
    mark("byThePost");
    press(B);
    resumeTrip();
    touchFire(FLOAT_CRANE, DRIFT_PANEL);
    assert(driftAt(g.p.furnace) == 8);
    press(LEFT);
    pauseSteps(19);
    press(UP);
    pauseSteps(18);
    press(LEFT);
    pauseSteps(19);
    press(DOWN);
    assert(g.furnace.mode == DRIFT_DONE && repairReady(g.p.furnace, OLD_FLOAT));
    pauseSteps(28);
    mark("brassPea");
    press(A);
    touchFire(LADDER_TOP, -FIRST_FURNACE);
}

static void makeBothJaws(bool old) {
    touchFire(FIRE_JIG, JIG_HEAT);
    mark("firstJaw");
    for (int i = 0; i < 2; i++) {
        if (old)
            press(Y);
        for (int j = 0; j < 240; j++) {
            if (old ? g.furnace.value == 2 : forgePosition(g.furnace.tick) == forgeBand(&g.p))
                break;
            cmd((Cmd){0});
        }
        if (i)
            mark("secondJaw");
        press(A);
        if (!i) {
            assert(g.p.furnace & FIRST_JAW);
            press(B);
            resumeTrip();
            touchFire(FIRE_JIG, JIG_HEAT);
        }
    }
    assert(g.furnace.mode == JIG_READY && repairReady(g.p.furnace, NEW_JAWS));
    mark("twoFreshJaws");
    press(B);
}

void worksWalk(enum Repair shift) {
    assert(shift >= NEW_JAWS && shift <= OPEN_SEAM);
    bool old = shift == OPEN_SEAM;
    assert(g.page == PLAY && g.p.area == FIELD && completed(&g.p, Q_DEBT) && !g.p.furnace);
    unsigned debt = g.p.debt;
    int xp = g.p.xp, coins = g.p.gold;
    strollTo(bellSite(MAP_VALE));
    ringFor(MAP_EMBER);
    touchFire(WHITE_ARCH, -ASHBANK);
    touchFire(KILN_GATE, -KILN_YARD);
    look(-9.24f, -.39f, .08f);
    mark("ironStair");
    strollTo(WASH_LINE);
    signSays(WASH_LINE, "ice", "stiffSocks");
    touchFire(IRON_STAIR, -FIRST_FURNACE);
    look(0, 4, .09f);
    mark("firstFurnace");
    if (g.p.tracked != Q_FURNACE) {
        press(SELECT);
        for (int i = 0; i < QUEST_COUNT && g.row != Q_FURNACE; i++)
            press(DOWN);
        assert(g.row == Q_FURNACE);
        press(X);
    }
    press(SELECT);
    mark("aLittleStove");
    press(A);
    assert(g.page == MAP);
    mark("furnacePlan");
    press(B);
    press(B);
    strollTo(MALKA);
    signSays(MALKA, "stove", "chiefEngineer");
    touchFire(THREE_HOUSES, STOVE_TRY);
    press(A);
    press(RIGHT);
    press(A);
    mark("everyTap");
    press(X);
    assert(g.furnace.mode == STOVE_COLD);
    pauseSteps(13);
    mark("oneGone");
    pauseSteps(10);
    mark("twoGone");
    pauseSteps(30);
    mark("threeCold");
    press(A);
    press(A);
    press(X);
    assert(g.furnace.mode == STOVE_DONE && g.p.xp == xp + 25);
    mark("twoWarm");
    press(A);
    if (old)
        runTriphammer();
    else {
        touchFire(LOAD_TABLE, DIVIDE_TRY);
        press(A);
        press(LEFT);
        press(A);
        mark("tenTons");
        press(X);
        assert(g.furnace.mode == DIVIDE_DONE);
        mark("sharedWeight");
        press(A);
    }
    assert(g.p.xp == xp + 60);
    resumeTrip();
    if (old)
        carryHeat(true);
    makeBothJaws(old);
    hookFloat();
    if (!old)
        carryHeat(false);
    touchFire(SHIFT_ROTA, WORK_ROTA);
    mark("workRota");
    press(B);
    look(0, 10.24f, .1f);
    mark("eastWheel");
    touchFire(TENDER_WHEEL, WHEEL_PICK);
    mark("threeRepairs");
    press(A);
    assert(g.furnace.mode == WHEEL_CONFIRM);
    press(B);
    assert(!chosenRepair(&g.p) && g.furnace.mode == WHEEL_PICK);
    for (int i = NEW_JAWS; i < (int)shift; i++)
        press(RIGHT);
    press(A);
    mark("oneShift");
    press(A);
    assert(chosenRepair(&g.p) == (int)shift && completed(&g.p, Q_FURNACE));
    mark("firstShift");
    press(A);
    resumeTrip();
    touchFire(TENDER_WHEEL, WHEEL_DONE);
    mark("shiftAfterShift");
    assert(g.p.xp == xp + 135);
    press(A);
    touchFire(WORKS_STAIR, -KILN_YARD);
    look(9, -.39f, .07f);
    mark("pegsOfIron");
    strollTo(WASH_LINE);
    signSays(WASH_LINE, shift == NEW_JAWS ? "hot towel" : old ? "linen" : "blanket", "atTheWash");
    touchFire(YARD_LANE, -ASHBANK);
    strollTo(LINT);
    signSays(LINT, shift == NEW_JAWS ? "socks" : old ? "sheet" : "blankets", "outOfTheOven");
    touchFire(ASH_OUT, -EMBERFALL);
    ringFor(MAP_VALE);
    resumeTrip();
    assert(g.page == PLAY && g.p.area == FIELD && g.p.tracked == Q_FURNACE);
    assert(g.p.xp == xp + 135 && g.p.gold == coins && g.p.debt == debt);
    printf("Works %x, %d XP, %d coins\n", g.p.furnace, g.p.xp, g.p.gold);
}
