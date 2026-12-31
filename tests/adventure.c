#include "beats.h"
#include "pilot.h"
#include "charge.h"
#include "itinerary.h"
#include "platform.h"
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>
void fight(int a) {
    bool jumped = false;
    for (int i = 0; i < 650 && g.enemy[a].hp > 0; i++) {
        const Enemy *e = &g.enemy[a];
        bool wave = a == BRASS_KEEPER && e->pulse && !jumped;
        if (wave && e->wind == 41)
            mark("windup");
        if (wave && e->wind == 9)
            press(Y);
        if (wave && e->wave == 16) {
            mark("vaulting");
            jumped = true;
        }
        cmd((Cmd){.held = wave || (a && e->hp < 70 && !jumped) ? 0 : R});
        if (i == 10)
            mark(a ? "guardian" : "hound");
    }
    assert(g.enemy[a].hp <= 0 && g.p.hp > 0 && (!a || jumped));
}
static void start(void) {
    init(&g);
    cmd((Cmd){0});
    cmd((Cmd){0});
    mark("title");
    press(A);
    assert(g.page == CREATE);
    mark("cloak");
    press(RIGHT);
    press(DOWN);
    press(DOWN);
    for (int i = 0; i < 4; ++i)
        press(RIGHT);
    press(DOWN);
    press(RIGHT);
    press(Y);
    mark("mantle");
    press(A);
    assert(g.page == PLAY && g.p.coat == 1);
    mark("arrival");
    press(SELECT);
    press(A);
    assert(g.page == MAP);
    press(B);
    press(B);
    go(0, -9);
    mark("lane");
    go(0, -2);
    use(KEEPER);
    assert(g.p.flags & HEARD);
    go(6, 0);
    use(SMITH);
    assert(g.p.weapon == SWORD);
    press(RIGHT);
    assert(g.p.weapon == BOW);
    press(LEFT);
    assert(g.p.weapon == SWORD);
    press(SELECT);
    press(RIGHT);
    mark("equipment");
    press(RIGHT);
    mark("ranks");
    press(RIGHT);
    assert(g.bookTab == OUTFITS);
    mark("livery");
    press(RIGHT);
    assert(g.bookTab == FRIENDS);
    press(RIGHT);
    press(A);
    mark("atlas");
    press(SELECT);
    go(0, 4);
    mark("square");
    go(0, 20);
    mark("river");
    go(0, 27);
    mark("bridge");
    go(0, 33);
    use(TRACK);
    go(2, 40);
    fight(0);
    assert(g.p.gold == 8);
    press(START);
    for (int i = 0; i < 3; i++) // Save now
        press(DOWN);
    press(A);
    assert(g.page == PAUSE);
    press(UP);
    press(A);
    assert(g.page == TITLE);
}
void bellNest(void) {
    go(4, 47);
    go(7, 56);
    mark("tower");
    go(8, 63);
    mark("gate");
    use(TOWER);
    throughTheWell(false);
    mark("vault");
    assert(g.p.area == VAULT);
    go(4, -4.3);
    use(SUN);
    assert(!g.p.puzzle);
    go(-4, -4.3);
    use(MOON);
    go(0, -1.38);
    use(STAR);
    mark("clock");
    go(4, -4.3);
    use(SUN);
    assert(g.p.puzzle == 3);
    go(2.15, -4.34);
    go(2, 1);
    fight(1);
    go(0, 8.65);
    use(NEST);
    assert(g.page == CHOICE);
    for (int i = 0; i < 98; i++) {
        cmd((Cmd){0});
        if (i == 18)
            mark("shell");
        if (i == 72)
            mark("wings");
    }
    mark("nest");
    press(A);
    mark("cinder");
    assert(g.p.flags & COMPANION);
    go(-2, 2);
    go(-2, -3);
    go(0, -12);
    use(EXIT);
}
static void finish(void) {
    init(&g);
    press(A);
    assert(g.page == PLAY && g.p.flags & WOOD);
    assert(g.p.coat == 1 && g.p.hair == 4 && g.p.skin == 1 && g.p.style == 0);
    markProtection("brassHit", VAULT, true);
    bellNest();
    mark("hill");
    markProtection("downTheHill", FIELD, false);
    press(SELECT);
    press(LEFT);
    assert(g.bookTab == FRIENDS && g.row == BELLWING);
    mark("cinderbook");
    press(Y);
    press(RIGHT);
    press(RIGHT);
    press(A);
    press(DOWN);
    press(A);
    mark("nickname");
    press(B);
    assert(!g.p.drakeName);
    press(A);
    assert(!following(&g.p, BELLWING));
    press(A);
    assert(following(&g.p, BELLWING));
    press(SELECT);
    go(7, 56);
    go(4, 47);
    go(2, 40);
    go(0, 33);
    go(0, 28);
    mark("trail");
    go(0, -2);
    use(KEEPER);
    assert(g.p.flags & PAID);
    int coins = g.p.gold;
    use(KEEPER);
    assert(coins == g.p.gold);
    go(4, -4);
    go(4, -17);
    go(10, -17);
    use(COTTAGE);
    mark("home");
    assert(g.p.area == HOME);
    markProtection("indoorsAgain", HOME, false);
    go(1.53, 1.68);
    use(STORE);
    assert(g.page == PANTRY);
    press(A);
    mark("pantry");
    press(B);
    assert(g.p.stored == 1);
    go(-1.49, 1.68);
    use(BED);
    assert(g.p.clock < 6);
    go(0, 2.65f);
    use(LOOM);
    assert(g.page == WEAVING);
    press(RIGHT);
    mark("weave");
    press(DOWN);
    press(RIGHT);
    mark("banner");
    press(DOWN);
    press(RIGHT);
    mark("lights");
    press(Y);
    assert(g.page == DRESSING);
    press(LEFT);
    press(DOWN);
    press(LEFT);
    mark("wardrobe");
    press(B);
    assert(g.page == WEAVING && g.p.coat == 1 && g.p.style == 0);
    press(A);
    assert(g.p.flags & DECOR);
    go(0, -1.37f);
    mark("festival");
    go(0, 2.35f);
    use(LOOM);
    press(LEFT);
    press(DOWN);
    press(LEFT);
    press(DOWN);
    press(LEFT);
    press(A);
    go(0, -4);
    use(LEAVE);
    assert(g.p.flags & DEED);
    assert(writeSave(g.slot, &g.p));
}
static void more(void) {
    // Walk Len's route without a weapon, then return to the village bell.
    resume(&g, (Save){.hp = 80, .x = 4, .z = -18});
    use(HERB1);
    go(0, -6);
    go(-6, -4);
    use(HERB2);
    go(0, -4);
    go(0, 19);
    go(-2.2, 19);
    use(SHEPHERD);
    assert(g.p.flags & FAVOR);
    go(-10, 21);
    use(BURROW);
    assert(g.p.flags & REED);
    go(-14, 17);
    use(HERB3);
    assert(g.p.herbs == 2);
    go(-19.8, 19);
    use(LANTERN);
    use(LANTERN);
    assert(g.p.gold == 28 && g.p.flags & BEACON);
    go(-14, 17);
    go(-10, 21);
    go(0, 20);
    go(0, 0);
    for (int j = 0; j < 60; j++)
        cmd((Cmd){0});
    assert(g.p.hp > 80);
    // Visit the vault before Orrin and choose the second ending.
    resume(&g,
           (Save){.hp = 100, .area = VAULT, .x = 0, .z = 8.68, .puzzle = 3, .flags = BOSS | OPEN});
    use(NEST);
    press(A); // skip the hatching animation
    press(DOWN);
    press(A);
    assert((g.p.flags & HATCH) && !(g.p.flags & COMPANION));
    use(NEST);
    assert(watchesTown(&g.p) && strstr(g.msg, "Brindlewick"));
    press(A);
    assert(g.page == TALK && g.dialog == NEST);
    int bells = 0;
    for (int i = 0; i < 160; i++) {
        cmd((Cmd){0});
        if (g.sound == BELL)
            ++bells;
        assert(g.sound < TONE_LOW || g.sound > TONE_TOP);
    }
    assert(bells == 1);
    press(B);
    go(-2, 2);
    go(-2, -3);
    go(0, -12);
    use(EXIT);
    assert(goal(&g)->site == KEEPER);
    // Blocked sightlines and a timed jump protect from the keeper.
    resume(&g, (Save){.hp = 100, .area = VAULT, .x = 0, .z = 3, .puzzle = 3});
    g.invul = 0;
    g.enemy[1].hp = 70;
    cmd((Cmd){0});
    assert(g.enemy[1].pulse && g.enemy[1].wind);
    while (g.enemy[1].wind > 18)
        cmd((Cmd){0});
    press(Y);
    for (int j = 0; j < 46; j++)
        cmd((Cmd){0});
    assert(g.enemy[BRASS_KEEPER].hitWave && !g.enemy[BRASS_KEEPER].wave && g.p.hp == 100);
    assert(!clear(VAULT, 6, 3, 6, 7));
    resume(
        &g,
        (Save){.hp = 100, .area = HOME, .flags = DEED | PAID | HATCH | BOSS, .puzzle = 3, .z = 4});
    use(LOOM);
    press(RIGHT);
    press(A);
    assert(g.p.flags & DECOR);
    use(LOOM);
    press(LEFT);
    press(A);
    assert(!(g.p.flags & DECOR));
    use(LOOM);
    press(LEFT);
    press(DOWN);
    press(LEFT);
    press(DOWN);
    press(LEFT);
    press(Y);
    press(RIGHT);
    press(A);
    assert(g.page == WEAVING && g.p.coat == 1);
    press(A);
    Save restored;
    assert(load(g.slot, &restored) == SLOT_READY && restored.coat == 1 && restored.fabric == 3 &&
           restored.shelf == 3 && restored.emblem == 3);
    use(LOOM);
    press(RIGHT);
    press(B);
    assert(g.p.fabric == 3 && g.page == PLAY);

    for (int i = 0; i < ngoods; i++) {
        int id = goods[i].id;
        assert(changeStock(&g.p, id, 97));
        assert(transferStock(&g.p, id, false, true) == 97);
        assert(!stock(&g.p, id) && inPantry(&g.p, id) == 97);
        assert(changeStock(&g.p, id, 5));
        assert(transferStock(&g.p, id, false, true) == 2 && stock(&g.p, id) == 3);
        assert(!transferStock(&g.p, id, false, false));
        assert(transferStock(&g.p, id, true, true) == 96);
        assert(stock(&g.p, id) == 99 && inPantry(&g.p, id) == 3);
        assert(!transferStock(&g.p, id, true, false));
    }
    assert(!transferStock(&g.p, 53, false, true));
    // Nobody has fished in the March yet. Its larder has its own test.
    g.p.hushfins = g.p.eels = g.p.soup = 0;
    assert(!valid(&g.p));
    g.p.storedHush = g.p.storedEels = g.p.storedSoup = 0;
    assert(writeSave(g.slot, &g.p) && load(g.slot, &restored) == SLOT_READY);
    for (int i = 0; i < VALLEY_GOODS; i++)
        assert(stock(&restored, goods[i].id) == 99 && inPantry(&restored, goods[i].id) == 3);
}
void journalChecks(void);
void twoRivers(void);
void reachChecks(void);
void ledgerGrid(void);
void outlying0(void);
void outlying1(void);
void outlying2(void);
void outlying3(void);
void outlying4(void);
void outlying5(void);
void outlying6(void);
void outlying7(void);
void detourChecks(void);
static void letterChecks(void) {
    postChecks(false);
}
static void surveyChecks(void) {
    mapSurvey(false);
}
static void basicsChecks(void);
// Every check goes in here, so nothing can be left out of a release run again.
// Each one starts from its own save, so they can also run side by side.
static void (*const checks[])(void) = {
    journalChecks,
    consistencyChecks,
    natureChecks,
    outfitChecks,
    markChecks,
    reachChecks,
    combatChecks,
    fencingChecks,
    feelChecks,
    stringChecks,
    lessonChecks,
    flightChecks,
    forestChecks,
    glideChecks,
    recitalChecks,
    marketChecks,
    fishingChecks,
    amberChecks,
    companyChecks,
    leafChecks,
    listenerChecks,
    knockChecks,
    owlholdChecks,
    marchChecks,
    roadsideChecks,
    choirChecks,
    cryptChecks,
    briarChecks,
    thornwildChecks,
    jobChecks,
    hushChecks,
    friendsChecks,
    outlying0,
    outlying1,
    outlying2,
    outlying3,
    outlying4,
    outlying5,
    outlying6,
    outlying7,
    lodgeChecks,
    emberChecks,
    deepChecks,
    coastChecks,
    cityChecks,
    tableChecks,
    dawnChecks,
    windChecks,
    referralChecks,
    letterChecks,
    refusalChecks,
    barleyChecks,
    walkingChecks,
    surveyChecks,
    regionalChecks,
    millChecks,
    fleetChecks,
    itineraryChecks,
    visitorChecks,
    larkChecks,
    processionChecks,
    pastureChecks,
    socialChecks,
    cableChecks,
    ternChecks,
    roomChecks,
    potteryChecks,
    hedgeChecks,
    keepsakeChecks,
    basicsChecks,
    worldMapChecks,
    boardChecks,
    lateWorkChecks,
    fineryChecks,
    spotChecks,
    homesChecks,
    callersChecks,
    visitsChecks,
    neighborsChecks,
    gullyChecks,
    troveChecks,
    hillsideChecks,
    housemateChecks,
    tradesChecks,
    waybellChecks,
    asideChecks,
    skiesChecks,
    petsChecks,
    moneyChecks,
    cookingChecks,
    tackleChecks,
    showChecks,
    islesChecks,
    newsChecks,
    everybodyChecks,
    bustleChecks,
    firesideChecks,
    whatNextChecks,
    hollowChecks,
    drawerChecks,
    yearChecks,
    bandChecks,
    parlorChecks,
    togetherChecks,
    homecomingChecks,
    snowfairChecks,
    teapotChecks,
    seaChecks,
    playChecks,
    topsyChecks,
    umChecks, skyfulChecks, heardChecks, hillChecks, oldRoadChecks, warmChecks, kindChecks, wingsChecks, peakChecks, crossChecks, roostChecks, mailChecks,
    mannersChecks,
    caseChecks,
    minuteChecks,
    yardChecks,
    pocketsChecks,
    thirdChecks,
    curtainChecks,
    millraceChecks,
    hammerChecks,
    thursdayChecks,
    shipChecks,
    rainChecks,
    gardenChecks,
    quayChecks,
    farstepChecks,
    sleeveChecks,
    pearChecks,
    ashChecks,
    greyChecks,
    abbeyChecks,
    furnaceChecks,
    audienceChecks,
    palaceChecks,
    gloveChecks,
    whiteChecks,
    practiceChecks,
    wheelChecks,
    settingChecks,
    watchChecks,
    driverChecks,
    parcelChecks,
    buttonChecks,
    slateChecks,
    lampChecks,
    postRoadChecks,
    ruinChecks,
    milestoneChecks,
    voiceChecks,
    oneLampChecks,
    rivalChecks,
    detourChecks,
};
enum { PARTS = 8 };
static void runCheck(int n) {
    assert(n >= 0 && n < (int)COUNT(checks));
    checks[n]();
    printf("PASS check %d of %d\n", n + 1, (int)COUNT(checks));
}
static void runPart(int part) {
    for (int i = part; i < COUNT(checks); i += PARTS)
        checks[i]();
    printf("PASS part %d of %d\n", part + 1, PARTS);
}
// Fists, fishing, broken saves and a long wander: everything without a file of its own.
static void basicsChecks(void) {
    double acc = 0;
    assert(ticks(&acc, 1) == 6);
    acc = 0;
    assert(ticks(&acc, 1. / 30) == 2);
    assert(!shapeStick(.1, .1, .18f).x && fabsf(shapeStick(.92, .92, .18f).x - .707f) < .01);
    assert(solid(0, 10, -12, .3) && !solid(0, 0, 28, .3) && solid(0, -5, 28, .3));
    assert(!clear(FIELD, 10, -18, 10, -7));
    for (int i = 0; i < SITES; i++) {
        Site s = sites[i];
        bool accessible = false;
        for (int j = 0; j < 32; j++) {
            float x = s.x + 2.25f * sinf(j * PI / 16), z = s.z + 2.25f * cosf(j * PI / 16);
            bool afloat = i >= SWAN_FEATHER && i < SUNK_ROOF + SUNK_ROOFS && boatClear(x, z);
            if ((afloat || !solid(s.area, x, z, .32f)) && visibleSite(NULL, x, z, i))
                accessible = true;
        }
        if (!s.name || !accessible) {
            fprintf(stderr, "Invalid site %d (%s)\n", i, s.name?s.name:"missing");
            abort();
        }
    }
    for (int i = 0; arc[i].flag; i++)
        assert((arc[i].site == -2 || arc[i].site >= 0) && arc[i].site < SITES && arc[i].goal);
    init(&g);
    assert(load(2, &g.p) == 0);
    Save s = g.p;
    s.x = NAN;
    assert(!valid(&s));
    s = g.p;
    s.weapon = 45;
    assert(!valid(&s));
    s = g.p;
    s.fish = -1;
    assert(!valid(&s));
    s = g.p;
    assert(writeSave(2, &s));
    s.gold = 2;
    assert(writeSave(2, &s));
    FILE *f = fopen("dawn-2-0.save", "wb");
    assert(f);
    fputs("DA", f);
    fclose(f);
    assert(load(2, &s) == 2 && s.gold == 0);
    assert(writeSave(2, &s) && !access("dawn-2-0.save.bad0", F_OK));
    f = fopen("dawn-2-0.save.pending", "wb");
    assert(f);
    fclose(f);
    assert(load(2, &s) == 1);
    f = fopen("dawn-1-1.save", "wb");
    assert(f);
    fputs("broken", f);
    fclose(f);
    assert(load(1, &s) < 0 && !writeSave(1, &s));
    assert(options(&g.opt, true));
    g.opt.speed = 0;
    assert(options(&g.opt, false) && g.opt.speed == 4);
    resume(&g, (Save){.hp = 100, .flags = ARMED, .weapon = SWORD, .x = 4, .z = 44});
    for (int j = 0; j < 160; j++)
        cmd((Cmd){.held = X});
    assert(g.p.flags & WOOD);
    resume(&g, (Save){.hp = 1, .x = 4, .z = 44});
    for (int j = 0; j < 420; j++)
        cmd((Cmd){0});
    assert(g.p.hp == 100 && g.p.z < 0);
    resume(&g, (Save){.hp = 100, .x = -6, .z = 23.6});
    landFish();
    use(FISH);
    assert(g.p.fish == 1);
    go(0, 20);
    go(0, -8);
    go(4, -8);
    use(TRADER);
    assert(g.page == SHOP && g.shop == SELL);
    press(A);
    press(A);
    press(B);
    assert(!g.p.fish && g.p.gold == 4);
    resume(&g, (Save){.hp = 100, .x = -15, .z = 46.6});
    use(CHEST);
    assert(g.p.flags & FOUND && nearest(&g) != CHEST);
    more();
    movementChecks(); // Uses the saves made just above.
    resume(&g, (Save){.hp = 100, .x = -12, .z = .5, .herbs = 2});
    use(DOOR);
    go(0, 1.7);
    use(HEARTH);
    assert(g.page == SHOP && g.shop == KITCHEN);
    press(A);
    press(B);
    assert(!g.p.herbs && g.p.tea == 1);
    for (int j = 0; j < 110000; j++) {
        cmd((Cmd){.turn = .7, .z = .9, .hit = j % 254 ? 0 : Y});
        assert(valid(&g.p));
    }
}
static void unit(void) {
    for (int i = 0; i < COUNT(checks); i++)
        checks[i]();
}
static void migrate(void) {
    Save old, updated;
    Settings opt = {0};
    assert(load(0, &old) == SLOT_READY);
    assert(old.gold == 61 && old.xp == 180 && old.flags == 0x12ff && old.stored == 1);
    assert(!old.blades && !old.exploration && old.crafting == (old.woven ? 5 : 0));
    assert(options(&opt, false) && opt.volume == 7 && opt.res == 1 && !opt.deadzone);
    opt.deadzone = 3;
    assert(options(&opt, true));
    opt.deadzone = 0;
    assert(options(&opt, false) && opt.deadzone == 3);
    old.blades = 22;
    old.exploration = 10;
    old.crafting = 6;
    assert(writeSave(0, &old) && load(0, &updated) == SLOT_READY);
    assert(updated.blades == 22 && updated.exploration == 10 && updated.crafting == 6);
    assert(updated.flags == old.flags && updated.gold == 61 && updated.xp == 180);
}
static void rejectBank(void) {
    assert(load(0, &g.p) == SLOT_PROTECTED);
    init(&g);
    press(A);
    assert(g.page == TITLE && !writeSave(0, &g.p));
}

// Only the ARM migration harness uses this entry point. Keep the interpreter
// loaded and construct the static world once. Each child starts before
// storage or any read of a traveler.
// The parent never gets a bank lock. A reply means the child has exited.
static int rejectionProbes(void) {
    world();
    int request;
    unsigned count = 0;
    while ((request = getchar()) != EOF) {
        if (request != '?')
            return 2;
        pid_t child = fork();
        if (child < 0)
            return 2;
        if (!child) {
            if (!storage("."))
                _exit(2);
            rejectBank();
            _exit(0);
        }
        int status;
        if (waitpid(child, &status, 0) != child || !WIFEXITED(status) || WEXITSTATUS(status))
            return 1;
        if (printf("protected %u\n", ++count) < 0 || fflush(stdout))
            return 2;
    }
    return ferror(stdin) || !count;
}

int main(int argc, char **argv) {
    if (argc < 3 || chdir(argv[1]))
        return 2;
    if (argc == 3 && !strcmp(argv[2], "reject-series"))
        return rejectionProbes();
    if (!storage("."))
        return 2;
    world();
    if (argc == 4 && !startRecording(argv[3]))
        return 2;
    if (!strncmp(argv[2], "branch-", 7))
        return argc == 3 ? joinedTrips(argv[2] + 7) : 2;
    if (!strcmp(argv[2], "village"))
        runVillage();
    else if (!strncmp(argv[2], "part", 4) && argv[2][4] >= '0' && argv[2][4] < '0' + PARTS)
        runPart(argv[2][4] - '0');
    else if (!strcmp(argv[2], "ledger-grid") && argc == 3)
        ledgerGrid();
    else if (!strcmp(argv[2], "groups")) {
        // Keep fixture numbers stable for focused reruns. Fail early on
        // broken journal directions before the long navigation sweeps.
        printf("%d\n", (int)COUNT(checks));
        for (int i = 0; i < COUNT(checks); ++i)
            if (checks[i] == topsyChecks || checks[i] == whatNextChecks || checks[i] == consistencyChecks ||
                checks[i] == boardChecks || checks[i] == waybellChecks)
                printf("first %d\n", i);
        listTrips();
    } else if (!strncmp(argv[2], "check", 5))
        runCheck(atoi(argv[2] + 5));
    else if (!strcmp(argv[2], "voices"))
        askEverybody(stdout);
    else if (!strcmp(argv[2], "roadside"))
        roadsideSurvey();
    else if (!strcmp(argv[2], "bounties"))
        bountiesWalk();
    else if (!strcmp(argv[2], "feel"))
        feelChecks();
    else if (!strcmp(argv[2], "wolfpack"))
        wolfWalk();
    else if (!strcmp(argv[2], "wardens"))
        wardensWalk();
    else if (!strcmp(argv[2], "hold_opens"))
        holdOpens();
    else if (!strcmp(argv[2], "march_opens"))
        marchOpens();
    else if (!strcmp(argv[2], "road_opens"))
        roadOpens();
    else if (!strcmp(argv[2], "frost_opens"))
        frostOpens();
    else if (!strcmp(argv[2], "wild_opens"))
        wildOpens();
    else if (!strcmp(argv[2], "inn_opens"))
        roadhouseOpens();
    else if (!strcmp(argv[2], "ember_opens"))
        emberOpens();
    else if (!strcmp(argv[2], "deep_opens"))
        deepOpens();
    else if (!strcmp(argv[2], "coast_opens"))
        coastOpens();
    else if (!strcmp(argv[2], "city_opens"))
        cityOpens();
    else if (!strcmp(argv[2], "dawn_opens"))
        dawnOpens();
    else if (!strcmp(argv[2], "table_opens"))
        tableOpens();
    else if (!strcmp(argv[2], "choir_opens"))
        choirOpens();
    else if (!strcmp(argv[2], "thornwild")) {
        owlholdWalk(false);
        marchWalk(true);
        frostWalk();
        briarWalk();
        thornwildWalk();
    }
    else if (!strcmp(argv[2], "warmbrick")) {
        init(&g);
        beginJourney();
        breadWalk(false);
        resumeTrip();
        assert(g.p.tracked == Q_ASHBANK && g.p.xp == 140 && !g.p.gold && !completed(&g.p,Q_EMBER));
        assert(g.p.ashbank == (FOUND_ASHBANK | MET_WINNOW | MET_LINT | SOOT_RING | READ_CROWN |
                               OVEN_COLD | FOUND_CUT | MET_SENNET | FEEDS | WICK_LIT | BASKET_READY |
                               COURAGE_COVER | BREAD_RISEN | BAKER_RING | FIRST_CRUST | STOOD_WATCH));
        greyWalkTest(false);
        resumeTrip();
        assert(g.p.xp == 305 && !g.p.gold && !completed(&g.p,Q_EMBER));
        hearingWalk(false);
        assert(g.p.xp == 440 && !g.p.gold && !completed(&g.p,Q_EMBER));
        worksWalk(OLD_FLOAT);
        assert(g.p.xp == 575 && !g.p.gold && !completed(&g.p,Q_EMBER));
        hearVeska(false);
        assert(g.p.xp == 710 && !g.p.gold && !completed(&g.p,Q_EMBER));
        palaceWalk(false);
        assert(g.p.xp == 890 && !g.p.gold && !completed(&g.p,Q_EMBER));
        practiceWalk(false);
        assert(g.p.xp == 1035 && !g.p.gold && !completed(&g.p,Q_EMBER));
    }
    else if (!strcmp(argv[2], "newcomers"))
        housemateWalk();
    else if (!strcmp(argv[2], "muddyknees"))
        tradesWalk();
    else if (!strcmp(argv[2], "opendoors"))
        homesWalk();
    else if (!strcmp(argv[2], "saltdoors"))
        saltDoorsWalk();
    else if (!strcmp(argv[2], "treedoors"))
        treeDoorsWalk();
    else if (!strcmp(argv[2], "fullhall"))
        fullHallWalk();
    else if (!strcmp(argv[2], "onehotsupper"))
        supperWalk();
    else if (!strcmp(argv[2], "bothjourneys"))
        bothJourneys(true);
    else if (!strcmp(argv[2], "bothreturned"))
        bothJourneys(false);
    else if (!strcmp(argv[2], "signs_name"))
        signsName();
    else if (!strcmp(argv[2], "board_opens"))
        boardOpens();
    else if (!strcmp(argv[2], "leaves"))
        leavesWalk();
    else if (!strcmp(argv[2], "tideletter"))
        tideletterWalk();
    else if (!strcmp(argv[2], "knock"))
        knockWalk(false);
    else if (!strcmp(argv[2], "listener"))
        listenerWalk(false);
    else if (!strcmp(argv[2], "nectar"))
        nectarWalk();
    else if (!strcmp(argv[2], "wild"))
        wildWalk();
    else if (!strcmp(argv[2], "river"))
        riverWalk();
    else if (!strcmp(argv[2], "snow"))
        snowWalk();
    else if (!strcmp(argv[2], "spar"))
        sparWalk();
    else if (!strcmp(argv[2], "inscribe"))
        inscribeWalk();
    else if (!strcmp(argv[2], "foundry"))
        foundryWalk();
    else if (!strcmp(argv[2], "kite"))
        kiteWalk();
    else if (!strcmp(argv[2], "trail"))
        trailWalk();
    else if (!strcmp(argv[2], "quilt"))
        quiltWalk();
    else if (!strcmp(argv[2], "weave"))
        weaveWalk();
    else if (!strcmp(argv[2], "forest"))
        forestWalk();
    else if (!strcmp(argv[2], "glide"))
        glideWalk();
    else if (!strcmp(argv[2], "kestrel"))
        kestrelWalk();
    else if (!strcmp(argv[2], "endurance"))
        enduranceWalk();
    else if (!strcmp(argv[2], "longroad"))
        longWalk();
    else if (!strcmp(argv[2], "ridge"))
        ridgeWalk();
    else if (!strcmp(argv[2], "crossing"))
        crossingWalk();
    else if (!strcmp(argv[2], "livingday"))
        livingDay();
    else if (!strcmp(argv[2], "secondchance"))
        secondChance();
    else if (!strcmp(argv[2], "unmarked"))
        unmarkedWalk();
    else if (!strcmp(argv[2], "mill"))
        millWalk();
    else if (!strcmp(argv[2], "school"))
        schoolWalk();
    else if (!strcmp(argv[2], "postmark"))
        postmarkWalk();
    else if (!strcmp(argv[2], "homestead"))
        homesteadWalk();
    else if (!strcmp(argv[2], "detour"))
        detourWalk();
    else if (!strcmp(argv[2], "line"))
        cableWalk(false);
    else if (!strcmp(argv[2], "social"))
        socialWalk();
    else if (!strcmp(argv[2], "odyssey"))
        odysseyWalk();
    else if (!strcmp(argv[2], "kettle"))
        kettleWalk();
    else if (!strcmp(argv[2], "lamps"))
        lampWalkIvi();
    else if (!strcmp(argv[2], "naturalist"))
        natureWalk();
    else if (!strcmp(argv[2], "visitors"))
        visitorsWalk();
    else if (!strcmp(argv[2], "mapsurvey")) {
        postChecks(true);
        mapSurvey(true);
    } else if (!strcmp(argv[2], "flagarch"))
        otherSide();
    else if (!strcmp(argv[2], "before_flags") || !strcmp(argv[2], "after_flags"))
        flagHistory(!strcmp(argv[2], "after_flags"));
    else if (!strcmp(argv[2], "old_kiln"))
        kilnHistory();
    else if (!strcmp(argv[2], "flags"))
        flagsWalk();
    else if (!strcmp(argv[2], "before_tern") || !strcmp(argv[2],"after_tern"))
        ternHistory(!strcmp(argv[2],"after_tern"));
    else if (!strcmp(argv[2], "before_room") || !strcmp(argv[2], "after_room"))
        roomHistory(!strcmp(argv[2], "after_room"));
    else if (!strcmp(argv[2], "decorator"))
        decoratorWalk();
    else if (!strcmp(argv[2], "old_pass"))
        returnPass();
    else if (!strcmp(argv[2], "old_sail"))
        returnToHall();
    else if (!strcmp(argv[2], "heron_rescue")) {
        backFromVesper();
        amberWalk(true);
        assert(g.p.keeper & SOUND_HORN);
        assert(samePages(finishedStories(&g.p), firstPages(Q_AMBER + 1)));
        assert(g.p.gold == 146 && g.p.xp == 1766);
    } else if (!strcmp(argv[2], "old_heron"))
        backFromVesper();
    else if (!strcmp(argv[2], "old_cart"))
        beforeAstronomy();
    else if (!strcmp(argv[2], "old_tree"))
        beforeBrakes();
    else if (!strcmp(argv[2], "barley"))
        barleyWalk(false);
    else if (!strcmp(argv[2], "pail"))
        wheelWalk(false);
    else if (!strcmp(argv[2], "whistle"))
        whistleWalk();
    else if (!strcmp(argv[2], "portrait"))
        fittingWalk();
    else if (!strcmp(argv[2], "hurdle"))
        patrolWalk(false);
    else if (!strcmp(argv[2], "duckling"))
        settingWalk(false);
    else if (!strcmp(argv[2], "signs"))
        forksWalk();
    else if (!strcmp(argv[2], "notices"))
        noticesWalk();
    else if (!strcmp(argv[2], "basket")) {
        westFirst(false);
        assert((g.p.dispatch & FIRST_BARGE) && (g.p.dispatch & LATE_HOBB));
        basketWalk();
    } else if (!strcmp(argv[2], "old_trader"))
        oldTrader();
    else if (!strcmp(argv[2], "skyhome"))
        skyFromHome(false);
    else if (!strcmp(argv[2], "old_bough"))
        oldBough();
    else if (!strcmp(argv[2], "old_explorer"))
        oldExplorer();
    else if (!strcmp(argv[2], "merchant"))
        merchantWalk();
    else if (!strcmp(argv[2], "barge"))
        westFirst(true);
    else if (!strcmp(argv[2], "amber"))
        amberWalk(false);
    else if (!strcmp(argv[2], "nightprint"))
        nightWalk(false);
    else if (!strcmp(argv[2], "vesper"))
        vesperWalk();
    else if (!strcmp(argv[2], "orbits"))
        orbitsWalk();
    else if (!strcmp(argv[2], "refusal"))
        refusalWalk(false);
    else if (!strcmp(argv[2], "sail"))
        shepherdWalk(false);
    else if (!strcmp(argv[2], "watch"))
        watchWalk();
    else if (!strcmp(argv[2], "saltwake"))
        saltwalk();
    else if (!strcmp(argv[2], "bellcut"))
        bellcutWalk();
    else if (!strcmp(argv[2], "hedges"))
        hedgesWalk();
    else if (!strcmp(argv[2], "pasture"))
        pastureWalk(false);
    else if (!strcmp(argv[2], "wedding"))
        weddingWalk();
    else if (!strcmp(argv[2], "lark"))
        larkWalk();
    else if (!strcmp(argv[2], "ride"))
        rideWalk();
    else if (!strcmp(argv[2], "roads"))
        roadsWalk();
    else if (!strcmp(argv[2], "score"))
        recitalWalk();
    else if (!strcmp(argv[2], "hunt"))
        huntWalk();
    else if (!strcmp(argv[2], "lamp"))
        lampWalk();
    else if (!strcmp(argv[2], "market"))
        marketWalk();
    else if (!strcmp(argv[2], "start"))
        start();
    else if (!strcmp(argv[2], "finish"))
        finish();
    else if (!strcmp(argv[2], "return"))
        returnWalk(false);
    else if (!strcmp(argv[2], "returned"))
        returnWalk(true);
    else if (!strcmp(argv[2], "before_garland") || !strcmp(argv[2], "after_garland"))
        beforeGarland(!strcmp(argv[2], "after_garland"));
    else if (!strcmp(argv[2], "before_wire") || !strcmp(argv[2], "after_wire"))
        beforeWire(!strcmp(argv[2], "after_wire"));
    else if (!strcmp(argv[2], "before_talk") || !strcmp(argv[2], "after_talk"))
        beforeTalk(!strcmp(argv[2], "after_talk"));
    else if (!strcmp(argv[2], "before_cut") || !strcmp(argv[2], "after_cut"))
        beforeCut(!strcmp(argv[2], "after_cut"));
    else if (!strcmp(argv[2], "before_wool") || !strcmp(argv[2], "after_wool"))
        beforeWool(!strcmp(argv[2], "after_wool"));
    else if (!strcmp(argv[2], "before_dye") || !strcmp(argv[2], "after_dye"))
        beforeDye(!strcmp(argv[2], "after_dye"));
    else if (!strcmp(argv[2], "before_glass") || !strcmp(argv[2], "after_glass"))
        beforeGlass(argv[2][0]=='a');
    else if (!strcmp(argv[2], "before_west") || !strcmp(argv[2], "after_west"))
        beforeWest(argv[2][0]=='a');
    else if (!strcmp(argv[2], "before_guide") || !strcmp(argv[2], "after_guide"))
        beforeGuide(argv[2][0]=='a');
    else if (!strcmp(argv[2], "before_sails"))
        beforeSails(false);
    else if (!strcmp(argv[2], "after_sails"))
        beforeSails(true);
    else if (!strcmp(argv[2], "before_mill"))
        fromTowpath(false);
    else if (!strcmp(argv[2], "after_mill"))
        fromTowpath(true);
    else if (!strcmp(argv[2], "before_lamps"))
        fromLastSun(false);
    else if (!strcmp(argv[2], "after_lamps"))
        fromLastSun(true);
    else if (!strcmp(argv[2], "dawn17"))
        fromLongRoad(false);
    else if (!strcmp(argv[2], "dawn18"))
        fromLongRoad(true);
    else if (!strcmp(argv[2], "migrateXP")) {
        Save old, back;
        assert(load(0, &old) == SLOT_READY && old.xp == FIRST_XP && old.gold == 61);
        assert(old.flags == 0x12ff && !old.here && !old.active);
        gainExperience(&old, 12);
        assert(writeSave(0, &old) && load(0, &back) == SLOT_READY);
        assert(back.xp == 10011 && back.flags == old.flags && back.gold == old.gold);
    } else if (!strcmp(argv[2], "migrate"))
        migrate();
    else if (!strcmp(argv[2], "relocate")) {
        assert(load(0, &g.p) == SLOT_MOVED && valid(&g.p));
        assert(dist(g.p.x - 10, g.p.z + 12) < 5 && g.p.gold == 61 && g.p.stored == 1);
    } else if (!strcmp(argv[2], "recoverCrossing")) {
        assert(load(0, &g.p) == SLOT_RECOVERED && valid(&g.p) && !g.p.quay);
        if (g.p.xp == 180)
            assert(g.p.flags == 0x12ff && g.p.gold == 61 && g.p.stored == 1);
        else {
            assert(g.p.xp == 10287 && g.p.gold == 1021 && g.p.sundrift == 0xaeddff);
            assert(samePages(finishedStories(&g.p), firstPages(72)));
        }
        return 0;
    } else if (!strcmp(argv[2], "readBread")) {
        Save s;
        assert(load(0, &s) == SLOT_READY && valid(&s));
        assert(s.palace == 0x1bc02eb && s.parcels == BEE_LABEL && s.picnic == 0x19);
        assert(s.lateCart == 0xa855 && completed(&s, Q_LAST_CART) && !completed(&s, Q_RUFUS));
        assert(lightKnown(&s, TIN_LOAF) && !lightKnown(&s, TIN_PAIR));
        assert(windowSign(s.roadLamps, 0) == TIN_LOAF && lightChapter(&s)->task.site == BELLWATER_LIGHT);
        return 0;
    } else if (!strcmp(argv[2], "fromSurvey")) {
        Save s, back;
        assert(load(0, &s) == SLOT_READY && valid(&s) && completed(&s, Q_TURN));
        bool coach = s.turn & MAIL_COACH;
        assert(s.area == (coach ? FIELD : BELLWATER));
        assert(s.tracked == (coach ? Q_BELL : Q_TURN));
        assert(s.xp == (coach ? 350 : 310) && !s.gold && completed(&s, Q_RUFUS));
        assert(s.turn & (coach ? WITH_CORIN : WITH_OLWEN));
        assert(writeSave(0, &s));
        // Start at the actual saved position. Decline, then return on foot
        // without changing the lead, moving the witness or earning another stamp.
        resume(&g, s);
        step(&g, (Cmd){0});
        assert(nearest(&g) == (coach ? TURN_WAYSIDE : TURN_RIVERSIDE));
        for (int n = 0; n < 2; n++) {
            step(&g, (Cmd){.hit = A});
            assert(g.page == HAUL_PAGE && g.haul.mode == TURN_ENTRY && !g.haul.row);
            step(&g, (Cmd){.hit = n ? A : B});
            assert(g.page == PLAY && g.p.area == (n ? HARES_TURN : s.area));
            assert(g.p.tracked == s.tracked && g.p.xp == s.xp && g.p.gold == s.gold);
        }
        assert(g.save && writeSave(0, &g.p));
        assert(load(0, &back) == SLOT_READY && valid(&back) && completed(&back, Q_TURN));
        assert(back.area == HARES_TURN && back.turn == (s.turn | (coach ? 0 : TURN_EAST)));
        assert(back.roadLamps == s.roadLamps && back.lateCart == s.lateCart);
        assert(back.xp == s.xp && back.gold == s.gold && back.tracked == s.tracked);
        for (int i = 0; i < ngoods; ++i)
            assert(stock(&back, goods[i].id) == stock(&s, goods[i].id));
        return 0;
    } else if (!strcmp(argv[2], "fromPicnic")) {
        Save s, back;
        assert(load(0, &s) == SLOT_READY && valid(&s) && s.area == HARES_TURN);
        assert(!s.postscript && lettersOpen(&s) && !completed(&s, Q_POSTSCRIPT));
        init(&g);
        resume(&g, s);
        bool east = s.turn & MAIL_COACH;
        strollTo(GOOSE_TABLE);
        use(GOOSE_TABLE);
        assert(g.haul.mode == GOOSE_PICKUP);
        if (east)
            press(RIGHT);
        press(A);
        assert(g.page == PLAY && g.p.postscript == (east ? 3u : 1u));
        int gate = east ? TURN_FALLS : TURN_HOME;
        int box = east ? ROADHOUSE_BOX : KETTLE_BOX;
        strollTo(gate);
        use(gate);
        strollTo(box);
        use(box);
        assert(g.haul.mode == GOOSE_SORT);
        if (east)
            press(RIGHT);
        press(A);
        assert(g.haul.mode == GOOSE_REPLY);
        press(B);
        assert(load(0, &back) == SLOT_READY && valid(&back) && back.postscript == (east ? 11u : 5u));
        // The completed survey makes room for a deliberate pickup.
        // An ongoing bell story stays active all the way to the box.
        assert(back.tracked == (east ? Q_BELL : Q_POSTSCRIPT));
        assert(back.gold == s.gold && back.xp == s.xp && back.roadLamps == s.roadLamps);
        assert(back.turn == s.turn && back.lateCart == s.lateCart && completed(&back, Q_TURN));
        resume(&g, back);
        assert(questStep(&g, Q_POSTSCRIPT)->site == (east ? TURN_RIVERSIDE : TURN_WAYSIDE));
        return 0;
    } else if (!strcmp(argv[2], "fromLamps")) {
        Save s;
        assert(load(0, &s) == SLOT_READY && valid(&s) && s.xp == 230 && !s.gold && !s.turn);
        assert(s.tracked == Q_RUFUS && completed(&s, Q_RUFUS) && completed(&s, Q_LAST_CART));
        assert(turnOpen(&s) && !completed(&s, Q_TURN) && turnTask(&s, Q_TURN)->site == TURN_WAYSIDE);
        assert(writeSave(0, &s));
        resume(&g, s);
        // Start one step from the milestone. The full controller journey
        // also walks here from the camp and tries both gates.
        enter(&g, FIELD, WAYSIDE_X - 1.6f, WAYSIDE_Z);
        step(&g, (Cmd){0});
        assert(nearest(&g) == TURN_WAYSIDE);
        step(&g, (Cmd){.hit = A});
        assert(g.page == HAUL_PAGE && g.haul.mode == TURN_ENTRY);
        step(&g, (Cmd){.hit = A});
        assert(g.page == PLAY && g.save && g.p.turn == TURN_HERE && g.p.area == HARES_TURN);
        assert(writeSave(0, &g.p));
        Save back;
        assert(load(0, &back) == SLOT_READY && valid(&back) && back.lateCart == s.lateCart &&
               back.roadLamps == s.roadLamps && back.turn == TURN_HERE && back.tracked == Q_TURN &&
               back.xp == s.xp && !completed(&back, Q_TURN) && turnChapter(&back)->task.site == TURN_TABLE);
        return 0;
    } else if (!strcmp(argv[2], "fromSupper")) {
        Save s;
        assert(load(0, &s) == SLOT_READY && valid(&s) && s.xp == 170 && !s.gold);
        assert(!s.roadLamps && s.tracked == Q_LAST_CART && completed(&s, Q_LAST_CART));
        assert(lightOpen(&s) && !completed(&s, Q_RUFUS) && lightTask(&s, Q_RUFUS)->site == KETTLE_LIGHT);
        assert(writeSave(0, &s));
        resume(&g, s);
        assert(slateVisit(&g, THREE_BOWLS) && g.p.xp == 170);
        // Place the returning traveler within reach, then use the ordinary
        // prompt, selection, sign and save. The complete walk runs separately.
        enter(&g, FIELD, sites[KETTLE_LIGHT].x, sites[KETTLE_LIGHT].z - 1.55f);
        step(&g, (Cmd){0});
        assert(nearest(&g) == KETTLE_LIGHT);
        step(&g, (Cmd){.hit = A});
        assert(g.page == HAUL_PAGE && g.haul.mode == LIGHT_OFFER);
        step(&g, (Cmd){.hit = A});
        step(&g, (Cmd){.hit = A});
        assert(g.haul.mode == LIGHT_BENCH && g.save && g.p.roadLamps == LAMP_AGREED + TIN_CUP * AT_KETTLE);
        assert(writeSave(0, &g.p));
        Save back;
        assert(load(0, &back) == SLOT_READY && valid(&back) && back.lateCart == s.lateCart && back.xp == s.xp &&
               back.roadLamps == g.p.roadLamps && back.tracked == Q_RUFUS && completed(&back, Q_LAST_CART) &&
               !completed(&back, Q_RUFUS) && lightChapter(&back)->task.site == BELLWATER_LIGHT);
        return 0;
    } else if (!strcmp(argv[2], "readFerry") || !strcmp(argv[2], "readLetter") || !strcmp(argv[2], "readCut")) {
        Save p;
        assert(load(0, &p) == SLOT_READY && valid(&p));
        assert(p.xp == 890 && p.palace == 0x1bc02eb && !p.convoy);
        assert(p.parcels == BEE_LABEL && parcelChapter(&p)->task.site == INN_CASE);
        assert(p.picnic == 0x19 && !completed(&p, Q_BUTTON));
        assert(buttonChapter(&p)->task.site == BUTTON_TUB && !orderFor(&p, WAGON_TRADE));
        unsigned trip = !strcmp(argv[2], "readCut") ? AVIS_SIGN | AVIS_HERE | AVIS_STONE | (AVIS_CART * VIA_GUARD)
                      : !strcmp(argv[2], "readLetter") ? AVIS_NOTE : 0;
        assert(p.lateCart == trip && !completed(&p, Q_LAST_CART));
        assert(slateChapter(&p)->task.site == (!trip ? THREE_BOWLS : trip == AVIS_NOTE ? SCARLET_MITT : MIDDLE_MARKER));
        return 0;
    } else if (!strcmp(argv[2], "readCrate")) {
        Save carrier;
        assert(load(0, &carrier) == SLOT_READY && valid(&carrier));
        assert(carrier.xp == 890 && carrier.palace == 0x1bc02eb && !carrier.convoy && !carrier.picnic);
        assert(carrier.parcels == BEE_LABEL && parcelChapter(&carrier)->task.site == INN_CASE);
        assert(!completed(&carrier, Q_ADDRESS) && !orderFor(&carrier, WAGON_TRADE));
        return 0;
    } else if (!strcmp(argv[2], "readBoat")) {
        Save passenger;
        assert(load(0, &passenger) == SLOT_READY && valid(&passenger));
        assert(passenger.xp == 890 && passenger.palace == 0x1bc02eb && !passenger.whiteTrip &&
               passenger.convoy == (PAPER_TRY | CART_SKILL | WORN_TITLE) &&
               !laterBegun(&passenger, Q_DRIVER) && !yardOpen(&passenger));
        assert(riderTaught(&passenger, BLADES) && watchSkill(&passenger, 0) == BLADES &&
               watchSkill(&passenger, 1) < 0 && distinction(&passenger) == BLADES + 1);
        return 0;
    } else if (!strcmp(argv[2], "readGateNote")) {
        Save warning;
        assert(load(0, &warning) == SLOT_READY && warning.drove == DROVE_HEARD);
        assert(warning.xp == 890 && warning.palace == 0x1bc02eb && !warning.whiteTrip &&
               !warning.guideChoice && valid(&warning) && !completed(&warning, Q_TEETH));
        return 0;
    } else if (!strcmp(argv[2], "shareGuide")) {
        Save old, mine, other;
        assert(load(0, &old) == SLOT_READY && !old.guideChoice && old.whiteTrip == 4);
        assert(writeSave(1, &old));
        init(&g);
        resume(&g, old);
        press(START);
        press(SHOT);
        press(SHOT);
        assert(g.page == MY_GUIDE && !g.guideRow);
        press(UP);
        press(A);
        assert(g.page == MY_TRIP && g.p.guideChoice == GUIDE_HAND && !g.card);
        assert(load(0, &mine) == SLOT_READY && mine.guideChoice == GUIDE_HAND);
        assert(load(1, &other) == SLOT_READY && !other.guideChoice);
        assert(mine.whiteTrip == old.whiteTrip && mine.xp == old.xp && mine.palace == old.palace);
        g.slot = 1;
        resume(&g, other);
        assert(g.p.guideChoice == USE_HANDHELD && !steadyTrail(&g));
        press(START);
        press(SHOT);
        press(SHOT);
        press(DOWN);
        press(A);
        assert(g.page == MY_TRIP && load(1, &other) == SLOT_READY && other.guideChoice == GUIDE_EXPLORER);
        assert(load(0, &mine) == SLOT_READY && mine.guideChoice == GUIDE_HAND);
        g.slot = 0;
        resume(&g, mine);
        assert(steadyTrail(&g) && g.p.tracked == Q_WATCHFIRE && goal(&g)->site == LOWER_CREW);
    } else if (!strcmp(argv[2], "recoverPlate") || !strcmp(argv[2], "firstWatch")) {
        bool recover = !strcmp(argv[2], "recoverPlate");
        assert(load(0, &g.p) == (recover ? SLOT_RECOVERED : SLOT_READY) && valid(&g.p));
        assert(g.p.xp == 890 && !g.p.gold && g.p.ashbank == 0x977fff);
        assert(g.p.audience == 0x1169639 && g.p.palace == 0x1bc02eb);
        assert(practiceOpen(&g.p) && completed(&g.p, Q_WINTER) && !completed(&g.p, Q_WATCHFIRE));
        assert(!g.p.watchfire && !g.p.whiteTrip && !g.p.lastTrip);
        assert(!g.p.guideChoice && !g.p.followFriend && !g.p.convoy && !g.p.parcels && !g.p.picnic && !g.p.lateCart && !g.p.roadLamps);
        if (recover)
            return 0;
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        enter(&g, LOWER_GEAR, -4.47f, -3.10f);
        trackQuest(&g, Q_WATCHFIRE);
        assert(goal(&g)->site == LOWER_CREW && !palaceVisit(&g, LOWER_CREW));
        assert(g.palace.mode == WHITE_RULES);
        palaceInput(&g, (Cmd){.hit = A});
        palaceInput(&g, (Cmd){.hit = UP});
        palaceInput(&g, (Cmd){.hit = A});
        assert(g.palace.mode == WHITE_RUN && g.save && g.p.whiteTrip == 4);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(g.page == PLAY && g.p.palace == 0x1bc02eb && !g.p.watchfire && !g.p.lastTrip);
        assert(g.p.whiteTrip == 4 && g.p.tracked == Q_WATCHFIRE && goal(&g)->site == LOWER_CREW);
        assert(!palaceVisit(&g, LOWER_CREW));
        palaceInput(&g, (Cmd){.hit = A});
        assert(g.palace.lesson.sled.moves == 1 && g.palace.lesson.sled.coal == 16);
        assert(g.p.xp == 890 && !g.p.gold);
    } else if (!strcmp(argv[2], "recoverOath") || !strcmp(argv[2], "winterTicket")) {
        bool recover = !strcmp(argv[2],"recoverOath");
        assert(load(0,&g.p)==(recover?SLOT_RECOVERED:SLOT_READY) && valid(&g.p));
        assert(g.p.xp==710 && !g.p.gold && g.p.ashbank==0x977fff);
        assert(g.p.bellows==0x17f7ebf && g.p.debt==0x7e275ff && g.p.furnace==0x15b9f9f);
        assert(g.p.audience==0x1169639 && completed(&g.p,Q_AUDIENCE) && palaceOpen(&g.p));
        assert(!g.p.palace && g.p.tracked==Q_AUDIENCE && !hasLead(&g.p,Q_WINTER));
        if(recover)
            return 0;
        assert(writeSave(0,&g.p) && load(0,&g.p)==SLOT_READY);
        resume(&g,g.p);
        enter(&g,FIRST_FURNACE,-4.45f,-11.81f);
        assert(malkaOath(&g) && g.audience.mode==KEY_KEPT);
        audienceInput(&g,(Cmd){.held=X,.hit=X});
        assert(g.page==PLAY && hasLead(&g.p,Q_WINTER) && g.p.tracked==Q_WINTER);
        assert(goal(&g)->site==WEST_FLUE && !palaceVisit(&g,WEST_FLUE));
        assert(g.save && goal(&g)->site==LOFT_PIPE && !completed(&g.p,Q_WINTER));
        finishSave(&g);
        assert(g.card==CARD_OK && load(0,&g.p)==SLOT_READY);
        assert(g.p.palace==INTO_COURT && g.p.area==WINTER_COURT && g.p.tracked==Q_WINTER);
        assert(g.p.audience==0x1169639 && g.p.xp==710 && !g.p.gold);
    } else if (!strcmp(argv[2], "recoverShift") || !strcmp(argv[2], "wireTicket")) {
        bool recover = !strcmp(argv[2], "recoverShift");
        assert(load(0, &g.p) == (recover ? SLOT_RECOVERED : SLOT_READY) && valid(&g.p));
        assert(g.p.xp == 11422 && g.p.gold == 1018 && g.p.ashbank == 0x7ec0f7);
        assert(g.p.bellows == 0x3bf0f43 && g.p.debt == 0x6fe66fb && g.p.furnace == 0x1db9fef);
        assert(!g.p.audience && audienceOpen(&g.p) && samePages(finishedStories(&g.p), firstPages(80)));
        if (recover)
            return 0;
        assert(!hasLead(&g.p, Q_AUDIENCE) && !laterBegun(&g.p, Q_AUDIENCE));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_AUDIENCE) == Q_AUDIENCE && hasLead(&g.p, Q_AUDIENCE));
        trackQuest(&g, Q_AUDIENCE);
        assert(goal(&g)->site == roadTo(FIELD, EMBERFALL)->site);
        enter(&g, FIRST_FURNACE, 5.78f, 10.12f);
        assert(goal(&g)->site == RELAY_STEPS && !audienceVisit(&g, RELAY_STEPS));
        assert(g.save && goal(&g)->site == RED_WRIT);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == RELAY_ROOM && g.p.tracked == Q_AUDIENCE && g.p.audience == INTO_RELAY);
    } else if (!strcmp(argv[2], "earlyShift")) {
        Save s, back;
        assert(load(0, &s) == SLOT_READY && valid(&s) && s.area == FIELD);
        assert(samePages(finishedStories(&s), firstPages(Q_FURNACE)));
        init(&g);
        resume(&g, s);
        // Follow the third repair on an actual earlier hearing save. Use
        // controls throughout, including cancel, the morning shift and home.
        worksWalk(NEW_JAWS);
        assert(load(0, &back) == SLOT_READY && valid(&back));
        assert(back.xp == s.xp + 135 && back.gold == s.gold && back.area == FIELD);
        assert(chosenRepair(&back) == NEW_JAWS && back.debt == s.debt && back.bellows == s.bellows);
        assert(samePages(finishedStories(&back), firstPages(Q_AUDIENCE)));
        assert(!strcmp(chapter(&back, Q_FURNACE)->task.goal, "The early shift"));
        puts("PASS 1.56 hearing through the morning shift, hot towel, socks and home");
        return 0;
    } else if (!strcmp(argv[2], "recoverHearing") || !strcmp(argv[2], "ironTicket")) {
        bool recover = !strcmp(argv[2], "recoverHearing");
        assert(load(0, &g.p) == (recover ? SLOT_RECOVERED : SLOT_READY) && valid(&g.p));
        assert(g.p.xp == 11287 && g.p.gold == 1018 && g.p.ashbank == 0x7ec0f7);
        assert(g.p.bellows == 0x3bf0f43 && g.p.debt == 0x6fe66fb && !g.p.furnace && furnaceOpen(&g.p));
        assert(samePages(finishedStories(&g.p), firstPages(79)));
        if (recover)
            return 0;
        assert(!hasLead(&g.p, Q_FURNACE) && !laterBegun(&g.p, Q_FURNACE));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_FURNACE) == Q_FURNACE && hasLead(&g.p, Q_FURNACE));
        trackQuest(&g, Q_FURNACE);
        assert(goal(&g)->site == roadTo(FIELD, EMBERFALL)->site);
        enter(&g, KILN_YARD, -7.67f, -.39f);
        assert(goal(&g)->site == IRON_STAIR && !furnaceVisit(&g, IRON_STAIR));
        assert(g.save && goal(&g)->site == MALKA);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == FIRST_FURNACE && g.p.tracked == Q_FURNACE && g.p.furnace == TO_THE_WORKS);
    } else if (!strcmp(argv[2], "recoverRoll") || !strcmp(argv[2], "bellTicket")) {
        bool recover = !strcmp(argv[2], "recoverRoll");
        assert(load(0, &g.p) == (recover ? SLOT_RECOVERED : SLOT_READY) && valid(&g.p));
        assert(g.p.xp == 11152 && g.p.gold == 1018 && g.p.ashbank == 0x7ec0f7);
        assert(g.p.bellows == 0x3bf0f43 && !g.p.debt && debtOpen(&g.p));
        assert(samePages(finishedStories(&g.p), firstPages(78)));
        if (recover)
            return 0;
        assert(!hasLead(&g.p, Q_DEBT) && !laterBegun(&g.p, Q_DEBT));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_DEBT) == Q_DEBT && hasLead(&g.p, Q_DEBT));
        trackQuest(&g, Q_DEBT);
        assert(goal(&g)->site == roadTo(FIELD, EMBERFALL)->site);
        enter(&g, ASHBANK, 5.43f, 0);
        assert(goal(&g)->site == KILN_GATE && !abbeyVisit(&g, KILN_GATE));
        assert(g.page == PLAY && g.save && goal(&g)->site == SIVREN);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == KILN_YARD && g.p.tracked == Q_DEBT && g.p.debt == CASE_BEGUN);
    } else if (!strcmp(argv[2], "recoverPost") || !strcmp(argv[2], "runnerTicket")) {
        bool recover = !strcmp(argv[2], "recoverPost");
        assert(load(0, &g.p) == (recover ? SLOT_RECOVERED : SLOT_READY) && valid(&g.p));
        assert(g.p.xp == 10987 && g.p.gold == 1018 && g.p.pearYard == 0x657f);
        assert(g.p.ashbank == 0x7ec0f7 && !g.p.bellows && greyOpen(&g.p));
        assert(samePages(finishedStories(&g.p), firstPages(77)));
        if (recover)
            return 0;
        assert(!hasLead(&g.p, Q_BELLOWS) && !laterBegun(&g.p, Q_BELLOWS));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_BELLOWS) == Q_BELLOWS && hasLead(&g.p, Q_BELLOWS));
        trackQuest(&g, Q_BELLOWS);
        assert(goal(&g)->site == roadTo(FIELD, EMBERFALL)->site);
        enter(&g, CINDER_CUT, -2.29f, 10.24f);
        assert(goal(&g)->site == HIGH_MILE && !greyVisit(&g, HIGH_MILE));
        assert(g.page == PLAY && g.save && goal(&g)->site == PELLEN);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == GREY_MILE && g.p.tracked == Q_BELLOWS && g.p.bellows == GREY_ARRIVAL);
        assert(g.p.ashbank == 0x7ec0f7 && g.p.xp == 10987 && g.p.gold == 1018);
        assert(samePages(finishedStories(&g.p), firstPages(77)));
    } else if (!strcmp(argv[2], "recoverBread") || !strcmp(argv[2], "bakerTicket")) {
        bool recover = !strcmp(argv[2], "recoverBread");
        assert(load(0, &g.p) == (recover ? SLOT_RECOVERED : SLOT_READY) && valid(&g.p));
        assert(g.p.xp == 10847 && g.p.gold == 1018 && g.p.sleeve == 0x7dffdf);
        assert(g.p.pearYard == 0x657f && !g.p.ashbank && ashOpen(&g.p));
        assert(samePages(finishedStories(&g.p), firstPages(76)));
        if (recover)
            return 0;
        assert(!hasLead(&g.p, Q_ASHBANK) && !laterBegun(&g.p, Q_ASHBANK));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_ASHBANK) == Q_ASHBANK && hasLead(&g.p, Q_ASHBANK));
        trackQuest(&g, Q_ASHBANK);
        assert(goal(&g)->site == roadTo(FIELD,EMBERFALL)->site);
        enter(&g, EMBERFALL, -9.18f, -14.18f);
        assert(goal(&g)->site == WHITE_ARCH && !ashVisit(&g, WHITE_ARCH));
        assert(g.page == PLAY && g.save && goal(&g)->site == WINNOW);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == ASHBANK && g.p.tracked == Q_ASHBANK && g.p.ashbank == FOUND_ASHBANK);
        assert(g.p.pearYard == 0x657f && g.p.xp == 10847 && g.p.gold == 1018);
        assert(samePages(finishedStories(&g.p), firstPages(76)));
    } else if (!strcmp(argv[2], "recoverSupper") || !strcmp(argv[2], "pearTicket")) {
        bool recover = !strcmp(argv[2], "recoverSupper");
        assert(load(0, &g.p) == (recover ? SLOT_RECOVERED : SLOT_READY) && valid(&g.p));
        assert(g.p.xp == 10722 && g.p.gold == 1018 && g.p.farstep == 0x2b5ff);
        assert(g.p.sleeve == 0x7dffdf && !g.p.pearYard && supperOpen(&g.p));
        assert(samePages(finishedStories(&g.p), firstPages(75)));
        if (recover)
            return 0;
        assert(!hasLead(&g.p, Q_SUPPER) && !laterBegun(&g.p, Q_SUPPER));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_SUPPER) == Q_SUPPER && hasLead(&g.p, Q_SUPPER));
        trackQuest(&g, Q_SUPPER);
        assert(goal(&g)->site == DOOR);
        enter(&g, INN, -2.92f, -3.15f);
        assert(goal(&g)->site == PEAR_DOOR && !supperVisit(&g, PEAR_DOOR));
        assert(g.page == SUPPER_PAGE && g.meal.mode == YARD_NOTE && g.save);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == PEAR_YARD && g.p.tracked == Q_SUPPER && g.p.pearYard == PEAR_GATE);
        assert(g.p.sleeve == 0x7dffdf && g.p.xp == 10722 && g.p.gold == 1018);
        assert(samePages(finishedStories(&g.p), firstPages(75)));
    } else if (!strcmp(argv[2], "recoverSleeve") || !strcmp(argv[2], "nettleTicket")) {
        bool recover = !strcmp(argv[2], "recoverSleeve");
        assert(load(0, &g.p) == (recover ? SLOT_RECOVERED : SLOT_READY) && valid(&g.p));
        assert(g.p.xp == 10567 && g.p.gold == 1018 && g.p.farstep == 0x2b5ff && !g.p.sleeve);
        assert(g.p.passage == 0x426ff79 && g.p.quay == 0x7fa3f6f);
        assert(samePages(finishedStories(&g.p), firstPages(74)));
        if (recover)
            return 0;
        assert(sleeveOpen(&g.p) && !hasLead(&g.p, Q_SLEEVE) && !laterBegun(&g.p, Q_SLEEVE));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_SLEEVE) == Q_SLEEVE && hasLead(&g.p, Q_SLEEVE));
        trackQuest(&g, Q_SLEEVE);
        assert(goal(&g)->site == CALL_DOOR + TANGLE);
        assert(!callsVisit(&g, CALL_DOOR + TANGLE) && g.p.area == NET_LOFT);
        assert(goal(&g)->site == THREAD_TIN && !sleeveVisit(&g, THREAD_TIN));
        assert(g.page == SLEEVE_PAGE && g.hem.mode == HEM_OFFER && g.save);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == NET_LOFT && g.p.sleeve == HELD_THE_END && g.p.tracked == Q_SLEEVE);
        assert(g.p.xp == 10567 && g.p.gold == 1018 && g.p.farstep == 0x2b5ff);
        assert(g.p.tallrain == 0xfefeff && g.p.sundrift == 0xaeddff);
        assert(samePages(finishedStories(&g.p), firstPages(74)));
    } else if (!strcmp(argv[2], "recoverFarstep")) {
        assert(load(0, &g.p) == SLOT_RECOVERED && valid(&g.p) && !g.p.farstep);
        assert(g.p.xp == 10412 && g.p.gold == 1018 && g.p.quay == 0x7fa3f6f);
        assert(samePages(finishedStories(&g.p), firstPages(73)));
        return 0;
    } else if (!strcmp(argv[2], "hesterTicket")) {
        assert(load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.xp == 10412 && g.p.gold == 1018 && g.p.tallrain == 0xfefeff && g.p.sundrift == 0xaeddff && g.p.quay == 0x7fa3f6f && !g.p.farstep);
        assert(samePages(finishedStories(&g.p), firstPages(73)));
        assert(farstepOpen(&g.p) && !hasLead(&g.p, Q_FARSTEP) && !laterBegun(&g.p, Q_FARSTEP));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_FARSTEP) == Q_FARSTEP && hasLead(&g.p, Q_FARSTEP));
        trackQuest(&g, Q_FARSTEP);
        assert(goal(&g)->site == SALT_TENDER);
        assert(!shipVisit(&g, SALT_TENDER) && g.helm.mode == SEA_SIGN);
        passageInput(&g, (Cmd){.hit = A});
        assert(g.save && g.p.area == SHIP_DECK && goal(&g)->site == STEP_HORN);
        assert(!farstepVisit(&g, STEP_HORN) && g.foot.mode == STEP_OUT);
        farstepInput(&g, (Cmd){.hit = A});
        assert(g.save && g.p.area == FARSTEP && goal(&g)->site == HESTER);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == FARSTEP && g.p.quay == 0x7fa3f6f && g.p.farstep == FOUND_FARSTEP && g.p.sundrift == 0xaeddff && g.p.tracked == Q_FARSTEP);
        assert(g.p.xp == 10412 && g.p.gold == 1018 && g.p.tallrain == 0xfefeff);
        assert(g.p.passage == 0x426ff79 && samePages(finishedStories(&g.p), firstPages(73)));
    } else if (!strcmp(argv[2], "nettyTicket")) {
        assert(load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.xp == 10287 && g.p.gold == 1021 && g.p.tallrain == 0xfefeff && g.p.sundrift == 0xaeddff && !g.p.quay);
        assert(samePages(finishedStories(&g.p), firstPages(72)));
        assert(quayOpen(&g.p) && !hasLead(&g.p, Q_TRESTLE) && !laterBegun(&g.p, Q_TRESTLE));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_TRESTLE) == Q_TRESTLE && hasLead(&g.p, Q_TRESTLE));
        trackQuest(&g, Q_TRESTLE);
        assert(goal(&g)->site == SALT_TENDER);
        assert(!shipVisit(&g, SALT_TENDER) && g.helm.mode == SEA_SIGN);
        passageInput(&g, (Cmd){.hit = A});
        assert(g.save && g.p.area == SHIP_DECK && goal(&g)->site == TOWN_FLAG);
        assert(!quayVisit(&g, TOWN_FLAG) && g.quay.mode == QUAY_OUT);
        quayInput(&g, (Cmd){.hit = A});
        assert(g.save && g.p.area == TRESTLE && goal(&g)->site == NETTY);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == TRESTLE && g.p.quay == CASE_BEGUN && g.p.sundrift == 0xaeddff && g.p.tracked == Q_TRESTLE);
        assert(g.p.xp == 10287 && g.p.gold == 1021 && g.p.tallrain == 0xfefeff);
        assert(g.p.passage == 0x426ff79 && samePages(finishedStories(&g.p), firstPages(72)));
    } else if (!strcmp(argv[2], "taviTicket")) {
        assert(load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.xp == 10167 && g.p.gold == 1021 && g.p.tallrain == 0xfefeff && !g.p.sundrift);
        assert(samePages(finishedStories(&g.p), firstPages(71)));
        assert(sandOpen(&g.p) && !hasLead(&g.p, Q_SUNDRIFT) && !laterBegun(&g.p, Q_SUNDRIFT));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_SUNDRIFT) == Q_SUNDRIFT && hasLead(&g.p, Q_SUNDRIFT));
        trackQuest(&g, Q_SUNDRIFT);
        assert(goal(&g)->site == SALT_TENDER);
        assert(!shipVisit(&g, SALT_TENDER) && g.helm.mode == SEA_SIGN);
        passageInput(&g, (Cmd){.hit = A});
        assert(g.save && g.p.area == SHIP_DECK && goal(&g)->site == SAND_CHART);
        assert(!sandVisit(&g, SAND_CHART) && g.sand.mode == SAND_SAIL);
        sandInput(&g, (Cmd){.hit = A});
        assert(g.save && g.p.area == SUNDRIFT && goal(&g)->site == TAVI);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == SUNDRIFT && g.p.sundrift == FOUND_SANDS && g.p.tracked == Q_SUNDRIFT);
        assert(g.p.xp == 10167 && g.p.gold == 1021 && g.p.tallrain == 0xfefeff);
        assert(g.p.passage == 0x426ff79 && samePages(finishedStories(&g.p), firstPages(71)));
    } else if (!strcmp(argv[2], "pindaTicket")) {
        assert(load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.xp == 10052 && g.p.gold == 1026 && g.p.passage == 0x426ff79 && !g.p.tallrain);
        assert(samePages(finishedStories(&g.p), firstPages(70)));
        assert(rainOpen(&g.p) && !hasLead(&g.p, Q_TALLRAIN) && !laterBegun(&g.p, Q_TALLRAIN));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_TALLRAIN) == Q_TALLRAIN && hasLead(&g.p, Q_TALLRAIN));
        trackQuest(&g, Q_TALLRAIN);
        assert(goal(&g)->site == SALT_TENDER);
        assert(!shipVisit(&g, SALT_TENDER) && g.helm.mode == SEA_SIGN);
        passageInput(&g, (Cmd){.hit = A});
        assert(g.save && g.p.area == SHIP_DECK && goal(&g)->site == RAIN_PASSAGE);
        assert(!rainVisit(&g, RAIN_PASSAGE) && g.rain.mode == RAIN_OUT);
        rainInput(&g, (Cmd){.hit = A});
        assert(g.save && g.p.area == TALLRAIN && goal(&g)->site == PINDA);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.area == TALLRAIN && g.p.tallrain == SAILED_EAST && g.p.tracked == Q_TALLRAIN);
        assert(g.p.xp == 10052 && g.p.gold == 1026 && g.p.passage == 0x426ff79);
        assert(g.p.thursday == 0xa9f && samePages(finishedStories(&g.p), firstPages(70)));
    } else if (!strcmp(argv[2], "tenderTicket")) {
        assert(load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.xp == 9947 && g.p.gold == 1026 && g.p.thursday == 0xa9f && !g.p.passage);
        assert(samePages(finishedStories(&g.p), firstPages(69)));
        assert(voyageOpen(&g.p) && !hasLead(&g.p, Q_VOYAGE) && !laterBegun(&g.p, Q_VOYAGE));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        resume(&g, g.p);
        assert(copyLead(&g, Q_VOYAGE) == Q_VOYAGE && hasLead(&g.p, Q_VOYAGE));
        trackQuest(&g, Q_VOYAGE);
        assert(goal(&g)->site == SALT_TENDER && !g.p.passage);
        g.p.x = 12;
        g.p.z = -704;
        assert(!shipVisit(&g, SALT_TENDER) && g.helm.mode == SEA_SIGN);
        passageInput(&g, (Cmd){.hit = A});
        assert(g.save && g.p.area == SHIP_DECK && g.p.passage == CASE_BEGUN);
        finishSave(&g);
        assert(g.card == CARD_OK && load(0, &g.p) == SLOT_READY);
        assert(g.p.area == SHIP_DECK && g.p.passage == CASE_BEGUN && g.p.tracked == Q_VOYAGE);
        assert(g.p.xp == 9947 && g.p.gold == 1026 && g.p.thursday == 0xa9f);
        assert(g.p.hammer == 0xce0 && samePages(finishedStories(&g.p), firstPages(69)));
    } else if (!strcmp(argv[2], "towelTicket")) {
        assert(load(0,&g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.xp==9852 && g.p.gold==1006 && g.p.hammer==0xce0 && !g.p.thursday);
        assert(completed(&g.p,Q_HAMMER) && samePages(finishedStories(&g.p),firstPages(68)));
        assert(thursdayOpen(&g.p) && !hasLead(&g.p,Q_THURSDAY) && !laterBegun(&g.p,Q_THURSDAY));
        assert(writeSave(0,&g.p) && load(0,&g.p)==SLOT_READY);
        assert(copyLead(&g,Q_THURSDAY)==Q_THURSDAY && hasLead(&g.p,Q_THURSDAY));
        trackQuest(&g,Q_THURSDAY);
        assert(goal(&g)->site==CALL_DOOR+TANGLE && !g.p.thursday);
        assert(writeSave(0,&g.p) && load(0,&g.p)==SLOT_READY);
        assert(g.p.tracked==Q_THURSDAY && hasLead(&g.p,Q_THURSDAY) && !g.p.thursday);
        assert(g.p.hammer==0xce0 && samePages(finishedStories(&g.p),firstPages(68)));
    } else if (!strcmp(argv[2], "spareKit")) {
        assert(load(0, &g.p) == SLOT_READY && valid(&g.p));
        assert(g.p.school && completed(&g.p, Q_SCHOOL));
        assert(g.p.xp == 9772 && g.p.gold == 1006 && !g.p.hammer && !g.p.spare);
        assert(rollEarned(&g.p) && hammerOpen(&g.p) && !laterBegun(&g.p, Q_HAMMER));
        assert(!hasLead(&g.p, Q_HAMMER) && !completed(&g.p, Q_HAMMER));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        openShop(&g, ANVIL);
        visitBench(&g, BENCH_WRITE);
        assert(rememberKit(&g, BENCH_WRITE));
        g.bench.mode = BENCH_PAY;
        g.bench.choice = HORN_BOW;
        assert(orderBow(&g, HORN_BOW));
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
        assert(g.p.xp == 9772 && g.p.gold == 1006 - LIMB_COST && g.p.glass == 10);
        Save original;
        assert(layOut(&g.p, &original));
        assert(bowLimb(&original) == ASH_BOW && bowLimb(&g.p) == HORN_BOW);
        assert(original.school == g.p.school && original.gold == g.p.gold && original.glass == g.p.glass);
    } else if (argc == 3 && !strncmp(argv[2], "timing", 6) && strlen(argv[2]) == 10 &&
               strspn(argv[2] + 6, "01234567") == 4 && argv[2][6] <= '2' &&
               argv[2][8] < '0' + HABITS && argv[2][9] <= '2') {
        if (!startRecording("timing.txt"))
            return 2;
        practiceCrypt(argv[2][7] - '0', argv[2][6] - '0', argv[2][8] - '0', argv[2][9] - '0');
    } else if (argc == 3 && !strncmp(argv[2], "earned", 6) && strlen(argv[2]) == 8 &&
               argv[2][6] >= '0' && argv[2][6] <= '2' && argv[2][7] >= '0' && argv[2][7] <= '6') {
        if (!startRecording("earned.txt"))
            return 2;
        earnedCrypt(argv[2][7] - '0', argv[2][6] - '0');
    } else if (argc == 3 && (!strcmp(argv[2], "partners") || !strcmp(argv[2], "moonlight"))) {
        bool late = !strcmp(argv[2], "moonlight");
        if (!startRecording(late ? "moonlight.txt" : "partners.txt"))
            return 2;
        shopWindows(late);
    } else if (argc == 3 && !strcmp(argv[2], "styles")) {
        stylesTable();
    } else if (argc == 3 && !strcmp(argv[2], "livings")) {
        livingsTable();
    } else if (argc == 3 && !strcmp(argv[2], "archery")) {
        archeryTable();
    } else if (argc == 3 && !strcmp(argv[2], "fence")) {
        if (!startRecording("fence.txt"))
            return 2;
        fenceWalk();
    } else if (argc == 3 && !strcmp(argv[2], "handles")) {
        if (!startRecording("handles.txt"))
            return 2;
        sameHandles();
    } else if (argc == 3 && !strcmp(argv[2], "basketHome")) {
        if (!startRecording("basket.txt"))
            return 2;
        basketAfterBreakfast();
    } else if (argc == 3 && !strcmp(argv[2], "pondHome")) {
        if (!startRecording("pond.txt"))
            return 2;
        pondAfterBreakfast();
    } else if (argc == 3 && !strcmp(argv[2], "jarRound")) {
        if (!startRecording("jars.txt"))
            return 2;
        jarsAfterBreakfast();
    } else if (argc == 3 && !strcmp(argv[2], "stoveHome")) {
        if (!startRecording("stove.txt"))
            return 2;
        flowersAfterBreakfast();
    } else if (!strcmp(argv[2], "newWorkshop")) {
        assert(load(0, &g.p) == SLOT_MOVED && valid(&g.p));
        assert(!g.p.school && g.p.here == 183012 && g.p.active == 162713);
        assert(g.p.xp == 9432 && g.p.gold == 958);
        assert(writeSave(0, &g.p) && load(0, &g.p) == SLOT_READY);
    } else if (!strcmp(argv[2], "reject")) {
        rejectBank();
        return 0;
    } else if (!strcmp(argv[2], "signposts"))
        walkingChecks();
    else if (!strcmp(argv[2], "twoRivers"))
        twoRivers();
    else if (!strcmp(argv[2], "unit"))
        unit();
    else if (!directTrip(argv[2]))
        return 2;
    stopRecording();
    // Reuse the just-played state and its real save before packing a
    // recording. The separate rendered replay still checks the commands.
    if (argc == 4 && strcmp(argv[2],"start")) {
        const char *name = !strcmp(argv[2],"finish") ? "story" : argv[2];
        if (!verifyRun(&g, name)) {
            fprintf(stderr,"Recording %s failed reload at %d coins, %d XP\n", name, g.p.gold, g.p.xp);
            return 1;
        }
    }
    reportTrip(argv[2]);
    return 0;
}
