#include "pilot.h"
static void rest(int n) {
    for (int i = 0; i < n; i++)
        cmd((Cmd){0});
}
static void reopen(void) {
    Save p = g.p;
    press(START);
    assert(g.page == PAUSE);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    init(&g);
    press(A);
    assert(g.page == PLAY && p.area == g.p.area && p.gold == g.p.gold && p.xp == g.p.xp);
    assert(p.sent == g.p.sent && p.firstFire == g.p.firstFire && p.feathers == g.p.feathers);
    assert(fabsf(p.x - g.p.x) < .001f && fabsf(p.z - g.p.z) < .001f && p.altitude == g.p.altitude);
    assert(!g.flight.speed && valid(&g.p));
}
static void pin(int id) {
    press(SELECT);
    assert(g.bookTab == QUESTS && g.row == Q_SKY);
    press(A);
    assert(g.page == MAP);
    for (int i = 0; i < PERCHES && g.row != id; i++)
        press(DOWN);
    assert(g.row == id);
    press(A);
    assert(g.page == PLAY && g.flight.goal == id && g.flight.steer);
}
static void cruise(const char *name) {
    assert(g.flight.steer);
    int id = g.flight.goal;
    for (int i = 0; i < 1610; i++) {
        cmd((Cmd){.held = SPRINT, .z = 1});
        if (id == TWIN_MILLS && i == 45)
            markHeld("banking", (Cmd){.held = SPRINT, .z = 1});
        if (id == GOLD_ROOST && i == 179)
            markHeld("aerie", (Cmd){.held = SPRINT, .z = 1});
        assert(g.p.area == KITE_SEA && valid(&g.p));
        if (postAt(&g.p) == id && fabsf(g.flight.speed) < .05f && fabsf(g.flight.climb) < .05f)
            break;
    }
    assert(postAt(&g.p) == id);
    rest(17);
    assert(g.flight.overlook > .95f && g.flight.speed < .05f);
    if (name)
        mark(name);
}
static void choose(int id) {
    for (int i = 0; i < POST_BAG && letters[g.flight.paper].to != id; i++)
        press(RIGHT);
    assert(letters[g.flight.paper].to == id);
}
static void post(int id, const char *name) {
    int xp = g.p.xp;
    press(A);
    assert(g.page == AIRMAIL && g.flight.card == MAIL_CHOOSER);
    choose(id);
    if (id != GOLD_ROOST)
        rest(227);
    press(A);
    assert(g.flight.card == MAIL_REPLY && g.p.sent & (1 << id) && g.p.xp == xp + 12);
    mark(name);
    rest(149);
    press(A);
    assert(g.page == PLAY);
    press(A);
    assert(g.page == AIRMAIL && g.flight.card == MAIL_REPLY);
    press(B);
    assert(g.p.xp == xp + 12);
}
static void seekFeather(int id) {
    SkyPoint v = plumes[id];
    for (int i = 0; i < 1300 && !(g.p.feathers & (1 << id)); i++) {
        float dx = v.x - g.p.x, dz = v.z - g.p.z, d = dist(dx, dz);
        float bearing = remainderf(atan2f(dx, dz) - g.p.yaw, 2 * PI);
        float h = v.y - g.flight.altitude;
        Cmd c = {.x = clamp(bearing * 3, -1, 1),
                 .z = clamp((d - 1.6f) / 12, 0, 1) * clamp(1.23f - fabsf(bearing), 0, 1),
                 .held = h > 1    ? Y
                         : h < -1 ? B
                                  : 0};
        cmd(c);
        assert(valid(&g.p));
    }
    if (!(g.p.feathers & (1 << id)))
        fprintf(stderr, "Feather %d unreachable at %.2f %.2f %.2f, minimum %.2f\n", id, g.p.x,
                g.flight.altitude, g.p.z, cloudFloor(v.x, v.z));
    assert(g.p.feathers & (1 << id));
}
static void launchAtGate(void) {
    assert(nearest(&g) == AERIE);
    press(A);
    assert(g.page == AIRMAIL && g.flight.card == WIND_READY);
    press(A);
    assert(g.page == PLAY && g.p.area == KITE_SEA && valid(&g.p));
}
void finishAirMail(void) {
    launchAtGate();
    const int rounds[]={PEAR_WATCH,GOLD_ROOST,TWIN_MILLS};
    const char *stamps[]={"winterPears","highRoost","twins"};
    for(int n=0;n<COUNT(rounds);n++){
        pin(rounds[n]);
        cruise(NULL);
        post(rounds[n],stamps[n]);
        reopen();
    }
    press(UP);
    cruise(NULL);
    press(A);
    assert(g.p.firstFire && completed(&g.p,Q_SKY));
    assert(g.flight.card==FIRST_LIGHT);
    mark("twoHearths");
    rest(210);
    press(A);
    assert(g.page==PLAY);
    for(int i=0;i<CALL_HOME;i++) cmd((Cmd){.held=DOWN});
    assert(g.p.area==SPINE && valid(&g.p));
}

void kiteWalk(void) {
    wakeCourier();
    go(-24, 43);
    go(-12, 51);
    go(0, 59.55f);
    look(0, 62, .065f);
    press(A);
    assert(g.page == AIRMAIL);
    mark("call");
    press(B);
    assert(g.p.area == SPINE && g.page == PLAY);
    launchAtGate();
    mark("liftOff");
    rest(72);
    mark("wings");
    for (int i = 0; i < 43; i++)
        cmd((Cmd){.turn = 1, .tilt = i < 8 ? .33f : 0});
    mark("profile");
    for (int i = 0; i < 38; i++)
        cmd((Cmd){.turn = 1, .tilt = i < 12 ? -.48f : 0});
    mark("saddle");
    for (int i = 0; i < 81; i++)
        cmd((Cmd){.turn = -1});
    rest(12);
    for (int i = 0; i < 77; i++)
        cmd((Cmd){.z = 1});
    mark("hoop");
    rest(16);
    assert(g.p.feathers & 1);
    reopen();
    mark("airborne");
    press(X);
    assert(g.page == AIRMAIL && g.flight.card == MAIL_READ);
    choose(GOLD_ROOST);
    mark("letter");
    rest(132);
    press(Y);
    assert(g.flight.reveal);
    mark("address");
    rest(47);
    press(A);
    cruise("eggs");
    press(A);
    choose(TWIN_MILLS);
    press(A);
    assert(g.page == AIRMAIL && g.flight.wrong && !g.p.sent);
    mark("wrong");
    press(B);
    post(GOLD_ROOST, "hatchlings");
    reopen();
    press(SELECT);
    assert(g.row == Q_SKY);
    mark("airbook");
    press(A);
    mark("chart");
    press(B);
    press(B);
    pin(SKY_HEARTH);
    cruise("cold");
    press(A);
    assert(g.page == PLAY && !g.p.firstFire);
    pin(TWIN_MILLS);
    cruise("sails");
    post(TWIN_MILLS, "warm");
    rest(27);
    mark("flag");
    press(UP);
    cruise("pears");
    post(PEAR_WATCH, "lanterns");
    assert(g.p.sent == ALL_SENT && !g.p.firstFire && !completed(&g.p, Q_SKY));
    press(UP);
    cruise("hearth");
    int xp = g.p.xp;
    press(A);
    assert(g.p.firstFire && completed(&g.p, Q_SKY) && g.p.xp == xp + 45);
    mark("story");
    rest(211);
    press(A);
    rest(25);
    mark("fire");
    rest(87);
    press(A);
    press(A);
    assert(g.p.xp == xp + 45);
    reopen();
    // Independent flight with the left stick and climb/dive, no route steering.
    for (int i = 0; i < PLUMES; i++) {
        seekFeather((i + 7) % PLUMES);
        if (i == 3)
            mark("seventh");
    }
    assert(g.p.feathers == ALL_PLUMES && g.p.xp == 169);
    mark("swift");
    pin(WIND_DOOR);
    cruise("gate");
    press(A);
    mark("returning");
    press(A);
    assert(g.p.area == SPINE && !g.p.altitude && valid(&g.p));
    launchAtGate();
    for (int i = 0; i < CALL_HOME - 1; i++)
        cmd((Cmd){.held = DOWN});
    cmd((Cmd){0});
    assert(g.p.area == KITE_SEA);
    for (int i = 0; i < CALL_HOME; i++)
        cmd((Cmd){.held = DOWN});
    assert(g.p.area == SPINE && !g.p.altitude && valid(&g.p));
    reopen();
    mark("homeward");
    puts("PASS twelve feathers, all three replies, relit hearth, two returns and four reloads");
}

// Try every delivery order, including a voluntary descent with mail
// still in the bag. These tests use fresh in-memory travelers and leave
// persistence to the restart checks on the full flight route.
static void tap(Game *air, int key) {
    step(air, (Cmd){.hit = key, .held = key});
    step(air, (Cmd){0});
}
static void makeFor(Game *air, int id) {
    for (int i = 0; i < PERCHES && air->flight.goal != id; i++)
        tap(air, RIGHT);
    tap(air, UP);
    int t;
    for (t = 0; t < 1150; t++) {
        step(air, (Cmd){.held = SPRINT, .z = 1});
        assert(valid(&air->p));
        if (postAt(&air->p) == id && fabsf(air->flight.speed) < .045f &&
            fabsf(air->flight.climb) < .05f)
            break;
    }
    assert(postAt(&air->p) == id && t < 1150 && !air->flight.recall);
}
void flightChecks(void) {
    Save sky = {.x = 0,
                .z = -58,
                .area = KITE_SEA,
                .hp = 100,
                .suns = SUNS_ALL,
                .snow = MET_YARA | WOKE_RIME | RANG_GONG,
                .altitude = 19200,
                .tracked = Q_SKY};
    assert(valid(&sky));
    Save broken = sky;
    broken.snow &= ~RANG_GONG;
    assert(!valid(&broken));
    broken = sky;
    broken.firstFire = 1;
    assert(!valid(&broken));
    broken = sky;
    broken.sent = 8;
    assert(!valid(&broken));
    broken = sky;
    broken.altitude = 800;
    assert(!valid(&broken));
    broken = sky;
    broken.altitude = 53001;
    assert(!valid(&broken));
    broken = sky;
    broken.x = 86;
    assert(!valid(&broken));
    broken = sky;
    broken.z = NAN;
    assert(!valid(&broken));
    broken = sky;
    broken.area = SPINE;
    broken.z = 59;
    assert(!valid(&broken));
    for (int first = 0; first < 3; first++)
        for (int order = 1; order <= 2; order++) {
            Game air = {.opt = {.steady = order == 2}};
            resume(&air, sky);
            for (int k = 0; k < 3; k++) {
                int dest = (first + k * order) % 3;
                makeFor(&air, dest);
                tap(&air, A);
                assert(air.page == AIRMAIL && air.flight.card == MAIL_CHOOSER);
                for (int j = 0; j < POST_BAG && letters[air.flight.paper].to != dest; j++)
                    tap(&air, LEFT);
                tap(&air, A);
                tap(&air, B);
                assert(air.page == PLAY && air.p.xp == (k + 1) * 12 && (air.p.sent & (1 << dest)));
                if (k == 0) {
                    for (int i = 0; i < CALL_HOME; i++)
                        step(&air, (Cmd){.held = DOWN});
                    assert(air.p.area == SPINE && valid(&air.p) && air.p.sent == (1 << dest));
                    tap(&air, A);
                    tap(&air, A);
                    assert(air.p.area == KITE_SEA && valid(&air.p) && air.flight.goal != dest);
                }
            }
            makeFor(&air, SKY_HEARTH);
            tap(&air, A);
            tap(&air, B);
            assert(completed(&air.p, Q_SKY) && air.p.xp == 81 && valid(&air.p));
        }
    Game air = {0};
    resume(&air, sky);
    tap(&air, UP);
    for (int i = 0; i < 50; i++)
        step(&air, (Cmd){.turn = 1});
    assert(air.flight.steer && fabsf(air.flight.orbit) > .7f);
    tap(&air, UP);
    for (int i = 0; i < 60; i++)
        step(&air, (Cmd){0});
    assert(fabsf(air.flight.orbit) < .05f);
    tap(&air, Y);
    assert(!air.flight.steer);
    // With the right stick held and forward pinned, fly at the
    // ceiling, brush the wind boundary, dive, and reverse out.
    resume(&air, sky);
    for (int i = 0; i < 1090; i++) {
        step(&air, (Cmd){.z = 1, .held = Y | SPRINT, .tilt = -1});
        assert(valid(&air.p));
    }
    assert(air.p.altitude == FLIGHT_TOP * 1000 && air.p.z >= FLIGHT_LIMIT - .01f);
    for (int i = 0; i < 470; i++) {
        step(&air, (Cmd){.held = B});
        assert(valid(&air.p));
    }
    assert(fabsf(air.flight.altitude - cloudFloor(air.p.x, air.p.z)) < .01f);
    for (int i = 0; i < 350; i++)
        step(&air, (Cmd){.z = -1});
    assert(air.p.z < 75);
    puts("PASS six delivery orders, interrupted mail run, invalid flights, orbit, ceiling, dive "
         "and wind boundary");
}
