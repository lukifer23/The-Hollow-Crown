#include "pilot.h"

static void crossingDay(void) {
    // Two weeks with dawn on different legs, at the branch and in
    // both rests. Recreate her position from the save every tick.
    for (int epoch = 0; epoch < MAIL_PERIOD; epoch += 997) {
        Save p = {.area = FIELD,
                  .garland = FAMILY_RING,
                  .hoof = epoch,
                  .clock = DAY_TICKS - 7501,
                  .wreath = FULL_WREATH,
                  .placesRead = (1 << BEELINE) | (1 << RELAY) | (1 << LONELY_BEECH)};
        Procession prev = {0};
        placeHart(&p, &prev);
        Point stops[3] = {mailPoint(0, 0), mailPoint(0, SOUTH_FRACTION),
                          mailPoint(1, SOUTH_FRACTION)};
        int rests[3] = {0};
        float distance = 0;
        for (int i = 0; i < DAY_TICKS; i++) {
            passTime(&p, 1);
            Procession fresh = {0};
            placeHart(&p, &fresh);
            float step = dist(prev.at.x - fresh.at.x, prev.at.z - fresh.at.z);
            assert(isfinite(fresh.yaw) && step < .076f);
            for (int k = 0; k < 3; k++)
                rests[k] += fresh.at.x == stops[k].x && fresh.at.z == stops[k].z;
            distance += step;
            prev = fresh;
        }
        assert(distance > 1793 && distance < 1795 && rests[0] > 6500 && rests[1] > 6000 &&
               rests[2] > 7200);
    }
}
static void storyOrders(void) {
    for (int river = 0; river <= 3; river++)
        for (int house = 0; house <= 1; house++)
            for (int hart = 0; hart <= 1; hart++) {
                Save p = {.area = FIELD};
                if (river)
                    p.placesRead = 1 << FIRST_STONE;
                if (river >= 2)
                    p.works = UNDER_MILL;
                if (river >= 3)
                    p.works |= MILL_FLOW;
                if (house)
                    p.placesRead |= 1 << SHAREHOUSE;
                if (hart)
                    p.placesRead |= 1 << RELAY;
                assert(journalCount(&p) == Q_VANISHED + river + house + hart);
                for (int k = 0; k < journalCount(&p); k++)
                    assert(journalRow(&p, journalId(&p, k)) == k);
                assert((journalRow(&p, Q_WINDOW) >= 0) == house);
                assert((journalRow(&p, Q_GARLAND) >= 0) == hart);
            }

    Game visit = {.p = {.area = FIELD,
                        .tracked = Q_BELL,
                        .flags = HEARD,
                        .placesRead = (1 << BEELINE) | (1 << RELAY) | (1 << LONELY_BEECH)},
                  .page = WAYSIDE,
                  .inspected = BEELINE};
    Save *p = &visit.p;
    garlandInput(&visit);
    assert(p->garland == SEEK_HAWK && p->tracked == Q_BELL);
    visit.page = WAYSIDE;
    garlandInput(&visit);
    assert(p->tracked == Q_GARLAND);
    p->garland = WAKING_WOOD;
    for (int i = 0; i < SPRIGS; i++) {
        Point q = sprigAt(i);
        p->wreath = FULL_WREATH ^ (1 << i);
        assert(garlandValid(p));
        Point t = garlandGoal(p);
        assert(t.x == q.x && t.z == q.z);
    }
    p->wreath = 0;
    p->x = 6;
    p->z = -201;
    walkHart(&visit, true);
    visit.save = 0;
    visit.gait.gliding = true;
    walkHart(&visit, false);
    assert(!p->wreath);
    visit.gait.gliding = false;
    walkHart(&visit, false);
    assert(sprigCount(p) == 1 && !visit.save);
    p->z = -204;
    walkHart(&visit, false);
    assert(visit.save && !visit.hart.checkpoint);
    p->wreath = FULL_WREATH;
    assert(!garlandValid(p));
    p->garland = VOWS_ALIGHT;
    assert(garlandValid(p) && strstr(garlandVisit(&visit, EDA), "Grandad"));
    p->hoof = MAIL_PERIOD;
    assert(!garlandValid(p));
    p->hoof = 0;
    p->placesRead &= ~(1 << RELAY);
    assert(!garlandValid(p));
}
void processionChecks(void) {
    crossingDay();
    storyOrders();
    for (int leg = 0; leg <= 1; ++leg) {
        Point last = mailPoint(leg, 0);
        for (int step = 0; step <= SOUTH_FRACTION; step += 8) {
            Point at = mailPoint(leg, step);
            if (solid(FIELD, at.x, at.z, .58f)) {
                fprintf(stderr, "Mallow path blocked %d at %.3f %.3f\n", leg, at.x, at.z);
                assert(0);
            }
            assert(dist(last.x - at.x, last.z - at.z) < .065f);
            last = at;
        }
    }
    for (int i = 0; i < SPRIGS; ++i) {
        Point a = sprigAt(i), b = sprigAt((i + 1) % SPRIGS);
        for (int j = 0; j <= 20; ++j) {
            float t = j / 20.f, x = a.x + t * (b.x - a.x), z = a.z + t * (b.z - a.z);
            if (solid(FIELD, x, z, .53f)) {
                fprintf(stderr, "Wedding tree blocked %d at %.3f %.3f\n", i, x, z);
                assert(0);
            }
        }
    }
    printf("PASS Mallow clear on %.2f and %.2f m roads, full wedding circle\n", mailDistance(0),
           mailDistance(1));
}

void weddingWalk(void) {
    init(&g);
    press(A);
    press(A);
    const Point lane[] = {{0, -36},   {-18, -45}, {-38, -51},  {-58, -43},       {-75, -28},
                          {-94, -24}, {-94, -64}, {-108, -83}, {-113.6f, -85.4f}};
    for (int i = 0; i < COUNT(lane); ++i) {
        stroll(lane[i].x, lane[i].z, 0);
        if (i == 6) {
            // Reach the tower with no prior instructions, then follow the
            // sleeping sunhart on the tube back to the reeds.
            const Point loop[] = {{-108, -83}, {-113, -117}, {-87, -139},
                                  {-54, -157}, {-43, -150},  {-37.4f, -150.4f}};
            for (int j = 0; j < COUNT(loop); ++j)
                stroll(loop[j].x, loop[j].z, SPRINT);
            look(-37.2f, -151.81f, -.115f);
            assert(nearbyPlace(&g) == RELAY && !garlandKnown(&g.p));
            press(A);
            assert(g.page == WAYSIDE && g.p.garland == HONEY_REST);
            mark("lockedTube");
            press(X);
            assert(garlandMark(&g.p) == BEELINE && g.p.tracked == Q_GARLAND);
            for (int j = COUNT(loop) - 2; j > 0; --j)
                stroll(loop[j].x, loop[j].z, SPRINT);
        }
    }
    look(-114.32f, -88.12f, .09f);
    mark("mallow");
    assert(nearbyPlace(&g) == BEELINE);
    press(A);
    mark("honeyReed");
    press(X);
    assert(g.p.garland == SEEK_HAWK && goal(&g)->site == HART_TARGET);
    pauseSteps(565);
    assert(g.p.hoof > 0 && g.hart.pace < .01f);
    int steps = g.p.hoof;
    pauseSteps(62);
    assert(g.p.hoof == steps);
    mark("waitingHart");
    resumeTrip();
    assert(g.p.hoof == steps && g.p.tracked == Q_GARLAND);
    stroll(-113, -117, 0);
    assert(followsLane(&g.p));
    mark("southBend");
    seek(HART_TARGET, "relayReached");
    pauseSteps(169);
    look(-37.2f, -151.81f, -.19f);
    mark("wingMap");
    press(A);
    mark("mapTube");
    press(X);
    assert(g.p.garland == SEEK_BEECH);
    seek(HART_TARGET, "weddingShade");
    look(6, -197, -.09f);
    mark("treeArrive");
    press(A);
    mark("oldVows");
    press(X);
    assert(g.p.garland == WAKING_WOOD && g.page == PLAY);
    look(6, -197, .21f);
    mark("treeUnspool");
    for (int i = 0; i < SPRIGS; ++i) {
        Point at = sprigAt((6 + i) % SPRIGS);
        stroll(at.x, at.z, 0);
        assert(g.p.wreath & (1 << ((6 + i) % SPRIGS)));
        if (i == 2) {
            pauseSteps(74);
            Save arc;
            assert(load(g.slot, &arc) == SLOT_READY && g.p.wreath == arc.wreath);
            assert(sprigCount(&arc) == 3);
        }
        if (i == 5) {
            mark("sixSprigs");
            int first = g.p.wreath;
            resumeTrip();
            assert(g.p.wreath == first);
        }
    }
    assert(g.p.wreath == FULL_WREATH && g.p.garland == VOWS_ALIGHT);
    look(6, -197, -.032f);
    mark("twelfthRing");
    stroll(7.5f, -203.6f, 0);
    pauseSteps(146);
    look(7.2f, -197, -.02f);
    mark("livingBeech");
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_GARLAND);
    mark("ringBook");
    press(A);
    if (!g.regionChart)
        press(X);
    assert(g.regionChart);
    mark("sunhartMap");
    press(B);
    press(B);
    assert(g.page == PLAY);
    assert(goal(&g)->site == JORY);
    seek(JORY, "tellJory");
    press(A);
    assert(g.page == TALK && strstr(g.msg, "Nessa"));
    assert(g.p.garland == FAMILY_RING && completed(&g.p, Q_GARLAND));
    assert(g.p.xp == 49);
    mark("twelveNames");
    press(B);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "jacket") && g.p.xp == 49);
    press(B);
    resumeTrip();
    assert(g.p.garland == FAMILY_RING && g.p.xp == 49);
}

// After the classroom take the south loop without talking to a quest giver.
// Visit the last stop first, cross the ring the other way, and ride home.
static void whistle(void) {
    for (int n = 0; n < 35; ++n)
        cmd((Cmd){.hit = n ? 0 : UP, .held = UP});
    assert(g.p.riding == 1);
}
void carryWreath(void) {
    assert(g.p.xp == 1185 && completed(&g.p, Q_WINDOW) && !garlandKnown(&g.p));
    stroll(-122, 77, 0);
    whistle();
    const Point lane[] = {{-122, 54},  {-105, 43},  {-90, 25},    {-90, 0},    {-94, -24},
                          {-94, -64},  {-108, -83}, {-113, -117}, {-87, -139}, {-54, -157},
                          {-45, -181}, {-18, -197}, {4, -203},    {5, -201}};
    for (int i = 0; i < COUNT(lane); i++)
        stroll(lane[i].x, lane[i].z, SPRINT);
    assert(nearbyPlace(&g) == LONELY_BEECH && g.p.riding);
    press(A);
    assert(g.page == WAYSIDE && g.p.garland == HONEY_REST);
    mark("treeFirst");
    press(X);
    assert(g.p.tracked == Q_GARLAND && garlandMark(&g.p) == BEELINE);
    seek(HART_TARGET, NULL);
    press(A);
    press(X);
    assert(g.p.garland == SEEK_HAWK && g.p.riding);
    pauseSteps(102);
    look(g.hart.at.x, g.hart.at.z, .173f);
    mark("twoHarts");
    resumeTrip();
    assert(g.p.garland == SEEK_HAWK && g.p.riding && g.p.hoof);
    seek(HART_TARGET, NULL);
    press(A);
    press(X);
    assert(g.p.garland == SEEK_BEECH && g.p.riding);
    seek(HART_TARGET, NULL);
    press(A);
    press(X);
    for (int k = 0; k < SPRIGS; k++) {
        Point at = sprigAt((18 - k) % SPRIGS);
        stroll(at.x, at.z, 0);
    }
    assert(g.p.garland == VOWS_ALIGHT && g.p.riding);
    look(6, -197, .287f);
    pauseSteps(128);
    mark("fullCircle");
    seek(JORY, NULL);
    press(A);
    assert(g.dialog == JORY && g.p.garland == FAMILY_RING && !g.p.riding);
    press(A);
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_SHEEP);
    mark("allTwenty");
    press(B);
    press(X);
    assert(g.page == BOOK && (g.row == Q_SHEEP || g.hint == 2));
    mark("woolLead");
    press(B);
    findCottage("homeBend");
    go(-.82f, -.73f);
    look(1.64f, -4.5f, .07f);
    mark("weddingDoor");
    go(0, -3);
    use(LEAVE);
    assert(g.p.area == FIELD && g.p.garland == FAMILY_RING && g.p.xp == 1234);
}
