#ifdef NDEBUG
#undef NDEBUG
#endif
// Read ordinary journeys through the shipping input parser. At every durable
// request, check the canonical record in a separate, rotating three-slot store.
// No hand-edited files are used for the route. The final case deliberately
// combines valid high-water marks to exercise tags not seen together in play.
#include "platform.h"
#include "savebounds.h"
#include "room.h"
#include "trove.h"
#include <assert.h>
#include <sys/stat.h>
#include <limits.h>

#define FIELD(n, max) + 1
enum { FIRST_TAG = 16 + 4 * (3 FIELDS(FIELD)) };
#undef FIELD

void readJournal(Save saved, int n);
void journalReport(const char *route);

static Game g;
static unsigned generations[TRAVELERS];
static int largest;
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
    assert(samePages(back.leads, activeLeads(p)));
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
    CHECK(homes);
    CHECK(sweetTill);
    CHECK(club);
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
    CHECK(braid);
    CHECK(thirdCup);
    CHECK(curtain);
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
    int cases[] = {9998, 9999, 10000, 10001, 65535, 65536, MAX_XP - 1, MAX_XP};
    int bytes = 0;
    for (int i = 0; i < COUNT(cases); i++) {
        int slot = i % TRAVELERS;
        p.xp = cases[i] - 1;
        gainExperience(&p, 1);
        assert(p.xp == cases[i]);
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

static void dense(Save p) {
    p.xp = MAX_XP;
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
    p.arms = ARMS_BITS;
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

int main(int argc, char **argv) {
    if (argc != 3)
        return 2;
    FILE *f = fopen(argv[1], "r");
    // The caller supplies a fresh temporary working directory. Refuse reuse.
    assert(f && !mkdir("live", 0700) && !mkdir("mirror", 0700) && storage("live"));
    world();
    init(&g);
    int saves = 0, ticks = 0, first = 0, last = 0;
    Save p = {0};
    Cmd cmd;
    while (readCommand(f, &cmd)) {
        step(&g, cmd);
        ticks++;
        if (!g.save)
            continue;
        // Capture what should be written before the writer gets a chance to
        // drop a tag. The title transition may also reset the live avatar.
        static Game copy;
        copy = g;
        copy.save = 0;
        indexBook(&copy, false);
        Save before = safeProfile(&copy);
        finishSave(&g);
        assert(g.card == CARD_OK && load(g.slot, &p) == SLOT_READY);
        compare(&before, p);
        last = roundTrip(&p, saves++ % TRAVELERS);
        readJournal(p, saves);
        if (saves == 1)
            first = last;
    }
    assert(feof(f) && !ferror(f) && !fclose(f) && ticks && !(ticks % 2));
    assert(saves > TRAVELERS && verifyRun(&g, argv[2]));
    journalReport(argv[2]);
    if (!strcmp(argv[2], "odyssey")) {
        experience(p);
        dense(p);
    }
    printf("PASS %s: %d ticks, %d requests through all slots, bytes first %d last %d max %d\n",
           argv[2], ticks, saves, first, last, largest);
    return 0;
}
