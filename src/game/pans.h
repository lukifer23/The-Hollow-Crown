#pragma once
#include <stdbool.h>

// Three hooks and a stack of pans. A small pan sits in a big one. A big pan on
// a small one goes CLANG, so nobody does that. All of them belong on the shelf.
enum { PAN_BOARDS = 3, MOST_PANS = 4, PAN_HOOKS = 3, SHELF_HOOK = 2 };
typedef struct {
    int pans;
    unsigned char start; // Two bits each, smallest first
} PanBoard;
extern const PanBoard panBoards[PAN_BOARDS];
bool panValid(const PanBoard *b, int state);
int panAt(int state, int pan);
int topPan(const PanBoard *b, int state, int hook);          // -1 for an empty hook
int panMove(const PanBoard *b, int state, int from, int to); // -1 for a clang or nothing there
// Moves left at best, zero when they're all away, and the next one.
int panHint(const PanBoard *b, int state, int *from, int *to);
