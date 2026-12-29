#include "pilot.h"

static void fit(void) {
    assert(nearbyPlace(&g) == LINTEL);
    press(A);
    assert(g.page == WAYSIDE && g.inspected == LINTEL);
    press(X);
    assert(g.page == SURVEY_GLASS);
}

static void focus(const char *view, const char *lit) {
    assert(g.page == SURVEY_GLASS);
    const Bearing *b = &bearings[g.survey.lamp];
    int clock = g.p.clock, lamps = g.p.towpath;
    assert(!(lamps & b->bit));
    for (int i = 0; i < 175 && fabsf(bearingError(&g.survey)) > .0131f; i++)
        cmd((Cmd){.held = bearingError(&g.survey) < 0 ? LEFT : RIGHT});
    assert(linedUp(&g.survey));
    mark(view);
    pauseSteps(98);
    press(A);
    assert(g.p.towpath == (lamps | b->bit) && g.survey.result == 1);
    mark(lit);
    pauseSteps(58);
    assert(g.p.clock == clock);
    Save s;
    assert(load(0, &s) == SLOT_READY && s.towpath == g.p.towpath);
}

static void walk(float x, float z) {
    stroll(x, z, 0);
}

void lightRoad(void) {
    fit();
    focus("grain", "grainLamp");
    focus("reeds", "reedLamp");
    focus("watchWheel", "wheelLamp");
    assert(roadOpen(&g.p) && g.page==WAYSIDE);
    press(A);
}

void unmarkedWalk(void) {
    init(&g);
    press(A);
    press(RIGHT);
    press(RIGHT);
    press(A);
    assert(g.p.tracked == Q_BELL && !roadKnown(&g.p));
    walk(0, -36);
    walk(8, -42);
    walk(21, -48);
    look(20, -50, .091f);
    inspectMark(FIRST_STONE, "leafPrint");
    assert(g.p.tracked == Q_BELL && roadKnown(&g.p));
    press(SELECT);
    press(UP);
    assert(g.row == Q_VANISHED);
    mark("caseBook");
    press(Y);
    mark("caseHint");
    press(B);
    walk(23, -48);
    walk(54, -57);
    walk(80, -68);
    walk(91, -54);
    walk(94, -44);
    walk(99, -48);
    walk(101, -47);
    look(101, -44, .17f);
    inspectMark(OLD_SURVEY, "lostGlass");
    walk(99, -48);
    walk(94, -44);
    walk(98, -32);
    walk(108, -18);
    walk(128, -18);
    assert(g.p.tracked == Q_BELL);
    press(A);
    assert(g.page == WAYSIDE && g.inspected == DRY_SPAN);
    mark("boatRoad");
    press(X);
    assert(g.p.tracked == Q_VANISHED && roadLead(&g.p) == LINTEL);
    walk(108, -18);
    walk(98, -32);
    walk(92, -12);
    walk(82, 8);
    look(83, 14, -.243f);
    mark("toll");
    walk(82, 10.8f);
    fit();
    int t = g.p.clock;
    press(A);
    assert(g.survey.result < 0 && !g.p.towpath);
    mark("darkLamp");
    pauseSteps(40);
    press(X);
    press(Y);
    assert(g.survey.lamp == 1 && g.survey.help);
    mark("surveyHint");
    focus("sightReed", "firstLamp");
    assert(g.p.clock == t && g.survey.lamp == 2);
    press(B);
    resumeTrip();
    assert(g.p.towpath == 2 && !roadOpen(&g.p));
    fit();
    focus("sightSheaf", "secondLamp");
    focus("sightWheel", "litRoad");
    assert(g.page == WAYSIDE && goal(&g)->site == TRADER);
    mark("kingOrder");
    press(A);
    resumeTrip();
    assert(roadOpen(&g.p) && !completed(&g.p, Q_VANISHED));
    pauseSteps(132);
    look(62, 12, .16f);
    mark("lampRoad");
    press(SELECT);
    press(A);
    mark("lampMap");
    press(B);
    press(B);
    walk(82, 8);
    walk(62, 12);
    walk(47, 12);
    walk(0, 12);
    walk(0, -8);
    walk(3.5f, -8);
    press(A);
    assert(g.page == TALK && g.dialog == TRADER && completed(&g.p, Q_VANISHED));
    mark("cartPass");
    assert(g.p.xp == 37 && !g.p.gold);
    press(B);
    resumeTrip();
    assert(completed(&g.p, Q_VANISHED));
    press(A);
    assert(g.p.xp == 37);
    t = g.p.clock;
    press(Y);
    assert(g.p.clock == t + 25 * MINUTE_TICKS + 1 && g.page == PLAY && nearbyPlace(&g) == LINTEL);
    mark("cartEast");
    Courier courier;
    assert(courierAt(&g.p, &courier));
    assert(courier.position.x == 55 && courier.position.z == 12);
    walk(82, 8);
    look(55, 12, .13f);
    walk(62, 12);
    look(55, 12, .023f);
    mark("cargo");
    walk(57.08f, 9.36f);
    look(54.94f, 11.78f, .016f);
    mark("basket");
    pauseSteps(34);
    mark("wren");
    assert(canTradeOutside(&g.p));
    press(A);
    assert(g.page == SHOP && g.shop == BUY);
    press(RIGHT);
    press(UP);
    press(A);
    assert(g.p.gold == 4 && g.p.tea == 1);
    press(LEFT);
    press(DOWN);
    press(A);
    assert(g.p.gold == 1 && g.p.herbs == 1);
    mark("birdshop");
    press(B);
    resumeTrip();
    assert(g.p.gold == 1 && g.p.herbs == 1 && g.p.tea == 1);
    walk(62, 12);
    walk(82, 8);
    walk(82, 10.8f);
    resumeTrip();
    press(A);
    assert(g.page == WAYSIDE && g.inspected == LINTEL);
    mark("cartSign");
    press(X);
    assert(g.page == PLAY && nearest(&g) == TRADER);
    resumeTrip();
    press(SELECT);
    assert(g.row == Q_VANISHED && completed(&g.p, g.row));
    mark("towpathDone");
    press(B);
    assert(g.p.xp == 37 && g.p.gold == 1 && g.p.herbs && g.p.tea == 1);
}

void osierChecks(void) {
    Save cart = {.area = FIELD, .hp = 100, .z = -27};
    Courier last, now;
    assert(!courierAt(&cart, &last));
    cart.placesRead = 29;
    cart.towpath = TOWPATH_LIT | ROAD_PASS;
    assert(courierAt(&cart, &last));
    // Tippet uses the same shop actions but has no supply from the pear tree.
    Save outside = cart;
    outside.x = last.position.x;
    outside.z = last.position.z;
    outside.gold = 12;
    outside.wheel = MET_JEMIMA | RIM_UNIT * CRATE_RIM | ON_AXLE | GOODS_IN | CART_UNIT * CART_TICKS;
    assert(canTradeOutside(&outside) && stallRows(&outside, BUY) == 4 &&
           tradeProblem(&outside, BUY, 4) && !tradeProblem(&outside, BUY, 3));
    for (int t = 1; t <= DAY_TICKS; t++) {
        cart.clock = t % DAY_TICKS;
        assert(courierAt(&cart, &now));
        Point pos = now.position;
        assert(onLane(pos.x, pos.z, .15f));
        assert(fabsf(remainderf(now.yaw - last.yaw, 2 * PI)) < .214f);
        assert(isfinite(now.yaw) && dist(last.position.x - pos.x, last.position.z - pos.z) < .065f);
        last = now;
    }
    static const int ids[] = {FIRST_STONE, OSIER,      BARGE,         OLD_SURVEY, BLUE_CART,
                              DRY_SPAN,    SPLIT_MILL, FOUNTAIN_HEAD, LINTEL};
    for (unsigned mask = 0; mask < 512; mask++) {
        Save p = {.hp = 100, .z = -27};
        for (int i = 0; i < COUNT(ids); ++i)
            if (mask & (1 << i))
                p.placesRead |= 1 << ids[i];
        for (int flags = 0; flags < 32; flags++) {
            p.towpath = flags;
            int seen = !!((mask & 7) || (flags & VEIL_TOLD)) + !!(mask & 24) * 2 +
                       !!(mask & 224) * 4 + !!(mask & 256) * 8;
            assert(roadClues(&p) == seen && roadKnown(&p) == !!seen);
            bool all = (flags & 7) == 7;
            bool sound = (!(flags & 7) || seen == 15) && (!(flags & ROAD_PASS) || all);
            assert(roadValid(&p) == sound);
            if (!sound)
                continue;
            assert(journalCount(&p) == 15 + !!seen);
            assert(completed(&p, Q_VANISHED) == !!(flags & ROAD_PASS));
            if (!all) {
                if (seen != 15)
                    assert(!(p.placesRead & (1 << roadLead(&p))));
                int lamp = nextBearing(flags, 0, 1);
                assert(lamp >= 0 && !(flags & bearings[lamp].bit));
            } else
                assert(nextBearing(flags, 2, 1) == -1);
        }
    }
    for (int first = 0; first < 3; first++) {
        for (int dir = -1; dir <= 1; dir += 2) {
            Game s = {.p = {.hp = 100, .x = 82, .z = 10.8f, .placesRead = 29},
                      .inspected = LINTEL,
                      .page = WAYSIDE};
            wayInput(&s);
            int i = first;
            for (int k = 0; k < 3; k++) {
                for (int n = 0; n < 3 && s.survey.lamp != i; n++)
                    step(&s, (Cmd){.hit = X});
                assert(s.survey.lamp == i);
                for (int n = 0; n < 140 && !linedUp(&s.survey); n++)
                    step(&s, (Cmd){.turn = bearingError(&s.survey) > 0 ? 1 : -1});
                step(&s, (Cmd){.hit = A});
                assert(s.save && valid(&s.p));
                s.save = 0;
                for (int n = 0; n < 54; n++)
                    step(&s, (Cmd){0});
                i = (i + 3 + dir) % 3;
            }
            assert(roadOpen(&s.p) && s.page == WAYSIDE && !completed(&s.p, Q_VANISHED));
        }
    }
    Game v = {.p = {.hp = 100, .z = -27, .tracked = Q_BELL}};
    interact(&v, STRANGER);
    assert(roadClues(&v.p) == INSCRIPTION && v.p.tracked == Q_BELL && v.save);
    assert(strstr(v.msg, "Osier"));
    v.p.flags |= FOUND;
    interact(&v, STRANGER);
    assert((v.p.tales & LETTER) && v.p.xp == 10);
    interact(&v, STRANGER);
    assert(v.p.xp == 10);
    puts("PASS 16384 evidence and lamp states, six alignment orders, Veil and the patrol letter");
}
