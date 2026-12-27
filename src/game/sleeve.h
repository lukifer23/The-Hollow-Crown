#pragma once
#include <stdbool.h>

// Threads Together. The rings on a sleeve are destinations. The four
// flags below them remember conversations, not repeat fares.
enum {
    HELD_THE_END = 1,
    HOME_SLEEVE = 2,
    TIDE_SLEEVE = 4,
    SHIP_SLEEVE = 8,
    FIRST_BUTTON = 16, // two bits, valid after NETTLE_SAILED
    NETTLE_SAILED = 64,
    PINDA_BUTTON = 128,
    TAVI_BUTTON = 256,
    NETTY_BUTTON = 512,
    HESTER_BUTTON = 1024,
    FOUR_BUTTONS = PINDA_BUTTON | TAVI_BUTTON | NETTY_BUTTON | HESTER_BUTTON,
    NEAT_HEM = 2048, // one per frame
    MATCHED_HEMS = 7 * NEAT_HEM,
    NETTLE_TOLD = 16384,
    BRIM_TOLD = 32768,
    FOUR_LETTERS = 65536,
    LOFT_LESSON = 131072,
    TIN_HELP = 262144,
    SAILED_TOGETHER = 1 << 19, // four landings
    SLEEVE_BITS = (SAILED_TOGETHER << 4) - 1
};
enum { HOME_FRAME, TIDE_FRAME, SHIP_FRAME, FRAMES_TO_SEW, PILOT_ENDS = 4, PILOT_EYES = 6 };
enum SleevePage {
    HEM_OFFER,
    HEM_LETTER,
    HEM_RULE,
    HEM_TURN,
    HEM_SET,
    HEM_SAIL,
    HEM_CHOOSE,
    HEM_LAND,
    HEM_LOG,
    HEM_KNOT
};
typedef struct {
    int frame, count, eye[PILOT_EYES], goal[PILOT_ENDS], cursor, turns, best, hint, miss;
    bool helped, glow;
} Sleeve;
typedef struct {
    Sleeve frame;
    int mode, age, row, origin, letter, parent;
} Crossing;
void threadSleeve(Sleeve *s, int frame, int pattern);
int pullCord(const Sleeve *s, int row, int stop);
int sleeveMoves(const Sleeve *s, int *hint);
void turnEye(Sleeve *s, int col, int direction);
