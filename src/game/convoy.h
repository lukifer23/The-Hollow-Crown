#pragma once

// Three stretches of the same road. Either way earns the next stop.
// A smooth run is a refinement of a crossing, never a second receipt.
enum {
    DRIVER_NOTE = 1u, DRIVER_CUP = 2u, FINISHED_ON_GUARD = 4u,
    BLUE_ROAD = 1u << 3, RED_ROAD = 1u << 6,
    BLUE_SMOOTH = 1u << 9, RED_SMOOTH = 1u << 12,
    PAPER_TRY = 1u << 15, CART_SKILL = 1u << 21, WORN_TITLE = 1u << 27,
    DRIVER_MASK = (1u << 30) - 1, WATCH_LEGS = 3, WATCH_TURNS = 5,
    DRIVER_TITLE = 7
};

enum {
    CART_WELCOME, CART_BOARD, CART_RULES, CART_WALK, CART_REST, CART_RESULT,
    CART_LEAVES, CART_LESSON, CART_LEARNED, CART_NAMES
};
enum { APPROACH_CART, LOWER_OAR, FALSE_STEP, SWEEP_STEP, REPLY_STEP, SALUTE_STEP };
enum {
    CART_OK, CART_TOO_FAR, CART_ROUGH, CART_BLOCKED, CART_FULL, CART_FIRST_TRY,
    CART_RETRY, CART_SET, CART_UNSET, CART_NO_MATCH, CART_USED, CART_WORKED,
    CART_EARLY, CART_LATE, CART_WRONG, CART_SLIP, CART_GUARD, CART_OUT,
    CART_COUNTER, CART_NAME, CART_ROOT, CART_RELEASE, CART_NEEDED
};

enum CartGround {
    EASY_TRACK, LOW_ROOF, BRIAR_TRACK, ROOF_GAP, COLD_FORD, LOOSE_GATE, SPLIT_BOARD
};
typedef struct {
    int lane, hurts;
    unsigned spent;
} Footprint;
enum { RELIEF_TICKS = 45, HANDLE_REACH = 12 };
// Optional change of watch on a return trip. No new stamps or
// persistent fields. A refill can save a run but never earns a star.
typedef struct {
    int time, reach, side;
    bool together, refilled, slipped;
    signed char step;
} CartRelief;

// Only the stamps above survive a return to title. The final bend
// cannot pay out until the cart is actually under cover.
typedef struct {
    int mode, leg, choice, skill, title, exercise, message, blink;
    int turn, phase, age, length, lane, from, side, moving;
    int sting, frosted;
    int award, hurts, connects, strike, guard, swing, press, trick;
    unsigned spent;
    int active;
    Footprint back[WATCH_TURNS];
    CartRelief relief;
    bool portrait, armed, won, first, clean, claimed, caught, propped, rooted;
} Escort;

typedef struct {
    const char *name, *teacher, *title;
    const char *shelter, *guard;
} CartLesson;
typedef struct {
    const char *scene, *action[3], *hint;
    int answer;
} CartExample;

extern const CartLesson cartLessons[];
const CartExample *cartExample(int skill, int step);
// Also used by the map compiler, which has no dialogue or simulation.
static inline int crossingMarks(unsigned k) {
    return ((k / BLUE_ROAD) | (k / RED_ROAD)) & 7;
}
static inline int watchStop(unsigned k) {
    int marks = crossingMarks(k);
    for (int i = 0; i < WATCH_LEGS; ++i)
        if (!(marks & (1 << i)))
            return i;
    return WATCH_LEGS;
}
static inline int nextBowl(unsigned k) {
    return !(k & DRIVER_CUP) && crossingMarks(k) == (1 << WATCH_LEGS) - 1;
}
const char *stopName(int leg);
const char *cartGround(int kind);
enum CartGround shelterLane(int leg, int row, int lane);
int groundSkill(enum CartGround ground);
int deckWidth(const Escort *e);
int watchLimit(int leg);
int watchTurns(int leg);
int heavySide(int leg, int turn);
int sweepSide(int leg, int turn);
