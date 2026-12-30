#include "conversations.h"
#include "pilot.h"
#include "recap.h"
#include <stdlib.h>
#include <string.h>

// An inn, bought, mended, named and lived in, and a cellar that nobody has to
// open. Then the sums, from every side.
static void choose(int button) {
    press(button);
    assert(valid(&g.p));
}
static void say(int who, const char *word, const char *frame) {
    look(sites[who].x, sites[who].z, .1f);
    assert(nearest(&g) == who);
    press(A);
    if (g.page != TALK || !strstr(g.msg, word))
        fprintf(stderr, "Site %d says: %s\n", who, g.msg);
    assert(g.page == TALK && g.dialog == who && strstr(g.msg, word));
    pauseSteps(40);
    if (frame)
        mark(frame);
    sayGoodbye();
}
static void lookAt(float x, float z, const char *frame) {
    look(x, z, .1f);
    pauseSteps(30);
    mark(frame);
}
static void mendAt(int repair, bool barter, const char *frame) {
    const Repair *r = repairs + repair;
    int gold = g.p.gold, had = stock(&g.p, r->goods.item);
    travelTo(r->site);
    lookFramed(sites[r->site].x, sites[r->site].z, .1f, repair == MEND_ROOMS ? "partedCurtains" : NULL);
    assert(nearest(&g) == r->site && innOpen(&g.p, r->site));
    press(A);
    assert(g.page == INN_BOOK && g.lodge.review == INN_MEND && g.lodge.repair == repair && !g.lodge.agree);
    if (barter)
        choose(X);
    if (frame)
        mark(frame);
    choose(A); // The first answer is always no.
    assert(g.page == PLAY && !mended(&g.p, repair) && g.p.gold == gold);
    press(A);
    if (barter)
        choose(X);
    choose(RIGHT);
    choose(A);
    assert(g.page == PLAY && mended(&g.p, repair) && g.p.gold == gold - (barter ? 0 : r->coins) &&
           stock(&g.p, r->goods.item) == had - (barter ? r->goods.count : 0));
}

// This walk arrives by the hunt book and leaves with all five activities.
static void margins(void) {
    static const char *const frames[] = {"frostNotes", "briarNotes", "woodNotes", "innNotes", "potNotes"};
    static const char *const words[] = {"rings", "Blackroot", "door", "desk", "lid"};
    int n = recapCount(&g.p), next = 0, tracked = g.p.tracked, pin = g.pin;
    press(START);
    press(Y);
    for (int i = 0; i < n; ++i) {
        assert(g.page == RECAP && g.row == i && !g.storyNotes);
        StoryCard card = storyCard(&g.p, i);
        if (card.quest < 0) {
            assert(next < COUNT(frames) && card.plate == 27 + next);
            if (card.plate == 30)
                mark("innMemory");
            press(A);
            assert(g.page == RECAP && g.storyNotes && g.row == i);
            StoryCard note = activityNotes(&g.p, card.plate);
            assert(strstr(note.memory, words[next]));
            if (card.plate == 30)
                assert(!strcmp(innTitle(&g.p), note.title));
            mark(frames[next]);
            press(RIGHT);
            assert(g.page == RECAP && g.storyNotes && g.row == i);
            press(next % 2 ? A : B);
            assert(g.page == RECAP && !g.storyNotes && g.row == i);
            next++;
        }
        press(RIGHT);
    }
    assert(next == COUNT(frames) && !g.row);
    for (int part = 0; part < 3 && strcmp(storyPart(storyCard(&g.p, g.row).plate), "Byways"); part++)
        press(Y);
    assert(storyCard(&g.p, g.row).plate == 27);
    press(A);
    assert(g.storyNotes);
    press(START);
    assert(g.page == PLAY && !g.storyNotes && g.pin == pin && g.p.tracked == tracked);
}

// Read the same estimate on the way in and after the keys change
// hands. A preview cannot spend a single coin or change the needle.
static void readEstimate(const char *view) {
    int gold = g.p.gold, pin = g.pin, tracked = g.p.tracked;
    press(SELECT);
    for (int i = 0; i < 16 && g.bookTab != PACK; ++i)
        press(R);
    assert(g.page == BOOK && g.bookTab == PACK);
    press(SPRINT);
    press(DOWN);
    assert(g.page == MONEY && g.row == INN_TRADE && !g.money.details);
    if (!(g.p.inn & OWN_INN))
        mark("justTheKeys");
    press(Y);
    assert(g.money.details && g.row == INN_TRADE && g.page == MONEY);
    mark(view);
    if (g.p.inn & INN_OPENED) {
        assert(g.money.repair == -1);
        press(X);
        assert(g.money.repair == MEND_GARDEN);
        mark("lateGarden");
        press(UP);
        assert(g.money.repair == MEND_ROOMS);
        press(B);
        assert(g.money.details && g.money.repair == -1 && g.page == MONEY);
    }
    if ((g.p.inn & OWN_INN) && !(g.p.inn & INN_OPENED)) {
        assert(g.money.repair == MEND_HEARTH);
        press(UP);
        assert(g.money.repair == MEND_GARDEN);
        mark("workOutside");
        press(UP);
        assert(g.money.repair == MEND_STABLE);
        press(A);
        assert(g.page == PLAY && spotPin(&g) == MEND_STABLE_SITE);
        assert(goal(&g)->site == INN_DOOR && g.p.gold == gold && g.p.tracked == tracked);
        assert(safeProfile(&g).followRepair == MEND_STABLE + 1);
        resumeTrip();
        assert(spotPin(&g) == MEND_STABLE_SITE && goal(&g)->site == INN_DOOR);
        return;
    }
    press(B);
    assert(g.page == MONEY && g.row == INN_TRADE && !g.money.details);
    press(B);
    press(B);
    assert(g.page == PLAY && g.p.gold == gold && g.pin == pin && g.p.tracked == tracked);
}

void roadhouseWalk(void) {
    assert(g.p.gold >= INN_PRICE + 60 && !g.p.inn);
    visitReader(ORLA, NULL); // Across the road from the mill.
    trailTo(12, 12);
    travelTo(SALE_BOARD);
    lookAt(17.5f, 3.5f, "forSale");
    look(sites[SALE_BOARD].x, sites[SALE_BOARD].z, .1f);
    press(A);
    assert(g.page == INN_BOOK && g.lodge.review == INN_BUY && g.p.inn == READ_SALE);
    choose(RIGHT);
    int gold = g.p.gold;
    choose(A);
    assert(g.p.gold == gold && !(g.p.inn & OWN_INN)); // Hettie comes first.
    choose(B);
    assert(g.page == PLAY);
    travelTo(HETTIE);
    say(HETTIE, "Looking's free", "hettie");
    readEstimate("packedRepairs");
    travelTo(INN_DOOR);
    use(INN_DOOR);
    assert(g.p.area == ROADHOUSE && g.p.gold == gold);
    pauseSteps(20);
    trailTo(0, -6);
    lookAt(-1, 3, "dustyRoom");
    travelTo(MEND_HEARTH_SITE);
    signSays(MEND_HEARTH_SITE, "jackdaw", NULL);
    resumeTrip();
    travelTo(SALE_BOARD);
    look(sites[SALE_BOARD].x, sites[SALE_BOARD].z, .1f);
    press(A);
    mark("areYouSure");
    choose(A);
    assert(g.page == PLAY && g.p.gold == gold && !(g.p.inn & OWN_INN));
    press(A);
    choose(RIGHT);
    choose(A);
    assert((g.p.inn & OWN_INN) && g.p.gold == gold - INN_PRICE && g.page == INN_BOOK && g.lodge.tab == INN_LOOKS);
    choose(RIGHT);
    choose(RIGHT);
    assert(innName(&g.p) == 2 && !strcmp(innTitle(&g.p), "The Blue Door"));
    choose(DOWN);
    mark("newKeys");
    choose(B);
    assert(g.page == PLAY && !innOpen(&g.p, SALE_BOARD));
    resumeTrip();
    // Any order at all. This one starts with the pony.
    readEstimate("whichJob");
    mendAt(MEND_STABLE, false, NULL);
    assert(!safeProfile(&g).followRepair);
    lookAt(10.8f, -2.4f, "biscuit");
    signSays(MEND_STABLE_SITE, ".", NULL);
    mendAt(MEND_HEARTH, false, "mendHearth");
    assert(!innGuests(&g.p) && !innRate(&g.p));
    mendAt(MEND_KITCHEN, false, NULL);
    assert((g.p.inn & INN_OPENED) && innGuests(&g.p) == 3 && innRate(&g.p) == 6);
    readEstimate("sixPerDay");
    signSays(MEND_KITCHEN_SITE, stock(&g.p, SUN_TEA) ? "lonely" : "your name on it", NULL);
    travelTo(BRAM);
    say(BRAM, "soup in a pie", "bram");
    travelTo(FIG);
    say(FIG, "four strings", NULL);
    travelTo(INN_DESK);
    look(4.6f, -5.9f, .1f);
    press(A);
    assert(g.page == INN_BOOK && !g.lodge.review && g.lodge.tab == INN_ACCOUNT);
    choose(R);
    for (int i = 0; i < REPAIRS; i++)
        choose(DOWN);
    choose(A);
    assert(g.lodge.review == INN_HIRE);
    choose(RIGHT);
    choose(A);
    assert((g.p.inn & HIRED_BRAM) && g.lodge.tab == INN_WORK && innRate(&g.p) == 4);
    for (int i = 0; i <= REPAIRS; i++)
        choose(DOWN);
    choose(A);
    choose(RIGHT);
    choose(A);
    assert((g.p.inn & HIRED_FIG) && innGuests(&g.p) == 6);
    choose(L);
    mark("ledger");
    choose(B);
    resumeTrip();
    assert(innVisitor(&g.p, 0) >= 0);
    travelTo(FIRST_GUEST);
    signSays(FIRST_GUEST, innFriends[innVisitor(&g.p, 0)].hello, "firstGuest");
    trailTo(0, -6);
    lookAt(-1, 3, "fullHouse");
    // The cellar. The note comes first, and going down is a second choice.
    travelTo(INN_HATCH);
    signSays(INN_HATCH, "never need to come down", "hatchNote");
    assert(g.p.area == ROADHOUSE);
    press(A);
    assert(g.p.area == INN_CELLAR && (g.p.inn & ENTERED_CELLAR));
    int health = g.p.hp;
    for (int i = 0; i < 300; i++) {
        cmd((Cmd){0});
        assert(g.p.hp >= health);
    }
    trailTo(0, -9);
    lookAt(0, 6, "cellarLine");
    trailTo(0, -5);
    for (int n = CELLAR_FOES; n < COPPER_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, n == CELLAR_FOES ? "backOnHook" : NULL);
    trailTo(0, -9.4f);
    travelTo(CELLAR_STAIRS);
    use(CELLAR_STAIRS);
    assert(g.p.area == ROADHOUSE);
    travelTo(MEND_HEARTH_SITE);
    signSays(MEND_HEARTH_SITE, "first match", NULL);
    assert(g.p.hp == 100);
    travelTo(INN_HATCH);
    press(A);
    assert(g.p.area == INN_CELLAR);
    trailTo(0, -5);
    for (int n = CELLAR_FOES; n < COPPER_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    gold = g.p.gold;
    winAgainst(COPPER_FOE, "lidThrow", "goesQuiet");
    assert((g.p.inn & BEAT_COPPER) && g.p.gold == gold + 40);
    travelTo(CELLAR_CASK);
    signSays(CELLAR_CASK, "rainy day", "hettiesTag");
    assert(g.p.gold == gold + 70);
    travelTo(INN_DESK);
    look(4.6f, -5.9f, .1f);
    press(A);
    choose(R);
    choose(R);
    choose(UP);
    choose(LEFT);
    choose(LEFT);
    assert(g.p.inn & (7u << 28) && !strcmp(shelfName(innShelf(&g.p)), "The copper lid"));
    choose(B);
    mendAt(MEND_ROOMS, false, NULL);
    int day = g.p.sunrises, till = g.p.innTill;
    signSays(MEND_ROOMS_SITE, "It's morning", NULL);
    assert(g.p.sunrises == day + 1 && g.p.innTill <= till + 600 * innRate(&g.p)); // The walk over, not the night
    lookAt(-9.7f, 0, "copperLid");
    travelTo(MEND_GARDEN_SITE);
    mendAt(MEND_GARDEN, stock(&g.p, STARBLOOM) >= 3, NULL);
    assert(mendedCount(&g.p) == REPAIRS && innGuests(&g.p) == 9);
    signSays(MEND_GARDEN_SITE, "starbloom", NULL);
    travelTo(HETTIE);
    say(HETTIE, "big copper's back", NULL);
    trailTo(12, 13);
    lookAt(17.5f, 3.5f, "ourInn");
    press(SELECT);
    press(A);
    mark("innOnMap");
    for (int i = 0; i < 4 && g.page != PLAY; i++)
        press(B);
    resumeTrip();
    assert(valid(&g.p) && g.p.court == 0);
    margins();
    puts("PASS a sale board, a free look, five repairs, a cook, a fiddle, three friends and a copper lid");
}

// A finished 0.80 traveler walks over, looks round and goes home with the same coins.
void roadhouseOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_MOVED); // They saved on the grass. There's a house there now.
    press(A);
    Save old = g.p;
    assert(g.page == PLAY && g.p.area == BELLWATER && !solid(BELLWATER, g.p.x, g.p.z, .31f) && strstr(g.msg, "safe ground"));
    assert(!old.inn && !old.innTill && !old.innLarder);
    travelTo(HETTIE);
    say(HETTIE, "Looking's free", NULL);
    travelTo(INN_DOOR);
    use(INN_DOOR);
    travelTo(INN_EXIT);
    use(INN_EXIT);
    resumeTrip();
    resumeTrip();
    assert(g.p.inn == (MET_HETTIE | SAW_INN) && !g.p.innTill && !g.p.innLarder && g.p.gold == old.gold &&
           g.p.xp == old.xp && samePages(finishedStories(&g.p), finishedStories(&old)) && g.p.wild == old.wild &&
           g.p.court == old.court && g.p.briar == old.briar && g.p.crypt == old.crypt && g.p.choir == old.choir &&
           g.p.outfit == old.outfit && !memcmp(g.p.jobs, old.jobs, sizeof old.jobs));
    puts("PASS a finished 0.80 traveler looks round for nothing and keeps every earlier record");
}

static const Save keeper = {.hp = 100, .area = ROADHOUSE, .z = -6, .gold = 400, .flags = ARMED, .weapon = SWORD,
                            .inn = READ_SALE | MET_HETTIE | SAW_INN | OWN_INN | 1 << 28};
enum { ALL_REPAIRS = ((1 << REPAIRS) - 1) * MENDED };
static bool fair(unsigned k) {
    unsigned own = k & OWN_INN, below = k >> 16 & 127;
    int jobs = 0;
    for (int i = 0; i < REPAIRS; i++)
        jobs += k >> (4 + i) & 1;
    bool ok = own ? (k & 7) == 7 : k < 8;
    ok &= (jobs >= 3) == !!(k & INN_OPENED);
    ok &= !(k & HIRED_BRAM) || (k & MENDED << 1);
    ok &= !(k & TEA_TODAY) || (k & MENDED << 1);
    ok &= !(k & HIRED_FIG) || (k & MENDED);
    ok &= !(k & BLOOM_TODAY) || (k & MENDED << 4);
    ok &= !(k & ENTERED_CELLAR) || (k & READ_CELLAR);
    ok &= !below || (k & ENTERED_CELLAR);
    for (int i = 0; i < 3; i++)
        ok &= !(below >> (3 + i) & 1) || (below >> i & 1);
    return ok;
}
static void records(void) {
    Save p = keeper, disk;
    int good = 0;
    p.area = FIELD;
    p.z = 0;
    for (unsigned k = 0; k < 1u << 23; k++) {
        p.inn = k;
        bool ok = fair(k);
        assert(validInn(&p) == ok);
        if (!ok || ++good % 1999)
            continue;
        p.innTill = k & INN_OPENED ? (int)(k % 97) * DAY_TICKS + 5 : 0;
        p.innLarder = k & HIRED_BRAM ? (int)(k % 9) * DAY_TICKS : 0;
        assert(valid(&p) && writeSave(2, &p) && load(2, &disk) == 1 && disk.inn == k && disk.innTill == p.innTill &&
               disk.innLarder == p.innLarder);
        p.innTill = p.innLarder = 0;
    }
    // Every name, every paint, and only the souvenirs that belong to you.
    for (unsigned k = 0; k < 256; k++) {
        p.inn = 15 | ALL_REPAIRS | INN_OPENED | k << 23;
        assert(valid(&p) == ((k >> 5) < 2) && strlen(signboards[k & 7]) < 20);
    }
    p.knock = ENTERED_BOUGH | MET_TANSY;
    p.hold = HOLD_BITS;
    p.inn = 15 | 2u << 28;
    assert(valid(&p));
    p.inn = 15 | 1u << 31;
    assert(!valid(&p));
    p.inn = 7;
    p.innTill = 1;
    assert(!valid(&p));
    p.inn = 15 | ALL_REPAIRS | INN_OPENED;
    p.innTill = innTillLimit(&p) * DAY_TICKS;
    p.innLarder = LARDER_DAYS * DAY_TICKS;
    assert(valid(&p));
    p.innTill++;
    assert(!valid(&p));
    p.innTill = -1;
    assert(!valid(&p));
    p.innTill = 0;
    p.innLarder++;
    assert(!valid(&p));
    printf("PASS %d real histories of one inn, and nothing past the edges\n", good);
}

static Game t;
static void stand(Save p) {
    resume(&t, p);
    t.page = PLAY;
}
static void tap(int button) {
    step(&t, (Cmd){.hit = button, .held = button});
    step(&t, (Cmd){0});
}
// The inn is a business of its own. It earns with no wagons, on any road.
static void onItsOwn(void) {
    for (int wagons = 0; wagons < 2; wagons++) {
        Save p = keeper;
        p.inn = 15 | (MENDED * 7) | INN_OPENED | HIRED_BRAM;
        p.innLarder = 2 * DAY_TICKS;
        p.area = FIELD;
        p.x = 0;
        p.z = -5;
        stand(p);
        t.p.partnership = wagons;
        assert(innRate(&t.p) > 0);
        for (int i = 0; i < 400; i++)
            step(&t, (Cmd){.z = i & 64 ? -1 : 1});
        int till = t.p.innTill;
        assert(till > 0 && t.p.innLarder < 2 * DAY_TICKS);
        for (int i = 0; i < 700; i++)
            step(&t, (Cmd){0});
        int waited = t.p.innTill;
        for (int i = 0; i < 700; i++)
            step(&t, (Cmd){0});
        assert(waited > till && t.p.innTill == waited); // Standing about earns nothing
    }
    puts("PASS an inn with no wagons still sells supper");
}
static void money(void) {
    // Ten ordinary slips of paper buy the inn. None of these ten needs a blade.
    int calm = 0, coins = 0;
    for (int id = 1; id < JOB_END; id++)
        if (jobAt(id)->kind != HUNT)
            calm++, coins += jobAt(id)->pay;
    int each = coins / calm, slips = (INN_PRICE + each - 1) / each, cost = 0;
    assert(calm > 20 && slips <= 12);
    for (int i = 0; i < REPAIRS; i++) {
        const Repair *r = repairs + i;
        cost += r->coins;
        assert(r->coins <= 2 * each && r->goods.count <= 3 && r->goods.item && sites[r->site].area == (i == MEND_GARDEN ? BELLWATER : ROADHOUSE));
        assert(strlen(r->before) < 160 && strlen(r->after) < 160);
    }
    assert(cost < INN_PRICE);
    // One coin short is no. Exactly enough is yes, and leaves nothing owing.
    Save p = keeper;
    p.inn = MET_HETTIE | SAW_INN;
    p.area = BELLWATER;
    p.x = sites[SALE_BOARD].x;
    p.z = sites[SALE_BOARD].z + .4f;
    for (int extra = -1; extra < 2; extra++) {
        p.gold = INN_PRICE + extra;
        stand(p);
        innVisit(&t, SALE_BOARD);
        assert(t.page == INN_BOOK && t.lodge.review == INN_BUY && !t.lodge.agree);
        tap(A);
        assert(t.page == PLAY && t.p.gold == p.gold && !(t.p.inn & OWN_INN));
        innVisit(&t, SALE_BOARD);
        tap(RIGHT);
        tap(A);
        bool sold = extra >= 0;
        assert(!!(t.p.inn & OWN_INN) == sold && t.p.gold == (sold ? extra : p.gold) && valid(&t.p));
        tap(A); // Asking twice never pays twice.
        assert(t.p.gold == (sold ? extra : p.gold));
    }
    // Nothing is taken when either payment is short.
    for (int i = 0; i < REPAIRS; i++)
        for (int barter = 0; barter < 2; barter++)
            for (int enough = 0; enough < 2; enough++) {
                const Repair *r = repairs + i;
                p = keeper;
                p.gold = barter ? 0 : r->coins - !enough;
                assert(barter ? changeStock(&p, r->goods.item, r->goods.count - !enough) || !(r->goods.count - !enough) : true);
                stand(p);
                innVisit(&t, r->site);
                if (barter)
                    tap(X);
                tap(RIGHT);
                tap(A);
                assert(mended(&t.p, i) == enough && t.p.gold == (barter || !enough ? p.gold : 0));
                assert(stock(&t.p, r->goods.item) == (barter && !enough ? r->goods.count - 1 : 0));
            }
    printf("PASS %d calm jobs average %d coins. The inn is %d of them, and repairs come to %d coins or a full pocket\n", calm, each, slips, cost);
}
static void days(void) {
    // Whoever works here and whatever is mended, no day ends below nothing.
    for (unsigned k = 0; k < 1u << 8; k++)
        for (int food = 0; food < 2; food++) {
            Save p = keeper;
            unsigned r = k & 31;
            p.inn = 15 | r * MENDED | (k & 32 ? HIRED_BRAM : 0) | (k & 64 ? HIRED_FIG : 0) |
                    (k & 128 ? READ_CELLAR | ENTERED_CELLAR | SAW_COPPER | BEAT_COPPER : 0);
            if (__builtin_popcount(r) >= OPENING)
                p.inn |= INN_OPENED;
            p.innLarder = food * DAY_TICKS;
            if (!valid(&p))
                continue;
            int rate = innRate(&p);
            assert(rate >= 0 && rate <= 23 && (rate == 0 || (p.inn & INN_OPENED)));
            stand(p);
            for (int i = 0; i < 40000; i++)
                welcomeGuests(&t);
            assert(t.p.gold == p.gold && t.p.innTill >= 0 && t.p.innTill <= 23 * 40000 && valid(&t.p));
        }
    Save p = keeper;
    p.inn = 15 | ALL_REPAIRS | INN_OPENED | HIRED_BRAM | HIRED_FIG;
    p.innLarder = 3 * DAY_TICKS;
    stand(p);
    // Three days of hot suppers, then toast, and never a bill.
    for (int day = 0; day < 40; day++) {
        int before = t.p.innTill;
        for (int i = 0; i < DAY_TICKS; i++)
            welcomeGuests(&t);
        int made = t.p.innTill - before, full = innTillLimit(&t.p) * DAY_TICKS;
        assert(t.p.innTill == full || made == (day < 3 ? 20 : 12) * DAY_TICKS);
    }
    assert(t.p.innTill == innTillLimit(&t.p) * DAY_TICKS && !t.p.innLarder);
    // Sleeping through a month pays nothing, eats nothing and loses nothing.
    p.innTill = 7 * DAY_TICKS + 11;
    stand(p);
    for (int i = 0; i < 30; i++)
        passTime(&t.p, DAY_TICKS);
    assert(t.p.innTill == p.innTill && t.p.innLarder == p.innLarder && t.p.gold == p.gold && valid(&t.p));
    // Nor does an open page.
    t.page = PAUSE;
    for (int i = 0; i < 600; i++)
        step(&t, (Cmd){0});
    assert(t.p.innTill == p.innTill);
    // A full purse leaves the rest in the till.
    const int purse[] = {0, 9991, 9999};
    for (int i = 0; i < 3; i++) {
        p.gold = purse[i];
        p.innTill = 20 * DAY_TICKS + 33;
        stand(p);
        innVisit(&t, INN_DESK);
        tap(A);
        int take = i == 0 ? 20 : i == 1 ? 8 : 0;
        assert(t.p.gold == purse[i] + take && t.p.innTill == (20 - take) * DAY_TICKS + 33 && valid(&t.p));
    }
    // The larder says no before it takes anything.
    for (int nights = 0; nights <= LARDER_DAYS; nights++)
        for (int have = 0; have < 2; have++)
            for (int cook = 0; cook < 2; cook++) {
                p = keeper;
                p.inn = 15 | ALL_REPAIRS | INN_OPENED | (cook ? HIRED_BRAM : 0);
                p.innLarder = nights * DAY_TICKS;
                if (have)
                    assert(changeStock(&p, larderGoods[0], 1));
                stand(p);
                innVisit(&t, INN_DESK);
                tap(DOWN);
                tap(A);
                bool taken = have && cook && nights < LARDER_DAYS;
                assert(t.p.innLarder == (nights + taken) * DAY_TICKS && stock(&t.p, larderGoods[0]) == have - taken);
            }
    puts("PASS no debt, no bill for being away, no pay for sleeping and no coin lost to a full purse");
}
static void gifts(void) {
    Save p = keeper;
    p.inn = 15 | ALL_REPAIRS | INN_OPENED;
    stand(p);
    // A nap, a flask, a nap. It never becomes a tea shop.
    for (int i = 0; i < 20; i++) {
        innVisit(&t, MEND_ROOMS_SITE);
        innVisit(&t, MEND_KITCHEN_SITE);
        innVisit(&t, MEND_GARDEN_SITE);
        assert(stock(&t.p, SUN_TEA) == 1 && stock(&t.p, STARBLOOM) <= GARDEN_KEEPS && valid(&t.p));
    }
    assert(changeStock(&t.p, SUN_TEA, -1));
    innVisit(&t, MEND_KITCHEN_SITE);
    assert(stock(&t.p, SUN_TEA) == !(p.inn & TEA_TODAY));
    // Friends come once you've met them, in turn, and never twice at one time.
    p.knock = ENTERED_BOUGH | MET_JOSS | MET_TANSY;
    p.hold = HOLD_BITS;
    unsigned came = 0;
    for (p.sunrises = 0; p.sunrises < 40; p.sunrises++) {
        int a = innVisitor(&p, 0), b = innVisitor(&p, 1), c = innVisitor(&p, 2);
        assert(a >= 0 && b >= 0 && a != b && a != c && b != c);
        came |= 1u << a;
    }
    assert(came == 7);
    p.knock = p.hold = 0;
    for (int i = 0; i < INN_GUESTS; i++)
        assert(innVisitor(&p, i) < 0 && !innOpen(&p, FIRST_GUEST + i));
    // No story asks for a key.
    Save calm = p;
    calm.inn = 0;
    calm.area = FIELD;
    for (int q = 0; q < QUEST_COUNT; q++)
        assert(completed(&calm, q) == completed(&p, q));
    puts("PASS one flask at a time, friends in turn, and no story that needs a key");
}
// Somebody may have saved exactly where the house is now.
static void oldGround(void) {
    int moved = 0;
    for (float x = 7; x < 23; x += .37f)
        for (float z = -1; z < 10; z += .37f)
            for (int riding = 0; riding < 2; riding++) {
                Save p = {.hp = 100, .area = BELLWATER, .x = x, .z = z, .gold = 9, .riding = riding,
                          .sunhart = riding ? MET_AMA | FED_ROWAN | COURIER : 0, .apples = riding ? 7 : 0};
                assert(recoverPosition(&p) && valid(&p)); // What loading an old bank does
                stand(p);
                float d = dist(t.p.x - x, t.p.z - z);
                assert(t.p.area == BELLWATER && !solid(BELLWATER, t.p.x, t.p.z, .31f) && d < 6 && t.p.gold == 9 && valid(&t.p));
                Point next, from = {t.p.x, t.p.z}, road = {12, 12};
                assert(walkableLine(BELLWATER, from, road, .32f) || nextStep(BELLWATER, from, road, .32f, &next));
                moved += d > .01f;
            }
    if (moved < 300)
        fprintf(stderr, "Only %d moved\n", moved);
    assert(moved >= 300);
    printf("PASS %d old standing places inside the new walls step out into the yard\n", moved);
}
static void cellar(void) {
    Save p = keeper;
    p.inn = 15 | ALL_REPAIRS | INN_OPENED | READ_CELLAR | ENTERED_CELLAR;
    p.area = INN_CELLAR;
    // South of the gold line nothing arrives and nothing leaves, in any mode.
    for (int mode = 0; mode < 3; mode++) {
        p.z = CELLAR_LINE - 1.2f;
        stand(p);
        t.opt.mode = mode;
        for (int i = 0; i < 1800; i++) {
            t.tick++;
            combat(&t, (Cmd){0});
            for (int n = CELLAR_FOES; n < CELLAR_END; n++)
                assert(!hostile(&t, n) || t.enemy[n].z > CELLAR_LINE);
        }
        assert(t.p.hp == 100);
        for (int n = CELLAR_FOES; n < CELLAR_END; n++) {
            int hp = t.enemy[n].hp;
            strike(&t, n, BOW, 60);
            assert(t.enemy[n].hp == hp);
        }
    }
    // The lid: a quarter through it, everything while it's away.
    p.z = 2;
    stand(p);
    t.opt.mode = 0; // Every blow at its plain strength
    Enemy *e = t.enemy + COPPER_FOE;
    int hp = e->hp;
    strike(&t, COPPER_FOE, SWORD, 20);
    assert(e->hp == hp - 5);
    e->aim = PI;
    throwLid(&t, COPPER_FOE);
    assert(e->toy == LID_AWAY && e->path.z < e->z - 4 && !solid(INN_CELLAR, e->path.x, e->path.z, .3f));
    hp = e->hp;
    strike(&t, COPPER_FOE, SWORD, 20);
    assert(e->hp == hp - 20);
    // It goes out, and comes home once, and then the pot is shut again.
    int home = 0, out = 0;
    for (int i = 0; i < LID_AWAY; i++) {
        int before = 0, after = 0;
        for (int k = 0; k < PROJECTILES; k++)
            before += t.fight.shots[k].left > 0 && t.fight.shots[k].owner == COPPER_FOE;
        t.p.x = 6;
        t.p.z = -9;
        cellarTick(&t);
        for (int k = 0; k < PROJECTILES; k++) {
            after += t.fight.shots[k].left > 0 && t.fight.shots[k].owner == COPPER_FOE;
            if (i > 60)
                t.fight.shots[k].left = 0;
        }
        home += after > before;
        out += before > 0;
    }
    assert(home == 1 && out && !e->toy);
    // Losing costs nothing.
    p.gold = 77;
    stand(p);
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == INN_CELLAR && t.p.z < CELLAR_LINE && t.p.hp == 100 && t.p.gold == 77);
    // Winning opens the inn no wider and no story sooner. It adds one guest and one big pot.
    stand(p);
    int guests = innGuests(&t.p);
    t.enemy[COPPER_FOE].toy = 40;
    strike(&t, COPPER_FOE, SWORD, 900);
    assert((t.p.inn & BEAT_COPPER) && innGuests(&t.p) == guests + 1 && t.p.gold == 117 && valid(&t.p));
    for (int n = CELLAR_FOES; n < CELLAR_END; n++)
        assert(!hostile(&t, n));
    Save won = t.p;
    // Walk time matters. On the killing tick we are still showing
    // the impact, although the pot can no longer attack.
    assert(frameOpponent(&t) == COPPER_FOE);
    for (int i = 0; i < 60; i++)
        step(&t, (Cmd){0});
    assert(frameOpponent(&t) < 0 && t.fight.conflict);
    // A short barrel at the back of the four, the taller centre
    // vat and a full-height stone pillar. Feet still cannot pass.
    assert(solid(INN_CELLAR, 7.02f, 7.2f, .32f));
    assert(cameraBlocked(INN_CELLAR, 7.02f, 7.2f, 1.35f));
    assert(!cameraBlocked(INN_CELLAR, 7.02f, 7.2f, 1.95f));
    assert(cameraBlocked(INN_CELLAR, 7.6f, 6.4f, 2.31f));
    assert(cameraBlocked(INN_CELLAR, 3.6f, .2f, 3.2f));
    assert(!cameraBlocked(INN_CELLAR, -4.4f, -11.9f, 1.5f));
    t.p.x = 7.298f;
    t.p.z = 8.951f;
    t.p.yaw = 1.124f;
    t.pitch = .1f;
    t.opt.assist = 1;
    updateCamera(&t, true);
    assert(t.view.arm > 3 && t.view.y > 2.7f);
    t.opt.steady = 1;
    updateCamera(&t, true);
    assert(!t.view.lift);
    t.opt.steady = 0;
    t.opt.firstPerson = 1;
    updateCamera(&t, true);
    assert(t.view.x == t.p.x && t.view.z == t.p.z);
    t.opt.firstPerson = 0;
    // Full bottles leave the hoop sealed. Only the successful
    // collection changes the label, even across a relaunch.
    t.p.cordial = 99;
    assert(strstr(innVisit(&t, CELLAR_CASK), "bag") && !(t.p.inn & CELLAR_HOARD));
    assert(!strcmp(liveSite(&t, CELLAR_CASK).name, "Knock on the cask"));
    t.p.cordial--;
    assert(strstr(innVisit(&t, CELLAR_CASK), "rainy day") && (t.p.inn & CELLAR_HOARD));
    Save back;
    assert(valid(&t.p) && writeSave(1, &t.p) && load(1, &back) == SLOT_READY);
    stand(back);
    assert(!strcmp(liveSite(&t, CELLAR_CASK).name, "Look in the cask"));
    assert(strstr(innVisit(&t, CELLAR_CASK), "empty cask"));
    assert(t.p.gold == won.gold + 30 && t.p.cordial == 99 && !t.save);
    stand(won);
    assert(!hostile(&t, COPPER_FOE) && hostile(&t, CELLAR_FOES));
    // The road upstairs is never dangerous.
    won.area = ROADHOUSE;
    won.z = -6;
    stand(won);
    assert(!inDanger(&t.p));
    for (int n = 0; n < ENCOUNTERS; n++)
        assert(!hostile(&t, n) || encounters[n].area != ROADHOUSE);
    puts("PASS a gold line, a lid that comes home, a free second try and a pot that only wanted soup");
}
void lodgeChecks(void) {
    records();
    onItsOwn();
    money();
    days();
    gifts();
    oldGround();
    cellar();
}
