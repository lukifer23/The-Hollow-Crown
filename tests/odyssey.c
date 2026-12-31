#include "charge.h"
#include "platform.h"
#include "memories.h"
#include "room.h"

static bool withCart(StoryPages actual, StoryPages expected) {
    assert(!hasPage(expected, Q_LAST_CART) && !g.p.lateCart && !hasLead(&g.p, Q_LAST_CART));
    addPage(&expected, Q_LAST_CART);
    return samePages(actual, expected);
}

// Len's posting by the bell can be followed from the first morning.
static bool withButton(StoryPages actual, StoryPages expected) {
    assert(!hasPage(expected, Q_BUTTON) && !g.p.picnic && !hasLead(&g.p, Q_BUTTON));
    addPage(&expected, Q_BUTTON);
    return withCart(actual, expected);
}

static bool withAddress(StoryPages actual, StoryPages expected) {
    assert(!hasPage(expected, Q_ADDRESS) && !g.p.parcels && !hasLead(&g.p, Q_ADDRESS));
    addPage(&expected, Q_ADDRESS);
    return withButton(actual, expected);
}

static bool withCup(StoryPages actual, StoryPages expected) {
    if (yardOpen(&g.p)) {
        assert(!hasPage(expected, Q_DRIVER) && !(g.p.convoy & DRIVER_NOTE) && !hasLead(&g.p, Q_DRIVER));
        addPage(&expected, Q_DRIVER);
    }
    return withAddress(actual, expected);
}

static bool withGate(StoryPages actual, StoryPages expected) {
    assert(!hasPage(expected, Q_TEETH) && !g.p.drove && !hasLead(&g.p, Q_TEETH));
    addPage(&expected, Q_TEETH);
    return withCup(actual, expected);
}

// A cart on the public road is available in parallel with every earlier
// story. Keep the exact prior set as well as the new invitation.
static bool withWheel(StoryPages actual, StoryPages expected) {
    assert(!hasPage(expected, Q_WHEEL));
    addPage(&expected, Q_WHEEL);
    return withGate(actual, expected);
}

// Once the arch has opened, the ridge remains an independent invitation.
static bool withArch(StoryPages actual, StoryPages expected) {
    assert(ashOpen(&g.p) && !hasPage(expected, Q_ASHBANK));
    addPage(&expected,Q_ASHBANK);
    return withWheel(actual,expected);
}

// Start as the child who followed Fox before ever meeting the bellkeeper.
// Play on using a single ordinary save. No inserted currency, quest flags,
// time skips, position changes or character resets between adventures.
// Cobb's case is available from the cottage, in parallel with every
// later invitation. It stays open until we come home after the night run.
static bool withCase(StoryPages actual, StoryPages expected) {
    if (ashOpen(&g.p))
        addPage(&expected,Q_ASHBANK);
    if (voyageOpen(&g.p))
        addPage(&expected,Q_VOYAGE);
    if (thursdayOpen(&g.p))
        addPage(&expected,Q_THURSDAY);
    if (yardOpen(&g.p))
        addPage(&expected,Q_HAMMER);
    if (schoolOpen(&g.p))
        addPage(&expected,Q_SCHOOL);
    if (curtainOpen(&g.p))
        addPage(&expected,Q_CURTAIN);
    if (thirdOpen(&g.p))
        addPage(&expected,Q_THIRD);
    if (braidOpen(&g.p))
        addPage(&expected, Q_POCKETS);
    if (yardOpen(&g.p))
        addPage(&expected, Q_TRIALS);
    if (minuteOpen(&g.p))
        addPage(&expected, Q_MINUTE);
    return withWheel(actual, joinPages(expected, onePage(Q_CASE)));
}
static void followStory(int id) {
    assert(g.page == PLAY && !completed(&g.p, id));
    press(SELECT);
    assert(g.page == BOOK && g.bookTab == QUESTS && journalRow(&g.p, id) >= 0);
    for (int n = 0; n < QUEST_COUNT && g.row != id; n++)
        press(DOWN);
    assert(g.row == id);
    press(Y);
    assert(g.hint);
    press(X);
    assert(g.page == PLAY && g.p.tracked == id && !g.pin);
}
static void reached(int id) {
    assert(g.page == PLAY && completed(&g.p, id));
    StoryPages before = finishedStories(&g.p);
    assert(hasPage(before, id) && valid(&g.p));
    resumeTrip();
    assert(samePages(finishedStories(&g.p), before) && (g.p.skyInk == 2));
    printf("%2d. %s   %s   XP %d   coins %d   sunrise %d\n", pageCount(before), questTitle(id),
           places[g.p.area].name, g.p.xp, g.p.gold, g.p.sunrises);
}

static void act(int site) {
    seek(site, NULL);
    use(site < 0 ? g.target : site);
}

static void turnBand(const char *name) {
    for (int i = 0; i < 81; i++)
        cmd((Cmd){.held = R});
    assert(g.hint && g.page == KEEPSAKES);
    mark(name);
}
static void openCase(void) {
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    assert(g.bookTab == SKILLS);
    press(Y);
    assert(g.page == KEEPSAKES && kept(&g.p, g.row));
}
static void readFox(void) {
    openCase();
    assert(g.row == LEAF_SEAL);
    mark("littleLeaf");
    press(RIGHT);
    assert(g.row == FOX_SEAL && !strcmp(keepsakeStory(&g), foxAnswer(2)));
    mark("greenLetter");
    press(A);
    assert(g.page == BOOK && g.bookTab == QUESTS && g.row == Q_PETALS && g.p.tracked == Q_BELL);
    press(B);
}
static void morning(void) {
    assert(nearest(&g) == KEEPER);
    use(KEEPER);
    act(SMITH);
    act(TRACK);
    go(2, 40);
    fight(ROAD_HOUND);
    bellNest();
    act(KEEPER);
    act(COTTAGE);
    reached(Q_BELL);
    followStory(Q_LAMP);
    act(LEAVE);
    act(-3);
    act(SHEPHERD);
    act(BURROW);
    act(-3);
    act(-3);
    act(LANTERN);
    reached(Q_LAMP);

    followStory(Q_SCORE);
    assert(g.p.histories == 1 || g.p.histories == 2);
    act(TOWER);
    act(LIGHT_WAY);
    act(MEMORY);
    act(ARCHIVE_BACK);
    act(HUSH_UP);
    act(SAGE);
    act(PIP);
    act(CHIMES);
    for (int verse = 0; verse < VERSES; verse++)
        playPhrase(verse);
    press(A);
    reached(Q_SCORE);
}

static void town(void) {
    followStory(Q_QUILT);
    for (int i = 0; i <= TO_WEAVE; i++) {
        int who = goal(&g)->site;
        assert(memoryIndex(who) >= 0);
        seek(who, NULL);
        press(A | L);
        assert(g.stories.mode == ASK);
        if (i == TO_WEAVE)
            assert(who == PIP && g.stories.question == 2);
        else if (i % 2)
            press(DOWN);
        press(A);
        assert(i == TO_WEAVE ? g.stories.mode == FINISHED_QUILT : g.stories.mode == QUOTE);
        press(B);
    }
    reached(Q_QUILT);
    followStory(Q_FEN);
    act(WATCH_DOOR);
    passWatch();
    reached(Q_FEN);
    followStory(Q_ROAD);
    act(WATCH_EXIT);
    act(CHEST);
    act(STRANGER);
    for (int n = 0; n < 2; n++) {
        int foe = n ? WOOD_MOTH : CACHE_STONE;
        if (g.enemy[foe].hp <= 0)
            continue;
        seek(n ? -9 : -8, NULL);
        look(g.enemy[foe].x, g.enemy[foe].z, .18f);
        for (int j = 0; j < 360 && g.enemy[foe].hp > 0; j++)
            cmd((Cmd){.held = SHOT});
        assert(g.enemy[foe].hp <= 0);
    }
    act(GUARD);
    reached(Q_ROAD);
}
static void picture(int k) {
    assert(g.p.tracked == Q_WILD && k == unseenKind(&g.p));
    seek(WILD_TARGET, NULL);
    Point at = g.wild.animal[g.wild.subject].at;
    look(at.x, at.z, .157f);
    for (int i = 0; i < 95 && !sketched(&g.p, k); i++)
        cmd((Cmd){.held = L});
    assert(sketched(&g.p, k));
    cmd((Cmd){0});
}
static void signal(const char *aim, const char *loose, const char *name) {
    followStory(Q_SIGNALS);
    seek(SIGNAL_TARGET, NULL);
    const Signal *s = onDisk(&g.p);
    look(s->vane.x, s->vane.z, .16f);
    pauseSteps(34);
    lightSignal(aim, loose, name);
}
static void orchards(void) {
    followStory(Q_WILD);
    picture(MEADOW_HARE);
    picture(FOLD_LAMB);
    signal("west", "sun", "flame");
    followStory(Q_WILD);
    act(WEST_ROAD);
    picture(WIND_FAWN);
    signal("orchard", "bird", "wing");
    followStory(Q_RIDE);
    act(AMA);
    for (int i = 0; i < 3; i++)
        act(-10);
    act(ROWAN);
    act(ROWAN);
    for (int i = 0; i < GATES; i++) {
        Point target;
        assert(waypoint(&g, &target));
        go(target.x, target.z);
    }
    reached(Q_RIDE);
    press(B);
}
static void summits(void) {
    followStory(Q_SKY);
    act(NORTH_ARCH);
    act(YARA);
    seek(SKATES, NULL);
    skatePond();
    act(RIME);
    act(GONG);
    reached(Q_RIME);
    seek(AERIE, NULL);
    finishAirMail();
    reached(Q_SKY);
    openCase();
    assert(g.row == SNOW_SEAL && keepsakeLead(&g) == Q_LEDGER);
    mark("twinVoices");
    press(A);
    assert(g.page == BOOK && g.row == Q_LEDGER && g.hint);
    press(B);
    followStory(Q_WILD);
    act(SOUTH_ARCH);
    act(WIND_BACK);
    act(EAST_ROAD);
    picture(SKIMMER);
    signal("falls", "gong", "kingfisher");
    reached(Q_SIGNALS);
}
static void falls(void) {
    followStory(Q_RIVER);
    act(ORLA);
    for (int i = 0; i < 2; i++) {
        act(i ? WEST_CISTERN : EAST_CISTERN);
        assert(g.page == SLUICE);
        press(Y);
        for (int j = 0; j < 32 && g.page == SLUICE; j++)
            press(A);
        assert(g.page == PLAY);
    }
    act(PADDLE_HOUSE);
    assert(g.page == REVEAL);
    pauseSteps(257);
    act(FOAM_SHELF);
    reached(Q_RIVER);
    followStory(Q_LEDGER);
    restoreHours();
    reached(Q_LEDGER);
    openCase();
    assert(g.row == GOLD_BAND && !g.hint);
    mark("lightInGold");
    turnBand("engraving");
    assert(strstr(keepsakeStory(&g), "Landing V"));
    press(B);
    assert(!g.hint && g.bookTab == SKILLS);
    press(B);
    followStory(Q_WILD);
    act(FALLS_BACK);
    act(HEALER);
    reached(Q_WILD);
    assert(journalCount(&g.p) == Q_VANISHED);
    press(SELECT);
    press(X);
    assert(!strstr(g.msg, "All quests complete"));
    assert(g.page == BOOK && g.hint == 2 && loosePage(&g.p) && !roadKnown(&g.p));
    mark("rubbing");
    press(X);
    assert(!g.hint && g.page == BOOK);
    press(B);
}

static void oldWay(void) {
    go(0, 12);
    go(0, -36);
    go(8, -42);
    go(21, -48);
    inspectMark(FIRST_STONE, NULL);
    followStory(Q_VANISHED);
    seek(ROAD_TARGET, NULL);
    inspectMark(OLD_SURVEY, NULL);
    seek(ROAD_TARGET, NULL);
    inspectMark(DRY_SPAN, NULL);
    seek(ROAD_TARGET, NULL);
    inspectMark(LINTEL, NULL);
    lightRoad();
    act(TRADER);
    assert(g.page == SHOP);
    press(B);
    reached(Q_VANISHED);
    assert(journalCount(&g.p) == Q_WORKS);
    press(SELECT);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && loosePage(&g.p));
    mark("underWheel");
    press(B);
    press(A);
    assert(g.page == TALK && g.dialog == TRADER);
    press(Y);
    assert(g.page == PLAY && nearbyPlace(&g) == LINTEL);
    // Follow the road east to the mill. The first stair is unsigned.
    stroll(82, 8, 0);
    stroll(99, 1, 0);
    stroll(108, -18, 0);
    toSplitWheel();
    restoreFarm();
    reached(Q_WORKS);
    launchFleet();
    reached(Q_FLEET);
    StoryPages all = firstPages(Q_FLEET + 1);
    assert(samePages(finishedStories(&g.p), all) && nextQuest(&g.p, Q_FLEET) < 0 &&
           loosePage(&g.p));
    press(SELECT);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "schoolhouse"));
    mark("schoolThread");
    press(B);
    mark("allEighteen");
    openCase();
    mark("heirloom");
    turnBand("sevenNames");
    assert(strstr(keepsakeStory(&g), "seven names"));
    press(A);
    assert(g.page == BOOK && !g.hint && g.row == Q_WORKS && g.p.tracked == Q_FLEET);
    press(B);
}

static void everyPage(void) {
    static const char *const marks[] = {"dawnCard",   "songCard",  "roadCard",
                                        "waterCard",  "classCard", "goldCard",
                                        "flightCard", "cityCard",  "foxCard"};
    static const int first[] = {Q_LAMP, Q_ROAD, Q_RIDE, Q_WILD, Q_FEN, Q_SIGNALS, Q_QUILT, Q_GARLAND, Q_SHEEP,
                                Q_RIVER, Q_RIME, Q_FLEET};
    static const char *const extra[] = {"secondWick", "familyThread", "eightGates", "fourPages", "goldLeaf",
                                        "blueFeathers", "aPocket", "weddingTree", "pinkWool",
                                        "aFifthVoice", "threeSuns", "boatsOnThread"};
    assert(recapCount(&g.p) == COUNT(marks) + COUNT(first) + secondJourney());
    int pin = g.pin, selected = g.p.tracked;
    press(START);
    mark("pauseBook");
    press(DOWN);
    int time = g.p.clock;
    press(Y);
    for (int i = 0; i < COUNT(marks); ++i) {
        if (i == 1 && secondJourney()) {
            assert(storyCard(&g.p, g.row).plate == AGAIN_PLATE);
            press(RIGHT);
        }
        if (i == 1) {
            for (int j = 0; j < COUNT(first); ++j) {
                StoryCard leaf = storyCard(&g.p, g.row);
                assert(leaf.plate == 94 + j && leaf.quest == first[j] && completed(&g.p, leaf.quest));
                mark(extra[j]);
                press(RIGHT);
            }
        }
        StoryCard card = storyCard(&g.p, g.row);
        assert(g.page == RECAP && card.plate == i && completed(&g.p, card.quest));
        mark(marks[i]);
        press(RIGHT);
    }
    assert(g.row == 0);
    press(B);
    assert(g.page == PAUSE && g.row == 1);
    press(Y);
    press(L);
    assert(g.row == COUNT(marks) + COUNT(first) - 1 + secondJourney() && strstr(storyCard(&g.p, g.row).memory, "green"));
    press(A);
    assert(g.page == BOOK && g.row == Q_PETALS && g.bookTab == QUESTS && g.p.clock == time);
    press(SHOT);
    mark("storyTypes");
    press(B);
    press(B);
    assert(g.page == PLAY && g.pin == pin && g.p.tracked == selected);
}
// A full traveler opens every page and follows the last one back into
// the journal. No new progress, pin or write just for turning the page.
static void completeBook(void) {
    static const int due[] = {
        Q_LAMP, Q_ROAD, Q_RIDE, Q_WILD, Q_FEN, Q_SIGNALS,
        Q_QUILT, Q_GARLAND, Q_SHEEP, Q_RIVER, Q_RIME, Q_FLEET,
        Q_TOR, Q_CART, Q_BASKET,
        Q_HAMMER, Q_THURSDAY, Q_VOYAGE, Q_TALLRAIN, Q_SUNDRIFT, Q_TRESTLE,
        Q_FARSTEP, Q_SLEEVE, Q_SUPPER, Q_ASHBANK, Q_BELLOWS, Q_DEBT,
        Q_FURNACE, Q_AUDIENCE, Q_WINTER, Q_WATCHFIRE, Q_WHEEL, Q_LID,
        Q_TEETH, Q_DRIVER, Q_ADDRESS, Q_BUTTON, Q_LAST_CART, Q_RUFUS,
        Q_TURN, Q_POSTSCRIPT};
    static const char *const illustrations[] = {
        "lampBook", "threadBook", "postBook", "fawnBook", "faceBook",
        "kingfisherBook", "patchBook", "ringBook", "woolBook", "fifthVoiceBook",
        "mittensBook", "sevenBoatsBook", "torBook",
        "cartBook", "pennyBook", "heelBook", "audienceBook", "bowBook",
        "longTripBook", "minuteBook", "oarBook", "stepBook", "buttonSleeveBook",
        "supperBook", "warmBook", "countBook", "hearingBook", "hoursBook",
        "keyBook", "settlementBook", "watchBook", "axleBook", "duckBook",
        "flockBook", "flagBook", "pressBook", "crossingBook", "avisBook",
        "nightCartBook", "twoDoorsBook", "breakfastBook"};
    _Static_assert(COUNT(due) == COUNT(illustrations), "One picture per page");
    press(START);
    press(Y);
    assert(g.page == RECAP && !g.row);
    mark("theWholeBook");
    int ticks = g.travels.ticks;
    Save before;
    memcpy(&before, &g.p, sizeof before);
    int pin = g.pin, n = recapCount(&g.p);
    StoryPages read = {0};
    bool seen[STORY_PRINTS] = {0};
    for (int i = 0; i < n; i++) {
        assert(g.row == i && g.page == RECAP);
        StoryCard leaf = storyCard(&g.p, i);
        assert((unsigned)leaf.plate < STORY_PRINTS && !seen[leaf.plate]);
        seen[leaf.plate] = true;
        Game link = g;
        turnStory(&link, A);
        assert(!link.save && link.pin == pin && !memcmp(&link.p, &g.p, sizeof g.p));
        if (leaf.quest < 0) {
            assert(leaf.plate >= 27 && leaf.plate <= 31 && link.storyNotes && link.page == RECAP && link.row == i);
            turnStory(&link, B);
            assert(!link.storyNotes && link.page == RECAP && link.row == i);
        } else {
            assert(link.page == BOOK && link.bookTab == QUESTS && link.row == leaf.quest && !link.hint);
            addPage(&read, leaf.quest);
        }
        if (leaf.plate >= 94) {
            assert(leaf.quest == due[leaf.plate - 94] && completed(&g.p, leaf.quest));
            mark(illustrations[leaf.plate - 94]);
        }
        press(RIGHT);
    }
    for (int i = 0; i < QUEST_COUNT; ++i) {
        if (!hasPage(read, i))
            fprintf(stderr, "Missing memory for %s\n", questTitle(i));
    }
    assert(samePages(read, firstPages(QUEST_COUNT)));
    for (int i = 94; i < STORY_PRINTS; i++)
        assert(seen[i]);
    // Frost can put a traveler on the byways even without the inn or the
    // Briar King's woods. The optional section is otherwise skipped.
    static const int section[] = {1, 15, 27, 32, 50, KINDS_PLATE, 109, 118, 125, 0};
    int turns = 0;
    bool correct = true;
    for (int i = 0; i < COUNT(section); i++) {
        if (section[i] == 27 && !(g.p.frost & FROST_KNOWN))
            continue;
        ++turns;
        press(Y);
        assert(g.page == RECAP);
        StoryCard card = storyCard(&g.p, g.row);
        if (card.plate != section[i]) {
            fprintf(stderr, "Part %d opened %d %s, expected %d\n", i, card.plate, card.title, section[i]);
            correct = false;
        }
    }
    assert(correct);
    int elapsed = ticks + 2 * (n + turns);
    assert(g.travels.ticks == elapsed % 60);
    before.travels[LEDGER_SECONDS] += elapsed / 60;
    assert(!g.row && pin == g.pin && !memcmp(&before, &g.p, sizeof before));
    press(LEFT);
    press(A);
    before.travels[LEDGER_SECONDS] += (elapsed % 60 + 4) / 60;
    assert(g.page == BOOK && g.row == Q_POSTSCRIPT && !memcmp(&before, &g.p, sizeof before));
    press(B);
    assert(g.page == PLAY);
    puts("PASS all 93 stories in the book, 41 returns, section turns and a bookmark by the last breakfast");
}

// Read from a full book, including on the linked journey. Only the
// ordinary travel ledger counts time spent reading. No story clock moves.
static void afterBreakfast(void) {
    assert(g.page == PLAY);
    press(START);
    press(Y);
    press(LEFT);
    assert(g.page == RECAP && g.row == recapCount(&g.p) - 1);
    int pin = g.pin, bookmark = g.row, ticks = g.travels.ticks;
    Save before = g.p;
    press(X);
    for (int i = 0; i < MEANWHILE; ++i)
        press(A);
    assert(g.page == FINALE && g.row == MEANWHILE && g.endingFrom == bookmark + 1);
    mark("todaysNews");
    press(Y);
    int n = homeNews(&g.p, 0, NULL);
    assert(n >= 5 && n <= 8);
    static const int stories[] = {Q_WHEEL, Q_LID, Q_BUTTON, Q_WATCHFIRE, Q_POSTSCRIPT};
    static const char *const stamps[] = {"theCount", "theDuck", "theSurvey", "theNightOff", "theColdTea"};
    for (int i = 0; i < n; ++i) {
        assert(g.page == FINALE && g.row == FINALE_PAGES + i);
        StoryCard c = finaleCard(&g.p, g.row, NULL);
        int item = i + COUNT(stories) - n;
        if (item >= 0) {
            assert(c.quest == stories[item] && completed(&g.p, c.quest));
            mark(stamps[item]);
        } else
            assert(c.quest == Q_MEETING);
        if (i == 1) {
            press(LEFT);
            assert(g.row == FINALE_PAGES);
            press(RIGHT);
            assert(g.row == FINALE_PAGES + 1);
        }
        press(A);
    }
    assert(g.row == MEANWHILE);
    press(X);
    assert(g.page == RECAP && !g.endingFrom && g.row == bookmark && pin == g.pin);
    int elapsed = ticks + 2 * (1 + MEANWHILE + 1 + n + 2 + 1);
    assert(g.travels.ticks == elapsed % 60);
    before.travels[LEDGER_SECONDS] += elapsed / 60;
    assert(!memcmp(&g.p, &before, sizeof before));
    press(B);
    press(B);
    assert(g.page == PLAY);
    puts("PASS more news after all 93 stories, only earned pages and the same bookmark");
}

// A veteran can read all six improvements without touching either
// socket, including when a reminder went by during an adventure.
static void olderHands(void) {
    static const char *const page[] = {"laterBlade", "laterBow", "laterSpell",
                                      "laterWard", "laterWind", "laterStove"};
    Save before = g.p;
    int ticks = g.travels.ticks, pin = g.pin;
    assert(g.page == PLAY);
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    assert(g.bookTab == SKILLS && g.row == BLADES);
    press(A);
    press(SHOT);
    for (int k = 0; k < SKILL_COUNT; ++k) {
        assert(g.page == SUNMARKS && g.row == k && g.markGrowth && !g.markLesson);
        mark(page[k]);
        printf("Veteran %s, practice %d, growth %d, worn %d\n", disciplines[k].name,
               training(&g.p, k), markDepth(&g.p, k), wornDepth(&g.p, k));
        if (k == SORCERY || k == EXPLORING)
            assert(markDepth(&g.p, k) == MARK_STEPS);
        if (k == DEFENSE)
            assert(training(&g.p, k) == 34 && markDepth(&g.p, k) == 1);
        // Finishing every story doesn't mean landing every optional
        // fish. Even at level 258 the last recipe still needs the catch.
        if (k == CRAFT)
            assert(g.p.crafting == 75 && !learnedSoup(&g.p) && wornDepth(&g.p, k) == 2);
        press(RIGHT);
    }
    press(B);
    assert(!g.markGrowth && g.page == SUNMARKS && g.row == BLADES);
    press(B);
    assert(g.page == BOOK && pin == g.pin);
    int elapsed = ticks + 2 * (5 + SKILL_COUNT + 2);
    before.travels[LEDGER_SECONDS] += elapsed / 60;
    assert(g.travels.ticks == elapsed % 60 && !memcmp(&g.p, &before, sizeof before));
    press(B);
    assert(g.page == PLAY);
    puts("PASS six earned marks after breakfast, slots unchanged");
}

// Fork a disposable copy of the completed journey. Continue from the actual
// house with both earned marks intact. No item, recipe or practice grants.
static void backThroughTheHouse(const Save *back) {
    init(&g);
    pauseSteps(2);
    continueTrip(back);
    strollTo(SNUG_OUT);
    use(SNUG_OUT);
    go(0, .3f);
    go(-5.6f, -4.2f);
    use(BIG_OUT);
    go(1.2f, 3);
    go(0, 0);
}

void leaveBreakfast(const Save *back) {
    backThroughTheHouse(back);
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD);
}

// A second visit from the unmodified 93-story traveler. Keep the starting
// pair elsewhere so another branch can set out with the same supplies.
void basketAfterBreakfast(void) {
    Save back;
    assert(load(0, &back) == SLOT_READY && back.area == SNUG && valid(&back));
    backThroughTheHouse(&back);
    assert(g.p.area == HOME && g.p.partnership == RUNS);
    go(1.53f, 1.68f);
    use(STORE);
    assert(g.page == PANTRY && !g.hamper.count);
    int first = g.row;
    mark("basketAtHome");
    Save start = g.p;
    press(SHOT);
    assert(g.page == PANTRY && g.hamper.count == 1);
    assert(!g.hamper.run);
    press(DOWN);
    press(RIGHT);
    HamperPrice b = basketPrice(&g);
    printf("Basket: %d honeycomb in pack, %d stored, %d at wagon, %d in purse. Basket %d.\n",
           g.p.honey, g.p.storedHoney, g.p.till / DAY_TICKS, g.p.gold, b.cost);
    assert(!b.problem && b.item == COMB && b.cost == 2 * unitCost(&g.p, 1) + DROP_FEE);
    mark("irisBasket");
    press(A);
    assert(g.hamper.confirm);
    mark("basketBill");
    press(B);
    press(X);
    assert(!g.hamper.confirm && g.hamper.wagon && g.p.gold == start.gold && g.p.till == start.till);
    press(A);
    assert(g.hamper.confirm && !basketPrice(&g).problem);
    mark("atTheWagon");
    press(A);
    assert(!g.hamper.count && g.row == first && g.p.honey == start.honey);
    assert(g.p.gold == start.gold && g.p.till == start.till - b.cost * DAY_TICKS &&
           g.p.storedHoney == start.storedHoney + 2);
    assert(g.p.travels[LEDGER_EARNED] == start.travels[LEDGER_EARNED] + b.cost &&
           g.p.travels[LEDGER_SPENT] == start.travels[LEDGER_SPENT] + b.cost);
    mark("straightToShelf");
    press(SHOT);
    press(UP);
    HamperPrice c = basketPrice(&g);
    assert(!c.problem && c.item == NECTAR && c.cost == unitCost(&g.p, 4) + DROP_FEE);
    press(A);
    press(A);
    assert(g.p.storedCordial == start.storedCordial + 1 && g.p.gold == start.gold - c.cost);
    mark("cordialAtHome");
    press(B);
    resumeTrip();
    assert(g.p.storedHoney == start.storedHoney + 2 && g.p.gold == start.gold - c.cost);
    assert(g.p.storedCordial == start.storedCordial + 1 && g.p.tracked == start.tracked);
    assert(samePages(finishedStories(&g.p), finishedStories(&start)) && valid(&g.p));
    use(STORE);
    for (int k = 0; k < ngoods && goods[g.row].id != NECTAR; ++k)
        press(DOWN);
    assert(goods[g.row].id == NECTAR);
    press(RIGHT);
    press(A);
    assert(g.p.storedCordial == start.storedCordial && g.p.cordial == start.cordial + 1);
    mark("takeTheBottle");
    press(B);
    resumeTrip();
    assert(g.p.cordial == start.cordial + 1 && g.p.till >= start.till - b.cost * DAY_TICKS);
    puts("PASS an earned bill cancelled, two pots on the wagon account, a cordial from the purse, packed and continued");
}

// Three hundred and fifty of the coins that journey actually earned.
void pondAfterBreakfast(void) {
    Save back;
    assert(load(0, &back) == SLOT_READY && back.area == SNUG && valid(&back) && !built(&back, WORK_POND));
    bool closed = sideDone(&back, SIDE_COTTAGE);
    backThroughTheHouse(&back);
    go(2.4f, -1.9f);
    use(COTTAGE_PLANS);
    assert(g.page == COTTAGE_BOOK);
    press(UP);
    while (g.drawing.row != WORK_POND)
        press(UP);
    mark("talksOfPonds");
    press(A);
    assert(g.drawing.sure && g.p.gold == back.gold);
    mark("dearPond");
    press(B);
    assert(!g.drawing.sure && !built(&g.p, WORK_POND) && g.p.gold == back.gold);
    press(A);
    press(A);
    assert(built(&g.p, WORK_POND) && g.p.gold == back.gold - 350 && sideDone(&g.p, SIDE_COTTAGE) == closed);
    mark("pondPaid");
    press(B);
    go(0, -1.5f);
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD && siteStands(&g, POND_LINE));
    trailTo(10.6f, -21.4f);
    look(POND_X, POND_Z, .2f);
    mark("somebodyMovedIn");
    trailTo(sites[POND_LINE].x, sites[POND_LINE].z + .4f);
    look(POND_X, POND_Z, .3f);
    assert(nearest(&g) == POND_LINE);
    mark("inYourSlippers");
    int trout = g.p.fish, landed = g.p.catches;
    press(A);
    assert(g.page == ANGLING && g.rod.water == RIVER);
    pauseSteps(50);
    mark("gardenLine");
    landFish();
    assert(g.p.catches + fishKnown(&g.p) >= landed + fishKnown(&back) && valid(&g.p));
    // Round the back, to see that it's a pond from there as well
    trailTo(1.2f, -25.6f);
    trailTo(1.4f, -28.6f);
    look(8, -21, .12f);
    mark("roundThePond");
    resumeTrip();
    assert(built(&g.p, WORK_POND) && g.p.gold >= back.gold - 350 && g.p.fish >= trout && g.p.tracked == back.tracked);
    assert(samePages(finishedStories(&g.p), finishedStories(&back)) && valid(&g.p));
    puts("PASS a pond from earned coins, refused once, one line in the water, all the way round and continued");
}

void flowersAfterBreakfast(void) {
    Save back;
    assert(load(0, &back) == SLOT_READY && back.area == SNUG && valid(&back));
    assert(wornDepth(&back, CRAFT) == 2 && back.cordial < 99);
    leaveBreakfast(&back);
    int gathered = 0;
    for (int bush = HERB2; g.p.herbs < 3 && bush <= HERB3; bush++) // Three to a cordial. Pick what's missing
        if (!(g.p.picked & 1 << (bush - HERB1)))
            trailTo(sites[bush].x, sites[bush].z + .9f), use(bush), gathered++;
    assert(g.p.herbs == back.herbs + gathered && g.p.herbs >= 3);
    press(SELECT);
    press(RIGHT);
    press(Y);
    press(Y);
    assert(g.page == SHOP && g.shop == KITCHEN && g.campKitchen);
    press(UP);
    assert(g.row == 4 && stallRows(&g.p, KITCHEN) == 5);
    mark("earnedStove");
    press(X);
    assert(g.shopNeeds);
    mark("threeFlowers");
    press(B);
    assert(!g.shopNeeds && g.row == 4);
    press(A);
    assert(g.card == CARD_OK && g.p.cordial == back.cordial + 1);
    mark("noHoney");
    press(B);
    press(SELECT);
    assert(g.page == PLAY);
    resumeTrip();
    assert(g.p.herbs == back.herbs + gathered - 3 && g.p.honey == back.honey && g.p.cordial == back.cordial + 1);
    assert(g.p.crafting == back.crafting + 5 && g.p.tracked == back.tracked &&
           g.p.sunMark == back.sunMark && g.p.moonMark == back.moonMark &&
           samePages(finishedStories(&g.p), finishedStories(&back)));
    puts("PASS Continued the cottage traveler, left home, brewed without honey and reloaded");
}

void odysseyWalk(void) {
    postmarkWalk();
    reached(Q_PETALS);
    readFox();
    morning();
    town();
    orchards();
    summits();
    falls();
    oldWay();
    graduation();
    reached(Q_WINDOW);
    assert(samePages(finishedStories(&g.p), firstPages(Q_GARLAND)) && g.p.gold == 191 &&
           g.p.xp == 1185);
    carryWreath();
    reached(Q_GARLAND);
    assert(samePages(finishedStories(&g.p), firstPages(Q_SHEEP)) && g.p.gold == 191 &&
           g.p.xp == 1234);
    pastureWalk(true);
    reached(Q_SHEEP);
    assert(samePages(finishedStories(&g.p), firstPages(Q_TABLE)) && g.p.gold == 191 &&
           g.p.xp == 1272);
    everyPage();
    tableWalk(true);
    reached(Q_TABLE);
    assert(samePages(finishedStories(&g.p), firstPages(Q_CABLE)) && g.p.gold == 191 &&
           g.p.xp == 1290);
    cableWalk(true);
    reached(Q_CABLE);
    assert(samePages(finishedStories(&g.p), firstPages(Q_TERN)) && g.p.gold == 191 &&
           g.p.xp == 1327);
    ternWalk(true);
    reached(Q_TERN);
    assert(samePages(finishedStories(&g.p), firstPages(Q_POTS)) && g.p.gold == 191 &&
           g.p.xp == 1355 && g.p.teaSet == CUP_SUN);
    borrowersWalk(true);
    reached(Q_POTS);
    assert(samePages(finishedStories(&g.p), firstPages(Q_WINGS)) && g.p.xp == 1399 &&
           g.p.gold == 191);
    decoratorReturn();
    shepherdWalk(true);
    reached(Q_WINGS);
    assert(samePages(finishedStories(&g.p), firstPages(Q_SHADOW)) && g.p.xp == 1439 &&
           g.p.gold == 146);
    shepherdHome();
    resumeTrip();
    assert(g.p.area == HOME && g.p.sail == SKY_BITS && g.p.room.read == BEDTIME_BITS &&
           valid(&g.p));
    refusalWalk(true);
    reached(Q_SHADOW);
    assert(samePages(finishedStories(&g.p), firstPages(Q_TOR)) && g.p.xp == 1499 &&
           g.p.gold == 146);
    assert(g.p.area == HOME && g.p.sail == SKY_BITS && g.p.room.read == BEDTIME_BITS &&
           g.p.watch == WATCH_RECORDS && valid(&g.p));

    // The crab from Saltwake still fits Tor's window even after a trip to the Watch.
    assert(sketched(&g.p, KETTLE_CRAB) && !g.p.nightlight && g.p.crafting == 39);
    followStory(Q_TOR);
    go(0, -3);
    use(LEAVE);
    seek(HEALER, NULL);
    press(A);
    press(Y);
    assert(g.page == FIELD_GUIDE && g.wild.binding);
    for (int i = 0; i < 3 && g.row != KETTLE_CRAB; i++)
        press(RIGHT);
    assert(g.row == KETTLE_CRAB);
    mark("oldCrab");
    press(A);
    assert(g.page == TALK && g.p.xp == 1511 && g.p.crafting == 44);
    press(A);
    reached(Q_TOR);
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_TOR);
    mark("torDone");
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_CART &&
           withCase(g.index.missing,
                     joinPages(joinPages(onePage(Q_CART), onePage(Q_VESPER)),
                               joinPages(onePage(Q_AMBER),
                                         joinPages(onePage(Q_LISTENER), onePage(Q_KNOCK))))));
    mark("allTwentyEight");
    press(SPRINT);
    assert(g.index.leads && g.index.count == 5 + sidesOpen(&g.p) + caseNotice() && g.index.ids[4 + sidesOpen(&g.p)] == Q_KNOCK &&
           g.index.ids[3 + sidesOpen(&g.p)] == Q_LISTENER && g.index.ids[2 + sidesOpen(&g.p)] == Q_AMBER &&
           g.index.ids[1 + sidesOpen(&g.p)] == Q_VESPER && g.index.ids[sidesOpen(&g.p)] == Q_CART &&
           strstr(loosePage(&g.p), "Six bends"));
    press(SELECT);
    assert(g.page == PLAY);
    paperTreeHome();
    resumeTrip();
    assert(g.p.area == HOME && samePages(finishedStories(&g.p), firstPages(Q_CART)) &&
           lampKind(&g.p) == KETTLE_CRAB && g.p.gold == 146 && valid(&g.p));
    go(0, -3);
    use(LEAVE);
    barleyWalk(true);
    reached(Q_CART);
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_CART);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_ORBITS &&
           g.index.totals[LIST_OPEN] == 1 &&
           withCase(g.index.missing,
                     joinPages(onePage(Q_VESPER),
                               joinPages(onePage(Q_AMBER),
                                         joinPages(onePage(Q_LISTENER), onePage(Q_KNOCK))))));
    mark("allTwentyNine");
    press(B);
    press(X);
    assert(g.page == BOOK && g.row == Q_ORBITS && !g.hint);
    press(B);
    findCottage("cartPath");
    cartHome();
    resumeTrip();
    assert(g.p.area == HOME && samePages(finishedStories(&g.p), firstPages(Q_ORBITS)) &&
           lampKind(&g.p) == KETTLE_CRAB && g.p.gold == 146 && valid(&g.p));
    alternateSky();
    reached(Q_ORBITS);
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_VESPER &&
           withCase(g.index.missing, joinPages(onePage(Q_AMBER), joinPages(onePage(Q_LISTENER),
                                                                            onePage(Q_KNOCK)))) &&
           g.index.totals[LIST_OPEN] == 1);
    mark("allThirty");
    press(B);
    press(X);
    assert(g.page == BOOK && g.row == Q_VESPER);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_VESPER);
    armedVesper();
    reached(Q_VESPER);
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_AMBER &&
           withCase(g.index.missing,
                     joinPages(joinPages(onePage(Q_AMBER),
                                         joinPages(onePage(Q_LISTENER), onePage(Q_KNOCK))),
                               onePage(Q_PRINTER))));
    mark("allThirtyOne");
    press(B);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "beetles"));
    mark("newInTown");
    press(B);
    act(WELL_LIFT);
    assert(g.p.area == FIELD && !g.pin);
    press(SELECT);
    press(A);
    if (g.regionChart)
        press(X);
    int k = 0;
    do {
        press(DOWN);
        assert(++k <= nlandmarks && mapLandmark(&g.p, g.row) >= 0);
    } while (landmarks[mapLandmark(&g.p, g.row)].site != CART_HIGH);
    press(A);
    seek(-4, NULL);
    use(CART_HIGH);
    press(X);
    assert(g.p.area == FIELD && g.target == CART_LOW);
    shareFind(GUARD, "forty-three", "fortyThree");
    shareFind(GUARD, "gate horn", "mist");
    shareFind(TRADER, "barley field", "safeCart");
    shareFind(KEEPER, "king's cough", "oldRecording");
    shareFind(SAGE, "recording", "twoCopies");
    visitReader(SMITH, NULL);
    press(A);
    assert(g.page == SHOP && g.shop == ANVIL);
    mark("tallaAtForge");
    askReader("Vesper's mantle", "heronTailor");
    press(B);
    assert(g.page == PLAY);
    findCottage("backFromTheSky");
    resumeTrip();
    assert(g.p.area == HOME && samePages(finishedStories(&g.p), firstPages(Q_AMBER)) &&
           (g.p.skyworks & SKY_FIVE) == SKY_FIVE && g.p.xp == 1718 && g.p.gold == 146 &&
           (g.p.keeper & SOUND_HORN) && valid(&g.p));
    amberWalk(true);
    reached(Q_AMBER);
    press(SELECT);
    press(SHOT);
    assert(g.index.totals[LIST_DONE] == Q_AMBER + 1 &&
           withCase(g.index.missing,
                     joinPages(joinPages(onePage(Q_BASKET),
                                         joinPages(onePage(Q_LISTENER), onePage(Q_KNOCK))),
                               onePage(Q_PRINTER))));
    mark("allThirtyTwo");
    press(B);
    press(B);
    basketWalk();
    reached(Q_BASKET);
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_LISTENER &&
           withCase(g.index.missing, joinPages(joinPages(onePage(Q_LISTENER), onePage(Q_KNOCK)),
                                                onePage(Q_PRINTER))));
    mark("allThirtyThree");
    press(B);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "split print"));
    press(B);
    findCottage("backFromTheWest");
    lampAtHome();
    resumeTrip();
    assert(g.p.area == HOME && samePages(finishedStories(&g.p), firstPages(Q_LISTENER)) &&
           g.p.xp == 1766 && g.p.gold == 146 && g.p.crafting == 49 && g.p.tracked == Q_BASKET &&
           (g.p.keeper & SOUND_HORN) && valid(&g.p));
    companyWalk();
    companyBook();
    assert(g.p.xp == 1769 && g.p.gold == 44 && g.p.tracked == Q_BASKET &&
           samePages(finishedStories(&g.p), firstPages(Q_LISTENER)) &&
           placedAt(&g.p, PENNY_LAMP) == EAST_GLASS);
    press(SELECT);
    press(SPRINT);
    assert(g.index.leads && g.index.count == 3 + sidesOpen(&g.p) + caseNotice() && g.index.ids[2 + sidesOpen(&g.p)] == Q_KNOCK &&
           g.index.ids[sidesOpen(&g.p)] == Q_LISTENER && g.index.ids[1 + sidesOpen(&g.p)] == Q_PRINTER);
    while (g.index.ids[g.index.cursor] != Q_LISTENER)
        press(DOWN);
    press(X);
    assert(hasLead(&g.p, Q_LISTENER) && !g.p.listener && g.p.tracked == Q_LISTENER);
    go(0, -3);
    use(LEAVE);
    listenerWalk(true);
    reached(Q_LISTENER);
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_PRINTER &&
           withCase(g.index.missing, joinPages(onePage(Q_PRINTER), onePage(Q_KNOCK))));
    mark("allThirtyFour");
    press(B);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "shutter"));
    press(B);
    findCottage("homeFromBlackroot");
    resumeTrip();
    assert(samePages(finishedStories(&g.p), firstPages(Q_PRINTER)) && g.p.xp == 1807 &&
           g.p.gold == 44 && g.p.outfit == MOSSCLOAK && g.p.area == HOME);
    skyFromHome(true);
    reached(Q_PRINTER);
    assert(samePages(finishedStories(&g.p), firstPages(Q_KNOCK)) && g.p.xp == 1852 &&
           g.p.gold == 44 && g.p.outfit == MOSSCLOAK && g.p.area == HOME);
    go(0, -3);
    use(LEAVE);
    knockWalk(true);
    reached(Q_KNOCK);
    assert(samePages(finishedStories(&g.p), firstPages(Q_LIGHT)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_LIGHT &&
           withCase(g.index.missing, onePage(Q_LIGHT)));
    mark("allThirtySix");
    press(B);
    press(X);
    // One loose square of wool falls out of the finished journal.
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "owl on it"));
    mark("woolSquare");
    press(B);
    assert(g.page == PLAY && g.p.tracked == Q_KNOCK);
    visitReader(KEEPER, "knockBack");
    greetReader(KEEPER, NULL);
    askReader("stamp said", "orrinMark");
    press(B);
    if (g.page == TALK)
        press(B);
    visitReader(SAGE, NULL);
    greetReader(SAGE, NULL);
    askReader("old stamp", "unaMark");
    press(B);
    if (g.page == TALK)
        press(B);
    findCottage("homeFromBellbough");
    resumeTrip();
    assert(g.p.xp == 1910 && g.p.gold == 44 && g.p.outfit == MOSSCLOAK && g.p.area == HOME &&
           g.p.knock & RETURN_WIRE && !(g.p.knock & SENT_SUPPER) && valid(&g.p));
    go(0, -3);
    use(LEAVE);
    owlholdWalk(true);
    reached(Q_LIGHT);
    assert(samePages(finishedStories(&g.p), firstPages(Q_WATERBELL)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_WATERBELL &&
           withCase(g.index.missing, joinPages(onePage(Q_WATERBELL), onePage(Q_TRACKS))));
    mark("allThirtySeven");
    press(B);
    press(X);
    // Something else has been left between the pages.
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "cup handle"));
    press(B);
    assert(g.page == PLAY);
    // Fen has views on orders that tell a watch to see nothing.
    visitReader(GUARD, NULL);
    greetReader(GUARD, NULL);
    askReader("told to see nothing", "fenOrder");
    press(B);
    if (g.page == TALK)
        press(B);
    findCottage("homeFromOwlhold");
    resumeTrip();
    assert(g.p.xp == 1974 && g.p.gold == 44 && g.p.outfit == MOSSCLOAK && g.p.area == HOME &&
           (g.p.hold & OWL_BADGE) && !(g.p.hold & SENT_GOODNIGHT) && valid(&g.p));
    go(0, -3);
    use(LEAVE);
    int xp = g.p.xp;
    marchWalk(true);
    reached(Q_WATERBELL);
    assert(samePages(finishedStories(&g.p), firstPages(Q_TRACKS)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TRACKS &&
           withCase(g.index.missing, joinPages(onePage(Q_TRACKS), onePage(Q_KEEPER))));
    mark("allThirtyEight");
    press(B);
    press(X);
    // One last thing between the pages, and it's drawn in crayon.
    assert(g.page == BOOK && g.hint == 2 && loosePage(&g.p));
    press(B);
    assert(g.page == PLAY);
    // Take the news to three people who knew Osier or the bell.
    static const struct {
        int who;
        const char *ask, *frame;
    } news[] = {{JORY, "old river bell", "sevenGotOut"},
                {BESS, "bell you rode in", "jamPrint"},
                {KEEPER, "filed the name off", "insideTheRim"}};
    for (int i = 0; i < COUNT(news); i++) {
        visitReader(news[i].who, NULL);
        greetReader(news[i].who, NULL);
        // His river story comes before what became of its bell.
        if (news[i].who == JORY)
            askReader("The roll only names seven.", NULL);
        askReader(news[i].ask, news[i].frame);
        press(B);
        if (g.page == TALK)
            press(B);
    }
    findCottage("homeFromMarch");
    resumeTrip();
    int round = g.p.march & WALKED_ROUND ? 24 : 0;
    assert(g.p.xp == xp + 72 + round && g.p.gold == 44 && g.p.outfit == MOSSCLOAK &&
           g.p.area == HOME && (g.p.march & CARRIED_WORD) && valid(&g.p));
    go(0, -3);
    use(LEAVE);
    xp = g.p.xp;
    roadsideWalk(true);
    reached(Q_TRACKS);
    assert(samePages(finishedStories(&g.p), firstPages(Q_KEEPER)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_KEEPER &&
           withCase(g.index.missing, onePage(Q_KEEPER)));
    mark("allThirtyNine");
    press(B);
    press(X);
    // The last loose page smells of river.
    assert(g.page == BOOK && g.hint == 2 && loosePage(&g.p));
    press(B);
    assert(g.page == PLAY);
    go(3, -6);
    go(0, -11.8f);
    use(HOLD_OUT);
    visitReader(KEEPER, NULL);
    greetReader(KEEPER, NULL);
    press(B);
    if (g.page == TALK)
        press(B);
    findCottage("homeFromTheRoad");
    resumeTrip();
    assert(g.p.xp == xp + 90 && g.p.gold == 44 && g.p.outfit == WARDEN_SASH && g.p.area == HOME &&
           (g.p.tracks & JUNIOR) && !(g.p.tracks & HUNG_LOW) && valid(&g.p));
    go(0, -3);
    use(LEAVE);
    xp = g.p.xp;
    keeperWalk(false, true);
    reached(Q_KEEPER);
    assert(samePages(finishedStories(&g.p), firstPages(Q_EMBER)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_EMBER &&
           withCase(g.index.missing, onePage(Q_EMBER)));
    mark("allForty");
    press(B);
    press(X);
    // One loose page is still warm.
    assert(g.page == BOOK && g.hint == 2 && loosePage(&g.p));
    press(B);
    assert(g.page == PLAY);
    visitReader(KEEPER, NULL);
    greetReader(KEEPER, NULL);
    press(B);
    if (g.page == TALK)
        press(B);
    findCottage("homeFromTheChoir");
    resumeTrip();
    assert(g.p.xp == xp + 90 && g.p.gold == 44 && g.p.outfit == FERRY_COAT && g.p.area == HOME &&
           (g.p.choir & BELL_STAYS) && !g.p.crypt && valid(&g.p));
    go(0, -3);
    use(LEAVE);
    xp = g.p.xp;
    emberWalk();
    reached(Q_EMBER);
    assert(samePages(finishedStories(&g.p), firstPages(Q_DEEP)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_DEEP && withCase(g.index.missing, onePage(Q_DEEP)));
    press(B);
    press(X);
    // One very small notice, in blue wool.
    assert(g.page == BOOK && g.hint == 2 && loosePage(&g.p));
    press(B);
    assert(g.page == PLAY);
    deepWalk();
    reached(Q_DEEP);
    assert(samePages(finishedStories(&g.p), firstPages(Q_COAST)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_COAST && withCase(g.index.missing, onePage(Q_COAST)));
    press(B);
    press(X);
    // The last page has sand on it.
    assert(g.page == BOOK && g.hint == 2 && loosePage(&g.p));
    press(B);
    assert(g.page == PLAY);
    travelTo(PILLOW_DOOR);
    use(PILLOW_DOOR);
    coastWalk();
    reached(Q_COAST);
    assert(samePages(finishedStories(&g.p), firstPages(Q_CITY)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_CITY && withCase(g.index.missing, onePage(Q_CITY)));
    press(B);
    press(X);
    // The last page is in very big pencil.
    assert(g.page == BOOK && g.hint == 2 && loosePage(&g.p));
    press(B);
    assert(g.page == PLAY);
    cityWalk();
    reached(Q_CITY);
    assert(samePages(finishedStories(&g.p), firstPages(Q_MEETING)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_MEETING && withCase(g.index.missing, onePage(Q_MEETING)));
    press(B);
    press(X);
    // A very neat one, this time.
    assert(g.page == BOOK && g.hint == 2 && loosePage(&g.p));
    press(B);
    assert(g.page == PLAY);
    meetingWalk(false);
    reached(Q_MEETING);
    assert(samePages(finishedStories(&g.p), firstPages(Q_STARS)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_STARS && withCase(g.index.missing, onePage(Q_STARS)));
    mark("allFortyFive");
    press(B);
    press(X);
    // And one more, with frost on it.
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "no stars in"));
    press(B);
    assert(g.page == PLAY);
    resumeTrip();
    visitReader(YARA, NULL);
    greetReader(YARA, NULL);
    askReader("warm crack", NULL);
    press(B);
    if (g.page == TALK)
        press(B);
    visitReader(KEEPER, NULL);
    greetReader(KEEPER, NULL);
    press(B);
    if (g.page == TALK)
        press(B);
    visitReader(SAGE, NULL);
    greetReader(SAGE, NULL);
    askReader("under the mine", NULL);
    press(B);
    if (g.page == TALK)
        press(B);
    findCottage("homeFromTheMeeting");
    resumeTrip();
    assert(g.p.xp == xp + 550 + 2 * newsHeard(&g.p) && g.p.gold == 44 && g.p.outfit == DAWN_COAT && (g.p.table & RANG_HOME) && !(g.p.table & READ_WINTER) && (g.p.city & TOLD_QUILL) && !(g.p.city & READ_ARMORY) && (g.p.coast & TOLD_MARRAM) && !(g.p.coast & READ_LOOK) && (g.p.deep & TOLD_NOD) && !(g.p.deep & READ_UNLIT) && g.p.area == HOME &&
           (g.p.ember & TOLD_ONDRA) && !(g.p.ember & READ_WORKINGS) && valid(&g.p));
    go(0, -3);
    use(LEAVE);
    starsWalk();
    reached(Q_STARS);
    assert(samePages(finishedStories(&g.p), firstPages(Q_TEAPOT)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TEAPOT && withCase(g.index.missing, onePage(Q_TEAPOT)));
    mark("allFortySix");
    press(B);
    press(X);
    // And one that won't lie flat.
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "my house"));
    press(B);
    assert(g.page == PLAY);
    teapotWalk();
    reached(Q_TEAPOT);
    assert(samePages(finishedStories(&g.p), firstPages(Q_WAVE)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_WAVE && withCase(g.index.missing, onePage(Q_WAVE)));
    press(B);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "a towel"));
    press(B);
    assert(g.page == PLAY);
    seaWalk();
    reached(Q_WAVE);
    assert(samePages(finishedStories(&g.p), firstPages(Q_PLAY)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_PLAY && withCase(g.index.missing, onePage(Q_PLAY)));
    mark("allFortyEight");
    press(B);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "a snack"));
    press(B);
    assert(g.page == PLAY);
    playWalk();
    reached(Q_PLAY);
    assert(samePages(finishedStories(&g.p), firstPages(Q_TOPSY)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TOPSY && withCase(g.index.missing, onePage(Q_TOPSY)));
    mark("allFortyNine");
    press(B);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "stand on your head"));
    press(B);
    assert(g.page == PLAY);
    topsyWalk();
    reached(Q_TOPSY);
    assert(samePages(finishedStories(&g.p), firstPages(Q_UM)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_UM && withCase(g.index.missing, onePage(Q_UM)));
    mark("allFifty");
    press(B);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "nothing on it"));
    press(B);
    assert(g.page == PLAY);
    umWalk(false);
    reached(Q_UM);
    assert(samePages(finishedStories(&g.p), firstPages(Q_SKYFUL)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_SKYFUL && withCase(g.index.missing, onePage(Q_SKYFUL)));
    mark("allFiftyOne");
    press(B);
    press(X);
    assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "nine small holes"));
    press(B);
    assert(g.page == PLAY);
    skyfulWalk();
    reached(Q_SKYFUL);
    assert(samePages(finishedStories(&g.p), firstPages(Q_POST)) && !postOpen(&g.p)); // Nobody's had any lessons
    backWithRime();
    ringFor(MAP_VALE);
    hillWalk();
    assert(postOpen(&g.p) && withCase(pendingStories(&g.p), onePage(Q_POST)));
    oldRoadWalk();
    reached(Q_POST);
    assert(samePages(finishedStories(&g.p), firstPages(Q_WARM)) && withCase(pendingStories(&g.p), onePage(Q_WARM)));
    warmWalk();
    reached(Q_WARM);
    assert(samePages(finishedStories(&g.p), firstPages(Q_KINDS)) && withCase(pendingStories(&g.p), onePage(Q_KINDS)));
    kindWalk();
    reached(Q_KINDS);
    assert(samePages(finishedStories(&g.p), firstPages(Q_WINDS)) && withCase(pendingStories(&g.p), onePage(Q_WINDS)));
    wingsWalk();
    reached(Q_WINDS);
    StoryPages both = onePage(Q_PEAK);
    addPage(&both, Q_CROSS);
    assert(samePages(finishedStories(&g.p), firstPages(Q_PEAK)) && withCase(pendingStories(&g.p), both));
    crossWalk();
    reached(Q_CROSS);
    assert(withCase(pendingStories(&g.p), onePage(Q_PEAK)));
    peakWalk();
    reached(Q_PEAK);
    both = onePage(Q_ROOST);
    addPage(&both, Q_NIGHT);
    assert(withCase(pendingStories(&g.p), both));
    roostWalk();
    reached(Q_ROOST);
    assert(withCase(pendingStories(&g.p), onePage(Q_NIGHT)));
    mailWalk(false);
    reached(Q_NIGHT);
    assert(withCase(pendingStories(&g.p), onePage(Q_MINUTE)));
    caseWalk(false);
    reached(Q_CASE);
    assert(withArch(pendingStories(&g.p), withoutPages(firstPages(Q_VOYAGE+1), firstPages(Q_MINUTE))));
    ringFor(MAP_CITY);
    westWalk(false);
    reached(Q_MINUTE);
    assert(withArch(pendingStories(&g.p), withoutPages(firstPages(Q_VOYAGE+1), firstPages(Q_TRIALS))));
    ringFor(MAP_OWLHOLD);
    yardWalk(false);
    reached(Q_TRIALS);
    ringFor(MAP_VALE);
    assert(withArch(pendingStories(&g.p), withoutPages(firstPages(Q_VOYAGE+1), firstPages(Q_POCKETS))));
    pocketsWalk(false);
    reached(Q_POCKETS);
    assert(withArch(pendingStories(&g.p), withoutPages(firstPages(Q_VOYAGE+1), firstPages(Q_THIRD))));
    thirdWalk(false);
    reached(Q_THIRD);
    assert(withArch(pendingStories(&g.p), withoutPages(firstPages(Q_VOYAGE+1), firstPages(Q_CURTAIN))));
    curtainWalk(false);
    reached(Q_CURTAIN);
    assert(withArch(pendingStories(&g.p), withoutPages(firstPages(Q_VOYAGE+1), firstPages(Q_SCHOOL))));
    millraceWalk(false);
    reached(Q_SCHOOL);
    assert(withArch(pendingStories(&g.p), withoutPages(firstPages(Q_VOYAGE+1),firstPages(Q_HAMMER))));
    hammerWalk(false);
    reached(Q_HAMMER);
    assert(withArch(pendingStories(&g.p),joinPages(onePage(Q_THURSDAY),onePage(Q_VOYAGE))));
    // The walk from the sea takes us into a new morning. Keep the old
    // stopping point as well as checking the next guest after the fair.
    assert(g.p.sunrises == 16 && roostGuest(&g.p) == KIND_RUSTY && !roostTray(&g.p));
    int xpByTheNet = g.p.xp;
    thursdayWalk(false);
    assert((g.p.hop & BROUGHT_ONE) && g.p.xp == xpByTheNet + 25 + 5 + 65);
    assert(g.p.sunrises == 17 && roostGuest(&g.p) == KIND_FIZZ && !roostTray(&g.p));
    reached(Q_THURSDAY);
    assert(samePages(finishedStories(&g.p), firstPages(Q_THURSDAY+1)));
    assert(withArch(pendingStories(&g.p), onePage(Q_VOYAGE)));
    assert(g.p.xp == 9947 && g.p.gold == 1026);
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_THURSDAY+1);
    mark("allSixtyNine");
    press(B);
    press(B);
    assert(g.page == PLAY);
    shipWalk(false);
    reached(Q_VOYAGE);
    assert(g.p.xp == 10052 && g.p.gold == 1026);
    assert(samePages(finishedStories(&g.p), firstPages(Q_TALLRAIN)));
    assert(withArch(pendingStories(&g.p), onePage(Q_TALLRAIN)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TALLRAIN &&
           withArch(g.index.missing,onePage(Q_TALLRAIN)));
    mark("allSeventy");
    press(B);
    press(B);
    tallrainWalk(false);
    reached(Q_TALLRAIN);
    assert(g.p.xp == 10167 && g.p.gold == 1026-pitchCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_SUNDRIFT)));
    assert(withArch(pendingStories(&g.p), onePage(Q_SUNDRIFT)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_SUNDRIFT &&
           withArch(g.index.missing, onePage(Q_SUNDRIFT)));
    mark("allSeventyOne");
    press(B);
    press(B);
    gardenWalk(true);
    reached(Q_SUNDRIFT);
    assert(g.p.xp == 10287 && g.p.gold == 1026-pitchCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_TRESTLE)));
    assert(withArch(pendingStories(&g.p), onePage(Q_TRESTLE)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TRESTLE &&
           withArch(g.index.missing, onePage(Q_TRESTLE)));
    mark("allSeventyTwo");
    press(B);
    press(B);
    quayWalk(true);
    reached(Q_TRESTLE);
    assert(g.p.xp == 10412 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_FARSTEP)));
    assert(withArch(pendingStories(&g.p), onePage(Q_FARSTEP)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_FARSTEP &&
           withArch(g.index.missing, onePage(Q_FARSTEP)));
    mark("allSeventyThree");
    press(B);
    press(B);
    assert((g.p.hop & BROUGHT_ONE) && g.p.sunrises == 17 && roostGuest(&g.p) == KIND_FIZZ);
    farstepWalk(true);
    assert(!(g.p.hop & BROUGHT_ONE) && g.p.sunrises == 18 && roostGuest(&g.p) == KIND_SLEET);
    reached(Q_FARSTEP);
    assert(g.p.xp == 10567 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_SLEEVE)));
    assert(withArch(pendingStories(&g.p), onePage(Q_SLEEVE)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_SLEEVE &&
           withArch(g.index.missing, onePage(Q_SLEEVE)));
    mark("allSeventyFour");
    press(B);
    press(B);
    sleeveWalk(true);
    reached(Q_SLEEVE);
    assert(g.p.xp == 10722 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_SUPPER)));
    assert(withArch(pendingStories(&g.p), onePage(Q_SUPPER)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_SUPPER &&
           withArch(g.index.missing, onePage(Q_SUPPER)));
    mark("allSeventyFive");
    press(B);
    press(B);
    // Which of the two a present by the road is goes by the minute
    assert(g.p.glass + g.p.herbs == 13 && !g.p.tea);
    pearWalk(true);
    const int carriedGlass = g.p.glass;
    reached(Q_SUPPER);
    assert((g.p.hop & BROUGHT_ONE) && g.p.xp == 10847 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_ASHBANK)));
    assert(withWheel(pendingStories(&g.p), onePage(Q_ASHBANK)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_ASHBANK &&
           withWheel(g.index.missing,onePage(Q_ASHBANK)));
    mark("allSeventySix");
    press(B);
    press(B);
    breadWalk(true);
    reached(Q_ASHBANK);
    assert(g.p.xp == 10987 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_BELLOWS)));
    assert(withWheel(pendingStories(&g.p), onePage(Q_BELLOWS)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_BELLOWS &&
           withWheel(g.index.missing,onePage(Q_BELLOWS)));
    mark("allSeventySeven");
    press(B);
    press(B);
    greyWalkTest(true);
    reached(Q_BELLOWS);
    assert(g.p.xp == 11152 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_DEBT)));
    assert(withWheel(pendingStories(&g.p), onePage(Q_DEBT)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_DEBT &&
           withWheel(g.index.missing,onePage(Q_DEBT)));
    mark("allSeventyEight");
    press(B);
    press(B);
    hearingWalk(true);
    reached(Q_DEBT);
    assert(g.p.xp == 11287 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_FURNACE)));
    assert(withWheel(pendingStories(&g.p), onePage(Q_FURNACE)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_FURNACE &&
           withWheel(g.index.missing,onePage(Q_FURNACE)));
    mark("allSeventyNine");
    press(B);
    press(B);
    worksWalk(OPEN_SEAM);
    reached(Q_FURNACE);
    assert(g.p.xp == 11422 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_AUDIENCE)));
    assert(withWheel(pendingStories(&g.p), onePage(Q_AUDIENCE)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_AUDIENCE &&
           withWheel(g.index.missing,onePage(Q_AUDIENCE)));
    mark("allEighty");
    press(B);
    press(B);
    hearVeska(true);
    reached(Q_AUDIENCE);
    assert(g.p.xp == 11557 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_WINTER)));
    assert(withWheel(pendingStories(&g.p), onePage(Q_WINTER)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_WINTER &&
           withWheel(g.index.missing,onePage(Q_WINTER)));
    mark("allEightyOne");
    press(B);
    press(B);
    palaceWalk(true);
    reached(Q_WINTER);
    assert(g.p.xp == 11742 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_WATCHFIRE)));
    assert(withWheel(pendingStories(&g.p), onePage(Q_WATCHFIRE)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_WATCHFIRE &&
           withWheel(g.index.missing,onePage(Q_WATCHFIRE)));
    mark("allEightyTwo");
    press(B);
    press(B);
    practiceWalk(true);
    reached(Q_WATCHFIRE);
    assert(g.p.xp == 11887 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_WHEEL)));
    assert(withGate(pendingStories(&g.p), onePage(Q_WHEEL)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_WHEEL &&
           withGate(g.index.missing, onePage(Q_WHEEL)));
    mark("allEightyThree");
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads && g.index.count == sidesOpen(&g.p) + 6 && caseNotice() == 6);
    for (int j = 0; j < g.index.count && g.index.ids[g.index.cursor] != Q_WHEEL; j++)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_WHEEL);
    mark("bucketBill");
    press(X);
    assert(g.page == PLAY && hasLead(&g.p, Q_WHEEL) && g.p.tracked == Q_WHEEL && !g.pin);
    wheelWalk(true);
    reached(Q_WHEEL);
    assert(g.p.xp == 11957 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_LID)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_LID &&
           withGate(g.index.missing, onePage(Q_LID)));
    mark("allEightyFour");
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads && g.index.count == sidesOpen(&g.p) + 6 && caseNotice() == 6);
    for (int j = 0; j < g.index.count && g.index.ids[g.index.cursor] != Q_LID; j++)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_LID);
    mark("supperBill");
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_LID && hasLead(&g.p, Q_LID) && !g.pin);
    settingWalk(true);
    reached(Q_LID);
    assert(g.p.xp == 12012 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_TEETH)));
    assert(withCup(pendingStories(&g.p), onePage(Q_TEETH)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TEETH &&
           withCup(g.index.missing, onePage(Q_TEETH)));
    mark("allEightyFive");
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads && g.index.count == sidesOpen(&g.p) + 5 && caseNotice() == 5);
    for (int j = 0; j < g.index.count && g.index.ids[g.index.cursor] != Q_TEETH; j++)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_TEETH);
    mark("loudNight");
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_TEETH && hasLead(&g.p, Q_TEETH) && !g.pin);
    patrolWalk(true);
    reached(Q_TEETH);
    assert(g.p.xp == 12082 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_DRIVER)));
    assert(withAddress(pendingStories(&g.p), onePage(Q_DRIVER)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_DRIVER &&
           withAddress(g.index.missing, onePage(Q_DRIVER)));
    mark("allEightySix");
    press(B);
    press(B);
    assert(g.page == PLAY);
    resumeTrip();
    oldPortrait();
    driverWalk(true);
    reached(Q_DRIVER);
    assert(g.p.xp == 12252 && g.p.gold == 1026-pitchCost(&g.p)-ribbonCost(&g.p));
    assert(samePages(finishedStories(&g.p), firstPages(Q_ADDRESS)));
    assert(withButton(pendingStories(&g.p), onePage(Q_ADDRESS)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_ADDRESS &&
           withButton(g.index.missing, onePage(Q_ADDRESS)));
    mark("allEightySeven");
    press(B);
    press(B);
    assert(g.page == PLAY);
    resumeTrip();
    assert(g.p.glass == carriedGlass && !g.p.tea);
    parcelWalk(true, true);
    assert(g.p.glass == carriedGlass - 1 && g.p.tea == 1);
    reached(Q_ADDRESS);
    assert(g.p.xp == 12372 && g.p.gold == 1026 - pitchCost(&g.p) - ribbonCost(&g.p) + 10 - 6);
    assert(samePages(finishedStories(&g.p), firstPages(Q_BUTTON)));
    assert(withCart(pendingStories(&g.p), onePage(Q_BUTTON)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_BUTTON &&
           withCart(g.index.missing, onePage(Q_BUTTON)));
    mark("allEightyEight");
    press(B);
    press(B);
    assert(g.page == PLAY);
    resumeTrip();
    buttonWalk(true);
    reached(Q_BUTTON);
    newPupils();
    assert(g.p.xp == 12452 && g.p.gold == 1026 - pitchCost(&g.p) - ribbonCost(&g.p) + 10 - 6);
    assert(samePages(finishedStories(&g.p), firstPages(Q_LAST_CART)));
    assert(samePages(pendingStories(&g.p), onePage(Q_LAST_CART)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_LAST_CART &&
           samePages(g.index.missing, onePage(Q_LAST_CART)));
    mark("allEightyNine");
    // Forty town jobs can still be offered beside the one missing story.
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads && caseNotice() == 1 &&
           g.index.count == sidesOpen(&g.p) + 1 && g.p.tracked == Q_BUTTON);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_LAST_CART);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_LAST_CART);
    resumeTrip();
    shelterWalk(true);
    reached(Q_LAST_CART);
    assert(g.p.xp == 12622 && g.p.gold == 1026 - pitchCost(&g.p) - ribbonCost(&g.p) + 10 - 6);
    assert(samePages(finishedStories(&g.p), firstPages(Q_RUFUS)));
    assert(samePages(pendingStories(&g.p), onePage(Q_RUFUS)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_RUFUS &&
           samePages(g.index.missing, onePage(Q_RUFUS)));
    mark("allNinety");
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads && caseNotice() == 1 &&
           g.index.count == sidesOpen(&g.p) + 1 && g.p.tracked == Q_LAST_CART);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_RUFUS);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_RUFUS);
    resumeTrip();
    lampsWalk(true);
    reached(Q_RUFUS);
    assert(g.p.xp == 12682 && g.p.gold == 1026 - pitchCost(&g.p) - ribbonCost(&g.p) + 10 - 6);
    assert(samePages(finishedStories(&g.p), firstPages(Q_TURN)));
    assert(samePages(pendingStories(&g.p), onePage(Q_TURN)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_TURN &&
           samePages(g.index.missing, onePage(Q_TURN)));
    mark("allNinetyOne");
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads && caseNotice() == 1 &&
           g.index.count == sidesOpen(&g.p) + 1 && g.p.tracked == Q_RUFUS);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_TURN);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_TURN);
    resumeTrip();
    surveyWalk(true);
    reached(Q_TURN);
    assert(g.p.xp == 12762 && g.p.gold == 1026 - pitchCost(&g.p) - ribbonCost(&g.p) + 10 - 6);
    assert(samePages(finishedStories(&g.p), firstPages(Q_POSTSCRIPT)));
    assert(samePages(pendingStories(&g.p), onePage(Q_POSTSCRIPT)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_POSTSCRIPT &&
           samePages(g.index.missing, onePage(Q_POSTSCRIPT)));
    mark("allNinetyTwo");
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads && caseNotice() == 1 &&
           g.index.count == sidesOpen(&g.p) + 1 && g.p.tracked == Q_TURN);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_POSTSCRIPT);
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_POSTSCRIPT);
    resumeTrip();
    lettersWalk(false, true);
    reached(Q_POSTSCRIPT);
    assert(g.p.xp == 12852 && g.p.gold == 1026 - pitchCost(&g.p) - ribbonCost(&g.p) + 10 - 6);
    assert(samePages(finishedStories(&g.p), firstPages(QUEST_COUNT)));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == QUEST_COUNT && !anyPages(g.index.missing));
    mark("allNinetyThree");
    press(B);
    press(X);
    assert(g.page == PLAY && strstr(g.msg, "All quests complete"));
    resumeTrip();
    assert(verifyRun(&g, "beforeHome"));
    completeBook();
    distantBell();
    lampsAtHome();
    afterBreakfast();
    olderHands();
}

int primedPipe(int side) { // Set so that the water gets through
    int code = 0;
    for (int i = 0; i < 36 && !sendWater(side, code).opens; i++) {
        int k = advice(side, code);
        assert(k >= 0);
        code = turnPipe(code, k);
    }
    assert(sendWater(side, code).opens);
    return code;
}

// Unit fixtures at three decision points. The route above independently
// earns both fires, the crown and all prerequisites on foot and in flight.
static void threeKeepsakes(int a, int b, int c) {
    Game t = {.page = PLAY,
              .p = {.hp = 90,
                    .mill = MET_ORLA | WEST_FLOW | EAST_FLOW | REVERSED | COUNTED,
                    .westPipe = primedPipe(0),
                    .eastPipe = primedPipe(1),
                    .ledger = MET_NIM | WEIGHED,
                    .weights = 1 | (2 << 2),
                    .windows = EVERY_DOOR,
                    .snow = MET_YARA | WOKE_RIME | RANG_GONG,
                    .suns = SUNS_ALL,
                    .sent = ALL_SENT}};
    Save *p = &t.p;
    int order[] = {a, b, c};
    for (int i = 0; i < 3; i++) {
        t.page = PLAY;
        p->altitude = 0;
        if (order[i] == GOLD_BAND) {
            p->area = LEDGER;
            p->x = 0;
            p->z = 10.86f;
            assert(valid(p));
            interact(&t, DIADEM);
            assert(!!p->firstFire == !!strstr(t.msg, "Rime's"));
            assert(!!p->secondFire == !!strstr(t.msg, "Wick's"));
            assert(!!strstr(t.msg, "Two windows") == !!(p->firstFire && p->secondFire));
            interact(&t, DIADEM);
            assert(strstr(t.msg, "velvet"));
        } else if (order[i] == SNOW_SEAL) {
            p->area = KITE_SEA;
            SkyPoint point = perches[SKY_HEARTH].sky;
            p->x = point.x;
            p->z = point.z;
            p->altitude = point.y * 1000;
            assert(valid(p));
            checkMail(&t, false);
            assert(p->firstFire && !!strstr(firstLightStory(p), "singing") == !!p->secondFire);
            checkMail(&t, false);
        } else {
            p->area = BLACKROOT;
            p->x = -25;
            p->z = 15;
            assert(valid(p));
            interact(&t, WICK);
            assert(!!p->firstFire == !!strstr(t.msg, "Rime's"));
            interact(&t, WICK);
        }
        assert(valid(p) && kept(p, order[i]) && keepsakes(p) == i + 1);
        if (p->ledger & KEYSTONE) {
            const char *nim = countHours(&t, NIM);
            int n = p->firstFire + p->secondFire;
            assert(strstr(nim, n == 2 ? "Two lights" : n ? "One light" : "Five lights"));
        }
        t.page = BOOK;
        t.bookTab = SKILLS;
        t.pin = 1;
        int clock = p->clock;
        step(&t, (Cmd){.hit = Y});
        assert(t.page == KEEPSAKES);
        int first = t.row;
        int visited = 0;
        for (int j = 0; j <= i; j++) {
            assert(kept(p, t.row) && !(visited & (1 << t.row)));
            visited |= 1 << t.row;
            assert(*keepsakeStory(&t) && keepsakeLead(&t) < journalCount(p));
            step(&t, (Cmd){.hit = LEFT});
        }
        assert(t.row == first && t.pin == 1 && p->clock == clock);
        step(&t, (Cmd){.hit = B | A});
        assert(t.page == BOOK && t.bookTab == SKILLS && t.hint == 0 && t.pin == 1);
    }
    assert(p->xp == 115 && p->gold == 18 && valid(p));
    p->area = BLACKROOT;
    p->altitude = 0;
    p->x = -25;
    p->z = 15;
    p->petals = SUN_FLOWER;
    for (int i = 0; i < 4; i++) {
        t.page = FOX_REPLY;
        t.row = i / 2;
        t.save = 0;
        step(&t, (Cmd){.hit = A});
        assert(t.page == TALK && p->skyInk == 1 && wingInk(p) == 1 + i / 2 && p->xp == 140);
        assert(strstr(t.msg, foxAnswer(p->skyInk)) &&
               !strcmp(questStory(&t, Q_PETALS), foxAnswer(p->skyInk)));
        assert(!!t.save == !(i % 2) && !!strstr(t.msg, "kept") == !!(i % 2));
    }
    assert(valid(p));
}

void keepsakeChecks(void) {
    for (int a = 0; a < 3; a++)
        for (int b = 0; b < 3; b++)
            if (a != b)
                threeKeepsakes(a, b, 3 - a - b);
    Save traveler = {.hp = 80,
                     .sunhart = MET_AMA | FED_ROWAN | COURIER,
                     .apples = 7,
                     .z = -20,
                     .riding = 1,
                     .tracked = Q_WILD};
    Game t = {0};
    assert(valid(&traveler));
    resume(&t, traveler);
    assert(t.p.riding && goal(&t)->site == WILD_TARGET && strstr(goal(&t)->goal, "Dismount"));
    step(&t, (Cmd){.hit = B});
    assert(!t.p.riding && !t.dodge && strstr(goal(&t)->goal, "Sketch"));
    t.page = BOOK;
    t.bookTab = SKILLS;
    step(&t, (Cmd){.hit = Y});
    assert(t.page == BOOK && !keepsakes(&t.p));
    puts("PASS six crown and fire orders, Nim, Wick, Fox's two replies, repeats and mounted sketch "
         "hints");
}

static void buyInto(int trade, int keeper) {
    look(sites[keeper].x, sites[keeper].z + 1, .1f);
    for (int news = 0; g.page != SWEET_COUNTER && news < 6; news++) // Everything that's happened first, once each
        use(keeper);
    press(UP);
    press(UP);
    assert(g.page == SWEET_COUNTER && g.row == SWEETS && g.household.trade == trade);
    int gold = g.p.gold, n = tradeShare(&g.p, trade);
    press(A);
    assert(g.household.sure && g.p.gold == gold);
    press(A);
    assert(tradeShare(&g.p, trade) == n + 1 && g.p.gold == gold - counters[trade].parts[n].price);
    press(B);
}
static void atIris(void) {
    strollTo(AMBER_WAGON);
    use(AMBER_WAGON);
    assert(g.page == WAYBILL && g.deskBook.tab == ACCOUNTS);
}
// Two shops in two towns, bought with coins from ninety-three stories. The
// second is by the sea, so that's where the walk would have been.
void jarsAfterBreakfast(void) {
    Save back;
    assert(load(0, &back) == SLOT_READY && back.area == SNUG && valid(&back));
    leaveBreakfast(&back);
    strollTo(HOUSE_DOOR + SWEET_HOUSE);
    use(HOUSE_DOOR + SWEET_HOUSE);
    assert(g.p.area == SWEET_SHOP);
    go(0, -.3f);
    buyInto(SWEET_TRADE, DILLY);
    buyInto(SWEET_TRADE, DILLY); // The toffee machine
    leaveHouse(SWEET_HOUSE);
    atIris();
    assert(!roundOffered(&g.p) && otherJars(&g.p, NULL) == 1);
    press(X); // One jar isn't worth anybody's walk
    assert(!g.deskBook.review);
    press(LEFT);
    for (int i = 1; i < RUNS; i++)
        press(DOWN);
    press(A);
    press(RIGHT);
    press(A);
    assert(g.page == PLAY && nearbySign(&g) == coachStop(RUNS - 1));
    strollTo(CALL_DOOR + SECOND_BOWL);
    use(CALL_DOOR + SECOND_BOWL);
    go(0, 0);
    buyInto(BOWL_TRADE, BRIM);
    go(1.6f, -.8f);
    go(0, -2.9f);
    look(0, -4.2f, .1f);
    use(CALL_OUT + SECOND_BOWL);
    // Back up to the sign, and home on a free seat
    const Sign *sign = signs + coachStop(RUNS - 1);
    trailTo(sign->x, sign->z + .8f);
    assert(nearbySign(&g) == coachStop(RUNS - 1));
    look(sign->x, sign->z, .1f);
    press(A);
    assert(g.page == SIGNPOST);
    press(Y);
    assert(g.deskBook.review == HOMEWARD);
    press(RIGHT);
    press(A);
    assert(g.page == PLAY && nearest(&g) == AMBER_WAGON);
    use(AMBER_WAGON);
    assert(roundOffered(&g.p) && otherJars(&g.p, NULL) == 2);
    mark("pennyWantsAJob");
    int gold = g.p.gold, till = g.p.till;
    press(X);
    assert(g.deskBook.review == HIRE_ROUND);
    mark("pennysRound");
    press(A); // Not yet is already chosen
    assert(!g.deskBook.review && g.p.gold == gold && !(g.p.dispatch & PENNY_ROUND));
    press(X);
    press(RIGHT);
    press(A);
    assert(g.p.gold == gold - ROUND_PRICE && g.p.dispatch & PENNY_ROUND && g.p.till == till);
    mark("herOwnBasket");
    // Out for a walk, until there's something in a jar somewhere else
    press(B);
    int full;
    for (int lap = 0; otherJars(&g.p, &full) && !full && lap < 40; lap++) {
        strollTo(HOUSE_DOOR + SWEET_HOUSE);
        strollTo(AMBER_WAGON);
    }
    atIris();
    mark("besideTheWagon");
    int jars;
    int wagon = g.p.till / DAY_TICKS;
    otherJars(&g.p, &jars);
    assert(jars > 0);
    gold = g.p.gold;
    press(A);
    assert(g.p.gold == gold + wagon + jars && !business(&g.p, WAGON_TRADE).waiting && !business(&g.p, FIRST_SHOP).waiting);
    mark("notOneBiteMark");
    press(X);
    assert(!g.deskBook.review); // Once is enough
    press(B);
    resumeTrip();
    assert(g.p.dispatch & PENNY_ROUND && g.p.gold == gold + wagon + jars && valid(&g.p));
    assert(samePages(finishedStories(&g.p), finishedStories(&back)));
    printf("PASS two shares by the sea and at home, one beetle hired once, %d coins from the wagon and %d from the jars\n", wagon, jars);
}
