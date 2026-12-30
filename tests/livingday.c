#include "pilot.h"
#include "standing.h"
#include "roadtime.h"
#include "roster.h"

// Wait by sending neutral commands. This visits every minute and permits
// ordinary enemy, wildlife, autosave, greeting and weather updates.
void waitUntil(int hour, int minute) {
    int target = ((hour + 18) % 24 * 60 + minute) * MINUTE_TICKS;
    if (target < g.p.clock)
        target += DAY_TICKS;
    int n = target - g.p.clock;
    assert(g.page == PLAY && n < DAY_TICKS / 3);
    while (n-- > 0)
        cmd((Cmd){0});
    assert(g.page == PLAY && localMinute(&g.p) == hour * 60 + minute);
}

static void directions(int id, const char *name) {
    press(SELECT);
    press(A);
    int time = g.p.clock;
    assert(g.page == MAP);
    press(Y);
    assert(g.peopleChart);
    for (int j = 0; j < townSize(&g.p) && g.row != id; j++)
        press(DOWN);
    assert(g.row == id);
    mark(name);
    assert(time == g.p.clock);
    press(A);
    assert(g.page == PLAY && goal(&g)->site == id && g.pin > nlandmarks);
}

void livingDay(void) {
    init(&g);
    press(A);
    press(A);
    go(4, -18);
    use(HERB1);
    go(0, -6);
    go(0, -3);
    use(KEEPER);
    assert(g.p.flags == HEARD && g.p.herbs == 1);
    viewSwitch();
    go(0, 9);
    go(-1, 16);
    look(5.15f, 22, .06f);
    mark("morning");
    waitUntil(6, 59);
    assert(g.folk[GUARD].moving);
    mark("patrol");
    waitUntil(7, 34);
    go(-.22f, 19.35f);
    look(-6, 21, .099f);
    waitUntil(7, 42);
    assert(g.folk[SHEPHERD].moving);
    mark("toFold");
    waitUntil(7, 52);
    directions(SHEPHERD, "counting");
    go(-5, 20.62f);
    go(-8.9f, 21.03f);
    assert(g.pin && nearest(&g) == SHEPHERD);
    use(SHEPHERD);
    assert(!g.pin && (g.p.flags & FAVOR) && !g.p.herbs && g.p.gold == 10);
    go(-6, 19.74f);
    go(0, 17);
    go(0, 11);
    go(0, -4);
    go(-.24f, -8.6f);
    look(4.32f, -6.27f, .15f);
    waitUntil(8, 8);
    assert(!onDuty(&g, INNKEEPER) && g.folk[INNKEEPER].activity == BRING_ONIONS);
    mark("buyingOnions");
    look(-2.8f, -5.47f, .09f);
    waitUntil(8, 36);
    assert(g.folk[PIP].moving);
    mark("bellWalk");
    waitUntil(9, 12);
    go(0, -3);
    go(0, 14);
    go(-1, 21);
    look(.94f, 27, .035f);
    waitUntil(9, 33);
    assert(g.folk[GUARD].moving && g.folk[GUARD].at.z > 26);
    mark("bridgePatrol");
    waitUntil(9, 57);
    assert(g.folk[GUARD].at.z > 33);
    go(0, 12);
    go(-.4f, 4); // Round the bandstand
    go(4.84f, 2.91f);
    look(7, 1, .144f);
    waitUntil(10, 32);
    mark("morningForge");
    waitUntil(10, 47);
    assert(!onDuty(&g, SMITH));
    go(1, -3.61f);
    look(4.2f, -7.5f, .079f);
    waitUntil(11, 7);
    assert(goal(&g)->site == SMITH);
    Point pt;
    assert(waypoint(&g, &pt) && pt.z < -7);
    press(SELECT);
    press(Y);
    assert(g.hint && strstr(hintFor(&g, Q_BELL), "Vico"));
    mark("findSmith");
    press(SELECT);
    directions(SMITH, "people");
    mark("marketDay");
    go(2.74f, -6.57f);
    assert(g.pin && nearest(&g) == SMITH);
    press(A);
    assert(!g.pin && g.dialog == SMITH && g.page == TALK && g.p.weapon == SWORD);
    mark("fieldKit");
    int t = g.p.clock;
    for (int n = 0; n < 125; n++)
        cmd((Cmd){0});
    assert(g.p.clock == t);
    press(A);
    use(SMITH);
    assert(g.page == SHOP);
    press(B);
    viewSwitch();
    go(0, -6);
    go(-4, -4);
    look(-8, 0, .015f);
    waitUntil(11, 45);
    directions(PIP, "southLane");
    go(0, -7);
    go(0, -27);
    go(0, -36);
    go(8, -42);
    go(11, -39);
    look(17, -45, .117f);
    waitUntil(12, 16);
    mark("fieldStudy");
    Site post = liveSite(&g, PIP);
    go(post.x - 1.36f, post.z + .47f);
    use(PIP);
    assert(g.page == PLAY && !g.pin);
    go(8, -42);
    go(0, -36);
    go(0, -22);
    look(0, -8, .024f);
    waitUntil(13, 10);
    assert(weatherAt(&g.p).rain > .89f);
    mark("noon");
    go(0, -8);
    go(0, 20);
    go(-6, 22.82f);
    look(-6, 28, .037f);
    assert(weatherAt(&g.p).rain > .72f);
    mark("riverRain");
    landFish();
    assert(g.p.catches == 1 && g.p.fish == 1 && g.p.longest <= 58);
    go(0, 20);
    go(0, -8);
    go(-5.88f, -2.66f);
    go(-11, .45f);
    use(DOOR);
    assert(g.p.area == INN);
    assert(weatherAt(&g.p).rain == 0);
    waitUntil(14, 18);
    go(0, -3.6f);
    use(RETURN);
    go(-6, -2.3f);
    go(0, -3);
    go(0, 12);
    go(-2.23f, 8.89f);
    viewSwitch();
    look(-6.22f, 8.57f, .144f);
    waitUntil(15, 18);
    assert(!onDuty(&g, TRADER) && g.folk[TRADER].activity == BRING_ONIONS);
    mark("vicosRound");
    look(-5.83f, 9.48f, .13f);
    waitUntil(16, 27);
    assert(g.folk[PIP].activity == OPEN_BOOK && onDuty(&g, TRADER));
    mark("study");
    viewSwitch();
    go(0, 12);
    go(0, -3.68f);
    go(.77f, -7.18f);
    look(.8f, -2.88f, .044f);
    waitUntil(18, 18);
    assert(g.folk[SMITH].moving);
    mark("supperWalk");
    go(-3.53f, -5.65f);
    look(-7, -1, .026f);
    waitUntil(19, 15);
    mark("dusk");
    directions(SMITH, "supperTime");
    go(-5.93f, -2.32f);
    use(SMITH);
    assert(g.page == SHOP);
    press(B);
    go(0, -5);
    go(0, -14.3f);
    look(0, 0, -.145f);
    waitUntil(20, 55);
    assert(onDuty(&g, SMITH));
    assert(weatherAt(&g.p).sun == 0);
    mark("nightStreet");
    waitUntil(22, 45);
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.sunrises == 0 && localMinute(&g.p) == 22 * 60 + 45);
    waitUntil(2, 30);
    mark("midnight");
    waitUntil(5, 32);
    assert(weatherAt(&g.p).mist > .58f);
    mark("firstLight");
    waitUntil(6, 2);
    assert(g.p.sunrises == 1 && !g.p.picked && onDuty(&g, PIP));
    mark("tomorrow");
    press(START);
    press(UP);
    press(A);
    press(A);
    assert(g.page == PLAY && g.p.sunrises == 1 && localMinute(&g.p) == 362);
    assert(g.p.flags == (HEARD | ARMED | FAVOR) && g.p.xp == 30 && g.p.gold == 10 &&
           (g.p.discoveries & 2));
    assert(g.p.catches == 1 && g.p.fish == 1);
    mark("secondDay");
}

// Sample every live footstep, including on the bridge and at day wrap.
// The observer remains near the centre, above the path to avoid greeting.
static void walkItineraries(Game *state) {
    int area = state->p.area;
    int sunrise = state->p.sunrises;
    // One pass through both possible layouts. The schedules themselves
    // do not depend on whether the homecoming table has arrived.
    Save home = state->p;
    home.table = TABLE_BITS & ~RETURNED_HOURS;
    int walks = 0, steps = 0;
    float length = 0;
    for (int tick = 0; tick < DAY_TICKS; tick++) {
        Point old[RESIDENTS];
        for (int i = 0; i < RESIDENTS; i++)
            old[i] = state->folk[i].at;
        passTime(&state->p, 1);
        state->y = 3;
        updateNeighbors(state, false);
        for (int i = 0; i < RESIDENTS; i++) {
            int id = actorSite(i);
            if (sites[id].area != area)
                continue;
            Neighbor *n = &state->folk[i];
            Site live = liveSite(state, id);
            Point pos;
            assert(residentAtSite(state, area, i, &pos));
            assert(pos.x == live.x && pos.z == live.z);
            assert(live.x == n->at.x && live.z == n->at.z);
            if (area == FIELD && companyAt(&home, area, n->at.x, n->at.z, .38f)) {
                fprintf(stderr, "Occupied seat on itinerary %d at %.2f %.2f, tick %d\n", id, n->at.x, n->at.z, tick);
                assert(0);
            }
            if (!(tick % MINUTE_TICKS) && solid(area, n->at.x, n->at.z, .38f)) {
                fprintf(stderr, "Blocked stop for %d at %.2f %.2f, tick %d\n", id, n->at.x, n->at.z, tick);
                assert(0);
            }
            float d = dist(n->at.x - old[i].x, n->at.z - old[i].z);
            if (!d)
                continue;
            assert(d <= 2.401f * DT && isfinite(n->walk));
            if (solid(area, n->at.x, n->at.z, .38f)) {
                fprintf(stderr, "Blocked itinerary %d at %.2f %.2f, tick %d\n", id, n->at.x,
                        n->at.z, tick);
                assert(0);
            }
            assert(fabsf(surface(area, n->at.x, n->at.z) - surface(area, old[i].x, old[i].z)) <
                   .12f);
            for (int j = 0; j < RESIDENTS; j++) {
                if (i == j || sites[actorSite(j)].area != area)
                    continue;
                Point b = state->folk[j].at;
                if (dist(n->at.x - b.x, n->at.z - b.z) < .69f) {
                    fprintf(stderr, "Collision on itinerary at tick %d between %d and %d\n",
                            state->p.clock, i, j);
                    assert(0);
                }
            }
            steps++;
            length += d;
            walks |= 1 << i;
        }
    }
    if (area == BELLBOUGH) {
        assert(walks == ((1 << actorIndex(TANSY)) | (1 << actorIndex(JOSS))));
    } else
        assert(walks == ((1 << PIP) | (1 << SHEPHERD) | (1 << GUARD) | (1 << SMITH) |
                         (1 << INNKEEPER) | (1 << TRADER) |
                         (1 << actorIndex(EDA)) | (1 << actorIndex(JORY)) |
                         (1 << actorIndex(BESS)) | (1 << actorIndex(KIT))));
    assert(!state->p.clock && state->p.sunrises == sunrise + 1);
    if (area == FIELD)
        for (int i = 0; i <= STRANGER; i++)
            assert(onDuty(state, i));
    printf("PASS %d resident steps across %.1f m and one sunrise\n", steps, length);
}

// Compare the index with the full ordered scans. Enter and leave the
// yard between reads without refreshing the region's geometry.
static void rosterChecks(void) {
    int most = 0, visits = 0, wildlife = 0, total = 0;
    int crowd = 0, all = 0;
    int callers = 0, creatures = 0;
    static Game test;
    for (int changed = 0; changed < 2; ++changed) {
        resume(&test, (Save){.hp = 100, .z = 1, .amber = changed ? amberHousehold() : 0});
        for (int a = 0; a < AREAS; ++a) {
            test.p.area = a;
            const Roster *r = roster(a);
            FoeList local = foesIn(a);
            int enemies = (int)(local.end - local.at);
            if (crowd < enemies)
                crowd = enemies;
            all += enemies;
            for (int i = 0; i < ENCOUNTERS; ++i)
                if (encounters[i].area == a) {
                    assert(local.at != local.end && *local.at == i);
                    ++local.at;
                }
            assert(local.at == local.end);
            unsigned people = r->neighbors, guests = r->visitors, animals = r->animals;
            int dayOff = __builtin_popcount(guests), roadside = __builtin_popcount(animals);
            if (callers < dayOff)
                callers = dayOff;
            if (creatures < roadside)
                creatures = roadside;
            assert(!visitorsHere(&test.p, a));
            int n = 0;
            for (int i = 0; i < RESIDENTS; ++i) {
                int id = actorSite(i);
                bool possible = couldBeIn(id, a);
                Site visible = liveSite(&test, id);
                Point pos;
                assert(residentAtSite(&test, a, i, &pos) == (visible.area == a));
                if (visible.area == a) {
                    assert(pos.x == visible.x && pos.z == visible.z);
                    assert(possible && (people & (1u << i)));
                }
                if (possible) {
                    assert(people && takeFirst(&people) == i);
                    ++n;
                }
            }
            if (n > most)
                most = n;
            if (!changed)
                total += n;
            for (int i = 0; i <= OUTING; ++i)
                if (sites[DAY_OUT + i].area == a) {
                    assert(guests && takeFirst(&guests) == i);
                    ++visits;
                }
            for (int i = 0; i < ROAD_KINDS; ++i)
                if (roadHabitat[i] == a) {
                    assert(animals && takeFirst(&animals) == i);
                    ++wildlife;
                }
            assert(!people && !guests && !animals);
        }
    }
    assert(visits == 2 * (OUTING + 1) && wildlife == 2 * ROAD_KINDS);
    assert(all == 2 * ENCOUNTERS);
    // Candidate counts, not concurrent fights. Reprofile before packing
    // more work into a busy scene. Never drop the last actor to fit.
    assert(most <= 17 && crowd <= 12 && creatures <= 3);
    printf("PASS busiest area with %d possible visitors, %d roadside species\n", callers, creatures);
    printf("PASS %d indexed encounters, busiest %d, Hearthvale %d\n", ENCOUNTERS, crowd,
           (int)(foesIn(FIELD).end - foesIn(FIELD).at));
    printf("PASS %d rosters, %zu bytes, %d local candidates, busiest %d of %d residents\n",
           AREAS, AREAS * sizeof(Roster), total, most, RESIDENTS);
}
static void clockChecks(void) {
    Save p = {.hp = 100};
    for (int tick = 0; tick < DAY_TICKS; ++tick) {
        p.clock = tick;
        int m = (360 + tick / 36) % 1440;
        bool night = m < 360 || m >= 1080;
        assert(localMinute(&p) == m && roadNight(m) == night && ashDusk(&p) == night);
        assert(breakfastHour(&p) == (m >= 360 && m < 660));
        assert(gardenHours(&p) == (m >= 480 && m < 1080));
        assert(ticksToMinute(&p, 420) == (DAY_TICKS + 2160 - tick) % DAY_TICKS);
        if (tick % MINUTE_TICKS)
            continue;
        assert(!onShift(m, (ShiftHours){0}) && onShift(m, (ShiftHours){0, 1440}));
        assert(insectAt(&(Bloom){.host = FAN_FLOWER}, m) == (night ? HUSH_MOTH : FAN));
        assert(insectAt(&(Bloom){.host = SILVER_REED}, m) == (night ? HUSH_MOTH : DARNER));
        assert(insectAt(&(Bloom){.host = HUMMING_FERN}, m) == HUSH_MOTH);
    }
    // A day's rest crosses sunrise once. A corrupt jump changes nothing.
    passTime(&p, DAY_TICKS);
    assert(p.clock == DAY_TICKS - 1 && p.sunrises == 1);
    passTime(&p, DAY_TICKS + 1);
    passTime(&p, -1);
    assert(p.clock == DAY_TICKS - 1 && p.sunrises == 1);
}
void itineraryChecks(void) {
    for (int i = 0; i < RESIDENTS; i++)
        assert(actorIndex(actorSite(i)) == i);
    for (int id = -1; id <= SITES; id++) {
        int n = actorIndex(id);
        assert(n == -1 || ((unsigned)n < RESIDENTS && actorSite(n) == id));
    }
    clockChecks();
    rosterChecks();
    Game sim = {0};
    resume(&sim, (Save){.hp = 100, .z = 1});
    Site stranded = liveSite(&sim, IRIS_WAIN);
    assert(stranded.area == UNDERFAIR && !solid(stranded.area, stranded.x, stranded.z, .38f));
    resume(&sim, (Save){.hp = 100, .z = 1, .amber = amberHousehold()});
    for (int i = 0; i < RESIDENTS; ++i) {
        int id = actorSite(i);
        assert(i == actorIndex(id) && findResident(id)->site == id);
        Site a = liveSite(&sim, id);
        assert(a.x == sites[id].x && a.z == sites[id].z);
        if (a.area == FIELD)
            assert(stationName(&sim, id));
    }
    Game forest = {0};
    resume(&forest, (Save){.hp = 100, .z = 16, .area = BELLBOUGH, .knock = ENTERED_BOUGH});
    assert(stationName(&forest, TANSY) && stationName(&forest, JOSS));
    walkItineraries(&forest);
    walkItineraries(&sim);
    resume(&sim, (Save){.hp = 100, .z = 1, .amber = amberHousehold(), .sunrises = 4});
    assert(supperShower(&sim.p));
    walkItineraries(&sim);

    // Stay directly in Fen's path for a full crossing, release and watch
    // the walk resume without an instantaneous jump to the river.
    resume(&sim, (Save){.hp = 100, .x = 5, .z = 22, .clock = 2000});
    for (int i = 0; i < 900; i++) {
        passTime(&sim.p, 1);
        if (i == 560)
            sim.p.z = 18;
        float prior = sim.folk[GUARD].at.x;
        updateNeighbors(&sim, false);
        float x = sim.folk[GUARD].at.x;
        if (i < 560)
            assert(x < 3);
        assert(fabsf(x - prior) < .067f);
    }
    assert(sim.folk[GUARD].at.x > 6);
    Save s = {.clock = DAY_TICKS - 10,
              .harvest = 2,
              .picked = 1,
              .crop = 3550,
              .catchWait = 30,
              .sunrises = 99999};
    passTime(&s, 80);
    assert(!s.harvest && !s.picked && s.crop == 3601 && !s.catchWait && !s.sunrises &&
           s.clock == 70);
    loomCrossingChecks();
}
