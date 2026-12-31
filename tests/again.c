#include "conversations.h"
#include "pilot.h"
#include "charge.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// Another dawn. One finished traveler, one empty slot, and everything that
// must not cross from the first into the second.
static const Save finished = {.z = 20, .hp = 100, .area = FIELD, .gold = 321, .xp = 900, .flags = ARMED | BOSS | HATCH, .puzzle = 3, .weapon = SWORD,
                              .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
                              .table = TABLE_BITS & ~RETURNED_HOURS, .coat = 3, .hair = 2, .skin = 4, .style = 2, .features = 1,
                              .outfit = DAWN_COAT, .herbs = 9, .sunrises = 40, .stitching = {.cut = 1, .trim = 5, .streak = 2, .sign = SIGN_WING}};
static Save done(bool share) {
    Save p = finished;
    p.table = TABLE_BITS & ~(share ? RETURNED_HOURS : SHARED_DAWN);
    packName("Marigold", p.name);
    p.travels[LEDGER_SINCE] = 1;
    p.travels[LEDGER_SECONDS] = 5000;
    assert(valid(&p));
    return p;
}
static void holdA(int ticks) {
    for (int i = 0; i < ticks; i++)
        cmd((Cmd){.held = A, .hit = i ? 0 : A});
    cmd((Cmd){0});
}
static int firstJourney; // Which slot it's in
static Save kept0;
// From the title page, with the finished traveler's card in front of you.
static void chooseAnother(int souvenir, bool frames) {
    firstJourney = g.row;
    assert(g.page == TITLE && load(g.row, &kept0) > 0 && journeyDone(&kept0));
    unsigned saves = timesSaved(g.row);
    pauseSteps(20);
    if (frames)
        mark("finishedCard");
    press(Y);
    pauseSteps(10);
    if (frames)
        mark("finishedTravels");
    press(A);
    assert(g.shelf.mode == SHELF_DAWN && !g.row);
    for (int i = 0; i < souvenir; i++)
        press(RIGHT);
    assert(g.shelf.souvenir == souvenir);
    pauseSteps(10);
    if (frames)
        mark("whatComesAlong");
    // Say no both ways before saying yes.
    press(UP);
    press(A);
    assert(g.shelf.mode == SHELF_TRAVELS);
    press(A);
    for (int i = 0; i < souvenir; i++)
        press(RIGHT);
    press(DOWN);
    press(A);
    assert(g.shelf.mode == SHELF_SURE && !g.row);
    press(A);
    assert(g.shelf.mode == SHELF_DAWN);
    press(DOWN);
    press(A);
    pauseSteps(10);
    if (frames)
        mark("setOff");
    press(DOWN);
    for (int i = 0; i < 200; i++) // A quick thumb is not an answer.
        press(A);
    assert(g.shelf.mode == SHELF_SURE && !load(g.shelf.into, &(Save){0}));
    holdA(ERASE_TICKS);
    assert(g.page == CREATE && g.slot != firstJourney && !load(g.slot, &(Save){0}));
    Save now;
    assert(load(firstJourney, &now) > 0 && !memcmp(&now, &kept0, sizeof now) && timesSaved(firstJourney) == saves);
    pauseSteps(20);
    if (frames)
        mark("sameFace");
    press(A);
    assert(g.page == PLAY && g.p.again && valid(&g.p) && g.p.xp == 0 && !g.p.table);
    assert(g.p.guideChoice == kept0.guideChoice);
}
static void firstUntouched(void) {
    Save now;
    assert(load(firstJourney, &now) > 0 && !memcmp(&now, &kept0, sizeof now));
}
// Any road will do. Nobody is pointing at these.
static void wander(int site) {
    int to = sites[site].area;
    if (g.p.area == HOME) {
        trailTo(sites[LEAVE].x, sites[LEAVE].z + .4f);
        use(LEAVE);
    }
    if (g.p.area == STARLESS) { // From Nought's, the way home has three jumps in it
        go(.3f, 0);
        isleHop(2, 2.2f, -7.8f);
        isleHop(1, -1.7f, -11.6f);
        isleHop(0, 0, -17.4f);
    }
    for (int hop = 0; g.p.area != to; hop++) {
        // Owlhold has a door at each end, and the road goes through it.
        static const Task east = {0, MARCH_DOOR, ""}, west = {0, HOLD_OUT, ""};
        const Task *t = g.p.area == OWLHOLD ? to == MARCH ? &east : &west : roadTo(g.p.area, to);
        assert(t && hop < 14);
        if (t->site == CITY_RAFT && (g.p.coast & SEA_OUT)) { // Rafts like water
            trailTo(sites[BEACH_SHELL].x, sites[BEACH_SHELL].z);
            use(BEACH_SHELL);
            pauseSteps(TIDE_TURN + 10);
        }
        if (g.p.area == UNDERDEEP && t->site == DEEP_UP && g.p.z > 8) { // Round the lake, not through it
            trailTo(-14, 9);
            trailTo(sites[NOD].x, sites[NOD].z);
        }
        if (g.p.area == BLACKROOT && g.p.x > 40 && t->site != LARCH_GATE) { // Round the big roots, on the path
            static const Point path[] = {{28, 30}, {27, 17}, {20, 11}, {0, 12}, {-20, 11}, {-32, 14}};
            for (int i = 0; i < COUNT(path); i++)
                trailTo(path[i].x, path[i].z);
        }
        trailTo(sites[t->site].x, sites[t->site].z);
        int from = g.p.area;
        use(t->site);
        for (int i = 0; i < 3 && g.page != PLAY; i++)
            press(A);
        if (g.p.area == from)
            fprintf(stderr, "Site %d in %d didn't lead anywhere. %s\n", t->site, from, g.msg);
        assert(g.p.area != from && g.page == PLAY);
    }
    if (site == HILL_SEAT) {
        // The first eight lights are unmarked. For the hill, pin the
        // spot ourselves and follow the walking lights out of town.
        assert(sideSite(&g.p, SIDE_LIGHTS) == site);
        hikeTo((int)sites[site].x, (int)sites[site].z);
        return;
    }
    trailTo(sites[site].x, sites[site].z);
}
static void remember(int i, const char *word, const char *frame) {
    wander(DAWN_LIGHT + i);
    unsigned before = g.p.again;
    signSays(DAWN_LIGHT + i, word, frame);
    assert(g.p.again == (before | (unsigned)FOUND_LIGHT << i) && !againOpen(&g.p, DAWN_LIGHT + i));
}
void dawnWalk(void) {
    press(START);
    press(SHOT);
    press(SHOT);
    assert(g.page == MY_GUIDE && !g.guideRow);
    press(UP);
    press(A);
    assert(g.page == MY_TRIP && g.p.guideChoice == GUIDE_HAND);
    press(B);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    chooseAnother(LITTLE_CHAIR, true);
    assert(kept0.guideChoice == GUIDE_HAND && g.p.guideChoice == GUIDE_HAND);
    assert(broughtCoat(&g.p, DAWN_COAT) && g.p.outfit == DAWN_COAT && souvenirOf(&g.p) == LITTLE_CHAIR);
    const Site *l = sites + DAWN_LIGHT;
    trailTo(l->x - .8f, l->z - 3.4f);
    look(l->x, l->z, .06f);
    pauseSteps(240);
    mark("littleLight");
    remember(0, "learning them", "rememberThis");
    resumeTrip();
    assert(g.p.guideChoice == GUIDE_HAND);
    // Change only the new journey. The original still has Helping Hand.
    press(START);
    press(SHOT);
    press(SHOT);
    assert(g.page == MY_GUIDE && g.guideRow == GUIDE_HAND);
    press(UP);
    press(A);
    press(B);
    press(B);
    assert(g.page == PLAY && g.p.guideChoice == GUIDE_PATHFINDER);
    firstUntouched();
    Site pip = liveSite(&g, PIP);
    trailTo(pip.x + .4f, pip.z - 1.5f);
    greetReader(PIP, NULL);
    askReader("know me", "knewYoudSayThat");
    press(B);
    if (g.page == TALK)
        press(B);
    // The story knows it's been told, and so does the travels page.
    press(START);
    press(DOWN);
    press(R);
    assert(g.page == TRAVELS);
    mark("lightsSoFar");
    press(B);
    press(B);
    assert(g.page == PLAY);
    remember(1, "quiet bit", "windmereLight");
    resumeTrip();
    assert(g.p.guideChoice == GUIDE_PATHFINDER);
    // And the first journey is exactly where it was left.
    firstUntouched();
    assert(g.p.again == (SECOND_DAWN | LAST_SHARED | LITTLE_CHAIR << KEEPSAKE_SHIFT | 1 << JOURNEY_SHIFT | FOUND_LIGHT | FOUND_LIGHT << 1));
}

// Somebody who rang the bell in 0.86, before there was anywhere else to go.
void dawnOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY && journeyDone(&g.shelf.traveler[0]));
    chooseAnother(GLASS_BUTTON, false);
    firstUntouched();
    assert(g.slot == 1 && g.p.coat == kept0.coat && !memcmp(g.p.name, kept0.name, sizeof kept0.name) && g.p.outfit == kept0.outfit);
    for (int i = 0; i < noutfits; i++)
        assert(canWear(&g.p, outfits[i].id) == canWear(&kept0, outfits[i].id));
    resumeTrip();
    firstUntouched();
    puts("PASS a finished 0.86 traveler sets another one off, and stays put");
}

// The whole story, twice. This one starts where the last one stopped.
static bool second;
bool secondJourney(void) {
    return second;
}
void beginJourney(void) {
    if (!second) {
        press(A);
        press(A);
        return;
    }
    press(DOWN);
    assert(g.row == 1);
    chooseAnother(PAPER_BOAT, false);
    assert(!g.p.postscript && !g.p.turn && !g.p.roadLamps && !lettersOpen(&g.p));
}
void bothJourneys(bool share) {
    Save p = done(share);
    p.stitching = (Tailoring){0}; // The walk counts its way round the mirror from here.
    p.outfit = WAYFARER;
    // Finish the other road in the first slot. Nobody in the new
    // one has yet met a goose, signed a survey or had a free breakfast.
    postVisitFixture(&p, false, true);
    p.turn = (p.turn & ~DRY_WALK) | MAIL_COACH;
    p.postscript = GOOSE_BAG | BOTH_DELIVERED | EAST_FIRST | SHARED_MORNING | HOT_PLATE;
    assert(valid(&p) && completed(&p, Q_POSTSCRIPT));
    assert(writeSave(1, &p));
    second = true;
    odysseyWalk();
    firstUntouched();
    assert(g.slot != firstJourney && (kept0.turn & MAIL_COACH) && (g.p.turn & DRY_WALK));
    assert(g.p.postscript == (GOOSE_BAG | BOTH_DELIVERED | SHARED_MORNING));
    assert(completed(&g.p, Q_POSTSCRIPT) && completed(&kept0, Q_POSTSCRIPT));
    static const char *const words[LIGHTS] = {"learning them", "quiet bit", "says hello first", "its own song", "where it hurts", "knew the tune", "Ask who it's for", "two good answers"};
    for (int i = 0; i < LIGHTS; i++) {
        assert(!againOpen(&g.p, HILL_SEAT) && !canWear(&g.p, STORY_COAT));
        remember(i, words[i], NULL);
        resumeTrip();
    }
    int xp = g.p.xp;
    wander(HILL_SEAT);
    signSays(HILL_SEAT, "the best bit", NULL);
    assert((g.p.again & SAT_DOWN) && g.p.xp == xp + 100 && canWear(&g.p, STORY_COAT) && g.p.clock >= DAWN_LOOK && g.p.clock < DAWN_LOOK + 300);
    signSays(HILL_SEAT, "done it before", NULL);
    assert(g.p.xp == xp + 100);
    resumeTrip();
    firstUntouched();
    assert((g.p.watchfire & BELL_KEPT) && (g.p.palace & PLUMMET));
    assert((g.p.deep & (READ_UNLIT | ENTERED_UNLIT | BEAT_BIG_DIM)) ==
           (READ_UNLIT | ENTERED_UNLIT));
    assert((g.p.again & SAT_DOWN) && g.p.xp == xp + 100 && canWear(&g.p, STORY_COAT));
    assert(journeyDone(&g.p) && !(g.p.again & (share ? LAST_RETURNED : LAST_SHARED)));
    printf("PASS two whole journeys, one after %s, and the first slot byte for byte the same\n", share ? "sharing" : "giving back");
}

static Game t;
static void packing(void) {
    for (int share = 0; share < 2; share++)
        for (int keep = 0; keep < SOUVENIRS; keep++) {
            Save old = done(share);
            old.guideChoice = (share * SOUVENIRS + keep) % GUIDE_CHOICES;
            if (keep == 2) {
                upTheTower(&old);
                old.palace |= PLATE_STEP | PLUMMET;
                old.watchfire = ROAD_CLEAR | GUARD_CLEAR | WINTER_FRAME | BELL_KEPT | LETTER_LANDED;
                old.whiteTrip = 4;
                old.lastTrip = 4 | THREAD_MODE;
                postVisitFixture(&old, share, true);
                old.postscript = GOOSE_BAG | BOTH_DELIVERED | (share ? EAST_FIRST : 0);
                assert(valid(&old));
            }
            if (keep == WOODEN_SPOON) {
                // A spoon can come along. The actual supper and pan,
                // even in the spare roll, belong to the first traveler.
                old.weapon = MAUL;
                old.maul = 1;
                old.arms = 255 | 14 * ARM_READY | OWL_CARVED * LAMP_STEP | LONG_READY;
                old.outfit = WARDEN_PLATE;
                old.knock |= ENTERED_BOUGH, old.hold = HOLD_BITS, old.march = MARCH_BITS, old.marchSites = MARCH_SIGHTS;
                old.choir = MET_WARDEN * 2 - 1, old.crypt = READ_WARNING | ENTERED_CRYPT;
                old.oddities = ODD_BITS;
                old.xp = 12852;
                old.crafting = 75;
                old.pot = (KNOWS_DISH << STAR_JAM) | STAR_JAM * MEAL;
                old.spare = tieRoll(&old);
                assert(valid(&old) && panInHand(&old) && old.spare && fedOn(&old, STAR_JAM));
            }
            Save was = old, now = dawnAgain(&old, keep), disk;
            assert(!panInHand(&now) && !now.arms && !now.oddities && !now.pot && !now.spare);
            assert(!ownsLongwatch(&now) && canWear(&now, WARDEN_PLATE) == (keep == WOODEN_SPOON)); // The plate comes along. The sword is still down there
            assert(now.guideChoice == old.guideChoice);
            assert(!now.palace && !now.watchfire && !now.whiteTrip && !now.lastTrip);
            assert(!now.postscript && !now.turn && !now.roadLamps);
            assert(!memcmp(&old, &was, sizeof old) && valid(&now));
            assert(souvenirOf(&now) == keep && journeysBefore(&now) == 1 && !lightsFound(&now) && !nextLight(&now));
            assert(!!(now.again & LAST_SHARED) == share && !!(now.again & LAST_RETURNED) == !share);
            // Take away what was meant to come. What's left is a new traveler.
            Save plain = now;
            plain.coat = plain.hair = plain.skin = plain.style = plain.features = plain.outfit = 0;
            plain.stitching = (Tailoring){0};
            memset(plain.name, 0, sizeof plain.name);
            plain.again = plain.trunk = 0;
            plain.guideChoice = USE_HANDHELD;
            assert(!memcmp(&plain, &(Save){.z = -27, .hp = 100, .tea = 2}, sizeof plain));
            assert(now.coat == 3 && now.hair == 2 && now.skin == 4 && now.style == 2 && now.features == 1 && now.stitching.sign == SIGN_WING);
            for (int i = 0; i < noutfits; i++)
                assert(canWear(&now, outfits[i].id) == canWear(&old, outfits[i].id));
            for (int i = 0; i < CLOAK_SIGNS; i++)
                assert(knowsSign(&now, i) == knowsSign(&old, i));
            StoryPages pages = finishedStories(&now), none = finishedStories(&(Save){.z = -27, .hp = 100, .tea = 2});
            assert(samePages(pages, none));
            for (int c = 0; c < CONTACTS; c++)
                assert(!now.conversations[c]);
            now.travels[LEDGER_SINCE] = 1;
            assert(writeSave(0, &now) && load(0, &disk) > 0 && !memcmp(&disk, &now, sizeof disk));
        }
    // Round and round. The count stops, and the trunk never gets lighter.
    Save p = done(true);
    for (int i = 1; i < 12; i++) {
        unsigned trunk = p.trunk;
        p = dawnAgain(&p, i % SOUVENIRS);
        assert(valid(&p) && journeysBefore(&p) == (i < MOST_JOURNEYS ? i : MOST_JOURNEYS) && (p.trunk & trunk) == trunk);
        Save on = done(i % 2);
        on.again = p.again;
        on.trunk = p.trunk;
        assert(valid(&on));
        p = on;
    }
    puts("PASS what comes along, what stays behind, and twelve times round");
}
// Each souvenir has one person who knows it, and nobody mentions the others.
static void keptThings(void) {
    static const struct { int site; const char *ask; } who[SOUVENIRS] = {
        {TUCK, "spoon"}, {QUILL, "boat"}, {MARRAM, "button"}, {NOD, "chair?"}};
    for (int keep = -1; keep < SOUVENIRS; ++keep)
        for (int person = 0; person < SOUVENIRS; ++person) {
            static Game v;
            Save old = done(keep & 1), p = keep < 0 ? (Save){.z = -27, .hp = 100, .tea = 2} : dawnAgain(&old, keep);
            memset(&v, 0, sizeof v);
            v.p = p;
            v.dialog = who[person].site;
            int found = 0;
            for (int row = 0; row < questionCount(&v); ++row)
                found += strstr(questionAt(&v, row).question, who[person].ask) != NULL;
            assert(found == (keep == person));
        }
    puts("PASS a spoon, a boat, a button and a chair, each known by whoever made it");
}
static void oddRecords(void) {
    Save p = dawnAgain(&(Save){.table = TABLE_BITS & ~RETURNED_HOURS, .hp = 100}, 0), q;
    int bad = 0;
    for (unsigned k = 0; k < 1u << 18; k++) {
        q = p;
        q.again = k;
        q.trunk = 0;
        bool ends = !(k & LAST_SHARED) != !(k & LAST_RETURNED);
        bool ok = !k || (!(k >> 17) && (k & SECOND_DAWN) && ends && (k >> JOURNEY_SHIFT & 7) && (!(k & SAT_DOWN) || (k & ALL_LIGHTS) == ALL_LIGHTS));
        assert(validAgain(&q) == ok);
        bad += !ok;
    }
    assert(bad > 200000);
    for (int i = 0; i < 32; i++) {
        q = p;
        q.trunk = 1u << i;
        assert(validAgain(&q) == ((i >= 1 && i <= TRUNK_COATS) || (i >= TRUNK_SIGNS + SIGN_HARE && i < TRUNK_SIGNS + CLOAK_SIGNS)));
        q.again = 0;
        assert(!validAgain(&q));
    }
    puts("PASS 262144 odd records of another dawn, and every lid of the trunk");
}
// The chapter list can be opened from the light's own district. A pin
// for the district itself goes away as soon as you go back to play.
static void nextOnTheHill(const Save *p, int site) {
    static Game view;
    assert(againOpen(p, site) && sideOpen(p, SIDE_LIGHTS));
    const Site *lamp = sites + site;
    resume(&view, *p);
    followSide(&view, SIDE_LIGHTS, true);
    assert(view.page == FAR_MAP && view.far.at == farStopOf(lamp->area));
    farMapInput(&view, B);
    assert(view.page == PLAY && spotPin(&view) == site);
    view.p.area = lamp->area;
    view.p.x = lamp->x + 4;
    view.p.z = lamp->z;
    view.target = -1;
    reachArea(&view);
    reachSpot(&view);
    Point q;
    assert(spotPin(&view) == site && destination(&view, &q));
    assert(q.x == lamp->x && q.z == lamp->z && goal(&view)->site == site);
    view.target = site;
    reachSpot(&view);
    assert(!view.pin && view.p.again == p->again && view.p.xp == p->xp);
}

static void eightLights(void) {
    Save first = {.z = -27, .hp = 100, .tea = 2};
    for (int i = 0; i <= LIGHTS; i++) {
        const Site *s = sites + DAWN_LIGHT + i;
        assert(!solid(s->area, s->x, s->z, .5f) && !signedDanger(s->area) && !againOpen(&first, DAWN_LIGHT + i));
        if (outside(s->area)) // Nobody has to swim for one
            assert(s->area == MARCH || countryGround(s->area, s->x, s->z) > -.4f);
        for (int k = 0; k < SITES; k++)
            assert(k == DAWN_LIGHT + i || sites[k].area != s->area || dist(sites[k].x - s->x, sites[k].z - s->z) > 2.5f);
    }
    // Any order at all. Only the last one opens the hill.
    for (int first8 = 0; first8 < LIGHTS; first8++) {
        t = (Game){.page = PLAY, .p = dawnAgain(&(Save){.table = TABLE_BITS & ~SHARED_DAWN, .hp = 100}, 1)};
        for (int i = 0; i < LIGHTS; i++) {
            assert(!againOpen(&t.p, HILL_SEAT) && lightsFound(&t.p) == i);
            nextOnTheHill(&t.p, DAWN_LIGHT + nextLight(&t.p));
            const char *line = againVisit(&t, DAWN_LIGHT + (first8 + 3 * i) % LIGHTS);
            assert(line && strlen(line) <= 157 && valid(&t.p));
            char out[64];
            lightLine(&t.p, out, sizeof out);
            assert(strlen(out) < 44);
        }
        assert(againOpen(&t.p, HILL_SEAT) && nextLight(&t.p) < 0 && !canWear(&t.p, STORY_COAT));
        nextOnTheHill(&t.p, HILL_SEAT);
        assert(strlen(againVisit(&t, HILL_SEAT)) <= 157 && canWear(&t.p, STORY_COAT) && t.p.xp == 100 && t.newOutfit == outfitRow(STORY_COAT));
        assert(!sideOpen(&t.p, SIDE_LIGHTS) && sideDone(&t.p, SIDE_LIGHTS));
        int days = t.p.sunrises;
        assert(strlen(againVisit(&t, HILL_SEAT)) <= 157 && t.p.xp == 100 && t.p.clock == DAWN_LOOK && t.p.sunrises == days + 1);
    }
    // The coat goes in the trunk like any other.
    Save p = done(true);
    p.again = t.p.again;
    Save next = dawnAgain(&p, 2);
    assert(canWear(&next, STORY_COAT) && !(next.again & SAT_DOWN) && !againOpen(&next, HILL_SEAT));
    // One piece for the cottage, once there is a cottage.
    assert(!knownDesign(&next, SOUVENIR));
    next.flags = DEED;
    assert(knownDesign(&next, SOUVENIR) && !strcmp(pieceName(&next, SOUVENIR), souvenirName(2)));
    first.flags = DEED;
    assert(!knownDesign(&first, SOUVENIR));
    puts("PASS eight lights in any order, a hill and a coat");
}
void dawnChecks(void) {
    packing();
    keptThings();
    oddRecords();
    eightLights();
}
