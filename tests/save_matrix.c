#ifdef NDEBUG
#undef NDEBUG
#endif
// Read ordinary journeys through the shipping input parser. At every durable
// request, check the canonical record in a separate, rotating three-slot store.
// No hand-edited files are used for the route. The final case deliberately
// combines valid high-water marks to exercise tags not seen together in play.
#include "platform.h"
#include "conversations.h"
#include "earnings.h"
#include "level.h"
#include "savebounds.h"
#include "room.h"
#include "trove.h"
#include <assert.h>
#include <sys/stat.h>
#include <limits.h>
#include <sys/wait.h>
#include <stdlib.h>
#include "compass.h"
#include "opening.h"
#include "bankcopy.h"

#define FIELD(n, max) + 1
enum { FIRST_TAG = 16 + 4 * (3 FIELDS(FIELD)) };
#undef FIELD

void readJournal(Save saved, int n);
void listenHere(const Game *g);
void readMemory(const Game *g);
void reportTalk(const char *route);
void checkTrip(const Game *g);
void checkGrowth(Save p);
void journalReport(const char *route);

static Game g;
static unsigned generations[TRAVELERS];
static int largest;
static bool compareBanks;
static uint32_t word(const unsigned char *p) {
    return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24;
}

static int readBank(int slot, unsigned revision, unsigned char *bytes) {
    char name[64];
    snprintf(name, sizeof name, "mirror/dawn-%d-%u.save", slot, revision % 2);
    FILE *f = fopen(name, "rb");
    assert(f);
    int n = (int)fread(bytes, 1, CROWN_BANK_BYTES + 1, f);
    assert(!ferror(f) && !fclose(f));
    assert(n >= FIRST_TAG + 4 && n <= longestSave() && n <= saveRoom());
    assert((n - FIRST_TAG - 4) % 8 == 0);
    assert(word(bytes) == 0x4e574144u && word(bytes + 4) == 29);
    assert(word(bytes + 8) == (unsigned)slot && word(bytes + 12) == revision);
    unsigned last = 0;
    for (int i = FIRST_TAG; i < n - 4; i += 8) {
        uint32_t tag = word(bytes + i);
        assert(tag > last);
        last = tag;
    }
    // In explicit direct-vs-joined comparisons retain every canonical
    // bank, including both writes of each round trip. Nothing on release.
    if (compareBanks) {
        FILE *report = fopen("mirror/history", "ab");
        assert(report);
        assert(fwrite(&n, sizeof n, 1, report) == 1);
        assert(fwrite(bytes, 1, n, report) == (size_t)n && !fclose(report));
    }
    if (largest < n)
        largest = n;
    return n;
}

static void compare(const Save *p, const Save back) {
    // Compare semantic state, as well as checking idempotence on disk. A
    // writer that forgets a newly assigned word can still be idempotent.
#define SAME(k, max) assert(back.k == p->k);
    FIELDS(SAME)
#define TAG(id, k, max) SAME(k, max)
    PROGRESS(TAG)
#undef TAG
#undef SAME
    assert(back.x == p->x && back.z == p->z && back.yaw == p->yaw);
    assert(samePages(back.leads, savedLeads(p)));
    assert(samePages(activeLeads(&back), activeLeads(p)));
    assert(samePages(bookPages(&back), bookPages(p)));
#define ARRAY(k) assert(!memcmp(back.k, p->k, sizeof back.k))
    ARRAY(folkMet);
    ARRAY(folkKnown);
    ARRAY(visited);
    ARRAY(roads);
    ARRAY(farRead);
    ARRAY(heardTunes);
    ARRAY(room.item);
    ARRAY(jobs);
    ARRAY(conversations);
    ARRAY(recovered);
    ARRAY(news);
    ARRAY(heard);
    ARRAY(travels);
    assert(p->here == back.here && p->active == back.active);
    ARRAY(observations);
    ARRAY(wings);
    ARRAY(roadLife);
    ARRAY(wildLife);
    ARRAY(shoal);
    ARRAY(marchCatch);
    ARRAY(marchBest);
    ARRAY(valves);
    ARRAY(us);
    ARRAY(name);
#undef ARRAY
    for (int i = 0; i < MAP_FLAGS; i++) {
        MapFlag a = p->flagsOnMap[i], b = back.flagsOnMap[i];
        assert(a.set == b.set && (!a.set || (a.x == b.x && a.z == b.z)));
    }
#define CHECK(k) assert(back.k == p->k)
    CHECK(breakfast);
    CHECK(line);
    CHECK(lamps);
    CHECK(teaSet);
    CHECK(borrowers);
    CHECK(sail);
    CHECK(watch);
    CHECK(carriage);
    CHECK(chimes);
    CHECK(skyworks);
    CHECK(keeper);
    CHECK(amber);
    CHECK(dispatch);
    CHECK(listener);
    CHECK(printer);
    CHECK(boughSites);
    CHECK(knock);
    CHECK(hold);
    CHECK(march);
    CHECK(marchSites);
    CHECK(tracks);
    CHECK(crypt);
    CHECK(frost);
    CHECK(briar);
    CHECK(wild);
    CHECK(court);
    CHECK(huntPay);
    CHECK(rival);
    CHECK(inn);
    CHECK(innTill);
    CHECK(innLarder);
    CHECK(ember);
    CHECK(deep);
    CHECK(coast);
    CHECK(city);
    CHECK(table);
    CHECK(again);
    CHECK(trunk);
    CHECK(followArea);
    CHECK(followNotice);
    CHECK(followFriend);
    CHECK(guideChoice);
    CHECK(wheel);
    CHECK(lid);
    CHECK(homes);
    CHECK(sweetTill);
    CHECK(club);
    CHECK(clubPay);
    CHECK(fishPay);
    CHECK(ferryWalk);
    CHECK(patch);
    CHECK(finds);
    CHECK(barrow);
    CHECK(spoor);
    CHECK(bells);
    CHECK(moreBells);
    CHECK(calls);
    CHECK(bowlTill);
    CHECK(bakeryTill);
    CHECK(visits);
    CHECK(toastTill);
    CHECK(quietTill);
    CHECK(cocoaTill);
    CHECK(frames);
    CHECK(peak);
    CHECK(loft);
    CHECK(gooseTime);
    CHECK(shuttleTime);
    CHECK(roost);
    CHECK(roostRoom);
    CHECK(night);
    CHECK(riverCase);
    CHECK(minuteCase);
    CHECK(trials);
    CHECK(convoy);
    CHECK(parcels);
    CHECK(picnic);
    CHECK(braid);
    CHECK(thirdCup);
    CHECK(curtain);
    CHECK(school);
    CHECK(hammer);
    CHECK(spare);
    CHECK(thursday);
    CHECK(passage);
    CHECK(tallrain);
    CHECK(sundrift);
    CHECK(quay);
    CHECK(farstep);
    CHECK(sleeve);
    CHECK(pearYard);
    CHECK(ashbank);
    CHECK(bellows);
    CHECK(debt);
    CHECK(furnace);
    CHECK(audience);
    CHECK(palace);
    CHECK(winds);
    CHECK(kinds);
    CHECK(warm);
    CHECK(post);
    CHECK(hop);
    CHECK(threads);
    CHECK(parlors);
    CHECK(together);
    CHECK(teapot);
    CHECK(wave);
    CHECK(playtime);
    CHECK(topsy);
    CHECK(um);
    CHECK(skyful);
    CHECK(made);
    CHECK(fairBest);
    CHECK(lake);
    CHECK(band);
    CHECK(year);
    CHECK(spied);
    CHECK(gully);
    CHECK(skies);
    CHECK(pets);
    CHECK(second);
    CHECK(thanks);
    CHECK(snug);
    CHECK(games);
    CHECK(pot);
    CHECK(show);
    CHECK(showbook);
    CHECK(isles);
    CHECK(tackle);
    CHECK(boxTune);
    CHECK(arms);
    CHECK(oddities);
    CHECK(keeping);
    CHECK(company);
    CHECK(cottage);
    CHECK(finery);
    CHECK(dressed);
    CHECK(choir);
    CHECK(hushfins);
    CHECK(eels);
    CHECK(soup);
    CHECK(storedHush);
    CHECK(storedEels);
    CHECK(storedSoup);
    CHECK(pupDay);
    CHECK(latestNote);
    CHECK(watched);
    CHECK(partnership);
    CHECK(till);
    CHECK(shore);
    CHECK(passRead);
    CHECK(followPlace);
    CHECK(viaSign);
    CHECK(followFlag);
    CHECK(followWork);
    CHECK(room.read);
    CHECK(stitching.cut);
    CHECK(stitching.trim);
    CHECK(stitching.streak);
    CHECK(stitching.sign);
#undef CHECK
}

static int roundTrip(const Save *p, int slot) {
    unsigned char first[CROWN_BANK_BYTES + 1], next[CROWN_BANK_BYTES + 1];
    assert(storage("mirror") && timesSaved(slot) == generations[slot]);
    assert(valid(p) && writeSave(slot, p));
    if (generations[slot] % 32 == 0) {
        int states[FAR_STOPS];
        farStates(p, states);
        for (int k = 0; k < FAR_STOPS; k++)
            assert(states[k] == farState(p, k));
    }
    int n = readBank(slot, ++generations[slot], first);
    Save back = {0};
    assert(load(slot, &back) == SLOT_READY && valid(&back));
    compare(p, back);
    assert(writeSave(slot, &back));
    assert(readBank(slot, ++generations[slot], next) == n);
    // Only generation and CRC can differ.
    assert(!memcmp(first, next, 12) && !memcmp(first + 16, next + 16, n - 20));
    for (int i = 0; i < TRAVELERS; i++)
        assert(timesSaved(i) == generations[i]);
    assert(storage("live"));
    return n;
}

static void experience(Save p) {
    int cases[] = {0, 1, 49, 50, 399, 400, 9590, 9592, 9998, 9999, 10000, 10001,
                   65535, 65536, 99949, 99950, MAX_XP - 1, MAX_XP};
    int bytes = 0;
    for (int i = 0; i < COUNT(cases); i++) {
        int slot = i % TRAVELERS;
        p.xp = cases[i] ? cases[i] - 1 : 0;
        gainExperience(&p, cases[i] ? 1 : 0);
        assert(p.xp == cases[i]);
        checkGrowth(p);
        int size = roundTrip(&p, slot);
        if (!i)
            bytes = size;
        bool more = p.xp > FIRST_XP;
        assert(size == bytes + (more ? 8 : 0));
        unsigned char b[CROWN_BANK_BYTES + 1];
        assert(storage("mirror") && readBank(slot, generations[slot], b) == size);
        assert(word(b + 16 + 9 * 4) == (more ? FIRST_XP : (unsigned)p.xp));
        int extras = 0;
        for (int j = FIRST_TAG; j < size - 4; j += 8)
            if (word(b + j) == 0x200081u) {
                extras++;
                assert(word(b + j + 4) == (unsigned)(p.xp - FIRST_XP));
            }
        assert(extras == more && storage("live"));
    }
    p.xp = 9990;
    gainExperience(&p, 9);
    gainExperience(&p, 1);
    gainExperience(&p, 25);
    assert(p.xp == 10025 && p.xp / 50 + 1 == 201);
    roundTrip(&p, 1);
    char award[80] = "A full purse";
    appendEarnings(award, sizeof award, 0, 0);
    assert(!strstr(award, "+0") && strstr(award, "XP full"));
    Game *owner = &g;
    const Save last = owner->p;
    owner->p = p;
    owner->p.xp = MAX_XP - 1;
    owner->p.gold = 9999;
    int bonus = damage(owner, SWORD);
    gainExperience(&owner->p, 100);
    earningsNote(owner, "A coil", MAX_XP - 1, 9999);
    assert(!strcmp(owner->later, "A coil    +1 XP") && damage(owner, SWORD) == bonus);
    owner->p.xp = 400;
    assert(damage(owner, SWORD) == bonus);
    owner->p.xp = 399;
    assert(damage(owner, SWORD) == bonus - 2);
    owner->p = last;
    p.xp = FIRST_XP - 3;
    gainExperience(&p, 25);
    assert(p.xp == FIRST_XP + 22);
    gainExperience(&p, INT_MIN);
    assert(p.xp == FIRST_XP + 22);
    gainExperience(&p, INT_MAX);
    assert(p.xp == MAX_XP);
    assert(storage("mirror"));
    for (int i = 0; i < 2; i++) {
        p.xp = i ? MAX_XP + 1 : -1;
        assert(!valid(&p) && !writeSave(0, &p) && timesSaved(0) == generations[0]);
    }
    assert(storage("live"));
    puts("PASS first XP counter, one optional tag, 16-bit crossing and last level");
}

static void measured(Save p) {
    // The entire journey above ran on a scripted controller. No measured time.
    assert(!p.here && !p.active && !g.visit.measuring);
    int previous = p.travels[LEDGER_SECONDS];
    static Game v;
    resume(&v, p);
    // Local Start menus are pauses too. The rules, the score and
    // the stations count as reading, just like an ordinary page.
    v.mill.mode = MILL_HOLD;
    v.green.mode = STAGE_STOP;
    v.leaf.state = FOLDED;
    v.yard.mode = YARD_PAUSE;
    v.bench.mode = FLOOR_REST;
    v.midway.mode = TIN_BREAK;
    v.helm.mode = SEA_STOP;
    int stopped[] = {TITLE, CREATE, PAUSE, OPTIONS, YARD_PAGE, WORKSHOP, THURSDAY, SHIP_PAGE, MILL_PAGE, GREEN_PAGE, ROOT_RUN};
    for (int i = 0; i < COUNT(stopped); i++) {
        v.page = stopped[i];
        v.shelf.settings = true;
        visitFrame(&v, 500, true);
    }
    v.shelf.settings = false;
    v.page = PLAY;
    visitFrame(&v, 3000, true);
    visitFrame(&v, -500, true);
    visitFrame(&v, NAN, true);
    visitFrame(&v, 500, false);
    assert(!v.visit.session && !v.p.here);
    for (int k = 0; k < 200; ++k)
        visitFrame(&v, 17.5, true);
    assert(v.visit.session == 35 && v.p.here == 35 && v.p.active == 35);
    for (int k = 0; k < 180; ++k)
        visitFrame(&v, 500, true);
    assert(v.p.here == 935 && v.p.active == 900);
    visitInput(&v, (Cmd){.turn = .5f});
    visitFrame(&v, 100, true);
    assert(v.p.active == 901);
    int reading[] = {TALK, BOOK, TRAVELS, OPTIONS, MAP};
    for (int i = 0; i < COUNT(reading); ++i) {
        v.page = reading[i];
        visitInput(&v, (Cmd){.hit = A});
        unsigned before = v.p.active;
        for (int k = 0; k < 620; ++k)
            visitFrame(&v, 500, true);
        assert(v.p.active == before + 3000);
    }
    assert(!v.save && v.p.here == v.visit.session && v.p.travels[LEDGER_SECONDS] == previous);
    roundTrip(&v.p, 0);
    // Reload even after an uncommitted interval. The open slot owns the total.
    Save disk;
    assert(storage("mirror") && load(0, &disk) == SLOT_READY && storage("live"));
    visitFrame(&v, 500, true);
    assert(v.p.here == disk.here + 5);
    resume(&v, disk);
    assert(!v.visit.session && !v.visit.idle && v.p.here == disk.here);
    v.page = PLAY;
    visitFrame(&v, 520, true);
    assert(v.visit.session == 5 && v.p.active == disk.active + 5);
    // Switching traveler and setting out on Another Dawn both start fresh.
    Save next = dawnAgain(&v.p, 0);
    assert(!next.here && !next.active && !next.travels[LEDGER_SECONDS]);
    v.slot = 1;
    resume(&v, next);
    assert(!v.visit.session && !v.visit.remainder && !v.visit.measuring);
    visitFrame(&v, 80, true);
    assert(!v.p.here);
    v.p.here = v.p.active = TRAVEL_TIME_MAX - 1;
    v.visit.session = TRAVEL_TIME_MAX - 2;
    visitFrame(&v, 725, true);
    assert(v.p.here == TRAVEL_TIME_MAX && v.p.active == v.p.here && v.visit.session == v.p.here);
    roundTrip(&v.p, 1);
    v.p.here--;
    assert(!valid(&v.p));
    v.p.here = TRAVEL_TIME_MAX + 1;
    assert(!valid(&v.p));
    // Going down in the field is still the same visit.
    resume(&v, (Save){.hp = 100, .z = -27});
    visitFrame(&v, 675, true);
    v.p.hp = 0;
    assert(!combat(&v, (Cmd){0}));
    visitFrame(&v, 25, true);
    assert(v.p.hp == 100 && v.visit.session == 7 && v.p.here == 7);
    puts("PASS local clock, reading, inactivity, recovery, new visits, separate slots and another "
         "dawn");
}

static void dense(Save p) {
    p.xp = MAX_XP;
    p.here = p.active = TRAVEL_TIME_MAX;
    for (int i = 0; i < FOLK_WORDS; i++)
        p.folkMet[i] = p.folkKnown[i] = catalogueMask(FOLK_PAGES, i);
    for (int i = 0; i < TUNE_WORDS; i++)
        p.heardTunes[i] = catalogueMask(THEMES, i);
    p.boxTune = THEMES;
    p.bells = FIRST_BELLS;
    p.moreBells = MORE_BELLS;
    for (int i = 0; i < NMARKS; i++)
        if (!seenPlace(&p, i))
            p.visited[i / 32] |= 1u << (i % 32);
    int pieces = 0;
    for (int i = 1; i < FURNITURE_IDS; i++) {
        if (knownDesign(&p, i) && !p.room.item[i])
            p.room.item[i] = PUT_AWAY;
        pieces += p.room.item[i] != 0;
    }
    p.finery = FINERY_BITS;
    for (int i = 0; i < HOLLY_CROWN; i++)
        wearFinery(&p, i, true);
    // As far along the old lamp road as this traveler could really have gone.
    int lamp = !(p.hold & TURNED_PAGE) ? 0 : !p.choir ? EAST_FACING - 1 :
               !(p.crypt & ENTERED_CRYPT) ? BLADE_LIFTED - 1 : OWL_CARVED;
    p.arms = (ARMS_BITS & ~(LAMP_RECORD | LONG_READY)) | (unsigned)lamp * LAMP_STEP;
    p.oddities = ODD_BITS;
    p.upgrades = 3;
    p.storedHerbs = p.storedFish = p.storedHoney = p.storedGlass = 99;
    assert(armsOwned(&p) == ARMS && folkCount(&p) == FOLK_PAGES && visitCount(&p) == NMARKS);
    assert(tunesHeard(&p) == THEMES && bellsRung(&p) == FAR_STOPS);
    assert(pieces > 15 && valid(&p));
    int bytes = roundTrip(&p, TRAVELERS - 1);
    assert(storage("mirror"));
    assert(!writeSave(-1, &p) && !writeSave(TRAVELERS, &p));
    unsigned saved = timesSaved(0);
    // First unused bit in a real page. Can't spend a generation or touch a bank.
    p.folkMet[0] &= ~1u;
    assert(!writeSave(0, &p) && timesSaved(0) == saved);
    printf("Dense valid combination: %d bytes, %d furnishings, %d arms, %d people, %d tunes, %d marks\n",
           bytes, pieces, ARMS, FOLK_PAGES, THEMES, NMARKS);
}

// Keep the empty-handed journey intact. At each Ashen save, try a second
// traveler with both rolls full. Swap bow/light for sword/ice, reload from
// the mirror store and switch back. A pipe setting or a banked brick is permanent.
// A pause, an unconfirmed choice and a moment of shelter are not.
static int ashStops[Q_WATCHFIRE - Q_ASHBANK + 1];
static void tryRolls(Save p, int slot) {
    if (!p.ashbank)
        return;
    int part = p.watchfire || p.whiteTrip ? Q_WATCHFIRE
               : p.palace ? Q_WINTER : p.audience ? Q_AUDIENCE : p.furnace ? Q_FURNACE : p.debt ? Q_DEBT
                          : p.bellows ? Q_BELLOWS : Q_ASHBANK;
    ++ashStops[part - Q_ASHBANK];
    static Game t;
    resume(&t, p);
    int step = questStep(&t, part)->site;
    p.flags |= ARMED;
    p.knock |= ENTERED_BOUGH | MET_JOSS;
    p.hold = HOLD_BITS;
    p.trials = YARD_ENTERED | FITTING_PAID;
    p.ember |= EMBER_BITS & ~SEAM_TODAY;
    p.deep |= ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW;
    p.lake |= SAW_OSIER;
    p.frost |= FROST_KNOWN;
    p.school = ENTERED_GLASS | MET_CRESS | SCHOOL_LESSONS | HAS_CUFF | OPEN_RUN |
               BRIEF_GLOW | (BRIGHT_HAND + 1) * CUFF_RUNE;
    p.weapon = BOW;
    p.hammer = PAID_LIMBS | HORN_BOW | ARROW_GLASS | ARROW_LIGHT;
    p.spare = tieRoll(&p);
    p.weapon = SWORD;
    p.school = (p.school & ~ROLL_HANDS) | LONG_FROST | (ICE_HAND + 1) * CUFF_RUNE;
    p.hammer = PAID_LIMBS | ARROW_GLASS;
    p.trials |= HEAVY_GRIP * FITTING;
    Save bow, sword;
    assert(valid(&p) && layOut(&p, &bow) && valid(&bow));
    assert(bow.weapon == BOW && fireflyBow(&bow) && cuffHand(bow.school) == BRIGHT_HAND);
    for (int i = 0; i < 2; ++i) {
        const Save *gear = i ? &sword : &bow;
        roundTrip(gear, slot);
        Save disk;
        assert(storage("mirror") && load(slot, &disk) == SLOT_READY && storage("live"));
        t.bake.dog.ward = t.grey.hold.root = t.furnace.ram.chill = 90;
        t.audience.pending = 1;
        t.palace.rail.guard = t.palace.opening = t.palace.emberTicks = 30;
        resume(&t, disk);
        assert(t.page == PLAY && !t.save && t.invul && !onActionFloor(&t));
        assert(!t.bake.dog.ward && !t.grey.hold.root && !t.furnace.ram.chill && !t.audience.pending);
        assert(!t.palace.rail.guard && !t.palace.opening && !t.palace.emberTicks);
        assert(t.fight.hand.id == gear->weapon && questStep(&t, part)->site == step);
        assert(t.p.ashbank == p.ashbank && t.p.bellows == p.bellows && t.p.debt == p.debt &&
               t.p.furnace == p.furnace && t.p.audience == p.audience && t.p.palace == p.palace &&
               t.p.watchfire == p.watchfire && t.p.whiteTrip == p.whiteTrip && t.p.lastTrip == p.lastTrip);
        if (!i) {
            assert(layOut(&t.p, &sword));
            compare(&p, sword);
        } else {
            assert(cuffHand(t.p.school) == ICE_HAND && swordGrip(&t.p) == HEAVY_GRIP);
            assert(ovenRing(&t.p, SWORD) == !!(p.ashbank & BAKER_RING));
        }
    }
}

typedef struct {
    const char *file, *route;
    int shared; // Whole matching command lines with the previous trace.
} Trace;

static int saves, stepsRead, first, last;
// Reuse the same save points and inherited prefix for each branch. Count only
// actual ledger entries, never the extra high-water profiles built below.
static int peakPurse, powerSave, fullSkills;
static void balance(const Save *p) {
    assert(p->xp >= 0 && p->xp <= MAX_XP && p->gold >= 0 && p->gold <= MAX_COINS);
    if (p->gold > peakPurse)
        peakPurse = p->gold;
    if (!powerSave && travelerLevel(p) >= LAST_POWER_LEVEL)
        powerSave = saves;
    int full = 0;
    for (int i = 0; i < SKILL_COUNT; i++) {
        assert(training(p, i) >= 0 && training(p, i) <= 100);
        full += !nextRank(rank(p, i));
    }
    if (full > fullSkills)
        fullSkills = full;
}

static void reportBalance(const char *route, const Save *p) {
    if (!getenv("CROWN_BALANCE"))
        return;
    int businesses = 0;
    for (int i = 0; i < BUSINESSES; ++i)
        businesses += business(p, i).owned;
    printf("BALANCE %s %d saves, %d XP, level %d, power at save %d, purse %d peak %d, "
           "earned %d spent %d foes %d businesses %d marks %d full skills %d ranks",
           route, saves, p->xp, travelerLevel(p), powerSave, p->gold, peakPurse,
           p->travels[LEDGER_EARNED], p->travels[LEDGER_SPENT], p->travels[LEDGER_FOES],
           businesses, !!p->sunMark + !!p->moonMark, fullSkills);
    for (int i = 0; i < SKILL_COUNT; ++i)
        printf(" %d", rank(p, i));
    puts("");
}
static Save saved;

// A return must explain itself through the interaction we just observed.
// These are transitions between states, not exceptions for an entire story.
static bool reasonToReturn(const Game *from, const Game *to, int id, int site) {
    int door = from->target;
    if (id == Q_MEETING && door == ROUND_DOOR && site == ROUND_OUT)
        return !(from->p.table & ENTERED_ROUND) && (to->p.table & ENTERED_ROUND) &&
               strstr(questStep(to, id)->goal, "guests");
    if (id == Q_CURTAIN && door == STAGE_OUT && site == DIVER_JETTY)
        return (to->p.curtain & (LAST_SEAT | GAVE_SHOW)) == LAST_SEAT &&
               strstr(liveSite(to, site).name, "ticket");
    if (id == Q_BELLOWS) {
        bool west = door == VALVE_WEST || door == HATCH_WEST;
        if (!west && door != VALVE_EAST && door != HATCH_EAST)
            return false;
        unsigned gained = (to->p.bellows ^ from->p.bellows) & BOTH_HEARTS;
        if (gained != (west ? HEART_DOWN : HEART_UP) || !(to->p.bellows & gained))
            return false;
        if ((to->p.bellows & BOTH_HEARTS) == BOTH_HEARTS)
            return site == WOOD_STAIR;
        return site == (west ? HATCH_EAST : HATCH_WEST) || site == (west ? VALVE_EAST : VALVE_WEST);
    }
    return false;
}

// Which other open pages would have sent the traveler through this
// same door? Inspect the two real sides before saving moves anybody.
static int trips, referrals, directed, backtracks;
static StoryPages referred;
// Count observed prompts separately from looking up directions on a
// copy. An A press can lead to a conversation, or even a refusal.
static int buttons[QUEST_COUNT], doors[QUEST_COUNT], savedNotes[QUEST_COUNT];
static void inventory(const char *route) {
    int live = 0, used = 0;
    bool detail = getenv("CROWN_DIRECTIONS") != NULL;
    for (int i = 0; i < QUEST_COUNT; i++) {
        live += savedNotes[i] > 0;
        used += buttons[i] > 0;
        if (detail && (savedNotes[i] || buttons[i] || doors[i] || !strcmp(route, "odyssey")))
            printf("Compass\t%s\t%d\t%s\t%d\t%d\t%d\n", route, i, questTitle(i),
                   savedNotes[i], buttons[i], doors[i]);
    }
    printf("PASS %s %d open stories tracked at a save, %d with A at the indicated target "
           "without crossing areas\n", route, live, used);
    if (!strcmp(route, "odyssey"))
        assert(live >= 80 && used >= 79);
}

static void handoff(const Game *from, const Game *to) {
    int a = from->p.area, b = to->p.area, door = from->target;
    if (a == b || to->page <= CREATE || a == KITE_SEA || b == KITE_SEA ||
        runningCourse(from->p.riding) || runningCourse(to->p.riding))
        return;
    trips++;
    StoryPages open = withoutPages(bookPages(&from->p), finishedStories(&from->p));
    for (int id = 0; id < QUEST_COUNT; ++id) {
        if (!hasPage(open, id))
            continue;
        const Task *first = questStep(from, id);
        if (first->site != door || completed(&to->p, id))
            continue;
        addPage(&referred, id);
        ++doors[id];
        referrals++;
        if (from->p.tracked == id && !from->pin)
            directed++;
        const Task *then = questStep(to, id);
        const Gate *gate = then->site >= 0 ? gateAt(then->site) : NULL;
        if (wayTo(then->site) != a && (!gate || sites[gate->other].area != a))
            continue;
        if (!reasonToReturn(from, to, id, then->site)) {
            fprintf(stderr, "Turn back at tick %d, %s from %s to %s via %s (%d) -> %s (%d)\n",
                    stepsRead, questTitle(id), places[a].name, places[b].name, first->goal,
                    door, then->goal, then->site);
            abort();
        }
        backtracks++;
    }
}

// Fork only at complete parser boundaries, after processing any save.
// No buffered input stream or open file offset is shared by two readers.
static long play(const Trace *trace, long offset, int stop) {
    FILE *f = fopen(trace->file, "r");
    assert(f && !fseek(f, offset, SEEK_SET));
    Cmd cmd;
    while (stepsRead < stop && readCommand(f, &cmd)) {
        static Game from;
        bool use = g.page == PLAY && (cmd.hit & A) && (g.target >= 0 || nearbyPlace(&g) >= 0);
        if (use)
            from = g;
        int was = g.page;
        step(&g, cmd);
        stepsRead++;
        if (g.page == TALK && (was != TALK || cmd.hit))
            listenHere(&g);
        if ((g.page == RECAP || g.page == FINALE) && (was != g.page || cmd.hit))
            readMemory(&g);
        if (use) {
            if (g.p.area != from.p.area) {
                if (from.target >= 0)
                    handoff(&from, &g);
            }
            else if ((from.target >= 0 || (g.page == WAYSIDE && g.inspected == nearbyPlace(&from))) &&
                     !from.pin && !from.arrived && !runningCourse(from.p.riding) &&
                     !completed(&from.p, from.p.tracked) && atPrompt(&from, goal(&from)->site) &&
                     canPrompt(&from))
                ++buttons[from.p.tracked];
        }
        if (!g.save)
            continue;
        // Capture what should be written before the writer gets a chance to
        // drop a tag. The title transition may also reset the live avatar.
        static Game copy;
        copy = g;
        copy.save = 0;
        indexBook(&copy, false);
        if (copy.page == PLAY && !copy.pin && !copy.arrived && copy.p.area != KITE_SEA &&
            !runningCourse(copy.p.riding) && !completed(&copy.p, copy.p.tracked))
            ++savedNotes[copy.p.tracked];
        if (copy.page == PLAY)
            checkTrip(&copy);
        Save before = safeProfile(&copy);
        finishSave(&g);
        assert(g.card == CARD_OK && load(g.slot, &saved) == SLOT_READY);
        compare(&before, saved);
        last = roundTrip(&saved, saves++ % TRAVELERS);
        balance(&saved);
        readJournal(saved, saves);
        if (!strcmp(trace->route, "warmbrick"))
            tryRolls(saved, saves % TRAVELERS);
        if (saves == 1)
            first = last;
    }
    long end = ftell(f);
    assert(end >= offset && !ferror(f));
    if (stop == INT_MAX)
        assert(feof(f) && stepsRead && !(stepsRead % 2));
    else
        assert(stepsRead == stop);
    assert(!fclose(f));
    return end;
}

// Branch from breakfast in the mirror store. Accept a late slip and leave
// it unfinished. The other three cases change the needle or leave Reed at
// home. Rereading either insert must not turn in the work or move the pin.
static void pagesAfterWork(Save morning) {
    assert(adopted(&morning, HARE) && !heldJob(&morning, HUNT));
    for (int way = 0; way < 4; way++) {
        Save p = morning;
        p.area = FIELD, p.x = -.07f, p.z = 1;
        if (way & 1)
            p.resting |= 1 << HARE;
        else
            p.resting &= ~(1 << HARE);
        for (int day = 0; day < 8 && offeredJob(&p, HUNT) < SOFT_PRINTS; day++)
            p.sunrises++;
        static Game v;
        resume(&v, p);
        assert(valid(&v.p) && acceptJob(&v, HUNT));
        int id = heldJob(&v.p, HUNT);
        assert(id >= SOFT_PRINTS && !jobReady(&v.p, HUNT));
        if (way & 2) {
            v.p.flagsOnMap[0] = (MapFlag){39, -57, true};
            pinDirection(&v, PERSONAL);
        }
        int pin = way & 2 ? PERSONAL : WORK_PIN - HUNT;
        assert(v.pin == pin);
        int slot = way % TRAVELERS;
        Save begin = safeProfile(&v);
        roundTrip(&begin, slot);
        assert(storage("mirror") && load(slot, &p) == SLOT_READY && storage("live"));
        resume(&v, p);
        assert(v.pin == pin && following(&v.p, HARE) == !(way & 1));
        assert(heldJob(&v.p, HUNT) == id && !v.save);
        Save before = v.p;
        v.page = RECAP;
        v.row = 2;
        turnStory(&v, X);
        assert(v.page == FINALE && !v.row);
        finaleInput(&v, Y);
        assert(v.row == MY_ROAD);
        int count = myRoad(&v.p, 0, NULL);
        assert(count > 0);
        for (int i = 0; i < count; i++)
            finaleInput(&v, A);
        assert(!v.row);
        for (int i = 0; i < MEANWHILE; i++)
            finaleInput(&v, A);
        finaleInput(&v, Y);
        assert(v.row == FINALE_PAGES);
        finaleInput(&v, X);
        assert(v.page == RECAP && v.row == 2 && !v.endingFrom);
        turnStory(&v, START);
        assert(v.page == PLAY && !v.save && !v.bellSwing && v.pin == pin);
        assert(!memcmp(&before, &v.p, sizeof before));
        compare(&begin, safeProfile(&v));
    }
    puts("PASS both inserts after reload with an unfinished slip, two pins and Reed home or away");
}

static void finishMatrix(const char *route) {
    assert(saves > TRAVELERS && verifyRun(&g, route));
    journalReport(route);
    inventory(route);
    reportTalk(route);
    reportBalance(route, &saved);
    printf("PASS %s %d crossings, %d directions across %d stories, %d tracked, %d explained returns\n",
           route, trips, referrals, pageCount(referred), directed, backtracks);
    if (!strcmp(route, "odyssey"))
        assert(trips >= 540 && pageCount(referred) >= 68 && directed >= 290);
    if (!strcmp(route, "warmbrick")) {
        for (int i = 0; i < COUNT(ashStops); i++) {
            assert(ashStops[i]);
            printf("PASS %d paired kit reloads, Ashen chapter %d\n", ashStops[i], i + 1);
        }
    }
    if (!strcmp(route, "odyssey")) {
        experience(saved);
        measured(saved);
        dense(saved);
        pagesAfterWork(saved);
    }
    printf("PASS %s: %d ticks, %d requests through all slots, bytes first %d last %d max %d\n",
           route, stepsRead, saves, first, last, largest);
}

// Split at the shortest adjacent opening. This is a prefix of every
// record on both sides. The child gets the current journal traversal,
// revisions, three rotating slots and separate copies of both stores.
static int walk(const Trace *list, int count, long offset) {
    if (count == 1) {
        play(list, offset, INT_MAX);
        finishMatrix(list->route);
        return 0;
    }
    int split = 1;
    for (int i = 2; i < count; i++)
        if (list[i].shared < list[split].shared)
            split = i;
    int end = list[split].shared;
    assert(end >= stepsRead);
    offset = play(list, offset, end);
    printf("Opening %s %d\n", list[split].route, end);
    assert(!fflush(NULL));
    pid_t child = fork();
    assert(child >= 0);
    if (!child) {
        DIR *live = opendir("live"), *mirror = opendir("mirror");
        char name[32];
        snprintf(name, sizeof name, "split-%d", count);
        assert(!mkdir(name, 0700) && !chdir(name));
        assert(!mkdir("live", 0700) && !mkdir("mirror", 0700));
        copyStore(live, "live");
        copyStore(mirror, "mirror");
        assert(storage("live"));
        exit(walk(list + split, count - split, offset));
    }
    int status;
    assert(waitpid(child, &status, 0) == child);
    // Keep gathering independent evidence without hiding a child failure.
    int result = walk(list, split, offset);
    return !WIFEXITED(status) || WEXITSTATUS(status) || result;
}

int main(int argc, char **argv) {
    if (argc > 1 && !strcmp(argv[1], "--compare")) {
        compareBanks = true;
        ++argv;
        --argc;
    }
    Trace list[32];
    int count = 0;
    if (argc == 3) {
        list[count++] = (Trace){argv[1], argv[2], 0};
    } else {
        if (argc < 6 || argc % 2 || strcmp(argv[1], "--joined") || (argc - 2) / 2 > COUNT(list))
            return 2;
        for (int i = 2; i < argc; i += 2) {
            // Warmbrick runs extra equipment experiments at each save.
            // Keep the whole-book, timing and high-water probe separate too.
            if (argv[i][0] != '/' || !strcmp(argv[i + 1], "warmbrick") ||
                !strcmp(argv[i + 1], "odyssey"))
                return 2;
            int shared = 0;
            if (count) {
                FILE *f = fopen(argv[i], "r");
                assert(f);
                shared = sameOpening(f, list[count - 1].file);
                assert(!fclose(f) && shared > 0);
            }
            list[count++] = (Trace){argv[i], argv[i + 1], shared};
        }
    }
    assert(!mkdir("live", 0700) && !mkdir("mirror", 0700) && storage("live"));
    world();
    init(&g);
    return walk(list, count, 0);
}
