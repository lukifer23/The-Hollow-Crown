#pragma once
#include <stdbool.h>

// Change ringing. Five bells hang in a row and three ropes swap neighbouring
// pairs. A rope may pull two pairs at once when they do not share a position.
enum { BELLS_HUNG = 5, CHANGE_BOARDS = 3, CHANGE_ROPES = 3 };
typedef struct {
    unsigned char rope[CHANGE_ROPES]; // Bit i swaps positions i and i+1.
    int goal;
} ChangeBoard;
extern const ChangeBoard changeBoards[CHANGE_BOARDS];

// A state packs each bell into three bits, the lowest position first.
int changeStart(void);
bool changeValid(int state);
int bellAt(int state, int position);
// The state after a pull, or -1 for an invalid state, board or rope.
int pullChange(const ChangeBoard *b, int state, int rope);
bool changeRung(const ChangeBoard *b, int state);
// The next pull on a shortest way to the goal. Returns pulls left, zero when
// solved and -1 for an invalid or unreachable state. Ties take the lowest rope.
int changeHint(const ChangeBoard *b, int state, int *rope);
