#pragma once
#include <stdbool.h>

// Three levers and one fire. Two bellows make it hotter and the flue lets some
// of it go. Each thing on the anvil wants one color, and exactly that color.
enum { HEAT_BOARDS = 3, HEAT_LEVERS = 3, HEAT_TOP = 12 };
typedef struct {
    int start, want;
    signed char lever[HEAT_LEVERS];
} HeatBoard;
extern const HeatBoard heatBoards[HEAT_BOARDS];
// The heat after a lever. Unchanged when the fire would go out or boil over.
int heatPull(const HeatBoard *b, int heat, int lever);
// Pulls left, zero when it is right and -1 for a heat that can't happen.
int heatHint(const HeatBoard *b, int heat, int *lever);
