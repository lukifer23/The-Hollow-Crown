#include "conversations.h"
#include "pilot.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// Five chairs, one more, three true things and a rope. Walked with buttons,
// then counted.
static void lookAt(float x, float z, const char *frame) {
    look(x, z, .08f);
    pauseSteps(30);
    mark(frame);
}
static void hears(int site, const char *word, const char *frame) {
    travelTo(site);
    signSays(site, word, frame);
    resumeTrip();
}
static void through(int site, int area) {
    travelTo(site);
    use(site);
    assert(g.p.area == area && valid(&g.p) && !solid(area, g.p.x, g.p.z, .31f));
    pauseSteps(20);
}
static void takeLead(void) {
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_MEETING; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_MEETING);
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == Q_MEETING && !g.p.table);
}
// Wherever the ending left you, the raft is only as far as the tide.
static void backToTheCity(void) {
    if (g.p.area == GLASS_COAST) {
        if (g.p.coast & SEA_OUT) {
            travelTo(BEACH_SHELL);
            use(BEACH_SHELL);
            pauseSteps(TIDE_TURN + 10);
        }
        through(CITY_RAFT, KINGS_REST);
    }
    if (g.p.area == KINGS_REST)
        through(PALACE_DOOR, LONG_HALL);
    assert(g.p.area == LONG_HALL);
}
static void sayYes(int site, const char *word, unsigned fact, const char *frame) {
    assert(!(g.p.table & fact) && goal(&g)->site == site);
    hears(site, word, frame);
    assert((g.p.table & fact) == fact);
}
static void readItAgain(void) {
    press(START);
    press(Y);
    press(LEFT);
    assert(g.page == RECAP && g.row > 0);
    mark("homeBookmark");
    int row = g.row, pin = g.pin;
    int ticks = g.travels.ticks;
    Save before;
    memcpy(&before, &g.p, sizeof before);
    press(X);
    assert(g.page == FINALE && !g.row && g.endingFrom == row + 1);
    press(A);
    mark("homeHours");
    press(B);
    press(B);
    assert(g.page == RECAP && g.row == row && !g.endingFrom);
    press(X);
    for (int i = 0; i < FINALE_PAGES; i++) {
        assert(g.page == FINALE && g.row == i);
        if (i == 3)
            mark("homeMeanwhile");
        press(A);
    }
    assert(g.page == RECAP && !g.endingFrom && g.row == row && g.pin == pin);
    // Like other books the panels count toward simulated time at the
    // desk. Eleven presses from an aligned mark, two ticks per press.
    int elapsed = ticks + 2 * (5 + FINALE_PAGES);
    assert(g.travels.ticks == elapsed % 60);
    before.travels[LEDGER_SECONDS] += elapsed / 60;
    assert(!memcmp(&g.p, &before, sizeof before));
    press(B);
    press(B);
    assert(g.page == PLAY);
}
void meetingWalk(bool share) {
    int xp = g.p.xp, gold = g.p.gold;
    takeLead();
    backToTheCity();
    sayYes(QUILL, "Where will they sit", ASKED_CHAIRS, "whereWillTheySit");
    travelTo(ROUND_DOOR);
    assert(goal(&g)->site == ROUND_DOOR);
    lookAt(-8.6f, 18, "doorByTheCurtain");
    through(ROUND_DOOR, ROUND_ROOM);
    assert(g.p.table & ENTERED_ROUND);
    assert(goal(&g)->site == ROUND_OUT && strstr(mapGoal(&g), "guests"));
    assert(strstr(hintFor(&g, Q_MEETING), "square"));
    trailTo(0, -7);
    lookAt(0, 1, "roundRoom");
    hears(ROUND_WORDS, "MOVE THE TABLE", NULL);
    hears(SIXTH_PLACE, "NEXT YEAR", NULL);
    assert(goal(&g)->site == ROUND_OUT);
    through(ROUND_OUT, LONG_HALL);
    assert(goal(&g)->site == PALACE_OUT && strstr(mapGoal(&g), "guests"));
    if (share) { // One traveler goes past the red sign on the way. The other never has to.
        winterWalk();
        xp = g.p.xp;
        gold = g.p.gold;
    }
    through(PALACE_OUT, KINGS_REST);
    // She's enjoying herself enormously.
    travelTo(RIME_QUAY);
    signSays(RIME_QUAY, "SIXTEEN", "rimeOnTheQuay");
    resumeTrip();
    hears(POSY, "She waved BACK", NULL);
    static const char *const hi[] = {"Is there tea", "I sing", "eating a bun", "other forty-one", "still warm"};
    static const char *const frames[] = {"sedgeInTown", "yaraInTown", "marramInTown", "nodInTown", "ondraInTown"};
    for (int i = 0; i < FIRES; i++)
        sayYes(SQUARE_GUEST + i, hi[i], (unsigned)MET_GUEST << i, frames[i]);
    through(PALACE_DOOR, LONG_HALL);
    through(ROUND_DOOR, ROUND_ROOM);
    assert(goal(&g)->site == PLACE_SEAT);
    trailTo(0, -6);
    lookAt(0, 1, "muddledTable");
    for (int i = 0; i < FIRES; i++) {
        travelTo(PLACE_SEAT + i);
        look(0, 1, .2f);
        for (int n = 0; n < FIRES && g.seating.at[i] != i; n++) {
            assert(!(g.p.table & TABLE_SET));
            use(PLACE_SEAT + i);
            pauseSteps(20);
        }
        assert(g.seating.at[i] == i);
    }
    assert((g.p.table & TABLE_SET) && goal(&g)->site == ROUND_OUT);
    resumeTrip();
    hears(PLACE_SEAT + HAMMER_SEAT, "visitor's COAT", NULL);
    trailTo(0, -6);
    lookAt(0, 1, "everybodyFits");
    through(ROUND_OUT, LONG_HALL);
    sayYes(GOLD_CHAIR, "nailed down", TOOK_CHAIR, NULL);
    trailTo(0, 8);
    lookAt(0, 15, "chairTaken");
    through(ROUND_DOOR, ROUND_ROOM);
    sayYes(SIXTH_PLACE, "It fits", SIXTH_SET, NULL);
    travelTo(SIXTH_PLACE);
    signSays(SIXTH_PLACE, "kept them warm", "hollowKing");
    resumeTrip();
    assert(g.p.table & KING_WOKE);
    // The wrong person is only ever kind about it.
    hears(PLACE_SEAT + RIVER_SEAT, "nearest the one asleep", NULL);
    hears(BETTANY_STAND, "gone pink", "bettanyStands");
    assert(!(g.p.table & ANSWERED));
    sayYes(PLACE_SEAT + LAMP_SEAT, "It was somebody's", ANSWERED, "nodAnswers");
    hears(SIXTH_PLACE, "ever asked me to stop", NULL);
    sayYes(QUILL_STAND, "Forty-two times", (unsigned)ANSWERED << 1, "quillAnswers");
    hears(SIXTH_PLACE, "winter will come back", NULL);
    sayYes(PLACE_SEAT + WING_SEAT, "put on a jumper", (unsigned)ANSWERED << 2, "yaraAnswers");
    assert(!(g.p.table & KING_UP));
    sayYes(SIXTH_PLACE, "he gets up", KING_UP, "itsWarm");
    bool late = !(g.p.deep & TOLD_NOD);
    if (late) {
        assert(!g.kingRising);
        hears(SIXTH_PLACE, "empty again", "leftBehind");
        assert(!g.kingRising);
    }
    // Both ideas, in full, and what each of them costs.
    hears(PLACE_SEAT + LAMP_SEAT, "Hear Bettany first", NULL);
    through(STORE_STAIRS, SUN_STORE);
    hears(SHARED_WHEEL, "heard both ideas", NULL);
    through(STORE_UP, ROUND_ROOM);
    sayYes(BETTANY_STAND, "spring meeting", HEARD_SHARED, NULL);
    sayYes(PLACE_SEAT + LAMP_SEAT, "first year will be hard", HEARD_RETURNED, NULL);
    hears(PLACE_SEAT + RIVER_SEAT, "Share it", NULL);
    hears(PLACE_SEAT + GLASS_SEAT, "Give it back", NULL);
    hears(QUILL_STAND, "three for sharing", NULL);
    through(STORE_STAIRS, SUN_STORE);
    trailTo(0, -8);
    lookAt(0, 4, "sunStore");
    hears(SUN_TANK, "very big cat", NULL);
    // Look at one, change your mind, look at the other, and only then choose.
    travelTo(share ? RETURN_WHEEL : SHARED_WHEEL);
    use(share ? RETURN_WHEEL : SHARED_WHEEL);
    assert(g.page == DAWN_CHOICE && !g.dawnSure);
    mark(share ? "returnedCost" : "sharedCost");
    press(A);
    assert(g.page == DAWN_CHOICE && g.dawnSure);
    press(B);
    assert(g.page == DAWN_CHOICE && !g.dawnSure);
    press(B);
    assert(g.page == PLAY && !(g.p.table & DAWN_CAME));
    travelTo(share ? SHARED_WHEEL : RETURN_WHEEL);
    look(share ? -3.4f : 3.4f, 2, .1f);
    use(share ? SHARED_WHEEL : RETURN_WHEEL);
    press(A);
    mark("askedTwice");
    if (late) {
        press(X);
        press(A);
        press(A);
        assert(g.page == DAWN_CHOICE && g.dawnVotes && !g.dawnSure && !(g.p.table & DAWN_CAME));
        mark("quillsCount");
        press(B);
        assert(!g.dawnVotes && !g.dawnSure && g.page == DAWN_CHOICE);
        mark("costRestored");
        press(A);
        assert(g.dawnSure && !(g.p.table & DAWN_CAME));
    }
    press(A);
    assert(g.page == PLAY && (g.p.table & DAWN_CAME) == (share ? SHARED_DAWN : RETURNED_HOURS) && valid(&g.p));
    pauseSteps(40);
    mark("outItGoes");
    pauseSteps(DAWN_TICKS);
    resumeTrip();
    hears(SUN_TANK, share ? "half full" : "goldfish", "afterTheWheel");
    through(STORE_UP, ROUND_ROOM);
    hears(SIXTH_PLACE, "how you know it's working", NULL);
    hears(PLACE_SEAT + GLASS_SEAT, "LEAN BACK", NULL);
    through(ROUND_OUT, LONG_HALL);
    hears(QUILL, "put 'lovely'", NULL);
    through(PALACE_OUT, KINGS_REST);
    trailTo(-3, 10);
    trailTo(-3, -17);
    lookAt(0, 0, "daylightInTheSquare");
    hears(CITY_CLOCK, "tock", NULL); // Minutes later, not a year
    assert(goal(&g)->site == RIME_QUAY);
    travelTo(RIME_QUAY);
    use(RIME_QUAY);
    assert(g.p.area == FIELD && !solid(FIELD, g.p.x, g.p.z, .31f) && goal(&g)->site == TOWN_ROPE);
    pauseSteps(20);
    lookAt(-3, 1, "untiedRope");
    travelTo(TOWN_ROPE);
    use(TOWN_ROPE);
    assert(g.page == FINALE && (g.p.table & RANG_HOME) && g.p.xp == xp + 150 && g.p.gold == gold);
    static const char *const pages[FINALE_PAGES] = {"finaleBell", "finaleDawn", "finaleSpring", "finaleMeanwhile", "finaleChair", "finaleName"};
    for (int i = 0; i < FINALE_PAGES; i++) {
        assert(g.page == FINALE && g.row == i);
        mark(pages[i]);
        if (i == 2) { // Back a page, and on again
            press(B);
            assert(g.row == 1);
            press(A);
        }
        press(A);
    }
    assert(g.page == PLAY);
    mark("dong");
    readItAgain();
    wearReward(DAWN_COAT, "dawnCoatFront", "dawnCoatBack");
    resumeTrip();
    press(START);
    press(Y);
    press(X);
    assert(g.page == FINALE && !g.row && g.endingFrom);
    press(X);
    assert(g.page == RECAP && !g.endingFrom);
    press(START);
    assert(g.page == PLAY);
    trailTo(GREEN_TABLE_X + 3.66f, GREEN_TABLE_Z - 4.4f);
    lookAt(GREEN_TABLE_X, GREEN_TABLE_Z + 1, "chairsOutside");
    assert(occupied(&g, FIELD, GREEN_TABLE_X, GREEN_TABLE_Z, .3f) && !occupied(&g, FIELD, GREEN_TABLE_X, GREEN_TABLE_Z - 3, .3f));
    if (homeWords(&g.p, KEEPER) && (g.p.flags & PAID) && (g.p.flags & DEED)) {
        trailTo(.9f, -.7f); // An arm's length from Orrin
        signSays(KEEPER, "bell", "orrinHeard");
        resumeTrip();
    }
    assert(completed(&g.p, Q_MEETING) && canWear(&g.p, DAWN_COAT) && valid(&g.p) && !(g.p.table & READ_WINTER) == !share);
    assert(!share || g.p.table == (TABLE_BITS & ~RETURNED_HOURS));
}
static void backFor(int site, const char *line, const char *frame) {
    travelTo(site);
    // News of the bell has a separate reward. Collect it first.
    int xp = g.p.xp;
    look(sites[site].x, sites[site].z, .1f);
    assert(hasNews(&g.p, site) && nearest(&g) == site);
    press(A);
    assert(g.page == TALK && g.dialog == site && !hasNews(&g.p, site) && g.p.xp == xp + 2);
    mark(site == NOD ? "heardInHushwater" : "heardInEmberfall");
    press(A);
    assert(g.page == PLAY);
    resumeTrip();
    assert(!hasNews(&g.p, site) && g.p.xp == xp + 2);
    hears(site, line, frame);
    assert(g.p.xp == xp + 2 + 100);
}
// Leave two jobs open. Go straight to the coast and vote for the
// Returned Hours, then do the rounds at home in the opposite order.
void byHandWalk(void) {
    mendMountain();
    throughLullaby();
    coastWalk();
    assert(!completed(&g.p, Q_EMBER) && !completed(&g.p, Q_DEEP));
    assert(strstr(cityChapter(&g.p)->story, "rope"));
    cityWalk();
    meetingWalk(false);
    unsigned choice = g.p.table;
    assert((choice & RETURNED_HOURS) && (choice & RANG_HOME) && (g.p.city & GAVE_LETTER));
    int xp = g.p.xp;
    assert(!canWear(&g.p, SMITH_APRON) && !canWear(&g.p, NIGHTCOAT));
    hears(LETTER_RACK, "You should see the lake", "quillWrites");
    assert(g.p.xp == xp);
    assert(!knownDesign(&g.p, EXTRA_STOOL) && !knownDesign(&g.p, NIGHT_LIGHT));
    backFor(NOD, "letters and a cushion", "lateNightcoat");
    assert(!(g.p.flags & DEED) && !knownDesign(&g.p, NIGHT_LIGHT));
    assert(completed(&g.p, Q_DEEP) && canWear(&g.p, NIGHTCOAT));
    assert(strstr(deepChapter(&g.p)->story, "Quill"));
    backFor(ONDRA, "Take it home. For a visitor.", "lateApron");
    assert(!knownDesign(&g.p, EXTRA_STOOL) && !knownDesign(&g.p, NIGHT_LIGHT));
    assert(strstr(emberChapter(&g.p)->story, "visitor's coat"));
    assert(g.p.xp == xp + 204 && completed(&g.p, Q_EMBER) && canWear(&g.p, SMITH_APRON));
    assert(g.p.table == choice && completed(&g.p, Q_MEETING) && valid(&g.p));
    lateCottage();
    assert(g.p.table == choice && completed(&g.p, Q_MEETING) && valid(&g.p));
}
void winterWalk(void) {
    travelTo(WINTER_DOOR);
    look(11.6f, 1, .1f);
    signSays(WINTER_DOOR, "never need to go in", "winterSign");
    assert(g.p.area == LONG_HALL && !(g.p.table & ENTERED_WINTER));
    press(A);
    assert(g.p.area == BAD_WINTER && (g.p.table & ENTERED_WINTER));
    int health = g.p.hp;
    for (int i = 0; i < 300; i++) {
        cmd((Cmd){0});
        assert(g.p.hp >= health);
    }
    trailTo(0, -14);
    lookAt(0, 0, "winterLine");
    trailTo(0, -10);
    winAgainst(WINTER_FOES, "snowling", NULL);
    winAgainst(WINTER_FOES + 4, "flurry", NULL);
    for (int n = WINTER_FOES; n < WINTER_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    hears(SLEDGE_CHEST, "snowed in", NULL);
    hears(WINTER_LAMP, "mittens", NULL);
    trailTo(0, -10);
    for (int n = WINTER_FOES; n < WINTER_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    // Four stoves and no blows at all.
    int gold = g.p.gold;
    for (int i = 0; i < STOVES; i++) {
        travelTo(STOVE + i);
        if (i == 2) {
            look(g.enemy[WINTER_FOE].x, g.enemy[WINTER_FOE].z, .06f);
            mark("badWinter");
        }
        assert(!(g.p.table & BEAT_WINTER) && stovesBurning(&g) == i);
        use(STOVE + i);
    }
    assert((g.p.table & BEAT_WINTER) && g.p.gold == gold + 75 && g.p.hp > 0);
    pauseSteps(60);
    trailTo(0, 9);
    lookAt(0, 14.6f, "snowdrops");
    hears(SNOWDROP, "small icicle", NULL);
    assert(g.p.table & LAST_ICICLE);
    trailTo(0, -10);
    through(WINTER_OUT, LONG_HALL);
    resumeTrip();
    puts("PASS a red sign, seven snowballs and four stoves");
}
void tableOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY); // Asleep on the quay. The stamp is in the drawer.
    press(A);
    Save old = g.p;
    assert(g.page == PLAY && !old.table && (old.city & TOLD_QUILL) && !solid(old.area, g.p.x, g.p.z, .31f));
    assert(hasPage(availableLeads(&old), Q_MEETING) && journalRow(&old, Q_MEETING) < 0);
    takeLead();
    backToTheCity();
    travelTo(QUILL);
    signSays(QUILL, "Where will they sit", NULL);
    resumeTrip();
    assert(g.p.table == ASKED_CHAIRS && g.p.city == old.city && g.p.deep == old.deep && g.p.ember == old.ember && g.p.gold == old.gold &&
           g.p.xp == old.xp && g.p.inn == old.inn && g.p.court == old.court && g.p.choir == old.choir && g.p.outfit == old.outfit &&
           samePages(finishedStories(&g.p), finishedStories(&old)) && !memcmp(g.p.jobs, old.jobs, sizeof old.jobs));
    puts("PASS a finished 0.85 traveler is asked about chairs and keeps every earlier record");
}

static Game t;
static const Save caller = {.hp = 100, .area = LONG_HALL, .z = -14, .gold = 60, .flags = ARMED, .weapon = SWORD,
                            .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS, .table = ASKED_CHAIRS};
static const unsigned order[] = {ASKED_CHAIRS, ENTERED_ROUND, 4, 8, 16, 32, 64, TABLE_SET, TOOK_CHAIR, SIXTH_SET, KING_WOKE,
                                 ANSWERED, ANSWERED << 1, ANSWERED << 2, KING_UP, HEARD_SHARED, HEARD_RETURNED, ENTERED_STORE, SHARED_DAWN, RANG_HOME};
static void stand(Save p) {
    resume(&t, p);
    t.page = PLAY;
}
static void chairs(void) {
    // Every way five people can sit. Going round once, each in turn, always settles it.
    int ways = 0, most = 0;
    for (int n = 0; n < 3125; n++) {
        Seating s = {{n % 5, n / 5 % 5, n / 25 % 5, n / 125 % 5, n / 625}};
        int seen = 0;
        for (int i = 0; i < FIRES; i++)
            seen |= 1 << s.at[i];
        if (seen != 31)
            continue;
        ways++;
        int moves = 0;
        for (int i = 0; i < FIRES; i++)
            while (s.at[i] != i) {
                int held = 0;
                for (int k = 0; k < FIRES; k++)
                    held |= (s.at[k] == k) << k;
                swapChair(&s, i);
                for (int k = 0; k < FIRES; k++) // Nobody who's comfy is ever asked to move.
                    assert(!(held >> k & 1) || s.at[k] == k);
                assert(++moves <= 12);
            }
        assert(seatedWell(&s));
        most = moves > most ? moves : most;
    }
    assert(ways == 120);
    Seating s;
    muddle(&s);
    for (int i = 0; i < FIRES; i++)
        assert(s.at[i] != i);
    printf("PASS all %d ways to sit down, and never more than %d swaps\n", ways, most);
}
static bool fair(unsigned k) {
    bool ok = !k || (k & ASKED_CHAIRS);
    ok &= !(k & ALL_GUESTS) || (k & ASKED_CHAIRS);
    ok &= !(k & TABLE_SET) || ((k & ENTERED_ROUND) && (k & ALL_GUESTS) == ALL_GUESTS);
    static const unsigned chain[] = {TABLE_SET, TOOK_CHAIR, SIXTH_SET, KING_WOKE, ANSWERED, ANSWERED << 1, ANSWERED << 2, KING_UP};
    for (int i = 1; i < COUNT(chain); i++)
        ok &= !(k & chain[i]) || (k & chain[i - 1]);
    ok &= !(k & (ENTERED_STORE | HEARD_SHARED | HEARD_RETURNED)) || (k & KING_UP);
    ok &= !(k & DAWN_CAME) || ((k & ENTERED_STORE) && (k & HEARD_SHARED) && (k & HEARD_RETURNED));
    ok &= (k & DAWN_CAME) != DAWN_CAME && (!(k & RANG_HOME) || (k & DAWN_CAME));
    ok &= !(k & ENTERED_WINTER) || (k & READ_WINTER);
    ok &= !(k & (SAW_SNOWLING | SAW_FLURRY | SAW_WINTER | SLEDGE_HOARD)) || (k & ENTERED_WINTER);
    for (int i = 0; i < 3; i++)
        ok &= !(k & (unsigned)BEAT_SNOWLING << i) || (k & (unsigned)SAW_SNOWLING << i);
    ok &= !(k & LAST_ICICLE) || (k & BEAT_WINTER);
    return ok;
}
static void records(void) {
    Save p = caller, disk;
    p.area = FIELD;
    p.z = 20;
    int good = 0;
    for (unsigned story = 0; story < 1u << 21; story++) {
        p.table = story;
        assert(validTable(&p) == fair(story));
        good += fair(story);
    }
    for (unsigned den = 0; den < 1u << 10; den++) {
        p.table = ASKED_CHAIRS | den << 21;
        assert(validTable(&p) == fair(p.table));
        good += fair(p.table);
    }
    assert(good > 100);
    p.table = 1u << 31 | ASKED_CHAIRS;
    assert(!valid(&p));
    for (int area = ROUND_ROOM; area <= BAD_WINTER; area++)
        for (int k = 0; k < 2; k++) {
            unsigned all = TABLE_BITS & ~(k ? SHARED_DAWN : RETURNED_HOURS);
            p = caller;
            p.area = area;
            p.z = area == BAD_WINTER ? -15 : -7;
            p.table = all;
            assert(valid(&p) && writeSave(0, &p) && load(0, &disk) == 1 && disk.table == all && disk.area == area);
            p.city &= ~(unsigned)TOLD_QUILL;
            assert(!valid(&p));
            p.city = CITY_BITS;
            p.table = 0;
            assert(!valid(&p));
            p.table = ASKED_CHAIRS;
            assert(!valid(&p));
        }
    printf("PASS %d fair records of one meeting, and none of the others\n", good);
}
static void guidance(void) {
    // Quill and Bettany are looked for where they are standing.
    unsigned k = 0;
    int asked = 0;
    for (int i = 0; i <= COUNT(order); i++) {
        if (i)
            for (int area = 0; area < AREAS; area++) {
                Save p = caller;
                p.table = k | READ_WINTER | ENTERED_WINTER;
                p.coast &= ~(unsigned)SEA_OUT;
                p.area = area;
                p.tracked = Q_MEETING;
                p.z = area == GLASS_COAST ? -18 : area == FIELD ? 20 : -6;
                if ((area < EMBERFALL && !outside(area)) || !valid(&p))
                    continue;
                stand(p);
                const Task *way = goal(&t);
                assert(way && *hintFor(&t, Q_MEETING));
                if (area >= KINGS_REST && way->site >= 0)
                    assert(sites[way->site].area == area && cityOpen(&t.p, way->site) && tableOpen(&t.p, way->site));
                asked++;
            }
        if (i < COUNT(order))
            k |= order[i];
    }
    assert(asked > 200);
    Save p = caller;
    p.table = k;
    assert(validTable(&p) && completed(&p, Q_MEETING) && meetingChapter(&p)->task.site < 0);
    p.table = (k & ~(unsigned)SHARED_DAWN) | RETURNED_HOURS;
    assert(validTable(&p) && completed(&p, Q_MEETING));
    // The notice waits for the stamp to go in the drawer.
    p = caller;
    p.area = FIELD;
    p.z = 20;
    p.table = 0;
    assert(valid(&p) && hasPage(availableLeads(&p), Q_MEETING));
    p.city &= ~(unsigned)(TOLD_QUILL);
    assert(valid(&p) && !hasPage(availableLeads(&p), Q_MEETING));
    for (int from = KINGS_REST; from <= BAD_WINTER; from++)
        for (int to = KINGS_REST; to <= BAD_WINTER; to++) {
            p = caller;
            p.table = TABLE_BITS & ~RETURNED_HOURS;
            p.area = from;
            p.z = -9;
            stand(p);
            int hops = 0;
            while (t.p.area != to && hops++ < 8) {
                const Task *way = roadTo(t.p.area, to);
                assert(way && sites[way->site].area == t.p.area);
                t.p.x = sites[way->site].x; // Walked there
                t.p.z = sites[way->site].z;
                way->site < ROUND_DOOR ? cityVisit(&t, way->site) : tableVisit(&t, way->site);
                assert(t.page == PLAY && valid(&t.p) && !solid(t.p.area, t.p.x, t.p.z, .31f));
            }
            assert(t.p.area == to);
        }
    stand(caller);
    for (int k = 0; k < 2; k++) { // Nothing on the green until the bell has rung
        t.p.table = k ? TABLE_BITS & ~RETURNED_HOURS : RANG_HOME - 1;
        assert(occupied(&t, FIELD, GREEN_TABLE_X, GREEN_TABLE_Z, .3f) == k);
        // Quill and Bettany are looked for where they are standing.
        t.p.area = ROUND_ROOM;
        t.p.table = k ? TABLE_BITS & ~RETURNED_HOURS : (KING_WOKE << 1) - 1;
        const Task *way = visitGoal(&t.p, QUILL);
        assert(way && (way->site == QUILL_STAND) == atTable(&t.p) && atTable(&t.p) == !k);
    }
    printf("PASS twenty steps asked %d ways, and every door both ways\n", asked);
}
// Compare the spoken vote with Quill's notes. The clerk is the counter,
// not a seventh vote.
static void ballot(Save p) {
    int sharing = 0;
    for (int i = 0; i < TABLE_VOTES; i++) {
        const DawnVote *v = &dawnVotes[i];
        assert(v->name && *v->name && v->note && *v->note && v->speech && strlen(v->speech) < 158);
        for (int j = 0; j < i; j++)
            assert(strcmp(v->name, dawnVotes[j].name) && strcmp(v->note, dawnVotes[j].note));
        sharing += v->share;
        assert(strstr(v->speech, v->share ? "Share it" : "Give it back"));
        Save q = p;
        q.table |= KING_UP;
        if (i == LAMP_SEAT)
            q.table |= HEARD_SHARED;
        assert(valid(&q));
        stand(q);
        assert(tableOpen(&t.p, i == BAKER_VOTE ? BETTANY_STAND : PLACE_SEAT + i));
        const char *said = tableVisit(&t, i == BAKER_VOTE ? BETTANY_STAND : PLACE_SEAT + i);
        assert(!strcmp(said, v->speech));
    }
    assert(sharing == 3 && TABLE_VOTES == 6);
}
static void reviewVote(Save p, int wheel) {
    for (int confirm = 0; confirm < 2; confirm++) {
        for (int back = 0; back < 4; back++) {
            stand(p);
            int pin = t.pin = 1 + LETTER_RACK;
            assert(!tableVisit(&t, SHARED_WHEEL + wheel) && t.page == DAWN_CHOICE);
            unsigned char before[sizeof(Save)];
            memcpy(before, &t.p, sizeof before);
            if (confirm)
                step(&t, (Cmd){.hit = A});
            assert(t.dawnSure == confirm);
            step(&t, (Cmd){.hit = X | (confirm ? A : 0)});
            assert(!t.dawnSure && t.dawnVotes && t.page == DAWN_CHOICE);
            step(&t, (Cmd){.hit = A});
            step(&t, (Cmd){.hit = A});
            assert(t.page == DAWN_CHOICE && t.dawnVotes && !t.dawnSure && !t.save);
            static const unsigned leave[] = {X, B, SELECT, START};
            step(&t, (Cmd){.hit = leave[back]});
            assert(!t.dawnSure && !t.dawnVotes && !t.save && t.row == wheel && t.pin == pin);
            assert(!memcmp(&t.p, before, sizeof before));
            if (back < 2) {
                assert(t.page == DAWN_CHOICE);
                step(&t, (Cmd){.hit = A});
                step(&t, (Cmd){.hit = A | RIGHT});
                assert(t.page == DAWN_CHOICE && t.dawnSure && !t.save);
                step(&t, (Cmd){.hit = B});
                step(&t, (Cmd){.hit = B});
            }
            assert(t.page == PLAY && !t.save && t.pin == pin && !memcmp(&t.p, before, sizeof before));
        }
    }
}
static void whatWeHeard(void) {
    // Direct to the meeting, one optional discovery, or both. A question
    // about the order must never be a fourth lock on the empty chair.
    for (int mask = 0; mask < 4; ++mask) {
        Save p = caller;
        p.area = ROUND_ROOM;
        p.z = -6;
        p.table = SIXTH_SET - 1;
        if (mask & 1) {
            p.mill = MET_ORLA | WEST_FLOW | EAST_FLOW | REVERSED | COUNTED;
            p.westPipe = primedPipe(0);
            p.eastPipe = primedPipe(1);
            p.weights = 1 | (2 << 2);
            p.ledger = MET_NIM | WEIGHED | KEYSTONE;
        }
        if (mask & 2) {
            p.knock = ENTERED_BOUGH;
            p.hold = HOLD_BITS;
            p.march = MARCH_BITS;
            p.marchSites = MARCH_SIGHTS;
            p.choir = (HEARD_ORDER << 1) - 1;
        }
        assert(valid(&p));
        stand(p);
        const char *place = tableVisit(&t, SIXTH_PLACE);
        assert(strstr(place, "It fits") && !!strstr(place, "hollow band") == !!(mask & 1));
        assert(strstr(tableVisit(&t, SIXTH_PLACE), "kept them warm"));
        assert(strstr(tableVisit(&t, PLACE_SEAT + LAMP_SEAT), "asked me to stop"));
        p = t.p;
        assert(valid(&p));
        stand(p);
        const char *heard = tableVisit(&t, SIXTH_PLACE);
        assert(strstr(heard, "asked me to stop") && !!strstr(heard, "I gave that order") == !!(mask & 2));
        assert(!t.save && t.p.table == p.table);
        assert(strstr(tableVisit(&t, QUILL_STAND), "winter will come back"));
        assert(strstr(tableVisit(&t, PLACE_SEAT + WING_SEAT), "hand up"));
        assert(strstr(tableVisit(&t, SIXTH_PLACE), "He folds his coat"));
        assert(t.kingRising);
        t.page = TALK;
        t.dialog = SIXTH_PLACE;
        tableTick(&t);
        assert(t.kingRising);
        t.page = PLAY;
        tableTick(&t);
        assert(!t.kingRising && strstr(tableVisit(&t, SIXTH_PLACE), "empty again"));
        Save leaving = t.p;
        stand(leaving);
        assert(strstr(tableVisit(&t, SIXTH_PLACE), "empty again") && !t.kingRising && !t.save);
        assert(valid(&t.p) && (t.p.table & KING_UP) && t.p.choir == p.choir && t.p.ledger == p.ledger);
    }
    puts("PASS the band and the order separately, together and neither, with the same three witnesses");
}
static void kindness(void) {
    // Nobody but the right person moves it on, and nobody is ever unkind about it.
    static const int right[] = {PLACE_SEAT + LAMP_SEAT, QUILL_STAND, PLACE_SEAT + WING_SEAT};
    Save p = caller;
    p.area = ROUND_ROOM;
    p.z = -6;
    unsigned k = 0;
    for (int i = 0; i < 11; i++)
        k |= order[i];
    for (int round = 0; round < 3; round++) {
        p.table = k;
        assert(valid(&p));
        for (int who = 0; who < FIRES + 2; who++) {
            int site = who < FIRES ? PLACE_SEAT + who : who == FIRES ? QUILL_STAND : BETTANY_STAND;
            stand(p);
            const char *line = tableVisit(&t, site);
            assert(line && *line && strlen(line) < 158);
            assert((t.p.table != k) == (site == right[round]));
            // You may go straight to the next witness. The chair is optional
            // between answers, even if you resume from this save tomorrow.
            if (site == right[round]) {
                static const char *const next[] = {"asked me to stop", "winter will come back", "hand up"};
                assert(strstr(line, next[round]));
            }
        }
        k |= (unsigned)ANSWERED << round;
    }
    p.table = k;
    ballot(p);
    // Neither wheel will turn on one press, and neither will turn twice.
    p.area = SUN_STORE;
    p.table = k | KING_UP | ENTERED_STORE | HEARD_SHARED;
    stand(p);
    assert(tableVisit(&t, SHARED_WHEEL) && t.page == PLAY);
    p.table |= HEARD_RETURNED;
    for (int wheel = 0; wheel < 2; wheel++) {
        reviewVote(p, wheel);
        stand(p);
        assert(!tableVisit(&t, SHARED_WHEEL + wheel) && t.page == DAWN_CHOICE);
        dawnInput(&t, LEFT);
        dawnInput(&t, A);
        assert(t.page == DAWN_CHOICE && t.p.table == p.table);
        dawnInput(&t, START);
        assert(t.page == PLAY && t.p.table == p.table);
        tableVisit(&t, SHARED_WHEEL + wheel);
        assert(!t.dawnSure);
        dawnInput(&t, A);
        dawnInput(&t, A);
        assert(t.page == PLAY && (t.p.table & DAWN_CAME) == (wheel ? RETURNED_HOURS : SHARED_DAWN) && valid(&t.p));
        assert(tableVisit(&t, SHARED_WHEEL) && tableVisit(&t, RETURN_WHEEL) && t.page == PLAY);
        Save sent = t.p;
        sent.area = UNDERDEEP;
        sent.x = sites[LETTER_RACK].x;
        sent.z = sites[LETTER_RACK].z;
        assert(valid(&sent));
        stand(sent);
        assert(!strstr(deepVisit(&t, LETTER_RACK), "Quill"));
        sent.table |= RANG_HOME;
        assert(valid(&sent));
        stand(sent);
        const char *reply = deepVisit(&t, LETTER_RACK);
        assert(strstr(reply, "Quill") && strstr(reply, wheel ? "the lake" : "Slippers"));
        assert(!strstr(reply, wheel ? "Slippers" : "the lake"));
        assert(strlen(reply) < 158 && t.p.table == sent.table && !t.save);
        stand(p);
        tableVisit(&t, SHARED_WHEEL + wheel);
        dawnInput(&t, X);
        dawnInput(&t, B);
        dawnInput(&t, A);
        dawnInput(&t, A);
        assert(t.page == PLAY && (t.p.table & DAWN_CAME) == (wheel ? RETURNED_HOURS : SHARED_DAWN) && valid(&t.p));
        // What happened next, for somebody who did everything and somebody who did one thing.
        for (int all = 0; all < 2; all++) {
            Save q = t.p;
            q.area = FIELD;
            q.x = sites[TOWN_ROPE].x;
            q.z = sites[TOWN_ROPE].z - 1;
            q.table |= all ? BEAT_WINTER | SAW_WINTER | ENTERED_WINTER | READ_WINTER : 0;
            Game w = {0};
            resume(&w, q);
            w.page = PLAY;
            int xp = w.p.xp;
            tableVisit(&w, TOWN_ROPE);
            assert(w.page == FINALE && w.p.xp == xp + 150);
            for (int i = 0; i < FINALE_PAGES; i++) {
                StoryCard c = finaleCard(&w.p, i, NULL);
                assert(c.title && c.memory && strlen(c.memory) > 40 && strlen(c.memory) < 200 && c.plate >= 0 && c.plate < STORY_PRINTS);
                finaleInput(&w, A);
            }
            assert(w.page == PLAY);
            tableVisit(&w, TOWN_ROPE);
            assert(w.page == PLAY && w.p.xp == xp + 150);
        }
    }
    puts("PASS three true things, seven kind people, and two wheels that both ask twice");
}
static void cold(void) {
    Save p = caller;
    p.table = ASKED_CHAIRS | READ_WINTER | ENTERED_WINTER;
    p.area = BAD_WINTER;
    for (int mode = 0; mode < 3; mode++) {
        p.z = WINTER_LINE - 1.2f;
        assert(valid(&p));
        stand(p);
        t.opt.mode = mode;
        for (int i = 0; i < 1800; i++) {
            t.tick++;
            combat(&t, (Cmd){0});
            for (int n = WINTER_FOES; n < WINTER_END; n++)
                assert(!hostile(&t, n) || t.enemy[n].z > WINTER_LINE);
        }
        assert(t.p.hp == 100);
        for (int n = WINTER_FOES; n < WINTER_END; n++) {
            int hp = t.enemy[n].hp;
            strike(&t, n, BOW, 60);
            assert(t.enemy[n].hp == hp);
        }
    }
    p.z = -6;
    stand(p);
    // Frost can't surprise a snowball. A lit stove makes everything softer.
    for (int n = WINTER_FOES; n < WINTER_END; n++)
        assert(!canChill(&t, n));
    Enemy *big = t.enemy + WINTER_FOE;
    t.opt.mode = 0; // Every blow at its plain strength
    int hp = big->hp;
    strike(&t, WINTER_FOE, SWORD, 20);
    assert(big->hp == hp - 20);
    t.stovesLit = 3;
    assert(t.winterCold == 1);
    tableTick(&t);
    tableTick(&t);
    assert(t.winterCold > .979f && t.winterCold < .981f);
    float cold = t.winterCold;
    t.page = PAUSE;
    tableTick(&t);
    assert(t.winterCold == cold);
    t.page = PLAY;
    strike(&t, WINTER_FOE, SWORD, 20);
    assert(big->hp == hp - 50);
    // Four stoves, any order, no blows.
    for (int first = 0; first < STOVES; first++) {
        stand(p);
        for (int i = 0; i < STOVES; i++) {
            assert(hostile(&t, WINTER_FOE) && !(t.p.table & BEAT_WINTER));
            tableVisit(&t, STOVE + (first + i) % STOVES);
            tableVisit(&t, STOVE + (first + i) % STOVES); // Twice is the same as once.
        }
        assert((t.p.table & BEAT_WINTER) && t.p.gold == 60 + 75 + (t.p.gold - 135) && !hostile(&t, WINTER_FOE) && valid(&t.p));
    }
    // Losing costs nothing. Winning ends it for good.
    p.gold = 77;
    stand(p);
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == BAD_WINTER && t.p.z < WINTER_LINE && t.p.hp == 100 && t.p.gold == 77);
    stand(p);
    strike(&t, WINTER_FOE, SWORD, 900);
    assert((t.p.table & BEAT_WINTER) && t.p.gold == 152 && valid(&t.p));
    Save won = t.p;
    stand(won);
    assert(!hostile(&t, WINTER_FOE) && hostile(&t, WINTER_FOES) && tableOpen(&t.p, SNOWDROP) && !tableOpen(&t.p, STOVE));
    while (changeStock(&t.p, SKY_GLASS, 1))
        ;
    int gold = t.p.gold;
    tableVisit(&t, SLEDGE_CHEST);
    assert(!(t.p.table & SLEDGE_HOARD) && t.p.gold == gold);
    won.table = TABLE_BITS & ~RETURNED_HOURS;
    for (int area = ROUND_ROOM; area <= SUN_STORE; area++) {
        won.area = area;
        assert(!inDanger(&won) && !signedDanger(area));
        for (int n = 0; n < ENCOUNTERS; n++)
            assert(encounters[n].area != area);
    }
    puts("PASS one bad week, four ways to light it, and a free second try");
}
// The news gets round. Nobody jumps ahead of the bell, and nothing a friend
// still needs is hidden behind it.
static void newsTravels(void) {
    static const int friends[] = {KEEPER, INNKEEPER, SAGE, SEDGE, YARA, MARRAM, NOD, ONDRA};
    Save p = {.hp = 100, .z = -5};
    int lines = 0;
    for (int f = 0; f < 8; f++) {
        const char *last = NULL;
        for (int end = 0; end < 2; end++)
            for (int day = 0; day < 4; day++) {
                p.sunrises = day;
                p.table = DAWN_CAME | (end ? SHARED_DAWN : 0);
                assert(!homeWords(&p, friends[f]));
                p.table |= RANG_HOME;
                const char *say = homeWords(&p, friends[f]);
                assert(!say == (day == 3) && (!say || strlen(say) <= 157));
                lines += say && say != last;
                last = say ? say : last;
            }
    }
    assert(lines > 24 && !homeWords(&p, POSY));
    // A page that ends on a full card asks again, and never shuts the book early.
    Game v = {0};
    resume(&v, p);
    v.page = FINALE;
    v.row = 2;
    v.slot = 7; // No such shelf
    v.save = 1;
    finishSave(&v);
    assert(v.page == FINALE && v.row == 2 && v.card != CARD_OK && !v.save);
    while (v.page == FINALE)
        finaleInput(&v, A);
    assert(v.page == PLAY && v.save == 1);
    puts("PASS eight friends hear the news after the bell, and a full card can't shut the last page");
}

static void allHeadlines(const Game *game) {
    Game v = *game;
    v.p.inn = OWN_INN | INN_OPENED;
    v.p.court = SENT_WORD;
    // Dragon, king and inn leave room for exactly one more headline.
    static const char *const words[] = {"Big Dim", "Tall Mirror", "Empty Armor", "snowdrops"};
    for (int mask = 0; mask < 16; mask++) {
        v.p.deep = mask & 1 ? BEAT_BIG_DIM : 0;
        v.p.coast = mask & 2 ? BEAT_LOOKING : 0;
        v.p.city = mask & 4 ? BEAT_ARMOR : 0;
        v.p.table = (v.p.table & ~BEAT_WINTER) | (mask & 8 ? BEAT_WINTER : 0);
        int extras;
        const char *lead = finaleCard(&v.p, MEANWHILE, &extras).memory;
        int n = 0;
        for (int i = 0; i < 4; i++) {
            bool earned = (mask & (1 << i)) != 0;
            assert(!!strstr(lead, words[i]) == (earned && !n));
            if (!earned)
                continue;
            ++n;
            if (n > 1) {
                StoryCard a = finaleCard(&v.p, FINALE_PAGES + n - 2, NULL);
                assert(a.plate > 0 && strstr(a.memory, words[i]));
            }
        }
        int pages = n ? n - 1 : 0;
        assert(extras == pages && homeNews(&v.p, 0, NULL) == pages);
        v.page = FINALE;
        v.row = MEANWHILE;
        v.endingFrom = 0;
        finaleInput(&v, Y);
        assert(v.row == MEANWHILE);
        v.endingFrom = 1;
        finaleInput(&v, Y);
        assert(v.row == (pages ? FINALE_PAGES : MEANWHILE));
    }
    Save before = v.p;
    for (int k = 0; k < 3; k++) {
        v.page = FINALE;
        v.endingFrom = 2;
        v.row = MEANWHILE;
        finaleInput(&v, Y);
        finaleInput(&v, R);
        assert(v.row == FINALE_PAGES + 1);
        finaleInput(&v, B | A);
        assert(v.row == MEANWHILE);
        finaleInput(&v, Y);
        finaleInput(&v, L);
        assert(v.row == MEANWHILE);
        finaleInput(&v, Y);
        finaleInput(&v, k == 0 ? X : k == 1 ? START : SELECT);
        assert(v.page == (k ? PLAY : RECAP) && v.row == (k ? v.oldRow : 1));
        assert(!v.endingFrom && !v.save && v.card == CARD_IO && !v.bellSwing);
        assert(!memcmp(&v.p, &before, sizeof before));
    }
}

// A count alone would miss a photograph of somebody else's dog. Check
// presence, text, plate and return path on every subset of the five leaves.
static void myRoadChecks(void) {
    static const char *const title[] = {"My key", "Two ears", "On duty", "After dark", "Paper boat"};
    _Static_assert(COUNT(title) == ROAD_PRINTS, "Every page");
    for (int share = 0; share < 2; share++)
        for (int mask = 0; mask < 1 << ROAD_PRINTS; mask++) {
            Game v = {0};
            v.page = FINALE;
            v.card = CARD_IO;
            v.pin = 17;
            v.oldRow = 8;
            Save *p = &v.p;
            p->table = TABLE_SET | KING_UP | (share ? SHARED_DAWN : RETURNED_HOURS);
            p->flags = (mask & 1 ? DEED : 0) | (mask & 2 ? REED : 0);
            p->pets = (mask & 4 ? BEST_OF_FRIENDS : BEST_OF_FRIENDS - 1) << (BOND + 3 * SASHA_PET);
            p->amber = mask & 8 ? IN_YARD : 0;
            p->convoy = mask & 16 ? PAPER_TRY << CRAFT : 0;
            p->rabbitName = 0;
            for (int i = 0; i < 6; i++)
                p->rabbitName = p->rabbitName * 26 + 23;
            assert(!myRoad(p, 0, NULL));
            p->table |= RANG_HOME;
            Save before = *p;
            finaleInput(&v, Y);
            assert(v.page == FINALE && !v.row && !v.endingFrom);
            v.endingFrom = 3;
            int count, pos = 0;
            assert(!strcmp(finaleCard(p, 0, &count).title, "Dong!"));
            assert(count == __builtin_popcount(mask));
            finaleInput(&v, Y);
            for (int i = 0; i < ROAD_PRINTS; i++) {
                if (!(mask & (1 << i)))
                    continue;
                assert(v.page == FINALE && v.row == MY_ROAD + pos);
                int total;
                StoryCard c = finaleCard(p, v.row, &total);
                assert(c.plate == STEP_PRINT + i && total == count && !strcmp(c.title, title[i]));
                assert(c.memory && !c.question && strlen(c.memory) < 145);
                if (i == 1)
                    assert(strstr(c.memory, "Wwwwww"));
                if (i == 4)
                    assert(strstr(c.memory, cartLessons[CRAFT].name));
                if (pos) {
                    finaleInput(&v, L);
                    assert(v.row == MY_ROAD + pos - 1);
                    finaleInput(&v, RIGHT);
                }
                finaleInput(&v, pos++ % 2 ? R : A);
            }
            assert(!v.row && pos == count);
            for (int i = 0; i < 3; i++) {
                finaleInput(&v, Y);
                if (!count)
                    continue;
                assert(v.row == MY_ROAD);
                finaleInput(&v, i == 0 ? B | A : i == 1 ? LEFT : Y);
                assert(!v.row);
            }
            finaleInput(&v, Y);
            finaleInput(&v, X);
            assert(v.page == RECAP && v.row == 2 && !v.endingFrom && v.pin == 17);
            assert(!v.save && v.card == CARD_IO && !v.bellSwing && !memcmp(p, &before, sizeof before));
        }
    Save p = {.table = RANG_HOME, .flags = REED};
    assert(strstr(finaleCard(&p, MY_ROAD, NULL).memory, "Reed"));
    p.flags = 0;
    for (int i = 0; i < SKILL_COUNT; i++) {
        p.convoy = (PAPER_TRY << i) | (unsigned)(i + 1) * WORN_TITLE | PAPER_TRY;
        assert(strstr(finaleCard(&p, MY_ROAD, NULL).memory, cartLessons[i].name));
    }
    puts("PASS 32 sets of five memories after each vote, six lessons, two names and the original bookmark");
}

// One fact at a time, then one fact short. An empty life has no pages, and
// nobody gets a page for something they haven't done.
static void lifeChecks(void) {
    static const char *const title[] = {"Boots on the step", "On the list", "Mind your head", "Cold hands", "Talla's bench",
        "Same bank", "Muddy knees", "Under the rug", "Hello, hello", "Six feathers", "One lamp", "Open hands", "Twice round"};
    _Static_assert(COUNT(title) == LIFE_PAGES, "Every page");
    const Save bare = {.table = RANG_HOME};
    assert(!lifePage(&bare, 0, NULL) && !myRoad(&bare, 0, NULL));
    int read = 0;
    for (int way = 0; way < LIFE_PAGES; ++way)
        for (int k = 0; k < 8; ++k) {
            Save p = bare, less;
            p.table |= k & 1 ? SHARED_DAWN : RETURNED_HOURS;
            less = p;
            switch (way) {
            case 0: p.inn = INN_OPENED | (k & 2 ? ((1u << REPAIRS) - 1) * MENDED : 0); break;
            case 1: p.hold = OWL_BADGE; break;
            case 2:
                p.flags = HATCH;
                p.hop = k & 2 ? GROWN_UP : 0;
                for (int i = 0; i < 6 && k & 4; ++i)
                    p.drakeName = p.drakeName * 26 + 23;
                break;
            case 3: p.frost = FROST_KNOWN; break;
            case 4: p.flags = FORGED, p.upgrades = 3, less.flags = FORGED, less.upgrades = 1 + (k & 1); break;
            case 5:
                p.tackle = less.tackle = MET_FATHOM;
                for (int n = 0; n < FLOAT_AT; ++n) {
                    p.shoal[n / 4] |= 9u << n % 4 * 7;
                    if (n)
                        less.shoal[n / 4] |= 9u << n % 4 * 7;
                }
                break;
            case 6: p.club = IN_CLUB | PRESIDENT, less.club = IN_CLUB; break;
            case 7: p.arms = less.arms = SAW_CELLAR, p.oddities = 63, less.oddities = 31; break;
            case 8:
                for (int n = 0; n < ENOUGH_FOLK; ++n)
                    p.folkMet[n / 32] |= 1u << n % 32;
                memcpy(less.folkMet, p.folkMet, sizeof p.folkMet);
                less.folkMet[0] &= ~1u;
                break;
            case 9: p.rival = k & 2 ? HELD_FLOOR | CAP_READ : CALLED_FLOOR | TICK_READ, less.rival = CAP_READ | TICK_READ; break;
            case 10: p.arms = OWL_CARVED * LAMP_STEP, less.arms = BLADE_LIFTED * LAMP_STEP; break;
            case 11:
                p.travels[LEDGER_SINCE] = 1, less = p;
                if (k & 2)
                    less.travels[LEDGER_FOES] = 1;
                else
                    less.travels[LEDGER_SINCE] = 9; // Counted from partway. Nobody can say.
                break;
            case 12: p.again = SECOND_DAWN | (k & 2 ? LAST_SHARED : LAST_RETURNED) | (unsigned)(k & 3) << KEEPSAKE_SHIFT | 1u << JOURNEY_SHIFT; break;
            }
            Save before = p;
            StoryCard card = {0};
            assert(lifePage(&p, 0, &card) == 1 && !strcmp(card.title, title[way]) && !lifePage(&less, 0, NULL));
            assert(card.memory && !card.question && strlen(card.memory) < 145 && !memcmp(&p, &before, sizeof p));
            if (way == 12) // The bell means what it meant last time only if it really did
                assert(!!strstr(card.memory, "again") == (!(k & 1) == !(k & 2)));
            if (way == 9)
                assert(!!strstr(card.memory, "Tick") == !(k & 2));
            // It comes after the five that were there before.
            p.flags |= DEED;
            assert(myRoad(&p, 0, NULL) == 2 && myRoad(&p, 0, &card) == 2 && card.plate == STEP_PRINT);
            assert(myRoad(&p, 1, &card) == 2 && !strcmp(card.title, title[way]));
            p.table &= ~RANG_HOME;
            assert(!myRoad(&p, 0, NULL));
            ++read;
        }
    printf("PASS %d readings of thirteen pages, and none without the fact behind it\n", read);
}
static void rereading(void) {
    for (int dawn = 0; dawn < 2; dawn++) {
        Game v = {0};
        resume(&v, caller);
        v.p.table = TABLE_SET | KING_UP | (dawn ? SHARED_DAWN : RETURNED_HOURS);
        v.page = RECAP;
        v.oldRow = 2;
        turnStory(&v, X);
        assert(v.page == RECAP && !v.endingFrom); // Even a settled vote isn't the bell
        assert(!homeNews(&v.p, 0, NULL));
        v.p.table |= RANG_HOME;
        v.card = CARD_IO;
        v.p.drakeName = 1;
        v.p.flags |= HATCH;
        v.p.flags &= ~COMPANION;
        assert(strstr(finaleCard(&v.p, 3, NULL).memory, "A answers from the belfry"));
        v.p.flags |= COMPANION;
        assert(!strstr(finaleCard(&v.p, 3, NULL).memory, "belfry"));
        allHeadlines(&v);
        unsigned court = v.p.court, inn = v.p.inn;
        v.p.court = BEAT_KING;
        v.p.inn = OWN_INN;
        const char *waiting = finaleCard(&v.p, 3, NULL).memory;
        assert(strstr(waiting, "listening") && !strstr(waiting, "roses") && !strstr(waiting, innTitle(&v.p)));
        v.p.court |= SENT_WORD;
        for (unsigned i = 0; i < SIGNBOARDS; i++) {
            v.p.inn = OWN_INN | INN_OPENED | (i * INN_NAME);
            const char *awake = finaleCard(&v.p, 3, NULL).memory;
            assert(strstr(awake, "roses") && !strstr(awake, "listening") && strstr(awake, signboards[i]));
        }
        v.p.court = court;
        v.p.inn = inn;
        Save before = v.p;
        int last = recapCount(&v.p) - 1;
        v.row = last;
        for (int j = 0; j < 4; ++j) {
            turnStory(&v, X);
            assert(v.page == FINALE && !v.row && v.endingFrom == last + 1);
            assert(!strcmp(finaleCard(&v.p, 1, NULL).title, dawn ? "The Shared Dawn" : "The Returned Hours"));
            if (!j)
                for (int i = 0; i < FINALE_PAGES; i++)
                    finaleInput(&v, A);
            else {
                finaleInput(&v, RIGHT);
                finaleInput(&v, j == 1 ? X : j == 2 ? SELECT : START);
            }
            assert(v.page == (j < 2 ? RECAP : PLAY) && v.row == (j < 2 ? last : v.oldRow));
            assert(!v.endingFrom && !v.save && v.card == CARD_IO && !v.bellSwing);
            assert(!memcmp(&v.p, &before, sizeof before));
            v.row = last;
            v.page = RECAP;
        }
    }
    puts("PASS both endings reread without a second reward, bell, write or lost bookmark");
}

// Nobody goes on asking a question the traveler has already answered.
static void oldNews(void) {
    static const char *const answered[] = {"Who was the sixth hook for?", "Who will carry letter forty-two?", "Who sat down in it?",
                                           "Why is it dark over King's Rest?", "How do you keep everybody warm, and be fair?",
                                           "Whose voice was it, down in the roots?", "Who told the machines to keep digging?",
                                           "Where do the tracks of a bell end?", "Is that the bell I saw in Wick's drowned city?",
                                           "How do you ring a bell under water?", "It's always evening", "Are the other three windows"};
    for (int way = 0; way < 2; way++) {
        Save p = {.hp = 100, .z = -27, .flags = ~0, .coast = ~0u, .city = ~0u, .deep = ~0u, .ember = ~0u, .court = ~0u, .wild = ~0u,
                  .march = ~0u, .knock = ~0u, .works = ROLL_READ | MILL_FLOW | UNDER_MILL, .ledger = ~0, .choir = way ? BELL_HOME : BELL_STAYS,
                  .firstFire = 1, .secondFire = 1, .sunhart = FED_ROWAN, .wick = 1};
        p.table = RANG_HOME | TABLE_SET | KING_UP | (way ? SHARED_DAWN : RETURNED_HOURS);
        assert(recapCount(&p) > 20);
        for (int i = 0; i < recapCount(&p); i++) {
            StoryCard c = storyCard(&p, i);
            for (int k = 0; k < (int)COUNT(answered); k++)
                assert(!strstr(c.question, answered[k]) && !strstr(c.memory, answered[k]));
        }
        // And the people the voice touched most hear that it stopped.
        static const int told[] = {KEEPER, INNKEEPER, SAGE, PIP, STRANGER, WICK, BROCK, DOT, SEDGE, YARA, MARRAM, NOD, ONDRA};
        for (int k = 0; k < (int)COUNT(told); k++) {
            int said = 0;
            for (p.sunrises = 0; p.sunrises < 4; p.sunrises++)
                said += !!homeWords(&p, told[k]);
            assert(said > 0 && said < 4); // And one morning in four they talk about something else
        }
    }
}
static void ledgers(void) {
    int seen = 0, older = 0;
    Save p = caller;
    p.area = FIELD;
    p.z = 20;
    for (p.sunrises = 0; p.sunrises < 32; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++)
            assert(!tableJob(offeredJob(&p, slot)));
    p.table = TABLE_BITS & ~SHARED_DAWN;
    for (p.sunrises = 0; p.sunrises < 32; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++) {
            int id = offeredJob(&p, slot);
            if (tableJob(id))
                seen |= 1 << (id - TABLE_FLOWERS);
            if (cityJob(id)) // And the earlier ones still come round.
                older |= 1 << (id - CORNER_BUNS);
        }
    assert(seen == 7 && older == 7);
    for (int id = TABLE_FLOWERS; id < JOB_END; id++) {
        const Job *j = jobAt(id);
        for (int k = 0; k < j->count && j->kind != GATHER; k++)
            assert(!solid(j->where[k], j->stop[k].x, j->stop[k].z, .33f));
    }
    puts("PASS three slips from people who are only being nice");
}
// Una's old letter route goes through the middle of the green. The
// permanent streets cannot tell us whether the chairs are out today.
static void greenChecks(void) {
    Save home = caller;
    home.area = FIELD;
    home.table = TABLE_BITS & ~RETURNED_HOURS;
    home.x = GREEN_TABLE_X - 3.8f;
    home.z = GREEN_TABLE_Z;
    assert(!solid(FIELD, GREEN_TABLE_X, GREEN_TABLE_Z, GREEN_TABLE_RADIUS));
    // The route between supper and the spare chair remains walkable.
    assert(!companyAt(&home, FIELD, -4.38f, 6.32f, .49f));
    const Site *chair = &sites[VISITOR_CHAIR];
    assert(!solid(FIELD, chair->x, chair->z, .49f) && !companyAt(&home, FIELD, chair->x, chair->z, .49f));
    assert(dist(chair->x - chairPlace(0).x, chair->z - chairPlace(0).z) < 1.2f);
    stand(home);
    for (int step = 0; step < 35; ++step)
        moveTraveler(&t, .1f, 0);
    assert(t.p.x < GREEN_TABLE_X - GREEN_TABLE_RADIUS - .30f);
    // An older slot can start right in the middle. Walking out must work.
    t.p.x = GREEN_TABLE_X;
    for (int step = 0; step < 35; ++step)
        moveTraveler(&t, -.1f, 0);
    assert(t.p.x < GREEN_TABLE_X - 3);
    t.p.table = 0;
    for (int step = 0; step < 35; ++step)
        moveTraveler(&t, .1f, 0);
    assert(fabsf(t.p.x - GREEN_TABLE_X) < .05f);
    const Point end[][2] = {{{4.5f, -10}, {4, 16}}, {{0, -27}, {8, 63.6f}}, {{-5.75f, 5.75f}, {-.4f, 11.6f}}};
    for (int length = 0; length < COUNT(end); ++length)
        for (int back = 0; back < 2; ++back) {
            Point at = end[length][back];
            home.x = at.x;
            home.z = at.z;
            stand(home);
            GuidePath trail = {0};
            previewTrail(&t, &trail, end[length][1 - back]);
            assert(trail.found && trail.tableOut && trail.count);
            for (int b = 0; b < trail.count; ++b) {
                Point next = trail.bends[b];
                int n = 1 + (int)(dist(next.x - at.x, next.z - at.z) * 10);
                for (int j = 0; j < n; ++j) {
                    float x = at.x + (next.x - at.x) * j / n;
                    float z = at.z + (next.z - at.z) * j / n;
                    if (companyAt(&t.p, FIELD, x, z, .49f))
                        fprintf(stderr, "Green route %d direction %d meets the table at %.2f %.2f\n", length, back, x, z);
                    assert(!companyAt(&t.p, FIELD, x, z, .49f));
                }
                at = next;
            }
        }
    puts("PASS across the green before homecoming, around the chairs both ways and out from an older position");
}

void tableChecks(void) {
    greenChecks();
    chairs();
    records();
    guidance();
    whatWeHeard();
    kindness();
    puts("PASS three questions without detours, six spoken votes, both wheels, safe review and both letters home");
    cold();
    newsTravels();
    rereading();
    myRoadChecks();
    lifeChecks();
    oldNews();
    ledgers();
}
