#include "pilot.h"
#include <stdlib.h>

static void openLeaves(void) {
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    press(X);
    assert(g.page == FIELD_GUIDE && !g.wild.binding && g.folioView == LEAF_PAGE &&
           g.row == MEADOW_HARE);
}
static void section(int group) {
    for (int n = 0; n < DIVISIONS && folio[g.row].group != group; n++)
        press(R);
    assert(folio[g.row].group == group);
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
    press(R); // Nothing else written yet, only shadows of the people at home
    assert(g.row >= LEAF_FOLK && g.folioView == LEAF_INDEX);
    section(TRAILS);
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
    section(TRAILS);
    assert(g.row == MEADOW_HARE && g.folioView == LEAF_PAGE);
    section(folio[LEAF_HOUND].group);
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

static void smallChecks(void) {
    for (int i = 0; i < flowerCount; i++) {
        const Bloom *b = nectarBeds + i;
        for (int night = 0; night < 2; night++) {
            Game t = {.page = PLAY,
                      .p = {.area = b->area, .clock = night * DAY_TICKS / 2, .hp = 100}};
            int k = insectAt(b, localMinute(&t.p));
            assert((k == HUSH_MOTH) == (night || b->area == BLACKROOT));
            assert(!solid(b->area, b->at.x, b->at.z, .76f));
            for (int a = 0; a < 16; a++) {
                float turn = a * PI / 8;
                t.p.x = b->at.x - 2.32f * sinf(turn);
                t.p.z = b->at.z - 2.32f * cosf(turn);
                t.p.yaw = remainderf(turn, 2 * PI);
                if (!solid(b->area, t.p.x, t.p.z, .42f) &&
                    clear(b->area, t.p.x, t.p.z, b->at.x, b->at.z))
                    break;
                assert(a != 15);
            }
            Cmd lens = {.held = L};
            t.fight.conflict = 1;
            studyWings(&t, lens);
            assert(!t.wild.glass);
            t.fight.conflict = 0;
            for (int n = 0; n < 30; n++)
                studyWings(&t, lens);
            assert(t.wild.glass == i + 1 && research(&t.p, LEAF_FAN + k) == PICTURE && !t.save);
            assert(firstPlace(&t.p, LEAF_FAN + k) && validWings(&t.p) && validNotes(&t.p));
            t.moving = true;
            studyWings(&t, lens);
            assert(!t.wild.still && !t.wild.glass);
            t.moving = false;
            for (int n = 0; n < FLOWER_STUDY; n++)
                studyWings(&t, (Cmd){0});
            assert(!t.wild.glass && t.save && research(&t.p, LEAF_FAN + k) == FIELD_NOTE);
            assert(validWings(&t.p) && validNotes(&t.p));
            t.save = 0;
            studyWings(&t, lens);
            assert(!t.save);
            if (b->area != BLACKROOT) {
                t.p.clock = night ? 0 : DAY_TICKS / 2;
                studyWings(&t, lens);
                assert(t.wild.still == 1 && !t.save);
            }
        }
    }
    printf("PASS %d garden approaches by day and night, close view, alarm, interruption and change "
           "of flight\n",
           flowerCount);
}

void leafChecks(void) {
    smallChecks();
    Save old = {.hp = 100, .z = -27, .sketches = 15};
    int list[PLATE_COUNT];
    assert(valid(&old) && leafNumbers(&old, TRAILS, list) == KINDS);
    for (int i = IVI_PAGES; i < PLATE_COUNT; i++)
        assert(research(&old, i) == NO_SIGN);
    for (int tab = 1; tab < DIVISIONS; tab++)
        assert(!leafNumbers(&old, tab, list) || list[0] >= LEAF_FOLK); // Only shadows, and only from near home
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

// Follow three visitors from an early garden to the shadow of the old tree.
// A fresh traveler never needs to arm, adopt or finish Ivi's first album.
static void observe(float x, float z, int page, const char *alive, const char *print) {
    look(x, z, .21f);
    int tones = 0;
    for (int j = 0; j < 164; j++) {
        Cmd focus = {.held = L, .hit = j ? 0 : L};
        cmd(focus);
        if (g.sound == WOOD_LOW || g.sound == WOOD_HIGH) {
            assert(g.sound == (tones ? WOOD_HIGH : WOOD_LOW));
            tones++;
        }
        if (g.wild.still == 86) {
            assert(g.wild.glass);
            markHeld(alive, focus);
        }
    }
    if (research(&g.p, page) != FIELD_NOTE) {
        fprintf(stderr, "Observation at %.2f %.2f: patch %d tick %d, level %d\n", x, z,
                g.wild.spray, g.wild.still, research(&g.p, page));
        abort();
    }
    if (page == LEAF_ECHO)
        assert(tones == 3);
    openLeaves();
    press(UP);
    assert(g.row == page);
    mark(print);
    press(A);
    assert(g.folioView == LEAF_DETAIL);
    if (page == LEAF_ECHO)
        mark("threeNotes");
    closeLeaves();
}
void nectarWalk(void) {
    init(&g);
    press(A);
    press(A);
    go(0, -24);
    observe(-3, -24, LEAF_FAN, "fanFlight", "twoEyes");
    go(0, 12);
    go(46.5f, 12);
    use(EAST_ROAD);
    go(-30, 12);
    go(-21, 10);
    go(-9, 12);
    observe(-7, 8, LEAF_DARNER, "backward", "fourOars");
    resumeTrip();
    assert(!g.p.weapon && !g.p.wings[HUSH_MOTH] && g.p.wings[FAN] && g.p.wings[DARNER]);
    go(14, 12);
    go(26, 14);
    go(35, 17);
    go(41, 13);
    go(47, 12);
    use(FOREST_ROAD);
    go(-37, 12);
    observe(-38, 14, LEAF_ECHO, "lanterns", "rootWhisper");
    resumeTrip();
    assert(!g.p.weapon && g.p.area == BLACKROOT && g.p.latestNote == LEAF_ECHO + 1);
    openLeaves();
    section(folio[LEAF_FAN].group);
    assert(g.row == LEAF_FAN);
    press(DOWN);
    press(UP);
    assert(g.folioView == LEAF_INDEX && g.row == LEAF_ECHO);
    mark("gardenIndex");
    closeLeaves();
    puts("PASS three flower studies, a low and two high notes, backward section and two reloads");
}
