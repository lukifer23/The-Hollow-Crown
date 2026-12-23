#include "pilot.h"
#include "conversations.h"
#include "room.h"

static void drive(bool second) {
    int turns = second ? 3 : 0, last = turns;
    bool span = false;
    const char *moments[] = {"redBrake",   "rightHand",   "secondLeft",
                             "duskyWheat", "eveningBell", "lastBrake"};
    const char *bends[] = {"crook",    "redSwitch", "goldenTrack",
                           "onTheWay", "newRoad",   "barleyBend"};
    press(A);
    assert(g.cart.active && g.cart.second == second && g.page == PLAY && !g.p.riding);
    for (int tick = 0; tick < 4000 && g.cart.active; tick++) {
        float d = cartToTurn(&g);
        int key = cartHandle(&g);
        Cmd c = {.held = d < 16 && d > 6 ? key : 0};
        if (key && g.cart.pressure == 11)
            markHeld(moments[g.cart.turn], c);
        if (g.cart.turn > last && g.cart.flash == 31) {
            markHeld(bends[last], c);
            last = g.cart.turn;
        }
        if (!span && cartRemaining(&g) < 19) {
            markHeld(second ? "sailsAhead" : "birchStand", c);
            span = true;
        }
        if (second && g.cart.distance > 300 && g.cart.distance < 336)
            c.turn = -.84f;
        cmd(c);
        assert(!g.cart.stalled && !solid(FIELD, g.p.x, g.p.z, .5f));
    }
    assert(last == turns + 3 && span && g.page == CART_BOOK && !g.cart.active && valid(&g.p));
    assert(g.inspected == (second ? CART_LOW : CART_MID) &&
           g.p.chimes == (unsigned)(second ? 63 : 7));
}

void barleyWalk(bool continued) {
    if (!continued) {
        init(&g);
        press(A);
        press(A);
        assert(!g.p.flags && !g.p.xp);
    }
    int xp = g.p.xp, gold = g.p.gold;
    assert(g.page == PLAY && !g.p.carriage);
    press(SELECT);
    press(SPRINT);
    assert(g.index.leads && g.index.count >= 1);
    for (int k = 0; k < g.index.count && g.index.ids[g.index.cursor] != Q_CART; ++k)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_CART);
    mark("brakeNote");
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_CART && goal(&g)->site == CART_HIGH);
    if (!continued)
        resumeTrip();
    approach(CART_HIGH, 58, "redAhead");
    seek(CART_HIGH, "redFlag");
    use(CART_HIGH);
    assert(g.page == CART_BOOK && g.p.carriage == CART_FOUND && !g.p.chimes);
    mark("theCart");
    if (!continued) {
        press(A);
        for (int k = 0; k < 900 && !g.cart.stalled; k++)
            cmd((Cmd){.held = R});
        assert(g.cart.stalled && !g.cart.turn && !g.p.chimes);
        mark("stopPawl");
        for (int k = 0; k < 65; k++)
            cmd((Cmd){.held = L});
        assert(!g.cart.stalled && g.cart.turn == 1 && !g.cart.ringing);
        resumeTrip();
        assert(g.p.carriage == CART_FOUND && g.target == CART_HIGH && !g.p.chimes);
        use(CART_HIGH);
    }
    drive(false);
    mark("inTheHem");
    press(B);
    resumeTrip();
    assert(g.target == CART_MID && g.p.carriage == CART_BIRCHES);
    press(SELECT);
    assert(g.row == Q_CART);
    mark("middlePage");
    press(B);
    use(CART_MID);
    drive(true);
    assert(g.p.carriage == CART_DELIVERED);
    mark("brightBarley");
    press(Y);
    int notes = 0;
    for (int k = 0; k < 180; k++) {
        cmd((Cmd){0});
        if (g.sound >= TONE_LOW && g.sound <= TONE_TOP)
            notes++;
    }
    assert(notes == 5); // press(Y) already consumed the first note
    press(A);
    resumeTrip();
    assert(goal(&g)->site == TRADER);
    seek(TRADER, "onTheWayHome");
    press(A);
    assert(g.page == TALK && g.p.carriage == CART_OPEN && g.p.xp == xp + 32 &&
           strstr(g.msg, "blanket") && completed(&g.p, Q_CART));
    pauseSteps(40);
    mark("wakeMe");
    press(B);
    askFriend(TRADER, "brakes to sing", "sister", "brassShoe");
    resumeTrip();
    askFriend(TRADER, "brakes to sing", "hinge", "shopDoor");
    assert(g.p.xp == xp + 32 && g.p.gold == gold);
    press(SELECT);
    assert(g.row == Q_CART && completed(&g.p, Q_CART));
    mark("cartDone");
    if (continued) {
        press(B);
        return;
    }
    press(A);
    if (g.regionChart)
        press(X);
    for (int k = 0; k < nlandmarks; k++) {
        press(DOWN);
        int j = mapLandmark(&g.p, g.row);
        assert(j >= 0);
        if (landmarks[j].site == CART_LOW)
            break;
    }
    mark("gannetReturn");
    press(A);
    assert(g.page == PLAY && g.pin);
    seek(-4, NULL);
    use(CART_LOW);
    mark("freeFare");
    assert(g.page == CART_BOOK);
    press(X);
    assert(g.page == PLAY && g.target == CART_HIGH);
    resumeTrip();
    use(CART_HIGH);
    press(X);
    assert(g.page == PLAY && g.target == CART_LOW && g.p.xp == 32);
    resumeTrip();
    puts("PASS six brake notes, stalled restart, saved descent, Vico twice and both free rides");
}

void barleyChecks(void) {
    // The birch stand must not steal A from the sailback's shed skin.
    const Waymark *shed = waymarks + FIRST_HIDE;
    assert(dist(shed->x - sites[CART_MID].x, shed->z - sites[CART_MID].z) >
           shed->w + 2.97f + TALK_RANGE);
    for (int k = 0; k <= CART_OPEN; ++k)
        for (unsigned bits = 0; bits < 128; bits++) {
            Save s = {.hp = 100, .carriage = k, .chimes = bits};
            assert(validCart(&s) == (bits < (unsigned)(k < CART_BIRCHES    ? 1
                                                       : k == CART_BIRCHES ? 8
                                                                           : 64)));
        }
    for (int k = 0; k <= 4883; k++) {
        Point p = cartRoad(k * .1f);
        assert(!solid(FIELD, p.x, p.z, .81f));
    }
    Game t = {0};
    for (int mode = 0; mode <= 2; mode++) {
        t.opt.mode = mode;
        resume(&t, (Save){.hp = 100, .x = 450.13f, .z = -70, .tea = 2});
        for (int i = 0; i < 2; i++) {
            int stop = CART_HIGH + i;
            assert(t.target == stop);
            step(&t, (Cmd){.hit = A});
            step(&t, (Cmd){.hit = A});
            assert(t.cart.active);
            for (int n = 0; t.cart.active && n < 6000; n++) {
                if (mode == 2 && n == 450) {
                    step(&t, (Cmd){.hit = B});
                    assert(!t.cart.active && t.target == stop &&
                           t.p.chimes == (unsigned)(i ? 7 : 0));
                    step(&t, (Cmd){.hit = A});
                    step(&t, (Cmd){.hit = A});
                }
                int key = cartToTurn(&t) < 17 ? cartHandle(&t) : 0;
                step(&t, (Cmd){.held = mode ? key : A});
                assert(!t.cart.stalled && isfinite(t.view.pitch) &&
                       !solid(FIELD, t.p.x, t.p.z, .51f));
                if (t.cart.active && n % 60 == 0) {
                    Save dock = safeProfile(&t);
                    assert(valid(&dock) &&
                           dist(dock.x - sites[stop].x, dock.z - sites[stop].z) < 2.6f);
                }
            }
            assert(!t.cart.active && t.page == CART_BOOK && valid(&t.p));
            step(&t, (Cmd){.hit = B});
            assert(t.target == stop + 1 && t.p.chimes == (unsigned)(i ? 63 : 7));
        }
        assert(t.p.carriage == CART_DELIVERED);
        step(&t, (Cmd){.hit = A});
        step(&t, (Cmd){.hit = X});
        assert(t.page == CART_BOOK && t.p.carriage == CART_DELIVERED);
    }
    // If Vico owes two journeys, neither pass can displace the other.
    Save both = {.hp = 100,
                 .carriage = CART_DELIVERED,
                 .x = 5,
                 .z = -7,
                 .placesRead =
                     (1 << FIRST_STONE) | (1 << OLD_SURVEY) | (1 << DRY_SPAN) | (1 << LINTEL),
                 .towpath = TOWPATH_LIT};
    assert(valid(&both));
    resume(&t, both);
    interact(&t, TRADER);
    assert(t.page == TALK && t.p.carriage == CART_DELIVERED && (t.p.towpath & ROAD_PASS) &&
           t.p.xp == 25);
    step(&t, (Cmd){.hit = B});
    interact(&t, TRADER);
    assert(t.page == TALK && t.p.carriage == CART_OPEN && t.p.xp == 57 && valid(&t.p));
    step(&t, (Cmd){.hit = B});
    interact(&t, TRADER);
    assert(t.p.carriage == CART_OPEN && t.p.xp == 57 && !(t.p.chimes));
    puts("PASS clear axles along Ox road, all cart bits, Story brake, Legend retreat and dock "
         "saves");
}

// A complete 0.67 home, with the paper tree moved and the lamps lit.
void beforeBrakes(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    assert(g.p.area == HOME && g.p.xp == 1511 && g.p.gold == 146 && g.p.watch == WATCH_RECORDS &&
           placedAt(&g.p, TOR_TREE) == WEST_GLASS && displayTurn(&g.p, TOR_TREE));
    assert(!g.p.carriage && !g.p.chimes && !anyPages(g.p.leads) && !g.p.visited[0] &&
           !g.p.roads[1] && !knownDesign(&g.p, BARLEY_BOX) &&
           samePages(finishedStories(&g.p), firstPages(Q_CART)));
    press(SELECT);
    press(SPRINT);
    for (int k = 0; k < g.index.count && g.index.ids[g.index.cursor] != Q_CART; ++k)
        press(DOWN);
    assert(g.index.leads && g.index.ids[g.index.cursor] == Q_CART);
    press(X);
    assert(g.p.tracked == Q_CART && goal(&g)->site == LEAVE);
    resumeTrip();
    go(0, -3);
    use(LEAVE);
    seek(CART_HIGH, NULL);
    use(CART_HIGH);
    assert(g.page == CART_BOOK && g.p.carriage == CART_FOUND);
    press(B);
    resumeTrip();
    assert(g.p.carriage == CART_FOUND && !g.p.chimes && !hasLead(&g.p, Q_CART) && g.p.xp == 1511 &&
           g.p.gold == 146 && valid(&g.p) && g.p.watch == WATCH_RECORDS &&
           g.p.room.read == BEDTIME_BITS && placedAt(&g.p, TOR_TREE) == WEST_GLASS &&
           hasLenToy(&g.p));
    puts("PASS 0.67 home, 28 stories, cart lead, two restarts, new journey and paper tree");
}
