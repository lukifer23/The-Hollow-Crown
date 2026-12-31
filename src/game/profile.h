#pragma once
#include "furniture.h"
#include "everybody.h"
#include "news.h"
#include "heard.h"

// The ordered core is shared with the first preview. Never reuse an ID.
// Later changes use tagged, bounded 32-bit values. Missing tags default to zero.
// A contact has a permanent one-based ID in content/conversations.json.
// The table never uses the order of a scene, quilt or schedule.
enum { CONTACTS = 44, MAP_FLAGS = 4, FIELD_PAGES = 8, WING_PAGES = 3, ROAD_PAGES = 7, WILD_PAGES = 8 };
// IDs also index the packed save records. Append new values. Never base
// recovery on map position, site ordinals, or the current inventory.
enum {
    FIND_KITE_BRACE = 0,
    FIND_HEM = 1,
    FIND_FILTER = 2,
    FIND_SOOT = 3,
    FIND_PASSAGE = 4,
    FIND_BUOY = 5,
    FIND_IDS,
    FIND_WORDS = (FIND_IDS + 3) / 4
};
typedef struct {
    int16_t x, z;
    bool set;
} MapFlag;
enum { DYES_COAT = 6, DYES_HAIR = 8, SKIN_TONES = 7, HAIRCUTS = 7, FEATURES = 6 };
// The original XP field stops at level 200. Its range remains readable
// by every reader back to the preview. Surplus XP has its own tag.
enum { FIRST_XP = 9999, MAX_XP = 99999 };
enum { MAX_COINS = 9999 };
// Local tenths of a second, enough for 99,999 hours, 59 minutes and 59.9 seconds.
// The old LEDGER_SECONDS stays separate, including any estimated time.
#define TRAVEL_TIME_MAX 3599999999u
// clang-format off
#define FIELDS(F) PROFILE_CORE(F, F)
#define PROFILE_CORE(F, EXPERIENCE)      \
    F(area, 1023)      \
    F(coat, DYES_COAT - 1)         \
    F(hp, 100)         \
    F(flags, 65535)    \
    F(weapon, MAUL)      \
    F(gold, MAX_COINS) \
    F(herbs, 99)       \
    F(tea, 99)         \
    F(fish, 99)        \
    EXPERIENCE(xp, FIRST_XP)        \
    F(clock, 51839)    \
    F(puzzle, 3)       \
    F(picked, 15)      \
    F(crop, 3601)      \
    F(stored, 99)      \
    F(catchWait, 1200)

#define SETS(F)       \
    F(mode, 2)        \
    F(guide, 1)       \
    F(assist, 1)      \
    F(speed, 8)       \
    F(invert, 1)      \
    F(volume, 10)     \
    F(music, 10)      \
    F(effects, 10)    \
    F(res, 3)         \
    F(stats, 1)

#define PROGRESS(F)              \
    F(101, blades, 100)          \
    F(102, archery, 100)         \
    F(103, magic, 100)           \
    F(104, defense, 100)         \
    F(105, exploration, 100)     \
    F(106, crafting, 100)        \
    F(110, discoveries, 65535)   \
    F(111, tracked, QUEST_COUNT - 1) \
    F(112, hair, DYES_HAIR - 1)              \
    F(113, skin, SKIN_TONES - 1)              \
    F(114, style, HAIRCUTS - 1)             \
    F(120, honey, 99)            \
    F(121, glass, 99)            \
    F(122, cordial, 99)          \
    F(123, supper, 99)           \
    F(124, quick, 10)            \
    F(125, harvest, 127)         \
    F(126, upgrades, 3)          \
    F(127, catches, 9999)        \
    F(128, longest, 58)          \
    F(130, storedHerbs, 99)      \
    F(131, storedFish, 99)       \
    F(132, storedHoney, 99)      \
    F(133, storedGlass, 99)      \
    F(134, storedCordial, 99)    \
    F(135, storedSupper, 99)     \
    F(136, fabric, 3)            \
    F(137, emblem, 3)            \
    F(138, shelf, 3)             \
    F(140, steps, 9)             \
    F(141, mirrors, 31)          \
    F(142, seals, 3)             \
    F(143, histories, 3)         \
    F(150, rabbitName, 321272406) \
    F(151, drakeName, 321272406) \
    F(152, rabbitBond, 5)        \
    F(153, drakeBond, 5)         \
    F(154, resting, 3)           \
    F(155, cleared, 3)           \
    F(160, tales, 15)            \
    F(161, melody, 3)            \
    F(162, windSites, 65535)     \
    F(163, fallsSites, 65535)    \
    F(164, apples, 7)            \
    F(165, sunhart, 7)           \
    F(166, riding, GATES + 1)    \
    F(167, bestLap, 359999)      \
    F(168, sketches, 15)         \
    F(169, softStep, 1)          \
    F(170, mill, 31)             \
    F(171, westPipe, 16777215)   \
    F(172, eastPipe, 16777215)   \
    F(173, ledger, 7)            \
    F(174, weights, 15)          \
    F(180, snowSites, 65535)     \
    F(181, iceStop, 81)          \
    F(182, suns, 7)              \
    F(183, snow, 7)               \
    F(190, features, FEATURES - 1) \
    F(191, badges, 15)             \
    F(192, bestBout, 359999)      \
    F(193, outfit, 255)          \
    F(194, sunMark, 255)         \
    F(195, moonMark, 255)        \
    F(200, boltTime, 359999)     \
    F(201, kiteTime, 359999)     \
    F(202, rookTime, 359999)     \
    F(203, rosettes, 7)         \
    F(204, maul, 1)             \
    F(210, altitude, 53000)      \
    F(211, sent, 7)              \
    F(212, firstFire, 1)         \
    F(213, feathers, 4095)      \
    F(214, signals, 7)         \
    F(215, nightTales, 67108863)  \
    F(216, dawnTales, 67108863)  \
    F(217, bySun, 67108863)       \
    F(218, woven, 1)           \
    F(220, rootSites, 65535)   \
    F(221, wick, 1)            \
    F(222, windows, 15)        \
    F(223, lanterns, 15)       \
    F(224, secondFire, 1)      \
    F(225, petals, 7)          \
    F(226, skyInk, 2)          \
    F(227, placesRead, 16777215) \
    F(228, sunrises, 99999)    \
    F(229, towpath, 31)         \
    F(230, works, 1023)        \
    F(231, skiff, 971)          \
    F(232, fleet, 65535)       \
    F(233, hillside, 15)        \
    F(234, nightlight, 8)      \
    F(235, lark, 4095)         \
    F(236, garland, 7)         \
    F(237, hoof, 16383)        \
    F(238, wreath, 4095)        \
    F(239, otherWing, 1)       \
    F(240, fold, 255)           \
    F(241, bran, 16777216)      \
    F(242, flax, 16777216)      \
    F(243, midge, 16777216)     \
    F(244, cutRead, 63)

#define PREFERENCES(F)     \
    F(1, deadzone, 4)      \
    F(2, steady, 1)        \
    F(3, firstPerson, 1)   \
    F(4, running, 2)       \
    F(5, follow, 1)        \
    F(6, trail, 1)         \
    F(7, narrow, 1)

// clang-format on
// Stable IDs in the personal tailoring record. Zeroes reproduce the original outfit.
enum { SIGN_SUN, SIGN_PINE, SIGN_SWALLOW, SIGN_HARE, SIGN_WING, SIGN_KETTLE, CLOAK_SIGNS };
enum { CLASSIC, SLIGHT, BROAD, BODY_CUTS, THREAD_DYES = 8 };
typedef struct {
    int cut, trim, streak, sign;
} Tailoring;

// Lines of the travel ledger, in record order. Append only.
enum {
    LEDGER_SINCE, // 1 for a whole journey, or the first counted day + 1
    LEDGER_SECONDS,
    LEDGER_WALKED, // metres
    LEDGER_RIDDEN,
    LEDGER_FLOWN,
    LEDGER_FOES,
    LEDGER_EARNED,
    LEDGER_SPENT,
    LEDGER_JUMPS,
    LEDGER_LINES,
    LEDGER_MAX = 999999999,
    NAME_LETTERS = 12
};
#define DECLARE_VALUE(n, m) int n;
#define DECLARE_TAG(id, n, m) int n;
typedef struct {
    FIELDS(DECLARE_VALUE)
    float x, z, yaw;
    PROGRESS(DECLARE_TAG)
    uint32_t conversations[CONTACTS];
    int breakfast, line, lamps, teaSet, borrowers;
    unsigned sail, watch;
    StoryPages leads;
    unsigned carriage, chimes;
    unsigned skyworks, keeper, amber;
    unsigned dispatch;
    uint16_t observations[FIELD_PAGES];
    uint16_t wings[WING_PAGES], listener;
    uint16_t printer;
    int boughSites;
    uint32_t knock, valves[3];
    unsigned hold; // Owlhold. See hold.h.
    unsigned march; // The Drowned March. See march.h.
    int marchSites;
    unsigned tracks; // Nobody Trod on Anybody. See roadside.h.
    unsigned crypt; // The low crypt and everything beaten or found there. See crypt.h.
    unsigned frost; // The first school of magic. See frostwork.h.
    unsigned briar; // Briar Edge and everything beaten or found there. See briar.h.
    unsigned wild; // The Thornwild and its hunts. See thornwild.h.
    unsigned court; // The Briar King. See thorncourt.h.
    unsigned inn;   // An inn of your own. See lodge.h.
    int innTill, innLarder; // Coins and suppers, both in DAY_TICKS
    unsigned ember; // Emberfall and the thing under the mountain. See ember.h.
    unsigned deep;  // Hushwater, and the low song. See deep.h.
    unsigned coast; // The Glass Coast, and whose chair it was. See coast.h.
    unsigned city;  // King's Rest, and letter forty-two. See city.h.
    unsigned table; // The last meeting, and what everybody chose. See table.h.
    unsigned again; // Another dawn, and the little lights. See again.h.
    unsigned trunk; // The coats and signs that came along.
    int followArea; // A place on the world map, counted from one
    unsigned guideChoice; // Zero inherits this handheld's settings. Otherwise see GuideChoice.
    unsigned followNotice; // Optional board entry plus one. Never a site number.
    unsigned followFriend; // Pet + 1. With an area, a visit. Without, the reason for a quest.
    unsigned followRepair; // Unfinished inn repair + 1, paired with its area.
    unsigned homes; // Six houses, six kittens and a sweet shop. See homes.h.
    int sweetTill;  // One coin per DAY_TICKS, like the others
    unsigned club, patch, finds, barrow, spoor; // The Muddy Knees Club. See trades.h.
    unsigned bells, moreBells; // Which waybells have been rung. See waybell.h.
    unsigned calls; // Seven doors in Saltwake and Bellbough. See callers.h.
    int bowlTill, bakeryTill;
    unsigned visits; // Nine more, in Emberfall, Hushwater and King's Rest. See visits.h.
    int toastTill, quietTill, cocoaTill;
    uint16_t wildLife[WILD_PAGES]; // Eight neighbors, and the frames they go in. See wilds.h.
    unsigned frames;
    unsigned thirdCup; // Saltwake, the scales and three invitations
    unsigned hammer; // Talla's work, current bow and practice floor
    unsigned spare;  // A second preparation of already earned equipment
    unsigned passage; // The Long Table and its compass case
    unsigned tallrain; // A new course for the ferry
    unsigned audience; // The Audience, four pulls, one reply and Malka’s oath.
    unsigned wheel; // The cart, journey, receipt and rain song. See haul.h.
    unsigned drove; // The iron shepherds. See watch.h.
    unsigned lid; // Pip and the late bowl. See haul.h.
    unsigned watchfire; // Practice rewards and the first watch.
    unsigned whiteTrip, lastTrip; // Directions already taken on each rescue board.
    unsigned palace; // The House of Winter, settlement and the first ordinary morning.
    unsigned furnace; // First Furnace, loaded pipes and the east wheel.
    unsigned debt; // Glass Abbey, casebook and hearing.
    unsigned bellows; // From Cinder Cut to the Bellows Under the Wood.
    unsigned ashbank; // First road into the Ashen Kingdom. Tagged, never in the ordered core.
    unsigned pearYard; // Home by Supper. Served dishes, the late watch and best return.
    unsigned sleeve;   // Threads Together. Three hems and four visits with Nettle.
    unsigned farstep;  // One Tree Behind. Survey, shelters and the last trail.
    unsigned quay;     // Trestle, the sliding house and the boatbuilders
    unsigned sundrift; // The minute between two shifts
    unsigned thursday; // Knot, ribbons and the location of the traveling fair
    unsigned school; // Osier nursery, spells and the guard setting
    unsigned curtain; // The theater under Osier
    unsigned braid; // Pockets, the finder’s loop and how the party walks
    unsigned trials; // Owlhold crossings, bouts and the interchangeable fitting
    unsigned convoy; // Supper walk, lessons and chosen distinction. See convoy.h.
    unsigned parcels; // Two crossed loads, work orders and their return trips.
    unsigned picnic; // Landed mice and crossings. See button.h.
    unsigned roadLamps; // Rufus and the two inn signs. See roadlight.h.
    unsigned turn; // Who witnessed the survey and who now keeps the road.
    unsigned postscript; // Two deliveries, one morning, one place kept between the inns.
    unsigned lateCart; // Avis, the boundary stones and each passenger. See cutroad.h.
    unsigned minuteCase; // The clock key, lamp, cloth and tea at the west window
    unsigned riverCase; // Clues, comparisons and what became of the little river
    unsigned night; // Six replies and the last entry in the riders' log
    unsigned roost, roostRoom; // Stays at the Dragon House and the things in it
    unsigned loft; // Furl and the singing reeds
    unsigned gooseTime, shuttleTime; // A whole course, in simulation ticks. Zero until the finish.
    unsigned peak; // The Grumbling Peak. See peak.h.
    unsigned winds; // Wings and Weather. See winds.h.
    unsigned kinds; // Six kinds of dragon. See kinds.h.
    unsigned warm; // Warm Rock. See warmrock.h.
    unsigned post; // The old post roads. See postroads.h.
    unsigned hop; // Flying lessons, and how big Cinder is. See hophill.h.
    unsigned heard[HEARD_WORDS]; // What they thought of the sky, and who's on the outing. See heard.h.
    unsigned news[NEWS_WORDS]; // Who has told you theirs, and which chairs you've sat in. See news.h.
    uint32_t folkMet[FOLK_WORDS], folkKnown[FOLK_WORDS]; // Everybody you've said hello to, and everybody you know. See everybody.h.
    unsigned threads; // What was in the bottom drawer. See threads.h.
    unsigned parlors; // Eight rooms, and a book you made up. See parlor.h.
    unsigned together; // Walks for two, nine tricks and a circus. See together.h.
    unsigned teapot;   // Three balls of tea and seven sheep. See teapot.h.
    unsigned wave;     // An umbrella, a tune and a fish with hiccups. See sea.h.
    unsigned playtime; // Six small clouds and a bell that wouldn't. See dawdle.h.
    unsigned topsy;    // Supper, backward, and a lantern that wasn't. See topsy.h.
    unsigned um;       // What everybody forgot, and what's come back. See um.h.
    unsigned skyful, us[2]; // Here I come, and nine stars wherever you put them. See skyful.h.
    unsigned made, fairBest; // By hand, and at the Midwinter Fair. See snowfair.h.
    unsigned lake;     // Osier, seven wishes and a rowing boat. See homecoming.h.
    unsigned band;    // Tunes, and what you play them on. See band.h.
    unsigned year;    // Where the wheel on the green has got to. See seasons.h.
    unsigned spied; // Who you've spotted out and about. See bustle.h.
    unsigned gully; // Snaffle Gully, and what went home. See gully.h.
    unsigned skies, heardTunes[TUNE_WORDS]; // The weather book, and every tune so far. See skies.h.
    unsigned pets;                 // Who you've met and how well you get on. See pets.h.
    unsigned second, thanks;       // Dot's hunt book, and what came of it. See hollow.h.
    unsigned snug, games;          // A fire, five colors, sixteen pictures and three people to beat. See fireside.h.
    unsigned pot;                  // The copper pot, and whether the shops' books are right. See money.h.
    unsigned show, showbook;       // Ribbons, judges, cups and two new plants. See show.h.
    unsigned isles;                // A gap in the stars. See isles.h.
    unsigned fishPay, clubPay;     // Only uncollected parts of first catches and the two club awards.
    unsigned huntPay;              // Coins still tucked in the hunt book, from Brock's pages and Dot's.
    unsigned tackle, shoal[5];     // Whether you've met Fathom, and the longest of each new fish. See tackle.h.
    int boxTune;                   // On the musical box, counted from one
    unsigned arms, oddities, keeping; // Everything in the cellar under the rug. See trove.h.
    unsigned rival; // The Captain's best cap, and what she thinks you'll do. See rival.h.
    unsigned ferryWalk; // Half a Ferry Ticket. Travel left to dry the ink on the last payment.
    unsigned company; // Three newcomers, and which of them moved in. See housemate.h.
    unsigned cottage; // What Talla has built, and the colors. See hillside.h.
    unsigned finery, dressed; // Pretty things, and which of them are on. See finery.h.
    unsigned choir; // The Keeper Under the Water. See choir.h.
    uint16_t roadLife[ROAD_PAGES]; // First sightings along the wardens' road.
    int hushfins, eels, soup, storedHush, storedEels, storedSoup;
    int marchCatch[2], marchBest[2]; // Hushfins, then eels.
    int pupDay; // The sunrise after which the pups were first seen, counted from one.
    uint8_t recovered[FIND_IDS]; // Stable cache ID. Low nibble goods, high nibble coins.
    uint16_t latestNote;   // permanent plate number + 1
    unsigned watched;      // Dangerous creatures seen at a safe distance.
    int partnership, till; // One collected coin per DAY_TICKS units of credit.
    Layout room;
    Tailoring stitching;
    unsigned shore, passRead;
    uint32_t visited[MARK_WORDS]; // Stood at a place, with no claim to have studied it.
    uint32_t roads[MARK_WORDS];   // Destinations copied from actual signposts.
    uint32_t farRead[MARK_WORDS - 2]; // Inscriptions from FAR_MARKS on
    int followPlace;     // waymark ID + 1 while traveling, 0 if inactive
    int viaSign;         // Persistent fork key for the chosen approach, 0 for a footpath.
    MapFlag flagsOnMap[MAP_FLAGS];
    int followFlag; // 1..4 personal, 5 toward the bell, 0 returns to normal guidance
    uint32_t jobs[5];  // Bell board slots. See jobs.c for the word.
    int followWork;    // Slot + 1 while a job owns the needle. Only set in a checkpoint.
    int name[2];       // Twelve letters. See travels.c.
    int travels[LEDGER_LINES];
    uint32_t here, active;
} Save;
typedef struct {
    SETS(DECLARE_VALUE)
    PREFERENCES(DECLARE_TAG)
} Settings;
#undef DECLARE_VALUE
#undef DECLARE_TAG
