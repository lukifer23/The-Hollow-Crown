#include "pilot.h"
#include "charge.h"

// A new story beyond the mountain must not add a job to the first bell.
enum { FIRST_BELL_NOTICES = 24, FIRST_BELL_JOURNAL = 35 };

void noticesWalk(void) {
    init(&g);
    press(A);
    press(A);
    assert(g.page == PLAY && journalCount(&g.p) == Q_VANISHED);
    go(-3, -2.36f);
    assert(nearest(&g) == CHIMES);
    go(.54f, -3.6f);
    go(2.32f, 1);
    pauseSteps(155);
    look(-3, 1, -.15f);
    mark("byBell");
    go(1.3f, .12f);
    look(-3, 1, .12f);
    mark("frontBell");
    go(-.07f, 1);
    pauseSteps(36);
    assert(nearest(&g) == NOTICEBOARD);
    mark("pinnedNotes");
    use(NOTICEBOARD);
    assert(g.page == CONTENTS && g.index.leads && g.index.count == FIRST_BELL_NOTICES);
    mark("firstNotes");
    press(DOWN);
    press(DOWN);
    mark("boatFirst");
    press(B);
    assert(g.page == PLAY && !anyPages(g.p.leads) && g.p.tracked == Q_BELL);
    // Twenty-four notices, four of which point back to a prerequisite.
    // Try every invitation before settling on the trip to the hall.
    press(WONDER);
    assert(g.page == WHAT_NEXT && g.next.list[0].kind == IDEA_STORY);
    StoryPages offered = {0};
    for (int i = 0; i < FIRST_BELL_NOTICES - 4; ++i) {
        if (i)
            press(X);
        Idea it = g.next.list[i ? 0 : 1];
        assert(it.kind == IDEA_CHAPTER && !hasPage(offered, it.id));
        assert(journalRow(&g.p, it.id) < 0 && leadFirst(&g.p, it.id) == it.id);
        assert(hasPage(pendingStories(&g.p), it.id));
        addPage(&offered, it.id);
        if (i == 1)
            mark("secondInvitation");
    }
    press(X);
    assert(g.next.list[0].kind == IDEA_CHAPTER && g.next.list[0].id == Q_LAMP);
    mark("inTheBook");
    press(B);
    assert(g.page == PLAY && !anyPages(g.p.leads) && g.p.tracked == Q_BELL);
    use(NOTICEBOARD);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_LAST_CART && leadFirst(&g.p, Q_LAST_CART) == Q_LAST_CART);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_BUTTON && leadFirst(&g.p, Q_BUTTON) == Q_BUTTON);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_ADDRESS && leadFirst(&g.p, Q_ADDRESS) == Q_ADDRESS);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_TEETH && leadFirst(&g.p, Q_TEETH) == Q_TEETH);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_WHEEL && leadFirst(&g.p, Q_WHEEL) == Q_WHEEL);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_KNOCK && leadFirst(&g.p, Q_KNOCK) == Q_KNOCK);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_LISTENER && leadFirst(&g.p, Q_LISTENER) == Q_LISTENER);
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
    mark("easternLead");
    press(A);
    assert(g.page == MAP && g.p.tracked == Q_SHADOW && goal(&g)->site == HALL_DOOR);
    assert(g.desk.mode == JOURNEY_MAP && canTrace(&g) && g.desk.distance > 430);
    mark("leadMap");
    press(SPRINT);
    assert(g.desk.mode == TRACE_PATH);
    press(DOWN);
    mark("goalZoom");
    press(B);
    assert(g.desk.mode == JOURNEY_MAP && g.p.tracked == Q_SHADOW);
    press(B);
    assert(g.page == BOOK && g.row == Q_SHADOW);
    mark("copiedNote");
    press(A);
    assert(g.page == MAP && !g.desk.mode);
    mark("leadLocal");
    press(SPRINT);
    assert(g.desk.mode == JOURNEY_MAP && g.p.tracked == Q_SHADOW);
    press(X);
    assert(!g.desk.mode && g.regionChart);
    mark("leadRegional");
    press(SPRINT);
    assert(g.desk.mode == JOURNEY_MAP);
    press(B);
    assert(g.page == BOOK && g.row == Q_SHADOW);
    press(Y);
    mark("firstDirections");
    press(B);
    resumeTrip();
    assert(samePages(g.p.leads, onePage(Q_SHADOW)) && !g.p.watch && !g.p.passRead && !g.p.sail);
    assert(recapCount(&g.p) == 1 && journalCount(&g.p) == Q_VANISHED + 1);
    press(SELECT);
    press(SHOT);
    mark("trackedLead");
    press(SPRINT);
    assert(g.index.ids[g.index.cursor] == Q_SHADOW);
    press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_TOR);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_SHADOW);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_WINGS);
    mark("easternCry");
    press(X);
    assert(g.p.tracked == Q_WINGS && !g.p.watch && !g.p.sail);
    resumeTrip();
    seek(GILT_KID, "followNote");
    use(GILT_KID);
    assert(g.page == WIND_TALE && g.p.sail == HEARD_KID);
    press(B);
    resumeTrip();
    assert(samePages(g.p.leads, onePage(Q_SHADOW)) && g.p.tracked == Q_WINGS &&
           goal(&g)->site == ROPE_DRUM);
    // The copied lead is still available but never marked new. Follow it
    // from the suggestions once, reload, then follow from the book too.
    press(WONDER);
    for (int i = 0; i < QUEST_COUNT && g.next.list[0].id != Q_SHADOW; i++)
        press(X);
    assert(g.next.list[0].kind == IDEA_CHAPTER && g.next.list[0].id == Q_SHADOW);
    mark("oldInvitation");
    press(A);
    assert(g.page == PLAY && g.p.tracked == Q_SHADOW && g.next.lights);
    resumeTrip();
    assert(g.p.tracked == Q_SHADOW && samePages(g.p.leads, onePage(Q_SHADOW)));
    press(SELECT);
    assert(g.row == Q_SHADOW);
    press(UP);
    assert(g.row == Q_WINGS);
    mark("confirmedCry");
    press(DOWN);
    assert(g.row == Q_SHADOW);
    press(X);
    seek(HALL_DOOR, "arriveHall");
    assert(nearest(&g) == HALL_DOOR);
    press(A);
    assert(g.page == TALK && g.p.area == GREAT_HALL);
    press(A);
    resumeTrip();
    assert(!anyPages(g.p.leads) && g.p.watch == WATCH_GLASS && g.p.sail == HEARD_KID);
    press(SELECT);
    mark("confirmedHall");
    press(SPRINT);
    assert(g.index.count == FIRST_BELL_NOTICES - 2);
    mark("afterCopy");
    press(SELECT);
    assert(g.page == PLAY && valid(&g.p) && !g.p.xp && !g.p.flags);
    puts("PASS bell board, two copied leads across saves, needle to the kid and the hall, two real "
         "discoveries");
}

void referralChecks(void) {
    Game v = {0};
    resume(&v, (Save){.hp = 100, .z = -27, .tea = 2});
    const Save start = v.p;
    // The first morning has a fixed order. An unexpected posting, including
    // one for a new story, should fail here without a growing list of skips.
    static const int first[] = {
        Q_VANISHED, Q_WORKS, Q_FLEET, Q_WINDOW, Q_GARLAND, Q_SHEEP, Q_TABLE, Q_CABLE,
        Q_TERN, Q_POTS, Q_WINGS, Q_SHADOW, Q_TOR, Q_CART, Q_ORBITS, Q_VESPER, Q_AMBER,
        Q_LISTENER, Q_KNOCK, Q_WHEEL, Q_TEETH, Q_ADDRESS, Q_BUTTON, Q_LAST_CART,
    };
    _Static_assert(COUNT(first) == FIRST_BELL_NOTICES, "Specify every notice on the first board");
    for (int row = 0; row < COUNT(first); ++row) {
        int id = first[row];
        resume(&v, start);
        v.pin = -1;
        openContents(&v);
        browseContents(&v, (Cmd){.hit = SPRINT});
        assert(v.index.leads && v.index.count == FIRST_BELL_NOTICES);
        for (int i = 0; i < row; ++i)
            browseContents(&v, (Cmd){.hit = DOWN});
        assert(v.index.ids[v.index.cursor] == id && leadText(id) && leadAction(&v.p, id));
        assert(v.pin == -1 && !anyPages(v.p.leads) && v.p.tracked == start.tracked &&
               v.p.clock == start.clock);
        assert(!v.p.placesRead && !v.p.passRead && !v.p.works && !v.p.flags && !v.p.sail);
        browseContents(&v, (Cmd){.hit = X});
        int next = id == Q_FLEET                      ? Q_WORKS
                   : id == Q_TABLE                    ? Q_SCORE
                   : id == Q_ORBITS || id == Q_VESPER ? Q_SHADOW
                                                      : id;
        assert(v.page == PLAY && v.p.tracked == next && !v.pin && valid(&v.p));
        assert(journalRow(&v.p, next) >= 0 && !completed(&v.p, next));
        assert(recapCount(&v.p) == 1 && !anyPages(finishedStories(&v.p)) && !v.p.placesRead);
        Point pt;
        assert(destination(&v, &pt) && isfinite(pt.x) && isfinite(pt.z));
        if (next >= Q_VANISHED) {
            assert(samePages(activeLeads(&v.p), onePage(next)));
            assert(!strcmp(questStory(&v, next), leadText(next)));
            v.p.leads = (StoryPages){0};
            assert(!valid(&v.p));
        }
    }
    Save bad = start;
    bad.leads = onePage(Q_BELL);
    assert(!valid(&bad));
    bad.leads = onePage(Q_FLEET);
    assert(!valid(&bad));
    bad.leads = onePage(Q_TABLE);
    assert(!valid(&bad));
    bad.leads = onePage(Q_FARSTEP);
    assert(!valid(&bad) && leadFirst(&start,Q_FARSTEP)==Q_TERN);
    bad.leads = onePage(Q_SLEEVE);
    assert(!valid(&bad) && leadFirst(&start,Q_SLEEVE)==Q_TERN);
    bad.leads = onePage(Q_ASHBANK);
    // The white arch needs Emberfall. A new traveler must still follow
    // Emberfall's own chain back to the knock at the door.
    assert(!valid(&bad));
    assert(laterFirst(&start, Q_ASHBANK) == Q_EMBER);
    assert(leadFirst(&start, Q_ASHBANK) == Q_KNOCK);
    Save opened = start;
    opened.choir |= HEARD_BREATHER;
    assert(leadFirst(&opened, Q_ASHBANK) == Q_EMBER);
    opened.ember |= ENTERED_EMBER;
    assert(leadFirst(&opened, Q_ASHBANK) == Q_ASHBANK);
    assert(laterFirst(&start, Q_BELLOWS) == Q_EMBER);
    assert(leadFirst(&start, Q_BELLOWS) == Q_KNOCK);
    assert(leadFirst(&opened, Q_BELLOWS) == Q_ASHBANK);
    Save bread = opened;
    bread.ashbank |= BREAD_RISEN;
    assert(leadFirst(&bread, Q_BELLOWS) == Q_BELLOWS);
    assert(laterFirst(&start, Q_DEBT) == Q_EMBER);
    assert(leadFirst(&start, Q_DEBT) == Q_KNOCK);
    assert(leadFirst(&opened, Q_DEBT) == Q_ASHBANK);
    assert(leadFirst(&bread, Q_DEBT) == Q_BELLOWS);
    bread.bellows = GREY_DELIVERED;
    assert(leadFirst(&bread, Q_DEBT) == Q_DEBT);
    assert(laterFirst(&start, Q_FURNACE) == Q_EMBER);
    assert(leadFirst(&start, Q_FURNACE) == Q_KNOCK);
    assert(leadFirst(&opened, Q_FURNACE) == Q_ASHBANK);
    assert(leadFirst(&bread, Q_FURNACE) == Q_DEBT);
    bread.debt = HEARING_SETTLED;
    assert(leadFirst(&bread, Q_FURNACE) == Q_FURNACE);
    assert(laterFirst(&start, Q_AUDIENCE) == Q_EMBER);
    assert(leadFirst(&start, Q_AUDIENCE) == Q_KNOCK);
    assert(leadFirst(&opened, Q_AUDIENCE) == Q_ASHBANK);
    assert(leadFirst(&bread, Q_AUDIENCE) == Q_FURNACE);
    bread.furnace = DAWN_JAWS;
    assert(leadFirst(&bread, Q_AUDIENCE) == Q_AUDIENCE);
    assert(laterFirst(&start, Q_WINTER) == Q_EMBER);
    assert(leadFirst(&start, Q_WINTER) == Q_KNOCK);
    assert(leadFirst(&opened, Q_WINTER) == Q_ASHBANK);
    assert(leadFirst(&bread, Q_WINTER) == Q_AUDIENCE);
    Save sworn = bread;
    keepKey(&sworn);
    assert(leadFirst(&sworn, Q_WINTER) == Q_WINTER);
    assert(laterFirst(&start, Q_WATCHFIRE) == Q_EMBER);
    assert(leadFirst(&start, Q_WATCHFIRE) == Q_KNOCK);
    assert(leadFirst(&opened, Q_WATCHFIRE) == Q_ASHBANK);
    assert(leadFirst(&bread, Q_WATCHFIRE) == Q_AUDIENCE);
    assert(leadFirst(&sworn, Q_WATCHFIRE) == Q_WINTER);
    Save taught = sworn;
    upTheTower(&taught);
    assert(leadFirst(&taught, Q_WATCHFIRE) == Q_WINTER);
    taught.palace |= PLATE_STEP;
    assert(leadFirst(&taught, Q_WATCHFIRE) == Q_WATCHFIRE);
    bad.leads = onePage(Q_WATCHFIRE);
    assert(!valid(&bad));
    bad.leads = onePage(Q_SUPPER);
    assert(!valid(&bad) && leadFirst(&start,Q_SUPPER)==Q_TERN);
    bad.leads = onePage(Q_TRESTLE);
    assert(!valid(&bad) && leadFirst(&start,Q_TRESTLE)==Q_TERN);
    bad.leads = onePage(Q_SUNDRIFT);
    assert(!valid(&bad) && leadFirst(&start,Q_SUNDRIFT)==Q_TERN);
    bad.leads = onePage(Q_TALLRAIN);
    assert(!valid(&bad) && leadFirst(&start,Q_TALLRAIN)==Q_TERN);
    bad.leads = onePage(Q_ORBITS);
    assert(!valid(&bad));
    bad.leads = onePage(Q_VESPER);
    assert(!valid(&bad));
    bad.leads = onePage(Q_PRINTER);
    assert(!valid(&bad));
    bad.leads = onePage(Q_BASKET);
    assert(!valid(&bad));
    bad.leads = onePage(Q_LIGHT);
    assert(!valid(&bad) && leadFirst(&start, Q_LIGHT) == Q_KNOCK);
    bad.leads = onePage(Q_WATERBELL);
    assert(!valid(&bad) && leadFirst(&start, Q_WATERBELL) == Q_KNOCK);
    bad.leads = onePage(Q_STARS);
    assert(!valid(&bad) && leadFirst(&start, Q_STARS) == Q_KNOCK);
    bad.leads = onePage(Q_TEAPOT);
    assert(!valid(&bad) && leadFirst(&start, Q_TEAPOT) == Q_KNOCK);
    bad.leads = availableLeads(&bad);
    assert(valid(&bad) && journalCount(&bad) == FIRST_BELL_JOURNAL);
    int last = journalRow(&bad, Q_LAST_CART);
    assert(last >= 0 && journalId(&bad, last) == Q_LAST_CART);
    int ferry = journalRow(&bad, Q_BUTTON);
    assert(ferry >= 0 && journalId(&bad, ferry) == Q_BUTTON);
    int address = journalRow(&bad, Q_ADDRESS);
    assert(address >= 0 && journalId(&bad, address) == Q_ADDRESS);
    int tooth = journalRow(&bad, Q_TEETH);
    assert(tooth >= 0 && journalId(&bad, tooth) == Q_TEETH);
    bad.leads = withoutPages(bad.leads, onePage(Q_TEETH));
    assert(valid(&bad) && journalCount(&bad) == FIRST_BELL_JOURNAL - 1 && journalRow(&bad, Q_TEETH) < 0);
    puts("PASS every undiscovered lead, prerequisites, first destination, map pin and evidence "
         "boundaries");
}
