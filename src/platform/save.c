#include "savebounds.h"
#include "savetimes.h"
#include "memories.h"
#include "conversations.h"
#include "room.h"
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/file.h>
#include <sys/statvfs.h>
#include <unistd.h>
static int dir = -1;
static CardIssue issue;
// Someone may still be writing. See scribe.c
static void (*settle)(void);
void beforeStorage(void (*wait)(void)) {
    settle = wait;
}
static void clearDesk(void) {
    if (settle)
        settle();
}
static CardIssue fileProblem(int e) {
    switch (e) {
    case EROFS:
        return CARD_READ_ONLY;
    case ENOSPC:
    case EDQUOT:
        return CARD_FULL;
    case EACCES:
    case EPERM:
        return CARD_DENIED;
    default:
        return CARD_IO;
    }
}
// This check is advisory. The filesystem may change between a clean
// check and a rename. Test the result of every write as well.
CardIssue cardCheck(void) {
    struct statvfs v;
    if (dir < 0)
        return CARD_IO;
    if (fstatvfs(dir, &v))
        return fileProblem(errno);
    if (v.f_flag & ST_RDONLY)
        return CARD_READ_ONLY;
    if (!v.f_bavail && v.f_blocks)
        return CARD_FULL;
    return CARD_OK;
}
CardIssue lastWriteIssue(void) {
    return issue;
}
const char *cardReason(CardIssue cause) {
    switch (cause) {
    case CARD_READ_ONLY:
        return "Storage is read-only";
    case CARD_FULL:
        return "Storage is full";
    case CARD_DENIED:
        return "Save folder is locked";
    case CARD_PROTECTED:
        return "Save file protected";
    case CARD_STATE:
        return "Check the traveler";
    case CARD_IO:
        return "Storage check failed";
    default:
        return "";
    }
}
static int failed(CardIssue why) {
    issue = why;
    return -1;
}
static int diskFailure(int error) {
    // A FAT error may force a read-only remount during the operation.
    // Prefer that more useful fact to an undifferentiated I/O error.
    CardIssue state = cardCheck();
    return failed(state == CARD_OK ? fileProblem(error) : state);
}
#if defined(__APPLE__)
// An iOS scene can be discarded without exiting the process.
void appleStorageClose(void) {
    if (dir >= 0)
        close(dir);
    dir = -1;
    issue = CARD_OK;
}
#endif
bool storage(const char *path) {
    clearDesk();
    if (dir >= 0)
        close(dir);
    dir = -1;
    if (mkdir(path, 0700) && errno != EEXIST)
        return false;
    dir = open(path, O_RDONLY | O_DIRECTORY | O_NOFOLLOW);
    if (dir < 0 || flock(dir, LOCK_EX | LOCK_NB)) {
        if (dir >= 0)
            close(dir);
        dir = -1;
        return false;
    }
    return true;
}
// A blank pass stamp also protects an eastern position or an unvisited flag.
// Older builds reject an unknown domain record before choosing a bank to replace.
enum {
    REACH_SIGHTS = (1u << (LAUREL_POST - PASS_BOWL)) - 1,
    PASS_SIGHTS = (1u << ((NMARKS < FAR_MARKS ? NMARKS : FAR_MARKS) - LAUREL_POST)) - 1
};
static bool coastRecord(const Save *p) {
    return p->shore ||
           (p->area == FIELD && beforePass(p->x, p->z, 0) && !beforeSaltwake(p->x, p->z, 0));
}
static bool passRecord(const Save *p) {
    if (p->passRead || (p->area == FIELD && !beforePass(p->x, p->z, 0)))
        return true;
    for (int k = 0; k < MAP_FLAGS; k++) {
        MapFlag at = p->flagsOnMap[k];
        if (at.set && !beforePass(at.x, at.z, 0))
            return true;
    }
    return false;
}
static bool validFlags(const Save *p) {
    if ((unsigned)p->followFlag > MAP_FLAGS + 1)
        return false;
    for (int i = 0; i < MAP_FLAGS; ++i) {
        MapFlag at = p->flagsOnMap[i];
        if (!at.set) {
            if (p->followFlag == i + 1 || at.x || at.z)
                return false;
            continue;
        }
        if (!inCountry(at.x, at.z, 0))
            return false;
        for (int j = 0; j < i; j++) {
            MapFlag q = p->flagsOnMap[j];
            if (q.set && q.x == at.x && q.z == at.z)
                return false;
        }
    }
    return true;
}
static bool knownTailoring(Tailoring t) {
    return (unsigned)t.cut < BODY_CUTS && (unsigned)t.trim < THREAD_DYES &&
           (unsigned)t.streak < THREAD_DYES && (unsigned)t.sign < CLOAK_SIGNS;
}
bool valid(const Save *p) {
    if (p->followRepair) {
        unsigned job = p->followRepair - 1;
        if (job >= REPAIRS || !(p->inn & OWN_INN) || mended(p, job) ||
            p->followNotice || p->followFriend || p->followArea != sites[repairs[job].site].area + 1)
            return false;
    }
    if (p->guideChoice >= GUIDE_CHOICES || !validFriendTrail(p))
        return false;
    if (anyPages(withoutPages(p->leads, availableLeads(p))))
        return false;
    if (!knownTailoring(p->stitching) || !knowsSign(p, p->stitching.sign))
        return false;
    if (!validVisits(p) || !validFlags(p) || !validLayout(p) || !validPottery(p))
        return false;
    if ((p->boughSites & ~BOUGH_SIGHTS) || (p->shore & ~REACH_SIGHTS) ||
        (p->passRead & ~PASS_SIGHTS))
        return false;
    if ((unsigned)p->area >= AREAS || !validConversations(p) || !validCable(p) || !validTern(p) ||
        !validWind(p) || !validWatch(p) || !validSky(p) || !validKeeper(p) || !validPrinter(p) ||
        !validGully(p) || !validSecond(p) || !validThreads(p) || !validYear(p) || !validBand(p) || !validParlors(p) || !validTogether(p) || !validOsier(p) || !validSnowfair(p) || !validTeapot(p) || !validSea(p) || !validPlaytime(p) || !validTopsy(p) || !validUm(p) || !validSkyful(p) || !validNews(p) || !validHeard(p) || !validHop(p) || !validPost(p) || !validWarm(p) || !validKinds(p) || !validWinds(p) || !validPeak(p) || !validCross(p) || !validRoost(p) || !validNight(p) || !validCasebook(p) || !validMinute(p) || !validYard(p) || !validBraid(p) || !validCup(p) || !validCurtain(p) || !validSchool(p) || !validHammer(p) || !validThursday(p) || !validVoyage(p) || !validRain(p) || !validSands(p) || !validQuay(p) || !validFarstep(p) || !validSleeve(p) || !validSupper(p) || !validAshbank(p) || !validBellows(p) || !validDebt(p) || !validFurnace(p) || !validAudience(p) || !validPalace(p) || !validPractice(p) || !validWheel(p) || !validLid(p) || !validDrove(p) || !validConvoy(p) || !validParcels(p) || !validPicnic(p) || !validCrossing(p) || !validLights(p) || !validTurn(p) || !validLetters(p) || !validFolk(p) || !validTrove(p) || !validSkies(p) || !validPets(p) || !validSnug(p) || !validPot(p) || !validFish(p) || !validShow(p) || !validIsles(p) || !validFinds(p) || !validKnock(p) || !validHold(p) || !validMarch(p) || !validTracks(p) || !validChoir(p) || !validCrypt(p) || !validFrost(p) || !validBriar(p) || !validWild(p) || !validCourt(p) || !validInn(p) || !validEmber(p) || !validDeep(p) || !validCoast(p) || !validCity(p) || !validTable(p) || !validAgain(p) || !validHomes(p) || !validCottage(p) || !validCompany(p) || !validClub(p) || p->bells & ~FIRST_BELLS || p->moreBells & ~MORE_BELLS || !validCalls(p) || !validFarCalls(p) || !validWilds(p) || !validFinery(p) || (unsigned)p->followArea > AREAS ||
        (p->followArea && (p->followFlag || p->followPlace || p->followWork)) ||
        p->followNotice > SIDE_NOTICES || (p->followNotice && !p->followArea) || !validJobs(p) || !validName(p))
        return false;
#define CHECK(n, m)                                                                                \
    if ((unsigned)p->n > m)                                                                        \
        return false;
#define CHECK_XP(n, m) CHECK(n, MAX_XP)
    PROFILE_CORE(CHECK, CHECK_XP)
#undef CHECK_XP
#define CHECK_TAG(id, n, m) CHECK(n, m)
    PROGRESS(CHECK_TAG)
#undef CHECK_TAG
#undef CHECK
    if (p->here > TRAVEL_TIME_MAX || p->active > p->here)
        return false;
    if ((p->area == LEDGER || p->weights || p->ledger) && !(p->mill & COUNTED))
        return false;
    if (p->area == LEDGER && p->z > 7 && !(p->ledger & WEIGHED))
        return false;
    if ((p->ledger & WEIGHED) && (!(p->ledger & MET_NIM) || weight(p, 0) != 2 || weight(p, 1) != 3))
        return false;
    if ((p->ledger & KEYSTONE) && !(p->ledger & WEIGHED))
        return false;
    if (((p->badges || p->area == TRAINING) && !(p->flags & ARMED)) ||
        (p->bestBout && p->badges != GRADUATED))
        return false;
    for (int act = 0; act < ACTS; ++act) {
        bool won = bestTime(p, act) != 0;
        if ((won && p->badges != GRADUATED) || (!won && (p->rosettes & (1 << act))))
            return false;
    }
    if (!canWear(p, p->outfit) || !validMarks(p) || !validQuilt(p) || !roadValid(p) ||
        !worksValid(p) || !fleetValid(p) || !schoolValid(p) || !garlandValid(p) || !flockValid(p) ||
        !validCart(p) || !validAmber(p) || !validFreight(p) || !validNotes(p))
        return false;
    if (p->otherWing && !p->skyInk)
        return false;
    if ((p->petals && !p->secondFire) || (p->skyInk && p->petals != SUN_FLOWER))
        return false;
    if ((p->lanterns & ~p->windows) || (p->secondFire && (!p->wick || p->windows != EVERY_DOOR)))
        return false;
    if (!validRiver(p) || !winterValid(p) || !skyValid(p) || !validSignals(p))
        return false;
    if (p->tracked == Q_TOR && !p->hillside && !hasLead(p, Q_TOR))
        return false;
    if (p->nightlight && (!(p->hillside & p->nightlight) || (p->nightlight & (p->nightlight - 1))))
        return false;
    if (p->softStep && p->sketches != 15)
        return false;
    if (((p->sunhart & FED_ROWAN) && (!(p->sunhart & MET_AMA) || p->apples != 7)) ||
        ((p->sunhart & COURIER) && !(p->sunhart & FED_ROWAN)) ||
        (p->bestLap && !(p->sunhart & COURIER)) ||
        (p->riding == 1 && (!(p->sunhart & COURIER) || !outside(p->area))) ||
        (runningCourse(p->riding) && (p->area != WINDMERE || !(p->sunhart & FED_ROWAN))))
        return false;
    if (((p->tales & SCORE) && p->histories != 3) || ((p->tales & PIPES) && !(p->tales & SCORE)) ||
        (p->melody && !(p->tales & PIPES)) || ((p->tales & LETTER) && !(p->flags & FOUND)) ||
        ((p->tales & STRIDER) && (!(p->tales & LETTER) || (p->cleared & 3) != 3)))
        return false;
    if ((!(p->flags & REED) && (p->rabbitName || p->rabbitBond || (p->resting & 1))) ||
        (!(p->flags & HATCH) && (p->drakeName || p->drakeBond || (p->resting & 2))) ||
        (p->seals & RIVER_KEY && p->steps != RILL_COUNT) ||
        (p->seals & LIGHT_KEY && !traceLight(p->mirrors).lit) ||
        ((p->area >= HUSH && p->area <= ARCHIVE) && !(p->flags & OPEN)) ||
        (p->quick && !edible(p->quick)) || (p->weapon == MAUL && !p->maul) ||
        ((p->maul || p->upgrades || (p->flags & FORGED)) && !(p->flags & ARMED)))
        return false;
    return isfinite(p->x) && isfinite(p->z) && isfinite(p->yaw) && fabsf(p->yaw) < 7 &&
           !solid(p->area, p->x, p->z, .31f) && p->hp > 0 &&
           ((p->flags & ARMED) ? weapon(p->weapon) != NULL : !p->weapon) &&
           (!(p->flags & BOSS) || p->puzzle == 3) && (!(p->flags & HATCH) || (p->flags & BOSS)) &&
           (!(p->flags & PAID) || (p->flags & HATCH)) &&
           (!(p->flags & DEED) || (p->flags & PAID)) && (p->area != HOME || (p->flags & DEED));
}
// The high half of a tag selects a domain. Domain zero keeps the original
// values and their order. Others assign a stable 16-bit ID to each owner.
// Each entry still takes exactly eight bytes, so the length check works for
// every generation. The extra byte detects an oversized file on read.
enum {
    BANK_BYTES = CROWN_BANK_BYTES,
    CONTACT_DOMAIN = 1,
    BREAKFAST = 0x20001,
    WIRE = 0x20002,
    TERN_RUN = 0x20003,
    TEA_PAIR = 0x20004,
    BORROWERS = 0x20005,
    WIND_RECORD = 0x20007, // 0x20006 remains reserved by the future-data test
    SHADOW_RECORD = 0x20008,
    CART_RECORD = 0x20009,
    SKY_RECORD = 0x2000a,
    KEEPER_RECORD = 0x2000b,
    AMBER_RECORD = 0x2000c,
    REACH_RECORD = 0x30001,
    PASS_RECORD = 0x30003, // 0x30002 is reserved by the future-data fixture
    FLAG_BASE = 0x40001,
    FLAG_ACTIVE = 0x40010,
    LEAD_RECORD = 0x40011,
    VISITED_BASE = 0x40020,
    ROADS_BASE = 0x40022,
    PLACE_ACTIVE = 0x40030,
    SIGN_ROUTE = 0x40031,
    MORE_PLACES = 0x40040, // Visited, then signs, then inscriptions, from FAR_MARKS on. Up to 0x40045
    NEW_SEAM = 0x50001,
    WAGON_SEAM = 0x50002,
    ROOM_BASE = 0x60000,
    // Two old unknown-item fixtures (0x60010 and 0x60012) stay protected.
    FIRST_PAPER = 0x60013,
    BEDTIME_RECORD = 0x60040,
    SALT_SKETCH = 0x70001,
    TAILORING = 0x80001,
    PARTNERSHIP = 0x90001,
    DISPATCH = 0x90002,
    HABITATS = 0xa0001,
    BOOKMARK = 0xa0101,
    SMALL_WINGS = 0xa0201,
    LISTENER_RECORD = 0xa0301,
    ROAD_LIFE = 0xa0401,
    WILD_LIFE = 0xa0501,
    PRINTER_RECORD = 0xb0001,
    RECOVERED_BASE = 0xb0100,
    BOUGH_VISITS = 0xc0001,
    BOUGH_HISTORY = 0xc0002,
    VALVE_BASE = 0xc0100,
    JOBS_BASE = 0xd0001,
    NAME_BASE = 0xe0001,
    LEDGER_BASE = 0xe0101,
    HOLD_HISTORY = 0xf0001,
    MARCH_HISTORY = 0x100001,
    MARCH_VISITS = 0x100002,
    PUP_DAY = 0x100003,
    TRACK_HISTORY = 0x110001,
    MARCH_FISH = 0x110011, // Two catches: pack 7, best 7, landed 14.
    MARCH_LARDER = 0x110013,
    CHOIR_HISTORY = 0x120001,
    CRYPT_HISTORY = 0x130001,
    FROST_HISTORY = 0x140001,
    BRIAR_HISTORY = 0x150001,
    WILD_HISTORY = 0x160001,
    COURT_HISTORY = 0x170001,
    INN_DEED = 0x180001,
    INN_TILL = 0x190001,
    INN_LARDER = 0x1a0001,
    EMBER_HISTORY = 0x1b0001,
    DEEP_HISTORY = 0x1c0001,
    COAST_HISTORY = 0x1d0001,
    CITY_HISTORY = 0x1e0001,
    TABLE_HISTORY = 0x1f0001,
    AGAIN_HISTORY = 0x200001,
    TRUNK_HISTORY = 0x200002,
    FINERY_BOUGHT = 0x200003,
    HOMES_HISTORY = 0x200004,
    COTTAGE_HISTORY = 0x200005,
    COMPANY_HISTORY = 0x200006,
    CLUB_HISTORY = 0x200007, // Five words, see trades.h
    BELL_HISTORY = 0x20000c,
    CALL_HISTORY = 0x20000d,
    VISIT_HISTORY = 0x20000e,
    FRAME_HISTORY = 0x20000f,
    GULLY_HISTORY = 0x200010,
    ARMS_HISTORY = 0x200011,
    ODD_HISTORY = 0x200012,
    KEEPING_HISTORY = 0x200013,
    SKY_HISTORY = 0x200014,
    TUNES_HISTORY = 0x200015, // And the next one
    BOX_TUNE = 0x200017,
    PETS_HISTORY = 0x200018,
    POT_HISTORY = 0x200019,
    FISH_HISTORY = 0x20001a, // And five more words, for how long everybody was
    FISH_LENGTHS = 0x20001b,
    SHOW_HISTORY = 0x200020, // Ribbons, and then what's on the tables
    SHOW_NOTES = 0x200021,
    ISLE_HISTORY = 0x200022,
    NEWS_HISTORY = 0x200023, // And two more words
    FOLK_MET = 0x200026, // Four words, and four more for who you know well
    SPIED_HISTORY = 0x20002e,
    SNUG_HISTORY = 0x20002f, // And the next one, for what's been won at the table
    SECOND_HISTORY = 0x200031, // And the next one, for what's been written up
    THREAD_HISTORY = 0x200033,
    YEAR_HISTORY = 0x200034,
    BAND_HISTORY = 0x200035,
    PARLOR_HISTORY = 0x200036,
    TOGETHER_HISTORY = 0x200037,
    LAKE_HISTORY = 0x200038,
    MADE_HISTORY = 0x200039,
    FAIR_SCORES = 0x20003a,
    BELLS_AFTER = 0x20003b, // The thirty-third waybell, and on
    TUNES_AFTER = 0x20003c, // The sixty-fifth tune, and on
    POT_FLIGHTS = 0x20003d, // See teapot.h
    WAVE_HISTORY = 0x20003e, // See sea.h
    PLAYTIME = 0x20003f,     // See dawdle.h
    TOPSY_TURVY = 0x200040,  // See topsy.h
    TIP_OF_TONGUE = 0x200041, // See um.h
    HERE_I_COME = 0x200042,   // See skyful.h
    NINE_OF_US = 0x200043,    // And 44
    EVERYBODY_HEARD = 0x200045, // And 46, and 47. See heard.h
    FLYING_LESSONS = 0x200048,  // See hophill.h
    OLD_POST = 0x200051,       // See postroads.h
    WARM_WELCOME = 0x200052,   // See warmrock.h
    DRAGON_KINDS = 0x200058,   // See kinds.h
    WEATHER_ROUND = 0x200059,  // See winds.h
    PEAK_STORM = 0x20005a,     // See peak.h
    MORE_TUNES = 0x200053,     // The ninety-seventh tune, and on. Up to 0x200057
    MORE_FOLK_MET = 0x200049,  // The other four words, and the other four again. Up to 0x200050
    LAST_FOLK_MET = 0x20005b,  // Eight more words, and eight more again. Up to 0x20006a
    // 0x20006b is reserved by the 1.34 future-reader check.
    REED_RECORD = 0x20006c,
    GOOSE_BEST = 0x20006d,
    SHUTTLE_BEST = 0x20006e,
    // 0x20006f remains a future-format probe.
    DRAGON_STAY = 0x200070,
    DRAGON_ROOM = 0x200071,
    // Leave the 1.35 future-reader probe at 0x200072.
    NIGHT_DELIVERY = 0x200073,
    // 0x200074 is the future-reader probe from 1.36.
    RIVER_BOOK = 0x200075,
    // 0x200076 is the future-reader probe from 1.37.
    WEST_WINDOW = 0x200077,
    // Leave 0x200078 to the 1.38 future-reader probe.
    WEST_YARD = 0x200079,
    // 0x20007a is a future field to the west yard reader.
    FOX_THREAD = 0x20007b,
    // 0x20007c stays unknown to the 1.40 reader.
    THIRD_CUP = 0x20007d,
    // Keep the 1.41 future field probe at 0x20007e.
    HOUSE_LIGHTS = 0x20007f,
    // The Osier reader protects its unknown 0x200080 probe.
    LATER_XP = 0x200081,
    // Keep the probes at 82, 84 and 87 unassigned.
    WATER_SCHOOL = 0x200083,
    TIME_HERE = 0x200085,
    TIME_ACTIVE = 0x200086,
    // 0x200087 remains the clock reader's unknown-field probe.
    SECOND_HAMMER = 0x200088,
    SPARE_ROLL = 0x200089,
    FAIR_TICKET = 0x20008b, // 8a stays an unknown-field probe
    LONG_TABLE = 0x20008d, // Leave 8c for the next-field test
    FERRY_CHANNEL = 0x20008f, // Keep 8e for the historical next-field check
    GARDEN_MINUTE = 0x200091, // 90 stays unknown to the previous reader
    SLIP_ROLL = 0x200093, // 92 remains the future-field probe for the garden
    SMALL_TRACK = 0x200095, // 94 remains the unknown-field probe for Trestle
    PILOT_SLEEVE = 0x200097, // 96 stays unknown to the Farstep reader
    PEAR_TABLE = 0x200099, // 98 is the unknown-field fixture for Threads Together
    OVEN_POST = 0x20009b, // 9a detects unknown fields in Home by Supper
    COURIER_SCREEN = 0x20009d, // 9c is the unknown tag in the bakery test
    KILN_BILL = 0x20009f, // 9e stays the bad tag for the post road
    WORKS_RECORD = 0x2000a1, // a0 remains the newer tag for Kiln Yard
    ROYAL_ORDER = 0x2000a3, // a2 remains the newer tag for the works
    NOTICE_THREAD = 0x2000a5, // a4 remains the newer tag for Audience
    WINTER_CHARGE = 0x2000a7, // a6 remains the newer tag for notices
    WATCH_CHARGE = 0x2000a9, // a8 remains the newer tag for the palace
    WHITE_TRIP = 0x2000ab,
    LAST_TRIP = 0x2000ad,
    TRAVEL_GUIDE = 0x2000af, // leave ae unknown after the sled records
    FRIEND_THREAD = 0x2000b1, // b0 is the forward guide fixture
    CART_BILL = 0x2000b3, // b2 stays unknown after the friend pin
    HOT_BOWL = 0x2000b4,
    GATE_WHISTLE = 0x2000b5,
    SUPPER_FLAG = 0x2000b7,
    PARCEL_SLIP = 0x2000b8,
    MOUSE_FERRY = 0x2000b9,
    CARTS_THROUGH = 0x2000ba,
    TWO_WINDOWS = 0x2000bb,
    ROAD_CHART = 0x2000bc,
    MENU_BACK = 0x2000bd,
    INN_REPAIR = 0x2000bf, // be stays the unknown-field probe for the menu
    FISH_PURSE = 0x2000c1, // c0 is the repair reader probe
    CLUB_PURSE = 0x2000c2,
    FERRY_STAMP = 0x2000c4, // c3 stays unknown to the prize reader
    HUNT_PURSE = 0x2000c6, // c5 stays unknown to the ticket reader
    RIVAL_BOUTS = 0x2000c8, // c7 stays unknown to the hunt-book reader
    FINERY_WORN = 0x210001,
    AREA_FOLLOWED = 0x210002,
    SWEET_TILL = 0x210003,
    BOWL_TILL = 0x210004,
    BAKERY_TILL = 0x210005,
    TOAST_TILL = 0x210006,
    QUIET_TILL = 0x210007,
    COCOA_TILL = 0x210008,
    JOB_FOLLOWED = 1u << 18,
    EXTRA_PATCHES = (1u << (PATCHES - 18)) - 1
};
enum { FIRST_TUNES = 3, LATER_TUNES = TUNE_WORDS - FIRST_TUNES };
enum { FIRST_FOLK = 4, MORE_FOLK = 4, LAST_FOLK = FOLK_WORDS - FIRST_FOLK - MORE_FOLK, NEAR_WORDS = FAR_MARKS / 32, FAR_WORDS = MARK_WORDS - NEAR_WORDS };
typedef struct {
    unsigned char data[BANK_BYTES + 1];
    int i;
} Buf;
static void put(Buf *b, uint32_t u) {
    // A missed schema count must fail before touching either bank.
    if (b->i > BANK_BYTES - 4) {
        b->i = BANK_BYTES + 1;
        return;
    }
    for (int i = 0; i < 4; i++)
        b->data[b->i++] = u >> (i * 8);
}
static uint32_t get(Buf *b) {
    uint32_t u = 0;
    for (int i = 0; i < 4; i++)
        u |= (uint32_t)b->data[b->i++] << (i * 8);
    return u;
}
static uint32_t crc(Buf *b) {
    uint32_t c = ~0u;
    for (int j = 0; j < b->i; j++) {
        c ^= b->data[j];
        for (int i = 0; i < 8; i++)
            c = (c >> 1) ^ ((0u - (c & 1)) & 0xedb88320u);
    }
    return ~c;
}
// Optional, single-word chapters from the Long Table onwards. Keep tag
// numbers stable. The same list counts, reads and writes in wire order.
#define JOURNEY_WORDS(X)                                                                       \
    X(LONG_TABLE, passage, PASSAGE_BITS)                                                       \
    X(FERRY_CHANNEL, tallrain, RAIN_BITS)                                                      \
    X(GARDEN_MINUTE, sundrift, SANDS_BITS)                                                     \
    X(SLIP_ROLL, quay, QUAY_BITS)                                                              \
    X(SMALL_TRACK, farstep, STEP_BITS)                                                         \
    X(PILOT_SLEEVE, sleeve, SLEEVE_BITS)                                                       \
    X(PEAR_TABLE, pearYard, PEAR_BITS)                                                         \
    X(OVEN_POST, ashbank, ASHBANK_BITS)                                                        \
    X(COURIER_SCREEN, bellows, BELL_BITS)                                                      \
    X(KILN_BILL, debt, DEBT_BITS)                                                              \
    X(WORKS_RECORD, furnace, FURNACE_BITS)                                                     \
    X(ROYAL_ORDER, audience, AUDIENCE_BITS)                                                    \
    X(NOTICE_THREAD, followNotice, 0xff)                                                        \
    X(WINTER_CHARGE, palace, PALACE_BITS)                                                      \
    X(WATCH_CHARGE, watchfire, WATCH_RECORD)                                                   \
    X(WHITE_TRIP, whiteTrip, ROUTE_MASK)                                                       \
    X(LAST_TRIP, lastTrip, ROUTE_MASK)                                                         \
    X(TRAVEL_GUIDE, guideChoice, 7)                                                            \
    X(FRIEND_THREAD, followFriend, 0xff)                                                     \
    X(CART_BILL, wheel, HAUL_RECORD)                                                          \
    X(HOT_BOWL, lid, LID_RECORD) \
    X(GATE_WHISTLE, drove, DROVE_RECORD) \
    X(SUPPER_FLAG, convoy, DRIVER_MASK) \
    X(PARCEL_SLIP, parcels, ADDRESS_MASK) \
    X(MOUSE_FERRY, picnic, PICNIC_BITS) \
    X(CARTS_THROUGH, lateCart, AVIS_BITS) \
    X(TWO_WINDOWS, roadLamps, WINDOW_BITS) \
    X(ROAD_CHART, turn, TURN_BITS) \
    X(MENU_BACK, postscript, LETTER_BITS)                                                      \
    X(INN_REPAIR, followRepair, 7)                                                             \
    X(FISH_PURSE, fishPay, 127)                                                                \
    X(CLUB_PURSE, clubPay, 127)                                                               \
    X(FERRY_STAMP, ferryWalk, 0xfff)                                                          \
    X(HUNT_PURSE, huntPay, 511)                                                               \
    X(RIVAL_BOUTS, rival, RIVAL_BITS)
#define ONE(n, m) +1
#define PAIR(id, n, m) +2
enum {
    FORMAT = 29,
    DATA = 3 FIELDS(ONE),
    PREF = 0 SETS(ONE),
    // Count every optional pair, including unused words beyond today's
    // people and tune catalogues. The older one-off fields are checked
    // against the writer by tests/checkplan.py.
    SINGLE_TAGS = 119,
    // Names, March fish, club, tunes, nine friends, tills.
    FIXED_ARRAY_TAGS = 2 + 2 + 5 + 2 + 2 + 3,
    ARRAY_TAGS = CONTACTS + MAP_FLAGS + STORY_WORDS + 2 * NEAR_WORDS + 3 * FAR_WORDS +
        (WAGON_SEAM - NEW_SEAM + 1) + (FURNITURE_IDS - 1) + FIELD_PAGES / 2 + WING_PAGES +
        ROAD_PAGES + WILD_PAGES + FIND_WORDS + COUNT(((Save *)0)->valves) + JOB_SLOTS +
        LEDGER_LINES + FISH_WORDS + NEWS_WORDS + 2 * FOLK_WORDS + HEARD_WORDS + LATER_TUNES,
    TAGGED = SINGLE_TAGS + FIXED_ARRAY_TAGS + ARRAY_TAGS,
    MAX_DATA = DATA PROGRESS(PAIR) JOURNEY_WORDS(PAIR) + 2 * TAGGED,
    MAX_PREF = PREF PREFERENCES(PAIR)
};
#undef PAIR
#undef ONE
// Append-only item IDs. Never infer ownership from a shelf position.
static unsigned roomTag(int id) {
    if (id < SHEPHERD_TOY)
        return ROOM_BASE + id;
    if (id == SHEPHERD_TOY)
        return 0x60011;
    // 0x60010, 12, 14, 16 and 18 are historical future-reader probes.
    if (id == TOR_TREE)
        return FIRST_PAPER;
    if (id == BARLEY_BOX)
        return 0x60015;
    if (id == PENNY_LAMP)
        return 0x60017;
    // Keep the old 0x60027 unknown-piece fixture protected, too.
    return 0x60019 + (id - NIGHT_GLASS) + (id >= CRACKED_BELL);
}
_Static_assert(FIELD_PAGES % 2 == 0 && HABITATS + FIELD_PAGES / 2 <= BOOKMARK,
               "Allocate sighting pairs");
_Static_assert(PATCHES <= 26 && PATCHES % 2 == 0, "Add another matched pair of quilt records");
// Extra words live in separate, permanent runs. Growing a run in the middle
// would reassign old "known" tags to "met" or old roads to visited places.
_Static_assert(CHAIR_BIT == 75 && OUT_BIT == 75 && SUPPER_BIT == 84,
               "Reserve separate words for more news or outings. Keep historical bits in place.");
_Static_assert(NEWS_HISTORY + NEWS_WORDS <= FOLK_MET && EVERYBODY_HEARD + HEARD_WORDS <= 0x200048,
               "Do not run into the next set of story tags");
_Static_assert(FERRY_WALK <= 0xfff, "Grow the travel stamp before changing the clock");
_Static_assert(LAST_FOLK_MET + 2 * LAST_FOLK < REED_RECORD && SHUTTLE_BEST < DRAGON_STAY && DRAGON_STAY < DRAGON_ROOM && DRAGON_ROOM < NIGHT_DELIVERY && NIGHT_DELIVERY < RIVER_BOOK && RIVER_BOOK < WEST_WINDOW && WEST_WINDOW < WEST_YARD && WEST_YARD < FOX_THREAD && FOX_THREAD < THIRD_CUP && THIRD_CUP < HOUSE_LIGHTS && HOUSE_LIGHTS < LATER_XP && LATER_XP < WATER_SCHOOL && WATER_SCHOOL < TIME_HERE && TIME_HERE < TIME_ACTIVE && TIME_ACTIVE < SECOND_HAMMER && SECOND_HAMMER < SPARE_ROLL && SPARE_ROLL < FAIR_TICKET && FAIR_TICKET < LONG_TABLE && LONG_TABLE < FERRY_CHANNEL && FERRY_CHANNEL < GARDEN_MINUTE && GARDEN_MINUTE < SLIP_ROLL && SLIP_ROLL < SMALL_TRACK && SMALL_TRACK < PILOT_SLEEVE && PILOT_SLEEVE < PEAR_TABLE && PEAR_TABLE < OVEN_POST && OVEN_POST < COURIER_SCREEN && COURIER_SCREEN < KILN_BILL && KILN_BILL < WORKS_RECORD && WORKS_RECORD < ROYAL_ORDER && ROYAL_ORDER < NOTICE_THREAD && NOTICE_THREAD < WINTER_CHARGE && WINTER_CHARGE < WATCH_CHARGE && WATCH_CHARGE < WHITE_TRIP && WHITE_TRIP < LAST_TRIP && LAST_TRIP < TRAVEL_GUIDE && TRAVEL_GUIDE < FRIEND_THREAD && FRIEND_THREAD < CART_BILL && CART_BILL < HOT_BOWL && HOT_BOWL < GATE_WHISTLE && GATE_WHISTLE < SUPPER_FLAG && SUPPER_FLAG < PARCEL_SLIP && PARCEL_SLIP < MOUSE_FERRY && MOUSE_FERRY < CARTS_THROUGH && CARTS_THROUGH < TWO_WINDOWS && TWO_WINDOWS < ROAD_CHART && ROAD_CHART < MENU_BACK && MENU_BACK < INN_REPAIR && INN_REPAIR < FISH_PURSE && FISH_PURSE < CLUB_PURSE && CLUB_PURSE < FERRY_STAMP && FERRY_STAMP < HUNT_PURSE && HUNT_PURSE < RIVAL_BOUTS && RIVAL_BOUTS < FINERY_WORN,
               "Leave room for the 1.34 probe and the two courses");
_Static_assert(FIRST_FOLK == 4 && MORE_FOLK == 4 && LAST_FOLK == 8,
               "Allocate a fresh pair of people ranges after 512");
_Static_assert(NEAR_WORDS == 2 && FAR_MARKS == 64 && FAR_WORDS == 2,
               "Allocate a new map range after 128");
_Static_assert(FIRST_TUNES == 3 && LATER_TUNES <= 5, "Add a new tune range after 256");
_Static_assert(LEAD_RECORD + STORY_WORDS <= VISITED_BASE, "Reserve additional lead tags");
_Static_assert(0x60019 + FURNITURE_IDS - NIGHT_GLASS + 1 <= BEDTIME_RECORD,
               "Reserve a new tag range before this one is full");
_Static_assert((MAX_DATA + 5) * 4 <= BANK_BYTES && (MAX_PREF + 5) * 4 <= BANK_BYTES &&
                   sizeof(float) == 4,
               "record size");
// The longest a save can get, and the longest it's allowed to. See tests/headroom.c
int longestSave(void) {
    return (MAX_DATA + 5) * 4;
}
int saveRoom(void) {
    return BANK_BYTES;
}
int storyRoom(void) {
    return STORIES_PER_WORD * (VISITED_BASE - LEAD_RECORD);
}
typedef struct {
    Save p;
    Settings s;
    uint32_t rev;
    char name[32];
    int status;
    bool moved;
} Record;
// The first ID outside each release's vocabulary. A later journal can
// place a page before its visible neighbors without changing its saved ID.
static bool futureField(uint32_t version, uint32_t tag, uint32_t value) {
    static const struct {
        unsigned since, field, story;
    } revisions[] = {{19, 229, Q_VANISHED},
                     {20, 230, Q_WORKS},
                     {21, 232, Q_FLEET},
                     {22, 233, Q_WINDOW},
                     {24, 235, Q_WINDOW},
                     {25, 236, Q_GARLAND},
                     {26, 239, Q_SHEEP},
                     {27, 240, Q_SHEEP},
                     {28, 244, Q_TABLE},
                     {29, 245, Q_TABLE}};
    if (version < 23 && tag >= 215 && tag <= 217 && value > 16383)
        return true;
    for (int i = 0; i < COUNT(revisions); ++i)
        if (version < revisions[i].since)
            return tag >= revisions[i].field || (tag == 111 && value >= revisions[i].story);
    return tag == 111 && value >= QUEST_COUNT;
}

// -2 protects incompatible or inaccessible data. -1 permits recovery only
// if there is another validated bank. Integrity is checked before migration.
static int decode(Record *r, int slot, Buf *b, int n) {
    if (n < 16 || get(b) != 0x4e574144u)
        return -1;
    uint32_t version = get(b);
    if (!version || version > FORMAT)
        return -2;
    int base = 4 * (5 + (slot == 3 ? PREF : DATA));
    if (n > BANK_BYTES)
        return -2;
    if (n < base || (n - base) % 8 || (version == 1 && n != base) ||
        get(b) != (unsigned)slot)
        return -1;
    r->rev = get(b);
    b->i = n - 4;
    uint32_t sum = crc(b);
    if (!r->rev || get(b) != sum)
        return -1;
    b->i = 16;
    if (slot == 3) {
#define READ(n, m)                                                                                 \
    {                                                                                              \
        uint32_t v = get(b);                                                                       \
        if (v > m)                                                                                 \
            return -1;                                                                             \
        r->s.n = (int)v;                                                                           \
    }
        SETS(READ)
#undef READ
    } else {
#define READ(n, m)                                                                                 \
    {                                                                                              \
        uint32_t v = get(b);                                                                       \
        if (v > m)                                                                                 \
            return -1;                                                                             \
        r->p.n = (int)v;                                                                           \
    }
        FIELDS(READ)
#undef READ
        if ((version < 3 && r->p.area > HOME) || (version <= 4 && r->p.area > ARCHIVE))
            return -1;
        if (r->p.area >= AREAS || (version < 29 && r->p.area >= GREAT_HALL) ||
            (version < 24 && r->p.area >= SCHOOLROOM) || (version < 20 && r->p.area >= PUMP_HALL))
            return -2;
        float *v[] = {&r->p.x, &r->p.z, &r->p.yaw};
        for (int i = 0; i < 3; i++) {
            uint32_t u = get(b);
            memcpy(v[i], &u, 4);
        }
    }
    bool hasCoast = false, hasPass = false;
    unsigned prev = 0;
    while (b->i < n - 4) {
        uint32_t tag = get(b), value = get(b);
        if (tag <= prev)
            return -1;
        prev = tag;
        if (tag >> 16) {
            if (slot == 3 || version < 29)
                return -2;
            if (tag >= HABITATS && tag < HABITATS + FIELD_PAGES / 2) {
                if ((value & 0x80008000u) || (value & LOCALE_BITS) >= LOCATIONS ||
                    ((value >> 16) & LOCALE_BITS) >= LOCATIONS)
                    return -2;
                if (!value)
                    return -1;
                int k = 2 * (tag - HABITATS);
                r->p.observations[k] = (uint16_t)value;
                r->p.observations[k + 1] = (uint16_t)(value >> 16);
                continue;
            }
            if (tag >= SMALL_WINGS && tag < SMALL_WINGS + WING_PAGES) {
                if (value > 0x7fff || (value & LOCALE_BITS) >= LOCATIONS)
                    return -2;
                if (!value)
                    return -1;
                r->p.wings[tag - SMALL_WINGS] = (uint16_t)value;
                continue;
            }
            if (tag >= ROAD_LIFE && tag < ROAD_LIFE + ROAD_PAGES) {
                if (value > 0x7fff || (value & LOCALE_BITS) >= LOCATIONS)
                    return -2;
                if (!value)
                    return -1;
                r->p.roadLife[tag - ROAD_LIFE] = (uint16_t)value;
                continue;
            }
            if (tag >= WILD_LIFE && tag < WILD_LIFE + WILD_PAGES) {
                if (value > 0x7fff || (value & LOCALE_BITS) >= LOCATIONS)
                    return -2;
                if (!value)
                    return -1;
                r->p.wildLife[tag - WILD_LIFE] = (uint16_t)value;
                continue;
            }
            if (tag == GULLY_HISTORY) {
                if (value & ~(unsigned)GULLY_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.gully = value;
                continue;
            }
            if (tag >= ARMS_HISTORY && tag <= KEEPING_HISTORY) {
                static const unsigned bits[] = {ARMS_BITS, ODD_BITS, SET_BITS};
                if (value & ~bits[tag - ARMS_HISTORY])
                    return -2;
                if (!value)
                    return -1;
                *(tag == ARMS_HISTORY ? &r->p.arms : tag == ODD_HISTORY ? &r->p.oddities : &r->p.keeping) = value;
                continue;
            }
            if (tag >= SKY_HISTORY && tag <= BOX_TUNE) {
                bool newer = tag == SKY_HISTORY ? value & ~(unsigned)SKIES_BITS : tag == BOX_TUNE && value > THEMES;
                if (newer)
                    return -2;
                if (!value)
                    return -1;
                if (tag == SKY_HISTORY)
                    r->p.skies = value;
                else if (tag == BOX_TUNE)
                    r->p.boxTune = (int)value;
                else
                    r->p.heardTunes[tag - TUNES_HISTORY] = value;
                continue;
            }
            if (tag == POT_HISTORY) {
                if (value & ~(unsigned)SUPPER_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.pot = value;
                continue;
            }
            if (tag >= NEWS_HISTORY && tag < NEWS_HISTORY + NEWS_WORDS) {
                int word = tag - NEWS_HISTORY;
                if (value & ~catalogueMask(NEWS_LAST, word))
                    return -2;
                if (!value)
                    return -1;
                r->p.news[word] = value;
                continue;
            }
            if (tag >= MORE_TUNES && tag < MORE_TUNES + LATER_TUNES) {
                const int word = FIRST_TUNES + tag - MORE_TUNES;
                if (!tunesWritten(word, value))
                    return -2;
                if (!value)
                    return -1;
                r->p.heardTunes[word] = value;
                continue;
            }
            if ((tag >= FOLK_MET && tag < FOLK_MET + 2 * FIRST_FOLK) || (tag >= MORE_FOLK_MET && tag < MORE_FOLK_MET + 2 * MORE_FOLK) ||
                (tag >= LAST_FOLK_MET && tag < LAST_FOLK_MET + 2 * LAST_FOLK)) {
                const bool last = tag >= LAST_FOLK_MET, more = !last && tag >= MORE_FOLK_MET;
                const int k = tag - (last ? LAST_FOLK_MET : more ? MORE_FOLK_MET : FOLK_MET), each = last ? LAST_FOLK : more ? MORE_FOLK : FIRST_FOLK;
                const int word = k % each + (last ? FIRST_FOLK + MORE_FOLK : more ? FIRST_FOLK : 0);
                if (value & ~catalogueMask(FOLK_PAGES, word)) // Somebody who hasn't moved in yet
                    return -2;
                if (!value)
                    return -1;
                (k < each ? r->p.folkMet : r->p.folkKnown)[word] = value;
                continue;
            }
            if (tag == SPIED_HISTORY) {
                if (value & ~(unsigned)ALL_SPIED)
                    return -2;
                if (!value)
                    return -1;
                r->p.spied = value;
                continue;
            }
            if (tag == SECOND_HISTORY || tag == SECOND_HISTORY + 1) {
                if (value & ~(tag == SECOND_HISTORY ? (unsigned)SECOND_BITS : (unsigned)THANKS_BITS))
                    return -2;
                if (!value)
                    return -1;
                *(tag == SECOND_HISTORY ? &r->p.second : &r->p.thanks) = value;
                continue;
            }
            if (tag == THREAD_HISTORY) {
                if (value & ~(unsigned)THREAD_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.threads = value;
                continue;
            }
            if (tag == PARLOR_HISTORY) {
                if (value & ~(unsigned)PARLORS_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.parlors = value;
                continue;
            }
            if (tag == BELLS_AFTER || tag == TUNES_AFTER) {
                if (tag == BELLS_AFTER ? value & ~MORE_BELLS : !tunesWritten(2, value))
                    return -2;
                if (!value)
                    return -1;
                if (tag == BELLS_AFTER)
                    r->p.moreBells = value;
                else
                    r->p.heardTunes[2] = value;
                continue;
            }
            if (tag == HERE_I_COME) {
                if (value & ~(unsigned)SKYFUL_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.skyful = value;
                continue;
            }
            if (tag == NINE_OF_US || tag == NINE_OF_US + 1) {
                if (value >> (tag == NINE_OF_US ? 30 : 28))
                    return -2;
                if (!value)
                    return -1;
                r->p.us[tag - NINE_OF_US] = value;
                continue;
            }
            if (tag >= EVERYBODY_HEARD && tag < EVERYBODY_HEARD + HEARD_WORDS) {
                if (value & ~catalogueMask(HEARD_LAST, tag - EVERYBODY_HEARD))
                    return -2;
                if (!value)
                    return -1;
                r->p.heard[tag - EVERYBODY_HEARD] = value;
                continue;
            }
#define READ_JOURNEY(id, field, mask)                                                          \
            if (tag == id) {                                                                   \
                if (value & ~(unsigned)(mask))                                                 \
                    return -2;                                                                 \
                if (!value)                                                                    \
                    return -1;                                                                 \
                r->p.field = value;                                                            \
                continue;                                                                      \
            }
            if (tag == NOTICE_THREAD && value > SIDE_NOTICES)
                return -2;
            if (tag == TRAVEL_GUIDE && value >= GUIDE_CHOICES)
                return -2;
            if (tag == FRIEND_THREAD && value > ALL_PETS)
                return -2;
            if (tag == FERRY_STAMP && value > FERRY_WALK)
                return -2;
            JOURNEY_WORDS(READ_JOURNEY)
#undef READ_JOURNEY
            if (tag == FAIR_TICKET) {
                if (value & ~(unsigned)THURSDAY_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.thursday = value;
                continue;
            }
            if (tag == SECOND_HAMMER || tag == SPARE_ROLL) {
                if (value & ~(unsigned)(tag == SECOND_HAMMER ? WORK_BITS : ROLL_MASK))
                    return -2;
                if (!value)
                    return -1;
                if (tag == SECOND_HAMMER)
                    r->p.hammer = value;
                else
                    r->p.spare = value;
                continue;
            }
            if (tag == WATER_SCHOOL) {
                if (!value)
                    return -1;
                if (value & ~SCHOOL_MASK)
                    return -2;
                r->p.school = value;
                continue;
            }
            if (tag == TIME_HERE || tag == TIME_ACTIVE) {
                if (value > TRAVEL_TIME_MAX)
                    return -2;
                if (!value || (tag == TIME_ACTIVE && value > r->p.here))
                    return -1;
                if (tag == TIME_HERE)
                    r->p.here = value;
                else
                    r->p.active = value;
                continue;
            }
            if (tag == LATER_XP) {
                // A future build may support more experience. Protect
                // that record even if the other bank can be opened.
                if (value > MAX_XP - FIRST_XP)
                    return -2;
                if (!value || r->p.xp != FIRST_XP)
                    return -1;
                r->p.xp += (int)value;
                continue;
            }
            if (tag == HOUSE_LIGHTS) {
                if (!value)
                    return -1;
                if (value & ~THEATER_MASK)
                    return -2;
                r->p.curtain = value;
                continue;
            }
            if (tag == THIRD_CUP) {
                if (!value)
                    return -1;
                if (value & ~CUP_MASK)
                    return -2;
                r->p.thirdCup = value;
                continue;
            }
            if (tag == FOX_THREAD) {
                if (!value)
                    return -1;
                if (value & ~BRAID_MASK)
                    return -2;
                r->p.braid = value;
                continue;
            }
            if (tag == WEST_YARD) {
                if (!value)
                    return -1;
                if (value & ~YARD_MASK)
                    return -2;
                r->p.trials = value;
                continue;
            }
            if (tag == WEST_WINDOW) {
                if (!value)
                    return -1;
                if (value & ~MINUTE_MASK)
                    return -2;
                r->p.minuteCase = value;
                continue;
            }
            if (tag == RIVER_BOOK) {
                if (!value)
                    return -1;
                if (value & ~CASE_MASK)
                    return -2;
                r->p.riverCase = value;
                continue;
            }
            if (tag == NIGHT_DELIVERY) {
                if (!value)
                    return -1;
                if (value & ~NIGHT_MASK)
                    return -2;
                r->p.night = value;
                continue;
            }
            if (tag == DRAGON_STAY || tag == DRAGON_ROOM) {
                if (!value)
                    return -1;
                if (value & ~(unsigned)(tag == DRAGON_STAY ? ROOST_MASK : ROOST_ROOM_MASK))
                    return -2;
                if (tag == DRAGON_STAY)
                    r->p.roost = value;
                else
                    r->p.roostRoom = value;
                continue;
            }
            if (tag == REED_RECORD || tag == GOOSE_BEST || tag == SHUTTLE_BEST) {
                if (!value)
                    return -1;
                if (value > (tag == REED_RECORD ? LOFT_BITS : BEST_LIMIT))
                    return -2;
                if (tag == REED_RECORD)
                    r->p.loft = value;
                else if (tag == GOOSE_BEST)
                    r->p.gooseTime = value;
                else
                    r->p.shuttleTime = value;
                continue;
            }
            if (tag == PEAK_STORM) {
                if (value & ~(unsigned)PEAK_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.peak = value;
                continue;
            }
            if (tag == WEATHER_ROUND) {
                if (value & ~(unsigned)WIND_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.winds = value;
                continue;
            }
            if (tag == DRAGON_KINDS) {
                if (value & ~(unsigned)KIND_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.kinds = value;
                continue;
            }
            if (tag == WARM_WELCOME) {
                if (value & ~(unsigned)WARM_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.warm = value;
                continue;
            }
            if (tag == OLD_POST) {
                if (value & ~(unsigned)POST_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.post = value;
                continue;
            }
            if (tag == FLYING_LESSONS) {
                if (value & ~(unsigned)HOP_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.hop = value;
                continue;
            }
            if (tag == TIP_OF_TONGUE) {
                if (value & ~(unsigned)UM_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.um = value;
                continue;
            }
            if (tag == TOPSY_TURVY) {
                if (value & ~(unsigned)TOPSY_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.topsy = value;
                continue;
            }
            if (tag == PLAYTIME) {
                if (value & ~(unsigned)PLAYTIME_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.playtime = value;
                continue;
            }
            if (tag == WAVE_HISTORY) {
                if (value & ~(unsigned)WAVE_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.wave = value;
                continue;
            }
            if (tag == POT_FLIGHTS) {
                if (value & ~(unsigned)TEAPOT_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.teapot = value;
                continue;
            }
            if (tag == MADE_HISTORY) {
                if (value >> 31)
                    return -2;
                if (!value)
                    return -1;
                r->p.made = value;
                continue;
            }
            if (tag == FAIR_SCORES) {
                if (value >> 15)
                    return -2;
                if (!value || !validFairBest(value))
                    return -1;
                r->p.fairBest = value;
                continue;
            }
            if (tag == LAKE_HISTORY) {
                if (value & ~(unsigned)OSIER_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.lake = value;
                continue;
            }
            if (tag == TOGETHER_HISTORY) {
                if (value & ~(unsigned)TOGETHER_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.together = value;
                continue;
            }
            if (tag == BAND_HISTORY) {
                if (value & ~(unsigned)BAND_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.band = value;
                continue;
            }
            if (tag == YEAR_HISTORY) {
                if (value & ~(unsigned)YEAR_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.year = value;
                continue;
            }
            if (tag == SNUG_HISTORY || tag == SNUG_HISTORY + 1) {
                if (value & ~(tag == SNUG_HISTORY ? (unsigned)SNUG_BITS : (unsigned)GAMES_BITS))
                    return -2;
                if (!value)
                    return -1;
                *(tag == SNUG_HISTORY ? &r->p.snug : &r->p.games) = value;
                continue;
            }
            if (tag == ISLE_HISTORY) {
                if (value & ~(unsigned)ISLES_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.isles = value;
                continue;
            }
            if (tag == SHOW_HISTORY || tag == SHOW_NOTES) {
                bool notes = tag == SHOW_NOTES;
                if (value & ~(unsigned)(notes ? SHOWBOOK_BITS : SHOW_BITS))
                    return -2;
                if (!value)
                    return -1;
                *(notes ? &r->p.showbook : &r->p.show) = value;
                continue;
            }
            if (tag == FISH_HISTORY) {
                if (value & ~(unsigned)FATHOM_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.tackle = value;
                continue;
            }
            if (tag >= FISH_LENGTHS && tag < FISH_LENGTHS + FISH_WORDS) {
                int k = tag - FISH_LENGTHS;
                if (value >> (k == NEW_FISH / 4 ? NEW_FISH % 4 * 7 : 28))
                    return -2;
                if (!value)
                    return -1;
                r->p.shoal[k] = value;
                continue;
            }
            if (tag == PETS_HISTORY) {
                if (value & ~(unsigned)PETS_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.pets = value;
                continue;
            }
            if (tag == FRAME_HISTORY) {
                if (value & ~(unsigned)FRAMES_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.frames = value;
                continue;
            }
            if (tag == TRACK_HISTORY) {
                if (value & ~(unsigned)TRACK_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.tracks = value;
                continue;
            }
            if (tag == FROST_HISTORY || tag == BRIAR_HISTORY) {
                bool cold = tag == FROST_HISTORY;
                if (value & ~(unsigned)(cold ? FROST_BITS : BRIAR_BITS))
                    return -2;
                if (!value)
                    return -1;
                *(cold ? &r->p.frost : &r->p.briar) = value;
                continue;
            }
            if (tag == INN_DEED) {
                if (value & ~(unsigned)INN_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.inn = value;
                continue;
            }
            if (tag == EMBER_HISTORY) {
                if (value & ~(unsigned)EMBER_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.ember = value;
                continue;
            }
            if (tag == DEEP_HISTORY) {
                if (value & ~(unsigned)DEEP_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.deep = value;
                continue;
            }
            if (tag == CITY_HISTORY) {
                if (value & ~(unsigned)CITY_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.city = value;
                continue;
            }
            if (tag == TABLE_HISTORY) {
                if (value & ~(unsigned)TABLE_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.table = value;
                continue;
            }
            if (tag == HOMES_HISTORY) {
                if (value & ~(unsigned)HOMES_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.homes = value;
                continue;
            }
            if (tag >= CLUB_HISTORY && tag < CLUB_HISTORY + 5) {
                static const unsigned known[5] = {CLUB_BITS, PATCH_BITS, FINDS_BITS, BARROW_BITS, SPOOR_BITS};
                unsigned *const word[5] = {&r->p.club, &r->p.patch, &r->p.finds, &r->p.barrow, &r->p.spoor};
                int k = tag - CLUB_HISTORY;
                if (value & ~known[k])
                    return -2;
                if (!value)
                    return -1;
                *word[k] = value;
                continue;
            }
            if (tag == BELL_HISTORY) {
                if (value & ~FIRST_BELLS)
                    return -2;
                if (!value)
                    return -1;
                r->p.bells = value;
                continue;
            }
            if (tag == CALL_HISTORY) {
                if (value & ~(unsigned)CALLS_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.calls = value;
                continue;
            }
            if (tag == VISIT_HISTORY) {
                if (value & ~(unsigned)VISITS_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.visits = value;
                continue;
            }
            if (tag >= TOAST_TILL && tag <= COCOA_TILL) {
                if (!value || value > 1u << 24)
                    return -1;
                *(tag == TOAST_TILL ? &r->p.toastTill : tag == QUIET_TILL ? &r->p.quietTill : &r->p.cocoaTill) = (int)value;
                continue;
            }
            if (tag == BOWL_TILL || tag == BAKERY_TILL) {
                if (!value || value > 1u << 24)
                    return -1;
                *(tag == BOWL_TILL ? &r->p.bowlTill : &r->p.bakeryTill) = (int)value;
                continue;
            }
            if (tag == COMPANY_HISTORY) {
                if (value & ~(unsigned)COMPANY_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.company = value;
                continue;
            }
            if (tag == COTTAGE_HISTORY) {
                if (value & ~(unsigned)COTTAGE_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.cottage = value;
                continue;
            }
            if (tag == SWEET_TILL) {
                if (!value || value > 1u << 24)
                    return -1;
                r->p.sweetTill = (int)value;
                continue;
            }
            if (tag == AGAIN_HISTORY) {
                if (value & ~(unsigned)AGAIN_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.again = value;
                continue;
            }
            if (tag == TRUNK_HISTORY) {
                // A coat or a sign this game hasn't got yet. Leave the slot alone.
                if (value & ~TRUNK_BITS)
                    return -2;
                if (!value || !r->p.again)
                    return -1;
                r->p.trunk = value;
                continue;
            }
            if (tag == FINERY_BOUGHT) {
                if (value & ~FINERY_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.finery = value;
                continue;
            }
            if (tag == AREA_FOLLOWED) {
                if (value > AREAS)
                    return -2;
                if (!value)
                    return -1;
                r->p.followArea = value;
                continue;
            }
            if (tag == FINERY_WORN) {
                if (value >> FINERY_PLACES * WORN_SHIFT)
                    return -2;
                if (!value) // Nobody needs to have bought anything. Some hats are made
                    return -1;
                r->p.dressed = value;
                continue;
            }
            if (tag == COAST_HISTORY) {
                if (value & ~(unsigned)COAST_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.coast = value;
                continue;
            }
            if (tag == INN_TILL || tag == INN_LARDER) {
                if (!value || value > 1u << 24)
                    return -1;
                *(tag == INN_TILL ? &r->p.innTill : &r->p.innLarder) = (int)value;
                continue;
            }
            if (tag == COURT_HISTORY) {
                if (value & ~(unsigned)COURT_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.court = value;
                continue;
            }
            if (tag == WILD_HISTORY) {
                if (value & ~(unsigned)WILD_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.wild = value;
                continue;
            }
            if (tag == CRYPT_HISTORY) {
                if (value & ~(unsigned)CRYPT_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.crypt = value;
                continue;
            }
            if (tag == CHOIR_HISTORY) {
                if (value & ~(unsigned)CHOIR_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.choir = value;
                continue;
            }
            if (tag == MARCH_FISH || tag == MARCH_FISH + 1) {
                if (value >> 28)
                    return -2;
                int kind = tag - MARCH_FISH, pack = value & 127;
                if (!value || pack > 99)
                    return -1;
                *(kind ? &r->p.eels : &r->p.hushfins) = pack;
                r->p.marchBest[kind] = value >> 7 & 127;
                r->p.marchCatch[kind] = value >> 14;
                continue;
            }
            if (tag == MARCH_LARDER) {
                if (value >> 28)
                    return -2;
                int *shelf[] = {&r->p.soup, &r->p.storedSoup, &r->p.storedHush, &r->p.storedEels};
                if (!value)
                    return -1;
                for (int k = 0; k < COUNT(shelf); k++) {
                    *shelf[k] = value >> (7 * k) & 127;
                    if (*shelf[k] > 99)
                        return -1;
                }
                continue;
            }
            if (tag == BOUGH_HISTORY) {
                if (value & ~KNOCK_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.knock = value;
                continue;
            }
            if (tag == PUP_DAY) {
                if (!value || value > 100000)
                    return -1;
                r->p.pupDay = (int)value;
                continue;
            }
            if (tag == MARCH_HISTORY || tag == MARCH_VISITS) {
                bool map = tag == MARCH_VISITS;
                if (value & ~(unsigned)(map ? MARCH_SIGHTS : MARCH_BITS))
                    return -2;
                if (!value)
                    return -1;
                if (map)
                    r->p.marchSites = (int)value;
                else
                    r->p.march = value;
                continue;
            }
            if (tag == HOLD_HISTORY) {
                if (value & ~HOLD_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.hold = value;
                continue;
            }
            if (tag >= VALVE_BASE && tag < VALVE_BASE + COUNT(r->p.valves)) {
                if (value & ~VALVE_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.valves[tag - VALVE_BASE] = value;
                continue;
            }
            if (tag == NAME_BASE || tag == NAME_BASE + 1 ||
                (tag >= LEDGER_BASE && tag < LEDGER_BASE + LEDGER_LINES)) {
                if (value > LEDGER_MAX)
                    return -2;
                if (!value)
                    return -1;
                if (tag >= LEDGER_BASE)
                    r->p.travels[tag - LEDGER_BASE] = (int)value;
                else
                    r->p.name[tag - NAME_BASE] = (int)value;
                continue;
            }
            if (tag >= JOBS_BASE && tag < JOBS_BASE + JOB_SLOTS) {
                // A job this build doesn't know belongs to a newer board.
                if ((value >> 27) || (value & 255u) >= JOB_END)
                    return -2;
                if (!value || ((value & JOB_FOLLOWED) && r->p.followWork))
                    return -1;
                int slot = tag - JOBS_BASE;
                r->p.jobs[slot] = value & ~JOB_FOLLOWED;
                if (value & JOB_FOLLOWED)
                    r->p.followWork = slot + 1;
                // Later records say whether the wardens' board was open.
                if (!validSlips(&r->p))
                    return -1;
                continue;
            }
            if (tag == BOUGH_VISITS) {
                if (value & ~BOUGH_SIGHTS)
                    return -2;
                if (!value)
                    return -1;
                r->p.boughSites = (int)value;
                continue;
            }
            if (tag >= RECOVERED_BASE && tag < RECOVERED_BASE + FIND_WORDS) {
                int start = (tag - RECOVERED_BASE) * 4;
                if (!value)
                    return -1;
                for (int n = 0; n < 4; n++, value >>= 8) {
                    if (start + n < COUNT(r->p.recovered))
                        r->p.recovered[start + n] = (uint8_t)value;
                    else if (value)
                        return -2;
                }
                continue;
            }
            if (tag == PRINTER_RECORD) {
                if (value & ~PRINTER_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.printer = (uint16_t)value;
                continue;
            }
            if (tag == LISTENER_RECORD) {
                if (value & ~LISTENER_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.listener = (uint16_t)value;
                continue;
            }
            if (tag == BOOKMARK) {
                if ((value & 0xffffu) > PLATE_COUNT || (value >> 16) > 255)
                    return -2;
                if (!value)
                    return -1;
                r->p.latestNote = (uint16_t)value;
                r->p.watched = value >> 16;
                continue;
            }
            if (tag == DISPATCH) {
                if (value & ~DISPATCH_MASK)
                    return -2;
                if (!value)
                    return -1;
                r->p.dispatch = value;
                continue;
            }
            if (tag == PARTNERSHIP) {
                // Bits above 26 remain reserved. Unknown agreements are
                // newer saves, even if the other bank is still readable.
                if ((value & 7u) > RUNS || value >> 27)
                    return -2;
                if (!(value & 7u))
                    return -1;
                r->p.partnership = (int)(value & 7u);
                r->p.till = (int)(value >> 3);
                continue;
            }
            if (tag == TAILORING) {
                if (value >> 16)
                    return -2;
                if (!value)
                    return -1;
                r->p.stitching =
                    (Tailoring){value & 15, value >> 4 & 15, value >> 8 & 15, value >> 12 & 15};
                if (!knownTailoring(r->p.stitching))
                    return -2;
                continue;
            }
            if (tag == SALT_SKETCH) {
                if (value & ~0x101u)
                    return -2;
                if (!(value & 1) || (r->p.nightlight && value & 256))
                    return -1;
                r->p.hillside |= 8;
                if (value & 256)
                    r->p.nightlight = 8;
                continue;
            }
            if (tag == BEDTIME_RECORD) {
                if (value & ~BEDTIME_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.room.read = value;
                continue;
            }
            if (tag > ROOM_BASE && tag < BEDTIME_RECORD) {
                int id = 1;
                while (id < FURNITURE_IDS && roomTag(id) != tag)
                    ++id;
                if (id == FURNITURE_IDS)
                    return -2;
                // A future piece, place, orientation or record flag must
                // block older writers. Corrupt combinations fail validLayout.
                int place = value & 255;
                if (value >> 8 > 2 || (place > BAY_LAST && place != PUT_AWAY))
                    return -2;
                if (!place)
                    return -1;
                r->p.room.item[id] = (uint16_t)value;
                continue;
            }
            if (tag == NEW_SEAM || tag == WAGON_SEAM) {
                unsigned shift = tag == NEW_SEAM ? 16 : 18;
                unsigned bits = tag == NEW_SEAM ? 3 : EXTRA_PATCHES;
                if (value & ~(bits * 0x010101u))
                    return -2;
                if (!value)
                    return -1;
                r->p.nightTales |= (value & 255u) << shift;
                r->p.dawnTales |= (value >> 8 & 255u) << shift;
                r->p.bySun |= (value >> 16) << shift;
                continue;
            }
            if (tag >= FLAG_BASE && tag < FLAG_BASE + MAP_FLAGS) {
                int x = (int)(value & 65535) - 32768, z = (int)(value >> 16) - 32768;
                r->p.flagsOnMap[tag - FLAG_BASE] = (MapFlag){x, z, true};
                continue;
            }
            if (tag == FLAG_ACTIVE) {
                if (value > MAP_FLAGS + 1)
                    return -2;
                if (!value)
                    return -1;
                r->p.followFlag = (int)value;
                continue;
            }
            if (tag == PASS_RECORD) {
                if (value & ~PASS_SIGHTS)
                    return -2;
                hasPass = true;
                r->p.passRead = value;
                continue;
            }
            if (tag == REACH_RECORD) {
                if (value & ~REACH_SIGHTS)
                    return -2;
                hasCoast = true;
                r->p.shore = value;
                continue;
            }
            if (tag == SIGN_ROUTE) {
                if (!value || (!r->p.followPlace && r->p.followFlag != HOME_BELL + 1))
                    return -1;
                if (value > 65535 || !itinerary(value, r->p.followPlace - 1))
                    return -2;
                r->p.viaSign = (int)value;
                continue;
            }
            if (tag == PLACE_ACTIVE) {
                if (value > NMARKS)
                    return -2;
                if (!value)
                    return -1;
                r->p.followPlace = value;
                continue;
            }
            if (tag >= VISITED_BASE && tag < ROADS_BASE + NEAR_WORDS) {
                bool road = tag >= ROADS_BASE;
                unsigned word = tag - (road ? ROADS_BASE : VISITED_BASE);
                if (value & ~placeBits(word))
                    return -2;
                if (!value)
                    return -1;
                if (road) {
                    // A future sign can point at an existing private place.
                    // Protect its bank even if we still know the location.
                    for (int k = 0; k < 32; k++)
                        if ((value & (1u << k)) && !destinations[32 * word + k + 1].name)
                            return -2;
                    r->p.roads[word] = value;
                } else
                    r->p.visited[word] = value;
                continue;
            }
            if (tag >= MORE_PLACES && tag < MORE_PLACES + 3 * FAR_WORDS) {
                const int k = tag - MORE_PLACES, word = NEAR_WORDS + k % FAR_WORDS;
                if (value & ~placeBits(word))
                    return -2;
                if (!value)
                    return -1;
                *(k < FAR_WORDS ? &r->p.visited[word] : k < 2 * FAR_WORDS ? &r->p.roads[word] : &r->p.farRead[word - NEAR_WORDS]) = value;
                continue;
            }
            if (tag >= LEAD_RECORD && tag < LEAD_RECORD + STORY_WORDS) {
                unsigned group = tag - LEAD_RECORD;
                if (value & ~firstPages(QUEST_COUNT).words[group])
                    return -2;
                if (!value)
                    return -1;
                r->p.leads.words[group] = value;
                continue;
            }
            if (tag == AMBER_RECORD) {
                if (value & ~AMBER_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.amber = value;
                continue;
            }
            if (tag == KEEPER_RECORD) {
                if (value & ~KEEPER_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.keeper = value;
                continue;
            }
            if (tag == SKY_RECORD) {
                if (value & ~SKY_RECORDS)
                    return -2;
                if (!value)
                    return -1;
                r->p.skyworks = value;
                continue;
            }
            if (tag == CART_RECORD) {
                if ((value & 255u) > CART_OPEN || (value >> 8) > CART_SONG)
                    return -2;
                if (!(value & 255u))
                    return -1;
                r->p.carriage = value & 255u;
                r->p.chimes = value >> 8;
                continue;
            }
            if (tag == SHADOW_RECORD) {
                if (value & ~WATCH_RECORDS)
                    return -2;
                if (!value)
                    return -1;
                r->p.watch = value;
                continue;
            }
            if (tag == WIND_RECORD) {
                if (value & ~SKY_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.sail = value;
                continue;
            }
            if (tag == BORROWERS) {
                if (value & ~POT_BITS)
                    return -2;
                if (!value)
                    return -1;
                r->p.borrowers = value;
                continue;
            }
            if (tag == TEA_PAIR) {
                if (value > CUP_STARS)
                    return -2;
                if (!value)
                    return -1;
                r->p.teaSet = value;
                continue;
            }
            if (tag == TERN_RUN) {
                if (value > LAMPS_KEPT)
                    return -2;
                if (!value)
                    return -1;
                r->p.lamps = value;
                continue;
            }
            if (tag == WIRE) {
                if (value & ~WIRE_ALL)
                    return -2;
                if (!value)
                    return -1;
                r->p.line = value;
                continue;
            }
            if (tag == BREAKFAST) {
                if (value > TABLE_DOOR)
                    return -2;
                if (!value)
                    return -1;
                r->p.breakfast = value;
                continue;
            }
            if ((tag >> 16) != CONTACT_DOMAIN)
                return -2;
            unsigned id = tag & 65535;
            if (!id || id > CONTACTS || (value & ~contactMask(id)))
                return -2;
            if (!value)
                return -1;
            r->p.conversations[id - 1] = value;
            continue;
        }
        if (slot != 3 && futureField(version, tag, value))
            return -2;
        if (slot != 3 && ((tag == 233 && value > 7) || (tag == 234 && value > 4)))
            return -1;
        if (slot != 3 && tag >= 215 && tag <= 217 && value > 65535)
            return -1;
        if (slot == 3) {
            switch (tag) {
#define FIELD(id, key, limit)                                                                      \
    case id:                                                                                       \
        if (value > limit)                                                                         \
            return -1;                                                                             \
        r->s.key = (int)value;                                                                     \
        break;
                PREFERENCES(FIELD)
#undef FIELD
            default:
                return -2;
            }
        } else {
            switch (tag) {
#define FIELD(id, key, limit)                                                                      \
    case id:                                                                                       \
        if (value > limit)                                                                         \
            return -1;                                                                             \
        r->p.key = (int)value;                                                                     \
        break;
                PROGRESS(FIELD)
#undef FIELD
            default:
                return -2;
            }
        }
    }
    if (slot != 3) {
        Save *p = &r->p;
        if (outfitRow(p->outfit) < 0 || (p->sunMark && markSkill(p->sunMark) < 0) ||
            (p->moonMark && markSkill(p->moonMark) < 0))
            return -2;
        float x = p->x, z = p->z;
        if (version <= 16 && p->area == FIELD && dist(x, z - 25) > 59)
            return -1;
        if (version < 28 && p->area == FIELD && dist(x, z - HEART_Z) > HEARTH_RADIUS)
            return -1;
        // Preserve the earlier unknown quest fixture. The first supported
        // use of this ID has a permanent lead when the bank is written.
        if ((p->tracked == Q_ORBITS && !(p->watch & ORDER_STAYED)) ||
            (inSkyworks(p->area) && !p->skyworks) ||
            (p->tracked == Q_VESPER && !(p->skyworks & FIRED_POST)) ||
            (inMeridian(p->area) && !p->keeper))
            return -2;
        if ((p->tracked == Q_KNOCK && !p->knock && !hasLead(p, Q_KNOCK)) ||
            (p->area == BELLBOUGH && !(p->knock & ENTERED_BOUGH)) ||
            (p->area == OWLHOLD && !(p->hold & ENTERED_HOLD)) ||
            (p->area == MARCH && !(p->march & ENTERED_MARCH)) ||
            (p->area == CHOIR && !(p->choir & ENTERED_CHOIR)) ||
            (p->area == CRYPT && !(p->crypt & ENTERED_CRYPT)) ||
            (p->area == BRIAR && !(p->briar & ENTERED_BRIAR)) ||
            (p->area == THORNWILD && !(p->wild & ENTERED_WILD)) ||
            (p->area == GULLY && !(p->gully & ENTERED_GULLY)) ||
            (p->area == THORN_COURT && !(p->court & ENTERED_COURT)) ||
            (p->area == ROADHOUSE && !(p->inn & SAW_INN)) ||
            (p->area == INN_CELLAR && !(p->inn & ENTERED_CELLAR)) ||
            (p->area == EMBERFALL && !(p->ember & ENTERED_EMBER)) ||
            (p->area == LISTENING_MINE && !(p->ember & ENTERED_MINE)) ||
            (p->area == OLD_WORKINGS && !(p->ember & ENTERED_WORKINGS)) ||
            (p->area == UNDERDEEP && !(p->deep & ENTERED_DEEP)) ||
            (p->area == PILLOW && !(p->deep & ENTERED_PILLOW)) ||
            (p->area == UNLIT_ROOMS && !(p->deep & ENTERED_UNLIT)) ||
            (p->tracked == Q_DEEP && !p->deep && !hasLead(p, Q_DEEP)) ||
            (p->area >= GLASS_COAST && p->area <= LOOKING_ROOMS && !(p->coast & ENTERED_COAST)) ||
            (p->tracked == Q_COAST && !p->coast && !hasLead(p, Q_COAST)) ||
            (p->area >= KINGS_REST && p->area <= ARMORY && !(p->city & ENTERED_CITY)) ||
            (p->tracked == Q_CITY && !p->city && !hasLead(p, Q_CITY)) ||
            (p->area >= ROUND_ROOM && p->area <= BAD_WINTER && !(p->table & ASKED_CHAIRS)) ||
            (p->area == STARLESS && !(p->isles & ON_ISLE)) ||
            (p->tracked == Q_STARS && !p->isles && !hasLead(p, Q_STARS)) ||
            (p->tracked == Q_MEETING && !p->table && !hasLead(p, Q_MEETING)) ||
            (p->tracked == Q_EMBER && !p->ember && !hasLead(p, Q_EMBER)) ||
            (p->tracked == Q_WATERBELL && !(p->march & ENTERED_MARCH) &&
             !hasLead(p, Q_WATERBELL)) ||
            (p->tracked == Q_TRACKS && !p->tracks && !hasLead(p, Q_TRACKS)) ||
            (p->tracked == Q_KEEPER && !p->choir && !hasLead(p, Q_KEEPER)) ||
            (p->tracked == Q_LIGHT && !p->hold && !hasLead(p, Q_LIGHT)))
            return -2;
        if ((p->tracked == Q_PRINTER && !p->printer && !hasLead(p, Q_PRINTER)) ||
            (p->area == NIGHT_ROOM && !(p->printer & SAW_NURSERY)))
            return -2;
        if ((p->tracked == Q_AMBER && !p->amber && !hasLead(p, Q_AMBER)) ||
            (p->area == UNDERFAIR && !(p->amber & SAW_FAIR)))
            return -2;
        if (p->tracked == Q_CART && !p->carriage && !hasLead(p, Q_CART))
            return -2;
        if (p->tracked == Q_TOR && !p->hillside && !hasLead(p, Q_TOR))
            return -2;
        if (((p->tracked == Q_SHADOW && !hasLead(p, Q_SHADOW)) || inCitadel(p->area)) && !p->watch)
            return -2;
        if (p->tracked == Q_WINGS && !hasLead(p, Q_WINGS) && !sailKnown(p))
            return -2;
        if (hasCoast != coastRecord(p) || hasPass != passRecord(p))
            return -1;
        if (!recoverPosition(p) || !valid(p))
            return -1;
        r->moved = x != p->x || z != p->z;
    }
    return 1;
}
static int readAs(Record *r, int slot, int bank, const char *kind) {
    snprintf(r->name, sizeof r->name, "dawn-%d-%d.%s", slot, bank, kind);
    int fd = openat(dir, r->name, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
    if (fd < 0) {
        if (errno == ENOENT)
            return 0;
        issue = fileProblem(errno);
        return -2;
    }
    Buf b = {0};
    int n = 0;
    struct stat st;
    if (fstat(fd, &st)) {
        issue = fileProblem(errno);
        close(fd);
        return -2;
    }
    if (!S_ISREG(st.st_mode)) {
        close(fd);
        return -2;
    }
    while (n < (int)sizeof b.data) {
        ssize_t k = read(fd, b.data + n, sizeof b.data - n);
        if (k < 0 && errno == EINTR)
            continue;
        if (!k)
            break;
        if (k < 0) {
            issue = fileProblem(errno);
            close(fd);
            return -2;
        }
        n += (int)k;
    }
    if (close(fd)) {
        issue = fileProblem(errno);
        return -2;
    }
    return decode(r, slot, &b, n);
}
static int readOne(Record *r, int slot, int bank) {
    return readAs(r, slot, bank, "save");
}
static int newest(const Record a[2]) {
    return a[1].status == 1 && (a[0].status != 1 || a[1].rev > a[0].rev);
}
static SaveTimes *timer;

void timeSave(SaveTimes *times) {
    timer = times;
}

static void elapsed(SaveTimes *t, enum SaveStage stage) {
    if (t) {
        int prior = errno;
        double at = t->now();
        t->elapsed[stage] = at - t->last;
        t->last = at;
        errno = prior;
    }
}

static int accessSlot(int slot, Record *val, bool putIt) {
    issue = CARD_OK;
    if (dir < 0 || (unsigned)slot > 3)
        return failed(CARD_IO);
    SaveTimes *t = putIt && slot < TRAVELERS ? timer : NULL;
    if (t)
        t->last = t->now();
    Record a[2] = {0};
    for (int i = 0; i < 2; i++) {
        a[i].status = readOne(&a[i], slot, i);
        if (a[i].status == -2)
            return failed(issue ? issue : CARD_PROTECTED);
    }
    int best = newest(a);
    Record *good = a + best, *out = a + !best;
    bool exists = good->status == 1;
    if (!exists && (good->status || out->status))
        return failed(CARD_PROTECTED);
    if (!putIt) {
        *val = *good;
        return !exists           ? SLOT_EMPTY
               : out->status < 0 ? SLOT_RECOVERED
               : good->moved     ? SLOT_MOVED
                                 : SLOT_READY;
    }
    if (good->rev == UINT32_MAX)
        return failed(CARD_PROTECTED);
    elapsed(t, READ_BANKS);
    Buf b = {0};
    put(&b, 0x4e574144);
    put(&b, FORMAT);
    put(&b, slot);
    put(&b, good->rev + 1);
    if (slot == 3) {
#define WRITE(n, m)                                                                                \
    if ((unsigned)val->s.n > m)                                                                    \
        return -1;                                                                                 \
    put(&b, val->s.n);
        SETS(WRITE)
#undef WRITE
#define WRITE(id, key, limit)                                                                      \
    if ((unsigned)val->s.key > limit)                                                              \
        return -1;                                                                                 \
    if (val->s.key) {                                                                              \
        put(&b, id);                                                                               \
        put(&b, val->s.key);                                                                       \
    }
        PREFERENCES(WRITE)
#undef WRITE
    } else {
        if (!valid(&val->p))
            return failed(CARD_STATE);
#define WRITE(n, m) put(&b, val->p.n);
#define WRITE_XP(n, m) put(&b, val->p.n > m ? m : val->p.n);
        PROFILE_CORE(WRITE, WRITE_XP)
#undef WRITE_XP
#undef WRITE
        float v[] = {val->p.x, val->p.z, val->p.yaw};
        for (int i = 0; i < 3; i++) {
            uint32_t u;
            memcpy(&u, v + i, 4);
            put(&b, u);
        }
        // Keep the first 16 voices byte-compatible. A separate record
        // past the flag domain lets older readers protect new voices.
        Save base = val->p;
        base.hillside &= 7;
        base.nightlight &= 7;
        base.nightTales &= 65535;
        base.dawnTales &= 65535;
        base.bySun &= 65535;
#define WRITE(id, key, limit)                                                                      \
    if (base.key) {                                                                                \
        put(&b, id);                                                                               \
        put(&b, base.key);                                                                         \
    }
        PROGRESS(WRITE)
#undef WRITE
        for (unsigned id = 1; id <= CONTACTS; id++) {
            uint32_t memories = val->p.conversations[id - 1];
            if (memories) {
                put(&b, (CONTACT_DOMAIN << 16) | id);
                put(&b, memories);
            }
        }
        if (val->p.breakfast) {
            put(&b, BREAKFAST);
            put(&b, val->p.breakfast);
        }
        if (val->p.line) {
            put(&b, WIRE);
            put(&b, val->p.line);
        }
        if (val->p.lamps) {
            put(&b, TERN_RUN);
            put(&b, val->p.lamps);
        }
        if (val->p.teaSet) {
            put(&b, TEA_PAIR);
            put(&b, val->p.teaSet);
        }
        if (val->p.borrowers) {
            put(&b, BORROWERS);
            put(&b, val->p.borrowers);
        }
        if (val->p.sail) {
            put(&b, WIND_RECORD);
            put(&b, val->p.sail);
        }
        if (val->p.watch) {
            put(&b, SHADOW_RECORD);
            put(&b, val->p.watch);
        }
        // The reader rejects duplicate or out-of-order tags. Keep all
        // story records in numerical order even when quests cross over.
        if (val->p.carriage) {
            put(&b, CART_RECORD);
            put(&b, val->p.carriage | (val->p.chimes << 8));
        }
        if (val->p.skyworks) {
            put(&b, SKY_RECORD);
            put(&b, val->p.skyworks);
        }
        if (val->p.keeper) {
            put(&b, KEEPER_RECORD);
            put(&b, val->p.keeper);
        }
        if (val->p.amber) {
            put(&b, AMBER_RECORD);
            put(&b, val->p.amber);
        }
        if (coastRecord(&val->p)) {
            put(&b, REACH_RECORD);
            put(&b, val->p.shore);
        }
        if (passRecord(&val->p)) {
            put(&b, PASS_RECORD);
            put(&b, val->p.passRead);
        }
        for (int i = 0; i < MAP_FLAGS; ++i) {
            MapFlag p = val->p.flagsOnMap[i];
            if (!p.set)
                continue;
            put(&b, FLAG_BASE + i);
            put(&b, ((uint32_t)(p.z + 32768) << 16) | (uint32_t)(p.x + 32768));
        }
        if (val->p.followFlag) {
            put(&b, FLAG_ACTIVE);
            put(&b, val->p.followFlag);
        }
        // Once the evidence exists it owns the story. Retire the lead on disk.
        StoryPages leads = savedLeads(&val->p);
        for (int i = 0; i < STORY_WORDS; i++)
            if (leads.words[i]) {
                put(&b, LEAD_RECORD + i);
                put(&b, leads.words[i]);
            }
        for (int k = 0; k < NEAR_WORDS; k++)
            if (val->p.visited[k]) {
                put(&b, VISITED_BASE + k);
                put(&b, val->p.visited[k]);
            }
        for (int k = 0; k < NEAR_WORDS; k++)
            if (val->p.roads[k]) {
                put(&b, ROADS_BASE + k);
                put(&b, val->p.roads[k]);
            }
        if (val->p.followPlace) {
            put(&b, PLACE_ACTIVE);
            put(&b, val->p.followPlace);
        }
        if (val->p.viaSign) {
            put(&b, SIGN_ROUTE);
            put(&b, val->p.viaSign);
        }
        for (int k = 0; k < 3 * FAR_WORDS; k++) {
            const int word = NEAR_WORDS + k % FAR_WORDS;
            const uint32_t far = k < FAR_WORDS ? val->p.visited[word] : k < 2 * FAR_WORDS ? val->p.roads[word] : val->p.farRead[word - NEAR_WORDS];
            if (far) {
                put(&b, MORE_PLACES + k);
                put(&b, far);
            }
        }
        // Preserve the exact two Saltwake bits per byte in the older seam.
        for (unsigned tag = NEW_SEAM; tag <= WAGON_SEAM; tag++) {
            unsigned shift = tag == NEW_SEAM ? 16 : 18;
            unsigned bits = tag == NEW_SEAM ? 3 : EXTRA_PATCHES;
            unsigned extra = ((unsigned)val->p.nightTales >> shift & bits) |
                             ((unsigned)val->p.dawnTales >> shift & bits) << 8 |
                             ((unsigned)val->p.bySun >> shift & bits) << 16;
            if (extra) {
                put(&b, tag);
                put(&b, extra);
            }
        }
        for (int id = 1; id < FURNITURE_IDS; ++id)
            if (val->p.room.item[id]) {
                put(&b, roomTag(id));
                put(&b, val->p.room.item[id]);
            }
        if (val->p.room.read) {
            put(&b, BEDTIME_RECORD);
            put(&b, val->p.room.read);
        }
        if (val->p.hillside & 8) {
            put(&b, SALT_SKETCH);
            put(&b, 1u | (val->p.nightlight == 8 ? 256u : 0u));
        }
        _Static_assert(BODY_CUTS <= 16 && THREAD_DYES <= 16 && CLOAK_SIGNS <= 16,
                       "tailoring field width");
        Tailoring t = val->p.stitching;
        unsigned style = (unsigned)t.cut | (unsigned)t.trim << 4 | (unsigned)t.streak << 8 |
                         (unsigned)t.sign << 12;
        if (style) {
            put(&b, TAILORING);
            put(&b, style);
        }
        if (val->p.partnership) {
            put(&b, PARTNERSHIP);
            put(&b, (unsigned)val->p.till << 3 | (unsigned)val->p.partnership);
        }
        if (val->p.dispatch) {
            put(&b, DISPATCH);
            put(&b, val->p.dispatch);
        }
        for (int k = 0; k < FIELD_PAGES; k += 2) {
            uint32_t stamp = val->p.observations[k] | ((uint32_t)val->p.observations[k + 1] << 16);
            if (stamp) {
                put(&b, HABITATS + k / 2);
                put(&b, stamp);
            }
        }
        if (val->p.latestNote || val->p.watched) {
            put(&b, BOOKMARK);
            put(&b, val->p.latestNote | val->p.watched << 16);
        }
        for (int k = 0; k < WING_PAGES; k++)
            if (val->p.wings[k]) {
                put(&b, SMALL_WINGS + k);
                put(&b, val->p.wings[k]);
            }
        if (val->p.listener) {
            put(&b, LISTENER_RECORD);
            put(&b, val->p.listener);
        }
        for (int k = 0; k < ROAD_PAGES; k++)
            if (val->p.roadLife[k]) {
                put(&b, ROAD_LIFE + k);
                put(&b, val->p.roadLife[k]);
            }
        for (int k = 0; k < WILD_PAGES; k++)
            if (val->p.wildLife[k]) {
                put(&b, WILD_LIFE + k);
                put(&b, val->p.wildLife[k]);
            }
        if (val->p.printer) {
            put(&b, PRINTER_RECORD);
            put(&b, val->p.printer);
        }
        for (int k = 0; k < FIND_WORDS; k++) {
            uint32_t value = 0;
            for (int j = 0; j < 4 && k * 4 + j < COUNT(val->p.recovered); j++)
                value |= (uint32_t)val->p.recovered[k * 4 + j] << (8 * j);
            if (value) {
                put(&b, RECOVERED_BASE + k);
                put(&b, value);
            }
        }
        if (val->p.boughSites) {
            put(&b, BOUGH_VISITS);
            put(&b, val->p.boughSites);
        }
        if (val->p.knock) {
            put(&b, BOUGH_HISTORY);
            put(&b, val->p.knock);
        }
        for (int k = 0; k < COUNT(val->p.valves); k++)
            if (val->p.valves[k]) {
                put(&b, VALVE_BASE + k);
                put(&b, val->p.valves[k]);
            }
        for (int k = 0; k < JOB_SLOTS; k++)
            if (val->p.jobs[k]) {
                put(&b, JOBS_BASE + k);
                put(&b, val->p.jobs[k] | (val->p.followWork == k + 1 ? JOB_FOLLOWED : 0));
            }
        for (int k = 0; k < 2; k++)
            if (val->p.name[k]) {
                put(&b, NAME_BASE + k);
                put(&b, val->p.name[k]);
            }
        for (int k = 0; k < LEDGER_LINES; k++)
            if (val->p.travels[k]) {
                put(&b, LEDGER_BASE + k);
                put(&b, val->p.travels[k]);
            }
        if (val->p.hold) {
            put(&b, HOLD_HISTORY);
            put(&b, val->p.hold);
        }
        if (val->p.march) {
            put(&b, MARCH_HISTORY);
            put(&b, val->p.march);
        }
        if (val->p.marchSites) {
            put(&b, MARCH_VISITS);
            put(&b, val->p.marchSites);
        }
        if (val->p.pupDay) {
            put(&b, PUP_DAY);
            put(&b, val->p.pupDay);
        }
        if (val->p.tracks) {
            put(&b, TRACK_HISTORY);
            put(&b, val->p.tracks);
        }
        for (int k = 0; k < 2; k++) {
            unsigned word = (unsigned)(k ? val->p.eels : val->p.hushfins) |
                            (unsigned)val->p.marchBest[k] << 7 | (unsigned)val->p.marchCatch[k] << 14;
            if (word) {
                put(&b, MARCH_FISH + k);
                put(&b, word);
            }
        }
        unsigned larder = (unsigned)val->p.soup | (unsigned)val->p.storedSoup << 7 |
                          (unsigned)val->p.storedHush << 14 | (unsigned)val->p.storedEels << 21;
        if (larder) {
            put(&b, MARCH_LARDER);
            put(&b, larder);
        }
        if (val->p.choir) {
            put(&b, CHOIR_HISTORY);
            put(&b, val->p.choir);
        }
        if (val->p.crypt) {
            put(&b, CRYPT_HISTORY);
            put(&b, val->p.crypt);
        }
        if (val->p.frost) {
            put(&b, FROST_HISTORY);
            put(&b, val->p.frost);
        }
        if (val->p.briar) {
            put(&b, BRIAR_HISTORY);
            put(&b, val->p.briar);
        }
        if (val->p.wild) {
            put(&b, WILD_HISTORY);
            put(&b, val->p.wild);
        }
        if (val->p.court) {
            put(&b, COURT_HISTORY);
            put(&b, val->p.court);
        }
        if (val->p.inn) {
            put(&b, INN_DEED);
            put(&b, val->p.inn);
        }
        if (val->p.innTill) {
            put(&b, INN_TILL);
            put(&b, val->p.innTill);
        }
        if (val->p.innLarder) {
            put(&b, INN_LARDER);
            put(&b, val->p.innLarder);
        }
        if (val->p.ember) {
            put(&b, EMBER_HISTORY);
            put(&b, val->p.ember);
        }
        if (val->p.deep) {
            put(&b, DEEP_HISTORY);
            put(&b, val->p.deep);
        }
        if (val->p.coast) {
            put(&b, COAST_HISTORY);
            put(&b, val->p.coast);
        }
        if (val->p.city) {
            put(&b, CITY_HISTORY);
            put(&b, val->p.city);
        }
        if (val->p.table) {
            put(&b, TABLE_HISTORY);
            put(&b, val->p.table);
        }
        if (val->p.again) {
            put(&b, AGAIN_HISTORY);
            put(&b, val->p.again);
        }
        if (val->p.trunk) {
            put(&b, TRUNK_HISTORY);
            put(&b, val->p.trunk);
        }
        if (val->p.finery) {
            put(&b, FINERY_BOUGHT);
            put(&b, val->p.finery);
        }
        if (val->p.homes) {
            put(&b, HOMES_HISTORY);
            put(&b, val->p.homes);
        }
        if (val->p.cottage) {
            put(&b, COTTAGE_HISTORY);
            put(&b, val->p.cottage);
        }
        if (val->p.company) {
            put(&b, COMPANY_HISTORY);
            put(&b, val->p.company);
        }
        const unsigned club[5] = {val->p.club, val->p.patch, val->p.finds, val->p.barrow, val->p.spoor};
        for (int k = 0; k < 5; k++)
            if (club[k]) {
                put(&b, CLUB_HISTORY + k);
                put(&b, club[k]);
            }
        if (val->p.bells) {
            put(&b, BELL_HISTORY);
            put(&b, val->p.bells);
        }
        if (val->p.calls) {
            put(&b, CALL_HISTORY);
            put(&b, val->p.calls);
        }
        if (val->p.visits) {
            put(&b, VISIT_HISTORY);
            put(&b, val->p.visits);
        }
        if (val->p.frames) {
            put(&b, FRAME_HISTORY);
            put(&b, val->p.frames);
        }
        if (val->p.gully) {
            put(&b, GULLY_HISTORY);
            put(&b, val->p.gully);
        }
        if (val->p.arms) {
            put(&b, ARMS_HISTORY);
            put(&b, val->p.arms);
        }
        if (val->p.oddities) {
            put(&b, ODD_HISTORY);
            put(&b, val->p.oddities);
        }
        if (val->p.keeping) {
            put(&b, KEEPING_HISTORY);
            put(&b, val->p.keeping);
        }
        if (val->p.skies) {
            put(&b, SKY_HISTORY);
            put(&b, val->p.skies);
        }
        for (int i = 0; i < 2; i++)
            if (val->p.heardTunes[i]) {
                put(&b, TUNES_HISTORY + i);
                put(&b, val->p.heardTunes[i]);
            }
        if (val->p.boxTune) {
            put(&b, BOX_TUNE);
            put(&b, val->p.boxTune);
        }
        if (val->p.pets) {
            put(&b, PETS_HISTORY);
            put(&b, val->p.pets);
        }
        if (val->p.pot) {
            put(&b, POT_HISTORY);
            put(&b, val->p.pot);
        }
        if (val->p.tackle) {
            put(&b, FISH_HISTORY);
            put(&b, val->p.tackle);
        }
        for (int k = 0; k < FISH_WORDS; k++)
            if (val->p.shoal[k]) {
                put(&b, FISH_LENGTHS + k);
                put(&b, val->p.shoal[k]);
            }
        if (val->p.show) {
            put(&b, SHOW_HISTORY);
            put(&b, val->p.show);
        }
        if (val->p.showbook) {
            put(&b, SHOW_NOTES);
            put(&b, val->p.showbook);
        }
        if (val->p.isles) {
            put(&b, ISLE_HISTORY);
            put(&b, val->p.isles);
        }
        for (int k = 0; k < NEWS_WORDS; k++)
            if (val->p.news[k]) {
                put(&b, NEWS_HISTORY + k);
                put(&b, val->p.news[k]);
            }
        for (int k = 0; k < 2 * FIRST_FOLK; k++) { // The first four are where they've always been
            const uint32_t word = (k < FIRST_FOLK ? val->p.folkMet : val->p.folkKnown)[k % FIRST_FOLK];
            if (word) {
                put(&b, FOLK_MET + k);
                put(&b, word);
            }
        }
        if (val->p.spied) {
            put(&b, SPIED_HISTORY);
            put(&b, val->p.spied);
        }
        if (val->p.snug) {
            put(&b, SNUG_HISTORY);
            put(&b, val->p.snug);
        }
        if (val->p.games) {
            put(&b, SNUG_HISTORY + 1);
            put(&b, val->p.games);
        }
        if (val->p.second) {
            put(&b, SECOND_HISTORY);
            put(&b, val->p.second);
        }
        if (val->p.thanks) {
            put(&b, SECOND_HISTORY + 1);
            put(&b, val->p.thanks);
        }
        if (val->p.threads) {
            put(&b, THREAD_HISTORY);
            put(&b, val->p.threads);
        }
        if (val->p.year) {
            put(&b, YEAR_HISTORY);
            put(&b, val->p.year);
        }
        if (val->p.band) {
            put(&b, BAND_HISTORY);
            put(&b, val->p.band);
        }
        if (val->p.parlors) {
            put(&b, PARLOR_HISTORY);
            put(&b, val->p.parlors);
        }
        if (val->p.together) {
            put(&b, TOGETHER_HISTORY);
            put(&b, val->p.together);
        }
        if (val->p.lake) {
            put(&b, LAKE_HISTORY);
            put(&b, val->p.lake);
        }
        if (val->p.made) {
            put(&b, MADE_HISTORY);
            put(&b, val->p.made);
        }
        if (val->p.fairBest) {
            put(&b, FAIR_SCORES);
            put(&b, val->p.fairBest);
        }
        if (val->p.moreBells) {
            put(&b, BELLS_AFTER);
            put(&b, val->p.moreBells);
        }
        if (val->p.heardTunes[2]) {
            put(&b, TUNES_AFTER);
            put(&b, val->p.heardTunes[2]);
        }
        if (val->p.teapot) {
            put(&b, POT_FLIGHTS);
            put(&b, val->p.teapot);
        }
        if (val->p.wave) {
            put(&b, WAVE_HISTORY);
            put(&b, val->p.wave);
        }
        if (val->p.playtime) {
            put(&b, PLAYTIME);
            put(&b, val->p.playtime);
        }
        if (val->p.topsy) {
            put(&b, TOPSY_TURVY);
            put(&b, val->p.topsy);
        }
        if (val->p.um) {
            put(&b, TIP_OF_TONGUE);
            put(&b, val->p.um);
        }
        if (val->p.skyful) {
            put(&b, HERE_I_COME);
            put(&b, val->p.skyful);
        }
        for (int i = 0; i < 2; i++)
            if (val->p.us[i]) {
                put(&b, NINE_OF_US + i);
                put(&b, val->p.us[i]);
            }
        for (int i = 0; i < HEARD_WORDS; i++)
            if (val->p.heard[i]) {
                put(&b, EVERYBODY_HEARD + i);
                put(&b, val->p.heard[i]);
            }
        if (val->p.hop) {
            put(&b, FLYING_LESSONS);
            put(&b, val->p.hop);
        }
        for (int k = 0; k < 2 * MORE_FOLK; k++) { // These go in the order of their numbers, or it won't open
            const uint32_t word = (k < MORE_FOLK ? val->p.folkMet : val->p.folkKnown)[FIRST_FOLK + k % MORE_FOLK];
            if (word) {
                put(&b, MORE_FOLK_MET + k);
                put(&b, word);
            }
        }
        if (val->p.post) {
            put(&b, OLD_POST);
            put(&b, val->p.post);
        }
        if (val->p.warm) {
            put(&b, WARM_WELCOME);
            put(&b, val->p.warm);
        }
        for (int i = FIRST_TUNES; i < TUNE_WORDS; i++)
            if (val->p.heardTunes[i]) {
                put(&b, MORE_TUNES + i - FIRST_TUNES);
                put(&b, val->p.heardTunes[i]);
            }
        if (val->p.kinds) {
            put(&b, DRAGON_KINDS);
            put(&b, val->p.kinds);
        }
        if (val->p.winds) {
            put(&b, WEATHER_ROUND);
            put(&b, val->p.winds);
        }
        if (val->p.peak) {
            put(&b, PEAK_STORM);
            put(&b, val->p.peak);
        }
        for (int k = 0; k < 2 * LAST_FOLK; k++) {
            const uint32_t word = (k < LAST_FOLK ? val->p.folkMet : val->p.folkKnown)[FIRST_FOLK + MORE_FOLK + k % LAST_FOLK];
            if (word) {
                put(&b, LAST_FOLK_MET + k);
                put(&b, word);
            }
        }
        if (val->p.loft) {
            put(&b, REED_RECORD);
            put(&b, val->p.loft);
        }
        if (val->p.gooseTime) {
            put(&b, GOOSE_BEST);
            put(&b, val->p.gooseTime);
        }
        if (val->p.shuttleTime) {
            put(&b, SHUTTLE_BEST);
            put(&b, val->p.shuttleTime);
        }
        if (val->p.roost) {
            put(&b, DRAGON_STAY);
            put(&b, val->p.roost);
        }
        if (val->p.roostRoom) {
            put(&b, DRAGON_ROOM);
            put(&b, val->p.roostRoom);
        }
        if (val->p.night) {
            put(&b, NIGHT_DELIVERY);
            put(&b, val->p.night);
        }
        if (val->p.riverCase) {
            put(&b, RIVER_BOOK);
            put(&b, val->p.riverCase);
        }
        if (val->p.minuteCase) {
            put(&b, WEST_WINDOW);
            put(&b, val->p.minuteCase);
        }
        if (val->p.trials) {
            put(&b, WEST_YARD);
            put(&b, val->p.trials);
        }
        if (val->p.braid) {
            put(&b, FOX_THREAD);
            put(&b, val->p.braid);
        }
        if (val->p.thirdCup) {
            put(&b, THIRD_CUP);
            put(&b, val->p.thirdCup);
        }
        if (val->p.curtain) {
            put(&b, HOUSE_LIGHTS);
            put(&b, val->p.curtain);
        }
        if (val->p.xp > FIRST_XP) {
            put(&b, LATER_XP);
            put(&b, val->p.xp - FIRST_XP);
        }
        if (val->p.school) {
            put(&b, WATER_SCHOOL);
            put(&b, val->p.school);
        }
        if (val->p.here) {
            put(&b, TIME_HERE);
            put(&b, val->p.here);
        }
        if (val->p.active) {
            put(&b, TIME_ACTIVE);
            put(&b, val->p.active);
        }
        if (val->p.hammer) {
            put(&b, SECOND_HAMMER);
            put(&b, val->p.hammer);
        }
        if (val->p.spare) {
            put(&b, SPARE_ROLL);
            put(&b, val->p.spare);
        }
        if (val->p.thursday) {
            put(&b, FAIR_TICKET);
            put(&b, val->p.thursday);
        }
#define WRITE_JOURNEY(id, field, mask)                                                         \
        if (val->p.field) {                                                                    \
            put(&b, id);                                                                       \
            put(&b, val->p.field);                                                             \
        }
        JOURNEY_WORDS(WRITE_JOURNEY)
#undef WRITE_JOURNEY
        if (val->p.dressed) {
            put(&b, FINERY_WORN);
            put(&b, val->p.dressed);
        }
        if (val->p.followArea) {
            put(&b, AREA_FOLLOWED);
            put(&b, val->p.followArea);
        }
        if (val->p.sweetTill) {
            put(&b, SWEET_TILL);
            put(&b, val->p.sweetTill);
        }
        if (val->p.bowlTill) {
            put(&b, BOWL_TILL);
            put(&b, val->p.bowlTill);
        }
        if (val->p.bakeryTill) {
            put(&b, BAKERY_TILL);
            put(&b, val->p.bakeryTill);
        }
        const int tills[] = {val->p.toastTill, val->p.quietTill, val->p.cocoaTill};
        for (int k = 0; k < 3; k++)
            if (tills[k]) {
                put(&b, TOAST_TILL + k);
                put(&b, tills[k]);
            }
    }
    if (b.i > BANK_BYTES - 4 || b.i > (4 + (slot == 3 ? MAX_PREF : MAX_DATA)) * 4)
        return failed(CARD_STATE);
    put(&b, crc(&b));
    // Refuse to replace a bank if schema edits produced an unreadable record.
    Record check = {0};
    int length = b.i;
    b.i = 0;
    if (decode(&check, slot, &b, length) != 1 || check.moved)
        return failed(CARD_STATE);
    b.i = length;
    elapsed(t, ENCODE_BANK);
    if (t)
        t->revision = good->rev + 1;
    char tmp[64];
    snprintf(tmp, sizeof tmp, "%s.pending", out->name);
    if (unlinkat(dir, tmp, 0) && errno != ENOENT)
        return diskFailure(errno);
    int fd = openat(dir, tmp, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd < 0)
        return diskFailure(errno);
    elapsed(t, CREATE_TEMP);
    ssize_t written = write(fd, b.data, b.i);
    int error = written < 0 ? errno : written != b.i ? EIO : 0;
    elapsed(t, WRITE_TEMP);
    if (t && written > 0)
        t->bytes = (int)written;
    if (!error) {
        if (fsync(fd))
            error = errno;
        elapsed(t, SYNC_TEMP);
    }
    if (close(fd) && !error)
        error = errno;
    elapsed(t, CLOSE_TEMP);
    if (error)
        return diskFailure(error);
    if (out->status < 0) {
        char bad[64];
        int i;
        for (i = 0; i < 100; i++) {
            snprintf(bad, sizeof bad, "%s.bad%d", out->name, i);
            struct stat st;
            if (fstatat(dir, bad, &st, AT_SYMLINK_NOFOLLOW) && errno == ENOENT)
                break;
        }
        if (i == 100)
            return failed(CARD_PROTECTED);
        if (renameat(dir, out->name, dir, bad))
            return diskFailure(errno);
    }
    int errorMoving = renameat(dir, tmp, dir, out->name);
    elapsed(t, RENAME_BANK);
    if (errorMoving)
        return diskFailure(errno);
    int errorSyncing = fsync(dir);
    elapsed(t, SYNC_FOLDER);
    if (errorSyncing)
        return diskFailure(errno);
    if (t)
        t->durable = 1;
    return 1;
}
int load(int slot, Save *p) {
    clearDesk();
    if ((unsigned)slot >= 3)
        return -1;
    Record r = {0};
    int n = accessSlot(slot, &r, false);
    if (n > 0)
        *p = r.p;
    return n;
}
// Every write of a slot adds one. Autosaves make it a rough clock.
unsigned timesSaved(int slot) {
    clearDesk();
    Record r = {0};
    return (unsigned)slot < 3 && accessSlot(slot, &r, false) > 0 ? r.rev : 0;
}
bool writeCopy(int slot, const Save *p) {
    Record r = {.p = *p};
    if ((unsigned)slot >= 3) {
        issue = CARD_STATE;
        return false;
    }
    return accessSlot(slot, &r, true) > 0;
}
bool writeSave(int slot, const Save *p) {
    clearDesk();
    return writeCopy(slot, p);
}
// An erased traveler is set aside under another name. Nothing on the title
// page reads it as a live slot, and nothing deletes it until the player
// begins again there or asks for it to be forgotten.
// The -1 from a failed read would count as a yes here.
static bool refused(CardIssue why) {
    failed(why);
    return false;
}
static bool lostCard(int error) {
    diskFailure(error);
    return false;
}
static bool renameBank(int slot, int bank, const char *from, const char *to) {
    char a[32], b[32];
    snprintf(a, sizeof a, "dawn-%d-%d.%s", slot, bank, from);
    snprintf(b, sizeof b, "dawn-%d-%d.%s", slot, bank, to);
    return !renameat(dir, a, dir, b) || errno == ENOENT || lostCard(errno);
}
static bool openSlot(int slot, Record a[2], const char *kind) {
    issue = CARD_OK;
    if (dir < 0 || (unsigned)slot >= 3)
        return refused(CARD_IO);
    for (int i = 0; i < 2; i++) {
        a[i] = (Record){0};
        a[i].status = readAs(a + i, slot, i, kind);
        if (a[i].status == -2)
            return refused(issue ? issue : CARD_PROTECTED);
    }
    return true;
}
bool forgetSlot(int slot) {
    clearDesk();
    issue = CARD_OK;
    if (dir < 0 || (unsigned)slot >= 3)
        return refused(CARD_IO);
    for (int i = 0; i < 2; i++) {
        char name[32];
        snprintf(name, sizeof name, "dawn-%d-%d.erased", slot, i);
        if (unlinkat(dir, name, 0) && errno != ENOENT)
            return lostCard(errno);
    }
    return !fsync(dir) || lostCard(errno);
}
bool eraseSlot(int slot) {
    clearDesk();
    Record a[2];
    // A bank from a newer game stays protected, here as everywhere else.
    if (!openSlot(slot, a, "save"))
        return false;
    int best = newest(a);
    if (a[best].status != 1)
        return refused(CARD_PROTECTED);
    // Clear the older set first, or two travelers could share a pair.
    // The newest bank moves last. Stop anywhere before it and the slot
    // still opens at the same moment.
    return forgetSlot(slot) && renameBank(slot, !best, "save", "erased") &&
           renameBank(slot, best, "save", "erased") && (!fsync(dir) || lostCard(errno));
}
bool lostTraveler(int slot, Save *p) {
    clearDesk();
    Record a[2];
    if (!openSlot(slot, a, "erased"))
        return false;
    int best = newest(a);
    if (a[best].status != 1)
        return false;
    *p = a[best].p;
    return true;
}
bool restoreSlot(int slot) {
    clearDesk();
    Record a[2];
    if (!openSlot(slot, a, "save"))
        return false;
    if (a[0].status || a[1].status)
        return refused(CARD_STATE);
    if (!openSlot(slot, a, "erased"))
        return false;
    int best = newest(a);
    if (a[best].status != 1)
        return refused(CARD_STATE);
    return renameBank(slot, best, "erased", "save") && renameBank(slot, !best, "erased", "save") &&
           (!fsync(dir) || lostCard(errno));
}
bool options(Settings *s, bool putIt) {
    clearDesk();
    // Until 1.107 everybody began at 480, and most never touched it. Full width is
    // now the quicker one. Only leave 480 alone if it was asked for since. Nothing
    // else writes the mark, so an older game can still read everybody else's.
    Record r = {.s = *s};
#if !defined(DF_IOS_PORT)
    enum { SOFTER = 2, FULL };
    r.s.narrow = r.s.res == SOFTER;
#endif
    int n = accessSlot(3, &r, putIt);
    if (n > 0 && !putIt) {
        *s = r.s;
#if !defined(DF_IOS_PORT)
        // iOS has always used this field for scene quality. Keep every saved value.
        if (s->res == SOFTER && !s->narrow)
            s->res = FULL;
#endif
    }
    return n > 0;
}
