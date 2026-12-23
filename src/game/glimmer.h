#pragma once
#include <stdbool.h>

// A lamp on a rail, a sluice and a shutter light lines on the far wall.
enum { GLIMMER_BOARDS = 3, GLIMMER_WORDS = 3, GLIMMER_MOVES = 6 };
typedef struct {
    int start;
    unsigned char word[GLIMMER_WORDS];
    unsigned char rock; // Bit mask of lamp slots blocked by a broken rail.
} GlimmerBoard;
extern const GlimmerBoard glimmerBoards[GLIMMER_BOARDS];
// One int holds the lamp slot, water level, shutter tilt and words read.
bool glimmerValid(int state);
int glimmerLine(int state); // 1..9, 0 when dark and -1 for an invalid state.
int glimmerMove(const GlimmerBoard *b, int state, int move);
// True once every word on the board has been read.
bool glimmerRead(int state);
// The number of moves left, zero when solved and -1 for an invalid state.
int glimmerHint(const GlimmerBoard *b, int state, int *move);
