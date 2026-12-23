#pragma once
#include <stdbool.h>

// Sleepy crystals. Touch one and it changes, and so do the ones it's joined to.
// Awake ones nod off again. All of them awake is a lit lake.
enum { LAKE_BOARDS = 3, MOST_CRYSTALS = 7 };
typedef struct {
    int crystals;
    unsigned char start;                 // One bit each, set when it is awake
    unsigned char joined[MOST_CRYSTALS]; // Itself as well
    signed char x[MOST_CRYSTALS], y[MOST_CRYSTALS];
} LakeBoard;
extern const LakeBoard lakeBoards[LAKE_BOARDS];
bool lakeValid(const LakeBoard *b, int state);
int lakeTouch(const LakeBoard *b, int state, int crystal); // -1 for nonsense
bool lakeAwake(const LakeBoard *b, int state);
int lakeHint(const LakeBoard *b, int state, int *crystal); // Touches left
