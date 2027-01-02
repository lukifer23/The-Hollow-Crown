#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "watch.h"
#include "cutroad.h"
#include "roadlight.h"
#include "hareturn.h"
#include "postscript.h"
#include "inlay.h"
#include "news.h"
#include "heard.h"
#include "hophill.h"
#include "postroads.h"
#include "warmrock.h"
#include "kinds.h"
#include "winds.h"
#include "roost.h"
#include "casebook.h"
#include "yard.h"
#include "convoy.h"
#include "consignment.h"
#include "button.h"
#include "braid.h"
#include "thirdcup.h"
#include "curtain.h"
#include "millrace.h"
#include "haul.h"
#include "hammer.h"
#include "thursday.h"
#include "passage.h"
#include "tallrain.h"
#include "sundrift.h"
#include "trestle.h"
#include "farstep.h"
#include "sleeve.h"
#include "supper.h"
#include "ashbank.h"
#include "bellows.h"
#include "abbey.h"
#include "furnace.h"
#include "audience.h"
#include "palace.h"
#include "whatnext.h"
#define COUNT(a) ((int)(sizeof(a) / sizeof(*(a))))
#define PI 3.14159265f
#define DT (1.f / 60)
#define TALK_RANGE 2.65f
typedef unsigned Color;
typedef struct {
    float x, z;
} Point;
static inline float clamp(float x, float a, float b) {
    return x < a ? a : x > b ? b : x;
}
static inline float dist(float x, float z) {
    return sqrtf(x * x + z * z);
}
enum {
    A = 1,
    B = 2,
    X = 4,
    Y = 8,
    L = 16,
    R = 32,
    SPRINT = 64,
    SHOT = 128,
    UP = 256,
    DOWN = 512,
    LEFT = 1024,
    RIGHT = 2048,
    START = 4096,
    SELECT = 8192,
    WONDER = 16384 // Click either stick: what shall I do next?
};
#if defined(__APPLE__)
// Apple touch-only edges, above the existing pad bits. They travel with
// the input command and do not add a field to the save or replay.
enum {
    CHOOSE_BLADE = 1 << 15, CHOOSE_BOW = 1 << 16,
    CHOOSE_STAFF = 1 << 17, CHOOSE_MAUL = 1 << 18, VIEW_TRIP = 1 << 19,
    PACK_ORIGINAL = 1 << 20, PACK_TREASURE = 1 << 21, PACK_LONGWATCH = 1 << 22,
    PACK_VARIANT = PACK_ORIGINAL | PACK_TREASURE | PACK_LONGWATCH,
    CHOOSE_WEAPON = CHOOSE_BLADE | CHOOSE_BOW | CHOOSE_STAFF | CHOOSE_MAUL
};
#endif
typedef struct {
    float x, z, turn, tilt;
    unsigned held, hit;
} Cmd;
enum {
    TITLE,
    CREATE,
    PLAY,
    TALK,
    PAUSE,
    BOOK,
    OPTIONS,
    CHOICE,
    MAP,
    HELP,
    PAD_CHECK,
    SHOP,
    SUPPLIES,
    ANGLING,
    PANTRY,
    WEAVING,
    DRESSING,
    NAMING,
    CARILLON,
    FIELD_GUIDE,
    SLUICE,
    REVEAL,
    FERRY,
    SKATING,
    MOVES,
    SUNMARKS,
    PLAYBILL,
    AIRMAIL,
    ALBUM,
    ROOT_RUN,
    FOX_REPLY,
    WAYSIDE,
    SURVEY_GLASS,
    LOCK_PILOT,
    WATER_CHOICE,
    PAPER_FLEET,
    KEEPSAKES,
    ROSE_WINDOW,
    CONTENTS,
    RECAP,
    CABLE,
    ARRANGE,
    READING,
    POTTERY,
    WIND_TALE,
    SKY_LIFT,
    SIGNPOST,
    CART_BOOK,
    CLOCK_FACE,
    WAYBILL,
    STAR_SCOPE,
    SWITCHBOARD,
    TRAVELS,
    LAMP_TABLE,
    TIDE_ROPES,
    BLUE_SIGNAL,
    TRACK_BOOK,
    WATER_DOORS,
    WINDOW_ROPES,
    WATER_LIGHT,
    BELL_CHOICE,
    OAR_BOUT,
    INN_BOOK,
    SWEET_COUNTER,
    COTTAGE_BOOK,
    BIG_QUESTION,
    MUDDY_KNEES,
    FORGE_HEAT,
    CART_SCALES,
    SLOW_PULL,
    PAN_STACK,
    LAKE_LIGHTS,
    LOW_SONG,
    DAWN_CHOICE,
    FINALE,
    FINERY_BOX,
    FAR_MAP,
    MONEY,
    STEWPOT,
    FISH_BOOK,
    SHOW_TABLE,
    WHAT_NEXT,
    TABLE_GAMES, // In the Snug. See fireside.h
    SWATCHES,
    BAND_PAGE, // Whatever you play. See band.h
    TRICKS_PAGE, // Three signals and somebody watching. See together.h
    FAIR_GAME,   // Hoops, a bell and snowballs. See snowfair.h
    MAKING_PAGE, // Fifteen things to make by hand
    POT_FLIGHT,  // Twelve rings of steam. See teapot.h
    POT_CHOICE,  // Where to? See sea.h
    WING_PAGE,   // Who shall we go up with? See winds.h
    ROUND_PAGE,  // Up there
    COUNT_PAGE,  // One elephant, two elephants. See peak.h
    LABEL_PAGE,  // Whose is this one?
    WATCH_PAGE,  // Sit very still. See kinds.h
    CLASS_PAGE,  // You're the teacher. See warmrock.h
    NEST_PAGE,
    SORT_PAGE,   // Six letters. See postroads.h
    HILL_GLIDE,  // Lesson one. See hophill.h
    HILL_TALL,   // And how big to be
    STAR_PAGE,   // Nine stars, wherever you like. See skyful.h
    CASE_PAGE,   // One spread at a time. See casebook.h
    YARD_PAGE,   // The wardens’ practice floor. See yard.h
    BRAID_PAGE,  // Bobbin’s finder and the traveling party
    GREEN_PAGE,  // Under the Green Water
    MILL_PAGE,   // Three Schools of Magic
    WORKSHOP,    // Talla, preparations and the loose hammer
    THURSDAY,   // Knot and the traveling fair
    SHIP_PAGE,  // A ship with a kitchen
    RAIN_PAGE,  // Follow the bells inland from the Long Table
    SAND_PAGE,  // One minute between the two shifts
    QUAY_PAGE,  // Two Doors Down
    FARSTEP_PAGE, // One Tree Behind
    SLEEVE_PAGE, // Threads Together
    SUPPER_PAGE, // Home by Supper
    ASH_PAGE,
    GREY_PAGE,
    ABBEY_PAGE,
    FURNACE_PAGE,
    AUDIENCE_PAGE,
    PALACE_PAGE,
    HAUL_PAGE,
    MY_TRIP, TRIP_CLUE, TRIP_STEP, MY_GUIDE, PORTRAIT_PAGE, ESCORT_PAGE, PARCEL_PAGE, BUTTON_PAGE
};
enum { QUESTS, PACK, SKILLS, OUTFITS, FRIENDS, BOOK_TABS };
enum { HARE, BELLWING, PETS };
enum {
    Q_BELL = 0,
    Q_LAMP = 1,
    Q_SCORE = 2,
    Q_ROAD = 3,
    Q_RIDE = 4,
    Q_WILD = 5,
    Q_RIVER = 6,
    Q_LEDGER = 7,
    Q_RIME = 8,
    Q_FEN = 9,
    Q_SKY = 10,
    Q_SIGNALS = 11,
    Q_QUILT = 12,
    Q_ROOTS = 13,
    Q_PETALS = 14,
    Q_VANISHED = 15,
    Q_WORKS = 16,
    Q_FLEET = 17,
    Q_WINDOW = 18,
    Q_GARLAND = 19,
    Q_SHEEP = 20,
    Q_TABLE = 21,
    Q_CABLE = 22,
    Q_TERN = 23,
    Q_POTS = 24,
    Q_WINGS = 25,
    Q_SHADOW = 26,
    Q_TOR = 27,
    Q_CART = 28,
    Q_ORBITS = 29,
    Q_VESPER = 30,
    Q_AMBER = 31,
    Q_BASKET = 32,
    Q_LISTENER = 33,
    Q_PRINTER = 34,
    Q_KNOCK = 35,
    Q_LIGHT = 36,
    Q_WATERBELL = 37,
    Q_TRACKS = 38,
    Q_KEEPER = 39,
    Q_EMBER = 40,
    Q_DEEP = 41,
    Q_COAST = 42,
    Q_CITY = 43,
    Q_MEETING = 44,
    Q_STARS = 45,
    Q_TEAPOT = 46,
    Q_WAVE = 47,
    Q_PLAY = 48,
    Q_TOPSY = 49,
    Q_UM = 50,
    Q_SKYFUL = 51,
    Q_POST = 52,
    Q_WARM = 53,
    Q_KINDS = 54,
    Q_WINDS = 55,
    Q_PEAK = 56,
    Q_CROSS = 57,
    Q_ROOST = 58,
    Q_NIGHT = 59,
    Q_CASE = 60,
    Q_MINUTE = 61,
    Q_TRIALS = 62,
    Q_POCKETS = 63,
    Q_THIRD = 64,
    Q_CURTAIN = 65,
    Q_SCHOOL = 66,
    Q_HAMMER = 67,
    Q_THURSDAY = 68,
    Q_VOYAGE = 69,
    Q_TALLRAIN = 70,
    Q_SUNDRIFT = 71,
    Q_TRESTLE = 72,
    Q_FARSTEP = 73,
    Q_SLEEVE = 74,
    Q_SUPPER = 75,
    Q_ASHBANK = 76,
    Q_BELLOWS = 77,
    Q_DEBT = 78,
    Q_FURNACE = 79,
    Q_AUDIENCE = 80,
    Q_WINTER = 81,
    Q_WATCHFIRE = 82,
    Q_WHEEL = 83,
    Q_LID = 84,
    Q_TEETH = 85,
    Q_DRIVER = 86,
    Q_ADDRESS = 87,
    Q_BUTTON = 88,
    Q_LAST_CART = 89,
    Q_RUFUS = 90,
    Q_TURN = 91,
    Q_POSTSCRIPT = 92,
    QUEST_COUNT
};
#include "storypages.h"
#include "seasons.h"
#include "band.h"
#include "parlor.h"
#include "together.h"
#include "homecoming.h"
#include "snowfair.h"
#include "teapot.h"
#include "sea.h"
#include "dawdle.h"
#include "topsy.h"
#include "um.h"
#include "skyful.h"
enum { SIDE_WORDS = 4, TUNE_WORDS = 8 }; // Room for 128 notices, and 256 tunes
typedef struct {
    StoryPages chapters;
    uint32_t sides[SIDE_WORDS]; // One bit each
} BoardNews;
enum { LIST_SIDES = 55 }; // Notices after the stories, numbered from QUEST_COUNT
enum { LIST_ALL, LIST_OPEN, LIST_HERE, LIST_ASIDE, LIST_DONE, LIST_FILTERS };
typedef struct {
    // Snapshot of the visible pages while the simulation is paused.
    int from, focus, filter, cursor, count;
    int totals[LIST_FILTERS], ids[QUEST_COUNT + LIST_SIDES], metres[QUEST_COUNT];
    StoryPages complete, missing, visible;
    bool leads, work;
    int prior;
    int slip, reply, letGo; // Work page only. The reply is the job just paid.
    int choosing, answer;   // The three answers are up, and the one under your thumb
    bool wrong;             // The reply is the other one
} QuestList;
typedef enum {
    UI = 1,
    BELL,
    STEEL,
    CHIME,
    HURT,
    MAGIC,
    FOOT,
    ROAR,
    SPLASH,
    BIRD,
    TONE_LOW,
    TONE_MIDDLE,
    TONE_HIGH,
    TONE_TOP,
    LOOSE,
    SWEEP,
    RUSTLE,
    LAND,
    TONGS,
    DOWNSTROKE,
    WEIGHT,
    BELL_DROP,
    WHIRL,
    TRUE_NOTE,
    FROST_SOUND,
    SHATTER_SOUND,
    THREAD_ONE,
    THREAD_TWO,
    THREAD_THREE,
    DIVE_CALL,
    DIVE_TOUCH,
    GOOSE_CALL,
    OWL_CALL,
    IBEX_CALL,
    KETTLE_CALL,
    SHEPHERD_CALL,
    SAILBACK_CALL,
    KING_CALL,
    GUEST_CALL,
    GLASS_CALL,
    WOOD_LOW,
    WOOD_HIGH,
    OVEN_DOOR,
    DEEP_BELL,
    MOTH_TICK,
    OWL_WHIRR,
    OTTER_CHIRP,
    CURTSEY_PIPE,
    HUSH_PLOP,
    HORN_LOW, // Perrin's
    HORN_MIDDLE,
    HORN_NOTE,
    RIBBIT, // Eight neighbors, four voices
    SEAL_BARK,
    SQUEAK,
    SNUFFLE,
    SOFT_COO,
    PAN_DONG, // Number Nine
    FAR_THUNDER, // Miles away. It's only loud.
    FOG_HORN,
    WAY_RING, // Ting-a-ling. Every waybell has its own
    SQUAWK,
    PURR,
    WOOF, // From a very long way down
    CRUNCH,
    PLOP, // Something's gone in the pot
    BLORP,
    NIP_PORT,     // One whistle from the bow
    NIP_STARBOARD, // Two
    BAND_NOTE // Whichever one it is, on whatever you're holding. See band.h
} SoundCue;
// These IDs are part of the persistent world format.
enum {
    FIELD = 0,
    VAULT = 1,
    INN = 2,
    HOME = 3,
    HUSH = 4,
    RILL = 5,
    ARCHIVE = 6,
    WINDMERE = 7,
    BELLWATER = 8,
    LEDGER = 9,
    SPINE = 10,
    TRAINING = 11,
    KITE_SEA = 12,
    BLACKROOT = 13,
    PUMP_HALL = 14,
    RAIN_STAIR = 15,
    PAPER_LOCK = 16,
    FLOODGATE = 17,
    SCHOOLROOM = 18,
    GREAT_HALL = 19,
    SCRIPTORIUM = 20,
    SHIELD_FORGE = 21,
    WATCH_MESS = 22,
    ORRERY = 23,
    TIDE_GLASS = 24,
    EMBER_RISE = 25,
    POST_LOFT = 26,
    MERIDIAN = 27,
    HOURWELL = 28,
    UNDERFAIR = 29,
    NIGHT_ROOM = 30,
    BELLBOUGH = 31,
    OWLHOLD = 32,
    MARCH = 33,
    CHOIR = 34,
    CRYPT = 35,
    BRIAR = 36,
    THORNWILD = 37,
    THORN_COURT = 38,
    ROADHOUSE = 39,
    INN_CELLAR = 40,
    EMBERFALL = 41,
    LISTENING_MINE = 42,
    OLD_WORKINGS = 43,
    UNDERDEEP = 44,
    PILLOW = 45,
    UNLIT_ROOMS = 46,
    GLASS_COAST = 47,
    TIDE_CAVES = 48,
    OBSERVATORY = 49,
    LOOKING_ROOMS = 50,
    KINGS_REST = 51,
    LONG_HALL = 52,
    SUN_LOFT = 53,
    ARMORY = 54,
    ROUND_ROOM = 55,
    SUN_STORE = 56,
    BAD_WINTER = 57,
    SWEET_SHOP = 58, // Six houses in Brindlewick. See homes.h.
    TALLA_KITCHEN = 59,
    TOR_ROOM = 60,
    CAT_HOTEL = 61,
    LOST_PROPERTY = 62,
    CLOCK_ROOM = 63,
    COTTAGE_LOFT = 64, // Yours, once Talla has built them. See hillside.h.
    SUNROOM = 65,
    NET_LOFT = 66, // Four in Saltwake and three in the Common Tree. See callers.h.
    CHOWDER_HOUSE = 67,
    CRAB_HOMES = 68,
    TIDE_ROOM = 69,
    TOP_BAKERY = 70,
    ECHO_ROOM = 71,
    ROPE_ROOM = 72,
    TOAST_ROOM = 73, // Three each in Emberfall, Hushwater and King's Rest. See visits.h.
    HAT_ROOM = 74,
    BUBBLE_ROOM = 75,
    QUIET_ROOM = 76,
    NEWT_ROOM = 77,
    BOOK_ROOM = 78,
    PAINT_ROOM = 79,
    TOY_ROOM = 80,
    COCOA_ROOM = 81,
    GULLY = 82,
    TREASURE_HALL = 83, // Under your rug. See trove.h.
    BIG_ROOM = 84,      // Through the new door in the cottage. See pets.h.
    BACK_YARD = 85,
    STARLESS = 86, // The first of the Starless Isles. See isles.h.
    SNUG = 87,     // Behind the bookcase in the big room. See fireside.h.
    CROOKED_FIELD = 88, // The four hollows in Dot's book. See hollow.h.
    DRIPPING_POOL = 89,
    DRAUGHTY_CORRIE = 90,
    HUMMING_HOLLOW = 91,
    MILL_ROOM = 92, // Eight that had been shut all along. See parlor.h.
    DRUM_ROOM = 93,
    CRUMB_ROOM = 94,
    LUTE_ROOM = 95,
    COAT_ROOM = 96,
    BINDING_ROOM = 97,
    BUCKET_ROOM = 98,
    KNOCK_ROOM = 99,
    OSIER_TOWN = 100, // Upstairs. See homecoming.h.
    TIN_ROOM = 101,
    BOAT_ROOM = 102,
    GLASS_ROOM = 103,
    SNOW_FAIR = 104, // Up the lane from the yard. See snowfair.h.
    SHED_ROOM = 105,
    HALFWAY = 106, // Halfway Rock. See teapot.h.
    TEAPOT_ROOM = 107,
    DRIP_END = 108, // With the sea on the ceiling. See sea.h.
    HIGH_TIDE = 109,
    DAWDLE = 110, // It's playtime. See dawdle.h.
    LONG_HALLWAY = 111,
    TOPSY = 112, // Hold on to your hat. See topsy.h.
    TOPSIDE = 113,
    UM = 114, // It's on the tip of my tongue. See um.h.
    BACK_CUPBOARD = 115,
    DARK_BIT = 116, // Round the back of Nought's. See skyful.h.
    HOP_HILL = 117, // Over the stile from the yard. See hophill.h.
    SORTING_ROOM = 118, // Under the old tower. See postroads.h.
    OLD_ROAD = 119,
    WARM_ROCK = 120, // Past the end of it. See warmrock.h.
    AIRING = 121, // A cupboard, a long way up. See winds.h.
    REED_LOFT = 122, // In the shelter of the east bank
    DRAGON_HOUSE = 123, // Built beside the little cottage
    WEST_ROOM = 124, // A room of your own in King's Rest
    DRILL_YARD = 125, // Under the west roof of Owlhold
    WEIGH_HOUSE = 126, // In the drying house at Saltwake
    DROWNED_STAGE = 127, // Through the actors’ stair under Osier
    NURSERY = 128, // Behind the east bank of Osier
    SHIP_DECK = 129,
    GALLEY = 130,
    TALLRAIN = 131,
    SUNDRIFT = 132,
    UNDERGLASS = 133,
    TRESTLE = 134,
    FARSTEP = 135,
    PEAR_YARD = 136,
    ASHBANK = 137,
    CINDER_CUT = 138,
    GREY_MILE = 139,
    BELLOWS_HALL = 140,
    BIRCH_LOFT = 141,
    REED_VAULT = 142,
    KILN_YARD = 143,
    GLASS_ABBEY = 144,
    CHOIR_LOFT = 145,
    SOUNDING_WELL = 146,
    FIRST_FURNACE = 147,
    SUNK_STORE = 148,
    CROCUS_RUN = 149,
    RELAY_ROOM = 150,
    HIGH_WALK = 151,
    WINTER_COURT = 152,
    PLUMB_CELLAR = 153,
    LOWER_GEAR = 154,
    UPPER_GEAR = 155,
    WINTER_TABLE = 156,
    TOOTH_GAP = 157, // Behind the striped gate. See watch.h.
    TOLL_CUT = 158, // The sheltered side stays behind the gold line.
    HARES_TURN = 159, // The post road, with an optional practice ground to the north.
    AREAS
};
typedef struct {
    const char *name;
    float width, depth;
    bool underground;
} Place;
extern const Place places[AREAS];
enum {
    KEEPER,
    SMITH,
    INNKEEPER,
    TRADER,
    SHEPHERD,
    PIP,
    SAGE,
    GUARD,
    HEALER,
    STRANGER,
    TRACK,
    TOWER,
    CHEST,
    DOOR,
    COTTAGE,
    FISH,
    HERB1,
    HERB2,
    HERB3,
    HERB4,
    GARDEN,
    SUN,
    MOON,
    STAR,
    NEST,
    EXIT,
    HEARTH,
    BED,
    RETURN,
    STORE,
    LEAVE,
    LOOM,
    BURROW,
    LANTERN,
    HIVE1,
    HIVE2,
    GLASS1,
    GLASS2,
    HUSH_UP,
    WATER_WAY,
    LIGHT_WAY,
    SEAL,
    WELL,
    RILL_BACK,
    VALVE,
    ARCHIVE_BACK,
    MIRROR_A,
    MIRROR_B,
    MIRROR_C,
    MIRROR_D,
    MIRROR_E,
    LENS,
    MEMORY,
    TALLY,
    CHIMES,
    WEST_ROAD,
    EAST_ROAD,
    WIND_BACK,
    FALLS_BACK,
    WHITE_MILL,
    HONEY_ORCHARD,
    WISH_POOL,
    HERON_RISE,
    PADDLE_HOUSE,
    GLASS_BANK,
    FOAM_SHELF,
    DRY_FORD,
    AMA,
    ROWAN,
    APPLE_RED,
    APPLE_GOLD,
    APPLE_GREEN,
    ORLA,
    WEST_CISTERN,
    EAST_CISTERN,
    TIDE_DOOR,
    TIDE_STAIR,
    NIM,
    WEST_DOCK,
    EAST_DOCK,
    NORTH_DOCK,
    IRON_DOCK,
    GLASS_DOCK,
    SKY_DOCK,
    WEST_BELL,
    EAST_BELL,
    COUNTER,
    DIADEM,
    NORTH_ARCH,
    SOUTH_ARCH,
    YARA,
    SKATES,
    RIME,
    AERIE,
    GONG,
    WIND_SHELTER,
    WATCH_DOOR,
    WATCH_EXIT,
    HOURGLASS,
    PARADE_DRUM,
    FOREST_ROAD,
    MOSS_ARCH,
    WICK,
    OLD_TREE,
    BAKER,
    LUTE,
    DYER,
    BINDERY,
    NIGHT_WELL,
    FOX_PERCH,
    MILL_UP,
    LOCK_DOOR,
    STAIR_DOOR,
    ROYAL_SEAL,
    HEART_PUMP,
    STAIR_BACK,
    VEIL_UP,
    DRIFTWOOD,
    EAST_WHEEL,
    LOCK_BACK,
    HELM,
    PURL_DEN,
    POST_STAMP,
    SEAL_BACK,
    SCHOOL_ROLL,
    CHANNEL_FORK,
    SPAN_UP,
    FOLDING_BENCH,
    EDA,
    JORY,
    CLASS_EXIT,
    LARK_SLATE,
    ROSE_GLASS,
    CLASS_PANTRY,
    BLUE_JUG,
    BESS,
    KIT,
    SALT_ROOST,
    REED_BEACON,
    KITE_BEACON,
    LOFT_BEACON,
    STORY_CHAIR,
    CLOSET,
    GILT_KID,
    ROPE_DRUM,
    LOW_CALL,
    HIGH_CALL,
    HALL_DOOR,
    INK_DOOR,
    SHIELD_DOOR,
    MESS_DOOR,
    HALL_OUT,
    INK_OUT,
    SHIELD_OUT,
    MESS_OUT,
    HALL_NORTH,
    INK_EAST,
    INK_WEST,
    MESS_EAST,
    WEST_MAT,
    SUN_DAIS,
    WAX_PLATE,
    PEN_PLATE,
    STAMP_BLOCK,
    TRIP_HAMMER,
    LAST_BOWL,
    TINY_BOOTS,
    NOTICEBOARD,
    CART_HIGH,
    CART_MID,
    CART_LOW,
    SKY_STAIRS,
    SKY_WEST,
    SKY_EAST,
    SKY_DIAL,
    SKY_LOG,
    TIDE_OUT,
    TIDE_HATCH,
    TIDE_ROW,
    TIDE_COLUMN,
    TIDE_TABLE,
    GLASS_STEP,
    WAVE_STEP,
    RISE_OUT,
    RISE_HATCH,
    RISE_ANVIL,
    RISE_SPARK,
    RISE_WICK,
    RISE_WIND,
    LOFT_LEFT,
    LOFT_RIGHT,
    LOFT_LADDER,
    LOFT_CRADLE,
    DIAL_RETURN,
    WING_TRACT,
    MOON_SOCKET,
    STAR_SOCKET,
    SUN_SOCKET,
    WELL_GATE,
    WELL_RETURN,
    RELIEF_BELL,
    SUMMON_BELL,
    WING_SIGNAL,
    HORN_SIGNAL,
    WELL_LIFT,
    COURT_LIFT,
    HOBB,
    AMBER_WAGON,
    HOOF_CHALK,
    FERRY_BOOTS,
    TOLL_STAIR,
    BARGE_STAIR,
    FAIR_OUT,
    BOAT_OUT,
    FAIRE_VOICE,
    FREIGHT_1,
    FREIGHT_2,
    FREIGHT_3,
    FREIGHT_4,
    FREIGHT_5,
    FREIGHT_6,
    SHORT_PAN,
    LONG_PAN,
    IRIS_WAIN,
    PENNY,
    TOLL_RULE,
    BASS_ROOT,
    TREBLE_ROOT,
    COPPER_BAND,
    BREAD_ROOT,
    NIGHT_SHUTTER,
    NIGHT_EXIT,
    LOST_PLANS,
    NIGHT_PRESS,
    WATER_SIGHT,
    FIRE_SIGHT,
    POST_SIGHT,
    FORGE_STRAP,
    HALL_LINING,
    SIEVE,
    CHIMNEY_SHELF,
    FERRY_PURSE,
    LOCK_BOX,
    LARCH_GATE,
    BOUGH_GATE,
    TANSY,
    COPY_BELL,
    REED_BELL,
    HIGH_RELAY,
    JOSS,
    EVENING_POT,
    FERRY_SIGN,
    MENDER_BENCH,
    FIRST_SPLICE,
    SOUNDING_POST,
    RAIN_GAUGE,
    HOLD_DOOR,
    HOLD_OUT,
    BROCK,
    DOT,
    ROAD_TABLE,
    WATCH_LOG,
    SLEDGE_GROOVE,
    SOCK_PEGS,
    HOLD_STOVE,
    ROAD_LAMP,
    BIG_WOLF,
    MARCH_DOOR,
    MARCH_OUT,
    SEDGE,
    POLLARD,
    ROW_ROPES,
    MARKET_ROPES,
    STREET_ROPES,
    SIGNAL_LAMP,
    MARCH_BELL,
    BELL_RUNNERS,
    BELL_HEART,
    CUP_HOOKS,
    OLD_YOKES,
    RED_STEPS,
    DOTS_LOG,
    TRACK_POST,
    TRACK_TURN,
    TRACK_HALL,
    TRACK_ROW,
    TRACK_STAIR,
    HOLT,
    QUAY_LINE,
    STEP_LINE,
    WARDEN_BOARD,
    CHOIR_STEPS, // The bottom of the red steps, once Joss has a boat there.
    CHOIR_OUT,
    LOW_LOCK,
    MIDDLE_LOCK,
    HIGH_LOCK,
    RIVER_WARDEN,
    CHANGE_ROPES_SITE,
    WATER_WALL,
    PALACE_PIPE,
    BREATH_GRATE,
    OAR_RACK, // Padded at both ends. Nobody has to.
    CRYPT_DOOR, // Nor this. A sign says so.
    CRYPT_OUT,
    OSIER_SHELF,
    TIDE_BOOK,
    SIDE_BOLT,
    WEST_CHEST,
    EAST_CHEST,
    CLASP_STAND,
    FROST_TUB, // Joss's rain tub, in Bellbough
    ICE_STONES,
    COURT_CHEST,
    POND_STONES,
    ISLET_CHEST,
    BRIAR_GATE, // Nobody is ever sent here. A red sign says so.
    BRIAR_OUT,
    POST_BOOK,
    POST_KETTLE,
    HOLLOW_STUMP,
    LOST_CART,
    HEDGE_BED,
    WILD_GATE, // Past where Old Hedge sat down
    WILD_OUT,
    HUNT_BOOK, // On its stand at Owlhold
    CAMP_KETTLE,
    OLD_SLED,
    THISTLE, // Got here first, and has a plan with a net
    WILD_SIGN, // Three for each quarry, in the order they are read
    WILD_SIGN_END = WILD_SIGN + 8,
    THORN_DOOR, // North end. It opens for a Thorn Warden.
    COURT_OUT,
    KEEP_ORDER,
    COURT_LAMP,
    THORN_THRONE,
    SALE_BOARD, // Outside the shuttered inn at Bellwater
    HETTIE,
    INN_DOOR,
    MEND_GARDEN_SITE,
    INN_EXIT,
    INN_DESK,
    MEND_HEARTH_SITE,
    MEND_KITCHEN_SITE,
    MEND_ROOMS_SITE,
    MEND_STABLE_SITE,
    BRAM,
    FIG,
    FIRST_GUEST, // Three friends at a time. Who they are changes every morning.
    INN_HATCH = FIRST_GUEST + 3,
    CELLAR_STAIRS,
    CELLAR_CASK,
    EMBER_GATE, // The crack in the White Spine that never has any snow in it
    EMBER_OUT,
    ONDRA,
    NUB,
    FORGE_BELLOWS,
    HOT_SPRING,
    FIVE_HOOKS,
    MINE_LIFT,
    MINE_UP,
    CART_WEIGHTS,
    GLASS_SEAM,
    SHALE,
    LISTEN_WALL,
    DRILL_RIG,
    DRILL_TOOTH,
    WORKINGS_GATE, // Optional, and signed in very large letters
    WORKINGS_OUT,
    WORK_LAMP,
    TALLY_BOARD,
    CLINKER_CHEST,
    TOOL_CHEST,
    COLOSSUS_SEAT,
    DEEP_LID, // A round lid in the listening mine, with a knitted cover
    DARK_NICHE,
    DEEP_UP,
    NOD,
    TUCK,
    PAN_SHELF,
    LAKE_STONE,
    WARM_BED,
    LETTER_RACK,
    SEVEN_STEPS,
    PILLOW_DOOR,
    PILLOW_OUT,
    EIDER,
    LOW_SEAT,
    SEA_CRACK,
    UNLIT_GATE, // Optional, and signed very quietly
    UNLIT_OUT,
    UNLIT_LAMP,
    UNLIT_WALL,
    LANTERN_CHEST,
    BLANKET_CHEST,
    SMALL_DIM,
    COAST_OUT, // Up through the gap, and out into the sun
    MARRAM,
    BOOM, // Good morning!
    KILN,
    BEACH_SHELL, // Blow it and the sea turns round.
    ROCK_POOL,
    GULL_NEST,
    SAFE_NET,
    TIDE_MARKS,
    CAVE_MOUTH,
    RAFT_OUT,
    RAFT_HOME,
    ISLE_SHELL,
    STAR_DOOR,
    LONG_VIEW,
    CAVE_OUT,
    CAVE_LAMP,
    LOOK_GATE, // Optional, and signed
    STAR_OUT,
    STAR_WINDOW,
    SUN_STAND, // Three of them
    OLD_PICTURE = SUN_STAND + 3,
    LOOK_OUT,
    LOOK_LAMP,
    SHELL_CHEST,
    FRAME_CHEST,
    LAST_MIRROR,
    CITY_RAFT, // Six doors and two bathtubs
    QUAY_RAFT,
    POSY,
    WARM_PIPE,
    BETTANY,
    CITY_CLOCK,
    YEAR_NOTICE,
    QUAY_CAT,
    PALACE_DOOR,
    ARMORY_GATE, // Optional, and signed
    PALACE_OUT,
    QUILL,
    TAKE_NUMBER,
    LETTER_HOLES,
    VOICE_HORN,
    LOFT_STAIRS,
    GOLD_CHAIR,
    LOFT_DOWN,
    RING_HANDLE, // Three of them
    LOFT_WINDOW = RING_HANDLE + 3,
    ARMORY_OUT,
    ARMORY_LAMP,
    POLISH_CHEST,
    HELMET_CHEST,
    LAST_ARMOR,
    ROUND_DOOR, // Behind the big gold chair
    WINTER_DOOR, // Optional, and signed
    RIME_QUAY,
    SQUARE_GUEST, // Five of them, on their way in
    ROUND_OUT = SQUARE_GUEST + 5,
    ROUND_WORDS,
    PLACE_SEAT, // Five of those as well
    SIXTH_PLACE = PLACE_SEAT + 5,
    QUILL_STAND,
    BETTANY_STAND,
    STORE_STAIRS,
    STORE_UP,
    SUN_TANK,
    SHARED_WHEEL,
    RETURN_WHEEL,
    TOWN_ROPE,
    WINTER_OUT,
    WINTER_LAMP,
    SLEDGE_CHEST,
    STOVE, // Four, and all of them cold
    SNOWDROP = STOVE + 4,
    DAWN_LIGHT, // Eight, and only for somebody who has been before
    HILL_SEAT = DAWN_LIGHT + 8,
    HOUSE_DOOR, // Six of each, in the order of the households
    HOUSE_OUT = HOUSE_DOOR + 6,
    KITTEN = HOUSE_OUT + 6,
    DILLY = KITTEN + 6,
    TOFFEE_PULL,
    PIPS_NOTE,
    EGG_LEVER, // And toast, and butter
    SMITHS_PEGS = EGG_LEVER + 3,
    TOR_SITE,
    PAPER_SHADE, // Goose, hare, stag
    TOR_WINDOW = PAPER_SHADE + 3,
    TIBB,
    CAT_BASKETS,
    GUEST_BOOK,
    MABEL,
    LOST_THING, // Sock, whistle, tiny book
    LOST_SHELF = LOST_THING + 3,
    COBB,
    CLOCK_DIAL, // Tall, round, cuckoo
    SPRING_DRAWERS = CLOCK_DIAL + 3,
    COTTAGE_PLANS,
    ATTIC_LADDER,
    ATTIC_DOWN,
    ATTIC_GLASS,
    ATTIC_SHELF,
    ATTIC_BED,
    ATTIC_WEB,
    PORCH_SWING,
    SUN_DOOR,
    SUN_OUT,
    SUN_POT, // Four of them
    SUN_NOTE = SUN_POT + 4,
    JUNIPER, // Three newcomers. See housemate.h.
    HOLLIS,
    PERRIN,
    PIE_PLATE, // Three
    PIN_GOOSE = PIE_PLATE + 3,
    MAP_CORNER, // Three
    MAP_FLAG = MAP_CORNER + 3, // Three
    HORN_PEDAL = MAP_FLAG + 3, // Three
    GREEN_ARCH = HORN_PEDAL + 3,
    GARDEN_MATE, // The same person, by day and by night
    INDOOR_MATE,
    BURDOCK, // The Muddy Knees Club. See trades.h.
    PLOT, // Four
    SEAM_ROCK = PLOT + 4, // Six
    SPOOR = SEAM_ROCK + 6, // Five. Each is wherever the feet have got to.
    SPOOR_LAST = SPOOR + 4,
    HOMELY, // Six. One more thing to do in each house.
    WAYBELL = HOMELY + 6, // One for each place on the world map, in the same order. See waybell.h.
    WAYBELL_LAST = WAYBELL + 34,
    CALL_DOOR, // Seven of each, in the order of callers.h
    CALL_OUT = CALL_DOOR + 7,
    CALL_AGAIN = CALL_OUT + 7,
    NETTLE = CALL_AGAIN + 7,
    NET_ROPE, // Red, blue, green
    BRIM = NET_ROPE + 3,
    WINKLE,
    CRAB_HOUSE, // Teapot, jam jar, mitten
    EBB = CRAB_HOUSE + 3,
    TIDE_LIFT, // Chair, cushion, cat
    MADDER = TIDE_LIFT + 3,
    HARK,
    ECHO_JAR, // Barn, well, mountain, but nobody has labelled them
    ECHO_HOLE = ECHO_JAR + 3,
    TWILL = ECHO_HOLE + 3,
    SMALL_BELL, // Red, gold, green, blue
    SMALL_BELL_LAST = SMALL_BELL + 3,
    VISIT_DOOR, // Nine of each, in the order of visits.h
    VISIT_OUT = VISIT_DOOR + 9,
    VISIT_AGAIN = VISIT_OUT + 9,
    POP = VISIT_AGAIN + 9,
    PURL,
    WOOL_STOP, // Armchair, clock, teapot, window, stove
    SUDS = WOOL_STOP + 5,
    NIBBLE,
    LULL,
    BLANKETS,
    COT, // Three
    MUMBLE = COT + 3,
    MOON_SWAP, // Four, one between each book and the next
    DAB = MOON_SWAP + 4,
    PAINT_SPOT,
    RATCHET,
    WIND_UP, // Snail, duck, mouse
    FUDGE = WIND_UP + 3,
    IVI_FRAMES, // See wilds.h
    GULLY_GATE, // Snaffle Gully, off the White Spine. See gully.h
    GULLY_OUT,
    GULLY_LAMP,
    POCKET,
    HEAP,
    MA_STAND,
    GULLY_CHEST,
    PEG, // Three washing lines
    ODD_PLACE = PEG + 3, // Twenty-four hiding places, and twenty-four small things. See trove.h
    KEEPING = ODD_PLACE + 24,
    CELLAR_HATCH = KEEPING + 24,
    CELLAR_OUT,
    ARM_ARCH,
    PLINTH = ARM_ARCH + 4,
    SET_WALL = PLINTH + 12,
    VELVET_MOLE = SET_WALL + 3,
    CELLAR_GUEST,
    IZZY_BARR, // The weather station. See skies.h
    WEATHER_HEN,
    SNOW_HEAP,
    MUSIC_BOX,
    WEATHER_SEAT,
    BIG_DOOR, // Four new friends. See pets.h
    BIG_OUT,
    YARD_DOOR,
    YARD_OUT,
    STELLUM,
    NUT_JAR,
    STEP_UP,
    CLAUDE,
    CAT_BRUSH,
    SASHA,
    DOG_BOWL,
    DOG_BALL,
    DOG_LEAD,
    ANDARNA,
    STIR_POT, // The copper range. See cooking.h
    FATHOM,   // Gone fishing. See tackle.h
    FISH_SPOT,
    FISH_TANK = FISH_SPOT + 6,
    SHOW_JUDGE, // The Muddy Show. See show.h
    SHOW_BENCH,
    HOMEWARD_LAMP = SHOW_BENCH + 3, // Rime's lamp, and the isle that it's for. See isles.h
    ISLE_FLIGHT,
    NOUGHT,
    LAST_STAR,
    SNEEZY_BUCKET,
    HIGH_STAR,
    RUNAWAY,
    GAME_SPOT = RUNAWAY + 3,
    ISLE_KETTLE = GAME_SPOT + 6,
    ISLE_EDGE,
    SNUG_DOOR, // The room in the tower. See fireside.h
    SNUG_OUT,
    SNUG_FIRE,
    SNUG_CHAIR,
    SNUG_TABLE,
    SNUG_BOOK,
    SNUG_GUEST,
    SECOND_BOOK, // Dot's hunt book. See hollow.h
    FIRST_CLUE,
    HOLLOW_GATE = FIRST_CLUE + 12, // Three for each of the four
    HOLLOW_OUT = HOLLOW_GATE + 4,
    HOLLOW_LAMP = HOLLOW_OUT + 4,
    HOLLOW_FIND = HOLLOW_LAMP + 4,
    HOLLOW_REST = HOLLOW_FIND + 4, // Whatever's asleep
    HOLLOW_DOOR = HOLLOW_REST + 4,
    HARP_PEG = HOLLOW_DOOR + 3,
    HOLLOW_LAST = HARP_PEG + 3,
    BOTTOM_DRAWER, // At Lost Property. See threads.h
    DADS_HAT,
    YEAR_WHEEL, // On the green, by the weather station. See seasons.h
    YEAR_CHOCK,
    FIRST_LEAF, // Three places, one after another
    FIRST_FLAKE = FIRST_LEAF + LEAF_HOPS,
    FIRST_BUD,
    BUD_WATER,
    YEAR_SPOT, // Two for each season
    YEAR_LAST = YEAR_SPOT + YEAR_SIGHTS - 1,
    QUAVER, // On the green. See band.h
    BANDSTAND,
    PARLOR_DOOR, // The two in Saltwake. The other six were always doors. See parlor.h
    PARLOR_OUT = PARLOR_DOOR + 2,
    PARLOR_AGAIN = PARLOR_OUT + 8,
    BARLEY_KEEPER = PARLOR_AGAIN + 8,
    TUMBLE,
    CRUMB_BAKER,
    FRET,
    GALOSH,
    VELLUM,
    BOSUN_PLUM,
    TITTER,
    SACK, // Four, by color
    SOCK_DRUM = SACK + 4,
    MOONCAKE = SOCK_DRUM + 6,
    DYE_VAT = MOONCAKE + 5, // Red, yellow, blue
    STORY_PART = DYE_VAT + 3, // Who, where, the end
    BUCKET = STORY_PART + 3,
    JOKE_CHAIR = BUCKET + 3,
    WALK_HATS, // Somebody to walk with, and nine tricks. See together.h
    SIX_CHIME,
    TWO_PLACE,
    WALK_MATE = TWO_PLACE + 6,
    TRICK_TIN, // Stellum's, Claude's, Sasha's
    BIG_HOOP = TRICK_TIN + 3,
    OSIER_STEPS, // By the old landing. See homecoming.h
    OSIER_OUT,
    WISH_BOARD,
    LAKE_SIGN, // Three of each: Tin, Boat, Glass
    LAKE_DOOR = LAKE_SIGN + 3,
    LAKE_OUT = LAKE_DOOR + 3,
    LAKE_AGAIN = LAKE_OUT + 3,
    SUN_PLATE = LAKE_AGAIN + 3,
    MOTH_LAMP = SUN_PLATE + SUN_PLATES,
    SWAN_FEATHER = MOTH_LAMP + MOTH_LAMPS, // These and the roofs are out on the water
    SUNK_ROOF = SWAN_FEATHER + SWAN_FEATHERS,
    WILLOW_ROD = SUNK_ROOF + SUNK_ROOFS,
    OSIER_GOOSE = WILLOW_ROD + RODS,
    TIN_ROOF,
    ROW_BOAT,
    TEASEL,
    RILL_BUILDER,
    LITTLE_RUE,
    HULL_PAINTS,
    NAME_BOARD,
    SEVEN_HOOKS,
    NELLS_WINDOW,
    LANE_GATE, // At the back of the yard. See snowfair.h
    LANE_OUT,
    NUTMEG,
    BOBBIN,
    QUOITS,
    BODGE,
    PARSNIP,
    FAIR_FIRE,
    HOOP_STALL,
    BELL_POLE,
    SNOW_ALLEY,
    GREAT_TREE,
    FEAST_TABLE,
    SNOW_CASTLE,
    SLEDGES,
    SHED_DOOR,
    SHED_OUT,
    WORK_BENCH,
    SHED_MIRROR,
    TEA_BALL, // On the first isle, and then further off. See teapot.h
    TEA_LEAF = TEA_BALL + TEA_BALLS,
    POT_SPARK,
    POT_STEP,
    POT_OUT, // Inside it
    POT_WHEEL,
    STAR_CHART,
    POT_STOVE,
    POT_HAMMOCK,
    HALF_POT, // Halfway Rock
    MIZZLE,
    RUMBLE,
    FOLD_GAP,
    FOLD_SHEEP,
    HALF_SIGN = FOLD_SHEEP + CLOUD_SHEEP,
    HALF_WELL,
    HALF_HUT,
    SEA_POT, // Drip End. See sea.h
    DABBLE,
    TIDDLE,
    MRS_SPOUT,
    BILGE,
    GUTTER,
    WATERSPOUT = GUTTER + GUTTERS,
    SEA_BOAT,
    SPOUT_DOWN, // High Tide
    HARBOR_LIGHT,
    TIDE_SIGN,
    KELP_BED,
    PLUG_FRIEND = KELP_BED + KELP_BEDS,
    PLUG_CHEST,
    PLAY_POT, // Dawdle. See dawdle.h
    THIMBLE,
    GRUB,
    POCKETS,
    SMALL_CLOUD,
    SEESAW = SMALL_CLOUD + SMALL_CLOUDS,
    BELL_TOWER,
    CHALK_SQUARES,
    SCHOOL_DOOR,
    HALLWAY_OUT, // Indoors
    COAT_PEGS,
    WIND_SIGN,
    WIND_FRIEND,
    LOST_CHEST,
    TOPSY_POT, // Topsy, from underneath. See topsy.h
    OVERHEAD,
    UPSY,
    COURSE,
    TURN_OVER = COURSE + SUPPERS,
    TURN_BACK, // And the other way up
    UNCLE_LOFT,
    TOP_LANTERN,
    DANCE_SIGN = TOP_LANTERN + TOP_LANTERNS,
    CHANDELIER_FRIEND,
    CLOAK_BOX,
    UM_POT, // Um. See um.h
    WHATSERNAME,
    DOOHICKEY,
    SOANDSO,
    UM_CARD,
    CUPBOARD_DOOR = UM_CARD + UM_CARDS,
    CUPBOARD_OUT,
    LOST_BOX,
    DUST_SIGN = LOST_BOX + LOST_BOXES,
    BUNNY_FRIEND,
    BUTTON_TIN,
    DARK_GAP, // Here I come. See skyful.h
    DARK_OUT,
    READY_STAR,
    COUNT_STOOL,
    JOIN_STOOL,
    HUSH_SIGN,
    SHUSH_FRIEND,
    HUSH_JAR,
    DAY_OUT, // Nine of them, one to a town. See heard.h
    SUPPER_GUEST = DAY_OUT + OUTING,
    HILL_STILE, // Flying lessons. See hophill.h
    HILL_OUT,
    BILLOW,
    TOP_STEP,
    TALL_POST,
    HILL_BOARD,
    HILL_FIND,
    HILL_LAMP = HILL_FIND + HILL_FINDS,
    HILL_END = HILL_LAMP + HILL_LAMPS - 1,
    OFFICE_DOOR, // The old post roads. See postroads.h
    OFFICE_OUT,
    EXPRESS,
    SORT_TABLE,
    LETTER_WALL,
    ROUND_MAP,
    ROAD_DOOR,
    ROAD_BACK,
    ROAD_END,
    POST_LAMP,
    POST_END = POST_LAMP + POST_LAMPS - 1,
    WARM_RIDE, // Warm Rock. See warmrock.h
    WARM_HOME,
    PARCEL,
    SCORCH,
    LITTLE_ONES,
    POOL_TAP,
    SOAK_STEP = POOL_TAP + WARM_POOLS,
    NEST_EGG,
    WARM_EDGE = NEST_EGG + WARM_NESTS,
    WARM_END = WARM_EDGE,
    KIND_SIT, // Six kinds of dragon. See kinds.h
    KIND_HOME = KIND_SIT + KIND_COUNT, // Rusty, Fizz and Sleet, on a day in
    KIND_PICTURE = KIND_HOME + KIND_HOMES,
    BLUEBELL = KIND_SIT + KIND_BLUEBELL,
    RUSTY = KIND_HOME,
    FIZZ,
    SLEET,
    KIND_END = KIND_PICTURE,
    WIND_BOARD, // Wings and Weather. See winds.h
    PICNICKERS,
    WOBBLE,
    AIRING_OUT,
    FLANNEL,
    HANKY,
    AIR_DRAWER,
    ODDS_DRAWER = AIR_DRAWER + WIND_LABELS,
    MUTTER_FOLK, // The riders' storm post, on Hop Hill. See peak.h
    BOOM_BOX,    // The last of the storm
    WIND_END = BOOM_BOX,
    VISITOR_CHAIR, // One in every town. See news.h
    BOOK_STAND_SITE = VISITOR_CHAIR + CHAIRS, // In the cottage, if you've put it out
    LOFT_OUT, LOFT_WEST, LOFT_MIDDLE, LOFT_EAST, LOFT_FURL, LOFT_ECHO,
    LOFT_CHUTE, CHUTE_BACK, LOFT_SCORE,
    ROOST_DOOR, ROOST_OUT, ROOST_TABLE, ROOST_BASIN, ROOST_BOOK,
    ROOST_LAMP, ROOST_SEAT, ROOST_GUESTBOOK, ROOST_LAUNCH,
    ROOST_BED, // Six beds, in pairs from the door to the hearth
    RIVER_CASE = ROOST_BED + ROOST_GUESTS, DACE, WET_STEPS, DRY_KEY, SWEET_TRAY,
    WEST_DOOR, WEST_OUT, WEST_DESK, WEST_BED, WEST_HEARTH, WEST_QUILT, WEST_DIAL, WEST_SEAT,
    MINT_TRAY, WEST_CUFF, SHIFT_SLATE, BALLOON_TAG,
    YARD_GATE, DRILL_OUT, YARD_POST, YARD_FORGE, YARD_BELL, YARD_CARVING,
    BRAID_RACK, MITTEN_TUFT, FOX_CURL, FOX_SOLE, FOX_DEN,
    COLD_CUP, KITE_CRUMB, WEIGHT_BOOK, SALT_HATCH,
    SCALE_OUT, SCALE_LEFT, SCALE_RIGHT, SCALE_DRUM, MAUD, LONG_DOOR, BIRTH_TABLE,
    DIVER_JETTY, SPOOL_STAND, STAGE_OUT, HOUSE_SIGN, FOOTLIGHTS, PROMPT_BOX, TICKET_RAIL, FINAL_SEAT,
    SEED_DOOR, NURSERY_OUT, CRESS, PRACTICE_BED, FROST_RILL, TUCK_GLASS, BINDING_BENCH,
    SLUICE_TABLE, WHORL, WILLOW_BANK, APPLE_PIP, STEAM_VALVE, LAMP_STEPS,
    HAMMER_TREAD,
    TIN_SALT, TIN_BUN, TIN_ECHO,
    SALT_TENDER, SHIP_STERN, SHIP_WHEEL, BINNACLE, SHIP_LOG, SHIP_PLUM,
    SHIP_STAIR, HALYARDS, FIRST_NIP, LEADING_LIGHTS, GALLEY_STAIR,
    LIFT_RAIL, GALLEY_BRIM, STUCK_SPOONS, MESS_POT, BUILDERS,
    RAIN_PASSAGE, RAIN_JETTY, PINDA, POD_STALL, TALL_MOTH, TALL_FAN, TALL_IBIS,
    BELL_GROVE, RESIN_TREE, WATER_STAIR, FERRY_POST, RAIN_LEDGE,
    SAND_CHART, SAND_PIER, TAVI, DIAL_FIVE, DIAL_THREE, SHADE_WELL, MARKET_BED, AWNING_STAIR,
    WELL_LADDER, WATER_HANDLES, LAMP_STAIR, TOOTH_BENCH, LONG_MINUTE, LAMP_BED,
    TOWN_FLAG, PILE_PIER, NETTY, VENN, EBB_SLIP, FLOOD_SLIP, PAINT_TIN, TIDE_BELL,
    BUNTING, SHIP_NAMES,
    STEP_HORN, STEP_LAND, HESTER, LAST_TREE, HEEL_ROCK, SPLIT_BOUGH, NEST_WALK,
    FOREST_FORK, MERCY_STONE, PINE_CONE,
    THREAD_TIN, THREAD_BELL,
    PEAR_DOOR, PEAR_OUT, SUPPER_HEAD, SUPPER_PINDA, SUPPER_TAVI, SUPPER_NETTY, SUPPER_HESTER,
    LATE_BENCH,
    WHITE_ARCH, ASH_OUT, WINNOW, LINT, SOOT_PIPE, TOWER_PLATE, BREAD_OVEN, ASH_ROAD, COPPER_JIG,
    CUT_OUT, SENNET, WEST_TAP, EAST_TAP, STOVE_TAP, DOG_GATE, ASH_WATCH,
    HIGH_MILE, MILE_OUT, PELLEN, LOW_SCREEN, HIGH_SCREEN, BRAZIER, GHOST_KETTLE, MARTEN_GATE,
    MILE_HATCH, WOOD_BACK, NERIS, VALVE_WEST, VALVE_EAST, WOOD_STAIR, LETTER_LIFT,
    WOOD_DOWN, MASS_WEST, MASS_EAST, BREATH_GLASS, HATCH_WEST, HATCH_EAST, REED_DROP,
    REED_UP, COUNTER_LETTER, CHUTE_HOME,
    KILN_GATE, YARD_LANE, SIVREN, MINCE, SEALED_KILN, ACCOUNT_BOOK, DEBT_BENCH, ABBEY_STAIR,
    ABBEY_STREET, FROSTED_MAP, BATH_TAP, ROSE_LOCK, WINDOW_STAIR, ROSE_DOWN,
    LOFT_RETURN, LEAD_PRISM, WET_STAIR,
    CISTERN_STAIR, FORK_SLUICE, WELL_BEAM, WEIGHING_BELL, ROSE_UP,
    IRON_STAIR, WASH_LINE, WORKS_STAIR, MALKA, THREE_HOUSES, LOAD_TABLE, HAMMER_RAIL, FIRE_JIG, STORE_LADDER,
    BED_ARCH, TENDER_WHEEL, SHIFT_ROTA, LADDER_TOP, RUSK_PORTER, FLOAT_CRANE, OLD_RULE,
    BED_STAIR, DEEP_SEAM, EAST_PETAL, WEST_PETAL, COOL_ROOT,
    RELAY_STEPS, RELAY_BACK, RED_WRIT, STORED_BRICK, WATCH_TEST, WALK_LIFT, TWO_KEYS,
    WALK_RETURN, VESKA, LOFT_LIGHT, STEAM_RULE,
    WEST_FLUE, BRASS_CRADLE, FLUE_OUT, CRADLE_OUT, GLASS_RING, LOFT_PIPE, BREAD_PIPE, LINEN_PIPE,
    PLUMB_CHAIN, COURT_RISE, PALACE_LIFT, BACK_CHAIN, HANG_WEIGHT,
    LOWER_OUT, LOWER_CREW, LOWER_RAIL, LOWER_RISE, UPPER_OUT, UPPER_CREW, UPPER_RAIL, UPPER_RISE,
    RING_DESCENT, SPEAKING_TABLE, PALACE_DOWN, BREAD_STOOL,
    JEMIMA_CART, BENT_RUT, MILL_RIM, HOOP_SIGN, RAIN_CUPS, BUCKET_STALL,
    DUCK_PRESS, ONION_BENCH,
    DROVE_SIGN, DROVE_OUT, DROVE_LAMP, WATCH_MARK, WIND_REED, HERD_GATE,
    SOUP_CART,
    ORCHARD_CASE, INN_CASE, PRESS_CASE,
    BUTTON_TUB,
    THREE_BOWLS, SCARLET_MITT, SLATE_ARCH, SLATE_EXIT, SLATE_LAMP, SLATE_TIP,
    FIRST_MARKER, MIDDLE_MARKER, LAST_MARKER, SLATE_RACK,
    KETTLE_LIGHT, BELLWATER_LIGHT,
    TURN_WAYSIDE, TURN_RIVERSIDE, TURN_HOME, TURN_FALLS, TURN_TABLE, TURN_GLASS,
    TURN_GOOSE, TURN_BELL, TURN_CHALLENGE, TURN_BARROW,
    GOOSE_TABLE, KETTLE_BOX, ROADHOUSE_BOX,
    POND_LINE, // In the garden, once Talla's dug it
    STOP_RICK, STOP_OAT_REST, STOP_LOGS, STOP_WASH, STOP_SKEPS, STOP_FORD_WALL, STOP_WIND_SEAT, // By the road. See milestones.h
    STOP_HIGH_LOGS, STOP_FALL_REST, STOP_FALL_NETS, STOP_BOAT, STOP_CLAMP, STOP_RIDGE_WALL, STOP_PANS,
    STOP_WINCH_CART, STOP_WICK_REST, STOP_GULL_NETS, STOP_SALT_WASH, STOP_OX_CART, STOP_PASS_REST, STOP_NOTCH_SEAT,
    EAST_BARRICADE, STANDING_BLADE, // Whoever lit one lamp. See longwatch.h
    BEST_CAP, ENSIGN_TICK, // The Captain's bout for old friends. See rival.h
    FIRST_MILE = STOP_RICK, LAST_MILE = STOP_NOTCH_SEAT,
    LAST_SITE = ENSIGN_TICK,
    SITES
};
// A failed commit is never a successful exit. No status belongs in the
// profile whose write may have failed.
typedef enum {
    CARD_OK,
    CARD_READ_ONLY,
    CARD_FULL,
    CARD_DENIED,
    CARD_IO,
    CARD_PROTECTED,
    CARD_STATE
} CardIssue;
CardIssue cardCheck(void);
CardIssue lastWriteIssue(void);
const char *cardReason(CardIssue cause);

typedef struct {
    int area;
    float x, z;
    Color color;
    const char *name, *line;
} Site;
extern const Site sites[SITES];
typedef struct {
    int site, other, dx, dz;
    const char *hint;
} Gate;
void connectRoads(void);
const Gate *gateAt(int site);
Point arrival(const Gate *gate);
bool gateBlocked(int area, float x, float z, float r);
enum { RESIDENTS = TRACK + 16 };
int actorSite(int index);
int actorIndex(int site);
float actorHeight(int site);
enum { MET_AMA = 1, FED_ROWAN = 2, COURIER = 4, GATES = 8 };
extern const Point circuit[GATES];
static inline bool runningCourse(int riding) {
    return riding > 1;
}
typedef struct {
    float x, z, w, d, h;
    Color roof;
} House;
extern const House houses[];
extern const int nhouses;
extern const House marchHouses[]; // Above the water in the March.
extern const int nMarchHouses;
typedef struct {
    float x, z, size;
    int kind;
} Tree;
#include "country.h"
#include "hearth.h"
typedef struct {
    int flag, site;
    const char *goal;
} Task;
extern const Task arc[];
enum {
    HEARD = 1,
    ARMED = 2,
    PRINTS = 4,
    WOOD = 8,
    OPEN = 16,
    BOSS = 32,
    HATCH = 64,
    PAID = 128,
    FOUND = 256,
    DEED = 512,
    FAVOR = 1024,
    FORGED = 2048,
    COMPANION = 4096,
    DECOR = 8192,
    REED = 16384,
    BEACON = 32768
};
enum { SWORD = 11, BOW = 22, STAFF = 33, MAUL = 44 };
typedef struct {
    int id, damage;
    float reach;
    const char *name;
    float release, height;
} Weapon;
extern const Weapon gear[4];
#include "profile.h"
#include "bustle.h"
int nearbyDistrict(const Save *p, float radius);
#include "progress.h"

#include "combat.h"
#include "tales.h"
#include "wildlife.h"
#include "folio.h"
#include "listener.h"
#include "printer.h"
#include "exchange.h"
#include "hold.h"
#include "march.h"
#include "roadside.h"
#include "choir.h"
#include "crypt.h"
#include "frostwork.h"
#include "briar.h"
#include "thornwild.h"
#include "thorncourt.h"
#include "lodge.h"
#include "ember.h"
#include "deep.h"
#include "coast.h"
#include "city.h"
#include "again.h"
#include "homes.h"
#include "callers.h"
#include "visits.h"
#include "wilds.h"
#include "hillside.h"
#include "housemate.h"
#include "trades.h"
#include "finery.h"
#include "farmap.h"
#include "table.h"
#include "gully.h"
#include "hollow.h"
#include "threads.h"
#include "trove.h"
#include "longwatch.h"
#include "pets.h"
#include "fireside.h"
#include "money.h"
#include "cooking.h"
#include "tackle.h"
#include "show.h"
#include "isles.h"
enum { SHOW_ROWS = FISH_KINDS };
#include "skies.h"
#include "sluice.h"
#include "winter.h"
#include "flight.h"
#include "roots.h"
#include "osier.h"
#include "works.h"
#include "fleet.h"
#include "classroom.h"
#include "procession.h"
#include "fold.h"
#include "cable.h"
#include "tern.h"
#include "pottery.h"
#include "sailback.h"
#include "afterlight.h"
#include "orrery.h"
#include "vesper.h"
#include "amber.h"
#include "jobs.h"
enum { MET_NIM = 1, WEIGHED = 2, KEYSTONE = 4, CROSSING_TICKS = 112 };
int weight(const Save *p, int side);
bool islandFloor(float x, float z, float r);
bool dock(int site);
Point landing(int site);
const Chapter *ledgerChapter(const Save *p);
const Task *ledgerGoal(const Save *p, int quest);
typedef struct {
    bool connected;
    unsigned buttons;
    float axes[6];
} PadState;
enum { LOOK_AHEAD = 18 }; // Ticks
typedef struct {
    float x, y, z, arm, lift, pitch, orbit, rise, bias, aim, crowd, widen, aside;
    float was, near[LOOK_AHEAD]; // Which way it looked a tick ago, and how much room there will be
    int now;
} Camera;
enum FishingMode { CASTING, WAITING, BITE, REEL, LANDED, SLIPPED };
typedef struct {
    int mode, time, delay, size, progress;
    float cursor, trout;
    int water, kind; // Whose turn it is to bite. See tackle.h
    bool aligned, record, fresh;
} Rod;
typedef struct {
    int fabric, emblem, shelf;
} Needlework;
typedef struct {
    int coat, hair, skin, style, features, outfit;
    Tailoring stitching;
} Appearance;
typedef struct {
    bool open;
    int letter;
    char text[NAME_LETTERS + 1];
} Pen;
// What a tick began with, for the ledger to compare.
typedef struct {
    int page, area, gold;
    float x, z;
} Moment;
// Replays that go straight to each goal cover 3.6 metres in a second of play.
// Leave time for looking around.
#define WALKED_GUESS 2.f
// The title page. One saved traveler per slot, or the one set aside there.
enum { SHELF_SLOTS, SHELF_ERASE, SHELF_LOST, SHELF_TRAVELS, SHELF_DAWN, SHELF_SURE, SHELF_FULL, TRAVELERS = 3, SHELF_ROWS = 5, ERASE_TICKS = 120 };
typedef struct {
    Save traveler[TRAVELERS];
    int stories[TRAVELERS];
    bool lost[TRAVELERS];
    int mode, hold;
    bool settings; // Options opened from here go back here.
    bool fresh;    // A new journey has yet to replace the one set aside.
    bool armed;    // The button was let go since this page opened.
    int souvenir, into; // Another dawn: what comes along, and the empty slot it goes to.
} Shelf;
typedef struct {
    bool active;
    float x, z, yaw, phase, speed;
    float bank, settled;
    int stuck, still;
} Buddy;
typedef struct {
    Point path[48];
    int area, start, length;
    Buddy pet[PETS];
} Party;
typedef struct {
    float x, z, lift, heel, toe;
} GroundStep;
typedef struct {
    Point spot[4];
    float height[4];
    unsigned held;
} HoofTracks;
typedef struct {
    GroundStep shoe[2];
    HoofTracks tracks;
    Point swish, flutter;
    bool steps;
    float speed, turn, heading, push;
    int landing, queueJump, queueDodge, updraft, lineUp;
    float trail; // 0 a blade at your side, 1 streaming out behind you at a run
    bool secondJump, gliding, folded;
    float spread, bank;
    bool over, diving;
    Point lastGround;
} Locomotion;
typedef struct {
    float facing, glance, attention;
    int welcome;
    bool nearby;
    Point at;
    int moment;
    float speed, walk, stride, heading;
    const char *station;
    bool away, moving, sheltered;
    int activity;
} Neighbor;
typedef struct {
    // A transient display hint, never used to move the player or recorded in saves.
    Point bends[128], start, goal, checked;
    int count, next, area, site, pin, planned, explored;
    float felt; // Metres of slope tried on the way to joining a path. Keep it short
    bool riding, found, byRoad, mindful; // Mindful goes round what's been built or moved
} GuidePath;
enum {
    ATLAS_CLOSED,
    MOVE_CURSOR,
    SET_FLAG,
    LIST_FLAGS,
    ERASE_FLAG,
    BELL_ROUTE,
    REPLACE_FLAG,
    TRACE_PATH,
    JOURNEY_MAP,
    PLACE_LIST
};
enum { ANY_STOP, ROADS_ONLY, MISSED_NOTES, IN_BOOK, PLACE_FILTERS, PLACE_ROWS = 6 };
typedef struct {
    int filter, count, row;
    int id[NMARKS + 1];
} PlaceList;
#if defined(__APPLE__)
// Fractional stops belong only to the open chart. No saved field changes.
typedef float TraceStep;
#else
typedef int TraceStep;
#endif
typedef struct {
    Point cursor, proposed;
    int mode, zoom, slot, moving, steps, touching;
    int beforeTrace, oldZoom;
    TraceStep stop;
    int lastStop;
    bool clear, adjusted;
    GuidePath trial;
    PlaceList stops;
    float distance;
} MapDesk;

enum { CART_FOUND = 1, CART_BIRCHES, CART_DELIVERED, CART_OPEN, CART_SONG = 63 };
typedef struct {
    float distance, speed, angle, slope, roll, look, tilt, lever[2];
    int turn, pressure, flash, ringing, songTime;
    bool active, second, stalled, journey;
} HillCart;
typedef struct {
    double remainder; // milliseconds carried between presentations
    uint32_t session, idle;
    bool measuring, showTime;
} VisitClock;
typedef struct {
    GuidePath guide;
    MapDesk desk;
    int mapChapter; // Page to reopen, plus one. A sign or a work slip uses the tracked story.
    SchoolView school;
    Locomotion gait;
    FlightPath tern;
    Pottery clay;
    Neighbor folk[RESIDENTS];
    Neighbor maud; // Local to the weigh house, never a quilt or village pose index.
    Bustle bustle[OUTINGS];
    int spying; // Which line of the I spy page
    int boat, crossing;
    Point passage;
    Skater skater;
    LeafRun leaf;
    Flight flight;
    Sluice sluice;
    int reveal;
    float paddle, current;
    Wildlife wild;
    Listener stag;
    Scope scope;
    Switchboard board;
    RoadTable road;
    Dumpling dumpling;
    TidePanel tide;
    SignalPanel blue;
    TrackPanel track;
    LockPanel lock;
    RopePanel ropes;
    LightPanel light;
    OarBout oars;
    FileView file;
    Yard yard;
    Escort escort;
    Consignment parcel;
    ButtonBoat tub;
    Braid braid;
    GreenWater green;
    Singer fin;
    Millrace mill;
    Whorl shell;
    Workshop bench;
    Thursday midway;
    ShipWatch helm;
    Rainbook rain;
    Sandbook sand;
    Quaybook quay;
    Footpath foot;
    Crossing hem;
    Supper meal;
    Bakehouse bake;
    WoodPost grey;
    Abbey abbey;
    Furnace furnace;
    Audience audience;
    Palace palace;
    Haul haul;
    HedgeFight hedge;
    Tambour drum;
    Casts magic;
    NightWalk nightWalk;
    int folioView;
    int lastHello; // Who you spoke to last, counting from one
    uint8_t leafStage[PLATE_COUNT];
    int whistle, lapTicks;
    bool timed;
    Recital recital;
    Party party;
    struct {
        int mode, question, reader;
        int topic, course, stamp;
        bool glassGift, returningGuest;
    } stories;
    int naming, letter, nickname, respond;
    Appearance previous;
    Needlework loom;
    RoomEdit room;
    Reader reader;
    bool take;
    struct {
        unsigned char count, run; // Zero count returns to the same pantry row and direction.
        bool wagon, confirm;
    } hamper;
    Rod rod;
    Camera view;
    bool tired, closeUp, campKitchen, trims, atCloset;
    unsigned char shopNeeds; // One-based material on the recipe card, zero at the counter.
    bool markLesson, markGrowth, growthNotice;
    int markSlot;
    struct {
        int form, time;
        bool slow;
#if defined(__APPLE__)
        bool paused; // The move viewer can hold a pose for inspection.
        int stageTime; // Thirds of a tick, continuous across repetitions.
#endif
    } lesson;
    float spin;
    int poseTime, tile, hatching, speaking, wake; // poseTime starts again now and then. See enter
    PadState pad;
    int shop, skillUp, skillTimer, bookTab, hint, pin, viaSign;
    int arrived; // Site + 1 or -(waymark + 1) until inspection or stepping away
    int noticeRoute; // One-based invitation that supplied this pin
    int found, foundTimer, inspected;
    SurveyView survey;
    Helmsman pilot;
    Launch folds;
    QuestList index;
    Procession hart;
    Flock flock;
    Labor labor;
    HighWind wind;
    Afterlight shade;
    SkyWork vault;
    Sunbird heron;
    Caravan caravan;
    struct {
        int tab, review, working, bookmark;
        bool agree, copy;
    } deskBook;
    Lodge lodge;
    Household household;
    Neighbors neighbors;
    Call call;
    int knocked; // A door that has been looked at and not gone through. See parlor.h
    Snowfair fair;     // Up the lane, and at the bench. See snowfair.h
    Lakeside osier;    // Rowing, mostly. See homecoming.h
    Together together; // Somebody walking with you, and the tricks. See together.h
    Drawing drawing;
    Company company;
    Club club;
    HeatPanel heat;
    CartPanel carts;
    PullPanel pull;
    PanPanel pans;
    LakePanel lake;
    SongPanel song;
    int waker[WAKERS]; // Ticks awake, or below zero while it dozes
    SunPanel sunlight;
    int tideTurn, gullWait; // The sea takes a moment. So does a gull.
    Point gullAt;
    LidPanel lid;
    int ringTurn, ringLast; // Which ring is still moving
    int standing, manners;  // How long, and how often, you have done nothing at all
    Point stoodAt;
    Seating seating;
    bool dawnSure;             // Asked once. It asks twice.
    bool dawnVotes;            // Quill's tally. Reading it cancels confirmation.
    bool kingRising;           // Only the conversation that returned the chair.
    uint8_t roomVoice;         // First speaker's span including NUL. Zero for an ordinary line.
    uint8_t offerLeft;         // Time for the hands to rise, even after closing the page.
    int dawnTurn, bellSwing;   // The light, and then the bell
    unsigned stovesLit;
    float winterCold; // Transient size of the storm and its keeper
    Trove trove;
    Skies skies;
    PetsNow pets;
    Snug snug;
    Hollow hollow;
    int drawer; // Which label comes out next
    Turning turning;
    Bandstand band;
    TableTop table;
    short sheets[PEGS]; // Ticks until each washing line is up again
    bool sitting; // Only ever somebody else's
    Cable line;
    HillCart cart;
    StoryPages finishedStories;
    BoardNews posted; // What was on the board last time anybody looked
    bool freshNotice;
    struct {
        int back, lull, offer; // Ticks
        int xp, gold, area;    // As they were when something last happened
        bool menus;            // They've opened Pause or the journal
        int ended;             // The last finished story they've been offered ideas after, plus one
    } welcome;                 // Only for this sitting
    struct {
        int at, from, row;
        int look; // One more than the area whose own map is open from here
        bool ring; // Standing at a waybell, with the rope in one hand
        int bell, peal; // Which one's ringing, and how much of it is left
    } far;
    NextUp next;
    struct {
        bool on;
        int still;
    } jog; // See easyHands
    struct {
        int from, row;
        bool details;
        signed char repair; // A particular job, or -1 on the account page
    } money;
    CookingPot stew;
    ShowTent show;
    IsleGame isle;
    TeapotTrip teapot;
    SeaTrip sea;
    PlayTrip play;
    TopsyTrip topsy;
    UmTrip um;
    SkyTrip skyful;
    HillTrip hill;
    PostTrip post;
    WarmTrip warm;
    KindTrip kinds;
    WindTrip winds;
    int lastStory, storyTimer;
    bool regionChart, peopleChart;
    int chartPan; // -1 north, +1 Bellcut, +2 Saltwake, 0 follows the landmark
    int newOutfit, outfitTimer;
    struct {
        bool stall, sure; // At the market, and asked once already
    } box;
    Save p;
    int guideFrom, guideRow; // A preview belongs to the menu, never to a bank.
    Settings opt;
    Watch reedWatch;
    Patrol patrol;
    HareWatch hares;
    MapWalker surveyors[2];
    StreetTraffic traffic;
    Portrait portrait;
    Enemy enemy[ENCOUNTERS];
    Fight fight;
    Bout bout;
    Parade parade;
    float face, pitch, y, vy, walk, stride, energy, mana, dashX, dashZ;
    int page, row, slot, target, dialog, oldRow, attack, cool, dodge, invul, shield, attackId;
    SoundCue sound;
    int notice, saved, tick, moving, save, quit;
    int slotState[3], slotLevel[3], slotArea[3];
    Shelf shelf;
    Pen pen;
    struct {
        float part[LEDGER_LINES]; // Less than a metre, carried to the next tick.
        int ticks;
    } travels;
    VisitClock visit;
    CardIssue card;
    bool lowPower;
    bool storyNotes;  // The back of an optional memory. No change of objective.
    short endingFrom; // One-based Story so far row. Zero for the actual homecoming.
    int battery;
    // Shown only while the just-opened conversation owns the screen.
    struct { int xp, coins; bool purseFull, listCoin; } receipt;
    unsigned told; // What the last person said, so they don't only say that
    char msg[160], later[160]; // And one that's waiting for somebody to finish talking
} Game;

// The original options are the handheld defaults. A traveler can choose
// their own directions without changing another slot, aim or difficulty.
enum GuideChoice {
    USE_HANDHELD, GUIDE_EXPLORER, GUIDE_TRAVELER, GUIDE_PATHFINDER, GUIDE_HAND, GUIDE_CHOICES
};
static inline bool storyGuide(const Game *g) {
    return g->p.guideChoice ? g->p.guideChoice != GUIDE_EXPLORER : g->opt.guide;
}
static inline bool steadyTrail(const Game *g) {
    return g->p.guideChoice ? g->p.guideChoice >= GUIDE_PATHFINDER : g->opt.guide && g->opt.trail;
}
void indexBook(Game *g, bool opening);
void sighting(Game *g, int n, bool sketch);
void observePatrol(Game *g);
void studyWings(Game *g, Cmd c);
void placeListener(Game *g);
void listenForStag(Game *g, Cmd c);
const char *listenRoot(Game *g, int site);
const char *tellIvi(Game *g);
bool validWings(const Save *p);
bool turnLeaf(Game *g, unsigned hit);

const Chapter *basketChapter(const Save *p);
const Chapter *knockChapter(const Save *p);
const char *boughVisit(Game *g, int site);
void switchInput(Game *g, Cmd c);
const Chapter *holdChapter(const Save *p);
bool validMarch(const Save *p);
Roost roadPerch(const Game *g, int kind);
int watchingRoad(const Game *g); // The nearest one in view, or -1
bool studyRoad(Game *g, Cmd c);
const Chapter *trackChapter(const Save *p);
const Task *trackTask(const Save *p, int quest);
const char *trackHint(const Game *g, int quest);
const char *trackVisit(Game *g, int site);
const char *juniorWord(Game *g);
void trackInput(Game *g, Cmd c);
bool boatsStop(const Save *p, float x, float z, float r);
bool beyondBoats(const Save *p, float x, float z); // In the March, with a rope still to pull first
const char *marchVisit(Game *g, int site);
const char *choirVisit(Game *g, int site);
void choirDoors(Game *g, Cmd c);
void choirRopes(Game *g, Cmd c);
void choirLight(Game *g, Cmd c);
bool cryptSolid(float x, float z, float r);
bool sideDoor(const Save *p, float x, float z, float r);
bool validCrypt(const Save *p);
bool cryptOpen(const Save *p, int site);
const char *cryptVisit(Game *g, int site);
bool inDanger(const Save *p);
bool briarSolid(float x, float z, float r, float height);
bool briarFoe(int n);
bool behindLine(const Game *g, int n);
bool lairFoe(int n);
bool validBriar(const Save *p);
bool briarOpen(const Save *p, int site);
void wakeBriar(Game *g);
bool heavyBlow(const Game *g, int n);
int briarBlow(Game *g, int n, int amount);
void briarWon(Game *g, int n);
void briarCharge(Game *g, int n);
bool gloamDuck(Game *g, int n);
int strawFriends(const Game *g, int n);
void strawStep(Game *g, int n);
void hedgeMood(Game *g, int n, float d);
void briarTick(Game *g);
const char *briarVisit(Game *g, int site);
void popUp(Game *g, int n);
bool wildSolid(float x, float z, float r, float height);
bool wildFoe(int n);
bool courtSolid(float x, float z, float r, float height);
bool courtFoe(int n);
bool validCourt(const Save *p);
bool courtOpen(const Save *p, int site);
const Task *courtTask(const Save *p);
int cordsLeft(const Game *g);
void wakeCourt(Game *g);
int courtBlow(Game *g, int n, int amount);
void courtWon(Game *g, int n);
void kingMood(Game *g, int n, float d);
bool kingTied(const Game *g, int n);
void courtTick(Game *g);
const char *courtVisit(Game *g, int site);
bool signedDanger(int area);
bool cellarSolid(float x, float z, float r, float height);
bool mended(const Save *p, int repair);
int mendedCount(const Save *p);
int innName(const Save *p);
int innPaint(const Save *p);
int innShelf(const Save *p);
const char *innTitle(const Save *p);
bool shelfOpen(const Save *p, int thing);
const char *shelfName(int thing);
int innGuests(const Save *p);
int innWages(const Save *p);
int innRate(const Save *p);
int innTillLimit(const Save *p);
bool suppers(const Save *p);
bool validInn(const Save *p);
void welcomeGuests(Game *g);
void innMorning(Save *p);
bool innOpen(const Save *p, int site);
int innVisitor(const Save *p, int chair);
bool dinahVisiting(const Save *p);
const Task *innTask(const Save *p);
const char *innProblem(const Game *g, int action);
int innRows(int tab);
void innInput(Game *g, unsigned h);
const char *innVisit(Game *g, int site);
bool cellarFoe(int n);
void wakeCellar(Game *g);
int cellarBlow(Game *g, int n, int amount);
void cellarWon(Game *g, int n);
void copperMood(Game *g, int n, float d);
void throwLid(Game *g, int n);
void cellarTick(Game *g);
bool emberSolid(int area, float x, float z, float r, float height);
bool mineGap(float z, float r);
void emberMorning(Save *p);
const Chapter *emberChapter(const Save *p);
const Task *emberTask(const Save *p, int quest); // NULL when Emberfall has no say
const char *emberHint(const Game *g, int quest);
const char *emberVisit(Game *g, int site);
void forgeHeat(Game *g, Cmd c);
void cartScales(Game *g, Cmd c);
void slowPull(Game *g, Cmd c);
bool workFoe(int n);
void wakeWorkings(Game *g);
int workBlow(Game *g, int n, int amount);
void workWon(Game *g, int n);
void colossusMood(Game *g, int n, float d);
void huff(Game *g, int n);
void workTick(Game *g);
bool deepSolid(int area, float x, float z, float r, float height);
const Chapter *deepChapter(const Save *p);
const Task *deepTask(const Save *p, int quest); // NULL when Hushwater has no say
const char *deepHint(const Game *g, int quest);
const char *deepVisit(Game *g, int site);
void panShelf(Game *g, Cmd c);
void wakeLake(Game *g, Cmd c);
void lowSong(Game *g, Cmd c);
bool deepFoe(int n);
bool decoy(int n);
void wakeUnlit(Game *g);
bool inLight(const Game *g, float x, float z);
bool glowAvailable(const Game *g);
bool askGlow(Game *g, Cmd *c);
void glowSpell(Game *g);
int deepBlow(Game *g, int n, int amount);
void deepWon(Game *g, int n);
void dimMood(Game *g, int n, float d);
void snuffed(Game *g, int n);
void deepTick(Game *g);
enum { TIDE_TURN = 90, GULL_TICKS = 180 };
bool coastSolid(int area, float x, float z, float r, float height);
const Chapter *coastChapter(const Save *p);
const Task *coastTask(const Save *p, int quest); // NULL when the coast has no say
const Task *overWater(const Save *p, const Task *next);
const char *coastHint(const Game *g, int quest);
const char *coastVisit(Game *g, int site);
bool lookFoe(int n);
bool admiring(const Game *g, int n);
void wakeLooking(Game *g);
int lookBlow(Game *g, int n, int amount);
void lookWon(Game *g, int n);
void lookingMood(Game *g, int n, float d);
void coastTick(Game *g);
enum { RING_TICKS = 24, STAND_TICKS = 110, STATUE_TICKS = 150, MANNERS = 3 };
const Chapter *cityChapter(const Save *p);
const Task *cityTask(const Save *p, int quest); // NULL when the city has no say
const char *cityHint(const Game *g, int quest);
const char *cityVisit(Game *g, int site);
bool armorFoe(int n);
bool trayUp(const Game *g, int n);
void wakeArmory(Game *g);
int armorBlow(Game *g, int n, int id, int amount);
void armorWon(Game *g, int n);
void emptyMood(Game *g, int n, float d);
void cityTick(Game *g);
enum { DAWN_TICKS = 180, SWING_TICKS = 240, MEANWHILE = 3, FINALE_PAGES = 6 };
// The two optional inserts each open on a different leaf of the reread.
// Three spillover headlines and five letters can follow Meanwhile.
enum { MY_ROAD = FINALE_PAGES + 8 };
const Chapter *meetingChapter(const Save *p);
const Task *tableTask(const Save *p, int quest); // NULL when it's somebody else's business
const char *tableHint(const Game *g, int quest);
const char *tableWords(Game *g, int site); // What the city says now, or NULL
bool hasNews(const Save *p, int site); // Something to tell you, once the bell has rung at home
const char *tellNews(Game *g, int site); // Said once, or NULL
int lampTrail(const Save *p);
bool ownsLongwatch(const Save *p);
bool longReady(const Save *p);
bool holdsLongwatch(const Save *p);
bool wardensPlate(const Save *p);
bool validLamp(const Save *p);
bool validRival(const Save *p);
bool rivalReady(const Save *p);
bool stoodUp(const Save *p);
bool rivalBlocks(const Save *p, int area, float x, float z, float r);
const char *habitWord(int kind);
void rivalVisit(Game *g, int site);
const char *rivalAction(const Game *g, int site);
const char *rivalBanner(const Game *g);
void rivalStruck(Game *g, int weapon);
void rivalTick(Game *g);
Cmd railCall(Game *g, Cmd c);
int lampSite(const Save *p);
bool lampOpen(const Save *p);
const char *tornPage(Game *g);
void lampVisit(Game *g, int site);
const char *tellLamp(Game *g, int site);
void keepBlow(Game *g);
void keptTick(Game *g);
int keptPower(const Game *g);
int newsHeard(const Save *p);
bool newsFrom(const Save *p, int site); // Has this one told you theirs?
bool isAbout(const Save *p, int site);  // Anywhere to be found at all
void sayHello(Game *g, int site);          // The Book of Everybody. See everybody.h
bool folkMet(const Save *p, int k);
uint32_t placeBits(int word); // Which bits stand for a marked place
bool folkKnown(const Save *p, int k);
bool folkTalker(int k); // Has stories to ask about
bool folkNear(const Save *p, int k);
int folkSite(const Save *p, int k); // Where to meet the person on this page today
bool folkAbout(const Save *p, int k);
const char *folkAway(const Save *p, int k);
int folkCount(const Save *p);
void openEverybody(Game *g); // At everybody
int nextFolk(const Save *p); // The nearest person you've never met, or -1
bool validFolk(const Save *p);
int nextNews(const Save *p); // The nearest person with any, or -1
int newsSite(int person);
const char *newsLine(const Save *p, int person);
bool validNews(const Save *p);
bool validHeard(const Save *p); // Everybody heard. See heard.h
bool skyNamed(const Save *p);   // There are nine stars that are yours
const char *skyName(const Save *p);
bool hasSky(const Save *p, int person);
bool skyTold(const Save *p, int person);
int skiesTold(const Save *p);
int nextSky(const Save *p);
const char *skyLine(const Save *p, int person);
const char *tellSky(Game *g, int person);
bool outingOn(const Save *p);
bool outMet(const Save *p, int k);
int outsMet(const Save *p);
int nextOut(const Save *p); // Which site, or -1
bool supperOn(const Save *p);
bool supperHad(const Save *p);
bool outingBlocks(const Save *p, int area, float x, float z, float r); // Only while they're here
// Everything that the rest of the game needs to know about a story since the Old
// Post Roads: when it's up, what it's asking, who asks, and what the board says.
// A new story is one row in later.c, and won't build without the whole of it.
typedef struct {
    bool (*open)(const Save *p);                   // Is it up yet?
    const Chapter *(*chapter)(const Save *p);      // Where has it got to?
    const Task *(*task)(const Save *p, int quest); // Where to go next, or NULL
    const char *(*hint)(const Save *p, int quest);
    const char *(*ask)(Game *g, int site); // What somebody says about it, once, or NULL
    int bits;                              // Which word of the save is its own
    const char *letter;                    // The page that turns up before it's begun
} Later;
int laterFirst(const Save *p, int quest);
const Later *laterStory(int quest); // From Q_POST on
bool laterBegun(const Save *p, int quest);
int mailCount(const Save *p);
bool schoolOpen(const Save *p);
bool validSchool(const Save *p);
int pitchCost(const Save *p);
bool supperOpen(const Save *p);
bool validSupper(const Save *p);
const Chapter *supperChapter(const Save *p);
const Task *supperTask(const Save *p, int quest);
const char *supperHint(const Save *p, int quest);
const char *supperAsk(Game *g, int site);
const char *supperVisit(Game *g, int site);
void supperInput(Game *g, Cmd c);
bool inAudience(int area);
bool audienceOpen(const Save *p);
bool validAudience(const Save *p);
int veskaAnswer(unsigned k);
int audienceProof(const Save *p, int row);
int firstEmber(const Save *p);
int relayMove(unsigned k);
int heldEmbers(const Save *p, int turn);
int bankedBrick(unsigned k);
int tryRelay(const Save *p, int mask);
int relayHint(const Save *p);
const Chapter *audienceChapter(const Save *p);
const Task *audienceTask(const Save *p, int quest);
const char *audienceHint(const Save *p, int quest);
const char *audienceAsk(Game *g, int site);
const char *audienceVisit(Game *g, int site);
void audienceInput(Game *g, Cmd c);
bool inPalace(int area);
bool breakfastHour(const Save *p);
bool practiceOpen(const Save *p);
bool validPractice(const Save *p);
const Chapter *practiceChapter(const Save *p);
const Task *practiceTask(const Save *p, int quest);
const char *practiceHint(const Save *p, int quest);
const char *practiceAsk(Game *g, int site);
const WhiteMap *whiteChart(bool high);
char sledPost(const WhiteMap *m, int spot);
bool needleCrossing(const WhiteMap *m, const Sleigh *s, int dir);
int framePart(int part, int turn, int col);
int sledCharge(const WhiteMap *m, const Sleigh *s, int dir);
int sledStep(const WhiteMap *m, Sleigh *s, int dir);
bool readTrip(bool high, unsigned tape, Sleigh *s);
const char *sledCall(const Game *g);
const char *trialTitle(bool high, bool red);
bool overGrate(const Game *g, int lane);
float railDepth(const Game *g, int lane);
bool palaceOpen(const Save *p);
bool validPalace(const Save *p);
int palaceFire(const Save *p, int room);
int gearShift(unsigned k, bool upper, int crew);
int gearVoices(unsigned k, bool upper, int beat);
int gearBeat(unsigned k, bool upper, int beat);
int gearNeed(bool upper, int beat);
const Chapter *palaceChapter(const Save *p);
const Task *palaceTask(const Save *p, int quest);
const char *palaceHint(const Save *p, int quest);
const char *palaceAsk(Game *g, int site);
const char *palaceVisit(Game *g, int site);
void palaceInput(Game *g, Cmd c);
bool validCrossing(const Save *p);
bool turnOpen(const Save *p);
bool validTurn(const Save *p);
const Chapter *turnChapter(const Save *p);
const Task *turnTask(const Save *p, int quest);
const char *turnHint(const Save *p, int quest);
const char *turnAsk(Game *g, int site);
const char *turnVisit(Game *g, int site);
void harePostInput(Game *g, unsigned hit);
bool lettersOpen(const Save *p);
bool betweenBreakfasts(const Save *p);
bool validLetters(const Save *p);
const Chapter *letterChapter(const Save *p);
const Task *letterTask(const Save *p, int quest);
const char *letterHint(const Save *p, int quest);
const char *letterAsk(Game *g, int site);
const char *letterVisit(Game *g, int site);
void letterInput(Game *g, unsigned hit);
void windHares(Game *g);
void walkTheLine(Game *g, bool place);
void haresTick(Game *g);
int postHareBlow(Game *g, int n, int amount);
void postHareWon(Game *g);
int lightHeld(const Game *g);
bool hareVulnerable(const Game *g, int n);
void turnDisk(Haul *w, int which, int step);
int turnMoves(const Haul *w, int which);
int trueSky(int which);
const char *turnHelper(const Save *p);
bool turnStops(const Save *p, int site);
const Task *postRoadBack(const Save *p);
bool lightOpen(const Save *p);
bool validLights(const Save *p);
const Chapter *lightChapter(const Save *p);
const Task *lightTask(const Save *p, int quest);
const char *lightHint(const Save *p, int quest);
const char *lightAsk(Game *g, int site);
const char *lightVisit(Game *g, int site);
const char *lightAtTable(const Save *p);
void lightInput(Game *g, unsigned h);
bool lightKnown(const Save *p, int shape);
const char *cutoutName(int shape);
const char *cutoutMaker(int shape);
const char *lightVoice(const Save *p, int east);
int lightDriver(const Save *p, int east);
const Chapter *slateChapter(const Save *p);
const Task *slateTask(const Save *p, int quest);
const char *slateHint(const Save *p, int quest);
const char *slateAsk(Game *g, int site);
const char *slateVisit(Game *g, int site);
void slateInput(Game *g, unsigned h);
int shelterPins(int leg, int row);
int shelterHoles(int leg, int row, int offset);
int easyTurn(const Haul *w, int leg, int row);
int openPins(const Haul *w, int leg);
void passSlateCart(Game *g, int way);
void wakePatrol(Game *g);
void patrolTick(Game *g);
void advancePatrol(Game *g, int n);
bool seeWindup(const Game *g, const Enemy *e);
int slateBlow(Game *g, int n, int weaponId, int amount);
void slateWon(Game *g, int n);
float coverHere(int beat);
bool coverReady(const Game *g);
bool droveOpen(const Save *p);
bool validDrove(const Save *p);
const Chapter *droveChapter(const Save *p);
const Task *droveTask(const Save *p, int quest);
const char *droveHint(const Save *p, int quest);
const char *droveAsk(Game *g, int site);
const char *droveVisit(Game *g, int site);
int breathPath(const Haul *w);
void gateInput(Game *g, unsigned h);
void wakeWatch(Game *g);
void watchTick(Game *g);
void advanceWatch(Game *g, int n);
bool watchShield(const Game *g);
int hookBend(const Game *g);
bool screened(const Game *g, int n);
int watchBlow(Game *g, int n, int id, int amount);
void watchWon(Game *g, int n);
bool lidOpen(const Save *p);
bool validLid(const Save *p);
const Chapter *lidChapter(const Save *p);
const Task *lidTask(const Save *p, int quest);
const char *lidHint(const Save *p, int quest);
const char *lidAsk(Game *g, int site);
const char *lidVisit(Game *g, int site);
bool lidStands(const Save *p, int site);
bool supperTime(const Save *p);
int lidTilt(const Haul *w);
bool lidCool(const Haul *w, unsigned k);
void lidInput(Game *g, unsigned hit);
void liftLid(Game *g);
bool wheelOpen(const Save *p);
bool validWheel(const Save *p);
void cartTime(Save *p, int ticks);
CartPose cartOnRoad(unsigned k);
CartPose pullingCart(CartPose c, unsigned k);
bool wheelStands(const Game *g, int site);
const Chapter *wheelChapter(const Save *p);
const Task *wheelTask(const Save *p, int quest);
const char *wheelHint(const Save *p, int quest);
const char *wheelAsk(Game *g, int site);
const char *wheelVisit(Game *g, int site);
void haulInput(Game *g, Cmd c);
int hubOffset(const Haul *w, int lane);
bool rimTarget(const Game *g, int hand);
void stillRim(Game *g, int hand);
void rollHoop(Game *g, bool rack);
bool hoopStep(Game *g, Cmd c);
const char *hoopCue(const IronHoop *r);
int gloveCatches(const Save *p);
float valveX(int lane);
bool overValve(const RailFight *r, int lane);
bool gloveKnown(const Game *g);
const char *gloveCue(const Game *g);
bool malkaOath(Game *g);
bool inFurnace(int area);
bool furnaceOpen(const Save *p);
bool validFurnace(const Save *p);
const Chapter *furnaceChapter(const Save *p);
const Task *furnaceTask(const Save *p, int quest);
const char *furnaceHint(const Save *p, int quest);
const char *furnaceAsk(Game *g, int site);
const char *furnaceVisit(Game *g, int site);
void furnaceInput(Game *g, Cmd c);
int tenderHours(const Save *p);
int chosenRepair(const Save *p);
int furnaceLoad(unsigned bits);
int forgeBand(const Save *p);
int forgePosition(int tick);
bool craneMove(int at, int dx, int dz, int *dest);
int driftAt(unsigned bits);
int driftHint(int at);
bool driftPost(int n);
bool repairReady(unsigned bits, int n);
int petalFlow(unsigned bits);
void moveOnRail(Game *g, RailFight *r, Cmd c, float speed);
enum RailInput railStroke(Game *g, RailFight *r, Cmd c);
int ramBeats(const RailFight *r);
bool ramLoose(const Game *g);
bool ramCooling(const RailFight *r);
float railGap(const RailFight *r);
void hammerStart(Game *g);
void hammerStep(Game *g, Cmd c);
void hammerRest(Game *g);
const char *hammerCue(const Game *g);
void loadClear(Game *g, bool fought);
bool inAbbey(int area);
bool debtOpen(const Save *p);
bool validDebt(const Save *p);
const Chapter *debtChapter(const Save *p);
const Task *debtTask(const Save *p, int quest);
const char *debtHint(const Save *p, int quest);
const char *debtAsk(Game *g, int site);
const char *abbeyVisit(Game *g, int site);
void abbeyInput(Game *g, Cmd c);
int pipeSetting(unsigned bits, int step);
int debtMatch(int a, int b);
void debtFile(Game *g, bool book);
const char *debtText(const Game *g);
void debtInput(Game *g, Cmd c);
bool debtEvidence(unsigned k);
extern const CaseNote debtNotes[BELL_LEAVES];
bool greyOpen(const Save *p);
bool validBellows(const Save *p);
const Chapter *greyChapter(const Save *p);
const Task *greyTask(const Save *p, int quest);
const char *greyHint(const Save *p, int quest);
const char *greyAsk(Game *g, int site);
const char *greyVisit(Game *g, int site);
void greyInput(Game *g, Cmd c);
void greyPage(Game *g, int mode);
void greyStep(Game *g);
bool alongThread(const Game *g, float x, float z);
bool greyWalk(int area);
bool inShelter(float x, float z);
float frontLine(const Game *g);
bool feedOpen(const Game *g, unsigned side);
bool feedHeld(unsigned k, unsigned side);
int woodWeight(unsigned k, unsigned side);
int hotMarten(const GreyHold *h);
void packBegin(Game *g);
void packStep(Game *g, Cmd c);
const char *packAdvice(const Game *g);
void packWon(Game *g, bool held);
bool ashOpen(const Save *p);
bool validAshbank(const Save *p);
const Chapter *ashChapter(const Save *p);
const Task *ashTask(const Save *p, int quest);
const char *ashHint(const Save *p, int quest);
const char *ashAsk(Game *g, int site);
const char *ashVisit(Game *g, int site);
void ashInput(Game *g, Cmd c);
void ashPage(Game *g, int mode);
void ashCross(Game *g, bool fight);
bool ashDusk(const Save *p);
float ashDraw(const Save *p);
int ashHeat(unsigned taps, int stove);
unsigned ashTurn(unsigned taps, int site, int delta);
bool ovenRing(const Save *p, int weapon);
void turnBegin(Game *g);
void turnInput(Game *g, Cmd c);
const char *turnMemo(const Game *g);
int turnWarn(const Game *g);
int turnRest(const Game *g);
float turnReach(const Save *p);
bool turnBare(const Game *g);

void setBoat(DishBoat *b, const Save *p, bool stew);
int boatLid(const DishBoat *b, int port);
bool boatHome(const DishBoat *b);
int boatWay(const DishBoat *b, int *length);
bool boatStep(DishBoat *b, int direction);
bool sleeveOpen(const Save *p);
bool validSleeve(const Save *p);
const Chapter *sleeveChapter(const Save *p);
const Task *sleeveTask(const Save *p, int quest);
const char *sleeveHint(const Save *p, int quest);
const char *sleeveAsk(Game *g, int site);
const char *sleeveVisit(Game *g, int site);
bool sleeveShortcut(Game *g, unsigned hit);
void sleeveInput(Game *g, Cmd c);
int sleevePattern(const Save *p, int frame);
int sleevePort(int area);
bool sleeveGlow(const Save *p);

bool farstepOpen(const Save *p);
bool validFarstep(const Save *p);
const Chapter *farstepChapter(const Save *p);
const Task *farstepTask(const Save *p, int quest);
const char *farstepHint(const Save *p, int quest);
const char *farstepVisit(Game *g, int site);
const char *farstepAsk(Game *g, int site);
void farstepInput(Game *g, Cmd c);
void farstepPage(Game *g, int page);
void farstepWhistle(Game *g);
void guideRoots(Game *g,unsigned hit);
void farstepWin(Game *g, bool battle);
void hedgeBegin(Game *g);
void hedgeInput(Game *g, Cmd c);
bool barkOpen(const HedgeFight *d, int archer);
float woodReach(const Save *p);
int woodWindow(const Game *g);
const char *forkReply(const Game *g);
bool quayOpen(const Save *p);
bool validQuay(const Save *p);
bool quayReady(const Save *p);
bool quayPairable(const Save *p);
const Chapter *quayChapter(const Save *p);
const Task *quayTask(const Save *p, int quest);
const char *quayHint(const Save *p, int quest);
const char *quayVisit(Game *g, int site);
const char *quayAsk(Game *g, int site);
void quayInput(Game *g, Cmd c);
void quayFile(Game *g, bool book);
void quayNote(Game *g, int row);
int quayMatch(int a, int b);
void slipInput(Game *g, Cmd c);
const char *slipText(const Game *g);
extern const CaseNote slipNotes[SLIP_NOTES];
int ribbonCost(const Save *p);
int loadedSlip(const Save *p);
int ribbonSlip(const Save *p);
bool sandOpen(const Save *p);
bool validSands(const Save *p);
const Chapter *sandChapter(const Save *p);
const Task *sandTask(const Save *p, int quest);
const char *sandHint(const Save *p, int quest);
const char *sandVisit(Game *g, int site);
const char *sandAsk(Game *g, int site);
void sandInput(Game *g, Cmd c);
void readSands(Game *g, bool book);
int shadeMark(int station);
int shadeHint(const int *hand, int station, unsigned knot, int *which);
void shadeTurn(int *hand, int station, int which, int dir, unsigned knot);
int glassMove(int *glass, int which, int move, bool frost);
unsigned waterLatch(const int *glass);
int glassHint(const int *glass, unsigned target);
float duneHeight(float x, float z);
bool rainOpen(const Save *p);
bool knotCredit(const Save *p);
int paperDrift(const Rainbook *r);
int paperDock(const Rainbook *r);
bool validRain(const Save *p);
const Chapter *rainChapter(const Save *p);
const Task *rainTask(const Save *p, int quest);
const char *rainHint(const Save *p, int quest);
const char *rainAsk(Game *g, int site);
const char *rainVisit(Game *g, int site);
void rainInput(Game *g, Cmd c);
void rainPage(Game *g, int mode);
void readRain(Game *g, bool book);
const char *bankName(int station);
const char *bankSound(int station);
int bankSign(int station);
int bellCall(int station,int side);
int bankPin(int station,bool lower);
int passageSlot(int station, int row, int column);
int bendCell(const Rainbook *r,int row,int col);
int firstGap(const Rainbook *r);
int callBeat(int call,int beat);
bool soundMap(const Rainbook *r);
void drumStart(Game *g);
void drumStep(Game *g, Cmd c);
float bellSweep(const Tambour *d);
float bellLane(const Tambour *d,int hand);
float bellX(const Tambour *d,int hand);
float drumFlow(const Tambour *d);
float drumPlateZ(const Tambour *d);
float drumReach(const Save *p,const Tambour *d);
int echoWindow(const Game *g);
const char *drumMessage(const Tambour *d);
int drumSide(const Tambour *d);
void warned(Game *g, bool fought);
float rainHeight(float z);
bool rainSolid(float x,float z,float r,float h);
const RainTree *rainTrees(int *count);

bool voyageOpen(const Save *p);
bool validVoyage(const Save *p);
bool aboardShip(int area);
bool bearingReady(const Save *p);
const Chapter *voyageChapter(const Save *p);
const Task *voyageTask(const Save *p, int quest);
const char *voyageHint(const Save *p, int quest);
const char *voyageAsk(Game *g, int site);
const char *shipVisit(Game *g, int site);
extern const CaseNote bearingNotes[BEARING_NOTES];
void bearingFile(Game *g, bool fromBook);
void bearingInput(Game *g, Cmd c);
int bearingMatch(int a, int b);
const char *bearingText(const Game *g);
void takeBearing(Game *g, int row);
void passageInput(Game *g, Cmd c);
void embarkMode(Game *g, int mode);
void conningInput(Game *g, Cmd c);
int buoyCenter(int leg, int mark);
int buoyStream(int leg, int mark);
int helmGoal(const ShipWatch *t);
float keelX(const ShipWatch *t);
int shipSupper(const Save *p);
const char *menuAboard(int dish);
int turnRope(int state, int pull);
int needleAngle(const ShipWatch *t);
bool thursdayOpen(const Save *p);
bool midwayCanMarch(const Save *p);
bool hasMusicBox(const Save *p);
void windParade(Game *g);
bool validThursday(const Save *p);
const Chapter *thursdayChapter(const Save *p);
const Task *thursdayTask(const Save *p, int quest);
const char *thursdayHint(const Save *p, int quest);
const char *thursdayAsk(Game *g, int site);
const char *thursdayVisit(Game *g, int site);
bool thursdaySite(const Save *p, int site);
int midwayTown(const Save *p);
int midwayFirst(const Save *p);
unsigned midwayStamp(int town);
unsigned midwayStar(int town);
const char *midwayPlace(int town);
void midwayInput(Game *g, Cmd c);
void midwayWin(Game *g, bool star);
void sideshow(Game *g, Cmd c);
int sockWind(const Thursday *t);
int sockStart(const Thursday *t);
int sockPeg(const Thursday *t);
int teaTip(const Thursday *t, bool preview);
int teaSeat(const Thursday *t, int slot);
int jigCell(int cell);
int jigNext(int cell, int direction);
bool hammerOpen(const Save *p);
const Chapter *hammerChapter(const Save *p);
const Task *hammerTask(const Save *p, int quest);
const char *hammerHint(const Save *p, int quest);
const char *hammerAsk(Game *g, int site);
const char *hammerVisit(Game *g);
bool validHammer(const Save *p);
bool rollEarned(const Save *p);
unsigned tieRoll(const Save *p);
bool layOut(const Save *p, Save *next);
bool rememberKit(Game *g, int action);
const char *gearTrouble(const Game *g);
int sittingWith(const Save *p, int row);
int sittingCount(const Save *p);
const Save *portraitKit(const Game *g, Save *view);
void openPortrait(Game *g);
void foldPortrait(Game *g);
void portraitInput(Game *g, Cmd c);
bool equipArm(Save *p, int id, bool other);
int kitBonus(const Save *p, int id);
int armDamage(const Save *p, int id);
const char *rollTrouble(const Game *g);
int bowLimb(const Save *p);
const char *limbName(int limb);
int pullTime(int limb);
int stringExtra(int limb);
void nimbleShot(Game *g, Missile *b, int id);
bool fireflyBow(const Save *p);
bool orderBow(Game *g, int choice);
const char *bowOrder(const Save *p, int choice);
void visitBench(Game *g, int mode);
void workInput(Game *g, Cmd c);
void workNote(Workshop *b, int note);
void treadEnd(Game *g, bool won);
void treadInput(Game *g, Cmd c);
void treadStart(Game *g, bool fight);
int treadGear(const Workshop *b, int lane);
float treadDot(int lane);
bool treadHit(const Workshop *b);
int treadBeat(const Workshop *b);
float treadHeight(const Workshop *b, int lane);
float treadHead(const Workshop *b);
bool treadReady(const Workshop *b, int lane);
bool fireflyWindow(const Game *g);
const Chapter *schoolChapter(const Save *p);
const Task *schoolTask(const Save *p, int quest);
const char *schoolHint(const Save *p, int quest);
const char *schoolAsk(Game *g, int site);
const char *schoolVisit(Game *g, int site);
bool schoolSite(const Save *p, int site);
void millInput(Game *g, Cmd c);
void millPage(Game *g, int mode);
void millClose(Game *g);
void spillway(Game *g, bool duel);
void whorlBegin(Game *g);
int whorlObstacle(const Game *g);
const char *whorlCue(const Game *g);
void whorlStep(Game *g, Cmd c);
void castGrowing(Game *g);
void tickMagic(Game *g);
void guardMagic(Game *g, int n);
void fieldMagic(Game *g, int school);
bool nearRune(const Game *g, int site, float radius);
bool curtainOpen(const Save *p);
bool validCurtain(const Save *p);
const Chapter *curtainChapter(const Save *p);
const Task *curtainTask(const Save *p, int quest);
const char *curtainHint(const Save *p, int quest);
const char *curtainAsk(Game *g, int site);
const char *curtainVisit(Game *g, int site);
bool curtainSite(const Save *p, int site);
void curtainInput(Game *g, Cmd c);
void theaterPage(Game *g, int mode);
void houseRelease(Game *g, bool bout);
void toFootlights(Game *g);
void greenSwim(Game *g, Cmd c);
void diveIn(Game *g);
int nearDiveGoal(const GreenWater *d);
void stagePipes(Game *g, unsigned h);
void finBegin(Game *g);
void finTick(Game *g, Cmd c);
bool thirdOpen(const Save *p);
bool validCup(const Save *p);
const Chapter *thirdChapter(const Save *p);
const Task *thirdTask(const Save *p, int quest);
const char *thirdHint(const Save *p, int quest);
const char *thirdAsk(Game *g, int site);
const char *thirdVisit(Game *g, int site);
bool thirdSite(const Save *p, int site);
void cupFile(Game *g, bool fromBook);
void cupInput(Game *g, Cmd c);
int birthdayHint(const Game *g);
void maudTick(Game *g, bool place);
const char *cupWords(const Game *g);
bool braidOpen(const Save *p);
bool validBraid(const Save *p);
const Chapter *braidChapter(const Save *p);
const Task *braidTask(const Save *p, int quest);
const char *braidHint(const Save *p, int quest);
const char *braidAsk(Game *g, int site);
const char *braidVisit(Game *g, int site);
bool braidSite(const Save *p, int site);
void braidInput(Game *g, Cmd c);
void openFinders(Game *g);
int finderRows(const Save *p);
int braidTarget(const Game *g, int row);
int nearestSource(const Save *p, int item);
int activeFinder(const Save *p, int which);
void finderName(const Save *p, int who, char out[48]);
void scoutTick(Game *g);
bool finderStep(const Game *g, int who, Point *pt);
bool yardOpen(const Save *p);
bool validPicnic(const Save *p);
const Chapter *buttonChapter(const Save *p);
const Task *buttonTask(const Save *p, int quest);
const char *buttonHint(const Save *p, int quest);
const char *buttonAsk(Game *g, int site);
void openButton(Game *g);
void buttonInput(Game *g, Cmd c);
unsigned buttonLog(const Game *g);
bool validParcels(const Save *p);
const Chapter *parcelChapter(const Save *p);
const Task *parcelTask(const Save *p, int quest);
const char *parcelHint(const Save *p, int quest);
const char *parcelAsk(Game *g, int site);
void openParcel(Game *g, int site);
void parcelInput(Game *g, Cmd c);
const WorkOrder *orderFor(const Save *p, int row);
const char *returnRoute(const Save *p, int row);
int returnPrice(const Save *p, int row);
const char *orderProblem(const Save *p, int row);
void showOrders(Game *g, int site, int row);
void orderInput(Game *g, unsigned h);
bool correctStamp(const Consignment *c, int row);
bool validConvoy(const Save *p);
const Chapter *driverChapter(const Save *p);
const Task *driverTask(const Save *p, int quest);
const char *driverHint(const Save *p, int quest);
const char *driverAsk(Game *g, int site);
const char *driverSupper(Game *g);
void openCart(Game *g);
void openNotebook(Game *g, int skill);
void escortStep(Game *g, Cmd c);
void loadSupper(Game *g);
void steerCart(Game *g, Cmd c);
void underCover(Game *g, unsigned hit);
bool showSweep(const Game *g);
void lessonInput(Game *g, unsigned hit);
bool cartReady(const Save *p, int skill);
int cartGuard(const Game *g);
int cartStride(const Save *p);
int cartHand(const Game *g);
bool boatWindow(const Game *g, int skill);
bool riderTaught(const Save *p, int skill);
const char *learnFrom(const Save *p, int skill);
void landSupper(Game *g, bool won);
void cartNote(Game *g, int message);
int reliefWarden(const Save *p);
int reliefSide(const Game *g);
int reliefLimit(const Game *g);
void meetRelief(Game *g);
void changeWatch(Game *g, Cmd c);

int watchSkill(const Save *p, int n);
int watchTrust(const Save *p);
int distinction(const Save *p);
const char *watchTitle(const Save *p, int title);
bool trainedFor(const Save *p, int skill);
bool validYard(const Save *p);
const Chapter *yardChapter(const Save *p);
const Task *yardTask(const Save *p, int quest);
const char *yardHint(const Save *p, int quest);
const char *yardAsk(Game *g, int site);
const char *yardVisit(Game *g, int site);
void yardInput(Game *g, Cmd c);
void playBout(Game *g, Cmd c);
void yardResult(Game *g, bool won);
int swordGrip(const Save *p);
int guardWindow(const Save *p, bool gentle);
int parryWindow(const Game *g);
bool minuteOpen(const Save *p);
bool validMinute(const Save *p);
const Chapter *minuteChapter(const Save *p);
const Task *minuteTask(const Save *p, int quest);
const char *minuteHint(const Save *p, int quest);
const char *minuteAsk(Game *g, int site);
bool minuteSite(const Save *p, int site);
const char *minuteVisit(Game *g, int site);
void minuteFile(Game *g, bool fromBook);
int minuteMatch(int a, int b);
const char *minuteText(const Game *g);
void minuteInput(Game *g, Cmd c);
void fileClose(Game *g);
void fileTurn(Game *g, int mode);
int westGuest(const Save *p);
int westCloth(const Save *p);
int westLamp(const Save *p);
bool riverOpen(const Save *p);
bool validCasebook(const Save *p);
const Chapter *caseChapter(const Save *p);
const Task *riverTask(const Save *p, int quest);
const char *riverHint(const Save *p, int quest);
const char *riverAsk(Game *g, int site);
bool riverSite(const Save *p, int site);
const char *riverVisit(Game *g, int site);
bool riverHas(const Save *p, int k);
void riverFile(Game *g, bool fromBook);
void fileInput(Game *g, Cmd c);
bool torsDrawing(const Game *g);
const char *fileText(const Game *g);
int riverMatch(int a, int b);
int plankMove(const FileView *f);
int plankTime(const FileView *f);
int plankSide(const FileView *f);
int plankReturn(const FileView *f);
bool onPlank(const Game *g);
void plankInput(Game *g, Cmd c);
void plankBegin(Game *g, bool chase);
bool nightOpen(const Save *p);
bool validNight(const Save *p);
const Chapter *nightChapter(const Save *p);
const Task *nightTask(const Save *p, int quest);
const char *nightHint(const Save *p, int quest);
const char *nightAsk(Game *g, int site);
void nightMap(Game *g, bool book);
void nightInput(Game *g, Cmd c);
WindSpot nightMark(int stop, int span);
float nightWind(const NightRun *n);
int nightAttack(const NightRun *n);
int nightWarning(const NightRun *n);
int nightMoves(const NightRun *n);
int counterFor(const NightRun *n);
int signalLamp(const NightRun *n, int step);
int nightSignal(const NightRun *n, int step);
float nightWidth(const NightRun *n);
bool litForMail(const NightRun *n, int lamp);
bool roostOpen(const Save *p);
bool roostBuilt(const Save *p);
bool validRoost(const Save *p);
int roostGuest(const Save *p);
Point roostSeat(const Save *p);
void landRoost(Game *g);
int roostBed(const Save *p, int i);
int roostTray(const Save *p);
int roostFavourite(int i);
int roostStays(const Save *p);
const char *roostName(int i);
void roostMorning(Save *p);
const char *roostGoodMorning(int guest);
bool roostBlock(const Save *p, float x, float z, float radius);
const Chapter *roostChapter(const Save *p);
const Task *roostTask(const Save *p, int quest);
const char *roostHint(const Save *p, int quest);
const char *roostAsk(Game *g, int site);
bool roostSiteOpen(const Save *p, int site);
Site roostSite(const Save *p, int site, Site s);
const char *roostVisit(Game *g, int site);
bool crossOpen(const Save *p);
bool validCross(const Save *p);
const Chapter *crossChapter(const Save *p);
const Task *crossTask(const Save *p, int quest);
const char *crossHint(const Save *p, int quest);
const char *crossAsk(Game *g, int site);
bool loftSiteOpen(const Save *p, int site);
const char *loftVisit(Game *g, int site);
int reedLevel(const Save *p, int reed);
bool carryingFurl(const Save *p);
int courseGates(int course);
WindSpot coursePost(int course, int post);
float gustAt(float x, float z, float y);
int targetTime(int course);
void raceTime(char *s, size_t size, int ticks);
bool crossFlight(Game *g, Cmd c);
bool peakOpen(const Save *p); // The Grumbling Peak. See peak.h
bool validPeak(const Save *p);
int muttersDone(const Save *p);
const Chapter *peakChapter(const Save *p);
const Task *peakTask(const Save *p, int quest);
const char *peakHint(const Save *p, int quest);
const char *peakAsk(Game *g, int site);
const char *boomBox(Game *g);
float peakFloor(float x, float z);
float peakWall(float y);
WindSpot mutterAt(const Game *g, int i, float *face);
bool peakGoalOpen(const Save *p, int goal);
WindSpot peakSpot(const Game *g);
WindSpot quietAir(const Game *g, int i);
int squallWarns(const Game *g);
float peakGust(const Game *g);
float peakLight(const Save *p);
void enterPeak(Game *g);
void peakSteer(Game *g, Cmd c);
void peakTick(Game *g);
float boomRing(const PeakTrip *k, int n);
float boomRingHigh(int n);
int boomRings(const Game *g);
int boltWarns(const Game *g);
int breathsFor(const Game *g, int who);
int countFor(int go);
int countLasts(int go);
void countInput(Game *g, unsigned hit);
bool windsOpen(const Save *p); // Wings and Weather. See winds.h
bool validWinds(const Save *p);
int windLabels(const Save *p);
bool flyerAsks(const Save *p, int i);
int lastFlyer(const Save *p);
int skyPicked(const Save *p);
void shutDrawers(Save *p);
int labelFor(int drawer);
bool labelInHand(const Save *p, int who);
bool windSiteOpen(const Save *p, int site);
const Chapter *windChapter(const Save *p);
const Task *windTask(const Save *p, int quest);
const char *windHint(const Save *p, int quest);
const char *windAsk(Game *g, int site);
const char *windVisit(Game *g, int site);
void wingInput(Game *g, unsigned hit);
void labelInput(Game *g, unsigned hit);
void windTick(Game *g);
float roundFloor(float x, float z); // And weatherround.c
bool goalOpen(const Save *p, int goal);
int nextGoal(const Save *p);
float raceLength(void);
WindSpot geeseAt(float flown, float *yaw);
WindSpot goalSpot(const Game *g);
void leaveHill(Game *g);
void landHome(Game *g);
void roundInput(Game *g, Cmd c);
bool kindsOpen(const Save *p); // Six kinds of dragon. See kinds.h
bool validKinds(const Save *p);
int kindNoted(const Save *p, int i);
int kindNext(const Save *p);
bool kindsGather(const Save *p);
int kindPlace(const Save *p, int i);
int kindFolk(int site);
bool kindSiteOpen(const Save *p, int site);
bool kindRowUp(const Game *g);
bool kindBlocks(const Game *g, int area, float x, float z, float r);
const Chapter *kindChapter(const Save *p);
const Task *kindTask(const Save *p, int quest);
const char *kindHint(const Save *p, int quest);
const char *kindAsk(Game *g, int site);
int kindAct(int clock);
const char *kindVisit(Game *g, int site);
void watchInput(Game *g, unsigned hit);
void kindTick(Game *g);
bool warmOpen(const Save *p); // Warm Rock. See warmrock.h
bool validWarm(const Save *p);
int warmNest(const Save *p);
int warmTaught(const Save *p);
bool warmAway(const Save *p);
int poolWarmth(const WarmTrip *t, int k);
bool warmSolid(float x, float z, float r, float height);
bool warmBlocks(const Game *g, int area, float x, float z, float r);
bool warmSiteOpen(const Save *p, int site);
const Chapter *warmChapter(const Save *p);
const Task *warmTask(const Save *p, int quest);
const char *warmHint(const Save *p, int quest);
const char *warmLetter(Game *g, int site);
const char *warmVisit(Game *g, int site);
void classInput(Game *g, unsigned hit);
void nestInput(Game *g, unsigned hit);
void warmTick(Game *g);
bool postOpen(const Save *p); // The old post roads. See postroads.h
bool validPost(const Save *p);
int postLit(const Save *p);
float roadMiddle(float z);
float roadEnd(const Save *p);
bool officeSolid(float x, float z, float r, float height);
bool roadSolid(float x, float z, float r, float height);
bool roadBlocks(const Save *p, int area, float x, float z, float r);
#include "milestones.h"
bool postSiteOpen(const Save *p, int site);
int nextLetter(const Save *p);
const Chapter *postChapter(const Save *p);
int postFirst(const Save *p);
const Task *postTask(const Save *p, int quest);
const char *postHint(const Save *p, int quest);
const char *postAsk(Game *g);
const char *handLetter(Game *g, int site);
const char *postVisit(Game *g, int site);
void sortInput(Game *g, unsigned hit);
bool crinkleShooed(Game *g, int k);
void lightPost(Game *g, int k);
void postTick(Game *g);
HillPoint roadLampTop(int k); // Where she puffs, along the road
void puffRoad(Game *g, int k);
bool hillOpen(const Save *p); // Flying lessons. See hophill.h
bool canGlide(const Save *p);
bool canFetch(const Save *p);
bool canLight(const Save *p);
bool lessonsPassed(const Save *p);
bool cinderGrown(const Save *p);
float cinderSize(const Save *p);
bool validHop(const Save *p);
void hopMorning(Save *p);
bool hillSiteOpen(const Save *p, int site);
int nextHop(const Save *p);
const Task *hillTask(const Save *p);
const char *hillHint(const Save *p);
bool hillWindy(const Game *g);
void growCinder(Game *g, bool grown);
void hillGlideInput(Game *g, Cmd c);
void hillTallInput(Game *g, unsigned hit);
const char *hillVisit(Game *g, int site);
void hillTick(Game *g);
bool hillSolid(float x, float z, float r, float height);
bool heardSiteOpen(const Save *p, int site);
const char *heardVisit(Game *g, int site);
bool chairOut(const Save *p, int k);
bool chairTried(const Save *p, int k);
int chairsTried(const Save *p);
int nextChair(const Save *p); // -1 once you've sat in all of them
int chairAt(const Save *p, int area, float x, float z, float r);
float chairFace(int k);
Point chairPlace(int k); // Where the legs are. The site is just in front
int chairSat(const Game *g); // The one you're sitting in, or -1
const char *chairVisit(Game *g, int site);
void newsLines(const Save *p, char *out, int size);
const char *homeWords(const Save *p, int site); // What a friend says once the bell has rung at home, or NULL
const char *tableVisit(Game *g, int site);
void dawnInput(Game *g, unsigned h);
void finaleInput(Game *g, unsigned h);
bool gullySolid(float x, float z, float r, float height);
bool gullySettled(const Save *p); // One way or the other
int gaveBack(const Save *p);
bool gullyDone(const Save *p);
bool validGully(const Save *p);
const Task *gullyTask(const Save *p);
bool gullyOpen(const Save *p, int site);
bool gullyFoe(int n);
void wakeGully(Game *g);
bool showingOff(const Game *g, int n);
int gullyBlow(Game *g, int n, int amount);
void gullyWon(Game *g, int n);
void washdayMood(Game *g, int n, float d);
void gullyTick(Game *g);
const char *gullyVisit(Game *g, int site);
int hollowOf(int area); // Which of the four, or -1
bool hollowFoe(int n);
bool hollowSolid(int area, float x, float z, float r, float height);
int cluesRead(const Save *p, int k);
bool settledIt(const Save *p, int k);
bool thanked(const Save *p, int k); // Written up, and its keepsake taken
int nuisancesThanked(const Save *p);
bool secondOpen(const Save *p);
bool validThreads(const Save *p); // Mabel's bottom drawer. See threads.h
bool threadsOpen(const Save *p, int site);
bool threadGot(const Save *p, int k);
bool threadHome(const Save *p, int k);
bool threadCarried(const Save *p, int k);
bool takingThread(const Game *g, int k); // Just this minute, so it's still in the picture
int threadsHome(const Save *p);
bool threadsTied(const Save *p);
int nextThread(const Save *p);
int threadSite(const Save *p);
const char *tellThread(Game *g, int site); // Said once, or NULL
const char *threadsVisit(Game *g, int site);
void threadLine(const Save *p, char *out, int size);
bool validBand(const Save *p); // A song for everyone. See band.h
bool tuneKnown(const Save *p, int k);
int tunesKnown(const Save *p);
int instrumentsLent(const Save *p);
int instrumentNow(const Save *p);
int nextTune(const Save *p);
int bandSite(const Save *p);
const char *tellTune(Game *g, int site);
const char *bandVisit(Game *g, int site);
void bandInput(Game *g, unsigned h);
void bandTick(Game *g);
Point bandStool(int k); // In the order of the tunes
bool onStage(const Game *g, int site); // Up on the bandstand, and nowhere else
bool bandDancing(const Game *g, float x, float z);
bool validYear(const Save *p); // The wheel on the green. See seasons.h
int seasonOf(const Save *p);
int seasonIn(const Save *p, int days); // And if nobody touches it
int cropSeason(int crop);
bool inSeason(const Save *p, int crop); // It comes up a night sooner
int fishSeason(int kind);
bool plump(const Save *p, int kind); // It bites sooner, and it's been eating
bool blooming(int area); // Where the leaves turn
bool yearTurns(const Save *p);
bool yearFound(const Save *p, int k);
bool yearHung(const Save *p, int k);
bool yearSaw(const Save *p, int k);
int yearSights(const Save *p);
bool yearOpen(const Game *g, int site);
int yearSite(const Save *p);
const char *yearVisit(Game *g, int site);
const char *tellYear(Game *g, int site); // Izzy, once or twice
void yearTick(Game *g);
void yearLine(const Save *p, char *out, int size);
void yearMorning(Save *p);
bool validSecond(const Save *p);
bool hollowOpen(const Save *p, int site);
int nextNuisance(const Save *p);
int secondSite(const Save *p);
const Task *hollowTask(const Save *p);
void wakeHollow(Game *g);
bool overDrain(float x, float z);
int hollowBlow(Game *g, int n, int amount);
void hollowWon(Game *g, int n);
void nuisanceMood(Game *g, int n, float d);
int echoesOf(const Game *g, int n);
void hollowTick(Game *g);
const char *hollowVisit(Game *g, int site);
bool knowsLull(const Save *p);
int lullCost(const Save *p);
bool tired(const Game *g, int n); // Tired enough to be sung to
int nearTired(const Game *g);
bool askLull(Game *g, Cmd c);
void lullSpell(Game *g);
extern const CryptWall trovePillars[];
extern const int trovePillarCount;
bool troveSolid(float x, float z, float r, float height);
bool poolBlocks(const Save *p, float x, float z, float r);
int propAsks(int prop);
int armStep(const Save *p, int k);
bool ownsArm(const Save *p, int k);
int armsOwned(const Save *p);
bool wields(const Save *p, int k);
int armOf(int weaponId);
bool holds(const Save *p, int weaponId); // The other one of the pair
void swapArm(Save *p, int weaponId);
bool hasPair(const Save *p, int weaponId); // Something else to hold instead
const char *pairName(const Save *p, int id);
bool treasured(const Save *p, int k);
int treasuresFound(const Save *p);
int setCount(const Save *p, int set);
bool setShown(const Save *p, int set);
int onShow(const Save *p);
bool validTrove(const Save *p);
bool propDone(const Save *p, int prop);
bool poolFrozen(const Save *p, int prop);
bool propOpen(const Game *g, int prop);
int propNear(const Game *g, int asks, float reach);
void askProps(Game *g, int asks, float reach);
int propSite(const Save *p, int prop);
int nextPiece(const Save *p, int set);
int nextTreasure(const Save *p);
bool cellarGuest(const Save *p);
int guestToday(const Save *p);
const char *troveVisit(Game *g, int site);
bool troveOpen(const Save *p, int site);
float dodgeEase(const Save *p);
int troveDamage(const Save *p, int id);
float weaponReach(const Save *p, int id);
void troveMorning(Save *p);
void troveTick(Game *g);
bool snowmanBlocks(const Save *p, int area, float x, float z, float r);
int skiesSeen(const Save *p);
int snowRolled(const Save *p);
int snowmen(const Save *p);
bool tunesWritten(int word, unsigned heard);
bool knownTunes(const unsigned *heard);
int tunesHeard(const Save *p);
bool tuneHeard(const Save *p, int k);
bool validSkies(const Save *p);
bool snowAtHeap(const Save *p);
bool skyOpen(const Save *p, int site);
int daysUntil(const Save *p, int sky);
const char *skyVisit(Game *g, int site);
int homeTune(const Save *p, int usual);
bool umbrellaUp(const Game *g);
void skyMorning(Save *p);
void skyTick(Game *g);
bool metPet(const Save *p, int pet);
int petBond(const Save *p, int pet);
bool bestOfFriends(const Save *p);
int lessonsLearned(const Save *p);
bool validPets(const Save *p);
void petsMorning(Save *p);
bool petsOpen(const Save *p, int site);
bool petsSolid(int area, float x, float z, float r, float height);
const char *petsVisit(Game *g, int site);
bool validSnug(const Save *p);
void snugMorning(Save *p);
bool snugOpen(const Save *p, int site);
int snugColor(const Save *p, int k); // One of the five things in the book of colors
int sparkColor(const Save *p);
int picturesHung(const Save *p);
bool pictureHung(const Save *p, int k);
int snugCaller(const Save *p); // Who's come to sit by the fire, or -1
int callerSite(int k);
const char *snugVisit(Game *g, int site);
void swatchInput(Game *g, unsigned hit);
bool printKnown(const Save *p, int plate); // Whether that woodcut is in the story so far
bool jigsawKnown(const Save *p, int k);
int jigsawsKnown(const Save *p);
void openGames(Game *g);
void gamesInput(Game *g, unsigned hit); // Every tick, because apples take time to fall
int crateTop(const signed char *crate, int column);
bool rowOfFour(const signed char *crate, int who, unsigned long long *where);
int rivalColumn(TableTop *t);
int petTalk(const Game *g);
void placePets(Game *g);
void petsTick(Game *g);
bool winterFoe(int n);
void wakeWinter(Game *g);
int stovesBurning(const Game *g);
int winterBlow(Game *g, int n, int amount);
void winterWon(Game *g, int n);
void winterMood(Game *g, int n, float d);
void tableTick(Game *g);
enum { DAWN_LOOK = 1500 }; // The sun is on the ridge
const char *souvenirName(int id);
const char *souvenirWords(int id);
int souvenirOf(const Save *p);
int journeysBefore(const Save *p);
bool broughtCoat(const Save *p, int id);
bool broughtSign(const Save *p, int sign);
int coatsPacked(const Save *p);
bool journeyDone(const Save *p); // Home from the last meeting
Save dawnAgain(const Save *p, int souvenir);
bool validAgain(const Save *p);
bool ownsFinery(const Save *p, int id);
int finerOn(const Save *p, int place); // -1 for nothing
int fineryOwned(const Save *p);
bool validFinery(const Save *p);
const char *nobodyToWear(const Save *p, int id);
const char *buyFinery(Save *p, int id);
void openFinery(Game *g, bool stall);
void fineryInput(Game *g, Cmd c);
int lightsFound(const Save *p);
int nextLight(const Save *p); // -1 once they're all found, or on a first journey
bool againOpen(const Save *p, int site);
const char *againVisit(Game *g, int site);
int houseOf(int area); // One of the six in Brindlewick, or -1
bool hasKitten(const Save *p, int k);
int kittensFound(const Save *p);
int houseCat(const Save *p);
int carrying(const Save *p);
int clockHour(const Game *g, int k);
int shopShare(const Save *p);
int shopRate(const Save *p);
bool validHomes(const Save *p);
bool homesOpen(const Save *p, int site);
const char *homesVisit(Game *g, int site);
const char *handOver(Game *g, int site);
void mindShop(Game *g);
void openCounter(Game *g, int trade);
// Money, all on one page
InnPlan innPlan(const Save *p, bool pack);
int canCollect(const Save *p, int waiting);
Business business(const Save *p, int k);
bool inBusiness(const Save *p);
int coinsEachDay(const Save *p);
int payback(const Business *b); // In days, rounded up. Nought when there's nothing to pay back.
void settleJars(Game *g);
// The copper pot
const char *larderName(int k);
int larderHas(const Save *p, int k);
bool homePot(const Save *p);
int shelfHas(const Save *p, int k);
int leftToStir(const Game *g, int k, bool pantry);
bool spendFromShelf(Save *p, int id);
bool panInHand(const Save *p);
bool panBook(const Game *g);
bool knowsDish(const Save *p, int dish);
int dishesKnown(const Save *p);
int mealToday(const Save *p);
bool fedOn(const Save *p, int dish);
int ordersSent(const Save *p);
const char *cookTitle(const Save *p);
bool validPot(const Save *p);
void potMorning(Save *p);
bool dishReady(const Save *p, int dish); // Everything it needs, in the pack and the barrow
bool dishUp(Save *p, int dish);
int judgeToday(const Save *p);
int ribbonToday(const Save *p, int table);
int onTable(const Save *p, int table);
int bestRibbon(const Save *p, int table);
int redRibbons(const Save *p);
int judgesPleased(const Save *p);
int showCups(const Save *p);
bool seedsWon(const Save *p, int crop);
int entryLikes(int table, int k);
const char *entryName(int table, int k);
const char *tableName(int table);
int showEntries(const Save *p, int table, int list[]);
bool validShow(const Save *p);
bool validIsles(const Save *p);
bool isleGround(float x, float z, float r);
bool isleSolid(float x, float z, float r, float height);
Point isleEdge(float x, float z, float *miss);
bool isleStep(Game *g, float dx, float dz, float radius);
Point isleFooting(const Game *g);
void islesTick(Game *g);
bool islesOpen(const Save *p, int site);
int starsFound(const Save *p);
int gamesWon(const Save *p);
int hidingNow(const Game *g);
const Chapter *islesChapter(const Save *p);
const Task *islesTask(const Save *p, int quest);
const char *islesHint(const Game *g, int quest);
const char *lampWords(Game *g, int site); // From anybody with something to give to it, or NULL
const char *islesVisit(Game *g, int site);
void showMorning(Save *p);
const char *showVisit(Game *g, int site);
void showInput(Game *g, unsigned hit);
extern const char *const rivals[SHOW_TABLES][RIVALS];
bool useCrop(Save *p, int crop);
bool knowsLike(const Save *p, int crop);
bool dishPossible(const Save *p, int dish);
int orderToday(const Save *p, int *who);
bool wantedNow(const Save *p, int dish);
int stirIt(const int in[], int count, int *which);
void openPot(Game *g);
int fishBest(const Save *p, int kind);
int fishKnown(const Save *p);
bool bitesNow(const Save *p, int kind);
int whoBites(const Save *p, int water, unsigned roll);
int fishNext(const Save *p); // The one to try for next, or -1
const char *fishWhen(const Save *p, int kind, char *line, int size);
bool validFish(const Save *p);
const char *tackleVisit(Game *g, int site);
bool tackleOpen(const Save *p, int site);
bool waterReached(const Save *p, int water);
void openFishBook(Game *g);
void fishBookInput(Game *g, unsigned hit);
void landed(Game *g);
float reelWidth(const Game *g);
void stewInput(Game *g, unsigned hit);
void openMoney(Game *g);
void moneyInput(Game *g, unsigned hit);
int callOf(int area); // One of the seven in callers.h, or -1
int callTown(int call);
float callFacing(int call);
int callsSeen(const Save *p);
int nextCall(const Save *p);
bool callsAllDone(const Save *p);
bool validCalls(const Save *p);
int tradeShare(const Save *p, int trade);
int tradeRate(const Save *p, int trade);
int tradeLimit(int trade);
int *tradeTill(Save *p, int trade);
void buyShare(Save *p, int trade);
const char *callsVisit(Game *g, int site);
bool sawCall(const Save *p, int call);
int callDoor(int call); // The sites that go with any of the sixteen
int saltDoor(const TideHouse *h);
int nestDoor(const CryptWall *h);
int callOut(int call);
int drySteps(const Game *g);
int callAgain(int call);
void callReward(Game *g, unsigned *word, unsigned done, int coins, int xp);
void feedCaller(Game *g);
int nextVisit(const Save *p);
bool visitsAllDone(const Save *p);
bool validVisits(const Save *p);
bool watchNeighbor(const Game *g, int who, float x, float z, float *yaw);
Beast beastAt(const Game *g, int spot, int i);
bool upAndAbout(const Save *p, int kind);
bool wildNoted(const Save *p, int kind);
int wildCount(const Save *p);
bool wildFriend(const Save *p); // Nobody wild runs away from one
bool validWilds(const Save *p);
Point wildLead(const Game *g, int kind);
int wildArea(int kind);
int wildSearchArea(int kind, int here);
int wildPin(const Game *g);
const Task *wildTask(const Game *g);
int nextNeighbor(const Save *p);
int framesNext(const Save *p);
static inline bool neighborInView(const Game *g) {
    int n = g->neighbors.looking;
    return g->neighbors.glass && n > 0 && n <= HAUNTS && haunts[n - 1].area == g->p.area;
}
bool studyNeighbors(Game *g, Cmd c);
bool framesOpen(const Save *p);
const char *framesVisit(Game *g);
const char *wildHint(int kind);
bool beenTo(const Save *p, int stop);
const char *visitsVisit(Game *g, int site);
void visitTick(Game *g);
int callArea(int call);
void goInside(Game *g, int call);
void goOutside(Game *g, int call);
int parlorDoor(int k); // Eight more. See parlor.h
int parlorAt(int site); // Which of them this is the door of, or -1
bool parlorOpen(const Save *p, int k);
bool sawParlor(const Save *p, int k);
bool parlorDone(const Save *p, int k);
bool parlorsAllDone(const Save *p);
int nextParlor(const Save *p); // -1 when there's nothing left within reach
bool validParlors(const Save *p);
int drumSock(const Call *c, int k);
int pegPlaces(void);
Point pegPlace(int k);
int lutesHum(const Game *g);
int ownBook(const Save *p);
int bucketSwap(int round);
int bucketSwaps(int round);
float bucketPlace(const Call *c, int slot, float *toward);
void parlorTick(Game *g);
const char *parlorVisit(Game *g, int site);
bool validTogether(const Save *p); // Walks, tricks and a circus. See together.h
bool knowsTrick(const Save *p, int k);
int tricksKnown(const Save *p);
bool satAt(const Save *p, int k);
int placesSat(const Save *p);
bool outWalking(const Save *p); // They've got their hat on, wherever they are
bool goodForTwo(int area);
bool walkingWithYou(const Save *p); // And they're right here
int nextTwo(const Save *p); // -1 when you've sat in all of them
int nextTrick(const Save *p); // -1 when there's nobody ready to learn one
int trickPet(const Game *g);
void tricksInput(Game *g, unsigned h);
bool circusOn(const Game *g);
bool circusNext(Game *g);
const char *togetherVisit(Game *g, int site);
void togetherTick(Game *g);
#include "items.h"
typedef struct {
    const char *name, *words;
    int coins;
    Cost needs;
} BenchJob;
extern const BenchJob benchJobs[BENCH_JOBS]; // Three sets, and then three lanterns. See snowfair.h
extern const char *const lanternNames[TREE_LANTERNS];
extern const int setCoats[HAND_SETS], setHats[HAND_SETS], setPieces[HAND_SETS];
bool handMade(const Save *p, int job);
int madeCount(const Save *p);
int gripsOn(const Save *p);
bool hasLantern(const Save *p, int k);
bool lanternUp(const Save *p, int k);
int lanternsUp(const Save *p);
int dishesOut(const Save *p);
int fairBest(const Save *p, int game);
int wholeSet(const Save *p);
bool validFairBest(unsigned v);
bool validSnowfair(const Save *p);
int nextFair(const Save *p);
Site snowfairSite(const Game *g, Site s, int id);
Point tinMan(const Game *g, int k);
bool wayToTheFair(Game *g); // Points the needle there, if there is a way there yet
void openBench(Game *g);
int benchJob(const Game *g);
const char *makeByHand(Save *p, int job);
void benchInput(Game *g, unsigned h);
void openStall(Game *g, int game);
void fairInput(Game *g, Cmd c);
void snowfairTick(Game *g);
const char *feastLine(int page);
bool feastOn(const Game *g);
bool feastNext(Game *g);
const char *snowfairVisit(Game *g, int site);
bool validTeapot(const Save *p); // A flying teapot, and a rock with sheep on it. See teapot.h
bool potOpen(const Save *p);
const Chapter *teapotChapter(const Save *p);
bool potReady(const Save *p);
int teaCaught(const Save *p);
int bestRings(const Save *p);
bool teapotOpen(const Save *p, int site);
const Task *teapotTask(const Save *p, int quest);
const char *teapotHint(const Game *g, int quest);
const char *noughtPot(Game *g);
const char *potLine(int page);
bool potScene(const Game *g);
bool potNext(Game *g);
bool potFlying(const Game *g);
void flyPot(Game *g, Cmd c);
bool herding(const Game *g);
int sheepIn(const Game *g);
const char *teapotVisit(Game *g, int site);
void teapotTick(Game *g);
enum { POT_PLACES = 6 };
void takeSpoon(Game *g, int area);
extern const Point jellies[JELLIES], kelpBeds[KELP_BEDS], dripBarrels[GUTTERS];
bool skyfulOpen(const Save *p); // Here I come. See skyful.h
bool shushSettled(const Save *p);
bool validSkyful(const Save *p);
bool skyfulSiteOpen(const Save *p, int site);
const Chapter *skyfulChapter(const Save *p);
const Task *skyfulTask(const Save *p, int quest);
const Chapter *skyfulNow(const Game *g);
int hidingSeconds(const Game *g, const Task *task);
const char *skyfulHint(const Game *g, int quest);
const char *noughtSkyful(Game *g);
const char *skyfulInvite(Game *g, int site); // NULL if they've been asked, or needn't be
const char *skyfulVisit(Game *g, int site);
void skyfulTick(Game *g);
void starInput(Game *g, unsigned hit);
void unpackUs(const Save *p, int at[US_STARS], int *name);
void packUs(Save *p, const signed char at[US_STARS], int name);
bool darkSolid(float x, float z, float r, float height);
bool darkLens(float x, float z, float height);
void seekerAt(const Game *g, int i, float *x, float *z, float *face);
bool seekerSees(const Game *g, int i);
bool hushFoe(int n);
void wakeHush(Game *g);
int hushBlow(Game *g, int n, int amount);
void hushWon(Game *g, int n);
void shushMood(Game *g, int n, float d);
bool umOpen(const Save *p); // Um. See um.h
bool umBack(const Save *p);
bool bunnySettled(const Save *p);
bool validUm(const Save *p);
bool umSiteOpen(const Save *p, int site);
const Chapter *umChapter(const Save *p);
const Task *umTask(const Save *p, int quest);
const Task *umNow(const Game *g); // The next card, or the next box
const char *umHint(const Game *g, int quest);
const char *noughtUm(Game *g);
const char *umVisit(Game *g, int site);
void umTick(Game *g);
bool umSolid(float x, float z, float r, float height);
bool cupboardSolid(float x, float z, float r, float height);
bool dustFoe(int n);
void wakeDust(Game *g);
int dustBlow(Game *g, int n, int amount);
void dustWon(Game *g, int n);
void bunnyMood(Game *g, int n, float d);
bool topsyOpen(const Save *p); // The other way up. See topsy.h
bool chandelierSettled(const Save *p);
bool validTopsy(const Save *p);
bool topsySiteOpen(const Save *p, int site);
const Chapter *topsyChapter(const Save *p);
const Task *topsyTask(const Save *p, int quest);
const Task *topsyNow(const Game *g); // Which course you're on, or which lantern you haven't looked at
const char *topsyHint(const Game *g, int quest);
const char *noughtTopsy(Game *g);
const char *topsyVisit(Game *g, int site);
void topsyTick(Game *g);
bool topsySolid(float x, float z, float r, float height);
bool topsideSolid(float x, float z, float r, float height);
bool ballFoe(int n);
void wakeBall(Game *g);
int candlesLit(const Game *g);
int ballBlow(Game *g, int n, int amount);
void ballWon(Game *g, int n);
void chandelierMood(Game *g, int n, float d);
bool playOpen(const Save *p); // The longest playtime. See dawdle.h
bool windSettled(const Save *p);
bool validPlaytime(const Save *p);
bool playSiteOpen(const Save *p, int site);
const Chapter *playChapter(const Save *p);
const Task *playTask(const Save *p, int quest);
const Task *playNow(const Game *g); // The school door or the pupil Miss Thimble named
const char *playHint(const Game *g, int quest);
const char *noughtPlay(Game *g);
const char *playVisit(Game *g, int site);
void dawdleTick(Game *g);
bool cloudInLine(const Game *g, int i);
Point linePlace(int i);
Point smallCloudAt(const Game *g, int i);
bool dawdleSolid(float x, float z, float r, float height);
bool hallSolid(float x, float z, float r, float height);
bool behindDesk(float x, float z, float fx, float fz);
bool hallFoe(int n);
void wakeHall(Game *g);
int hallBlow(Game *g, int n, int amount);
void hallWon(Game *g, int n);
void windMood(Game *g, int n, float d);
bool waveOpen(const Save *p); // The sea that fell up. See sea.h
bool plugSettled(const Save *p);
bool validSea(const Save *p);
bool seaOpen(const Save *p, int site);
const Chapter *seaChapter(const Save *p);
const Task *seaTask(const Save *p, int quest);
const char *seaHint(const Game *g, int quest);
const char *noughtWave(Game *g);
int potPlaces(const Save *p, int *area);
const char *potPlaceName(int area);
void openPotChoice(Game *g);
int potToward(int site, int goal); // Wherever a spoon should go to get you there, or -1 if it isn't a spoon
void potChoiceInput(Game *g, unsigned hit);
const char *seaVisit(Game *g, int site);
void seaTick(Game *g);
bool dripSolid(float x, float z, float r, float height);
bool reefSolid(float x, float z, float r, float height);
bool seaFoe(int n);
void wakeSea(Game *g);
int seaBlow(Game *g, int n, int amount);
void seaWon(Game *g, int n);
void plugMood(Game *g, int n, float d);
bool halfwaySolid(float x, float z, float r, float height);
Point sheepStand(int k);
Point sheepAim(float x, float z);
bool airy(int area); // Where everything weighs about a quarter of what it should
Point steamRing(int k);
int ringTick(int k);
Point skySheep(int k, float tick);
int skySheepTick(int k);
void wearFinery(Save *p, int id, bool on);
bool validOsier(const Save *p); // Seven wishes and three houses. See homecoming.h
bool granted(const Save *p, int k);
int wishesGranted(const Save *p);
bool raised(const Save *p, int k);
int lakeRoof(const Save *p, int k);
int hullColor(const Save *p);
int hullName(const Save *p);
extern const char *const boatNames[BOAT_NAMES];
bool sawLake(const Save *p, int k);
bool rowing(const Game *g);
int nextLake(const Save *p); // -1 when everybody's home
int lakeErrand(const Game *g, int site);
bool osierOpen(const Save *p, int site);
bool lakeWithin(const Game *g, int site);
Point tieUp(const Game *g); // Where you'd step up onto the boards
Site lakeSite(const Game *g, Site s, int id);
int platesLit(const Game *g);
bool mothLit(const Game *g, int k);
const char *homecomingLine(int page);
bool homecomingOn(const Game *g);
bool homecomingNext(Game *g);
bool boatClear(float x, float z);
void rowStep(Game *g, Cmd c);
const char *osierVisit(Game *g, int site);
void osierTick(Game *g);
bool osierSolid(int area, float x, float z, float r, float height);
int toastStage(int clock);
Point bubbleAt(int k, int clock, float *high);
int mossWatch(const Call *c);
int toyRun(int toy); // How long it takes to get to the bell
float toyAt(int toy, int since); // Nought at home, one at the bell
void homesMorning(Save *p);
void sweetInput(Game *g, unsigned hit);
#define SUNROOM_X 14.45f
#define SUNROOM_Z -11.6f
#define SUNROOM_WIDE .85f
#define SUNROOM_DEEP 1.65f
#define PORCH_X 10.f
#define PORCH_WIDE 3.3f
#define PORCH_FRONT -17.5f
#define SWING_X 7.9f
#define SWING_Z -15.75f
bool built(const Save *p, int work);
int worksDone(const Save *p);
bool firstWorks(const Save *p);
int wallColor(const Save *p);
int roofColor(const Save *p);
int potStage(const Save *p, int k);
bool onLoftShelf(const Save *p, int k);
bool validCottage(const Save *p);
void cottageMorning(Save *p);
bool cottageOpen(const Save *p, int site);
bool sunroomBlocks(const Save *p, float x, float z, float r);
bool cottageBlocks(const Save *p, float x, float z, float r);
const char *cottageVisit(Game *g, int site);
int cottageRows(const Save *p);
void cottageInput(Game *g, unsigned hit);
#define ARCH_X -22.5f
#define ARCH_Z 12.f
extern const Point gooseStops[GOOSE_HOPS];
extern const char *const newNames[NEWCOMERS];
bool metNew(const Save *p, int who);
int favorsDone(const Save *p, int who);
int partnerOf(const Save *p);
bool livesWithYou(const Save *p);
bool validCompany(const Save *p);
void companyMorning(Save *p);
bool gardenHours(const Save *p);
bool companyOpen(const Save *p, int site);
int mateSite(const Save *p, int site);
int mateArea(const Save *p, int site);
Point gooseAt(const Game *g);
bool companyBlocks(const Save *p, int area, float x, float z, float r);
void questionInput(Game *g, unsigned hit);
const char *partyHelp(Game *g, int site);
const char *askAlong(Game *g, int site);
bool partyNext(Game *g);
const char *companyVisit(Game *g, int site);
extern const Point clues[SPOORS][CLUES];
const char *tradeName(int k);
const char *makeName(int k);
const char *makeWords(int k);
int marksIn(const Save *p, int trade);
int tradeRank(const Save *p, int trade);
bool madeIt(const Save *p, int make);
bool canMake(const Save *p, int make);
int cropsHeld(const Save *p, int crop);
int giftsHeld(const Save *p, int trail);
int barrowWorth(const Save *p);
int knocksFor(const Save *p);
bool fullMember(const Save *p);
bool cropOpen(const Save *p, int crop);
int nextCurio(const Save *p, int vein);
int hollowAt(const Save *p, int vein);
int rightFeet(const Game *g);
int feetAt(const Game *g, int k);
bool bedReady(const Save *p, int i);
bool validClub(const Save *p);
void clubMorning(Save *p);
bool clubOpen(const Save *p, int site);
bool clubBlocks(const Save *p, int area, float x, float z, float r);
void clubInput(Game *g, unsigned hit);
void openClubBook(Game *g, int page);
const char *clubVisit(Game *g, int site);
bool ownRoom(int area); // The loft, the sunroom, the cellar, the big room, the Snug and the yard
void kittenLine(const Save *p, char *out, int size);
void lightLine(const Save *p, char *out, int size);
bool roomForDawn(const Game *g);
int signsRead(const Save *p, int hunt);
bool validWild(const Save *p);
int huntsPaid(const Save *p);
int wardenRank(const Save *p);
const char *rankName(const Save *p);
bool keepsake(const Save *p, int hunt);
int frostCost(const Save *p);
bool heavyHit(const Game *g, int weaponId);
bool wildOpen(const Save *p, int site);
const Task *huntTask(const Save *p);
void wakeWild(Game *g);
int wildBlow(Game *g, int n, int amount);
void wildWon(Game *g, int n);
void wildTick(Game *g);
const char *wildVisit(Game *g, int site);
void greetThistle(Game *g);
// Where the gold line lies in a dangerous place, and whether an area has one.
bool lineAt(int area, float *z);
float refugeAt(int area);
float ringReach(int kind);
bool cryptFoe(int n);
void bookmark(Game *g, int leaf);
void wakeCrypt(Game *g);
bool shieldUp(const Game *g, int n);
int cryptBlow(Game *g, int n, int weaponId, int amount);
void cryptWon(Game *g, int n);
void cryptPhase(Game *g);
void cryptTick(Game *g);
int guardCost(const Save *p);
int foesNear(const Game *g, float range);
bool switchFoe(Game *g);
#if defined(DF_IOS_PORT)
// The high byte holds an absolute foe number plus one, or, with
// DF_SITE_TAP, a pedal number plus one. Zero keeps the current site.
enum { DF_SITE_TAP = 1u << 23, DF_FOE_UNIT = 1u << 24 };
// Held only. A dedicated whistle has no Face tap or camera change.
enum { DF_ROWAN_CALL = 1u << 30 };
_Static_assert(ENCOUNTERS <= 255, "Encounter number fits the high byte of a tap");
bool dfCanFocus(const Game *g, int n);
bool dfFocusFoe(Game *g, int n);
#endif
bool frostAvailable(const Game *g);
bool askFrost(Game *g, Cmd c);
void frostSpell(Game *g);
bool knowsFrost(const Save *p);
bool canChill(const Game *g, int n);
int shatter(Game *g, int n, int weaponId, int amount);
bool iceLane(int area, float x, float z, float r);
bool openWater(const Save *p, float x, float z, float r);
bool validFrost(const Save *p);
bool frostOpen(const Save *p, int site);
const char *frostVisit(Game *g, int site);
bool waitsTurn(const Game *g, int n);
void oarBout(Game *g, Cmd c);
void bellChoice(Game *g, Cmd c);
const Chapter *choirChapter(const Save *p);
const Task *choirTask(const Save *p, int quest); // NULL when the choir has no say
const char *choirHint(const Game *g, int quest);
const char *ferryWord(Game *g);  // Joss
const char *bellWord(Game *g, int site); // Sedge and Jory, once each
const Chapter *marchChapter(const Save *p);
const Task *marchTask(const Save *p, int quest);
const char *marchHint(const Game *g, int quest);
const char *sisterWord(Game *g);
bool cupLight(const Save *p);
void marchTick(Game *g);
void tideInput(Game *g, Cmd c);
void signalInput(Game *g, Cmd c);
bool patrolNight(const Save *p);
bool startRound(Game *g);
void endRound(Game *g);
bool roundDone(const Game *g);
const char *askOnRound(Game *g);
void roundTick(Game *g);
const Task *holdTask(const Save *p, int quest);
const char *holdHint(const Game *g, int quest);
const char *holdVisit(Game *g, int site);
void dumplingTick(Game *g);
Point dumplingAt(const Game *g);
const char *patDumpling(Game *g);
void roadInput(Game *g, Cmd c);
const Chapter *printerChapter(const Save *p);
const Task *printerTask(const Game *g);
const char *printerHint(const Game *g);
const char *printerInteract(Game *g, int site);
void scopeInput(Game *g, Cmd c);
const Chapter *amberChapter(const Save *p);
const Task *fairGoal(const Game *g, int quest);
const char *fairHint(const Game *g, int quest);
void amberAct(Game *g, int site);
void settleFair(Game *g);
void fairStep(Game *g, Cmd *c);
Site amberSite(const Game *g, int id);
const char *amberPrompt(const Game *g, int id);
bool validAmber(const Save *p);
enum { CAMERA_RAY = -3 };
bool fairSolid(float x, float z, float radius, float height, int except);
bool amberYard(float x, float z, float r, float height, int except);
void handleFreight(Game *g, int id);
int panTotal(unsigned goods);
bool correctLoad(unsigned w, int side);

void vaultArrival(Game *g, int door, int dx, int dz);
void visitWell(Game *g);
const char *heronInteract(Game *g, int site);
void resetVesper(Game *g);
void advanceVesper(Game *g);
void heronStep(Game *g);
void cutBinding(Game *g, int id, int amount);
void receiveOrder(Game *g);
const Task *vesperTask(const Game *g);
const char *vesperHint(const Game *g);
bool skyPass(const Game *g);
void takeStair(Game *g);
const char *skyInteract(Game *g, int site);
const Task *skyTask(const Game *g, int quest);
const char *skyHint(const Game *g, int quest);
void vaultStep(Game *g);
void turnSky(Game *g, Cmd c);
void inspectPots(Game *g);
void potInput(Game *g, unsigned buttons);
const char *potHint(const Game *g);
int nextBorrower(const Save *p);
const char *potName(int i);
const char *glazeName(int index);
// Personal routes occupy a range beyond the discovery and wildlife pins.
enum { PERSONAL = -2048, HOME_BELL = MAP_FLAGS };
static inline int flagIndex(const Game *g) {
    int k = PERSONAL - g->pin;
    return (unsigned)k <= HOME_BELL ? k : -1;
}
// A public sign or a mark from our notebook can be followed across sessions.
static inline int placeIndex(const Game *g) {
    return g->pin < 0 && g->pin >= -NMARKS ? -1 - g->pin : -1;
}
static inline int workSlot(const Game *g) {
    int k = WORK_PIN - g->pin;
    return (unsigned)k < JOB_SLOTS ? k : -1;
}
const Task *spyTask(const Game *g, int k);
Point spyLead(const Game *g, int k);
int spotArea(const Game *g); // Some people move about
static inline int spyPin(const Game *g) {
    int k = SPY_PIN - g->pin;
    return (unsigned)k < OUTINGS ? k : -1;
}
// The old landmark still locates the district. Look for the moving
// subject rather than asking the player to interact with the landmark.
static inline int spotPin(const Game *g) {
    int spy = spyPin(g);
    if (spy >= 0)
        return spied[spy].near;
    int k = SITE_PIN - g->pin;
    if ((unsigned)k >= SITES)
        return -1;
    // A pin on a person follows their shift. A pin on the front door
    // or on the walk itself stays where the traveler put it.
    return g->p.company & MOVED_IN ? mateSite(&g->p, k) : k;
}
static inline int areaPin(const Game *g) {
    int k = AREA_PIN - g->pin;
    return (unsigned)k < AREAS ? k : spotPin(g) >= 0 ? spotArea(g) : -1;
}
static inline bool guidedTravel(const Game *g) {
    return flagIndex(g) >= 0 || placeIndex(g) >= 0 || workSlot(g) >= 0 || areaPin(g) >= 0;
}
static inline bool showNeedle(const Game *g) {
    // Asking for lights or choosing a pin is an explicit request,
    // including when the traveler usually walks alone.
    return storyGuide(g) || g->pin || g->next.lights;
}
// The work page and its places in the world. The saved word is in jobs.h.
bool atBellBoard(const Game *g);
bool eastward(const Save *p);
int boardSite(const Save *p);
int workArea(const Game *g, int slot);
const Task *workTask(const Game *g, int slot);
const Task *wardensWay(int from, int to);
const Task *areaWay(int from, int to);
int farState(const Save *p, int stop);
int farStopOf(int area);
int farFound(const Save *p);
void followArea(Game *g, int area);
void followSpot(Game *g, int site);
void markSpot(Game *g, int site);
void lookCloser(Game *g, int area);
void lookInput(Game *g, unsigned hit);
void reachSpot(Game *g);
const Task *spotTask(const Game *g);
bool routed(int area);
bool siteStands(const Game *g, int site);
int wayTo(int site);
int spotList(const Game *g, short *ids);
int mapRows(const Game *g);
int mapSpot(const Game *g, int row);
const char *spotKind(int site);
const Task *journeysEnd(const Game *g, int quest, int *area);
int nextStory(const Save *p, unsigned turn);
void reachArea(Game *g);
int pinnedStop(const Game *g);
const char *pinTitle(const Game *g);
void openFarMap(Game *g);
void farMapInput(Game *g, unsigned hit);
#include "waybell.h"
int sideSite(const Save *p, int k); // The exact spot, or -1
int noticeSite(const Save *p, int side, int area);
const char *noticeAction(const Save *p, int side);
const SideNotice *sideNotice(int k);
bool sideOpen(const Save *p, int k);
bool sideDone(const Save *p, int k);
int sideArea(const Save *p, int k);
int sidesOpen(const Save *p);
BoardNews boardNews(const Save *p);
bool newsSince(BoardNews now, BoardNews then);
const char *jobProblem(const Game *g, int slot);
bool acceptJob(Game *g, int slot);
void followJob(Game *g, int slot);
bool finishJob(Game *g, int slot);
void dropJob(Game *g, int slot);
void jobInput(Game *g, unsigned hit);
void jobStatus(const Game *g, int slot, char *line, int size);
const Task *jobTask(const Game *g, int slot);
bool jobPoint(const Game *g, int slot, Point *to);
void workStep(Game *g, Cmd c);
bool otherSlip(Game *g, int slot);
bool fullHands(const Game *g); // Something that mustn't be spilled
float mendMark(const Game *g);
float mendRoom(const Game *g);
bool lostNear(const Game *g, Point *at, float *distance);
void callPack(Game *g);
void routWolf(Game *g, int n);
bool deliverPortrait(Game *g, int kind);
bool markPatrol(Game *g, int n);
void stampRematch(Game *g, int id);
void pinDirection(Game *g, int pin);
bool visitedPlace(const Save *p, int id);
bool validFarCalls(const Save *p);
int visitCount(const Save *p);
void reachPlace(Game *g);
int nearbySign(const Game *g);
const Finger *itinerary(int key, int id);
void signInput(Game *g, unsigned h);
void copySign(Game *g, int sign);
bool onSign(const Save *p, int id);
Point signPoint(const Save *p, int id);
void listStops(Game *g);
void stopInput(Game *g, unsigned h);
const char *flagName(int k);
const char *valleyName(float x, float z);
Point flagPoint(const Save *p, int k);
bool flagLanding(Point want, Point *landing);
void previewTrail(const Game *g, GuidePath *trail, Point to);
void atlasOpen(Game *g);
bool showJourney(Game *g);
void atlasInput(Game *g, Cmd c);
void atlasPoint(Game *g, float x, float z);
void atlasFlag(Game *g, int slot);
bool canTrace(const Game *g);
Point tracePoint(const Game *g, TraceStep stop);
void reachFlag(Game *g);

#include "items.h"
#include "salvage.h"
#include "freight.h"
typedef struct {
    unsigned flag;
    int site;
    const char *name;
    const char *description;
} Landmark;
extern const Landmark landmarks[];
extern const int nlandmarks;
bool seenPlace(const Save *p, int id);
int readCount(const Save *p);
int nearbyPlace(const Game *g);
int sharedPlace(const Game *g);
void readPlace(Game *g,int id);
void openCable(Game *g);
void cartVisit(Game *g, int site);
void cartInput(Game *g, Cmd c);
void cartStep(Game *g, Cmd c);
void cartSong(Game *g);
int cartHandle(const Game *g);
float cartToTurn(const Game *g);
float cartRemaining(const Game *g);
float cartWindow(const Game *g);
int cartHold(const Game *g);
Point cartRoad(float distance);
float cartStop(int site);
const char *cartThanks(Game *g);
const Chapter *cartChapter(const Save *p);
bool validCart(const Save *p);
void tendTern(Game *g, bool reset);
void sailSite(Game *g, int id);
bool offerWatch(const Game *g);
const char *watchDoor(Game *g, int id);
void castShade(Game *g, Cmd *c);
void hammerStroke(Game *g);
void castShadow(Game *g);
int shadowSeat(const Game *g);
int footSeal(int area, float x, float z);
const Task *hallGoal(const Game *g, int quest);
const char *hallHint(const Game *g, int quest);
const char *sailAction(const Game *g, int site);
void windInput(Game *g, Cmd c);
void windWalk(Game *g, Cmd c);
const Task *herdTask(const Game *g);
const char *herdHint(const Game *g);
SkyPose skyPose(const Game *g);
void takeWing(Game *g, int voyage);
void flyPass(Game *g, Cmd c);
SkyPose wingPath(int voyage, float tick);
const char *raiseLamp(Game *g, int site);
const char *coastWelcome(Game *g, int site);
void askForLight(Game *g);
void lineInput(Game *g, Cmd c);
void rideLine(Game *g, Cmd c);
int markedPlace(const Save *p,int row);
void guideCrossing(const Save *p, Point *to);
enum { DAY_TICKS=51840, MINUTE_TICKS=36 };
enum { FERRY_WALK = 60 * MINUTE_TICKS }; // One hour on a town clock
enum { POSE_HOUR = 216000 };
typedef struct {
    float sun, mist, cloud, rain, snow, wind;
    float fog, rumble, lying; // A foggy day, thunder a long way off, and how much snow is on the ground
    float bow; // A rainbow. It comes out on the far side of a shower and stays about an hour.
} Weather;
Weather weatherAt(const Save *p);
bool supperShower(const Save *p);
int dayInMind(int sunrise);
int localMinute(const Save *p);
void passTime(Save *p, int ticks);
void updateNeighbors(Game *g, bool place);
void bustle(Game *g, bool place);
bool spyInput(Game *g, unsigned hit); // False when it's time to shut the page
Site liveSite(const Game *g, int site);
bool couldBeIn(int site, int area); // Quick. liveSite has the last word
// In site order. Valid until the next call for a different area.
const uint16_t *localSites(int area, int *count);
const uint16_t *nearbySites(int area, float x, float z, int *count);
bool mayReachSite(const Game *g, int id); // Reject distant prompts before resolving names and availability
void walkResident(Neighbor *n, int id, Point pt, bool remote);
void routine(Game *g, int id, Neighbor *n, bool place, float direction);
const char *stationName(const Game *g, int site);
bool onDuty(const Game *g, int site);
const Task *findResident(int id);
int townSize(const Save *p);
int residentAt(const Save *p, int row);
int visitingSite(const Game *g);
const Task *visitGoal(const Save *p, int id);
int residentRow(const Save *p, int site);
int hammerBeat(int tick);
void train(Game *g, int skill, int amount);
void giveCoins(Game *g, int coins);
void chart(Game *g);
const char *forestVisit(Game *g, int site);
void slideLeaf(Game *g, Cmd c);
void writeLetter(Game *g,Cmd c);
const char *foxAnswer(int ink);
int wingInk(const Save *p);
void turnWing(Game *g);
const char *firstLightStory(const Save *p);
// Case positions belong to the book. Only the original deeds are saved.
enum {
    GOLD_BAND, SNOW_SEAL, LEAF_SEAL, FOX_SEAL,
    SILVER_THREAD, RETURN_COIL, VAULT_NOTE, ORCHARD_GATE, KEEPS
};
bool kept(const Save *p, int kind);
int keepsakes(const Save *p);
int keepsakeLead(const Game *g);
const char *keepsakeStory(const Game *g);
void openKeepsakes(Game *g);
void keepsakeInput(Game *g, Cmd c);
void liftPetal(Game *g);
void journalInput(Game *g, Cmd c);
void journalTab(Game *g, int tab);
void backToChapter(Game *g);
void followChapter(Game *g, bool map);
void walkHart(Game *g, bool entering);
void tendFlock(Game *g, bool place);
int callRange(const Game *g);
void whistleFlock(Game *g);
const char *pinkWool(Game *g);
void garlandInput(Game *g);
const char *garlandVisit(Game *g,int site);
typedef struct {
    // Optional activities have no quest. Their own notes take the place of a journal link.
    int plate, quest;
    const char *title, *memory, *question;
} StoryCard;
enum { PRINT_WORDS = 4, STORY_PRINTS = 135 };
// Four loose pictures follow the saved book. These additional prints are
// only shown on a reread. They can never become a saved bookmark.
enum {
    STEP_PRINT = STORY_PRINTS + 4,
    EAR_PRINT, PAW_PRINT, LANTERN_PRINT, FOLD_PRINT,
    ROAD_PRINTS = FOLD_PRINT - STEP_PRINT + 1,
    LIFE_PAGES = 13 // More of the same, on pictures you've already seen
};
// Stable woodcut IDs shared with the closing pages, jigsaws and story book.
enum { TABLE_PLATE = 44, UP_PLATE, SHARED_PLATE, RETURNED_PLATE, ROPE_PLATE, AGAIN_PLATE, GAP_PLATE, FOUND_PLATE, POT_PLATE, LEGS_PLATE, SPOUT_PLATE, HARBOR_PLATE, QUEUE_PLATE, DING_PLATE, HELLO_PLATE, LANTERN_PLATE, UM_PLATE, FIRST_PLATE, TEN_PLATE, US_PLATE, LATE_PLATE, LAMP_PLATE, TOAST_PLATE, SMILE_PLATE, KINDS_PLATE, STILL_PLATE, ROUND_PLATE, DRAWER_PLATE, PEAK_PLATE, COUNT_PLATE, KITE_PLATE, REED_PLATE, SLATE_PLATE, KEY_PLATE, FERRY_GLASS_PLATE, SIGNED_PLATE, ONLY_KEY_PLATE, LITTLE_RIVER_PLATE, STAR_BOW_PLATE, PORTER_PLATE, YARD_PLATE, TWO_HANDLES_PLATE, BRAID_PLATE, POCKETS_PLATE, PIPE_PLATE, NOTCH_PLATE, HELMET_PLATE, LAST_SEAT_PLATE, THREE_HANDS_PLATE, CUTTINGS_PLATE };
int recapCount(const Save *p);
StoryCard storyCard(const Save *p, int row);
int homeNews(const Save *p, int index, StoryCard *card);
int myRoad(const Save *p, int index, StoryCard *card);
int lifePage(const Save *p, int index, StoryCard *card);
StoryCard finaleCard(const Save *p, int page, int *extra);
void turnStory(Game *g, unsigned hit);
// The first shelf is visible from the opening. Later pages can be pursued
// as leads, without giving a character knowledge of their evidence.
StoryPages bookPages(const Save *p);
StoryPages pendingStories(const Save *p);
StoryPages activeLeads(const Save *p);
bool hasLead(const Save *p, int id);
StoryPages availableLeads(const Save *p);
const char *leadText(int story);
const char *leadAction(const Save *p, int id);
int leadFirst(const Save *p, int story);
int copyLead(Game *g, int story);
void showLeads(Game *g);
void openContents(Game *g);
void browseContents(Game *g, Cmd c);
void contentsFilter(Game *g, int filter);
int questMetres(const Game *g, int id);
const char *mapGoal(const Game *g);
const char *mapAction(const Game *g);
// Borrow text only while painting this page. Read the live route anew after
// travel, a pin change, a schedule change or a reload. Nothing is serialized.
typedef struct {
    const char *source, *title, *step, *body;
    const char *began; // The signed note that started it, once the story has moved on
    char party[112], detail[240];
    bool free;
} TripNote;
void tripNote(const Game *g, bool clue, TripNote *note);
void nextFootstep(Game *g, TripNote *note);
bool guideRequestedStep(const Game *g);
void chooseDirections(Game *g, unsigned hit);
const char *guideName(int row);
void browseMarks(Game *g, Cmd c);
void growthFromXP(Game *g, int before);
float ground(float x, float z);
float surface(int area, float x, float z);
bool cameraBlocked(int area, float x, float z, float height);
#if defined(__APPLE__)
bool appleCameraNear(int area, float x, float z, float height, float margin);
#endif
enum { WASHING_LINES = 10 };
extern const float washingLines[WASHING_LINES][6];
bool lensPost(int area, float x, float z, float height);
bool visibleSite(const Game *g, float x, float z, int site);
float road(float z);
bool solid(int area, float x, float z, float r);
bool clear(int area, float x, float z, float u, float v);
bool sweptShot(int area,Point a,float y, Point b,float endY);
bool missileLine(int area, float x, float z, float u, float v);
void world(void);
void updateCamera(Game *g, bool snap);
bool occupied(const Game *g, int area, float x, float z, float radius);
void slide(int area, float *x, float *z, float dx, float dz, float radius);
#define GALLOP_SPEED 12.4f
static inline float stepRise(float meters) { return fmaxf(.294f,1.52f*meters); }
void moveTraveler(Game *g, float dx, float dz);
enum { EVADE_TICKS = 16 };
float evadeDistance(float age);
GroundStep soleStep(float clock, float pace, float effort, float dir, int sign);
void settleSteps(Game *g);
float strideDistance(float speed);
typedef struct {
    float distance, support;
} WalkCycle;
WalkCycle walkCycle(float speed, float effort, float side, float forward);
float strolling(float pace); // How far into a stride somebody is at this speed
float strollOn(float phase, float step, float pace); // Their legs, that much further along
void travel(Game *g, Cmd c);
void trailBlade(Game *g);
bool canDive(const Game *g);
bool atCrest(const Game *g);
void windLift(Game *g, Cmd c);
bool groundWing(Game *g, float x, float z);
bool flightClear(int area,float x,float z,float elevation);
Save safeProfile(const Game *g);
void refreshSlots(Game *g);
void init(Game *g);
void resume(Game *g, Save s);
bool onActionFloor(const Game *g);
void controllerAway(Game *g);
void step(Game *g, Cmd c);
int biteTime(int difficulty);
float hookWidth(int difficulty);
void cast(Game *g);
void castAt(Game *g, int water);
void angleLine(Game *g, Cmd c);
int inPantry(const Save *p, int id);
int transferStock(Save *p, int id, bool take, bool stack);
void openPantry(Game *g);
void pantryInput(Game *g, Cmd c);
Needlework decor(const Save *p);
void openLoom(Game *g);
void loomInput(Game *g, Cmd c);
void dress(Game *g, bool accept);
void restoreAppearance(Save *p, Appearance a);
enum {
    COAT_DYE,
    HAIR_STYLE,
    HAIR_DYE,
    SKIN_TONE,
    FACE_SHAPE,
    FRAME_CUT,
    TRIM_DYE,
    STREAK_DYE,
    CLOAK_SIGN,
    CHANGE_OUTFIT,
    LOOK_CHOICES
};
int lookRows(const Game *g);
int lookRow(const Game *g, int row);
void openCloset(Game *g);
void tailor(Game *g, int change);
bool knowsSign(const Save *p, int sign);
bool adopted(const Save *p, int kind);
bool following(const Save *p, int kind);
bool watchesTown(const Save *p);
int bond(const Save *p, int kind);
int petName(const Save *p, int kind);
void nameText(int name, char *buf);
void handleFriends(Game *g, Cmd c);
int petSite(int pet);
bool petFindable(const Save *p, int pet);
bool validFriendTrail(const Save *p);
int friendStory(int pet);
void follow(Game *g);
void populate(Game *g);
bool hostile(const Game *g, int n);
// Display only. A fading opponent can never be selected by aim or attacks.
int frameOpponent(const Game *g);
int whatNext(const Game *g, unsigned turn, Idea out[IDEAS_SHOWN]);
int errandSite(const Game *g, int k);
int ideaArea(const Game *g, Idea it);
const char *ideaTitle(const Game *g, Idea it);
const char *ideaWords(const Game *g, Idea it);
const char *ideaGoal(const Game *g, Idea it);
void openNext(Game *g);
void comeBack(Game *g);
void welcomeTick(Game *g, int page);
bool brandNew(const Save *p);
const char *welcomeWords(const Game *g);
void nextInput(Game *g, unsigned h);
void lightTheWay(Game *g);
int wayLights(const Game *g, Point *at, int most);
float litLength(const Game *g);
void easyHands(Game *g, Cmd *c);
void followSide(Game *g, int k, bool map);
bool drawing(const Game *g);
void lowerBow(Game *g);
float arrowReach(const Game *g);
int bowTarget(const Game *g);
bool drawBow(Game *g, Cmd c);
enum { SIGNAL_TARGET = -14, KINGFISHER = 7, SIGNALS = 3, REPLY_TICKS = 291 };
#define DISK_RADIUS 2.15f
#define VANE_RADIUS 1.14f
typedef struct {
    int area, bit;
    Point disk, vane;
    const char *reply;
} Signal;
extern const Signal signals[SIGNALS];
const Signal *signalAt(int area);
const Signal *onDisk(const Save *p);
const Signal *signalAim(const Game *g);
bool signalHit(Game *g, const Missile *b);
const Chapter *signalChapter(const Save *p);
const Task *signalTask(const Save *p);
bool validSignals(const Save *p);
const char *gearName(const Save *p, int weaponId);
int assistedTarget(const Game *g, int id);
float targetHeight(int kind);
void attackStep(Game *g, Cmd c);
void equipStep(Game *g, Cmd c);
void moveGuide(Game *g, Cmd c);
void weaveSpell(Game *g, int age);
int previewWeave(const Game *g, int targets[LINKS]);
bool bigFoe(int n); // One with a name and a second half
bool staggered(Game *g, int n, int ticks); // False when it keeps its feet
void strike(Game *g, int enemy, int id, int amount);
bool combat(Game *g, Cmd c);
const Chapter *watchChapter(const Save *p);
const Task *watchTask(const Game *g, int quest);
void visitWatch(Game *g, int site);
void resetCoach(Game *g);
void coaching(Game *g);
void playbill(Game *g);
void chooseAct(Game *g, Cmd cmd);
void paradeStep(Game *g);
void paradeEnemy(Game *g, int n);
void enemyStep(Game *g, int n, Point goal, float pace, float stop);
void onLesson(Game *g, int mark);
int nextExercise(const Game *g);
void advanceEnemy(Game *g, int n);
void hurt(Game *g, int n, bool pulse);
void fire(Game *g, int n, int weapon, float x, float z, float yaw, float reach, int power);
void impact(Game *g, float x, float z, float y, Color color, int strength);
void note(Game *g, const char *s);
void interact(Game *g, int i);
#if defined(__APPLE__)
// Darwin has no GNU --wrap. The host recorder registers its observer at startup.
extern void (*crownPicked)(Game *g, int site);
#endif
// The glass hoofprints, from the watchtower to the meadow where Rowan stopped
enum { STRIDES = 48 };
typedef struct {
    float x, z, face;
} Stride;
int wayHome(int area, Stride at[STRIDES]);
bool rowansChain(const Save *p);
const char *countHours(Game *g, int id);
void crossingStep(Game *g, Cmd c);
void startSkating(Game *g);
void iceStep(Game *g, Cmd c);
void skatePose(Game *preview);
void skatePoseAt(Game *preview, float tick);
const char *winterVisit(Game *g, int id);
void inviteRide(Game *g);
void skyMenu(Game *g, Cmd c);
void skyStep(Game *g, Cmd c);
void skyResume(Game *g);
void checkMail(Game *g, bool read);
void flyHome(Game *g);
void byTheLake(const Save *p, Point *target);
void aboard(Game *g);
void aboardAt(Game *preview, float tick);
const char *workMill(Game *g, int id);
void sluiceInput(Game *g, Cmd c);
void unveiling(Game *g, Cmd c);
void placeWildlife(Game *g);
void surveyDens(Game *g);
void studyWildlife(Game *g, Cmd c);
int fieldPin(const Game *g);
const Task *fieldVisit(const Game *g, int kind);
const Chapter *windowChapter(const Save *p);
void bindWindow(Game *g);
const char *lampStory(int kind);
int lampKind(const Save *p);
void guideInput(Game *g, Cmd c);
void fleetInput(Game *g, Cmd c);
const char *launchVisit(Game *g);
const char *familyStory(Game *g);
int unseenKind(const Save *p);
Point animalLead(const Game *g);
Point animalTrail(const Game *g, int target);
const Chapter *pages(const Save *p);
const Task *roadTo(int from, int to);
void rideInput(Game *g, Cmd *input);
void passGate(Game *g);
void dismount(Game *g);
const char *orchard(Game *g, int site);
int nextApple(const Save *p);
void enter(Game *g, int area, float x, float z);
int nearest(Game *g);
const Task *goal(const Game *g);
const char *questTitle(int i);
const char *questStory(const Game *g, int quest);
const char *hintFor(const Game *g, int quest);
const Task *questStep(const Game *g, int quest);
bool completed(const Save *p, int quest);
int nextQuest(const Save *p, int current);
StoryPages finishedStories(const Save *p);
const Chapter *chapter(const Save *p, int quest);
const Task *localTask(const Game *g, int quest);
const char *villageRequest(Game *g, int site);
void startRecital(Game *g);
void playChimes(Game *g, Cmd input);
int shellSongAge(const Game *g, int *key);
bool waypoint(const Game *g, Point *to);
bool destination(const Game *g, Point *to);
bool guideTurn(Game *g,Point *next,float *remaining);
void trackQuest(Game *g, int id);
void suggestQuest(Game *g, int id);
void leadQuest(Game *g, int id);
void wayInput(Game *g);
void lockInput(Game *g, Cmd c);
void roseInput(Game *g, Cmd c);
void enterClass(Game *g);
void rubKeel(Game *g);
const char *classVisit(Game *g, int site);
void channelInput(Game *g, Cmd c);
void downMill(Game *g);
const char *worksVisit(Game *g, int site);
void marketCart(Game *g);
void surveyInput(Game *g, Cmd c);
const char *lostRoadDialogue(Game *g, int site);
bool needsDawn(const Save *p);
int discovered(const Save *p);
int chartArea(const Save *p);
int chartSize(int area);
bool visibleMark(const Save *p, int id);
int mapLandmark(const Save *p, int row);
void liftMaul(Game *g, Cmd c);
void toll(Game *g, int age);
float tollRadius(int age, bool clearNote);
float swingAngle(float age);
float wheelSpin(float age);
bool clipSpark(const Game *g, float x, float z);
const Weapon *weapon(int id);
int weaponCount(const Save *p);
int damage(Game *g, int id);
int load(int slot, Save *p);
bool writeSave(int slot, const Save *p);
bool writeCopy(int slot, const Save *p); // Only for scribe.c, which has its own thread
void beforeStorage(void (*wait)(void));  // Called before anything else opens the folder
// Setting a traveler aside, and the three things that can happen next.
bool eraseSlot(int slot);
bool lostTraveler(int slot, Save *p);
bool restoreSlot(int slot);
bool forgetSlot(int slot);
void shelfInput(Game *g, Cmd c);
void leaveShelf(Game *g);
bool onCover(const Game *g);
bool underway(const Game *g);
void tally(Save *p, int line, int n);
void openLedger(Save *p, unsigned timesSaved);
bool ledgerGuessed(const Save *p);
void keepLedger(Game *g, const Moment *was);
void visitFrame(Game *g, double ms, bool ready);
void visitInput(Game *g, Cmd c);
bool validName(const Save *p);
void travelerName(const Save *p, char *text);
void packName(const char *text, int name[2]);
void openPen(Game *g);
void penInput(Game *g, unsigned h);
void travelsInput(Game *g, unsigned h);
unsigned timesSaved(int slot);
bool storage(const char *dir);
#if defined(__APPLE__)
void appleStorageClose(void);
#endif
bool options(Settings *s, bool put);
bool valid(const Save *p);
bool recoverPosition(Save *p);
enum { SLOT_PROTECTED = -1, SLOT_EMPTY = 0, SLOT_READY = 1, SLOT_RECOVERED = 2, SLOT_MOVED = 3 };
void finishSave(Game *g);
Save pageToSave(Game *g);
void saveWritten(Game *g, const Save *page, int mode, bool ok);
Point shapeStick(float x, float z, float dead);
int deadPercent(int index);
int ticks(double *acc, double dt);
#include "underhill.h"
