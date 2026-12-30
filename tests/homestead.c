#include "pilot.h"
#include "memories.h"

static void choose(int which) {
    press(SELECT);
    assert(g.page == BOOK && g.bookTab == QUESTS);
    for (int i = 0; g.row != which && i < QUEST_COUNT; i++)
        press(DOWN);
    assert(g.row == which);
    if (which == Q_FLEET)
        mark("sevenSails");
    press(X);
    assert(g.page == PLAY && g.p.tracked == which);
}

static void visit(int id, const char *name) {
    seek(id, name);
    use(id);
}

static void tendHome(void);
void homesteadWalk(void) {
    millWalk();
    launchFleet();
    tendHome();
}

void launchFleet(void) {
    assert(journalCount(&g.p) == Q_FLEET + 1);
    choose(Q_FLEET);
    seek(STRANGER, "nearVeil");
    press(A);
    assert(g.page == TALK && strstr(g.msg, "Nell") && g.p.fleet == NELL_PLAN);
    mark("grandmother");
    press(B);
    resumeTrip();
    visit(GLASS1, "aLight");
    visit(HIVE2, "theWax");
    assert(g.p.glass == 1 && g.p.honey == 1);
    visit(FOLDING_BENCH, "theBench");
    assert(g.page == PAPER_FLEET);
    press(RIGHT);
    press(A);
    press(B);
    press(B);
    assert(g.page == PLAY && g.p.fleet == NELL_PLAN && g.p.glass == 1 && g.p.honey == 1);
    resumeTrip();
    use(FOLDING_BENCH);
    int original = g.folds.design;
    assert(sailFor(original, 0) == SUN_SAIL);
    pauseSteps(50);
    mark("paperSun");
    press(DOWN);
    pauseSteps(36);
    mark("paperMoth");
    press(DOWN);
    pauseSteps(36);
    mark("paperSwan");
    press(LEFT);
    press(A);
    assert(g.folds.confirm);
    mark("sendOff");
    press(A);
    assert(afloat(&g.p) && !g.p.glass && !g.p.honey && g.p.fleet != original);
    int xp = g.p.xp, craft = g.p.crafting;
    assert(craft >= 8 && g.page == PAPER_FLEET);
    Save disk;
    assert(load(g.slot, &disk) == SLOT_READY && disk.fleet == g.p.fleet && disk.xp == xp);
    pauseSteps(161);
    mark("riverLights");
    pauseSteps(148);
    mark("aTune");
    pauseSteps(60);
    assert(g.page == PLAY && !completed(&g.p, Q_FLEET));
    resumeTrip();
    use(FOLDING_BENCH);
    press(RIGHT);
    press(A);
    press(A);
    int pattern = g.p.fleet;
    press(B);
    assert(g.page == PLAY && pattern != disk.fleet && g.p.xp == xp && g.p.crafting == craft);
    seek(STRANGER, NULL);
    press(A);
    mark("boatString");
    assert(g.page == TALK && completed(&g.p, Q_FLEET) && g.p.xp == xp + 25);
    assert(strstr(g.msg, g.p.flags & DEED ? "loom" : "roof"));
    press(B);
    use(STRANGER);
    resumeTrip();
    assert(g.p.fleet == (pattern | SHARED_LIGHT) && g.p.xp == xp + 25);
}

static void tendHome(void) {
    int pattern=g.p.fleet & ~SHARED_LIGHT;
    choose(Q_LAMP);
    visit(SHEPHERD, NULL);
    visit(BURROW, "reedBank");
    assert(following(&g.p, HARE));
    choose(Q_BELL);
    visit(KEEPER, NULL);
    visit(SMITH, NULL);
    assert(g.p.weapon == SWORD);
    visit(TRACK, NULL);
    go(2, 40);
    fight(0);
    bellNest();
    visit(KEEPER, NULL);
    visit(COTTAGE, "comeHome");
    assert(g.p.area == HOME);
    press(SELECT);
    press(LEFT);
    if (g.row != HARE)
        press(UP);
    assert(g.bookTab == FRIENDS && g.row == HARE);
    press(X);
    mark("homeTreat");
    press(SELECT);
    assert(g.p.rabbitBond == 1);
    look(0, 4, -.231f);
    mark("ourCottage");
    go(0, 2.45f);
    use(LOOM);
    press(RIGHT);
    assert(g.page == WEAVING);
    mark("playAgain");
    press(X);
    assert(g.page == PAPER_FLEET);
    pauseSteps(121);
    mark("classOfSeven");
    pauseSteps(LAUNCH_TICKS - 122);
    assert(g.page == WEAVING && g.loom.fabric == 1);
    press(A);
    resumeTrip();
    assert(g.p.area == HOME && (g.p.flags & DECOR) && g.p.rabbitBond == 1 &&
           g.p.fleet == (pattern | SHARED_LIGHT));
}

void fleetChecks(void) {
    Save start = {.x = 5.8f,
                  .z = 22.3f,
                  .hp = 100,
                  .tracked = Q_FLEET,
                  .placesRead = 1 << SPLIT_MILL,
                  .works = UNDER_MILL | DRIFT_LIFTED | BOTH_SEALS | ROLL_READ | OSIER_FLOW,
                  .towpath = VEIL_TOLD,
                  .fleet = NELL_PLAN};
    assert(valid(&start));
    int legal = 0;
    for (int code = 0; code < 65536; code++) {
        Save trial = start;
        trial.fleet = code;
        bool full = true;
        for (int j = 0; j < BOATS; j++)
            if (!sailFor(code, j))
                full = false;
        assert(fleetValid(&trial) == (code < 2 || (full && (code & 1))));
        if (!full || (code & 3) != 1)
            continue;
        Game t = {.page = PAPER_FLEET, .p = start, .folds = {.confirm = true, .design = code}};
        t.p.glass = t.p.honey = 1;
        fleetInput(&t, (Cmd){.hit = A});
        assert(t.save && !t.p.glass && !t.p.honey && t.p.xp == 10 && t.p.crafting == 8);
        assert(t.p.fleet == code && valid(&t.p));
        for (int beat = 0; beat < BOATS; beat++) {
            assert(t.folds.launch == LAUNCH_TICKS - SAIL_BEAT * beat);
            fleetInput(&t, (Cmd){0});
            assert((int)t.sound == TONE_LOW + sailFor(code, beat) - 1);
            for (int i = 1; i < SAIL_BEAT; i++)
                fleetInput(&t, (Cmd){0});
        }
        fleetInput(&t, (Cmd){.hit = B});
        assert(t.page == PLAY);
        interact(&t, STRANGER);
        assert(completed(&t.p, Q_FLEET) && t.p.fleet == (code | SHARED_LIGHT) && valid(&t.p));
        interact(&t, STRANGER);
        assert(t.p.xp == 35 && strstr(t.msg, "Osier"));
        legal++;
    }
    assert(legal == 2187);
    for (int m = 0; m < 1024; m++) {
        Game t = {.p = start};
        t.p.harvest = m & 127;
        t.p.honey = (m >> 7) & 1;
        t.p.glass = (m >> 8) & 1;
        if (m & 512)
            t.p.picked = 15;
        int id = questStep(&t, Q_FLEET)->site;
        int lamp = questStep(&t, Q_LAMP)->site;
        assert(lamp == (t.p.picked ? INNKEEPER : -3));
        if ((!t.p.honey && (m & 3) == 3) || (!t.p.glass && (m & 12) == 12)) {
            assert(id == INNKEEPER && needsDawn(&t.p));
            interact(&t, INNKEEPER);
            step(&t, (Cmd){.hit = Y});
            assert(t.page == PLAY && t.p.sunrises == 1 && !t.p.harvest && !waitForWax(&t.p));
        } else if (!t.p.glass)
            assert(id == ((m & 4) ? GLASS2 : GLASS1));
        else if (!t.p.honey)
            assert(id == ((m & 2) ? HIVE1 : HIVE2));
        else
            assert(id == FOLDING_BENCH);
    }
    puts("PASS 65536 register values, 2187 sail tunes, 1024 supply and lamp combinations");
}

// Small end-of-quest fixtures. The full mill and school controller
// journeys earn each outcome independently. Here we revisit Veil after
// the same seven sails, with or without Jory and the teacher's window.
void twoRivers(void) {
    for (int i = 0; i < 2; i++) {
        Save p = {.hp = 100,
                  .x = 5.8f,
                  .z = 22.3f,
                  .tracked = Q_FLEET,
                  .placesRead = 1 << SPLIT_MILL,
                  .works = UNDER_MILL | DRIFT_LIFTED | BOTH_SEALS | ROLL_READ |
                           (i ? GANNET_FLOW : OSIER_FLOW),
                  .towpath = VEIL_TOLD,
                  .fleet = NELL_PLAN};
        for (int k = 0; k < BOATS; ++k)
            p.fleet |= SUN_SAIL << (2 + 2 * k);
        Game t = {.p = p};
        interact(&t, STRANGER);
        assert((t.p.fleet & SHARED_LIGHT) && t.p.xp == 25 && strstr(t.msg, "roof"));
        assert(writeSave(i, &t.p));
    }
    for (int stage = 0; stage < 3; stage++) {
        for (int i = 0; i < 2; i++) {
            Save p;
            assert(load(i, &p) == SLOT_READY);
            assert(p.xp == 25 && (p.works & MILL_FLOW) == (i ? GANNET_FLOW : OSIER_FLOW));
            assert(!!(heard(&p) & JORY_BIT) == (stage >= 1));
            assert(!!(p.lark & EIGHTH_LIGHT) == (stage == 2));
            Game t = {0};
            resume(&t, p);
            interact(&t, STRANGER);
            assert(t.page == TALK && t.p.xp == 25 && !t.p.gold);
            const char *word = stage == 2   ? "glasses"
                               : stage == 1 ? (i ? "flower" : "Trout")
                                            : (i ? "seeds" : "landing");
            assert(strstr(t.msg, word) && !strstr(t.msg, i ? "Trout" : "Gannet"));
            // Nell's fleet now has its own memory before the towpath.
            // Both settlements must keep the separate waterworks record.
            StoryCard boats = storyCard(&p, 1);
            assert(boats.quest == Q_FLEET && boats.plate == 105 && strstr(boats.memory, "Veil"));
            assert(storyCard(&p, 2).quest == Q_VANISHED);
            StoryCard card = storyCard(&p, 3);
            assert(card.quest == Q_WORKS && !!strstr(card.memory, "Gannet") == i);
            assert(!strstr(card.question, "sledge"));
            t.p.cutRead |= 1 << (BELL_RUNNER - BELL_CUT);
            assert(strstr(storyCard(&t.p, 3).question, "sledge"));
            interact(&t, PIP);
            assert(strstr(t.msg, "green dust"));
            if (!stage)
                p.nightTales |= JORY_BIT;
            if (stage == 1) {
                p.placesRead |= (1 << SHAREHOUSE) | (1 << BARGE);
                p.lark = BOTH_TRACES | EIGHTH_LIGHT;
                for (int j = 0; j < SHUTTERS; j++)
                    p.lark |= firstRay(j) << (3 + 3 * j);
            }
            assert(valid(&p) && writeSave(i, &p));
        }
    }
    puts("PASS two waterways over three reloads, Jory's note, Miss Lark, sledge evidence and one "
         "gift");
}
