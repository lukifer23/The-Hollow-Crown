#pragma once

// The Midwinter Fair, up the lane from the back yard, and the shed where things
// are made by hand. Nothing here can be lost, and every game's free.
enum { BERRY_SET, BEE_SET, MOTH_SET, HAND_SETS };
enum { MADE_COAT, MADE_HAT, MADE_GRIPS, MADE_PIECE, SET_PARTS };
enum { STAR_LANTERN, MOON_LANTERN, SNOW_LANTERN, FISH_LANTERN, OWL_LANTERN, DRAGON_LANTERN, TREE_LANTERNS }; // Three are won, and three are made
enum { HAND_MADE = HAND_SETS * SET_PARTS, BENCH_ROWS = 4, BENCH_COLUMNS = HAND_SETS + 1, BENCH_JOBS = HAND_MADE + 3, FEAST_DISHES = 5, FEAST_PAGES = 6, STROKES = 4 };
enum {
    MADE_IT = 1,              // One bit each, a set at a time
    GRIPS_ON = 1 << 12,       // Two bits. Nought is the way they came
    HAS_LANTERN = 1 << 14,        // One each
    LANTERN_UP = 1 << 20,     // And on the tree
    DISHES_OUT = 1 << 26,     // Three bits
    SAW_SNOWFAIR = 1 << 29,
    FEASTED = 1 << 30
};
enum { HOOP_GAME, BELL_GAME, BALL_GAME, FAIR_GAMES };
enum { HOOPS = 5, HOOP_PEGS = 5, HOOPS_TO_WIN = 3, SWINGS = 3, SNOWBALLS = 8, TIN_MEN = 5, TIN_TO_WIN = 4 };
enum { HOOP_FLIES = 34, PUCK_FLIES = 80, BALL_FLIES = 16, GAME_ENDS = 70, STROKE_RESTS = 22 };
typedef struct {
    int col, row, stroke, rest, neat, last; // At the bench. The stroke counts from one while there's something being made
    float needle;
    int game, shots, score, flying, over; // At a stall. The game counts from one
    float aim, power, from, best;
    unsigned hit;
    int landed; // The peg that the last hoop went on, or -1
    float hoops[HOOPS][2];
    int page, turning; // The feast
    int warm, bite;
    struct {
        unsigned char tree, nutmeg, supper, bobbin, finished, quoits, bodge, parsnip, fire, castle, sledges;
        unsigned char booth[FAIR_GAMES];
    } line;
} Snowfair;
typedef struct {
    float x, z;
} FairPoint;
extern const FairPoint hoopPegs[HOOP_PEGS];
