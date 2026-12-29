#pragma once

// One delivery. The upper twelve bits count travel ticks, even across
// midnight. No cart pose, weather, puzzle cursor or enemy belongs in a save.
enum {
    MET_JEMIMA = 1, BENT_RUSH = 2, HEARD_SPIN = 4,
    RIM_UNIT = 8, RIM_KIND = 15 * RIM_UNIT,
    ON_AXLE = 128, GOODS_IN = 256, VICO_RECEIPT = 512, TALLA_ORDER = 1024,
    WATER_MUSIC = 2048, RAIN_EAR = 4096, HOOP_QUIET = 8192,
    CART_UNIT = 65536, CART_TICKS = 2400, CART_PARKED = CART_TICKS - 54,
    HAUL_RECORD = 4095 * CART_UNIT + 16383,
    RIM_PRICE = 12
};
enum {
    NO_RIM, LIFT_RIM, DOG_RIM, APPLE_RIM, COOL_RIM, SHINE_RIM, ROOT_RIM,
    CRATE_RIM, SPARE_RIM, YARD_RIM, RIMS
};
enum {
    RING_PLACE, RING_KEY, RING_CAUGHT, RING_BLOCK, RING_BOOM, RING_OVER, RING_SLIP,
    RING_EARLY, RING_REACH, RING_EMPTY, RING_OPEN, RING_BRACE
};
static inline int rimFrom(unsigned k) { return (int)((k & RIM_KIND) / RIM_UNIT); }
static inline int cartAge(unsigned k) { return (int)(k / CART_UNIT); }

enum {
    CART_STOP, TRACK_STOP, MILL_STOP, BUY_RIM, SAW_RIM, DOG_STOP, FOUND_RIM,
    YARD_STOP, HURTLING, YARD_REST, HOOP_RESULT, SEND_CART, ON_WAY, CART_PAY, AFTER_HAUL, DRAW_ORDER, RING_PAILS,
    THREE_CUPS, RACK_OFFER, RACK_BRACE, RACK_TRADE, RACK_RECEIPT,
    TAKE_COVER, TRY_HANDLE, LEVEL_DUCK, SET_PLACES, KNOCK_FOR_MARN, HOT_TOGETHER, MORE_SOUP,
    BEND_PIPE, TAKE_FLOCK, CHECK_FLOCK,
    CHOOSE_SLATE, SHELTER_PINS,
    LIGHT_OFFER, LIGHT_CUT, LIGHT_BENCH, LIGHT_CALL, LIGHT_CART, LIGHT_WELCOME,
    TURN_ENTRY, TURN_HELP, TURN_DISKS, TURN_FIGHT, TURN_OFFER, TURN_SEAL, TURN_OPEN, TURN_FOOD,
    GOOSE_PICKUP, GOOSE_SORT, GOOSE_REPLY, GOOSE_MEET, GOOSE_GUESTS, GOOSE_KITCHEN
};
// The same cart page hosts the little press and the evening meal.
// No saved cursor, schedule, puzzle scratch work or actor coordinates.
enum {
    PIP_DESIGN = 1, EXTRA_LID = 2, IVI_FELT = 4, LID_LEVEL = 8,
    BILL_EAST = 16, MARN_FED = 32, TAP_TWICE = 64, LID_RECORD = 127
};
enum { IRON_GATHER, IRON_AIM, IRON_RUN, IRON_RETURN, IRON_OPEN, IRON_SHORT };
typedef struct {
    // The hoop aims down one of three lanes. The lit post stops its run.
    int phase, tick, span, post, lane, aimed, command, cooldown, guard, swing;
    int step, from, hearts, pins, hurt, message, show, round;
    bool braced, rack;
    float z;
} IronHoop;
// From the lowest shelf, leave a clear path for the axle.
static inline int rackGap(int shelf) {
    static const int gap[] = {2, 0, 1};
    return gap[shelf];
}
// The middle rack tips in alternate directions. Both the preview
// and the actual path use this lane from the start of the round.
static inline int rackLane(const IronHoop *r) {
    return r->post == 1 ? (r->round == 1 ? 2 : 0) : 1;
}
typedef struct {
    int mode, row, age, score, turn[4], xp;
    IronHoop iron;
} Haul;
typedef struct {
    int area;
    float x, z, yaw;
} CartPose;
