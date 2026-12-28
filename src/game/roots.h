#pragma once

enum { LOFT, CARVING, FOLDED, LANDED_LEAF, MAP_OF_MARCH };
enum { ROOT_HOUSES = 4, EVERY_DOOR = 15, ROOT_LIGHTS = 5, HIGH_LIGHT = 3 };
typedef struct {
    int state, door, tick, points, caught, flash, landing;
    bool lit, newLight, newStar;
    unsigned char coins;
    float lane, speed, lift, vertical, lean, turn;
} LeafRun;
typedef struct {
    float x, y, z, yaw, slope;
} Branch;
typedef struct {
    Point at;
    float radius;
    int door;
} GreatTree;
extern const GreatTree elders[];
extern const int nelders;
extern const GreatTree redwoods[];
extern const int nredwoods;
enum { TREE_COURT_Z = 16, CUT_SOUTH = 36, CUT_NORTH = 56, BOUGH_SIGHTS = 2047 };
float ropeFloor(float z);
const Chapter *forestChapter(const Save *p);
int lightsNeeded(int mode);
int rideLength(int mode);
float pipLane(int door, int i);
float pipT(int i);
Branch branchAt(int door, float t);
int nextDoor(const Save *p);
enum { PETAL_TARGET = -15, PETALS = 3, SUN_FLOWER = 7 };
typedef struct {
    int bit;
    Point bud, petal;
    const char *name;
    Color ink;
} WindFlower;
extern const WindFlower windFlowers[PETALS];
const Chapter *petalChapter(const Save *p);
const WindFlower *onLily(const Save *p);
const WindFlower *nextLily(const Save *p);
float petalHeight(const WindFlower *f);
bool streetLit(const Save *p, Point a, Point b);
