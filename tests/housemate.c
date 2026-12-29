#include "conversations.h"
#include "pilot.h"
#include <string.h>

// Three newcomers on the very first morning, with real buttons and no coins.
// Then the question, the party and the morning after, from a fixture.
static void turnTo(float yaw) {
    for (int i = 0; i < 300 && fabsf(remainderf(yaw - g.p.yaw, 2 * PI)) > .1f; i++)
        cmd((Cmd){.turn = remainderf(yaw - g.p.yaw, 2 * PI) > 0 ? 1 : -1});
}
static void face(float x, float z, int site) {
    if (g.p.area == FIELD)
        trailTo(x, z);
    else
        go(x, z);
    Site s = liveSite(&g, site);
    float yaw = atan2f(s.x - g.p.x, s.z - g.p.z);
    if (fabsf(remainderf(yaw - g.p.yaw, 2 * PI)) > 1.5f)
        turnTo(yaw);
    look(s.x, s.z, .1f);
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %d %s, nearest is %d at %.1f %.1f in %d\n", site, s.name, nearest(&g), g.p.x, g.p.z, g.p.area);
    assert(nearest(&g) == site);
}
static void bye(void) {
    pauseSteps(20);
    sayGoodbye();
}
static void hear(int site, const char *word, const char *frame) {
    press(A);
    if (g.page != TALK || !strstr(g.msg, word))
        fprintf(stderr, "%s says: %s\n", sites[site].name, g.msg);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word) && strlen(g.msg) <= 157 && valid(&g.p));
    if (frame) {
        pauseSteps(20);
        mark(frame);
    }
    bye();
}
static void hum(const int *notes, int n) {
    for (int i = 0; i < n; i++) {
        face(sites[HORN_PEDAL + notes[i]].x, 10.9f, HORN_PEDAL + notes[i]);
        press(A);
    }
}
static void juniperFavors(bool pictures) {
    int start = g.p.gold;
    // Three pies and a sock
    face(7, 10.9f, JUNIPER);
    hear(JUNIPER, "pies", pictures ? "juniper" : NULL);
    hear(JUNIPER, "sock", NULL);
    face(8.4f, 11.2f, PIE_PLATE);
    hear(PIE_PLATE, "no sock", pictures ? "threePies" : NULL);
    face(11, 11.2f, PIE_PLATE + 2);
    hear(PIE_PLATE + 2, "FOUND IT", NULL);
    assert(favorsDone(&g.p, JUNIPER_TOO) == 1 && g.p.gold == start + 6);
    face(7, 10.9f, JUNIPER);
    if (!g.p.honey) {
        hear(JUNIPER, "honey", NULL);
        trailTo(13, 13.4f);
        use(HIVE2);
        assert(g.p.honey == 1);
        face(7, 10.9f, JUNIPER);
    }
    int honey = g.p.honey;
    hear(JUNIPER, "GOOSE", NULL);
    assert(g.p.honey == honey - 1 && favorsDone(&g.p, JUNIPER_TOO) == 2);
    for (int i = 0; i < GOOSE_HOPS; i++) {
        face(gooseStops[i].x, gooseStops[i].z - 1.2f, PIN_GOOSE);
        if (pictures && i == 1) {
            pauseSteps(16);
            mark("goose");
        }
        if (i == GOOSE_HOPS - 1)
            hear(PIN_GOOSE, "rolling pin", pictures ? "gooseCaught" : NULL);
        else {
            press(A);
            assert(g.page == PLAY && g.company.hop == i + 1);
        }
    }
    assert(favorsDone(&g.p, JUNIPER_TOO) == FAVORS && g.p.gold == start + 18);
}

void inviteJuniper(void) {
    assert(built(&g.p, WORK_LOFT) && partnerOf(&g.p) < 0);
    juniperFavors(false);
    face(7, 10.9f, JUNIPER);
    int coins = g.p.gold, xp = g.p.xp;
    press(A);
    assert(g.page == BIG_QUESTION);
    press(DOWN);
    mark("notJustYet");
    press(B);
    assert(g.page == PLAY && partnerOf(&g.p) < 0);
    resumeTrip();
    assert(partnerOf(&g.p) < 0 && favorsDone(&g.p, JUNIPER_TOO) == FAVORS && g.p.gold == coins && g.p.xp == xp);

    // A traveler can decline, put down the game and come back much
    // later. Keep the refusal checkpoint before deciding to ask again.
    assert(coins == 29 && xp == 3593);
    face(7, 10.9f, JUNIPER);
    press(A);
    assert(g.page == BIG_QUESTION);
    press(DOWN);
    press(A);
    assert(g.page == TALK && partnerOf(&g.p) == JUNIPER_TOO && !(g.p.company & MARRIED));
    mark("oneMorePie");
    bye();
    strollTo(HOUSE_DOOR + SWEET_HOUSE);
    press(A);
    assert(g.p.area == SWEET_SHOP);
    face(0, -.3f, DILLY);
    hear(DILLY, "Five layers", "oneForDilly");
    leaveHouse(SWEET_HOUSE);
    strollTo(HOUSE_DOOR + TOR_HOUSE);
    press(A);
    assert(g.p.area == TOR_ROOM);
    face(.4f, .3f, TOR_SITE);
    hear(TOR_SITE, "OUTSIDE", "frontRow");
    leaveHouse(TOR_HOUSE);
    for (int site = HERB1; site <= HERB3; ++site) {
        strollTo(site);
        use(site);
    }
    assert(g.p.herbs >= 3);
    trailTo(0, 10);
    face(ARCH_X, 9.9f, GREEN_ARCH);
    press(A);
    for (int i = 0; i < 6; i++) {
        assert(g.page == TALK && g.dialog == GREEN_ARCH && !livesWithYou(&g.p));
        pauseSteps(34);
        if (i == 1)
            mark("wheelsForTor");
        if (i == 3)
            mark("twoDoorKeys");
        press(A);
    }
    assert(g.page == PLAY && g.p.xp == xp + 60 && livesWithYou(&g.p));
    resumeTrip();
    assert(livesWithYou(&g.p) && !companyOpen(&g.p, JUNIPER));
    strollTo(WALK_HATS);
    hear(WALK_HATS, "sandwiches", "twoHats");
    assert(walkingWithYou(&g.p));
    trailTo(10, -21);
    trailTo(3, -21);
    pauseSteps(40);
    mark("threeOutWalking");
    strollTo(TWO_PLACE);
    press(A);
    assert(g.page == TALK && satAt(&g.p, 0));
    pauseSteps(45);
    mark("longTin");
    press(A);
    pauseSteps(60);
    resumeTrip();
    assert(walkingWithYou(&g.p) && satAt(&g.p, 0));
    strollTo(WALK_HATS);
    press(A);
    pauseSteps(10);
    assert(g.page == PLAY && !outWalking(&g.p));
    mark("bothHatsBack");
    resumeTrip();
    assert(!outWalking(&g.p) && livesWithYou(&g.p) && satAt(&g.p, 0));
    assert(g.p.gold == coins && g.p.xp == xp + 70 && gardenHours(&g.p));
    readAbout(JUNIPER);
    mark("homeForPie");
    press(A);
    assert(g.page == PLAY && spotPin(&g) == GARDEN_MATE);
    strollTo(GARDEN_MATE);
    hear(GARDEN_MATE, "Dilly", "riverPie");
    resumeTrip();
    assert(g.p.gold == coins && g.p.xp == xp + 70 && placesSat(&g.p) == 1 && valid(&g.p));
}

void housemateWalk(void) {
    init(&g);
    press(A);
    press(A);
    assert(g.p.area == FIELD && !g.p.gold && !g.p.company);
    juniperFavors(true);
    // A lullaby, a trout and an audience
    face(-13.6f, 11.2f, PERRIN);
    hear(PERRIN, "PARP", "perrin");
    hear(PERRIN, "High, high, low", NULL);
    static const int wrong[] = {2, 2, 1}, right[] = {2, 2, 0, 1, 1, 2};
    hum(wrong, 3);
    assert(!g.company.tune && g.notice);
    hum(right, 5);
    face(sites[HORN_PEDAL + 2].x, 10.9f, HORN_PEDAL + 2);
    hear(HORN_PEDAL + 2, "enormous", "lullaby");
    face(-13.6f, 11.2f, PERRIN);
    hear(PERRIN, "trout", NULL);
    trailTo(-6, 23.4f);
    landFish();
    use(FISH);
    assert(g.p.fish == 1);
    face(-13.6f, 11.2f, PERRIN);
    hear(PERRIN, "B flat", NULL);
    hear(PERRIN, "Orrin, Marn and Len", NULL);
    static const int people[] = {SHEPHERD, INNKEEPER, KEEPER};
    for (int i = 0; i < 3; i++) {
        Site s = liveSite(&g, people[i]);
        face(s.x, s.z - 1.5f, people[i]);
        press(A);
        assert(g.page == TALK && strlen(g.msg) <= 157 && g.company.crowd);
        bye();
    }
    assert(g.company.crowd == 7);
    face(-13.6f, 11.2f, PERRIN);
    hear(PERRIN, "They came", NULL);
    assert(favorsDone(&g.p, PERRIN_TOO) == FAVORS && g.p.gold == 36);
    // A map in three pieces and three flags
    face(18.2f, 1.4f, HOLLIS);
    hear(HOLLIS, "lost since Thursday", "hollis");
    hear(HOLLIS, "All three", NULL);
    static const int order[] = {2, 1, 0};
    for (int i = 0; i < MAP_CORNERS; i++) {
        int k = MAP_CORNER + order[i];
        if (i == 2)
            trailTo(0, 10); // All the way across town
        face(sites[k].x, sites[k].z - 1, k);
        hear(k, "corner of a map", i == 1 ? "mapCorner" : NULL);
    }
    face(18.2f, 1.4f, HOLLIS);
    hear(HOLLIS, "YOU ARE HERE", NULL);
    hear(HOLLIS, "flag", NULL);
    trailTo(14, 0); // Round the trees
    trailTo(14, -9);
    face(sites[MAP_FLAG + 1].x, sites[MAP_FLAG + 1].z - 1, MAP_FLAG + 1);
    hear(MAP_FLAG + 1, "Not this one", NULL);
    face(sites[MAP_FLAG].x, sites[MAP_FLAG].z - 1, MAP_FLAG);
    hear(MAP_FLAG, "This is it", "redFlag");
    assert(favorsDone(&g.p, HOLLIS_TOO) == 2 && g.p.gold == 48);
    trailTo(1.5f, -5); // Round Vico
    trailTo(12, -4);
    trailTo(14, 0);
    face(18.2f, 1.4f, HOLLIS);
    hear(HOLLIS, "sky glass", NULL);
    assert(g.p.company == (7u | 3u * DID_FAVOR | 2u * (DID_FAVOR << 2) | 3u * (DID_FAVOR << 4)) && partnerOf(&g.p) < 0);
}

static const Save settled = {.z = -27, .hp = 100, .area = FIELD, .gold = 100, .xp = 900, .flags = PRINTS | BOSS | HATCH | PAID | DEED, .puzzle = 3, .tracked = Q_BELL, .herbs = 3, .cottage = 127};
enum { ALL_FAVORS = 7 | 63 * DID_FAVOR };
static void refuse(unsigned bits, unsigned cottage) {
    Save p = settled;
    p.company = bits;
    p.cottage = cottage;
    if (validCompany(&p))
        fprintf(stderr, "%x should not be possible\n", bits);
    assert(!validCompany(&p) && !valid(&p));
}
static void saved(void) {
    Save back;
    assert(valid(&g.p) && writeSave(0, &g.p) && load(0, &back) > 0 && back.company == g.p.company);
}
static void moveIn(int who, bool wed) {
    static const float beside[NEWCOMERS][2] = {{7, 10.9f}, {18.2f, 1.4f}, {-13.6f, 11.2f}};
    static const char *const answer[NEWCOMERS] = {"pie", "Yes", "PARP"};
    Save p = settled;
    p.company = ALL_FAVORS;
    resume(&g, p);
    assert(valid(&g.p) && !companyOpen(&g.p, GREEN_ARCH));
    face(beside[who][0], beside[who][1], JUNIPER + who);
    press(A);
    assert(g.page == BIG_QUESTION);
    press(B); // Not yet
    assert(g.page == PLAY && partnerOf(&g.p) < 0);
    press(A);
    press(UP);
    press(A); // Lovely weather
    assert(g.page == PLAY && partnerOf(&g.p) < 0);
    press(A);
    if (!wed)
        press(DOWN);
    press(A);
    assert(g.page == TALK && strstr(g.msg, answer[who]) && strlen(g.msg) <= 157);
    assert(partnerOf(&g.p) == who && !!(g.p.company & MARRIED) == wed);
    bye();
    saved();
    hear(JUNIPER + who, "Dilly", NULL);
    int other = JUNIPER + (who + 1) % NEWCOMERS;
    face(beside[other - JUNIPER][0], beside[other - JUNIPER][1], other);
    press(A);
    assert(g.page == TALK && partnerOf(&g.p) == who); // They're only coming to the party
    bye();
    // The arch wants three flowers, and it isn't in a hurry
    int herbs = g.p.herbs;
    g.p.herbs = 0;
    trailTo(0, 10);
    face(ARCH_X, 9.9f, GREEN_ARCH);
    hear(GREEN_ARCH, "needs three starblooms", NULL);
    g.p.herbs = herbs;
    hear(GREEN_ARCH, "Dilly", NULL);
    assert(!g.p.herbs && (g.p.company & FLOWERS_UP));
    hear(GREEN_ARCH, "Dilly", NULL);
    saved();
    // Two people indoors
    p = g.p;
    p.area = SWEET_SHOP;
    p.homes |= 1u << SWEET_HOUSE;
    p.x = 0;
    p.z = -1;
    resume(&g, p);
    face(0, -.3f, DILLY);
    hear(DILLY, "Five layers", NULL);
    press(A);
    assert(g.page == SWEET_COUNTER); // Back to business
    press(B);
    p = g.p;
    p.area = FIELD;
    p.x = ARCH_X;
    p.z = 8;
    resume(&g, p);
    face(ARCH_X, 9.9f, GREEN_ARCH);
    hear(GREEN_ARCH, "TOR", NULL);
    p = g.p;
    p.area = TOR_ROOM;
    p.homes |= 1u << TOR_HOUSE;
    p.x = .4f;
    p.z = -1;
    resume(&g, p);
    face(.4f, .3f, TOR_SITE);
    hear(TOR_SITE, "OUTSIDE", NULL);
    p = g.p;
    p.area = FIELD;
    p.x = ARCH_X;
    p.z = 8;
    resume(&g, p);
    assert((g.p.company & ALL_READY) == ALL_READY);
    // Six pages under the arch, and B turns them too
    face(ARCH_X, 9.9f, GREEN_ARCH);
    press(A);
    static const char *const say[2][6] = {{"Everybody", "wheels", "promise", "two door keys", "Best friends!", "cake"}, {"Everybody", "wheels", "promise", "rings", "Married!", "cake"}};
    for (int i = 0; i < 6; i++) {
        if (g.page != TALK || !strstr(g.msg, say[wed][i]))
            fprintf(stderr, "Page %d: %s\n", i, g.msg);
        assert(g.page == TALK && strstr(g.msg, say[wed][i]) && strlen(g.msg) <= 157 && !livesWithYou(&g.p));
        pauseSteps(20);
        press(i % 2 ? B : A);
    }
    assert(g.page == PLAY && livesWithYou(&g.p) && !g.company.scene && sideDone(&g.p, SIDE_NEWCOMERS));
    saved();
    hear(GREEN_ARCH, "beetle", NULL);
    assert(!companyOpen(&g.p, JUNIPER + who) && companyOpen(&g.p, other));
    // The next morning. Ripe things come in, and the bed is planted again.
    g.p.crop = 3601;
    int stored = g.p.storedHerbs, supper = g.p.supper, tea = g.p.tea, gold = g.p.gold;
    companyMorning(&g.p);
    assert(g.p.storedHerbs == stored + 3 && g.p.crop == 1);
    companyMorning(&g.p);
    assert(g.p.storedHerbs == stored + 3 && g.p.crop == 1); // Not ripe
    p = g.p;
    p.clock = 4 * 60 * MINUTE_TICKS; // Ten in the morning
    p.x = 3;
    p.z = -18;
    resume(&g, p);
    assert(companyOpen(&g.p, GARDEN_MATE) && !companyOpen(&g.p, INDOOR_MATE));
    face(3, -16, GARDEN_MATE);
    assert(!strcmp(liveSite(&g, GARDEN_MATE).name, newNames[who]));
    hear(GARDEN_MATE, "garden", NULL);
    assert(g.p.supper == supper + (who == 0) && g.p.tea == tea + (who == 1) && g.p.gold == gold + 3 * (who == 2));
    for (int i = 0; i < 8; i++) {
        press(A);
        assert(g.page == TALK && strlen(g.msg) <= 157);
        bye();
    }
    assert(g.p.supper == supper + (who == 0) && g.p.tea == tea + (who == 1) && g.p.gold == gold + 3 * (who == 2)); // Once a day
    saved();
    // And in by the bed after six
    p = g.p;
    p.clock = 13 * 60 * MINUTE_TICKS;
    p.area = HOME;
    p.x = 0;
    p.z = -2;
    resume(&g, p);
    assert(!companyOpen(&g.p, GARDEN_MATE) && companyOpen(&g.p, INDOOR_MATE));
    face(-1, -.7f, INDOOR_MATE);
    press(A);
    assert(g.page == TALK && strlen(g.msg) <= 157);
    bye();
    assert(companyBlocks(&g.p, HOME, sites[INDOOR_MATE].x, sites[INDOOR_MATE].z, .3f));
    // A full pantry is left alone
    g.p.storedHerbs = 99;
    g.p.crop = 3601;
    companyMorning(&g.p);
    assert(g.p.storedHerbs == 99 && g.p.crop == 3601 && valid(&g.p));
}
static void keepTheGift(void) {
    for (int who = 0; who < NEWCOMERS; ++who) {
        for (int room = 0; room <= 2; ++room) {
            Save p = sharedHousehold(who);
            p.clock = 4 * 60 * MINUTE_TICKS;
            p.gold = MAX_COINS - room;
            p.supper = p.tea = 99;
            assert(valid(&p) && companyOpen(&p, GARDEN_MATE));
            resume(&g, p);
            Save before = g.p;
            const char *line = companyVisit(&g, GARDEN_MATE);
            assert(line && strstr(line, "today") && strlen(line) <= 157);
            assert(!memcmp(&before, &g.p, sizeof before));
            assert(companyVisit(&g, GARDEN_MATE) != line && !memcmp(&before, &g.p, sizeof before));
            Save back;
            assert(writeSave(2, &g.p) && load(2, &back) == SLOT_READY);
            back.clock = 13 * 60 * MINUTE_TICKS;
            back.area = HOME;
            back.x = 0;
            back.z = -2;
            back.gold = MAX_COINS - 3;
            if (who == JUNIPER_TOO)
                back.supper--;
            if (who == HOLLIS_TOO)
                back.tea--;
            assert(valid(&back) && companyOpen(&back, INDOOR_MATE));
            resume(&g, back);
            line = companyVisit(&g, INDOOR_MATE);
            assert(line && strstr(line, "garden") && strlen(line) <= 157 && g.save && (g.p.company & GIFT_TODAY));
            assert(g.p.supper == 99 && g.p.tea == 99 && g.p.gold == back.gold + 3 * (who == PERRIN_TOO));
            assert(valid(&g.p) && writeSave(2, &g.p) && load(2, &back) == SLOT_READY);
            resume(&g, back);
            before = g.p;
            assert(companyVisit(&g, INDOOR_MATE) != line && !memcmp(&before, &g.p, sizeof before));
        }
    }
    puts("PASS three daily gifts held until the whole gift fits, then one delivery through reload");
}

void housemateChecks(void) {
    keepTheGift();
    // Nobody left to introduce. The invitation still owes a favor or a party.
    Save new = settled;
    new.company = 7;
    for (int i = 0; i < NEWCOMERS; ++i) {
        for (int n = 0; n < FAVORS; ++n) {
            assert(sideOpen(&new, SIDE_NEWCOMERS) && sideSite(&new, SIDE_NEWCOMERS) == JUNIPER + i);
            assert(*noticeAction(&new, SIDE_NEWCOMERS));
            new.company += DID_FAVOR << (2 * i);
        }
    }
    assert(sideDone(&new, SIDE_NEWCOMERS));
    new.company |= PARTNER;
    assert(sideOpen(&new, SIDE_NEWCOMERS) && sideSite(&new, SIDE_NEWCOMERS) == DILLY);
    new.company |= CAKE_MADE;
    assert(sideSite(&new, SIDE_NEWCOMERS) == TOR_SITE);
    new.company |= TOR_COMING;
    assert(sideSite(&new, SIDE_NEWCOMERS) == GREEN_ARCH);
    refuse(COMPANY_BITS + 1, 127);
    refuse(DID_FAVOR, 127); // Before you've met
    refuse(ALL_FAVORS | 3 * PARTNER, 127 & ~(1u << WORK_LOFT)); // Nowhere to sleep
    refuse(7 | PARTNER, 127);
    refuse(ALL_FAVORS | MARRIED, 127); // To whom?
    refuse(ALL_FAVORS | CAKE_MADE, 127);
    refuse(ALL_FAVORS | PARTNER | MOVED_IN, 127); // No party
    refuse(ALL_FAVORS | PARTNER | GIFT_TODAY, 127);
    // The last favor, and a hint about lofts
    Save p = settled;
    p.cottage = 0;
    p.company = 7 | 2u * (DID_FAVOR << 2);
    p.glass = 1;
    p.x = 16;
    p.z = 1.4f;
    resume(&g, p);
    face(18.2f, 1.4f, HOLLIS);
    hear(HOLLIS, "FACE", NULL);
    assert(!g.p.glass && favorsDone(&g.p, HOLLIS_TOO) == FAVORS);
    hear(HOLLIS, "loft", NULL);
    for (int i = 0; i < 4; i++) {
        press(A);
        assert(g.page == TALK && strlen(g.msg) <= 157);
        bye();
    }
    p = settled;
    p.flags &= ~PAID;
    assert(sideOpen(&settled, SIDE_NEWCOMERS) && !sideDone(&settled, SIDE_NEWCOMERS) && sideArea(&settled, SIDE_NEWCOMERS) == FIELD);
    for (int who = 0; who < NEWCOMERS; who++)
        for (int wed = 0; wed < 2; wed++)
            moveIn(who, wed);
    puts("PASS three newcomers, nine favors, one question asked two ways and six moving-in days");
}
