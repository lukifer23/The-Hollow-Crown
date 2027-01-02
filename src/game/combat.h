#pragma once
#include "rival.h"
// Stable encounter keys are independent of rendering slots. The first
// two legacy victories are kept in the original quest flags.
enum { HOUND, WARDEN, COBBLE, LANTERN_MOTH, BRASS_OWL, CROWN_ROOK, STAR_HERON, SENTINEL, WISP, DROWNED_CAPTAIN,
       HEDGEBACK, GLOAMCAP, STRAW, OLD_HEDGE, RATTLER, BIG_CAP, STILTS, BRIAR_KING, OLD_CORD,
       POTLING, SKILLET, BIG_COPPER, CLINKER, HUFFER, COLOSSUS, DIMLING, SNUFFER, BIG_DIM, BOTTLER, GLIMMER, LOOKING,
       TIN_GUARD, MOTHLIGHT, EMPTY_ARMOR, SNOWLING, FLURRY, BAD_WINTER_FOE,
       SNAFFLER, SLINGER, GRUMBLE, MA_SNAFFLE,
       HARROW, SPOUT, DRAUGHT, HARP, SPLOT, PLUG, PAPER_DART, HEADWIND, CANDLEWICK, CHANDELIER, DUST_FLUFF, DUST_BUNNY, PSST, SHUSH, WATTLE, SOWER, BILLHOOK, TOLL_RAM, TOLL_BELL, BRASS_HARE, SPECIES };
enum { PATROL, NOTICE, CHASE, WARNING, RECOVER, WITHDRAW };
enum {
    ROAD_HOUND,
    BRASS_KEEPER,
    CACHE_STONE,
    WOOD_MOTH,
    CAPTAIN,
    BOLT,
    PEAL,
    CHIME_KITE,
    ROOK,
    VESPER,
    ASH_WOLVES, // Six dens of two. They only come out for an accepted hunt.
    CRYPT_FOES = ASH_WOLVES + 12, // Three sentinels and three wisps, awake whenever
    UNDERTOW = CRYPT_FOES + 6,    // somebody comes down. Their captain only once.
    UNDERTOW_WISPS,               // Two more, when he rings for them
    CRYPT_END = UNDERTOW_WISPS + 2,
    BRIAR_FOES = CRYPT_END, // Two hedgebacks, three gloamcaps and four straw wardens
    OLD_HEDGE_FOE = BRIAR_FOES + 9,
    HEDGE_CAPS, // Two more that he shakes out
    BRIAR_END = HEDGE_CAPS + 2,
    WILD_FOES = BRIAR_END, // Two hedgebacks, a gloamcap and two straw wardens
    QUARRY_FOES = WILD_FOES + 5, // Asleep until their three signs have been read
    TOM_GANG = QUARRY_FOES + 3,
    WILD_END = TOM_GANG + 2,
    KING_FOE = WILD_END,
    CORD_FOES, // Three, and none of them can hit back
    COURT_GANG = CORD_FOES + 3,
    COURT_END = COURT_GANG + 2,
    CELLAR_FOES = COURT_END, // Two pots and two pans under the inn
    COPPER_FOE = CELLAR_FOES + 4,
    CELLAR_END,
    WORK_FOES = CELLAR_END, // Three clinkers and two huffers in the old workings
    COLOSSUS_FOE = WORK_FOES + 5,
    SPILLED_FOES, // Two more, out of its own firebox
    WORK_END = SPILLED_FOES + 2,
    DEEP_FOES = WORK_END, // Four dimlings and two snuffers in the unlit rooms
    BIG_DIM_FOE = DEEP_FOES + 6,
    SHADE_FOES,                    // Two that only look like it
    CURIOUS_FOES = SHADE_FOES + 2, // And two small ones, late in the evening
    DEEP_END = CURIOUS_FOES + 2,
    LOOK_FOES = DEEP_END, // Three bottlers and three glimmers in the looking rooms
    LOOKING_FOE = LOOK_FOES + 6,
    LOOK_END,
    ARMOR_FOES = LOOK_END, // Four tin guards and three mothlights in the armory
    EMPTY_FOE = ARMOR_FOES + 7,
    ARMOR_END,
    WINTER_FOES = ARMOR_END, // Four snowlings, three flurries and one very bad winter
    WINTER_FOE = WINTER_FOES + 7,
    WINTER_END,
    GULLY_FOES = WINTER_END, // Four snafflers, two slingers and three stones that got out of bed cross
    MA_FOE = GULLY_FOES + 9,
    MA_GANG, // The twins, when she shouts for them
    GULLY_END = MA_GANG + 2,
    HOLLOW_FOES = GULLY_END, // A plow, a pump, a draught and a harp. One each
    HOLLOW_END = HOLLOW_FOES + 4,
    SEA_FOES = HOLLOW_END, // Four puddles in a temper, and the Plug
    PLUG_FOE = SEA_FOES + 4,
    SEA_END,
    HALL_FOES = SEA_END, // Four spelling tests, and the Headwind
    HEADWIND_FOE = HALL_FOES + DARTS,
    HALL_END,
    BALL_FOES = HALL_END, // Four candles, and what they came off
    CHANDELIER_FOE = BALL_FOES + WICKS,
    BALL_END,
    DUST_FOES = BALL_END, // Three bits of fluff, and what they came off
    BUNNY_FOE = DUST_FOES + FLUFFS,
    DUST_END,
    HUSH_FOES = DUST_END, // Three whispers, and what they're whispering about
    SHUSH_FOE = HUSH_FOES + WHISPERS,
    SHUSH_END,
    WATTLE_FOE = SHUSH_END,
    SOWER_FOE,
    HOOK_FOE,
    WATCH_END,
    RAM_FOE = WATCH_END,
    BELL_FOE,
    SWIFT_FOE, SURE_FOE,
    ENCOUNTERS
};
static inline bool hareFoe(int n) {
    return n == SWIFT_FOE || n == SURE_FOE;
}
static inline bool slateFoe(int n) {
    return n == RAM_FOE || n == BELL_FOE;
}
static inline bool watchFoe(int n) {
    return n >= WATTLE_FOE && n < WATCH_END;
}
static inline bool ashWolf(int n) {
    return n >= ASH_WOLVES && n < CRYPT_FOES;
}
// One bit for each foe already touched by a swing or an arrow. Only foes in the
// same place can ever be touched together, so the bits are shared between places
// and a check keeps two neighbors from sharing one.
typedef unsigned long long Foes;
enum { FOE_BITS = 64 };
static inline Foes foe(int n) {
    return 1ull << (n & (FOE_BITS - 1));
}
enum { CUT_MARK = 1, GUARD_MARK = 2, AIM_MARK = 4, SPARK_MARK = 8, GRADUATED = 15 };
enum { BOLT_ACT, KITES_ACT, ROOK_ACT, ACTS };
enum { PARADE_BROWSE, PARADE_WON, PARADE_LOST, PARADE_RETIRED };
enum { CLOCK_RUSH = 1, CLOCK_VOLLEY, CLOCK_WAVE };
#define FAN_ANGLE .342f
#define RUSH_STEP .316f
enum { RUSH_LENGTH = 34, HOUND_LANDING = 14 };
typedef struct {
    int first, last, xp, coins;
    const char *title, *blurb, *advice;
} Act;
extern const Act acts[ACTS];
typedef struct {
    int act, result, ribbons, initial, ticks, coins;
    bool active, first, record, newShield;
} Parade;
int bestTime(const Save *p, int act);
static inline bool mirrorShield(const Save *p) {
    return p->boltTime && p->kiteTime && p->rookTime;
}
enum { COACH_TARGET = -13, BOW_RING = 5 };
enum { PROJECTILES = 16, IMPACTS = 12, STILL_TICKS = 48 };
typedef struct {
    const char *name;
    int kind, area;
    float x, z;
    int hp, xp, coins;
    int flag, bit;
} Encounter;
extern const Encounter encounters[ENCOUNTERS];
// What a kind is, in one place. A new creature says so here, once, and every
// rule that used to keep its own list asks the table.
enum {
    TALL = 1,     // An arrow at head height still finds it.
    ROOTED = 2,   // Too heavy to be jumped over or knocked about by a flourish
    LEADER = 4,   // Never waits for the others to have a turn
    CHARGER = 8,  // Every blow is a run
    RAMMER = 16,  // Only some of them are
    MASSIVE = TALL | ROOTED | LEADER
};
typedef struct {
    float speed, alert, leash, radius, reach;
    int windup, rest, damage;
    unsigned char traits;
} Species;
extern const Species species[SPECIES];
static inline bool is(int kind, int trait) {
    return species[kind].traits & trait;
}

typedef struct {
    float x, z;
    int hp, wind, wait, flash, pulse;
    float yaw, walk, speed, aim;
    int pounce; // A successful guard can stop recovery, never the landing.
    int state, memory, replan, stun, wave, hitWave, attacks;
    Point last, path, shove;
    int stagger;
    int toy, move, drive, windLength;
    // The victory and rewards are immediate. Only the image remains.
    int fading;
    int under; // Below the ground, where nothing can reach it.
    int chill; // Frost. Half speed until it wears off or something heavy lands.
    int steady; // A big foe that has just been staggered keeps its feet for a while.
    Point recoil;
} Enemy;
typedef struct {
    int ticks, marks;
    bool running, evaded;
    // The bout for old friends. See rival.c.
    bool remembers, rail, second, puffed;
    int feathers, breaths, watching, before, away, lull, flurry, perfect, hold, caught;
    int used[HABITS_KNOWN];
    int called, calledFor, guard;
    Enemy pupil;
} Bout;
typedef struct {
    int owner, weapon, damage;
    float x, z, dx, dz, left, launch, rise;
    bool outsideRing, amber, reflected;
    unsigned char eye; // Range earned at release. Swapping marks cannot change a flying arrow.
    Point origin;
    Foes passed;
    bool charged, pierce;
    bool freeFlight;
    float gradient;
    bool hopped, firefly;
    signed char hops, home; // Hopscotch has two left. Come-Back is on its way out (1), or home (2).
} Missile;

// Missile.rise is measured from this height above the surface.
#define MISSILE_HEIGHT 1.23f
typedef struct {
    int life, strength;
    float x, z, height;
    Color color;
} Impact;
enum { BRACE_TICKS = 5, CHAIN_TICKS = 25 };
enum {
    SWEEP_OUT,
    SWEEP_BACK,
    SUNFALL,
    RIPOSTE,
    DRAW_BOW,
    KINDLE,
    SLIPCUT,
    MEND,
    SWING_BELL,
    GREAT_TOLL,
    SUNSTRING,
    SUNWHEEL,
    STARWEAVE,
    KESTREL,
    FROST_FAN,
    GLOW_RING,
    LULL_SONG,
    FORMS
};
enum {
    LINKS = 3,
    LINK_BEATS = 7,
    WEAVE_CAST = 18,
    WEAVE_LAST = WEAVE_CAST + LINK_BEATS * (LINKS - 1),
    WEAVE_LAND = 41,
    WEAVE_EXTRA = 18
};
typedef struct {
    float x, y, z;
} RayEnd;
typedef struct {
    // Store each flash at its contact position, even after a knockout.
    RayEnd end[LINKS];
    int count, power;
} StarPath;
enum { DIVE_LAND = 16, DIVE_RECOVER = 26, DIVE_COST = 18, CREST_BONUS = 9 };
typedef struct {
    float start, lift;
    bool crest;
} Dive;
float diveHeight(Dive d, float tick);
float diveReach(float tick);
enum { WHEEL_COST = 32, WHEEL_LAND = 35 };
#define WHEEL_EDGE 1.02f
enum { NOCKED = 16, TAUT = 37, STRING_POWER = TAUT - NOCKED, STRING_EXTRA = 8 };
enum { RAISE_MAUL = 10, NOTE_OPEN = 18, NOTE_CLOSE = 28, TOLL_COST = 24, NOTE_BONUS = 14 };
typedef struct {
    const char *name;
    int duration, contact, through, bonus;
} Technique;
extern const Technique forms[FORMS];
int formWeapon(int form);
typedef struct {
    int form, next, window;
    // The previous follow-through survives into the next wind-up.
    int fromWindow, tension;
    bool poised, released, clearNote;
    unsigned char pullTicks; // Held time independent of the visible draw pose
    Point bell;
    StarPath stars;
    Dive dive;
    int queued, buffer, counter, slip;
    float rollPaid; // Cost after discounts, including a free Glasswalker roll.
    Foes struck;
} Sequence;
// A grip can fold into the traveler's bracer and open into another
// tool. This transient animation clock never delays a combat command.
enum { UNFOLDED = 12, FOLLOW_THROUGH = 7 };
typedef struct {
    int id, length;
    int recovery, form, age;
} Handling;
typedef struct {
    Sequence action;
    Handling hand;
    Missile shots[PROJECTILES];
    Impact sparks[IMPACTS];
    int spark, parry, focus, conflict, searches;
    int brace, healing, ring;
    unsigned char ward, wardStart; // Snapshot the length of the wave for its animation.
    bool lowerTrigger, newBow;
    bool farShot, reflected;
    Foes iceReady; // The latest Frost fan. One landing between all its targets.
    bool lampGuard, rootGuard; // One use per deliberate cast, never a cuff charge
    unsigned char glide; // First landing after rolling through a chilled foe
    unsigned char hitTicks; // How long the health bar remembers a real wound
    int impactTime, amount, lastTarget, lastForm, hurtTime;
    int chosen; // The foe picked with A, plus one. Zero follows the nearest.
    bool askFrost, askLull; // L1 and A, already checked against the lesson.
    bool askGlow;  // L1 and Y, the same.
    unsigned char beforeHit;
    int glow;      // Ticks of light left. It goes where you go.
    int lapse;  // Ticks before the shield can catch a blow again. It still blocks.
    int kept, keptFor; // Blows in Longwatch, and how long it holds on to them
    int broken; // Ticks until the shield arm recovers from a broken guard.
} Fight;
enum { STEADY = 240, LAPSE = 20 };
enum { HOP_REACH = 8 };
enum { FROST_COST = 14, FROST_CONTACT = 13, CHILL = 210, SHATTER = 60 };
#define FROST_REACH 8.5f
enum { GUARD_BROKEN = 42, SIGHT_FOE = 15, TURN_GAP = 16 };
bool walkableLine(int area, Point from, Point to, float radius);
bool throwsBlots(int kind);
bool nextStep(int area, Point from, Point to, float radius, Point *out);
