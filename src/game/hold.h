#pragma once

// Stable facts at Owlhold, the road fort east of Bellbough.
// The first lit road must come before the second, and the great lamp needs both
// the whole road and the handle that was tied to the old log.
enum {
    ENTERED_HOLD = 1,
    MET_BROCK = 2,
    MET_DOT = 4,
    NEAR_LIT = 8,
    FORD_LIT = 16,
    LONG_LIT = 32,
    READ_LOG = 64,
    TURNED_PAGE = 128,
    SEEN_GROOVE = 256,
    COUNTED_PEGS = 512,
    ROAD_OPEN = 1024,
    SENT_GOODNIGHT = 2048,
    OWL_BADGE = 4096,
    HOLD_BITS = (1 << 13) - 1,
    ROAD_LAMPS = NEAR_LIT | FORD_LIT | LONG_LIT
};
enum { ROADS = 3, POSTS = 12 };
typedef struct {
    const char *name;
    int posts, lamps, dens; // Dens are a mask of posts.
    int8_t at[POSTS][2];    // Column and row on the wardens' paper.
    int8_t path[POSTS + 1][2];
    int paths;
} NightRoad;
extern const NightRoad nightRoads[ROADS];
enum { HANG_LAMPS, CHOOSE_BLINK };
enum { OUT_OF_LAMPS = 1, LIGHT_IN_DEN, DARK_POST };
typedef struct {
    int road, post, lamps, mode, errors, wait, issue;
    bool help, goodnight;
} RoadTable;
bool validHold(const Save *p);
// Every post that a set of lamps reaches, and the one arrangement that leaves
// people with light and wolves without it.
int litPosts(const NightRoad *r, int lamps);
int roadAnswer(const NightRoad *r);
// The next lamp to hang, or one to take back when none are left.
int roadTip(const NightRoad *r, int lamps, bool *lift);
bool roadReady(const NightRoad *r, int lamps);
// Until the near road is lit a wolf sleeps against the edge of the path.
extern const Point dumplingBed, dumplingDen, roadPosts[ROADS];
enum { ON_THE_PATH, AT_HOME, TROTTING, BY_LAMP, HELD_UP };
typedef struct {
    Point at;
    float yaw, speed, stride;
    float lie, sit, look, awake; // Eased poses, 0 to 1, and a turn of the head.
    int mode, wait, joy, spot, leg;
    bool homeward, here;
} Dumpling;
int roadsLit(const Save *p);
bool wardenNight(const Save *p);
