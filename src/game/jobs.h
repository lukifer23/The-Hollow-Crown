#pragma once
// Small paid work on the bell board. A job owns its client, target and
// progress. It never writes a quest, a lead, a conversation or evidence.
enum { GATHER, DELIVER, LOOKOUT, ESCORT, HUNT, JOB_SLOTS };
// Vegetables live in the wheelbarrow, not the pack, so they count from here.
enum { CROP_GOODS = 100 };
enum {
    JOB_TARGET = -26,
    WORK_PIN = -4096, // One needle for each slot, below the personal flags.
    JOB_POOL = 3,
    ROAD_POOL = 2,
    JOB_STOPS = 3,
    JOB_TURNS = 240, // Divisible by any pool size up to six.
    LANE_END = 1000,
    LOOK_TICKS = 75,
    WOLVES = 2
};
// IDs are permanent. Append new jobs, and never reuse a number.
enum {
    NO_JOB,
    COUGH_POT,
    SWEET_LOAF,
    WATCH_SUPPER,
    MILL_HINGES,
    LENT_BOOK,
    CAMP_FLEECE,
    QUIET_CORNERS,
    DRY_LANE,
    SAIL_COUNT,
    GOOSE_BISCUIT,
    GOOSE_PROFESSOR,
    GOOSE_PUDDLE,
    OAT_WOLVES,
    LANE_WOLVES,
    FOLD_WOLVES,
    // The wardens' board at Owlhold. Two of each kind, in the same order.
    LONG_NIGHT_TEA,
    SOUP_EELS,
    JOSS_SOCKS,
    HOT_SUPPER,
    COUNT_LAMPS,
    WATER_MARKS,
    KEVIN_HOME,
    BUTTON_HOME,
    PATH_WOLVES,
    FERN_WOLVES,
    // One more of each, once somebody has met the River Warden.
    SNAIL_SUPPER,
    LOST_CUP,
    GOOD_EVENINGS,
    SPOON_HOME,
    DOCK_WOLVES,
    // Three for the lamp post by the briars. None of them crosses the gold line.
    HEDGE_FLOWERS,
    LAMP_OIL,
    COUNT_HATS,
    // And three for the camp in the Thornwild, all behind the line.
    HICCUP_HONEY,
    CAMP_BLANKET,
    FAR_LIGHTS,
    // Back on the village board, once there are boots on the step of the inn.
    PIES_TONIGHT,
    FIDDLE_STRING,
    NAME_PLATE,
    // And from under the mountain, on the same board.
    TWO_LENSES,
    WARM_HINGE,
    COUNT_BREATHS,
    // And from further down, folded very small.
    SOFT_FEET,
    QUIET_PIE,
    THREE_NAPS,
    // And off the beach, with sand in the envelope.
    FLASK_SOUP,
    LOUD_LETTER,
    THREE_VIEWS,
    // And from under the lid, with an answer in it for once.
    CORNER_BUNS,
    THE_ANSWER,
    THREE_STRIPES,
    // And after that, from people who are only being nice.
    TABLE_FLOWERS,
    SPARE_JUMPER,
    COUNT_SWIFTS,
    // From the riverbank, where nobody's in a hurry.
    CAT_SUPPER,
    TUB_OF_WORMS,
    HOW_THE_WATER,
    // And from the Muddy Knees Club, with a thumbprint on each one.
    FUNNY_GOURDS,
    BIG_MARROW,
    WHO_ATE_IT,
    // The last slip can also ask for field work once you've learned it.
    SOFT_PRINTS,
    TWO_SOUNDS,
    ROOK_CALL,
    YARD_CALL,
    // Work that asks for something besides legs. The first five come from the
    // village once its bell rings, the rest from the wardens, by rank.
    RIGHT_BASKET,
    FULL_JUG,
    LOOSE_RAILS,
    WASHING_THIEF,
    BELL_LAMB,
    THIN_GLASS,
    NIGHT_BOX,
    LOOSE_LINES,
    WHO_WENT_BY,
    SMALL_WHISTLE,
    OLD_NET,
    CAPTAINS_ROUND,
    JOB_END
};
typedef struct {
    int kind, pay;
    const char *title, *client, *ask, *thanks;
    int item, count; // Goods, stops, or den.
    Point stop[JOB_STOPS];
    Task step[JOB_STOPS];
    const char *done[JOB_STOPS];
    int where[JOB_STOPS]; // Regions of the stops. Zero is Hearthvale.
} Job;
typedef struct {
    Point goose;
    float travel, yaw, phase, pace;
    int goosing; // Job that owns the transient position, 0 after a reload.
    int looking, checkpoint;
    bool pack;
    float spill;     // Careful loads. A hundred and it's on your boots.
    float lift;      // The rail in your hands, 0 on the ground and 1 too high
    int hoist, good; // Ticks held, and how many times it's gone in
    Point pal;       // Somebody found, walking behind you
    float palYaw, palPhase, palPace;
    int palArea;
} Labor;
// What a job asks of you, when it isn't only going there.
typedef enum {
    ERRAND,
    SORTING,   // Choose what to take before you set off
    CAREFUL,   // Don't run, jump or ride with it
    MENDING,   // Hold L1 and let go at the mark
    WITNESSING, // Three looks, then say who it was
    FINDING,   // No marker on the lost one. Listen
    TROUBLE    // Wolves first, then whoever they were after
} Method;
enum { VARIANTS = 3, REPLIES = 3 };
typedef struct {
    Method method;
    int rank;                 // A Nightwarden's rank, 0 for the village
    const char *ask[VARIANTS]; // Empty when it's always asked the same way
    const char *clue[VARIANTS][JOB_STOPS];
    const char *answer[REPLIES];
    int right[VARIANTS];
    const char *wrong; // The reply when it wasn't. Half pay.
    Point hide[VARIANTS];
} Commission;

const Job *jobAt(int id);
const Commission *commissionAt(int id); // NULL for the first sixty-four
Method jobMethod(int id);
int jobVariant(const Save *p, int slot);
const char *jobAsk(const Save *p, int slot, int id);
int jobStage(const Save *p, int slot);
int jobAnswer(const Save *p, int slot); // What was packed, 1 to 3
bool goodAnswer(const Save *p, int slot, int id, int answer);
int jobPay(const Save *p, int slot, int id, int answer);
bool mayChooseWork(const Save *p); // A Road Warden can ask for another slip
bool roadJob(int id);
bool innJob(int id);
bool emberJob(int id);
bool deepJob(int id);
bool coastJob(int id);
bool cityJob(int id);
bool tableJob(int id);
bool riverJob(int id);
bool clubJob(int id);
int jobGoods(const Save *p, int good);
bool giveGoods(Save *p, int good, int amount);
bool jobOpen(const Save *p, int id);
bool needsWeapon(int id);
bool wantsPortrait(const Save *p, int kind);
int offeredJob(const Save *p, int slot);
int heldJob(const Save *p, int slot);
int shownJob(const Save *p, int slot);
int jobProgress(const Save *p, int slot);
int jobGoal(int id);
bool jobReady(const Save *p, int slot);
bool validSlips(const Save *p);
bool validJobs(const Save *p);
int laneArea(int id);
Point lanePoint(int id, float at);
float laneLength(int id);
