#include "catalogues.h"
#include "conversations.h"
#include "folio.h"
#include "memories.h"
#include "dragonroads.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// The Book of Everybody. A page for each person, each of them somewhere you can
// say hello, and all of it still there tomorrow.
static Game t;
static void tap(unsigned b) {
    step(&t, (Cmd){.hit = b, .held = b});
    step(&t, (Cmd){0});
}
static Save stranger(void) { // Been everywhere, and somehow never said hello to anybody
    Save p = beforeCrosswinds();
    p.kinds = p.winds = p.peak = 0;
    p.lamps = LAMPS_KEPT;
    // The tender is open, but the needle cannot send us across the sea yet.
    int pinda = 0;
    while (pinda < FOLK_PAGES && everybody[pinda].site != PINDA)
        pinda++;
    assert(pinda < FOLK_PAGES && !folkAbout(&p, pinda));
    p.passage = CASE_BEGUN | RIGGED | FED_CREW | ADRIFT | GUESSED_WEIGHT | NEEDLE_TEST |
                TRUE_NORTH | ROUND_SPIT | FIRST_VOYAGE | IRON_DRAW | KEPT_COURSE | 63u * CASE_NOTE;
    p.tallrain = SAILED_EAST;
    assert(validVoyage(&p) && validRain(&p) && folkAbout(&p, pinda) && !folkMet(&p, pinda));
    p.lake |= SAW_OSIER;
    p.school = ENTERED_GLASS;
    p.thirdCup = CASE_BEGUN | CASE_NOTE * CASE_NOTES | CUP_PAIRS | FOUND_HOIST |
                 WEIGHED_IN | BOTH_THREADS | LEFT_DRUM | RIGHT_DRUM | LOWER_PIN | MAUD_SAFE;
    p.amber = amberHousehold();
    p.knock |= MET_TANSY;
    p.folkMet[0] = p.folkMet[1] = p.folkMet[2] = p.folkMet[3] = 0;
    memset(p.folkKnown, 0, sizeof p.folkKnown);
    memset(p.conversations, 0, sizeof p.conversations);
    p.news[0] = p.news[1] = 0, p.news[2] &= ~(TEST_WORD(NEWS_FOLK, 2));
    p.homes &= ~MET_TIBB;
    p.tackle = p.show = p.pets = 0, p.isles &= ~MET_NOUGHT;
    p.band = 0;
    p.parlors = 0;
    p.company = p.together = 0; // Neither newcomer introductions nor walks survive this fixture
    p.skies &= ~(MET_IZZY | 15u << SNOWMEN), p.gully &= ~MET_POCKET, p.arms &= ~MET_VELVET;
    memset(p.shoal, 0, sizeof p.shoal);
    return p;
}
static void aPageEach(void) {
    int talkers = 0, places[DIVISIONS] = {0};
    for (int k = 0; k < FOLK_PAGES; k++) {
        const Plate *q = folio + LEAF_FOLK + k;
        const char *const lines[] = {q->name, q->type, q->home, q->opening, q->question, q->answer};
        for (int i = 0; i < COUNT(lines); i++) {
            assert(lines[i] && *lines[i]);
            for (const char *c = lines[i]; *c; c++)
                assert(*c >= ' ' && *c <= '~');
        }
        assert(strlen(q->opening) <= 157 && strlen(q->answer) <= 157 && strlen(q->question) <= 157);
        assert(!strstr(q->question, q->name)); // A clue doesn't tell you who it is
        assert(q->group >= BELL_FOLK || q->group == FRIENDS_BOOK);
        assert((unsigned)everybody[k].site < SITES);
        for (int j = 0; j < k; j++)
            assert(strcmp(q->name, folio[LEAF_FOLK + j].name) && strcmp(q->question, folio[LEAF_FOLK + j].question) &&
                   (everybody[j].site != everybody[k].site || everybody[j].judge != everybody[k].judge || everybody[j].pet != everybody[k].pet));
        talkers += folkTalker(k);
        places[q->group]++;
    }
    for (int s = BELL_FOLK; s < DIVISIONS; s++)
        assert(places[s]);
    // Everybody with news, and everybody with stories, is in it somewhere
    int missing = 0;
    for (int i = 0; i < SITES; i++) {
        bool has = false;
        for (int k = 0; k < FOLK_PAGES; k++)
            has |= everybody[k].site == i;
        bool person = *speakerName(i) || newsFrom(&(Save){.news = {~0u, ~0u, ~0u}}, i);
        if (person && !has && i != RIVER_WARDEN && i != THORN_THRONE && i != MA_STAND && i != RIME) { // They've got pages of their own
            fprintf(stderr, "%s isn't in the Book of Everybody\n", sites[i].name);
            missing++;
        }
    }
    assert(!missing);
    printf("PASS %d people and friends, %d with stories to ask about, and a page each\n", FOLK_PAGES, talkers);
}
// After the hearing the traveler can be a long way from the last missing
// page. Judge the snow at the heap, even at dawn, in winter or under a drawer.
static void snowBackHome(void) {
    int heap = 0;
    while (heap < FOLK_PAGES && everybody[heap].site != SNOW_HEAP)
        heap++;
    assert(heap < FOLK_PAGES);
    int snowy = 0;
    for (int day = 0; day < 15; ++day)
        for (int hour = 0; hour < 24; ++hour)
            for (int sky = 0; sky < SKIES_TO_PICK; ++sky)
                for (int winter = 0; winter <= 1; ++winter) {
                    Save p = {.area = FIELD, .sunrises = day, .clock = hour * 60 * MINUTE_TICKS,
                              .winds = sky * SKY_TODAY, .year = winter ? YEAR_TURNS | WINTER << YEAR_NOW : 0};
                    bool ready = weatherAt(&p).lying > .5f;
                    assert(skyOpen(&p, SNOW_HEAP) == ready);
                    assert(!winter || ready);
                    assert(sky != SKY_SNOWY || ready);
                    if (!winter && !sky)
                        snowy += ready;
                    p.area = HIGH_WALK;
                    assert(!weatherAt(&p).lying && !skyOpen(&p, SNOW_HEAP));
                    assert(folkAbout(&p, heap) == ready);
                }
    assert(snowy == 20); // One snowy day, 08:00 to 03:00 inclusive
}
// The needle could fill the whole book by itself, and saying hello does it.
static void sayHelloToAll(void) {
    t = (Game){.p = stranger(), .opt = {.mode = 1}};
    int n = 0;
    assert(!folkCount(&t.p) && !sideDone(&t.p, SIDE_BOOK) && !knownDesign(&t.p, BOOK_STAND) && sideOpen(&t.p, SIDE_BOOK));
    for (int day = 0; day < 40 && folkCount(&t.p) < FOLK_PAGES; day++) {
        for (int k; (k = nextFolk(&t.p)) >= 0; n++) {
            int site = folkSite(&t.p, k), was = folkCount(&t.p);
            assert(kindFolk(site) == everybody[k].site);
            assert(n < FOLK_PAGES && sideSite(&t.p, SIDE_BOOK) == site && research(&t.p, LEAF_FOLK + k) == NO_SIGN && bookHas(&t.p, LEAF_FOLK + k));
            Site s = sites[site];
            t.p.area = s.area, t.p.x = s.x, t.p.z = s.z;
            if (site == SNOW_HEAP)
                t.p.skies |= 3u << SNOW_ROLLED;
            if (!siteStands(&t, site)) {
                fprintf(stderr, "Nobody at %s in %s for %s\n", s.name, places[s.area].name, folio[LEAF_FOLK + k].name);
                abort();
            }
            Save before = t.p;
            sayHello(&t, site);
            if (!folkMet(&t.p, k)) {
                fprintf(stderr, "%s doesn't notice you\n", folio[LEAF_FOLK + k].name);
                abort();
            }
            assert(folkCount(&t.p) > was && !folkKnown(&t.p, k) && t.p.xp == before.xp && t.p.gold == before.gold);
            assert(sideDone(&t.p, SIDE_BOOK) == (folkCount(&t.p) >= ENOUGH_FOLK));
        }
        // Meet the dragons on their rounds before crediting any sketches.
        // Wait until the weather labels have been found before visiting
        // the picnic. Dudgeon remembers the storm even without a hello bit.
        if (day == 0) {
            t.p.kinds = KINDS_ASKED;
            assert(validKinds(&t.p));
        } else if (day == 1) {
            t.p.kinds = KIND_BITS;
            t.p.winds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD;
            t.p.peak = PEAK_ASKED;
            assert(validKinds(&t.p) && validWinds(&t.p) && validPeak(&t.p));
        } else if (day == 2) {
            t.p.peak = PEAK_BITS;
            assert(validPeak(&t.p));
            // Calming Dudgeon earns the entry. Visit him at home for a
            // first conversation before checking a second one below.
            for (int j = 0; j < FOLK_PAGES; ++j)
                if (everybody[j].site == BOOM_BOX) {
                    assert(folkMet(&t.p, j) && !folkKnown(&t.p, j) && folkAbout(&t.p, j));
                    t.p.area = AIRING;
                    assert(siteStands(&t, BOOM_BOX));
                    sayHello(&t, BOOM_BOX);
                    assert(!folkKnown(&t.p, j) && t.lastHello == j + 1);
                }
        }
        // Give the guide the second bearing only after it has actually
        // found Pinda. The ferry sheet itself also counts as meeting her.
        if (!(t.p.tallrain & FERRY_HOME) && (t.p.tallrain & SAILED_EAST)) {
            int seller = -1, mender = -1;
            for (int k = 0; k < FOLK_PAGES; k++) {
                if (everybody[k].site == PINDA) seller = k;
                if (everybody[k].site == TAVI) mender = k;
            }
            assert(seller >= 0 && mender >= 0 && !folkAbout(&t.p, mender));
            if (folkMet(&t.p, seller)) {
                t.p.tallrain |= FERRY_SHEET | TALL_CHART | THREE_MUFFLES | NEW_CHANNEL | FERRY_HOME;
                assert(validRain(&t.p) && folkAbout(&t.p, mender) && !folkMet(&t.p, mender));
            }
        }
        if (sandOpen(&t.p) && !quayOpen(&t.p)) {
            for (int k = 0; k < FOLK_PAGES; ++k)
                if (everybody[k].site == TAVI && folkMet(&t.p, k)) {
                    t.p.sundrift = FOUND_SANDS | MET_TAVI | TWIN_SHADE | UNDER_SAND |
                                   LATCH_FOUR | SPARE_TOOTH | SUN_GARDEN;
                    assert(validSands(&t.p) && quayOpen(&t.p));
                }
        }
        if (quayOpen(&t.p) && !farstepOpen(&t.p)) {
            int heard=0;
            for (int k = 0; k < FOLK_PAGES; ++k)
                if ((everybody[k].site == NETTY || everybody[k].site == VENN) && folkMet(&t.p,k))
                    ++heard;
            if (heard==2) {
                t.p.quay = CASE_BEGUN | 63u*CASE_NOTE | QUAY_LINKS | HOUSE_THEORY | RED_THREAD | NAMES_DRY | NAME_PROW;
                assert(validQuay(&t.p) && farstepOpen(&t.p));
            }
        }
        // The compass must find all three in Ashbank before the
        // bakery reward can count two of them as old acquaintances.
        int ridge = 0, runner = -1, maker = -1, witnesses = 0;
        for (int k = 0; k < FOLK_PAGES; k++) {
            int site = everybody[k].site;
            if ((site == WINNOW || site == LINT || site == SENNET) && folkMet(&t.p, k))
                ++ridge;
            if ((site == SIVREN || site == MINCE) && folkMet(&t.p, k))
                ++witnesses;
            if (site == PELLEN) runner = k;
            if (site == NERIS) maker = k;
        }
        assert(runner >= 0 && maker >= 0);
        if (ridge == 3 && !greyOpen(&t.p)) {
            assert(!folkAbout(&t.p, runner) && !folkAbout(&t.p, maker));
            t.p.ashbank = BREAD_DELIVERED;
            assert(validAshbank(&t.p) && folkAbout(&t.p, runner) && !folkAbout(&t.p, maker));
        } else if (folkMet(&t.p, runner) && !(t.p.bellows & PASS_FREE)) {
            assert(!folkMet(&t.p, maker) && !folkAbout(&t.p, maker));
            t.p.bellows = GREY_ARRIVAL | MET_PELLEN | OPENED_PACK | HELD_PACK;
            assert(validBellows(&t.p) && folkAbout(&t.p, maker));
        } else if (folkMet(&t.p, maker) && !debtOpen(&t.p)) {
            assert(folkMet(&t.p, runner));
            t.p.bellows = GREY_DELIVERED;
            assert(validBellows(&t.p) && debtOpen(&t.p));
        } else if (witnesses == 2 && !furnaceOpen(&t.p)) {
            // A greeting puts them in the book. It does not collect testimony.
            // Only advance the hearing after both can be found independently.
            assert(debtOpen(&t.p));
            for (int k = 0; k < FOLK_PAGES; ++k)
                if (everybody[k].site == MALKA || everybody[k].site == RUSK_PORTER)
                    assert(!folkMet(&t.p, k) && !folkAbout(&t.p, k));
            t.p.debt = HEARING_SETTLED;
            assert(validDebt(&t.p) && furnaceOpen(&t.p));
        } else if (furnaceOpen(&t.p) && !audienceOpen(&t.p)) {
            int workers = 0;
            for (int k = 0; k < FOLK_PAGES; k++) {
                if (everybody[k].site == VESKA)
                    assert(!folkMet(&t.p,k) && !folkAbout(&t.p,k));
                if (everybody[k].site == MALKA || everybody[k].site == RUSK_PORTER)
                    workers += folkMet(&t.p,k);
            }
            if (workers == 2) {
                t.p.furnace = DAWN_JAWS;
                assert(validFurnace(&t.p) && audienceOpen(&t.p));
            }
        }
        t.p.sunrises++; // Another day, another judge
        t.p.clock = 14 * 60 * MINUTE_TICKS;
    }
    for (int k = 0; k < FOLK_PAGES; k++)
        if (!folkMet(&t.p, k)) {
            fprintf(stderr, "The needle never finds %s\n", folio[LEAF_FOLK + k].name);
            abort();
        }
    assert(validFolk(&t.p) && knownDesign(&t.p, BOOK_STAND) && nextFolk(&t.p) < 0);
    // Come back later and you know them, if they've no stories to tell
    for (int k = 0; k < FOLK_PAGES; k++) {
        if (folkTalker(k) || everybody[k].site == SHOW_JUDGE || everybody[k].site == SNOW_HEAP)
            continue;
        t.lastHello = 0;
        sayHello(&t, folkSite(&t.p, k));
        if (!folkKnown(&t.p, k))
            fprintf(stderr, "Second hello missing for %s\n", folio[LEAF_FOLK + k].name);
        assert(folkKnown(&t.p, k) && research(&t.p, LEAF_FOLK + k) == FIELD_NOTE);
    }
    Save back;
    t.p = beenEverywhere();
    for (int k = 0; k < FOLK_PAGES; k++)
        t.p.folkMet[k / 32] |= 1u << k % 32, t.p.folkKnown[k / 32] |= (unsigned)(k % 3 == 0) << k % 32;
    assert(valid(&t.p) && writeSave(1, &t.p) && load(1, &back) > 0 && !memcmp(back.folkMet, t.p.folkMet, sizeof back.folkMet) && !memcmp(back.folkKnown, t.p.folkKnown, sizeof back.folkKnown));
    back.folkMet[0] &= ~1u, back.folkKnown[0] |= 1;
    assert(!validFolk(&back));
    back = t.p, back.folkMet[FOLK_PAGES / 32] |= 1u << 31;
    assert(!validFolk(&back));
    printf("PASS %d hellos, all found by the needle, and nobody forgotten\n", n);
}
static void theStand(void) {
    Save p = beenEverywhere();
    p.folkMet[0] = p.folkMet[1] = ~0u;
    p.area = HOME, p.x = 0, p.z = 2.455f;
    t = (Game){.p = p, .opt = {.mode = 1}};
    resume(&t, t.p);
    t.page = PLAY;
    assert(folkCount(&t.p) >= ENOUGH_FOLK && !siteStands(&t, BOOK_STAND_SITE));
    for (int k = 0; k < 64 && nearest(&t) != LOOM; k++) {
        Site s = liveSite(&t, LOOM);
        t.p.x = s.x + (.7f + .2f * (k / 32)) * sinf(k * PI / 16), t.p.z = s.z + (.7f + .2f * (k / 32)) * cosf(k * PI / 16);
        t.p.yaw = t.face = atan2f(s.x - t.p.x, s.z - t.p.z);
    }
    tap(A), tap(R);
    assert(t.page == ARRANGE && t.room.spot == BAY_FIRST);
    for (int n = 0; n < FURNITURE_IDS && t.room.choice != BOOK_STAND; n++)
        tap(DOWN);
    assert(t.room.choice == BOOK_STAND);
    tap(A), tap(A);
    assert(onDisplay(&t.p, BAY_FIRST) == BOOK_STAND && valid(&t.p));
    for (int n = 0; n < 6 && t.page != PLAY; n++)
        tap(B);
    assert(siteStands(&t, BOOK_STAND_SITE));
    Site s = liveSite(&t, BOOK_STAND_SITE);
    bool reached = false;
    for (int k = 0; k < 96 && !reached; k++) {
        float r = .7f + .2f * (k / 32);
        t.p.x = s.x + r * sinf(k * PI / 16), t.p.z = s.z + r * cosf(k * PI / 16);
        t.p.yaw = t.face = atan2f(s.x - t.p.x, s.z - t.p.z);
        reached = !solid(HOME, t.p.x, t.p.z, .33f) && !occupied(&t, HOME, t.p.x, t.p.z, .33f) && nearest(&t) == BOOK_STAND_SITE;
    }
    assert(reached);
    tap(A);
    assert(t.page == FIELD_GUIDE && t.folioView == LEAF_SECTIONS && t.row == LEAF_FOLK);
    // Every section can be reached from here, and every page in it
    bool seen[PLATE_COUNT] = {0};
    int list[PLATE_COUNT];
    int start = folio[t.row].group, opened = 0;
    do {
        tap(A);
        assert(t.folioView == LEAF_INDEX);
        for (int i = 0, n = leafNumbers(&t.p, folio[t.row].group, list); i < n; i++)
            seen[t.row] = true, tap(DOWN);
        tap(Y);
        assert(t.folioView == LEAF_SECTIONS);
        int left = t.row;
        tap(LEFT);
        assert((folio[t.row].group < BELL_FOLK) != (folio[left].group < BELL_FOLK));
        tap(RIGHT), t.row = left;
        tap(DOWN);
        opened++;
    } while (folio[t.row].group != start);
    assert(opened <= DIVISIONS);
    for (int k = 0; k < PLATE_COUNT; k++)
        assert(seen[k] == bookHas(&t.p, k));
    tap(B), tap(B);
    printf("PASS the stand opens at everybody, and every page in the book turns\n");
}
// Somebody who played this last week has already met a lot of people.
static void oldFriends(void) {
    Save p = beenEverywhere();
    memset(p.folkMet, 0, sizeof p.folkMet), memset(p.folkKnown, 0, sizeof p.folkKnown);
    int n = folkCount(&p);
    assert(n > 20 && valid(&p));
    Save early = {.hp = 100, .z = -27, .tea = 2};
    assert(!folkCount(&early) && !sideOpen(&early, SIDE_BOOK) && !sideDone(&early, SIDE_BOOK));
    for (int k = 0; k < FOLK_PAGES; k++) // Nobody's shown before you've been anywhere near
        assert(!bookHas(&early, LEAF_FOLK + k) || farStopOf(sites[everybody[k].site].area) == MAP_VALE);
    printf("PASS an old save has already met %d of them\n", n);
}
// A turn of the day changes a dragon's address, never the identity
// of the page. The field book and the "Where's...?" tab must agree.
static void findingFriends(void) {
    Save p = beforeCrosswinds();
    int rounds = 0;
    for (int k = 0; k < FOLK_PAGES; k++) {
        int site = everybody[k].site;
        if (site == SCORCH || site == PARCEL || (site >= RUSTY && site <= SLEET)) {
            for (int day = 0; day < 2; day++) {
                p.sunrises = day + 2;
                int who = site == PARCEL ? KIND_PARCEL : site == SCORCH ? KIND_NAN : KIND_RUSTY + site - RUSTY;
                int want = day ? KIND_SIT + who : site;
                assert(folkSite(&p, k) == want && kindFolk(want) == site && folkAbout(&p, k));
                t = (Game){.p=p, .page=FIELD_GUIDE, .row=LEAF_FOLK + k, .folioView=LEAF_PAGE};
                guideInput(&t, (Cmd){.hit=A});
                assert(t.page == PLAY && spotPin(&t) == want);
                assert(ideaArea(&t, (Idea){.kind=IDEA_PERSON, .id=k}) == sites[want].area);
                t.p.area = sites[want].area;
                assert(siteStands(&t, want) && goal(&t)->site == want);
                ++rounds;
            }
        }
        if (site >= WIND_BOARD && site <= WIND_END) {
            t = (Game){.p=p, .page=FIELD_GUIDE, .row=LEAF_FOLK + k, .folioView=LEAF_PAGE};
            t.p.winds = WINDS_ASKED;
            t.p.peak = 0;
            assert(!folkAbout(&t.p, k) && *folkAway(&t.p, k));
            guideInput(&t, (Cmd){.hit=A});
            assert(t.page == FIELD_GUIDE && !t.pin && t.notice);
            t.p = p;
            assert(folkAbout(&t.p, k));
        }
    }
    assert(rounds == 10);
    printf("PASS five dragons on both days, four labels and the storm post\n");
}
// Earlier travelers can have completed all three favors before the
// Book of Everybody existed. An empty page bit must not send them back
// to the old doorstep. The person and their number stay the same.
static void samePerson(void) {
    int found=0;
    for (int k=0; k<FOLK_PAGES; ++k) {
        int who=everybody[k].site-JUNIPER;
        if ((unsigned)who>=NEWCOMERS)
            continue;
        ++found;
        for (int place=0; place<3; ++place) {
            Save p=sharedHousehold(who);
            memset(p.folkMet,0,sizeof p.folkMet);
            memset(p.folkKnown,0,sizeof p.folkKnown);
            memset(p.news,0,sizeof p.news);
            p.clock=(place ? 13 : 4)*60*MINUTE_TICKS;
            int site=place==0 ? GARDEN_MATE : place==1 ? INDOOR_MATE : WALK_MATE;
            int area=place==0 ? FIELD : place==1 ? HOME : WINDMERE;
            if (place==2) {
                p.area=WINDMERE;
                p.together|=ALONG;
            }
            assert(folkMet(&p,k) && folkKnown(&p,k) && folkSite(&p,k)==site && folkAbout(&p,k));
            t=(Game){.p=p,.page=FIELD_GUIDE,.row=LEAF_FOLK+k,.folioView=LEAF_PAGE};
            guideInput(&t,(Cmd){.hit=A});
            assert(t.page==PLAY && spotPin(&t)==site && ideaArea(&t,(Idea){.kind=IDEA_PERSON,.id=k})==area);
            assert(!companyOpen(&t.p,JUNIPER+who) && companyOpen(&t.p,site));
        }
    }
    assert(found==NEWCOMERS);
    puts("PASS three early friendships, three current addresses, the same three pages");
}
void everybodyChecks(void) {
    samePerson();
    aPageEach();
    findingFriends();
    snowBackHome();
    sayHelloToAll();
    theStand();
    oldFriends();
}
static void openTheBook(void) {
    press(SELECT), press(RIGHT), press(RIGHT), press(X);
    assert(g.page == FIELD_GUIDE);
    press(Y);
    assert(g.folioView == LEAF_SECTIONS);
}
void readAbout(int site) {
    int k = 0;
    while (k < FOLK_PAGES && everybody[k].site != site)
        ++k;
    assert(k < FOLK_PAGES && folkKnown(&g.p, k));
    int page = LEAF_FOLK + k;
    openTheBook();
    for (int i = 0; i < 36 && folio[g.row].group != folio[page].group; i++)
        press(g.row < LEAF_FOLK ? RIGHT : UP);
    assert(folio[g.row].group == folio[page].group);
    press(A);
    assert(g.folioView == LEAF_INDEX);
    for (int i = 0; i < FOLK_PAGES && g.row != page; i++)
        press(DOWN);
    assert(g.row == page);
    press(A);
    pauseSteps(4);
    assert(g.folioView == LEAF_PAGE);
}
static void helloTo(int site, int k) {
    strollTo(site);
    press(A);
    assert(folkMet(&g.p, k) && valid(&g.p));
}
// Una's sewn some more pages into Ivi's book. The first few are easy.
void sayHelloWalk(void) {
    assert(completed(&g.p, Q_BELL) && g.p.area == HOME && sideOpen(&g.p, SIDE_BOOK));
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD);
    int met = folkCount(&g.p);
    openTheBook();
    press(RIGHT);
    assert(folio[g.row].group >= BELL_FOLK);
    while (folio[g.row].group != BELL_FOLK)
        press(UP);
    mark("allSections");
    press(A);
    assert(g.folioView == LEAF_INDEX);
    while (folkMet(&g.p, g.row - LEAF_FOLK) || everybody[g.row - LEAF_FOLK].site != SAGE)
        press(DOWN);
    mark("somebodysHere");
    press(A);
    assert(g.folioView == LEAF_PAGE && research(&g.p, g.row) == NO_SIGN);
    pauseSteps(4);
    mark("somebodyNew");
    int una = g.row - LEAF_FOLK;
    press(A);
    assert(g.page == PLAY && spotPin(&g) == SAGE); // Show me the way
    helloTo(SAGE, una);
    assert(!folkKnown(&g.p, una) && folkCount(&g.p) == met + 1);
    press(R);
    assert(g.stories.mode == QUESTIONS && !questionAt(&g, g.stories.topic).heard);
    press(A);
    assert(g.stories.mode == ANSWERING);
    pauseSteps(20);
    for (int i = 0; i < 6 && g.page != PLAY; i++)
        press(B);
    assert(g.page == PLAY && folkKnown(&g.p, una));
    readAbout(SAGE);
    assert(g.row == LEAF_FOLK + una);
    mark("unasPage");
    press(SHOT);
    assert(g.folioView == LEAF_DETAIL);
    mark("betweenFriends");
    for (int i = 0; i < 4 && g.page != PLAY; i++)
        press(B);
    assert(g.page == PLAY && valid(&g.p));
    puts("PASS the book finds somebody new, and one story later she's a friend");
}
