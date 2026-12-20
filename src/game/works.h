#pragma once

// World flags, independent of the lamp survey and the Blackroot story.
// Both routes into the waterworks require reading a surface inscription.
enum {
    UNDER_MILL = 1,
    DRIFT_LIFTED = 2,
    RAIN_RUNNING = 4,
    POST_DELIVERED = 8,
    PURL_FREE = 16,
    ROLL_READ = 32,
    BRIDGE_STEPS = 64,
    GANNET_FLOW = 128,
    OSIER_FLOW = 256,
    BED_PICKED = 512,
    MILL_FLOW = GANNET_FLOW | OSIER_FLOW,
    BOTH_SEALS = RAIN_RUNNING | POST_DELIVERED,
    WORKS_TARGET = -17,
    POOLS = 12,
    DEN_POOL = 8,
    POST_POOL = 11,
    PILOT_STATES = POOLS * 81
};

static inline bool inWorks(int area) {
    return area >= PUMP_HALL && area <= FLOODGATE;
}
static inline bool floodUnlocked(const Save *p) {
    return (p->works & BOTH_SEALS) == BOTH_SEALS;
}

typedef struct {
    const char *name;
    int depth, lift, gates;
} Basin;
extern const Basin basins[POOLS];

enum { BOAT_REST, BOAT_MOVE, BOAT_LIFT, NO_LIFT, UNEVEN, NO_GATE, PURL_SAVED, POST_ARRIVES };
typedef struct {
    int from, motion, age;
    bool help, confirm;
} Helmsman;
int lockLevel(int state, int basin);
int lockHint(int state);
bool legalLock(int state);
int tryLock(int state, unsigned button, int *motion);
Point basinCenter(int basin);
bool worksValid(const Save *p);
const Chapter *worksChapter(const Save *p);
const Task *worksTask(const Save *p, int quest);
const char *worksHint(const Save *p, int quest);
const char *millEntrance(const Save *p, int mark);
