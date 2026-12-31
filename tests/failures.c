// GNU ld --wrap redirects only this test executable's file operations.
#include "game.h"
#include "hammerbeat.h"
#include "valvebeat.h"
#include "savetimes.h"
#include "conversations.h"
#include "market.h"
#include "room.h"
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <fcntl.h>

enum Failure { OK, FULL, SHORT, SYNC, DENIED, READ_ONLY, REMOUNT, DIRECTORY_SYNC } failure;
static int media;
int __real_fstatvfs(int fd, struct statvfs *v);
int __wrap_fstatvfs(int fd, struct statvfs *v) {
    int rc = __real_fstatvfs(fd, v);
    if (!rc) {
        if (media == READ_ONLY || failure == REMOUNT)
            v->f_flag |= ST_RDONLY;
        if (media == FULL)
            v->f_bavail = 0;
    }
    return rc;
}

ssize_t __real_write(int fd, const void *buf, size_t count);
int __real_fsync(int fd);
int __real_renameat(int olddir, const char *oldname, int newdir, const char *newname);

ssize_t __wrap_write(int fd, const void *buf, size_t count) {
    if (failure == READ_ONLY || failure == REMOUNT) {
        errno = failure == REMOUNT ? EIO : EROFS;
        return -1;
    }
    if (failure == FULL) {
        errno = ENOSPC;
        return -1;
    }
    return __real_write(fd, buf, failure == SHORT ? count / 2 : count);
}

int __wrap_fsync(int fd) {
    struct stat st;
    if (failure == SYNC || (failure == DIRECTORY_SYNC && !fstat(fd, &st) && S_ISDIR(st.st_mode))) {
        errno = EIO;
        return -1;
    }
    return __real_fsync(fd);
}

int __wrap_renameat(int a, const char *b, int c, const char *d) {
    if (failure == DENIED) {
        errno = EACCES;
        return -1;
    }
    return __real_renameat(a, b, c, d);
}

static void flip(const char *name, off_t offset) {
    int fd = open(name, O_RDWR);
    assert(fd >= 0);
    unsigned char byte;
    assert(pread(fd, &byte, 1, offset) == 1);
    byte ^= 1;
    assert(pwrite(fd, &byte, 1, offset) == 1);
    assert(!close(fd));
}

// An observation must never cover up the card error or credit a
// failed transaction. Give every reached operation one unit of time.
static double testClock(void) {
    static double t;
    errno = EDOM;
    return ++t;
}
// Reading the card, meeting Tick, and standing up to her both ways. Four
// writes, seven faults each. What was there before is there after.
static void rivalWrites(void) {
    static const int sites[] = {BEST_CAP, ENSIGN_TICK, BEST_CAP, ENSIGN_TICK};
    Save p = {.hp = 100, .area = TRAINING, .z = -.9f, .flags = ARMED, .weapon = SWORD, .badges = GRADUATED,
              .bestBout = 900, .blades = 40, .gold = 12};
    assert(valid(&p) && rivalReady(&p));
    int runs = 0;
    for (int part = 0; part < COUNT(sites); ++part) {
        Save after = p;
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            failure = OK;
            assert(writeSave(2, &p));
            static Game t;
            init(&t);
            t.slot = 2;
            resume(&t, p);
            t.page = PLAY;
            rivalVisit(&t, sites[part]);
            if (part > 1) {
                assert(t.bout.running && !t.save);
                t.bout.lull = 0, t.bout.feathers = 1, t.bout.puffed = true;
                t.bout.watching = t.bout.before = 0;
                if (part == 2)
                    rivalStruck(&t, SWORD);
                else {
                    railCall(&t, (Cmd){.hit = X});
                    while (t.bout.running)
                        rivalTick(&t);
                }
            }
            after = safeProfile(&t);
            assert(t.save && valid(&after) && after.rival != p.rival && after.gold == p.gold && after.xp == p.xp);
            failure = i;
            finishSave(&t);
            assert(!t.saved && t.card != CARD_OK);
            failure = OK;
            Save disk;
            assert(load(2, &disk) == SLOT_READY);
            assert(disk.rival == p.rival || (i == DIRECTORY_SYNC && disk.rival == after.rival));
            t.save = 3;
            finishSave(&t);
            assert(t.card == CARD_OK && load(2, &disk) == SLOT_READY && disk.rival == after.rival &&
                   disk.gold == p.gold && disk.xp == p.xp && disk.bestBout == p.bestBout);
            ++runs;
        }
        p = after;
    }
    assert(stoodUp(&p) && (p.rival & 15) == 15);
    printf("PASS her best cap, Tick and both bouts across %d interrupted writes\n", runs);
}
static void timedWrites(void) {
    Save p = {.hp=100, .z=-27};
    assert(valid(&p) && !mkdir("clock",0700) && storage("clock"));
    static const CardIssue reason[]={CARD_OK, CARD_FULL, CARD_IO, CARD_IO, CARD_DENIED,
                                    CARD_READ_ONLY, CARD_READ_ONLY, CARD_IO};
    for (int i=FULL; i<=DIRECTORY_SYNC; ++i) {
        SaveTimes t = {.now=testClock};
        failure = i;
        timeSave(&t);
        assert(!writeSave(0,&p) && lastWriteIssue()==reason[i] && !t.durable);
        timeSave(NULL);
        assert(t.revision==1 && t.elapsed[WRITE_TEMP]==1 && t.elapsed[CLOSE_TEMP]==1);
        assert(t.elapsed[SYNC_TEMP]==(i==SYNC || i==DENIED || i==DIRECTORY_SYNC));
        assert(t.elapsed[RENAME_BANK]==(i==DENIED || i==DIRECTORY_SYNC));
        assert(t.elapsed[SYNC_FOLDER]==(i==DIRECTORY_SYNC));
    }
    failure=OK;
    p.gold=18;
    SaveTimes t = {.now=testClock};
    timeSave(&t);
    assert(writeSave(0,&p) && t.durable && t.bytes>=96 && t.revision==2);
    timeSave(NULL);
    for (int k=0;k<SAVE_STAGES;++k)
        assert(t.elapsed[k]==1);
    Save result;
    assert(load(0,&result)==SLOT_READY && result.gold==18);
    puts("PASS timing the same writes through seven failures, directory retry and reload");
}

// Exercise both halves of a real purchase and the two permanent rewards.
// Failure to sync the directory may leave the new pair visible. In that
// case the previous traveler and the complete new one are both safe.
// The book and the purse must always describe the same catch. First
// record both awards, then take the two purses in installments.
// Eating, selling and bottling each pay from both sides of the wall.
// A single bank must contain either the bill and the meal or neither.
// A field kitchen can spend the last two different ingredients together.
// The meal, both costs and its practice travel in one bank, even on a retry.
static void panWrites(const CardIssue expected[]) {
    static Game cook;
    Save before = {.hp = 61, .area = FIELD, .z = -5, .weapon = MAUL, .maul = 1,
                   .flags = ARMED, .arms = (3u << (2 * NUMBER_NINE)) | (ARM_READY << NUMBER_NINE),
                   .xp = 900, .gold = MAX_COINS, .herbs = 2, .honey = 1,
                   .pot = (KNOWS_DISH << STAR_JAM) | (KNOWS_DISH << BLUE_TROUT) | BLUE_TROUT * MEAL};
    assert(valid(&before) && panInHand(&before));
    for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
        assert(writeSave(2, &before));
        init(&cook);
        cook.slot = 2;
        resume(&cook, before);
        cook.page = SUPPLIES;
        supplies(&cook, (Cmd){.hit = Y});
        assert(cook.page == STEWPOT && panBook(&cook));
        stewInput(&cook, A);
        assert(!cook.save && cook.stew.which == STAR_JAM);
        stewInput(&cook, A);
        assert(cook.save && cook.p.hp == 100 && !cook.p.herbs && !cook.p.honey);
        failure = i;
        finishSave(&cook);
        failure = OK;
        assert(!cook.saved && cook.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
        for (int retry = 0; retry <= 1; ++retry) {
            if (retry) {
                cook.save = 3;
                finishSave(&cook);
                assert(cook.card == CARD_OK);
            }
            Save disk;
            assert(load(2, &disk) == SLOT_READY && panInHand(&disk));
            bool eaten = mealToday(&disk) == STAR_JAM;
            assert(eaten == !!retry || (!retry && i == DIRECTORY_SYNC && eaten));
            const Save *which = eaten ? &cook.p : &before;
            assert(disk.pot == which->pot && disk.herbs == which->herbs && disk.honey == which->honey &&
                   disk.hp == which->hp && disk.xp == before.xp && disk.gold == MAX_COINS);
        }
    }
    puts("PASS pan supper, replaced meal, health and both ingredients stay together across seven failures and retries");
}

static void stoveWrites(const CardIssue expected[]) {
    static Game cook;
    Save before = {.hp = 100, .area = OWLHOLD, .z = -6, .knock = ENTERED_BOUGH, .hold = HOLD_BITS,
                   .march = ENTERED_MARCH | ROW_SET | ANSWERED_BLUE | MARKET_SET | MET_POLLARD,
                   .xp = 4950, .crafting = 60, .moonMark = POCKET_STOVE, .fish = 2, .herbs = 3,
                   .marchCatch = {1, 1}, .marchBest = {waters[QUAY_WATER].low, waters[STEP_WATER].low},
                   .hushfins = 1, .eels = 1};
    assert(stallRows(&before, KITCHEN) == 6);
    for (int row = 3; row < stallRows(&before, KITCHEN); ++row) {
        const Deal *deal = stalls[KITCHEN].deals + row;
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(writeSave(2, &before));
            init(&cook);
            cook.slot = 2;
            resume(&cook, before);
            openShop(&cook, KITCHEN);
            cook.row = row;
            trading(&cook, (Cmd){.hit = A});
            Save made = safeProfile(&cook);
            assert(cook.save == 1 && valid(&made) && made.crafting == 65 && stock(&made, deal->item) == 1);
            failure = i;
            finishSave(&cook);
            failure = OK;
            assert(!cook.saved && cook.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            for (int retry = 0; retry <= 1; ++retry) {
                if (retry) {
                    cook.save = 3;
                    finishSave(&cook);
                    assert(cook.card == CARD_OK);
                }
                Save disk;
                assert(load(2, &disk) == SLOT_READY && learnedSoup(&disk) && disk.moonMark == POCKET_STOVE);
                int meals = stock(&disk, deal->item);
                assert(meals == retry || (!retry && i == DIRECTORY_SYNC && meals == 1));
                const Save *which = meals ? &made : &before;
                assert(disk.crafting == which->crafting && disk.xp == which->xp &&
                       disk.herbs == which->herbs && disk.fish == which->fish &&
                       disk.eels == which->eels && disk.hushfins == which->hushfins);
            }
        }
    }
    puts("PASS Pocket Stove costs, meals and practice through publication failure and retry");
}

// The vote happens once. Checking the tally is free, including after
// cancelling the first confirmation. Recovery may see either side of a
// directory sync failure, never the other vote or a second morning.
static void wheelWrites(const CardIssue expected[]) {
    static Game t;
    Save before = {.hp = 100, .area = SUN_STORE, .z = -6, .gold = 60, .flags = ARMED, .weapon = SWORD,
                   .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
                   .table = SHARED_DAWN - 1, .clock = 340 * MINUTE_TICKS, .sunrises = 11};
    int cases = 0;
    assert(valid(&before));
    for (int wheel = 0; wheel < 2; ++wheel) {
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(writeSave(2, &before));
            init(&t);
            t.slot = 2;
            resume(&t, before);
            t.page = PLAY;
            assert(!tableVisit(&t, SHARED_WHEEL + wheel));
            dawnInput(&t, A);
            dawnInput(&t, X);
            dawnInput(&t, B);
            dawnInput(&t, A);
            assert(!t.save && t.dawnSure && t.p.table == before.table);
            dawnInput(&t, A);
            Save after = safeProfile(&t);
            assert(valid(&after) && t.save == 1 && after.sunrises == before.sunrises + 1);
            assert(after.table == (before.table | (wheel ? RETURNED_HOURS : SHARED_DAWN)));
            failure = i;
            finishSave(&t);
            failure = OK;
            assert(!t.saved && t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            Save saved;
            assert(load(2, &saved) == SLOT_READY);
            const Save *visible = (i == DIRECTORY_SYNC && saved.table == after.table) ? &after : &before;
            assert(saved.table == visible->table && saved.sunrises == visible->sunrises && saved.clock == visible->clock);
            assert(t.page == PAUSE && t.row == 3 && !t.save);
            step(&t, (Cmd){.hit = A});
            assert(t.page == PAUSE && t.save == 3);
            finishSave(&t);
            assert(t.saved && t.card == CARD_OK && load(2, &saved) == SLOT_READY);
            assert(saved.table == after.table && saved.sunrises == after.sunrises && saved.clock == after.clock);
            assert(saved.gold == after.gold && saved.xp == after.xp && saved.city == before.city && saved.deep == before.deep);
            step(&t, (Cmd){.hit = B});
            assert(t.page == PLAY && !t.save);
            assert(tableVisit(&t, SHARED_WHEEL + !wheel) && t.page == PLAY && !t.save);
            resume(&t, saved);
            t.page = PLAY;
            assert(tableVisit(&t, SHARED_WHEEL + wheel) && t.page == PLAY && !t.save);
            assert(t.p.sunrises == after.sunrises && t.p.table == after.table);
            ++cases;
        }
    }
    printf("PASS both votes and a single morning through %d interrupted writes and retries\n", cases);
}

static void kitchenWrites(const CardIssue expected[]) {
    static Game cook;
    for (int op = 0; op < 6; op++) { // The last two are Iris's, one from each account
        Save before = {.area = BIG_ROOM, .hp = 75, .xp = 900, .z = 1, .gold = 123,
                       .flags = HATCH | BOSS | PAID | DEED, .puzzle = 3, .pets = SAW_BIG_ROOM,
                       .herbs = 1, .storedHerbs = 1, .storedHoney = 1, .pot = KNOWS_DISH << STAR_JAM};
        if (op == 3) {
            before.area = HOME;
            before.storedHerbs = 98;
            before.herbs = 3;
        }
        if (op > 3) {
            before.area = HOME;
            before.amber = MET_HOBB | SAW_FAIR | FAIR_SPAN | MET_IRIS | COAXED | LED_ACROSS | IN_YARD |
                           AMBER_RETURN | (33u << WEST_LOAD) | (22u << EAST_LOAD);
            before.partnership = RUNS;
            before.till = 40 * DAY_TICKS + 17;
            before.travels[LEDGER_SINCE] = 1;
        }
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            init(&cook);
            cook.slot = 2;
            resume(&cook, before);
            if (op > 3) {
                openPantry(&cook);
                pantryInput(&cook, (Cmd){.hit = SHOT});
                pantryInput(&cook, (Cmd){.hit = DOWN});
                if (op == 5)
                    pantryInput(&cook, (Cmd){.hit = X});
                pantryInput(&cook, (Cmd){.hit = A});
                pantryInput(&cook, (Cmd){.hit = A});
                assert(cook.p.storedHoney == 2 && (op == 5 ? cook.p.till < before.till && cook.p.gold == before.gold
                                                          : cook.p.gold < before.gold && cook.p.till == before.till));
            } else if (op == 3) {
                openPantry(&cook);
                while (goods[cook.row].id != STARBLOOM)
                    pantryInput(&cook, (Cmd){.hit = DOWN});
                pantryInput(&cook, (Cmd){.hit = X});
                assert(cook.p.storedHerbs == 99 && cook.p.herbs == 2);
            } else {
                openPot(&cook);
                if (op == 2) {
                    stewInput(&cook, A);
                    stewInput(&cook, SPRINT);
                } else {
                    stewInput(&cook, R);
                    stewInput(&cook, SPRINT);
                }
                stewInput(&cook, Y);
                assert(cook.p.herbs == 1 && cook.p.storedHerbs == 1 && cook.p.storedHoney == 1);
                stewInput(&cook, op == 1 ? X : A);
                assert(!cook.p.herbs && !cook.p.storedHerbs && cook.p.storedHoney == (op == 2));
                assert(mealToday(&cook.p) == (op == 0 ? STAR_JAM : 0));
                assert(ordersSent(&cook.p) == (op == 1) && cook.p.tea == (op == 2));
            }
            Save after = safeProfile(&cook);
            assert(cook.save == 1 && valid(&after));
            failure = i;
            finishSave(&cook);
            failure = OK;
            assert(!cook.saved && cook.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            for (int retry = 0; retry < 2; retry++) {
                if (retry) {
                    cook.save = 3;
                    finishSave(&cook);
                    assert(cook.card == CARD_OK);
                }
                Save disk;
                assert(load(2, &disk) == SLOT_READY);
                bool newer = disk.herbs == after.herbs && disk.storedHoney == after.storedHoney;
                if (retry || i != DIRECTORY_SYNC)
                    assert(newer == (retry != 0));
                const Save *s = newer ? &after : &before;
                assert(disk.herbs == s->herbs && disk.storedHerbs == s->storedHerbs &&
                       disk.storedHoney == s->storedHoney && disk.honey == s->honey && disk.till == s->till &&
                       disk.travels[LEDGER_EARNED] == s->travels[LEDGER_EARNED] &&
                       disk.travels[LEDGER_SPENT] == s->travels[LEDGER_SPENT] &&
                       disk.pot == s->pot && disk.tea == s->tea && disk.hp == s->hp &&
                       disk.gold == s->gold && disk.xp == s->xp);
            }
        }
    }
    puts("PASS pantry, star jam, order, tea and two baskets across 42 failed writes, reloads and retries");
}
// The candles move between shelves. Neither a paid ingredient nor a
// displaced jug can be lost independently of a successful placement.
static void cottageWrites(const CardIssue expected[]) {
    static Game t;
    for (int op = 0; op < 3 + POTS; op++) {
        Save before = {.area = HOME, .hp = 94, .xp = 900, .puzzle = 3, .gold = MAX_COINS - 1,
                       .flags = HATCH | BOSS | PAID | DEED | REED,
                       .honey = 1, .storedHoney = 1, .crafting = 99};
        if (op == 1 || op == 2) {
            before.room.item[BEE_CANDLE] = SILL_FIRST;
            before.room.item[OCHRE_JUG] = LEFT_LEDGE;
            before.honey = before.storedHoney = 99;
        } else if (op >= 3) {
            before.area = SUNROOM;
            before.z = -1.9f;
            before.cottage = (1u << WORK_SUNROOM) | ((3u * POT_STAGE) << (2 * (op - 3)));
            before.honey = before.herbs = 98;
        }
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            init(&t);
            t.slot = 2;
            resume(&t, before);
            if (op < 3) {
                openRoom(&t);
                roomInput(&t, R);
                assert(t.room.spot == SILL_FIRST);
                if (op == 1)
                    for (int j = SILL_FIRST; j < LEFT_LEDGE; j++)
                        roomInput(&t, RIGHT);
                if (op == 2)
                    roomInput(&t, Y);
                else {
                    t.room.choice = BEE_CANDLE;
                    roomInput(&t, A);
                }
                assert(t.room.confirm && !t.save);
                roomInput(&t, A);
                if (!op)
                    assert(onDisplay(&t.p, SILL_FIRST) == BEE_CANDLE && !t.p.honey &&
                           !t.p.storedHoney && t.p.crafting == 100);
                else {
                    assert(!onDisplay(&t.p, SILL_FIRST) && t.p.honey == 99 && t.p.storedHoney == 99);
                    if (op == 1)
                        assert(onDisplay(&t.p, LEFT_LEDGE) == BEE_CANDLE &&
                               t.p.room.item[OCHRE_JUG] == PUT_AWAY);
                    else
                        assert(t.p.room.item[BEE_CANDLE] == PUT_AWAY);
                }
            } else {
                assert(cottageVisit(&t, SUN_POT + op - 3));
                assert(t.p.cottage & ((unsigned)TENDED << (op - 3)));
                assert(t.p.honey == 98 + (op == 4) && t.p.herbs == 98 + (op == 3 || op == 5) &&
                       t.p.gold == before.gold + (op == 6));
            }
            Save after = safeProfile(&t);
            assert(t.save == 1 && valid(&after));
            failure = i;
            finishSave(&t);
            failure = OK;
            assert(!t.saved && t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            for (int retry = 0; retry < 2; retry++) {
                if (retry) {
                    t.save = 3;
                    finishSave(&t);
                    assert(t.card == CARD_OK);
                }
                Save disk;
                assert(load(2, &disk) == SLOT_READY);
                bool newer = op < 3 ? disk.room.item[BEE_CANDLE] == after.room.item[BEE_CANDLE]
                                    : disk.cottage == after.cottage;
                if (retry || i != DIRECTORY_SYNC)
                    assert(newer == (retry != 0));
                const Save *s = newer ? &after : &before;
                assert(!memcmp(disk.room.item, s->room.item, sizeof disk.room.item) &&
                       disk.crafting == s->crafting && disk.cottage == s->cottage &&
                       disk.herbs == s->herbs && disk.honey == s->honey && disk.gold == s->gold &&
                       disk.storedHoney == s->storedHoney && disk.flags == s->flags);
            }
        }
    }
    puts("PASS making, replacing, packing and all four sunroom gifts across 49 failed writes and retries");
}

static void prizeWrites(const CardIssue expected[]) {
    static Game t;
    Save first = shopper();
    first.gold = MAX_COINS - 1;
    first.tackle = MET_FATHOM;
    for (int op = 0; op < 10; op++) {
        if (op == 5)
            first.oddities |= 1u << HALF_TICKET;
        Save after = {0};
        if (op > 1 && op < 6)
            first.gold -= op == 2 ? 2 : 3;
        if (op == 6)
            first = (Save){.hp = 100, .area = OWLHOLD, .z = -6, .knock = ENTERED_BOUGH | MET_JOSS,
                           .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
                           .frost = FROST_KNOWN, .briar = BRIAR_BITS, .flags = ARMED, .weapon = SWORD,
                           .wild = WILD_BITS & ~(PAID_QUARRY << LONG_TOM), .gold = MAX_COINS};
        if (op == 7)
            first.court = COURT_BITS & ~PAID_KING;
        if (op >= 8)
            first.gold -= op == 8 ? 1 : 139;
        for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
            assert(valid(&first) && writeSave(2, &first));
            init(&t);
            t.slot = 2;
            resume(&t, first);
            if (!op) {
                t.rod.kind = OLD_FISH;
                t.rod.size = fishes[OLD_FISH].low;
                landed(&t);
                assert(t.p.fishPay == 3 && t.p.gold == MAX_COINS);
            } else if (op == 1) {
                assert(clubVisit(&t, BURDOCK) && t.p.clubPay == 5);
            } else if (op == 2) {
                assert(tackleVisit(&t, FATHOM) && t.p.fishPay == 1 && t.p.clubPay == 5);
            } else if (op == 3) {
                assert(clubVisit(&t, BURDOCK) && t.p.clubPay == 2 && t.p.fishPay == 1);
            } else if (op == 4) {
                assert(tackleVisit(&t, FATHOM) && t.p.clubPay == 2 && !t.p.fishPay);
                assert(clubVisit(&t, BURDOCK) && !t.p.clubPay && t.p.gold == MAX_COINS);
            } else if (op == 5) {
                passTime(&t.p, DAY_TICKS - t.p.clock);
                assert(t.p.ferryWalk == FERRY_WALK && t.p.gold == MAX_COINS);
                t.save = 1; // Same checkpoint as waiting at the chimes.
            } else {
                static const unsigned held[] = {40, 140, 139, 0};
                assert(wildVisit(&t, HUNT_BOOK) && t.p.huntPay == held[op - 6]);
                assert(t.p.gold == MAX_COINS && wardenRank(&t.p) == (op == 6 ? THORN_WARDEN : WARDEN_CAPTAIN));
            }
            assert(t.save == 1 && valid(&t.p));
            after = safeProfile(&t);
            failure = i;
            finishSave(&t);
            assert(!t.saved && t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            failure = OK;
            for (int retry = 0; retry <= 1; retry++) {
                if (retry) {
                    t.save = 3;
                    finishSave(&t);
                    assert(t.card == CARD_OK);
                }
                Save disk;
                assert(load(2, &disk) == SLOT_READY);
                bool newer = disk.clubPay == after.clubPay && disk.fishPay == after.fishPay &&
                             disk.ferryWalk == after.ferryWalk && disk.huntPay == after.huntPay;
                if (retry || i != DIRECTORY_SYNC)
                    assert(newer == (retry != 0));
                const Save *want = newer ? &after : &first;
                assert(disk.gold == want->gold && disk.xp == want->xp && disk.club == want->club &&
                       disk.huntPay == want->huntPay && disk.wild == want->wild && disk.court == want->court &&
                       disk.fishPay == want->fishPay && disk.clubPay == want->clubPay &&
                       disk.ferryWalk == want->ferryWalk && disk.sunrises == want->sunrises &&
                       fishBest(&disk, OLD_FISH) == fishBest(want, OLD_FISH));
            }
        }
        first = after;
    }
    puts("PASS first catch, joining, three collections and a ferry stamp through 42 failed writes and retries");
    puts("PASS last hunt tick, a promotion, one coin and the rest through 28 failed writes and retries");
}

static void schoolWrites(const CardIssue expected[]) {
    static Game t;
    Save first = {.hp = 100,
                  .area = NURSERY,
                  .lake = SAW_OSIER,
                  .z = -13.25f,
                  .ember = EMBER_BITS & ~SEAM_TODAY,
                  .deep = ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW,
                  .knock = ENTERED_BOUGH | MET_JOSS,
                  .frost = FROST_KNOWN,
                  .xp = 9990,
                  .gold = 201,
                  .school = ENTERED_GLASS | MET_CRESS | SCHOOL_LESSONS};
    assert(changeStock(&first, SKY_GLASS, 1));
    for (int op = 0; op < 3; op++) {
        Save after = {0};
        if (op == 2)
            first.school |= OPEN_RUNS | WILLOW_ROOTS;
        for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
            assert(valid(&first) && writeSave(2, &first));
            init(&t);
            t.slot = 2;
            resume(&t, first);
            if (op == 0) {
                schoolVisit(&t, BINDING_BENCH);
                millInput(&t, (Cmd){.hit = DOWN});
                millInput(&t, (Cmd){.hit = A});
                millInput(&t, (Cmd){.hit = A});
                assert(cuffHand(t.p.school) == ICE_HAND && !stock(&t.p, SKY_GLASS));
            } else if (op == 1) {
                schoolVisit(&t, SLUICE_TABLE);
                millInput(&t, (Cmd){.hit = A});
                for (int j = 0; j < 30 && t.mill.mode == MILL_PUZZLE; j++)
                    millInput(&t, (Cmd){.hit = millHint(&t.mill)});
                assert(runsOpen(t.p.school) == 1 && t.p.xp == 10010);
            } else {
                schoolVisit(&t, CRESS);
                millInput(&t, (Cmd){.hit = A});
                millInput(&t, (Cmd){.hit = A});
                assert(completed(&t.p, Q_SCHOOL) && t.p.gold == 231 && t.p.xp == 10085);
            }
            assert(t.save == 1);
            after = t.p;
            failure = i;
            finishSave(&t);
            assert(!t.saved && t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            failure = OK;
            Save disk;
            assert(load(2, &disk) == SLOT_READY);
            bool committed = disk.school == after.school;
            if (i != DIRECTORY_SYNC)
                assert(!committed);
            const Save *check = committed ? &after : &first;
            assert(disk.school == check->school && disk.gold == check->gold &&
                   disk.xp == check->xp);
            assert(stock(&disk, SKY_GLASS) == stock(check, SKY_GLASS));
            t.save = 3;
            finishSave(&t);
            assert(t.card == CARD_OK && load(2, &disk) == SLOT_READY);
            assert(disk.school == after.school && disk.xp == after.xp && disk.gold == after.gold);
            assert(!stock(&disk, SKY_GLASS));
            if (op == 2) {
                resume(&t, disk);
                assert(schoolVisit(&t, CRESS) != NULL && t.p.xp == 10085 && t.p.gold == 231);
            }
        }
        first = after;
    }
    puts("PASS binding purchase, mill repair and willow reward, seven failures then durable retry "
         "each");
}

// At Talla's, a failed write must leave a whole preparation on either
// side of the rename. Nothing may spend a sky glass or pay for the
// spring a second time while retrying.
static void forgeWrites(const CardIssue expected[]) {
    static Game t;
    Save first = {.hp = 100, .z = -27, .gold = LIMB_COST, .glass = 2,
                  .flags = ARMED, .weapon = SWORD, .xp = 9990, .crafting = 95,
                  .lake = SAW_OSIER, .knock = ENTERED_BOUGH, .hold = HOLD_BITS, .trials = YARD_ENTERED,
                  .ember = EMBER_BITS & ~SEAM_TODAY,
                  .deep = ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW,
                  .school = ENTERED_GLASS | MET_CRESS | PAN_LESSON};
    for (int op = 0; op < 6; op++) {
        Save after = {0};
        if (op == 4)
            first.hammer |= HEARD_HAMMER | BRAKED_HAMMER;
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&first) && writeSave(2, &first));
            init(&t);
            t.slot = 2;
            resume(&t, first);
            openShop(&t, ANVIL);
            visitBench(&t, BENCH_CARD);
            t.save = 0;
            if (op == 1 || op == 2) {
                t.bench.mode = BENCH_PAY;
                t.bench.choice = op == 1 ? HORN_BOW : LIMBS;
                workInput(&t, (Cmd){.hit = A});
                assert(bowLimb(&t.p) == HORN_BOW && !t.p.gold && t.p.glass == 2 - op);
                assert(fireflyBow(&t.p) == (op == 2));
            } else if (op == 4) {
                workInput(&t, (Cmd){.hit = A});
                assert(t.bench.claimed && t.p.xp == 10065 && t.p.crafting == 100);
            } else {
                t.bench.mode = op == 0 ? BENCH_WRITE : op == 3 ? BENCH_SWAP : BENCH_UNDO;
                workInput(&t, (Cmd){.hit = A});
                assert(t.p.spare == (op == 5 ? 0 : tieRoll(&first)));
                if (op == 3)
                    assert(!fireflyBow(&t.p) && bowLimb(&t.p) == ASH_BOW);
            }
            after = t.p;
            assert(valid(&after) && t.save == 1);
            failure = i;
            finishSave(&t);
            assert(!t.saved && t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            failure = OK;
            Save disk;
            assert(load(2, &disk) == SLOT_READY);
            bool committed = disk.hammer == after.hammer && disk.spare == after.spare;
            assert(!committed || i == DIRECTORY_SYNC);
            const Save *v = committed ? &after : &first;
            assert(disk.hammer == v->hammer && disk.spare == v->spare &&
                   disk.crafting == v->crafting && disk.xp == v->xp &&
                   disk.gold == v->gold && disk.glass == v->glass);
            t.save = 3;
            finishSave(&t);
            assert(t.card == CARD_OK && load(2, &disk) == SLOT_READY);
            assert(disk.hammer == after.hammer && disk.spare == after.spare &&
                   disk.crafting == after.crafting && disk.xp == after.xp &&
                   disk.gold == after.gold && disk.glass == after.glass);
            if (op == 4) {
                resume(&t, disk);
                openShop(&t, ANVIL);
                visitBench(&t, BENCH_CARD);
                workInput(&t, (Cmd){.hit = A});
                assert(!t.bench.claimed && t.p.xp == 10065 && !t.p.gold && !t.p.glass);
            }
        }
        first = after;
    }
    puts("PASS two fittings, three roll changes and one spring, seven write failures and retries each");
}

// A stamp is the checkpoint. No half-finished turn or crossed bell is
// carried into a retry. Let the actual game pages commit each change.
static void fairWrites(const CardIssue expected[]) {
  Game t;
  Save before = {.hp = 100,
                 .x = 49.5f,
                 .z = -577,
                 .calls = (1u << TANGLE) | KNOT_DONE,
                 .xp = 9968};
  for (int action = 0; action < 8; action++) {
    Save after = {0};
    for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
      assert(valid(&before) && writeSave(2, &before));
      init(&t);
      t.slot = 2;
      resume(&t, before);
      t.save = 0;
      int town = midwayTown(&t.p);
      assert(!thursdayVisit(&t, TIN_SALT + town) && t.page == THURSDAY);
      if (action == 0) {
        assert(t.midway.mode == TIN_TALK && t.p.thursday == KNOT_TICKET);
      } else if (action == 1 || action == 7) {
        assert(town == AT_TANGLE && !t.save);
        t.midway.mode = TIN_CATCH;
        t.midway.count = SOCKS_TO_NET - 1;
        t.midway.spin = SOCK_FLIGHT - 1;
        t.midway.gust = action == 7;
        t.midway.missed = action == 1;
        t.midway.pos = sockPeg(&t.midway);
        for (int j = 0; j <= SOCK_WAIT; j++)
          midwayInput(&t, (Cmd){0});
        assert(t.midway.mode == TIN_STAMP && t.midway.first == (action == 1));
        assert(t.midway.bright == (action == 7) && (t.p.thursday & SOCK_STAMP));
      } else if (action == 2 || action == 4) {
        midwayInput(&t, (Cmd){.hit = X});
        int to = action == 2 ? AT_BAKERS : AT_TANGLE;
        if (t.midway.choice != to)
          midwayInput(&t, (Cmd){.hit = LEFT});
        assert(t.midway.mode == TIN_ROADS && t.midway.choice == to && !t.save);
        midwayInput(&t, (Cmd){.hit = A});
        assert(t.midway.mode == TIN_GONE && midwayTown(&t.p) == to);
      } else if (action == 3) {
        t.midway.mode = TIN_BALANCE;
        int setting[] = {5, 2, 3};
        for (int j = 0; j < 3; j++) {
          t.midway.pos = setting[j];
          midwayInput(&t, (Cmd){.hit = A});
          assert(!t.save);
        }
        midwayInput(&t, (Cmd){.hit = A});
        assert(t.midway.mode == TIN_STAMP && t.midway.bright &&
               (t.p.thursday & TEA_STAR));
      } else {
        midwayInput(&t, (Cmd){.hit = Y});
        assert(t.midway.mode == TIN_ORDER);
        midwayInput(&t, (Cmd){.hit = RIGHT});
        midwayInput(&t, (Cmd){.hit = A});
        assert(t.midway.mode == TIN_MARCH && !t.save);
        for (int j = 0; j < MARCH_LENGTH; j++)
          midwayInput(&t, (Cmd){.hit = (j == 34 ? A : 0)});
        assert(t.midway.mode == TIN_REPLY && t.midway.first == (action == 5) &&
               t.p.xp == 10033);
        assert((t.p.thursday & KNOT_WAVED) && midwayFirst(&t.p) == action - 4);
      }
      after = t.p;
      assert(t.save == 1 && valid(&after) && before.thursday != after.thursday);
      failure = i;
      finishSave(&t);
      assert(!t.saved &&
             t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
      failure = OK;
      Save disk;
      assert(load(2, &disk) == SLOT_READY);
      const Save *kept = disk.thursday == after.thursday ? &after : &before;
      assert(kept == &before || i == DIRECTORY_SYNC);
      assert(disk.thursday == kept->thursday && disk.xp == kept->xp &&
             disk.gold == kept->gold && disk.calls == kept->calls);
      t.save = 3;
      finishSave(&t);
      assert(t.card == CARD_OK && load(2, &disk) == SLOT_READY);
      assert(disk.thursday == after.thursday && disk.xp == after.xp &&
             disk.gold == after.gold && disk.calls == after.calls);
    }
    before = after;
    // A different trip to Bellbough earned this stamp. The controller
    // routes check both orders and save again after the sliding game.
    if (action == 4)
      before.thursday |= BOOT_STAMP;
  }
  puts("PASS fair ticket, stamps, moves, parade, repeat and gold edge through "
       "seven failures and retries each");
}

// Trip a different write stage for each of the changes that could strand
// a traveler aboard, pay out again, or leave the compass in two places.
// Start with the successful first watch above. Interruption during a
// payment, a drawing or a return trip must leave one coherent generation.
// Follow a real ferry save down the well. At every failure, preserve one
// whole generation, including both glasses and the first-clear payment.
// Interrupt the purchase as well as the free path. A failed sync may
// leave the new bank visible. Never retain just the payment or just the
// reward, including the first moving catch and a change of equipment.
static void retryCrossing(Game *t, const CardIssue expected[], int i, Save before, Save after) {
    failure = i;
    finishSave(t);
    assert(!t->saved && t->card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
    failure = OK;
    for (int pass = 0; pass < 2; ++pass) {
        Save disk;
        if (pass) {
            t->save = 3;
            finishSave(t);
            assert(t->card == CARD_OK);
        }
        assert(load(2, &disk) == SLOT_READY);
        bool updated = disk.quay == after.quay && disk.farstep == after.farstep &&
                       disk.sleeve == after.sleeve && disk.pearYard == after.pearYard && disk.ashbank == after.ashbank &&
                       disk.bellows == after.bellows && disk.debt == after.debt &&
                       disk.furnace == after.furnace && disk.audience == after.audience &&
                       disk.palace == after.palace && disk.watchfire == after.watchfire && disk.wheel == after.wheel &&
                       disk.lid == after.lid && disk.drove == after.drove &&
                       disk.parcels == after.parcels && disk.picnic == after.picnic && disk.lateCart == after.lateCart &&
                       disk.roadLamps == after.roadLamps && disk.turn == after.turn && disk.postscript == after.postscript &&
                       disk.gold == after.gold && disk.clock == after.clock &&
                       disk.whiteTrip == after.whiteTrip && disk.lastTrip == after.lastTrip &&
                       disk.area == after.area;
        const Save *kept = updated ? &after : &before;
        assert(pass ? kept == &after : (kept == &before || i == DIRECTORY_SYNC));
        assert(disk.quay == kept->quay && disk.area == kept->area &&
               disk.farstep == kept->farstep && disk.sleeve == kept->sleeve &&
               disk.pearYard == kept->pearYard && disk.ashbank == kept->ashbank &&
               disk.bellows == kept->bellows && disk.debt == kept->debt && disk.furnace == kept->furnace &&
               disk.audience == kept->audience && disk.palace == kept->palace &&
               disk.watchfire == kept->watchfire && disk.whiteTrip == kept->whiteTrip &&
               disk.lastTrip == kept->lastTrip && disk.wheel == kept->wheel &&
               disk.lid == kept->lid && disk.drove == kept->drove &&
               disk.parcels == kept->parcels && disk.picnic == kept->picnic && disk.lateCart == kept->lateCart && disk.convoy == kept->convoy &&
               disk.roadLamps == kept->roadLamps && disk.turn == kept->turn && disk.postscript == kept->postscript &&
               disk.fish == kept->fish && disk.tea == kept->tea && disk.supper == kept->supper &&
               disk.cordial == kept->cordial && disk.herbs == kept->herbs &&
               disk.honey == kept->honey && disk.glass == kept->glass &&
               disk.clock == kept->clock && disk.sunrises == kept->sunrises && disk.hp == kept->hp &&
               disk.xp == kept->xp && disk.gold == kept->gold &&
               disk.tracked == kept->tracked && disk.passage == kept->passage &&
               disk.tallrain == kept->tallrain && disk.sundrift == kept->sundrift);
    }
}

// Exercise both ways through the House of Winter. Stop between individual
// adjustments on a drum as well as before and after each lasting choice.
// No menu cursor, attempt in flight or unsigned paper survives a retry.
static void houseKey(Game *t, unsigned key) {
    assert(t->page == PALACE_PAGE);
    palaceInput(t, (Cmd){.hit = key, .held = key});
}

static void houseChange(Game *t, int site, int action, bool watch) {
    assert(sites[site].area == t->p.area && t->page == PLAY);
    if (site == WORKS_STAIR) {
        assert(!furnaceVisit(t, site));
        return;
    }
    if (site == YARD_LANE) {
        assert(!abbeyVisit(t, site));
        return;
    }
    assert(!palaceVisit(t, site));
    switch (site) {
    case HANG_WEIGHT:
    case LOFT_PIPE:
    case BREAD_PIPE:
    case LINEN_PIPE:
        for (int i = 0; i < action; i++)
            houseKey(t, RIGHT);
        houseKey(t, A);
        break;
    case LOWER_CREW:
    case UPPER_CREW:
        if (action < 0) {
            houseKey(t, X);
            assert(t->palace.mode == CREW_RESULT);
            houseKey(t, A);
            assert(t->palace.mode == GEAR_TURNS);
        } else {
            for (int row = 0; row < action; row++)
                houseKey(t, DOWN);
            houseKey(t, action ? RIGHT : LEFT);
        }
        break;
    case LOWER_RAIL:
    case UPPER_RAIL: {
        houseKey(t, A);
        assert(onActionFloor(t));
        unsigned last = A;
        for (int n = 0; n < 2200 && onActionFloor(t); n++) {
            unsigned k = meetGlove(t);
            palaceInput(t, (Cmd){.held = k, .hit = k & ~last});
            last = k;
        }
        assert(t->palace.mode == GEAR_TURNS);
        break;
    }
    case SPEAKING_TABLE:
        for (int i = 0; i < 4; i++)
            houseKey(t, A);
        if (watch)
            houseKey(t, DOWN);
        houseKey(t, A);
        assert(t->palace.mode == SIGN_SETTLEMENT && !t->save);
        houseKey(t, A);
        assert(t->palace.mode == CARRY_KEYS);
        break;
    case BREAD_STOOL:
        if (action == 0) {
            assert(t->palace.mode == FIRST_SEAT);
            houseKey(t, A);
            houseKey(t, DOWN);
            houseKey(t, B);
            houseKey(t, B);
            assert(!t->save && t->page == PLAY);
            assert(!palaceVisit(t, site));
            houseKey(t, A);
            if (watch)
                houseKey(t, DOWN);
        } else
            assert(t->palace.mode == DAY_SERVICE);
        houseKey(t, A);
        break;
    }
}
// Begin at a real breakfast. Rotate both banks at a pickup, undo,
// reset and final delivery. Exercise the other path with its own
// controller fight. Recovery must keep a whole receipt or a whole tape.
static void practiceWrites(const CardIssue expected[], Save before) {
    Game t;
    init(&t);
    t.slot = 2;
    resume(&t, before);
    enter(&t, LOWER_GEAR, -4.47f, -3.10f);
    trackQuest(&t, Q_WATCHFIRE);
    before = t.p;
    int xp = before.xp, runs = 0;
    const char *orders = "UUXU!UURRRDURDDDF";
    for (int n = 0; orders[n]; ++n) {
        int next = orders[n];
        bool spar = next == 'F', home = !spar && orders[n+1] == 'F';
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
            assert(writeSave(2, &before));
            resume(&t, before);
            if (spar) {
                assert(!palaceVisit(&t, LOWER_RAIL));
                houseKey(&t, A);
                unsigned last = A;
                for (int frame = 0; frame < 2200 && onActionFloor(&t); frame++) {
                    unsigned held = meetGlove(&t);
                    palaceInput(&t, (Cmd){.hit = held & ~last, .held = held});
                    last = held;
                }
            } else {
                assert(!palaceVisit(&t, LOWER_CREW));
                houseKey(&t, A);
                if (next == 'X')
                    houseKey(&t, X);
                else {
                    houseKey(&t, next == '!' ? L : next == 'U' ? UP : next == 'R' ? RIGHT : DOWN);
                    houseKey(&t, A);
                }
            }
            after = t.p;
            assert(t.save && valid(&after) && after.palace == before.palace);
            if (spar || home) {
                assert(t.palace.mode == WATCH_RESULT && !after.whiteTrip);
                assert(after.watchfire & (spar ? FORGE_CLEAR : ROAD_CLEAR));
                assert(after.xp == before.xp + 55);
            } else {
                assert(t.palace.mode == WHITE_RUN && !after.watchfire && after.xp == xp);
                assert(after.whiteTrip != before.whiteTrip);
            }
            retryCrossing(&t, expected, i, before, after);
            runs++;
            Save back;
            assert(load(2, &back) == SLOT_READY && valid(&back));
            resume(&t, back);
            assert(t.page == PLAY && !t.save && !t.palace.lesson.bell);
            if (after.whiteTrip) {
                assert(!palaceVisit(&t, LOWER_CREW));
                houseKey(&t, A);
                assert(t.palace.mode == WHITE_RUN && t.palace.lesson.sled.moves);
                houseKey(&t, B);
                assert(!t.save && t.p.whiteTrip == after.whiteTrip);
            }
        }
        before = after;
    }
    assert(before.xp == xp + 110 && (before.watchfire & LOWER_STAMP) == LOWER_STAMP);
    printf("PASS sled, undo, restart, rescue and guard through %d interruptions and retries\n", runs);
}
// Each attempt begins with the last good pair. Directory sync can report
// an error after replacement. The spare, journey and receipt must remain
// indivisible in either generation.
// Two banks around each lasting change. A failed directory sync can
// expose either side, never the sheep without the choices or payment.
static void gateWrites(const CardIssue expected[]) {
    Game t;
    init(&t);
    t.slot = 2;
    int runs = 0;
    for (int stage = 0; stage < 5; ++stage) {
        int site = stage == 0 ? DROVE_SIGN : stage < 3 ? WIND_REED : HERD_GATE;
        Save before = {.area = sites[site].area, .x = sites[site].x, .z = sites[site].z,
                       .hp = 93, .tracked = Q_BELL, .xp = 9998, .gold = 27};
        if (stage)
            before.drove = DROVE_HEARD;
        if (stage >= 2)
            before.drove |= DROVE_REED;
        if (stage >= 3)
            before.drove |= stage == 3 ? DROVE_PIN : DROVE_SILENT;
        assert(valid(&before));
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(writeSave(2, &before));
            resume(&t, before);
            if (stage < 2) {
                assert(droveVisit(&t, site));
            } else if (stage == 2) {
                assert(!droveVisit(&t, site));
                gateInput(&t, DOWN);
                for (int j = 0; j < 3; ++j)
                    gateInput(&t, A);
                gateInput(&t, UP);
                gateInput(&t, A);
                gateInput(&t, RIGHT);
                gateInput(&t, A);
                assert(!t.save && !completed(&t.p, Q_TEETH));
                gateInput(&t, A);
                assert(t.p.drove & DROVE_PIN);
            } else {
                assert(!droveVisit(&t, site));
                gateInput(&t, stage == 3 ? DOWN : UP);
                gateInput(&t, A);
                assert(!t.save && t.p.drove == before.drove);
                gateInput(&t, A);
                assert(!!(t.p.drove & DROVE_LOWER) == (stage == 3));
            }
            Save after = t.p;
            assert(t.save && valid(&after) && after.drove != before.drove);
            assert(after.xp == (stage < 3 ? 9998 : 10068) && after.gold == before.gold);
            retryCrossing(&t, expected, i, before, after);
            Save disk;
            assert(load(2, &disk) == SLOT_READY && disk.drove == after.drove);
            resume(&t, disk);
            assert(completed(&disk, Q_TEETH) == (stage >= 3));
            if (stage >= 3) {
                assert(!droveVisit(&t, HERD_GATE) && t.reedWatch.sheep < 0);
                assert(!t.save && t.p.drove == after.drove && t.p.xp == 10068);
            }
            ++runs;
        }
    }
    printf("PASS sign, whistle repair and both gates across %d interrupted writes\n", runs);
}

// One shopper visits each counter, signs and brings the parcel back.
// Reopen the real banks after each cut, then retry. A receipt cannot
// get ahead of the goods or the coins, even if the rename succeeded.
static void parcelWrites(const CardIssue expected[]) {
    Game t;
    init(&t);
    t.slot = 2;
    Save before = shopper();
    before.flags |= HEARD; // Orrin has already asked. Preserve this active lead.
    before.tracked = Q_BELL;
    before.glass = before.honey = before.herbs = before.supper = 4;
    before.tea = before.fish = before.cordial = 4;
    int runs = 0;
    const int stops[] = {INN_CASE, ORCHARD_CASE, PRESS_CASE, ORCHARD_CASE, INN_CASE};
    for (int part = 0; part < COUNT(stops) + BUSINESSES * 2; ++part) {
        bool trade = part >= COUNT(stops);
        int site = trade ? PRESS_CASE : stops[part];
        int row = trade ? (part - COUNT(stops)) / 2 : 0;
        bool buying = trade && ((part - COUNT(stops)) % 2);
        before.area = sites[site].area;
        before.x = sites[site].x;
        before.z = sites[site].z;
        assert(valid(&before));
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(writeSave(2, &before));
            resume(&t, before);
            openParcel(&t, site);
            if (part == 2) {
                assert(t.parcel.mode == PLATE_FIT);
                const unsigned keys[] = {LEFT, DOWN, RIGHT, DOWN, LEFT};
                for (int k = 0; k < COUNT(keys); ++k)
                    parcelInput(&t, (Cmd){.hit = keys[k]});
            } else if (trade) {
                for (int k = 0; k < row; ++k)
                    parcelInput(&t, (Cmd){.hit = DOWN});
                parcelInput(&t, (Cmd){.hit = A});
                assert(t.parcel.mode == (buying ? RETURN_CONFIRM : ORDER_CONFIRM));
            }
            assert(!t.save && t.p.parcels == before.parcels);
            parcelInput(&t, (Cmd){.hit = A});
            after = t.p;
            assert(t.save && t.parcel.mode == READ_RECEIPT && valid(&after));
            assert(before.parcels != after.parcels);
            if (trade) {
                const WorkOrder *o = orderFor(&before, row);
                assert(after.parcels == (before.parcels | ((buying ? RETURN_BOUGHT : TRADE_SENT) << row)));
                assert(after.gold == before.gold + (buying ? -returnPrice(&before, row) : o->pay));
                assert(stock(&after, o->need) == stock(&before, o->need) - (buying ? 0 : o->units));
                assert(stock(&after, o->back) == stock(&before, o->back) + buying);
                assert(after.xp == before.xp);
            } else {
                assert(after.xp == before.xp + (part < 2 ? 0 : part == 2 ? 30 : part == 3 ? 25 : 65));
                assert(after.gold == before.gold);
            }
            retryCrossing(&t, expected, i, before, after);
            ++runs;
        }
        before = after;
    }
    Save disk;
    assert(load(2, &disk) == SLOT_READY && disk.parcels == ADDRESS_MASK && disk.xp == 120);
    assert(completed(&disk, Q_ADDRESS) && disk.tracked == Q_BELL);
    resume(&t, disk);
    openParcel(&t, PRESS_CASE);
    for (int row = 0; row < BUSINESSES; ++row) {
        parcelInput(&t, (Cmd){.hit = A});
        assert(t.parcel.mode == ORDER_BOOK && !t.save && t.p.gold == disk.gold);
        parcelInput(&t, (Cmd){.hit = DOWN});
    }
    printf("PASS both labels, press, fittings and sixteen payments across %d interrupted writes\n", runs);
}

// One survey per route. Interrupt the real action at each boundary,
// including a trade where the map word does not change and the first
// ride at dawn. Decode both before retry and after it.
static void surveyWrites(const CardIssue expected[]) {
    Game t;
    init(&t);
    t.slot = 2;
    int n = 0;
    for (int coach = 0; coach <= 1; ++coach) {
        Save before = {.hp = 98, .gold = 38, .xp = 173, .flags = HEARD, .tracked = Q_BELL, .fish = 1,
                       .lateCart = AVIS_SIGN | AVIS_HERE | AVIS_HOME | AVIS_NOTE | 42 * AVIS_CART,
                       .roadLamps = NIGHT_RUN | LAMP_AGREED | TIN_CUP * AT_KETTLE | TIN_MITT * AT_BELLWATER};
        if (coach) {
            before.flags |= ARMED;
            before.weapon = SWORD;
        }
        int steps[] = {TURN_WAYSIDE, TURN_TABLE, coach ? TURN_CHALLENGE : TURN_GLASS,
                       coach ? -1 : TURN_GLASS, TURN_GOOSE, TURN_BELL, TURN_TABLE, TURN_BARROW, TURN_WAYSIDE};
        for (int j = 0; j < 8 + coach; ++j) {
            int site = steps[j];
            if (site >= 0) {
                before.area = sites[site].area;
                before.x = sites[site].x;
                before.z = sites[site].z;
                if (site == TURN_WAYSIDE)
                    before.x -= 1.6f;
                else if (j == 4 || j == 5)
                    before.z = TURN_ROAD_Z;
                else
                    before.z += site == TURN_GLASS || site == TURN_CHALLENGE ? -1.2f : 1.4f;
            }
            assert(valid(&before));
            Save after = before;
            for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
                assert(writeSave(2, &before));
                resume(&t, before);
                if (site < 0) {
                    assert(hostile(&t, SWIFT_FOE) && hostile(&t, SURE_FOE));
                    t.enemy[SWIFT_FOE].hp = t.enemy[SURE_FOE].hp = 0;
                    postHareWon(&t);
                    assert(t.p.turn & STOPPED_HARES);
                } else {
                    assert(nearest(&t) == site);
                    const char *say = turnVisit(&t, site);
                    if (j == 4 || j == 5)
                        assert(say && turnSigned(t.p.turn) == (j == 5));
                    else {
                        assert(!say && t.page == HAUL_PAGE);
                        if (j == 3) {
                            harePostInput(&t, LEFT);
                            harePostInput(&t, UP);
                            harePostInput(&t, RIGHT);
                        }
                        if ((j == 1 && coach) || (j == 6 && !coach) || j == 8)
                            harePostInput(&t, DOWN);
                        harePostInput(&t, A);
                        if (j == 6) {
                            assert(!t.save && t.haul.mode == TURN_SEAL);
                            harePostInput(&t, A);
                        }
                    }
                }
                after = t.p;
                assert(t.save && valid(&after) && after.tracked == Q_BELL);
                assert(after.xp == 173 + (coach && j >= 3 ? 30 : 0) + (j >= 6 ? 80 : 0));
                assert(after.gold == 38 - (j >= 7 ? coach ? 8 : 4 : 0));
                assert(after.fish == (coach || j < 7) && after.supper == (!coach && j >= 7));
                assert(after.glass == (coach && j >= 7) && completed(&after, Q_TURN) == (j >= 6));
                retryCrossing(&t, expected, i, before, after);
                Save disk;
                assert(load(2, &disk) == SLOT_READY && disk.x == after.x && disk.z == after.z);
                assert(disk.area == (j == 8 ? BELLWATER : HARES_TURN) && disk.turn == after.turn);
                ++n;
            }
            before = after;
        }
    }
    printf("PASS both surveys, final strikes, signatures, trades and coach across %d interrupted writes\n", n);
}

// Take both routes. The menu that crosses the night can save before
// the reader reaches the end of breakfast. That save owes no XP yet.
static void breakfastWrites(const CardIssue expected[]) {
    Game t;
    init(&t);
    t.slot = 2;
    int n = 0;
    for (int east = 0; east <= 1; ++east) {
        Save before = {.hp = 46, .gold = 38, .xp = 173, .flags = HEARD, .tracked = east ? Q_BELL : Q_POSTSCRIPT,
                       .clock = DAY_TICKS - 444, .sunrises = 5, .leads = onePage(Q_POSTSCRIPT),
                       .lateCart = AVIS_SIGN | AVIS_HERE | AVIS_HOME | AVIS_NOTE | 42 * AVIS_CART,
                       .roadLamps = NIGHT_RUN | LAMP_AGREED | TIN_CUP * AT_KETTLE | TIN_MITT * AT_BELLWATER,
                       .turn = TURN_HERE | WITH_OLWEN | SAW_GLASS | SET_GLASS | READ_ENDS | PAIR_PRINT |
                               (east ? TURN_EAST | MAIL_COACH : DRY_WALK)};
        int first = east ? ROADHOUSE_BOX : KETTLE_BOX;
        int second = east ? KETTLE_BOX : ROADHOUSE_BOX;
        int stops[] = {GOOSE_TABLE, first, second, GOOSE_TABLE, GOOSE_TABLE, first};
        const unsigned record[] = {1, east ? 9 : 5, 13, 13, 29, 61};
        for (int j = 0; j < COUNT(stops); ++j) {
            int site = stops[j];
            before.area = sites[site].area;
            before.x = sites[site].x;
            before.z = sites[site].z + (site == GOOSE_TABLE ? 1.2f : 0);
            assert(valid(&before));
            Save after = before;
            for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
                assert(writeSave(2, &before));
                resume(&t, before);
                assert(!letterVisit(&t, site) && t.page == HAUL_PAGE);
                if ((j == 0 || j == 5) ? east : site == ROADHOUSE_BOX)
                    letterInput(&t, DOWN);
                letterInput(&t, A);
                if (j == 4)
                    for (int row = 1; row < MENU_PAGES; ++row)
                        letterInput(&t, A);
                after = t.p;
                assert(t.save && valid(&after) && after.tracked == before.tracked && after.gold == 38);
                assert(after.postscript == (record[j] | (east ? EAST_FIRST : 0)));
                assert(after.sunrises == (j >= 3 ? 6 : 5) && after.clock == (j >= 3 ? 0 : DAY_TICKS - 444));
                assert(completed(&after, Q_POSTSCRIPT) == (j >= 4));
                assert(after.xp == (j >= 4 ? 263 : 173) && after.hp == (j < 5 ? 46 : east ? 61 : 91));
                retryCrossing(&t, expected, i, before, after);
                ++n;
            }
            before = after;
        }
    }
    printf("PASS both addresses, wait, last page and hot plate across %d interrupted writes\n", n);
}

// Break every write at the two inns. The retry must keep one coherent
// picture, driver, position, clock and award. Never charge for a retry.
static void lampWrites(const CardIssue expected[]) {
    Game t;
    init(&t);
    t.slot = 2;
    int n = 0;
    for (int first = 0; first < 2; first++) {
        Save before = {.hp = 98, .gold = 38, .xp = 173, .flags = HEARD, .tracked = Q_BELL,
                       .lateCart = AVIS_SIGN | AVIS_HERE | AVIS_HOME | AVIS_NOTE | 42 * AVIS_CART};
        for (int stage = 0; stage < 7; stage++) {
            int east = stage == 3 || stage == 4 ? !first : first;
            int id = east ? BELLWATER_LIGHT : KETTLE_LIGHT;
            if (!stage || stage == 3) {
                before.area = sites[id].area;
                before.x = sites[id].x;
                before.z = sites[id].z + (east ? 1.5f : -1.5f);
            }
            assert(before.area == sites[id].area && valid(&before));
            Save after = before;
            for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
                assert(writeSave(2, &before));
                resume(&t, before);
                assert(nearest(&t) == id && !lightVisit(&t, id));
                if (!stage) // refuse
                    lightInput(&t, DOWN);
                if (stage == 4 || stage == 6) { // call and ride
                    lightInput(&t, A);
                    if (stage == 4)
                        lightInput(&t, LEFT); // moon to cup
                } else if (stage == 5) {
                    lightInput(&t, Y); // free change
                    lightInput(&t, LEFT);
                }
                lightInput(&t, A);
                assert(t.save && valid(&t.p) && t.p.roadLamps != before.roadLamps);
                assert(t.p.gold == 38 && t.p.xp == 173 + (stage >= 4 ? 60 : 0));
                after = t.p;
                retryCrossing(&t, expected, i, before, after);
                Save disk;
                assert(load(2, &disk) == SLOT_READY && disk.roadLamps == after.roadLamps);
                assert(disk.x == after.x && disk.z == after.z && disk.lateCart == before.lateCart &&
                       disk.tracked == Q_BELL && completed(&disk, Q_RUFUS) == (stage >= 4));
                resume(&t, disk);
                assert(t.page == PLAY && nearest(&t) == (disk.area == FIELD ? KETTLE_LIGHT : BELLWATER_LIGHT));
                ++n;
            }
            before = after;
        }
    }
    printf("PASS night cart, refusal, two signs, both fares and a change across %d interrupted writes\n", n);
}

// The first cart can be sheltered, the second guarded, and the third
// either. Each is its own durable decision, including the final meeting.
static void slateWrites(const CardIssue expected[]) {
    Game t;
    init(&t);
    t.slot = 2;
    int interrupted = 0;
    for (unsigned choices = 0; choices < 8; ++choices) {
        Save before = {.hp = 93, .gold = 102, .xp = 1260, .tracked = Q_BELL, .flags = HEARD,
                       .area = TOLL_CUT, .z = SLATE_REFUGE,
                       .lateCart = AVIS_SIGN | AVIS_HERE | AVIS_RUBBINGS};
        for (int j = 0; j <= NIGHT_CARTS; j++) {
            int method = choices & (1u << j) ? VIA_GUARD : VIA_SHELTER;
            if (j == NIGHT_CARTS) {
                before.area = FIELD;
                before.x = AVIS_CAMP_X;
                before.z = AVIS_CAMP_Z;
            }
            assert(valid(&before) && before.xp == 1260 + 35 * j);
            Save after = {0};
            for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
                assert(writeSave(2, &before));
                resume(&t, before);
                if (j == NIGHT_CARTS) {
                    assert(slateVisit(&t, THREE_BOWLS));
                    assert((t.p.lateCart & (AVIS_HOME | AVIS_NOTE)) == (AVIS_HOME | AVIS_NOTE));
                } else {
                    passSlateCart(&t, method);
                    assert(cartsHome(t.p.lateCart) == j + 1 && passengerRoute(t.p.lateCart, j) == method);
                    passSlateCart(&t, method); // still overhead
                }
                after = t.p;
                assert(t.save && valid(&after) && after.tracked == Q_BELL && after.gold == before.gold);
                assert(after.xp == before.xp + (j == NIGHT_CARTS ? 65 : 35));
                retryCrossing(&t, expected, i, before, after);
                Save disk;
                assert(load(2, &disk) == SLOT_READY && disk.lateCart == after.lateCart && disk.xp == after.xp);
                resume(&t, disk);
                assert(!t.patrol.wheels && !t.patrol.engaged && !t.patrol.regroup);
                if (j == NIGHT_CARTS) {
                    assert(completed(&t.p, Q_LAST_CART) && slateVisit(&t, THREE_BOWLS));
                    assert(!t.save && t.p.lateCart == after.lateCart && t.p.xp == 1430);
                }
                ++interrupted;
            }
            before = after;
        }
    }
    printf("PASS three carts and supper, eight ways, %d interrupted writes\n", interrupted);
}

// Land four single passengers. An interrupted award can leave either
// complete state on disk, never a crossing paid twice or a split receipt.
static void picnicWrites(const CardIssue expected[]) {
    Game t;
    init(&t);
    t.slot = 2;
    Save before = {.flags = HEARD, .tracked = Q_BELL, .hp = 100, .gold = 19, .xp = 9985,
                   .x = sites[BUTTON_TUB].x, .z = sites[BUTTON_TUB].z};
    int attempts = 0;
    for (int j = 0; j < MICE; ++j) {
        Save after = {0};
        assert(valid(&before) && before.xp == 9985);
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(writeSave(2, &before));
            resume(&t, before);
            openButton(&t);
            buttonInput(&t, (Cmd){.hit = A});
            assert(t.tub.pilot == j && !t.tub.wet);
            for (int k = 0; k < passengers[j].weight; ++k)
                buttonInput(&t, (Cmd){.hit = RIGHT});
            buttonInput(&t, (Cmd){.hit = A});
            for (int n = 1; n < ALL_ASHORE; ++n) {
                assert(!t.save && t.p.picnic == before.picnic);
                buttonInput(&t, (Cmd){0});
            }
            after = t.p;
            assert(t.save && valid(&after) && after.picnic == before.picnic + FIRST_SAIL + (1u << j));
            assert(after.xp == (j == MICE - 1 ? 10065 : 9985) && after.tracked == Q_BELL);
            retryCrossing(&t, expected, i, before, after);
            Save disk;
            assert(load(2, &disk) == SLOT_READY && disk.picnic == after.picnic);
            resume(&t, disk);
            openButton(&t);
            assert(t.tub.mode == (j + 1 == MICE ? TEA_FOR_FIVE : PLIMSOLLS_MAP));
            assert(!t.save && t.p.xp == after.xp);
            ++attempts;
        }
        before = after;
    }
    printf("PASS four saved landings and one picnic across %d interrupted writes\n", attempts);
}

static void soupWrites(const CardIssue expected[], Save before) {
    Game t;
    init(&t);
    t.slot = 2;
    // A real 1.64 delivery has no supper record. Set the last place
    // after closing so the final knock has to cross a sunrise too.
    assert(!before.lid && lidOpen(&before));
    before.clock = 18 * 60 * MINUTE_TICKS;
    int runs = 0, xp = before.xp;
    for (int part = 0; part < 4; ++part) {
        Save after = {0};
        int site = part == 0 ? BUCKET_STALL : part == 1 ? PIP :
                   part == 2 ? DUCK_PRESS : ONION_BENCH;
        before.x = sites[site].x;
        before.z = sites[site].z;
        assert(valid(&before));
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(writeSave(2, &before));
            resume(&t, before);
            if (!part) {
                assert(!wheelVisit(&t, site) && t.haul.mode == AFTER_HAUL);
                haulInput(&t, (Cmd){.hit = Y});
            } else if (part == 1) {
                sayHello(&t, PIP);
                assert(lidAsk(&t, PIP));
            } else {
                assert(!lidVisit(&t, site));
                lidInput(&t, part == 2 ? UP : A);
                lidInput(&t, part == 2 ? RIGHT : DOWN);
                assert(!t.save && t.p.lid == before.lid && t.p.clock == before.clock);
                lidInput(&t, A);
            }
            after = t.p;
            assert(t.save && valid(&after) && after.lid != before.lid);
            assert(after.xp == xp + (part == 3 ? 55 : 0) && after.sunrises == before.sunrises + (part == 3));
            retryCrossing(&t, expected, i, before, after);
            ++runs;
        }
        before = after;
    }
    Save saved;
    assert(load(2, &saved) == SLOT_READY && completed(&saved, Q_LID) && supperTime(&saved));
    resume(&t, saved);
    assert(!lidVisit(&t, ONION_BENCH) && t.haul.mode == MORE_SOUP);
    for (int j = 0; j < 3; ++j)
        lidInput(&t, A);
    assert(t.page == PLAY && !t.save && t.p.xp == xp + 55 && t.p.sunrises == saved.sunrises);
    printf("PASS lid, pattern, press, meal and overnight reward across %d interrupted writes\n", runs);
}

static void bucketWrites(const CardIssue expected[]) {
    Game t;
    init(&t);
    t.slot = 2;
    Save before = {.area = WINDMERE, .hp = 80, .x = 35, .z = 14, .gold = RIM_PRICE,
                   .wheel = MET_JEMIMA, .xp = 9998, .tracked = Q_WHEEL};
    int runs = 0;
    for (int part = 0; part < 4; ++part) {
        Save after = {0};
        if (part == 2) {
            before.area = FIELD;
            before.x = 1.8f;
            before.z = -6.7f;
            passTime(&before, 857);
        }
        assert(valid(&before));
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(writeSave(2, &before));
            resume(&t, before);
            assert(!wheelVisit(&t, part < 2 ? JEMIMA_CART : BUCKET_STALL));
            if (!part) {
                haulInput(&t, (Cmd){.hit = DOWN});
                haulInput(&t, (Cmd){.hit = DOWN});
                haulInput(&t, (Cmd){.hit = A});
                assert(t.haul.mode == BUY_RIM && t.p.gold == RIM_PRICE);
            }
            haulInput(&t, (Cmd){.hit = A});
            after = t.p;
            assert(t.save && valid(&after) && !after.gold && rimFrom(after.wheel) == SPARE_RIM);
            assert(after.xp == (part == 3 ? 10068 : 9998));
            assert((cartAge(after.wheel) == CART_TICKS) == (part >= 2));
            assert(completed(&after, Q_WHEEL) == (part == 3));
            retryCrossing(&t, expected, i, before, after);
            ++runs;
        }
        before = after;
    }
    Save back;
    assert(load(2, &back) == SLOT_READY && valid(&back));
    resume(&t, back);
    assert(!wheelVisit(&t, BUCKET_STALL));
    assert(t.haul.mode == AFTER_HAUL && !t.p.gold && t.p.xp == 10068);
    haulInput(&t, (Cmd){.hit = A});
    assert(t.p.wheel == before.wheel && t.p.xp == 10068);
    printf("PASS a spare, a fitting, arrival and payment across %d interrupted writes\n", runs);
    soupWrites(expected, back);
}


static void palaceWrites(const CardIssue expected[], Save before, bool watch) {
    int first = firstEmber(&before) == LOFT_COAL ? 0 : firstEmber(&before) == BREAD_COAL ? 1 : 2;
    int pipe = LOFT_PIPE + first;
    struct {
        int site, action;
    } path[] = {{WEST_FLUE, 0}, {pipe, 0}, {PLUMB_CHAIN, 0}, {HANG_WEIGHT, first},
                {BACK_CHAIN, 0}, {pipe, 1}, {COURT_RISE, 0},
                {LOWER_CREW, 1}, {LOWER_CREW, 1}, {LOWER_CREW, 2},
                {watch ? LOWER_RAIL : LOWER_CREW, -1}, {LOWER_RISE, 0},
                {UPPER_CREW, 0}, {UPPER_CREW, 1}, {UPPER_CREW, 1}, {UPPER_CREW, 2},
                {watch ? UPPER_RAIL : UPPER_CREW, -1}, {UPPER_RISE, 0},
                {SPEAKING_TABLE, 0}, {PALACE_DOWN, 0}, {PALACE_LIFT, 0},
                {PALACE_DOWN, 0}, {FLUE_OUT, 0}, {WORKS_STAIR, 0}, {YARD_LANE, 0},
                {BREAD_STOOL, 0}, {BREAD_STOOL, 1}};
    Game t;
    init(&t);
    t.slot = 2;
    int xp = before.xp, runs = 0;
    for (int n = 0; n < COUNT(path); n++) {
        int site = path[n].site;
        bool meal = site == BREAD_STOOL && !path[n].action;
        if (meal) {
            before.clock = 19 * 60 * MINUTE_TICKS;
            before.hp = 43;
        }
        Save after = {0};
        assert(valid(&before));
        for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
            assert(writeSave(2, &before));
            resume(&t, before);
            houseChange(&t, site, path[n].action, watch);
            after = t.p;
            assert(t.save && valid(&after) && after.xp == before.xp + (meal ? 180 : 0));
            assert(after.palace != before.palace || after.area != before.area);
            assert(after.gold == before.gold && after.audience == before.audience &&
                   after.debt == before.debt && after.furnace == before.furnace);
            retryCrossing(&t, expected, i, before, after);
            runs++;
            Save back;
            assert(load(2, &back) == SLOT_READY && valid(&back));
            resume(&t, back);
            if (site == SPEAKING_TABLE || meal) {
                assert(!palaceVisit(&t, site) && !t.save);
                assert((back.palace & FAMILY_FIRE) == (watch ? WATCHED_FIRE : STREET_FIRES));
                assert(t.palace.mode == (meal ? DAY_SERVICE : CARRY_KEYS));
                houseKey(&t, B);
                assert(!t.save && t.p.palace == after.palace && t.p.xp == after.xp);
                if (meal)
                    assert(back.hp == 100 && breakfastHour(&back) && completed(&back, Q_WINTER));
            }
        }
        before = after;
    }
    assert(before.xp == xp + 180 && before.area == (watch ? WINTER_TABLE : KILN_YARD));
    for (int high = 0; high <= 1; high++)
        assert(palaceMethod(before.palace, high) == (watch ? BY_GLOVE : BY_CREWS));
    printf("PASS winter %s, signature, breakfast and ride through %d interruptions and retries\n",
           watch ? "valves" : "crews", runs);
    if (!watch) {
        practiceWrites(expected, before);
        bucketWrites(expected);
        gateWrites(expected);
        parcelWrites(expected);
        picnicWrites(expected);
        slateWrites(expected);
        lampWrites(expected);
        surveyWrites(expected);
        breakfastWrites(expected);
    }
}

// Lose a write at each change of hands. Resume in the high walk,
// while a brick is banked and after each of the three payments.
static void wireKey(Game *t, unsigned key) {
    assert(t->page == AUDIENCE_PAGE);
    audienceInput(t, (Cmd){.hit = key, .held = key});
}
static void wireAction(Game *t, int site, bool decline, int step) {
    unsigned was = t->p.audience;
    if (site == MALKA) {
        furnaceVisit(t, site);
        assert(t->audience.mode == KEY_OFFER);
        if (decline)
            wireKey(t, DOWN);
        wireKey(t, A);
        wireKey(t, A);
        return;
    }
    audienceVisit(t, site);
    switch (site) {
    case RED_WRIT:
        if (was & READ_WRIT) {
            wireKey(t, A);
            wireKey(t, A);
        }
        break;
    case VESKA:
        if (was & MET_VESKA) {
            wireKey(t, A);
            if (was & LIT_LOFT)
                wireKey(t, A);
        }
        break;
    case WATCH_TEST:
        if (step < 0) {
            wireKey(t, L);
            break;
        }
        assert(relayMove(was) == step && relayHint(&t->p) > 0);
        for (int row = 0; row < 4; row++) {
            if (row)
                wireKey(t, RIGHT);
            if (relayHint(&t->p) & (1 << row))
                wireKey(t, A);
        }
        wireKey(t, X);
        break;
    }
}
static void relayWrites(const CardIssue expected[], Save before, bool decline) {
    struct {
        int site, step, xp;
    } order[] = {{RELAY_STEPS, 0, 0},
                 {RED_WRIT, 0, 0},
                 {decline ? RED_WRIT : WALK_LIFT, 0, decline ? 20 : 0},
                 {decline ? -1 : VESKA, 0, 0},
                 {decline ? -1 : VESKA, 0, 0},
                 {decline ? -1 : VESKA, 0, 20},
                 {decline ? -1 : WALK_RETURN, 0, 0},
                 {STORED_BRICK, 0, 0},
                 {WATCH_TEST, 0, 0},
                 {WATCH_TEST, 1, 0},
                 {WATCH_TEST, -1, 0},
                 {WATCH_TEST, 1, 0},
                 {WATCH_TEST, 2, 0},
                 {WATCH_TEST, 3, 60},
                 {RELAY_BACK, 0, 0},
                 {MALKA, 0, 55}};
    Game t;
    init(&t);
    t.slot = 2;
    int xp = before.xp, runs = 0;
    for (int n = 0; n < COUNT(order); n++) {
        int site = order[n].site;
        if (site < 0)
            continue;
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            assert(sites[site].area == t.p.area && t.page == PLAY);
            wireAction(&t, site, decline, order[n].step);
            after = t.p;
            assert(t.save && valid(&after) && after.xp == before.xp + order[n].xp);
            assert(after.furnace == before.furnace && after.gold == before.gold);
            assert(after.audience != before.audience || after.area != before.area);
            retryCrossing(&t, expected, i, before, after);
            runs++;
            Save restored;
            assert(load(2, &restored) == SLOT_READY && restored.audience == after.audience);
            resume(&t, restored);
            if (!order[n].xp)
                continue;
            if (site == MALKA) {
                assert(completed(&restored, Q_AUDIENCE) && restored.xp == xp + 135);
                assert(!!(restored.audience & ON_THE_STREET) == !decline);
                furnaceVisit(&t, site);
                assert(t.audience.mode == KEY_KEPT);
            } else {
                audienceVisit(&t, site);
                assert(t.audience.mode == (site == WATCH_TEST ? RELAY_HELD
                                           : decline          ? ORDER_CLOSED
                                                              : VESKA_REPLIES));
            }
            wireKey(&t, A);
            assert(!t.save && t.p.audience == after.audience && t.p.xp == after.xp);
        }
        before = after;
    }
    printf("PASS %s, bell, undo and key through %d interruptions and retries\n",
           decline ? "closed letter" : "meeting", runs);
    palaceWrites(expected, before, decline);
}

// Begin with the traveler's own receipt from either bench. Interrupt each
// durable change, even when only one position of the float changes. A
// single proven generation can then try each shift independently.
static void workKey(Game *g, unsigned key) {
    assert(g->page == FURNACE_PAGE);
    furnaceInput(g, (Cmd){.hit = key, .held = key});
}
static void workAction(Game *g, int site, int key) {
    unsigned k = g->p.furnace;
    furnaceVisit(g, site);
    switch (site) {
    case THREE_HOUSES:
        workKey(g, A);
        if (!(k & THREE_COLD)) {
            workKey(g, RIGHT);
            workKey(g, A);
        }
        workKey(g, X);
        break;
    case LOAD_TABLE:
        workKey(g, A);
        workKey(g, LEFT);
        workKey(g, A);
        workKey(g, X);
        break;
    case HAMMER_RAIL:
        workKey(g, A);
        for (int n = 0; n < 1800 && g->furnace.mode == RAM_RUN; n++)
            workKey(g, catchBeat(g));
        assert(g->furnace.mode == RAM_CLEAR && (g->p.furnace & TRUE_TEMPER));
        break;
    case FIRE_JIG:
        for (int n = 0; n < 240 && forgePosition(g->furnace.tick) != forgeBand(&g->p); n++)
            workKey(g, 0);
        workKey(g, A);
        break;
    case FLOAT_CRANE:
        workKey(g, key);
        break;
    case EAST_PETAL:
    case WEST_PETAL:
        workKey(g, key);
        workKey(g, A);
        break;
    case TENDER_WHEEL:
        assert(key >= NEW_JAWS && key <= OPEN_SEAM);
        for (int n = 1; n < key; ++n)
            workKey(g, RIGHT);
        workKey(g, A);
        assert(g->furnace.mode == WHEEL_CONFIRM && !g->save && g->p.furnace == k);
        workKey(g, A);
        break;
    }
}
static void worksWrites(const CardIssue expected[], Save before, bool byHand) {
    const struct {
        int site, key, xp;
    } route[] = {
        {IRON_STAIR, 0, 0},
        {MALKA, 0, 0},
        {THREE_HOUSES, 0, 0},
        {THREE_HOUSES, 0, 25},
        {byHand ? HAMMER_RAIL : LOAD_TABLE, 0, 35},
        {FIRE_JIG, 0, 0},
        {FIRE_JIG, 0, 0},
        {STORE_LADDER, 0, 0},
        {RUSK_PORTER, 0, 0},
        {FLOAT_CRANE, LEFT, 0},
        {FLOAT_CRANE, DOWN, 0},
        {FLOAT_CRANE, X, 0},
        {FLOAT_CRANE, LEFT, 0},
        {FLOAT_CRANE, DOWN, 0},
        {FLOAT_CRANE, LEFT, 0},
        {FLOAT_CRANE, UP, 0},
        {FLOAT_CRANE, LEFT, 0},
        {FLOAT_CRANE, DOWN, 0},
        {LADDER_TOP, 0, 0},
        {BED_ARCH, 0, 0},
        {DEEP_SEAM, 0, 0},
        {WEST_PETAL, LEFT, 0},
        {EAST_PETAL, RIGHT, 0},
        {COOL_ROOT, 0, 0},
        {BED_STAIR, 0, 0},
        {TENDER_WHEEL, NEW_JAWS, 75},
        {TENDER_WHEEL, OLD_FLOAT, 75},
        {TENDER_WHEEL, OPEN_SEAM, 75},
    };
    Game t;
    init(&t);
    t.slot = 2;
    resume(&t, before);
    abbeyVisit(&t, KILN_GATE);
    before = t.p;
    assert(before.area == KILN_YARD && furnaceOpen(&before) && !before.furnace);
    int xp = before.xp, runs = 0;
    for (int n = 0; n < COUNT(route); ++n) {
        int site = route[n].site, key = route[n].key;
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            assert(t.page == PLAY && sites[site].area == t.p.area);
            workAction(&t, site, key);
            after = t.p;
            assert(t.save && valid(&after) && after.xp == before.xp + route[n].xp);
            assert(after.gold == before.gold && after.debt == before.debt);
            assert(after.furnace != before.furnace || after.area != before.area);
            retryCrossing(&t, expected, i, before, after);
            ++runs;
            Save restored;
            assert(load(2, &restored) == SLOT_READY && restored.furnace == after.furnace);
            resume(&t, restored);
            assert(t.page == PLAY && t.p.xp == after.xp);
            if (site == TENDER_WHEEL) {
                assert(completed(&restored, Q_FURNACE) && restored.xp == xp + 135);
                assert(chosenRepair(&restored) == key);
                furnaceVisit(&t, site);
                assert(t.furnace.mode == WHEEL_DONE);
                workKey(&t, A);
                assert(!t.save && t.p.furnace == after.furnace && t.p.xp == restored.xp);
            } else if (route[n].xp == 25) {
                workAction(&t, site, 0);
                assert(!t.save && t.p.xp == restored.xp);
            } else if (route[n].xp == 35) {
                assert(furnaceVisit(&t, byHand ? LOAD_TABLE : HAMMER_RAIL) && !t.save);
            }
        }
        if (site != TENDER_WHEEL)
            before = after;
        else if (key == (byHand ? OPEN_SEAM : OLD_FLOAT))
            relayWrites(expected, after, !byHand);
    }
    printf("PASS works by %s, crane reset, both jaws, petals and all shifts through %d "
           "interruptions and retries\n",
           byHand ? "hammer" : "table", runs);
}

// Stop the case between the two observations of the window, each
// deduction, the two independent awards and the journey with the pie.
// Resume from the bank after each failure, never from a menu preview.
static void compareInYard(Game *t, int a, int b) {
    debtFile(t, false);
    t->file.row = a;
    fileInput(t, (Cmd){.hit = A});
    assert(t->file.mode == FILE_PAIR && !t->save);
    t->file.row = b;
    fileInput(t, (Cmd){.hit = A});
    assert(t->file.mode == FILE_PROOF);
}

static void hearingWrites(const CardIssue expected[], Save before, bool names) {
    enum { WAX_PAIR = -3, PANE_PAIR, ANSWER };
    const int route[] = {KILN_GATE, ACCOUNT_BOOK, SEALED_KILN, WAX_PAIR, ABBEY_STAIR,
                         BATH_TAP, BATH_TAP, FROSTED_MAP, PANE_PAIR, ROSE_LOCK, ROSE_DOWN,
                         FORK_SLUICE, WEIGHING_BELL, ROSE_UP, ABBEY_STREET, ANSWER,
                         DEBT_BENCH, MINCE, MINCE, YARD_LANE, WINNOW};
    Game t;
    init(&t);
    t.slot = 2;
    resume(&t, before);
    greyVisit(&t, MILE_OUT);
    ashVisit(&t, CUT_OUT);
    before = t.p;
    assert(before.area == ASHBANK && !before.debt && debtOpen(&before));
    int start = before.xp, runs = 0;
    for (int n = 0; n < COUNT(route); ++n) {
        int site = route[n];
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            assert(t.page == PLAY && (site < 0 || sites[site].area == t.p.area));
            if (site == WAX_PAIR)
                compareInYard(&t, SEAL_LEAF, LEVY_LEAF);
            else if (site == PANE_PAIR)
                compareInYard(&t, TEXT_LEAF, MAP_LEAF);
            else if (site == ANSWER) {
                debtFile(&t, false);
                fileInput(&t, (Cmd){.hit = X});
                fileInput(&t, (Cmd){.hit = RIGHT});
                assert(t.file.mode == FILE_NAME && !t.save);
                fileInput(&t, (Cmd){.hit = A});
                assert(t.p.debt & DEBT_THEORY);
            } else if (site == WINNOW) {
                assert(debtAsk(&t, WINNOW) && (t.p.debt & MOUSE_SUPPER));
            } else {
                abbeyVisit(&t, site);
                if (t.page == ABBEY_PAGE && t.abbey.mode != ABBEY_EVIDENCE) {
                    if (site == ROSE_LOCK)
                        abbeyInput(&t, (Cmd){.hit = LEFT});
                    if (site == FORK_SLUICE) {
                        abbeyInput(&t, (Cmd){.hit = RIGHT});
                        abbeyInput(&t, (Cmd){.hit = RIGHT});
                    }
                    if (site == DEBT_BENCH && !names)
                        abbeyInput(&t, (Cmd){.hit = RIGHT});
                    assert(!t.save && t.p.debt == before.debt);
                    abbeyInput(&t, (Cmd){.hit = A});
                }
            }
            after = t.p;
            int xp = site == WEIGHING_BELL ? 45 : site == DEBT_BENCH ? 90 : 0;
            assert(t.save && valid(&after) && after.xp == before.xp + xp && after.gold == before.gold);
            assert(after.area != before.area || after.debt != before.debt);
            retryCrossing(&t, expected, i, before, after);
            ++runs;
            Save onDisk;
            assert(load(2, &onDisk) == SLOT_READY);
            resume(&t, onDisk);
            assert(t.page == PLAY && onDisk.debt == after.debt && onDisk.xp == after.xp);
            if (xp) {
                assert(!abbeyVisit(&t, site));
                assert(t.abbey.mode == (xp == 45 ? ABBEY_PROOF : ABBEY_REPLY));
                abbeyInput(&t, (Cmd){.hit = A});
                assert(!t.save && t.p.xp == onDisk.xp && t.p.debt == onDisk.debt);
            }
        }
        before = after;
    }
    assert(completed(&before, Q_DEBT) && before.xp == start + 135 &&
           !!(before.debt & ALL_THE_NAMES) == names && (before.debt & MOUSE_SUPPER));
    printf("PASS hearing by %s, observations, proof and pie through %d interruptions and retries\n",
           names ? "name" : "sum", runs);
    worksWrites(expected, before, names);
}

// Continue the same traveler over the ridge. Test both dispatches with
// power loss between the weight preview and the receipt, either lift,
// the only copy of the letter, the shortcut and the runner's payment.
static void runnerWrites(const CardIssue expected[], Save before, bool fight) {
    const int route[] = {HIGH_MILE, PELLEN, LOW_SCREEN, HIGH_SCREEN, BRAZIER, GHOST_KETTLE,
                         MARTEN_GATE, MILE_HATCH, NERIS, WOOD_STAIR, MASS_EAST, MASS_WEST,
                         HATCH_EAST, VALVE_WEST, REED_DROP, COUNTER_LETTER, CHUTE_HOME,
                         LETTER_LIFT, REED_UP, WOOD_DOWN, WOOD_BACK, PELLEN};
    Game t;
    init(&t);
    t.slot = 2;
    resume(&t, before);
    ashVisit(&t, ASH_ROAD);
    before = t.p;
    assert(before.area == CINDER_CUT && !before.bellows && greyOpen(&before));
    int start = before.xp, runs = 0;
    for (int n = 0; n < COUNT(route); n++) {
        int site = route[n];
        if (fight ? (site == LOW_SCREEN || site == HIGH_SCREEN || site == BRAZIER || site == GHOST_KETTLE)
                  : site == MARTEN_GATE)
            continue;
        bool last = n + 1 == COUNT(route);
        int xp = site == PELLEN ? (last ? 60 : 5) : site == NERIS ? 5 :
                 site == MARTEN_GATE || site == GHOST_KETTLE ? 65 :
                 site == HATCH_EAST || site == VALVE_WEST ? 15 : 0;
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            assert(!t.grey.cleanRun && !t.grey.hold.lives && sites[site].area == t.p.area);
            greyVisit(&t, site);
            if (site == BRAZIER || site == MASS_WEST || site == MASS_EAST ||
                site == COUNTER_LETTER || site == GHOST_KETTLE || site == MARTEN_GATE) {
                if (site != MARTEN_GATE && site != GHOST_KETTLE && (site != COUNTER_LETTER || fight))
                    greyInput(&t, (Cmd){.hit = site == MASS_WEST ? LEFT : RIGHT});
                assert(!t.save && t.p.bellows == before.bellows);
                greyInput(&t, (Cmd){.hit = A});
                if (site == MARTEN_GATE) {
                    assert(t.grey.mode == GREY_RUN && (t.p.bellows & OPENED_PACK));
                    packWon(&t, true);
                }
            }
            after = t.p;
            assert(t.save && valid(&after) && after.xp - before.xp == xp && after.gold == before.gold);
            assert(after.area != before.area || after.bellows != before.bellows);
            retryCrossing(&t, expected, i, before, after);
            runs++;
            Save q;
            assert(load(2, &q) == SLOT_READY);
            resume(&t, q);
            assert(q.bellows == after.bellows && q.xp == after.xp && !t.grey.cleanRun);
            if (site == COUNTER_LETTER || site == GHOST_KETTLE || last)
                assert(greyVisit(&t, site) && !t.save && t.p.xp == q.xp);
        }
        before = after;
    }
    assert(completed(&before, Q_BELLOWS) && before.xp - start == 165 &&
           !!(before.bellows & LEFT_LETTER) == fight && !(before.bellows & DRY_SATCHEL));
    printf("PASS Grey Mile %s, both lifts, strip and return through %d interruptions and retries\n",
           fight ? "guard" : "kettle", runs);
    hearingWrites(expected, before, fight);
}

// Test each durable change on the road separately. A successful sync
// followed by a lost acknowledgement can expose the whole new bank.
// The next visit must never reveal just the bread or just the XP.
static void breadWrites(const CardIssue expected[], bool fight) {
    enum {
        ARCH,
        WAIT,
        BAKER,
        CHILD,
        OVEN,
        FLUE,
        RIDGE,
        POST,
        FIRST,
        WICK,
        LEFT_MORE,
        RIGHT_MORE,
        LINK,
        WHISTLE,
        ATTEMPT,
        CROSS,
        PARCEL,
        HOME,
        LOAF,
        CRUST,
        FIT,
        UNFIT,
        STEPS
    };
    const int sites[] = {WHITE_ARCH, ASH_WATCH, WINNOW,     LINT,      BREAD_OVEN, SOOT_PIPE,
                         ASH_ROAD,   SENNET,    WEST_TAP,   EAST_TAP,  WEST_TAP,   EAST_TAP,
                         STOVE_TAP,  STOVE_TAP, DOG_GATE,   DOG_GATE,  SENNET,     CUT_OUT,
                         BREAD_OVEN, LINT,      COPPER_JIG, COPPER_JIG};
    Game t;
    init(&t);
    t.slot = 2;
    resume(&t, (Save){.hp = 100, .xp = 9985, .gold = 31, .ember = ENTERED_EMBER});
    enter(&t, EMBERFALL, -9.18f, -14.18f);
    Save before = t.p;
    int runs = 0;
    for (int step = 0; step < STEPS; ++step) {
        if ((fight && step >= FIRST && step <= WHISTLE) ||
            (!fight && (step == ATTEMPT || step == CROSS)))
            continue;
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            ashVisit(&t, sites[step]);
            if (step == LEFT_MORE || step == RIGHT_MORE || step == LINK || step == LOAF ||
                step == FIRST || step == WICK) {
                ashInput(&t, (Cmd){.hit = step == LOAF ? LEFT : RIGHT});
                if (step == FIRST || step == WICK)
                    ashInput(&t, (Cmd){.hit = RIGHT});
                assert(!t.save);
            }
            if (t.page == ASH_PAGE && t.bake.mode != ASH_POST) {
                ashInput(&t, (Cmd){.hit = A});
                if (step == FIT || step == UNFIT) {
                    assert(t.bake.mode == ASH_POLISH && !t.save);
                    ashInput(&t, (Cmd){.hit = A});
                } else if (step == CROSS) {
                    // The last opening after two successful catches.
                    assert(!t.save && t.bake.mode == ASH_RUN);
                    t.bake.dog = (Turnspit){
                        .nails = 1, .state = HOUND_OPEN, .intercepted = true, .dogZ = 1.2f};
                    ashInput(&t, (Cmd){.hit = X, .held = X});
                    assert(t.bake.mode == ASH_WON);
                }
            }
            after = t.p;
            assert(t.save && valid(&after));
            if (step == HOME)
                assert(before.area == CINDER_CUT && after.area == ASHBANK &&
                       after.ashbank == before.ashbank);
            else
                assert(after.ashbank != before.ashbank);
            assert(after.gold == 31 &&
                   after.xp - before.xp == (step == BAKER || step == OVEN || step == POST ? 5
                                            : step == WHISTLE || step == CROSS            ? 70
                                            : step == LOAF                                ? 55
                                                                                          : 0));
            retryCrossing(&t, expected, i, before, after);
            ++runs;
            Save loaded;
            assert(load(2, &loaded) == SLOT_READY);
            resume(&t, loaded);
            assert(t.p.ashbank == after.ashbank && t.p.xp == after.xp);
            if (step == LOAF || step == CRUST || step == PARCEL) {
                assert(ashVisit(&t, sites[step]) && !t.save && t.p.xp == after.xp);
            }
            if (step == FIT || step == UNFIT)
                assert(ovenRing(&t.p, MAUL) == (step == FIT));
        }
        before = after;
    }
    assert(completed(&before, Q_ASHBANK) && before.xp == 10125);
    assert((before.ashbank & MAIL_THROUGH) == (fight ? COURAGE_ROAD : COURAGE_COVER));
    printf("PASS Ashbank %s through %d interruptions and retries, one loaf and reversible copper\n",
           fight ? "post" : "gallery", runs);
    runnerWrites(expected, before, fight);
}

// Two first voyages, two ways of keeping a place for the night watch.
// A stroke is temporary. The last stroke, the score and the reward are
// one write, just as the choice and the first supper are one write.
static void supperWrites(const CardIssue expected[], Save before, bool chair) {
    enum { GATE, ROLLS, LOAF, BREAD, CLOCK, OARS, STEW, CUSTOM, LEAVE, MARN, WATCH, ACTS };
    const int site[] = {PEAR_DOOR, SUPPER_PINDA, SUPPER_HESTER, SUPPER_HEAD, SUPPER_TAVI,
                        SUPPER_NETTY, SUPPER_HEAD, LATE_BENCH, PEAR_OUT, INNKEEPER, GALLEY_BRIM};
    const int award[] = {0, 5, 10, 25, 30, 35, 60, 120, 120, 120, 120};
    Game t;
    init(&t);
    t.slot = 2;
    int xp = before.xp;
    assert(supperOpen(&before) && !before.pearYard);
    for (int act = 0; act < ACTS; ++act) {
        if (act == GATE || act == WATCH || act == MARN) {
            resume(&t, before);
            const Site *s = sites + site[act];
            enter(&t, s->area, s->x, s->z);
            before = t.p;
        }
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            if (act == MARN || act == WATCH)
                assert(supperAsk(&t, site[act]));
            else
                supperVisit(&t, site[act]);
            if (act == BREAD || act == STEW) {
                assert(t.page == SUPPER_PAGE && t.meal.mode == ABOARD_FERRY && !t.save);
                DishBoat *b = &t.meal.boat;
                int n = b->par;
                for (int j = 0; j < n; ++j) {
                    int left;
                    int d = boatWay(b, &left);
                    assert(!t.save && left == n - j);
                    supperInput(&t, (Cmd){.hit = d > 0 ? LEFT : d < 0 ? RIGHT : A});
                }
                assert(t.meal.mode == SERVED && b->steps == n);
            } else if (act == CUSTOM) {
                assert(t.page == SUPPER_PAGE && t.meal.mode == LAST_PLACE);
                if (chair)
                    supperInput(&t, (Cmd){.hit = RIGHT});
                supperInput(&t, (Cmd){.hit = A});
                assert(!t.save && !(t.p.pearYard & HOME_BY_SUPPER));
                supperInput(&t, (Cmd){.hit = A});
                assert(t.meal.mode == AT_SUPPER);
            }
            after = t.p;
            assert(t.save && valid(&after) && after.xp == xp + award[act]);
            assert(after.gold == before.gold && after.sleeve == before.sleeve);
            retryCrossing(&t, expected, i, before, after);
            if (act == CUSTOM) {
                Save loaded;
                assert(load(2, &loaded) == SLOT_READY);
                resume(&t, loaded);
                supperVisit(&t, LATE_BENCH);
                assert(t.meal.mode == OLD_SEAT);
                supperInput(&t, (Cmd){.hit = X});
                assert(t.meal.mode == AT_SUPPER && !t.save && t.p.xp == after.xp);
            }
        }
        before = after;
    }
    assert(completed(&before, Q_SUPPER));
    assert((before.pearYard & HOME_BY_SUPPER) == (chair ? EXTRA_CHAIR : LATE_TRAY));
    resume(&t, before);
    assert(!supperAsk(&t, GALLEY_BRIM) && !supperAsk(&t, INNKEEPER) && !t.save);
    printf("PASS last %s through %d interruptions and retries, one hot supper\n",
           chair ? "chair" : "tray", ACTS * (DIRECTORY_SYNC - FULL + 1));
}

// Bring a traveler from each resolution to the button tin. Interrupt the
// real reward at every storage boundary, including its new landing and
// the four separate promises. No later award can repair an earlier loss.
static void sleeveWrites(const CardIssue expected[], Save before, int first) {
    enum { OFFER, SAMPLE, LIGHT, PIER, SHIP, SAIL, RETURN = SAIL + 8, POST, THANKS, COAT, ACTS };
    static const int host[] = {PINDA, TAVI, NETTY, HESTER};
    Game t;
    init(&t);
    t.slot = 2;
    assert(sleeveOpen(&before) && !before.sleeve);
    int xp = before.xp;
    for (int act = 0; act < ACTS; ++act) {
        int port = (first + (act - SAIL) / 2) & 3;
        int site = act == OFFER ? THREAD_TIN : act == LIGHT ? BESS : act == PIER ? SALT_TENDER
                 : act == SHIP ? THREAD_BELL : act == POST ? BRIM : act == THANKS ? NETTLE : -1;
        if (site >= 0) {
            resume(&t, before);
            int visit = callOf(sites[site].area);
            if (visit >= 0)
                callsVisit(&t, callDoor(visit));
            else
                enter(&t, sites[site].area, sites[site].x, sites[site].z);
            before = t.p;
            assert(before.area == sites[site].area);
        }
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            if (act == OFFER)
                assert(!sleeveVisit(&t, THREAD_TIN) && t.hem.mode == HEM_OFFER);
            else if (act == SAMPLE || act == PIER || act == SHIP) {
                if (act == SAMPLE) {
                    assert(!sleeveVisit(&t, THREAD_TIN));
                    sleeveInput(&t, (Cmd){.hit = A});
                } else if (act == PIER) {
                    t.page = SHIP_PAGE;
                    t.helm.mode = SEA_SIGN;
                    assert(sleeveShortcut(&t, X));
                } else
                    assert(!sleeveVisit(&t, THREAD_BELL));
                assert(t.hem.mode == HEM_RULE);
                sleeveInput(&t, (Cmd){.hit = A});
                Sleeve *s = &t.hem.frame;
                int n = s->best;
                for (int m = n; m > 0; --m) {
                    int hint = 0;
                    assert(sleeveMoves(s, &hint) == m && hint);
                    turnEye(s, (hint < 0 ? -hint : hint) - 1, hint < 0 ? -1 : 1);
                    ++s->turns;
                }
                sleeveInput(&t, (Cmd){.hit = A});
                assert(t.p.sleeve & (NEAT_HEM << s->frame));
            } else if (act == LIGHT || act == POST || act == THANKS || act == COAT)
                assert(sleeveAsk(&t, act == COAT ? NETTLE : site));
            else if ((act - SAIL) & 1)
                assert(sleeveAsk(&t, host[port]));
            else {
                t.page = SLEEVE_PAGE;
                t.hem.mode = HEM_KNOT;
                t.hem.row = act == RETURN ? PILOT_ENDS : port;
                sleeveInput(&t, (Cmd){.hit = A});
                assert(sleevePort(t.p.area) == (act == RETURN ? PILOT_ENDS : port));
            }
            after = t.p;
            assert(t.save && valid(&after) && (after.sleeve != before.sleeve || act == RETURN));
            int award = act == OFFER ? 0 : act < PIER ? 25 : act == PIER ? 50 : act == SHIP ? 75
                      : act == COAT ? 155 : 130;
            assert(after.xp == xp + award && after.gold == before.gold && after.farstep == before.farstep);
            retryCrossing(&t, expected, i, before, after);
        }
        before = after;
    }
    assert(completed(&before, Q_SLEEVE) && (before.sleeve & FOUR_LETTERS));
    assert((before.sleeve & (3 * FIRST_BUTTON)) == (unsigned)first * FIRST_BUTTON);
    resume(&t, before);
    assert(!sleeveAsk(&t, NETTLE) && !t.save && t.p.xp == xp + 155);
    printf("PASS Nettle from port %d through %d interruptions and retries, buttons awarded once\n",
           first, ACTS * (DIRECTORY_SYNC - FULL + 1));
    supperWrites(expected, before, first == 3);
}

static void stepWrites(const CardIssue expected[], Save before, bool battle) {
    enum { LAND, HEEL, FORK, NEST, SNEEZE, LEADER, NUT, FIRST, NEXT, WIN, TRAIL, HEAR,
           AGAIN, HOME, PINDA_TEA, STEPS };
    Game t;
    init(&t);
    t.slot = 2;
    resume(&t, before);
    t.page = QUAY_PAGE;
    t.quay.mode = QUAY_HOME;
    quayInput(&t, (Cmd){.hit = A});
    before = t.p;
    assert(farstepOpen(&before) && !before.farstep && before.area == SHIP_DECK);
    int xp = before.xp;
    for (int act = 0; act < STEPS; ++act) {
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            switch (act) {
            case LAND:
            case HOME:
                farstepVisit(&t, act == LAND ? STEP_HORN : STEP_LAND);
                farstepInput(&t, (Cmd){.hit = A});
                break;
            case HEEL:
            case FORK:
            case NEST:
                farstepVisit(&t, HEEL_ROCK + act - HEEL);
                break;
            case SNEEZE: farstepVisit(&t, LAST_TREE); break;
            case LEADER: farstepVisit(&t, HESTER); break;
            case NUT:    farstepVisit(&t, PINE_CONE); break;
            case FIRST:
            case NEXT:
            case WIN:
            case AGAIN:
                // Either path may follow the two saved ledges. On a return
                // visit finish the other path without paying a second time.
                if ((act == WIN && battle) || (act == AGAIN && !battle)) {
                    hedgeBegin(&t);
                    HedgeFight *d = &t.hedge;
                    d->guards = 0;
                    d->cords = d->shot = 1;
                    d->shotZ = d->z;
                    hedgeInput(&t, (Cmd){.held = L});
                } else {
                    t.foot = (Footpath){.mode = STEP_SONG, .leg = act == AGAIN ? 2 : act - FIRST,
                                        .move = 1, .place = 3, .marked = act != AGAIN};
                    guideRoots(&t, 0);
                }
                break;
            case TRAIL:
                farstepVisit(&t, MERCY_STONE);
                if (battle)
                    farstepInput(&t, (Cmd){.hit = RIGHT});
                farstepInput(&t, (Cmd){.hit = A});
                assert(!t.save && t.foot.mode == STEP_SIGN);
                farstepInput(&t, (Cmd){.hit = A});
                break;
            case HEAR:      assert(farstepAsk(&t, HESTER)); break;
            case PINDA_TEA: assert(farstepAsk(&t, PINDA)); break;
            }
            after = t.p;
            assert(t.save && valid(&after));
            assert(act == HOME ? after.area == SHIP_DECK : after.farstep != before.farstep);
            int award = act <= NEST ? 10 * act : act < WIN ? 30 : act == WIN ? 110 : 155;
            assert(after.xp == xp + award && after.gold == before.gold && after.quay == before.quay);
            retryCrossing(&t, expected, i, before, after);
        }
        before = after;
    }
    assert(completed(&before, Q_FARSTEP) && before.farstep & PINDA_LEAF);
    assert((before.farstep & TREE_ACROSS) == (battle ? STRAPS_CUT : CALLED_ACROSS));
    assert((before.farstep & STEP_CHART) == (battle ? HORN_TRAIL : HEEL_TRAIL));
    assert(before.farstep & (battle ? CALLED_AGAIN : CUT_AGAIN));
    printf("PASS Farstep %s first, both ledges, chart, practice and tea through seven failures each\n",
           battle ? "battle" : "calls");
    sleeveWrites(expected, before, battle ? 3 : 1);
}

static void quayWrites(const CardIssue expected[], Save before, bool paid) {
    enum { LAND, CLUE, DECIDE, THREAD, RING, UNDO, KNOT, TIDE, ROLL, LETTERS,
           FIT, UNFIT, REFIT, LINES, STEPS };
    Game t;
    init(&t);
    t.slot = 2;
    assert(quayOpen(&before) && !before.quay);
    before.gold = paid ? 3 : 0;
    assert(ribbonCost(&before) == 3);
    int xp = before.xp;
    for (int act = 0; act < STEPS; ++act) {
        if (act == DECIDE)
            before.quay |= 63u * CASE_NOTE | QUAY_LINKS;
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            t.page = QUAY_PAGE;
            Quaybook *s = &t.quay;
            *s = (Quaybook){0};
            switch (act) {
            case LAND:    s->mode = QUAY_OUT; break;
            case CLUE:    quayNote(&t, FIRST_SHAVING); break;
            case DECIDE:
                quayFile(&t, false);
                t.file.mode = FILE_NAME;
                t.file.point = 2;
                slipInput(&t, (Cmd){.hit = A});
                break;
            case THREAD:  s->mode = paid ? QUAY_PAY : QUAY_LOFT; break;
            case RING:    s->mode = QUAY_TIE; s->row = 1; break;
            case UNDO:    s->mode = QUAY_KNOT; break;
            case KNOT:    s->mode = QUAY_TIE; break;
            case TIDE:    s->mode = QUAY_WATCH; break;
            case ROLL:    s->mode = QUAY_ROLL; break;
            case LETTERS: s->mode = QUAY_CHECK; s->row = paid; break;
            case FIT:
            case UNFIT:
            case REFIT:   s->mode = QUAY_SEW; break;
            case LINES:
                s->mode = QUAY_CAST;
                s->lane = 2;
                s->flight = 1;
                s->practice = !paid;
                // Crosswind to port. Aim two spans to starboard as
                // the third skiff comes through the middle.
                for (; s->tick < ROW_TICKS && rowlock(s, 1); s->tick++) {}
                assert(s->tick < ROW_TICKS);
                s->aim = 2;
                break;
            }
            if (act != CLUE && act != DECIDE)
                quayInput(&t, (Cmd){.hit = A});
            after = t.p;
            assert(t.save && valid(&after) && before.quay != after.quay);
            assert(after.xp == xp + (act < ROLL ? 0 : act == ROLL ? 45 : act < LINES ? 105 : 125));
            assert(after.gold == (paid && act < THREAD ? 3 : 0));
            assert(after.sundrift == before.sundrift && after.passage == before.passage);
            retryCrossing(&t, expected, i, before, after);
        }
        before = after;
    }
    assert(completed(&before, Q_TRESTLE) && before.quay & LINE_HAND);
    assert(!!(before.quay & LINE_STAR) == paid && !!(before.quay & THREAD_PAID) == paid);
    assert((before.quay & BOAT_NAMED) == (paid ? NAME_OARS : NAME_PROW));
    printf("PASS %s thread, tide mark, naming and line through seven failures and retries each\n",
           paid ? "paid" : "free");
    stepWrites(expected, before, paid);
}

static void gardenWrites(const CardIssue expected[], Save before, bool lamp) {
    enum { LAND, GLOVES, WEST, EAST, WELL, LINES, DRAWER, WHEEL, TOOTH, GARDEN,
           TOOL, FIT, UNFIT, SHARE, STEPS };
    Game t;
    init(&t);
    t.slot = 2;
    assert(sandOpen(&before) && !before.sundrift);
    int xp = before.xp;
    for (int act = 0; act < STEPS; ++act) {
        Save after = {0};
        for (int i = FULL; i <= DIRECTORY_SYNC; ++i) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            t.page = SAND_PAGE;
            unsigned key = A;
            Sandbook *s = &t.sand;
            *s = (Sandbook){0};
            switch (act) {
            case LAND:   s->mode = SAND_SAIL; break;
            case GLOVES: s->mode = SAND_TELL; break;
            case WEST:
            case EAST:
                s->mode = SAND_DIAL;
                s->station = act == EAST;
                s->hand[0] = s->hand[1] = shadeMark(s->station);
                break;
            case WELL: s->mode = SAND_BELOW; break;
            case LINES:
            case DRAWER:
            case WHEEL:
                s->mode = SAND_POUR;
                s->glass[0] = act == LINES ? 5 : act == DRAWER ? 2 : 4;
                s->glass[1] = act == LINES ? 0 : 3;
                s->turns = act == WHEEL ? 6 : 2;
                key = act == LINES ? B : X;
                break;
            case TOOTH:  s->mode = SAND_MINUTE; break;
            case GARDEN: s->mode = SAND_CHECK; s->pick = lamp; break;
            case TOOL:   s->mode = SAND_LENS; break;
            case FIT:
            case UNFIT:  s->mode = SAND_FIT; break;
            case SHARE:  s->mode = SAND_BED; break;
            }
            sandInput(&t, (Cmd){.hit = key});
            after = t.p;
            assert(t.save && valid(&after) && before.sundrift != after.sundrift);
            assert(after.xp == xp + (act < WEST ? 0 : act == WEST ? 15 :
                                    act < WHEEL ? 30 : act < GARDEN ? 50 : 120));
            assert(after.gold == before.gold && after.tallrain == before.tallrain);
            failure = i;
            finishSave(&t);
            assert(!t.saved && t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            failure = OK;
            for (int pass = 0; pass < 2; ++pass) {
                Save disk;
                if (pass) {
                    t.save = 3;
                    finishSave(&t);
                    assert(t.card == CARD_OK);
                }
                assert(load(2, &disk) == SLOT_READY);
                const Save *kept = disk.sundrift == after.sundrift ? &after : &before;
                assert(pass ? kept == &after : (kept == &before || i == DIRECTORY_SYNC));
                assert(disk.sundrift == kept->sundrift && disk.area == kept->area &&
                       disk.xp == kept->xp && disk.gold == kept->gold &&
                       disk.tracked == kept->tracked && disk.passage == kept->passage &&
                       disk.tallrain == kept->tallrain && disk.school == kept->school);
            }
        }
        before = after;
    }
    assert(completed(&before, Q_SUNDRIFT) && (before.sundrift & SHORT_POUR));
    assert((before.sundrift & GARDEN_FLOW) == (lamp ? LAMP_GARDEN : SUN_GARDEN));
    assert((before.sundrift & WATER_LINES) == 19u*CUP_LEVEL && !(before.sundrift & LENS_FITTED));
    assert((before.sundrift & (LENS_SET | GARDEN_STORY)) == (LENS_SET | GARDEN_STORY));
    quayWrites(expected, before, lamp);
    printf("PASS both waterlines, %s garden and lens through seven failures and retries each\n",
           lamp ? "lamp" : "market");
}

static void ferryWrites(const CardIssue expected[], Save before, bool duel) {
    enum {
        BOARD,
        CROSS,
        SHEET,
        PAPER_BOAT,
        TIE_LINE,
        CHANGE_LINE,
        UNTIE_LINE,
        POD,
        SOLES,
        REMOVE,
        REFIT,
        MOTH,
        FAN,
        IBIS,
        LEFT_BANK,
        NEXT_BANK,
        LAST_BANK,
        FERRY,
        RETURN,
        POST,
        STEPS
    };
    Game t;
    init(&t);
    t.slot = 2;
    assert(rainOpen(&before) && !before.tallrain);
    before.gold = 8;
    assert(pitchCost(&before) == before.gold);
    int xp = before.xp;
    for (int act = 0; act < STEPS; act++) {
        Save after = {0};
        if (act == LEFT_BANK) {
            before.x = 2;
            before.z = 26;
        }
        if (act == FERRY) {
            before.x = 7.73f;
            before.z = -27.6f;
        }
        for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            t.page = RAIN_PAGE;
            unsigned key = A;
            if (act == BOARD) {
                t.page = PLAY;
                assert(!shipVisit(&t, SALT_TENDER) && t.helm.mode == SEA_SIGN);
                passageInput(&t, (Cmd){.hit = A});
            } else if (act == CROSS) {
                t.rain.mode = RAIN_OUT;
            } else if (act == SHEET) {
                t.rain.mode = RAIN_STORY;
            } else if (act == PAPER_BOAT) {
                t.rain = (Rainbook){.mode = RAIN_TRY, .score = 1, .pick = 3};
            } else if (act >= TIE_LINE && act <= UNTIE_LINE) {
                t.rain = (Rainbook){.mode = RAIN_KNOTS, .pick = act - TIE_LINE};
            } else if (act == POD) {
                t.rain.mode = duel ? RAIN_PAY : RAIN_BASKET;
            } else if (act == SOLES || act == REMOVE || act == REFIT) {
                t.rain.mode = RAIN_BENCH;
            } else if (act >= MOTH && act <= IBIS) {
                int index = act - MOTH;
                const int chart[][3] = {{1, 3, 2}, {3, 1, 2}, {0, 1, 3}};
                t.rain = (Rainbook){.mode = RAIN_CHART, .place = index};
                memcpy(t.rain.tile, chart[index], sizeof t.rain.tile);
                assert(soundMap(&t.rain));
            } else if (act == LAST_BANK && duel) {
                // After muffling two clappers the traveler changes course.
                t.rain.mode = RAIN_MARCH;
                t.drum = (Tambour){.round = 2,
                                   .lives = 1,
                                   .step = DRUM_LAND,
                                   .beat = 64,
                                   .length = 65,
                                   .hits = 2,
                                   .caught = 3};
                key = 0;
            } else if (act >= LEFT_BANK && act <= LAST_BANK) {
                int index = act - LEFT_BANK;
                t.rain = (Rainbook){.mode = RAIN_ROPES, .place = index, .pick = !bankSign(index)};
            } else if (act == FERRY) {
                t.rain.mode = RAIN_HOME;
            } else if (act == RETURN) {
                t.rain.mode = RAIN_BACK;
            } else {
                assert(act == POST);
                t.rain.mode = RAIN_OUT;
                key = X;
            }
            if (act != BOARD)
                rainInput(&t, (Cmd){.hit = key});
            after = t.p;
            assert(t.save == 1 && valid(&after));
            assert(after.tallrain != before.tallrain || after.area != before.area);
            assert(after.xp == xp + (act < MOTH    ? 0
                                     : act <= IBIS ? (act - MOTH + 1) * 10
                                     : act < FERRY ? 30
                                                   : 115));
            assert(after.gold == (duel && act >= POD ? 0 : 8));
            failure = i;
            finishSave(&t);
            assert(!t.saved && t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            failure = OK;
            for (int pass = 0; pass < 2; pass++) {
                Save disk;
                if (pass) {
                    t.save = 3;
                    finishSave(&t);
                    assert(t.card == CARD_OK);
                }
                assert(load(2, &disk) == SLOT_READY);
                const Save *kept =
                    disk.area == after.area && disk.tallrain == after.tallrain ? &after : &before;
                assert(!pass || kept == &after);
                assert(pass || kept == &before || i == DIRECTORY_SYNC);
                assert(disk.area == kept->area && disk.tallrain == kept->tallrain &&
                       disk.passage == kept->passage && disk.xp == kept->xp &&
                       disk.gold == kept->gold && disk.tracked == kept->tracked &&
                       disk.hp == kept->hp);
            }
        }
        before = after;
    }
    assert(completed(&before, Q_TALLRAIN) && (before.tallrain & MAP_POSTED) &&
           !(before.tallrain & RINGER_STAR) && !!(before.tallrain & CAUGHT_ECHO) == duel);
    assert((before.tallrain & (POD_BOUGHT | THREE_MUFFLES)) ==
           (duel ? POD_BOUGHT | MOTH_WRAP | FAN_WRAP : THREE_MUFFLES));
    gardenWrites(expected, before, duel);
    puts(duel ? "PASS paid soles, two mufflers then a clean switch to the bell floor through seven "
                "failures"
              : "PASS free pod, three boards, quiet ropes and ferry home through seven failures");
}

// Use the same final inputs as the controller journey.
static void shipWrites(const CardIssue expected[]) {
    Game t;
    init(&t);
    t.slot = 2;
    resume(&t, (Save){.hp = 100, .x = 12, .z = -704, .xp = 9986, .lamps = LAMPS_KEPT});
    introduce(&t, BESS);
    assert(metBefore(&t.p, BESS));
    Save before = t.p;
    for (int action = 0; action < 10; action++) {
        Save after = {0};
        if (action == 1) {
            before.area = GALLEY;
            before.x = -2.73f;
            before.z = -.72f;
            before.hp = 61;
        }
        if (action == 2 || action == 9) {
            before.area = SHIP_DECK;
            before.x = 0;
            before.z = -11.25f;
        }
        if (action == 4) {
            // Plum, the lights, the spoons and the pin, then the lift.
            before.passage |= (15u << 1) | KEPT_COURSE | IRON_DRAW | GUESSED_WEIGHT |
                              (CASE_NOTE << SHAFT_RAIL);
            before.area = GALLEY;
            before.x = -2.73f;
            before.z = -.72f;
        }
        if (action == 6) {
            before.area = SHIP_DECK;
            before.x = 0;
            before.z = -11.25f;
        }
        if (action == 8) {
            before.area = GALLEY;
            before.x = -2.73f;
            before.z = -.72f;
        }
        for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
            assert(valid(&before) && writeSave(2, &before));
            resume(&t, before);
            t.page = SHIP_PAGE;
            unsigned key = A;
            if (action == 0) {
                assert(!shipVisit(&t, SALT_TENDER) && t.helm.mode == SEA_SIGN);
            } else if (action == 1) {
                t.helm = (ShipWatch){.mode = SEA_STEW, .recipe = 18};
                key = X;
            } else if (action == 2) {
                int lines = turnRope(turnRope(0, 1), 1);
                t.helm = (ShipWatch){.mode = SEA_HALYARDS, .sign = lines, .choice = 2};
            } else if (action == 4) {
                t.helm = (ShipWatch){.mode = SEA_LIFT, .height = 2, .brick = 1, .trial = 3};
            } else if (action == 5) {
                t.helm = (ShipWatch){.mode = SEA_SET, .load = 1};
            } else if (action == 8) {
                t.helm = (ShipWatch){.mode = SEA_TABLE, .load = shipSupper(&t.p), .choice = 1};
            } else if (action == 9) {
                t.helm.mode = SEA_LEAVE;
            } else {
                int leg = action == 3 ? 0 : action - 5;
                t.helm = (ShipWatch){.mode = SEA_RUN, .leg = leg, .mark = 3,
                                     .step = SEA_PACE - 1, .course = buoyCenter(leg, 2)};
                t.helm.trim = buoyCenter(leg, 3) - helmGoal(&t.helm);
                assert(abs(t.helm.trim) <= SEA_TRIM);
            }
            passageInput(&t, (Cmd){.hit = key});
            after = t.p;
            assert(t.save == 1 && valid(&after));
            assert(after.passage != before.passage || after.area != before.area);
            assert(after.xp == 9986 + (action >= 2 ? 20 : 0) + (action >= 7 ? 85 : 0));
            failure = i;
            finishSave(&t);
            assert(!t.saved && t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            failure = OK;
            Save disk;
            assert(load(2, &disk) == SLOT_READY);
            const Save *kept = disk.area == after.area && disk.passage == after.passage ? &after : &before;
            assert(kept == &before || i == DIRECTORY_SYNC);
            assert(disk.passage == kept->passage && disk.area == kept->area &&
                   disk.xp == kept->xp && disk.hp == kept->hp && disk.tracked == kept->tracked);
            t.save = 3;
            finishSave(&t);
            assert(t.card == CARD_OK && load(2, &disk) == SLOT_READY);
            assert(disk.passage == after.passage && disk.area == after.area &&
                   disk.xp == after.xp && disk.hp == after.hp && disk.tracked == after.tracked);
        }
        before = after;
    }
    assert(before.area == FIELD && (before.passage & BOW_COMPASS) &&
           (before.passage & (SAILOR_STORY << 1)) && completed(&before, Q_VOYAGE));
    puts("PASS the tender, soup, rig, three watches, proof, repair, supper and return through seven failures and retries each");
    ferryWrites(expected, before, false);
    ferryWrites(expected, before, true);
}

typedef struct {
    int site;
    unsigned notice, friend;
} Invitation;

static void selectVisit(Game *g, Invitation visit) {
    if (visit.notice) {
        followSide(g, visit.notice - 1, false);
    } else {
        g->page = BOOK;
        g->bookTab = FRIENDS;
        g->row = FIRST_LODGER + visit.friend - 1;
        handleFriends(g, (Cmd){.hit = A});
    }
    assert(spotPin(g) == visit.site);
}
static bool sameVisit(const Save *p, Invitation visit) {
    return p->followNotice == visit.notice && p->followFriend == visit.friend &&
           p->followArea == sites[visit.site].area + 1;
}

// Two different invitations can point to the same district. Keep the intended
// person across a failed change and a retry, even when only the notice differs.
static void switchVisits(const CardIssue expected[], const Invitation visits[3]) {
    Save start = {.hp = 100, .gold = 42, .xp = 10000, .puzzle = 3, .flags = BOSS | HATCH | PAID | DEED};
    Game t;
    init(&t);
    t.slot = 2;
    for (int k = 0; k < 3; k++) {
        int next = (k + 1) % 3;
        start.guideChoice = k == 0 ? USE_HANDHELD : k == 1 ? GUIDE_EXPLORER : GUIDE_HAND;
        resume(&t, start);
        selectVisit(&t, visits[k]);
        Save old = safeProfile(&t);
        assert(valid(&old) && sameVisit(&old, visits[k]));
        for (int i = FULL; i <= DIRECTORY_SYNC; i++) {
            assert(writeSave(2, &old));
            resume(&t, old);
            assert(spotPin(&t) == visits[k].site);
            selectVisit(&t, visits[next]);
            t.page = MY_TRIP;
            chooseDirections(&t, SHOT);
            chooseDirections(&t, DOWN);
            chooseDirections(&t, A);
            assert(t.page == MY_TRIP && t.save &&
                   t.p.guideChoice == (old.guideChoice + 1) % GUIDE_CHOICES);
            failure = i;
            finishSave(&t);
            failure = OK;
            assert(!t.saved && t.card == (i == DIRECTORY_SYNC ? CARD_IO : expected[i]));
            for (int pass = 0; pass < 2; pass++) {
                Save disk;
                if (pass) {
                    t.save = 3;
                    finishSave(&t);
                    assert(t.card == CARD_OK);
                }
                assert(load(2, &disk) == SLOT_READY);
                bool changed = sameVisit(&disk, visits[next]);
                int slot = changed ? next : k;
                assert(pass ? changed : (!changed || i == DIRECTORY_SYNC));
                assert(sameVisit(&disk, visits[slot]));
                assert(disk.guideChoice == (changed ? t.p.guideChoice : old.guideChoice));
                assert(disk.gold == start.gold && disk.xp == start.xp && !disk.pets);
                Game check = {0};
                resume(&check, disk);
                assert(spotPin(&check) == visits[slot].site && !check.save);
                assert(!check.p.followFriend && !check.p.followNotice);
                Save repeat = safeProfile(&check);
                assert(sameVisit(&repeat, visits[slot]));
                assert(check.p.guideChoice == disk.guideChoice);
            }
        }
    }
}

static void noticeWrites(const CardIssue expected[]) {
    const Invitation board[] = {
        {FATHOM, SIDE_FISH + 1, 0}, {BURDOCK, SIDE_CLUB + 1, 0}, {DILLY, SIDE_MONEY + 1, 0}
    };
    const Invitation friends[] = {
        {STELLUM, 0, STELLUM_PET + 1}, {CLAUDE, 0, CLAUDE_PET + 1}, {SASHA, 0, SASHA_PET + 1}
    };
    switchVisits(expected, board);
    switchVisits(expected, friends);
    puts("PASS 42 interrupted visits with guide changes, same village and same room, and retries");
}

int main(int argc, char **argv) {
    assert(argc == 2 && !chdir(argv[1]) && storage("."));
    world();
    Game g;
    init(&g);
    for (int i = 0; i < 2; i++) {
        media = i ? READ_ONLY : FULL;
        init(&g);
        assert(g.page == TITLE && g.card == (i ? CARD_READ_ONLY : CARD_FULL));
        step(&g, (Cmd){.hit = A});
        assert(g.page == TITLE && !g.save && !g.quit);
    }
    media = OK;
    step(&g, (Cmd){.hit = A});
    assert(g.page == CREATE && !g.card);
    g.page = PLAY;
    g.p.gold = 10;
    assert(writeSave(0, &g.p));
    g.p.gold = 15;
    assert(writeSave(0, &g.p));
    g.p.gold = 20;
    g.p.flags |= FAVOR | REED | BEACON;
    askAround(&g, PIP);
    converse(&g, A);
    converse(&g, B);
    assert(metBefore(&g.p, PIP));
    g.p.flags |= BOSS | HATCH | PAID | DEED;
    g.p.puzzle = 3;
    g.p.room.item[BEE_CANDLE] = WEST_GLASS;
    g.p.room.item[READING_CHAIR] = BAY_LAST;
    g.p.room.read = SIX_CHAIRS;
    g.p.watch = WATCH_GLASS | PRESS_OPEN;
    g.p.leads = joinPages(onePage(Q_WINGS), onePage(Q_CABLE));
    g.p.flagsOnMap[0] = (MapFlag){425, -34, true};
    g.p.area = SCRIPTORIUM;
    g.p.x = g.p.z = 0;
    g.p.tracked = Q_SHADOW;
    assert(valid(&g.p));
    Save disk;
    const CardIssue expected[] = {CARD_OK,     CARD_FULL,      CARD_IO,       CARD_IO,
                                  CARD_DENIED, CARD_READ_ONLY, CARD_READ_ONLY};
    for (int i = FULL; i <= REMOUNT; i++) {
        failure = i;
        g.save = 2;
        finishSave(&g);
        assert(g.page == PAUSE && g.notice && strstr(g.msg, "failed"));
        assert(!g.storyTimer && !hasPage(g.finishedStories, Q_LAMP));
        assert(g.card == expected[i] && g.row == 3 && !g.saved &&
               strstr(g.msg, cardReason(g.card)));
        for (int wait = 0; wait < 190; wait++)
            step(&g, (Cmd){0});
        assert(g.page == PAUSE && g.card == expected[i] && !g.saved);
        failure = OK;
        assert(storage(".") && load(0, &disk) == 1 && disk.gold == 15 && !metBefore(&disk,PIP));
        assert(!disk.watch && !anyPages(disk.leads) && !disk.flagsOnMap[0].set &&
               disk.area == FIELD);
        assert(!disk.room.read && !disk.room.item[BEE_CANDLE] && !disk.room.item[READING_CHAIR]);
    }
    step(&g, (Cmd){.hit = A});
    assert(g.save == 3);
    finishSave(&g);
    assert(g.page == PAUSE && !g.card && g.saved);
    assert(load(0, &disk) == 1 && disk.gold == 20 && metBefore(&disk,PIP));
    assert(samePages(disk.leads, g.p.leads) && disk.flagsOnMap[0].set && !disk.sail && !disk.line);
    assert(disk.watch == (WATCH_GLASS | PRESS_OPEN) && disk.area == SCRIPTORIUM &&
           disk.tracked == Q_SHADOW);
    assert(disk.room.read == SIX_CHAIRS && disk.room.item[BEE_CANDLE] == WEST_GLASS &&
           disk.room.item[READING_CHAIR] == BAY_LAST);
    // Newer schema in one bank prevents writing even over a good peer.
    flip("dawn-0-1.save", 5);
    assert(load(0, &disk) < 0 && !writeSave(0, &g.p) && lastWriteIssue() == CARD_PROTECTED);
    flip("dawn-0-1.save", 5);
    // A damaged checksum leaves an older, valid revision.
    struct stat st;
    assert(!stat("dawn-0-1.save", &st));
    flip("dawn-0-1.save", st.st_size - 1);
    assert(load(0, &disk) == 2 && disk.gold == 15);
    assert(writeSave(0, &disk) && !access("dawn-0-1.save.bad0", F_OK));
    for (int slot = 1; slot <= 2; slot++) {
        g.p.gold = slot;
        if (slot == 2)
            g.p.watch = WATCH_RECORDS;
        assert(writeSave(slot, &g.p));
    }
    assert(load(0, &disk) == 1 && disk.gold == 15);
    for (int slot = 1; slot <= 2; slot++)
        assert(load(slot, &disk) == 1 && disk.gold == slot && metBefore(&disk, PIP) &&
               disk.watch == (slot == 1 ? (WATCH_GLASS | PRESS_OPEN) : WATCH_RECORDS));
    // A musician goes down the stair. No torn writes or duplicate
    // fields can displace the earlier records or touch another slot.
    g.p.area = ORRERY;
    g.p.z = -11;
    g.p.tracked = Q_ORBITS;
    g.p.carriage = CART_OPEN;
    g.p.chimes = CART_SONG;
    g.p.skyworks = SAW_ORRERY | SAW_CISTERN | FIRED_GLASS | (4u << SKY_COL) | (1u << SKY_ROW);
    assert(valid(&g.p));
    for (int i = FULL; i <= REMOUNT; i++) {
        failure = i;
        assert(!writeSave(2, &g.p) && lastWriteIssue() == expected[i]);
        failure = OK;
        assert(load(2, &disk) > 0 && !disk.skyworks && !disk.chimes && disk.gold == 2);
    }
    assert(writeSave(2, &g.p) && load(2, &disk) > 0 && disk.skyworks == g.p.skyworks &&
           disk.chimes == CART_SONG && disk.tracked == Q_ORBITS);
    assert(load(1, &disk) > 0 && !disk.skyworks && !disk.chimes && disk.gold == 1);
    puts("PASS saved shutter and cart survive the retry without a partial award");
    Save v = g.p;
    v.area = MERIDIAN;
    v.x = 0;
    v.z = -14;
    v.tracked = Q_VESPER;
    v.skyworks |= SAW_RISE | SKY_FIVE | (2u << SKY_HAND) | (7u << SKY_BITE);
    v.keeper = SAW_HERON | 2;
    assert(valid(&v) && writeSave(2, &v));
    v.area = HOURWELL;
    v.z = -8;
    v.keeper = SAW_HERON | FREE_WINGS | HEARD_BARLEY | HEARD_THRONE | HEARD_BOTH;
    for (int stage = 0; stage < 2; stage++) {
        unsigned before = stage ? v.keeper : (SAW_HERON | 2);
        if (stage) {
            v.keeper |= SOUND_HORN;
            v.outfit = SUN_HERON;
            v.xp += 75;
        }
        assert(valid(&v));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &v) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.keeper == before && disk.xp == g.p.xp &&
                   disk.outfit == g.p.outfit);
        }
        assert(writeSave(2, &v) && load(2, &disk) > 0 && disk.keeper == v.keeper &&
               disk.area == v.area && disk.outfit == v.outfit && disk.xp == v.xp);
    }
    assert(load(1, &disk) > 0 && !disk.keeper && !disk.skyworks && disk.gold == 1);
    puts("PASS a broken lock, both voices, horn and mantle survive failures without crossing "
         "travelers");
    // Try every pre-replacement failure while lowering the bridge,
    // going home and awarding the journey. Keep the original slot alive.
    v.tracked = Q_AMBER;
    v.area = UNDERFAIR;
    v.z = -6.1f;
    v.amber = SAW_FAIR | HEARD_IRIS | (33u << WEST_LOAD) | (6u << EAST_LOAD);
    assert(writeSave(2, &v));
    for (int stage = 0; stage < 4; stage++) {
        unsigned before = v.amber;
        int xp = v.xp;
        if (stage == 0) {
            v.amber |= FAIR_SPAN | (16u << EAST_LOAD);
            v.crafting += 5;
        } else if (stage == 1)
            v.amber |= MET_IRIS | COAXED | LED_ACROSS;
        else if (stage == 2) {
            v.area = FIELD;
            v.z = -27;
            v.amber |= IN_YARD | HATCH_FREE;
        } else {
            v.amber |= MET_HOBB | AMBER_RETURN;
            v.xp += 48;
        }
        assert(valid(&v));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &v) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.amber == before && disk.xp == xp);
        }
        assert(writeSave(2, &v) && load(2, &disk) > 0 && disk.amber == v.amber &&
               disk.keeper == v.keeper && disk.xp == v.xp && disk.tracked == Q_AMBER);
        assert(load(1, &disk) > 0 && !disk.amber && !disk.keeper && disk.gold == 1);
    }
    puts("PASS three travelers through interrupted loads, bridge, escort and one reward");
    Game family = {0};
    v.amber |= BOOT_MARK;
    v.x = -9.02f;
    v.z = -22.66f;
    v.gold = 24;
    v.fish = 2;
    v.tea = 0;
    assert(writeSave(2, &v));
    resume(&family, v);
    openFreight(&family);
    for (int phase = 0; phase < 5; phase++) {
        Save before = family.p;
        switch (phase) {
        case 0:
            freightInput(&family, X);
            freightInput(&family, RIGHT);
            freightInput(&family, A);
            assert(family.p.gold == 12 && family.p.partnership == 1);
            break;
        case 1:
            for (int n = 0; n < DAY_TICKS + 155; n++)
                serveCustomers(&family, true);
            assert(family.p.till == 3 * DAY_TICKS + 465);
            break;
        case 2:
            freightInput(&family, A);
            assert(family.p.gold == 15 && family.p.till == 465);
            break;
        case 3:
            freightInput(&family, LEFT);
            freightInput(&family, A);
            freightInput(&family, RIGHT);
            freightInput(&family, A);
            family.inspected = nearbySign(&family);
            assert(family.page == PLAY && offerPassage(&family));
            freightInput(&family, X);
            freightInput(&family, RIGHT);
            freightInput(&family, A);
            assert(family.p.gold == 27 && family.p.fish == 0 && delivered(&family.p, 0) == 1);
            break;
        case 4:
            freightInput(&family, RIGHT);
            freightInput(&family, A);
            assert(family.page == PLAY && nearest(&family) == AMBER_WAGON);
            openFreight(&family);
            freightInput(&family, RIGHT);
            freightInput(&family, A);
            freightInput(&family, RIGHT);
            freightInput(&family, A);
            assert(family.p.gold == 22 && family.p.tea == 1 && !family.p.fish);
            break;
        }
        assert(valid(&family.p));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &family.p) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.gold == before.gold && disk.till == before.till &&
                   disk.partnership == before.partnership && disk.dispatch == before.dispatch &&
                   disk.tea == before.tea && disk.fish == before.fish && disk.x == before.x);
        }
        // Rename succeeded, but the directory sync didn't. A retry must
        // publish the same result, never execute the purchase a second time.
        failure = DIRECTORY_SYNC;
        assert(!writeSave(2, &family.p) && lastWriteIssue() == CARD_IO);
        failure = OK;
        assert(writeSave(2, &family.p) && load(2, &disk) > 0 && disk.gold == family.p.gold &&
               disk.tea == family.p.tea && disk.fish == family.p.fish && disk.partnership == 1 &&
               disk.dispatch == family.p.dispatch && disk.till == family.p.till);
        assert(load(1, &disk) > 0 && disk.gold == 1 && !disk.till && !disk.partnership &&
               !disk.dispatch);
    }
    // Penny's basket is paid for and then brought home full. A lost write
    // costs neither the coins nor the beetle, and a retry pays once.
    Save round = {.hp = 100, .z = -27, .gold = ROUND_PRICE, .partnership = RUNS, .amber = v.amber,
                  .homes = 1u << SWEET_HOUSE, .calls = 1u << SECOND_BOWL};
    buyShare(&round, SWEET_TRADE);
    buyShare(&round, BOWL_TRADE);
    round.sweetTill = 4 * DAY_TICKS;
    round.bowlTill = 3 * DAY_TICKS;
    assert(valid(&round) && writeSave(2, &round));
    resume(&family, round);
    openFreight(&family);
    for (int phase = 0; phase < 2; phase++) {
        Save before = family.p;
        if (!phase) {
            freightInput(&family, X);
            freightInput(&family, RIGHT);
        }
        freightInput(&family, A);
        assert(family.p.gold == (phase ? 7 : 0) && family.p.dispatch & PENNY_ROUND && valid(&family.p));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &family.p) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.gold == before.gold && disk.dispatch == before.dispatch &&
                   disk.sweetTill == before.sweetTill && disk.bowlTill == before.bowlTill);
        }
        failure = DIRECTORY_SYNC;
        assert(!writeSave(2, &family.p) && lastWriteIssue() == CARD_IO);
        failure = OK;
        assert(writeSave(2, &family.p) && load(2, &disk) > 0 && disk.gold == family.p.gold &&
               disk.dispatch == PENNY_ROUND && disk.sweetTill == family.p.sweetTill && disk.bowlTill == family.p.bowlTill);
    }
    puts("PASS interrupted stake, credit, collection, shipment and discounted purchase with "
         "directory retry");
    // Faults at each kind of persistence boundary, including the gift.
    Save trail = {.hp = 100, .x = -24, .z = 23, .area = BLACKROOT};
    Save neighbor;
    assert(load(1, &neighbor) > 0 && !neighbor.listener && neighbor.latestNote == g.p.latestNote);
    assert(writeSave(2, &trail));
    unsigned follow = DRUM_TAPPED | CALL_PREFIX | WHITE_SKETCH;
    unsigned summit = follow | BAND_READ | (LAST_STOP << WALK_SHIFT);
    unsigned milestones[] = {DRUM_TAPPED | 1,
                             DRUM_TAPPED | 2,
                             DRUM_TAPPED | 3,
                             follow,
                             follow | (BAND_STOP << WALK_SHIFT),
                             summit,
                             summit | ROOT_FOUND | WINTER_WORD,
                             summit | ROOT_FOUND | WINTER_WORD | MOSS_GIFT};
    for (int k = 0; k < COUNT(milestones); k++) {
        Save before = trail;
        trail.listener = milestones[k];
        trail.tracked = Q_LISTENER;
        if (trail.listener & WHITE_SKETCH)
            trail.latestNote = LEAF_LISTENER + 1;
        if (trail.listener & MOSS_GIFT) {
            trail.outfit = MOSSCLOAK;
            trail.xp = 38;
        }
        assert(valid(&trail));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &trail) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.listener == before.listener && disk.xp == before.xp &&
                   disk.latestNote == before.latestNote && disk.outfit == before.outfit);
        }
        failure = DIRECTORY_SYNC;
        assert(!writeSave(2, &trail) && lastWriteIssue() == CARD_IO);
        failure = OK;
        assert(writeSave(2, &trail) && load(2, &disk) > 0 && disk.listener == trail.listener &&
               disk.xp == trail.xp && disk.latestNote == trail.latestNote &&
               disk.outfit == trail.outfit);
        assert(load(1, &disk) > 0 && !disk.listener && disk.latestNote == neighbor.latestNote &&
               disk.gold == 1 && disk.outfit == neighbor.outfit && disk.xp == neighbor.xp);
    }
    puts("PASS low, high, call, drawing, band, voice and Mosscloak through failed writes and "
         "retries");
    // Keep the listener and desk in the same snapshot. Both nonzero
    // records must round trip in numeric tag order, even on a retry.
    Save printed = trail;
    printed.flags |= BOSS | HATCH | PAID | DEED;
    printed.puzzle = 3;
    printed.watch = WATCH_RECORDS;
    printed.area = HOURWELL;
    printed.skyworks = v.skyworks | SAW_LOFT;
    printed.keeper =
        SAW_HERON | FREE_WINGS | HEARD_BARLEY | HEARD_THRONE | HEARD_BOTH | RAISED_WING;
    printed.x = 0;
    printed.z = -8;
    printed.tracked = Q_PRINTER;
    addPage(&printed.leads, Q_PRINTER);
    assert(writeSave(2, &printed));
    unsigned changes[] = {SAW_NURSERY, READ_PLANS, BORROWED_GLASS,      COAL_PRINT,
                          TIDE_PRINT,  SKY_MODEL,  2 << FAVORITE_SHIFT, RIDER_PRINT};
    for (int k = 0; k < COUNT(changes); k++) {
        Save previous = printed;
        printed.area = NIGHT_ROOM;
        printed.printer |= changes[k];
        if (changes[k] == SKY_MODEL)
            printed.xp += 45;
        if (favoriteSlide(&printed))
            printed.room.item[NIGHT_GLASS] = RIGHT_LEDGE;
        assert(valid(&printed));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &printed) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.printer == previous.printer &&
                   disk.xp == previous.xp &&
                   disk.room.item[NIGHT_GLASS] == previous.room.item[NIGHT_GLASS] &&
                   disk.listener == previous.listener && disk.area == previous.area);
        }
        assert(writeSave(2, &printed) && load(2, &disk) > 0 && disk.printer == printed.printer &&
               disk.listener == trail.listener &&
               disk.room.item[NIGHT_GLASS] == printed.room.item[NIGHT_GLASS]);
        assert(load(1, &disk) > 0 && !disk.printer && !disk.listener && disk.gold == 1);
    }
    puts("PASS shutter, press, slides, late picture and favorite through storage faults");
    Game take = {0};
    take.p = printed;
    take.p.area = EMBER_RISE;
    take.p.x = -5.41f;
    take.p.z = -14.91f;
    take.p.glass = 99;
    take.p.gold = 9998;
    assert(valid(&take.p) && nearest(&take) == CHIMNEY_SHELF && writeSave(2, &take.p));
    for (int stage = 0; stage < 3; stage++) {
        Save old = take.p;
        take.save = 0;
        interact(&take, CHIMNEY_SHELF);
        assert(take.save && take.p.glass == 99 && take.p.gold == (stage == 2 ? 9993 : 9999));
        assert(take.p.recovered[FIND_SOOT] == (stage == 0 ? 16 : stage == 1 ? 17 : 65));
        assert(findEmpty(&take.p, CHIMNEY_SHELF) == (stage == 2));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &take.p) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.recovered[FIND_SOOT] == old.recovered[FIND_SOOT] &&
                   disk.glass == old.glass && disk.gold == old.gold);
        }
        assert(writeSave(2, &take.p) && load(2, &disk) > 0 &&
               disk.recovered[FIND_SOOT] == take.p.recovered[FIND_SOOT] &&
               disk.glass == take.p.glass && disk.gold == take.p.gold);
        take.p = disk;
        take.save = 0;
        interact(&take, CHIMNEY_SHELF);
        assert(!take.save && take.p.glass == disk.glass && take.p.gold == disk.gold);
        if (!stage)
            take.p.glass--;
        if (stage == 1)
            take.p.gold -= 9;
        assert(writeSave(2, &take.p));
    }
    assert(load(1, &disk) > 0 && !disk.recovered[FIND_SOOT] && disk.gold == 1);
    take.p.recovered[FIND_SOOT] = 66;
    assert(!valid(&take.p));
    take.p.recovered[FIND_SOOT] = 80;
    assert(!valid(&take.p));
    take.p = printed;
    take.p.area = HOURWELL;
    take.p.gold = 5;
    take.p.keeper = (take.p.keeper & ~COURT_SIGNAL) | SOUND_HORN;
    interact(&take, FERRY_PURSE);
    assert(strstr(take.msg, "horn") && take.p.gold == 17 && findEmpty(&take.p, FERRY_PURSE));
    assert(writeSave(2, &take.p) && load(2, &disk) > 0 && disk.gold == 17 &&
           findEmpty(&disk, FERRY_PURSE));
    puts("PASS partial soot drawer, full pack, purse, second word, horn and isolated retries");
    // Commit each physical line, signed ticket, return and reward independently.
    // Leave the other travelers, including the copy of the Watch, untouched.
    resume(&take, (Save){.hp = 100, .area = BELLBOUGH, .x = 0, .z = 60, .knock = ENTERED_BOUGH});
    assert(writeSave(2, &take.p));
    Save beforeReward;
    for (int stage = 0; stage < 6; stage++) {
        Save old = take.p;
        if (stage == 5)
            beforeReward = old;
        take.save = 0;
        if (stage == 0) {
            assert(boughVisit(&take, TANSY) && (take.p.knock & MET_TANSY));
        } else if (stage == 3) {
            assert(!boughVisit(&take, HIGH_RELAY));
            for (int note = 0; note < 3; note++)
                switchInput(&take, (Cmd){.hit = RIGHT});
            switchInput(&take, (Cmd){.hit = A});
            assert((take.p.knock & TRIAL_NOTES) == TRIAL_NOTES);
        } else if (stage == 5) {
            assert(boughVisit(&take, TANSY) && take.p.xp == 58);
        } else {
            int board = stage == 4 ? ON_CROWN : stage - 1;
            assert(!boughVisit(&take, COPY_BELL + board));
            for (int n = 0; n < 12; n++) {
                take.board.cell = n;
                int turns = valveTurns(&take.p, board, n);
                while (turns-- > 0)
                    switchInput(&take, (Cmd){.hit = A});
            }
            switchInput(&take, (Cmd){.hit = X});
            if (board == ON_CROWN)
                switchInput(&take, (Cmd){.hit = A});
            assert(take.page == TALK);
        }
        assert(take.save && valid(&take.p) && old.knock != take.p.knock);
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &take.p) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.knock == old.knock && disk.xp == old.xp &&
                   !memcmp(disk.valves, old.valves, sizeof disk.valves));
        }
        assert(writeSave(2, &take.p) && load(2, &disk) > 0 && disk.knock == take.p.knock &&
               disk.xp == take.p.xp && !memcmp(disk.valves, take.p.valves, sizeof disk.valves));
        resume(&take, disk);
    }
    assert(boughVisit(&take, TANSY) && take.p.xp == 58 && !take.save &&
           completed(&take.p, Q_KNOCK));
    assert(load(1, &disk) > 0 && !disk.knock);
    puts("PASS Bellbough local lines, signed ticket, call and coil under six interrupted writes "
         "each");
    // Repeat the claim at the old XP boundary with the clock running.
    take.slot = 2;
    beforeReward.xp = FIRST_XP;
    beforeReward.here = 755;
    beforeReward.active = 450;
    assert(writeSave(2, &beforeReward));
    for (int i = FULL; i <= REMOUNT; i++) {
        assert(load(2, &disk) > 0 && disk.xp == FIRST_XP && disk.here == 755 && disk.active == 450);
        resume(&take, disk);
        visitFrame(&take, 650, true);
        assert(boughVisit(&take, TANSY) && take.save && take.p.xp == FIRST_XP + 58);
        failure = i;
        finishSave(&take);
        failure = OK;
        assert(take.card == expected[i] && !take.saved);
    }
    take.save = 3;
    finishSave(&take);
    assert(take.saved && load(2, &disk) > 0 && disk.here == 761 && disk.active == 456);
    resume(&take, disk);
    assert(boughVisit(&take, TANSY) && take.p.xp == FIRST_XP + 58 && !take.save);
    puts(
        "PASS a single Bellbough award and local time across failed writes and reload at 9,999 XP");
    // Owlhold. Each fact lands whole or not at all, and the owl is given once.
    resume(&take, (Save){.hp = 100, .area = BELLBOUGH, .x = 44, .z = 15.5f, .knock = ENTERED_BOUGH});
    assert(writeSave(2, &take.p));
    for (int stage = 0; stage < 8; stage++) {
        Save old = take.p;
        take.save = 0;
        if (stage == 0)
            assert(!holdVisit(&take, HOLD_DOOR) && take.p.area == OWLHOLD);
        else if (stage == 1)
            assert(holdVisit(&take, BROCK));
        else if (stage < 5) {
            assert(!holdVisit(&take, ROAD_TABLE) && take.page == LAMP_TABLE);
            take.road.lamps = roadAnswer(nightRoads + stage - 2);
            roadInput(&take, (Cmd){.hit = X});
            assert(roadsLit(&take.p) == stage - 1);
        } else if (stage == 5)
            assert(holdVisit(&take, WATCH_LOG));
        else if (stage == 6) {
            assert(!holdVisit(&take, ROAD_LAMP) && take.road.mode == CHOOSE_BLINK);
            roadInput(&take, (Cmd){.hit = A});
            assert(take.p.hold & SENT_GOODNIGHT);
        } else
            assert(holdVisit(&take, BROCK) && take.p.xp == 64);
        assert(take.save && valid(&take.p) && old.hold != take.p.hold);
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &take.p) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.hold == old.hold && disk.xp == old.xp &&
                   disk.area == old.area);
        }
        assert(writeSave(2, &take.p) && load(2, &disk) > 0 && disk.hold == take.p.hold &&
               disk.xp == take.p.xp && disk.area == take.p.area);
        resume(&take, disk);
    }
    assert(holdVisit(&take, BROCK) && take.p.xp == 64 && completed(&take.p, Q_LIGHT));
    puts("PASS Owlhold door, three roads, log, great lamp and owl under eight interrupted writes each");
    // The March. A stair, a signal, a name and a kept promise, whole or not at all.
    for (int stage = 0; stage < 11; stage++) {
        Save old = take.p;
        take.save = 0;
        if (stage == 0)
            assert(!marchVisit(&take, MARCH_DOOR) && take.p.area == MARCH);
        else if (stage == 1 || stage == 3 || stage == 5) {
            int board = stage / 2;
            assert(!marchVisit(&take, ROW_ROPES + board) && take.page == TIDE_ROPES);
            while (take.page == TIDE_ROPES) {
                int rope, way;
                assert(tideTip(tides + board, take.tide.state, &rope, &way) > 0);
                take.tide.rope = rope;
                tideInput(&take, (Cmd){.hit = way > 0 ? UP : DOWN});
            }
        } else if (stage == 2) {
            assert(!marchVisit(&take, SIGNAL_LAMP) && take.page == BLUE_SIGNAL);
            while (take.page == BLUE_SIGNAL) {
                int word = blinkWords[blinkRounds[take.blue.round]].reply;
                for (int i = 0; i < blinkCount(word); i++)
                    signalInput(&take, (Cmd){.hit = word >> i & 1 ? X : A});
                while (take.page == BLUE_SIGNAL && take.blue.wait)
                    signalInput(&take, (Cmd){0});
            }
        } else if (stage == 4 || stage == 9)
            assert(marchVisit(&take, SEDGE));
        else if (stage < 9)
            assert(marchVisit(&take, MARCH_BELL + stage - 6));
        else
            assert(sisterWord(&take) && take.p.xp == 64 + 72);
        assert(take.save && valid(&take.p) && old.march != take.p.march);
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            assert(!writeSave(2, &take.p) && lastWriteIssue() == expected[i]);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.march == old.march && disk.xp == old.xp &&
                   disk.area == old.area && disk.hold == old.hold);
        }
        assert(writeSave(2, &take.p) && load(2, &disk) > 0 && disk.march == take.p.march &&
               disk.xp == take.p.xp && disk.area == take.p.area && disk.pupDay == take.p.pupDay);
        resume(&take, disk);
    }
    assert(!sisterWord(&take) && take.p.xp == 136 && completed(&take.p, Q_WATERBELL));
    puts("PASS the March's doors, stairs, signal, bell and message under eleven interrupted writes "
         "each");
    // Work on the board. Whatever fails, the card holds the goods and no
    // pay, or the pay and no goods. The retry never pays a second time.
    Game work = {.slot = 2};
    resume(&work, (Save){.hp = 100, .x = -.07f, .z = 1, .tea = 2, .gold = 5, .herbs = 4});
    assert(writeSave(2, &work.p));
    for (int stage = 0; stage < 4; stage++) {
        assert(load(2, &disk) > 0);
        Save before = disk;
        resume(&work, disk);
        if (!stage)
            assert(acceptJob(&work, DELIVER));
        else if (stage == 1) {
            work.p.x = jobAt(MILL_HINGES)->stop[0].x;
            work.p.z = jobAt(MILL_HINGES)->stop[0].z;
            workStep(&work, (Cmd){0});
            assert(jobProgress(&work.p, DELIVER) == 1);
        } else if (stage == 2) {
            work.p.x = -.07f;
            work.p.z = 1;
            assert(acceptJob(&work, GATHER));
        } else
            assert(finishJob(&work, GATHER) && work.p.gold == 13 && work.p.herbs == 1);
        assert(work.save);
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            work.save = 1;
            finishSave(&work);
            assert(work.page == PAUSE && work.card == expected[i] && !work.saved);
            failure = OK;
            assert(load(2, &disk) > 0 && !memcmp(disk.jobs, before.jobs, sizeof disk.jobs) &&
                   disk.gold == before.gold && disk.herbs == before.herbs &&
                   disk.followWork == before.followWork);
        }
        // Paid in memory is paid. Pressing A again during the outage adds nothing.
        if (stage == 3)
            assert(!finishJob(&work, GATHER) && work.p.gold == 13);
        work.save = 3;
        finishSave(&work);
        assert(!work.card && load(2, &disk) > 0 &&
               !memcmp(disk.jobs, work.p.jobs, sizeof disk.jobs) && disk.gold == work.p.gold &&
               disk.herbs == work.p.herbs);
    }
    assert(disk.gold == 13 && disk.herbs == 1 && !heldJob(&disk, GATHER) &&
           offeredJob(&disk, GATHER) != COUGH_POT && jobProgress(&disk, DELIVER) == 1);
    resume(&work, disk);
    assert(!finishJob(&work, GATHER) && work.p.gold == 13);
    puts("PASS work accepted, carried and paid once under six interrupted writes each");
    // The lamp road. Every page of it, an animal, two catches and a warm pot.
    static const unsigned line[] = {READ_GAP, READ_POST, READ_BEND, READ_HALL, READ_ROW, READ_STAIR,
                                    FOUND_HOLT, BEEN_KIND | HUNG_LOW, JUNIOR};
    Save lampRoad = {.hp = 100, .knock = ENTERED_BOUGH, .hold = HOLD_BITS, .march = MARCH_BITS,
                     .marchSites = MARCH_SIGHTS, .area = OWLHOLD, .x = 3, .z = -6, .weapon = SWORD,
                     .flags = ARMED};
    assert(valid(&lampRoad));
    resume(&work, lampRoad);
    assert(writeSave(2, &work.p));
    for (int stage = 0; stage < COUNT(line) + 3; stage++) {
        assert(load(2, &disk) > 0);
        Save before = disk;
        if (stage < COUNT(line))
            work.p.tracks |= line[stage];
        else if (stage == COUNT(line)) {
            work.p.roadLife[LANTERN_OWL] = roadDistricts[LANTERN_OWL];
            work.p.marchCatch[0] = work.p.marchCatch[1] = 1;
            work.p.marchBest[0] = 29;
            work.p.marchBest[1] = 48;
            work.p.hushfins = work.p.eels = 1;
        } else if (stage == COUNT(line) + 1) {
            work.p.hushfins = work.p.eels = 0;
            work.p.soup = 1;
        } else
            work.p.outfit = WARDEN_SASH;
        assert(valid(&work.p));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            work.save = 1;
            finishSave(&work);
            assert(work.page == PAUSE && work.card == expected[i] && !work.saved);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.tracks == before.tracks && disk.outfit == before.outfit &&
                   disk.soup == before.soup && disk.hushfins == before.hushfins &&
                   !memcmp(disk.roadLife, before.roadLife, sizeof disk.roadLife) &&
                   !memcmp(disk.marchCatch, before.marchCatch, sizeof disk.marchCatch) &&
                   !memcmp(disk.marchBest, before.marchBest, sizeof disk.marchBest));
        }
        work.save = 3;
        finishSave(&work);
        assert(!work.card && load(2, &disk) > 0 && disk.tracks == work.p.tracks &&
               disk.outfit == work.p.outfit && disk.soup == work.p.soup && disk.eels == work.p.eels &&
               !memcmp(disk.roadLife, work.p.roadLife, sizeof disk.roadLife) &&
               !memcmp(disk.marchBest, work.p.marchBest, sizeof disk.marchBest));
    }
    puts("PASS five prints, the holt, a page, two catches, soup and a sash under six interrupted writes each");
    // Under the March. A door at a time, a choice, and then the low crypt.
    static const unsigned choirLine[] = {PAID_FARE, ENTERED_CHOIR, FIRST_LOCK, SECOND_LOCK, THIRD_LOCK,
                                         MET_WARDEN, SPARRED, RANG_WINDOWS, READ_WATERLIGHT, HEARD_ORDER,
                                         HEARD_BREATHER, ASKED_MARCH, ASKED_OSIER, BELL_STAYS, TOLD_JOSS};
    static const unsigned cryptLine[] = {READ_WARNING, ENTERED_CRYPT, SAW_SENTINEL, BEAT_SENTINEL,
                                         SAW_WISP | BEAT_WISP, READ_SHELF, EAST_HOARD, SAW_UNDERTOW,
                                         BEAT_UNDERTOW, TIDE_CLASP, READ_TIDES, WEST_HOARD, DREW_BOLT};
    for (int stage = 0; stage < COUNT(choirLine) + COUNT(cryptLine) + 1; stage++) {
        assert(load(2, &disk) > 0);
        Save before = disk;
        int deep = stage - COUNT(choirLine);
        if (deep < 0)
            work.p.choir |= choirLine[stage];
        else if (deep < COUNT(cryptLine)) {
            work.p.crypt |= cryptLine[deep];
            if (cryptLine[deep] == EAST_HOARD) {
                work.p.gold += 26;
                work.p.cordial++;
            }
        } else
            work.p.outfit = FERRY_COAT;
        assert(valid(&work.p));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            work.save = 1;
            finishSave(&work);
            assert(work.page == PAUSE && work.card == expected[i] && !work.saved);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.choir == before.choir && disk.crypt == before.crypt &&
                   disk.gold == before.gold && disk.cordial == before.cordial &&
                   disk.outfit == before.outfit);
        }
        work.save = 3;
        finishSave(&work);
        assert(!work.card && load(2, &disk) > 0 && disk.choir == work.p.choir &&
               disk.crypt == work.p.crypt && disk.gold == work.p.gold &&
               disk.cordial == work.p.cordial && disk.outfit == work.p.outfit);
    }
    assert(completed(&work.p, Q_KEEPER) && work.p.crypt == CRYPT_BITS);
    puts("PASS a choir, a choice, a crypt and a ferry coat under six interrupted writes each");
    // A lesson, two crossings, and every page of Briar Edge.
    static const unsigned coldLine[] = {FROST_KNOWN, MARCH_ICE, COURT_FIND};
    static const unsigned hedgeLine[] = {READ_RED_SIGN, ENTERED_BRIAR, READ_POST_BOOK, SAW_STRAW, BEAT_STRAW,
                                         SAW_HEDGEBACK | BEAT_HEDGEBACK, SAW_GLOAMCAP, BEAT_GLOAMCAP,
                                         STUMP_HOARD, CART_HOARD, SAW_OLD_HEDGE, BEAT_OLD_HEDGE, BRAMBLE_STEP};
    static const unsigned lateLine[] = {POND_ICE, ISLET_FIND, FROST_CRACK};
    work.p.knock |= MET_JOSS;
    work.save = 3;
    finishSave(&work);
    for (int stage = 0; stage < COUNT(coldLine) + COUNT(hedgeLine) + COUNT(lateLine); stage++) {
        assert(load(2, &disk) > 0);
        Save before = disk;
        int wood = stage - COUNT(coldLine), late = wood - COUNT(hedgeLine);
        if (wood < 0)
            work.p.frost |= coldLine[stage];
        else if (late < 0) {
            work.p.briar |= hedgeLine[wood];
            if (hedgeLine[wood] == CART_HOARD) {
                work.p.gold += 30;
                work.p.cordial++;
            }
        } else
            work.p.frost |= lateLine[late];
        assert(valid(&work.p));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            work.save = 1;
            finishSave(&work);
            assert(work.page == PAUSE && work.card == expected[i] && !work.saved);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.frost == before.frost && disk.briar == before.briar &&
                   disk.gold == before.gold && disk.cordial == before.cordial);
        }
        work.save = 3;
        finishSave(&work);
        assert(!work.card && load(2, &disk) > 0 && disk.frost == work.p.frost &&
               disk.briar == work.p.briar && disk.gold == work.p.gold && disk.cordial == work.p.cordial);
    }
    assert(work.p.frost == FROST_BITS && work.p.briar == BRIAR_BITS);
    puts("PASS Frost, two crossings and a hedge that sat down under six interrupted writes each");
    // Nine signs, three quarries, a king and everything Brock paid for them.
    static const unsigned wildLine[] = {READ_HUNTS, ENTERED_WILD, MET_THISTLE, WILD_SIGNS, WILD_SIGNS << 1, WILD_SIGNS << 2,
                                        SAW_QUARRY, BEAT_QUARRY, PAID_QUARRY, SLED_HOARD, 7 * WILD_SIGNS << SIGNS,
                                        SAW_QUARRY << LAMPWICK, BEAT_QUARRY << LAMPWICK, PAID_QUARRY << LAMPWICK,
                                        7 * WILD_SIGNS << 2 * SIGNS, SAW_QUARRY << LONG_TOM, BEAT_QUARRY << LONG_TOM,
                                        PAID_QUARRY << LONG_TOM};
    static const unsigned courtLine[] = {ENTERED_COURT, READ_KEEP_ORDER, SAW_KING, BEAT_KING, SENT_WORD, PAID_KING};
    for (int stage = 0; stage < COUNT(wildLine) + COUNT(courtLine); stage++) {
        assert(load(2, &disk) > 0);
        Save before = disk;
        int court = stage - COUNT(wildLine);
        if (court < 0)
            work.p.wild |= wildLine[stage];
        else
            work.p.court |= courtLine[court];
        if (court < 0 ? wildLine[stage] >= PAID_QUARRY && wildLine[stage] <= SLED_HOARD : courtLine[court] == PAID_KING)
            work.p.gold += 30;
        assert(valid(&work.p));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            work.save = 1;
            finishSave(&work);
            assert(work.page == PAUSE && work.card == expected[i] && !work.saved);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.wild == before.wild && disk.court == before.court &&
                   disk.gold == before.gold);
        }
        work.save = 3;
        finishSave(&work);
        assert(!work.card && load(2, &disk) > 0 && disk.wild == work.p.wild && disk.court == work.p.court &&
               disk.gold == work.p.gold);
    }
    assert(work.p.wild == WILD_BITS && work.p.court == COURT_BITS && wardenRank(&work.p) == WARDEN_CAPTAIN);
    puts("PASS three hunts, a deputy and one word under six interrupted writes each");
    // A key, five repairs, a full till and a copper. Coins and property always move together.
    static const unsigned innLine[] = {READ_SALE | MET_HETTIE | SAW_INN, OWN_INN | INN_SHELF, MENDED << MEND_STABLE, MENDED << MEND_HEARTH,
                                       MENDED << MEND_KITCHEN | INN_OPENED, HIRED_BRAM, HIRED_FIG, TEA_TODAY, INN_PAINT * 3u,
                                       READ_CELLAR, ENTERED_CELLAR, SAW_COPPER | BEAT_COPPER, CELLAR_HOARD, MENDED << MEND_ROOMS,
                                       MENDED << MEND_GARDEN, BLOOM_TODAY, 0, 0};
    work.p.gold = 700;
    work.save = 3;
    finishSave(&work);
    for (int stage = 0; stage < COUNT(innLine); stage++) {
        assert(load(2, &disk) > 0);
        Save before = disk;
        work.p.inn |= innLine[stage];
        if (stage == 1)
            followSpot(&work, MEND_STABLE_SITE);
        if (stage == 2) {
            assert(before.followRepair == MEND_STABLE + 1 && !safeProfile(&work).followRepair);
            work.pin = 0;
        }
        work.p.gold -= stage == 1 ? INN_PRICE : stage > 1 ? 12 : 0;
        if (stage == COUNT(innLine) - 2) {
            work.p.innTill = 40 * DAY_TICKS + 17;
            work.p.innLarder = 3 * DAY_TICKS;
        } else if (stage == COUNT(innLine) - 1) {
            work.p.innTill -= 40 * DAY_TICKS;
            work.p.gold += 52;
        }
        assert(valid(&work.p));
        for (int i = FULL; i <= REMOUNT; i++) {
            failure = i;
            work.save = 1;
            finishSave(&work);
            assert(work.page == PAUSE && work.card == expected[i] && !work.saved);
            failure = OK;
            assert(load(2, &disk) > 0 && disk.inn == before.inn && disk.innTill == before.innTill &&
                   disk.innLarder == before.innLarder && disk.gold == before.gold &&
                   disk.followArea == before.followArea && disk.followRepair == before.followRepair);
        }
        work.save = 3;
        finishSave(&work);
        assert(!work.card && load(2, &disk) > 0 && disk.inn == work.p.inn && disk.innTill == work.p.innTill &&
               disk.innLarder == work.p.innLarder && disk.gold == work.p.gold &&
               disk.followRepair == (stage == 1 ? MEND_STABLE + 1 : 0));
    }
    assert(mendedCount(&work.p) == REPAIRS && work.p.innTill == 17);
    puts("PASS a key, five repairs, a till and a copper under six interrupted writes each");
    failure = DIRECTORY_SYNC;
    g.save = 2;
    finishSave(&g);
    assert(g.page == PAUSE && !g.saved && g.card == CARD_IO);
    failure = OK;
    g.save = 2;
    finishSave(&g);
    assert(g.page == TITLE && g.card == CARD_OK && load(0, &disk) > 0 && disk.gold == g.p.gold);
    disk.hp = 0;
    assert(!writeSave(0, &disk) && lastWriteIssue() == CARD_STATE);
    puts("PASS read-only and full start, remount on write, directory sync, protected and rejected "
         "data, late retry");
    noticeWrites(expected);
    wheelWrites(expected);
    kitchenWrites(expected);
    stoveWrites(expected);
    panWrites(expected);
    cottageWrites(expected);
    prizeWrites(expected);
    schoolWrites(expected);
    forgeWrites(expected);
    fairWrites(expected);
    breadWrites(expected, false);
    breadWrites(expected, true);
    shipWrites(expected);
    rivalWrites();
    timedWrites();
    puts("PASS isolated profiles, ENOSPC, short write, fsync failure, denied rename, future "
         "schema, bad CRC");
}
