#include "pilot.h"

static void inspectPost(const char *name) {
    assert(nearbySign(&g) >= 0);
    press(A);
    assert(g.page == SIGNPOST);
    mark(name);
}

void forksWalk(void) {
    init(&g);
    press(A);
    press(A);
    assert(g.page == PLAY && !g.pin && g.p.tracked == Q_BELL);
    go(.27f, -31);
    look(-4.75f, -33.2f, -.042f);
    mark("firstFork");
    go(-.3f, -32.87f);
    look(-2.7f, -35.76f, -.017f);
    pauseSteps(45);
    mark("underPost");
    inspectPost("southFork");
    press(DOWN);
    mark("westSign");
    press(B);
    assert(!g.pin && !readCount(&g.p) && !visitCount(&g.p));
    assert(onSign(&g.p, GOLDEN_MILL) && onSign(&g.p, SHAREHOUSE) && !onSign(&g.p, WATCH_SEAL));
    resumeTrip();
    press(SELECT);
    press(A);
    press(RIGHT);
    PlaceList *list = &g.desk.stops;
    assert(g.desk.mode == PLACE_LIST && list->count == 3 && list->filter == ANY_STOP);
    press(DOWN);
    assert(list->id[list->row] == GOLDEN_MILL);
    mark("directions");
    press(L);
    assert(list->filter == IN_BOOK && list->count == 0);
    mark("emptyBook");
    press(A);
    assert(g.desk.mode == PLACE_LIST && !g.pin);
    press(B);
    press(SELECT);
    assert(!g.pin && g.page == PLAY);
    inspectPost("milkRoad");
    press(A);
    assert(g.page == MAP && g.desk.mode == JOURNEY_MAP && canTrace(&g) &&
           placeIndex(&g) == GOLDEN_MILL);
    mark("farmChart");
    press(SPRINT);
    press(DOWN);
    mark("farmZoom");
    press(B);
    press(A);
    assert(g.page == PLAY && g.p.tracked == Q_BELL && !g.p.flags);
    resumeTrip();
    assert(placeIndex(&g) == GOLDEN_MILL && g.viaSign);
    Point junction;
    float gap;
    assert(guideTurn(&g, &junction, &gap) && g.guide.byRoad && gap > 84);
    approach(-4, 62, "pastFork");
    seek(-4, "farmWalk");
    assert(nearbyPlace(&g) == GOLDEN_MILL && !seenPlace(&g.p, GOLDEN_MILL));
    assert(visitedPlace(&g.p, GOLDEN_MILL) && g.p.tracked == Q_BELL && !g.p.xp && !readCount(&g.p));
    resumeTrip();
    assert(visitedPlace(&g.p, GOLDEN_MILL) && !seenPlace(&g.p, GOLDEN_MILL));
    press(SELECT);
    press(A);
    assert(g.page == MAP && g.regionChart && !g.peopleChart);
    mark("withoutNotes");
    press(LEFT);
    press(R);
    press(R);
    assert(list->filter == MISSED_NOTES && list->count == 2 && list->id[0] == GOLDEN_MILL &&
           list->id[1] == FIRST_STONE);
    mark("lookAgain");
    press(DOWN);
    assert(!seenPlace(&g.p, FIRST_STONE));
    mark("passedStone");
    press(B);
    int i = 0;
    do {
        press(UP);
        assert(++i <= NMARKS);
    } while (markedPlace(&g.p, g.row) != GOLDEN_MILL);
    mark("passedFarm");
    press(A);
    pauseSteps(10);
    assert(g.page == PLAY && !g.pin && !g.p.xp);
    assert(g.target < 0 && nearbyPlace(&g) == GOLDEN_MILL);
    assert(goal(&g)->site == -4);
    TripNote note;
    tripNote(&g, false, &note);
    assert(!strcmp(note.source, "Here") && !strcmp(note.title, mapGoal(&g)));
    assert(!strcmp(note.title, waymarks[GOLDEN_MILL].name));
    nextFootstep(&g, &note);
    assert(strstr(note.body, "Press A"));
    Game other = g;
    step(&other, (Cmd){.held = A});
    assert(other.page == PLAY && other.arrived && !other.p.xp);
    pinDirection(&other, PERSONAL - HOME_BELL);
    assert(!other.arrived && flagIndex(&other) == HOME_BELL);
    other = g;
    other.p.x = other.p.z = 0;
    reachPlace(&other);
    assert(!other.arrived && goal(&other)->site != -4 && !other.p.xp);
    mark("arrivedMill");
    press(A);
    assert(g.page == WAYSIDE && g.p.xp == 3 && seenPlace(&g.p, GOLDEN_MILL));
    assert(!g.arrived && goal(&g)->site != -4);
    mark("millNotes");
    press(B);
    resumeTrip();
    press(SELECT);
    press(A);
    press(DOWN);
    assert(markedPlace(&g.p, g.row) == GOLDEN_MILL && readCount(&g.p) == 1);
    mark("recordedFarm");
    press(RIGHT);
    press(L);
    assert(list->count == 1 && list->id[0] == GOLDEN_MILL);
    mark("myNotes");
    press(B);
    press(B);
    press(B);
    assert(g.page == PLAY);
    go(76, -64);
    go(79.8f, -67.75f);
    look(76.4f, -66.8f, -.04f);
    mark("farmFork");
    inspectPost("fortSign");
    press(A);
    assert(g.desk.mode == JOURNEY_MAP && placeIndex(&g) == WATCH_SEAL);
    mark("fortPath");
    press(A);
    resumeTrip();
    assert(placeIndex(&g) == WATCH_SEAL);
    press(SELECT);
    press(A);
    press(RIGHT);
    assert(list->count == 6 && list->id[list->row] == WATCH_SEAL);
    mark("twoRoads");
    int j = 0;
    while (list->id[list->row] != SIGN_BELL) {
        press(UP);
        assert(++j < list->count);
    }
    mark("wayHome");
    press(X);
    assert(flagIndex(&g) == HOME_BELL && g.page == PLAY);
    resumeTrip();
    assert(flagIndex(&g) == HOME_BELL);
    seek(-4, "southHome");
    assert(!g.pin && !g.viaSign && !g.p.flags && g.p.tracked == Q_BELL && g.p.xp == 3);
    resumeTrip();
    assert(!guidedTravel(&g) && seenPlace(&g.p, GOLDEN_MILL));
    puts("PASS road signs out and back, two saved walks, passive visit, real discovery, original "
         "quest");
}

void postChecks(bool walkAll) {
    Game walk = {0};
    Save book = {.hp = 100, .z = -27, .sunhart = MET_AMA | FED_ROWAN | COURIER, .apples = 7};
    int routes = 0;
    for (int i = 0; i < nsigns; i++) {
        const Sign *post = signs + i;
        // An older traveler might have rested exactly under a new post.
        Save old = book;
        old.x = post->x;
        old.z = post->z;
        assert(!valid(&old) && recoverPosition(&old) && valid(&old));
        assert(dist(old.x - post->x, old.z - post->z) < 1.1f);
        bool offered = false;
        for (int j = 0; j < 16 && !offered; j++) {
            Save from = book;
            float dir = j * PI / 8;
            from.x = post->x + 2.3f * sinf(dir);
            from.z = post->z + 2.3f * cosf(dir);
            if (solid(FIELD, from.x, from.z, .49f))
                continue;
            resume(&walk, from);
            assert(nearbySign(&walk) == i);
            step(&walk, (Cmd){.held = A, .hit = A});
            if (walk.page != SIGNPOST)
                continue;
            offered = true;
            book.roads[0] = walk.p.roads[0];
            book.roads[1] = walk.p.roads[1];
            for (int k = 0; k < post->count; k++) {
                int id = post->hands[k].destination;
                assert(onSign(&book, id) && !visitedPlace(&book, id));
                for (int mount = 0; mount <= 1; mount++) {
                    from.riding = mount;
                    resume(&walk, from);
                    walk.opt.guide = 0;
                    step(&walk, (Cmd){.hit = A, .held = A});
                    assert(walk.page == SIGNPOST);
                    for (int s = 0; s < k; s++)
                        step(&walk, (Cmd){.hit = DOWN});
                    step(&walk, (Cmd){.hit = A});
                    if (!walk.desk.trial.byRoad)
                        fprintf(stderr, "Missed post %d to %d from %.1f %.1f\n", i, id, from.x,
                                from.z);
                    assert(walk.page == MAP && walk.desk.mode == JOURNEY_MAP && canTrace(&walk) &&
                           walk.desk.trial.byRoad);
                    assert(id == SIGN_BELL ? flagIndex(&walk) == HOME_BELL
                                           : placeIndex(&walk) == id);
                    TripNote reading;
                    tripNote(&walk, false, &reading);
                    assert(!strcmp(reading.step, mapGoal(&walk)));
                    if (id >= 0 && !seenPlace(&walk.p, id)) {
                        if (strcmp(reading.title, destinations[id + 1].name))
                            fprintf(stderr, "Before discovery, the sign says %s and the trip says %s\n",
                                    destinations[id + 1].name, reading.title);
                        assert(!strcmp(reading.title, destinations[id + 1].name));
                    }
                    Save copy = safeProfile(&walk);
                    assert(valid(&copy) && !copy.xp && !copy.flags && !anyPages(copy.leads));
                    step(&walk, (Cmd){.hit = SPRINT});
                    assert(walk.desk.mode == TRACE_PATH);
                    Point to = tracePoint(&walk, walk.desk.lastStop);
                    Game real = walk;
                    walk.p.x = to.x;
                    walk.p.z = to.z;
                    if (id >= 0) {
                        if (nearbyPlace(&walk) != id)
                            fprintf(stderr, "Road %d arm %d ends %.2f %.2f expected %d got %d\n", i,
                                    k, to.x, to.z, id, nearbyPlace(&walk));
                        assert(nearbyPlace(&walk) == id);
                    } else
                        assert(dist(to.x - sites[CHIMES].x, to.z + 2) < .2f);
                    if (walkAll) {
                        step(&real, (Cmd){.hit = B});
                        step(&real, (Cmd){.hit = A});
                        assert(real.page == PLAY);
                        followSign(&real, id);
                        assert(valid(&real.p));
                    }
                    routes++;
                }
            }
        }
        if (!offered)
            fprintf(stderr, "unreadable sign %d %s\n", i, post->name);
        assert(offered);
    }
    assert(valid(&book));
    for (int id = 0; id < NMARKS; id++) {
        assert(onSign(&book, id) == (destinations[id + 1].name != NULL));
        book.visited[id / 32] |= 1u << (id % 32);
        assert(valid(&book));
    }
    assert(visitCount(&book) == NMARKS && !readCount(&book));
    resume(&walk, book);
    listStops(&walk);
    const PlaceList *list = &walk.desk.stops;
    assert(list->count == NMARKS + 1 && !list->row);
    stopInput(&walk, LEFT);
    assert(list->row == (NMARKS / PLACE_ROWS) * PLACE_ROWS);
    stopInput(&walk, RIGHT);
    assert(!list->row);
    stopInput(&walk, L);
    assert(list->filter == IN_BOOK && list->count == 0);
    stopInput(&walk, A);
    assert(walk.desk.mode == PLACE_LIST && !walk.pin);
    stopInput(&walk, L);
    assert(list->filter == MISSED_NOTES && list->count == NMARKS);
    float previous = -1;
    for (int k = 0; k < NMARKS; k++) {
        Point q = signPoint(&book, list->id[k]);
        float gap = dist(q.x - book.x, q.z - book.z);
        assert(gap >= previous);
        previous = gap;
    }
    for (int i = NMARKS - 1; i >= 0; i--) {
        readPlace(&walk, i);
        assert(valid(&walk.p) && readCount(&walk.p) == NMARKS - i && visitCount(&walk.p) == NMARKS);
    }
    listStops(&walk);
    stopInput(&walk, L);
    assert(list->count == NMARKS && !walk.p.visited[0] && !walk.p.visited[1]);
    if (walkAll)
        printf("PASS %d complete sign journeys following only the HUD\n", routes);
    printf("PASS %d junctions, %d road routes with guidance off, mounted landings, all visits and "
           "notes\n",
           nsigns, routes);
}
