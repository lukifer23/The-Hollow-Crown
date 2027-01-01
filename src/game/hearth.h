#pragma once

// All coordinates are metres in FIELD. Signed cell (0,0) begins at (0,24).
enum {
    FIELD_CELL = 32,
    HEART_Z = 24,
    HEARTH_RADIUS = 252,
    COUNTRY_SIDE = (HEARTH_RADIUS + 4) / FIELD_CELL,
    SOUTH_SIDE = 8,
    SOUTH_BANDS = 2,
    PASS_SHEET = 1 + SOUTH_BANDS,
    PASS_ROW = -6,
    EAST_END = COUNTRY_SIDE + SOUTH_SIDE,
    SURVEY_COUNT = PASS_SHEET + 1,
    COUNTRY_ROWS = 2 * COUNTRY_SIDE + SOUTH_BANDS * SOUTH_SIDE,
    FIRST_ROW = -COUNTRY_SIDE - SOUTH_BANDS * SOUTH_SIDE,
    SOUTH_EDGE = HEART_Z - COUNTRY_SIDE * FIELD_CELL,
    REACH_EDGE = SOUTH_EDGE - SOUTH_SIDE * FIELD_CELL,
    SOUTH_ORIGIN = HEART_Z + FIRST_ROW * FIELD_CELL,
    NORTH_COUNT = 4 * COUNTRY_SIDE * COUNTRY_SIDE,
    SOUTH_COUNT = SOUTH_SIDE * SOUTH_SIDE,
    PAGE_COUNT = NORTH_COUNT + (SURVEY_COUNT - 1) * SOUTH_COUNT,
    PAPER_HEIGHT = COUNTRY_ROWS * 22
};
enum {
    FIRST_STONE = 0,
    GOLDEN_MILL = 1,
    OLD_SURVEY = 2,
    DRY_SPAN = 3,
    LINTEL = 4,
    SPLIT_MILL = 5,
    SUN_RING = 6,
    SHAREHOUSE = 7,
    FOUNTAIN_HEAD = 8,
    OSIER = 9,
    BLUE_CART = 10,
    RELAY = 11,
    WATCHERS = 12,
    LONELY_BEECH = 13,
    ASH_PIT = 14,
    GLASS_BALCONY = 15,
    LONG_POST = 16,
    SUN_REST = 17,
    WICK_TRACE = 18,
    BARGE = 19,
    BEELINE = 20,
    CHALK = 21,
    BARLEY = 22,
    GULL_POST = 23,
    BELL_CUT = 24,
    HIGH_WINCH = 25,
    LAMP_HOUSE = 26,
    BELL_RUNNER = 27,
    SALT_GATE = 28,
    HUSH_CAVE = 29,
    PASS_BOWL = 30,
    GULL_BACK = 31,
    HALF_HULL = 32,
    SALT_STITCH = 33,
    TIDE_COURT = 34,
    SUN_HOUSE = 35,
    LAMP_LOFT = 36,
    WIND_CUP = 37,
    DAYMARK = 38,
    SHELL_KILN = 39,
    LAUREL_POST = 40,
    FAR_LENS = 41,
    WATCH_SEAL = 42,
    HOUR_TABLE = 43,
    KINGSLIT = 44,
    OX_TOKEN = 45,
    FIRST_HIDE = 46,
    CROOK_REST = 47,
    NMARKS,
    // Inscriptions are kept in five banks, because they were found in that order.
    // Everything from the sixty-fifth on goes in the last one.
    FAR_MARKS = 64,
    MARK_WORDS = 4
};
enum {
    SITE_MARKER,
    SITE_WINDMILL,
    SITE_CAMP,
    SITE_DRYBRIDGE,
    SITE_CHECKPOINT,
    SITE_MILL,
    SITE_ORRERY,
    SITE_CABIN,
    SITE_FALLS,
    SITE_RUIN,
    SITE_WAGON,
    SITE_TOWER,
    SITE_STATUE,
    SITE_BEECH,
    SITE_KILN,
    SITE_ARCH,
    SITE_SHELTER,
    SITE_ROOT,
    SITE_SKIFF,
    SITE_BEES,
    SITE_BARN,
    SITE_CAPSTAN,
    SITE_WINCH,
    SITE_RUNNER,
    SITE_LOCK,
    SITE_PIPES,
    SITE_BOWL,
    SITE_AERIE,
    SITE_HULL,
    SITE_STITCH,
    SITE_COURT,
    SITE_PAN,
    SITE_LOFT,
    SITE_KITE,
    SITE_PRISM,
    SITE_CROWNSTONE,
    SITE_SUNFRAME,
    SITE_BENCH,
    SITE_VISOR,
    SITE_WHEEL,
    SITE_MOLT,
    SITE_SADDLE
};
enum {
    WARD_WALL,
    WARD_TURRET,
    WARD_BEACON,
    WARD_ARCH,
    WARD_SALLY,
    WARD_HALL,
    WARD_BELFRY,
    WARD_SCRIPTORIUM,
    WARD_MESS,
    WARD_FORGE,
    WARD_STORE
};
typedef struct {
    int kind;
    float x, z, w, d, h;
} WatchWork;
extern const WatchWork watchWorks[];
extern const int nWorks;
// The spring, rise and half width also drive the painted arch. The first
// course of each stone pier projects 34 cm into the opening.
enum { COURT_Y = 72 };
typedef struct {
    float half, spring, rise;
} WatchArch;
static inline WatchArch watchArch(bool mainGate) {
    return mainGate ? (WatchArch){4.2f, 6.67f, 2.28f} : (WatchArch){3, 3.83f, 1.39f};
}
typedef struct {
    int kind;
    float x, z, w, d;
    const char *name, *line;
} Waymark;
typedef struct {
    const char *name;
    float radius;
    int count;
    const Point *path;
} Track;
typedef struct {
    float x, z, w, d, h;
    int roof;
} TideHouse;
extern const TideHouse tideHouses[];
extern const int nTideHouses;
static inline int tideFront(const TideHouse *h) {
    return h->x > 57 ? -1 : 1;
}
extern const Track lanes[];
extern const int nlanes, nCrossings, nRiver;
extern const Waymark waymarks[NMARKS];

// Public signboards refer to actual roads and places. The bell is already
// addressable through the Waypoints menu. Keys survive reordering the signs.
enum { SIGN_BELL = -1, SIGN_ARMS = 3 };
typedef struct {
    int destination;
    Point axis;
    int count;
    const Point *path;
} Finger;
typedef struct {
    int key;
    float x, z;
    const char *name;
    int count;
    Finger hands[SIGN_ARMS];
} Sign;
typedef struct {
    const char *name, *carving, *clue;
} Destination;
extern const Sign signs[];
extern const int nsigns;
extern const Destination destinations[NMARKS + 1];
int closestSign(float x, float z, float radius);
extern const int crossings[];
extern const Point greywater[];

typedef struct {
    float x, z, dx, dz;
    int count;
} SplitRail;
extern const SplitRail rails[];
extern const uint16_t railRefs[];
extern const int nRails;
bool overRail(float x, float z, float radius, float high);
bool railBlocks(float x, float z, float radius, float aboveGround);

// Read-only pages belong to this build, never to a saved game. One sample
// halo includes both positive edges. A zero plant word denotes empty space.
typedef struct {
    int16_t level[17 * 17];
    uint16_t rails; // Offset to a zero-terminated list, including neighbouring runs.
    uint32_t plants[8 * 8];
    uint16_t verge[16];
} Relief;
const Relief *reliefAt(int i, int j);
float fieldSample(int x, int z);
float terrainVertex(float x, float z); // Uncached two-metre grid, including the valley
float greyZ(float x);
float greyDepth(float x, float z);
int bridgeNear(float x);
bool dryBridge(float x, float z, float radius);
float bridgeFloor(float x, float z);
bool countryObstruction(float x, float z, float r, float height, bool camera);
bool plantedTree(int i, int j, int slot, Tree *tree);
bool groveContact(float x, float z, float radius, float height, bool camera, Point *center);
bool onLane(float x, float z, float margin);
int districtAt(float x, float z);

// Field coordinates and their grid indices fit comfortably in int.
static inline int fieldFloor(float v) {
    int i = (int)v;
    return i - (v < i);
}

static inline int blockX(float x) {
    return fieldFloor(x / (float)FIELD_CELL);
}
static inline int blockZ(float z) {
    return fieldFloor((z - (float)HEART_Z) / (float)FIELD_CELL);
}
static inline bool villageBlock(int i, int j) {
    return i >= -2 && i < 2 && j >= -2 && j < 2;
}
// Pages are in sheet order (tools/bellcut.py). World coordinates survive
// eviction and save/load. The eastern spur shares rows with the valley.
// Omit every empty page in the south and either side of the spur.
static inline int surveyAt(int i, int j) {
    if (i >= COUNTRY_SIDE && j >= PASS_ROW && j < PASS_ROW + SOUTH_SIDE)
        return PASS_SHEET;
    return j >= -COUNTRY_SIDE ? 0 : 1 + (-COUNTRY_SIDE - 1 - j) / SOUTH_SIDE;
}
static inline int surveyStart(int band) {
    return band ? NORTH_COUNT + (band - 1) * SOUTH_COUNT : 0;
}
static inline int pageIndex(int i, int j) {
    if (i >= -COUNTRY_SIDE && i < COUNTRY_SIDE && j >= -COUNTRY_SIDE && j < COUNTRY_SIDE)
        return (j + COUNTRY_SIDE) * (2 * COUNTRY_SIDE) + i + COUNTRY_SIDE;
    if (i >= -SOUTH_SIDE / 2 && i < SOUTH_SIDE / 2 && j >= FIRST_ROW && j < -COUNTRY_SIDE) {
        int band = surveyAt(i, j);
        int row = j + COUNTRY_SIDE + band * SOUTH_SIDE;
        return surveyStart(band) + row * SOUTH_SIDE + i + SOUTH_SIDE / 2;
    }
    if (i >= COUNTRY_SIDE && i < EAST_END && j >= PASS_ROW && j < PASS_ROW + SOUTH_SIDE)
        return surveyStart(PASS_SHEET) + (j - PASS_ROW) * SOUTH_SIDE + i - COUNTRY_SIDE;
    return -1;
}
static inline bool beforeSaltwake(float x, float z, float margin) {
    if (!isfinite(x) || !isfinite(z))
        return false;
    if (dist(x, z - (float)HEART_Z) <= (float)HEARTH_RADIUS - margin)
        return true;
    return z < -106 && (dist(x, z - clamp(z, -335, -178)) <= 72 - margin ||
                        dist(x, (z + 352) * .944f) <= 118 - margin);
}

static inline bool beforePass(float x, float z, float margin) {
    return beforeSaltwake(x, z, margin) ||
           (z < -420 && (dist(x, z - clamp(z, -574, -462)) <= 41 - margin ||
                         dist(x, (z + 611) * .968f) <= 119 - margin));
}
static inline bool inCountry(float x, float z, float margin) {
    if (beforePass(x, z, margin))
        return true;
    if (!(x > 175 && x < EAST_END * FIELD_CELL && z > -161 && z < 68))
        return false;
    return dist(x - clamp(x, 207, 314), z - 27) <= 32 - margin ||
           dist(x - clamp(x, 209, 314), z + 55) <= 38 - margin ||
           dist(x - 380, (z + 45) * 1.15f) <= 125 - margin;
}
// Centre of the swinging bell. Its support is one metre north.
static inline void stitchBell(int side, float *x, float *z) {
    *x = side < 0 ? -28 : 26;
    *z = side < 0 ? -579 : -586;
}
#define BRINE_LEVEL 1.25f
static inline bool saltPool(float x, float z) {
    return z < -535 && z > -652 && fabsf(x) < 40;
}
