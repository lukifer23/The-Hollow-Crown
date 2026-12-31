#ifdef NDEBUG
#undef NDEBUG
#endif
// How full everything is that can fill up. A new story needs pictures, people,
// places and a few words of the save, and each of those has room for so many.
// This says so long before one runs out, while there's still time to do it well.
#include "catalogues.h"
#include "game.h"
#include "roster.h"
#include "sight.h"
#include "savebounds.h"
#include "conversations.h"
#include "room.h"
#include <limits.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// Route queries are a reproducible budget on the handheld and in CI.
// Exercise this before anything else asks which way the doors lead.
// Previously B on the Hush map asked about 143,774 routes.
static unsigned directions;
static const Task *countedDirection(int from, int to) {
    directions++;
    return areaWay(from, to);
}
// Use the production code with a local counter, including with Zig's
// ARM linker. Ordinary game builds carry no instrumentation.
#define areaWay countedDirection
#include "../src/game/spots.c"
#undef areaWay

static void firstMap(void) {
    static Game g;
    init(&g);
    g.p.area = HUSH;
    g.page = MAP;
    g.bookTab = QUESTS;
    directions = 0;
    journalInput(&g, (Cmd){.held = B, .hit = B});
    assert(g.page == BOOK && g.row == g.p.tracked && !directions);
    g.page = MAP;
    int rows = mapRows(&g);
    assert(rows > 1 && directions < 4 * AREAS);
    directions = 0;
    for (int i = 0; i < AREAS; ++i) {
        g.p.area = i;
        int n = mapRows(&g);
        unsigned cold = directions;
        for (int j = 0; j < n; j++)
            (void)mapSpot(&g, j);
        assert(cold == directions);
    }
    // Also ensure the budget actually includes lookups.
    assert(directions > 0 && directions < 3u * AREAS * AREAS);
    printf("PASS closing Hush without a route lookup, %u first-use queries across %d maps, none on "
           "repeats\n",
           directions, AREAS);
}

// What the notice board costs to look over, which happens in the same frame as
// every save. Up to 1.33 it worked out where everything was once for every place on
// the map, and that was five times as slow as writing to the card.
static double lookOver(const Save *p) {
    double best = 1e9;
    for (int k = 0; k < 60; k++) {
        struct timespec a, b;
        clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &a);
        boardNews(p);
        clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &b);
        best = fmin(best, 1e3 * (b.tv_sec - a.tv_sec) + 1e-6 * (b.tv_nsec - a.tv_nsec));
    }
    return best;
}
static bool quickEnough(void) {
    static Game g;
    init(&g);
    double worst = 0;
    for (int area = 0; area < AREAS; area++) { // From everywhere, with nothing done yet, which is the most there is to look at
        g.p.area = area;
        int been = 0;
        int states[FAR_STOPS];
        farStates(&g.p, states);
        for (int i = 0; i < FAR_STOPS; i++) {
            assert(states[i] == farState(&g.p, i));
            been += states[i] == PLACE_BEEN;
        }
        assert(been == farFound(&g.p));
        worst = fmax(worst, lookOver(&g.p));
    }
    printf("%s looking over the notice board: %.2f ms at most, of .60\n", worst > .6 ? "FAIL" : "PASS", worst);
    return worst <= .6;
}

static void checkWords(void) {
    // Compare production masks with a deliberately slow, one-ID-at-a-time model.
    for (int n = 0; n <= 512; n++) {
        for (int word = 0; word <= 16; word++) {
            uint32_t mask = 0;
            for (int k = 0; k < 32; k++)
                if (32 * word + k < n)
                    mask |= UINT32_C(1) << k;
            assert(catalogueMask(n, word) == mask && TEST_WORD(n, word) == mask);
        }
    }
    static const uint32_t news[] = TEST_NEWS, tunes[] = TEST_TUNES;
    _Static_assert(COUNT(news) == NEWS_WORDS && COUNT(tunes) == TUNE_WORDS,
                   "Grow the test traveler alongside the saved catalogues");
    for (int i = 0; i < COUNT(tunes); i++)
        assert(tunes[i] == catalogueMask(THEMES, i));
    for (int i = 0; i < COUNT(news); i++)
        assert(news[i] == catalogueMask(NEWS_LAST, i));
    assert(catalogueMask(64, 1) == UINT32_MAX);
    assert(!catalogueMask(128, INT_MIN) && !catalogueMask(INT_MAX, INT_MAX));
    assert(!catalogueMask(INT_MIN, 1));
    assert(saveRoom() == CROWN_BANK_BYTES);
    assert(storyRoom() == 465);
    // Every scalar extension needs a unique, ordered, positive disk tag.
#define TAG(id, name, maximum) id,
    static const int progress[] = {PROGRESS(TAG)}, settings[] = {PREFERENCES(TAG)};
#undef TAG
    for (int i = 0; i < COUNT(progress); i++)
        assert(progress[i] > (i ? progress[i - 1] : 0) && progress[i] < 65536);
    for (int i = 0; i < COUNT(settings); i++)
        assert(settings[i] > (i ? settings[i - 1] : 0) && settings[i] < 65536);
}

static void checkStories(void) {
    const Save p = {0};
    for (int q = Q_POST; q < QUEST_COUNT; q++) {
        const Later *row = laterStory(q);
        assert(row && row->open && row->chapter && row->task && row->hint && row->ask);
        assert(row->letter && *row->letter && row->bits >= 0 &&
               (size_t)row->bits <= sizeof p - sizeof(unsigned) && row->bits % _Alignof(unsigned) == 0);
        assert(!laterBegun(&p, q));
        for (int j = Q_POST; j < q; j++)
            assert(laterStory(j)->bits != row->bits);
    }
    assert(!laterStory(Q_POST - 1) && !laterStory(QUEST_COUNT));
    assert(!laterStory(INT_MIN) && !laterStory(INT_MAX));
}

static void checkJobs(void) {
    assert(!jobAt(NO_JOB) && !jobAt(-1) && !jobAt(JOB_END));
    for (int id = 1; id < JOB_END; id++) {
        const Job *j = jobAt(id);
        assert(j && j->title && j->ask && j->thanks && (unsigned)j->kind < JOB_SLOTS);
        const unsigned goal = jobGoal(id);
        assert(goal < 1024);
        Save p = {0};
        // A sorting job keeps which answer you gave above its two step bits.
        const unsigned answer = jobMethod(id) == SORTING ? 1u << 2 : 0, full = goal | answer;
        assert(full < 1024);
        p.jobs[j->kind] = (unsigned)id | full << 8 | (JOB_TURNS - 1u) << 19;
        assert(validSlips(&p) && heldJob(&p, j->kind) == id);
        assert(jobProgress(&p, j->kind) == (int)full);
        p.jobs[j->kind] |= 1u << 18; // Only allowed on disk, as the needle.
        assert(!validSlips(&p));
        p.jobs[j->kind] = (unsigned)id | (jobMethod(id) == SORTING ? (goal + 1) | answer : goal + 1) << 8;
        assert(!validSlips(&p));
        if (answer) { // Nobody finishes without an answer, or with one that isn't there
            p.jobs[j->kind] = (unsigned)id | goal << 8;
            assert(!validSlips(&p));
            p.jobs[j->kind] = (unsigned)id | (goal | (REPLIES + 1u) << 2) << 8;
            assert(!validSlips(&p));
        }
        p.jobs[j->kind] = (unsigned)id | (unsigned)JOB_TURNS << 19;
        assert(!validSlips(&p));
    }
}

static void checkCatalogues(void) {
    Save p = {0};
    for (int k = 0; k < FOLK_PAGES; k++) {
        assert((unsigned)everybody[k].site < SITES);
        p.folkMet[k / 32] |= 1u << (k % 32);
        p.folkKnown[k / 32] |= 1u << (k % 32);
        assert(validFolk(&p) && folkKnown(&p, k) && folkMet(&p, k));
        for (int j = 0; j < k; j++)
            assert(everybody[k].site != everybody[j].site || everybody[k].judge != everybody[j].judge ||
                   everybody[k].pet != everybody[j].pet);
    }
    assert(folkCount(&p) == FOLK_PAGES);
    for (int k = FOLK_PAGES; k < 32 * FOLK_WORDS; k++) {
        p.folkMet[k / 32] |= 1u << (k % 32);
        assert(!validFolk(&p));
        p.folkMet[k / 32] &= ~(1u << (k % 32));
    }
    p.folkMet[0] &= ~1u;
    assert(!validFolk(&p));
    assert(!folkMet(&p, FOLK_PAGES) && !folkKnown(&p, -1) && !folkAbout(&p, INT_MAX));
    assert(!folkNear(&p, INT_MIN) && !folkTalker(FOLK_PAGES));
    p = (Save){0};
    for (int k = 0; k < 32 * TUNE_WORDS; k++) {
        unsigned bit = 1u << (k % 32);
        assert(tunesWritten(k / 32, bit) == (k < THEMES));
        p.heardTunes[k / 32] |= bit;
        assert(tuneHeard(&p, k) == (k < THEMES));
    }
    assert(!tunesWritten(-1, 1) && !tunesWritten(INT_MAX, 1));
    assert(!tuneHeard(&p, -1) && !tuneHeard(&p, THEMES));
    p = (Save){.bells = FIRST_BELLS, .moreBells = MORE_BELLS};
    for (int k = 0; k < FAR_STOPS; k++) {
        assert(bellRung(&p, k) && *bellName(k) && (unsigned)bellSite(k) < SITES);
        assert((unsigned)farStops[k].area < AREAS && sites[bellSite(k)].area == farStops[k].area);
    }
    assert(!bellRung(&p, -1) && !bellRung(&p, FAR_STOPS) && bellsRung(&p) == FAR_STOPS);
    assert(bellSite(FAR_STOPS) == -1 && !*bellName(INT_MAX));
    for (int k = 0; k < 32 * MARK_WORDS; k++) {
        uint32_t bit = UINT32_C(1) << (k % 32);
        p.visited[k / 32] |= bit;
        assert(visitedPlace(&p, k) == (k < NMARKS));
        assert(validVisits(&p) == (k < NMARKS));
        p.visited[k / 32] &= ~bit;
    }
    assert(!visitedPlace(&p, NMARKS) && !seenPlace(&p, INT_MIN));
    assert(!placeBits(-1) && !placeBits(INT_MAX));
}

_Static_assert(SITES <= SHRT_MAX && AREAS <= 1024, "Review map rows and region storage");
_Static_assert(AREAS <= UINT8_MAX + 1, "Widen wildlife area IDs before adding region 256");
_Static_assert(HOLLY_CROWN == 16 && HOLLY_CROWN < 32, "Append purchased accessories in a new word");
_Static_assert(COUNT(((QuestList *)0)->ids) == QUEST_COUNT + LIST_SIDES, "Size the journal index");
_Static_assert((int)NMARKS < -PERSONAL && PERSONAL - MAP_FLAGS > WORK_PIN &&
               WORK_PIN - JOB_SLOTS > WILD_PIN && WILD_PIN - WILD_KINDS > AREA_PIN &&
               AREA_PIN - AREAS > SPY_PIN && SPY_PIN - OUTINGS > SITE_PIN, "Overlapping pins");
_Static_assert(COUNT(((Game *)0)->enemy) == ENCOUNTERS, "Match enemy states to encounter IDs");
_Static_assert(COUNT(((Save *)0)->jobs) == JOB_SLOTS, "Extend the active job records");
_Static_assert(COUNT(((Save *)0)->shoal) == FISH_WORDS && NEW_FISH <= 4 * FISH_WORDS,
               "Reserve additional fish words");
_Static_assert(2 * ARMS < 32 && (1u << (2 * ARMS)) == ARM_READY &&
               (ARM_READY << ARMS) == SAW_CELLAR, "Separate weapon progress from choice");
_Static_assert(ALL_PETS == 4 && HOUSE_PETS == 3, "Repack pet ownership, bond and daily actions");
_Static_assert(COUNT(((Game *)0)->slotArea) == TRAVELERS && COUNT(((Game *)0)->slotState) == TRAVELERS &&
               COUNT(((Game *)0)->slotLevel) == TRAVELERS, "Extend the entire traveler shelf together");

// Catalogues grow for the lifetime of a traveler. Test their public IDs,
// encoded boundaries and display rows independently of the on-screen pools.
static void checkPossessions(void) {
    Save p = {0};
    assert(ngoods == BELL_SOUP && !item(NO_ITEM) && !item(ngoods + 1));
    assert(!changeStock(&p, NO_ITEM, 1) && !changeStock(&p, ngoods + 1, 1));
    assert(bagRows(&p) == VALLEY_GOODS);
    p.marchCatch[0] = 1;
    assert(bagRows(&p) == ngoods && listTop(ngoods - 1) + LIST_ROWS == ngoods);
    for (int i = 0; i < ngoods; i++) {
        int id = goods[i].id;
        assert(id > 0 && id <= ngoods && item(id) == goods + i);
        assert(!changeStock(&p, id, -1) && changeStock(&p, id, 99));
        assert(!changeStock(&p, id, 1) && !changeStock(&p, id, INT_MAX));
        assert(!changeStock(&p, id, INT_MIN) && stock(&p, id) == 99);
        assert(changeStock(&p, id, -99) && !stock(&p, id));
    }
    for (int i = 0; i < noutfits; i++) {
        assert(outfits[i].name && outfits[i].source && outfitRow(outfits[i].id) == i);
        for (int j = 0; j < i; j++)
            assert(outfits[j].id != outfits[i].id);
    }
    assert(!ownsFinery(&p, -1) && !ownsFinery(&p, FINERY_COUNT));
    for (int i = 0; i < FINERY_COUNT; i++) {
        assert((unsigned)finery[i].place < FINERY_PLACES && finery[i].name);
        if (i < HOLLY_CROWN)
            p.finery |= 1u << i;
        wearFinery(&p, i, true);
        assert(finerOn(&p, finery[i].place) == i && validFinery(&p) == ownsFinery(&p, i));
        wearFinery(&p, i, false);
        assert(finerOn(&p, finery[i].place) == -1 && validFinery(&p));
    }
    p.dressed = FINERY_COUNT + 1;
    assert(!validFinery(&p));
    p.dressed = 1u << (FINERY_PLACES * WORN_SHIFT);
    assert(!validFinery(&p));
    p = (Save){.flags = DEED};
    for (int i = 1; i < FURNITURE_IDS; i++) {
        const Furnishing *piece = pieceInfo(i);
        assert(piece && piece->name && piece->source);
    }
    assert(!knownDesign(&p, FURNITURE_IDS));
    p.room.item[OCHRE_JUG] = PUT_AWAY;
    assert(validLayout(&p));
    p.room.item[OCHRE_JUG] = BAY_LAST + 1;
    assert(!validLayout(&p));
    p.room.item[OCHRE_JUG] = 3u << 8 | SILL_FIRST;
    assert(!validLayout(&p));
    for (int k = 0; k < ARMS; k++) {
        p.arms = (unsigned)ARM_READY << k;
        assert(!validTrove(&p));
        p.arms |= (unsigned)ARM_STEPS << (2 * k);
        assert(validTrove(&p) && ownsArm(&p, k) && wields(&p, k));
    }
    p.arms = ARMS_BITS + 1;
    assert(!validTrove(&p));
    assert(armOf(0) < 0 && armOf(MAUL) == NUMBER_NINE && armOf(MAUL + 1) < 0);
    printf("PASS inventory: %d goods, %d outfits, %d accessories, %d arms and %d furnishings\n",
           ngoods, noutfits, FINERY_COUNT, ARMS, FURNITURE_IDS - 1);
}

static void checkLivelihoods(void) {
    Save p = {.tackle = MET_FATHOM};
    for (int k = 0; k < NEW_FISH; k++) {
        int id = k + OLD_FISH, size = fishes[id].high;
        assert(size > 0 && size < 128 && fishes[id].low <= size);
        p.shoal[k / 4] |= (unsigned)size << (7 * (k % 4));
        assert(validFish(&p) && fishBest(&p, id) == size);
    }
    for (int i = 0; i < FISH_WORDS; i++) {
        int unused = 7 * ((i == NEW_FISH / 4) ? NEW_FISH % 4 : 4);
        p.shoal[i] |= 1u << unused;
        assert(!validFish(&p));
        p.shoal[i] &= ~(1u << unused);
    }
    for (int i = 1; i <= DISHES; i++) {
        assert(dishes[i].name && dishes[i].coins > 0);
        for (int j = 0; j < IN_THE_POT; j++)
            assert((unsigned)dishes[i].needs[j] <= LARDER);
    }
    p = (Save){0};
    for (int i = 0; i < BUSINESSES; i++) {
        Business b = business(&p, i);
        assert(b.name && b.place && (unsigned)b.site < SITES && b.waiting == 0 && !b.owned);
        for (int j = 0; j < i; j++)
            assert(strcmp(business(&p, j).name, b.name));
    }
    for (int i = 0; i < TRADES_OPEN; i++) {
        assert(tradeTill(&p, i));
        for (int j = 0; j < i; j++)
            assert(tradeTill(&p, i) != tradeTill(&p, j));
    }
    printf("PASS livelihoods: %d businesses, %d dishes, %d fish (%d new records of %d)\n",
           BUSINESSES, DISHES, FISH_KINDS, NEW_FISH, 4 * FISH_WORDS);
}

// Every live object within reach must survive the broad phase. Ask
// again after a four-metre move and after moving an NPC under a
// stationary traveler. Tied prompts depend on the old order.
static int checkPrompts(Game *g) {
    int n, all;
    const uint16_t *list = nearbySites(g->p.area, g->p.x, g->p.z, &n);
    const uint16_t *area = localSites(g->p.area, &all);
    int drawn;
    const uint16_t *scene = sceneSites(g->p.area, g->p.x, g->p.z, &drawn);
    assert(drawn >= 0 && drawn <= all);
    for (int i = 0; i < drawn; ++i) {
        assert(scene[i] < SITES && couldBeIn(scene[i], g->p.area));
        assert(!i || scene[i] > scene[i - 1]);
    }
    assert(n >= 0 && n <= all);
    for (int i = 0; i < n; i++) {
        assert(list[i] < SITES && couldBeIn(list[i], g->p.area));
        assert(!i || list[i] > list[i - 1]);
    }
    for (int i = 0, j = 0, k = 0; i < all; ++i) {
        Site s = liveSite(g, area[i]);
        if (s.area == g->p.area && dist(s.x - g->p.x, s.z - g->p.z) <= SITE_RADIUS) {
            while (k < drawn && scene[k] < area[i])
                ++k;
            assert(k < drawn && scene[k] == area[i]);
        }
        if (s.area != g->p.area || dist(s.x - g->p.x, s.z - g->p.z) >= TALK_RANGE)
            continue;
        while (j < n && list[j] < area[i])
            j++;
        assert(j < n && list[j] == area[i]);
        assert(mayReachSite(g, area[i]));
    }
    return n;
}
// Walk the signed two-metre lattice, including the seams of the pass,
// southern sheets and river. Alternate aliases in both axes. Zero is
// a real vertex and so is a vertex with zero height.
static void checkRelief(void) {
    const int xs[] = {0, -2, 2, -52, 52, -256, -128, 128, 256, 512};
    const int zs[] = {0, 24, 26, -28, 76, SOUTH_EDGE, REACH_EDGE, SOUTH_ORIGIN,
                      HEART_Z + PASS_ROW * FIELD_CELL, HEART_Z + (PASS_ROW + SOUTH_SIDE) * FIELD_CELL};
    for (int i = 0; i < COUNT(xs); ++i)
        for (int j = 0; j < COUNT(zs); ++j)
            for (int k = -1; k <= 1; ++k) {
                float x = xs[i] + k * 2, z = zs[j] - k * 2;
                float a = terrainVertex(x, z);
                assert(ground(x, z) == a && ground(x, z) == a);
                float b = terrainVertex(x + 2, z + 2);
                assert(ground(x + 1, z + 1) == a * .5f + b * .5f);
                assert(ground(x + 8, z) == terrainVertex(x + 8, z));
                assert(ground(x, z - 8) == terrainVertex(x, z - 8));
                assert(ground(x, z) == a);
            }
}
static void checkPeopleAndPlaces(void) {
    checkRelief();
    // Space reserved even on a quiet day. Check the busiest outing
    // separately from the ordinary residents in the itinerary test.
    size_t memberships = AREAS * sizeof(Roster) + (AREAS + 1 + ENCOUNTERS) * sizeof(uint16_t);
    printf("Local actor and encounter indices %zu / 2048 bytes\n", memberships);
    assert(memberships <= 2048);
    for (int a = 0; a < AREAS; ++a)
        assert(__builtin_popcount(roster(a)->visitors) <= 2);
    // Enter every area, stay, and retrace the route. Include moving
    // people, before asking liveSite for their actual whereabouts.
    for (int pass = 0; pass < 2; ++pass)
        for (int a = 0; a < AREAS; ++a)
            for (int repeat = 0; repeat < 2; ++repeat) {
                int area = pass ? AREAS - 1 - a : a, count, expected = 0;
                const uint16_t *ids = localSites(area, &count);
                assert(count >= 0 && count <= SITES);
                for (int i = 0; i < SITES; ++i)
                    if (couldBeIn(i, area)) {
                        assert(expected < count && ids[expected] == i);
                        ++expected;
                    }
                assert(expected == count);
            }
    static Game g;
    init(&g);
    for (int i = 0; i < SITES; i++) {
        int a = sites[i].area;
        if (a < 0)
            continue;
        g.p.area = a;
        g.p.x = sites[i].x + TALK_RANGE + 3.999f;
        g.p.z = sites[i].z - 4;
        checkPrompts(&g);
        g.p.x -= 4;
        g.p.z += 4;
        checkPrompts(&g);
        g.p.x = sites[i].x - SITE_RADIUS - 4;
        checkPrompts(&g);
        g.p.x += 4;
        checkPrompts(&g); // Exactly at the drawing radius on a reused window.
    }
    g.p = (Save){.area = FIELD, .x = 441, .z = -58};
    int inField;
    localSites(FIELD, &inField);
    int small = checkPrompts(&g);
    assert(small < inField / 2);
    g.folk[KEEPER].station = "At the court";
    g.folk[KEEPER].at = (Point){g.p.x, g.p.z};
    assert(checkPrompts(&g) == small);
    assert(mayReachSite(&g, KEEPER));
    g.band.concert = true;
    assert(!mayReachSite(&g, KEEPER));
    const int players[] = {KEEPER, INNKEEPER, SMITH, SHEPHERD};
    for (int i = 0; i < COUNT(players); ++i) {
        Point seat = bandStool(i);
        g.p.x = seat.x;
        g.p.z = seat.z;
        int id = players[i];
        Site s = liveSite(&g, id);
        assert(s.x == seat.x && s.z == seat.z && mayReachSite(&g, id));
        checkPrompts(&g);
    }
    g.band.concert = false;
    assert(!mayReachSite(&g, KEEPER));
    for (int i = 0; i < RESIDENTS; ++i) {
        int id = actorSite(i);
        g.p.area = sites[id].area;
        if (g.p.area < 0)
            continue;
        g.folk[i].station = "Visiting";
        g.folk[i].at = (Point){g.p.x, g.p.z};
        checkPrompts(&g);
    }
    printf("PASS interaction range at %d sites. Court approach %d of %d candidates\n", SITES, small, inField);
    init(&g);
    assert(!contactMask(0) && !contactMask(CONTACTS + 1) && !contactMask(UINT_MAX));
    int questions = 0;
    for (int i = 1; i <= CONTACTS; i++) {
        unsigned mask = contactMask(i);
        assert(mask & 1);
        questions += __builtin_popcount(mask) - 1;
    }
    for (int n = 0; n < RESIDENTS; n++)
        assert((unsigned)actorSite(n) < SITES && actorIndex(actorSite(n)) == n);
    for (int i = 0; i < PLATE_COUNT; i++)
        assert((unsigned)folio[i].group < DIVISIONS);
    for (int i = 0; i < FOLK_WORDS; i++)
        g.p.folkMet[i] = g.p.folkKnown[i] = catalogueMask(FOLK_PAGES, i);
    assert(research(&g.p, PLATE_COUNT - 1) == FIELD_NOTE);
    assert(!bookHas(&g.p, PLATE_COUNT) && !bookHas(&g.p, -1));
    int leaves[PLATE_COUNT], total = 0;
    for (int group = 0; group < DIVISIONS; group++) {
        int n = leafNumbers(&g.p, group, leaves);
        for (int i = 0; i < n; i++) {
            assert((unsigned)leaves[i] < PLATE_COUNT && (!i || leaves[i] > leaves[i - 1]));
            total += leaves[i] >= LEAF_FOLK;
        }
    }
    assert(total == FOLK_PAGES);
    assert(!leafNumbers(&g.p, DIVISIONS, leaves));
    int high = 0, where = -1;
    for (int a = 0; a < AREAS; a++) {
        assert(places[a].name && *places[a].name);
        g.p.area = a;
        short ids[SPOTS_MAX];
        int n = spotList(&g, ids);
        // At capacity the public list might be silently truncating a place.
        if (n == SPOTS_MAX)
            fprintf(stderr, "Review the local map limit in %s\n", places[a].name);
        assert(n < SPOTS_MAX);
        for (int k = 0; k < n; k++) {
            assert((unsigned)ids[k] < SITES);
            for (int j = 0; j < k; j++)
                assert(ids[j] != ids[k]);
        }
        if (n > high)
            high = n, where = a;
        assert(mapSpot(&g, mapRows(&g)) == -1);
    }
    assert(where >= 0);
    printf("PASS %d contacts, %d topics, %d leaves, %d actors, %d enemy records, %d sounds\n",
           CONTACTS, questions, PLATE_COUNT, RESIDENTS, ENCOUNTERS, BAND_NOTE);
    printf("PASS %d areas, %d sites, local list sample %d of %d at %s, Game %zu Save %zu bytes\n",
           AREAS, SITES, high, SPOTS_MAX, places[where].name, sizeof(Game), sizeof(Save));
}

int main(int argc, char **argv) {
    if (argc != 1 && (argc != 2 || strcmp(argv[1], "--bounds")))
        return 2;
    world();
    firstMap();
    checkWords();
    checkStories();
    checkJobs();
    checkCatalogues();
    checkPossessions();
    checkLivelihoods();
    checkPeopleAndPlaces();
    puts("PASS stable tags, story rows, job packing, people, tunes, waybells and marks");
    // What it is, how much there is, how much there can be, and about how much ten releases use
    const struct {
        const char *name;
        int used, room, ten;
    } all[] = {
        {"jobs", JOB_END - 1, 255, 30},
        {"side notices", LIST_SIDES, 32 * SIDE_WORDS, 20},
        {"waybells", FAR_STOPS, 64, 10},
        {"furniture tags", FURNITURE_IDS - 1, 57, 10},
        {"wearable IDs", FINERY_COUNT, WORN_MASK - 1, 10},
        {"stories", QUEST_COUNT, storyRoom(), 20},
        {"people with a page", FOLK_PAGES, 32 * FOLK_WORDS, 45},
        {"marked places", NMARKS, 32 * MARK_WORDS, 20},
        {"tunes", THEMES, 32 * TUNE_WORDS, 25},
        {"bytes in the longest save", longestSave(), saveRoom(), 700},
        {"pictures in the storybook", STORY_PRINTS, 64 * PRINT_WORDS, 25},
    };
    bool full = false;
    for (int i = 0; i < COUNT(all); i++) {
        const int left = all[i].room - all[i].used;
        full |= left < all[i].ten;
        printf("%s %s: %d of %d, %d left\n", left < all[i].ten ? "FAIL" : "PASS", all[i].name, all[i].used, all[i].room, left);
    }
    if (argc == 1 && !quickEnough())
        return 1;
    return full;
}
