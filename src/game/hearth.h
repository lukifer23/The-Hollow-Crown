#pragma once

// All coordinates are metres in FIELD. Signed cell (0,0) begins at (0,24).
enum {
    FIELD_CELL = 32,
    HEART_Z = 24,
    HEARTH_RADIUS = 252,
    COUNTRY_SIDE = (HEARTH_RADIUS + 4) / FIELD_CELL,
    SOUTH_SIDE = 8,
    SOUTH_EDGE = HEART_Z - COUNTRY_SIDE * FIELD_CELL,
    SOUTH_ORIGIN = SOUTH_EDGE - SOUTH_SIDE * FIELD_CELL,
    NORTH_COUNT = 4 * COUNTRY_SIDE * COUNTRY_SIDE,
    PAGE_COUNT = NORTH_COUNT + SOUTH_SIDE * SOUTH_SIDE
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
    NMARKS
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
    SITE_PIPES
};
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
extern const Track lanes[];
extern const int nlanes, nCrossings, nRiver;
extern const Waymark waymarks[NMARKS];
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
float greyZ(float x);
float greyDepth(float x, float z);
int bridgeNear(float x);
bool dryBridge(float x, float z, float radius);
float bridgeFloor(float x, float z);
bool countryObstruction(float x, float z, float r, float height, bool camera);
bool plantedTree(int i, int j, int slot, Tree *tree);
bool onLane(float x, float z, float margin);
int districtAt(float x, float z);

static inline int blockX(float x) {
    return (int)floorf(x / FIELD_CELL);
}
static inline int blockZ(float z) {
    return (int)floorf((z - HEART_Z) / FIELD_CELL);
}
static inline bool villageBlock(int i, int j) {
    return i >= -2 && i < 2 && j >= -2 && j < 2;
}
// Pages are in sheet order (tools/bellcut.py). World coordinates survive
// eviction and save/load. No padding pages beside the narrower sheet.
static inline int pageIndex(int i, int j) {
    if (i >= -COUNTRY_SIDE && i < COUNTRY_SIDE && j >= -COUNTRY_SIDE && j < COUNTRY_SIDE)
        return (j + COUNTRY_SIDE) * (2 * COUNTRY_SIDE) + i + COUNTRY_SIDE;
    if (i >= -SOUTH_SIDE / 2 && i < SOUTH_SIDE / 2 && j >= -COUNTRY_SIDE - SOUTH_SIDE &&
        j < -COUNTRY_SIDE)
        return NORTH_COUNT + (j + COUNTRY_SIDE + SOUTH_SIDE) * SOUTH_SIDE + i + SOUTH_SIDE / 2;
    return -1;
}
static inline bool inCountry(float x, float z, float margin) {
    if (!isfinite(x) || !isfinite(z))
        return false;
    if (dist(x, z - HEART_Z) <= HEARTH_RADIUS - margin)
        return true;
    return z < -106 && (dist(x, z - clamp(z, -335, -178)) <= 72 - margin ||
                        dist(x, (z + 352) * .944f) <= 118 - margin);
}
