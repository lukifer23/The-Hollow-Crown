#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// Eight neighbors in eight places. First a long walk to say hello to all of
// them, by the bells, and back to Ivi's frames. Then the rules: where they
// live, when they sleep, whose boots are too loud and what's kept.
static bool spotBy(const Game *g_, int spot, float d, Point *out) {
    const Haunt *h = haunts + spot;
    for (int k = 0; k < 24; k++) { // In front first, then further round each side
        float a = h->yaw + (k % 2 ? 1 : -1) * (k + 1) / 2 * PI / 12;
        Point p = {h->at.x + d * sinf(a), h->at.z + d * cosf(a)};
        // From where somebody has already walked to, if they have
        bool near = g_->page == PLAY && g_->p.area == h->area && dist(g_->p.x - h->at.x, g_->p.z - h->at.z) < 11;
        if (!solid(h->area, p.x, p.z, .36f) && !occupied(g_, h->area, p.x, p.z, .34f) && clear(h->area, p.x, p.z, h->at.x, h->at.z) &&
            (!near || walkableLine(h->area, (Point){g_->p.x, g_->p.z}, p, .32f))) {
            *out = p;
            return true;
        }
    }
    return false;
}
static float keepBack(int kind) {
    static const float d[WILD_KINDS] = {5.6f, 4.2f, 6.8f, 5.3f, 5.1f, 3.9f, 4.4f, 4.3f};
    return d[kind];
}
void ringFor(int stop) {
    int from = farStopOf(g.p.area);
    if (from == stop)
        return;
    travelTo(bellSite(from));
    assert(nearest(&g) == bellSite(from));
    press(A);
    assert(g.page == FAR_MAP && g.far.ring);
    for (int n = 0; n < FAR_STOPS && g.far.at != stop; n++)
        press(R);
    assert(g.far.at == stop);
    press(A);
    assert(g.page == PLAY && farStopOf(g.p.area) == stop && valid(&g.p));
    pauseSteps(30);
}
// Whichever of them the needle picks, and then a careful last few steps.
static int trackDown(int kind) {
    int best = -1;
    float near = 1e9f;
    assert(wildPin(&g) == kind);
    approach(NEIGHBOR_TARGET, keepBack(kind) + 2.5f, NULL);
    for (int k = 0; k < HAUNTS; k++) {
        float d = dist(haunts[k].at.x - g.p.x, haunts[k].at.z - g.p.z);
        if (haunts[k].area == g.p.area && haunts[k].kind == kind && d < near)
            near = d, best = k;
    }
    assert(best >= 0 && near < 12);
    return best;
}
static void watch(int spot, const char *frame, const char *closer) {
    const Haunt *h = haunts + spot;
    Point p;
    assert(spotBy(&g, spot, keepBack(h->kind), &p));
    trailTo(p.x, p.z);
    look(h->at.x, h->at.z, .08f);
    int had = wildCount(&g.p), xp = g.p.xp;
    assert(!wildNoted(&g.p, h->kind));
    for (int i = 0; i < 400 && !wildNoted(&g.p, h->kind); i++) {
        cmd((Cmd){.held = g.wild.still > 40 ? L : 0});
        if (h->kind == MITTEN_FOX) {
            if (g.wild.still == 54)
                markHeld("foxCrouch", (Cmd){.held = L});
            if (g.wild.still == 74)
                markHeld("foxLeap", (Cmd){.held = L});
            if (g.wild.still == 92)
                markHeld("foxLands", (Cmd){.held = L});
        }
        if (g.wild.still >= 34 && frame)
            markHeld(frame, (Cmd){0}), frame = NULL;
        if (g.wild.still >= 104 && closer)
            markHeld(closer, (Cmd){.held = L}), closer = NULL;
    }
    if (!wildNoted(&g.p, h->kind))
        fprintf(stderr, "%s wouldn't come out: still %d, shy %.2f, subject %d, looking %d, at %.1f %.1f\n", folio[LEAF_BADGER + h->kind].name, g.wild.still,
                g.neighbors.shy[spot], g.wild.subject, g.neighbors.looking, g.p.x, g.p.z);
    assert(wildNoted(&g.p, h->kind) && wildCount(&g.p) == had + 1 && g.p.xp > xp && research(&g.p, LEAF_BADGER + h->kind) == FIELD_NOTE && valid(&g.p));
    pauseSteps(20);
}
static void waitForWeather(bool wind) {
    strollTo(WEATHER_SEAT);
    for (int i = 0; i < 20; ++i) {
        use(WEATHER_SEAT);
        assert(g.page == PLAY);
        Weather w = weatherAt(&g.p);
        if (wind ? w.wind > .8f && w.rain < .1f : w.rain >= .6f)
            return;
    }
    assert(0 && "No change in weather");
}

// Follow Sasha on a detour. Leave the current task alone all the
// way through field research, a change of weather and four landings.
void cloudWalk(void) {
    assert(g.page == PLAY && g.p.area == FIELD && (g.p.pets & WALKIES));
    int quest = g.p.tracked;
    assert(quest == Q_RIVER);
    waitForWeather(true);
    const int spot = 5;
    Point at = haunts[spot].at, by;
    assert(haunts[spot].kind == PUDDLE_FROG && spotBy(&g, spot, 4.75f, &by));
    trailTo(by.x, by.z);
    look(at.x, at.z, .08f);
    int replies = 0, high = 0, wags = 0, splash = 0;
    assert(weatherAt(&g.p).rain > .95f);
    for (int i = 0; i < 480; ++i) {
        Cmd watch = {.held = i >= 290 ? L : 0};
        cmd(watch);
        if (i == 194)
            mark("bankWide");
        if (i == 377)
            markHeld("bankClose", watch);
        if (i > 290 && !splash && beastAt(&g, spot, 0).splash > .57f) {
            markHeld("riverDrop", watch);
            splash = 1;
        }
        float yaw;
        if (watchNeighbor(&g, FIND_DOG, g.pets.dog.x, g.pets.dog.z, &yaw)) {
            if (++replies == 12)
                mark("atTheBank");
            wags += g.pets.dog.happy == 36;
            if (i > 158 && beastAt(&g, spot, 0).up > .48f && !high) {
                mark("answerBack");
                high = 1;
            }
        }
    }
    assert(high && replies > 120 && splash && wags >= 40 && wags < replies);
    assert(wildNoted(&g.p, PUDDLE_FROG));
    pauseSteps(16);
    waitForWeather(false);
    mark("weatherTurn");
    strollTo(BUTTON_TUB);
    assert(weatherAt(&g.p).rain > .25f && !g.p.picnic);
    mark("wetFlag");
    for (int i = 0; i < g.wild.count; ++i) {
        Animal a = g.wild.animal[i];
        if (dist(a.at.x - TUB_X, a.at.z - TUB_Z) < 8)
            assert(!solid(FIELD, a.at.x, a.at.z, kinds[homeOf(&g.wild, i)->kind].radius));
    }
    use(BUTTON_TUB);
    assert(g.page == PLAY && hasLead(&g.p, Q_BUTTON) && g.p.tracked == quest);
    use(BUTTON_TUB);
    assert(g.page == BUTTON_PAGE);
    int xp = g.p.xp;
    for (int i = 0; i < MICE; ++i) {
        press(A);
        assert(g.tub.mode == AT_THE_QUAY && g.tub.pilot == i && g.tub.wet);
        int load = passengers[i].weight;
        for (int k = 0; k < load; ++k)
            press(RIGHT);
        if (i == TEACAKE) {
            press(A);
            assert(g.tub.lean && listToRight(&g.tub) == -1);
            pauseSteps(27);
            mark("fullCup");
            press(RIGHT);
        }
        assert(!listToRight(&g.tub));
        press(A);
        pauseSteps(69);
        if (i == TEACAKE)
            mark("rainBoat");
        pauseSteps(ALL_ASHORE - g.tub.age);
        assert(g.tub.mode == AT_FAR_BANK && seatsTaken(g.p.picnic) == i + 1);
    }
    assert(g.p.picnic == 0x4f && g.p.xp == xp + 80);
    press(B);
    resumeTrip();
    assert(g.page == PLAY && g.p.picnic == 0x4f && g.p.tracked == quest && (g.p.pets & WALKIES) &&
           wildNoted(&g.p, PUDDLE_FROG));
    puts("PASS Sasha, the frogs, a full cup and four trips without changing our story");
}

void neighborsWalk(void) {
    assert(!wildCount(&g.p));
    watch(29, "crownPigeons", "pigeonBow");
    assert(sideOpen(&g.p, SIDE_FRAMES) && framesOpen(&g.p));
    ringFor(MAP_COAST);
    watch(23, "sandSeals", "sealWave");
    ringFor(MAP_EMBER);
    watch(20, "mouseQueue", "warmBrick");
    ringFor(MAP_SPINE);
    watch(8, "mittenFox", "foxPounce");
    ringFor(MAP_BELLBOUGH);
    watch(16, "buttonSquirrels", "buttonFound");
    ringFor(MAP_BLACKROOT);
    watch(12, "trufflePigs", "lastPiglet");
    // Stay for the youngest. Keep time in the field, including the turn.
    {
        int wait = 0;
        while (wait++ < 1020) {
            Cmd close = {.held = L};
            cmd(close);
            float phase = fmodf((g.tick * DT + 12 * 7.3f) * .38f, 2 * PI);
            if (phase > 1.52f && phase < 1.54f) {
                markHeld("countingSnouts", close);
                break;
            }
        }
        assert(wait < 1020 && g.neighbors.glass && g.neighbors.looking == 13);
        for (int i = 0; i < 106; ++i)
            cmd((Cmd){.held = L});
        markHeld("caughtUp", (Cmd){.held = L});
    }
    ringFor(MAP_VALE);
    travelTo(bellSite(MAP_VALE)); // Round the front of the houses
    travelTo(IVI_FRAMES);
    look(sites[IVI_FRAMES].x, sites[IVI_FRAMES].z + 1, .06f);
    use(IVI_FRAMES);
    pauseSteps(20);
    mark("sixFrames");
    assert(!g.neighbors.glass && !g.neighbors.looking && !neighborInView(&g));
    // Only two empty ones. The needle goes to each in turn.
    use(IVI_FRAMES);
    assert(g.page == PLAY && wildCount(&g.p) == 6);
    int spot = trackDown(BROOM_BADGER);
    if (!upAndAbout(&g.p, BROOM_BADGER)) { // A nose and a snore. Then a wait for the dark.
        Point p;
        assert(spotBy(&g, spot, keepBack(BROOM_BADGER), &p));
        trailTo(p.x, p.z);
        look(haunts[spot].at.x, haunts[spot].at.z, .08f);
        for (int i = 0; i < 60; i++)
            cmd((Cmd){.held = L});
        assert(g.p.wildLife[BROOM_BADGER] && !wildNoted(&g.p, BROOM_BADGER));
        markHeld("badgerAsleep", (Cmd){.held = L});
        for (int i = 0; i < DAY_TICKS && !upAndAbout(&g.p, BROOM_BADGER); i++)
            cmd((Cmd){0});
    }
    watch(spot, "broomBadger", "sweptStep");
    travelTo(bellSite(MAP_VALE)); // Round the front of the houses
    travelTo(IVI_FRAMES);
    use(IVI_FRAMES);
    watch(trackDown(PUDDLE_FROG), "leapfrog", "overTheTop");
    assert(wildCount(&g.p) == WILD_KINDS && framesNext(&g.p) < 0);
    int gold = g.p.gold;
    // Home by the needle: the world map, and A on where you are
    press(START);
    press(L);
    assert(g.page == FAR_MAP && g.far.at == MAP_VALE);
    press(A);
    assert(g.page == PLAY && spotPin(&g) == bellSite(MAP_VALE));
    approach(bellSite(MAP_VALE), 3, NULL);
    travelTo(IVI_FRAMES);
    look(sites[IVI_FRAMES].x, sites[IVI_FRAMES].z + 1, .06f);
    use(IVI_FRAMES);
    assert(wildFriend(&g.p) && g.p.gold == gold + 120 && sideDone(&g.p, SIDE_FRAMES));
    pauseSteps(40);
    mark("fullFrames");
    puts("PASS eight neighbors watched from a polite distance, and no empty frames");
}

static Save beside(int spot, int clock) {
    const Haunt *h = haunts + spot;
    Save p = {.hp = 100, .area = h->area, .gold = 50, .clock = clock, .flags = PRINTS | BOSS | HATCH, .puzzle = 3, .xp = 900, .knock = ENTERED_BOUGH,
              .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS, .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME,
              .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS, .frames = READ_FRAMES};
    static Game look_;
    look_.p = p;
    Point at;
    if (!spotBy(&look_, spot, keepBack(h->kind), &at)) {
        fprintf(stderr, "There's nowhere to watch %d from in %s\n", spot, places[h->area].name);
        abort();
    }
    p.x = at.x, p.z = at.z, p.yaw = atan2f(h->at.x - at.x, h->at.z - at.z);
    return p;
}
static void stand(int n, unsigned held) {
    for (int i = 0; i < n; i++)
        step(&g, (Cmd){.held = held});
}
static void refuse(int kind, unsigned note, unsigned frames, const Save *full) {
    Save p = full ? *full : (Save){.hp = 100, .z = -27};
    p.wildLife[kind] = (uint16_t)note;
    p.frames = frames;
    if (validWilds(&p))
        fprintf(stderr, "Kind %d with %x and frames %u should not be possible\n", kind, note, frames);
    assert(!validWilds(&p) && !valid(&p));
}
static void company(int spot, int pet) {
    const Haunt *h = haunts + spot;
    Save p = beside(spot, DAY_TICKS / 4);
    p.flags |= pet == HARE ? REED : COMPANION;
    assert(valid(&p) && following(&p, pet));
    resume(&g, p);
    int looks = 0, replies = 0;
    for (int i = 0; i < 500; ++i) {
        step(&g, (Cmd){0});
        Buddy *guest = &g.party.pet[pet];
        float bearing;
        if (!guest->active || !watchNeighbor(&g, pet + FIND_REED, guest->x, guest->z, &bearing))
            continue;
        assert(g.neighbors.looking == spot + 1 && h->area == g.p.area);
        looks += fabsf(remainderf(guest->yaw - bearing, 2 * PI)) < .14f;
        Beast with = beastAt(&g, spot, 0);
        guest->active = false;
        Beast away = beastAt(&g, spot, 0);
        guest->active = true;
        assert(with.at.x == away.at.x && with.at.z == away.at.z);
        replies += fabsf(remainderf(with.yaw - away.yaw, 2 * PI)) > .07f;
    }
    printf("Friend %d at %d, %d looks and %d answers\n", pet, spot, looks, replies);
    assert(looks && replies && wildNoted(&g.p, h->kind) && valid(&g.p));
    if (pet == BELLWING) {
        // The raft doesn't grant a new permission to come along.
        p.resting |= 1 << BELLWING;
        assert(valid(&p));
        resume(&g, p);
        stand(180, 0);
        assert(!g.party.pet[BELLWING].active && !following(&g.p, BELLWING));
        p.resting = 0;
        p.flags &= ~COMPANION;
        assert(valid(&p) && watchesTown(&p));
        resume(&g, p);
        assert(!g.party.pet[BELLWING].active);
        p.flags |= COMPANION;
        p.area = LONG_HALL;
        p.x = p.z = 0;
        assert(valid(&p));
        resume(&g, p);
        assert(following(&g.p, BELLWING) && !g.party.pet[BELLWING].active);
    }
}

static void answerBack(void) {
    // These court positions used to put two crowns on top of one another.
    const int stops[] = {1508, 10402, 9222, 8638, 9628};
    for (int i = 0; i < COUNT(stops); ++i) {
        int spot = 27 + i;
        assert(haunts[spot].kind == CROWN_PIGEON);
        resume(&g, beside(spot, DAY_TICKS / 4));
        for (int k = 0; k <= 2; ++k) {
            g.tick = stops[i];
            g.neighbors.looking = spot + 1;
            g.neighbors.act = k * .5f;
            Beast a[HERD];
            for (int n = 0; n < haunts[spot].count; ++n) {
                a[n] = beastAt(&g, spot, n);
                assert(isfinite(a[n].yaw));
                for (int j = 0; j < n; ++j)
                    assert(dist(a[n].at.x - a[j].at.x, a[n].at.z - a[j].at.z) > .7f);
            }
        }
    }
    const int frogs = 3;
    assert(haunts[frogs].kind == PUDDLE_FROG);
    Save watcher = beside(frogs, MINUTE_TICKS * (6 * 60 + 50));
    int wet = 0, answer = 0, drops = 0;
    for (int tick = 0; tick < 150; tick += 3) {
        watcher.sunrises = 3;
        resume(&g, watcher);
        assert(!weatherAt(&g.p).rain);
        g.tick = tick;
        g.neighbors.looking = frogs + 1;
        g.neighbors.act = 1;
        Beast plain = beastAt(&g, frogs, 0);
        assert(!plain.splash);
        g.p.sunrises = 0;
        assert(weatherAt(&g.p).rain > .5f);
        Beast shower = beastAt(&g, frogs, 0);
        wet += shower.up > plain.up + .04f;
        drops += shower.splash > .1f;
        g.p.sunrises = 3;
        g.p.pets = WALKIES | (MET_PET << SASHA_PET) | (BEST_OF_FRIENDS << (BOND + 3 * SASHA_PET));
        g.p.flags |= DEED;
        assert(validPets(&g.p));
        g.pets.dog.x = g.p.x;
        g.pets.dog.z = g.p.z;
        float yaw = 0;
        g.target = -1;
        assert(watchNeighbor(&g, FIND_DOG, g.p.x, g.p.z, &yaw));
        assert(!watchNeighbor(&g, FIND_REED, g.p.x, g.p.z, &yaw));
        Beast leap = beastAt(&g, frogs, 0);
        answer += leap.up > plain.up + .04f;
        g.pets.dog.x += 7;
        assert(beastAt(&g, frogs, 0).up == plain.up);
        g.pets.dog.x = g.p.x;
        g.target = BUTTON_TUB;
        assert(beastAt(&g, frogs, 0).up == plain.up);
        g.target = -1;
        g.next.lights = 3;
        assert(!watchNeighbor(&g, FIND_DOG, g.p.x, g.p.z, &yaw));
        assert(beastAt(&g, frogs, 0).up == plain.up);
    }
    assert(wet && drops && answer);
    puts("PASS all five royal courts, shower, landing, Sasha and the lighted path");
}
// A close look used to keep the camera after the subject was gone.
// Exercise the actual release, displacement by another sketch, and
// the first view in a different place before there is time to walk.
static void lowerGlass(void) {
    resume(&g, beside(12, DAY_TICKS / 4));
    stand(60, L);
    assert(neighborInView(&g) && g.neighbors.looking == 13);
    step(&g, (Cmd){0});
    assert(!g.neighbors.glass && g.neighbors.looking == 13);
    stand(6, L);
    assert(neighborInView(&g));
    g.wild.subject = 0;
    assert(!studyNeighbors(&g, (Cmd){.held = L}));
    assert(!g.neighbors.glass && !g.neighbors.looking && !g.neighbors.act);
    g.wild.subject = -1;
    stand(6, L);
    assert(neighborInView(&g));
    g.p.area = FIELD;
    assert(!neighborInView(&g));
    placeWildlife(&g);
    assert(!g.neighbors.glass && !g.neighbors.looking && !g.neighbors.act);
    g.neighbors.glass = true;
    assert(!neighborInView(&g));
    g.neighbors.looking = HAUNTS + 1;
    assert(!neighborInView(&g));
    resume(&g, beside(12, DAY_TICKS / 4));
    stand(60, L);
    assert(neighborInView(&g));
    g.p.x += 16;
    assert(!studyNeighbors(&g, (Cmd){0}));
    assert(!g.neighbors.glass && !g.neighbors.looking && !g.neighbors.act);
    puts("PASS lowering L1, another sketch, a new area and leaving the piglets");
}
// Cross the clock seam as well as the landing at all five dens. A
// passerby can see a pounce without ever opening the book or raising L1.
static void mittens(void) {
    for (int s = 0; s < HAUNTS; ++s) {
        if (haunts[s].kind != MITTEN_FOX)
            continue;
        resume(&g, beside(s, DAY_TICKS / 4));
        for (int watched = 0; watched < 2; ++watched) {
            g.neighbors = (Neighbors){.looking = watched ? s + 1 : 0, .act = watched};
            Beast last = {0};
            int tucked = 0, flying = 0, snow = 0, nose = 0;
            for (int tick = 0; tick < 800; ++tick) {
                g.tick = tick;
                Beast b = beastAt(&g, s, 0);
                tucked += b.crouch > .9f;
                flying += b.up > .53f;
                snow += b.splash > .45f;
                nose += b.dive > .99f;
                assert(b.dive >= 0 && b.dive <= 1 && b.up >= 0 && b.up < .60f);
                if (tick) {
                    float step = dist(b.at.x - last.at.x, b.at.z - last.at.z);
                    assert(step < .085f && fabsf(b.up - last.up) < .08f);
                    assert(fabsf(remainderf(b.yaw - last.yaw, 2 * PI)) < .09f);
                    assert(fabsf(b.dive - last.dive) < .09f);
                    if (b.dive == 1 && last.dive == 1)
                        assert(step < .0001f);
                }
                last = b;
            }
            assert(tucked >= 5 && flying >= 8 && snow >= 8 && nose >= 50);
            if (!watched)
                assert(nose < 65);
            else
                assert(nose > 200);
            g.neighbors.shy[s] = 1;
            for (int t = 0; t < 200; ++t) {
                g.tick = t;
                Beast b = beastAt(&g, s, 0);
                assert(!b.dive && !b.splash && !b.up && !b.crouch);
            }
        }
    }
    puts("PASS a quiet hunt on the Spine, four closer looks and no sliding in the snow");
}
void neighborsChecks(void) {
    mittens();
    lowerGlass();
    answerBack();
    company(8, HARE);
    company(29, BELLWING);
    enum { NOON = DAY_TICKS / 4, LATE = DAY_TICKS * 5 / 8 }; // The clock starts at six in the morning
    // Wherever they wander they stay on open floor, and there's always somewhere to watch from.
    int each[WILD_KINDS] = {0}, steps = 0;
    for (int s = 0; s < HAUNTS; s++) {
        const Haunt *h = haunts + s;
        each[h->kind]++;
        assert(h->count > 0 && h->count <= HERD && h->area == wildArea(h->kind) + (h->kind == PUDDLE_FROG && h->area != FIELD ? h->area : 0));
        assert(!signedDanger(h->area) && !inDanger(&(Save){.area = h->area, .z = h->at.z}));
        for (int i = 0; i < SITES; i++) // Never in front of a door
            if (sites[i].area == h->area && dist(sites[i].x - h->at.x, sites[i].z - h->at.z) < 1.6f) {
                fprintf(stderr, "%s is sitting on '%s'\n", folio[LEAF_BADGER + h->kind].name, sites[i].name);
                abort();
            }
        resume(&g, beside(s, h->kind == BROOM_BADGER ? LATE : NOON));
        assert(valid(&g.p));
        Beast group[HERD];
        for (int t = 0; t < 3600; t += 7)
            for (int i = 0; i < h->count; i++) {
                g.tick = t;
                Beast b = beastAt(&g, s, i);
                group[i] = b;
                if (h->kind == TRUFFLE_PIG && i == 1)
                    assert(dist(b.at.x-group[0].at.x,b.at.z-group[0].at.z) > .99f);
                for (int j = 0; j < i; ++j) {
                    Beast prior = group[j];
                    float flat = dist(prior.at.x - b.at.x, prior.at.z - b.at.z);
                    assert(dist(flat, prior.up - b.up) > (h->kind == CROWN_PIGEON ? .70f : .20f));
                }
                if (solid(h->area, b.at.x, b.at.z, .1f) || dist(b.at.x - h->at.x, b.at.z - h->at.z) > 3) {
                    fprintf(stderr, "%s %d walks into something at %.1f %.1f\n", folio[LEAF_BADGER + h->kind].name, s, b.at.x, b.at.z);
                    abort();
                }
                steps++;
            }
        // Two seconds of standing still for each.
        resume(&g, beside(s, h->kind == BROOM_BADGER ? LATE : NOON));
        for (int i = 0; i < 260 && !wildNoted(&g.p, h->kind); i++)
            stand(1, i > 60 ? L : 0);
        if (!wildNoted(&g.p, h->kind))
            fprintf(stderr, "Haunt %d in %s: still %d looking %d subject %d shy %.2f\n", s, places[h->area].name, g.wild.still, g.neighbors.looking, g.wild.subject,
                    g.neighbors.shy[s]);
        assert(wildNoted(&g.p, h->kind) && wildCount(&g.p) == 1 && valid(&g.p) && (g.p.wildLife[h->kind] & LOCALE_BITS) == h->district);
        assert(research(&g.p, LEAF_BADGER + h->kind) == FIELD_NOTE && g.p.latestNote == LEAF_BADGER + h->kind + 1);
    }
    for (int k = 0; k < WILD_KINDS; k++) {
        assert(each[k] >= 3 && strlen(wildHint(k)) <= 157 && *wildHint(k));
        assert(places[wildArea(k)].name && farStopOf(wildArea(k)) >= 0);
    }
    // By day a badger is a nose. It can be sketched, and not studied, however long you wait. It wakes up on its own.
    resume(&g, beside(0, NOON));
    stand(500, L);
    assert(g.p.wildLife[BROOM_BADGER] && !wildNoted(&g.p, BROOM_BADGER) && research(&g.p, LEAF_BADGER) == PICTURE);
    g.p.clock = LATE;
    stand(140, L);
    assert(wildNoted(&g.p, BROOM_BADGER));
    // Boots send them off, and quiet brings them back. L1 is tiptoes.
    for (int way = 0; way < 3; way++) {
        resume(&g, beside(12, NOON));
        if (way == 2) { // Not once they're friends
            for (int k = 0; k < WILD_KINDS; k++)
                for (int s = 0; s < HAUNTS; s++)
                    if (haunts[s].kind == k)
                        g.p.wildLife[k] = haunts[s].district | ACTION_NOTED;
            g.p.frames = FRAMES_BITS;
            assert(valid(&g.p) && wildFriend(&g.p));
        }
        float most = 0;
        for (int i = 0; i < 240; i++) {
            step(&g, (Cmd){.z = i < 70 ? 1 : 0, .held = way == 1 ? L : 0});
            most = fmaxf(most, g.neighbors.shy[12]);
        }
        float away = dist(g.p.x - haunts[12].at.x, g.p.z - haunts[12].at.z);
        assert(way ? most <= g.neighbors.shy[12] + .9f : most > .5f);
        if (way == 0) {
            assert(away < 4.5f);
            for (int s = 0; s < 40; s++)
                step(&g, (Cmd){.z = -1});
            stand(300, 0);
            assert(g.neighbors.shy[12] < .05f);
        }
    }
    // The frames: read once, a clue on the next visit and only one gift.
    Save p = {.hp = 100, .z = -27, .gold = 9950};
    assert(!sideOpen(&p, SIDE_FRAMES));
    p.flags = ARMED | BOSS | HATCH | PAID | DEED, p.puzzle = 3, p.weapon = SWORD;
    assert(sideOpen(&p, SIDE_FRAMES) && framesOpen(&p) && framesNext(&p) < 0);
    resume(&g, p);
    assert(strstr(framesVisit(&g), "Eight empty") && g.p.frames == READ_FRAMES);
    for (int k = 0; k < WILD_KINDS; k++) {
        int next = nextNeighbor(&g.p);
        const char *line = framesVisit(&g);
        assert(line == wildHint(next) || !strcmp(line, wildHint(next)));
        assert(wildPin(&g) == next && wildTask(&g) && *wildTask(&g)->goal && framesNext(&g.p) == next && sideArea(&g.p, SIDE_FRAMES) == wildArea(next));
        assert(farState(&g.p, farStopOf(wildArea(next))) != PLACE_HIDDEN);
        // The map opened from the frames should point to the same haunt as the needle.
        followSide(&g, SIDE_FRAMES, true);
        assert(g.page == FAR_MAP && g.far.at == farStopOf(wildArea(next)));
        farMapInput(&g, B);
        assert(g.page == PLAY && wildPin(&g) == next);
        if (next == PUDDLE_FROG) {
            // The first haunt in the list is in the vale. There's a nearer one.
            int home = g.p.area;
            g.p.area = BELLWATER;
            assert(sideArea(&g.p, SIDE_FRAMES) == BELLWATER);
            openFarMap(&g);
            assert(g.far.at == MAP_BELLWATER && wildTask(&g)->site == NEIGHBOR_TARGET);
            farMapInput(&g, B);
            g.p.area = home;
        }
        for (int s = 0; s < HAUNTS; s++)
            if (haunts[s].kind == next)
                g.p.wildLife[next] = haunts[s].district | ACTION_NOTED;
        assert(valid(&g.p) && wildCount(&g.p) == k + 1);
        g.pin = 0;
    }
    assert(sideOpen(&g.p, SIDE_FRAMES) && sideArea(&g.p, SIDE_FRAMES) == FIELD && strstr(framesVisit(&g), "All eight"));
    assert(g.p.gold == 9999 && wildFriend(&g.p) && sideDone(&g.p, SIDE_FRAMES) && valid(&g.p));
    g.p.gold = 10;
    assert(strstr(framesVisit(&g), "HELLO") && g.p.gold == 10);
    Save complete = g.p;
    for (int n = 0; n <= WILD_KINDS; n++) {
        Save trial = complete;
        trial.frames = 0;
        for (int k = n; k < WILD_KINDS; k++)
            trial.wildLife[k] = 0;
        for (int space = 0; space <= 120; space++) {
            if (n < WILD_KINDS && space)
                break;
            trial.gold = 9999 - space;
            assert(valid(&trial));
            resume(&g, trial);
            int xp = g.p.xp;
            const char *line = framesVisit(&g);
            char expected[32];
            if (n < WILD_KINDS) {
                snprintf(expected, sizeof expected, "%d of 8", n);
                assert(strstr(line, n ? expected : "Eight empty") && strstr(line, "clue"));
                assert(g.p.frames == READ_FRAMES && g.p.xp == xp && !g.pin);
                int next = nextNeighbor(&g.p);
                assert(next >= 0 && !strcmp(framesVisit(&g), wildHint(next)));
                assert(wildPin(&g) == next);
            } else {
                snprintf(expected, sizeof expected, "%d coin%s.", space, space == 1 ? "" : "s");
                assert(strstr(line, space ? expected : "purse is full"));
                assert(g.p.frames == FRAMES_BITS && g.p.gold == 9999 && g.p.xp == xp + 40);
                assert(g.receipt.purseFull == (space < 120));
                assert(sideDone(&g.p, SIDE_FRAMES) && !g.pin && g.save);
                assert(strstr(framesVisit(&g), "HELLO") && g.p.xp == xp + 40);
            }
            assert(valid(&g.p));
        }
    }
    resume(&g, complete);
    puts("PASS Ivi at all nine counts and every purse remainder");
    // It all comes back from the card, and things that can't have happened don't.
    Save full = g.p, back;
    assert(writeSave(0, &full) && load(0, &back) == SLOT_READY && !memcmp(back.wildLife, full.wildLife, sizeof full.wildLife) && back.frames == full.frames);
    refuse(0, 0, 4, NULL);
    refuse(0, 0, FRAMES_FULL, NULL);
    refuse(0, 0, FRAMES_BITS, NULL);
    refuse(3, ROOT_EDGE, FRAMES_BITS, &full); // Seen, and never studied
    for (int k = 0; k < WILD_KINDS; k++) {
        refuse(k, 0x8000 | full.wildLife[k], 0, NULL);
        refuse(k, haunts[k < 4 ? 32 : 0].district == (full.wildLife[k] & LOCALE_BITS) ? GREYWATER | ACTION_NOTED : haunts[k < 4 ? 32 : 0].district, 0, NULL);
        refuse(k, ACTION_NOTED, 0, NULL); // Nowhere at all
    }
    refuse(CINDER_MOUSE, EMBER_TOWN | RAIN_NOTED, 0, NULL);
    printf("PASS %d places to watch eight neighbors, %d steps on open ground, one long nap and eight frames\n", HAUNTS, steps);
}
