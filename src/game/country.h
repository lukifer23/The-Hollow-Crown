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
    TREE_PLUM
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
extern const int ntrails;
static inline bool outside(int a) {
    return a == FIELD || a == WINDMERE || a == BELLWATER;
}
Grove *grove(int area);
float countryGround(int area, float x, float z);
bool landscapeBlocks(int area, float x, float z, float r, float height);
bool onTrail(int area, float x, float z, float margin);
void seedUplands(int area);
