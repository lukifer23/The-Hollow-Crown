#pragma once

// The two signatures belong to the road. Leave the sky unmarked
// until somebody has looked at it. Remember the side the traveler
// came in on so there is always one way out, even without a witness.
enum {
    TURN_HERE = 1, TURN_EAST = 2,
    WITH_OLWEN = 4, WITH_CORIN = 8, TURN_WITNESS = WITH_OLWEN | WITH_CORIN,
    SAW_GLASS = 16, SET_GLASS = 32, WOUND_HARES = 64, STOPPED_HARES = 128,
    GOOSE_PRINT = 256, POST_BELL_PRINT = 512, PAIR_PRINT = GOOSE_PRINT | POST_BELL_PRINT,
    TRIED_WEST = 1024, TRIED_EAST = 2048, READ_ENDS = TRIED_WEST | TRIED_EAST,
    MAIL_COACH = 4096, DRY_WALK = 8192, PUBLIC_WAY = MAIL_COACH | DRY_WALK,
    TURN_BITS = 16383
};
static inline int turnSigned(unsigned k) {
    return (k & PAIR_PRINT) == PAIR_PRINT;
}
static inline int turnSurveyed(unsigned k) {
    return k & (SET_GLASS | STOPPED_HARES);
}
#define WAYSIDE_X 14.3f
#define WAYSIDE_Z (-27.9f)
#define RIVERSIDE_X (-10.4f)
#define RIVERSIDE_Z 15.4f
#define HARE_LINE .5f
#define HARE_HOME (-8.1f)
#define HARE_TABLE_Z (-11.6f)
#define TURN_FOOT_X 11.4f
#define TURN_GATE_X 16.6f
#define TURN_ROAD_Z (-6.15f)
#define LANTERN_X 4.9f
#define LANTERN_Z 6.7f
enum { CARRIAGE_MINS = 5, TURN_GLASS_COST = 8, TURN_TROUT_COST = 4 };
enum { GLASSES = 3, TURN_STEPS = 3 };

// The runners change lanes on each crossing, and change the lead.
// No part of a live fight belongs to the survey record.
enum { HARE_WAIT, HARE_AIM, HARE_DASH, HARE_PAUSE, HARE_CROSS };
enum { HARE_HOLD = 12, HARE_FIRST = 245, HARE_BREATH = 104, HARE_SWAP = 116 };
#define LANTERN_R 1.77f
#define POST_HILL 10.35f
typedef struct {
    int phase, left, runner, anchor, hold;
    bool reversed, engaged;
} HareWatch;
typedef struct {
    float x, z, yaw, distance, pace;
} MapWalker;

enum { MAIL_CYCLE = 1080, MAIL_PASS = 655, WALK_PASS = 977 };
typedef struct {
    int tick;
    float x, z;
    bool here;
} StreetTraffic;
