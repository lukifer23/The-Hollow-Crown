#pragma once
#include <stdbool.h>

// A raft waits below a balcony while the outside water breathes through a
// fixed six-step cycle. Three stone basins and their gates hold the tide back.
enum { BREATH_BOARDS = 3, BREATH_MOVES = 4 };
typedef struct {
    int start;
    signed char want[3]; // Target height for each basin, or -1 for any.
} BreathBoard;
extern const BreathBoard breathBoards[BREATH_BOARDS];

bool breathValid(int state);
int breathOutside(int state);           // Outside height, or -1 for a bad state.
int breathHeight(int state, int basin); // -1 if the state or basin is bad.
bool breathGate(int state, int gate);   // Open? False for a bad state or gate.
int breathMove(int state, int move);    // State after a move, or -1 if either is bad.
bool breathSolved(const BreathBoard *b, int state); // All gates closed and wants met.
// Shortest way to a solved state. Returns moves left, zero when solved and -1
// for a bad state or an unreachable goal. Ties take the lowest-numbered move.
int breathHint(const BreathBoard *b, int state, int *move);
