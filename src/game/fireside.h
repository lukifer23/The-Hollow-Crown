#pragma once
#include <stdbool.h>

// The Snug. It's the round room in the cottage's tower, behind the bookcase in
// the big room. There's a fire to lay, a table to sit at, and somebody usually
// drops by once it's warm. Nothing in here can go wrong, and nobody keeps score
// against you.
enum { SNUG_WIDE = 6, SNUG_DEEP = 5, SNUG_CALLERS = 6 };
enum { // p->snug
    FIRE_LIT = 1, // Until the next sunrise
    LIT_ONCE = 2,
    SAW_SNUG = 4,
    SPARKS = 1 << 3,  // Two bits: what color the flames are
    CHOICES = 5,      // The first bit of the five colors, three bits each
    SNUG_BITS = (1 << 20) - 1
};
enum { FRONT_DOOR, TOWER_FLAG, SNUG_PAPER, SNUG_CURTAINS, SNUG_CHAIRS, SNUG_CHOICES };
enum { SNUG_COLORS = 6, SPARK_COLORS = 4 };
enum { JIGSAWS = 16, JIGSAW_SIDE = 4, JIGSAW_PIECES = JIGSAW_SIDE * JIGSAW_SIDE, ENOUGH_JIGSAWS = 3 };
enum { CLAUDE_PLAYS, PIP_PLAYS, VELVET_PLAYS, APPLE_PLAYERS };
enum { // p->games
    HUNG = 1,           // Sixteen bits, one for each picture on the wall
    PAIRED = 1 << 16,   // Two bits: the short game and the long one
    BEATEN = 1 << 18,   // One for each of three people
    GAMES_BITS = (1 << 21) - 1
};
// Where it is from outside. The tower's at the back corner of the cottage, and
// the parlor leans on the wall beside it.
#define TOWER_X 12.1f
#define TOWER_Z -8.85f
#define PARLOR_X 9.6f
#define PARLOR_Z -8.02f
#define PARLOR_WIDE 1.5f
#define CHIMNEY_X 8.5f
#define CHAIR_TURN -.62f // Both chairs look at the fire, and a bit at each other
typedef struct {
    int plate; // Which of the woodcuts in The Story So Far
    const char *name;
} Jigsaw;
extern const Jigsaw jigsaws[JIGSAWS];
extern const char *const applePlayers[APPLE_PLAYERS];
extern const char *const choiceNames[SNUG_CHOICES], *const choiceColors[SNUG_CHOICES][SNUG_COLORS];

// The table. Only what's finished is saved.
enum { TABLE_MENU, TABLE_PICTURES, TABLE_JIGSAW, TABLE_PAIRS, TABLE_PLAYERS, TABLE_APPLES };
enum { MENU_JIGSAW, MENU_PAIRS, MENU_MORE_PAIRS, MENU_APPLES, MENU_LINES };
enum { FEW_CARDS = 12, MANY_CARDS = 20, APPLES_WIDE = 7, APPLES_HIGH = 6, APPLES_IN_ROW = 4, NOBODY = 0, YOURS = 1, THEIRS = 2 };
typedef struct {
    int at, from, row; // Which game, and the page underneath
    unsigned seed;
    int picture, spot, held, homes; // The jigsaw
    signed char order[JIGSAW_PIECES];
    int cards, first, second, showing, turns, found; // Pairs
    signed char card[MANY_CARDS];
    bool faceUp[MANY_CARDS];
    int rival, column, turn, wait, fall, landed, over, line; // Apples. The bottom row is row 0
    signed char crate[APPLES_WIDE * APPLES_HIGH];
    bool finished;
} TableTop;
typedef struct {
    int from, row; // The book of colors
    // These are short conversations in this session. A visit cannot
    // move the fire from sparks to toast, or skip another guest's line.
    unsigned char laid, toast, seat, remark[SNUG_CALLERS];
    bool glass;
    unsigned char recognized;
} Snug;
