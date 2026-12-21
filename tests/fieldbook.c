#include "pilot.h"

static void openLeaves(void) {
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    press(X);
    assert(g.page == FIELD_GUIDE && !g.wild.binding && g.folioView == LEAF_PAGE &&
           g.row == MEADOW_HARE);
}
static void closeLeaves(void) {
    if (g.folioView != LEAF_PAGE)
        press(B);
    assert(g.folioView == LEAF_PAGE && g.page == FIELD_GUIDE);
    press(B);
    assert(g.page == BOOK);
    press(B);
    assert(g.page == PLAY);
}

// A child can learn about the north bank without ever drawing a sword.
void leavesWalk(void) {
    wildWalk();
    assert(g.p.latestNote && firstPlace(&g.p, WIND_FAWN) && !bookHas(&g.p, LEAF_VESPER));
    openLeaves();
    press(DOWN);
    assert(g.folioView == LEAF_INDEX);
    press(R);
    assert(g.row == MEADOW_HARE && g.folioView == LEAF_INDEX);
    press(DOWN);
    press(RIGHT);
    mark("trailsTab");
    press(A);
    assert(g.row == WIND_FAWN);
    press(SHOT);
    assert(g.folioView == LEAF_DETAIL);
    mark("branch");
    press(B);
    press(SPRINT);
    assert(g.folioView == LEAF_MODEL);
    mark("liveFawn");
    press(RIGHT);
    press(RIGHT);
    assert(g.folioView == LEAF_PAGE && g.row == BARLEY_GOOSE);
    mark("unseen");
    closeLeaves();
    go(0, 12);
    go(0, 33);
    go(3.8f, 38);
    look(4, 46, .14f);
    pauseSteps(10);
    assert(research(&g.p, LEAF_HOUND) == PICTURE);
    mark("watchHound");
    int hp = g.p.hp;
    for (int i = 0; i < 210 && research(&g.p, LEAF_HOUND) != FIELD_NOTE; i++)
        cmd((Cmd){0});
    assert(g.p.hp == hp && research(&g.p, LEAF_HOUND) == FIELD_NOTE &&
           g.p.latestNote == LEAF_HOUND + 1);
    mark("warning");
    press(B);
    go(0, 31);
    go(0, 12);
    assert(!g.p.weapon && !(g.p.flags & WOOD));
    resumeTrip();
    assert(!bookHas(&g.p, LEAF_KEEPER));
    openLeaves();
    press(UP);
    assert(g.row == LEAF_HOUND && g.folioView == LEAF_PAGE);
    mark("patrol");
    press(A);
    mark("watchFeet");
    press(L);
    assert(g.row == MEADOW_HARE && g.folioView == LEAF_PAGE);
    press(R);
    assert(g.row == LEAF_HOUND);
    closeLeaves();
    puts("PASS First impressions, trails index, full model, locked tabs and the stone hound's "
         "warning without a fight");
}

// Browse the actual collection of the traveler who has just made the
// round trip with Iris. No hidden sheets are forced into the index.
void companyBook(void) {
    openLeaves();
    static const char *const closeUp[PLATE_COUNT] = {
        [LEAF_REED] = "littleFriend",  [LEAF_CINDER] = "warmStone", [LEAF_ROWAN] = "sunhart",
        [LEAF_MALLOW] = "mallowPlate", [LEAF_RIME] = "oldWings",    [LEAF_BRASS] = "brassPlate",
        [LEAF_PENNY] = "pennyInk",     [LEAF_SAILBACK] = "sailInk", [LEAF_KEEPER] = "keeperInk",
        [LEAF_ROOK] = "rookInk",       [LEAF_VESPER] = "courtBird", [LEAF_TROUT] = "troutInk"};
    assert(research(&g.p, LEAF_VESPER) == FIELD_NOTE && research(&g.p, LEAF_PENNY) == FIELD_NOTE);
    bool seen[PLATE_COUNT] = {0};
    int n = 0;
    do {
        int start = g.row;
        if (folio[start].group == FRIENDS_BOOK) {
            press(DOWN);
            mark("friendsTab");
            press(A);
        }
        do {
            assert(!seen[g.row] && bookHas(&g.p, g.row));
            seen[g.row] = true;
            n++;
            if (closeUp[g.row]) {
                mark(closeUp[g.row]);
                if (g.row == LEAF_PENNY || g.row == LEAF_VESPER) {
                    press(SHOT);
                    mark(g.row == LEAF_PENNY ? "sixFeetInk" : "threeClasps");
                    press(SHOT);
                }
            }
            press(RIGHT);
        } while (g.row != start);
        press(R);
    } while (g.row != 0);
    for (int i = 0; i < PLATE_COUNT; i++)
        assert(seen[i] == bookHas(&g.p, i));
    closeLeaves();
    printf("PASS Bound %d pages from the connected journey\n", n);
}

void leafChecks(void) {
    Save old = {.hp = 100, .z = -27, .sketches = 15};
    int list[PLATE_COUNT];
    assert(valid(&old) && leafNumbers(&old, TRAILS, list) == KINDS);
    for (int i = IVI_PAGES; i < PLATE_COUNT; i++)
        assert(research(&old, i) == NO_SIGN);
    for (int tab = 1; tab < DIVISIONS; tab++)
        assert(!leafNumbers(&old, tab, list));
    Game t = {0};
    for (int i = 0; i < denCount; i++) {
        const Habitat *h = habitat + i;
        int k = h->kind;
        t.p = (Save){.hp = 100, .area = h->area, .x = h->den.x, .z = h->den.z};
        assert(closestDen(&t.p, k) == i);
        assert(fieldVisit(&t, k)->site == WILD_TARGET);
        if (k < IVI_PAGES) {
            t.p.sketches = (1u << k) - 1u;
            assert(questStep(&t, Q_WILD)->site == WILD_TARGET);
        }
        t.wild.animal[0] = (Animal){.den = i, .at = h->den};
        sighting(&t, 0, false);
        assert(firstPlace(&t.p, k) && validNotes(&t.p) && research(&t.p, k) == GLIMPSE);
        assert(t.p.latestNote == k + 1 && !t.save);
        // An existing drawing doesn't acquire a fictional first location.
        t.p = old;
        sighting(&t, 0, k < IVI_PAGES);
        if (k < IVI_PAGES)
            assert(!firstPlace(&t.p, k) && research(&t.p, k) == PICTURE);
    }
    old.observations[MEADOW_HARE] = ACTION_NOTED;
    assert(valid(&old) && research(&old, MEADOW_HARE) == FIELD_NOTE);
    old.observations[MEADOW_HARE] = DUSK_NOTED;
    assert(!valid(&old));
    old.observations[MEADOW_HARE] = 0;
    old.observations[KETTLE_CRAB] = WEST_MILL_DISTRICT;
    assert(!valid(&old));
    old.observations[KETTLE_CRAB] = 0;
    old.watched = 16;
    assert(!valid(&old));
    old.watched = 8;
    assert(!valid(&old));
    old.watched = 17;
    assert(valid(&old) && research(&old, LEAF_HOUND) == FIELD_NOTE);
    old.latestNote = LEAF_VESPER + 1;
    assert(!valid(&old));
    old.latestNote = PLATE_COUNT + 1;
    assert(!valid(&old));
    printf(
        "PASS %d field guide subjects, %d den records, early silhouettes and historical sketches\n",
        PLATE_COUNT, denCount);
}

void oldExplorer(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    assert(g.p.area == HOME && g.p.gold == 44 && g.p.xp == 1769 && g.p.partnership == 5);
    assert(!g.p.latestNote && !g.p.watched);
    for (int i = 0; i < KINDS; i++) {
        assert(!g.p.observations[i] && !firstPlace(&g.p, i));
        if (sketched(&g.p, i))
            assert(research(&g.p, i) == PICTURE);
    }
    companyBook();
    resumeTrip();
    resumeTrip();
    assert(!g.p.latestNote && (g.p.keeper & SOUND_HORN) && g.p.till == 161874);
    puts("PASS 0.70 illustrated backfill from story evidence with no invented observations");
}
