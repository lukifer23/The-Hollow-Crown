#include "pilot.h"
#include "memories.h"
#include "conversations.h"

static void openFor(int who) {
    press(SELECT);
    press(LEFT);
    press(UP);
    assert(g.page == BOOK && g.bookTab == FRIENDS && g.row == PETS);
    press(A);
    assert(g.page == ALBUM);
    for (int i = 0; i < PATCHES && g.stories.reader != memoryIndex(who); i++)
        press(RIGHT);
    assert(g.stories.reader == memoryIndex(who));
}
void visitReader(int who, const char *view) {
    int tracked = g.p.tracked;
    openFor(who);
    if (view)
        mark(view);
    press(Y);
    if (visitingSite(&g) != who)
        fprintf(stderr, "Visit %d: page %d pin %d says %s\n", who, g.page, g.pin, g.msg);
    assert(g.page == PLAY && visitingSite(&g) == who && g.p.tracked == tracked);
    for (int hop = 0; hop < 7 && goal(&g)->site != who; hop++) {
        int site = goal(&g)->site;
        assert(gateAt(site) || site == HOLD_DOOR || site == HOLD_OUT || site == MARCH_DOOR ||
               site == MARCH_OUT);
        seek(site, NULL);
        use(site);
        assert(visitingSite(&g) == who && g.p.tracked == tracked);
    }
    // The lamp loft is most of a kilometre away. Take it in two legs.
    if (who == BESS && g.p.area == FIELD && g.p.z > -250)
        approach(who, 250, NULL);
    if (who == EDA) {
        approach(who, 55, "willowEdge");
        approach(who, 42, "willowShade");
        approach(who, 36, "willowLight");
    } else if (who == JORY)
        approach(who, 25, metBefore(&g.p, JORY) ? NULL : "riverbound");
    seek(who, NULL);
    assert(g.target == who);
}

void greetReader(int id, const char *name) {
    Site s = liveSite(&g, id);
    look(s.x, s.z, .122f);
    pauseSteps(15);
    if (g.target != id)
        seek(id, NULL);
    press(A);
    assert(g.dialog == id && g.page == TALK && metBefore(&g.p, id));
    pauseSteps(46);
    if (name)
        mark(name);
}

void askReader(const char *contains, const char *frame) {
    press(R);
    assert(g.stories.mode == QUESTIONS);
    int n = questionCount(&g);
    for (int i = 0; i < n && !strstr(questionAt(&g, g.stories.topic).question, contains); ++i)
        press(DOWN);
    assert(strstr(questionAt(&g, g.stories.topic).question, contains));
    press(A);
    pauseSteps(59);
    assert(g.stories.mode == ANSWERING);
    if (frame)
        mark(frame);
    press(A);
}

static void interview(int who, const char *greeting, const char *night, const char *sun) {
    int tracked = g.p.tracked;
    Site actor = liveSite(&g, who);
    look(actor.x, actor.z, .119f);
    pauseSteps(29);
    if (greeting)
        mark(greeting);
    press(A);
    if (g.page != TALK || g.pin || g.dialog != who)
        fprintf(stderr, "Visit %s at %.1f,%.1f hour %d got page %d pin %d dialog %d nearest %d\n",
                sites[who].name, g.p.x, g.p.z, localMinute(&g.p), g.page, g.pin, g.dialog,
                nearest(&g));
    assert(g.page == TALK && !g.pin && g.dialog == who && g.p.tracked == tracked);
    pauseSteps(57);
    if (greeting)
        mark(who == EDA ? "glazier" : "ferryman");
    if (!greeting)
        mark(who == PIP ? "apprentice" : who == TRADER ? "marketVoice" : "millVoice");
    press(X);
    if (!greeting)
        mark(who == PIP ? "twoStories" : who == TRADER ? "oneQuestion" : "atOrla");
    assert(g.stories.mode == ASK && g.stories.reader == memoryIndex(who));
    press(A);
    assert(g.stories.mode == QUOTE && g.stories.question == 0);
    pauseSteps(70);
    if (night)
        mark(night);
    else
        mark(who == PIP ? "pipsNight" : who == TRADER ? "vicosNight" : "orlasNight");
    if (sun) {
        press(A);
        assert(g.stories.mode == ASK && g.stories.question == 1);
        press(A);
        pauseSteps(71);
        mark(sun);
        press(X);
        assert(patchSide(&g.p, memoryIndex(who)));
    }
    press(B);
    assert(g.page == PLAY);
}
static void followThread(void) {
    static const Point trail[] = {{-122, 80},  {-118, 84},  {-118, 94},  {-122, 96},  {-124, 101},
                                  {-126, 107}, {-134, 113}, {-140, 115}, {-145, 116}, {-148, 117}};
    for (int k = 1; k < COUNT(trail); k++) {
        stroll(trail[k].x, trail[k].z, 0);
        if (k == 3)
            mark("blueLine");
        if (k == 6)
            mark("knots");
    }
    look(-151, 119, .211f);
    assert(nearest(&g) == EDA && nearbyPlace(&g) == BLUE_CART);
    int xp = g.p.xp;
    press(A);
    assert(g.page == TALK && g.dialog == EDA && sharedPlace(&g) == BLUE_CART);
    pauseSteps(34);
    mark("twoChoices");
    press(Y);
    assert(g.page == WAYSIDE && g.inspected == BLUE_CART && g.p.xp == xp + 3);
    mark("wheelRim");
    pauseSteps(161);
    press(B);
    press(A);
    press(Y);
    assert(g.page == WAYSIDE && g.inspected == BLUE_CART && g.p.xp == xp + 3);
    press(B);
    assert(roadKnown(&g.p) && g.p.tracked == Q_BELL);
    for (int k = COUNT(trail) - 2; k >= 0; --k)
        stroll(trail[k].x, trail[k].z, 0);
}

void visitorsWalk(void) {
    init(&g);
    press(A);
    press(A);
    assert(g.page == PLAY && g.p.tracked == Q_BELL);
    openFor(NIM);
    press(Y);
    assert(g.page == BOOK && g.bookTab == QUESTS && g.row == Q_LEDGER && g.hint && !g.pin);
    press(B);
    visitReader(PIP, NULL);
    interview(PIP, NULL, NULL, NULL);
    visitReader(TRADER, NULL);
    interview(TRADER, NULL, NULL, NULL);
    visitReader(ORLA, "millPatch");
    interview(ORLA, NULL, NULL, NULL);
    resumeTrip();
    visitReader(EDA, "farPatch");
    interview(EDA, "eda", "blueTwine", "clearGlass");
    resumeTrip();
    visitReader(JORY, "oarsman");
    interview(JORY, "jory", "allAboard", "silverRiver");
    assert(schoolGlass(&g.p) && !g.stories.glassGift);
    resumeTrip();
    go(-130, 54);
    go(-122, 54);
    go(-122, 80);
    viewSwitch();
    followThread();
    go(-124, 82);
    go(-126.32f, 81.14f);
    look(-128, 84, .181f);
    pauseSteps(85);
    Site j = liveSite(&g, JORY);
    assert(dist(j.x + 128, j.z - 84) < .2f);
    mark("joryAtWork");
    go(-124, 82);
    look(-124, 89, -.095f);
    mark("classSteps");
    openFor(EDA);
    press(A);
    press(X);
    press(B);
    press(B);
    assert(g.page == PLAY && !patchSide(&g.p, memoryIndex(EDA)));
    mark("coolPanes");
    pauseSteps(98);
    openFor(EDA);
    press(A);
    press(X);
    press(B);
    press(B);
    go(-124, 83.45f);
    assert(nearbyPlace(&g) == SHAREHOUSE && nearest(&g) < 0);
    press(A);
    assert(g.page == WAYSIDE && g.inspected == SHAREHOUSE && windowSeat(&g.p, g.inspected));
    mark("sunCatcher");
    pauseSteps(166);
    int day = g.p.sunrises;
    press(Y);
    assert(g.page == PLAY && localMinute(&g.p) == 19 * 60 + 30 && g.p.sunrises == day);
    pauseSteps(41);
    mark("duskGlass");
    resumeTrip();
    assert(schoolGlass(&g.p) && g.p.sunrises == day && localMinute(&g.p) >= 19 * 60 + 30);
    press(A);
    assert(g.page == WAYSIDE && g.inspected == SHAREHOUSE);
    mark("schoolNight");
    press(Y);
    assert(g.page == PLAY && g.p.sunrises == day + 1 && localMinute(&g.p) == 6 * 60);
    resumeTrip();
    assert(g.p.sunrises == day + 1 && canWeave(&g.p));
    press(SELECT);
    press(A);
    press(Y);
    press(UP);
    assert(g.peopleChart && residentAt(&g.p, g.row) == JORY);
    mark("westRanks");
    press(B);
    press(B);
    press(B);
    go(-119, 83);
    go(-120.95f, 85.01f);
    look(-118, 87, .157f);
    pauseSteps(123);
    mark("edaAtWork");
    go(-119.87f, 85.65f);
    press(A);
    assert(g.page == TALK && g.dialog == EDA && strstr(g.msg, "cottage"));
    mark("thanks");
    press(A);
    viewSwitch();
    visitReader(PIP, NULL);
    press(A | L);
    assert(g.stories.mode == ASK && g.stories.question == 2);
    press(A);
    assert(g.stories.mode == FINISHED_QUILT && g.p.woven);
    mark("pocket");
    press(B);
    wearReward(PATCHWORK, "westernCoat", "westThread");
    resumeTrip();
    openFor(JORY);
    mark("westAlbum");
    assert(storyCount(heard(&g.p)) == 5 && heardStory(&g.p, 14, 0) && heardStory(&g.p, 15, 0));
    assert(heardStory(&g.p, 14, 1) && heardStory(&g.p, 15, 1));
    press(A);
    press(X);
    press(B);
    press(B);
    resumeTrip();
    assert(!patchSide(&g.p, memoryIndex(JORY)) && patchSide(&g.p, memoryIndex(EDA)));
    assert(g.p.outfit == PATCHWORK && completed(&g.p, Q_QUILT));
    assert(g.p.tracked == Q_BELL && goal(&g)->site == KEEPER);
}

void visitorChecks(void) {
    Game sim = {0};
    int pairs = 0;
    // Exercise every source landscape, including the underfall stairs
    // and disjoint ferries. Never hand an inter-area point to the guide.
    for (int from = 0; from < AREAS; ++from) {
        if (!outside(from) && from != LEDGER && from != OWLHOLD)
            continue;
        for (int who = 0; who < RESIDENTS; who++) {
            int id = actorSite(who);
            Save p = {.hp = 100, .area = from, .mill = REVERSED | COUNTED, .tracked = Q_LAMP};
            if (from == LEDGER)
                p.z = -6;
            // Beyond the east doors. Nobody is sent there before the bar is lifted.
            bool march = from == MARCH || sites[id].area == MARCH;
            if (march || from == OWLHOLD) {
                p.knock = ENTERED_BOUGH;
                p.hold = HOLD_BITS;
                p.march = 63;
                p.x = from == MARCH ? -46 : 0;
                p.z = from == MARCH ? 16 : 0;
            }
            if (id == IRIS_WAIN) {
                resume(&sim, p);
                sim.stories.reader = memoryIndex(id);
                openAlbum(&sim);
                storyInput(&sim, Y);
                assert(sim.page == CONTENTS && sim.index.leads &&
                       sim.index.ids[sim.index.cursor] == Q_AMBER && !sim.p.amber);
                p.amber = amberHousehold();
            }
            resume(&sim, p);
            sim.stories.reader = memoryIndex(id);
            openAlbum(&sim);
            assert(sim.page == ALBUM && albumAction(&sim));
            storyInput(&sim, Y);
            assert(sim.page == PLAY && visitingSite(&sim) == id);
            // The two ends of the road are now five crossings apart. Test
            // Bellbough's extra threshold separately and keep the old bound.
            if (from == BELLBOUGH && sites[id].area != BELLBOUGH && sites[id].area != OWLHOLD && !march) {
                assert(goal(&sim)->site == BOUGH_GATE);
                interact(&sim, BOUGH_GATE);
                assert(sim.p.area == BLACKROOT && visitingSite(&sim) == id &&
                       sim.p.tracked == Q_LAMP);
            }
            // Owlhold adds its own door and two more forest roads at either end.
            int hops = 0;
            int limit = march ? 9 : from == OWLHOLD || sites[id].area == OWLHOLD ? 7 : 4;
            while (goal(&sim)->site != id) {
                int at = goal(&sim)->site;
                if (sites[id].area == BELLBOUGH && at == LARCH_GATE) {
                    assert(sim.p.area == BLACKROOT);
                    interact(&sim, at);
                    assert(sim.p.area == BELLBOUGH && visitingSite(&sim) == id &&
                           goal(&sim)->site == id && sim.p.tracked == Q_LAMP);
                    break;
                }
                assert(++hops <= limit && (gateAt(at) || at == TIDE_STAIR || at == TIDE_DOOR ||
                                      at == HOLD_DOOR || at == HOLD_OUT || at == MARCH_DOOR ||
                                      at == MARCH_OUT));
                assert(sites[at].area == sim.p.area);
                interact(&sim, at);
                assert(visitingSite(&sim) == id && sim.p.tracked == Q_LAMP);
            }
            Point point;
            Site live = liveSite(&sim, id);
            assert(sim.p.area == live.area && destination(&sim, &point));
            assert(dist(point.x - live.x, point.z - live.z) < .001f);
            openAlbum(&sim);
            storyInput(&sim, Y);
            assert(!sim.pin && sim.p.tracked == Q_LAMP);
            ++pairs;
        }
    }
    assert(pairs == RESIDENTS * (OUTDOORS + 2));
    for (int i = 0; i < 3; i++) {
        const int dockIds[] = {IRON_DOCK, GLASS_DOCK, SKY_DOCK};
        Site dock = sites[dockIds[i]];
        Save p = {.area = LEDGER, .x = dock.x, .z = dock.z};
        assert(visitGoal(&p, NIM)->site == dockIds[i]);
        assert(visitGoal(&p, JORY)->site == dockIds[i]);
    }
    // Simulate an arrival on top of a character whose routine was
    // delayed before the game closed. The resident waits on their own
    // path until the traveler moves. Check day wrap and late travel.
    const int walking[] = {SMITH, PIP, SHEPHERD, GUARD, EDA, JORY, BESS, KIT};
    int arrivals = 0;
    for (int hour = 0; hour < 24; ++hour)
        for (int k = 0; k < COUNT(walking); ++k) {
            int id = walking[k];
            Save p = {.hp = 100, .clock = hour * 60 * MINUTE_TICKS, .z = -27};
            resume(&sim, p);
            Site spot = liveSite(&sim, id);
            p.x = spot.x;
            p.z = spot.z;
            resume(&sim, p);
            assert(sim.p.x == p.x && sim.p.z == p.z && sim.p.clock == p.clock);
            Site at = liveSite(&sim, id);
            float d = dist(at.x - p.x, at.z - p.z);
            assert(d > 1 && d < 1.38f && !solid(FIELD, at.x, at.z, .29f));
            assert(!occupied(&sim, FIELD, p.x, p.z, .32f));
            sim.pin = nlandmarks + 1 + id;
            assert(nearest(&sim) == id);
            for (int step = 0; step < 6; ++step) {
                passTime(&sim.p, 1);
                updateNeighbors(&sim, false);
                assert(nearest(&sim) == id && !sim.folk[actorIndex(id)].moving);
            }
            sim.p.x += 4;
            for (int step = 0; step < 2; ++step) {
                passTime(&sim.p, 1);
                updateNeighbors(&sim, false);
                float speed = sim.folk[actorIndex(id)].speed;
                assert(speed > 0 && speed < 2.42f);
            }
            ++arrivals;
        }
    printf("PASS %d returns to occupied stops, including first light and midnight\n", arrivals);

    // A pin follows the person through the day. The caption must
    // not promise the river from the classroom or call a paused walker
    // a seated one.
    for (int hour = 6; hour <= 21; ++hour) {
        Save p = {.hp = 100, .x = -100, .z = 49, .clock = (hour - 6) * 60 * MINUTE_TICKS};
        resume(&sim, p);
        sim.pin = nlandmarks + 1 + JORY;
        assert(goal(&sim)->site == JORY && !strstr(goal(&sim)->goal, "river"));
        const char *stop = stationName(&sim, JORY);
        if (hour <= 8 || hour >= 21)
            assert(!strcmp(stop, "River landing"));
        if (hour == 9 || hour == 12 || hour == 14 || hour == 20)
            assert(!strcmp(stop, "On the move"));
        if (hour == 11)
            assert(!strcmp(stop, "School steps"));
        if (hour == 17)
            assert(!strcmp(stop, "Checking the oars"));
    }
    // The prompt appeared, but at 2.41--2.65 m the old player could
    // turn to face a moving resident and miss the conversation.
    resume(&sim, (Save){.hp = 100, .x = -.38f, .z = 19, .clock = 97 * MINUTE_TICKS - 1});
    assert(nearest(&sim) == SHEPHERD);
    for (int t = 0; t < 120; ++t) {
        passTime(&sim.p, 1);
        updateNeighbors(&sim, false);
        assert(nearest(&sim) == SHEPHERD && !sim.folk[SHEPHERD].moving);
    }
    sim.p.x = .2f;
    // First tick joins the outbound segment at its origin.
    for (int i = 0; i < 2; ++i) {
        passTime(&sim.p, 1);
        updateNeighbors(&sim, false);
    }
    assert(sim.folk[SHEPHERD].moving);

    for (int order = 0; order < 2; order++) {
        resume(&sim, (Save){.hp = 100, .x = -124, .z = 83.4f});
        for (int i = 0; i < 2; i++) {
            int a = (i ^ order) ? EDA : JORY;
            assert(askForStory(&sim, a));
            if (order)
                storyInput(&sim, DOWN);
            storyInput(&sim, A);
            assert(sim.stories.glassGift == (i == 1));
            assert(schoolGlass(&sim.p) == (i == 1));
            assert((windowSeat(&sim.p, SHAREHOUSE) != NULL) == (i == 1));
            assert(!windowSeat(&sim.p, BLUE_CART) && strlen(windowStory(&sim.p)) < sizeof sim.msg);
            storyInput(&sim, B);
        }
        assert(askForStory(&sim, EDA));
        storyInput(&sim, A);
        assert(!sim.stories.glassGift);
        assert(validQuilt(&sim.p));
        for (int row = 0; row < townSize(&sim.p); ++row) {
            int id = residentAt(&sim.p, row);
            assert(actorIndex(id) >= 0 && residentRow(&sim.p, id) == row);
        }
        sim.p.fleet |= SHARED_LIGHT;
        assert(strstr(familyGreeting(&sim, JORY), "sail"));
    }
    printf("PASS %d quilt visits, three ferry returns, both family orders and edge of talk range\n",
           pairs);
}
