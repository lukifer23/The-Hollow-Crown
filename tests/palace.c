#include "charge.h"
#include "roadtime.h"

static void atHouse(Game *t, int site, int mode) {
    assert(t->page == PLAY && t->p.area == sites[site].area);
    assert(!palaceVisit(t, site));
    if (mode < 0) {
        assert(t->page == PLAY && t->p.area == -mode);
        assert(!occupied(t, t->p.area, t->p.x, t->p.z, .32f));
        assert(nearest(t) < 0);
    } else
        assert(t->page == PALACE_PAGE && t->palace.mode == mode);
    assert(validPalace(&t->p));
}

static void tap(Game *t, unsigned key) {
    assert(t->page == PALACE_PAGE);
    palaceInput(t, (Cmd){.hit = key, .held = key});
    assert(validPalace(&t->p));
}

static void pointsTo(const Game *t, int site) {
    const Task *task = palaceTask(&t->p, Q_WINTER);
    assert(task && task->site == site && t->p.area == sites[site].area);
    assert(questStep(t, Q_WINTER)->site == site);
    assert(*palaceHint(&t->p, Q_WINTER));
    assert(!completed(&t->p, Q_WINTER));
}

static void moveOne(Game *t, int room, int dir) {
    int n = palaceFire(&t->p, room);
    int to = (room + 1 + dir) % 3;
    int before = palaceFire(&t->p, to);
    unsigned k = t->p.palace;
    atHouse(t, LOFT_PIPE + room, MOVE_FIRE);
    tap(t, Y);
    if (dir)
        tap(t, RIGHT);
    assert(t->p.palace == k);
    tap(t, A);
    if (n == 1) {
        assert(t->page == PALACE_PAGE && t->palace.result && t->p.palace == k);
        tap(t, B);
        return;
    }
    assert(t->page == PLAY && t->save);
    assert(palaceFire(&t->p, room) == n - 1 && palaceFire(&t->p, to) == before + 1);
}

static void balance(Game *t) {
    int first = firstEmber(&t->p) == LOFT_COAL ? 0 : firstEmber(&t->p) == BREAD_COAL ? 1 : 2;
    pointsTo(t, LOFT_PIPE + first);
    assert(palaceVisit(t, COURT_RISE) && palaceVisit(t, PALACE_LIFT));
    atHouse(t, GLASS_RING, UNDER_GLASS);
    tap(t, A);
    moveOne(t, first, 0);
    pointsTo(t, LOFT_PIPE + first);
    moveOne(t, first, 1);
    pointsTo(t, COURT_RISE);
    assert(palaceVisit(t, LOFT_PIPE + first) && t->page == PLAY);
}

static void placeCrews(Game *t) {
    bool high = t->p.area == UPPER_GEAR;
    pointsTo(t, high ? UPPER_CREW : LOWER_CREW);
    atHouse(t, high ? UPPER_CREW : LOWER_CREW, CREW_TABLE);
    if (high)
        tap(t, LEFT);
    tap(t, DOWN);
    tap(t, RIGHT);
    tap(t, A);
    tap(t, DOWN);
    tap(t, RIGHT);
    tap(t, X);
    assert(t->palace.mode == CREW_RESULT);
    for (int i = 0; i < 6 * BEAT_TIME && t->palace.mode == CREW_RESULT; i++)
        tap(t, 0);
    assert(t->palace.mode == GEAR_TURNS && palaceMethod(t->p.palace, high) == BY_CREWS);
    tap(t, B);
    assert(palaceVisit(t, high ? UPPER_RAIL : LOWER_RAIL));
    assert(!(t->p.palace & SCORE_STATE));
    pointsTo(t, high ? UPPER_RISE : LOWER_RISE);
}

static void springPost(const Save *p, bool common) {
    Game bath = {.page = PLAY, .p = *p};
    bath.p.area = EMBERFALL;
    bath.p.hp = 23;
    bath.mana = bath.energy = 0;
    const char *line = emberVisit(&bath, HOT_SPRING);
    assert(bath.p.hp == 100 && bath.mana == 100 && bath.energy == 100);
    if (!(p->palace & DAWN_PLATE)) {
        assert(line && strstr(line, "NO DIVING") && bath.page == PLAY);
        assert(!strcmp(liveSite(&bath, HOT_SPRING).name, sites[HOT_SPRING].name));
        return;
    }
    assert(!line && bath.page == PALACE_PAGE && bath.palace.mode == DAY_SERVICE);
    assert(strstr(liveSite(&bath, HOT_SPRING).name, common ? "Watch" : "Brick cart"));
    unsigned exits[] = {B, A, B | X, A | X};
    for (int i = 0; i < COUNT(exits); i++) {
        Game stay = bath;
        tap(&stay, exits[i]);
        assert(stay.page == PLAY && stay.p.area == EMBERFALL && !stay.save);
        assert(!memcmp(&stay.p, &bath.p, sizeof *p));
    }
    for (int hour = 0; hour < 24; hour++) {
        Game ride = bath;
        ride.p.clock = hour * 60 * MINUTE_TICKS;
        Save expected = ride.p;
        if (!common && !tenderHours(&expected))
            passTime(&expected, ticksToMinute(&expected, dryingShift(&expected).start));
        tap(&ride, X);
        assert(ride.page == PLAY && ride.p.area == (common ? WINTER_TABLE : KILN_YARD));
        assert(ride.p.clock == expected.clock && ride.p.sunrises == expected.sunrises);
        assert(!occupied(&ride, ride.p.area, ride.p.x, ride.p.z, .32f));
        assert(ride.p.palace == p->palace && ride.p.xp == p->xp && ride.p.gold == p->gold);
        assert(ride.p.audience == p->audience && ride.p.ashbank == p->ashbank);
        assert(common || tenderHours(&ride.p));
    }
}

static void sitDown(Game *t, bool common, int food) {
    Save *p = &t->p;
    pointsTo(t, SPEAKING_TABLE);
    atHouse(t, SPEAKING_TABLE, LAST_ORDER);
    for (int i = 0; i < 4; i++)
        tap(t, A);
    assert(t->palace.mode == HEAR_BOTH);
    if (common)
        tap(t, DOWN);
    tap(t, A);
    assert(t->palace.mode == SIGN_SETTLEMENT && !(p->palace & FAMILY_FIRE));
    tap(t, B);
    assert(t->palace.row == common && !(p->palace & FAMILY_FIRE));
    tap(t, A);
    tap(t, A);
    assert(t->palace.mode == CARRY_KEYS &&
           (p->palace & FAMILY_FIRE) == (common ? WATCHED_FIRE : STREET_FIRES));
    tap(t, A);
    pointsTo(t, PALACE_DOWN);
    atHouse(t, PALACE_DOWN, -WINTER_COURT);
    pointsTo(t, FLUE_OUT);
    atHouse(t, PALACE_LIFT, -WINTER_TABLE);
    atHouse(t, SPEAKING_TABLE, CARRY_KEYS);
    tap(t, A);
    atHouse(t, PALACE_DOWN, -WINTER_COURT);
    atHouse(t, FLUE_OUT, -FIRST_FURNACE);
    pointsTo(t, WORKS_STAIR);
    assert(!furnaceVisit(t, WORKS_STAIR));
    pointsTo(t, YARD_LANE);
    assert(nearest(t) < 0);
    assert(!abbeyVisit(t, YARD_LANE));
    assert(nearest(t) < 0);
    pointsTo(t, BREAD_STOOL);
    // Read the same boards again. The old order cannot overrule a
    // settlement or a witness, including after a declined audience.
    Game overlook = *t;
    overlook.p.area = HIGH_WALK;
    overlook.p.audience |= SEEN_WALK;
    overlook.save = 0;
    assert(validAudience(&overlook.p) && validPalace(&overlook.p));
    assert(strstr(audienceVisit(&overlook, STEAM_RULE), common ? "both keys" : "Each street"));
    assert(strstr(audienceVisit(&overlook, LOFT_LIGHT), common ? "lamps" : "shutters"));
    overlook.p.area = RELAY_ROOM;
    const char *key = audienceVisit(&overlook, TWO_KEYS);
    assert(strstr(key, common ? (p->audience & ON_THE_STREET ? "street key" : "Two lines")
                             : (p->audience & ON_THE_STREET ? "Cart shed" : "Six carts")));
    assert(!overlook.save && overlook.p.xp == p->xp && overlook.p.palace == p->palace);
    // The street can change before the traveler ever stopped to read
    // the plate, inspect the soot or wait for the bell.
    Game street = *t;
    street.p.ashbank &= ~(READ_CROWN | SOOT_RING | STOOD_WATCH);
    assert(strstr(liveSite(&street, ASH_WATCH).name, "evening bench"));
    assert(strstr(palaceAsk(&street, ASH_WATCH), common ? "lamp" : "windows"));
    assert(strstr(ashVisit(&street, TOWER_PLATE), common ? "two hooks" : "street names"));
    assert(strstr(ashVisit(&street, SOOT_PIPE), "All warm"));
    assert((street.p.ashbank & (READ_CROWN | SOOT_RING)) == (READ_CROWN | SOOT_RING));
    street.save = 0;
    assert(ashVisit(&street, TOWER_PLATE) && ashVisit(&street, SOOT_PIPE));
    assert(!street.save && street.p.xp == p->xp);
    p->clock = 19 * 60 * MINUTE_TICKS;
    assert(ashDusk(p) && !ashDraw(p) && !breakfastHour(p));
    atHouse(t, BREAD_STOOL, FIRST_SEAT);
    tap(t, A);
    tap(t, B);
    tap(t, B);
    assert(t->page == PLAY && !(p->palace & DAWN_PLATE));
    springPost(p, common);
    int xp = p->xp;
    atHouse(t, BREAD_STOOL, FIRST_SEAT);
    tap(t, A);
    for (int i = 0; i < food; i++)
        tap(t, DOWN);
    tap(t, A);
    assert(t->palace.mode == AFTER_BREAD);
    assert((p->palace & DAWN_PLATE) == (unsigned)(food + 1) * PLATE_STEP);
    assert(breakfastHour(p) && p->hp == 100 && completed(p, Q_WINTER));
    assert(p->xp == (xp > MAX_XP - 180 ? MAX_XP : xp + 180));
    assert(t->palace.result == p->xp - xp && !palaceTask(p, Q_WINTER));
    tap(t, B);
    unsigned settled = p->palace;
    springPost(p, common);
    xp = p->xp;
    atHouse(t, BREAD_STOOL, DAY_SERVICE);
    tap(t, B);
    assert(t->page == PLAY && p->area == ASHBANK);
    atHouse(t, BREAD_STOOL, DAY_SERVICE);
    tap(t, A);
    assert(t->page == PLAY &&
           (common ? p->area == WINTER_TABLE : (p->area == KILN_YARD && tenderHours(p))));
    assert(!occupied(t, p->area, p->x, p->z, .32f));
    assert(p->xp == xp && p->palace == settled);
}

// Continue each of the real Audience fixtures BEFORE the optional
// return to the Queen. A sealed reply can stay sealed all the way.
void winterBranches(const Save *sworn) {
    for (int common = 0; common <= 1; common++) {
        Game t = {.page = PLAY, .p = *sworn};
        Save *p = &t.p;
        assert(palaceOpen(p) && !p->palace);
        pointsTo(&t, WEST_FLUE);
        if (common) {
            assert(!audienceVisit(&t, RELAY_STEPS));
            pointsTo(&t, BRASS_CRADLE);
            atHouse(&t, BRASS_CRADLE, -WINTER_COURT);
        } else
            atHouse(&t, WEST_FLUE, -WINTER_COURT);
        balance(&t);
        atHouse(&t, COURT_RISE, -LOWER_GEAR);
        placeCrews(&t);
        atHouse(&t, LOWER_RISE, -UPPER_GEAR);
        placeCrews(&t);
        atHouse(&t, UPPER_RISE, -WINTER_TABLE);
        // Leave before speaking, without taking the lift. Returning
        // must neither pick a settlement nor reset the crew rhythms.
        unsigned plates = p->palace;
        atHouse(&t, RING_DESCENT, -UPPER_GEAR);
        atHouse(&t, UPPER_RISE, -WINTER_TABLE);
        assert(p->palace == plates && p->xp == sworn->xp);
        sitDown(&t, common, chosenRepair(p) - 1);
        assert(p->audience == sworn->audience && p->debt == sworn->debt &&
               p->furnace == sworn->furnace && p->xp == sworn->xp + 180);
        assert(completed(p, Q_AUDIENCE) && validAudience(p));
    }
}

static Game unlit(void) {
    Game t = {.page = PLAY, .p = {.area = FIRST_FURNACE, .hp = 100, .tracked = Q_AUDIENCE}};
    keepKey(&t.p);
    return t;
}

static void roundTrip(Game *t) {
    Save back;
    Save *p = &t->p;
    assert(valid(p));
    assert(writeSave(2, p) && load(2, &back) == SLOT_READY);
    assert(valid(&back) && validPalace(&back));
    assert(p->area == back.area && p->tracked == back.tracked && p->xp == back.xp);
    assert(p->furnace == back.furnace && p->audience == back.audience && p->debt == back.debt &&
           p->palace == back.palace);
    *t = (Game){.page = PLAY, .p = back};
}

static void sixFires(void) {
    Game t = unlit();
    t.p.tracked = Q_AUDIENCE;
    atHouse(&t, WEST_FLUE, -WINTER_COURT);
    assert(t.p.tracked == Q_WINTER);
    int possible = 0;
    for (int a = 0; a < 16; a++) {
        unsigned state = INTO_COURT | a * FLUE_STEP;
        t.p.palace = state;
        assert(validPalace(&t.p) == (a / 4 + a % 4 <= 3));
        if (!validPalace(&t.p))
            continue;
        ++possible;
        int sum = 0;
        for (int i = 0; i < 3; i++) {
            int n = palaceFire(&t.p, i);
            assert(n >= 1 && n <= 4);
            sum += n;
            if ((state & FLUE_STATE) != FIRES_EVEN) {
                for (int d = 0; d <= 1; d++) {
                    moveOne(&t, i, d);
                    t.p.palace = state;
                }
            }
        }
        assert(sum == 6);
        // Follow the actual instruction. Every such arrangement
        // must yield to at most two moves, including the last move.
        for (int i = 0; i < 2 && (t.p.palace & FLUE_STATE) != FIRES_EVEN; i++) {
            int from = questStep(&t, Q_WINTER)->site - LOFT_PIPE;
            assert((unsigned)from < 3 && palaceFire(&t.p, from) > 2);
            moveOne(&t, from, palaceFire(&t.p, (from + 1) % 3) != 1);
        }
        pointsTo(&t, COURT_RISE);
    }
    assert(possible == 10);
}

static void onTheChain(void) {
    Game t = unlit();
    t.p.tracked = Q_BELL;
    t.p.flags |= HEARD;
    atHouse(&t, WEST_FLUE, -WINTER_COURT);
    assert(t.p.tracked == Q_BELL);
    moveOne(&t, 1, 1);
    atHouse(&t, PLUMB_CHAIN, -PLUMB_CELLAR);
    pointsTo(&t, HANG_WEIGHT);
    atHouse(&t, HANG_WEIGHT, TAKE_PLUMB);
    tap(&t, B);
    pointsTo(&t, HANG_WEIGHT);
    atHouse(&t, BACK_CHAIN, -WINTER_COURT);
    pointsTo(&t, BREAD_PIPE);
    atHouse(&t, PLUMB_CHAIN, -PLUMB_CELLAR);
    atHouse(&t, HANG_WEIGHT, TAKE_PLUMB);
    tap(&t, A);
    assert(t.palace.result && !(t.p.palace & PLUMMET));
    tap(&t, Y);
    tap(&t, RIGHT);
    tap(&t, A);
    assert(t.p.palace & PLUMMET);
    assert(palaceVisit(&t, HANG_WEIGHT));
    pointsTo(&t, BACK_CHAIN);
    atHouse(&t, BACK_CHAIN, -WINTER_COURT);
    pointsTo(&t, BREAD_PIPE);
    atHouse(&t, BREAD_PIPE, MOVE_FIRE);
    tap(&t, L);
    tap(&t, B);
    assert(!(t.p.palace & FLUE_STATE) && (t.p.palace & PLUMMET));
    atHouse(&t, CRADLE_OUT, -RELAY_ROOM);
    pointsTo(&t, BRASS_CRADLE);
    atHouse(&t, BRASS_CRADLE, -WINTER_COURT);
    balance(&t);
    assert(t.p.tracked == Q_BELL);
}

static void checkDrum(bool high) {
    Game t = unlit();
    int n = high ? 5 : 4;
    t.p.area = high ? UPPER_GEAR : LOWER_GEAR;
    unsigned k = INTO_COURT | FIRES_EVEN | FIRST_GEAR;
    if (high)
        k |= BY_CREWS * LOW_STEP | LAST_GEAR;
    int total = 0, solved = 0;
    for (int i = 0; i < 128; i++) {
        t.p.palace = k | i * SCORE_STEP;
        assert(validPalace(&t.p) == (i < n * n * n));
        if (!validPalace(&t.p))
            continue;
        total++;
        unsigned before = t.p.palace;
        atHouse(&t, high ? UPPER_CREW : LOWER_CREW, CREW_TABLE);
        for (int crew = 0; crew < 3; crew++) {
            int step = gearShift(before, high, crew);
            tap(&t, LEFT);
            assert(gearShift(t.p.palace, high, crew) == (step + n - 1) % n);
            tap(&t, RIGHT);
            assert(t.p.palace == before);
            tap(&t, DOWN);
        }
        // Evaluate the printed parts independently, including the wrap.
        int fault = n;
        for (int b = 0; b < n; b++) {
            int rope = (b + n - i % n) % n;
            int loaf = (b + n - i / n % n) % n;
            int wash = (b + n - i / n / n) % n;
            int count = (rope <= high) + (loaf <= 1 + high) + (!wash || wash == 2);
            assert(count == gearBeat(before, high, b));
            if (count != 1 + (b >= 3) && fault == n)
                fault = b;
        }
        tap(&t, X);
        assert(t.palace.mode == CREW_RESULT && t.palace.result == fault);
        tap(&t, A);
        if (fault < n) {
            assert(t.palace.mode == CREW_RESULT && t.p.palace == before);
            tap(&t, A);
            tap(&t, L);
            assert(t.p.palace == k);
        } else {
            solved++;
            assert(t.palace.mode == GEAR_TURNS && palaceMethod(t.p.palace, high) == BY_CREWS);
        }
        tap(&t, B);
    }
    assert(total == (high ? 125 : 64) && solved == (high ? 2 : 4));
}

static void interrupted(void) {
    Game t = unlit();
    roundTrip(&t);
    atHouse(&t, WEST_FLUE, -WINTER_COURT);
    moveOne(&t, 1, 1);
    roundTrip(&t);
    pointsTo(&t, BREAD_PIPE);
    moveOne(&t, 1, 0);
    atHouse(&t, COURT_RISE, -LOWER_GEAR);
    assert(palaceVisit(&t, LOWER_RISE));
    atHouse(&t, LOWER_CREW, CREW_TABLE);
    tap(&t, LEFT);
    tap(&t, DOWN);
    tap(&t, A);
    tap(&t, X);
    unsigned set = t.p.palace;
    roundTrip(&t);
    assert(t.p.palace == set);
    atHouse(&t, LOWER_OUT, -WINTER_COURT);
    pointsTo(&t, COURT_RISE);
    atHouse(&t, COURT_RISE, -LOWER_GEAR);
    atHouse(&t, LOWER_RAIL, SIGNED_RAIL);
    tap(&t, A);
    for (int i = 0; i < 100; i++)
        tap(&t, 0);
    assert(onActionFloor(&t));
    controllerAway(&t);
    RailFight saved = t.palace.rail;
    assert(t.palace.mode == GLOVE_BREAK && !onActionFloor(&t));
    controllerAway(&t);
    tap(&t, 0);
    assert(!memcmp(&t.palace.rail, &saved, sizeof saved));
    tap(&t, START);
    for (int i = 0; i < 1500 && onActionFloor(&t); i++)
        tap(&t, 0);
    assert(t.palace.mode == GLOVE_LOST && t.p.hp == 100 && t.p.palace == set);
    tap(&t, A);
    tap(&t, SELECT);
    tap(&t, B);
    atHouse(&t, LOWER_CREW, CREW_TABLE);
    assert(t.p.palace == set);
    tap(&t, L);
    tap(&t, B);
    placeCrews(&t);
    roundTrip(&t);
    atHouse(&t, LOWER_RISE, -UPPER_GEAR);
    placeCrews(&t);
    atHouse(&t, UPPER_RISE, -WINTER_TABLE);
    atHouse(&t, PALACE_DOWN, -WINTER_COURT);
    roundTrip(&t);
    pointsTo(&t, PALACE_LIFT);
    atHouse(&t, PALACE_LIFT, -WINTER_TABLE);
    t.p.gold = 9999;
    t.p.xp = MAX_XP - 1;
    sitDown(&t, true, 1);
    roundTrip(&t);
    assert(t.p.gold == 9999 && t.p.xp == MAX_XP);
    atHouse(&t, SPEAKING_TABLE, CARRY_KEYS);
    tap(&t, A);
    assert(!palaceTask(&t.p, Q_WINTER) && completed(&t.p, Q_WINTER));
}

void palaceChecks(void) {
    sixFires();
    onTheChain();
    checkDrum(false);
    checkDrum(true);
    interrupted();
    puts("PASS all six-fire arrangements and 189 drum scores, escape by either door, loss and "
         "reload");
}
