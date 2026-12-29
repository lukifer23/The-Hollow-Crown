#include "pilot.h"
#include "memories.h"
#include "conversations.h"

static void crossArch(int site, const char *shot) {
    seek(site, shot);
    use(site);
}

static void enterWood(bool together) {
    if (!together) {
        init(&g);
        press(A);
        press(A);
    }
    assert(g.page == PLAY && g.p.area == FIELD);
    press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int j = 0; j < QUEST_COUNT && g.index.ids[g.index.cursor] != Q_KNOCK; j++)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_KNOCK);
    mark("threeWords");
    press(X);
    assert(g.p.tracked == Q_KNOCK && !g.p.knock && hasLead(&g.p, Q_KNOCK));
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY);
    crossArch(EAST_ROAD, NULL);
    crossArch(FOREST_ROAD, NULL);
    approach(LARCH_GATE, 8, NULL);
    look(47, 29, -.13f);
    mark("copperRoad");
    crossArch(LARCH_GATE, NULL);
    assert(g.p.area == BELLBOUGH && g.p.knock == ENTERED_BOUGH && !anyPages(activeLeads(&g.p)));
    pauseSteps(15);
    mark("mistWood");
    approach(TANSY, 29, NULL);
    look(0, 16, -.22f);
    mark("commonTree");
    approach(TANSY, 15, NULL);
    look(0, 16, -.12f);
    mark("fourDoors");
    seek(TANSY, NULL);
    pauseSteps(30);
    look(3, 19, .12f);
    mark("mending");
    press(A);
    assert(g.page == TALK && g.dialog == TANSY);
    pauseSteps(27);
    mark("coldNails");
    press(A);
}

static void turnPipes(int i) {
    // The Y hint supplies the next bend and number of turns. Reach it
    // with the same cursor keys as the player, including sealed cells.
    assert(g.page == SWITCHBOARD && g.board.station == i && g.board.mode == TURN_VALVES);
    const Wiring *w = boughLines + i;
    press(X);
    assert(g.board.errors && g.page == SWITCHBOARD && !completed(&g.p, Q_KNOCK));
    press(Y);
    mark(i == ON_GLASS ? "glassHint" : i == ON_REED ? "reedHint" : "twoCircuits");
    for (int j = 0; j < 12; j++) {
        int cell = nextBend(&g.p, i);
        if (cell < 0)
            break;
        for (int k = 0; k < 20 && g.board.cell != cell; k++) {
            if (g.board.cell / w->columns == cell / w->columns)
                press(RIGHT);
            else if (w->path[(cell / w->columns) * w->columns + g.board.cell % w->columns])
                press(DOWN);
            else
                press(RIGHT);
        }
        assert(g.board.cell == cell);
        int turns = valveTurns(&g.p, i, cell);
        for (int k = 0; k < turns; k++)
            press(A);
        assert(!valveTurns(&g.p, i, cell));
        if (j == 0) {
            uint32_t held = g.p.valves[i];
            assert(held);
            press(B);
            assert(g.page == PLAY);
            resumeTrip();
            assert(g.p.valves[i] == held && valid(&g.p));
            press(A);
            assert(g.page == SWITCHBOARD && g.board.mode == TURN_VALVES);
        }
    }
    assert(nextBend(&g.p, i) < 0);
    mark(i == ON_GLASS ? "glassLine" : i == ON_REED ? "reedLine" : "unbroken");
    press(X);
    if (i != ON_CROWN) {
        assert(g.page == TALK);
        pauseSteps(36);
        mark(i == ON_GLASS ? "coldRoof" : "smallWindow");
        press(A);
    }
}

void knockEntry(void) {
    enterWood(false);
}
void knockWalk(bool together) {
    enterWood(together);
    assert(goal(&g)->site == COPY_BELL);
    for (int i = 0; i < 2; i++) {
        int site = COPY_BELL + i;
        approach(site, 7, NULL);
        look(sites[site].x, sites[site].z, .1f);
        mark(i ? "reedBank" : "glassBank");
        seek(site, NULL);
        press(A);
        turnPipes(i);
    }
    assert((g.p.knock & BOTH_LINES) == BOTH_LINES && !(g.p.knock & FALSE_RECEIPT));
    go(29, 32);
    go(12, 34);
    go(0, 33);
    look(0, 68, .16f);
    cmd((Cmd){.z = .23f});
    pauseSteps(32);
    mark("chimeCut");
    go(0, 45);
    look(0, 68, -.09f);
    mark("openHorn");
    look(0, 16, -.18f);
    mark("treeFromCut");
    go(0, 60);
    look(0, 68, -.055f);
    mark("highExchange");
    seek(HIGH_RELAY, NULL);
    press(A);
    assert(g.page == SWITCHBOARD && g.board.mode == KNOCK_THREE);
    press(RIGHT);
    press(A);
    assert(g.board.mode == KNOCK_THREE);
    press(X);
    assert(!g.board.length);
    press(LEFT);
    press(RIGHT);
    press(LEFT);
    mark("ourKnock");
    press(A);
    pauseSteps(71);
    assert(g.board.mode == PUNCHED && ((g.p.knock & TRIAL_NOTES) >> TUNE_SHIFT) == 2);
    mark("falseReceipt");
    press(A);
    turnPipes(ON_CROWN);
    assert(g.board.mode == CHOOSE_CALL);
    press(B);
    assert(g.board.mode == TURN_VALVES);
    press(X);
    if (!together)
        press(DOWN);
    mark("firstCall");
    press(A);
    assert(g.page == TALK && (g.p.knock & HEARD_SEDGE) && !!(g.p.knock & SENT_SUPPER) == !together);
    pauseSteps(37);
    mark(together ? "sedgeAnswered" : "answered");
    press(A);
    resumeTrip();
    int before = g.p.xp;
    assert(!completed(&g.p, Q_KNOCK) && goal(&g)->site == TANSY);
    seek(TANSY, NULL);
    press(A);
    assert(g.page == TALK && completed(&g.p, Q_KNOCK) && g.p.xp == before + 58);
    mark("copperWire");
    press(A);
    resumeTrip();
    use(TANSY);
    go(0, 21);
    go(0, 31);
    look(0, 16, -.21f);
    mark("silkDoor");
    look(0, 57, -.069f);
    mark("twoSignals");
    assert(g.p.xp == before + 58 && valid(&g.p));
    press(SELECT);
    mark("secondKnock");
    press(A);
    mark("branchMap");
    press(B);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY);
    press(START);
    press(Y);
    static const int books[] = {Q_KNOCK, Q_PRINTER, Q_LISTENER, Q_AMBER, Q_VESPER};
    static const char *const cuts[] = {"returnCut", "pressCut", "stagCut", "pennyCut", "heronCut"};
    for (int n = 0; n < (together ? 5 : 1); ++n) {
        press(LEFT);
        StoryCard card = storyCard(&g.p, g.row);
        assert(g.page == RECAP && card.quest == books[n] && card.plate == 21 - n);
        assert(completed(&g.p, card.quest) && journalRow(&g.p, card.quest) >= 0);
        mark(cuts[n]);
    }
    press(A);
    assert(g.page == BOOK && g.row == (together ? Q_VESPER : Q_KNOCK));
    press(B);
    assert(g.page == PLAY);
    puts("PASS Bellbough, both lines, three saved boards, rejected reply, high exchange and return "
         "wire");
}

static void atObject(int id, const char *view, const char *caption) {
    Site s = sites[id];
    look(s.x, s.z, .249f);
    pauseSteps(6);
    if (view)
        mark(view);
    if (nearest(&g) != id)
        fprintf(stderr, "Expected %s at %.1f %.1f got %d\n", s.name, g.p.x, g.p.z, nearest(&g));
    assert(nearest(&g) == id);
    press(A);
    assert(g.page == TALK && g.dialog == id && g.msg[0]);
    if (caption)
        mark(caption);
    press(A);
}
static void twoStories(int id, const char *night, const char *dawn) {
    int memory = memoryIndex(id);
    assert(g.page == TALK && g.dialog == id);
    press(X);
    assert(g.stories.reader == memory && g.stories.mode == ASK);
    press(A);
    pauseSteps(64);
    assert(g.stories.mode == QUOTE && heardStory(&g.p, memory, 0));
    mark(night);
    press(A);
    press(A);
    pauseSteps(68);
    assert(heardStory(&g.p, memory, 1));
    mark(dawn);
    press(X);
    press(B);
    assert(g.page == PLAY && patchSide(&g.p, memory));
}

void tideletterWalk(void) {
    init(&g);
    press(A);
    press(A);
    assert(journalRow(&g.p, Q_KNOCK) < 0 && !anyPages(g.p.leads));
    visitReader(JOSS, "ferrymanPatch");
    assert(g.p.area == BELLBOUGH && !g.p.flags && !g.p.wick && !g.p.listener &&
           g.p.knock == ENTERED_BOUGH && !hasLead(&g.p, Q_KNOCK) && g.p.tracked == Q_BELL &&
           journalRow(&g.p, Q_KNOCK) >= 0);
    greetReader(JOSS, "littleBoats");
    assert(strstr(g.msg, "up and down."));
    twoStories(JOSS, "basketBoat", "secondBoat");
    resumeTrip();
    assert(metBefore(&g.p, JOSS) && !metBefore(&g.p, TANSY));
    go(-16, -6);
    pauseSteps(135);
    look(-17, -12, -.154f);
    mark("keel");
    go(-10, -4);
    go(0, -2);
    go(12, 1);
    go(22, -4);
    look(26, -6, -.01f);
    mark("menders");
    go(24, -5);
    atObject(FIRST_SPLICE, NULL, "twoHands");
    go(26, -3);
    go(29, 9);
    go(32, 22.93f);
    use(REED_BELL);
    turnPipes(ON_REED);
    assert(!(g.p.knock & (DRUM_LIVE | MET_TANSY)));
    go(30, 23);
    go(28, 29);
    go(29, 32);
    go(33, 40);
    go(34, 46);
    look(-32, 46, .13f);
    mark("eastRim");
    go(31, 54);
    go(25.7f, 59);
    atObject(RAIN_GAUGE, "rainBook", "noRain");
    go(23, 58.6f);
    go(21.5f, 62.6f);
    go(18, 68);
    go(5, 71);
    go(0, 70);
    atObject(HIGH_RELAY, NULL, "drumMissing");
    assert(!(g.p.knock & FALSE_RECEIPT));
    go(-4, 70);
    go(-8, 69);
    go(-19, 62);
    go(-20.12f, 61.55f);
    atObject(FERRY_SIGN, "floodSteps", "oldFare");
    go(-21, 63.6f);
    look(-32, 64, .21f);
    mark("elevenSteps");
    go(-23, 62.56f);
    go(-23.5f, 60.6f);
    go(-32, 52);
    go(-33, 41);
    go(-30.4f, 33.02f);
    press(A);
    turnPipes(ON_GLASS);
    assert((g.p.knock & BOTH_LINES) == BOTH_LINES && !metBefore(&g.p, TANSY));
    go(-32, 29);
    go(-26, 24);
    go(-28, 18);
    go(-30, 13);
    go(-38, 16);
    go(-46, 16);
    use(BOUGH_GATE);
    assert(g.p.area == BLACKROOT);
    resumeTrip();
    go(46, 29);
    use(LARCH_GATE);
    assert(g.p.area == BELLBOUGH && !(g.p.knock & MET_TANSY));
    // Follow the re-selected quest instead of visiting anyone in the tree.
    press(SELECT);
    for (int k = 0; k < QUEST_COUNT && g.row != Q_KNOCK; k++)
        press(UP);
    assert(g.page == BOOK && g.row == Q_KNOCK);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_KNOCK);
    seek(HIGH_RELAY, NULL);
    press(A);
    assert(g.board.mode == KNOCK_THREE);
    press(LEFT);
    press(LEFT);
    press(LEFT);
    press(A);
    assert(g.board.mode == PUNCHED && !(g.p.knock & TRIAL_NOTES));
    pauseSteps(65);
    mark("threeLow");
    press(B);
    resumeTrip();
    assert(g.p.knock & FALSE_RECEIPT);
    press(A);
    turnPipes(ON_CROWN);
    press(A);
    assert(g.page == TALK && !(g.p.knock & SENT_SUPPER) && !(g.p.knock & MET_TANSY));
    mark("blueCup");
    press(A);
    go(0, 60);
    go(0, 46);
    go(0, 33);
    go(-1.69f, 32.72f);
    atObject(SOUNDING_POST, NULL, "underfoot");
    go(0, 31);
    seek(TANSY, NULL);
    greetReader(TANSY, "cutters");
    assert(strstr(g.msg, "cutters") && !completed(&g.p, Q_KNOCK) && !g.p.xp);
    twoStories(TANSY, "pillow", "leafCoin");
    resumeTrip();
    use(TANSY);
    assert(completed(&g.p, Q_KNOCK) && g.p.xp == 58);
    greetReader(TANSY, NULL);
    askReader("handle", "upsideDown");
    press(B);
    if (g.page == TALK)
        press(B);
    go(1, 16);
    go(3.28f, 13.04f);
    atObject(MENDER_BENCH, "mendingBook", "roundSquare");
    go(0, 13);
    look(-4, 12, .048f);
    mark("lastBowl");
    go(-2.19f, 12);
    atObject(EVENING_POT, "barley", "hotMeal");
    assert(g.mana == 100 && g.p.hp == 100 && g.energy == 100);
    visitReader(JOSS, "twoVisitors");
    greetReader(JOSS, "twoCups");
    askReader("water rose", "jossListens");
    press(B);
    if (g.page == TALK)
        press(B);
    resumeTrip();
    assert(g.p.knock == (KNOCK_BITS & ~(TRIAL_NOTES | SENT_SUPPER)) && g.p.boughSites == 1023 &&
           metBefore(&g.p, JOSS) && metBefore(&g.p, TANSY) && g.p.xp == 58 && valid(&g.p));
    press(SELECT);
    press(A);
    mark("roundTripMap");
    press(B);
    if (g.page == BOOK)
        press(B);
    puts("PASS eastern rim and flood steps before Tansy, all ten places, missed call, late report "
         "and two quilt seams");
}

static void tapBoard(Game *t, unsigned hit) {
    switchInput(t, (Cmd){.hit = hit});
}

static void connectBoard(Game *t, int i) {
    assert(!boughVisit(t, COPY_BELL + i) && t->page == SWITCHBOARD);
    assert(t->board.mode == TURN_VALVES && t->board.station == i);
    tapBoard(t, X);
    tapBoard(t, X);
    assert(t->board.help == !t->opt.mode && t->board.errors == 2);
    tapBoard(t, Y);
    assert(t->board.help == !!t->opt.mode);
    for (int n = 0; n < 12; n++) {
        int cell = nextBend(&t->p, i);
        if (cell < 0)
            break;
        t->board.cell = cell;
        int turns = valveTurns(&t->p, i, cell);
        while (turns-- > 0)
            tapBoard(t, A);
        assert(validKnock(&t->p));
    }
    bool ok;
    unsigned up = connectedPipe(&t->p, i, false, &ok);
    assert(up && ok);
    if (i == ON_CROWN) {
        unsigned down = connectedPipe(&t->p, i, true, &ok);
        assert(down && !(up & down) && ok);
    }
    tapBoard(t, X);
    assert(i == ON_CROWN ? t->board.mode == CHOOSE_CALL : t->page == TALK);
}
void knockChecks(void) {
    Game t = {0};
    Save seed = {.hp = 100, .area = BELLBOUGH, .x = 0, .z = 60, .knock = ENTERED_BOUGH};
    assert(valid(&seed));
    assert(!validKnock(&(Save){.area = BELLBOUGH}));
    assert(!validKnock(&(Save){.boughSites = 1}));
    assert(!validKnock(&(Save){.knock = ENTERED_BOUGH | TRIAL_NOTES}));
    assert(!validKnock(&(Save){.knock = ENTERED_BOUGH | SENT_SUPPER}));
    assert(!validKnock(&(Save){.knock = ENTERED_BOUGH | MET_TANSY | RETURN_WIRE}));
    assert(!validKnock(&(Save){.knock = ENTERED_BOUGH | DRUM_LIVE}));
    assert(!validKnock(&(Save){.knock = ENTERED_BOUGH | FALSE_RECEIPT}));
    assert(!validKnock(&(Save){.knock = ENTERED_BOUGH, .valves = {1u << 24}}));
    assert(!validKnock(&(Save){.knock = ENTERED_BOUGH, .valves = {1u << 10}}));
    assert(!validKnock(&(Save){.knock = ENTERED_BOUGH, .valves = {2u << 4}}));
    assert(!validKnock(&(Save){.knock = ENTERED_BOUGH, .valves = {0, 0, 1}}));
    for (int tune = 0; tune < 8; tune++) {
        resume(&t, seed);
        t.opt.mode = tune % 3;
        int first = tune & 1;
        connectBoard(&t, first);
        assert(boughVisit(&t, HIGH_RELAY) && !(t.p.knock & FALSE_RECEIPT));
        connectBoard(&t, 1 - first);
        t.save = 0;
        assert(!boughVisit(&t, HIGH_RELAY));
        tapBoard(&t, RIGHT);
        tapBoard(&t, A);
        tapBoard(&t, B);
        assert(!t.save && t.page == PLAY && !(t.p.knock & FALSE_RECEIPT));
        assert(!boughVisit(&t, HIGH_RELAY));
        for (int i = 0; i < 3; i++)
            tapBoard(&t, tune & (1 << i) ? RIGHT : LEFT);
        tapBoard(&t, A);
        assert(t.save && t.board.mode == PUNCHED && valid(&t.p));
        assert((t.p.knock & TRIAL_NOTES) == (unsigned)tune << TUNE_SHIFT);
        int heard = 0;
        while (t.board.wait) {
            t.sound = 0;
            tapBoard(&t, 0);
            if (t.sound == WOOD_HIGH || t.sound == WOOD_LOW) {
                assert(heard < 3 && t.sound == (tune & (1 << heard) ? WOOD_HIGH : WOOD_LOW));
                ++heard;
            }
        }
        assert(heard == 3);
        tapBoard(&t, B);
        assert(boughVisit(&t, TANSY) && !(t.p.knock & RETURN_WIRE));
        connectBoard(&t, ON_CROWN);
        if (tune & 2)
            tapBoard(&t, LEFT);
        tapBoard(&t, A);
        assert(t.page == TALK && strstr(t.msg, (tune & 2) ? "burnt bit" : "blue one") &&
               valid(&t.p));
        t.invul = 0;
        t.mana = 7;
        t.dodge = 1;
        hurt(&t, ROAD_HOUND, false);
        assert(t.mana == 7 && t.p.hp == 100);
        boughVisit(&t, TANSY);
        assert((t.p.knock & RETURN_WIRE) && valid(&t.p));
        t.invul = 1;
        hurt(&t, ROAD_HOUND, false);
        assert(t.mana == 7);
        t.invul = 0;
        t.bout.running = true;
        hurt(&t, CAPTAIN, false);
        assert(t.mana == 7);
        t.dodge = 0;
        t.y = 1;
        hurt(&t, BRASS_KEEPER, true);
        assert(t.mana == 7);
        t.dodge = 1;
        hurt(&t, ROAD_HOUND, false);
        assert(t.mana == 22 && t.p.hp == 100);
        t.mana = 99;
        hurt(&t, ROAD_HOUND, false);
        assert(t.mana == 100 && t.p.hp == 100);
        Save broken = t.p;
        broken.valves[ON_CROWN] = 0;
        assert(!validKnock(&broken));
        broken = t.p;
        broken.knock &= ~MET_TANSY;
        assert(!validKnock(&broken));
    }
    puts("PASS both paths, eight signed calls, all three reply notes, blocked records and return "
         "wire only on dodged attacks");
}

void oldBough(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    Save old = g.p;
    assert(old.area == HOME && old.xp == 1852 && old.gold == 44 && old.partnership == 5);
    assert(!old.knock && !old.boughSites && !metBefore(&old, TANSY) && !metBefore(&old, JOSS));
    assert(journalRow(&old, Q_KNOCK) < 0 && samePages(finishedStories(&old), firstPages(Q_KNOCK)));
    press(START);
    press(Y);
    press(LEFT);
    assert(g.page == RECAP && storyCard(&g.p, g.row).quest == Q_PRINTER);
    press(SELECT);
    go(0, -3);
    use(LEAVE);
    knockWalk(true);
    resumeTrip();
    assert(g.p.keeper == old.keeper && g.p.listener == old.listener && g.p.printer == old.printer &&
           g.p.gold == old.gold && g.p.till >= old.till && g.p.partnership == old.partnership &&
           g.p.xp == old.xp + 58 &&
           !memcmp(g.p.conversations, old.conversations, 22 * sizeof *old.conversations));
    assert(valid(&g.p) && samePages(finishedStories(&g.p), firstPages(Q_KNOCK + 1)));
    puts("PASS Previous horn, sky, stag, investments and 22 memories through the new exchange");
}
