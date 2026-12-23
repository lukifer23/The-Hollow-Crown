#pragma once
// Stable encounter keys are independent of rendering slots. The first
// two legacy victories are kept in the original quest flags.
enum { HOUND, WARDEN, COBBLE, LANTERN_MOTH, BRASS_OWL, CROWN_ROOK, STAR_HERON, SENTINEL, WISP, DROWNED_CAPTAIN, SPECIES };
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
    ENCOUNTERS = UNDERTOW_WISPS + 2
};
static inline bool ashWolf(int n) {
    return n >= ASH_WOLVES && n < CRYPT_FOES;
}
enum { CUT_MARK = 1, GUARD_MARK = 2, AIM_MARK = 4, SPARK_MARK = 8, GRADUATED = 15 };
typedef struct {
    int ticks, marks;
    bool running, evaded;
} Bout;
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
typedef struct {
    float speed, alert, leash, radius, reach;
    int windup, rest, damage;
} Species;
extern const Species species[SPECIES];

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
    Point recoil;
} Enemy;
typedef struct {
    int owner, weapon, damage;
    float x, z, dx, dz, left, launch, rise;
    bool outsideRing, amber, reflected;
    Point origin;
    unsigned passed;
    bool charged, pierce;
    bool freeFlight;
    float gradient;
} Missile;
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
    Point bell;
    StarPath stars;
    Dive dive;
    int queued, buffer, counter, slip;
    unsigned struck;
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
    int brace, ward, healing, ring;
    bool lowerTrigger, newBow;
    bool farShot, reflected;
    int impactTime, amount, lastTarget, lastForm, hurtTime;
} Fight;
bool walkableLine(int area, Point from, Point to, float radius);
bool nextStep(int area, Point from, Point to, float radius, Point *out);
