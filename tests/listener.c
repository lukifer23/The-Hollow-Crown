#include "pilot.h"
#include "conversations.h"
#include <stdlib.h>

static void toSign(int id) {
    seek(id, NULL);
    assert(g.target == id);
    use(id);
}
static void forestLead(void) {
    init(&g);
    press(A);
    press(A);
    assert(!listenerKnown(&g.p) && !bookHas(&g.p, LEAF_LISTENER));
    go(0, -24);
    look(-3, -24, .18f);
    pauseSteps(134);
    assert(research(&g.p, LEAF_FAN) == FIELD_NOTE);
    go(0, 10);
    Site s = liveSite(&g, HEALER);
    go(s.x + .96f, s.z);
    greetReader(HEALER, NULL);
    askReader("biggest track", "mudCups");
    press(B);
    if (g.page == TALK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == Q_LISTENER && !hasLead(&g.p, Q_LISTENER));
    assert(listenerKnown(&g.p) && !g.p.listener && !anyPages(activeLeads(&g.p)));
    press(SELECT);
    mark("listenLead");
    press(B);
}
static void walkAfterHim(int stop) {
    int last = stagBend(&g.p);
    for (int i = 0; i < 3000 && stagBend(&g.p) < stop; i++) {
        Point to;
        float r;
        assert(g.page == PLAY && g.stag.active && goal(&g)->site == STAG_TARGET);
        if (!guideTurn(&g, &to, &r) || !g.guide.found) {
            fprintf(stderr, "No trail at %.2f %.2f toward %.2f %.2f bend %d\n", g.p.x, g.p.z,
                    g.stag.at.x, g.stag.at.z, last);
            abort();
        }
        float angle = atan2f(to.x - g.p.x, to.z - g.p.z);
        float dir = remainderf(angle - g.p.yaw, 2 * PI);
        float turn = clamp(dir * 3, -.72f, .72f);
        float walk = clamp((r - 4.75f) * .84f, 0, .95f);
        cmd((Cmd){.turn = turn, .x = walk * sinf(dir), .z = walk * cosf(dir)});
        if (last != stagBend(&g.p)) {
            last = stagBend(&g.p);
            if (last == 2)
                mark("stagTrail");
            if (last == 8)
                mark("turnBack");
            if (last == 11)
                mark("underBough");
        }
    }
    if (stagBend(&g.p) != stop) {
        fprintf(stderr, "Lost stag at %.2f %.2f toward %.2f %.2f bend %d\n", g.p.x, g.p.z,
                g.stag.at.x, g.stag.at.z, last);
        abort();
    }
    pauseSteps(24);
}
static void readRoot(int site, const char *shot) {
    seek(site, NULL);
    look(sites[site].x, sites[site].z, .294f);
    press(A);
    assert(g.page == TALK && g.dialog == site);
    pauseSteps(50);
    mark(shot);
    press(A);
    assert(g.page == PLAY);
}
void listenerWalk(bool together) {
    if (!together)
        forestLead();
    toSign(EAST_ROAD);
    toSign(FOREST_ROAD);
    assert(g.p.area == BLACKROOT && g.p.tracked == Q_LISTENER);
    if (!together) {
        go(-37, 12);
        look(-38, 14, .15f);
        for (int i = 0; i < 137; i++)
            cmd((Cmd){.held = L});
        assert(research(&g.p, LEAF_ECHO) == FIELD_NOTE);
        press(SELECT);
        press(RIGHT);
        press(RIGHT);
        press(X);
        press(UP);
        assert(g.page == FIELD_GUIDE && g.row == LEAF_ECHO);
        press(A);
        mark("rootRhythm");
        press(B);
        press(B);
        press(B);
    }
    approach(BASS_ROOT, 7, "twoDrums");
    seek(BASS_ROOT, NULL);
    look(-22, 23, .28f);
    mark("broadRoot");
    go(-20, 22.3f);
    use(TREBLE_ROOT); // Wrong first note.
    assert((g.p.listener & CALL_PREFIX) == 0 && !g.stag.active);
    toSign(BASS_ROOT);
    assert((g.p.listener & CALL_PREFIX) == 1);
    resumeTrip();
    toSign(TREBLE_ROOT);
    assert((g.p.listener & CALL_PREFIX) == 2 && !g.stag.active);
    resumeTrip();
    use(TREBLE_ROOT);
    assert(stagCalled(&g.p) && !bookHas(&g.p, LEAF_LISTENER));
    look(g.stag.at.x, g.stag.at.z, .075f);
    mark("whiteShape");
    pauseSteps(31);
    for (int i = 0; i < 24; i++)
        cmd((Cmd){.held = L});
    assert(g.stag.glass && g.stag.still == 24);
    pauseSteps(9);
    assert(!g.stag.still && !g.stag.glass);
    for (int i = 0; i < 113; i++) {
        Cmd c = {.held = L};
        cmd(c);
        if (i == 58)
            markHeld("listenerInk", c);
        if (i == 94)
            markHeld("antlerLight", c);
    }
    assert(research(&g.p, LEAF_LISTENER) == PICTURE && !stagBend(&g.p));
    walkAfterHim(BAND_STOP);
    pauseSteps(70);
    assert(stagBend(&g.p) == BAND_STOP && g.stag.bow == 1);
    mark("ringingBark");
    readRoot(COPPER_BAND, "ferrule");
    float before = g.stag.yaw;
    pauseSteps(12);
    assert(g.stag.bow > 0 && g.stag.bow < 1 && !g.stag.speed && g.stag.yaw == before);
    mark("leaveCopper");
    walkAfterHim(8);
    resumeTrip();
    assert(stagBend(&g.p) == 8 && g.stag.active);
    walkAfterHim(LAST_STOP);
    pauseSteps(69);
    assert(g.stag.bow == 1);
    mark("lastStand");
    readRoot(BREAD_ROOT, "oneWinter");
    assert(research(&g.p, LEAF_LISTENER) == FIELD_NOTE && !completed(&g.p, Q_LISTENER));
    resumeTrip();
    press(SELECT);
    mark("ovenPage");
    press(RIGHT);
    press(RIGHT);
    press(X);
    press(UP);
    assert(g.page == FIELD_GUIDE && g.row == LEAF_LISTENER);
    mark("whitePage");
    press(A);
    mark("antlerNote");
    press(B);
    press(B);
    press(B);
    press(SELECT);
    press(A);
    assert(g.page == MAP);
    browseTo(UP, BREAD_ROOT);
    int index = mapLandmark(&g.p, g.row);
    assert(index >= 0 && landmarks[index].site == BREAD_ROOT);
    mark("groveChart");
    press(B);
    press(B);
    if (together) {
        for (int i = LAST_STOP - 1; i >= 0; --i)
            go(whiteTrail[i].x, whiteTrail[i].z);
        go(-24, 16.25f);
        greetReader(WICK, NULL);
        askReader("asked in spring", "theOven");
        press(B);
        if (g.page == TALK)
            press(B);
    }
    toSign(MOSS_ARCH);
    toSign(FALLS_BACK);
    seek(HEALER, NULL);
    int xp = g.p.xp;
    greetReader(HEALER, "breadCrust");
    assert(g.p.xp == xp + 38 && completed(&g.p, Q_LISTENER));
    press(A);
    wearReward(MOSSCLOAK, "leafFront", "leafBack");
    greetReader(HEALER, NULL);
    assert(g.p.xp == xp + 38);
    askReader("remember the words", "springBoots");
    press(B);
    if (g.page == TALK)
        press(B);
    if (together) {
        greetReader(HEALER, NULL);
        askReader("two voices", "heartBeat");
        press(B);
        if (g.page == TALK)
            press(B);
    }
    resumeTrip();
    assert(g.p.outfit == MOSSCLOAK && g.p.xp == xp + 38 && !g.stag.active);
    if (!together)
        assert(!g.p.weapon && !g.p.flags && !g.p.gold && g.p.xp == 38);
    if (!together) {
        go(0, -10);
        go(-3.2f, -15.4f);
        look(-1.05f, -19.6f, .57f);
        pauseSteps(135);
        int marks = 0;
        for (int i = 0; i < g.wild.count; i++) {
            const Animal *a = g.wild.animal + i;
            if (homeOf(&g.wild, i)->kind == MEADOW_HARE && a->trackCount >= 2)
                ++marks;
        }
        assert(marks);
        mark("mudTrail");
    }
    puts("PASS Ivi, tapping roots, four bends and copper, chase, oven door, first spring, "
         "Mosscloak and reload");
}

// Enumerate legal snapshots independently of the reader. Reading either
// piece first is legal. Only the copper band permits the last climb.
void listenerChecks(void) {
    bool states[LISTENER_BITS + 1] = {0};
    Game t = {0};
    Save seed = {.hp = 100, .area = BLACKROOT, .x = -23, .z = 23};
    for (int b = 0; b < 4; ++b) {
        unsigned clues = (b & 1 ? BAND_READ : 0) | (b & 2 ? ROOT_FOUND : 0);
        states[clues] = true;
        for (int i = 0; i <= 3; i++)
            states[clues | DRUM_TAPPED | i] = true;
        for (int n = 0; n <= ((b & 1) ? LAST_STOP : BAND_STOP); n++) {
            unsigned w = clues | DRUM_TAPPED | 3 | WHITE_SKETCH | (n << WALK_SHIFT);
            states[w] = true;
            if (n == LAST_STOP && (b & 2))
                states[w | WINTER_WORD] = states[w | WINTER_WORD | MOSS_GIFT] = true;
        }
    }
    int count = 0;
    for (unsigned bits = 0; bits <= LISTENER_BITS; bits++) {
        Save p = seed;
        p.listener = bits;
        assert(validListener(&p) == states[bits]);
        if (!states[bits])
            continue;
        ++count;
        assert(valid(&p));
        resume(&t, p);
        assert(t.stag.active == stagCalled(&p));
        assert(completed(&p, Q_LISTENER) == ((bits & MOSS_GIFT) != 0));
        assert((journalRow(&p, Q_LISTENER) >= 0) == (bits != 0));
        assert(bookHas(&p, LEAF_LISTENER) == !!(bits & WHITE_SKETCH));
        if (!stagCalled(&p))
            continue;
        assert(stagBend(&p) <= LAST_STOP && !solid(BLACKROOT, t.stag.at.x, t.stag.at.z, 1.25f));
        trackQuest(&t, Q_LISTENER);
        assert(valid(&t.p));
        if (!completed(&p, Q_LISTENER)) {
            Point aim;
            assert(destination(&t, &aim) && isfinite(aim.x) && isfinite(aim.z));
        }
    }
    for (int n = 1; n <= LAST_STOP; ++n) {
        Point a = whiteTrail[n - 1], b = whiteTrail[n];
        for (int j = 0; j <= 100; ++j) {
            float x = a.x + (b.x - a.x) * j * .01f, z = a.z + (b.z - a.z) * j * .01f;
            assert(!solid(BLACKROOT, x, z, 1.34f));
        }
    }
    // Boots first. No notice, conversation, moth or equipment.
    for (int order = 0; order < 2; order++) {
        resume(&t, seed);
        interact(&t, order ? COPPER_BAND : BREAD_ROOT);
        assert(t.page == TALK && !stagCalled(&t.p) && !hasLead(&t.p, Q_LISTENER));
        t.page = PLAY;
        interact(&t, order ? BREAD_ROOT : COPPER_BAND);
        assert(!completed(&t.p, Q_LISTENER) && !(t.p.listener & WINTER_WORD));
        t.page = PLAY;
        interact(&t, BASS_ROOT);
        interact(&t, TREBLE_ROOT);
        interact(&t, BASS_ROOT);
        assert((t.p.listener & CALL_PREFIX) == 1);
        interact(&t, TREBLE_ROOT);
        interact(&t, TREBLE_ROOT);
        assert(stagCalled(&t.p) && t.stag.active && valid(&t.p));
        t.p.yaw = atan2f(t.stag.at.x - t.p.x, t.stag.at.z - t.p.z);
        t.attack = 6;
        listenForStag(&t, (Cmd){.held = L});
        assert(t.stag.alert && !t.stag.glass);
        t.attack = 0;
        for (int k = 0; k < 162; k++)
            listenForStag(&t, (Cmd){.held = L});
        assert(t.p.listener & WHITE_SKETCH);
        for (int k = 0; k < 1200; k++)
            listenForStag(&t, (Cmd){0});
        int checkpoint = stagBend(&t.p);
        assert(!t.stag.speed && checkpoint < BAND_STOP);
        enter(&t, BELLWATER, 14, 12);
        assert(!t.stag.active && !t.stag.glass);
        enter(&t, BLACKROOT, -37, 12);
        assert(stagBend(&t.p) == checkpoint && t.stag.active);
        for (int k = 0; k < 3000 && stagBend(&t.p) < LAST_STOP; k++) {
            t.p.x = t.stag.at.x - 2;
            t.p.z = t.stag.at.z - 2;
            listenForStag(&t, (Cmd){0});
        }
        assert(stagBend(&t.p) == LAST_STOP);
        interact(&t, BREAD_ROOT);
        assert(t.p.listener & WINTER_WORD);
        enter(&t, FIELD, 0, -25);
        interact(&t, HEALER);
        assert(t.p.xp == 38 && canWear(&t.p, MOSSCLOAK));
        interact(&t, HEALER);
        assert(t.p.xp == 38 && valid(&t.p));
    }
    printf("PASS %d valid root records out of %d, alternate leads, all bends, alert, return and "
           "reward once\n",
           count, LISTENER_BITS + 1);
}
