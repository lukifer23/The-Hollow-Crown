#include "pilot.h"

static void inside(void) {
    press(A);
    if (g.page == TALK && sharedPlace(&g) == SHAREHOUSE)
        press(Y);
    assert(g.page == WAYSIDE && g.inspected == SHAREHOUSE);
    pauseSteps(42);
    press(X);
    assert(g.page == PLAY && g.p.area == SCHOOLROOM && !g.p.riding && valid(&g.p));
}

static void joinRing(int k) {
    assert(g.page == ROSE_WINDOW && g.school.ring == k && litRings(&g.p) == k);
    int turns = 0;
    while (nextTurn(&g.p, k)) {
        assert(++turns <= PANES / 2);
        press(nextTurn(&g.p, k) > 0 ? RIGHT : LEFT);
        pauseSteps(27);
    }
    assert(litRings(&g.p) == k + 1);
}

static void recallLesson(const char *clue, const char *secret) {
    for (int i = 0; i < recapCount(&g.p); ++i) {
        StoryCard page = storyCard(&g.p, i);
        if (page.quest != Q_WINDOW)
            continue;
        assert(strstr(page.memory, clue));
        if (secret)
            assert(!strstr(page.memory, secret) && !strstr(page.question, secret));
        return;
    }
    assert(!"missing the lesson in Story so far");
}

// Return to the old slate from the west. The story of the window
// survives the new signatures and the mouse ferry remains selected.
void newPupils(void) {
    assert((g.p.lark & EIGHTH_LIGHT) && picnicReady(g.p.picnic) && g.p.area == FIELD);
    int prev = g.p.lark;
    trailTo(-124, 83.56f);
    look(-124, 89, -.044f);
    inside();
    trailTo(-3.85f, 3.46f);
    assert(nearest(&g) == LARK_SLATE);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "counted you") && strstr(g.msg, "geography"));
    mark("fourSmallSignatures");
    press(B);
    strollTo(CLASS_EXIT);
    use(CLASS_EXIT);
    assert(g.p.area == FIELD && g.p.lark == prev && g.p.tracked == Q_BUTTON && valid(&g.p));
}

void larkWalk(void) {
    init(&g);
    press(A);
    press(A);
    assert(g.page == PLAY && !schoolKnown(&g.p) && !roadKnown(&g.p));
    const Point lane[] = {{0, -36},   {-18, -45}, {-38, -51},     {-58, -43},    {-75, -28},
                          {-94, -24}, {-90, 0},   {-90, 18},      {-90, 25},     {-105, 43},
                          {-122, 54}, {-122, 77}, {-124, 82.57f}, {-124, 83.56f}};
    for (int i = 0; i < COUNT(lane); ++i) {
        stroll(lane[i].x, lane[i].z, 0);
        if (i == 7)
            mark("schoolFord");
        if (i == 11)
            mark("oldBlueDoor");
    }
    look(-124, 89, -.044f);
    mark("schoolHouse");
    inside();
    look(0, 6.21f, -.027f);
    pauseSteps(151);
    mark("inClass");
    assert(goal(&g)->site == LARK_SLATE && g.p.tracked == Q_WINDOW);
    assert(journalRow(&g.p, Q_WINDOW) == Q_VANISHED && journalCount(&g.p) == Q_VANISHED + 1);
    press(SELECT);
    mark("earlyClass");
    press(SHOT);
    assert(g.index.count == 16 && g.index.ids[g.index.cursor] == Q_WINDOW &&
           !g.index.totals[LIST_HERE] && !g.index.totals[LIST_DONE]);
    mark("looseList");
    press(R);
    assert(g.index.filter == LIST_OPEN);
    press(R);
    assert(g.index.filter == LIST_ALL);
    press(A);
    assert(g.page == BOOK && g.row == Q_WINDOW);
    press(DOWN);
    assert(g.row == Q_BELL);
    press(UP);
    assert(g.row == Q_WINDOW);
    press(A);
    assert(g.page == MAP);
    mark("schoolPlan");
    press(A);
    assert(g.page == PLAY);
    seek(LARK_SLATE, NULL);
    look(-5.68f, 2.8f, .045f);
    press(A);
    assert(g.page == TALK && (g.p.lark & CHALK_MAP));
    recallLesson("empty", "key");
    mark("copiedChalk");
    pauseSteps(75);
    press(A);
    resumeTrip();
    assert(g.p.area == SCHOOLROOM && g.p.lark == CHALK_MAP);
    go(-3.53f, 3.59f);
    go(0, 4.035f);
    assert(nearest(&g) == ROSE_GLASS);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "empty beak"));
    mark("emptyBeak");
    press(A);
    go(3.85f, 3.46f);
    assert(nearest(&g) == CLASS_PANTRY);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "carved bird"));
    mark("carvedKey");
    press(B);
    seek(CLASS_EXIT, NULL);
    use(CLASS_EXIT);
    assert(g.p.area == FIELD && goal(&g)->site == CLASS_TARGET && classLead(&g.p) == BARGE);
    approach(CLASS_TARGET, 60, "wetPath");
    seek(CLASS_TARGET, NULL);
    look(-196, -24, .275f);
    mark("lastBoat");
    press(A);
    if (g.page == TALK && sharedPlace(&g) == BARGE)
        press(Y);
    assert(g.page == WAYSIDE && g.inspected == BARGE && roadKnown(&g.p));
    assert(journalRow(&g.p, Q_WINDOW) == Q_WORKS);
    mark("sevenClogs");
    pauseSteps(52);
    press(Y);
    assert(g.school.keel && g.p.lark == BOTH_TRACES && g.p.tracked == Q_WINDOW);
    mark("keelPrint");
    pauseSteps(91);
    press(Y);
    assert(!g.school.keel);
    press(B);
    resumeTrip();
    assert(g.p.lark == BOTH_TRACES && g.p.tracked == Q_WINDOW);
    seek(CLASS_TARGET, NULL);
    inside();
    go(0, 3.85f);
    go(-3.85f, 3.46f);
    assert(nearest(&g) == LARK_SLATE);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "little key"));
    recallLesson("Three circles", "Eight!");
    mark("chalkKey");
    press(A);
    go(0, 3.85f);
    seek(ROSE_GLASS, NULL);
    look(0, 6.21f, -.156f);
    pauseSteps(55);
    mark("westGlass");
    press(A);
    assert(g.page == ROSE_WINDOW && g.school.ring == 0 && !litRings(&g.p));
    mark("threeRings");
    press(A);
    assert(g.school.wrong && !completed(&g.p, Q_WINDOW));
    press(LEFT);
    press(Y);
    assert(g.school.help && g.school.ring == 0);
    pauseSteps(36);
    mark("followLight");
    joinRing(0);
    mark("firstBend");
    press(B);
    resumeTrip();
    assert(g.page == PLAY && g.p.area == SCHOOLROOM && litRings(&g.p) == 1);
    press(A);
    assert(g.page == ROSE_WINDOW && g.school.ring == 1);
    joinRing(1);
    press(DOWN);
    joinRing(2);
    mark("connected");
    assert(!completed(&g.p, Q_WINDOW));
    int xp = g.p.xp;
    press(A);
    assert(g.p.xp == xp + 30 && completed(&g.p, Q_WINDOW) && valid(&g.p));
    pauseSteps(73);
    mark("eightNames");
    pauseSteps(110);
    press(A);
    assert(g.page == PLAY);
    look(0, 6.2f, -.185f);
    mark("sunRoom");
    press(A);
    assert(g.page == TALK && strstr(g.msg, "tiny door"));
    mark("wingDoor");
    press(A);
    assert(g.p.xp == xp + 30);
    go(0, 3.85f);
    go(-3.85f, 3.46f);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "thumbprints"));
    recallLesson("Eight!", NULL);
    mark("signedSlate");
    press(A);
    go(0, 3.85f);
    go(3.85f, 3.46f);
    look(5.38f, 2.8f, .079f);
    use(CLASS_PANTRY);
    assert(g.page == PANTRY && g.p.tea == 2);
    press(A);
    assert(g.p.tea == 1 && g.p.stored == 1);
    mark("blueParcel");
    press(B);
    resumeTrip();
    assert(g.p.area == SCHOOLROOM && g.p.stored == 1 && completed(&g.p, Q_WINDOW));
    seek(CLASS_EXIT, NULL);
    use(CLASS_EXIT);
    assert(g.p.area == FIELD && goal(&g)->site == -1 && g.p.tracked == Q_WINDOW);
    look(-124, 89, -.046f);
    pauseSteps(115);
    mark("schoolAfter");
    press(SELECT);
    assert(g.row == Q_WINDOW);
    press(X);
    assert(g.page == BOOK && g.row == Q_BELL);
    press(X);
    resumeTrip();
    assert(g.p.tracked == Q_BELL && g.p.xp == 36 && g.p.tea == 1 && g.p.stored == 1);
    seek(KEEPER, "homeWithLight");
    resumeTrip();
    assert(g.p.area == FIELD && completed(&g.p, Q_WINDOW));
}

// All eight orientations of each ring are legitimate checkpoints. Do not
// assume the previous attempt turned them from the inside out.
void larkChecks(void) {
    Game t = {0};
    Save base = {.area = SCHOOLROOM,
                 .hp = 100,
                 .tea = 2,
                 .tracked = Q_WINDOW,
                 .placesRead = (1 << SHAREHOUSE) | (1 << BARGE),
                 .lark = BOTH_TRACES};
    assert(valid(&base));
    int direct = 0, furthest = 0;
    for (int code = 0; code < PANES * PANES * PANES; ++code) {
        t.p = base;
        t.p.lark |= code << 3;
        t.page = PLAY;
        t.save = 0;
        assert(valid(&t.p));
        interact(&t, ROSE_GLASS);
        assert(t.page == ROSE_WINDOW);
        if (litRings(&t.p) < SHUTTERS) {
            roseInput(&t, (Cmd){.hit = A});
            assert(t.school.wrong && !t.p.xp && !t.save && !completed(&t.p, Q_WINDOW));
        } else
            ++direct;
        int turns = 0;
        while (litRings(&t.p) < SHUTTERS) {
            if (t.school.help)
                roseInput(&t, (Cmd){.hit = Y});
            roseInput(&t, (Cmd){.hit = Y});
            int ring = t.school.ring;
            assert(t.school.help && ring == litRings(&t.p));
            int step = nextTurn(&t.p, ring);
            assert(step && ++turns <= SHUTTERS * (PANES / 2));
            roseInput(&t, (Cmd){.hit = step > 0 ? RIGHT : LEFT});
            assert(schoolValid(&t.p));
        }
        if (turns > furthest)
            furthest = turns;
        assert(!t.p.xp && !t.save);
        roseInput(&t, (Cmd){.hit = START});
        assert(t.page == PLAY && !!t.save == !!turns && !t.p.xp);
        interact(&t, ROSE_GLASS);
        assert(t.page == ROSE_WINDOW);
        roseInput(&t, (Cmd){.hit = A});
        assert(t.p.xp == 30 && t.save && completed(&t.p, Q_WINDOW) && valid(&t.p));
        int sealed = t.p.lark;
        roseInput(&t, (Cmd){.hit = LEFT});
        roseInput(&t, (Cmd){.hit = A});
        assert(t.page == PLAY && t.p.xp == 30 && t.p.lark == sealed);
        interact(&t, ROSE_GLASS);
        assert(t.page == TALK && t.p.xp == 30 && t.p.lark == sealed);
    }
    assert(direct == 1 && furthest == 12);
    t.page = PLAY;
    interact(&t, CLASS_PANTRY);
    assert(t.page == PANTRY && !(t.p.flags & DEED));
    pantryInput(&t, (Cmd){.hit = X});
    assert(!t.p.tea && t.p.stored == 2);
    pantryInput(&t, (Cmd){.hit = B});
    t.p.area = HOME;
    t.p.flags |= DEED;
    interact(&t, STORE);
    assert(t.page == PANTRY);
    pantryInput(&t, (Cmd){.hit = RIGHT});
    pantryInput(&t, (Cmd){.hit = X});
    assert(!t.p.stored && t.p.tea == 2);
    // The cupboard stays closed with both marks but no light.
    t.p = base;
    t.page = PLAY;
    interact(&t, CLASS_PANTRY);
    assert(t.page == TALK && t.p.tea == 2 && !t.p.stored);
    t.p.placesRead &= ~(1 << BARGE);
    assert(!valid(&t.p));
    t.p.lark = CHALK_MAP;
    assert(valid(&t.p));
    t.p.lark |= 1 << 3;
    assert(!valid(&t.p));
    t.p = base;
    t.p.lark |= EIGHTH_LIGHT;
    assert(!valid(&t.p));
    t.p.lark = 1 << GLASS_BITS;
    assert(!valid(&t.p));
    t.p.lark = KEEL_PRINT;
    t.p.placesRead &= ~(1 << SHAREHOUSE);
    assert(!valid(&t.p));
    t.p.area = FIELD;
    t.p.z = -27;
    assert(valid(&t.p));
    t.p.lark = 0;
    assert(!valid(&t.p));
    for (int n = Q_VANISHED; n <= Q_WINDOW; n++)
        for (int school = 0; school <= 1; school++) {
            Save p = {.placesRead =
                          (school ? 1 << SHAREHOUSE : 0) | (n > Q_VANISHED ? 1 << BARGE : 0),
                      .works = n == Q_WINDOW  ? MILL_FLOW
                               : n == Q_FLEET ? UNDER_MILL
                                              : 0};
            int count = n + school;
            assert(journalCount(&p) == count && journalId(&p, count) < 0 && journalId(&p, -1) < 0);
            assert(journalRow(&p, Q_WINDOW) == (school ? n : -1));
            for (int row = 0; row < count; row++) {
                int id = journalId(&p, row);
                assert(id == (row == n ? Q_WINDOW : row) && journalRow(&p, id) == row);
            }
        }
    puts("PASS Willowwood School, all 512 window starts, journals, protected clues and shared "
         "storage");
}

// The same traveler who began with Fox has already finished the paper fleet.
// Take the washed lane, find the inscription first and use the same needle
// from the far bank. The order of the rings is up to the traveler.
void graduation(void) {
    assert(g.p.xp == 1149 && g.p.gold == 191 && g.p.tracked == Q_FLEET && !schoolKnown(&g.p));
    const Point road[] = {{-7, 35},    {0, 33},     {0, 15},     {-1, 4},
                          {-1, -12},   {0, -36},    {-18, -45},  {-38, -51},
                          {-58, -43},  {-75, -28},  {-94, -24},  {-132, -17},
                          {-150, -33}, {-177, -37}, {-195, -28}, {-196, -26.8f}};
    for (int i = 0; i < COUNT(road); i++)
        stroll(road[i].x, road[i].z, SPRINT);
    look(-196, -24, .21f);
    press(A);
    if (g.page == TALK && sharedPlace(&g) == BARGE)
        press(Y);
    assert(g.page == WAYSIDE && g.inspected == BARGE && !schoolKnown(&g.p));
    press(Y);
    assert(g.school.keel && g.p.lark == KEEL_PRINT && g.p.tracked == Q_WINDOW);
    recallLesson("key in its beak", "blackboard");
    mark("keelFirst");
    press(A);
    resumeTrip();
    assert(g.p.lark == KEEL_PRINT && goal(&g)->site == CLASS_TARGET &&
           classLead(&g.p) == SHAREHOUSE);
    seek(CLASS_TARGET, NULL);
    inside();
    assert(goal(&g)->site == LARK_SLATE);
    seek(LARK_SLATE, NULL);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "little key") && g.p.lark == BOTH_TRACES);
    recallLesson("Three circles", "Eight!");
    mark("lastDrawing");
    press(A);
    seek(ROSE_GLASS, NULL);
    use(ROSE_GLASS);
    assert(g.page == ROSE_WINDOW);
    press(UP);
    assert(g.school.ring == SHUTTERS - 1);
    for (int n = 0; n < SHUTTERS; n++) {
        int ring = SHUTTERS - 1 - n;
        for (int j = 0; j < firstRay(ring); j++)
            press(RIGHT);
        if (n < SHUTTERS - 1)
            press(UP);
    }
    pauseSteps(30);
    assert(litRings(&g.p) == SHUTTERS && !completed(&g.p, Q_WINDOW));
    press(A);
    pauseSteps(62);
    press(B);
    assert(g.page == PLAY && goal(&g)->site == CLASS_EXIT);
    seek(CLASS_EXIT, NULL);
    use(CLASS_EXIT);
    assert(g.p.area == FIELD && valid(&g.p) && strstr(loosePage(&g.p),"sunhart"));
    press(SELECT);
    assert(g.row == Q_WINDOW && journalCount(&g.p) == Q_GARLAND);
    mark("wholeBook");
    press(SHOT);
    assert(g.index.totals[LIST_DONE] == Q_GARLAND);
    press(RIGHT);
    if (g.index.filter == LIST_ASIDE) // Now that there are adventures to one side
        press(RIGHT);
    assert(g.index.filter == LIST_DONE);
    mark("completeList");
    press(X);
    assert(g.page == CONTENTS);
    press(B);
    assert(g.page == BOOK && g.row == Q_WINDOW);
    press(X);
    assert(g.page == BOOK && g.hint==2);
    mark("allNineteen");
    press(B);
}
