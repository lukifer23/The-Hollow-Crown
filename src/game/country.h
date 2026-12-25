#pragma once
enum { BUCKETS = 32, CANOPY = 500, EDGE = 65 };
enum {
    TREE_PINE,
    TREE_FIR,
    TREE_AMBER_TREE,
    TREE_ASH,
    TREE_BOULDER,
    TREE_APPLE_TREE,
    TREE_BIRCH,
    TREE_CEDAR,
    TREE_PLUM,
    TREE_SNOW,
    TREE_CRYSTAL,
    TREE_FERN,
    TREE_FAN
};
typedef struct {
    int count;
    Tree trees[CANOPY];
    int16_t height[EDGE][EDGE];
    int16_t bins[BUCKETS][BUCKETS], next[CANOPY];
} Grove;
typedef struct {
    int area;
    float radius;
    int n;
    Point points[10];
} Trail;
extern const Trail trails[];
extern const int ntrails, copperSpur;
// Area IDs stay permanent in journals. The compact survey slots can be reordered.
// clang-format off
#define LANDSCAPES(F) \
    F(FIELD, valley, 1024, discoveries) \
    F(WINDMERE, windmere, 512, windSites) \
    F(BELLWATER, falls, 512, fallsSites) \
    F(SPINE, winter, 512, snowSites) \
    F(BLACKROOT, blackroot, 512, rootSites) \
    F(BELLBOUGH, bellbough, 512, boughSites) \
    F(MARCH, march, 512, marchSites)
#define LAND_INDEX(area, image, size, flags) INDEX_##area,
enum { LANDSCAPES(LAND_INDEX) OUTDOORS };
#undef LAND_INDEX
static inline int surveyIndex(int a) {
    switch(a) {
#define LAND_NUMBER(area, image, size, flags) case area: return INDEX_##area;
    LANDSCAPES(LAND_NUMBER)
#undef LAND_NUMBER
    default: return -1;
    }
}
// clang-format on
static inline bool outside(int a) {
    return surveyIndex(a) >= 0;
}
// Everywhere else has a page of its own. If you add a place, it gets one without being asked.
// The cottage and the inn show the village, because that's what's outside the door.
static inline bool ownMap(int a) {
    return !outside(a) && a != KITE_SEA && a != TRAINING && a != HOME && a != INN;
}
// No survey of its own, but there's a sky over it.
bool openAir(int area);
Grove *grove(int area);
float countryGround(int area, float x, float z);
bool landscapeBlocks(int area, float x, float z, float r, float height);
float marchFloor(float x, float z);
float marchStreet(float x, float z);
bool onTrail(int area, float x, float z, float margin);
void seedUplands(int area);
