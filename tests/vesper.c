#include "pilot.h"

static void belowTheWheel(void) {
    assert(g.page == PLAY && g.p.area == ORRERY && completed(&g.p, Q_ORBITS));
    press(A);
    assert(g.page == TALK && skyPass(&g));
    press(Y);
    assert(g.page == PLAY && g.p.area == MERIDIAN && !hostile(&g, VESPER));
    assert(g.p.tracked == Q_VESPER && valid(&g.p));
}

static void riskIt(void) {
    assert(g.p.hp > 0);
    go(.2f, -6.6f);
    Enemy *e = g.enemy + VESPER;
    for (int t = 0; t < 49 && !e->wind; t++)
        cmd((Cmd){0});
    assert(e->wind && hostile(&g, VESPER));
    while (e->wind > DRAW_RAY)
        cmd((Cmd){0});
    mark("aimedAtMe");
    while (e->wind)
        cmd((Cmd){0});
    assert(g.p.hp < 100 && e->state == RECOVER && g.heron.ray);
    mark("sunStrike");
    go(0, -12);
    assert(!hostile(&g, VESPER) && g.heron.awake == false && !e->wind);
    go(0, -15.93f);
    use(DIAL_RETURN);
    go(0, 10.91f);
    belowTheWheel();
    // Even when all the old medicine and gear have yet to be found,
    // losing means another try from the white line.
    go(0, -7);
    for (int i = 0; i < 3850 && hostile(&g, VESPER); ++i)
        cmd((Cmd){0});
    assert(g.p.area == MERIDIAN && g.p.hp == 100 && g.p.z <= STILL_LINE);
    assert(strstr(g.msg, "Safe behind") && !g.heron.awake && !unbound(&g.p));
    mark("retreat");
}

static void shadowMirror(int k) {
    Site m = sites[MOON_SOCKET + k];
    assert(unbound(&g.p) == k);
    if (k < 2)
        look(k ? -8.4f : 8.4f, -10.14f, -.08f);
    else
        look(0, -33, -.08f);
    if (k == 2)
        go(6.66f, 6);
    go(m.x, m.z);
    assert(vesperCast(&g.p));
    press(R);
    assert(g.shade.set && atMirror(MOON_SOCKET + k, g.shade.foot.x, g.shade.foot.z));
    if (k == 0)
        mark("moonAnswer");
    if (k == 1)
        mark("starAnswer");
    if (k == 2)
        mark("sunAnswer");
    Enemy *e = g.enemy + VESPER;
    bool fan = false, wave = false;
    for (int n = 0; n < 990 && unbound(&g.p) == k; ++n) {
        if (k == 1 && e->wind && e->move == FAN_ATTACK && e->wind <= DRAW_RAY && !fan) {
            markHeld("sunFan", (Cmd){.held = L});
            fan = true;
        }
        if (k == 2 && e->wave > 0 && meridianRadius(e) > 6.1f && !wave) {
            markHeld("lowWave", (Cmd){.held = L});
            press(Y);
            wave = true;
        }
        cmd((Cmd){.held = e->move != RAY_ATTACK ? L : 0});
    }
    assert(g.p.hp > 0 && valid(&g.p) && unbound(&g.p) == k + 1 && g.heron.answered);
    if (k == 0)
        mark("returnedRay");
    if (k == 1)
        assert(fan);
    if (k == 2)
        assert(wave);
    resumeTrip();
    if (k < 2) {
        assert(g.p.z < STILL_LINE && g.enemy[VESPER].hp == LOCK_HP);
        assert(!g.heron.awake && !g.shade.set);
    }
}

static void hearBells(bool wing) {
    assert(g.p.area == HOURWELL && !completed(&g.p, Q_VESPER));
    int sign = wing ? -1 : 1;
    go(6 * sign, .5f);
    int first = wing ? RELIEF_BELL : SUMMON_BELL;
    assert(nearest(&g) == first);
    use(first);
    assert(!(g.p.keeper & HEARD_BOTH));
    if (wing) {
        go(-4, 8.54f);
        press(A);
        assert(g.page == TALK && g.dialog == WING_SIGNAL && !skyPass(&g));
        press(Y);
        assert(!completed(&g.p, Q_VESPER));
        if (g.page == TALK)
            press(A);
        go(-6, .5f);
    }
    press(R);
    assert(g.shade.set);
    resumeTrip();
    assert(!g.shade.set && (g.p.keeper & (wing ? HEARD_BARLEY : HEARD_THRONE)));
    press(R);
    assert(g.shade.set);
    go(4 * sign, -3.41f);
    go(-4 * sign, -3.41f);
    go(-6 * sign, .5f);
    assert(g.page == PLAY);
    if (wing)
        mark("twinBells");
    pauseSteps(52);
    assert(g.page == TALK && (g.p.keeper & HEARD_BOTH) && strstr(g.msg, "forty-three"));
    if (wing)
        mark("lastFortyThree");
    press(B);
    resumeTrip();
    // Try both but choose neither yet.
    int xp = g.p.xp;
    go(-4 * sign, 8.66f);
    press(A);
    assert(skyPass(&g) && g.dialog == (wing ? HORN_SIGNAL : WING_SIGNAL));
    if (wing)
        mark("roadHorn");
    press(B);
    resumeTrip();
    assert(g.p.xp == xp && !canWear(&g.p, SUN_HERON));
    go(4 * sign, 8.66f);
    press(A);
    assert(skyPass(&g) && g.dialog == (wing ? WING_SIGNAL : HORN_SIGNAL));
    if (wing)
        mark("roadWing");
    press(Y);
    assert(g.page == TALK && (g.p.keeper & (wing ? RAISED_WING : SOUND_HORN)));
    assert(!skyPass(&g) && completed(&g.p, Q_VESPER) && strstr(g.msg, "parcel"));
    pauseSteps(38);
    if (wing)
        mark("fromVesper");
    press(B);
    if (wing)
        wearReward(SUN_HERON, "goldMantle", "wingStitch");
    go(-4 * sign, 8.66f);
    press(A);
    assert(g.page == TALK && !skyPass(&g));
    press(Y);
    if (g.page == TALK)
        press(B);
    resumeTrip();
    assert(g.p.xp == xp + 75 &&
           (g.p.keeper & COURT_SIGNAL) == (unsigned)(wing ? RAISED_WING : SOUND_HORN));
}

void vesperWalk(void) {
    orbitsWalk();
    belowTheWheel();
    pauseSteps(52);
    assert(research(&g.p, LEAF_VESPER) == PICTURE);
    mark("vesper");
    press(SELECT);
    assert(g.row == Q_VESPER && g.page == BOOK);
    mark("heronPage");
    press(A);
    assert(g.page == MAP);
    mark("mirrorPlan");
    press(A);
    go(-5.3f, -14.57f);
    press(A);
    assert(g.page == TALK && g.dialog == WING_TRACT);
    mark("heronNotes");
    press(B);
    riskIt();
    shadowMirror(0);
    shadowMirror(1);
    shadowMirror(2);
    assert(!hostile(&g, VESPER));
    look(0, 1.3f, -.08f);
    mark("kneeling");
    assert(research(&g.p, LEAF_VESPER) == FIELD_NOTE);
    go(0, 15.83f);
    use(WELL_GATE);
    assert(g.p.area == HOURWELL);
    pauseSteps(35);
    mark("wellOfHours");
    go(10.4f, -6);
    use(WELL_LIFT);
    assert(g.p.area == FIELD && valid(&g.p));
    resumeTrip();
    seek(COURT_LIFT, "liftInCourt");
    use(COURT_LIFT);
    assert(g.p.area == HOURWELL && !(g.p.keeper & HEARD_BOTH));
    go(0, -6.2f);
    hearBells(true);
    seek(WELL_LIFT, NULL);
    use(WELL_LIFT);
    assert(g.p.area == FIELD && (g.p.keeper & LIFT_OPEN));
    go(441, -34);
    look(410, -34, -.25f);
    mark("wingsInCourt");
    assert(!g.p.weapon && g.p.xp == 247 && g.p.outfit == SUN_HERON &&
           g.p.keeper == (KEEPER_BITS & ~SOUND_HORN));
    resumeTrip();
    puts("PASS Vesper, unarmed defeat, retreat, three answers, saved locks, mixed bells, lift, "
         "wing and mantle");
}

// On the continuous journey the traveler knows all four weapon families.
// Deliberately refuse a mirror. Open the clasps with steel, staff and bow.
// Start with a glancing blow on a closed lock so armor is tested as well.
void armedVesper(void) {
    assert(g.p.weapon && g.p.tracked == Q_VESPER);
    belowTheWheel();
    assert(!(g.p.keeper & READ_TRACT));
    for (int i = 0; i < 4 && g.p.weapon != SWORD; i++)
        press(RIGHT);
    assert(g.p.weapon == SWORD);
    go(0, -1.09f);
    press(X);
    pauseSteps(22);
    Enemy *e = g.enemy + VESPER;
    assert(e->hp == LOCK_HP && e->wind && g.fight.lastTarget == VESPER && !g.fight.amount);
    mark("closedLock");
    for (int k = 0; k < 3; k++) {
        if (k == 1)
            go(0, -7);
        assert(!g.shade.set);
        for (int j = 0; j < 1440 && unbound(&g.p) == k; j++) {
            bool strike = e->state == RECOVER;
            bool block = e->wind > 0 && e->wind <= 6;
            bool guard = e->wave && fabsf(meridianRadius(e) - dist(g.p.x, g.p.z - e->z)) < 1.56f;
            unsigned button = block || guard ? L : strike ? k == 0 ? X : k == 1 ? R : SHOT : 0;
            Cmd c = {.held = button, .hit = (button & L) ? g.shield ? 0 : L : button};
            cmd(c);
            if (g.fight.action.counter == 47 && !k)
                markHeld("heronParry", c);
            if (g.fight.impactTime == 31 && g.fight.amount && e->hp == LOCK_HP - g.fight.amount &&
                k == 1)
                markHeld("secondClasp", c);
        }
        assert(unbound(&g.p) == k + 1 && !g.heron.answered && !g.shade.set);
        assert(g.p.hp > 0 && g.p.area == MERIDIAN);
    }
    mark("released");
    go(5, 2.5f);
    go(.2f, 15.78f);
    use(WELL_GATE);
    assert(g.p.area == HOURWELL && !(g.p.keeper & READ_TRACT));
    hearBells(false);
    assert(g.p.xp == 1718 && (g.p.keeper & SOUND_HORN));
}

// Every historical combination of listening, opening the lift and issuing
// a signal must survive reload. A second, mutually exclusive signal cannot.
void keeperChecks(void) {
    Save p = {.area = MERIDIAN,
              .z = -4,
              .hp = 100,
              .tracked = Q_VESPER,
              .watch = WATCH_RECORDS,
              .skyworks = SAW_ORRERY | SAW_CISTERN | SAW_RISE | SKY_FIVE | (2u << SKY_HAND) |
                          (7u << SKY_BITE),
              .keeper = SAW_HERON};
    assert(valid(&p));
    bool allowed[KEEPER_BITS + 1] = {0};
    for (unsigned tract = 0; tract <= READ_TRACT; tract += READ_TRACT) {
        for (unsigned k = 0; k <= 3; k++)
            allowed[SAW_HERON | k | tract] = true;
        for (unsigned lift = 0; lift <= LIFT_OPEN; lift += LIFT_OPEN) {
            unsigned stopped = SAW_HERON | FREE_WINGS | tract | lift;
            for (int listen = 0; listen < 4; listen++)
                allowed[stopped | ((unsigned)listen * HEARD_BARLEY)] = true;
            unsigned both = stopped | HEARD_BARLEY | HEARD_THRONE | HEARD_BOTH;
            allowed[both] = allowed[both | SOUND_HORN] = allowed[both | RAISED_WING] = true;
        }
    }
    for (int i = 0; i <= KEEPER_BITS; i++) {
        p.keeper = i;
        assert(validKeeper(&p) == allowed[i]);
    }
    for (int mode = 0; mode < 3; mode++)
        for (int k = 0; k < 3; k++) {
            Game t = {.opt.mode = mode};
            p.x = sites[MOON_SOCKET + k].x;
            p.z = sites[MOON_SOCKET + k].z;
            p.keeper = SAW_HERON | k;
            resume(&t, p);
            for (int j = 0; j < 1100 && unbound(&t.p) == k; j++)
                step(&t, (Cmd){.held = L});
            assert(unbound(&t.p) == k + 1 && t.p.hp > 0 && !t.shade.set && valid(&t.p));
            for (int j = 0; j < 12; j++)
                step(&t, (Cmd){0});
            assert(!t.enemy[VESPER].flash && !t.enemy[VESPER].wave);
        }
    Game t = {0};
    p.area = FIELD;
    p.x = 4;
    p.z = 44.6f;
    p.keeper = SAW_HERON | FREE_WINGS | HEARD_BARLEY | HEARD_THRONE | HEARD_BOTH | SOUND_HORN;
    p.outfit = SUN_HERON;
    p.hp = 63;
    assert(valid(&p));
    resume(&t, p);
    t.invul = 0;
    t.shield = 1;
    t.fight.parry = 5;
    t.enemy[ROAD_HOUND].pounce = 1;
    hurt(&t, ROAD_HOUND, false);
    assert(t.p.hp == 71 && t.enemy[ROAD_HOUND].stun == 84 && t.enemy[ROAD_HOUND].pounce &&
           !t.fight.parry);
    hurt(&t, ROAD_HOUND, false);
    assert(t.p.hp == 71);
    t.p.recovered[FIND_KITE_BRACE] = 1;
    assert(valid(&t.p));
    t.invul = 0;
    t.energy = 27;
    t.fight.parry = 5;
    hurt(&t, ROAD_HOUND, false);
    assert(t.energy == 51 && t.p.hp == 79 && t.fight.action.counter);
    t.invul = 0;
    t.energy = 94;
    t.fight.parry = 5;
    hurt(&t, ROAD_HOUND, false);
    assert(t.energy == 100);
    t.invul = 0;
    hurt(&t, ROAD_HOUND, false);
    assert(t.energy < 100);
    puts("PASS Kite strap and heron mantle, perfect guard only, 24 stamina and cap");
    puts(
        "PASS all keeper words, all three difficulties, guard-only Vesper and Heron Mantle rescue");
}

// This release's Odyssey returned by the lift after choosing the horn.
// Resume twice, through both banks, without starting new adventures.
void backFromVesper(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    Save before = g.p;
    for (int pass = 0; pass < 3; pass++) {
        assert(g.page == PLAY && g.p.area == HOME && valid(&g.p));
        assert(g.p.keeper == (KEEPER_BITS & ~(RAISED_WING | READ_TRACT)));
        assert(g.p.xp == 1718 && g.p.gold == 146 && g.p.outfit == before.outfit);
        assert(g.p.room.read == before.room.read && g.p.skyworks == before.skyworks);
        assert(!memcmp(g.p.conversations, before.conversations, sizeof before.conversations));
        assert(samePages(finishedStories(&g.p), firstPages(Q_VESPER + 1)));
        assert(journalCount(&g.p) == Q_VESPER + 1 && !anyPages(activeLeads(&g.p)));
        for (int id = 0; id <= Q_VESPER; id++)
            assert(journalRow(&g.p, id) == id && journalId(&g.p, id) == id);
        if (pass < 2)
            resumeTrip();
    }
    puts("PASS 0.69 Odyssey, 31 stories, horn, cottage and conversations across both banks");
}
