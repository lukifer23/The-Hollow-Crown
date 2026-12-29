#include "pilot.h"
static void view(float x, float z, float tilt, const char *frame) {
    look(x, z, tilt);
    mark(frame);
}
static void readSite(int id, const char *detail, const char *frame) {
    assert(nearest(&g) == id);
    press(A);
    assert(g.page == TALK && g.dialog == id && strstr(g.msg, detail));
    pauseSteps(45);
    mark(frame);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static void guide(int id) {
    assert(goal(&g)->site == id);
    Point pt;
    assert(destination(&g, &pt) && fabsf(pt.x - sites[id].x) < .01f &&
           fabsf(pt.z - sites[id].z) < .01f);
}
static void doubleTake(int seal, const char *frame) {
    Point q = sealCenter(seal);
    go(q.x, q.z);
    pauseSteps(12);
    float before = g.mana;
    press(R);
    assert(g.mana < before - 10 && shadowSeat(&g) == seal && !g.attack);
    pauseSteps(13);
    mark(frame);
}

static void readOrder(void) {
    assert(g.p.area == GREAT_HALL);
    go(-3.15f, -1.26f);
    view(8, 0, -.218f, "emptyHall");
    go(3.03f, 0);
    view(8, 0, -.207f, "steps");
    go(5.84f, .09f);
    readSite(SUN_DAIS, "consent", "imperial");
    assert((g.p.watch & SAW_DAIS) && !(g.p.watch & ORDER_STAYED));
    go(-3.68f, .01f);
    view(-4, 11, -.134f, "northArch");
    go(-3.68f, 10.81f);
    use(HALL_NORTH);
    assert(g.p.area == SCRIPTORIUM);
}

static void pressHouse(bool returned) {
    assert(g.p.area == SCRIPTORIUM);
    view(0, 2.3f, .177f, "scribe");
    if (!returned) {
        go(.18f, 2.19f);
        readSite(STAMP_BLOCK, "screws", "underPress");
        go(1.62f, .6f);
        doubleTake(WAX_PAD, "wax");
        guide(PEN_PLATE);
        go(.1f, .08f);
        view(3.57f, 0, .318f, "lookBack");
        resumeTrip();
        assert(!g.shade.set && !g.shade.press);
    }
    doubleTake(QUILL_PAD, "quill");
    guide(WAX_PLATE);
    go(1.2f, .03f);
    view(.1f, 3.98f, .29f, "secondPen");
    go(3.62f, -.05f);
    mark("twoHands");
    pauseSteps(50);
    assert(g.shade.press == PRESS_TICKS && (g.p.watch & PRESS_OPEN) && !(g.p.watch & FIVE_STAMPS));
    resumeTrip();
    assert(!g.shade.set && (g.p.watch & PRESS_OPEN));
    guide(STAMP_BLOCK);
    pauseSteps(162);
    view(.07f, 3.24f, .248f, "turnedPage");
    go(.07f, 2.31f);
    readSite(STAMP_BLOCK, "one hand", "oneHand");
    assert(g.p.watch & FIVE_STAMPS);
    resumeTrip();
    readSite(STAMP_BLOCK, "one hand", "repeatStamp");
}

static void beds(void) {
    assert(g.p.area == WATCH_MESS);
    view(-5, -.3f, .102f, "watchSupper");
    go(-1.42f, .26f);
    view(-4, -1.76f, .374f, "stew");
    go(-1.77f, -1.28f);
    readSite(LAST_BOWL, "tiny", "fortyTwo");
    go(1.3f, -.28f);
    view(2.88f, 3.16f, .289f, "bunks");
    go(3.62f, 1.45f);
    readSite(TINY_BOOTS, "brother", "boots");
}
static void hammer(bool back) {
    assert(g.p.area == SHIELD_FORGE);
    view(.08f, -3.42f, .376f, "shieldRoom");
    if (!back) {
        go(.07f, -2.1f);
        readSite(TRIP_HAMMER, "shadow", "whichDie");
        doubleTake(STAR_DIE, "falseSun");
        go(0, -2.03f);
        use(TRIP_HAMMER);
        assert(g.page == PLAY && g.shade.blow && !(g.p.watch & MOULD_FREE));
        pauseSteps(53);
        go(1.8f, 1.02f);
        pauseSteps(92);
        view(3.66f, .42f, .52f, "chipped");
    }
    doubleTake(SUN_DIE, "mould");
    go(1.02f, -2.12f);
    view(3.68f, .5f, .41f, "glassSmith");
    assert(nearest(&g) == TRIP_HAMMER);
    press(A);
    assert(g.page == TALK && g.dialog == TRIP_HAMMER && strstr(g.msg, "crescent"));
    pauseSteps(12);
    mark("smithFalls");
    assert(g.shade.blow >= 32 && g.shade.blow <= 35);
    pauseSteps(48);
    mark("smithSays");
    assert(!g.shade.blow);
    press(A);
    pauseSteps(11);
    mark("struck");
    pauseSteps(64);
    assert(g.p.watch & MOULD_FREE);
    use(TRIP_HAMMER);
    if (!back) {
        go(-1.151f, -1.82f);
        view(-5.17f, -1.82f, .061f, "brassSpring");
        go(-3.391f, -1.81f);
        readSite(FORGE_STRAP, "24 stamina", "kiteStrap");
        resumeTrip();
        assert(hasBrace(&g.p) && nearest(&g) != FORGE_STRAP);
        go(-1.151f, -1.82f);
    }
    go(0, 3.88f);
    use(SHIELD_OUT);
    assert(g.p.area == FIELD);
}
static void stayOrder(void) {
    assert(g.p.area == GREAT_HALL);
    go(-4.28f, 0);
    readSite(WEST_MAT, "guest", "right");
    doubleTake(GUEST_PAD, "mat");
    guide(SUN_DAIS);
    go(.4f, .02f);
    pauseSteps(72);
    press(SELECT);
    press(A);
    assert(g.page == MAP && shadowSeat(&g) == GUEST_PAD);
    mark("twoGuests");
    press(A);
    view(-4.2f, .12f, .194f, "visitor");
    view(8.3f, 0, -.187f, "clockFace");
    go(5.09f, 0);
    readSite(SUN_DAIS, "don't", "refusal");
    pauseSteps(168);
    mark("answeringDoor");
    pauseSteps(124);
    assert(g.p.watch == WATCH_RECORDS && completed(&g.p, Q_SHADOW));
    resumeTrip();
    readSite(SUN_DAIS, "NO", "doorway");
    go(-6.91f, 0);
    use(HALL_OUT);
    assert(g.p.area == FIELD);
}
void refusalWalk(bool returning) {
    int xp = g.p.xp;
    if (!returning) {
        init(&g);
        pauseSteps(20);
        press(A);
        press(RIGHT);
        press(A);
        xp = g.p.xp;
        assert(!g.p.flags && !g.p.weapon && !g.p.watch && journalRow(&g.p, Q_SHADOW) == -1);
        followLane("oat_road", 1, 10);
        followLane("fall_path", 13, 10);
        followLane("laurel_stair", 1, 13);
        view(460, -34, -.214f, "keepDoor");
        go(450.55f, -34);
        readSite(HALL_DOOR, "R1", "imprint");
        assert(g.p.tracked == Q_SHADOW && g.p.watch == WATCH_GLASS);
        int purse = g.p.gold;
        go(-6.16f, 5.32f);
        view(-7.88f, 5.62f, .5f, "fallenHem");
        readSite(HALL_LINING, "9 coins", "lastWage");
        assert(g.p.gold == purse + 9 && nearest(&g) != HALL_LINING);
        go(-6.06f, -.72f);
        readOrder();
        pressHouse(false);
        go(-5.38f, 0);
        use(INK_WEST);
        beds();
        go(.18f, -2.54f);
        use(MESS_OUT);
        go(421, -44.8f);
        use(SHIELD_DOOR);
        hammer(false);
        go(422, -34);
        go(450.58f, -34);
        use(HALL_DOOR);
    } else {
        rideFromHome();
        followLane("oat_road", 1, 8);
        followLane("charcoal", 1, 1);
        followLane("ox_cart", 1, 19);
        go(448, -43.3f);
        go(421, -43.3f);
        go(421, -45);
        assert(g.p.riding && !g.p.watch);
        readSite(SHIELD_DOOR, "R1", "southernArrival");
        assert(!g.p.riding && g.p.tracked == Q_SHADOW);
        hammer(true);
        go(422, -34);
        go(422, -21.44f);
        use(MESS_DOOR);
        beds();
        go(5.5f, 0);
        use(MESS_EAST);
        pressHouse(true);
        go(5.48f, 0);
        use(INK_EAST);
        go(-3.68f, 0);
        guide(SUN_DAIS);
        go(5.3f, 0);
        readSite(SUN_DAIS, "consent", "kingLast");
        guide(WEST_MAT);
    }
    assert(valid(&g.p));
    assert(g.p.area == GREAT_HALL);
    press(SELECT);
    press(A);
    assert(g.page == MAP);
    mark("chairPlan");
    press(A);
    assert(g.page == PLAY);
    stayOrder();
    assert(g.p.xp == xp + 60);
    resumeTrip();
    assert(g.p.watch == WATCH_RECORDS && valid(&g.p));
    press(START);
    press(Y);
    press(LEFT);
    assert(g.page == RECAP && storyCard(&g.p, g.row).quest == Q_SHADOW);
    assert(strstr(storyCard(&g.p, g.row).memory, "voice"));
    mark("guestPrint");
    if (returning) {
        assert(recapCount(&g.p) == 15 + secondJourney() && !g.p.skyworks);
        press(LEFT);
        assert(storyCard(&g.p, g.row).quest == Q_WINGS);
        mark("goldenPrint");
        press(LEFT);
        assert(storyCard(&g.p, g.row).quest == Q_POTS);
        mark("housePrint");
        press(RIGHT);
        press(RIGHT);
    }
    press(A);
    assert(g.page == BOOK && g.row == Q_SHADOW);
    press(B);
    if (returning) {
        go(390, -34);
        use(HIGH_CALL);
        press(A);
        press(B);
        assert(g.page == PLAY && g.p.x < 305 && !g.p.riding);
        go(274, -72);
        followLane("ox_cart", 5, 0);
        followLane("charcoal", 0, 0);
        followLane("oat_road", 7, 0);
        press(SELECT);
        press(SHOT);
        assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TOR &&
               g.index.totals[LIST_OPEN] == 2 && journalRow(&g.p, Q_ORBITS) >= 0 &&
               !loosePage(&g.p));
        mark("allTwentySeven");
        press(B);
        press(X);
        assert(g.page == BOOK && g.row == Q_TOR && !completed(&g.p, Q_TOR));
        mark("torUnfinished");
        press(B);
        assert(g.page == PLAY && g.p.tracked == Q_SHADOW);
        askFriend(GUARD, "carts themselves", "shield", "fenShield");
        askFriend(TRADER, "carry babies", "loops", "vicoBlanket");
        askFriend(INNKEEPER, "forty-three", "onion", "marnSoup");
        askFriend(SAGE, "crooked Y", "stamp", "unaInk");
        askFriend(BESS, "bite out", "fort glass", "bessPrint");
        askFriend(BESS, "the die", "thumb", "bessEdge");
        askFriend(KEEPER, "order from a king", "Whisper", "orrinNo");
        resumeTrip();
        askFriend(GUARD, "the guest", "in the cart", "fenSchool");
        askFriend(GUARD, "the guest", "tomorrow", "fenRecruits");
        findCottage("afterTheSeal");
    }
    printf(
        "PASS the right to refuse, %s, two witnesses, supply note, twelve beds, exit and reload\n",
        returning ? "mounted, hammer first" : "unarmed, order first and wrong die");
}

void returnToHall(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    assert(g.page == PLAY && g.p.area == FIELD && g.p.xp == 43 && g.p.sail == SKY_BITS &&
           !g.p.watch && g.p.tracked == Q_WINGS && !g.p.flags && valid(&g.p));
    // An older file does not gain the doors or the refusal just by
    // opening the new board. Its existing whistle remains usable.
    press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads && !hasPage(g.index.missing, Q_WINGS));
    // Check every later invitation against this particular older save
    // before looking back through the original notices in order.
    int added = caseNotice();
    for (int i = 0; i < added; ++i) {
        press(UP);
        assert(g.index.cursor == g.index.count - 1 - i && g.index.ids[g.index.cursor] >= Q_CASE);
    }
    assert(hasPage(g.index.missing, Q_WHEEL) && !g.p.wheel && !hasLead(&g.p, Q_WHEEL));
    assert(hasPage(g.index.missing, Q_TEETH) && !g.p.drove && !hasLead(&g.p, Q_TEETH));
    assert(hasPage(g.index.missing, Q_ADDRESS) && !g.p.parcels && !hasLead(&g.p, Q_ADDRESS));
    assert(hasPage(g.index.missing, Q_BUTTON) && !g.p.picnic && !hasLead(&g.p, Q_BUTTON));
    assert(hasPage(g.index.missing, Q_LAST_CART) && !g.p.lateCart && !hasLead(&g.p, Q_LAST_CART));
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_KNOCK && !g.p.knock);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_LISTENER && !g.p.listener);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_AMBER && leadFirst(&g.p, Q_AMBER) == Q_AMBER);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_VESPER && leadFirst(&g.p, Q_VESPER) == Q_SHADOW);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_ORBITS && leadFirst(&g.p, Q_ORBITS) == Q_SHADOW);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_CART);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_TOR);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_SHADOW);
    press(X);
    resumeTrip();
    assert(g.page == PLAY && g.p.tracked == Q_SHADOW && samePages(g.p.leads, onePage(Q_SHADOW)) &&
           !g.p.watch && g.p.sail == SKY_BITS && g.p.xp == 43);
    use(LOW_CALL);
    press(A);
    press(B);
    assert(g.page == PLAY && g.p.x > 380);
    go(450.58f, -34);
    readSite(HALL_DOOR, "R1", "firstHall");
    go(5.63f, 0);
    readSite(SUN_DAIS, "consent", "firstOrder");
    resumeTrip();
    assert(g.p.area == GREAT_HALL && g.p.tracked == Q_SHADOW && g.p.sail == SKY_BITS &&
           !anyPages(g.p.leads) && g.p.watch == (WATCH_GLASS | SAW_DAIS) && g.p.xp == 43 &&
           valid(&g.p));
    puts("PASS 0.66 whistle, flight into pass, first order, save and continue inside hall");
}
void refusalChecks(void) {
    // Optional beds and soup can be inspected before any puzzle. Read stamps
    // imply a lifted press. Refusal needs both rooms and the voice at the sun.
    Save p = {.hp = 100, .area = SCRIPTORIUM, .watch = WATCH_GLASS, .tracked = Q_SHADOW};
    for (unsigned w = 0; w <= 256; w++) {
        p.watch = w;
        bool possible = (w & 1) && (!(w & 2) || w & 128) && (!(w & 8) || (w & 198) == 198);
        assert(validWatch(&p) == possible && valid(&p) == possible);
        if (possible)
            assert(completed(&p, Q_SHADOW) == !!(w & ORDER_STAYED));
    }
    Game t = {0};
    p.watch = WATCH_GLASS;
    p.x = sealCenter(QUILL_PAD).x;
    resume(&t, p);
    t.mana = 0;
    step(&t, (Cmd){.hit = R, .held = R});
    assert(!t.shade.set && !t.attack);
    t.mana = 75;
    for (int n = 0; n < 45; n++)
        step(&t, (Cmd){.held = R});
    assert(!t.shade.set);
    step(&t, (Cmd){.hit = R, .held = R});
    assert(shadowSeat(&t) == QUILL_PAD);
    for (int n = 0; n < 60; n++)
        step(&t, (Cmd){0});
    assert(!t.shade.press);
    // Standing on a single plinth with your double does not count twice.
    t.p.x = sealCenter(WAX_PAD).x;
    for (int n = 0; n < 30; n++)
        step(&t, (Cmd){0});
    assert(t.shade.press == 30 && t.p.watch == WATCH_GLASS);
    t.p.x = 0;
    for (int n = 0; n < 40; n++)
        step(&t, (Cmd){0});
    assert(!t.shade.press && t.p.watch == WATCH_GLASS);
    resume(&t, safeProfile(&t));
    assert(!t.shade.set && !t.shade.press);
    // The second working order must be as good as the first.
    t.p.x = sealCenter(WAX_PAD).x;
    step(&t, (Cmd){.hit = R, .held = R});
    t.p.x = sealCenter(QUILL_PAD).x;
    for (int n = 0; n < PRESS_TICKS; n++)
        step(&t, (Cmd){0});
    assert(t.shade.press == PRESS_TICKS && (t.p.watch & PRESS_OPEN) && t.save);
    resume(&t, safeProfile(&t));
    assert(!t.shade.set && goal(&t)->site == STAMP_BLOCK);
    puts(
        "PASS Watch evidence, exhausted spell, held shoulder, partial release and wax-first press");
}
