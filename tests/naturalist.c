#include "pilot.h"
#include "memories.h"

static void page(int k) {
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    press(X);
    assert(g.page == FIELD_GUIDE && !g.row);
    for (int j = KINDS; j > k; j--)
        press(LEFT);
    assert(g.row == k);
}
static void study(int k, const char *wild, const char *drawing, const char *book,
                  const char *answer) {
    page(k);
    assert(!sketched(&g.p, k));
    mark(k == BARLEY_GOOSE  ? "gannet"
         : k == LOCKET_OWL  ? "blueRail"
         : k == KETTLE_CRAB ? "byTheBells"
                            : "meridian");
    press(A);
    assert(g.page == PLAY && fieldPin(&g) == k && g.p.tracked == Q_BELL);
    seek(WILD_TARGET, NULL);
    Point a = animalLead(&g);
    look(a.x, a.z, k == LOCKET_OWL ? .08f : .208f);
    mark(wild);
    for (int i = 0; i < 78; i++) {
        cmd((Cmd){.held = L, .hit = !i ? L : 0});
        if (i == 34)
            markHeld(drawing, (Cmd){.held = L});
    }
    assert(sketched(&g.p, k) && g.wild.progress == SKETCH_TIME && !g.pin);
    cmd((Cmd){0});
    page(k);
    mark(book);
    press(X);
    assert(g.page == PLAY && g.wild.chorus && g.wild.call == k);
    int heard = 0;
    for (int i = 0; i < 123; i++) {
        cmd((Cmd){0});
        if ((int)g.sound == GOOSE_CALL + (k - IVI_PAGES))
            heard++;
        if (i == 74)
            mark(answer);
    }
    assert(heard == 1 && g.p.tracked == Q_BELL);
}
static void hang(int k, const char *name) {
    int tracked = g.p.tracked;
    int expected = g.p.crafting + (g.p.nightlight ? 0 : 5);
    page(k);
    press(Y);
    assert(goal(&g)->site == HEALER && g.p.tracked == tracked);
    seek(HEALER, NULL);
    press(A);
    assert(g.page == TALK && g.dialog == HEALER);
    mark(k == BARLEY_GOOSE ? "pearTree" : "crumbs");
    press(Y);
    assert(g.page == FIELD_GUIDE && g.wild.binding);
    int old = g.p.nightlight;
    press(B);
    assert(g.page == TALK && !g.wild.binding && old == g.p.nightlight);
    press(Y);
    for (int i = 0; i < 3 && g.row != k; i++)
        press(RIGHT);
    assert(g.row == k);
    mark(name);
    press(A);
    assert(g.page == TALK && lampKind(&g.p) == k);
    mark(k == BARLEY_GOOSE ? "supper" : "watchman");
    press(A);
    assert(g.page == PLAY && g.p.crafting == expected);
    resumeTrip();
    assert(lampKind(&g.p) == k && g.p.crafting == expected);
}
void kettleWalk(void) {
    init(&g);
    press(A);
    press(A);
    study(KETTLE_CRAB, "kettleBank", "shellEyes", "cupboard", "twoTaps");
    assert(g.p.hillside == 8 && !g.p.nightlight && g.p.xp == 8);
    resumeTrip();
    borrowersWalk(false);
    hang(KETTLE_CRAB, "lanternPot");
    assert(g.p.hillside == 8 && g.p.nightlight == 8 && g.p.xp == 56 && g.p.crafting == 13 &&
           valid(&g.p));
    go(-5.82f, 6.58f);
    pauseSteps(133);
    look(-8, 13.12f, -.05f);
    mark("teaspoon");
    pauseSteps(78);
}
void lampWalkIvi(void) {
    init(&g);
    press(A);
    press(A);
    go(0, 12);
    go(-5.1f, 11.5f);
    press(A);
    assert(g.page == TALK && g.dialog == HEALER && !g.p.hillside);
    mark("noPatterns");
    press(Y);
    assert(g.page == FIELD_GUIDE && g.wild.binding && g.row == BARLEY_GOOSE);
    mark("drawFirst");
    press(UP);
    assert(g.row == KETTLE_CRAB);
    mark("crabPattern");
    press(LEFT);
    assert(g.row == FLINT_IBEX);
    mark("hornPattern");
    press(B);
    assert(g.page == TALK && !anyPages(g.p.leads) && !g.p.nightlight && !g.p.xp);
    press(Y);
    press(DOWN);
    assert(g.row == LOCKET_OWL);
    mark("owlPattern");
    press(A);
    assert(g.page == PLAY && fieldPin(&g) == LOCKET_OWL && g.p.tracked == Q_BELL);
    assert(!g.p.hillside && !g.p.nightlight && samePages(g.p.leads, onePage(Q_TOR)));
    resumeTrip();
    assert(g.p.tracked == Q_BELL && samePages(g.p.leads, onePage(Q_TOR)) && !g.pin);
    press(SELECT);
    press(UP);
    assert(g.row == Q_TOR && g.page == BOOK);
    press(Y);
    mark("findTorBird");
    press(X);
    assert(goal(&g)->site == GOOSE_TARGET);
    seek(GOOSE_TARGET, "lampField");
    Point at = animalTrail(&g, BARLEY_GOOSE);
    look(at.x, at.z, .208f);
    for (int i = 0; i < 76; i++)
        cmd((Cmd){.hit = i ? 0 : L, .held = L});
    cmd((Cmd){0});
    assert(sketched(&g.p, BARLEY_GOOSE) && !anyPages(activeLeads(&g.p)) &&
           goal(&g)->site == HEALER);
    resumeTrip();
    assert(!anyPages(g.p.leads) && g.p.tracked == Q_TOR && !completed(&g.p, Q_TOR));
    seek(HEALER, NULL);
    press(A);
    press(Y);
    assert(g.page == FIELD_GUIDE && g.row == BARLEY_GOOSE);
    mark("oneReady");
    press(RIGHT);
    assert(g.row == LOCKET_OWL && !sketched(&g.p, LOCKET_OWL));
    press(LEFT);
    press(A);
    assert(g.page == TALK && g.p.xp == 20 && lampKind(&g.p) == BARLEY_GOOSE);
    mark("firstHanging");
    press(Y);
    mark("gooseKept");
    press(A);
    assert(g.page == TALK && !strcmp(g.msg, lampStory(BARLEY_GOOSE)));
    press(A);
    resumeTrip();
    assert(g.p.crafting == 5 && g.p.xp == 20 && g.p.nightlight == 1 && g.p.hillside == 1);
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_TOR && completed(&g.p, Q_TOR) && !completed(&g.p, Q_WILD));
    mark("torStory");
    press(B);
    puts("PASS Tor's four previews before drawing, direction, first sketch, swap prompt, "
         "completion and three reloads");
}

void natureWalk(void) {
    init(&g);
    press(A);
    press(A);
    study(BARLEY_GOOSE, "goldenBirds", "barley", "gooseBook", "closeFamily");
    hang(BARLEY_GOOSE, "paperGoose");
    assert(g.p.xp == 20 && !g.p.sketches && g.p.hillside == 1);
    study(FLINT_IBEX, "ibexHill", "flint", "ibexBook", "rockSong");
    study(LOCKET_OWL, "hollow", "locket", "owlBook", "wingbeat");
    hang(LOCKET_OWL, "paperOwl");
    go(-5.82f, 6.58f);
    pauseSteps(133);
    look(-8, 13.12f, -.05f);
    mark("window");
    pauseSteps(165);
    assert(g.p.hillside == 7 && !g.p.sketches && g.p.nightlight == 2 && g.p.tracked == Q_BELL);
    assert(g.p.xp == 36 && g.p.crafting == 5);
    checkDirections(&g);
}

// Enter every cell on all four sides of zero. The baked window must
// include the whole roaming radius even before a creature takes a step.
static int findAnimal(const Game *g, int den) {
    for (int n = 0; n < g->wild.count; n++)
        if (g->wild.animal[n].den == den)
            return n;
    return -1;
}
static void seamChecks(void) {
    Game walk = {.p = {.hp = 100, .area = FIELD}};
    placeWildlife(&walk);
    int maximum = 0, pages = 0;
    for (int j = FIRST_ROW; j < COUNTRY_SIDE; j++)
        for (int i = -COUNTRY_SIDE; i < EAST_END; i++) {
            if (!reliefAt(i, j))
                continue;
            pages++;
            walk.p.x = FIELD_CELL * i;
            walk.p.z = HEART_Z + FIELD_CELL * j;
            surveyDens(&walk);
            int count = walk.wild.count;
            for (int k = 0; k < KINDS; k++)
                for (int x = 0; x < 3; x++)
                    for (int z = 0; z < 3; z++) {
                        Save sample = walk.p;
                        sample.x += 15.999f * x;
                        sample.z += 15.999f * z;
                        float best = 1e8f;
                        int id = -1;
                        for (int n = 0; n < denCount; n++) {
                            const Habitat *h = habitat + n;
                            if (h->kind != k || h->area != FIELD)
                                continue;
                            float d = dist(sample.x - h->den.x, sample.z - h->den.z);
                            if (d < best) {
                                id = n;
                                best = d;
                            }
                        }
                        assert(closestDen(&sample, k) == id);
                    }
            if (count > maximum)
                maximum = count;
            assert(count <= FLOCK_SIZE);
            for (int n = 0; n < denCount; n++) {
                const Habitat *h = habitat + n;
                float x = walk.p.x + 16, z = walk.p.z + 16;
                float d =
                    dist(fmaxf(0, fabsf(x - h->den.x) - 16), fmaxf(0, fabsf(z - h->den.z) - 16));
                assert((findAnimal(&walk, n) >= 0) == (h->area == FIELD && d <= 48));
            }
        }
    assert(maximum <= FLOCK_SIZE);
    for (int n = 0; n < denCount; n++) {
        const Habitat *h = habitat + n;
        if (h->area != FIELD)
            continue;
        walk.p.x = h->den.x;
        walk.p.z = h->den.z;
        surveyDens(&walk);
        int at = findAnimal(&walk, n);
        assert(at >= 0);
        Animal *a = walk.wild.animal + at;
        a->face = 1.476f;
        a->pause = 177;
        a->lift = .744f;
        a->seed = 0x4182;
        walk.wild.subject = at;
        walk.wild.progress = 19;
        for (int k = -1; k <= 1; k++)
            for (int l = -1; l <= 1; l++) {
                walk.p.x = h->den.x + 32 * k;
                walk.p.z = h->den.z + 32 * l;
                surveyDens(&walk);
                int id = findAnimal(&walk, n);
                assert(id >= 0 && id == walk.wild.subject && walk.wild.progress == 19);
                a = walk.wild.animal + id;
                assert(a->face == 1.476f && a->pause == 177 && a->lift == .744f &&
                       a->seed == 0x4182);
            }
    }
    assert(pages == PAGE_COUNT);
    printf("PASS %d habitat windows, %d route lookups, seam transfers, maximum %d of %d "
           "residents\n",
           pages, pages*KINDS*9, maximum, FLOCK_SIZE);
}

static void roamChecks(void) {
    for (int n = 0; n < denCount; n++) {
        const Habitat *h = habitat + n;
        if (h->kind < IVI_PAGES)
            continue;
        int airborne = 0, grounded = 0;
        Game watch = {.p = {.hp = 100, .area = h->area, .x = h->den.x + 9, .z = h->den.z}};
        placeWildlife(&watch);
        for (int tick = 0; tick < DAY_TICKS; tick++) {
            watch.tick = tick;
            passTime(&watch.p, 1);
            studyWildlife(&watch, (Cmd){0});
            const Animal *a = &watch.wild.animal[findAnimal(&watch, n)];
            assert(dist(h->den.x - a->at.x, h->den.z - a->at.z) <= 7.11f);
            if (h->kind == LOCKET_OWL) {
                if (!flightClear(h->area, a->at.x, a->at.z, a->lift)) {
                    fprintf(stderr, "Owl %d blocked %.2f %.2f at %.2f in tick %d\n", h->key,
                            a->at.x, a->at.z, a->lift, tick);
                    assert(0);
                }
                assert(a->lift > 1.57f && a->lift < 6);
                airborne += a->flight > 0;
                grounded += a->flight == 0;
                if (localMinute(&watch.p) < 17 * 60 && localMinute(&watch.p) >= 7 * 60)
                    assert(a->flight == 0);
            } else {
                assert(!solid(h->area, a->at.x, a->at.z, kinds[h->kind].radius));
            }
        }
        if (h->kind == LOCKET_OWL)
            assert(airborne > 10000 && grounded > 22000);
    }
    puts("PASS naturalist day cycle at every hillside den, flight clearance and roosting");
}

static void nightlights(void) {
    for (int mask = 0; mask < 16; mask++)
        for (int light = 0; light < 16; light++) {
            Game t = {.p = {.hp = 100, .x = 0, .z = -12, .hillside = mask, .nightlight = light}};
            bool allow = light == 0 || ((light & mask) && !(light & (light - 1)));
            assert(valid(&t.p) == allow);
            if (!allow)
                continue;
            for (int k = IVI_PAGES; k < KINDS; k++) {
                if (sketched(&t.p, k))
                    continue;
                Game trial = t;
                interact(&trial, HEALER);
                step(&trial, (Cmd){.hit = Y, .held = Y});
                for (int n = 0; n < 3 && trial.row != k; n++)
                    step(&trial, (Cmd){.hit = DOWN, .held = DOWN});
                assert(trial.row == k);
                step(&trial, (Cmd){.hit = A, .held = A});
                assert(trial.page == PLAY && fieldPin(&trial) == k && !trial.wild.binding &&
                       trial.p.nightlight == light && trial.p.hillside == mask && !trial.p.xp &&
                       !trial.p.crafting && valid(&trial.p));
            }
            if (!mask)
                continue;
            for (int k = IVI_PAGES; k < KINDS; k++) {
                if (!sketched(&t.p, k))
                    continue;
                interact(&t, HEALER);
                assert(t.page == TALK);
                step(&t, (Cmd){.hit = Y, .held = Y});
                assert(t.page == FIELD_GUIDE && t.wild.binding);
                for (int j = 0; j < 3 && t.row != k; ++j)
                    step(&t, (Cmd){.hit = RIGHT, .held = RIGHT});
                assert(t.row == k);
                step(&t, (Cmd){.hit = A, .held = A});
                assert(t.page == TALK && t.p.nightlight == kinds[k].stamp && valid(&t.p));
                assert(t.p.xp == (light ? 0 : 12) && t.p.crafting == (light ? 0 : 5));
            }
            t.p.sketches = 15;
            interact(&t, HEALER);
            assert(t.p.softStep && t.p.xp == (light ? 35 : 47));
            interact(&t, HEALER);
            assert(t.p.xp == (light ? 35 : 47));
        }
    for (int k = IVI_PAGES; k < KINDS; k++) {
        Game t = {.p = {.hp = 100,
                        .area = FIELD,
                        .x = -5.8f,
                        .z = 8,
                        .sketches = 15,
                        .hillside = kinds[k].stamp}};
        t.p.nightTales = memories[memoryIndex(HEALER)].bit;
        interact(&t, HEALER);
        assert(t.page == TALK && t.p.softStep && t.p.xp == 35 && !t.p.nightlight);
        step(&t, (Cmd){.hit = Y});
        assert(t.page == FIELD_GUIDE && t.row == k);
        step(&t, (Cmd){.hit = A});
        assert(t.p.xp == 47 && t.p.crafting == 5 && lampKind(&t.p) == k && strstr(t.msg, "family"));
        interact(&t, HEALER);
        assert(t.p.xp == 47 && t.p.crafting == 5 && !strcmp(t.msg, lampStory(k)));
    }
    puts("PASS all 256 hillside and window states, either reward order and repeat visits");
}

static void oldFieldGuide(void) {
    Game t = {0};
    Save start = {
        .hp = 100, .area = FIELD, .z = -12, .sketches = 15, .softStep = 1, .tracked = Q_LAMP};
    assert(valid(&start));
    resume(&t, start);
    t.page = FIELD_GUIDE;
    t.row = WIND_FAWN;
    step(&t, (Cmd){.hit = A});
    assert(t.page == PLAY && fieldPin(&t) == WIND_FAWN && goal(&t)->site == WEST_ROAD);
    interact(&t, WEST_ROAD);
    assert(t.p.area == WINDMERE && goal(&t)->site == WILD_TARGET && t.p.tracked == Q_LAMP);
    t.page = FIELD_GUIDE;
    t.row = WIND_FAWN;
    step(&t, (Cmd){.hit = A});
    assert(fieldPin(&t) < 0 && t.p.tracked == Q_LAMP);
    t.p.hillside = kinds[BARLEY_GOOSE].stamp;
    t.page = FIELD_GUIDE;
    t.row = BARLEY_GOOSE;
    step(&t, (Cmd){.hit = X});
    assert(t.sound == GOOSE_CALL && t.wild.answer == 55);
    for (int i = 0; i < 55; i++) {
        step(&t, (Cmd){0});
        assert(t.sound != GOOSE_CALL);
    }
    assert(!t.wild.answer && strstr(t.msg, "wind"));
    puts("PASS old guide trails through the west arch without replacing a quest, no distant "
         "replies");
}

void natureChecks(void) {
    oldFieldGuide();
    seamChecks();
    roamChecks();
    nightlights();
}
